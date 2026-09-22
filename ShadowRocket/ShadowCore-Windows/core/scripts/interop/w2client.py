"""W2 interop client driver.

Every mode asserts on content, not byte counts or exit-status alone: bodies are
checked for their markers or verified byte-for-byte against a deterministic
ramp, and the upload direction is checked by digest. A failure exits nonzero
with the stage that failed on stderr, so a gate log always shows where a run
stopped.

usage: w2client.py <mode> <proxy host:port> <target host:port> [arg]

modes:
  fetch       SOCKS5 CONNECT, GET <arg> (default /), body to stdout
  connect     HTTP CONNECT, GET <arg> (default /), body to stdout
  big         GET /big (2 MiB ramp verified byte-for-byte), then POST /upload
              (1 MiB ramp, digest verified against the origin's answer)
  concurrent  <arg> flows at once, each fetching its own marker
  frag        SOCKS5 greeting and request written field-by-field, then GET /
  pipeline    greeting + request + GET sent in a single write
  eof         send <arg> bytes (default 512 KiB ramp), half-close, verify the
              endpoint's digest answer
"""

import hashlib
import socket
import struct
import sys
import threading
import time

TIMEOUT = 30


def fail(stage, detail):
    print(f"W2CLIENT-FAIL [{stage}]: {detail}", file=sys.stderr)
    sys.exit(1)


def split_host_port(spec):
    host, sep, port = spec.rpartition(":")
    if not sep:
        fail("args", f"{spec!r} is not host:port")
    return host, int(port)


def recv_exact(sock, n):
    out = bytearray()
    while len(out) < n:
        chunk = sock.recv(n - len(out))
        if not chunk:
            fail("recv", f"eof after {len(out)} of {n} bytes")
        out += chunk
    return bytes(out)


def socks5_handshake(sock, dst_host, dst_port):
    """The CONNECT handshake, in the ordinary two-write form."""
    sock.sendall(b"\x05\x01\x00")
    rep = recv_exact(sock, 2)
    if rep != b"\x05\x00":
        fail("greeting", f"reply {rep.hex()}")
    host = dst_host.encode()
    sock.sendall(
        b"\x05\x01\x00\x03" + bytes([len(host)]) + host + struct.pack("!H", dst_port)
    )
    head = recv_exact(sock, 4)
    if head[1] != 0:
        fail("connect", f"refused with code {head[1]}")
    atyp = head[3]
    if atyp == 1:
        recv_exact(sock, 4)
    elif atyp == 3:
        recv_exact(sock, recv_exact(sock, 1)[0])
    elif atyp == 4:
        recv_exact(sock, 16)
    recv_exact(sock, 2)


def read_http_body(sock):
    """Read an HTTP/1.x response; returns the body. Content-Length is required:
    the origin sets it on every route, so its absence is a protocol surprise."""
    head = b""
    while b"\r\n\r\n" not in head:
        chunk = sock.recv(4096)
        if not chunk:
            fail("http", "eof inside response headers")
        head += chunk
    head, body = head.split(b"\r\n\r\n", 1)
    status = head.split(b"\r\n", 1)[0]
    if b" 200" not in status:
        fail("http", f"status {status.decode(errors='replace')}")
    length = None
    for line in head.split(b"\r\n"):
        if line.lower().startswith(b"content-length:"):
            length = int(line.split(b":", 1)[1])
    if length is None:
        fail("http", "no Content-Length in the origin's response")
    while len(body) < length:
        chunk = sock.recv(min(65536, length - len(body)))
        if not chunk:
            fail("http", f"eof at {len(body)} of {length} body bytes")
        body += chunk
    return body[:length]


def get_via_socks5(proxy, dst, path):
    host, port = split_host_port(proxy)
    dhost, dport = split_host_port(dst)
    s = socket.create_connection((host, port), timeout=TIMEOUT)
    try:
        socks5_handshake(s, dhost, dport)
        s.sendall(f"GET {path} HTTP/1.1\r\nHost: {dst}\r\nConnection: close\r\n\r\n".encode())
        return read_http_body(s)
    finally:
        s.close()


def norm_path(path):
    # A path that does not start with '/' is either relative or an MSYS-mangled
    # absolute path (Git Bash rewrites a bare "/" into the installation root
    # when spawning a native python). Neither is a valid origin path here.
    if not path or not path.startswith("/"):
        return "/"
    return path


