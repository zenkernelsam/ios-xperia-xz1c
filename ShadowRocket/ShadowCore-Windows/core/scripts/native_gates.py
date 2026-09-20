"""Native Windows/Unix gates. No shell, curl proxy environment, or fixed ports.

Every child is owned and reaped by this runner. Logs and generated certificates
stay in artifacts/. A failed or skipped interop check is never called a pass.
"""

import argparse
import concurrent.futures
import contextlib
import hashlib
import http.client
import http.server
import json
import os
from pathlib import Path
import shutil
import socket
import struct
import subprocess
import threading
import time

CORE = Path(__file__).resolve().parents[1]
ROOT = CORE.parent
if ROOT.name != "ShadowCore-Windows":
    raise RuntimeError("Run Windows gates only from ShadowCore-Windows")
MARKER = b"SHADOWCORE_SS_OK\n"
UUID = "de305d54-75b4-431b-adb2-eb6b9e546014"
NO_WINDOW = subprocess.CREATE_NO_WINDOW if os.name == "nt" else 0


def run(command, log, *, cwd=CORE, env=None, timeout=300):
    with Path(log).open("w", encoding="utf-8") as output:
        result = subprocess.run([str(x) for x in command], cwd=cwd, env=env,
                                stdout=output, stderr=subprocess.STDOUT,
                                timeout=timeout, creationflags=NO_WINDOW)
    if result.returncode:
        raise RuntimeError(f"{command[0]} exited {result.returncode}: {log}")
    return Path(log).read_text(encoding="utf-8", errors="replace")


def cargo_artifact(kind, log, *, release=False):
    command = ["cargo", kind, "--message-format=json"]
    if kind == "test":
        command.append("--no-run")
    if release:
        command.append("--release")
    output = run(command, log)
    artifacts = []
    for line in output.splitlines():
        try:
            row = json.loads(line)
        except ValueError:
            continue
        if row.get("reason") == "compiler-artifact" and row.get("executable"):
            if row.get("target", {}).get("name") == "shadowcore":
                artifacts.append(Path(row["executable"]))
    if len(artifacts) != 1:
        raise RuntimeError(f"expected one {kind} executable, got {artifacts}")
    return artifacts[0]


def free_port():
    with socket.socket() as s:
        s.bind(("127.0.0.1", 0))
        return s.getsockname()[1]


@contextlib.contextmanager
def service(command, port, log, *, ready_file=None):
    with Path(log).open("w", encoding="utf-8") as output:
        child = subprocess.Popen([str(x) for x in command], cwd=CORE,
                                 stdout=output, stderr=subprocess.STDOUT,
                                 creationflags=NO_WINDOW)
        try:
            deadline = time.monotonic() + 15
            while True:
                if child.poll() is not None:
                    raise RuntimeError(f"service exited {child.returncode}: {log}")
                try:
                    with socket.create_connection(("127.0.0.1", port), 0.2):
                        if ready_file is None or (ready_file.is_file() and ready_file.stat().st_size > 0):
                            break
                except OSError:
                    if time.monotonic() >= deadline:
                        raise RuntimeError(f"service not ready: {log}")
                    time.sleep(0.03)
                if time.monotonic() >= deadline:
                    raise RuntimeError(f"service did not finish initialization: {log}")
                time.sleep(0.01)
            yield child
        finally:
            if child.poll() is None:
                child.terminate()
                try:
                    child.wait(timeout=5)
                except subprocess.TimeoutExpired:
                    child.kill()
                    child.wait(timeout=5)


class Origin(http.server.BaseHTTPRequestHandler):
    protocol_version = "HTTP/1.1"

    def log_message(self, *_):
        pass

    def answer(self, body):
        self.send_response(200)
        self.send_header("Content-Length", str(len(body)))
        self.send_header("Connection", "close")
        self.end_headers()
        self.wfile.write(body)
        self.close_connection = True

    def do_GET(self):
        if self.path == "/large":
            self.answer(bytes(range(256)) * 8192)
        else:
            self.answer(MARKER)

    def do_POST(self):
        length = int(self.headers["Content-Length"])
        body = self.rfile.read(length)
        if len(body) != length:
            raise RuntimeError("truncated upload at origin")
        self.answer(hashlib.sha256(body).hexdigest().encode())


def exact(s, count):
    data = bytearray()
    while len(data) < count:
        block = s.recv(count - len(data))
        if not block:
            raise RuntimeError(f"EOF after {len(data)}/{count} bytes")
        data.extend(block)
    return bytes(data)


def send_fragmented(s, data):
    for b in data:
        s.sendall(bytes([b]))


