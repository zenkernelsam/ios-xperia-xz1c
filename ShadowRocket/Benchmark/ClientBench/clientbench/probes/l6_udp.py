"""L6 — UDP/QUIC cells.

  l6_udp_echo    single datagrams at sizes [64, 512, 1400] — RTT each
  l6_udp_burst   N sequenced datagrams — counts loss/duplicate/reorder,
                 per-packet RTT p50/p95
  l6_quic        honest status cell: unsupported/unavailable (no QUIC
                 endpoint is stood up locally; "not tested" is never
                 reported as pass)

UDP requires the core's SOCKS5 UDP ASSOCIATE. A core that rejects the
command gets a real reply-code cell — that IS the measurement.
"""

from __future__ import annotations

import socket
import struct
import time

from .. import errors
from ..socks5 import SocksError, Socks5Udp

_MAGIC = 0xCB


def _pkt(seq: int, size: int) -> bytes:
    head = struct.pack("!BQ", _MAGIC, seq)
    pad = (seq * 31 + 7) & 0xFF
    return head + bytes([pad]) * max(0, size - len(head))


def _assoc_fail(e: SocksError) -> dict:
    """RFC1928 reply 7 = 'command not supported': a declared capability
    gap → cell status `unsupported`, not `fail`."""
    r = {"ok": False, "error_class": e.error_class,
         "detail": f"associate:{e.detail}", "reply": e.reply}
    if e.reply == 0x07:
        r["status"] = errors.UNSUPPORTED
        r["error_class"] = errors.UNSUPPORTED_BY_CORE
    return r


def l6_udp_echo(prepared, target: tuple[str, int], size: int = 64,
                timeout: float = 5.0) -> dict:
    try:
        a = Socks5Udp(prepared.socks_host, prepared.socks_port,
                      prepared.socks_user, prepared.socks_pass,
                      timeout=timeout)
    except SocksError as e:
        return _assoc_fail(e)
    try:
        payload = _pkt(0, size)
        t0 = time.perf_counter()
        a.sendto(target[0], target[1], payload)
        try:
            _h, _p, data = a.recvfrom(timeout)
        except socket.timeout:
            return {"ok": False, "error_class": errors.TIMEOUT,
                    "detail": "echo_timeout",
                    "assoc_ms": a.handshake_ms}
        rtt = (time.perf_counter() - t0) * 1000.0
        ok = data == payload
        return {"ok": ok, "rtt_ms": rtt, "sent": len(payload),
                "received": len(data),
                "error_class": None if ok else errors.BODY_MISMATCH,
                "detail": "" if ok else "payload_mismatch",
                "assoc_ms": a.handshake_ms}
    finally:
        a.close()


def l6_udp_burst(prepared, target: tuple[str, int], n: int = 16,
                 size: int = 128, gap_ms: float = 10.0,
                 timeout: float = 5.0) -> dict:
    try:
        a = Socks5Udp(prepared.socks_host, prepared.socks_port,
                      prepared.socks_user, prepared.socks_pass,
                      timeout=timeout)
    except SocksError as e:
        return _assoc_fail(e)
    try:
        sent_t: dict[int, float] = {}
        for i in range(n):
            a.sendto(target[0], target[1], _pkt(i, size))
            sent_t[i] = time.perf_counter()
            if gap_ms:
                time.sleep(gap_ms / 1000.0)
        deadline = time.perf_counter() + timeout
        got: list[tuple[int, float]] = []    # (seq, rtt)
        while time.perf_counter() < deadline:
            try:
                _h, _p, data = a.recvfrom(
                    max(0.05, deadline - time.perf_counter()))
            except socket.timeout:
                break
            if len(data) >= 9 and data[0] == _MAGIC:
                seq = struct.unpack("!Q", data[1:9])[0]
                if seq in sent_t:
                    got.append((seq, (time.perf_counter() - sent_t[seq])
                                * 1000.0))
        seqs = [s for s, _ in got]
        received = len(set(seqs))
        dups = len(seqs) - received
        reordered = sum(1 for a_, b_ in zip(seqs, seqs[1:]) if b_ < a_)
        rtts = sorted(r for _s, r in got)
        med = (rtts[len(rtts) // 2] if rtts else None)
        p95 = (rtts[min(len(rtts) - 1,
                        int(len(rtts) * 0.95))] if rtts else None)
        return {"ok": received == n and dups == 0,
                "sent": n, "received": received,
                "loss": n - received, "duplicates": dups,
                "reorder": reordered, "rtt_p50_ms": med,
                "rtt_p95_ms": p95,
                "error_class": None if received == n else errors.UDP_LOSS,
                "detail": f"seqs={seqs[:24]}",
                "assoc_ms": a.handshake_ms}
    finally:
        a.close()


def l6_quic_unavailable() -> dict:
    """Honest placeholder: no QUIC endpoint exists in the local fixture
    matrix, so QUIC is recorded — never faked as pass."""
    return {"ok": False, "status": errors.UNSUPPORTED,
            "error_class": errors.UNAVAILABLE_ENDPOINT,
            "detail": "no_quic_endpoint_in_fixture_matrix"}
