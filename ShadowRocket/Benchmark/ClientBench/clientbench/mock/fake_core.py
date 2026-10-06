"""A fake proxy core for harness tests — no real core needed.

Speaks SOCKS5 (no-auth or user/pass) and CONNECTs directly, so the L0/L1
pipeline can be verified end-to-end on any machine.

Behaviours via --behavior:
  ok           listen + serve
  hang         listen but never finish the socks greeting
  exit1        exit(1) immediately
  spawn-child  listen + also spawn a sleeping child (tree-kill test)
  slow-ready   delay listener by --ready-delay ms
  flaky        crash after the first CONNECT

Env FAKE_CORE_AUTH="user:pass" requires method 0x02.
"""

from __future__ import annotations

import argparse
import os
import socket
import subprocess
import sys
import threading
import time


def _read_full(c: socket.socket, n: int) -> bytes:
    b = b""
    while len(b) < n:
        d = c.recv(n - len(b))
        if not d:
            raise EOFError
        b += d
    return b


def _read_addr_from(b: bytes, off: int) -> tuple[str, int, int]:
    """Parse ATYP+addr+port at `off`. Returns (host, port, next_off)."""
    atyp = b[off]
    if atyp == 1:
        return socket.inet_ntoa(b[off + 1:off + 5]), \
            int.from_bytes(b[off + 5:off + 7], "big"), off + 7
    if atyp == 3:
        ln = b[off + 1]
        return b[off + 2:off + 2 + ln].decode(), \
            int.from_bytes(b[off + 2 + ln:off + 4 + ln], "big"), off + 4 + ln
    return socket.inet_ntop(socket.AF_INET6, b[off + 1:off + 17]), \
        int.from_bytes(b[off + 17:off + 19], "big"), off + 19


def _write_addr(host: str, port: int) -> bytes:
    try:
        return b"\x01" + socket.inet_aton(host) + port.to_bytes(2, "big")
    except OSError:
        pass
    try:
        return (b"\x04" + socket.inet_pton(socket.AF_INET6, host)
                + port.to_bytes(2, "big"))
    except OSError:
        b = host.encode()[:255]
        return bytes([0x03, len(b)]) + b + port.to_bytes(2, "big")


def _udp_associate(c: socket.socket) -> None:
    """Bind a UDP relay, answer BND, relay datagrams until the TCP
    control connection closes (RFC 1928 semantics)."""
    udp = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    udp.bind(("127.0.0.1", 0))
    port = udp.getsockname()[1]
    c.sendall(b"\x05\x00\x00\x01" + socket.inet_aton("127.0.0.1")
              + port.to_bytes(2, "big"))
    client_addr: list = [None]
    dsts: dict = {}
    done = threading.Event()

    def relay():
        udp.settimeout(0.25)
        while not done.is_set():
            try:
                pkt, src = udp.recvfrom(65535)
            except socket.timeout:
                continue
            except OSError:
                return
            if client_addr[0] is None or src == client_addr[0]:
                # client -> dst: strip socks header, forward payload
                client_addr[0] = src
                try:
                    host, dport, off = _read_addr_from(pkt, 3)
                except (IndexError, OSError):
                    continue
                payload = pkt[off:]
                key = (host, dport)
                if key not in dsts:
                    up = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
                    up.bind(("127.0.0.1", 0))
                    dsts[key] = up
                    # receiver thread: dst -> client
                    threading.Thread(
                        target=_udp_back, args=(up, key, udp),
                        daemon=True).start()
                try:
                    dsts[key].sendto(payload, (host, dport))
                except OSError:
                    continue
    def _udp_back(up, key, udp):
        up.settimeout(0.25)
        while not done.is_set():
            try:
                data, _ = up.recvfrom(65535)
            except socket.timeout:
                continue
            except OSError:
                return
            host, dport = key
            if client_addr[0] is None:
                continue
            pkt = (b"\x00\x00\x00" + _write_addr(host, dport) + data)
            try:
                udp.sendto(pkt, client_addr[0])
            except OSError:
                return
    # route per-socket timeouts
    threading.Thread(target=relay, daemon=True).start()
    try:
        c.settimeout(0.5)
        while True:
            try:
                if not c.recv(4096):
                    break
            except socket.timeout:
                continue
    except OSError:
        pass
    finally:
        done.set()
        udp.close()
        for s in dsts.values():
            try:
                s.close()
            except OSError:
                pass