def request(proxy, target, variant=0, *, upload=None, large=False):
    with socket.create_connection(("127.0.0.1", proxy), 10) as s:
        s.setsockopt(socket.IPPROTO_TCP, socket.TCP_NODELAY, 1)
        method = b"POST" if upload is not None else b"GET"
        path = b"/large" if large else b"/"
        head = method + b" " + path + b" HTTP/1.1\r\nHost: shadowcore.test\r\nConnection: close\r\n"
        if upload is not None:
            head += f"Content-Length: {len(upload)}\r\n".encode()
        wire = head + b"\r\n" + (upload or b"")
        if variant == 3:
            # The CONNECT parser must replay early payload from its read-ahead.
            s.sendall(f"CONNECT 127.0.0.1:{target} HTTP/1.1\r\nHost: test\r\n\r\n".encode() + wire)
            response_head = bytearray()
            while not response_head.endswith(b"\r\n\r\n"):
                response_head.extend(exact(s, 1))
                if len(response_head) > 8192:
                    raise RuntimeError("oversized CONNECT reply")
            if not response_head.startswith(b"HTTP/1.1 200 "):
                raise RuntimeError(f"CONNECT failed: {response_head!r}")
        else:
            send = send_fragmented if variant == 2 else lambda sock, data: sock.sendall(data)
            send(s, b"\x05\x01\x00")
            if exact(s, 2) != b"\x05\x00":
                raise RuntimeError("SOCKS method selection failed")
            connect = b"\x05\x01\x00\x01\x7f\x00\x00\x01" + struct.pack("!H", target)
            if variant == 1:
                send(s, connect + wire)
            else:
                send(s, connect)
            reply = exact(s, 4)
            if reply[:3] != b"\x05\x00\x00":
                raise RuntimeError(f"SOCKS CONNECT failed: {reply!r}")
            size = {1: 4, 4: 16}.get(reply[3])
            if size is None:
                if reply[3] != 3:
                    raise RuntimeError("bad SOCKS reply address")
                size = exact(s, 1)[0]
            exact(s, size + 2)
            if variant != 1:
                s.sendall(wire)
        response = http.client.HTTPResponse(s)
        response.begin()
        body = response.read()
        expected = (hashlib.sha256(upload).hexdigest().encode() if upload is not None
                    else bytes(range(256)) * 8192 if large else MARKER)
        if response.status != 200 or body != expected:
            raise RuntimeError(f"wrong HTTP response: {response.status}, {len(body)}/{len(expected)} bytes")


