#!/usr/bin/env bash
# Three-way comparison: ShadowCore (Rust) vs Xray-core vs sing-box.
#
# Two cases, and they are NOT interchangeable:
#
#   socks (default, no root) - SOCKS inbound plus a real Shadowsocks AEAD
#     outbound to a local Shadowsocks server. This puts the cipher, the record
#     framing and the relay in the measured path, and it is the only case all
#     three kernels can run. Shadowrocket has no column here: its engine is an
#     NE packet tunnel with no SOCKS/HTTP inbound (verified in PacketTunnel).
#
#   tun (not implemented) - a transparent TUN case is the one that would let
#     Shadowrocket appear, and it needs two things that do not exist yet: root
#     (utun plus a route that keeps the server address out of the tunnel), and
#     this script's own tun case, which now lives in scripts/bench-tun.sh. The *kernel*
#     side is no longer the missing
#     piece: `-config` with a `tun` section now calls `run_tun()`, which opens a
#     real utun (`tun::open`) and drives the Tunnel loop over it, and
#     `-tun-selftest` has been run under root on macOS (2026-09-21:
#     `PASS - read 84 bytes (ipv4, proto 1)`), so packets from the host really do
#     arrive. What is missing here is the case itself: bringing up a route that
#     leaves the server address out, and doing the same for Xray and sing-box so
#     all three are measured through the same kind of interface.
#     (This note used to say the Rust kernel had no TUN relay mode at all; that
#     was true when it was written and is not true now - corrected 2026-09-21.)
#
# Why the payload is HTTP over SOCKS and not HTTP through a tunnel: in the
# author's engine HTTP takes a proxy path (NEProxySettings -> DLWProxyTunnel)
# while raw TCP takes the lwIP pretend-TCP path, so an HTTP-only benchmark
# would measure a path the F2-F5 work does not live on. In the socks case no
# contestant has that shortcut, so HTTP is safe here. For the TUN case the
# payload has to be raw TCP (iperf3 or similar).
#
# Why one cipher: libsodium in that binary ships the arm64 crypto
# implementations (_sodium_runtime_has_armcrypto, aegis*_armcrypto_*), so both
# AES-GCM and ChaCha20 are hardware-accelerated there. Holding the cipher fixed
# across the three contestants is therefore a fair test rather than a proxy for
# which library each one happened to link.
#
# Reported per row: median throughput, median TTFB (single connection only) and
# CPU seconds per GB. The last one matters most in a VM, where the NAT flattens
# throughput long before it flattens CPU.
#
# Usage: bash scripts/bench.sh
#   SIZE_MB=64 RUNS=5 CONNS_LIST="1 16" CIPHER=aes-256-gcm bash scripts/bench.sh
#
# Environment:
#   SIZE_MB=64              payload size
#   RUNS=5                  rounds per row; the median is reported
#   CONNS_LIST="1 16"       concurrent connections per round, one table each
#   CIPHER=aes-256-gcm      also accepts chacha20-ietf-poly1305
#   TMP=<dir>               where the run's own logs and configs go (each kernel's stdout/stderr is
#                           kept as $TMP/<name>_<conns>.log); set it with KEEP_TMP=1 to read what a
#                           kernel printed while it was measured, e.g. SHADOWCORE_RELAY_STATS=1
set -uo pipefail
cd "$(dirname "$0")/.."

SIZE_MB=${SIZE_MB:-64}
# UPLOAD=1 measures the other direction: the client sends the blob to a sink instead of fetching it.
# The two directions are not mirror images in a proxy (they exercise different buffers and wakeups),
# and everything below - rotation, pairing, the counters - is reused as is.
UPLOAD=${UPLOAD:-0}
RUNS=${RUNS:-5}
CONNS_LIST=${CONNS_LIST:-"1 16"}
CIPHER=${CIPHER:-aes-256-gcm}
PASSWORD="shadowcore-bench"

TMP=${TMP:-$(mktemp -d)}
# Setting TMP is how a run's own logs are kept (each kernel's stdout/stderr lands in `$TMP/<name>_<conns>.log`),
# so a probe can read what the kernel said while it was being measured - the relay counters, say.
# KEEP_TMP=1 leaves that directory in place at the end; without it the logs go with the temp dir.
KEEP_TMP=${KEEP_TMP:-0}
PIDS=()
# One machine-readable line per row, for the verdict at the end. It is written by report_row and read
# once, after every row exists.
RESULTS="$TMP/results.tsv"
: > "$RESULTS"
cleanup() {
  for p in "${PIDS[@]:-}"; do kill "$p" 2>/dev/null; done
  wait 2>/dev/null
  [ "$KEEP_TMP" = 1 ] || rm -rf "$TMP"
}
trap cleanup EXIT

