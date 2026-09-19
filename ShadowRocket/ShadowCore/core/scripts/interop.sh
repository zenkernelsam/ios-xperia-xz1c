#!/usr/bin/env bash
# U1 interop: does the Shadowsocks AEAD wire format interoperate with an
# implementation that is not this one?
#
# The server is Go (no code shared with the kernel), so a pass means the salt,
# the HKDF subkey, the record boundaries and both nonce counters match what a
# different SS implementation expects. Two cipher families are covered, which
# also checks that the method dispatch picks the same primitive on both sides:
# aes-256-gcm (Go standard library) and chacha20-ietf-poly1305 (x/crypto).
#
# Three levels run per method:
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
  kill ${SRV:-} ${RELAY:-} ${SC:-} ${HTTP:-} ${TROJAN:-} ${TROJAN_RELAY:-} ${TSC_PID:-} 2>/dev/null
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
cargo build --quiet || { echo "  FAIL: cargo build"; exit 1; }

ORIGIN=$(freeport)
mkdir -p "$TMP/www"; echo "SHADOWCORE_SS_OK" > "$TMP/www/index.html"
( cd "$TMP/www" && exec python3 -m http.server "$ORIGIN" >/dev/null 2>&1 ) & HTTP=$!
wait_port "$ORIGIN" || { echo "  FAIL: origin did not start"; exit 1; }

fail=0
for METHOD in aes-256-gcm chacha20-ietf-poly1305; do
  echo "[interop] === $METHOD ==="

  # ---- 1+2: framing and backend, against the echo server -------------------
  PORT=$(freeport)
  "$BIN" -method "$METHOD" "$PORT" >"$TMP/server-$METHOD.log" 2>&1 & SRV=$!
  wait_port "$PORT" || { echo "  FAIL: server did not start"; fail=1; continue; }

  LOG="$TMP/test-$METHOD.log"
  # Two filters, chosen so this leaves out the tunnel test: that one needs the
  # relay node below, and against an echo node it would fail for the right
  # reason (the echo is not a relay).
  if SHADOWCORE_SS_INTEROP="127.0.0.1:$PORT" SHADOWCORE_SS_METHOD="$METHOD" \
     cargo test --quiet -- --ignored --nocapture \
       ss_backend_reaches_the_go_server interops_with_the_go_shadowsocks \
       >"$LOG" 2>&1; then
    grep -E '^test result' "$LOG" | sed 's/^/  /' || true
    echo "  PASS: framing + backend against the Go server"
    grep -E 'target|echoed' "$TMP/server-$METHOD.log" | sed 's/^/    server: /' || true
  else
    echo "  FAIL: framing + backend"
    cat "$LOG"
    cat "$TMP/server-$METHOD.log"
    fail=1
  fi
  kill $SRV 2>/dev/null; SRV=

  # ---- 3: the whole kernel over this cipher --------------------------------
  RELAY=$(freeport)
  "$BIN" -relay -method "$METHOD" "$RELAY" >"$TMP/relay-$METHOD.log" 2>&1 & RELAY_PID=$!
  wait_port "$RELAY" || { echo "  FAIL: relay did not start"; fail=1; continue; }

  SCPORT=$(freeport)
  printf 'listen=127.0.0.1:%s\nserver=Shadowsocks,127.0.0.1,%s,shadowcore-interop,%s\n' \
    "$SCPORT" "$RELAY" "$METHOD" > "$TMP/sc-$METHOD.txt"
  target/debug/shadowcore -config "$TMP/sc-$METHOD.txt" >"$TMP/sc-$METHOD.log" 2>&1 & SC=$!
  wait_port "$SCPORT" || { echo "  FAIL: shadowcore did not start"; cat "$TMP/sc-$METHOD.log"; fail=1; continue; }

  # The same node, driven by the assembled kernel in-process: TUN -> stack ->
  # F5 stream FSM -> SS AEAD -> Go node -> origin, asserted in the test.
  # host:port, not a bare port: the tests parse the address. Two tests: one
  # request end to end, then the same shape repeated, because a single response
  # going missing is what a flaky run looked like once.
  if SHADOWCORE_SS_INTEROP="127.0.0.1:$RELAY" SHADOWCORE_SS_METHOD="$METHOD" \
     SHADOWCORE_STRESS_ROUNDS="40" \
     cargo test --quiet -- --ignored --nocapture \
       the_tunnel_reaches stress_small_responses \
       >"$TMP/tunnel-$METHOD.log" 2>&1; then
    grep -E '^test result' "$TMP/tunnel-$METHOD.log" | sed 's/^/  /' || true
    echo "  PASS: the assembled kernel reached an origin through the Go node,"
    echo "        and 40 more requests arrived intact"
  else
    echo "  FAIL: the assembled kernel over SS"
    cat "$TMP/tunnel-$METHOD.log"
    fail=1
  fi

  BODY=$(curl -sS --max-time 10 --socks5-hostname "127.0.0.1:$SCPORT" "http://127.0.0.1:$ORIGIN/" 2>&1)
  if [ "$BODY" = "SHADOWCORE_SS_OK" ]; then
    echo "  PASS: curl -> SOCKS5 -> SS AEAD -> Go node -> origin"
    grep -E 'relay' "$TMP/relay-$METHOD.log" | sed 's/^/    server: /' || true
  else
    echo "  FAIL: full path returned '$BODY'"
    echo "    --- shadowcore ---"; cat "$TMP/sc-$METHOD.log"
    echo "    --- relay ---"; cat "$TMP/relay-$METHOD.log"
    fail=1
  fi
  kill $RELAY_PID $SC 2>/dev/null; RELAY_PID=; SC=
