#!/usr/bin/env bash
# U1 interop: does the Shadowsocks AEAD wire format interoperate with an
# implementation that is not this one?
#
# The server is Go (standard library only, no code shared with the kernel), so
# a pass means the salt, the HKDF subkey, the record boundaries and both nonce
# counters match what a different SS implementation expects.
#
# Three levels run:
#   - interops_with_the_go_shadowsocks_server: the framing directly
#   - ss_backend_reaches_the_go_server: through the Shadowsocks backend, so salt
#     generation and the address header are covered too
#   - the whole kernel: curl -> SOCKS5 inbound -> Shadowsocks backend -> Go node
#     (relay mode) -> an HTTP origin, asserted on the response body
set -uo pipefail
cd "$(dirname "$0")/.."

TMP=$(mktemp -d)
BIN="$TMP/ss_server"
cleanup() {
  kill ${SRV:-} ${RELAY:-} ${SC:-} ${HTTP:-} 2>/dev/null
  rm -rf "$TMP"
}
trap cleanup EXIT

freeport() { python3 -c 'import socket;s=socket.socket();s.bind(("127.0.0.1",0));print(s.getsockname()[1]);s.close()'; }
wait_port() {
  for _ in $(seq 1 60); do
    python3 -c 'import socket,sys;s=socket.socket();sys.exit(0 if s.connect_ex(("127.0.0.1",int(sys.argv[1])))==0 else 1)' "$1" && return 0
    sleep 0.1
  done
  return 1
}

echo "[interop] build the Go server"
( cd scripts/interop && go build -o "$BIN" . ) || { echo "  FAIL: go build"; exit 1; }

PORT=$(freeport)
"$BIN" "$PORT" >"$TMP/server.log" 2>&1 & SRV=$!
wait_port "$PORT" || { echo "  FAIL: server did not start"; exit 1; }

echo "[interop] Rust client <-> Go server (framing and backend) on 127.0.0.1:$PORT"
# A filter matching both test names; cargo's exit status decides the result,
# because grepping its output would report success on a failing run.
LOG="$TMP/test.log"
if ! SHADOWCORE_SS_INTEROP="127.0.0.1:$PORT" cargo test --quiet the_go -- --ignored --nocapture >"$LOG" 2>&1; then
  echo "[interop] FAIL"
  cat "$LOG"
  cat "$TMP/server.log"
  exit 1
fi
grep -E '^test result' "$LOG" | sed 's/^/  /' || true
echo "[interop] PASS - the Go server decrypted and re-encrypted our records"
grep -E 'target|echoed' "$TMP/server.log" | sed 's/^/  server: /' || true

# ---- the whole kernel, over SS ---------------------------------------------
echo "[interop] full path: curl -> SOCKS5 -> shadowcore -> SS AEAD -> Go node -> origin"
cargo build --quiet || { echo "  FAIL: cargo build"; exit 1; }
ORIGIN=$(freeport)
mkdir -p "$TMP/www"; echo "SHADOWCORE_SS_OK" > "$TMP/www/index.html"
( cd "$TMP/www" && exec python3 -m http.server "$ORIGIN" >/dev/null 2>&1 ) & HTTP=$!
wait_port "$ORIGIN" || { echo "  FAIL: origin did not start"; exit 1; }

RELAY=$(freeport)
"$BIN" -relay "$RELAY" >"$TMP/relay.log" 2>&1 & RELAY_PID=$!
wait_port "$RELAY" || { echo "  FAIL: relay did not start"; exit 1; }

SCPORT=$(freeport)
printf 'listen=127.0.0.1:%s\nserver=Shadowsocks,127.0.0.1,%s,shadowcore-interop,aes-256-gcm\n' \
  "$SCPORT" "$RELAY" > "$TMP/sc.txt"
target/debug/shadowcore -config "$TMP/sc.txt" >"$TMP/sc.log" 2>&1 & SC=$!
wait_port "$SCPORT" || { echo "  FAIL: shadowcore did not start"; cat "$TMP/sc.log"; exit 1; }

BODY=$(curl -sS --max-time 10 --socks5-hostname "127.0.0.1:$SCPORT" "http://127.0.0.1:$ORIGIN/" 2>&1)
if [ "$BODY" = "SHADOWCORE_SS_OK" ]; then
  echo "[interop] PASS - the origin's response came back through the SS tunnel"
  grep -E 'relay' "$TMP/relay.log" | sed 's/^/  server: /' || true
else
  echo "[interop] FAIL: got '$BODY'"
  echo "  --- shadowcore ---"; cat "$TMP/sc.log"
  echo "  --- relay ---"; cat "$TMP/relay.log"
  exit 1
fi