freeport() {
  python3 -c 'import socket;s=socket.socket();s.bind(("127.0.0.1",0));print(s.getsockname()[1]);s.close()'
}

# wait_port <port> <pid>: a dead launcher is an error, not a slow start.
wait_port() {
  for _ in $(seq 1 100); do
    python3 -c 'import socket,sys;s=socket.socket();sys.exit(0 if s.connect_ex(("127.0.0.1",int(sys.argv[1])))==0 else 1)' "$1" && return 0
    kill -0 "$2" 2>/dev/null || return 1
    sleep 0.1
  done
  return 1
}

# cpu_seconds <pid>: cumulative CPU (user+sys) of a process, in seconds.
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

# describe <name> <cmd...>: one line of provenance per contestant, because a
# version bump between runs makes the numbers incomparable.
describe() {
  local name=$1; shift
  printf '  %-11s %s\n' "$name" "$("$@" 2>&1 | awk 'NR==1')"
}

echo "[bench] payload ${SIZE_MB}MB, ${RUNS} rounds, ciphers ${CIPHER}, conns [${CONNS_LIST}]"

# ---------------------------------------------------------------- build stage
echo "[bench] build"
# Always rebuild: cargo is incremental, and reusing a binary because it happens
# to exist is how a benchmark ends up measuring code that is no longer there.
SC_BIN=""
if (cd core && cargo build --release --quiet) 2>"$TMP/cargo.log"; then
  SC_BIN=core/target/release/shadowcore
else
  echo "  ShadowCore: BUILD FAILED (see below) - continuing without it"
  sed 's/^/    /' "$TMP/cargo.log" | tail -20
fi
[ -n "$SC_BIN" ] && describe ShadowCore "$SC_BIN" -version
command -v xray >/dev/null && describe Xray-core xray version
command -v sing-box >/dev/null && describe sing-box sing-box version

have_singbox=0; command -v sing-box >/dev/null && have_singbox=1
have_xray=0; command -v xray >/dev/null && have_xray=1
if [ "$have_singbox" -eq 0 ]; then
  echo "[bench] sing-box is required (it is the Shadowsocks server and one contestant)"; exit 1
fi

# ------------------------------------------------------------------ origin
ORIGIN_PORT=$(freeport)
mkdir -p "$TMP/www"
head -c $((SIZE_MB * 1024 * 1024)) /dev/urandom > "$TMP/www/blob.bin"
if [ "$UPLOAD" = 1 ]; then
  # A sink, because `http.server` answers a PUT with 501: this one reads the body and discards it, so
  # what is measured is the transfer and not the storing.
  cat > "$TMP/sink.py" <<PY
import http.server, socketserver, sys

class Sink(http.server.BaseHTTPRequestHandler):
    # HTTP/1.1, because curl awaits `100 Continue` for a large PUT and the default (1.0) never sends it:
    # the client would sit out its one-second wait before sending a byte, which showed up as a 1012 ms
    # first-byte time and 8 MB/s on a loopback upload.
    protocol_version = 'HTTP/1.1'

    def _sink(self):
        left = int(self.headers.get('Content-Length') or 0)
        if left == 0:
            self.send_response(411); self.send_header('Content-Length', '0'); self.end_headers(); return
        while left > 0:
            chunk = self.rfile.read(min(65536, left))
            if not chunk:
                break
            left -= len(chunk)
        self.send_response(200)
        self.send_header('Content-Length', '0')
        self.end_headers()
    do_PUT = do_POST = _sink
    def log_message(self, *a):
        pass

socketserver.TCPServer.allow_reuse_address = True
with socketserver.ThreadingTCPServer(('127.0.0.1', $ORIGIN_PORT), Sink) as srv:
    srv.serve_forever()
PY
  python3 "$TMP/sink.py" >/dev/null 2>&1 &
else
  ( cd "$TMP/www" && exec python3 -m http.server "$ORIGIN_PORT" ) >/dev/null 2>&1 &
