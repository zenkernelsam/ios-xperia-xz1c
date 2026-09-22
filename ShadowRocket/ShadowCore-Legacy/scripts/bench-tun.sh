#!/usr/bin/env bash
# F9's transparent case: throughput through a **real utun**, one kernel at a time.
#
# Why this is a separate script from bench.sh: that one measures the SOCKS path, which the plan
# itself calls the wrong base ("基准必须是真实数据路径（TUN→lwIP→流→AEAD→出站）"). Here the client's
# bytes go into a utun device, are terminated by the kernel's own user-space TCP, and leave through
# a real Shadowsocks AEAD outbound - the path F2-F5 live on. bench.sh's tun case was never
# implemented (its own header says so); this is that case.
#
# The shape, and why it needs one route and no more:
#
#   client (this host)  --route 198.18.0.0/15-->  utunN  --read-->  kernel under test
#                                                                   |  dials <name or fake ip>
#                                                                   v
#                                                       ss exit (our Go node, -origin)
#                                                                   |
#                                                                   v
#                                                       origin (python3 http.server, blob.bin)
#
#   * The utun is point-to-point (`ifconfig utunN inet 10.9.0.1 10.9.0.2`), so the *default route is
#     never touched* and a failure cannot take the machine's network away. The single route added is
#     the kernel's fake-IP pool, and cleanup deletes exactly the routes it added.
#   * The client asks the kernel for a fake address first (`dig @<kernel> -p 53`) because that is the
#     engine's own path: the address stands for a name, the kernel relays the *name*
#     (`isFakeIp` -> `domainOfAddress:` -> `isDomain = 1`), and the exit resolves it. ShadowCore turns
#     the fake address back into `edge.test` by itself; Xray and sing-box dial the fake address, which
#     is why the exit takes `-origin` and dials the real origin either way.
#   * One connection at a time, like bench.sh's `1` in CONNS_LIST: this case is about the tunnel's own
#     cost, and the concurrency scaling curve is a separate measurement.
#
# Usage (needs root: a utun and a route):
#   sudo SIZE_MB=64 RUNS=5 KERNELS="shadowcore singbox xray" bash scripts/bench-tun.sh
#   DRY_RUN=1 bash scripts/bench-tun.sh        # print the plan, touch nothing
#   KERNELS=direct bash scripts/bench-tun.sh   # the baseline only: no root, no route, no kernel
#   PREFLIGHT=1 bash scripts/bench-tun.sh      # check the three configs; also no root (make preflight)
set -uo pipefail
cd "$(dirname "$0")/.."

SIZE_MB=${SIZE_MB:-64}
RUNS=${RUNS:-5}
CIPHER=${CIPHER:-aes-256-gcm}
KERNELS=${KERNELS:-"shadowcore singbox xray"}
DRY_RUN=${DRY_RUN:-0}
# KEEP=1 leaves the generated configs and logs behind instead of deleting them, which is how an
# adapter's schema is checked with `sing-box check` / `xray -test` before anyone runs this as root.
KEEP=${KEEP:-0}
# PREFLIGHT=1 checks the three adapters' configs against the tools that own their schemas and stops
# before any of it is run as root: it is the only part of this script that a gate can run.
PREFLIGHT=${PREFLIGHT:-0}
PASSWORD="shadowcore-bench"

# The address plan. 198.18.0.0/15 is the kernel's default fake-IP pool (RFC 2544 space, so it cannot
# collide with anything real), and the /30 pair is what `-tun-selftest` uses.
FAKE_CIDR=${FAKE_CIDR:-198.18.0.0/15}
# The address plan_check probes to see whether the pool is already routed. A knob so the check itself
# can be tested both ways (a routed probe must be refused).
FAKE_PROBE=${FAKE_PROBE:-198.18.0.1}
TUN_HOST_IP=10.9.0.1
TUN_KERNEL_IP=10.9.0.2
TUN_PREFIX=30
ORIGIN_NAME="edge.test"
PROXY_PORT=$(python3 -c 'import socket;s=socket.socket();s.bind(("127.0.0.1",0));print(s.getsockname()[1]);s.close()')
ORIGIN_PORT=$(python3 -c 'import socket;s=socket.socket();s.bind(("127.0.0.1",0));print(s.getsockname()[1]);s.close()')
SS_PORT=$(python3 -c 'import socket;s=socket.socket();s.bind(("127.0.0.1",0));print(s.getsockname()[1]);s.close()')

