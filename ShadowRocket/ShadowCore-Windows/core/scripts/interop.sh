#!/usr/bin/env bash
# W2 interop gate: does each wire format interoperate with an implementation
# this project did not write, and can the harness itself be trusted?
#
# Peers, in order of appearance:
#   - the Go node (scripts/interop): SS AEAD echo/relay, Trojan, DNS UDP/TCP,
#     DoT, UDP echo, SS UDP - no code shared with the kernel
#   - Xray:   VMess and VLESS inbounds (production implementation)
#   - sing-box: a second independent implementation for SS/VLESS/VMess
#
# Credibility rules this gate enforces on itself:
#   - every leg reports PASS, FAIL or SKIP by name; SKIP never reads as PASS
#   - every `cargo test --ignored` run asserts the number of tests its filter
#     matched, so a renamed test cannot silently run zero tests green
#   - bodies are asserted on content (markers, byte-exact ramps, digests),
#     never on byte counts or process exit alone
#   - a missing peer makes the gate exit 3 (INCOMPLETE), not 0
#   - all logs, configs and certificates are kept under artifacts/W2-001
#
# Environment: core/scripts/windows-env.sh puts the project-local toolchain
# first; nothing here needs a global install beyond python3 (probed below).
set -uo pipefail
cd "$(dirname "$0")/.."
ROOT="$(pwd)"
. scripts/windows-env.sh >/dev/null 2>&1 || true

ARTIFACTS="${W2_ARTIFACTS:-artifacts/W2-001}"
mkdir -p "$ARTIFACTS/work"
WORK="$ARTIFACTS/work"
MANIFEST="$ARTIFACTS/manifest.txt"
: >"$MANIFEST"

BIN="$WORK/ss_server"
case "$(uname -s 2>/dev/null)" in *_NT*|MINGW*|MSYS*) BIN="$BIN.exe";; esac

# --- leg accounting ---------------------------------------------------------
declare -a LEGS=()
ok()   { LEGS+=("PASS  $1"); echo "  PASS: $1"; }
bad()  { LEGS+=("FAIL  $1"); echo "  FAIL: $1"; }
skip() { LEGS+=("SKIP  $1  ($2)"); echo "  SKIP: $1 - $2"; }
FAILS=0; SKIPS=0
note() { echo "$@" >>"$MANIFEST"; }

# --- helpers ----------------------------------------------------------------
freeport() { "$PY" -c 'import socket;s=socket.socket();s.bind(("127.0.0.1",0));print(s.getsockname()[1]);s.close()'; }
wait_port() {
  for _ in $(seq 1 80); do
    "$PY" -c 'import socket,sys;s=socket.socket();sys.exit(0 if s.connect_ex(("127.0.0.1",int(sys.argv[1])))==0 else 1)' "$1" && return 0
    sleep 0.1
  done
  return 1
}
killwait() { for p in "$@"; do [ -n "$p" ] && kill "$p" 2>/dev/null && wait "$p" 2>/dev/null; done; return 0; }

PIDS=()
spawn() { "$@" & PIDS+=($!); }
cleanup() {
  kill ${PIDS[*]:-} 2>/dev/null
  wait 2>/dev/null
}
trap cleanup EXIT

# A peer that listens but never speaks must not hang the gate: every leg gets
# a hard deadline. cargo execs the test binary as a child process, so the kill
# has to take the whole tree - /proc/<pid>/winpid is the Windows PID and
# taskkill //T removes cargo and the test binary it spawned.
W2_TEST_DEADLINE="${W2_TEST_DEADLINE:-120}"

# run_leg_timed <log> <deadline-secs> <filter...> -> 0 pass, 1 fail, 2 timeout
run_leg_timed() {
  local log="$1" deadline="$2"; shift 2
  env ${ENV_OVERRIDES[@]+"${ENV_OVERRIDES[@]}"} cargo test --quiet -- --ignored --nocapture "$@" >"$log" 2>&1 &
  local tpid=$! waited=0
  while kill -0 "$tpid" 2>/dev/null; do
    if [ "$waited" -ge "$deadline" ]; then
      local wpid
      wpid=$(cat "/proc/$tpid/winpid" 2>/dev/null || echo "$tpid")
      taskkill //F //T //PID "$wpid" >/dev/null 2>&1
      wait "$tpid" 2>/dev/null
      echo "W2-TIMEOUT: killed after ${deadline}s (winpid $wpid)" >>"$log"
      return 2
    fi
    sleep 1
    waited=$((waited + 1))
  done
  wait "$tpid"
}

# run_ignored <leg> <expected-count> <filter...> : a filter that matches fewer
# tests than expected fails the leg - a typo is not a pass. A stalled peer is
# a FAIL with its log kept, never a hang.
run_ignored() {
  local leg="$1" want="$2"; shift 2
  # Leg names carry spaces and slashes; the log path cannot.
  local log="$WORK/test-$(printf '%s' "$leg" | tr '/ ' '__').log"
  run_leg_timed "$log" "$W2_TEST_DEADLINE" "$@"
  local rc=$?
  if [ $rc -eq 2 ]; then
    bad "$leg (TIMEOUT after ${W2_TEST_DEADLINE}s - peer stalled; log kept)"
    tail -20 "$log" | sed 's/^/    /'
    return
  fi
  if [ $rc -ne 0 ]; then
    bad "$leg"
    cat "$log"
    return
  fi
  local got
  got=$(grep -E '^test result' "$log" | tail -1 | sed -E 's/.*\. ([0-9]+) passed.*/\1/')
  grep -E '^test result' "$log" | sed 's/^/    /'
  if [ "$got" = "$want" ]; then
    ok "$leg"
  else
    bad "$leg (filter matched ${got:-none} of $want tests)"
  fi
}

ENV_OVERRIDES=()

PY=python3
"$PY" -c 'pass' 2>/dev/null || PY=python
"$PY" -c 'pass' 2>/dev/null || { echo "FATAL: no working python (w2client.py needs one)"; exit 2; }

# --- build ------------------------------------------------------------------
echo "[interop-w2] toolchain"
note "W2 interop manifest  $(date -u +%Y-%m-%dT%H:%M:%SZ)"
note "cwd:      $ROOT"
note "head:     $(git rev-parse --short HEAD 2>/dev/null || echo n/a)"
note "python:   $("$PY" -c 'import sys;print(sys.executable)') ($("$PY" -c 'import sys;print(sys.version.split()[0])'))"
note "go:       $(command -v go || echo MISSING) $(go version 2>/dev/null | sed 's/go version //')"
note "xray:     $(command -v xray || echo MISSING) $(xray version 2>/dev/null | head -1)"
note "sing-box: $(command -v sing-box || echo MISSING) $(sing-box version 2>/dev/null | head -1)"
note "curl:     $(command -v curl || echo MISSING) $(curl --version 2>/dev/null | head -1)"
note "cargo:    $(command -v cargo || echo MISSING)"

echo "[interop-w2] build the Go peer + the kernel"
( cd scripts/interop && go build -o "$ROOT/$BIN" . ) || { echo "  FATAL: go build"; exit 1; }
cargo build --quiet || { echo "  FATAL: cargo build"; exit 1; }
SCBIN="target/debug/shadowcore"
if [ ! -x "$SCBIN" ] && [ -n "${CARGO_BUILD_TARGET:-}" ]; then
  SCBIN="target/$CARGO_BUILD_TARGET/debug/shadowcore"
fi
[ -x "$SCBIN" ] || SCBIN="$SCBIN.exe"
note "kernel:   $SCBIN"

W2() { "$PY" scripts/interop/w2client.py "$@"; }

# --- origins ----------------------------------------------------------------
# The Go origin serves content, not counts: a marker, a deterministic 2 MiB
# ramp, an upload digester and per-request markers. The -eof endpoint answers
# only after a client's FIN, so its digest proves ordering.
ORIGIN=$(freeport)
spawn "$BIN" -origin "$ORIGIN" >"$WORK/origin.log" 2>&1
wait_port "$ORIGIN" || { echo "  FATAL: origin did not start"; cat "$WORK/origin.log"; exit 1; }
EOFP=$(freeport)
spawn "$BIN" -eof "$EOFP" >"$WORK/eof.log" 2>&1
wait_port "$EOFP" || { echo "  FATAL: eof node did not start"; cat "$WORK/eof.log"; exit 1; }
note "origin:   127.0.0.1:$ORIGIN (go peer -origin)"
note "eof:      127.0.0.1:$EOFP (go peer -eof)"

# --- direct baseline --------------------------------------------------------
# server=direct: the listener, the sniff, the relay and the outbound dial with
# no backend crypto in the way. Any failure here is inbound, not wire format.
echo "[interop-w2] === direct baseline ==="
DSC=$(freeport)
printf 'listen=127.0.0.1:%s\nserver=direct\n' "$DSC" > "$WORK/sc-direct.txt"
spawn "$SCBIN" -config "$WORK/sc-direct.txt" >"$WORK/sc-direct.log" 2>&1
if wait_port "$DSC"; then
  BODY=$(curl -sS --max-time 30 --socks5-hostname "127.0.0.1:$DSC" "http://127.0.0.1:$ORIGIN/" 2>&1)
  [ "$BODY" = "SHADOWCORE-ORIGIN-OK" ] && ok "direct: SOCKS5 -> origin body" || { bad "direct: SOCKS5 body ($BODY)"; cat "$WORK/sc-direct.log"; }
  BODY=$(W2 connect "127.0.0.1:$DSC" "127.0.0.1:$ORIGIN" 2>&1)
  [ "$BODY" = "SHADOWCORE-ORIGIN-OK" ] && ok "direct: HTTP CONNECT -> origin body" || { bad "direct: HTTP CONNECT ($BODY)"; cat "$WORK/sc-direct.log"; }
  BODY=$(W2 frag "127.0.0.1:$DSC" "127.0.0.1:$ORIGIN" 2>&1)
  [ "$BODY" = "SHADOWCORE-ORIGIN-OK" ] && ok "direct: fragmented SOCKS5 handshake" || { bad "direct: frag ($BODY)"; cat "$WORK/sc-direct.log"; }
  BODY=$(W2 pipeline "127.0.0.1:$DSC" "127.0.0.1:$ORIGIN" 2>&1)
  [ "$BODY" = "SHADOWCORE-ORIGIN-OK" ] && ok "direct: pipelined handshake+payload" || { bad "direct: pipeline ($BODY)"; cat "$WORK/sc-direct.log"; }
  if W2 eof "127.0.0.1:$DSC" "127.0.0.1:$EOFP" 524288 >"$WORK/eof-direct.out" 2>&1; then
    ok "direct: 512 KiB then FIN, digest verified (eof endpoint)"
    sed 's/^/    /' "$WORK/eof-direct.out"
  else bad "direct: eof ordering"; cat "$WORK/eof-direct.out"; cat "$WORK/sc-direct.log"; fi
else
  bad "direct: shadowcore did not start"; cat "$WORK/sc-direct.log"
fi

# --- shadowsocks ------------------------------------------------------------
echo "[interop-w2] === shadowsocks ==="
for METHOD in aes-256-gcm chacha20-ietf-poly1305; do
  echo "[interop-w2] === $METHOD ==="

  PORT=$(freeport)
  spawn "$BIN" -method "$METHOD" "$PORT" >"$WORK/server-$METHOD.log" 2>&1
  if wait_port "$PORT"; then
    ENV_OVERRIDES=(SHADOWCORE_SS_INTEROP="127.0.0.1:$PORT" SHADOWCORE_SS_METHOD="$METHOD")
    run_ignored "ss-$METHOD framing+backend vs Go" 2 \
      ss_backend_reaches_the_go_server interops_with_the_go_shadowsocks
  else
    bad "ss-$METHOD: Go node did not start"; cat "$WORK/server-$METHOD.log"
  fi

  # The record-length boundary, tested from outside: the same node pads its
  # first reply record to a size it does not itself enforce. 0x3FFF must
  # arrive whole; 0x4000 must be refused - a second implementation decides.
  for EDGE in "16383 accept" "16384 refuse"; do
    set -- $EDGE; BLEN=$1; EXPECT=$2
    BPORT=$(freeport)
    spawn "$BIN" -method "$METHOD" -first-record-len "$BLEN" "$BPORT" >"$WORK/server-$METHOD-b$BLEN.log" 2>&1
    if wait_port "$BPORT"; then
      ENV_OVERRIDES=(SHADOWCORE_SS_INTEROP="127.0.0.1:$BPORT" SHADOWCORE_SS_METHOD="$METHOD" \
                     SHADOWCORE_SS_FIRST_LEN="$BLEN" SHADOWCORE_SS_EXPECT="$EXPECT")
      run_ignored "ss-$METHOD record 0x$(printf %x "$BLEN") $EXPECT" 1 \
        the_record_length_boundary_is_enforced
    else
      bad "ss-$METHOD boundary node ($BLEN) did not start"
    fi
    killwait ${PIDS[-1]}
    unset 'PIDS[-1]'
  done
  killwait ${PIDS[-1]}; unset 'PIDS[-1]'   # the echo node

  # The assembled kernel, in-process: loopback TUN -> smoltcp -> F5 stream
  # FSM -> SS AEAD -> Go relay -> a real origin. This is the memory-TUN leg.
  RELAY=$(freeport)
  spawn "$BIN" -relay -method "$METHOD" "$RELAY" >"$WORK/relay-$METHOD.log" 2>&1
  if wait_port "$RELAY"; then
    ENV_OVERRIDES=(SHADOWCORE_SS_INTEROP="127.0.0.1:$RELAY" SHADOWCORE_SS_METHOD="$METHOD" \
                   SHADOWCORE_STRESS_ROUNDS="40")
    run_ignored "ss-$METHOD memory-TUN kernel -> Go node -> origin" 2 \
      the_tunnel_reaches stress_small_responses

    SCPORT=$(freeport)
    printf 'listen=127.0.0.1:%s\nserver=Shadowsocks,127.0.0.1,%s,shadowcore-interop,%s\n' \
      "$SCPORT" "$RELAY" "$METHOD" > "$WORK/sc-$METHOD.txt"
    spawn "$SCBIN" -config "$WORK/sc-$METHOD.txt" >"$WORK/sc-$METHOD.log" 2>&1
    if wait_port "$SCPORT"; then
      BODY=$(curl -sS --max-time 30 --socks5-hostname "127.0.0.1:$SCPORT" "http://127.0.0.1:$ORIGIN/" 2>&1)
      [ "$BODY" = "SHADOWCORE-ORIGIN-OK" ] && ok "ss-$METHOD: curl -> SOCKS5 -> Go relay -> origin body" \
        || { bad "ss-$METHOD full path ($BODY)"; cat "$WORK/sc-$METHOD.log" "$WORK/relay-$METHOD.log"; }

      if [ "$METHOD" = "aes-256-gcm" ]; then
        # 16 concurrent flows, each asserting its own marker.
        if W2 concurrent "127.0.0.1:$SCPORT" "127.0.0.1:$ORIGIN" 16 >"$WORK/conc.out" 2>&1; then
          ok "ss-$METHOD: 16 concurrent flows, per-flow markers"
          sed 's/^/    /' "$WORK/conc.out"
        else bad "ss-$METHOD: concurrent flows"; cat "$WORK/conc.out"; fi
        # The W2 contract is >=2 MiB each way; the sizes are explicit args so
        # the log records what was moved, and the leg text cannot drift from
        # the constants again. Down is byte-exact, up is digest-verified.
        BIG_DOWN=$((2 << 20)); BIG_UP=$((2 << 20))
        if W2 big "127.0.0.1:$SCPORT" "127.0.0.1:$ORIGIN" "$BIG_DOWN,$BIG_UP" >"$WORK/big.out" 2>&1; then
          ok "ss-$METHOD: $((BIG_DOWN>>20)) MiB down + $((BIG_UP>>20)) MiB up, content-verified"
          sed 's/^/    /' "$WORK/big.out"
        else bad "ss-$METHOD: ${BIG_DOWN}-byte down / ${BIG_UP}-byte up"; cat "$WORK/big.out"; fi
        # Half-close ordering through the encrypted path.
        if W2 eof "127.0.0.1:$SCPORT" "127.0.0.1:$EOFP" 524288 >"$WORK/eof-ss.out" 2>&1; then
          ok "ss-$METHOD: 512 KiB then FIN through the node"
          sed 's/^/    /' "$WORK/eof-ss.out"
        else bad "ss-$METHOD: eof ordering"; cat "$WORK/eof-ss.out"; fi
      fi
    else
      bad "ss-$METHOD: shadowcore did not start"; cat "$WORK/sc-$METHOD.log"
    fi
    killwait ${PIDS[-1]}; unset 'PIDS[-1]'   # shadowcore
  else
    bad "ss-$METHOD: relay node did not start"; cat "$WORK/relay-$METHOD.log"
  fi
  killwait ${PIDS[-1]}; unset 'PIDS[-1]'   # the relay node
done

# A second, unrelated implementation for the same wire format: sing-box serves
# the SS inbound. A pass here means the format agrees with two implementations
# that share no code with the kernel or with each other.
echo "[interop-w2] === shadowsocks via sing-box ==="
if command -v sing-box >/dev/null; then
  SBPORT=$(freeport)
  printf '{"log":{"level":"warn"},"inbounds":[{"type":"shadowsocks","tag":"in","listen":"127.0.0.1","listen_port":%s,"method":"aes-256-gcm","password":"shadowcore-interop"}],"outbounds":[{"type":"direct","tag":"out"}]}\n' \
    "$SBPORT" > "$WORK/sb-ss.json"
  spawn sing-box run -c "$WORK/sb-ss.json" >"$WORK/sb-ss.log" 2>&1
  if wait_port "$SBPORT"; then
    SBSC=$(freeport)
    printf 'listen=127.0.0.1:%s\nserver=Shadowsocks,127.0.0.1,%s,shadowcore-interop,aes-256-gcm\n' \
      "$SBSC" "$SBPORT" > "$WORK/sc-sb-ss.txt"
    spawn "$SCBIN" -config "$WORK/sc-sb-ss.txt" >"$WORK/sc-sb-ss.log" 2>&1
    if wait_port "$SBSC"; then
      BODY=$(curl -sS --max-time 30 --socks5-hostname "127.0.0.1:$SBSC" "http://127.0.0.1:$ORIGIN/" 2>&1)
      [ "$BODY" = "SHADOWCORE-ORIGIN-OK" ] && ok "ss aes-256-gcm: curl -> SOCKS5 -> sing-box -> origin body" \
        || { bad "ss via sing-box ($BODY)"; cat "$WORK/sc-sb-ss.log" "$WORK/sb-ss.log"; }
    else bad "ss-singbox: shadowcore did not start"; cat "$WORK/sc-sb-ss.log"; fi
    killwait ${PIDS[-1]}; unset 'PIDS[-1]'
  else bad "ss-singbox: sing-box inbound did not start"; cat "$WORK/sb-ss.log"; fi
  killwait ${PIDS[-1]}; unset 'PIDS[-1]'