done

# ---- U2: the Trojan request framing ---------------------------------------
echo "[interop] === trojan ==="
TPORT=$(freeport)
"$BIN" -trojan "$TPORT" >"$TMP/trojan.log" 2>&1 & TROJAN=$!
if wait_port "$TPORT"; then
  if SHADOWCORE_TROJAN_INTEROP="127.0.0.1:$TPORT" \
     cargo test --quiet trojan_backend_reaches -- --ignored --nocapture \
       >"$TMP/trojan-test.log" 2>&1; then
    grep -E '^test result' "$TMP/trojan-test.log" | sed 's/^/  /' || true
    echo "  PASS: Trojan framing against the Go node"
    grep -E 'trojan target' "$TMP/trojan.log" | sed 's/^/    node: /' || true
  else
    echo "  FAIL: Trojan framing"
    cat "$TMP/trojan-test.log" "$TMP/trojan.log"
    fail=1
  fi
else
  echo "  FAIL: trojan node did not start"
  fail=1
fi
kill $TROJAN 2>/dev/null; TROJAN=

# The same request through the whole kernel: the config names Trojan, so the
# registry builds it and the relay drives it.
TRELAY=$(freeport)
"$BIN" -trojan -relay "$TRELAY" >"$TMP/trojan-relay.log" 2>&1 & TROJAN_RELAY=$!
if wait_port "$TRELAY"; then
  TSC=$(freeport)
  printf 'listen=127.0.0.1:%s\nserver=Trojan,127.0.0.1,%s,shadowcore-trojan\n' \
    "$TSC" "$TRELAY" > "$TMP/trojan-sc.txt"
  target/debug/shadowcore -config "$TMP/trojan-sc.txt" >"$TMP/trojan-sc.log" 2>&1 & TSC_PID=$!
  if wait_port "$TSC"; then
    TBODY=$(curl -sS --max-time 10 --socks5-hostname "127.0.0.1:$TSC" "http://127.0.0.1:$ORIGIN/" 2>&1)
    if [ "$TBODY" = "SHADOWCORE_SS_OK" ]; then
      echo "  PASS: curl -> SOCKS5 -> Trojan -> Go node -> origin"
      grep -E 'relay' "$TMP/trojan-relay.log" | sed 's/^/    node: /' || true
    else
      echo "  FAIL: Trojan full path returned '$TBODY'"
      cat "$TMP/trojan-sc.log" "$TMP/trojan-relay.log"
      fail=1
    fi
  else
    echo "  FAIL: shadowcore (trojan) did not start"; cat "$TMP/trojan-sc.log"; fail=1
  fi
  kill $TSC_PID 2>/dev/null; TSC_PID=
else
  echo "  FAIL: trojan relay did not start"; fail=1
fi
kill $TROJAN_RELAY 2>/dev/null; TROJAN_RELAY=

if [ $fail -eq 0 ]; then
  echo "[interop] ALL PASS"
else
  echo "[interop] FAILURES"
fi
exit $fail