TMP=$(mktemp -d)
PIDS=()
ROUTES=()
DEVICE=""

# Everything this script changed, undone in reverse. Routes are deleted by the exact destination that
# was added, so a route this script did not add cannot be removed by it.
cleanup() {
  for p in "${PIDS[@]:-}"; do kill "$p" 2>/dev/null; done
  wait 2>/dev/null
  for r in "${ROUTES[@]:-}"; do route -n delete -net "$r" >/dev/null 2>&1; done
  if [ -n "$DEVICE" ]; then ifconfig "$DEVICE" down >/dev/null 2>&1; fi
  if [ "$KEEP" = 1 ]; then echo "[bench-tun] kept $TMP (KEEP=1)"; else rm -rf "$TMP"; fi
}
trap cleanup EXIT INT TERM

freeport() { python3 -c 'import socket;s=socket.socket();s.bind(("127.0.0.1",0));print(s.getsockname()[1]);s.close()'; }
wait_port() {
  for _ in $(seq 1 100); do
    python3 -c 'import socket,sys;s=socket.socket();sys.exit(0 if s.connect_ex(("127.0.0.1",int(sys.argv[1])))==0 else 1)' "$1" && return 0
    kill -0 "$2" 2>/dev/null || return 1
    sleep 0.1
  done
  return 1
}
cpu_seconds() {
  ps -o time= -p "$1" 2>/dev/null | python3 -c '
import sys
t = sys.stdin.read().strip()
if not t: print(0.0); raise SystemExit
d, _, frac = t.replace("-", ":").rpartition(".")
parts = [float(x) for x in d.split(":")]
print(sum(v * 60 ** i for i, v in enumerate(reversed(parts))) + float("0." + (frac or "0")))'
}
median() { python3 -c '
import statistics, sys
xs = [float(x) for x in sys.argv[1:]]
print(statistics.median(xs) if xs else float("nan"))' "$@"; }

# run <cmd...>: in a dry run it is printed instead of executed, which is how the plan is reviewable
# without root.
run() {
  if [ "$DRY_RUN" = 1 ]; then printf '  would run: %s\n' "$*"; return 0; fi
  "$@"
}

add_route() { # $1 cidr
  # Delete first, then add: the route is added once per kernel, and a leftover route for a device that
  # no longer exists makes the next kernel's `route add` fail with "File exists" rather than measure.
  run route -n delete -net "$1" >/dev/null 2>&1
  run route -n add -net "$1" -interface "$DEVICE" || { echo "  FAIL: could not route $1 into $DEVICE"; return 1; }
  ROUTES+=("$1")
}

# Between kernels: the route and the device are per-kernel state, not a property of the machine.
drop_route_and_device() {
  [ -n "$DEVICE" ] || return 0
  run route -n delete -net "$FAKE_CIDR" >/dev/null 2>&1
  run ifconfig "$DEVICE" down >/dev/null 2>&1
  DEVICE=""
}

echo "[bench-tun] payload ${SIZE_MB}MB, ${RUNS} rounds, cipher ${CIPHER}, kernels [${KERNELS}]"
echo "[bench-tun] fake pool ${FAKE_CIDR} -> utun, tun pair ${TUN_HOST_IP} <-> ${TUN_KERNEL_IP}/${TUN_PREFIX}"
if [ "$DRY_RUN" != 1 ] && [ "$PREFLIGHT" != 1 ] && [ "$(id -u)" -ne 0 ]; then
  # `direct` is the one entry that needs nothing: it is this host fetching from the origin, which is
  # the ceiling the tunnel's number is read against.
  case " $KERNELS " in
    *" shadowcore "*|*" singbox "*|*" xray "*)
      echo "[bench-tun] needs root (utun + route). Re-run: sudo bash scripts/bench-tun.sh"
      exit 1 ;;
  esac
fi

# ------------------------------------------------------------------ per-kernel adapters
# Each adapter starts the kernel, echoes its pid, and leaves $DEVICE set to the utun it made. Writing
# the harness's route is the caller's job, after the device name is known.

