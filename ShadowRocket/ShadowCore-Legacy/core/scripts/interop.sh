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
  kill ${SRV:-} ${RELAY:-} ${SC:-} ${HTTP:-} ${TROJAN:-} ${TROJAN_RELAY:-} ${TSC_PID:-} ${TROJAN_TLS:-} ${TTLS_PID:-} ${TTLS_RELAY:-} ${XRPID:-} ${DNSPID:-} ${DOTPID:-} ${DOQPID:-} ${HTTP2:-} ${OVERRIDE_PID:-} 2>/dev/null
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

# The load is printed because it is the one thing that makes this gate lie. The
# full-path checks below drive curl with a timeout, and a box that is running somebody
# else's benchmark can miss it - which happened twice, and both times the honest reading
# was "the measurement was taken in a bad window", not "the kernel broke". The timeout
# is deliberately generous for the same reason: a transient window should cost a slower
# pass, not a spurious failure that sends the next reader hunting for a bug.
echo "[interop] load: $(uptime | sed 's/.*averages: //')"
echo "[interop] build the Go server"
( cd scripts/interop && go build -o "$BIN" . ) || { echo "  FAIL: go build"; exit 1; }
cargo build --quiet || { echo "  FAIL: cargo build"; exit 1; }

ORIGIN=$(freeport)
mkdir -p "$TMP/www"; echo "SHADOWCORE_SS_OK" > "$TMP/www/index.html"
# The origin's own log is kept: one line per request is what lets the override segment below say
# "the origin that was *asked for* was not touched" rather than only asserting a body.
( cd "$TMP/www" && exec python3 -m http.server "$ORIGIN" >"$TMP/origin1.log" 2>&1 ) & HTTP=$!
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

  BODY=$(curl -sS --max-time 30 --socks5-hostname "127.0.0.1:$SCPORT" "http://127.0.0.1:$ORIGIN/" 2>&1)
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

# ---- U2/F9: the exit's -origin override -----------------------------------
#
# Its own segment because the check that means something is a *negative*: the request names one origin
# and the node is told to dial another. Both serve the same marker, so the response body proves
# nothing here - what proves the override is that the second origin's log gained a hit while the
# first one's did not move.
#
# It exists for the TUN benchmark: a client inside a tunnel reaches the exit with a name (ShadowCore
# turns the fake address back into one) or with the fake address itself (Xray, sing-box), and neither
# can be resolved from outside the tunnel, so the exit has to be told where the origin is.
echo "[interop] === origin override ==="
ORIGIN2=$(freeport)
mkdir -p "$TMP/www2"; echo "SHADOWCORE_SS_OK" > "$TMP/www2/index.html"
( cd "$TMP/www2" && exec python3 -m http.server "$ORIGIN2" >"$TMP/origin2.log" 2>&1 ) & HTTP2=$!
if ! wait_port "$ORIGIN2"; then echo "  FAIL: the second origin did not start"; fail=1; fi

OVERRIDE=$(freeport)
"$BIN" -relay -origin "127.0.0.1:$ORIGIN2" -method aes-256-gcm "$OVERRIDE" >"$TMP/override.log" 2>&1 & OVERRIDE_PID=$!
if ! wait_port "$OVERRIDE"; then echo "  FAIL: the override node did not start"; cat "$TMP/override.log"; fail=1; fi

if [ "$fail" = 0 ]; then
  OVSC=$(freeport)
  printf 'listen=127.0.0.1:%s\nserver=Shadowsocks,127.0.0.1,%s,shadowcore-interop,aes-256-gcm\n' \
    "$OVSC" "$OVERRIDE" > "$TMP/sc-override.txt"
  target/debug/shadowcore -config "$TMP/sc-override.txt" >"$TMP/sc-override.log" 2>&1 & SC=$!
  if wait_port "$OVSC"; then
    BEFORE1=$(wc -l < "$TMP/origin1.log" | tr -d ' ')
    BODY=$(curl -sS --max-time 30 --socks5-hostname "127.0.0.1:$OVSC" "http://127.0.0.1:$ORIGIN/" 2>&1)
    AFTER1=$(wc -l < "$TMP/origin1.log" | tr -d ' ')
    HIT2=$(grep -c 'GET /' "$TMP/origin2.log" 2>/dev/null || true)
    if [ "$BODY" = "SHADOWCORE_SS_OK" ] && [ "$BEFORE1" = "$AFTER1" ] && [ "${HIT2:-0}" -ge 1 ]; then
      echo "  PASS: the node dialled the origin it was told to, not the one it was asked for"
      echo "        asked 127.0.0.1:$ORIGIN (hits $BEFORE1 -> $AFTER1), dialled 127.0.0.1:$ORIGIN2 (hits $HIT2)"
      grep -E 'asked for|dialling' "$TMP/override.log" | sed 's/^/    node: /' || true
    else
      echo "  FAIL: the override was not proven (body '$BODY'; origin1 $BEFORE1 -> $AFTER1; origin2 hits ${HIT2:-0})"
      cat "$TMP/override.log" "$TMP/origin2.log"
      fail=1
    fi
  else
    echo "  FAIL: shadowcore did not start for the override segment"
    cat "$TMP/sc-override.log"
    fail=1
  fi
fi
kill $OVERRIDE_PID $SC $HTTP2 2>/dev/null; OVERRIDE_PID=; SC=; HTTP2=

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
    TBODY=$(curl -sS --max-time 30 --socks5-hostname "127.0.0.1:$TSC" "http://127.0.0.1:$ORIGIN/" 2>&1)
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

