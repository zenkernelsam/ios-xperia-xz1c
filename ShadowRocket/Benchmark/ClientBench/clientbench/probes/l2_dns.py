"""L2 — DNS layer cells.

  l2_local_resolve   system resolver on the endpoint host (runner view)
  l2_dns_udp_direct  direct UDP query to the DNS server (control)
  l2_dns_udp_socks   same query via SOCKS5 UDP ASSOCIATE through the core
  l2_dns_tcp_socks   DNS-over-TCP via SOCKS CONNECT (works without UDP)
  l2_nxdomain        nx.* name through the proxy path — rcode must be 3
  l2_timeout_retry   drop.* name — measures timeout + retry behaviour

Every cell returns a dict consumed by the runner — the DNS server logs
its queries, so arrival is verifiable (same trick as the L4 hit count).
"""

from __future__ import annotations

import socket
import time

from .. import errors
from ..socks5 import SocksError, Socks5Udp, socks5_connect
from . import dns_wire


def _r(ok: bool, query_ms: float | None = None, rcode: int | None = None,
       answers: list[str] | None = None, error_class: str | None = None,
       detail: str = "", status: str | None = None,
       extra: dict | None = None) -> dict:
    d = {"ok": ok, "query_ms": query_ms, "rcode": rcode,
         "rcode_name": dns_wire.RCODE.get(rcode, rcode),
         "answers": answers or [], "error_class": error_class,
         "detail": detail}
    if status:
        d["status"] = status
    if extra:
        d.update(extra)
    return d


def l2_local_resolve(name: str, timeout: float = 5.0) -> dict:
    t0 = time.perf_counter()
    try:
        infos = socket.getaddrinfo(name, None)
    except socket.gaierror as e:
        return _r(False, (time.perf_counter() - t0) * 1000.0,
                  error_class=errors.DNS_NXDOMAIN_OR_FAIL,
                  detail=f"gai:{e.errno if hasattr(e,'errno') else e}")
    addrs = sorted({i[4][0] for i in infos})
    return _r(True, (time.perf_counter() - t0) * 1000.0, answers=addrs,
              detail=f"system_resolver n={len(addrs)}")


def _unsupported_assoc(e: SocksError) -> dict:
    """RFC1928 reply 7 = the core declares 'command not supported' —
    a capability gap, recorded as `unsupported`, not a runtime failure."""
    return _r(False, status=errors.UNSUPPORTED,
              error_class=errors.UNSUPPORTED_BY_CORE,
              detail=f"associate:{e.detail}", extra={"reply": e.reply})


def _open_assoc(prepared, timeout: float) -> tuple[Socks5Udp | None,
                                                 dict | None]:
    try:
        return Socks5Udp(prepared.socks_host, prepared.socks_port,
                         prepared.socks_user, prepared.socks_pass,
                         timeout=timeout), None
    except SocksError as e:
        if e.reply == 0x07:
            return None, _unsupported_assoc(e)
        return None, _r(False, error_class=e.error_class,
                        detail=f"associate:{e.detail}",
                        extra={"reply": e.reply})


def _verdict(rep) -> tuple[bool, str | None]:
    """Resolve-cell contract: a real DNS response with at least one
    answer. An echoed query (QR=0) is NOT a response."""
    if not rep.qr:
        return False, errors.DNS_NOT_A_RESPONSE
    if rep.rcode != 0:
        return False, errors.DNS_BAD_RCODE
    if not rep.answers:
        return False, errors.DNS_NO_ANSWERS
    return True, None


def _udp_direct(server: tuple[str, int], name: str, qtype: int,
                timeout: float) -> dict:
    try:
        rep, ms = dns_wire.udp_query(server, name, qtype, timeout)
    except socket.timeout:
        return _r(False, error_class=errors.TIMEOUT, detail="udp_query_timeout")
    except OSError as e:
        return _r(False, error_class=errors.CONNECT_FAILED,
                  detail=type(e).__name__)
    ok, ec = _verdict(rep)
    return _r(ok, ms, rep.rcode, [a.rdata for a in rep.answers],
              error_class=ec, extra={"truncated": rep.truncated})


def l2_dns_udp_direct(server: tuple[str, int], name: str,
                      timeout: float = 3.0) -> dict:
    return _udp_direct(server, name, dns_wire.QTYPE_A, timeout)


def l2_dns_udp_socks(prepared, server: tuple[str, int], name: str,
                     timeout: float = 3.0) -> dict:
    """DNS query through the core's UDP ASSOCIATE."""
    assoc, err = _open_assoc(prepared, timeout)
    if err is not None:
        return err
    try:
        rep, ms = dns_wire.udp_query(
            server, name, dns_wire.QTYPE_A, timeout,
            sendto=assoc.sendto, recvfrom=assoc.recvfrom)
        ok, ec = _verdict(rep)
        return _r(ok, ms + assoc.handshake_ms, rep.rcode,
                  [a.rdata for a in rep.answers], error_class=ec,
                  extra={"assoc_ms": assoc.handshake_ms,
                         "truncated": rep.truncated,
                         "qr": rep.qr})
    except socket.timeout:
        return _r(False, error_class=errors.TIMEOUT,
                  detail="udp_assoc_query_timeout")
    except SocksError as e:
        return _r(False, error_class=e.error_class, detail=e.detail)
    finally:
        assoc.close()


