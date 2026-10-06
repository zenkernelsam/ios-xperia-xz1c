"""Shared fixtures/helpers — everything offline-capable."""

from __future__ import annotations

import base64
import json
import os
import sys
from pathlib import Path

import pytest

sys.path.insert(0, str(Path(__file__).resolve().parent.parent))

from clientbench.mock.http_origin import HttpOrigin  # noqa: E402
from clientbench.util import free_tcp_port  # noqa: E402

ROOT = Path(__file__).resolve().parent.parent
FAKE_CORE = ROOT / "clientbench" / "mock" / "fake_core.py"

# --- real binaries (integration tests skip when absent) ----------------
SC_ROOT = Path(r"C:\Users\Cisco He\Desktop\Git\Patch\ShadowRocket\ShadowCore-Windows")
SHADOWCORE_BIN = SC_ROOT / "core" / "target" / "x86_64-pc-windows-gnullvm" / "release" / "shadowcore.exe"
XRAY_BIN = SC_ROOT / ".tools" / "peers" / "xray" / "xray.exe"
SINGBOX_BIN = SC_ROOT / ".tools" / "peers" / "sing-box-1.14.1-windows-amd64" / "sing-box.exe"
SS_PEER_BIN = SC_ROOT / "core" / "artifacts" / "interop-w2" / "ss_server.exe"
SPEEDTEST_BIN = (SC_ROOT / ".tools" / "peers" /
                 "speedtest-go-1.8.3-windows-amd64" / "speedtest-go.exe")


def try_recover_runtime(adapter) -> dict:
    """If preflight reports missing DLLs, search the project-local
    `.tools` tree for them and prepend the found dirs to the core's
    child PATH. The augmentation is recorded via env_path_extra →
    lands in the run manifest (env_path_extra), so a recovered launch
    is never indistinguishable from a stock-environment one."""
    pf = adapter.preflight()
    if pf.get("ok", True):
        return pf
    missing = pf.get("missing_dlls") or []
    if missing:
        from clientbench.peinspect import suggest_runtime_dirs
        sugg = suggest_runtime_dirs(adapter.bin_path, missing)
        if sugg:
            adapter.add_path_extra(sorted(set(sugg.values())))
            pf = adapter.preflight()
            if pf.get("ok", True):
                pf = dict(pf, recovered_via_path=True)
    return pf


def b64(text: str) -> str:
    return base64.b64encode(text.encode()).decode()


def b64url(text: str) -> str:
    return base64.urlsafe_b64encode(text.encode()).decode().rstrip("=")


@pytest.fixture
def origin():
    srv = HttpOrigin().start()
    yield srv
    srv.stop()


@pytest.fixture
def fake_core_argv():
    def _mk(port: int, behavior: str = "ok", extra: list[str] | None = None):
        argv = [sys.executable, str(FAKE_CORE), "--port", str(port),
                "--behavior", behavior]
        if extra:
            argv += extra
        return argv
    return _mk


@pytest.fixture
def ss_peer_bin():
    for cand in (SS_PEER_BIN,
                 SC_ROOT / "core" / "artifacts" / "work" / "ss_server.exe",
                 SC_ROOT / ".tools" / "peers" / "interop-peer.exe"):
        if cand.exists():
            return cand
    pytest.skip("no local ss peer binary")


@pytest.fixture
def dns_server():
    from clientbench.mock.dns_server import DnsServer
    srv = DnsServer().start()
    yield srv
    srv.stop()


@pytest.fixture
def udp_echo():
    from clientbench.mock.udp_echo import UdpEcho
    srv = UdpEcho().start()
    yield srv
    srv.stop()


@pytest.fixture
def st_server():
    from clientbench.mock.speedtest_server import SpeedtestServer
    srv = SpeedtestServer().start()
    yield srv
    srv.stop()


@pytest.fixture
def speedtest_bin():
    if SPEEDTEST_BIN.exists():
        return SPEEDTEST_BIN
    pytest.skip("no speedtest-go binary")