# ---- U2: the same request inside TLS, with the node's certificate pinned ----
echo "[interop] === trojan over TLS ==="
TTLS=$(freeport)
TDER="$TMP/trojan.der"
"$BIN" -trojan -tls-cert "$TDER" "$TTLS" >"$TMP/trojan-tls.log" 2>&1 & TROJAN_TLS=$!
if wait_port "$TTLS"; then
  if [ -s "$TDER" ]; then
    if SHADOWCORE_TROJAN_TLS_INTEROP="127.0.0.1:$TTLS" SHADOWCORE_TROJAN_TLS_CERT="$TDER" \
       cargo test --quiet trojan_over_tls_reaches -- --ignored --nocapture \
         >"$TMP/trojan-tls-test.log" 2>&1; then
      grep -E '^test result' "$TMP/trojan-tls-test.log" | sed 's/^/  /' || true
      echo "  PASS: Trojan over TLS with a pinned certificate"
    else
      echo "  FAIL: Trojan over TLS"
      cat "$TMP/trojan-tls-test.log" "$TMP/trojan-tls.log"
      fail=1
    fi

    # And through the kernel, so the config plumbing for tls/sni/cert is
    # exercised rather than only the backend. A *relay* node, and its own
    # certificate to pin: the echo node above would echo the request back.
    TDER2="$TMP/trojan-relay.der"
    TTLSR=$(freeport)
    "$BIN" -trojan -relay -tls-cert "$TDER2" "$TTLSR" >"$TMP/trojan-tls-relay.log" 2>&1 & TTLS_RELAY=$!
    if wait_port "$TTLSR" && [ -s "$TDER2" ]; then
      TTLSC=$(freeport)
      printf 'listen=127.0.0.1:%s\nserver=Trojan,127.0.0.1,%s,shadowcore-trojan,,,tls\nsni=shadowcore.test\ncert=%s\n' \
        "$TTLSC" "$TTLSR" "$TDER2" > "$TMP/trojan-tls-sc.txt"
      target/debug/shadowcore -config "$TMP/trojan-tls-sc.txt" >"$TMP/trojan-tls-sc.log" 2>&1 & TTLS_PID=$!
      if wait_port "$TTLSC"; then
        # The inbound relay is one thread per direction, and a TLS session owns
        # both: a blocking read in one thread would hold the session while the
        # other waited to write. The relay therefore hands such a backend to the
        # poll loop, which interleaves the directions on one thread. This is the
        # assertion that the whole chain - SOCKS5 in, TLS out, pinned cert -
        # carries a body, not just a handshake.
        TLBODY=$(curl -sS --max-time 30 --socks5-hostname "127.0.0.1:$TTLSC" "http://127.0.0.1:$ORIGIN/" 2>&1)
        if [ "$TLBODY" = "SHADOWCORE_SS_OK" ]; then
          echo "  PASS: curl -> SOCKS5 -> Trojan over TLS -> Go node -> origin"
        else
          echo "  FAIL: Trojan-over-TLS full path returned '$TLBODY'"
          cat "$TMP/trojan-tls-sc.log" "$TMP/trojan-tls-relay.log"
          fail=1
        fi
      else
        echo "  FAIL: shadowcore (trojan tls) did not start"; cat "$TMP/trojan-tls-sc.log"; fail=1
      fi
      kill $TTLS_PID 2>/dev/null; TTLS_PID=
    else
      echo "  FAIL: TLS relay node did not start"
      cat "$TMP/trojan-tls-relay.log"
      fail=1
    fi
    kill $TTLS_RELAY 2>/dev/null; TTLS_RELAY=
  else
    echo "  FAIL: the node did not write its certificate"
    cat "$TMP/trojan-tls.log"
    fail=1
  fi
else
  echo "  FAIL: TLS trojan node did not start"
  fail=1
fi
kill $TROJAN_TLS 2>/dev/null; TROJAN_TLS=

# ---- U2: VMess and VLESS, against an implementation this project did not write ----
#
# The peer here is Xray rather than the Go node above, and that is deliberate.
# These two protocols carry their own crypto, so a server written from the same
# notes as the client would agree with a shared misunderstanding and prove
# nothing. Xray is a production implementation nobody here wrote, which makes a
# body arriving through it evidence about the wire format rather than evidence
# that our own notes are self-consistent.
#
# It is a peer, not a dependency: nothing under core/ links or imports it. If it
# is not installed the section says so out loud, because a silent pass would read
# as a verified protocol.
echo "[interop] === vmess / vless (peer: Xray) ==="
if command -v xray >/dev/null; then
  UUID="de305d54-75b4-431b-adb2-eb6b9e546014"
  for PROTO in vless vmess; do
    NPORT=$(freeport)
    if [ "$PROTO" = "vless" ]; then
      SETTINGS="{\"clients\":[{\"id\":\"$UUID\"}],\"decryption\":\"none\"}"
      ENVVAR=SHADOWCORE_VLESS_INTEROP
      FILTER=vless_carries
    else
      SETTINGS="{\"clients\":[{\"id\":\"$UUID\",\"alterId\":0}]}"
      ENVVAR=SHADOWCORE_VMESS_INTEROP
      FILTER=vmess_carries
    fi
    printf '{"log":{"loglevel":"warning"},"inbounds":[{"listen":"127.0.0.1","port":%s,"protocol":"%s","settings":%s}],"outbounds":[{"protocol":"freedom"}]}\n' \
      "$NPORT" "$PROTO" "$SETTINGS" > "$TMP/xr-$PROTO.json"
    xray -c "$TMP/xr-$PROTO.json" >"$TMP/xr-$PROTO.log" 2>&1 & XRPID=$!
    if wait_port "$NPORT"; then
      # The node dials the origin through its own freedom outbound, so the test
      # drives one request up and reads the body back down - both directions, no
      # curl, and no shortcut around the framing.
      if env "$ENVVAR=127.0.0.1:$NPORT" SHADOWCORE_INTEROP_UUID="$UUID" \
             SHADOWCORE_INTEROP_TARGET="127.0.0.1:$ORIGIN" \
             cargo test --quiet -- --ignored --nocapture "$FILTER" \
               >"$TMP/$PROTO-test.log" 2>&1; then
        grep -E '^test result' "$TMP/$PROTO-test.log" | sed 's/^/  /' || true
        echo "  PASS: $PROTO carried a request up and a body back through Xray"
      else
        echo "  FAIL: $PROTO against Xray"
        cat "$TMP/$PROTO-test.log" "$TMP/xr-$PROTO.log"
        fail=1
      fi
    else
      echo "  FAIL: the xray $PROTO inbound did not start"
      tail -5 "$TMP/xr-$PROTO.log"
      fail=1
    fi
    kill $XRPID 2>/dev/null; XRPID=
  done
else
  echo "  SKIP: xray is not installed - VMess/VLESS interop is NOT verified"
fi

# ---- mKCP: the segment codec, against Xray's own code -----------------------
#
# Not a peer over a socket: the peer's *code*. `core/src/mkcp.rs` claims to write
# v2ray's segment format - `[conv u16 BE][cmd][opt]`, everything after it big endian,
# eighteen bytes of overhead - and its unit tests check that against bytes written by
# hand from Xray's source, which is one author reading one file twice.
# `core/scripts/mkcp-peer` imports `transport/internet/kcp` and answers with the
# peer's own `Serialize` and `ReadSegment`, so a layout mistake has to survive both.
echo "[interop] === mkcp segments (peer: Xray's own code) ==="
if command -v go >/dev/null; then
  # This script runs from `core` (it cd's to the repo's parent itself), so the peer is a relative path.
  if ( cd scripts/mkcp-peer && go build -o "$TMP/mkcp-peer" . ) >"$TMP/mkcp-build.log" 2>&1; then
    if env SHADOWCORE_MKCP_PEER="$TMP/mkcp-peer" \
           cargo test --quiet -- --ignored --nocapture the_peers_own_code \
             >"$TMP/mkcp-test.log" 2>&1; then
      grep -E '^test result' "$TMP/mkcp-test.log" | sed 's/^/  /' || true
      echo "  PASS: both implementations write the same segments, and each reads the other's"
    else
      echo "  FAIL: the mKCP segment codec against Xray's own"
      cat "$TMP/mkcp-test.log"
      fail=1
    fi
  else
    echo "  FAIL: the mkcp peer did not build"
    tail -5 "$TMP/mkcp-build.log"
    fail=1
  fi