else
  skip "ss via sing-box" "sing-box not installed"
fi

# The obfs transports from `backendConnectWithHost`'s flag table — the Go
# peer unwraps each disguise with its own implementation (GET-body, fake
# upgrade, the ClientHello disguise, RFC6455 frames, TLS in front), so a
# pass means two independent sides agreed on the wire.
echo "[interop-w2] === shadowsocks obfs ==="
for MODE in http httpupgrade tls websocket; do
  PORT=$(freeport)
  spawn "$BIN" -ss-obfs "$MODE" "$PORT" >"$WORK/ssobfs-$MODE.log" 2>&1
  if wait_port "$PORT"; then
    ENV_OVERRIDES=(SHADOWCORE_SS_INTEROP="127.0.0.1:$PORT" SHADOWCORE_SS_OBFS="$MODE" MSYS_NO_PATHCONV=1)
    run_ignored "ss obfs=$MODE vs Go" 1 ss_over_obfs_reaches_the_go_server
  else
    bad "ss-$MODE obfs node did not start"; cat "$WORK/ssobfs-$MODE.log"
  fi
  killwait ${PIDS[-1]}; unset 'PIDS[-1]'
done
for MODE in wss ssl; do
  PORT=$(freeport)
  DER="$WORK/ss-$MODE.der"
  spawn "$BIN" -ss-obfs "$MODE" -tls-cert "$DER" "$PORT" >"$WORK/ssobfs-$MODE.log" 2>&1
  if wait_port "$PORT"; then
    [ -s "$DER" ] || bad "ss-$MODE: node minted no certificate"
    ENV_OVERRIDES=(SHADOWCORE_SS_INTEROP="127.0.0.1:$PORT" SHADOWCORE_SS_OBFS="$MODE" \
                   SHADOWCORE_SS_CERT="$DER" SHADOWCORE_SS_SNI="shadowcore.test" MSYS_NO_PATHCONV=1)
    run_ignored "ss obfs=$MODE pinned-TLS vs Go" 1 ss_over_obfs_reaches_the_go_server
  else
    bad "ss-$MODE obfs node did not start"; cat "$WORK/ssobfs-$MODE.log"
  fi
  killwait ${PIDS[-1]}; unset 'PIDS[-1]'
done

# The same disguises against Xray — a third implementation family for the
# http-header and RFC6455 transports, relaying to the origin.
if command -v xray >/dev/null; then
  XPORT=$(freeport)
  cat > "$WORK/xr-ss-http.json" <<XEOF
{"log":{"loglevel":"warning"},"inbounds":[{"listen":"127.0.0.1","port":$XPORT,"protocol":"shadowsocks","settings":{"method":"aes-256-gcm","password":"shadowcore-interop","network":"tcp"},"streamSettings":{"network":"tcp","tcpSettings":{"header":{"type":"http","request":{"version":"1.1","method":"GET","path":["/"],"headers":{"Host":["www.baidu.com"],"User-Agent":["curl/7.0.0"],"Accept-Encoding":["gzip"],"Connection":["keep-alive"]}},"response":{"version":"1.1","status":"200","reason":"OK","headers":{"Content-Type":["text/html"]}}}}}}],"outbounds":[{"protocol":"freedom"}]}
XEOF
  spawn xray -c "$WORK/xr-ss-http.json" >"$WORK/xr-ss-http.log" 2>&1
  if wait_port "$XPORT"; then
    ENV_OVERRIDES=(SHADOWCORE_SS_INTEROP="127.0.0.1:$XPORT" SHADOWCORE_SS_OBFS="http" \
                   SHADOWCORE_SS_TARGET="127.0.0.1:$ORIGIN" MSYS_NO_PATHCONV=1)
    run_ignored "ss obfs=http vs Xray" 1 ss_over_obfs_reaches_the_go_server
  else
    bad "ss-http: xray inbound did not start"; tail -5 "$WORK/xr-ss-http.log"
  fi
  killwait ${PIDS[-1]}; unset 'PIDS[-1]'

  XPORT=$(freeport)
  cat > "$WORK/xr-ss-ws.json" <<XEOF
{"log":{"loglevel":"warning"},"inbounds":[{"listen":"127.0.0.1","port":$XPORT,"protocol":"shadowsocks","settings":{"method":"aes-256-gcm","password":"shadowcore-interop","network":"tcp"},"streamSettings":{"network":"ws","wsSettings":{"path":"/ws"}}}],"outbounds":[{"protocol":"freedom"}]}
XEOF
  spawn xray -c "$WORK/xr-ss-ws.json" >"$WORK/xr-ss-ws.log" 2>&1
  if wait_port "$XPORT"; then
    ENV_OVERRIDES=(SHADOWCORE_SS_INTEROP="127.0.0.1:$XPORT" SHADOWCORE_SS_OBFS="websocket" \
                   SHADOWCORE_SS_TARGET="127.0.0.1:$ORIGIN" SHADOWCORE_SS_PATH="/ws" MSYS_NO_PATHCONV=1)
    run_ignored "ss obfs=websocket vs Xray" 1 ss_over_obfs_reaches_the_go_server
  else
    bad "ss-ws: xray inbound did not start"; tail -5 "$WORK/xr-ss-ws.log"
  fi
  killwait ${PIDS[-1]}; unset 'PIDS[-1]'
else
  skip "ss obfs vs Xray" "xray not installed"
fi

# UDP-over-TCP: PacketTunnel's SS datagrams are not native UDP — the stream
# head dials `sp.udp-over-tcp.arpa` (`sp.v2.udp-over-tcp.arpa` for uot=2)
# and every datagram is a UoT frame inside it. sing-box implements both
# magic hosts server-side with code that shares nothing with this tree.
echo "[interop-w2] === shadowsocks udp-over-tcp ==="
if command -v sing-box >/dev/null; then
  UOIP=$(freeport)
  printf '{"log":{"level":"warn"},"inbounds":[{"type":"shadowsocks","tag":"in","listen":"127.0.0.1","listen_port":%s,"method":"aes-256-gcm","password":"shadowcore-interop"}],"outbounds":[{"type":"direct","tag":"out"}]}\n' \
    "$UOIP" > "$WORK/sb-ss-uot.json"
  spawn sing-box run -c "$WORK/sb-ss-uot.json" >"$WORK/sb-ss-uot.log" 2>&1
  UECHOP3=$(freeport)
  spawn "$BIN" -udp-echo "$UECHOP3" >"$WORK/uot-echo.log" 2>&1
  if wait_port "$UOIP"; then
    for U in 1 2; do
      ENV_OVERRIDES=(SHADOWCORE_SS_INTEROP="127.0.0.1:$UOIP" SHADOWCORE_SS_UOT="$U" \
                     SHADOWCORE_INTEROP_UDP_TARGET="127.0.0.1:$UECHOP3" MSYS_NO_PATHCONV=1)
      run_ignored "ss uot v$U vs sing-box (echo both ways)" 1 ss_uot_carries_a_datagram_both_ways_through_a_node
    done
  else bad "ss-uot: sing-box inbound did not start"; cat "$WORK/sb-ss-uot.log"; fi
  killwait ${PIDS[-1]}; unset 'PIDS[-1]'
  killwait ${PIDS[-1]}; unset 'PIDS[-1]'
else
  skip "ss uot vs sing-box" "sing-box not installed"
fi

# --- anytls -----------------------------------------------------------------
# DLWAnyTLSBackend: TLS + sha256(password) frame + mux frames with the
# padding scheme, and `sp.v2.udp-over-tcp.arpa` UoT datagrams. sing-box's
# anytls inbound is an implementation this tree shares nothing with.
echo "[interop-w2] === anytls ==="
if command -v sing-box >/dev/null; then
  "$BIN" -mint-cert shadowcore.test "$WORK/anytls-cert.pem" "$WORK/anytls-key.pem" "$WORK/anytls-ca.der" \
    || bad "anytls: mint-cert failed"
  APORT=$(freeport)
  WCERT=$(cygpath -m "$WORK/anytls-cert.pem" 2>/dev/null || echo "$WORK/anytls-cert.pem")
  WKEY=$(cygpath -m "$WORK/anytls-key.pem" 2>/dev/null || echo "$WORK/anytls-key.pem")
  WCA=$(cygpath -m "$WORK/anytls-ca.der" 2>/dev/null || echo "$WORK/anytls-ca.der")
  printf '{"log":{"level":"warn"},"inbounds":[{"type":"anytls","tag":"in","listen":"127.0.0.1","listen_port":%s,"users":[{"name":"a","password":"shadowcore-interop"}],"tls":{"enabled":true,"server_name":"shadowcore.test","certificate_path":"%s","key_path":"%s"}}],"outbounds":[{"type":"direct","tag":"out"}]}\n' \
    "$APORT" "$WCERT" "$WKEY" > "$WORK/sb-anytls.json"
  spawn sing-box run -c "$WORK/sb-anytls.json" >"$WORK/sb-anytls.log" 2>&1
  if wait_port "$APORT"; then
    ENV_OVERRIDES=(SHADOWCORE_ANYTLS_INTEROP="127.0.0.1:$APORT" \
                   SHADOWCORE_ANYTLS_CERT="$WCA" SHADOWCORE_ANYTLS_SNI="shadowcore.test" \
                   SHADOWCORE_ANYTLS_TARGET="127.0.0.1:$ORIGIN" MSYS_NO_PATHCONV=1)
    run_ignored "anytls tcp+tls vs sing-box" 1 anytls_reaches_the_origin_through_a_node
    AUECHOP=$(freeport)
    spawn "$BIN" -udp-echo "$AUECHOP" >"$WORK/anytls-uot-echo.log" 2>&1
    sleep 0.3
    ENV_OVERRIDES=(SHADOWCORE_ANYTLS_INTEROP="127.0.0.1:$APORT" \
                   SHADOWCORE_ANYTLS_CERT="$WCA" SHADOWCORE_ANYTLS_SNI="shadowcore.test" \
                   SHADOWCORE_INTEROP_UDP_TARGET="127.0.0.1:$AUECHOP" MSYS_NO_PATHCONV=1)
    run_ignored "anytls uot-v2 vs sing-box (echo both ways)" 1 anytls_uot_carries_a_datagram_both_ways_through_a_node
    killwait ${PIDS[-1]}; unset 'PIDS[-1]'
  else bad "anytls: sing-box inbound did not start"; cat "$WORK/sb-anytls.log"; fi
  killwait ${PIDS[-1]}; unset 'PIDS[-1]'
else
  skip "anytls vs sing-box" "sing-box not installed"
fi

# --- shadowsocksr -------------------------------------------------------------
# DLWSSRBackend: `proto -> ss cipher -> obfs` on TCP, and the native-UDP
# `DLWSSRRelay` datagrams (no obfs). The peer is the independent python
# `shadowsocksr-manyuser` server — no code shared with this tree. `-O`
# selects the protocol, `-o` the obfs; `--forbidden-ip ""` drops its
# anti-loopback guard so the origin can sit on 127.0.0.1.
echo "[interop-w2] === shadowsocksr ==="
SSRPEER="$ROOT/../.tools/peers/shadowsocksr-manyuser"
if [ -f "$SSRPEER/shadowsocks/server.py" ]; then
  UECHOP4=$(freeport)
  spawn "$BIN" -udp-echo "$UECHOP4" >"$WORK/ssr-udp-echo.log" 2>&1
  sleep 0.3   # UDP has no connect probe; a short settle is the honest check
  # proto obfs udp? — each cell gets a fresh peer with that -O/-o pair.
  for CELL in \
    "origin plain -" \
    "auth_sha1_v4 plain -" "auth_sha1_v4 http_simple -" "auth_sha1_v4 http_post -" \
    "auth_sha1_v4 tls1.2_ticket_auth -" "auth_sha1_v4 tls1.2_ticket_fastauth -" \
    "auth_aes128_md5 plain udp" "auth_aes128_md5 http_simple -" \
    "auth_aes128_sha1 plain udp" "auth_aes128_sha1 tls1.2_ticket_auth -" \
    "auth_chain_a plain udp" "auth_chain_a tls1.2_ticket_fastauth -" \
    "auth_chain_b plain udp" "auth_chain_b http_simple -" "auth_chain_b http_post -" \
  ; do
    set -- $CELL
    SPORT=$(freeport)
    spawn env PYTHONPATH="$SSRPEER" "$PY" "$SSRPEER/shadowsocks/server.py" \
      -s 127.0.0.1 -p "$SPORT" -k shadowcore-interop -m aes-128-cfb \
      -O "$1" -o "$2" --forbidden-ip "" >"$WORK/ssr-peer-$1-$2.log" 2>&1
    if wait_port "$SPORT"; then
      ENV_OVERRIDES=(SHADOWCORE_SSR_INTEROP="127.0.0.1:$SPORT" \
                     SHADOWCORE_SSR_TARGET="127.0.0.1:$ORIGIN" \
                     SHADOWCORE_SSR_PROTO="$1" SHADOWCORE_SSR_OBFS="$2" \
                     SHADOWCORE_SSR_PASSWORD="shadowcore-interop" \
                     SHADOWCORE_SSR_METHOD="aes-128-cfb" MSYS_NO_PATHCONV=1)
      run_ignored "ssr $1/$2 tcp vs python peer" 1 ssr_tcp_reaches_the_origin_through_a_peer
      if [ "$3" = "udp" ]; then
        ENV_OVERRIDES+=(SHADOWCORE_INTEROP_UDP_TARGET="127.0.0.1:$UECHOP4")
        run_ignored "ssr $1 udp vs python peer (echo both ways)" 1 ssr_udp_carries_a_datagram_both_ways_through_a_peer
      fi
    else
      bad "ssr $1/$2: python peer did not start"; tail -5 "$WORK/ssr-peer-$1-$2.log"
    fi
    killwait ${PIDS[-1]}; unset 'PIDS[-1]'
  done
  killwait ${PIDS[-1]}; unset 'PIDS[-1]'   # the ssr udp echo
else
  skip "ssr vs python peer" "peer missing (.tools/peers/shadowsocksr-manyuser)"
fi

# --- gfw.press ---------------------------------------------------------------
# DLWGFWPressBackend: AES-192-CFB (key = b64decode(hex(md5(pass)))) over the
# [iv][CFB "%08d,%05d" len header][iv][CFB body][noise] packet format, with
# the CONNECT handshake and the first-write http://host splice. The peer is
# the Go `-gfwpress` node — it parses CONNECT, dials the named target, and
# relays framed bodies, so the origin marker proves both directions.
echo "[interop-w2] === gfw.press ==="
GPORT=$(freeport)
spawn "$BIN" -gfwpress "$GPORT" >"$WORK/gfwpress.log" 2>&1
if wait_port "$GPORT"; then
  ENV_OVERRIDES=(SHADOWCORE_GFWPRESS_INTEROP="127.0.0.1:$GPORT" \
                 SHADOWCORE_GFWPRESS_TARGET="127.0.0.1:$ORIGIN")
  run_ignored "gfw.press tcp vs Go peer (connect+relay)" 1 gfwpress_tcp_round_trips_through_a_peer
else
  bad "gfw.press: Go node did not start"; cat "$WORK/gfwpress.log"
fi
killwait ${PIDS[-1]}; unset 'PIDS[-1]'

# --- relay (gost) -----------------------------------------------------------
# the Go `-gost` node speaks the TLV handshake (`01|mode|len|[auth][addr]`),
# answers `01 00 00 00`, then pipes TCP or frames UDP as `[len:2BE][payload]`.
echo "[interop-w2] === relay (gost) ==="
RPORT=$(freeport)
spawn "$BIN" -gost "$RPORT" >"$WORK/gost.log" 2>&1
if wait_port "$RPORT"; then
  ENV_OVERRIDES=(SHADOWCORE_GOST_INTEROP="127.0.0.1:$RPORT" \
                 SHADOWCORE_GOST_TARGET="127.0.0.1:$ORIGIN")
  run_ignored "relay/gost tcp vs Go peer (tlv handshake+relay)" 1 gost_tcp_reaches_the_origin_through_a_peer

  GUECHOP=$(freeport)
  spawn "$BIN" -udp-echo "$GUECHOP" >"$WORK/gost-udp-echo.log" 2>&1
  sleep 0.3
  ENV_OVERRIDES=(SHADOWCORE_GOST_INTEROP="127.0.0.1:$RPORT" \
                 SHADOWCORE_INTEROP_UDP_TARGET="127.0.0.1:$GUECHOP")
  run_ignored "relay/gost udp frames vs Go (echo both ways)" 1 gost_udp_carries_a_datagram_both_ways_through_a_peer
  killwait ${PIDS[-1]}; unset 'PIDS[-1]'
else
  bad "relay/gost: Go node did not start"; cat "$WORK/gost.log"
fi
killwait ${PIDS[-1]}; unset 'PIDS[-1]'