start_shadowcore() { # -> pid
  local cfg="$TMP/sc_tun.json"
  cat > "$cfg" <<EOF
{"servers": [{"type": "Shadowsocks", "host": "127.0.0.1", "port": $SS_PORT,
              "password": "$PASSWORD", "method": "$CIPHER"}],
 "tun": {"address": "$TUN_KERNEL_IP", "prefix": $TUN_PREFIX, "port": $PROXY_PORT, "unit": 0,
         "dns": "127.0.0.1:53"}}
EOF
  # No rules unless one is given: the default is PROXY (see config.rs), which is what this measures.
  run core/target/release/shadowcore -config "$cfg" >"$TMP/sc_tun.log" 2>&1 &
  echo $!
}

start_singbox() { # -> pid
  # No interface_name: sing-box allocates its own utun on macOS, and the harness finds it by diffing
  # `ifconfig -l`, so no name has to be guessed here.
  cat > "$TMP/sb_tun.json" <<EOF
{
  "log": {"level": "error"},
  "inbounds": [{"type": "tun", "address": ["$TUN_KERNEL_IP/$TUN_PREFIX"],
                "auto_route": false, "stack": "gvisor", "mtu": 1500}],
  "outbounds": [{"type": "shadowsocks", "server": "127.0.0.1", "server_port": $SS_PORT,
                 "method": "$CIPHER", "password": "$PASSWORD"}]
}
EOF
  run sing-box run -c "$TMP/sb_tun.json" >"$TMP/sb_tun.log" 2>&1 &
  echo $!
}

start_xray() { # -> pid
  # Xray's tun takes a name and an MTU (proxy/tun/config.proto: name, MTU, user_level), and the name
  # must be `utunN` with a number: `xray -test` refuses anything else with "interface name must be
  # utunN, where N is a number" - which is how this line was found, before any root run.
  cat > "$TMP/xr_tun.json" <<EOF
{
  "log": {"loglevel": "error"},
  "inbounds": [{"protocol": "tun", "tag": "tun-in",
                "settings": {"name": "${XRAY_DEV:-utun21}", "MTU": 1500}}],
  "outbounds": [{"protocol": "shadowsocks", "settings": {"servers": [{
                  "address": "127.0.0.1", "port": $SS_PORT,
                  "method": "$CIPHER", "password": "$PASSWORD"}]}}]
}
EOF
  run xray -c "$TMP/xr_tun.json" >"$TMP/xray.log" 2>&1 &
  echo $!
}

start_kernel() { # $1 name -> pid (or empty when unimplemented)
  case "$1" in
    shadowcore) start_shadowcore ;;
    singbox) start_singbox ;;
    xray) start_xray ;;
    direct) echo "direct" ;;   # no kernel: the baseline is this host talking to the origin
    *) echo "" ;;
  esac
}

# new_device <before>: the first interface in `ifconfig -l` that the given list did not have. One
# mechanism for all three kernels, because their logs name the device differently (or not at all) and
# none of them takes a name from this script any more.
new_device() {
  for d in $(ifconfig -l); do
    case " $1 " in *" $d "*) ;; *) echo "$d"; return 0 ;; esac
  done
  echo ""
}

# ------------------------------------------------------------------ preflight
#
# Each kernel's config is validated by the thing that owns the schema, because a config this script
# wrote is otherwise first tried on a machine with root - where a typo costs a full run. Two of the
# three tools print a permission error as their *last* failure when they are unprivileged, and that is
# taken as a pass: it means the config parsed and the next step is the one that needs root. A version
# that changes the wording fails loudly with its output shown, which is the direction a check should
# break in.
#
# It must not run as root: unprivileged is the point (as root our own binary would open a real utun).
if [ "$PREFLIGHT" = 1 ]; then
  if [ "$(id -u)" -eq 0 ]; then
    echo "[bench-tun] preflight skipped: it validates the unprivileged path, so it does not run as root"
    exit 0
  fi
  echo "[bench-tun] preflight (configs only: no device, no route)"
  pf_fail=0
  for k in $KERNELS; do
    case "$k" in shadowcore|singbox|xray) "start_$k" >/dev/null 2>&1 ;; *) continue ;; esac
    sleep 0.2
    case "$k" in
      shadowcore)
        out=$(core/target/release/shadowcore -config "$TMP/sc_tun.json" 2>&1)
        case "$out" in
          *"Operation not permitted"*) echo "  PASS shadowcore: the tun section parses; the open needs root, as expected" ;;
          *) echo "  FAIL shadowcore: $out"; pf_fail=1 ;;
        esac ;;
      singbox)
        if command -v sing-box >/dev/null; then
          if sing-box check -c "$TMP/sb_tun.json" >"$TMP/pf_sb.log" 2>&1; then
            echo "  PASS singbox: sing-box check accepted the tun inbound and the shadowsocks outbound"
          else
            echo "  FAIL singbox: sing-box check"; sed 's/^/    /' "$TMP/pf_sb.log"; pf_fail=1
          fi
        else
          echo "  SKIP singbox: sing-box is not installed - its adapter is NOT verified"
        fi ;;
      xray)
        if command -v xray >/dev/null; then
          out=$(xray -test -c "$TMP/xr_tun.json" 2>&1)
          case "$out" in
            *"Operation not permitted"*|*"operation not permitted"*)
              echo "  PASS xray: the tun inbound passed validation; creating it needs root, as expected" ;;
            *"interface name must be"*)
              echo "  FAIL xray: the interface name was refused"; echo "$out" | tail -2 | sed 's/^/    /'; pf_fail=1 ;;
            *) echo "  FAIL xray: xray -test"; echo "$out" | tail -3 | sed 's/^/    /'; pf_fail=1 ;;
          esac
        else
          echo "  SKIP xray: xray is not installed - its adapter is NOT verified"
        fi ;;
    esac
  done
  [ "$pf_fail" = 0 ] && echo "[bench-tun] preflight PASS" || echo "[bench-tun] preflight FAILURES"
  exit "$pf_fail"
