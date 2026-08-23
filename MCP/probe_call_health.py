"""Call server_health tool end-to-end"""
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
    with urllib.request.urlopen(req, timeout=30) as resp:
        sid = resp.headers.get("Mcp-Session-Id")
        raw = resp.read().decode("utf-8")
    if not raw.strip():
        return None, sid
    try:
        return json.loads(raw), sid
    except json.JSONDecodeError:
        return raw, sid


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
post({"jsonrpc": "2.0", "method": "notifications/initialized"}, sid)

# tools/call server_health
res, _ = post(
    {
        "jsonrpc": "2.0",
        "id": 2,
        "method": "tools/call",
        "params": {"name": "server_health", "arguments": {}},
    },
    sid,
)
print("== tools/call server_health ==")
print(json.dumps(res, indent=2)[:1500])