# --- http2 (connect over h2c) ------------------------------------------------
# the Go `-http2` node is a real x/net/http2 server: CONNECT :authority names
# the target, DATA frames carry the stream; `sp.*.udp-over-tcp.arpa`
# authorities switch the body to UoT frames.
echo "[interop-w2] === http2 ==="
H2PORT=$(freeport)
spawn "$BIN" -http2 "$H2PORT" >"$WORK/http2.log" 2>&1
if wait_port "$H2PORT"; then
  ENV_OVERRIDES=(SHADOWCORE_HTTP2_INTEROP="127.0.0.1:$H2PORT" \
                 SHADOWCORE_HTTP2_TARGET="127.0.0.1:$ORIGIN" \
                 SHADOWCORE_HTTP2_USER="u1" SHADOWCORE_HTTP2_PASS="pw")
  run_ignored "http2 connect tcp vs Go h2c peer" 1 http2_tcp_reaches_the_origin_through_a_peer

  for UOTV in 2 1; do
    H2ECHOP=$(freeport)
    spawn "$BIN" -udp-echo "$H2ECHOP" >"$WORK/http2-udp-echo-$UOTV.log" 2>&1
    sleep 0.3
    ENV_OVERRIDES=(SHADOWCORE_HTTP2_INTEROP="127.0.0.1:$H2PORT" \
                   SHADOWCORE_INTEROP_UDP_TARGET="127.0.0.1:$H2ECHOP" \
                   SHADOWCORE_HTTP2_UOT="$UOTV")
    run_ignored "http2 uot v$UOTV frames vs Go (echo both ways)" 1 http2_udp_carries_a_datagram_both_ways_through_a_peer
    killwait ${PIDS[-1]}; unset 'PIDS[-1]'
  done

  # TrustTunnel rides the same h2 CONNECT node — the `_udp2` authority
  # flips the peer into the `[len:4BE][36B hdr][payload]` reply dialect.
  TTECHOP=$(freeport)
  spawn "$BIN" -udp-echo "$TTECHOP" >"$WORK/tt-udp-echo.log" 2>&1
  sleep 0.3
  ENV_OVERRIDES=(SHADOWCORE_HTTP2_INTEROP="127.0.0.1:$H2PORT" \
                 SHADOWCORE_INTEROP_UDP_TARGET="127.0.0.1:$TTECHOP")
  run_ignored "trusttunnel udp2 frames vs Go (echo both ways)" 1 trusttunnel_udp_carries_a_datagram_both_ways_through_a_peer
  killwait ${PIDS[-1]}; unset 'PIDS[-1]'
else
  bad "http2: Go node did not start"; cat "$WORK/http2.log"
fi
killwait ${PIDS[-1]}; unset 'PIDS[-1]'

# --- tuic v5 ---------------------------------------------------------------
# DLWTUICBackend: QUIC + TLS-exporter auth `[05 00][uuid][ekm]`, CONNECT
# `[05][01][addr]` on bidi streams, UDP packets as QUIC DATAGRAMs (udp=2) or
# per-packet uni streams (udp!=2). sing-box's `tuic` inbound is the
# independent peer; it speaks v5 only, so v4 and Juicity stay unit-tested.
echo "[interop-w2] === tuic ==="
if command -v sing-box >/dev/null; then
  "$BIN" -mint-cert shadowcore.test "$WORK/tuic-cert.pem" "$WORK/tuic-key.pem" "$WORK/tuic-ca.der" \
    || bad "tuic: mint-cert failed"
  TUICPORT=$(freeport)
  WCERT=$(cygpath -m "$WORK/tuic-cert.pem" 2>/dev/null || echo "$WORK/tuic-cert.pem")
  WKEY=$(cygpath -m "$WORK/tuic-key.pem" 2>/dev/null || echo "$WORK/tuic-key.pem")
  WCA=$(cygpath -m "$WORK/tuic-ca.der" 2>/dev/null || echo "$WORK/tuic-ca.der")
  printf '{"log":{"level":"warn"},"inbounds":[{"type":"tuic","tag":"in","listen":"127.0.0.1","listen_port":%s,"users":[{"uuid":"11111111-2222-3333-4444-555555555555","password":"shadowcore-interop"}],"congestion_control":"cubic","zero_rtt_handshake":false,"heartbeat":"10s","tls":{"enabled":true,"server_name":"shadowcore.test","certificate_path":"%s","key_path":"%s","alpn":["h3"]}}],"outbounds":[{"type":"direct","tag":"out"}]}\n' \
    "$TUICPORT" "$WCERT" "$WKEY" > "$WORK/sb-tuic.json"
  spawn sing-box run -c "$WORK/sb-tuic.json" >"$WORK/sb-tuic.log" 2>&1
  sleep 0.7
  if kill -0 ${PIDS[-1]} 2>/dev/null; then
    TUICENV=(SHADOWCORE_TUIC_INTEROP="127.0.0.1:$TUICPORT" \
             SHADOWCORE_TUIC_CERT="$WCA" SHADOWCORE_TUIC_SNI="shadowcore.test" \
             SHADOWCORE_TUIC_UUID="11111111-2222-3333-4444-555555555555" \
             SHADOWCORE_TUIC_PASSWORD="shadowcore-interop" MSYS_NO_PATHCONV=1)
    ENV_OVERRIDES=("${TUICENV[@]}" SHADOWCORE_TUIC_TARGET="127.0.0.1:$ORIGIN")
    run_ignored "tuic v5 tcp connect vs sing-box" 1 tuic_v5_reaches_the_origin_through_a_node
    TUECHOP=$(freeport)
    spawn "$BIN" -udp-echo "$TUECHOP" >"$WORK/tuic-udp-echo.log" 2>&1
    sleep 0.3
    ENV_OVERRIDES=("${TUICENV[@]}" SHADOWCORE_INTEROP_UDP_TARGET="127.0.0.1:$TUECHOP" \
                   SHADOWCORE_TUIC_UDP=2)
    run_ignored "tuic v5 udp datagrams vs sing-box (echo both ways)" 1 tuic_v5_carries_a_datagram_both_ways_through_a_node
    ENV_OVERRIDES=("${TUICENV[@]}" SHADOWCORE_INTEROP_UDP_TARGET="127.0.0.1:$TUECHOP")
    run_ignored "tuic v5 udp uni-streams vs sing-box (echo both ways)" 1 tuic_v5_stream_mode_carries_a_datagram_both_ways
    killwait ${PIDS[-1]}; unset 'PIDS[-1]'
  else bad "tuic: sing-box inbound did not start"; cat "$WORK/sb-tuic.log"; fi
  killwait ${PIDS[-1]}; unset 'PIDS[-1]'
else
  skip "tuic vs sing-box" "sing-box not installed"
fi

# --- hysteria v1 + hysteria2 -------------------------------------------------
# DLWHysteriaBackend: v1 binary hello `[0x03][up][down][pwlen][pw]` then
# `[0x00|0x01][hostlen:2][host][port:2]` requests on bidi streams, UDP via a
# kept-open control stream + QUIC DATAGRAMs. DLWHysteria2Backend: HTTP/3
# `POST /auth` (status 233 gate) then `[varint 0x401][addrlen][addr][padlen]
# [pad]` TCP and `[sess][pkt][frag][addr]` datagrams. Salamander/xplus obfs
# wraps every QUIC packet. sing-box serves both dialects independently.
echo "[interop-w2] === hysteria ==="
if command -v sing-box >/dev/null; then
  "$BIN" -mint-cert shadowcore.test "$WORK/hy2-cert.pem" "$WORK/hy2-key.pem" "$WORK/hy2-ca.der" \
    || bad "hysteria: mint-cert failed"
  WCERT=$(cygpath -m "$WORK/hy2-cert.pem" 2>/dev/null || echo "$WORK/hy2-cert.pem")
  WKEY=$(cygpath -m "$WORK/hy2-key.pem" 2>/dev/null || echo "$WORK/hy2-key.pem")
  WCA=$(cygpath -m "$WORK/hy2-ca.der" 2>/dev/null || echo "$WORK/hy2-ca.der")
  HYECHOP=$(freeport)
  spawn "$BIN" -udp-echo "$HYECHOP" >"$WORK/hy-udp-echo.log" 2>&1

  # hysteria2 — plain and salamander-obfs'd inbounds
  HY2PORT=$(freeport)
  printf '{"log":{"level":"warn"},"inbounds":[{"type":"hysteria2","tag":"in","listen":"127.0.0.1","listen_port":%s,"users":[{"password":"hy2-pw"}],"tls":{"enabled":true,"server_name":"shadowcore.test","certificate_path":"%s","key_path":"%s","alpn":["h3"]}}],"outbounds":[{"type":"direct","tag":"out"}]}\n' \
    "$HY2PORT" "$WCERT" "$WKEY" > "$WORK/sb-hy2.json"
  spawn sing-box run -c "$WORK/sb-hy2.json" >"$WORK/sb-hy2.log" 2>&1
  HY2OPORT=$(freeport)
  printf '{"log":{"level":"warn"},"inbounds":[{"type":"hysteria2","tag":"in","listen":"127.0.0.1","listen_port":%s,"users":[{"password":"hy2-pw"}],"obfs":{"type":"salamander","password":"obfs-secret"},"tls":{"enabled":true,"server_name":"shadowcore.test","certificate_path":"%s","key_path":"%s","alpn":["h3"]}}],"outbounds":[{"type":"direct","tag":"out"}]}\n' \
    "$HY2OPORT" "$WCERT" "$WKEY" > "$WORK/sb-hy2o.json"
  spawn sing-box run -c "$WORK/sb-hy2o.json" >"$WORK/sb-hy2o.log" 2>&1
  # hysteria v1
  HY1PORT=$(freeport)
  printf '{"log":{"level":"warn"},"inbounds":[{"type":"hysteria","tag":"in","listen":"127.0.0.1","listen_port":%s,"up_mbps":100,"down_mbps":100,"users":[{"auth_str":"hy1-pw"}],"tls":{"enabled":true,"server_name":"shadowcore.test","certificate_path":"%s","key_path":"%s","alpn":["hysteria"]}}],"outbounds":[{"type":"direct","tag":"out"}]}\n' \
    "$HY1PORT" "$WCERT" "$WKEY" > "$WORK/sb-hy1.json"
  spawn sing-box run -c "$WORK/sb-hy1.json" >"$WORK/sb-hy1.log" 2>&1
  sleep 0.8

  if kill -0 ${PIDS[-3]} 2>/dev/null; then
    HY2ENV=(SHADOWCORE_HY2_PORT="$HY2PORT" SHADOWCORE_HY2_PASSWORD="hy2-pw" \
            SHADOWCORE_HY2_CERT="$WCA" SHADOWCORE_HY2_SNI="shadowcore.test" \
            MSYS_NO_PATHCONV=1)
    ENV_OVERRIDES=("${HY2ENV[@]}" SHADOWCORE_HY2_TARGET="127.0.0.1:$ORIGIN")
    run_ignored "hysteria2 tcp connect vs sing-box" 1 hysteria2_reaches_the_origin_through_a_node
    ENV_OVERRIDES=("${HY2ENV[@]}" SHADOWCORE_HY2_ECHO="$HYECHOP")
    run_ignored "hysteria2 udp datagrams vs sing-box (echo both ways)" 1 hysteria2_carries_a_datagram_both_ways_through_a_node
  else bad "hysteria2: sing-box inbound did not start"; cat "$WORK/sb-hy2.log"; fi

  if kill -0 ${PIDS[-2]} 2>/dev/null; then
    HY2OENV=(SHADOWCORE_HY2_PORT="$HY2OPORT" SHADOWCORE_HY2_PASSWORD="hy2-pw" \
             SHADOWCORE_HY2_CERT="$WCA" SHADOWCORE_HY2_SNI="shadowcore.test" \
             SHADOWCORE_HY2_OBFS=salamander SHADOWCORE_HY2_OBFSPW="obfs-secret" \
             MSYS_NO_PATHCONV=1)
    ENV_OVERRIDES=("${HY2OENV[@]}" SHADOWCORE_HY2_TARGET="127.0.0.1:$ORIGIN")
    run_ignored "hysteria2 tcp connect vs sing-box (salamander)" 1 hysteria2_reaches_the_origin_through_a_node
    ENV_OVERRIDES=("${HY2OENV[@]}" SHADOWCORE_HY2_ECHO="$HYECHOP")
    run_ignored "hysteria2 udp datagrams vs sing-box (salamander)" 1 hysteria2_carries_a_datagram_both_ways_through_a_node
  else bad "hysteria2+obfs: sing-box inbound did not start"; cat "$WORK/sb-hy2o.log"; fi

  if kill -0 ${PIDS[-1]} 2>/dev/null; then
    HY1ENV=(SHADOWCORE_HY1_PORT="$HY1PORT" SHADOWCORE_HY1_PASSWORD="hy1-pw" \
            SHADOWCORE_HY1_CERT="$WCA" SHADOWCORE_HY1_SNI="shadowcore.test" \
            MSYS_NO_PATHCONV=1)
    ENV_OVERRIDES=("${HY1ENV[@]}" SHADOWCORE_HY1_TARGET="127.0.0.1:$ORIGIN")
    run_ignored "hysteria v1 tcp connect vs sing-box" 1 hysteria1_reaches_the_origin_through_a_node
    ENV_OVERRIDES=("${HY1ENV[@]}" SHADOWCORE_HY1_ECHO="$HYECHOP")
    run_ignored "hysteria v1 udp session vs sing-box (echo both ways)" 1 hysteria1_carries_a_datagram_both_ways_through_a_node
  else bad "hysteria v1: sing-box inbound did not start"; cat "$WORK/sb-hy1.log"; fi

  killwait ${PIDS[-1]}; unset 'PIDS[-1]'
  killwait ${PIDS[-1]}; unset 'PIDS[-1]'
  killwait ${PIDS[-1]}; unset 'PIDS[-1]'
  killwait ${PIDS[-1]}; unset 'PIDS[-1]'
else
  skip "hysteria vs sing-box" "sing-box not installed"
fi

# --- wireguard --------------------------------------------------------------
# DLWWireguardSocket: boringtun session over UDP (we keep the same engine via
# the boringtun crate) + a userspace IP stack — smoltcp playing lwIP. The peer
# is real wireguard-go bound to a gVisor netstack TUN, so TCP/UDP flows and
# in-tunnel DNS are all terminated by code we did not write.
echo "[interop-w2] === wireguard ==="
WGPORT=$(freeport)
WG_SRV_PRIV='+J0AvZor4kWo7fEiJ8BRi5+C26VMgtYLK7iMXVINQXc='
WG_SRV_PUB='B8Qit/mEsgE+vlJHLiLUS8Mjw2S24gQ9jB9o35L9rhg='
WG_CLI_PRIV='0F5rz6GjJt45ONcdK+Nna68aW/Vf4axVavDrkYOQRmA='
WG_CLI_PUB='gmgt9+DnBmA3zSTGIy/6qBGckucU4q2m3Q0VQY9W/GQ='
spawn "$BIN" -wg -wg-priv "$WG_SRV_PRIV" -wg-pub "$WG_CLI_PUB" \
       -wg-ip '10.99.0.1/24' -wg-dns-name wg.test "$WGPORT" >"$WORK/wg-peer.log" 2>&1
sleep 0.8
if grep -q "wg peer listening" "$WORK/wg-peer.log"; then
  WGENV=(SHADOWCORE_WG_ENDPOINT="127.0.0.1:$WGPORT" SHADOWCORE_WG_PRIV="$WG_CLI_PRIV" \
         SHADOWCORE_WG_PUB="$WG_SRV_PUB" SHADOWCORE_WG_IP="10.99.0.2/24" \
         SHADOWCORE_WG_DNS="10.99.0.1" SHADOWCORE_WG_DNSNAME="wg.test" \
         MSYS_NO_PATHCONV=1)
  ENV_OVERRIDES=("${WGENV[@]}" SHADOWCORE_WG_TARGET="10.99.0.1:80")
  run_ignored "wireguard tcp connect vs wireguard-go/gvisor" 1 wireguard_reaches_the_origin_through_the_tunnel
  ENV_OVERRIDES=("${WGENV[@]}" SHADOWCORE_WG_UDP_TARGET="10.99.0.1:15353")
  run_ignored "wireguard udp echo vs wireguard-go/gvisor" 1 wireguard_carries_a_datagram_both_ways
  ENV_OVERRIDES=("${WGENV[@]}")
  run_ignored "wireguard in-tunnel dns resolve + connect vs wireguard-go/gvisor" 1 wireguard_resolves_a_name_inside_the_tunnel
else bad "wireguard: peer did not start"; cat "$WORK/wg-peer.log"; fi
killwait ${PIDS[-1]}; unset 'PIDS[-1]'

# --- amneziawg ---------------------------------------------------------------
# DLWAmneziaWGObfuscator: the same WG session plus socket-level junk (jc random
# packets + i-tag generators), s_i per-type junk prefixes, h_i wire-type ranges
# with mac1 recomputation. The peer is amneziawg-go (aSec) bound to gVisor.
echo "[interop-w2] === amneziawg ==="
AWGPORT=$(freeport)
AWGUAPI=$'jc=3
jmin=20
jmax=60
s1=24
s2=16
h1=123456789
h2=234567890
h3=345678901
h4=456789012
i1=<b 0xdeadbeef><c>'
AWGJSON='{"jc":3,"jmin":20,"jmax":60,"s1":24,"s2":16,"h1":"123456789","h2":"234567890","h3":"345678901","h4":"456789012","i1":"<b 0xdeadbeef><c>"}'
spawn "$BIN" -awg "$AWGUAPI" -wg-priv "$WG_SRV_PRIV" -wg-pub "$WG_CLI_PUB"        -wg-ip '10.99.0.1/24' -wg-dns-name wg.test "$AWGPORT" >"$WORK/awg-peer.log" 2>&1
sleep 0.8
if grep -q "awg peer listening" "$WORK/awg-peer.log"; then
  AWGENV=("${WGENV[@]/SHADOWCORE_WG_ENDPOINT=*/SHADOWCORE_WG_ENDPOINT=127.0.0.1:$AWGPORT}"           SHADOWCORE_WG_OBFS="amneziawg" SHADOWCORE_WG_OBFSPARAM="$AWGJSON")
  ENV_OVERRIDES=("${AWGENV[@]}" SHADOWCORE_WG_TARGET="10.99.0.1:80")
  run_ignored "amneziawg tcp connect vs amneziawg-go" 1 wireguard_reaches_the_origin_through_the_tunnel
  ENV_OVERRIDES=("${AWGENV[@]}" SHADOWCORE_WG_UDP_TARGET="10.99.0.1:15353")
  run_ignored "amneziawg udp echo vs amneziawg-go" 1 wireguard_carries_a_datagram_both_ways
  ENV_OVERRIDES=("${AWGENV[@]}")
  run_ignored "amneziawg in-tunnel dns resolve + connect vs amneziawg-go" 1 wireguard_resolves_a_name_inside_the_tunnel
else bad "amneziawg: peer did not start"; cat "$WORK/awg-peer.log"; fi
killwait ${PIDS[-1]}; unset 'PIDS[-1]'

