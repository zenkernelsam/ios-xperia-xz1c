"""Adapter config generation + capability matrix — no binaries executed."""

from __future__ import annotations

import json

import pytest

from clientbench.cores.matrix import supports
from clientbench.cores.shadowcore import ShadowCoreAdapter
from clientbench.cores.singbox import SingBoxAdapter
from clientbench.cores.xray import XrayAdapter
from clientbench.models import Node, PROTO_DIRECT, PROTO_SS, PROTO_SSR
from clientbench.secrets import Redactor, Secret

SECRET_PW = "sup3r-secret-node-pw"


def _ss(pw=SECRET_PW, method="aes-256-gcm") -> Node:
    n = Node(protocol=PROTO_SS, name="n", address="1.2.3.4", port=8388)
    n.method = method
    n.password = Secret(pw)
    return n.finalize()


def _direct() -> Node:
    return Node(protocol=PROTO_DIRECT, name="d", address="", port=0).finalize()


def _vmess() -> Node:
    from clientbench.models import PROTO_VMESS
    n = Node(protocol=PROTO_VMESS, name="v", address="5.6.7.8", port=443)
    n.uuid = Secret("11111111-2222-3333-4444-555555555555")
    n.tls.enabled = True
    n.tls.sni = "sni.example"
    n.transport.network = "ws"
    n.transport.path = "/ray"
    n.transport.host = "cdn.example"
    return n.finalize()


def _redactor() -> Redactor:
    r = Redactor()
    r.register(SECRET_PW)
    r.register("cb-user"); r.register("cb-pass")
    return r


ADAPTERS = {
    "shadowcore": ShadowCoreAdapter,
    "xray": XrayAdapter,
    "sing-box": SingBoxAdapter,
}


@pytest.fixture(params=list(ADAPTERS))
def adapter(request):
    return ADAPTERS[request.param]("C:/nonexistent/" + request.param + ".exe")


# ------------------------------------------------------------ generation
def test_build_emits_socks_inbound(adapter):
    p = adapter.build(_direct(), 45678, "cb-user", "cb-pass", _redactor())
    cfg = json.loads(p.config_text)
    assert p.socks_port == 45678
    assert p.config_hash
    if adapter.name == "shadowcore":
        assert cfg["listen"] == "127.0.0.1:45678"
    elif adapter.name == "xray":
        inb = cfg["inbounds"][0]
        assert inb["port"] == 45678 and inb["protocol"] == "socks"
        assert inb["settings"]["accounts"] == [
            {"user": "cb-user", "pass": "cb-pass"}]
    else:
        inb = cfg["inbounds"][0]
        assert inb["listen_port"] == 45678 and inb["type"] == "socks"
        assert inb["users"][0]["username"] == "cb-user"


def test_config_text_has_secret_redacted_view_does_not(adapter):
    p = adapter.build(_ss(), 45679, "cb-user", "cb-pass", _redactor())
    assert SECRET_PW in p.config_text          # the core must read it
    redacted = json.dumps(p.config_redacted)
    assert SECRET_PW not in redacted
    assert "cb-pass" not in redacted


def test_config_hash_stable(adapter):
    a = adapter.build(_ss(), 45680, "u1", "p1", _redactor())
    b = adapter.build(_ss(), 45680, "u1", "p1", _redactor())
    assert a.config_hash == b.config_hash
    c = adapter.build(_ss(), 45681, "u1", "p1", _redactor())
    assert a.config_hash != c.config_hash


def test_shadowcore_ss_server_shape():
    ad = ShadowCoreAdapter("x.exe")
    p = ad.build(_ss(), 1, "u", "p", _redactor())
    srv = json.loads(p.config_text)["servers"][0]
    assert srv["type"] == "Shadowsocks"
    assert srv["method"] == "aes-256-gcm"
    assert srv["password"] == SECRET_PW
    assert p.auth_required is False
    assert "inbound_auth_not_enforced_for_loopback" in p.limitations


def test_xray_ss_outbound_shape():
    ad = XrayAdapter("x.exe")
    p = ad.build(_ss(), 1, "u", "p", _redactor())
    out = json.loads(p.config_text)["outbounds"][0]
    assert out["protocol"] == "shadowsocks"
    srv = out["settings"]["servers"][0]
    assert srv["password"] == SECRET_PW
    assert p.auth_required is True


def test_singbox_ss_outbound_shape():
    ad = SingBoxAdapter("x.exe")
    p = ad.build(_ss(), 1, "u", "p", _redactor())
    out = json.loads(p.config_text)["outbounds"][0]
    assert out["type"] == "shadowsocks"
    assert out["password"] == SECRET_PW