fi
PIDS+=($!)
wait_port "$ORIGIN_PORT" "$!" || { echo "[bench] origin did not start"; exit 1; }
echo "[bench] origin :$ORIGIN_PORT ($([ "$UPLOAD" = 1 ] && echo sink || echo http.server))"
# ------------------------------------------- the Shadowsocks server (sing-box)
# An implementation none of the contestants share code with, so a number here
# means the wire format and the AEAD path were both exercised.
SS_PORT=$(freeport)
cat > "$TMP/ss_server.json" <<EOF
{
  "log": {"level": "error"},
  "inbounds": [{
    "type": "shadowsocks",
    "listen": "127.0.0.1",
    "listen_port": $SS_PORT,
    "method": "$CIPHER",
    "password": "$PASSWORD"
  }],
  "outbounds": [{"type": "direct"}]
}
EOF
sing-box run -c "$TMP/ss_server.json" >"$TMP/ss_server.log" 2>&1 &
SS_PID=$!; PIDS+=($SS_PID)
if ! wait_port "$SS_PORT" "$SS_PID"; then
  echo "[bench] Shadowsocks server failed to start:"; sed 's/^/    /' "$TMP/ss_server.log"; exit 1
fi
echo "[bench] Shadowsocks server :$SS_PORT (${CIPHER}, sing-box)"

# --------------------------------------------------------------- measurement
# One round of curl through a SOCKS proxy, CONNS connections in flight.
# Writes "<bytes> <ttfb_s> <total_s>" per connection to $1.
# One transfer, and the three fields every consumer below reads: bytes, first-byte time, total. `$1`
# is the SOCKS port, empty for the direct row. UPLOAD=1 sends the blob with `-T` (a PUT, which streams
# the file rather than loading it) and reports `size_upload`, so the numbers mean the same thing in both
# directions and the aggregation does not have to know which one it is looking at.
curl_one() { # $1 socks port (may be empty)
  if [ -n "$1" ]; then
    if [ "$UPLOAD" = 1 ]; then
      curl -s -o /dev/null --max-time 120 --socks5-hostname "127.0.0.1:$1" \
        -T "$TMP/www/blob.bin" -w '%{size_upload} %{time_starttransfer} %{time_total}\n' \
        "http://127.0.0.1:$ORIGIN_PORT/blob.bin"
    else
      curl -s -o /dev/null --max-time 120 --socks5-hostname "127.0.0.1:$1" \
        -w '%{size_download} %{time_starttransfer} %{time_total}\n' \
        "http://127.0.0.1:$ORIGIN_PORT/blob.bin"
    fi
  elif [ "$UPLOAD" = 1 ]; then
    curl -s -o /dev/null --max-time 120 -T "$TMP/www/blob.bin" \
      -w '%{size_upload} %{time_starttransfer} %{time_total}\n' \
      "http://127.0.0.1:$ORIGIN_PORT/blob.bin"
  else
    curl -s -o /dev/null --max-time 120 \
      -w '%{size_download} %{time_starttransfer} %{time_total}\n' \
      "http://127.0.0.1:$ORIGIN_PORT/blob.bin"
  fi
}

round() { # $1 outfile  $2 socks port  $3 conns
  : > "$1"
  local pids=() i
  for i in $(seq 1 "$3"); do
    curl_one "$2" >>"$1" 2>/dev/null &
    pids+=($!)
  done
  # Only the curls: a bare `wait` would also block on the servers.
  wait "${pids[@]}"
}

# rss_kib <pid>: resident set size in KiB, 0 if the process is gone.
rss_kib() {
  ps -o rss= -p "$1" 2>/dev/null | tr -d ' ' | head -1
}

