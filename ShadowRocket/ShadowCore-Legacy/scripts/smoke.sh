#!/usr/bin/env bash
# Smoke test: ShadowCore mixed inbound (SOCKS5 + HTTP CONNECT) -> direct backend.
# Uses dynamic ports to avoid clashing with stale servers.
set -uo pipefail
cd "$(dirname "$0")/.."
TMP=$(mktemp -d)
cleanup() { kill ${SC_PID:-} ${HTTP_PID:-} 2>/dev/null; rm -rf "$TMP"; }
trap cleanup EXIT

freeport() { python3 -c 'import socket;s=socket.socket();s.bind(("127.0.0.1",0));print(s.getsockname()[1]);s.close()'; }
ORIGIN_PORT=$(freeport)
SC_PORT=$(freeport)

echo "[smoke] build"
go build -o "$TMP/shadowcore" ./cmd/shadowcore || { echo "BUILD FAIL"; exit 1; }

echo "[smoke] start origin http server :$ORIGIN_PORT"
mkdir -p "$TMP/www"; echo "SHADOWCORE_OK" > "$TMP/www/index.html"
( cd "$TMP/www" && python3 -m http.server "$ORIGIN_PORT" >/dev/null 2>&1 ) & HTTP_PID=$!

cat > "$TMP/config.json" <<EOF
{"inbounds":[{"type":"mixed","listen":"127.0.0.1","port":$SC_PORT}],
 "servers":[{"type":"direct"}]}
EOF
echo "[smoke] start shadowcore :$SC_PORT (direct)"
"$TMP/shadowcore" -config "$TMP/config.json" >"$TMP/sc.log" 2>&1 & SC_PID=$!
sleep 1

fail=0
echo "[smoke] SOCKS5 -> origin"
r1=$(curl -sS --max-time 5 --socks5-hostname "127.0.0.1:$SC_PORT" "http://127.0.0.1:$ORIGIN_PORT/" 2>&1)
[ "$r1" = "SHADOWCORE_OK" ] && echo "  PASS: $r1" || { echo "  FAIL: $r1"; fail=1; }

echo "[smoke] HTTP CONNECT -> origin"
r2=$(SC_PORT="$SC_PORT" ORIGIN_PORT="$ORIGIN_PORT" python3 - <<'PY'
import os, socket
s = socket.create_connection(("127.0.0.1", int(os.environ["SC_PORT"])), 5)
s.sendall(b"CONNECT 127.0.0.1:%d HTTP/1.1\r\nHost: x\r\n\r\n" % int(os.environ["ORIGIN_PORT"]))
resp = s.recv(200)
if b"200" not in resp:
    print("FAIL:" + resp[:60].decode(errors="replace")); raise SystemExit
s.sendall(b"GET / HTTP/1.1\r\nHost: x\r\nConnection: close\r\n\r\n")
data = b""
while True:
    b = s.recv(4096)
    if not b: break
    data += b
print("SHADOWCORE_OK" if b"SHADOWCORE_OK" in data else "FAIL:" + data[:60].decode(errors="replace"))
PY
)
[ "$r2" = "SHADOWCORE_OK" ] && echo "  PASS: $r2" || { echo "  FAIL: $r2"; fail=1; }

echo "[smoke] run go unit tests"
go test ./... >"$TMP/test.log" 2>&1 && echo "  PASS: go test" || { echo "  FAIL: go test"; cat "$TMP/test.log"; fail=1; }

[ $fail -eq 0 ] && echo "[smoke] ALL PASS" || echo "[smoke] FAILURES"
exit $fail
