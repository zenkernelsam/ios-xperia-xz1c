#!/usr/bin/env python3
"""Minimal JSON-RPC client for the local ida-pro-mcp Streamable-HTTP server.

Enables unattended / background driving of IDA analysis (the "do not stop"
workflow). Talks to http://127.0.0.1:13337/mcp ; handles initialize + session id.
"""
import json
import os
import sys
import time
import urllib.request
import itertools

BASE = os.environ.get("IDA_MCP_URL", "http://127.0.0.1:13337")
ENDPOINT = BASE + "/mcp"
_PROTO = "2025-06-18"
_session = {"id": None}
_idc = itertools.count(1)


def _post(payload, session=None):
    data = json.dumps(payload).encode("utf-8")
    req = urllib.request.Request(ENDPOINT, data=data, method="POST")
    req.add_header("Content-Type", "application/json")
    req.add_header("Accept", "application/json, text/event-stream")
    if session:
        req.add_header("Mcp-Session-Id", session)
    with urllib.request.urlopen(req, timeout=1800) as resp:
        sid = resp.headers.get("Mcp-Session-Id")
        raw = resp.read().decode("utf-8", "replace")
    # Streamable HTTP may return SSE framing; extract last JSON object.
    obj = _parse_body(raw)
    return obj, sid, raw


def _parse_body(raw):
    raw = raw.strip()
    if not raw:
        return None
    if raw.startswith("{"):
        return json.loads(raw)
    # SSE: lines like 'data: {...}'
    last = None
    for line in raw.splitlines():
        line = line.strip()
        if line.startswith("data:"):
            last = line[5:].strip()
    return json.loads(last) if last else None


def initialize():
    if _session["id"]:
        return _session["id"]
    payload = {
        "jsonrpc": "2.0",
        "id": next(_idc),
        "method": "initialize",
        "params": {
            "protocolVersion": _PROTO,
            "capabilities": {},
            "clientInfo": {"name": "shadow-analysis", "version": "1.0"},
        },
    }
    obj, sid, _raw = _post(payload)
    if sid:
        _session["id"] = sid
    # send initialized notification (best-effort)
    try:
        _post({"jsonrpc": "2.0", "method": "notifications/initialized"}, _session["id"])
    except Exception:
        pass
    return _session["id"]


def call_tool(name, arguments=None):
    initialize()
    payload = {
        "jsonrpc": "2.0",
        "id": next(_idc),
        "method": "tools/call",
        "params": {"name": name, "arguments": arguments or {}},
    }
    obj, _sid, raw = _post(payload, _session["id"])
    if obj is None:
        return {"error": "empty response", "raw": raw[:500]}
    if "error" in obj:
        return {"error": obj["error"]}
    res = obj.get("result", obj)
    sc = res.get("structuredContent")
    return sc if sc is not None else res


def wait_ready(timeout=3600, require_strings=False, poll=5, verbose=True):
    """Block until IDA finished auto-analysis (auto_analysis_ready==True).

    Guards against running bulk decompile against a half-loaded / freshly
    regenerated IDB (which yields partial results that then get frozen by
    skip-if-exists).  Raises TimeoutError on timeout.
    """
    t0 = time.time()
    last = None
    while time.time() - t0 < timeout:
        try:
            h = call_tool("server_health")
            last = h
            ok = h.get("auto_analysis_ready") is True
            if require_strings:
                ok = ok and h.get("strings_cache_ready") is True
            if ok:
                if verbose:
                    print(f"[wait_ready] ready after {int(time.time()-t0)}s: "
                          f"auto={h.get('auto_analysis_ready')} strings={h.get('strings_cache_ready')}")
                return h
        except Exception as e:  # server busy / idb loading
            last = {"err": str(e)}
        time.sleep(poll)
    raise TimeoutError(f"IDA not ready after {timeout}s: {last}")


if __name__ == "__main__":
    if len(sys.argv) >= 2 and sys.argv[1] == "health":
        print(json.dumps(call_tool("server_health"), ensure_ascii=False))
    elif len(sys.argv) >= 3:
        args = json.loads(sys.argv[3]) if len(sys.argv) > 3 else {}
        print(json.dumps(call_tool(sys.argv[2], args), ensure_ascii=False))
    else:
        print("usage: idamcp_client.py health | <tool> <json-args>")