report_row() { # $1 name  $2 cpu_s  $3 rss_kib  $4 conns  $5..n round files
  # The median **and the spread it came from**. The plan's metric list has "能证伪更快" as its point and
  # a bare median cannot do that: one round of this ran with ~±40% between rounds, so a row without its
  # spread reads like a fact when it is a sample. Each row also appends a line for the verdict below.
  local name=$1 cpu_s=$2 rss=$3 conns=$4; shift 4
  RESULTS="$RESULTS" python3 - "$name" "$cpu_s" "$rss" "$conns" "$SIZE_MB" "$@" <<'PY'
import os, statistics, sys
name, cpu_s, rss, conns = sys.argv[1], float(sys.argv[2]), float(sys.argv[3]), int(sys.argv[4])
size_mb = float(sys.argv[5])
speeds, ttfbs, cpus, per_round = [], [], [], []
for r, path in enumerate(sys.argv[6:], start=1):
    rows = [l.split() for l in open(path) if l.strip()]
    if not rows:
        continue
    # A round's aggregate: total bytes over the slowest stream's wall time.
    total_bytes = sum(float(r[0]) for r in rows)
    wall = max(float(r[2]) for r in rows)
    speed = total_bytes / wall / 1048576 if wall else 0.0
    speeds.append(speed)
    if conns == 1:
        ttfbs.append(float(rows[0][1]) * 1000)
    cpu_r = float("nan")
    try:
        cpu_r = float(open(path + ".cpu").read().strip())
        cpus.append(cpu_r)
    except (OSError, ValueError):
        pass
    # Kept with its round number: the round file list can have gaps, and a gap that shifted the
    # numbering would silently pair the wrong rounds in the paired report.
    per_round.append((r, speed, cpu_r))
mb = statistics.median(speeds) if speeds else 0.0
lo = min(speeds) if speeds else 0.0
hi = max(speeds) if speeds else 0.0

def half_spread(xs):
    """Half the interquartile range, falling back to the range for tiny samples.

    Why not (max-min)/2: the extremes grow with the number of rounds, so the same data judged with more
    rounds would look *less* conclusive - the opposite of what more samples should do. The IQR is
    robust to the one slow round every measurement has, and does not move with n.
    """
    xs = sorted(xs)
    if len(xs) >= 4:
        q1, q3 = statistics.quantiles(xs, n=4)[0], statistics.quantiles(xs, n=4)[2]
        return (q3 - q1) / 2
    return (xs[-1] - xs[0]) / 2 if xs else 0.0

half = half_spread(speeds)
spread = half / mb * 100 if mb else float("nan")
gb = size_mb * conns / 1024
cpu_per_gb = cpu_s / gb if gb else float("nan")
# Per-round efficiency, with the spread of the rounds that produced it.
if cpus and gb:
    per_gb = sorted(c / gb for c in cpus)
    c_med = statistics.median(per_gb)
    c_half = half_spread(per_gb)
    c_spread = c_half / c_med * 100 if c_med else float("nan")
    cpu_col = "%6.2f CPU-s/GB (+-%4.1f%%, n=%d)" % (c_med, c_spread, len(per_gb))
else:
    c_med = c_half = float("nan")
    cpu_col = "%6.2f CPU-s/GB (whole run)" % cpu_per_gb
ttfb = "  TTFB %6.1f ms" % statistics.median(ttfbs) if ttfbs else ""
rss_col = "%6.1f MiB RSS" % (rss / 1024) if rss else "no client"
# min/max are shown for the reader; the band the verdict uses is the robust one (median +- half IQR).
print("  %-11s %8.1f MB/s  (rounds %6.1f..%6.1f, band +-%4.1f%%)%s   %s   %s"
      % (name, mb, lo, hi, spread, ttfb, cpu_col, rss_col))
with open(os.environ["RESULTS"], "a") as out:
    out.write("%d\t%s\t%f\t%f\t%f\t%f\t%f\t%f\n"
              % (conns, name, mb, mb - half, mb + half, c_med, c_med - c_half, c_med + c_half))
# And the rounds themselves, for the paired report: a median with a spread still leaves two rows
# unresolvable when the machine is noisy, while the **ratio inside the same round** has that noise
# largely cancelled - the two arms shared the machine state. That is the whole reason `bench-ab.sh`
# alternates instead of comparing two runs.
with open(os.environ["RESULTS"] + ".rounds", "a") as out:
    for r, speed, cpu_r in per_round:
        per_gb = cpu_r / gb if gb else float("nan")
        out.write("%d\t%s\t%d\t%f\t%f\n" % (conns, name, r, speed, per_gb))
PY
}