else
  echo "  SKIP: go is not installed - the mKCP codec is NOT verified against the peer's code"
fi

# ---- mKCP, end to end (peer: Xray's own network=kcp inbound) ------------------
#
# The section above checks the segment codec against Xray's own `Serialize`/`ReadSegment`, and the
# reliable layer was ported from its source. What neither can say is whether the two *together*, over
# a real datagram socket, are a connection Xray answers - and that is the only claim that matters on
# a wire. Nothing here is shared with Xray: it is a node, not a library.
#
# The inbound is UDP, so `wait_port` (a TCP connect) cannot be used to tell whether it is up: the
# process being alive is what is checked here, and the test itself is what proves it is listening.
echo "[interop] === mkcp (peer: Xray) ==="
if command -v xray >/dev/null; then
  KPORT=$(freeport)
  KUUID="de305d54-75b4-431b-adb2-eb6b9e546014"
  printf '{"log":{"loglevel":"warning"},"inbounds":[{"listen":"127.0.0.1","port":%s,"protocol":"vless","settings":{"clients":[{"id":"%s"}],"decryption":"none"},"streamSettings":{"network":"kcp","kcpSettings":{"mtu":1350,"tti":50,"uplinkCapacity":5,"downlinkCapacity":20,"congestion":false,"readBufferSize":2,"writeBufferSize":2}}}],"outbounds":[{"protocol":"freedom"}]}\n' \
    "$KPORT" "$KUUID" > "$TMP/xr-kcp.json"
  xray -c "$TMP/xr-kcp.json" >"$TMP/xr-kcp.log" 2>&1 & XRPID=$!
  sleep 1
  if kill -0 $XRPID 2>/dev/null; then
    if env SHADOWCORE_MKCP_INTEROP=127.0.0.1:$KPORT SHADOWCORE_INTEROP_UUID="$KUUID" \
           SHADOWCORE_INTEROP_TARGET="127.0.0.1:$ORIGIN" \
           cargo test --quiet -- --ignored --nocapture mkcp_carries \
             >"$TMP/kcp-test.log" 2>&1; then
      grep -E '^test result' "$TMP/kcp-test.log" | sed 's/^/  /' || true
      echo "  PASS: two requests went up over mKCP and both bodies came back"
    else
      echo "  FAIL: mKCP against Xray"
      cat "$TMP/kcp-test.log" "$TMP/xr-kcp.log"
      fail=1
    fi
  else
    echo "  FAIL: the xray kcp inbound did not start"
    tail -5 "$TMP/xr-kcp.log"
    fail=1
  fi
  kill $XRPID 2>/dev/null; XRPID=
else
  echo "  SKIP: xray is not installed - mKCP interop is NOT verified"
fi

# ---- Snell, end to end (peer: sing-box's snell inbound) ----------------------
#
# `backend/snell.rs` speaks the record layer of `snell.rs`, and its unit tests drive a node written
# in this repository - which is one author reading the same notes twice. What settles whether two
# implementations of these records are the *same* records is a node nobody here wrote: sing-box's
# `snell` inbound. Nothing in this crate links or imports it; it is a peer, the way Xray is the peer
# for mKCP.
#
# Version 5 goes once per obfuscation mode - the plain records, the WebSocket upgrade and the TLS
# handshake. Version 6 goes once per mode of its own, the shaped `default` included, and those are
# the runs that matter most: in all three, both ends derive the same shaping from the psk alone, and
# nothing on the wire says what was derived, so only a peer can say the two derivations agree.
if command -v sing-box >/dev/null; then
  SPSK="shadowcore-interop"

  # One case: the inbound is a JSON template with `__PORT__`/`__PSK__` in it, `$3`/`$4` are the
  # version and v6 mode this side should speak, `$6` is the psk (the harness's own unless a case wants
  # a key that selects something particular), and `$1` is what the log line calls the run.
  run_snell_case() {
    SNAME=$1 SINBOUND=$2 SPROTO=$3 SV6=$4 SOBFS=$5 SKEY=${6:-$SPSK}
    echo "[interop] === snell $SNAME (peer: sing-box) ==="
    SPORT=$(freeport)
    printf '{"log":{"level":"error"},"inbounds":[%s],"outbounds":[{"type":"direct"}]}\n' \
      "$(printf '%s' "$SINBOUND" | sed "s/__PORT__/$SPORT/; s/__PSK__/$SKEY/")" \
      > "$TMP/sb-snell.json"
    sing-box run -c "$TMP/sb-snell.json" >"$TMP/sb-snell.log" 2>&1 & SBPID=$!
    # A TCP inbound, so a connect is what says it is up.
    if wait_port "$SPORT"; then
      if env SHADOWCORE_SNELL_INTEROP="127.0.0.1:$SPORT" SHADOWCORE_SNELL_PSK="$SKEY" \
             SHADOWCORE_SNELL_PROTO="$SPROTO" SHADOWCORE_SNELL_V6_MODE="$SV6" \
             SHADOWCORE_SNELL_OBFS="$SOBFS" \
             SHADOWCORE_INTEROP_MARK="SHADOWCORE_SS_OK" \
             SHADOWCORE_INTEROP_TARGET="127.0.0.1:$ORIGIN" \
             cargo test --quiet -- --ignored --nocapture snell_carries \
               >"$TMP/snell-test.log" 2>&1; then
        grep -E '^test result' "$TMP/snell-test.log" | sed 's/^/  /' || true
        echo "  PASS: two requests went up over Snell ($SNAME) and both bodies came back"
      else
        echo "  FAIL: Snell ($SNAME) against sing-box"
        cat "$TMP/snell-test.log" "$TMP/sb-snell.log"
        fail=1
      fi
    else
      echo "  FAIL: the sing-box snell inbound ($SNAME) did not start"
      tail -5 "$TMP/sb-snell.log"
      fail=1
    fi
    kill $SBPID 2>/dev/null; SBPID=
  }

  for SOBFS in none http tls; do
    run_snell_case "obfs $SOBFS" \
      "{\"type\":\"snell\",\"tag\":\"in\",\"listen\":\"127.0.0.1\",\"listen_port\":__PORT__,\"version\":5,\"psk\":\"__PSK__\",\"obfs_mode\":\"$SOBFS\"}" \
      5 "" "$SOBFS"
  done

  for SMODE in default unshaped unsafe-raw; do
    run_snell_case "v6 $SMODE" \
      "{\"type\":\"snell\",\"tag\":\"in\",\"listen\":\"127.0.0.1\",\"listen_port\":__PORT__,\"version\":6,\"psk\":\"__PSK__\",\"mode\":\"$SMODE\"}" \
      6 "$SMODE" none
  done

  # The shaped mode's *mix rule* is chosen by the psk: whether a connection gets mode 0, 1 or 2 is
  # derived from the key alone, so the harness's own key reaches one of the three and the other two
  # would go unverified. These two keys reach mode 1 and mode 2; mode 2 is the rule whose PRF was read
  # out of the engine (a label-3 draw under the mix namespace), so it is the one most worth a peer.
  for SKEY in shadowcore-mix-0 shadowcore-mix-8; do
    run_snell_case "v6 default $SKEY" \
      "{\"type\":\"snell\",\"tag\":\"in\",\"listen\":\"127.0.0.1\",\"listen_port\":__PORT__,\"version\":6,\"psk\":\"__PSK__\",\"mode\":\"default\"}" \
      6 default none "$SKEY"
  done
