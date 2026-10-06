"""Minimal SOCKS5 client (RFC 1928 + 1929 auth) used by health checks and
L1 probes. Pure stdlib — no third-party proxy dependency, so the measured
path is exactly what we wrote.
"""

from __future__ import annotations

import ipaddress
import socket
import struct
import time
from dataclasses import dataclass

from . import errors


class SocksError(Exception):
    def __init__(self, error_class: str, detail: str = "", reply: int | None = None):
        super().__init__(detail or error_class)
        self.error_class = error_class
        self.detail = detail
        self.reply = reply


@dataclass
class SocksResult:
    sock: socket.socket
    method: int
    reply: int
    bind_host: str
    bind_port: int
    handshake_ms: float


def _read_full(s: socket.socket, n: int) -> bytes:
    buf = b""
    while len(buf) < n:
        chunk = s.recv(n - len(buf))
        if not chunk:
            raise SocksError(errors.SOCKS_GREETING_FAILED, "eof")
        buf += chunk
    return buf


def _read_addr(s: socket.socket, atyp: int) -> str:
    if atyp == 0x01:
        return socket.inet_ntoa(_read_full(s, 4))
    if atyp == 0x03:
        ln = _read_full(s, 1)[0]
        return _read_full(s, ln).decode("utf-8", "replace")
    if atyp == 0x04:
        return socket.inet_ntop(socket.AF_INET6, _read_full(s, 16))
    raise SocksError(errors.SOCKS_GREETING_FAILED, f"bad_atyp:{atyp}")


def _write_addr(host: str) -> bytes:
    try:
        ip = ipaddress.ip_address(host)
    except ValueError:
        b = host.encode("idna")
        if len(b) > 255:
            raise SocksError(errors.CONNECT_FAILED, "hostname_too_long")
        return bytes([0x03, len(b)]) + b
    if ip.version == 4:
        return b"\x01" + ip.packed
    return b"\x04" + ip.packed


def _negotiate(proxy_host: str, proxy_port: int,
               username: str, password: str, timeout: float,
               t0: float) -> tuple[socket.socket, int]:
    """TCP connect + method negotiation + auth. Returns (sock, method)."""
    try:
        s = socket.create_connection((proxy_host, proxy_port), timeout=timeout)
    except ConnectionRefusedError:
        raise SocksError(errors.CONNECT_REFUSED, f"{proxy_host}:{proxy_port}")
    except socket.timeout:
        raise SocksError(errors.CONNECT_TIMEOUT, f"{proxy_host}:{proxy_port}")
    except OSError as e:
        raise SocksError(errors.CONNECT_FAILED, type(e).__name__)
    s.settimeout(timeout)
    methods = [0x00, 0x02] if (username or password) else [0x00]
    s.sendall(bytes([0x05, len(methods), *methods]))
    try:
        ver, method = _read_full(s, 2)
    except SocksError:
        s.close()
        raise
    except socket.timeout:
        s.close()
        raise SocksError(errors.SOCKS_GREETING_FAILED, "greeting_timeout")
    if ver != 0x05:
        s.close()
        raise SocksError(errors.SOCKS_GREETING_FAILED, f"bad_version:{ver}")
    if method == 0xFF:
        s.close()
        raise SocksError(errors.SOCKS_NO_ACCEPTABLE_METHOD, "server_rejected_methods")
    if method == 0x02:
        u = username.encode("utf-8")[:255]
        p = password.encode("utf-8")[:255]
        s.sendall(bytes([0x01, len(u)]) + u + bytes([len(p)]) + p)
        try:
            aver, status = _read_full(s, 2)
        except socket.timeout:
            s.close()
            raise SocksError(errors.SOCKS_AUTH_FAILED, "auth_timeout")
        if aver != 0x01 or status != 0x00:
            s.close()
            raise SocksError(errors.SOCKS_AUTH_FAILED, f"auth_status:{status}")
    elif method != 0x00:
        s.close()
        raise SocksError(errors.SOCKS_GREETING_FAILED, f"server_method:{method:#04x}")
    return s, method


def _request(s: socket.socket, cmd: int,
             dst_host: str, dst_port: int) -> tuple[int, str, int]:
    """Send CONNECT/ASSOCIATE request, parse reply -> (rep, bind_host, bind_port)."""
    s.sendall(bytes([0x05, cmd, 0x00]) + _write_addr(dst_host)
              + struct.pack("!H", dst_port))
    try:
        head = _read_full(s, 4)
    except socket.timeout:
        raise SocksError(errors.CONNECT_TIMEOUT, "reply_timeout")
    ver, rep, _rsv, atyp = head
    if ver != 0x05:
        raise SocksError(errors.SOCKS_GREETING_FAILED, f"bad_reply_version:{ver}")
    bind_host = _read_addr(s, atyp)
    bind_port = struct.unpack("!H", _read_full(s, 2))[0]
    return rep, bind_host, bind_port