# --- mieru ------------------------------------------------------------------
# DLWMieruBackend: XChaCha20-Poly1305 sessions over TCP (implicit nonce) and
# UDP (per-packet nonce + ARQ), a SOCKS5-style open request, wrapped UDP
# datagrams, and the user-hint nonce stamp (`ota`). The peer is the real
# `mita` server (github.com/enfein/mieru) — nothing shared with our code.
echo "[interop-w2] === mieru ==="
MITA="$ROOT/../.tools/gopath/bin/mita.exe"
[ -x "$MITA" ] || MITA=$(command -v mita 2>/dev/null || true)
if [ -n "$MITA" ]; then
  MITA_TCP=$(freeport); MITA_UDP=$(freeport)
  MIERUECHOP=$(freeport)
  spawn "$BIN" -udp-echo "$MIERUECHOP" >"$WORK/mieru-udp-echo.log" 2>&1
  cat >"$WORK/mita.json" <<EOF
{"listenIPAddress":"127.0.0.1","portBindings":[{"port":$MITA_TCP,"protocol":"TCP"},{"port":$MITA_UDP,"protocol":"UDP"}],"users":[{"name":"alice","password":"secret","allowPrivateIP":true,"allowLoopbackIP":true}],"loggingLevel":"WARN"}
EOF
  spawn env MITA_UDS_PATH="$(cygpath -w "$WORK/mita.sock" 2>/dev/null || echo "$WORK/mita.sock")" \
    MITA_CONFIG_JSON_FILE="$(cygpath -w "$WORK/mita.json" 2>/dev/null || echo "$WORK/mita.json")" \
    MITA_INSECURE_UDS=1 "$MITA" run >"$WORK/mita.log" 2>&1
  # The OTA instance: same bindings + userHintIsMandatory.
  MITA_TCP_OTA=$(freeport); MITA_UDP_OTA=$(freeport)
  cat >"$WORK/mita-ota.json" <<EOF
{"listenIPAddress":"127.0.0.1","portBindings":[{"port":$MITA_TCP_OTA,"protocol":"TCP"},{"port":$MITA_UDP_OTA,"protocol":"UDP"}],"users":[{"name":"alice","password":"secret","allowPrivateIP":true,"allowLoopbackIP":true}],"advancedSettings":{"userHintIsMandatory":true},"loggingLevel":"WARN"}
EOF
  spawn env MITA_UDS_PATH="$(cygpath -w "$WORK/mita-ota.sock" 2>/dev/null || echo "$WORK/mita-ota.sock")" \
    MITA_CONFIG_JSON_FILE="$(cygpath -w "$WORK/mita-ota.json" 2>/dev/null || echo "$WORK/mita-ota.json")" \
    MITA_INSECURE_UDS=1 "$MITA" run >"$WORK/mita-ota.log" 2>&1
  sleep 1.5
  if wait_port "$MITA_TCP" && wait_port "$MITA_TCP_OTA"; then
    MIENV=(SHADOWCORE_MIERU_USER=alice SHADOWCORE_MIERU_PASSWORD=secret MSYS_NO_PATHCONV=1)
    ENV_OVERRIDES=("${MIENV[@]}" SHADOWCORE_MIERU_ENDPOINT="127.0.0.1:$MITA_TCP" \
                   SHADOWCORE_MIERU_TRANSPORT=tcp SHADOWCORE_MIERU_TARGET="127.0.0.1:$ORIGIN")
    run_ignored "mieru tcp session vs mita" 1 mieru_reaches_the_origin_through_a_node
    ENV_OVERRIDES=("${MIENV[@]}" SHADOWCORE_MIERU_ENDPOINT="127.0.0.1:$MITA_UDP" \
                   SHADOWCORE_MIERU_TRANSPORT=udp SHADOWCORE_MIERU_UDP_TARGET="127.0.0.1:$MIERUECHOP")
    run_ignored "mieru udp ARQ session vs mita (echo both ways)" 1 mieru_carries_a_datagram_both_ways_through_a_node
    ENV_OVERRIDES=("${MIENV[@]}" SHADOWCORE_MIERU_ENDPOINT="127.0.0.1:$MITA_TCP" \
                   SHADOWCORE_MIERU_TRANSPORT=tcp SHADOWCORE_MIERU_UDP_TARGET="127.0.0.1:$MIERUECHOP")
    run_ignored "mieru udp-over-tcp associate vs mita (echo both ways)" 1 mieru_carries_a_datagram_both_ways_through_a_node
    ENV_OVERRIDES=("${MIENV[@]}" SHADOWCORE_MIERU_ENDPOINT="127.0.0.1:$MITA_TCP_OTA" \
                   SHADOWCORE_MIERU_TRANSPORT=tcp SHADOWCORE_MIERU_OTA=1 \
                   SHADOWCORE_MIERU_TARGET="127.0.0.1:$ORIGIN")
    run_ignored "mieru ota user-hint vs mita (userHintIsMandatory)" 1 mieru_reaches_the_origin_through_a_node
  else bad "mieru: mita did not start"; cat "$WORK/mita.log" "$WORK/mita-ota.log" 2>/dev/null; fi
  killwait ${PIDS[-1]}; unset 'PIDS[-1]'
  killwait ${PIDS[-1]}; unset 'PIDS[-1]'
  killwait ${PIDS[-1]}; unset 'PIDS[-1]'
else
  skip "mieru vs mita" "mita not installed (go install github.com/enfein/mieru/v3/cmd/mita)"
fi

# --- ssh --------------------------------------------------------------------
# ssh_session clone: bespoke SSH-2.0 stack (banner ssh_session_1.0, full KEX
# matrix, password + PEM/OpenSSH identity auth, direct-tcpip, BadVPN-udpgw
# dialects 1/2, hpkp pinning). The peer is golang.org/x/crypto/ssh — a fully
# independent implementation.
echo "[interop-w2] === ssh ==="
SSHUDP=$(freeport)
spawn "$BIN" -udp-echo "$SSHUDP" >"$WORK/ssh-udp-echo.log" 2>&1
# authorized_keys for the pubkey leg: the RSA_PUB line of the test fixture.
grep '^RSA_PUB=' "$ROOT/src/backend/ssh/testdata/testkeys.pub" \
  | sed 's/^RSA_PUB=//' >"$WORK/ssh-authkeys.txt"
SSHPORT1=$(freeport); SSHPORT2=$(freeport)
spawn "$BIN" -ssh -ssh-user alice -ssh-pass secret \
  -ssh-pub "$(cygpath -w "$WORK/ssh-authkeys.txt" 2>/dev/null || echo "$WORK/ssh-authkeys.txt")" \
  -ssh-gw 1 "$SSHPORT1" >"$WORK/ssh-peer-v1.log" 2>&1
spawn "$BIN" -ssh -ssh-user alice -ssh-pass secret \
  -ssh-pub "$(cygpath -w "$WORK/ssh-authkeys.txt" 2>/dev/null || echo "$WORK/ssh-authkeys.txt")" \
  -ssh-gw 2 "$SSHPORT2" >"$WORK/ssh-peer-v2.log" 2>&1
sleep 1
if wait_port "$SSHPORT1" && wait_port "$SSHPORT2"; then
  SSHENV=(SHADOWCORE_SSH_USER=alice SHADOWCORE_SSH_PASSWORD=secret MSYS_NO_PATHCONV=1)
  ENV_OVERRIDES=("${SSHENV[@]}" SHADOWCORE_SSH_ENDPOINT="127.0.0.1:$SSHPORT1" \
                 SHADOWCORE_SSH_TARGET="127.0.0.1:$ORIGIN")
  run_ignored "ssh password auth + direct-tcpip vs x/crypto" 1 ssh_interop_tcp_password
  ENV_OVERRIDES=("${SSHENV[@]}" SHADOWCORE_SSH_ENDPOINT="127.0.0.1:$SSHPORT1" \
                 SHADOWCORE_SSH_TARGET="127.0.0.1:$ORIGIN" \
                 SHADOWCORE_SSH_KEYFILE="$(cygpath -w "$ROOT/src/backend/ssh/testdata/testkeys.pem" 2>/dev/null || echo "$ROOT/src/backend/ssh/testdata/testkeys.pem")")
  run_ignored "ssh rsa-pem pubkey auth vs x/crypto" 1 ssh_interop_tcp_pubkey
  SSHPIN=$(grep 'hostkey pin' "$WORK/ssh-peer-v1.log" | awk '{print $NF}')
  ENV_OVERRIDES=("${SSHENV[@]}" SHADOWCORE_SSH_ENDPOINT="127.0.0.1:$SSHPORT1" \
                 SHADOWCORE_SSH_TARGET="127.0.0.1:$ORIGIN" SHADOWCORE_SSH_HPKP="$SSHPIN")
  run_ignored "ssh hpkp host-key pinning vs x/crypto" 1 ssh_interop_hpkp
  ENV_OVERRIDES=("${SSHENV[@]}" SHADOWCORE_SSH_ENDPOINT="127.0.0.1:$SSHPORT1" \
                 SHADOWCORE_SSH_UDP=1 SHADOWCORE_SSH_UDP_TARGET="127.0.0.1:$SSHUDP")
  run_ignored "ssh udpgw v1 echo vs x/crypto" 1 ssh_interop_udp_echo
  run_ignored "ssh udpgw v1 domain via in-gw DNS fallback" 1 ssh_interop_udp_domain
  ENV_OVERRIDES=("${SSHENV[@]}" SHADOWCORE_SSH_ENDPOINT="127.0.0.1:$SSHPORT2" \
                 SHADOWCORE_SSH_UDP=2 SHADOWCORE_SSH_UDP_TARGET="127.0.0.1:$SSHUDP")
  run_ignored "ssh udpgw v2 echo vs x/crypto" 1 ssh_interop_udp_echo
  run_ignored "ssh udpgw v2 domain (atyp=3) vs x/crypto" 1 ssh_interop_udp_domain
  ENV_OVERRIDES=("${SSHENV[@]}" SHADOWCORE_SSH_ENDPOINT="127.0.0.1:$SSHPORT1" \
                 SHADOWCORE_SSH_TARGET="127.0.0.1:$ORIGIN")
  run_ignored "ssh 8MiB ramp throughput vs x/crypto" 1 ssh_interop_perf
else bad "ssh: Go peer did not start"; cat "$WORK/ssh-peer-v1.log" "$WORK/ssh-peer-v2.log" 2>/dev/null; fi
killwait ${PIDS[-1]}; unset 'PIDS[-1]'
killwait ${PIDS[-1]}; unset 'PIDS[-1]'
killwait ${PIDS[-1]}; unset 'PIDS[-1]'

# --- openconnect -------------------------------------------------------------
# OpenConnect/AnyConnect clone: TLS -> aggregate-auth XML (init/auth-request/
# auth-reply + group-select) -> CONNECT -> CSTP frames (STF\x01 hdr, type 0
# data / 3 DPD-REQ / 4 DPD-RESP / 5 disconnect / 7 keepalive), smoltcp IP
# packets inside. The peer is real ocserv running in WSL (Ubuntu-22.04,
# passwordless-root in this sandbox) — a completely independent codebase.
# The WSL-side rig is artifacts/oc_peer.py: an HTTP origin (marker + /big
# ramp), a UDP echo, and a wildcard-eth0 DNS responder, all reachable through
# the tunnel's pushed route.
echo "[interop-w2] === openconnect ==="
OC_DISTRO="${OC_DISTRO:-Ubuntu-22.04}"
OC_OK=0
if command -v wsl >/dev/null 2>&1 && MSYS_NO_PATHCONV=1 wsl -d "$OC_DISTRO" -- \
     test -x /usr/sbin/ocserv 2>/dev/null; then
  # Ensure the rig exists; it is idempotent — restart peer + ocserv.
  if MSYS_NO_PATHCONV=1 wsl -d "$OC_DISTRO" -- bash /root/ocstest/oc_setup.sh \
       >"$WORK/oc-setup.log" 2>&1; then
    OC_IP=$(MSYS_NO_PATHCONV=1 wsl -d "$OC_DISTRO" -- ip -4 -o addr show eth0 2>/dev/null \
            | awk '{print $4}' | cut -d/ -f1 | head -1)
    # CA pin as DER on the Windows side (pinned_roots reads a file path).
    MSYS_NO_PATHCONV=1 wsl -d "$OC_DISTRO" -- bash -c \
      "openssl x509 -in /root/ocstest/ca.pem -outform der -out /tmp/oc-ca.der" \
      >/dev/null 2>&1
    MSYS_NO_PATHCONV=1 wsl -d "$OC_DISTRO" -- cp /tmp/oc-ca.der \
      "$(cygpath -u "$ROOT/artifacts/oc-ca.der" 2>/dev/null || echo "/mnt/c/.../oc-ca.der")" \
      >/dev/null 2>&1
    [ -s "$ROOT/artifacts/oc-ca.der" ] && [ -n "$OC_IP" ] && OC_OK=1
  fi
fi
if [ "$OC_OK" = 1 ]; then
  OCENV=(SHADOWCORE_OC_ENDPOINT="$OC_IP:4443" SHADOWCORE_OC_USER=alice \
         SHADOWCORE_OC_PASSWORD=secret \
         SHADOWCORE_OC_CERT="$(cygpath -w "$ROOT/artifacts/oc-ca.der" 2>/dev/null || echo "$ROOT/artifacts/oc-ca.der")" \
         SHADOWCORE_OC_WRONG_CERT="$(cygpath -w "$ROOT/artifacts/oc-wrong-ca.der" 2>/dev/null || echo "$ROOT/artifacts/oc-wrong-ca.der")" \
         SHADOWCORE_OC_SNI=ocserv.test SHADOWCORE_OC_TARGET="$OC_IP:18080" \
         SHADOWCORE_OC_UDP_TARGET="$OC_IP:18081" SHADOWCORE_OC_DNS_TARGET="dns.test:18080" \
         MSYS_NO_PATHCONV=1)
  ENV_OVERRIDES=("${OCENV[@]}")
  run_ignored "openconnect cstp tcp vs ocserv" 1 oc_interop_tcp
  run_ignored "openconnect cstp udp datagrams vs ocserv" 1 oc_interop_udp
  run_ignored "openconnect in-tunnel dns vs ocserv" 1 oc_interop_dns
  run_ignored "openconnect auth failure rejected vs ocserv" 1 oc_interop_auth_failure
  run_ignored "openconnect wrong CA pin rejected vs ocserv" 1 oc_interop_wrong_cert_pin
  run_ignored "openconnect 8MiB ramp throughput vs ocserv" 1 oc_interop_perf
else
  skip "openconnect vs ocserv" "WSL $OC_DISTRO + /usr/sbin/ocserv + /root/ocstest rig not available"
fi

# --- trojan -----------------------------------------------------------------
# --- masque (cf-connect-ip) --------------------------------------------------
# Cloudflare-style CONNECT-IP clone: H3 extended CONNECT (:protocol
# cf-connect-ip, capsule-protocol ?1, ROUTE_ADVERTISEMENT capsule, IP packets
# in QUIC DATAGRAMs) with an H2 fallback (CONNECT + cf-connect-proto, capsules
# in DATA). The peer is our own interop-peer -masque / -masque-h2 mode —
# quic-go http3 / Go http2 + gVisor netstack, a fully independent codebase.
# The SPKI pin is per-run: the peer generates an ephemeral cert and prints
# masque-spki= on startup; each leg is handed the pin it was started with.
echo "[interop-w2] === masque ==="
MQP1=$(freeport); MQP2=$(freeport)
spawn "$BIN" -masque -masque-ip 10.66.0.1 -masque-dns-name dns.test "$MQP1" >"$WORK/masque-h3.log" 2>&1
spawn "$BIN" -masque-h2 -masque-ip 10.66.0.1 -masque-dns-name dns.test "$MQP2" >"$WORK/masque-h2.log" 2>&1
sleep 1
MQ_H3_PIN=$(grep -o 'masque-spki=[^ ]*' "$WORK/masque-h3.log" | cut -d= -f2)
MQ_H2_PIN=$(grep -o 'masque-spki=[^ ]*' "$WORK/masque-h2.log" | cut -d= -f2)
if [ -n "$MQ_H3_PIN" ] && [ -n "$MQ_H2_PIN" ]; then
  MQENV=(SHADOWCORE_MASQUE_DNS=10.66.0.1 SHADOWCORE_MASQUE_DNS_NAME=dns.test \
         MSYS_NO_PATHCONV=1)
  ENV_OVERRIDES=("${MQENV[@]}" SHADOWCORE_MASQUE_ENDPOINT="127.0.0.1:$MQP1" \
                 SHADOWCORE_MASQUE_PIN="$MQ_H3_PIN")
  run_ignored "masque h3 cf-connect-ip tcp vs quic-go" 1 masque_h3_tcp
  run_ignored "masque h3 ip datagrams (udp echo) vs quic-go" 1 masque_h3_udp
  run_ignored "masque h3 in-tunnel dns vs quic-go" 1 masque_h3_dns
  run_ignored "masque h3 wrong spki pin rejected" 1 masque_h3_bad_pin
  run_ignored "masque h3 dead endpoint fails" 1 masque_h3_dead_endpoint
  run_ignored "masque h3 8MiB ramp throughput vs quic-go" 1 masque_h3_perf
  ENV_OVERRIDES=("${MQENV[@]}" SHADOWCORE_MASQUE_H2_ENDPOINT="127.0.0.1:$MQP2" \
                 SHADOWCORE_MASQUE_PIN="$MQ_H2_PIN")
  run_ignored "masque h2 cf-connect-ip tcp vs go http2" 1 masque_h2_tcp
  run_ignored "masque h2 udp capsules vs go http2" 1 masque_h2_udp
  run_ignored "masque h2 8MiB ramp throughput vs go http2" 1 masque_h2_perf
else
  bad "masque: Go peer did not start"; cat "$WORK/masque-h3.log" "$WORK/masque-h2.log" 2>/dev/null
fi
killwait ${PIDS[-1]}; unset 'PIDS[-1]'
killwait ${PIDS[-1]}; unset 'PIDS[-1]'

echo "[interop-w2] === trojan ==="
TPORT=$(freeport)
spawn "$BIN" -trojan "$TPORT" >"$WORK/trojan.log" 2>&1
if wait_port "$TPORT"; then
  ENV_OVERRIDES=(SHADOWCORE_TROJAN_INTEROP="127.0.0.1:$TPORT")
  run_ignored "trojan plaintext framing vs Go" 1 trojan_backend_reaches

  # UDP associate on the same node: the Go side routes each framed packet by
  # its own address; a Go UDP echoer is the destination, so the round trip
  # proves the framing in both directions.
  TUECHOP=$(freeport)
  spawn "$BIN" -udp-echo "$TUECHOP" >"$WORK/trojan-udp-echo.log" 2>&1
  sleep 0.3   # UDP has no connect probe; a short settle is the honest check
  ENV_OVERRIDES=(SHADOWCORE_TROJAN_INTEROP="127.0.0.1:$TPORT" \
                 SHADOWCORE_INTEROP_UDP_TARGET="127.0.0.1:$TUECHOP")
  run_ignored "trojan udp associate vs Go (echo both ways)" 1 trojan_udp_carries
  killwait ${PIDS[-1]}; unset 'PIDS[-1]'