# The verdict: a difference smaller than the spreads it came from is not a difference this instrument
# can see. Saying so is more useful than a ranking, because a ranking invites a conclusion the data
# does not support.
verdict() {
  python3 - "$RESULTS" <<'PY'
import collections, sys
rows = collections.defaultdict(dict)
for line in open(sys.argv[1]):
    f = line.split("\t")
    rows[int(f[0])][f[1]] = tuple(float(x) for x in f[2:8])

def apart(seen, conns, index, lower_is_better):
    """Pairs that this run can tell apart, for one column of the record."""
    col = 0 if index == 1 else 3          # the median of throughput, then of cpu-s/GB
    names = sorted(seen, key=lambda n: seen[n][col], reverse=not lower_is_better)
    out = []
    for i in range(len(names)):
        for j in range(i + 1, len(names)):
            a, b = names[i], names[j]
            va, vb = seen[a], seen[b]
            if index == 1:            # throughput: (med, lo, hi) at 0..2
                (m1, l1, h1), (m2, l2, h2) = va[0:3], vb[0:3]
            else:                     # cpu-s/GB: (med, lo, hi) at 3..5
                (m1, l1, h1), (m2, l2, h2) = va[3:6], vb[3:6]
            if any(x != x for x in (m1, m2)):
                continue
            diff = abs(m1 - m2)
            reach = (h1 - l1) / 2 + (h2 - l2) / 2
            rel = diff / max(abs(m1), abs(m2)) * 100 if max(abs(m1), abs(m2)) else 0.0
            state = "RESOLVED" if diff > reach else "NOT RESOLVED at this sample size"
            out.append((a, m1, b, m2, rel, reach, state))
    return out

print()
print("[bench] throughput: can the rows be told apart? (the difference must exceed both rows' spreads)")
for conns in sorted(rows):
    seen = rows[conns]
    for a, m1, b, m2, rel, reach, state in apart(seen, conns, 1, False):
        print("  %3d conns: %-11s %7.1f  vs %-11s %7.1f   (%4.1f%% apart, reach +-%.1f)  -> %s"
              % (conns, a, m1, b, m2, rel, reach, state))

print()
print("[bench] work per byte: CPU-s/GB, lower is better (same test, per-round samples)")
for conns in sorted(rows):
    seen = rows[conns]
    for a, m1, b, m2, rel, reach, state in apart(seen, conns, 2, True):
        print("  %3d conns: %-11s %6.2f  vs %-11s %6.2f   (%4.1f%% apart, reach +-%.2f)  -> %s"
              % (conns, a, m1, b, m2, rel, reach, state))
PY
}

# bench_round <name> <socks port> <pid> <conns> <round>: one round of one arm.
#
# Round and reporting are separate because the arms are **interleaved**: a fixed order (all of one
# kernel's rounds, then the next kernel's) lets a drift inside the run land on whichever row happened to
# be measuring during it. `bench-ab.sh` alternates its two arms for exactly this reason; the three-way
# comparison has to do the same or its ranking is not trustworthy.
bench_round() {
  local name=$1 port=$2 pid=$3 conns=$4 r=$5 f c0 c1 now
  f="$TMP/round_${name}_${conns}_${r}.txt"
  # CPU per **round**, not just for the whole run: throughput moves with the environment while work per
  # byte does not, so the per-round sample is what makes "who does less work" answerable - and it is the
  # only way that column can have a spread.
  c0=$(cpu_seconds "$pid")
  round "$f" "$port" "$conns"
  c1=$(cpu_seconds "$pid")
  python3 -c "print($c1 - $c0)" > "$f.cpu"
  # Peak RSS across the run's rounds, kept per arm in a file for the same reason.
  now=$(rss_kib "$pid"); now=${now:-0}
  echo "$now" >> "$TMP/rss_${name}_${conns}.txt"
}

# report_arm <name> <conns>: the row for one arm, out of the rounds it already ran.
report_arm() {
  local name=$1 conns=$2 r files=() rss=0 now
  for r in $(seq 1 "$RUNS"); do files+=("$TMP/round_${name}_${conns}_${r}.txt"); done
  while read -r now; do [ "${now:-0}" -gt "$rss" ] && rss=$now; done < "$TMP/rss_${name}_${conns}.txt"
  report_row "$name" 0 "$rss" "$conns" "${files[@]}"
}

# rotate_order <round>: the kernel list, rotated by round-1.
#
# Interleaving the arms is not enough if the *first* arm is always the same one: with a fixed order the
# machine's warm-up (or the first arm paying for a cold page cache) lands on the same row every round
# instead of spreading over all three. Rotating moves that cost around.
rotate_order() {
  case $(( ($1 - 1) % 3 )) in
    0) echo "ShadowCore Xray sing-box" ;;
    1) echo "Xray sing-box ShadowCore" ;;
    2) echo "sing-box ShadowCore Xray" ;;
  esac
}

