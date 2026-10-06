"""L0 — core startup + local SOCKS5 surface.

Covers: config generation, process spawn, SOCKS5 listening, SOCKS5
method negotiation / auth, clean teardown. Negative cells (bad config,
port conflict) are driven separately by the runner.
"""

from __future__ import annotations

from .. import errors
from ..secrets import rand_userpass
from ..session import CoreSession
from ..socks5 import SocksError, socks5_greeting


def socks_listen_check(session: CoreSession, timeout_s: float = 8.0) -> dict:
    ok = session.wait_ready(timeout_s=timeout_s)
    return {"ok": ok, "socks_ready_ms": session.result.socks_ready_ms,
            "error_class": session.result.ready_error_class,
            "detail": session.result.ready_detail}


def socks_auth_check(session: CoreSession,
                     wrong_creds: bool = False,
                     timeout_s: float = 5.0) -> dict:
    """Negotiate with the prepared creds (or deliberately wrong ones)."""
    p = session.prepared
    if wrong_creds:
        user, pw = rand_userpass()
    else:
        user, pw = p.socks_user, p.socks_pass
    try:
        method, ms = socks5_greeting(p.socks_host, p.socks_port,
                                   username=user, password=pw,
                                   timeout=timeout_s)
        return {"ok": True, "method": method, "ms": ms}
    except SocksError as e:
        return {"ok": False, "method": None, "ms": None,
                "error_class": e.error_class, "detail": e.detail}
    except OSError as e:
        return {"ok": False, "method": None, "ms": None,
                "error_class": errors.CONNECT_FAILED,
                "detail": type(e).__name__}