fi

# ------------------------------------------------------------------ the origin and the exit
echo "[bench-tun] prepare"
mkdir -p "$TMP/www"
head -c $((SIZE_MB * 1024 * 1024)) /dev/urandom > "$TMP/www/blob.bin"
( cd "$TMP/www" && exec python3 -m http.server "$ORIGIN_PORT" ) >/dev/null 2>&1 &
ORIGIN_PID=$!; PIDS+=($ORIGIN_PID)
if ! wait_port "$ORIGIN_PORT" "$ORIGIN_PID"; then echo "[bench-tun] origin failed to start"; exit 1; fi
echo "  origin    python3 http.server :$ORIGIN_PORT ($(du -m "$TMP/www/blob.bin" | cut -f1) MiB of urandom)"

# The kernel under test is the thin-LTO release build bench.sh also uses; building here means a
# number can never come from a stale binary by accident.
if [ "$DRY_RUN" != 1 ]; then
  ( cd core && cargo build --release --quiet ) || { echo "[bench-tun] the release build failed"; exit 1; }
fi
echo "  shadowcore core/target/release/shadowcore (release, thin LTO)"

# The exit is the interop node rather than sing-box, because it takes `-origin`: the kernel reaches it
# with a *name* (ShadowCore) or with the fake address (Xray/sing-box), and neither is resolvable from
# here. Its log line names what was asked for, which is the evidence that the name survived the trip.
(cd core/scripts/interop && go build -o "$TMP/ss_node" .) || { echo "[bench-tun] the interop node did not build"; exit 1; }
"$TMP/ss_node" -relay -origin "127.0.0.1:$ORIGIN_PORT" -method "$CIPHER" "$SS_PORT" >"$TMP/ss_node.log" 2>&1 &
SS_PID=$!; PIDS+=($SS_PID)
if ! wait_port "$SS_PORT" "$SS_PID"; then echo "[bench-tun] ss exit failed to start:"; tail -5 "$TMP/ss_node.log"; exit 1; fi
echo "  exit      interop node :$SS_PORT -> always dials 127.0.0.1:$ORIGIN_PORT"

