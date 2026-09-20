#!/usr/bin/env bash
# Smoke test: ShadowCore v2 (Rust) mixed inbound (SOCKS5 + HTTP CONNECT) -> direct.
# Dynamic ports avoid clashing with stale servers. ASCII only, `-u` + pipefail
# but no `-e` so a failing check reports instead of aborting mid-cleanup.
set -uo pipefail
cd "$(dirname "$0")/.."
TMP=$(mktemp -d)
cleanup() { kill ${SC_PID:-} ${HTTP_PID:-} 2>/dev/null; rm -rf "$TMP"; }
trap cleanup EXIT

freeport() { python3 -c 'import socket;s=socket.socket();s.bind(("127.0.0.1",0));print(s.getsockname()[1]);s.close()'; }
wait_port() {
  for _ in $(seq 1 60); do
    python3 -c 'import socket,sys;s=socket.socket();sys.exit(0 if s.connect_ex(("127.0.0.1",int(sys.argv[1])))==0 else 1)' "$1" && return 0
    sleep 0.1
  done
  return 1
}
ORIGIN_PORT=$(freeport)
SC_PORT=$(freeport)

echo "[smoke] cargo build"
cargo build --release --quiet || { echo "BUILD FAIL"; exit 1; }
BIN=target/release/shadowcore

echo "[smoke] start origin http server :$ORIGIN_PORT"
mkdir -p "$TMP/www"; echo "SHADOWCORE_OK" > "$TMP/www/index.html"
( cd "$TMP/www" && exec python3 -m http.server "$ORIGIN_PORT" >/dev/null 2>&1 ) & HTTP_PID=$!
wait_port "$ORIGIN_PORT" || { echo "  FAIL: origin did not start"; exit 1; }

echo "[smoke] start shadowcore :$SC_PORT (direct)"
printf 'listen=127.0.0.1:%s\nserver=direct\n' "$SC_PORT" > "$TMP/config.txt"
"$BIN" -config "$TMP/config.txt" >"$TMP/sc.log" 2>&1 & SC_PID=$!
wait_port "$SC_PORT" || { echo "  FAIL: shadowcore did not start"; cat "$TMP/sc.log"; exit 1; }

fail=0
echo "[smoke] SOCKS5 -> origin"
r1=$(curl -sS --max-time 5 --socks5-hostname "127.0.0.1:$SC_PORT" "http://127.0.0.1:$ORIGIN_PORT/" 2>&1)
[ "$r1" = "SHADOWCORE_OK" ] && echo "  PASS: $r1" || { echo "  FAIL: $r1"; fail=1; }

# Pipelined: CONNECT + request body in one segment. Regression guard for the
# F1 over-read bug where a buffered reader dropped the early bytes.
echo "[smoke] HTTP CONNECT (pipelined) -> origin"
r2=$(SC_PORT="$SC_PORT" ORIGIN_PORT="$ORIGIN_PORT" python3 - <<'PY'
import os, socket
s = socket.create_connection(("127.0.0.1", int(os.environ["SC_PORT"])), 5)
s.sendall(b"CONNECT 127.0.0.1:%d HTTP/1.1\r\nHost: x\r\n\r\nGET / HTTP/1.1\r\nHost: x\r\nConnection: close\r\n\r\n" % int(os.environ["ORIGIN_PORT"]))
data = b""
while True:
    b = s.recv(4096)
    if not b: break
    data += b
ok = b"200" in data and b"SHADOWCORE_OK" in data
print("SHADOWCORE_OK" if ok else "FAIL:" + data[:80].decode(errors="replace"))
PY
)
[ "$r2" = "SHADOWCORE_OK" ] && echo "  PASS: $r2" || { echo "  FAIL: $r2"; fail=1; }

echo "[smoke] cargo test"
cargo test --quiet >"$TMP/test.log" 2>&1 && echo "  PASS: cargo test" || { echo "  FAIL: cargo test"; cat "$TMP/test.log"; fail=1; }

[ $fail -eq 0 ] && echo "[smoke] ALL PASS" || echo "[smoke] FAILURES"
exit $fail