def l2_dns_tcp_socks(prepared, server: tuple[str, int], name: str,
                     timeout: float = 5.0) -> dict:
    """DNS-over-TCP through the core's CONNECT — the no-UDP path."""
    try:
        res = socks5_connect(prepared.socks_host, prepared.socks_port,
                             server[0], server[1],
                             username=prepared.socks_user,
                             password=prepared.socks_pass, timeout=timeout)
    except SocksError as e:
        return _r(False, error_class=e.error_class,
                  detail=f"connect:{e.detail}", extra={"reply": e.reply})
    try:
        rep, ms = dns_wire.tcp_query(server, name, dns_wire.QTYPE_A,
                                     timeout, sock=res.sock)
        ok, ec = _verdict(rep)
        return _r(ok, ms + res.handshake_ms, rep.rcode,
                  [a.rdata for a in rep.answers], error_class=ec,
                  extra={"socks_ms": res.handshake_ms})
    except (socket.timeout, TimeoutError):
        return _r(False, error_class=errors.TIMEOUT, detail="tcp_dns_timeout")
    except (ConnectionError, OSError) as e:
        return _r(False, error_class=errors.CONNECT_FAILED,
                  detail=type(e).__name__)
    finally:
        res.sock.close()


def l2_nxdomain(prepared, server: tuple[str, int], name: str,
                timeout: float = 3.0, via_udp: bool = True) -> dict:
    """Query a guaranteed-NXDOMAIN name through the proxy path.

    The contract is 'a real response whose rcode is 3'. An echoed query
    (QR bit clear) is not a response at all and reports honestly."""
    assoc = None
    sock = None
    if via_udp:
        assoc, err = _open_assoc(prepared, timeout)
        if err is not None:
            return err
    else:
        try:
            res = socks5_connect(prepared.socks_host, prepared.socks_port,
                                 server[0], server[1],
                                 username=prepared.socks_user,
                                 password=prepared.socks_pass,
                                 timeout=timeout)
            sock = res.sock
        except SocksError as e:
            return _r(False, error_class=e.error_class,
                      detail=f"connect:{e.detail}", extra={"reply": e.reply})
    try:
        if via_udp:
            rep, ms = dns_wire.udp_query(
                server, name, dns_wire.QTYPE_A, timeout,
                sendto=assoc.sendto, recvfrom=assoc.recvfrom)
        else:
            rep, ms = dns_wire.tcp_query(server, name, dns_wire.QTYPE_A,
                                         timeout, sock=sock)
    except socket.timeout:
        return _r(False, error_class=errors.TIMEOUT,
                  detail="nxdomain_query_timeout")
    except SocksError as e:
        return _r(False, error_class=e.error_class, detail=e.detail)
    except (ConnectionError, OSError) as e:
        return _r(False, error_class=errors.CONNECT_FAILED,
                  detail=type(e).__name__)
    finally:
        if assoc is not None:
            assoc.close()
        if sock is not None:
            sock.close()
    if not rep.qr:
        return _r(False, ms, rep.rcode, error_class=errors.DNS_NOT_A_RESPONSE,
                  detail="not_a_dns_response")
    ok = rep.rcode == 3
    return _r(ok, ms, rep.rcode, [a.rdata for a in rep.answers],
              error_class=None if ok else errors.DNS_BAD_RCODE,
              detail="" if ok else
              f"expected_nxdomain_got_{rep.rcode_name}")


def l2_timeout_retry(prepared, server: tuple[str, int], name: str,
                     timeout: float = 1.0, retries: int = 2,
                     via_udp: bool = True) -> dict:
    """A drop.* name: every attempt must time out. Records retry count
    and per-attempt ms — the cell's status=pass means 'timed out as
    designed', with attempts recorded, not 'name resolved'."""
    attempts = []
    for _ in range(retries):
        if via_udp:
            r = l2_dns_udp_socks(prepared, server, name, timeout)
        else:
            r = l2_dns_tcp_socks(prepared, server, name, timeout)
        if r.get("status") == errors.UNSUPPORTED:
            return r          # capability gap — propagate, don't count
        attempts.append({"ok": r["ok"], "ms": r.get("query_ms"),
                         "error_class": r.get("error_class")})
    timed_out = sum(1 for a in attempts
                    if a["error_class"] == errors.TIMEOUT)
    return _r(timed_out == retries,
              error_class=None if timed_out == retries else errors.DNS_UNEXPECTED,
              detail=f"{timed_out}/{retries} attempts timed out",
              extra={"attempts": attempts, "expected": "timeout"})