# The baseline: no tunnel, no proxy, just this host fetching the same blob from the same origin. It is
# the ceiling a tunnel's number is read against, and it is also the only entry here that runs without
# root - which is what makes the whole measurement and reporting path testable before anyone sudoes.
measure_direct() {
  echo "  direct: no tunnel, straight to the origin on 127.0.0.1:$ORIGIN_PORT"
  local speeds=() ttfb="" out
  for r in $(seq 1 "$RUNS"); do
    out=$(curl -s -o /dev/null --max-time 120 -w '%{speed_download} %{time_starttransfer}' \
      "http://127.0.0.1:$ORIGIN_PORT/blob.bin")
    speeds+=("$(python3 -c "print(${out%% *} * 8 / 1048576)")")
    ttfb=${out##* }
  done
  printf '  %-11s %8.1f MiB/s   TTFB %7.1f ms   (ceiling: no kernel in the path)\n' \
    direct "$(median "${speeds[@]}")" "$(python3 -c "print(round($ttfb * 1000, 1))")"
}

# diagnostics <name>: what to look at when a kernel produced no number. A run that fails once under
# sudo should not need a second one to find out why, so this dumps the four things that would differ:
# the interface, the route, the kernel's own log and the exit's.
diagnostics() {
  local name=$1
  echo "    --- this run's state ---"
  if [ -n "$DEVICE" ]; then ifconfig "$DEVICE" 2>/dev/null | sed 's/^/    ifconfig: /' || true; fi
  route -n get "${fake:-$FAKE_PROBE}" 2>&1 | sed 's/^/    route: /' || true
  echo "    --- $name ---"; tail -5 "$TMP/$name.log" 2>/dev/null | sed 's/^/    /' || true
  echo "    --- the exit ---"; tail -5 "$TMP/ss_node.log" 2>/dev/null | sed 's/^/    /' || true
}

# plan_check: refuse to touch a machine that is not in the state this script needs, and say what to
# do about it. The two things worth checking are both leftovers: a route for the fake pool that
# already exists (this script will not take over a route it did not add) and a 10.9.0.x still assigned
# to an interface from an aborted run.
plan_check() {
  local fail=0
  # Ask the routing table for the probe address and look at what the *destination* of the matching
  # entry is. On macOS everything resolves through the default route (`destination: default`,
  # `interface: en0`), so "is it routed" alone is true for every address and would refuse to run
  # anywhere. A real conflict is a destination that is not `default` - either the pool itself or a more
  # specific route inside it - and this form of the check does not care what the mask looks like.
  local dest mask
  dest=$(route -n get "$FAKE_PROBE" 2>/dev/null | awk '/^ *destination:/{print $2}')
  mask=$(route -n get "$FAKE_PROBE" 2>/dev/null | awk '/^ *mask:/{print $2}')
  if [ -n "$dest" ] && [ "$dest" != "default" ]; then
    echo "  FAIL: $FAKE_PROBE already matches a real route: $dest/$mask"
    echo "        this script would take over $FAKE_CIDR; clean it up first:"
    echo "        sudo route -n delete -net $FAKE_CIDR"
    fail=1
  fi
  for d in $(ifconfig -l); do
    if ifconfig "$d" 2>/dev/null | grep -qE "inet $TUN_HOST_IP |inet $TUN_KERNEL_IP "; then
      echo "  FAIL: $TUN_HOST_IP/$TUN_KERNEL_IP are already on $d (an aborted run?)"
      echo "        clean it up first: sudo ifconfig $d down"
      fail=1
    fi
  done
  if ifconfig -l | tr ' ' '\n' | grep -qx "${XRAY_DEV:-utun21}"; then
    echo "  FAIL: ${XRAY_DEV:-utun21} already exists, and Xray needs exactly that name"
    echo "        pick another: XRAY_DEV=utun22 sudo ... bash scripts/bench-tun.sh"
    fail=1
  fi
  return $fail
}

# ------------------------------------------------------------------ one kernel, one measurement
measure() { # $1 name $2 kernel pid
  local name=$1 pid=$2
  if [ -z "$pid" ]; then echo "  $name: SKIP (no adapter yet)"; return 1; fi
  # In a dry run nothing is ever started, so there is no interface to find: the plan is printed instead
  # (and the surrounding sections already say which kernel would be run).
  if [ "$DRY_RUN" != 1 ] && [ -z "$DEVICE" ]; then
    echo "  $name: FAIL no interface appeared (log: $TMP/$name.log)"
    tail -3 "$TMP/$name.log" 2>/dev/null | sed 's/^/    /'
    return 1
  fi
  # No apostrophe in the `${DEVICE:-...}` word: a word inside `${VAR:-...}` is parsed as code, so a
  # quote character there opens a string even though the whole thing sits inside double quotes
  # (`unexpected EOF while looking for matching`).
  echo "  $name: utun ${DEVICE:-unknown}"
  run ifconfig "$DEVICE" inet "$TUN_HOST_IP" "$TUN_KERNEL_IP" up || { echo "  $name: FAIL ifconfig"; return 1; }
  add_route "$FAKE_CIDR" || return 1

  # The name -> fake address step: a DNS query into the tunnel. This is what makes the flow reachable
  # at all, and it is the engine's own mechanism rather than a harness convenience.
  local fake
  if [ "$DRY_RUN" = 1 ]; then
    fake="198.18.0.x"; echo "  would run: dig +short @$TUN_KERNEL_IP -p 53 $ORIGIN_NAME"
  else
    fake=$(dig +short +time=2 +tries=2 "@$TUN_KERNEL_IP" -p 53 "$ORIGIN_NAME" | tail -1)
  fi
  if [ -z "$fake" ]; then
    echo "  $name: FAIL no fake address for $ORIGIN_NAME (is the DNS hijack on?)"
    diagnostics "$name"
    return 1
  fi
  echo "    $ORIGIN_NAME -> $fake (asked the kernel itself)"

  local before after cpu rss speeds=() ttfb=""
  if [ "$DRY_RUN" = 1 ]; then
    printf '  %-11s %s\n' "$name" "would measure ${RUNS} rounds of:"
    printf '              curl --resolve %s:%s:%s http://%s:%s/blob.bin\n' \
      "$ORIGIN_NAME" "$PROXY_PORT" "198.18.0.x" "$ORIGIN_NAME" "$PROXY_PORT"
    grep -E 'asked for|relay ' "$TMP/ss_node.log" 2>/dev/null | tail -1 | sed 's/^/    exit so far: /'
    return 0
  fi
  before=$(cpu_seconds "$pid")
  local got=0
  for r in $(seq 1 "$RUNS"); do
    local out
    out=$(curl -s -o /dev/null --max-time 120 \
      --resolve "$ORIGIN_NAME:$PROXY_PORT:$fake" \
      -w '%{speed_download} %{time_starttransfer}' \
      "http://$ORIGIN_NAME:$PROXY_PORT/blob.bin" 2>/dev/null || true)
    # An empty write-out means curl never got far enough to measure: counted, not recorded as 0 MiB/s,
    # because a run of zeroes in the table reads like "the kernel is infinitely slow" rather than
    # "nothing arrived".
    if [ -z "$out" ]; then continue; fi
    speeds+=("$(python3 -c "print(${out%% *} * 8 / 1048576)")")   # MiB/s of payload
    ttfb=${out##* }
    got=$((got + 1))
  done
  if [ "$got" = 0 ]; then
    echo "  $name: FAIL none of the $RUNS rounds completed"
    diagnostics "$name"
    return 1
  fi
  after=$(cpu_seconds "$pid")
  rss=$(ps -o rss= -p "$pid" 2>/dev/null | awk '{printf "%.1f", $1/1024}')
  cpu=$(python3 -c "print(round($after - $before, 2))")
  local thr
  thr=$(median "${speeds[@]}")
  local per_gb
  per_gb=$(python3 -c "print(round($cpu / ($SIZE_MB / 1024), 3))")
  printf '  %-11s %8.1f MiB/s   TTFB %7.1f ms   CPU %6.2f s   CPU-s/GiB %6.3f   RSS %6s MiB\n' \
    "$name" "$thr" "$(python3 -c "print(round($ttfb * 1000, 1))")" "$cpu" "$per_gb" "$rss"
  # The exit's own log is the second half of the evidence: it names what the kernel asked for.
  grep -E 'asked for|relay ' "$TMP/ss_node.log" | tail -2 | sed 's/^/    exit: /'
}

echo "[bench-tun] measure (${RUNS} rounds, median; one connection)"
if [ "$DRY_RUN" != 1 ] && [ "$PREFLIGHT" != 1 ]; then
  # Defined above the loop that uses it, because a function called before its definition is a runtime
  # error that `bash -n` cannot see.
  echo "[bench-tun] plan check"
  if ! plan_check; then echo "[bench-tun] refusing to run: fix the above first"; exit 1; fi
fi
for k in $KERNELS; do
  if [ "$k" = direct ]; then measure_direct; continue; fi
  DEVS_BEFORE=$(ifconfig -l)
  pid=$(start_kernel "$k")
  DEVICE=""
  for _ in $(seq 1 50); do
    DEVICE=$(new_device "$DEVS_BEFORE")
    [ -n "$DEVICE" ] && break
    sleep 0.1
  done
  measure "$k" "$pid"
  drop_route_and_device
done

echo "[bench-tun] done - routes added and removed by this run: ${ROUTES[*]:-none}"
echo "[bench-tun] configs: ${TMP}/sc_tun.json ${TMP}/sb_tun.json ${TMP}/xr_tun.json (kept when KEEP=1)"