def proxy_checks(binary, server, origin, work, name, rounds):
    port = free_port()
    config = work / f"{name}.json"
    config.write_text(json.dumps({"listen": f"127.0.0.1:{port}", "servers": [server]}), encoding="utf-8")
    with service([binary, "-config", config], port, work / f"{name}.log"):
        for variant in range(4):
            request(port, origin, variant)
        request(port, origin, upload=bytes(range(256)) * 8192)
        request(port, origin, large=True)
        with concurrent.futures.ThreadPoolExecutor(max_workers=16) as pool:
            pending = [pool.submit(request, port, origin, i % 4) for i in range(rounds)]
            for future in pending:
                future.result()
    print(f"PASS {name}: {rounds + 6} requests, fragmented/pipelined handshakes, 2 MiB upload/download", flush=True)


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--rounds", type=int, default=64)
    parser.add_argument("--xray", type=Path)
    parser.add_argument("--release", action="store_true")
    args = parser.parse_args()
    if args.rounds < 1:
        parser.error("--rounds must be positive")
    work = CORE / "artifacts" / ("gates-" + time.strftime("%Y%m%d-%H%M%S"))
    work.mkdir(parents=True)
    print(f"Results: {work}", flush=True)
    try:
        binary = cargo_artifact("build", work / "build.log", release=args.release)
        tests = cargo_artifact("test", work / "build-tests.log", release=args.release)
        unit = run([tests], work / "unit-tests.log")
        print(next(line for line in unit.splitlines() if line.startswith("test result:")), flush=True)
        run([binary, "-tun-loopback"], work / "tun-loopback.log")
        print("PASS in-memory TUN contract", flush=True)
        peer = work / ("interop.exe" if os.name == "nt" else "interop")
        run(["go", "build", "-o", peer, "."], work / "build-peer.log", cwd=CORE / "scripts/interop")
        server = http.server.ThreadingHTTPServer(("127.0.0.1", 0), Origin)
        server.daemon_threads = True
        origin_thread = threading.Thread(target=server.serve_forever, daemon=True)
        origin_thread.start()
        origin = server.server_port
        checks, skipped = [], []

        def test(filters, name, **variables):
            environment = dict(os.environ, **variables)
            output = run([tests, "--ignored", "--nocapture", "--test-threads=1", *filters], work / f"{name}.log", env=environment, timeout=180)
            expected = len(filters)
            if f"test result: ok. {expected} passed;" not in output:
                raise RuntimeError(f"{name}: filters did not execute {expected} tests")
            print(f"PASS {name}: {expected} tests", flush=True)

        try:
            proxy_checks(binary, {"type": "direct"}, origin, work, "direct", args.rounds)
            checks.append("direct")
            for method in ("aes-256-gcm", "chacha20-ietf-poly1305"):
                port = free_port()
                with service([peer, "-method", method, port], port, work / f"{method}-echo.log"):
                    test(["ss_backend_reaches_the_go_server", "interops_with_the_go_shadowsocks_server"],
                         method + "-codec", SHADOWCORE_SS_INTEROP=f"127.0.0.1:{port}", SHADOWCORE_SS_METHOD=method)
                port = free_port()
                with service([peer, "-relay", "-method", method, port], port, work / f"{method}-peer.log"):
                    test(["the_tunnel_reaches_an_origin_through_the_go_node", "stress_small_responses_through_the_go_node"],
                         method + "-tunnel", SHADOWCORE_SS_INTEROP=f"127.0.0.1:{port}", SHADOWCORE_SS_METHOD=method,
                         SHADOWCORE_STRESS_ROUNDS="40")
                    proxy_checks(binary, {"type": "Shadowsocks", "host": "127.0.0.1", "port": port,
                                 "password": "shadowcore-interop", "method": method}, origin, work, method, args.rounds)
                checks.append(method)
            for tls in (False, True):
                name = "trojan-tls" if tls else "trojan"
                port, cert = free_port(), work / f"{name}.der"
                flags = ["-trojan"] + (["-tls-cert", cert] if tls else [])
                with service([peer, *flags, port], port, work / f"{name}-echo.log", ready_file=cert if tls else None):
                    variables = {"SHADOWCORE_TROJAN_TLS_INTEROP" if tls else "SHADOWCORE_TROJAN_INTEROP": f"127.0.0.1:{port}"}
                    if tls:
                        variables["SHADOWCORE_TROJAN_TLS_CERT"] = str(cert)
                    test(["trojan_over_tls_reaches_the_go_server" if tls else "trojan_backend_reaches_the_go_server"], name + "-codec", **variables)
                port = free_port()
                cert = work / f"{name}-relay.der"
                flags = ["-trojan"] + (["-tls-cert", cert] if tls else [])
                with service([peer, *flags, "-relay", port], port, work / f"{name}-peer.log", ready_file=cert if tls else None):
                    proxy_checks(binary, {"type": "Trojan", "host": "127.0.0.1", "port": port,
                                 "password": "shadowcore-trojan", "tls": tls,
                                 "sni": "shadowcore.test", "cert": str(cert)}, origin, work, name, args.rounds)
                checks.append(name)
            xray = args.xray or shutil.which("xray") or ROOT / ".tools/peers/xray/xray.exe"
            if Path(xray).is_file():
                for proto in ("vmess", "vless"):
                    port = free_port()
                    config = work / f"xray-{proto}.json"
                    settings = {"clients": [{"id": UUID, "alterId": 0}]}
                    if proto == "vless":
                        settings["decryption"] = "none"
                    config.write_text(json.dumps({"log": {"loglevel": "warning"}, "inbounds": [
                        {"listen": "127.0.0.1", "port": port, "protocol": proto, "settings": settings}],
                        "outbounds": [{"protocol": "freedom"}]}), encoding="utf-8")
                    with service([xray, "run", "-c", config], port, work / f"xray-{proto}.log"):
                        variables = {f"SHADOWCORE_{proto.upper()}_INTEROP": f"127.0.0.1:{port}",
                                     "SHADOWCORE_INTEROP_UUID": UUID, "SHADOWCORE_INTEROP_TARGET": f"127.0.0.1:{origin}"}
                        test([proto + "_carries"], proto + "-codec", **variables)
                        proxy_checks(binary, {"type": "Vmess" if proto == "vmess" else "VLESS",
                                     "host": "127.0.0.1", "port": port, "password": UUID}, origin, work, proto, args.rounds)
                    checks.append(proto)
            else:
                skipped.append("VMess/VLESS against Xray: peer not installed")
                print("SKIP " + skipped[-1], flush=True)
            port = free_port()
            with service([peer, "-dns", port], port, work / "dns-peer.log"):
                test(["resolves_through_the_go_dns_node"], "dns", SHADOWCORE_DNS_INTEROP=f"127.0.0.1:{port}",
                     SHADOWCORE_DNS_NAME="shadowcore.test", SHADOWCORE_DNS_ANSWER="203.0.113.9")
            checks.append("dns")
        finally:
            server.shutdown()
            server.server_close()
            origin_thread.join(timeout=5)
        summary = {"binary": str(binary), "bytes": binary.stat().st_size, "checks": checks,
                   "requests_per_proxy": args.rounds + 6, "skipped": skipped,
                   "real_wintun": "not run: adapter creation and OS routing are a separate manual gate"}
        (work / "summary.json").write_text(json.dumps(summary, indent=2), encoding="utf-8")
        print(f"PASS native gates ({len(checks)} groups); real Wintun not exercised", flush=True)
    except Exception as error:
        (work / "failure.txt").write_text(repr(error), encoding="utf-8")
        raise


if __name__ == "__main__":
    main()