else
  bad "trojan: Go node did not start"; cat "$WORK/trojan.log"
fi
killwait ${PIDS[-1]}; unset 'PIDS[-1]'

TRELAY=$(freeport)
spawn "$BIN" -trojan -relay "$TRELAY" >"$WORK/trojan-relay.log" 2>&1
if wait_port "$TRELAY"; then
  TSC=$(freeport)
  printf 'listen=127.0.0.1:%s\nserver=Trojan,127.0.0.1,%s,shadowcore-trojan\n' \
    "$TSC" "$TRELAY" > "$WORK/sc-trojan.txt"
  spawn "$SCBIN" -config "$WORK/sc-trojan.txt" >"$WORK/sc-trojan.log" 2>&1
  if wait_port "$TSC"; then
    TBODY=$(curl -sS --max-time 30 --socks5-hostname "127.0.0.1:$TSC" "http://127.0.0.1:$ORIGIN/" 2>&1)
    [ "$TBODY" = "SHADOWCORE-ORIGIN-OK" ] && ok "trojan: curl -> SOCKS5 -> Go relay -> origin body" \
      || { bad "trojan full path ($TBODY)"; cat "$WORK/sc-trojan.log" "$WORK/trojan-relay.log"; }
  else bad "trojan: shadowcore did not start"; cat "$WORK/sc-trojan.log"; fi
  killwait ${PIDS[-1]}; unset 'PIDS[-1]'
else bad "trojan: relay node did not start"; fi
killwait ${PIDS[-1]}; unset 'PIDS[-1]'

# Trojan inside TLS, and the two negative legs that keep a TLS pass honest:
# a certificate from a different issuer must refuse, and a name the pinned
# certificate does not carry must refuse. A plaintext leg never counts here.
echo "[interop-w2] === trojan over TLS ==="
TTLS=$(freeport)
TDER="$WORK/trojan.der"
spawn "$BIN" -trojan -tls-cert "$TDER" "$TTLS" >"$WORK/trojan-tls.log" 2>&1
if wait_port "$TTLS" && [ -s "$TDER" ]; then
  ENV_OVERRIDES=(SHADOWCORE_TROJAN_TLS_INTEROP="127.0.0.1:$TTLS" SHADOWCORE_TROJAN_TLS_CERT="$TDER")
  run_ignored "trojan TLS pinned-cert vs Go" 1 trojan_over_tls_reaches

  # A second node mints a *different* self-signed certificate; pinning its DER
  # against the first node must fail the handshake.
  FPORT=$(freeport)
  FDER="$WORK/trojan-foreign.der"
  spawn "$BIN" -trojan -tls-cert "$FDER" "$FPORT" >"$WORK/trojan-foreign.log" 2>&1
  wait_port "$FPORT" || true
  [ -s "$FDER" ] || { bad "trojan: foreign cert not minted"; }
  ENV_OVERRIDES=(SHADOWCORE_TROJAN_TLS_INTEROP="127.0.0.1:$TTLS" SHADOWCORE_TROJAN_TLS_CERT_FOREIGN="$FDER")
  run_ignored "trojan TLS refuses a foreign CA" 1 trojan_tls_refuses_an_unpinned_certificate
  killwait ${PIDS[-1]}; unset 'PIDS[-1]'

  ENV_OVERRIDES=(SHADOWCORE_TROJAN_TLS_INTEROP="127.0.0.1:$TTLS" SHADOWCORE_TROJAN_TLS_CERT="$TDER")
  run_ignored "trojan TLS refuses a mismatched SNI" 1 trojan_tls_refuses_a_mismatched_name

  # UDP associate inside the pinned TLS channel: the same framed datagrams,
  # which is how a real deployment always runs them.
  TUECHOP2=$(freeport)
  spawn "$BIN" -udp-echo "$TUECHOP2" >"$WORK/trojan-tls-udp-echo.log" 2>&1
  sleep 0.3
  ENV_OVERRIDES=(SHADOWCORE_TROJAN_TLS_INTEROP="127.0.0.1:$TTLS" \
                 SHADOWCORE_TROJAN_TLS_CERT="$TDER" \
                 SHADOWCORE_INTEROP_UDP_TARGET="127.0.0.1:$TUECHOP2")
  run_ignored "trojan udp over TLS vs Go (echo both ways)" 1 trojan_udp_over_tls_carries
  killwait ${PIDS[-1]}; unset 'PIDS[-1]'

  # The whole kernel over TLS with the relay node's own certificate pinned.
  TDER2="$WORK/trojan-relay.der"
  TTLSR=$(freeport)
  spawn "$BIN" -trojan -relay -tls-cert "$TDER2" "$TTLSR" >"$WORK/trojan-tls-relay.log" 2>&1
  if wait_port "$TTLSR" && [ -s "$TDER2" ]; then
    TTLSC=$(freeport)
    TDER2_CFG=$(cygpath -m "$TDER2" 2>/dev/null || printf '%s' "$TDER2")
    printf 'listen=127.0.0.1:%s\nserver=Trojan,127.0.0.1,%s,shadowcore-trojan,,,tls\nsni=shadowcore.test\ncert=%s\n' \
      "$TTLSC" "$TTLSR" "$TDER2_CFG" > "$WORK/sc-trojan-tls.txt"
    spawn "$SCBIN" -config "$WORK/sc-trojan-tls.txt" >"$WORK/sc-trojan-tls.log" 2>&1
    if wait_port "$TTLSC"; then
      TLBODY=$(curl -sS --max-time 30 --socks5-hostname "127.0.0.1:$TTLSC" "http://127.0.0.1:$ORIGIN/" 2>&1)
      [ "$TLBODY" = "SHADOWCORE-ORIGIN-OK" ] && ok "trojan TLS: curl -> SOCKS5 -> Go relay -> origin body" \
        || { bad "trojan TLS full path ($TLBODY)"; cat "$WORK/sc-trojan-tls.log" "$WORK/trojan-tls-relay.log"; }
    else bad "trojan TLS: shadowcore did not start"; cat "$WORK/sc-trojan-tls.log"; fi
    killwait ${PIDS[-1]}; unset 'PIDS[-1]'
  else bad "trojan TLS: relay node did not start"; cat "$WORK/trojan-tls-relay.log"; fi
  killwait ${PIDS[-1]}; unset 'PIDS[-1]'
else
  bad "trojan TLS: node did not start or wrote no certificate"; cat "$WORK/trojan-tls.log"
fi
killwait ${PIDS[-1]}; unset 'PIDS[-1]'

# Trojan obfs over TLS — the two flags backendConnectWithHost maps:
# "websocket" → flag 2, the real DLWWSBackend RFC 6455 layer (masked client
# frames, unmasked server frames, ping/pong/close); "httpupgrade" → flag
# 0x20, the fake HTTP upgrade prefix then raw trojan. The Go peer frames
# server-side with its own codec.
echo "[interop-w2] === trojan obfs ==="
TWSDER="$WORK/trojan-ws.der"
TWS=$(freeport)
spawn "$BIN" -trojan -trojan-obfs websocket -tls-cert "$TWSDER" "$TWS" \
  >"$WORK/trojan-ws.log" 2>&1
if wait_port "$TWS" && [ -s "$TWSDER" ]; then
  ENV_OVERRIDES=(SHADOWCORE_TROJAN_WS_INTEROP="127.0.0.1:$TWS" \
                 SHADOWCORE_TROJAN_WS_CERT="$TWSDER")
  run_ignored "trojan websocket over TLS vs Go" 1 trojan_websocket_over_tls
else
  bad "trojan ws: node did not start"; cat "$WORK/trojan-ws.log"
fi
killwait ${PIDS[-1]}; unset 'PIDS[-1]'

THUDER="$WORK/trojan-hu.der"
THU=$(freeport)
spawn "$BIN" -trojan -trojan-obfs httpupgrade -tls-cert "$THUDER" "$THU" \
  >"$WORK/trojan-hu.log" 2>&1
if wait_port "$THU" && [ -s "$THUDER" ]; then
  ENV_OVERRIDES=(SHADOWCORE_TROJAN_HU_INTEROP="127.0.0.1:$THU" \
                 SHADOWCORE_TROJAN_HU_CERT="$THUDER")
  run_ignored "trojan httpupgrade over TLS vs Go" 1 trojan_httpupgrade_over_tls
else
  bad "trojan httpupgrade: node did not start"; cat "$WORK/trojan-hu.log"
fi
killwait ${PIDS[-1]}; unset 'PIDS[-1]'

# --- vmess / vless, against two independent implementations -----------------
# Xray is a production implementation nobody here wrote; sing-box is a second
# one. The crypto lives inside these protocols, so agreement with a peer that
# shares no notes is the evidence - a self-written server would prove nothing.
echo "[interop-w2] === vmess / vless ==="
UUID="de305d54-75b4-431b-adb2-eb6b9e546014"
# The UDP legs aim at a Go echoer the vmess nodes forward to; spawn it once
# for both independent implementations.
VUECHOP=$(freeport)
spawn "$BIN" -udp-echo "$VUECHOP" >"$WORK/vmess-udp-echo.log" 2>&1
sleep 0.3   # UDP has no connect probe; a short settle is the honest check
if command -v xray >/dev/null; then
  for PROTO in vless vmess; do
    NPORT=$(freeport)
    if [ "$PROTO" = "vless" ]; then
      SETTINGS="{\"clients\":[{\"id\":\"$UUID\"}],\"decryption\":\"none\"}"
      ENVVAR=SHADOWCORE_VLESS_INTEROP; FILTER=vless_carries
    else
      SETTINGS="{\"clients\":[{\"id\":\"$UUID\",\"alterId\":0}]}"
      ENVVAR=SHADOWCORE_VMESS_INTEROP; FILTER=vmess_carries
    fi
    printf '{"log":{"loglevel":"warning"},"inbounds":[{"listen":"127.0.0.1","port":%s,"protocol":"%s","settings":%s}],"outbounds":[{"protocol":"freedom"}]}\n' \
      "$NPORT" "$PROTO" "$SETTINGS" > "$WORK/xr-$PROTO.json"
    spawn xray -c "$WORK/xr-$PROTO.json" >"$WORK/xr-$PROTO.log" 2>&1
    if wait_port "$NPORT"; then
      ENV_OVERRIDES=("$ENVVAR=127.0.0.1:$NPORT" SHADOWCORE_INTEROP_UUID="$UUID" \
                     SHADOWCORE_INTEROP_TARGET="127.0.0.1:$ORIGIN")
      run_ignored "$PROTO vs Xray (body both ways)" 1 "$FILTER"
      ENV_OVERRIDES=("$ENVVAR=127.0.0.1:$NPORT" \
                     SHADOWCORE_INTEROP_UUID="$UUID" \
                     SHADOWCORE_INTEROP_UDP_TARGET="127.0.0.1:$VUECHOP")
      if [ "$PROTO" = "vmess" ]; then
        run_ignored "vmess udp vs Xray (echo both ways)" 1 vmess_udp_carries
      else
        run_ignored "vless uot vs Xray (echo both ways)" 1 vless_udp_carries
      fi
    else
      bad "$PROTO: xray inbound did not start"; tail -5 "$WORK/xr-$PROTO.log"
    fi
    killwait ${PIDS[-1]}; unset 'PIDS[-1]'
  done
else
  skip "vless vs Xray" "xray not installed"
  skip "vmess vs Xray" "xray not installed"
fi

# --- vless + flow=xtls-rprx-vision vs Xray -----------------------------------
# XTLS Vision rides a TLS transport, so the inbound needs a cert pair — the
# same `-mint-cert` shape the anytls/tuic legs use. The client pins the minted
# CA; Xray's vision parser validates the [uuid][cmd][dlen][plen] frames.
echo "[interop-w2] === vless vision ==="
if command -v xray >/dev/null; then
  "$BIN" -mint-cert shadowcore.test "$WORK/vision-cert.pem" "$WORK/vision-key.pem" "$WORK/vision-ca.der" \
    || bad "vision: mint-cert failed"
  VWCERT=$(cygpath -m "$PWD/$WORK/vision-cert.pem" 2>/dev/null || echo "$PWD/$WORK/vision-cert.pem")
  VWKEY=$(cygpath -m "$PWD/$WORK/vision-key.pem" 2>/dev/null || echo "$PWD/$WORK/vision-key.pem")
  VWCA=$(cygpath -m "$PWD/$WORK/vision-ca.der" 2>/dev/null || echo "$PWD/$WORK/vision-ca.der")
  VPORT=$(freeport)
  printf '{"log":{"loglevel":"warning"},"inbounds":[{"listen":"127.0.0.1","port":%s,"protocol":"vless","settings":{"clients":[{"id":"%s","flow":"xtls-rprx-vision"}],"decryption":"none"},"streamSettings":{"security":"tls","tlsSettings":{"certificates":[{"certificateFile":"%s","keyFile":"%s"}],"alpn":["http/1.1"]}}}],"outbounds":[{"protocol":"freedom"}]}\n' \
    "$VPORT" "$UUID" "$VWCERT" "$VWKEY" > "$WORK/xr-vless-vision.json"
  spawn xray -c "$WORK/xr-vless-vision.json" >"$WORK/xr-vless-vision.log" 2>&1
  if wait_port "$VPORT"; then
    ENV_OVERRIDES=(SHADOWCORE_VLESS_VISION_INTEROP="127.0.0.1:$VPORT" \
                   SHADOWCORE_INTEROP_UUID="$UUID" \
                   SHADOWCORE_INTEROP_TARGET="127.0.0.1:$ORIGIN" \
                   SHADOWCORE_INTEROP_CERT="$VWCA" \
                   SHADOWCORE_INTEROP_SNI="shadowcore.test")
    run_ignored "vless vision vs Xray (body both ways)" 1 vless_vision_carries
  else
    bad "vless-vision: xray inbound did not start"; tail -5 "$WORK/xr-vless-vision.log"
  fi
  killwait ${PIDS[-1]}; unset 'PIDS[-1]'
else
  skip "vless vision vs Xray" "xray not installed"
fi

if command -v sing-box >/dev/null; then
  for PROTO in vless vmess; do
    NPORT=$(freeport)
    if [ "$PROTO" = "vless" ]; then
      USERS="[{\"uuid\":\"$UUID\"}]"; ENVVAR=SHADOWCORE_VLESS_INTEROP; FILTER=vless_carries
    else
      USERS="[{\"uuid\":\"$UUID\",\"alterId\":0}]"; ENVVAR=SHADOWCORE_VMESS_INTEROP; FILTER=vmess_carries
    fi
    printf '{"log":{"level":"warn"},"inbounds":[{"type":"%s","tag":"in","listen":"127.0.0.1","listen_port":%s,"users":%s}],"outbounds":[{"type":"direct","tag":"out"}]}\n' \
      "$PROTO" "$NPORT" "$USERS" > "$WORK/sb-$PROTO.json"
    spawn sing-box run -c "$WORK/sb-$PROTO.json" >"$WORK/sb-$PROTO.log" 2>&1
    if wait_port "$NPORT"; then
      ENV_OVERRIDES=("$ENVVAR=127.0.0.1:$NPORT" SHADOWCORE_INTEROP_UUID="$UUID" \
                     SHADOWCORE_INTEROP_TARGET="127.0.0.1:$ORIGIN")
      run_ignored "$PROTO vs sing-box (body both ways)" 1 "$FILTER"
      ENV_OVERRIDES=("$ENVVAR=127.0.0.1:$NPORT" \
                     SHADOWCORE_INTEROP_UUID="$UUID" \
                     SHADOWCORE_INTEROP_UDP_TARGET="127.0.0.1:$VUECHOP")
      if [ "$PROTO" = "vmess" ]; then
        run_ignored "vmess udp vs sing-box (echo both ways)" 1 vmess_udp_carries
      else
        run_ignored "vless uot vs sing-box (echo both ways)" 1 vless_udp_carries
      fi
    else
      bad "$PROTO: sing-box inbound did not start"; tail -5 "$WORK/sb-$PROTO.log"
    fi
    killwait ${PIDS[-1]}; unset 'PIDS[-1]'
  done
else
  skip "vless vs sing-box" "sing-box not installed"
  skip "vmess vs sing-box" "sing-box not installed"
fi
killwait ${PIDS[-1]}; unset 'PIDS[-1]'   # the vmess udp echo