# started_ok <name> <pid> <port> <launcher>: a contestant that was installed but
# would not serve is a FAIL, not a SKIP - silence would read as "comparable".
started_ok() {
  if wait_port "$3" "$2"; then return 0; fi
  echo "  $1: FAIL to start (log tail)"
  tail -5 "$4" | sed 's/^/    /'
  return 1
}

cat > "$TMP/sc.json" <<EOF
{"listen": "127.0.0.1:PORT",
 "servers": [{"type": "Shadowsocks", "host": "127.0.0.1", "port": $SS_PORT,
              "password": "$PASSWORD", "method": "$CIPHER"}]}
EOF

start_shadowcore() { # $1 socks port  -> sets PID_FILE
  sed "s/:PORT/:$1/" "$TMP/sc.json" > "$TMP/sc_$1.json"
  "$SC_BIN" -config "$TMP/sc_$1.json" >"$TMP/sc_$1.log" 2>&1 & echo $!
}

start_singbox() { # $1 socks port
  cat > "$TMP/sb_$1.json" <<EOF
{
  "log": {"level": "error"},
  "inbounds": [{"type": "socks", "listen": "127.0.0.1", "listen_port": $1}],
  "outbounds": [{"type": "shadowsocks", "server": "127.0.0.1", "server_port": $SS_PORT,
                 "method": "$CIPHER", "password": "$PASSWORD"}]
}
EOF
  sing-box run -c "$TMP/sb_$1.json" >"$TMP/sb_$1.log" 2>&1 & echo $!
}

start_xray() { # $1 socks port
  cat > "$TMP/xr_$1.json" <<EOF
{
  "log": {"loglevel": "error"},
  "inbounds": [{"listen": "127.0.0.1", "port": $1, "protocol": "socks",
                "settings": {"udp": false}}],
  "outbounds": [{"protocol": "shadowsocks", "settings": {"servers": [{
                  "address": "127.0.0.1", "port": $SS_PORT,
                  "method": "$CIPHER", "password": "$PASSWORD"}]}}]
}
EOF
  xray -c "$TMP/xr_$1.json" >"$TMP/xr_$1.log" 2>&1 & echo $!
}

for conns in $CONNS_LIST; do
  echo
  echo "[bench] throughput, ${conns} concurrent connection(s), median of ${RUNS}"

  # Baseline: no proxy at all. This is the ceiling the VM's NAT and the origin
  # allow, so a contestant's number can be read against it instead of in a void.
  if [ "$conns" = "${CONNS_LIST%% *}" ]; then
    files=()
    for r in $(seq 1 "$RUNS"); do
      f="$TMP/round_direct_${conns}_${r}.txt"
      : > "$f"
      pids=()
      for i in $(seq 1 "$conns"); do
        curl_one "" >>"$f" 2>/dev/null &
        pids+=($!)
      done
      wait "${pids[@]}"
      files+=("$f")
    done
    report_row "direct" 0 0 "$conns" "${files[@]}" | sed 's|CPU-s/GB|CPU-s/GB (no client)|'
  fi

  # One round per arm per iteration, order rotated: see `bench_round` and `rotate_order` for why the
  # three-way comparison cannot use "all rounds of one kernel, then the next".
  for r in $(seq 1 "$RUNS"); do
    for core in $(rotate_order "$r"); do
      case $core in
        ShadowCore) if [ -z "$SC_BIN" ]; then continue; fi
                    startfn=start_shadowcore; tag=sc ;;
        Xray)       if [ "$have_xray" -eq 0 ]; then continue; fi
                    startfn=start_xray; tag=xr ;;
        sing-box)   startfn=start_singbox; tag=sb ;;
      esac
      PORT=$(freeport)
      PID=$($startfn "$PORT")
      PIDS+=("$PID")
      if started_ok "$core" "$PID" "$PORT" "$TMP/${tag}_$PORT.log"; then
        bench_round "$core" "$PORT" "$PID" "$conns" "$r"
      fi
      kill "$PID" 2>/dev/null
    done
  done

  for core in ShadowCore Xray sing-box; do
    case $core in
      ShadowCore) if [ -z "$SC_BIN" ]; then continue; fi ;;
      Xray)       if [ "$have_xray" -eq 0 ]; then continue; fi ;;
    esac
    [ -f "$TMP/rss_${core}_${conns}.txt" ] || continue
    report_arm "$core" "$conns"
  done