def mode_fetch(proxy, dst, path):
    sys.stdout.buffer.write(get_via_socks5(proxy, dst, norm_path(path)))


def mode_connect(proxy, dst, path):
    host, port = split_host_port(proxy)
    dhost, dport = split_host_port(dst)
    s = socket.create_connection((host, port), timeout=TIMEOUT)
    try:
        s.sendall(f"CONNECT {dst} HTTP/1.1\r\nHost: {dst}\r\n\r\n".encode())
        rep = b""
        while b"\r\n\r\n" not in rep:
            chunk = s.recv(4096)
            if not chunk:
                fail("connect", "eof inside the CONNECT reply")
            rep += chunk
        head, rest = rep.split(b"\r\n\r\n", 1)
        if b" 200" not in head.split(b"\r\n", 1)[0]:
            fail("connect", head.split(b"\r\n", 1)[0].decode(errors="replace"))
        if rest:
            fail("connect", f"{len(rest)} stray bytes arrived with the 200 reply")
        s.sendall(f"GET {norm_path(path)} HTTP/1.1\r\nHost: {dst}\r\nConnection: close\r\n\r\n".encode())
        sys.stdout.buffer.write(read_http_body(s))
    finally:
        s.close()


def ramp(n, step=1):
    return bytes((i * step) % 251 for i in range(n))


def mode_big(proxy, dst, arg):
    # Sizes are explicit arguments: down and up byte counts, defaulting to the
    # W2 contract of 2 MiB each way. They are printed so the log records what
    # was actually moved rather than what a constant happened to say.
    parts = arg.split(",") if arg else []
    down = int(parts[0]) if len(parts) > 0 and parts[0] else 2 << 20
    up_n = int(parts[1]) if len(parts) > 1 and parts[1] else 2 << 20
    dhost, dport = split_host_port(dst)
    body = get_via_socks5(proxy, dst, f"/big?n={down}")
    if len(body) != down:
        fail("big/download", f"{len(body)} bytes, expected {down}")
    for i, b in enumerate(body):
        if b != i % 251:
            fail("big/download", f"byte {i}: {b:#x}, expected {i % 251:#x}")
    up = ramp(up_n, step=7)
    host, port = split_host_port(proxy)
    s = socket.create_connection((host, port), timeout=TIMEOUT)
    try:
        socks5_handshake(s, dhost, dport)
        s.sendall(
            f"POST /upload HTTP/1.1\r\nHost: {dst}\r\nContent-Length: {len(up)}\r\n"
            "Connection: close\r\n\r\n".encode()
            + up
        )
        body = read_http_body(s)
    finally:
        s.close()
    want_line = f"UPLOAD-SHA256:{hashlib.sha256(up).hexdigest()} {len(up)}".encode()
    if body.rstrip() != want_line:
        fail("big/upload", f"origin answered {body!r}, expected {want_line!r}")
    print(
        f"download {down} bytes verified, upload {len(up)} bytes digest "
        f"{want_line.decode()[:24]}… verified"
    )


def mode_concurrent(proxy, dst, n):
    n = int(n or 16)
    results = [None] * n

    def one(i):
        try:
            results[i] = get_via_socks5(proxy, dst, f"/mark/{i}")
        except SystemExit:
            results[i] = None
        except Exception as e:  # socket-level refusal
            results[i] = e

    threads = [threading.Thread(target=one, args=(i,)) for i in range(n)]
    t0 = time.time()
    for t in threads:
        t.start()
    for t in threads:
        t.join(TIMEOUT * 2)
    bad = []
    for i, r in enumerate(results):
        if isinstance(r, bytes) and r.rstrip() == f"MARK-{i}-SHADOWCORE-OK".encode():
            continue
        bad.append((i, r if not isinstance(r, bytes) else r[:40]))
    if bad:
        fail("concurrent", f"{len(bad)}/{n} flows failed: {bad[:3]}")
    print(f"{n} concurrent flows each returned its own marker in {time.time() - t0:.2f}s")


def socks5_parts(dst_host, dst_port):
    host = dst_host.encode()
    return b"\x05\x01\x00", (
        b"\x05\x01\x00\x03" + bytes([len(host)]) + host + struct.pack("!H", dst_port)
    )


