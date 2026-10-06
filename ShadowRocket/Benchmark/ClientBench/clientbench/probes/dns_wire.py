"""Minimal DNS wire codec (query build + response parse). Pure stdlib."""

from __future__ import annotations

import random
import socket
import struct
from dataclasses import dataclass, field

QTYPE_A = 1
QTYPE_NS = 2
QTYPE_CNAME = 5
QTYPE_PTR = 12
QTYPE_TXT = 16
QTYPE_AAAA = 28

RCODE = {0: "NOERROR", 1: "FORMERR", 2: "SERVFAIL", 3: "NXDOMAIN",
         4: "NOTIMP", 5: "REFUSED"}


@dataclass
class DnsAnswer:
    name: str = ""
    qtype: int = 0
    rdata: str = ""


@dataclass
class DnsReply:
    tid: int = 0
    rcode: int = -1
    answers: list[DnsAnswer] = field(default_factory=list)
    truncated: bool = False
    qr: bool = False          # response bit — echoed queries have qr=False

    @property
    def rcode_name(self) -> str:
        return RCODE.get(self.rcode, f"rcode_{self.rcode}")


def build_query(name: str, qtype: int = QTYPE_A, tid: int | None = None,
                rd: bool = True) -> tuple[bytes, int]:
    tid = tid if tid is not None else random.SystemRandom().randrange(0x10000)
    flags = 0x0100 if rd else 0
    q = struct.pack("!HHHHHH", tid, flags, 1, 0, 0, 0)
    for label in name.rstrip(".").split("."):
        b = label.encode("idna")[:63]
        q += bytes([len(b)]) + b
    q += b"\x00" + struct.pack("!HH", qtype, 1)
    return q, tid


def _decode_name(msg: bytes, off: int, depth: int = 0) -> tuple[str, int]:
    if depth > 20:
        raise ValueError("pointer_loop")
    labels = []
    jumped = False
    end = off
    while True:
        if off >= len(msg):
            raise ValueError("name_overflow")
        ln = msg[off]
        if ln == 0:
            if not jumped:
                end = off + 1
            return ".".join(labels), end
        if ln & 0xC0 == 0xC0:
            ptr = ((ln & 0x3F) << 8) | msg[off + 1]
            if not jumped:
                end = off + 2
            off = ptr
            jumped = True
            continue
        labels.append(msg[off + 1:off + 1 + ln].decode("utf-8", "replace"))
        off += 1 + ln
        if not jumped:
            end = off


def parse_reply(msg: bytes) -> DnsReply:
    if len(msg) < 12:
        raise ValueError("short_reply")
    tid, flags, qd, an, _ns, _ar = struct.unpack("!HHHHHH", msg[:12])
    rep = DnsReply(tid=tid, rcode=flags & 0xF,
                   truncated=bool(flags & 0x0200),
                   qr=bool(flags & 0x8000))
    off = 12
    for _ in range(qd):
        _name, off = _decode_name(msg, off)
        off += 4
    for _ in range(an):
        name, off = _decode_name(msg, off)
        rtype, _rclass, _ttl, rdlen = struct.unpack("!HHIH", msg[off:off + 10])
        off += 10
        raw = msg[off:off + rdlen]
        a = DnsAnswer(name=name, qtype=rtype)
        if rtype == QTYPE_A and rdlen == 4:
            a.rdata = socket.inet_ntoa(raw)
        elif rtype == QTYPE_AAAA and rdlen == 16:
            a.rdata = socket.inet_ntop(socket.AF_INET6, raw)
        elif rtype in (QTYPE_CNAME, QTYPE_NS, QTYPE_PTR):
            try:
                a.rdata, _ = _decode_name(msg, off)
            except ValueError:
                a.rdata = raw.hex()
        else:
            a.rdata = raw[:32].hex()
        rep.answers.append(a)
        off += rdlen
    return rep


def udp_query(server: tuple[str, int], name: str, qtype: int = QTYPE_A,
              timeout: float = 3.0,
              sock: socket.socket | None = None,
              sendto=None, recvfrom=None) -> tuple[DnsReply, float]:
    """One UDP query. Optional sendto/recvfrom callables let the caller
    run the same wire shape over a SOCKS5 UDP association instead of a
    raw socket — proxy transport is the probe's business, not DNS's."""
    import time
    q, tid = build_query(name, qtype)
    t0 = time.perf_counter()
    if sendto is not None and recvfrom is not None:
        sendto(server[0], server[1], q)
        while True:
            _h, _p, data = recvfrom(timeout)
            try:
                rep = parse_reply(data)
            except ValueError:
                continue
            if rep.tid == tid:
                break
    else:
        own = sock is None
        s = sock or socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
        try:
            s.settimeout(timeout)
            s.sendto(q, server)
            while True:
                data, _ = s.recvfrom(65535)
                try:
                    rep = parse_reply(data)
                except ValueError:
                    continue
                if rep.tid == tid:
                    break
        finally:
            if own:
                s.close()
    return rep, (time.perf_counter() - t0) * 1000.0


def tcp_query(server: tuple[str, int], name: str, qtype: int = QTYPE_A,
              timeout: float = 3.0,
              sock: socket.socket | None = None) -> tuple[DnsReply, float]:
    """DNS-over-TCP (RFC 7766): 2-byte length prefix. Pass `sock` to run
    over an already-opened SOCKS CONNECT."""
    import time
    q, tid = build_query(name, qtype)
    own = sock is None
    s = sock or socket.create_connection(server, timeout=timeout)
    t0 = time.perf_counter()
    try:
        s.settimeout(timeout)
        s.sendall(struct.pack("!H", len(q)) + q)
        hdr = _recv_full(s, 2)
        n = struct.unpack("!H", hdr)[0]
        rep = parse_reply(_recv_full(s, n))
        assert rep.tid == tid, "tid_mismatch"
        return rep, (time.perf_counter() - t0) * 1000.0
    finally:
        if own:
            s.close()


def _recv_full(s: socket.socket, n: int) -> bytes:
    buf = b""
    while len(buf) < n:
        d = s.recv(n - len(buf))
        if not d:
            raise ConnectionError("eof")
        buf += d
    return buf