else
  echo "  SKIP: sing-box is not installed - Snell interop is NOT verified"
fi

# ---- GeoIP/ASN databases, and the reader MaxMind ships (peer: the engine's own files) ----
#
# `core/src/mmdb.rs` reads the MaxMind DB format itself, which is what `GEOIP` and `IP-ASN` are
# matched against. Its unit tests check that against databases it builds by hand, which is one author
# reading the specification twice. This hands the same addresses to the two databases the *app
# itself ships* - the engine's own `GeoLite2-Country.mmdb` and `GeoLite2-ASN.mmdb` - through
# `github.com/oschwald/maxminddb-golang`, and compares every answer. The filter is the two tests
# whose names say "databases": the reader one (address by address, with a sweep) and the rules one
# (which line a `GEOIP`/`IP-ASN` list decides on).
echo "[interop] === mmdb (peer: MaxMind's own reader) ==="
MMDB_DIR="../../unpacked/Payload/Shadowrocket.app/PlugIns/PacketTunnel.appex"
if [ -f "$MMDB_DIR/GeoLite2-Country.mmdb" ] && [ -f "$MMDB_DIR/GeoLite2-ASN.mmdb" ]; then
  if command -v go >/dev/null; then
    # This script runs from `core` (it cd's to the repo's parent itself), so the peer is a relative path.
    if ( cd scripts/mmdb-peer && go build -o "$TMP/mmdb-peer" . ) >"$TMP/mmdb-build.log" 2>&1; then
      if env SHADOWCORE_MMDB_DIR="$MMDB_DIR" SHADOWCORE_MMDB_PEER="$TMP/mmdb-peer" \
             cargo test --quiet -- --include-ignored databases >"$TMP/mmdb-test.log" 2>&1; then
        grep -E '^test result' "$TMP/mmdb-test.log" | sed 's/^/  /' || true
        echo "  PASS: every address read the same through the kernel and through MaxMind's own reader"
      else
        echo "  FAIL: the GeoIP databases against MaxMind's own reader"
        cat "$TMP/mmdb-test.log"
        fail=1
      fi
    else
      echo "  FAIL: the mmdb peer did not build"
      tail -5 "$TMP/mmdb-build.log"
      fail=1
    fi
  else
    echo "  SKIP: go is not installed - the databases are NOT verified against MaxMind's reader"
  fi
else
  echo "  SKIP: the app's two databases are not unpacked here"
fi

# ---- U5: mux, one connection for every flow (peer: Xray) ---------------------
#
# The mux session is the piece that has no way to check itself: two halves of this
# repository agreeing on a framing is exactly what a shared misunderstanding looks
# like. Xray is the peer here, and it is the implementation the shape was read out
# of - `common/mux` on the server, `common/mux/frame.go` for the layout.
#
# What this caught the first time it ran, and what the design now says because of
# it: a mux request carries **no address** in the protocol head (the node makes
# `v1.mux.cool` up from the command, so an address there is read as the first
# frame's metadata length - Xray answered `invalid metalen 666`), and a frame with
# nothing to say has **no payload section** (the option byte is what says one
# follows). Both are pinned by the test that runs here.
echo "[interop] === mux (peer: Xray) ==="
if command -v xray >/dev/null; then
  MUUID="de305d54-75b4-431b-adb2-eb6b9e546014"
  MPW="shadowcore-mux"
  # Both kinds, because what asks for a mux connection is *dialling the magic name*, and
  # that is the protocol's own business: VLESS says it with `command=Mux`, Trojan with a
  # CONNECT to the same name. One test, two heads - and if only one of them worked, the
  # difference would be exactly the thing under test.
  for MKIND in VLESS Vmess Trojan; do
    MPORT=$(freeport)
    if [ "$MKIND" = "VLESS" ]; then
      MSETTINGS="{\"clients\":[{\"id\":\"$MUUID\"}],\"decryption\":\"none\"}"
      MCRED="$MUUID"
    elif [ "$MKIND" = "Vmess" ]; then
      MSETTINGS="{\"clients\":[{\"id\":\"$MUUID\",\"alterId\":0}]}"
      MCRED="$MUUID"
    else
      MSETTINGS="{\"clients\":[{\"password\":\"$MPW\"}]}"
      MCRED="$MPW"
    fi
    printf '{"log":{"loglevel":"warning"},"inbounds":[{"listen":"127.0.0.1","port":%s,"protocol":"%s","settings":%s}],"outbounds":[{"protocol":"freedom"}]}\n' \
      "$MPORT" "$MKIND" "$MSETTINGS" > "$TMP/xr-mux.json"
    xray -c "$TMP/xr-mux.json" >"$TMP/xr-mux.log" 2>&1 & XRPID=$!
    if wait_port "$MPORT"; then
    # Two rounds inside the test: the second flow is the one that says the pool reused
    # the session instead of dialling again, which a one-flow test could not tell.
      if env SHADOWCORE_MUX_INTEROP=127.0.0.1:$MPORT SHADOWCORE_MUX_KIND="$MKIND" \
             SHADOWCORE_MUX_PASSWORD="$MCRED" SHADOWCORE_INTEROP_TARGET="127.0.0.1:$ORIGIN" \
             cargo test --quiet -- --ignored --nocapture mux_carries \
               >"$TMP/mux-test.log" 2>&1; then
        grep -E '^test result' "$TMP/mux-test.log" | sed 's/^/  /' || true
        echo "  PASS: two $MKIND flows were streams on one mux session, and the body came back"
      else
        echo "  FAIL: mux over $MKIND against Xray"
        cat "$TMP/mux-test.log" "$TMP/xr-mux.log"
        fail=1
      fi
    else
      echo "  FAIL: the xray $MKIND inbound did not start"
      tail -5 "$TMP/xr-mux.log"
      fail=1
    fi
    kill $XRPID 2>/dev/null; XRPID=
  done