# VMess/VLESS obfs transports vs Xray: `websocket` rides real RFC 6455 frames
# (flag 0x20 → DLWWSBackend), `?ed=2048` embeds the request head base64url'd
# in Sec-WebSocket-Protocol, `httpupgrade` is the fake upgrade prefix then
# raw stream (flag 0x40000). The path env values are /-rooted: MSYS path
# conversion must stay off or the GET line is rewritten to a Windows path.
echo "[interop-w2] === vmess / vless obfs ==="
if command -v xray >/dev/null; then
  VWS=$(freeport)
  printf '{"log":{"loglevel":"warning"},"inbounds":[{"listen":"127.0.0.1","port":%s,"protocol":"vmess","settings":{"clients":[{"id":"%s","alterId":0}]},"streamSettings":{"network":"ws","wsSettings":{"path":"/ws"}}}],"outbounds":[{"protocol":"freedom"}]}\n' \
    "$VWS" "$UUID" > "$WORK/xr-vmess-ws.json"
  spawn xray -c "$WORK/xr-vmess-ws.json" >"$WORK/xr-vmess-ws.log" 2>&1
  if wait_port "$VWS"; then
    ENV_OVERRIDES=(MSYS_NO_PATHCONV=1 SHADOWCORE_VMESS_WS_INTEROP="127.0.0.1:$VWS" \
                   SHADOWCORE_INTEROP_UUID="$UUID" SHADOWCORE_INTEROP_TARGET="127.0.0.1:$ORIGIN" \
                   SHADOWCORE_INTEROP_PATH="/ws")
    run_ignored "vmess websocket vs Xray" 1 vmess_over_websocket_reaches
    ENV_OVERRIDES=(MSYS_NO_PATHCONV=1 SHADOWCORE_VMESS_WSED_INTEROP="127.0.0.1:$VWS" \
                   SHADOWCORE_INTEROP_UUID="$UUID" SHADOWCORE_INTEROP_TARGET="127.0.0.1:$ORIGIN" \
                   SHADOWCORE_INTEROP_PATH="/ws?ed=2048")
    run_ignored "vmess websocket +ed vs Xray" 1 vmess_over_websocket_early_data
  else
    bad "vmess-ws: xray inbound did not start"; tail -5 "$WORK/xr-vmess-ws.log"
  fi
  killwait ${PIDS[-1]}; unset 'PIDS[-1]'

  VHU=$(freeport)
  printf '{"log":{"loglevel":"warning"},"inbounds":[{"listen":"127.0.0.1","port":%s,"protocol":"vmess","settings":{"clients":[{"id":"%s","alterId":0}]},"streamSettings":{"network":"httpupgrade","httpupgradeSettings":{"path":"/hu"}}}],"outbounds":[{"protocol":"freedom"}]}\n' \
    "$VHU" "$UUID" > "$WORK/xr-vmess-hu.json"
  spawn xray -c "$WORK/xr-vmess-hu.json" >"$WORK/xr-vmess-hu.log" 2>&1
  if wait_port "$VHU"; then
    ENV_OVERRIDES=(MSYS_NO_PATHCONV=1 SHADOWCORE_VMESS_HU_INTEROP="127.0.0.1:$VHU" \
                   SHADOWCORE_INTEROP_UUID="$UUID" SHADOWCORE_INTEROP_TARGET="127.0.0.1:$ORIGIN" \
                   SHADOWCORE_INTEROP_PATH="/hu")
    run_ignored "vmess httpupgrade vs Xray" 1 vmess_over_httpupgrade_reaches
  else
    bad "vmess-hu: xray inbound did not start"; tail -5 "$WORK/xr-vmess-hu.log"
  fi
  killwait ${PIDS[-1]}; unset 'PIDS[-1]'

  # flag 0x10 `obfs=http`: the request head rides as the GET body under
  # Content-Length (httpRequstWrap:&buf), and the response headers are
  # prepended to the first upstream bytes — the read side strips them
  # lazily (flags & 8 && !(flags & 4) in backendParseData). Xray's tcp
  # header.type=http is the same one-time model, and it validates only
  # the request URI against its template.
  VHTTP=$(freeport)
  printf '{"log":{"loglevel":"warning"},"inbounds":[{"listen":"127.0.0.1","port":%s,"protocol":"vmess","settings":{"clients":[{"id":"%s","alterId":0}]},"streamSettings":{"network":"tcp","tcpSettings":{"header":{"type":"http","request":{"version":"1.1","method":"GET","path":["/"],"headers":{"Host":["www.baidu.com"],"User-Agent":["curl/7.0.0"],"Accept-Encoding":["gzip"],"Connection":["keep-alive"]}},"response":{"version":"1.1","status":"200","reason":"OK","headers":{"Content-Type":["text/html"]}}}}}}],"outbounds":[{"protocol":"freedom"}]}\n' \
    "$VHTTP" "$UUID" > "$WORK/xr-vmess-http.json"
  spawn xray -c "$WORK/xr-vmess-http.json" >"$WORK/xr-vmess-http.log" 2>&1
  if wait_port "$VHTTP"; then
    ENV_OVERRIDES=(MSYS_NO_PATHCONV=1 SHADOWCORE_VMESS_HTTP_INTEROP="127.0.0.1:$VHTTP" \
                   SHADOWCORE_INTEROP_UUID="$UUID" SHADOWCORE_INTEROP_TARGET="127.0.0.1:$ORIGIN" \
                   SHADOWCORE_INTEROP_PATH="/")
    run_ignored "vmess http vs Xray" 1 vmess_over_http_reaches
  else
    bad "vmess-http: xray inbound did not start"; tail -5 "$WORK/xr-vmess-http.log"
  fi
  killwait ${PIDS[-1]}; unset 'PIDS[-1]'

  LWS=$(freeport)
  printf '{"log":{"loglevel":"warning"},"inbounds":[{"listen":"127.0.0.1","port":%s,"protocol":"vless","settings":{"clients":[{"id":"%s"}],"decryption":"none"},"streamSettings":{"network":"ws","wsSettings":{"path":"/ws"}}}],"outbounds":[{"protocol":"freedom"}]}\n' \
    "$LWS" "$UUID" > "$WORK/xr-vless-ws.json"
  spawn xray -c "$WORK/xr-vless-ws.json" >"$WORK/xr-vless-ws.log" 2>&1
  if wait_port "$LWS"; then
    ENV_OVERRIDES=(MSYS_NO_PATHCONV=1 SHADOWCORE_VLESS_WS_INTEROP="127.0.0.1:$LWS" \
                   SHADOWCORE_INTEROP_UUID="$UUID" SHADOWCORE_INTEROP_TARGET="127.0.0.1:$ORIGIN" \
                   SHADOWCORE_INTEROP_PATH="/ws")
    run_ignored "vless websocket vs Xray" 1 vless_over_websocket_reaches
  else
    bad "vless-ws: xray inbound did not start"; tail -5 "$WORK/xr-vless-ws.log"
  fi
  killwait ${PIDS[-1]}; unset 'PIDS[-1]'

  LHU=$(freeport)
  printf '{"log":{"loglevel":"warning"},"inbounds":[{"listen":"127.0.0.1","port":%s,"protocol":"vless","settings":{"clients":[{"id":"%s"}],"decryption":"none"},"streamSettings":{"network":"httpupgrade","httpupgradeSettings":{"path":"/hu"}}}],"outbounds":[{"protocol":"freedom"}]}\n' \
    "$LHU" "$UUID" > "$WORK/xr-vless-hu.json"
  spawn xray -c "$WORK/xr-vless-hu.json" >"$WORK/xr-vless-hu.log" 2>&1
  if wait_port "$LHU"; then
    ENV_OVERRIDES=(MSYS_NO_PATHCONV=1 SHADOWCORE_VLESS_HU_INTEROP="127.0.0.1:$LHU" \
                   SHADOWCORE_INTEROP_UUID="$UUID" SHADOWCORE_INTEROP_TARGET="127.0.0.1:$ORIGIN" \
                   SHADOWCORE_INTEROP_PATH="/hu")
    run_ignored "vless httpupgrade vs Xray" 1 vless_over_httpupgrade_reaches
  else
    bad "vless-hu: xray inbound did not start"; tail -5 "$WORK/xr-vless-hu.log"
  fi
  killwait ${PIDS[-1]}; unset 'PIDS[-1]'

  LHTTP=$(freeport)
  printf '{"log":{"loglevel":"warning"},"inbounds":[{"listen":"127.0.0.1","port":%s,"protocol":"vless","settings":{"clients":[{"id":"%s"}],"decryption":"none"},"streamSettings":{"network":"tcp","tcpSettings":{"header":{"type":"http","request":{"version":"1.1","method":"GET","path":["/"],"headers":{"Host":["www.baidu.com"],"User-Agent":["curl/7.0.0"],"Accept-Encoding":["gzip"],"Connection":["keep-alive"]}},"response":{"version":"1.1","status":"200","reason":"OK","headers":{"Content-Type":["text/html"]}}}}}}],"outbounds":[{"protocol":"freedom"}]}\n' \
    "$LHTTP" "$UUID" > "$WORK/xr-vless-http.json"
  spawn xray -c "$WORK/xr-vless-http.json" >"$WORK/xr-vless-http.log" 2>&1
  if wait_port "$LHTTP"; then
    ENV_OVERRIDES=(MSYS_NO_PATHCONV=1 SHADOWCORE_VLESS_HTTP_INTEROP="127.0.0.1:$LHTTP" \
                   SHADOWCORE_INTEROP_UUID="$UUID" SHADOWCORE_INTEROP_TARGET="127.0.0.1:$ORIGIN" \
                   SHADOWCORE_INTEROP_PATH="/")
    run_ignored "vless http vs Xray" 1 vless_over_http_reaches
  else
    bad "vless-http: xray inbound did not start"; tail -5 "$WORK/xr-vless-http.log"
  fi
  killwait ${PIDS[-1]}; unset 'PIDS[-1]'
else
  skip "vmess/vless obfs vs Xray" "xray not installed"
fi

# `obfs=mkcp` — the `DLWMkcpConnection` transport: ARQ/reliable segments over
# UDP (conv/cmd/opt framing, FNV+xor scrambler or seed-AES-128-GCM, optional
# obfs header prefix). Xray removed the legacy `kcpSettings.header`/`seed`
# fields; its `finalmask.udp` mask list carries the same wire layers:
# `mkcp-original` is the FNV scrambler, `mkcp-aes128gcm` is the seed cipher
# (SHA-256(password)[0..16]), `header-*` the obfs prefixes. Xray's
# headerManagerConn.WriteTo applies the list right-to-left (each entry's
# Size() reserves leading space), so the outermost layer goes FIRST:
# [header, crypt] yields obfs ‖ crypt(payload), matching PacketTunnel's
# `seal → obfs.serialize → send` emit order.
echo "[interop-w2] === vmess mkcp ==="
if command -v xray >/dev/null; then
  # name | finalmask.udp list | options JSON our side
  MKCP_VARIANTS=(
    'none|[{"type":"mkcp-original"}]|{}'
    'seed|[{"type":"mkcp-aes128gcm","settings":{"password":"interop-seed"}}]|{"seed":"interop-seed"}'
    'utp|[{"type":"header-utp"},{"type":"mkcp-original"}]|{"header":"utp"}'
    'srtp|[{"type":"header-srtp"},{"type":"mkcp-original"}]|{"header":"srtp"}'
    'wechat|[{"type":"header-wechat"},{"type":"mkcp-original"}]|{"header":"wechat-video"}'
    'dtls|[{"type":"header-dtls"},{"type":"mkcp-original"}]|{"header":"dtls"}'
    'wireguard|[{"type":"header-wireguard"},{"type":"mkcp-original"}]|{"header":"wireguard"}'
    'dns|[{"type":"header-dns"},{"type":"mkcp-original"}]|{"header":"dns"}'
  )
  for VARIANT in "${MKCP_VARIANTS[@]}"; do
    LEG="${VARIANT%%|*}"; REST="${VARIANT#*|}"
    FM="${REST%%|*}"; OPTS="${REST#*|}"
    KPORT=$(freeport)
    printf '{"log":{"loglevel":"warning"},"inbounds":[{"listen":"127.0.0.1","port":%s,"protocol":"vmess","settings":{"clients":[{"id":"%s","alterId":0}]},"streamSettings":{"network":"mkcp","kcpSettings":{"mtu":1350,"tti":50},"finalmask":{"udp":%s}}}],"outbounds":[{"protocol":"freedom"}]}\n' \
      "$KPORT" "$UUID" "$FM" > "$WORK/xr-vmess-mkcp-$LEG.json"
    spawn xray -c "$WORK/xr-vmess-mkcp-$LEG.json" >"$WORK/xr-vmess-mkcp-$LEG.log" 2>&1
    sleep 0.4   # UDP listener — no connect probe; the settle is the check
    if kill -0 "${PIDS[-1]}" 2>/dev/null; then
      ENV_OVERRIDES=(SHADOWCORE_VMESS_MKCP_INTEROP="127.0.0.1:$KPORT" \
                     SHADOWCORE_INTEROP_UUID="$UUID" \
                     SHADOWCORE_INTEROP_TARGET="127.0.0.1:$ORIGIN" \
                     SHADOWCORE_INTEROP_MKCP_OPTIONS="$OPTS")
      run_ignored "vmess mkcp($LEG) vs Xray" 1 vmess_over_mkcp_reaches
    else
      bad "vmess-mkcp($LEG): xray inbound did not start"; tail -8 "$WORK/xr-vmess-mkcp-$LEG.log"
    fi
    killwait ${PIDS[-1]}; unset 'PIDS[-1]'
  done
else
  skip "vmess mkcp vs Xray" "xray not installed"
fi

# `obfs=quic` — the isSingleQuic socket type (DLWQuicSocket): the vmess AEAD
# head + `none`-security unmasked frames ride one QUIC bidi stream. The peer
# is the Go quic-go leg, which decodes the head independently (auth-id CRC,
# nested HMAC KDF, sealed length/head) and relays `none` frames both ways.
# `settings[115]=2` forces security off and keeps the SHAKE masker off.
VQUIC=$(freeport)
spawn "$BIN" -vmess-quic -vmess-uuid "$UUID" \
  -tls-cert "$WORK/vmessquic.der" "$VQUIC" >"$WORK/vmess-quic.log" 2>&1
if wait_port "$VQUIC" && [ -f "$WORK/vmessquic.der" ]; then
  ENV_OVERRIDES=(SHADOWCORE_VMESS_QUIC_INTEROP="127.0.0.1:$VQUIC" \
                 SHADOWCORE_INTEROP_UUID="$UUID" \
                 SHADOWCORE_INTEROP_CERT="$WORK/vmessquic.der" \
                 SHADOWCORE_INTEROP_SNI="vmess-quic.test" \
                 SHADOWCORE_INTEROP_TARGET="127.0.0.1:$ORIGIN")
  run_ignored "vmess obfs=quic vs Go quic-go node" 1 vmess_over_quic_reaches
else
  bad "vmess-quic: Go node did not start"; tail -5 "$WORK/vmess-quic.log"
fi
killwait ${PIDS[-1]}; unset 'PIDS[-1]'

# Same isSingleQuic socket for the VLESS class — plaintext head on the QUIC
# stream, `[0][0]` response head, raw relay both ways.
VQUIC=$(freeport)
spawn "$BIN" -vless-quic -vmess-uuid "$UUID" \
  -tls-cert "$WORK/vlessquic.der" "$VQUIC" >"$WORK/vless-quic.log" 2>&1
if wait_port "$VQUIC" && [ -f "$WORK/vlessquic.der" ]; then
  ENV_OVERRIDES=(SHADOWCORE_VLESS_QUIC_INTEROP="127.0.0.1:$VQUIC" \
                 SHADOWCORE_INTEROP_UUID="$UUID" \
                 SHADOWCORE_INTEROP_CERT="$WORK/vlessquic.der" \
                 SHADOWCORE_INTEROP_SNI="vless-quic.test" \
                 SHADOWCORE_INTEROP_TARGET="127.0.0.1:$ORIGIN")
  run_ignored "vless obfs=quic vs Go quic-go node" 1 vless_over_quic_reaches
else
  bad "vless-quic: Go node did not start"; tail -5 "$WORK/vless-quic.log"
fi
killwait ${PIDS[-1]}; unset 'PIDS[-1]'

# `obfs=h2`/`grpc` — the supportsHTTP2 session (DLWHTTP2Session): one TLS
# transport (ALPN h2), each member conn a `PUT`/`POST` stream, the vmess or
# vless head+body inside DATA — gRPC wraps every payload as
# `00 || len:4BE || 0A || varint || bytes`. The peer is the Go harness's h2
# server, which deparses that dialect and runs the same vmess/vless codecs
# the QUIC legs use. security=none + tls keeps the body the plain
# `[len][payload]` frame; the cert pin comes from -tls-cert.
VH2=$(freeport)
spawn "$BIN" -vmess-h2 -vmess-uuid "$UUID" \
  -tls-cert "$WORK/vmessh2.der" "$VH2" >"$WORK/vmess-h2.log" 2>&1
if wait_port "$VH2" && [ -f "$WORK/vmessh2.der" ]; then
  ENV_OVERRIDES=(SHADOWCORE_VMESS_H2_INTEROP="127.0.0.1:$VH2" \
                 SHADOWCORE_INTEROP_UUID="$UUID" \
                 SHADOWCORE_INTEROP_CERT="$WORK/vmessh2.der" \
                 SHADOWCORE_INTEROP_TARGET="127.0.0.1:$ORIGIN")
  run_ignored "vmess obfs=h2 vs Go h2 node" 2 vmess_over_h2
else
  bad "vmess-h2: Go node did not start"; tail -5 "$WORK/vmess-h2.log"
fi
killwait ${PIDS[-1]}; unset 'PIDS[-1]'

VGRPC=$(freeport)
spawn "$BIN" -vmess-grpc -vmess-uuid "$UUID" \
  -tls-cert "$WORK/vmessgrpc.der" "$VGRPC" >"$WORK/vmess-grpc.log" 2>&1
if wait_port "$VGRPC" && [ -f "$WORK/vmessgrpc.der" ]; then
  ENV_OVERRIDES=(SHADOWCORE_VMESS_GRPC_INTEROP="127.0.0.1:$VGRPC" \
                 SHADOWCORE_INTEROP_UUID="$UUID" \
                 SHADOWCORE_INTEROP_CERT="$WORK/vmessgrpc.der" \
                 SHADOWCORE_INTEROP_TARGET="127.0.0.1:$ORIGIN")
  run_ignored "vmess obfs=grpc vs Go h2 node" 1 vmess_over_grpc
else
  bad "vmess-grpc: Go node did not start"; tail -5 "$WORK/vmess-grpc.log"
fi
killwait ${PIDS[-1]}; unset 'PIDS[-1]'

LH2=$(freeport)
spawn "$BIN" -vless-h2 -vmess-uuid "$UUID" \
  -tls-cert "$WORK/vlessh2.der" "$LH2" >"$WORK/vless-h2.log" 2>&1
if wait_port "$LH2" && [ -f "$WORK/vlessh2.der" ]; then
  ENV_OVERRIDES=(SHADOWCORE_VLESS_H2_INTEROP="127.0.0.1:$LH2" \
                 SHADOWCORE_INTEROP_UUID="$UUID" \
                 SHADOWCORE_INTEROP_CERT="$WORK/vlessh2.der" \
                 SHADOWCORE_INTEROP_TARGET="127.0.0.1:$ORIGIN")
  run_ignored "vless obfs=h2 vs Go h2 node" 1 vless_over_h2
else
  bad "vless-h2: Go node did not start"; tail -5 "$WORK/vless-h2.log"
fi
killwait ${PIDS[-1]}; unset 'PIDS[-1]'

LGRPC=$(freeport)
spawn "$BIN" -vless-grpc -vmess-uuid "$UUID" \
  -tls-cert "$WORK/vlessgrpc.der" "$LGRPC" >"$WORK/vless-grpc.log" 2>&1