def read_socks5_replies(sock):
    rep = recv_exact(sock, 2)
    if rep != b"\x05\x00":
        fail("greeting", f"reply {rep.hex()}")
    head = recv_exact(sock, 4)
    if head[1] != 0:
        fail("connect", f"refused with code {head[1]}")
    atyp = head[3]
    if atyp == 1:
        recv_exact(sock, 4)
    elif atyp == 3:
        recv_exact(sock, recv_exact(sock, 1)[0])
    elif atyp == 4:
        recv_exact(sock, 16)
    recv_exact(sock, 2)


def mode_frag(proxy, dst, _arg):
    """Every byte of the greeting, then the request split mid-address: a
    handshake that never arrives in one read."""
    host, port = split_host_port(proxy)
    dhost, dport = split_host_port(dst)
    greeting, req = socks5_parts(dhost, dport)
    s = socket.create_connection((host, port), timeout=TIMEOUT)
    try:
        for b in greeting:
            s.sendall(bytes([b]))
            time.sleep(0.01)
        rep = recv_exact(s, 2)
        if rep != b"\x05\x00":
            fail("frag/greeting", f"reply {rep.hex()}")
        # Split inside the address field: cmd+atyp+len, first half of the host,
        # second half + port.
        cut = 4 + len(dhost) // 2
        for part in (req[:2], req[2:cut], req[cut:]):
            s.sendall(part)
            time.sleep(0.01)
        head = recv_exact(s, 4)
        if head[1] != 0:
            fail("frag/connect", f"refused with code {head[1]}")
        recv_exact(s, 4 + 2)  # atyp 1 bind address + port
        s.sendall(f"GET / HTTP/1.1\r\nHost: {dst}\r\nConnection: close\r\n\r\n".encode())
        sys.stdout.buffer.write(read_http_body(s))
    finally:
        s.close()


def mode_pipeline(proxy, dst, _arg):
    """Greeting, request and payload in a single write: the handshake must be
    consumed piecewise without losing the payload that rides behind it."""
    host, port = split_host_port(proxy)
    dhost, dport = split_host_port(dst)
    greeting, req = socks5_parts(dhost, dport)
    payload = f"GET / HTTP/1.1\r\nHost: {dst}\r\nConnection: close\r\n\r\n".encode()
    s = socket.create_connection((host, port), timeout=TIMEOUT)
    try:
        s.sendall(greeting + req + payload)
        read_socks5_replies(s)
        sys.stdout.buffer.write(read_http_body(s))
    finally:
        s.close()


def mode_eof(proxy, dst, arg):
    """Half-close semantics: the endpoint answers only after it sees EOF, so a
    correct digest proves every byte arrived before the FIN was passed on."""
    n = int(arg) if arg else 512 << 10
    host, port = split_host_port(proxy)
    dhost, dport = split_host_port(dst)
    data = ramp(n, step=3)
    s = socket.create_connection((host, port), timeout=TIMEOUT)
    try:
        socks5_handshake(s, dhost, dport)
        for off in range(0, len(data), 65536):
            s.sendall(data[off : off + 65536])
        s.shutdown(socket.SHUT_WR)
        reply = b""
        while True:
            chunk = s.recv(4096)
            if not chunk:
                break
            reply += chunk
    finally:
        s.close()
    want = f"EOF-SHA256:{hashlib.sha256(data).hexdigest()} {n}".encode()
    if reply.strip() != want:
        fail("eof", f"endpoint answered {reply!r}, expected {want!r}")
    print(f"eof: {n} bytes then FIN; digest matches")


def main():
    if len(sys.argv) < 4:
        print(__doc__)
        sys.exit(2)
    mode, proxy, dst = sys.argv[1], sys.argv[2], sys.argv[3]
    arg = sys.argv[4] if len(sys.argv) > 4 else ""
    fn = {
        "fetch": mode_fetch,
        "connect": mode_connect,
        "big": mode_big,
        "concurrent": mode_concurrent,
        "frag": mode_frag,
        "pipeline": mode_pipeline,
        "eof": mode_eof,
    }.get(mode)
    if fn is None:
        fail("args", f"unknown mode {mode!r}")
    fn(proxy, dst, arg)


if __name__ == "__main__":
    main()