def _handle(c: socket.socket, auth: tuple[str, str] | None,
            behavior: str, state: dict) -> None:
    try:
        ver, nmethods = _read_full(c, 2)
        _read_full(c, nmethods)
        if auth:
            want = auth[0].encode()[:255], auth[1].encode()[:255]
            c.sendall(b"\x05\x02")
            aver, ulen = _read_full(c, 2)
            user = _read_full(c, ulen)
            plen = _read_full(c, 1)[0]
            pw = _read_full(c, plen)
            if aver != 0x01 or user != want[0] or pw != want[1]:
                c.sendall(b"\x01\x01")
                return
            c.sendall(b"\x01\x00")
        else:
            c.sendall(b"\x05\x00")
        if behavior == "hang":
            while True:
                time.sleep(1)
        ver, cmd, _rsv, atyp = _read_full(c, 4)
        if atyp == 1:
            host = socket.inet_ntoa(_read_full(c, 4))
        elif atyp == 3:
            ln = _read_full(c, 1)[0]
            host = _read_full(c, ln).decode()
        else:
            host = socket.inet_ntop(socket.AF_INET6, _read_full(c, 16))
        port = int.from_bytes(_read_full(c, 2), "big")
        if cmd == 0x03:
            _udp_associate(c)
            return
        if cmd != 0x01:
            c.sendall(b"\x05\x07\x00\x01\x00\x00\x00\x00\x00\x00")
            return
        try:
            up = socket.create_connection((host, port), timeout=5)
        except OSError:
            c.sendall(b"\x05\x05\x00\x01\x00\x00\x00\x00\x00\x00")
            return
        c.sendall(b"\x05\x00\x00\x01\x00\x00\x00\x00\x00\x00")
        state["connects"] = state.get("connects", 0) + 1
        if behavior == "flaky" and state["connects"] >= 1:
            os._exit(3)
        # bidirectional relay with half-close semantics — a hard close()
        # with unread receive data sends RST and flakes the client.
        def pump(a, b):
            try:
                while True:
                    d = a.recv(65536)
                    if not d:
                        break
                    b.sendall(d)
            except OSError:
                pass
            finally:
                try:
                    b.shutdown(socket.SHUT_WR)
                except OSError:
                    pass
        t1 = threading.Thread(target=pump, args=(up, c), daemon=True)
        t2 = threading.Thread(target=pump, args=(c, up), daemon=True)
        t1.start()
        t2.start()
        t1.join(timeout=30)
        t2.join(timeout=30)
    except (EOFError, OSError):
        return
    finally:
        try:
            c.close()
        except OSError:
            pass


def main() -> int:
    p = argparse.ArgumentParser()
    p.add_argument("--port", type=int, required=True)
    p.add_argument("--behavior", default="ok")
    p.add_argument("--ready-delay", type=int, default=0)
    p.add_argument("--child-sleep", type=int, default=60)
    p.add_argument("--auth", help="user:pass required for method 0x02")
    args = p.parse_args()

    if args.behavior == "exit1":
        print("fake-core: exiting on bad config", file=sys.stderr)
        return 1
    child = None
    if args.behavior == "spawn-child":
        child = subprocess.Popen(
            [sys.executable, "-c", f"import time;time.sleep({args.child_sleep})"])
        print(f"fake-core: spawned child {child.pid}")

    auth = None
    cred = args.auth or os.environ.get("FAKE_CORE_AUTH", "")
    if ":" in cred:
        auth = tuple(cred.split(":", 1))

    if args.ready_delay:
        time.sleep(args.ready_delay / 1000.0)

    ln = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
    ln.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
    ln.bind(("127.0.0.1", args.port))
    ln.listen(64)
    print(f"fake-core ready on 127.0.0.1:{args.port} behavior={args.behavior}",
          flush=True)
    state: dict = {}
    try:
        while True:
            try:
                c, _ = ln.accept()
            except (ConnectionAbortedError, ConnectionResetError, OSError):
                # Windows: a client that connects+RSTs before accept() can
                # make the NEXT accept() raise — that's a dead socket,
                # not a dead listener. Keep serving.
                continue
            threading.Thread(target=_handle, args=(c, auth, args.behavior,
                                                 state), daemon=True).start()
    except KeyboardInterrupt:
        pass
    finally:
        if child:
            child.terminate()
    return 0


if __name__ == "__main__":
    sys.exit(main())