if wait_port "$LGRPC" && [ -f "$WORK/vlessgrpc.der" ]; then
  ENV_OVERRIDES=(SHADOWCORE_VLESS_GRPC_INTEROP="127.0.0.1:$LGRPC" \
                 SHADOWCORE_INTEROP_UUID="$UUID" \
                 SHADOWCORE_INTEROP_CERT="$WORK/vlessgrpc.der" \
                 SHADOWCORE_INTEROP_TARGET="127.0.0.1:$ORIGIN")
  run_ignored "vless obfs=grpc vs Go h2 node" 1 vless_over_grpc
else
  bad "vless-grpc: Go node did not start"; tail -5 "$WORK/vless-grpc.log"
fi
killwait ${PIDS[-1]}; unset 'PIDS[-1]'

# --- socks5 udp associate ---------------------------------------------------
# Two legs: the direct backend to a Go UDP echoer (address parsing, the
# per-destination relay map, the reply-header rebuild), then the SS backend to
# a Go SS UDP node that decrypts salt || seal(zero-nonce, addr || payload) and
# answers as the destination - the wire format checked by a second
# implementation in both directions.
echo "[interop-w2] === socks5 udp associate ==="
UECHOP=$(freeport)
spawn "$BIN" -udp-echo "$UECHOP" >"$WORK/udp-echo.log" 2>&1
"$PY" -c 'import socket,sys,time
s=socket.socket(socket.AF_INET,socket.SOCK_DGRAM);s.settimeout(0.05)
for _ in range(60):
    try:
        s.sendto(b"k",("127.0.0.1",int(sys.argv[1])))
        s.recvfrom(8); sys.exit(0)
    except OSError: time.sleep(0.05)
sys.exit(1)' "$UECHOP" || bad "udp echo node did not start"
UDSC=$(freeport)
printf 'listen=127.0.0.1:%s\nserver=direct\n' "$UDSC" > "$WORK/sc-udp-direct.txt"
spawn "$SCBIN" -config "$WORK/sc-udp-direct.txt" >"$WORK/sc-udp-direct.log" 2>&1
if wait_port "$UDSC"; then
  if "$BIN" -udp-assoc "127.0.0.1:$UDSC" "127.0.0.1:$UECHOP" >"$WORK/udp-assoc-direct.log" 2>&1; then
    ok "udp associate -> direct -> Go echo"
    sed 's/^/    client: /' "$WORK/udp-assoc-direct.log"
  else bad "udp associate via direct"; cat "$WORK/udp-assoc-direct.log" "$WORK/sc-udp-direct.log"; fi
else bad "udp-direct: shadowcore did not start"; cat "$WORK/sc-udp-direct.log"; fi
killwait ${PIDS[-1]}; unset 'PIDS[-1]'

# PacketTunnel's SS datagrams are UDP-over-TCP (`uot`), never native UDP —
# the only honest peer for the full-path leg is a UoT-capable inbound, and
# sing-box serves the magic host with independent code.
if command -v sing-box >/dev/null; then
  SSUP=$(freeport)
  printf '{"log":{"level":"warn"},"inbounds":[{"type":"shadowsocks","tag":"in","listen":"127.0.0.1","listen_port":%s,"method":"aes-256-gcm","password":"shadowcore-interop"}],"outbounds":[{"type":"direct","tag":"out"}]}\n' \
    "$SSUP" > "$WORK/sb-ss-udp.json"
  spawn sing-box run -c "$WORK/sb-ss-udp.json" >"$WORK/sb-ss-udp.log" 2>&1
  SSUDPSC_PORT=$(freeport)
  printf 'listen=127.0.0.1:%s\nserver=Shadowsocks,127.0.0.1,%s,shadowcore-interop,aes-256-gcm,,,uot=1\n' \
    "$SSUDPSC_PORT" "$SSUP" > "$WORK/sc-udp-ss.txt"
  spawn "$SCBIN" -config "$WORK/sc-udp-ss.txt" >"$WORK/sc-udp-ss.log" 2>&1
  if wait_port "$SSUDPSC_PORT"; then
    if "$BIN" -udp-assoc "127.0.0.1:$SSUDPSC_PORT" "127.0.0.1:$UECHOP" >"$WORK/udp-assoc-ss.log" 2>&1; then
      ok "udp associate -> SS UoT -> sing-box -> echo"
      sed 's/^/    client: /' "$WORK/udp-assoc-ss.log"
    else bad "udp associate via SS"; cat "$WORK/udp-assoc-ss.log" "$WORK/sc-udp-ss.log" "$WORK/sb-ss-udp.log"; fi
  else bad "udp-ss: shadowcore did not start"; cat "$WORK/sc-udp-ss.log"; fi
  killwait ${PIDS[-1]}; unset 'PIDS[-1]'
  killwait ${PIDS[-1]}; unset 'PIDS[-1]'
else
  skip "udp associate via SS (UoT)" "sing-box not installed"
fi
killwait ${PIDS[-1]}; unset 'PIDS[-1]'   # udp echo

# --- dns --------------------------------------------------------------------
# The Go node writes replies by hand: same evidence as the other legs. Its log
# shows one answered query where a second ask is served from the cache.
echo "[interop-w2] === dns ==="
DPORT=$(freeport)
spawn "$BIN" -dns "$DPORT" >"$WORK/dns.log" 2>&1
if wait_port "$DPORT"; then
  ENV_OVERRIDES=(SHADOWCORE_DNS_INTEROP="127.0.0.1:$DPORT" SHADOWCORE_DNS_NAME="shadowcore.test" \
                 SHADOWCORE_DNS_ANSWER="203.0.113.9")
  run_ignored "dns udp vs Go node" 1 resolves_through_the_go_dns_node
  ENV_OVERRIDES=(SHADOWCORE_DNS_TCP="127.0.0.1:$DPORT" SHADOWCORE_DNS_NAME="shadowcore.test" \
                 SHADOWCORE_DNS_ANSWER="203.0.113.9")
  run_ignored "dns tcp vs Go node" 1 resolves_over_tcp_through_the_go_dns_node
else
  bad "dns: Go node did not start"; tail -5 "$WORK/dns.log"
fi
killwait ${PIDS[-1]}; unset 'PIDS[-1]'

# DoT: ALPN "dot", the two-byte framing inside TLS. The node mints a
# certificate no public root can prove, so the pass leg runs under
# `skip-cert-verify` - and the leg right after proves the option is the only
# thing that makes it pass, because the same exchange without it must refuse.
echo "[interop-w2] === dns over tls ==="
TPORT=$(freeport)
spawn "$BIN" -dot "$TPORT" >"$WORK/dot.log" 2>&1
if wait_port "$TPORT"; then
  ENV_OVERRIDES=(SHADOWCORE_DNS_DOT="127.0.0.1:$TPORT" SHADOWCORE_DNS_NAME="shadowcore.test" \
                 SHADOWCORE_DNS_ANSWER="203.0.113.9")
  run_ignored "dot vs Go node (skip-cert-verify)" 1 resolves_over_tls_through_the_go_dot_node
  run_ignored "dot refuses an untrusted cert" 1 dot_refuses_a_certificate
else
  bad "dot: Go node did not start"; tail -5 "$WORK/dot.log"
fi
killwait ${PIDS[-1]}; unset 'PIDS[-1]'

# DoH: the DLWDohSocket port - ALPN picks the leg. The first node offers
# [h2 http/1.1] so Go's net/http serves real HTTP/2 (HPACK fields, the
# SETTINGS/PING dance none of this project wrote); the second is restricted
# to http/1.1 to force the verbatim POST path. Both run under
# skip-cert-verify because the node mints its own certificate.
echo "[interop-w2] === dns over https ==="
HPORT=$(freeport)
spawn "$BIN" -doh -tls-cert "$WORK/doh.der" "$HPORT" >"$WORK/doh-h2.log" 2>&1
if wait_port "$HPORT"; then
  ENV_OVERRIDES=(SHADOWCORE_DOH_H2="127.0.0.1:$HPORT")
  run_ignored "doh h2 vs Go node" 1 resolves_over_http2_through_the_go_doh_node
else
  bad "doh: Go node did not start"; tail -5 "$WORK/doh-h2.log"
fi
killwait ${PIDS[-1]}; unset 'PIDS[-1]'
HPORT=$(freeport)
spawn "$BIN" -doh-h1 -tls-cert "$WORK/doh-h1.der" "$HPORT" >"$WORK/doh-h1.log" 2>&1
if wait_port "$HPORT"; then
  ENV_OVERRIDES=(SHADOWCORE_DOH_H1="127.0.0.1:$HPORT")
  run_ignored "doh http/1.1 vs Go node" 1 resolves_over_http1_through_the_go_doh_node
else
  bad "doh-h1: Go node did not start"; tail -5 "$WORK/doh-h1.log"
fi
killwait ${PIDS[-1]}; unset 'PIDS[-1]'

# Snell: the DLWSnellBackend port. The Go node implements the same contract
# from the decompile with independent crypto - argon2id(psk, iv) for the
# v4/v5 record layer, the Shadowsocks stream for v3 - so a pass means the
# wire shape, not this project's code, is what both sides share. TCP relays
# to the origin; UDP echoes through the per-record [01][addr][payload] form.
echo "[interop-w2] === snell ==="
SNECHOP=$(freeport)
spawn "$BIN" -udp-echo "$SNECHOP" >"$WORK/snell-udp-echo.log" 2>&1
sleep 0.3
for SVER in 5 3; do
  SNPORT=$(freeport)
  spawn "$BIN" -snell -snell-version "$SVER" -snell-psk snell-psk "$SNPORT" \
    >"$WORK/snell-v$SVER.log" 2>&1
  if wait_port "$SNPORT"; then
    ENV_OVERRIDES=(SHADOWCORE_SNELL_INTEROP="127.0.0.1:$SNPORT" \
                   SHADOWCORE_ORIGIN="127.0.0.1:$ORIGIN")
    if [ "$SVER" -ge 4 ]; then
      run_ignored "snell v$SVER tcp vs Go node" 1 snell45_tcp
    else
      run_ignored "snell v$SVER tcp vs Go node" 1 snell3_tcp
    fi
    ENV_OVERRIDES=(SHADOWCORE_SNELL_INTEROP="127.0.0.1:$SNPORT" \
                   SHADOWCORE_INTEROP_UDP_TARGET="127.0.0.1:$SNECHOP")
    if [ "$SVER" -ge 4 ]; then
      run_ignored "snell v$SVER udp vs Go node" 1 snell45_udp
    else
      run_ignored "snell v$SVER udp vs Go node" 1 snell3_udp
    fi
  else
    bad "snell v$SVER: Go node did not start"; tail -5 "$WORK/snell-v$SVER.log"
  fi
  killwait ${PIDS[-1]}; unset 'PIDS[-1]'
done

# Snell v6: the same handshake over all three v6Mode record layers. `shaped`
# is the psk-seeded distribution (prefix lengths, pad targets, IV scatter,
# pad<->payload mixing); `unshaped` is the record layer with pad 0;
# `unsafe-raw` is plaintext records (no AEAD at all).
for SMODE in shaped unshaped unsafe-raw; do
  SNPORT=$(freeport)
  spawn "$BIN" -snell -snell-version 6 -snell-psk snell-psk -snell-mode "$SMODE" "$SNPORT" \
    >"$WORK/snell-v6-$SMODE.log" 2>&1
  if wait_port "$SNPORT"; then
    TFILT="snell6_${SMODE%%-*}_tcp"; [ "$SMODE" = "unsafe-raw" ] && TFILT=snell6_raw_tcp
    ENV_OVERRIDES=(SHADOWCORE_SNELL_INTEROP="127.0.0.1:$SNPORT" \
                   SHADOWCORE_ORIGIN="127.0.0.1:$ORIGIN")
    run_ignored "snell v6 $SMODE tcp vs Go node" 1 "$TFILT"
    UFILT="snell6_${SMODE%%-*}_udp"; [ "$SMODE" = "unsafe-raw" ] && UFILT=snell6_raw_udp
    ENV_OVERRIDES=(SHADOWCORE_SNELL_INTEROP="127.0.0.1:$SNPORT" \
                   SHADOWCORE_INTEROP_UDP_TARGET="127.0.0.1:$SNECHOP")
    run_ignored "snell v6 $SMODE udp vs Go node" 1 "$UFILT"
  else
    bad "snell v6 $SMODE: Go node did not start"; tail -5 "$WORK/snell-v6-$SMODE.log"
  fi
  killwait ${PIDS[-1]}; unset 'PIDS[-1]'
done
killwait ${PIDS[-1]}; unset 'PIDS[-1]'   # the snell udp echo

# Snell obfs (A16): LABEL_29's `obfs=http`→flag 4 (the first ciphertext
# rides as a GET body, the 200-OK prologue is stripped lazily) and
# `obfs=tls`→flag 8 (the fake ClientHello / `17 03 03` record disguise).
# Both apply to the legacy v1–v5 streams only, on TCP and on the
# TCP-carried UDP channel. The Go peer unwraps the same disguises with
# its own codec, so a pass is wire-shape agreement, not shared code.
for combo in "1 http" "1 tls" "3 http" "3 tls" "4 http" "4 tls" "5 http" "5 tls"; do
  set -- $combo; OVER=$1; OB=$2
  SNPORT=$(freeport)
  spawn "$BIN" -snell -snell-version "$OVER" -snell-psk snell-psk \
    -snell-obfs "$OB" "$SNPORT" >"$WORK/snell-v$OVER-$OB.log" 2>&1
  if wait_port "$SNPORT"; then
    ENV_OVERRIDES=(SHADOWCORE_SNELL_INTEROP="127.0.0.1:$SNPORT" \
                   SHADOWCORE_ORIGIN="127.0.0.1:$ORIGIN")
    run_ignored "snell v$OVER obfs=$OB tcp vs Go node" 1 "snell${OVER}_${OB}_tcp"
  else
    bad "snell v$OVER obfs=$OB: Go node did not start"; tail -5 "$WORK/snell-v$OVER-$OB.log"
  fi
  killwait ${PIDS[-1]}; unset 'PIDS[-1]'
done

# The UDP channel is the same stream connect, so the disguise covers it.
SNECHOP=$(freeport)
spawn "$BIN" -udp-echo "$SNECHOP" >"$WORK/snell-obfs-udp-echo.log" 2>&1
sleep 0.3
for combo in "3 http" "5 tls"; do
  set -- $combo; OVER=$1; OB=$2
  SNPORT=$(freeport)
  spawn "$BIN" -snell -snell-version "$OVER" -snell-psk snell-psk \
    -snell-obfs "$OB" "$SNPORT" >"$WORK/snell-v$OVER-$OB-udp.log" 2>&1
  if wait_port "$SNPORT"; then
    ENV_OVERRIDES=(SHADOWCORE_SNELL_INTEROP="127.0.0.1:$SNPORT" \
                   SHADOWCORE_INTEROP_UDP_TARGET="127.0.0.1:$SNECHOP")
    run_ignored "snell v$OVER obfs=$OB udp vs Go node" 1 "snell${OVER}_${OB}_udp"
  else
    bad "snell v$OVER obfs=$OB udp: Go node did not start"; tail -5 "$WORK/snell-v$OVER-$OB-udp.log"
  fi
  killwait ${PIDS[-1]}; unset 'PIDS[-1]'
done
killwait ${PIDS[-1]}; unset 'PIDS[-1]'   # the obfs udp echo

# selfTLS on a legacy path: `obfs=ssl` sets no LABEL_29 flag — the whole
# socket is pinned-cert TLS and the record layer rides inside it.
SNPORT=$(freeport)
spawn "$BIN" -snell -snell-version 4 -snell-psk snell-psk \
  -tls-cert "$WORK/snellselftls.der" "$SNPORT" >"$WORK/snell-v4-ssl.log" 2>&1
if wait_port "$SNPORT"; then
  ENV_OVERRIDES=(SHADOWCORE_SNELL_INTEROP="127.0.0.1:$SNPORT" \
                 SHADOWCORE_SNELL_SESSION_CERT="$WORK/snellselftls.der" \
                 SHADOWCORE_ORIGIN="127.0.0.1:$ORIGIN")
  run_ignored "snell v4 selfTLS tcp vs Go node" 1 snell4_selftls
else
  bad "snell v4 selfTLS: Go node did not start"; tail -5 "$WORK/snell-v4-ssl.log"
fi
killwait ${PIDS[-1]}; unset 'PIDS[-1]'

# Snell sessions (`DLWSnellSession`): v2 is always a record-framed session
# conn (SS record stream); v4–v6 become one under `reuse=true` on their own
# record layers. The anchor is a CONNECT to the server itself; members are
# sequential cmd-5 records delimited by empty-record FINs.
SNPORT=$(freeport)
spawn "$BIN" -snell -snell-version 2 -snell-psk snell-psk "$SNPORT" \
  >"$WORK/snell-v2.log" 2>&1
if wait_port "$SNPORT"; then
  ENV_OVERRIDES=(SHADOWCORE_SNELL_INTEROP="127.0.0.1:$SNPORT" \
                 SHADOWCORE_ORIGIN="127.0.0.1:$ORIGIN")
  run_ignored "snell v2 session tcp vs Go node" 1 snell2_session
else
  bad "snell v2: Go node did not start"; tail -5 "$WORK/snell-v2.log"
fi
killwait ${PIDS[-1]}; unset 'PIDS[-1]'

SNPORT=$(freeport)
spawn "$BIN" -snell -snell-version 4 -snell-reuse -snell-psk snell-psk "$SNPORT" \
  >"$WORK/snell-v4sess.log" 2>&1
if wait_port "$SNPORT"; then
  ENV_OVERRIDES=(SHADOWCORE_SNELL_INTEROP="127.0.0.1:$SNPORT" \
                 SHADOWCORE_ORIGIN="127.0.0.1:$ORIGIN")
  run_ignored "snell v4 reuse session tcp vs Go node" 1 snell4_reuse
else
  bad "snell v4 session: Go node did not start"; tail -5 "$WORK/snell-v4sess.log"
fi
killwait ${PIDS[-1]}; unset 'PIDS[-1]'

SNPORT=$(freeport)
spawn "$BIN" -snell -snell-version 5 -snell-reuse -snell-psk snell-psk \
  -tls-cert "$WORK/snellsession.der" "$SNPORT" >"$WORK/snell-v5sess.log" 2>&1
if wait_port "$SNPORT"; then
  ENV_OVERRIDES=(SHADOWCORE_SNELL_INTEROP="127.0.0.1:$SNPORT" \
                 SHADOWCORE_SNELL_SESSION_CERT="$WORK/snellsession.der" \
                 SHADOWCORE_ORIGIN="127.0.0.1:$ORIGIN")
  run_ignored "snell v5 reuse session over TLS vs Go node" 1 snell5_reuse
