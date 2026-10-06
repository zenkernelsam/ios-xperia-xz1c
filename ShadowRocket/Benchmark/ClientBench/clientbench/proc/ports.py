"""Loopback port allocation with conflict detection.

A port is reserved by briefly binding it, released immediately before the
core spawns (TOCTOU acknowledged: the supervisor classifies a core's
bind-failure exit as PORT_CONFLICT and retries on a fresh port).
"""

from __future__ import annotations

import socket
import threading

_lock = threading.Lock()
_in_use: set[int] = set()


def alloc_port(host: str = "127.0.0.1") -> int:
    """Pick a currently-free loopback port and mark it used by this run."""
    with _lock:
        for _ in range(64):
            with socket.socket(socket.AF_INET, socket.SOCK_STREAM) as s:
                s.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 0)
                try:
                    s.bind((host, 0))
                except OSError:
                    continue
                port = s.getsockname()[1]
            if port not in _in_use:
                _in_use.add(port)
                return port
    raise RuntimeError("no free loopback port after 64 tries")


def release_port(port: int) -> None:
    with _lock:
        _in_use.discard(port)


def port_free(host: str, port: int, timeout: float = 0.3) -> bool:
    """True when nothing listens on host:port (post-teardown check)."""
    try:
        with socket.create_connection((host, port), timeout=timeout):
            return False
    except OSError:
        return True


def hold_port(host: str, port: int) -> socket.socket:
    """Bind+listen on a port to simulate a conflict. Caller closes the socket."""
    s = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
    s.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 0)
    s.bind((host, port))
    s.listen(1)
    return s