else
  echo "  SKIP: xray is not installed - mux interop is NOT verified"
fi

# ---- U6: XUDP, datagrams in the mux frames (peer: Xray) ---------------------
#
# The last unverified piece of U6, and the same argument as the section above:
# our own reader agreeing with our own writer is what a shared misunderstanding
# looks like. Xray's `common/xudp` is where the layout came from, and its server is
# what has to turn a `New` frame with a global id into a UDP flow.
#
# The origin here is a UDP echo rather than the HTTP server: what is being checked
# is a datagram in each direction, and an echo is the smallest thing that can say
# one arrived. A rule sends the echo's own address to the proxy, so nothing has to
# be resolved on the far side - this is about the framing, not about DNS.
echo "[interop] === xudp (peer: Xray) ==="
if command -v xray >/dev/null; then
  XUUID="de305d54-75b4-431b-adb2-eb6b9e546014"
  XPORT=$(freeport)
  UPORT=$(freeport)
  python3 -c "
import socket
s = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
s.bind((\"127.0.0.1\", $UPORT))
while True:
    d, a = s.recvfrom(2048)
    s.sendto(b'pong', a)
" >"$TMP/udp-echo.log" 2>&1 & ECHOPID=$!
  printf '{"log":{"loglevel":"warning"},"inbounds":[{"listen":"127.0.0.1","port":%s,"protocol":"vless","settings":{"clients":[{"id":"%s"}],"decryption":"none"}}],"outbounds":[{"protocol":"freedom"}]}\n' \
    "$XPORT" "$XUUID" > "$TMP/xr-xudp.json"
  xray -c "$TMP/xr-xudp.json" >"$TMP/xr-xudp.log" 2>&1 & XRPID=$!
  if wait_port "$XPORT"; then
    if env SHADOWCORE_XUDP_INTEROP=127.0.0.1:$XPORT SHADOWCORE_INTEROP_UUID="$XUUID" \
           SHADOWCORE_XUDP_TARGET=127.0.0.1:$UPORT \
           cargo test --quiet -- --ignored --nocapture xudp_carries \
             >"$TMP/xudp-test.log" 2>&1; then
      grep -E '^test result' "$TMP/xudp-test.log" | sed 's/^/  /' || true
      echo "  PASS: a datagram went up in a XUDP frame and the echo came back"
    else
      echo "  FAIL: XUDP against Xray"
      cat "$TMP/xudp-test.log" "$TMP/xr-xudp.log"
      fail=1
    fi
  else
    echo "  FAIL: the xray vless inbound did not start"
    tail -5 "$TMP/xr-xudp.log"
    fail=1
  fi
  kill $XRPID $ECHOPID 2>/dev/null; XRPID= ECHOPID=
else
  echo "  SKIP: xray is not installed - XUDP interop is NOT verified"
fi

# ---- U2: the SOCKS5 outbound backend (peer: Xray) ---------------------------
#
# Here the kernel is a SOCKS5 *client* and Xray is the server, which is the
# other direction from every section above: what is being checked is not a
# protocol this repository implements but one it speaks to somebody else's
# implementation of.
#
# The inbound is given an account on purpose. A no-auth node would leave RFC
# 1929 unexercised, and a client that skipped the credential step would still
# pass; with a password set, that client is refused instead of quietly served.
# The body coming back is what says the greeting, the credential, the CONNECT
# and the reply were all the shape the standard describes.
echo "[interop] === socks5 (peer: Xray) ==="
if command -v xray >/dev/null; then
  SOCKS_USER="shadowcore"
  SOCKS_PASS="shadowcore-interop"
  SPORT=$(freeport)
  printf '{"log":{"loglevel":"warning"},"inbounds":[{"listen":"127.0.0.1","port":%s,"protocol":"socks","settings":{"auth":"password","accounts":[{"user":"%s","pass":"%s"}],"udp":false}}],"outbounds":[{"protocol":"freedom"}]}\n' \
    "$SPORT" "$SOCKS_USER" "$SOCKS_PASS" > "$TMP/xr-socks.json"
  xray -c "$TMP/xr-socks.json" >"$TMP/xr-socks.log" 2>&1 & XRPID=$!
  if wait_port "$SPORT"; then
    # The mark is the origin's own body, so the assertion is "the page came back" rather than "some
    # 200 did": the node dials the 127.0.0.1 address from the CONNECT request, so a request the
    # node merely accepted would not answer at all.
    if env SHADOWCORE_SOCKS5_INTEROP="127.0.0.1:$SPORT" \
           SHADOWCORE_SOCKS5_USER="$SOCKS_USER" SHADOWCORE_SOCKS5_PASSWORD="$SOCKS_PASS" \
           SHADOWCORE_INTEROP_MARK="SHADOWCORE_SS_OK" \
           SHADOWCORE_INTEROP_TARGET="127.0.0.1:$ORIGIN" \
           cargo test --quiet -- --ignored --nocapture a_socks5_node_reaches_the_origin \
             >"$TMP/socks5-test.log" 2>&1; then
      grep -E '^test result' "$TMP/socks5-test.log" | sed 's/^/  /' || true
      echo "  PASS: a request went up and a body came back through Xray's SOCKS5 inbound"
    else
      echo "  FAIL: SOCKS5 against Xray"
      cat "$TMP/socks5-test.log" "$TMP/xr-socks.log"
      fail=1
    fi
  else
    echo "  FAIL: the xray socks inbound did not start"
    tail -5 "$TMP/xr-socks.log"
    fail=1
  fi
  kill $XRPID 2>/dev/null; XRPID=
else
  echo "  SKIP: xray is not installed - SOCKS5 interop is NOT verified"
fi

# ---- U5: the WebSocket obfs (peer: Xray) -------------------------------------
#
# The peer is Xray's own WebSocket server, which checks two things this repository
# cannot check for itself: the upgrade (a client that got Sec-WebSocket-Accept wrong
# is refused here) and the masking of every frame a client sends (§5.3 - a
# conforming server treats an unmasked client frame as a protocol error, so a client
# that skipped masking would pass against a lenient stub and fail everywhere real).
#
# The layering is the spec's and this section is what says so: the frames carry the
# AES-GCM records, so the node has to deframe *and* decrypt, and the request only
# arrives if both are right. `obfs=ws` rather than `wss` here because Xray's ws inbound
# is plain - the TLS half of the keyword table is refused in the unit tests instead of
# being claimed.
echo "[interop] === shadowsocks over websocket (peer: Xray) ==="
if command -v xray >/dev/null; then
  WSPORT=$(freeport)
  printf '{"log":{"loglevel":"warning"},"inbounds":[{"listen":"127.0.0.1","port":%s,"protocol":"shadowsocks","settings":{"method":"aes-256-gcm","password":"shadowcore-interop","network":"tcp"},"streamSettings":{"network":"ws","wsSettings":{"path":"/ws"}}}],"outbounds":[{"protocol":"freedom"}]}\n' \
    "$WSPORT" > "$TMP/xr-ws.json"
  xray -c "$TMP/xr-ws.json" >"$TMP/xr-ws.log" 2>&1 & XRPID=$!
  if wait_port "$WSPORT"; then
    if env SHADOWCORE_SS_WS_INTEROP="127.0.0.1:$WSPORT" SHADOWCORE_SS_WS_PATH="/ws" \
           SHADOWCORE_SS_METHOD="aes-256-gcm" \
           SHADOWCORE_INTEROP_MARK="SHADOWCORE_SS_OK" \
           SHADOWCORE_INTEROP_TARGET="127.0.0.1:$ORIGIN" \
           cargo test --quiet -- --ignored --nocapture ss_over_ws_reaches_the_origin \
             >"$TMP/ws-test.log" 2>&1; then
      grep -E '^test result' "$TMP/ws-test.log" | sed 's/^/  /' || true
      echo "  PASS: an AES-GCM record went up inside WebSocket frames and a body came back"
    else
      echo "  FAIL: Shadowsocks over WebSocket against Xray"
      cat "$TMP/ws-test.log" "$TMP/xr-ws.log"
      fail=1
    fi
  else
    echo "  FAIL: the xray ws inbound did not start"
    tail -5 "$TMP/xr-ws.log"
    fail=1
  fi
  kill $XRPID 2>/dev/null; XRPID=
else
  echo "  SKIP: xray is not installed - WebSocket interop is NOT verified"
fi

# ---- U3: the same answers over QUIC (peer: quic-go) ---------------------------
#
# The node is the UDP/TCP node's answers on a QUIC stack nobody here wrote, so a pass says the ALPN
# token, the stream-per-query and the two-octet framing were understood by a second implementation of
# §4.2 - while the DNS message itself is the one the `dns` segment already judged.
#
# Readiness cannot be `wait_port`: QUIC listens on UDP, and the shell's check is a TCP connect. So the
# script waits for the line the node prints, which is a fact rather than a guess.
#
# The other half of the evidence is on the node's side: the test asks two names, and the section then
# requires the node to have seen **one** connection for them - connection reuse is §5.5.1, and a client
# that dialled per query would pass the test and fail this count.
echo "[interop] === doq ==="
QDER="$TMP/doq.der"
QPORT=$(freeport)
"$BIN" -dns -doq -tls-cert "$QDER" "$QPORT" >"$TMP/doq.log" 2>&1 & DOQPID=$!
for _ in $(seq 1 60); do
  if [ -s "$QDER" ] && grep -q "doq listening" "$TMP/doq.log"; then break; fi
  sleep 0.1
done
if grep -q "doq listening" "$TMP/doq.log" && [ -s "$QDER" ]; then
  if SHADOWCORE_DNS_INTEROP="127.0.0.1:$QPORT" SHADOWCORE_DNS_NAME="shadowcore.test" \
     SHADOWCORE_DNS_ANSWER="203.0.113.9" SHADOWCORE_DNS_DOQ_CERT="$QDER" \
     cargo test --quiet -- --ignored --nocapture resolves_over_doq_through_the_go_node \
       >"$TMP/doq-test.log" 2>&1; then
    grep -E '^test result' "$TMP/doq-test.log" | sed 's/^/  /' || true
    if ! grep -q '1 passed' "$TMP/doq-test.log"; then
      echo "  FAIL: the QUIC transport test did not run"
      cat "$TMP/doq-test.log"
      fail=1
    elif [ "$(grep -c 'connection .* opened' "$TMP/doq.log")" != "1" ]; then
      echo "  FAIL: the node saw more than one connection for two queries"
      cat "$TMP/doq.log"
      fail=1
    else
      echo "  PASS: two names resolved over DNS-over-QUIC, both on one connection"
      grep -E 'doq:' "$TMP/doq.log" | sed 's/^/    node: /' || true
    fi
  else
    echo "  FAIL: DoQ against the Go node"
    cat "$TMP/doq-test.log" "$TMP/doq.log"
    fail=1
  fi
else
  echo "  FAIL: the doq node did not start"
  tail -5 "$TMP/doq.log"
  fail=1
fi
kill $DOQPID 2>/dev/null; DOQPID=

# ---- U3: a real DNS resolution, against the Go node -------------------------
#
# The node writes its replies out by hand, so this is the same kind of evidence the
# other sections give: the wire format matched a second implementation rather than one
# library agreeing with itself. The whole path is real - a socket, a query, a reply read
# back, a question echoed and a compression pointer followed - and each test's second ask
# is served from the cache, so the node answers one query per test rather than two.
#
# The filter matches two tests **on purpose**: `resolves_through_the_go_dns_node` and
# `resolves_through_the_go_dns_node_over_tcp`. Sharing the tail lets one node and one
# environment drive both transports, and the node serves UDP and TCP on the same port -
# so the TCP half is what proves the two-byte length prefix rather than just that a stream
# opened. (Filters can collide by accident in this suite; here it is the point, so the
# count is asserted below.)
echo "[interop] === dns ==="
DPORT=$(freeport)
"$BIN" -dns "$DPORT" >"$TMP/dns.log" 2>&1 & DNSPID=$!
if wait_port "$DPORT"; then
  if SHADOWCORE_DNS_INTEROP="127.0.0.1:$DPORT" SHADOWCORE_DNS_NAME="shadowcore.test" \
     SHADOWCORE_DNS_ANSWER="203.0.113.9" \
     cargo test --quiet -- --ignored --nocapture resolves_through_the_go_dns_node \
       >"$TMP/dns-test.log" 2>&1; then
    grep -E '^test result' "$TMP/dns-test.log" | sed 's/^/  /' || true
    # Two tests have to have run: a filter that matched one of them would look green.
    if ! grep -q '2 passed' "$TMP/dns-test.log"; then
      echo "  FAIL: expected both transports to be exercised"
      cat "$TMP/dns-test.log"
      fail=1
    fi
    echo "  PASS: a name resolved through the Go node over UDP and over TCP"
    grep -E 'dns:' "$TMP/dns.log" | sed 's/^/    node: /' || true

    # And the ECH config the node publishes in its HTTPS record. A separate filter, so neither
    # invocation can look green by having matched the other's tests.
    if SHADOWCORE_DNS_INTEROP="127.0.0.1:$DPORT" SHADOWCORE_DNS_NAME="shadowcore.test" \
       cargo test --quiet -- --ignored --nocapture comes_through_the_go_dns_node \
         >"$TMP/dns-ech.log" 2>&1 && grep -q '1 passed' "$TMP/dns-ech.log"; then
      grep -E '^test result' "$TMP/dns-ech.log" | sed 's/^/  /' || true
      echo "  PASS: the HTTPS record's ECH config and ALPN crossed intact"
    else
      echo "  FAIL: reading the node's HTTPS record"
      cat "$TMP/dns-ech.log" "$TMP/dns.log"
      fail=1
    fi
  else
    echo "  FAIL: DNS resolution against the Go node"
    cat "$TMP/dns-test.log" "$TMP/dns.log"
    fail=1
  fi
else
  echo "  FAIL: the DNS node did not start"
  tail -5 "$TMP/dns.log"
  fail=1
fi
kill $DNSPID 2>/dev/null; DNSPID=

# ---- U3: the same resolution inside TLS (DoT) --------------------------------
#
# A second node, this one with a certificate of its own: the DER it writes is the CA the Rust
# side pins, which is the policy that side uses everywhere rather than reading a trust store.
# So the segment proves the handshake, the length-prefixed framing inside it, and the answer -
# and nothing in between is unsigned.
#
# It is a separate segment rather than another test in the one above because the UDP/TCP
# segment asserts how many tests ran; a name that drifted into its filter would make that
# count lie.
echo "[interop] === dot ==="
DDER="$TMP/dot.der"
DOTPORT=$(freeport)
"$BIN" -dns -tls-cert "$DDER" "$DOTPORT" >"$TMP/dot.log" 2>&1 & DOTPID=$!
if wait_port "$DOTPORT" && [ -s "$DDER" ]; then
  if SHADOWCORE_DNS_INTEROP="127.0.0.1:$DOTPORT" SHADOWCORE_DNS_NAME="shadowcore.test" \
     SHADOWCORE_DNS_ANSWER="203.0.113.9" SHADOWCORE_DNS_DOT_CERT="$DDER" \
     cargo test --quiet -- --ignored --nocapture resolves_over_dot_through_the_go_node \
       >"$TMP/dot-test.log" 2>&1; then
    grep -E '^test result' "$TMP/dot-test.log" | sed 's/^/  /' || true
    if ! grep -q '1 passed' "$TMP/dot-test.log"; then
      echo "  FAIL: the TLS transport test did not run"
      cat "$TMP/dot-test.log"
      fail=1
    fi
    echo "  PASS: a name resolved over DNS-over-TLS with a pinned certificate"
    grep -E 'dns:' "$TMP/dot.log" | sed 's/^/    node: /' || true

    # And that a dial's timeout is a real one: a node that accepts and then says nothing must be given up on
    # in about the group's timeout, not in the operating system's minutes. The certificate is this segment's,
    # which is why the test runs here.
    if SHADOWCORE_PROBE_CERT="$DDER" \
       cargo test --quiet -- --ignored --nocapture a_silent_node_does_not_hold_a_probe \
         >"$TMP/probe-timeout.log" 2>&1 && grep -q '1 passed' "$TMP/probe-timeout.log"; then
      grep -E '^test result' "$TMP/probe-timeout.log" | sed 's/^/  /' || true
      echo "  PASS: a node that says nothing is given up on within the group's timeout"
    else
      echo "  FAIL: the probe's timeout"
      cat "$TMP/probe-timeout.log"
      fail=1
    fi
  else
    echo "  FAIL: DNS over TLS against the Go node"
    cat "$TMP/dot-test.log" "$TMP/dot.log"
    fail=1
  fi
else
  echo "  FAIL: the DoT node did not start, or wrote no certificate"
  tail -5 "$TMP/dot.log"
  fail=1
fi
kill $DOTPID 2>/dev/null; DOTPID=

#
# DoH is the same node on the same port: the two protocols are told apart by the first bytes, and the
# node answers only a request of the shape RFC 8484 describes - a POST to /dns-query with both media
# types named and a DNS ID of 0. That is the evidence here: the peer's reading of the request, not
# this side's idea of what it sent.
#
echo "[interop] === doh ==="
HDER="$TMP/doh.der"
DOHPORT=$(freeport)
"$BIN" -dns -tls-cert "$HDER" "$DOHPORT" >"$TMP/doh.log" 2>&1 & DOHPID=$!
if wait_port "$DOHPORT" && [ -s "$HDER" ]; then
  if SHADOWCORE_DNS_INTEROP="127.0.0.1:$DOHPORT" SHADOWCORE_DNS_NAME="shadowcore.test" \
     SHADOWCORE_DNS_ANSWER="203.0.113.9" SHADOWCORE_DNS_DOH_CERT="$HDER" \
     cargo test --quiet -- --ignored --nocapture resolves_over_doh_through_the_go_node \
       >"$TMP/doh-test.log" 2>&1; then
    grep -E '^test result' "$TMP/doh-test.log" | sed 's/^/  /' || true
    if ! grep -q '1 passed' "$TMP/doh-test.log"; then
      echo "  FAIL: the DoH transport test did not run"
      cat "$TMP/doh-test.log"
      fail=1
    fi
    if ! grep -q 'answered a .* POST to /dns-query with id 0' "$TMP/doh.log"; then
      echo "  FAIL: the node did not take the request as conformant DoH"
      cat "$TMP/doh.log"
      fail=1
    fi
    echo "  PASS: a name resolved over DNS-over-HTTPS, and the node accepted the request"
    grep -E 'doh:' "$TMP/doh.log" | sed 's/^/    node: /' || true

    # And the fallback: this node names no protocol in its TLS config, so the h2 handshake is refused and
    # the same question has to be asked over HTTP/1.1 - which RFC 8484 5.2 allows outright.
    if SHADOWCORE_DNS_INTEROP="127.0.0.1:$DOHPORT" SHADOWCORE_DNS_H2_FALLBACK="127.0.0.1:$DOHPORT" \
       SHADOWCORE_DNS_NAME="shadowcore.test" SHADOWCORE_DNS_ANSWER="203.0.113.9" \
       SHADOWCORE_DNS_DOH_CERT="$HDER" \
       cargo test --quiet -- --ignored --nocapture without_http2_is_asked_over_http11 \
         >"$TMP/doh-fallback.log" 2>&1 && grep -q '1 passed' "$TMP/doh-fallback.log"; then
      echo "  PASS: a server without HTTP/2 was asked over HTTP/1.1 instead"
    else
      echo "  FAIL: the HTTP/1.1 fallback"
      cat "$TMP/doh-fallback.log"
      fail=1
    fi
  else
    echo "  FAIL: DNS over HTTPS against the Go node"
    cat "$TMP/doh-test.log" "$TMP/doh.log"
    fail=1
  fi
else
  echo "  FAIL: the DoH node did not start, or wrote no certificate"
  tail -5 "$TMP/doh.log"
  fail=1
fi
kill $DOHPID 2>/dev/null; DOHPID=

#
# DoH over HTTP/2, against Go's own HTTP/2 server - an independent implementation of the RFCs the Rust
# side just grew frames and HPACK for. The node counts its own connections, and that count is the
# evidence: three queries on **one** connection is what RFC 8484 5.2 argues HTTP/2 is for.
#
echo "[interop] === doh-h2 ==="
H2DER="$TMP/doh-h2.der"
H2PORT=$(freeport)
"$BIN" -h2 -tls-cert "$H2DER" "$H2PORT" >"$TMP/doh-h2.log" 2>&1 & H2PID=$!
if wait_port "$H2PORT" && [ -s "$H2DER" ]; then
  if SHADOWCORE_DNS_H2="127.0.0.1:$H2PORT" SHADOWCORE_DNS_ANSWER="203.0.113.9" \
     SHADOWCORE_DNS_H2_CERT="$H2DER" \
     cargo test --quiet -- --ignored --nocapture share_one_connection \
       >"$TMP/doh-h2-test.log" 2>&1; then
    grep -E '^test result' "$TMP/doh-h2-test.log" | sed 's/^/  /' || true
    # Three requests, all from one client address: the node's own view of the connection they arrived
    # on. That is stronger than counting connections, because the harness' readiness probe opens one of
    # its own and closes it without saying anything.
    requests=$(grep -c 'doh-h2: served request' "$TMP/doh-h2.log" || true)
    sources=$(grep -o 'on 127\.0\.0\.1:[0-9]*' "$TMP/doh-h2.log" | sort -u | wc -l | tr -d ' ')
    if [ "$requests" != "3" ] || [ "$sources" != "1" ]; then
      echo "  FAIL: the node saw $requests requests from $sources client addresses, wanted 3 from 1"
      cat "$TMP/doh-h2.log"
      fail=1
    else
      echo "  PASS: three DNS queries went over HTTP/2, all on one connection"
    fi
    grep -E 'doh-h2:' "$TMP/doh-h2.log" | sed 's/^/    node: /' || true
  else
    echo "  FAIL: DNS over HTTP/2 against the Go node"
    cat "$TMP/doh-h2-test.log" "$TMP/doh-h2.log"
    fail=1
  fi
else
  echo "  FAIL: the HTTP/2 node did not start, or wrote no certificate"
  tail -5 "$TMP/doh-h2.log"
  fail=1
fi
kill $H2PID 2>/dev/null; H2PID=

# ---- U2: VLESS Encryption, against the implementation the construction is from ----
#
# §6.2's prose said "x25519 + HKDF" and the binary says otherwise (`FORMATS_RECOVERED.md` §7): the
# key exchange is X25519 *and* ML-KEM-768, the schedule is BLAKE3's derive-key mode, and a data
# record is a TLS 1.3 record whose header is its own AAD. None of that can be checked against a
# second implementation written from the same notes, so the peer here is Xray, whose construction
# this is. The test dials twice on purpose: the first handshake earns a ticket and the second
# resumes from it, which is a different read path on both an implementation and the peer's side.
#
# The pair is minted by a Go helper because one half of it can only be expressed there: Xray's
# inbound takes the 64-byte ML-KEM-768 seed, and the client takes the 1184-byte encapsulation key
# derived from it, so the same process has to produce both.
echo "[interop] === vless encryption (peer: Xray) ==="
if command -v xray >/dev/null; then
  UUID="de305d54-75b4-431b-adb2-eb6b9e546014"
  NPORT=$(freeport)
  PAIR=$(go run scripts/enc-keypair.go 2>/dev/null) || PAIR=
  SEED=$(printf '%s\n' "$PAIR" | sed -n 's/^seed=//p')
  PUB=$(printf '%s\n' "$PAIR" | sed -n 's/^pub=//p')
  if [ -z "$SEED" ] || [ -z "$PUB" ]; then
    echo "  FAIL: the ML-KEM-768 key pair generator said nothing"
    fail=1
  else
    printf '{"log":{"loglevel":"warning"},"inbounds":[{"listen":"127.0.0.1","port":%s,"protocol":"vless","settings":{"clients":[{"id":"%s"}],"decryption":"mlkem768x25519plus.native.600s.%s"}}],"outbounds":[{"protocol":"freedom"}]}\n' \
      "$NPORT" "$UUID" "$SEED" > "$TMP/xr-enc.json"
    xray -c "$TMP/xr-enc.json" >"$TMP/xr-enc.log" 2>&1 & XRPID=$!
    if wait_port "$NPORT"; then
      if env SHADOWCORE_VLESS_ENC_INTEROP="127.0.0.1:$NPORT" SHADOWCORE_VLESS_ENC_KEY="$PUB" \
             SHADOWCORE_INTEROP_UUID="$UUID" SHADOWCORE_INTEROP_TARGET="127.0.0.1:$ORIGIN" \
             cargo test --quiet -- --ignored --nocapture vless_enc_carries \
               >"$TMP/enc-test.log" 2>&1; then
        grep -E '^test result' "$TMP/enc-test.log" | sed 's/^/  /' || true
        echo "  PASS: a VLESS-encrypted request went up and a body came back through Xray, twice: handshake, then resumption"
      else
        echo "  FAIL: VLESS Encryption against Xray"
        cat "$TMP/enc-test.log" "$TMP/xr-enc.log"
        fail=1
      fi
    else
      echo "  FAIL: the xray vless-enc inbound did not start"
      tail -5 "$TMP/xr-enc.log"
      fail=1
    fi
    kill $XRPID 2>/dev/null; XRPID=
  fi
else
  echo "  SKIP: xray is not installed - VLESS Encryption interop is NOT verified"
fi

if [ $fail -eq 0 ]; then
  echo "[interop] ALL PASS"
else
  echo "[interop] FAILURES"
fi
exit $fail