else
  bad "snell v5 session: Go node did not start"; tail -5 "$WORK/snell-v5sess.log"
fi
killwait ${PIDS[-1]}; unset 'PIDS[-1]'

for SMODE in shaped unshaped unsafe-raw; do
  SNPORT=$(freeport)
  spawn "$BIN" -snell -snell-version 6 -snell-reuse -snell-psk snell-psk \
    -snell-mode "$SMODE" "$SNPORT" >"$WORK/snell-v6sess-$SMODE.log" 2>&1
  if wait_port "$SNPORT"; then
    TFILT="snell6_${SMODE%%-*}_reuse"; [ "$SMODE" = "unsafe-raw" ] && TFILT=snell6_raw_reuse
    ENV_OVERRIDES=(SHADOWCORE_SNELL_INTEROP="127.0.0.1:$SNPORT" \
                   SHADOWCORE_ORIGIN="127.0.0.1:$ORIGIN")
    run_ignored "snell v6 $SMODE reuse session tcp vs Go node" 1 "$TFILT"
  else
    bad "snell v6 $SMODE session: Go node did not start"
    tail -5 "$WORK/snell-v6sess-$SMODE.log"
  fi
  killwait ${PIDS[-1]}; unset 'PIDS[-1]'
done

# Socks5/HTTP: the DLWSocksBackend/DLWHTTPBackend ports. The Go node is an
# independent server - its own greeting/auth/reply codec - so a pass proves
# the wire contract rather than this project's code. Legs: no-auth CONNECT,
# user/pass (RFC 1929) CONNECT, UDP ASSOCIATE datagrams, SSocks5 over pinned
# TLS, plain CONNECT, and HTTPS CONNECT over pinned TLS.
echo "[interop-w2] === socks5/http ==="
S5ECHOP=$(freeport)
spawn "$BIN" -udp-echo "$S5ECHOP" >"$WORK/socks5-udp-echo.log" 2>&1
sleep 0.3
S5PORT=$(freeport)
spawn "$BIN" -socks5 "$S5PORT" >"$WORK/socks5.log" 2>&1
if wait_port "$S5PORT"; then
  ENV_OVERRIDES=(SHADOWCORE_SOCKS5_INTEROP="127.0.0.1:$S5PORT" \
                 SHADOWCORE_ORIGIN="127.0.0.1:$ORIGIN")
  run_ignored "socks5 no-auth tcp vs Go node" 1 socks5_tcp_round_trips_through_the_go_node
  ENV_OVERRIDES=(SHADOWCORE_SOCKS5_INTEROP="127.0.0.1:$S5PORT" \
                 SHADOWCORE_INTEROP_UDP_TARGET="127.0.0.1:$S5ECHOP")
  run_ignored "socks5 udp associate vs Go node" 1 socks5_udp_carries
else
  bad "socks5: Go node did not start"; tail -5 "$WORK/socks5.log"
fi
killwait ${PIDS[-1]}; unset 'PIDS[-1]'
killwait ${PIDS[-1]}; unset 'PIDS[-1]'   # the socks5 udp echo

S5PORT=$(freeport)
spawn "$BIN" -socks5 -socks5-user alice -socks5-pass hunter2 "$S5PORT" \
  >"$WORK/socks5-auth.log" 2>&1
if wait_port "$S5PORT"; then
  ENV_OVERRIDES=(SHADOWCORE_SOCKS5_INTEROP="127.0.0.1:$S5PORT" \
                 SHADOWCORE_SOCKS5_USER=alice SHADOWCORE_SOCKS5_PASS=hunter2 \
                 SHADOWCORE_ORIGIN="127.0.0.1:$ORIGIN")
  run_ignored "socks5 user/pass tcp vs Go node" 1 socks5_tcp_round_trips_through_the_go_node
else
  bad "socks5-auth: Go node did not start"; tail -5 "$WORK/socks5-auth.log"
fi
killwait ${PIDS[-1]}; unset 'PIDS[-1]'

S5PORT=$(freeport)
spawn "$BIN" -socks5 -tls-cert "$WORK/ssocks5.der" "$S5PORT" \
  >"$WORK/ssocks5.log" 2>&1
if wait_port "$S5PORT"; then
  ENV_OVERRIDES=(SHADOWCORE_SSOCKS5_INTEROP="127.0.0.1:$S5PORT" \
                 SHADOWCORE_SSOCKS5_CERT="$WORK/ssocks5.der" \
                 SHADOWCORE_ORIGIN="127.0.0.1:$ORIGIN")
  run_ignored "ssocks5 tcp over TLS vs Go node" 1 ssocks5_tcp_round_trips
else
  bad "ssocks5: Go node did not start"; tail -5 "$WORK/ssocks5.log"
fi
killwait ${PIDS[-1]}; unset 'PIDS[-1]'

HPORT=$(freeport)
spawn "$BIN" -http-connect "$HPORT" >"$WORK/http-connect.log" 2>&1
if wait_port "$HPORT"; then
  ENV_OVERRIDES=(SHADOWCORE_HTTP_INTEROP="127.0.0.1:$HPORT" \
                 SHADOWCORE_ORIGIN="127.0.0.1:$ORIGIN")
  run_ignored "http connect vs Go node" 1 http_connect_tcp_round_trips
else
  bad "http-connect: Go node did not start"; tail -5 "$WORK/http-connect.log"
fi
killwait ${PIDS[-1]}; unset 'PIDS[-1]'

HPORT=$(freeport)
spawn "$BIN" -http-connect -tls-cert "$WORK/httpsconnect.der" "$HPORT" \
  >"$WORK/https-connect.log" 2>&1
if wait_port "$HPORT"; then
  ENV_OVERRIDES=(SHADOWCORE_HTTPS_INTEROP="127.0.0.1:$HPORT" \
                 SHADOWCORE_HTTPS_CERT="$WORK/httpsconnect.der" \
                 SHADOWCORE_ORIGIN="127.0.0.1:$ORIGIN")
  run_ignored "https connect over TLS vs Go node" 1 https_connect_tcp_round_trips
else
  bad "https-connect: Go node did not start"; tail -5 "$WORK/https-connect.log"
fi
killwait ${PIDS[-1]}; unset 'PIDS[-1]'

# Brook: the DLWBrookBackend port — HKDF-SHA256(password, salt12, "brook")
# subkeys under AES-256-GCM records capped at 2014, and the request head's
# timestamp parity selecting TCP (even) vs datagram association (odd). The Go
# node derives the same keys with x/crypto-free stdlib HKDF, so a pass proves
# the wire contract rather than this project's code.
echo "[interop-w2] === brook ==="
BKECHOP=$(freeport)
spawn "$BIN" -udp-echo "$BKECHOP" >"$WORK/brook-udp-echo.log" 2>&1
sleep 0.3
BKPORT=$(freeport)
spawn "$BIN" -brook -brook-pass shadowcore-brook-psk "$BKPORT" \
  >"$WORK/brook.log" 2>&1
if wait_port "$BKPORT"; then
  ENV_OVERRIDES=(SHADOWCORE_BROOK="127.0.0.1:$BKPORT" \
                 SHADOWCORE_ORIGIN="127.0.0.1:$ORIGIN")
  run_ignored "brook tcp vs Go node" 1 brook_tcp_round_trips
  ENV_OVERRIDES=(SHADOWCORE_BROOK="127.0.0.1:$BKPORT" \
                 SHADOWCORE_UDP_ECHO="127.0.0.1:$BKECHOP")
  run_ignored "brook udp assoc vs Go node" 1 brook_udp_echoes
else
  bad "brook: Go node did not start"; tail -5 "$WORK/brook.log"
fi
killwait ${PIDS[-1]}; unset 'PIDS[-1]'

# Brook ws: the shared httpRequstWrap layer in front of the same records —
# GET + Upgrade: websocket out, a 101 in, then the encrypted stream raw
# (no WebSocket frames), per the PacketTunnel disassembly.
BKWSPORT=$(freeport)
spawn "$BIN" -brook -brook-pass shadowcore-brook-psk -brook-obfs ws "$BKWSPORT" \
  >"$WORK/brook-ws.log" 2>&1
if wait_port "$BKWSPORT"; then
  ENV_OVERRIDES=(SHADOWCORE_BROOK_WS="127.0.0.1:$BKWSPORT" \
                 SHADOWCORE_ORIGIN="127.0.0.1:$ORIGIN")
  run_ignored "brook ws tcp vs Go node" 1 brook_ws_tcp_round_trips
else
  bad "brook ws: Go node did not start"; tail -5 "$WORK/brook-ws.log"
fi
killwait ${PIDS[-1]}; unset 'PIDS[-1]'

# Brook wss: the same wrap under pinned-certificate TLS (flags 2|4 in
# backendConnectWithHost); the node mints brook.test into $BROOKDER.
BROOKDER="$WORK/brook.der"
BKWSSPORT=$(freeport)
spawn "$BIN" -brook -brook-pass shadowcore-brook-psk -brook-obfs wss \
  -tls-cert "$BROOKDER" "$BKWSSPORT" >"$WORK/brook-wss.log" 2>&1
if wait_port "$BKWSSPORT"; then
  ENV_OVERRIDES=(SHADOWCORE_BROOK_WSS="127.0.0.1:$BKWSSPORT" \
                 SHADOWCORE_BROOK_WSS_CERT="$BROOKDER" \
                 SHADOWCORE_ORIGIN="127.0.0.1:$ORIGIN")
  run_ignored "brook wss tcp vs Go node" 1 brook_wss_tcp_round_trips
else
  bad "brook wss: Go node did not start"; tail -5 "$WORK/brook-wss.log"
fi
killwait ${PIDS[-1]}; unset 'PIDS[-1]'

killwait ${PIDS[-1]}; unset 'PIDS[-1]'   # the brook udp echo

# --- memory TUN -------------------------------------------------------------
# The in-process legs above already drive loopback TUN -> smoltcp -> stream
# FSM -> node. This leg adds the binary's own device check and the loopback
# unit tests that are not node-dependent, counted like every other filter.
echo "[interop-w2] === memory tun ==="
if "$SCBIN" -tun-loopback >"$WORK/tun-loopback.log" 2>&1; then
  ok "binary -tun-loopback device check"
  sed 's/^/    /' "$WORK/tun-loopback.log"
else
  bad "binary -tun-loopback"; cat "$WORK/tun-loopback.log"
fi
ENV_OVERRIDES=()
if cargo test --quiet loopback >"$WORK/tun-tests.log" 2>&1; then
  GOT=$(grep -E '^test result' "$WORK/tun-tests.log" | tail -1 | sed -E 's/.*\. ([0-9]+) passed.*/\1/')
  grep -E '^test result' "$WORK/tun-tests.log" | sed 's/^/    /'
  [ "${GOT:-0}" -ge 2 ] && ok "loopback device pair tests ($GOT)" \
    || bad "loopback device tests matched ${GOT:-0} (< 2)"
else
  bad "loopback device tests"; cat "$WORK/tun-tests.log"
fi
# The in-process TUN suite: loopback device -> smoltcp -> F5 stream FSM ->
# backend, no external node. 20 tests today; a drop means a test went missing,
# which is exactly what a counted filter exists to catch.
if cargo test --quiet tunnel::tests >"$WORK/tun-suite.log" 2>&1; then
  GOT=$(grep -E '^test result' "$WORK/tun-suite.log" | tail -1 | sed -E 's/.*\. ([0-9]+) passed.*/\1/')
  grep -E '^test result' "$WORK/tun-suite.log" | sed 's/^/    /'
  [ "${GOT:-0}" -ge 20 ] && ok "memory-TUN in-process suite ($GOT tests)" \
    || bad "memory-TUN suite matched ${GOT:-0} (< 20)"
else
  bad "memory-TUN in-process suite"; cat "$WORK/tun-suite.log"
fi

# --- gate self-test: a stalled peer must be a bounded FAIL ------------------
# A listener that accepts and then never sends a byte exercises the leg
# deadline: the leg must be killed and counted, the log must be kept, and the
# gate must still reach its summary. If this leg "passes" by hanging forever
# the gate would never finish - which is exactly what it must not do.
echo "[interop-w2] === self-test: stalled peer ==="
STALLP=$(freeport)
spawn "$PY" -u -c 'import socket,sys,threading,time
s=socket.socket();s.setsockopt(socket.SOL_SOCKET,socket.SO_REUSEADDR,1)
s.bind(("127.0.0.1",int(sys.argv[1])));s.listen(8)
def hold(c):
    time.sleep(600);c.close()
while True:
    c,_=s.accept();threading.Thread(target=hold,args=(c,),daemon=True).start()' \
  "$STALLP" >"$WORK/stall.log" 2>&1
if wait_port "$STALLP"; then
  ENV_OVERRIDES=(SHADOWCORE_TROJAN_INTEROP="127.0.0.1:$STALLP")
  SLOG="$WORK/selftest-stall.log"
  run_leg_timed "$SLOG" 15 trojan_backend_reaches
  if [ $? -eq 2 ]; then
    ok "self-test: stalled peer killed at the 15s deadline, log kept"
    tail -2 "$SLOG" | sed 's/^/    /'
  else
    bad "self-test: stalled peer was not bounded (rc != timeout)"
    tail -10 "$SLOG" | sed 's/^/    /'
  fi
else
  bad "self-test: stall listener did not start"
fi
killwait ${PIDS[-1]}; unset 'PIDS[-1]'

# --- vless encryption (mlkem768x25519plus) -----------------------------------
# The Go peer runs an independent BLAKE3/ML-KEM-768/X25519 server: our
# client flight must open there, its server flight must open here, and a
# record echo proves the whole KDF/nonce/CTR chain end-to-end. The peer
# prints the client's public ENC_SPEC on stdout before READY.
echo "[interop-w2] === vless-encryption ==="
for AUTH in native xorpub random; do
  VPORT=$(freeport)
  spawn "$BIN" -vless-enc "$AUTH" -vless-enc-aead aes "$VPORT" >"$WORK/ve-$AUTH.log" 2>&1
  if wait_port "$VPORT"; then
    VSPEC=$(grep -m1 'ENC_SPEC=' "$WORK/ve-$AUTH.log" | cut -d= -f2-)
    ENV_OVERRIDES=(SHADOWCORE_VLESSENC_INTEROP="127.0.0.1:$VPORT" \
                   SHADOWCORE_VLESSENC_SPEC="$VSPEC" SHADOWCORE_VLESSENC_AEAD=aes)
    run_ignored "vless-enc $AUTH+aes vs independent Go peer" 1 \
      vless_enc_wire_interop_with_go_peer
  else
    bad "vless-enc-$AUTH: Go peer did not start"; cat "$WORK/ve-$AUTH.log"
  fi
done
VPORT=$(freeport)
spawn "$BIN" -vless-enc random -vless-enc-aead chacha "$VPORT" >"$WORK/ve-chacha.log" 2>&1
if wait_port "$VPORT"; then
  VSPEC=$(grep -m1 'ENC_SPEC=' "$WORK/ve-chacha.log" | cut -d= -f2-)
  ENV_OVERRIDES=(SHADOWCORE_VLESSENC_INTEROP="127.0.0.1:$VPORT" \
                 SHADOWCORE_VLESSENC_SPEC="$VSPEC" SHADOWCORE_VLESSENC_AEAD=chacha)
  run_ignored "vless-enc random+chacha vs independent Go peer" 1 \
    vless_enc_wire_interop_with_go_peer
else
  bad "vless-enc-chacha: Go peer did not start"; cat "$WORK/ve-chacha.log"
fi

# 0-RTT resumption: conn 1 harvests the peer's ticket, conn 2 resumes.
VPORT=$(freeport)
spawn "$BIN" -vless-enc native -vless-enc-aead aes "$VPORT" >"$WORK/ve-0rtt.log" 2>&1
if wait_port "$VPORT"; then
  VSPEC=$(grep -m1 'ENC_SPEC=' "$WORK/ve-0rtt.log" | cut -d= -f2- | sed 's/\.1rtt\./.0rtt./')
  ENV_OVERRIDES=(SHADOWCORE_VLESSENC_INTEROP="127.0.0.1:$VPORT" \
                 SHADOWCORE_VLESSENC_SPEC="$VSPEC" SHADOWCORE_VLESSENC_AEAD=aes)
  run_ignored "vless-enc 0rtt resume vs independent Go peer" 1 \
    vless_enc_0rtt_interop_with_go_peer
else
  bad "vless-enc-0rtt: Go peer did not start"; cat "$WORK/ve-0rtt.log"
fi

# Perf leg: 8 MiB pipelined through the record echo, byte-verified.
VPORT=$(freeport)
spawn "$BIN" -vless-enc native -vless-enc-aead aes "$VPORT" >"$WORK/ve-perf.log" 2>&1
if wait_port "$VPORT"; then
  VSPEC=$(grep -m1 'ENC_SPEC=' "$WORK/ve-perf.log" | cut -d= -f2-)
  ENV_OVERRIDES=(SHADOWCORE_VLESSENC_INTEROP="127.0.0.1:$VPORT" \
                 SHADOWCORE_VLESSENC_SPEC="$VSPEC" SHADOWCORE_VLESSENC_AEAD=aes)
  run_ignored "vless-enc perf (8MiB echo, byte-verified)" 1 \
    vless_enc_perf_through_a_peer
else
  bad "vless-enc-perf: Go peer did not start"; cat "$WORK/ve-perf.log"
fi

# --- summary ----------------------------------------------------------------
echo "[interop-w2] ================== summary =================="
for l in "${LEGS[@]}"; do echo "  $l"; done
for l in "${LEGS[@]}"; do note "leg: $l"; done
FAILS=$(printf '%s\n' "${LEGS[@]}" | grep -c '^FAIL' || true)
SKIPS=$(printf '%s\n' "${LEGS[@]}" | grep -c '^SKIP' || true)
note "result: fails=$FAILS skips=$SKIPS"
echo "[interop-w2] legs=${#LEGS[@]} fails=$FAILS skips=$SKIPS"
if [ "$FAILS" -gt 0 ]; then
  echo "[interop-w2] FAIL"
  exit 1
fi
if [ "$SKIPS" -gt 0 ]; then
  echo "[interop-w2] INCOMPLETE - $SKIPS leg(s) skipped; the gate is not fully verified"
  exit 3
fi
echo "[interop-w2] PASS"
exit 0