def test_vmess_ws_mapping_all_cores(adapter):
    p = adapter.build(_vmess(), 1, "u", "p", _redactor())
    txt = p.config_text
    assert "5.6.7.8" in txt
    assert "sni.example" in txt or "sni" in txt
    assert "cdn.example" in txt or "Host" in txt
    if adapter.name == "xray":
        out = json.loads(txt)["outbounds"][0]
        assert out["streamSettings"]["network"] == "ws"
    if adapter.name == "sing-box":
        out = json.loads(txt)["outbounds"][0]
        assert out["transport"]["type"] == "ws"


def test_argv_shapes(adapter):
    p = adapter.build(_direct(), 1, "u", "p", _redactor())
    if adapter.name == "shadowcore":
        assert p.argv[1:] == ["-config", "shadowcore.json"]
    elif adapter.name == "xray":
        assert p.argv[1:] == ["run", "-c", "xray.json"]
    else:
        assert p.argv[1:] == ["run", "-c", "sing-box.json"]


def test_validate_argv_presence():
    assert XrayAdapter("x").validate_argv(__import__("pathlib").Path("c")) \
        is not None
    assert SingBoxAdapter("x").validate_argv(__import__("pathlib").Path("c")) \
        is not None
    assert ShadowCoreAdapter("x").validate_argv(__import__("pathlib").Path("c")) \
        is None


# --------------------------------------------------------------- matrix
def test_matrix_ss_supported_everywhere():
    for core in ADAPTERS:
        ok, _ = supports(core, _ss())
        assert ok, core


def test_matrix_ssr_only_shadowcore():
    n = Node(protocol=PROTO_SSR, address="h", port=1).finalize()
    assert supports("shadowcore", n)[0] is True
    assert supports("xray", n)[0] is False
    assert supports("sing-box", n)[0] is False


def test_matrix_cipher_filter():
    legacy = _ss(method="aes-256-cfb")
    assert supports("sing-box", legacy)[0] is True
    assert supports("xray", legacy)[0] is False
    assert supports("shadowcore", legacy)[0] is False


def test_matrix_unknown_protocol():
    n = Node(protocol="unknown:magic", address="h", port=1,
             status="unsupported").finalize()
    for core in ADAPTERS:
        ok, reason = supports(core, n)
        assert not ok and reason


def test_matrix_parse_error():
    n = Node(protocol="ss", address="h", port=1, status="parse_error")
    n.finalize()
    ok, reason = supports("xray", n)
    assert not ok and reason == "node_parse_error"


def test_matrix_transport_filter():
    n = _ss()
    n.transport.network = "quic"
    n.finalize()
    assert supports("xray", n)[0] is False      # xray has no quic transport
    assert supports("sing-box", n)[0] is True


# ----------------------------------------------------------- preflight
class _ExitAdapter(ShadowCoreAdapter):
    """Simulates a binary whose process exits with a chosen code."""
    def __init__(self, code: int):
        import sys
        super().__init__(sys.executable)
        self._code = code

    def _version_argv(self):
        import sys
        return [sys.executable, "-c",
                f"import os;os._exit({self._code})"]


def test_preflight_ntstatus_blocked():
    # 0xC0000135 STATUS_DLL_NOT_FOUND — the loader cannot start it
    # (os._exit takes the signed int32 form of the NTSTATUS code)
    pf = _ExitAdapter(-1073741515).preflight()
    assert pf["ok"] is False
    assert pf["exit_code"] == 0xC0000135
    assert pf["winstatus"] == "0xC0000135"
    assert pf["error_class"] == "core_unlaunchable"


def test_preflight_nonzero_app_exit_not_blocked():
    # a small positive exit may just mean "flag not understood" — the
    # process DID start, so it must not be declared unlaunchable
    pf = _ExitAdapter(3).preflight()
    assert pf["ok"] is True
    assert pf["exit_code"] == 3


def test_preflight_missing_binary_blocked():
    pf = ShadowCoreAdapter("C:/nonexistent/nope-xyz.exe").preflight()
    assert pf["ok"] is False
    assert pf["error_class"] == "core_unlaunchable"
    assert "spawn" in (pf.get("detail") or "")


def test_version_handles_nonascii_output():
    """Non-UTF8 bytes from a child must not raise inside _readerthread —
    the GBK-locale UnicodeDecodeError regression."""
    import sys
    ad = ShadowCoreAdapter(sys.executable)
    ad._version_argv = lambda: [sys.executable, "-c",
        "import sys;sys.stdout.buffer.write("
        "bytes([0xa1,0xa2,0xff])+b' v1')"]
    v = ad.version()
    assert isinstance(v, str) and v          # decoded with replacement


def test_env_path_extra_recorded(tmp_path=None):
    """add_path_extra prepends PATH and is recorded for the manifest."""
    import os
    ad = ShadowCoreAdapter("x.exe")
    assert ad.child_env() is None
    ad.add_path_extra([r"C:	oolchainin"])
    env = ad.child_env()
    assert env["PATH"].split(os.pathsep)[0] == r"C:	oolchainin"
    assert ad.env_path_extra == [r"C:	oolchainin"]