done

# The scaling curve, from the same records: how each kernel moves as connections pile up. A curve is
# read for its **shape** (where scaling stops), which is why the spread is printed beside each point but
# no point is compared with another - a 10% gap between two points is inside these spreads.
curve() {
  python3 - "$RESULTS" <<'PY'
import collections, sys
rows = collections.defaultdict(dict)
order = []
for line in open(sys.argv[1]):
    f = line.split("\t")
    conns, name, med, lo, hi = f[0], f[1], float(f[2]), float(f[3]), float(f[4])
    rows[int(conns)][name] = (med, lo, hi)
    if name not in order:
        order.append(name)
print()
print("[bench] scaling curve (median MB/s, and the half-spread that produced it)")
print("   conns  " + "".join("%-21s" % n for n in order))
for conns in sorted(rows):
    cells = []
    for name in order:
        if name in rows[conns]:
            med, lo, hi = rows[conns][name]
            spread = (hi - lo) / 2 / med * 100 if med else 0.0
            cells.append("%7.1f +-%4.1f%%     " % (med, spread))
        else:
            cells.append("%-21s" % "-")
    print("   %5d  " % conns + "".join(cells))
PY
}

# The paired report: per connection count, each row against the one with the best median, computed
# **round by round** so machine drift cancels into the ratio. A ratio whose IQR touches 1.0 is not a
# difference this run can see, however far apart the two medians happen to be.
pairs() {
  python3 - "$RESULTS" <<'PY'
import collections, statistics, sys, os
med = collections.defaultdict(dict)
rounds = collections.defaultdict(dict)   # (conns, round) -> name -> (speed, cpu_per_gb)
for line in open(sys.argv[1]):
    f = line.split("\t")
    med[int(f[0])][f[1]] = float(f[2])
try:
    per_round = open(sys.argv[1] + ".rounds")
except OSError:
    per_round = []
for line in per_round:
    conns, name, r, speed, cpu = line.split("\t")
    rounds[(int(conns), int(r))][name] = (float(speed), float(cpu))
print()
print("[bench] paired: ratio inside each round (median, +- half IQR), against the fastest contestant")
want = os.environ.get("PAIR_WITH", "")
for conns in sorted(med):
    # `direct` is the ceiling, not a contestant: pairing against it would answer "how far below the
    # host's own loopback are we", which is a different question from "how do the kernels compare".
    peers = [n for n in med[conns] if n != "direct"]
    if not peers:
        continue
    ref = want if want in peers else max(peers, key=lambda n: med[conns][n])
    for name in sorted(med[conns]):
        if name == ref:
            continue
        ratios, cpus_ratio = [], []
        for (c, _r), seen in rounds.items():
            if c != conns or name not in seen or ref not in seen:
                continue
            if seen[ref][0] > 0:
                ratios.append(seen[name][0] / seen[ref][0])
            if seen[name][1] > 0 and seen[ref][1] > 0:
                cpus_ratio.append(seen[name][1] / seen[ref][1])
        if not ratios:
            continue
        def band(xs):
            xs = sorted(xs)
            m = statistics.median(xs)
            if len(xs) >= 4:
                q1, q3 = statistics.quantiles(xs, n=4)[0], statistics.quantiles(xs, n=4)[2]
                return m, (q3 - q1) / 2
            return m, (xs[-1] - xs[0]) / 2
        m, half = band(ratios)
        cm, chalf = band(cpus_ratio) if cpus_ratio else (float("nan"), float("nan"))
        state = "CANNOT TELL (band touches 1.0)" if abs(m - 1.0) <= half else "RESOLVED"
        print("  %3d conns: %-11s / %-11s  throughput %.3f +-%.3f   CPU/byte %.3f +-%.3f   -> %s"
              % (conns, name, ref, m, half, cm, chalf, state))
PY
}

verdict
pairs
curve

echo
echo "[bench] done. Notes:"
echo "  - throughput is a median of ${RUNS} rounds **with the spread it came from**; when two rows' spreads overlap, the difference is not resolved by this run and the verdict line says so."
echo "  - a VM NAT caps throughput well below what the kernels can do, so compare only rows from this same run."
echo "  - CPU-s/GB is the client process only (the 'direct' row has no client)."
echo "  - Shadowrocket has no row here; see the header for why and what it needs."
