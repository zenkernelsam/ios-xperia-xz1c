"""SOCKS5 client against the fake core + port allocator."""

from __future__ import annotations

import os
import socket
import subprocess
import sys

import pytest

from clientbench import errors
from clientbench.proc.ports import alloc_port, hold_port, port_free, release_port
from clientbench.socks5 import SocksError, socks5_connect, socks5_greeting
from clientbench.util import free_tcp_port, tcp_listen_ok

from conftest import FAKE_CORE


def _start_fake(port: int, behavior: str = "ok", auth: str | None = None):
    argv = [sys.executable, str(FAKE_CORE), "--port", str(port),
            "--behavior", behavior]
    if auth:
        argv += ["--auth", auth]
    proc = subprocess.Popen(argv, stdout=subprocess.DEVNULL,
                            stderr=subprocess.DEVNULL)
    deadline = __import__("time").time() + 5
    while __import__("time").time() < deadline:
        if tcp_listen_ok("127.0.0.1", port, 0.2):
            return proc
        if proc.poll() is not None:
            raise RuntimeError("fake core exited early")
    raise RuntimeError("fake core did not listen")


@pytest.fixture
def fake_port():
    proc = _start_fake(p := free_tcp_port())
    yield p
    proc.kill()
    proc.wait()


# ------------------------------------------------------------------- ports
def test_free_tcp_port_is_free():
    p = free_tcp_port()
    s = socket.socket()
    s.bind(("127.0.0.1", p))
    s.close()


def test_alloc_and_release():
    p = alloc_port()
    release_port(p)
    assert port_free("127.0.0.1", p)


def test_hold_port_blocks_rebind():
    p = alloc_port()
    holder = hold_port("127.0.0.1", p)
    try:
        assert not port_free("127.0.0.1", p)
        s = socket.socket()
        with pytest.raises(OSError):
            s.bind(("127.0.0.1", p))
        s.close()
    finally:
        holder.close()
        release_port(p)


def test_port_free_closed():
    assert port_free("127.0.0.1", free_tcp_port())


# ------------------------------------------------------------------ socks5
def test_socks5_connect_fetch(fake_port, origin):
    res = socks5_connect("127.0.0.1", fake_port, "127.0.0.1", origin.port,
                         timeout=5)
    res.sock.sendall(b"GET /ok HTTP/1.0\r\nHost: x\r\n\r\n")
    data = b""
    res.sock.settimeout(3)
    while b"SHADOWCORE_OK" not in data and len(data) < 8192:
        chunk = res.sock.recv(4096)
        if not chunk:
            break
        data += chunk
    res.sock.close()
    assert b"SHADOWCORE_OK" in data
    assert res.method == 0x00
    assert res.handshake_ms >= 0


def test_socks5_greeting_noauth(fake_port):
    method, ms = socks5_greeting("127.0.0.1", fake_port, timeout=3)
    assert method == 0x00 and ms >= 0


def test_socks5_auth_ok(origin):
    p = free_tcp_port()
    proc = _start_fake(p, auth="alice:pw1")
    try:
        res = socks5_connect("127.0.0.1", p, "127.0.0.1", origin.port,
                             username="alice", password="pw1", timeout=5)
        assert res.method == 0x02
        res.sock.close()
    finally:
        proc.kill()
        proc.wait()


def test_socks5_auth_wrong_rejected():
    p = free_tcp_port()
    proc = _start_fake(p, auth="alice:pw1")
    try:
        with pytest.raises(SocksError) as ei:
            socks5_connect("127.0.0.1", p, "127.0.0.1", 80,
                           username="alice", password="wrong", timeout=5)
        assert ei.value.error_class == errors.SOCKS_AUTH_FAILED
    finally:
        proc.kill()
        proc.wait()


def test_socks5_no_auth_offered():
    """Server requires auth but client offers only no-auth -> 0xFF."""
    p = free_tcp_port()
    proc = _start_fake(p, auth="alice:pw1")
    try:
        with pytest.raises(SocksError) as ei:
            socks5_connect("127.0.0.1", p, "127.0.0.1", 80, timeout=5)
        assert ei.value.error_class in (
            errors.SOCKS_NO_ACCEPTABLE_METHOD, errors.SOCKS_AUTH_FAILED,
            errors.SOCKS_GREETING_FAILED)
    finally:
        proc.kill()
        proc.wait()


def test_socks5_reply_refused(fake_port):
    """CONNECT to a port that refuses -> socks reply code error class."""
    with pytest.raises(SocksError) as ei:
        socks5_connect("127.0.0.1", fake_port, "127.0.0.1", 1, timeout=5)
    assert ei.value.error_class == errors.SOCKS_REPLY_ERROR
    assert ei.value.reply == 0x05


def test_socks5_hang_times_out():
    p = free_tcp_port()
    proc = _start_fake(p, "hang")
    try:
        with pytest.raises(SocksError) as ei:
            socks5_connect("127.0.0.1", p, "127.0.0.1", 80, timeout=1.0)
        assert ei.value.error_class == errors.CONNECT_TIMEOUT
    finally:
        proc.kill()
        proc.wait()


def test_socks5_dead_listener():
    # This machine's WFP may RST or silently drop SYN to unbound ports —
    # both are honest "proxy unreachable" classes.
    with pytest.raises(SocksError) as ei:
        socks5_connect("127.0.0.1", 1, "127.0.0.1", 80, timeout=1.0)
    assert ei.value.error_class in (errors.CONNECT_REFUSED,
                                    errors.CONNECT_TIMEOUT)
