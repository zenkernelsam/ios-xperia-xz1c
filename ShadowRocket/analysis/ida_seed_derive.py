"""One-off: ask the running IDA MCP server what the mKCP seed derivation is.

`-[DLWMkcpCrypt initWithSeed:]` calls `sub_1002EA1FC(seed, len, out32)` before it builds an AEAD
context. The decompiled corpus does not have that function's body, so this asks the server that does.
"""
import json
import sys
import urllib.request

URL = "http://127.0.0.1:13337/mcp"
TARGET = sys.argv[1] if len(sys.argv) > 1 else "0x1002EA1FC"


def post(body: dict, sid: str | None = None):
    data = json.dumps(body).encode("utf-8")
    headers = {
        "Content-Type": "application/json",
        "Accept": "application/json, text/event-stream",
    }
    if sid:
        headers["Mcp-Session-Id"] = sid
    req = urllib.request.Request(URL, data=data, headers=headers, method="POST")
    with urllib.request.urlopen(req, timeout=90) as resp:
        return resp.headers.get("Mcp-Session-Id"), resp.read().decode("utf-8", "replace")


def parse(raw: str):
    for line in raw.splitlines():
        line = line.strip()
        if line.startswith("data:"):
            line = line[5:].strip()
        if line.startswith("{"):
            try:
                return json.loads(line)
            except json.JSONDecodeError:
                pass
    return raw


sid, _ = post(
    {
        "jsonrpc": "2.0",
        "id": 1,
        "method": "initialize",
        "params": {
            "protocolVersion": "2025-06-18",
            "capabilities": {},
            "clientInfo": {"name": "qoder-probe", "version": "1.0"},
        },
    }
)
post({"jsonrpc": "2.0", "method": "notifications/initialized"}, sid)

_, raw = post({"jsonrpc": "2.0", "id": 2, "method": "tools/list"}, sid)
tools = parse(raw).get("result", {}).get("tools", [])
for tool in tools:
    if tool.get("name") in ("decompile", "lookup_funcs"):
        print("==", tool["name"], json.dumps(tool.get("inputSchema", {}))[:300])

# Which binary is loaded, and is the address one of its functions?
for spelling in ({"query": TARGET}, {"address": TARGET}, {"name": TARGET}):
    _, raw = post(
        {"jsonrpc": "2.0", "id": 3, "method": "tools/call",
         "params": {"name": "lookup_funcs", "arguments": spelling}},
        sid,
    )
    text = json.dumps(parse(raw))[:400]
    print("\n-- lookup_funcs", spelling, "->", text)
    if "error" not in text:
        break

for spelling in ({"address": TARGET}, {"ea": TARGET}, {"addr": TARGET}):
    _, raw = post(
        {"jsonrpc": "2.0", "id": 4, "method": "tools/call",
         "params": {"name": "decompile", "arguments": spelling}},
        sid,
    )
    out = parse(raw)
    text = json.dumps(out)
    print("\n-- decompile", spelling, "->", text[:1500])
    if '"error"' not in text and "Unknown tool" not in text and "missing" not in text.lower():
        break