@pytest.fixture
def fake_socks():
    """Spawn a fake_core SOCKS5 server; yields (host, port, proc)."""
    import subprocess
    import time
    port = free_tcp_port()
    proc = subprocess.Popen(
        [sys.executable, str(FAKE_CORE), "--port", str(port)],
        stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    deadline = time.time() + 5
    while time.time() < deadline:
        try:
            s = __import__("socket").create_connection(("127.0.0.1", port), 0.2)
            s.close()
            break
        except OSError:
            time.sleep(0.05)
    yield "127.0.0.1", port, proc
    proc.kill()


# --------------------------------------------------------------- samples
def ss_uri(host="1.2.3.4", port=8388, method="aes-256-gcm",
           password="test-pw", name="") -> str:
    cred = b64(f"{method}:{password}")
    frag = f"#{name}" if name else ""
    return f"ss://{cred}@{host}:{port}/{frag}"


def ss_uri_blob(host="1.2.3.4", port=8388, method="aes-256-gcm",
                password="test-pw", name="") -> str:
    inner = f"{method}:{password}@{host}:{port}"
    frag = f"#{name}" if name else ""
    return f"ss://{b64(inner)}{frag}"


def ssr_uri(host="1.2.3.4", port=8388) -> str:
    pw = b64url("test-pw")
    inner = (f"{host}:{port}:auth_aes128_md5:aes-256-cfb:tls1.2_ticket_auth:"
             f"{pw}/?obfsparam={b64url('x')}&remarks={b64url('n')}")
    return "ssr://" + b64url(inner)


def vmess_uri(host="1.2.3.4", port=443) -> str:
    doc = {"v": "2", "ps": "vmess-node", "add": host, "port": str(port),
           "id": "11111111-2222-3333-4444-555555555555", "aid": "0",
           "scy": "auto", "net": "ws", "type": "none", "host": "cdn.example",
           "path": "/ray", "tls": "tls", "sni": "sni.example", "alpn": "h2",
           "fp": "chrome"}
    return "vmess://" + b64(json.dumps(doc))


def vless_uri(host="1.2.3.4", port=443) -> str:
    return ("vless://11111111-2222-3333-4444-555555555555@"
            f"{host}:{port}?security=tls&sni=sni.example&type=ws&path=/x"
            "&host=cdn.example&fp=chrome#vless-node")


def trojan_uri(host="1.2.3.4", port=443) -> str:
    return f"trojan://pw123@{host}:{port}?sni=sni.example#trojan-node"


CLASH_DOC = """\
proxies:
  - name: "ss-node"
    type: ss
    server: 1.2.3.4
    port: 8388
    cipher: aes-256-gcm
    password: "test-pw"
    udp: true
  - name: "vmess-ws"
    type: vmess
    server: 5.6.7.8
    port: 443
    uuid: 11111111-2222-3333-4444-555555555555
    alterId: 0
    cipher: auto
    tls: true
    network: ws
    ws-opts: {path: /ray, headers: {Host: cdn.example}}
  - name: "hy2-node"
    type: hysteria2
    server: 9.9.9.9
    port: 443
    password: pw
    sni: hy.example
  - name: "unknown-x"
    type: magicproto
    server: 2.2.2.2
    port: 1234
"""


def singbox_doc() -> str:
    return json.dumps({
        "log": {"level": "warn"},
        "inbounds": [],
        "outbounds": [
            {"type": "shadowsocks", "tag": "ss1", "server": "1.2.3.4",
             "server_port": 8388, "method": "aes-256-gcm",
             "password": "test-pw"},
            {"type": "trojan", "tag": "tj1", "server": "5.6.7.8",
             "server_port": 443, "password": "pw",
             "tls": {"enabled": True, "server_name": "sni.example"}},
            {"type": "direct", "tag": "direct"},
            {"type": "magic", "tag": "x", "server": "1.1.1.1",
             "server_port": 1},
        ]})


# --------------------------------------------------------- fake adapter
class FakeAdapter:
    """Wraps fake_core.py in the CoreAdapter contract so the full runner
    pipeline is exercised offline. `name` feeds comparison_class."""
    inbound_auth = True

    def __init__(self, name: str = "fakecore"):
        self.name = name
        from pathlib import Path as _P
        self.bin_path = _P(sys.executable)   # fake core runs under python

    def version(self, timeout: float = 10.0) -> str:
        return "fakecore/0.1"

    def preflight(self, timeout: float = 10.0) -> dict:
        return {"ok": True, "exit_code": 0}

    def validate_argv(self, config_path):
        return None

    def supports(self, node):
        return (node.status == "ok",
                "" if node.status == "ok" else f"node_{node.status}")

    def build(self, node, socks_port, socks_user, socks_pass, redactor):
        from clientbench.canonical import json_hash
        from clientbench.cores.base import PreparedCore
        cfg = {"fake": True, "port": socks_port,
               "auth": f"{socks_user}:{socks_pass}",
               "node": node.canonical_hash}
        text = json.dumps(cfg)
        argv = [sys.executable, str(FAKE_CORE),
                "--port", str(socks_port),
                "--auth", f"{socks_user}:{socks_pass}",
                "--behavior", "ok"]
        return PreparedCore(
            argv=argv, config_text=text, config_filename="fake.json",
            config_redacted=redactor.redact_obj(cfg),
            config_hash=json_hash(text),
            socks_host="127.0.0.1", socks_port=socks_port,
            socks_user=socks_user, socks_pass=socks_pass,
            auth_required=True, limitations=["fake_core_not_a_proxy"])


@pytest.fixture
def fake_adapter():
    return FakeAdapter()