def socks5_connect(proxy_host: str, proxy_port: int,
                   dst_host: str, dst_port: int,
                   username: str = "", password: str = "",
                   timeout: float = 10.0) -> SocksResult:
    """Open TCP to the proxy, negotiate, issue CONNECT dst.

    Offers [no-auth, user/pass]; honours whichever the server selects.
    Raises SocksError with a stable error_class on failure.
    """
    t0 = time.perf_counter()
    s, method = _negotiate(proxy_host, proxy_port, username, password,
                           timeout, t0)
    try:
        rep, bind_host, bind_port = _request(s, 0x01, dst_host, dst_port)
    except SocksError:
        s.close()
        raise
    if rep != 0x00:
        s.close()
        name = errors.SOCKS_REPLY_NAMES.get(rep, f"reply_{rep}")
        raise SocksError(errors.SOCKS_REPLY_ERROR, name, reply=rep)
    return SocksResult(sock=s, method=method, reply=rep,
                       bind_host=bind_host, bind_port=bind_port,
                       handshake_ms=(time.perf_counter() - t0) * 1000.0)


class Socks5Udp:
    """RFC 1928 UDP ASSOCIATE session.

    Holds the TCP control connection open (closing it ends the
    association) and wraps/unwraps datagrams in the SOCKS5 UDP header
    [RSV(2) FRAG ATYP DST.ADDR DST.PORT DATA]. FRAG != 0 packets are
    dropped per spec — we never send them and ignore ones received.
    """

    def __init__(self, proxy_host: str, proxy_port: int,
                 username: str = "", password: str = "",
                 timeout: float = 10.0):
        t0 = time.perf_counter()
        s, method = _negotiate(proxy_host, proxy_port, username, password,
                               timeout, t0)
        self.method = method
        try:
            rep, bind_host, bind_port = _request(s, 0x03, "0.0.0.0", 0)
        except SocksError:
            s.close()
            raise
        if rep != 0x00:
            s.close()
            name = errors.SOCKS_REPLY_NAMES.get(rep, f"reply_{rep}")
            raise SocksError(errors.SOCKS_REPLY_ERROR, name, reply=rep)
        self.tcp = s
        self.handshake_ms = (time.perf_counter() - t0) * 1000.0
        # RFC: the client sends datagrams to BND.ADDR:BND.PORT. When the
        # server reports 0.0.0.0 it means "same host as the proxy".
        self.relay_host = bind_host if bind_host != "0.0.0.0" else proxy_host
        self.relay_port = bind_port
        self.udp = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
        self.udp.settimeout(timeout)

    # ------------------------------------------------------------------
    def sendto(self, dst_host: str, dst_port: int, data: bytes) -> None:
        pkt = (b"\x00\x00\x00" + _write_addr(dst_host)
               + struct.pack("!H", dst_port) + data)
        self.udp.sendto(pkt, (self.relay_host, self.relay_port))

    def recvfrom(self, timeout: float | None = None
                 ) -> tuple[str, int, bytes]:
        """Returns (src_host, src_port, data). Raises socket.timeout."""
        old = self.udp.gettimeout()
        if timeout is not None:
            self.udp.settimeout(timeout)
        try:
            pkt, _peer = self.udp.recvfrom(65535)
        finally:
            if timeout is not None:
                self.udp.settimeout(old)
        if len(pkt) < 4 or pkt[2] != 0:
            raise SocksError(errors.CONNECT_FAILED, "bad_udp_header")
        atyp = pkt[3]
        try:
            if atyp == 0x01:
                host = socket.inet_ntoa(pkt[4:8])
                off = 8
            elif atyp == 0x03:
                ln = pkt[4]
                host = pkt[5:5 + ln].decode("utf-8", "replace")
                off = 5 + ln
            elif atyp == 0x04:
                host = socket.inet_ntop(socket.AF_INET6, pkt[4:20])
                off = 20
            else:
                raise SocksError(errors.CONNECT_FAILED,
                                 f"bad_udp_atyp:{atyp}")
        except IndexError:
            raise SocksError(errors.CONNECT_FAILED, "short_udp_header")
        port = struct.unpack("!H", pkt[off:off + 2])[0]
        return host, port, pkt[off + 2:]

    def close(self) -> None:
        for s in (self.udp, self.tcp):
            try:
                s.close()
            except OSError:
                pass


def socks5_greeting(proxy_host: str, proxy_port: int,
                    username: str = "", password: str = "",
                    timeout: float = 5.0) -> tuple[int, float]:
    """Method negotiation only — used by the L0 health check.

    Returns (method_selected, elapsed_ms). Sends no CONNECT.
    """
    t0 = time.perf_counter()
    s = socket.create_connection((proxy_host, proxy_port), timeout=timeout)
    s.settimeout(timeout)
    methods = [0x00, 0x02] if (username or password) else [0x00]
    s.sendall(bytes([0x05, len(methods), *methods]))
    ver, method = _read_full(s, 2)
    if ver != 0x05:
        s.close()
        raise SocksError(errors.SOCKS_GREETING_FAILED, f"bad_version:{ver}")
    if method == 0xFF:
        s.close()
        raise SocksError(errors.SOCKS_NO_ACCEPTABLE_METHOD, "rejected")
    if method == 0x02:
        u = username.encode()[:255]
        p = password.encode()[:255]
        s.sendall(bytes([0x01, len(u)]) + u + bytes([len(p)]) + p)
        aver, status = _read_full(s, 2)
        if status != 0x00:
            s.close()
            raise SocksError(errors.SOCKS_AUTH_FAILED, f"status:{status}")
    s.close()
    return method, (time.perf_counter() - t0) * 1000.0
