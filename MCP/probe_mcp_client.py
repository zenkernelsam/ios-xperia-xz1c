"""Complete MCP streamable-HTTP client probe for ida-pro-mcp"""
import json
import urllib.request

URL = "http://127.0.0.1:13337/mcp"


def post(body: dict, session_id: str | None = None) -> tuple[dict, str | None]:
    data = json.dumps(body).encode("utf-8")
    headers = {
        "Content-Type": "application/json",
        "Accept": "application/json, text/event-stream",
    }
    if session_id:
        headers["Mcp-Session-Id"] = session_id
    req = urllib.request.Request(URL, data=data, headers=headers, method="POST")
    with urllib.request.urlopen(req, timeout=20) as resp:
        sid = resp.headers.get("Mcp-Session-Id")
        raw = resp.read().decode("utf-8")
    if not raw.strip():
        return None, sid
    try:
        return json.loads(raw), sid
    except json.JSONDecodeError:
        print(f"[non-json response] {raw[:400]!r}")
        return raw, sid


# 1. initialize
res, sid = post(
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
print("== initialize ==")
print(json.dumps(res, indent=2)[:600])
print("session_id:", sid)

# 2. notifications/initialized
r = post({"jsonrpc": "2.0", "method": "notifications/initialized"}, sid)
print(f"\n== notifications/initialized: sent (response={r})")

# 3. tools/list
res, _ = post({"jsonrpc": "2.0", "id": 2, "method": "tools/list"}, sid)
if res is None:
    print("tools/list returned empty")
    raise SystemExit(1)
tools = res.get("result", {}).get("tools", [])
print(f"\n== tools/list: {len(tools)} tools ==")
names = [t.get("name") for t in tools]
print("first 15:", names[:15])
print("last 5:", names[-5:])
