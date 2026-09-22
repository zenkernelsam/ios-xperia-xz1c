#!/usr/bin/env bash
# A/B one kernel variant against another, inside a single run.
#
# Why this exists: `bench.sh` compares three kernels in one run, which is the
# right shape for a report, but it cannot judge a change of a few percent -
# two runs of the *same* configuration differ by tens of percent on this
# machine (measured: the `direct` baseline read 1238 MB/s in one run and
# 1591 MB/s in the next, and one row's CPU-s/GB read 11.66 and 3.07). The
# absolute numbers move; the ranking inside a run does not. So a change has to
# be measured the way `bench_relay_shapes` measures relay shapes: alternate the
# two arms within one run, and report a ratio rather than a figure.
#
# The shape is the same as bench.sh's socks case: a real Shadowsocks AEAD
# outbound to a local sing-box server, and N concurrent curl downloads of a
# fresh blob from a local origin. The only difference is that both rows are
# this kernel - two binaries - and the order alternates every round so that a
# drift in the machine lands on both arms equally.
#
# Usage:
#   A=core/target/ab/baseline B=core/target/ab/lto bash scripts/bench-ab.sh
#   SIZE_MB=64 RUNS=6 CONNS=16 CIPHER=aes-256-gcm bash scripts/bench-ab.sh
#
# Reported per arm: median throughput, median CPU-s/GB, peak RSS, and the
# ratio B/A. Only the ratio means anything; it is only valid for this run.
set -uo pipefail
cd "$(dirname "$0")/.."

A=${A:?usage: A=<binary> B=<binary> bash scripts/bench-ab.sh}
B=${B:?usage: A=<binary> B=<binary> bash scripts/bench-ab.sh}
SIZE_MB=${SIZE_MB:-64}
# UPLOAD=1 runs the other direction (the arm sends the blob to a sink). The two directions are not mirror
# images in a proxy - different sockets, different wakeups - and an A/B that only downloads would not see
# a change to the write path at all.
UPLOAD=${UPLOAD:-0}
RUNS=${RUNS:-6}
CONNS=${CONNS:-16}
CIPHER=${CIPHER:-aes-256-gcm}
PASSWORD="shadowcore-bench"

for f in "$A" "$B"; do
  [ -x "$f" ] || { echo "[ab] not executable: $f"; exit 1; }
done

TMP=$(mktemp -d)
PIDS=()
cleanup() {
  for p in "${PIDS[@]:-}"; do kill "$p" 2>/dev/null; done
  wait 2>/dev/null
  rm -rf "$TMP"
}
trap cleanup EXIT

freeport() {
  python3 -c 'import socket;s=socket.socket();s.bind(("127.0.0.1",0));print(s.getsockname()[1]);s.close()'
}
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
rss_kib() { ps -o rss= -p "$1" 2>/dev/null | tr -d ' ' | head -1; }

command -v sing-box >/dev/null || { echo "[ab] sing-box is required as the Shadowsocks server"; exit 1; }

echo "[ab] ${SIZE_MB}MB x ${CONNS} conns, ${RUNS} rounds per arm, ${CIPHER}, arms:"
echo "[ab]   A $(basename "$A")  $("$A" -version)"
echo "[ab]   B $(basename "$B")  $("$B" -version)"
echo "[ab] load at start: $(uptime | sed 's/.*load averages*: //')"
echo "[ab] machines noise lands on both arms because the order alternates"

# ---------------------------------------------------------------- origin
ORIGIN_PORT=$(freeport)
mkdir -p "$TMP/www"
head -c $((SIZE_MB * 1024 * 1024)) /dev/urandom > "$TMP/www/blob.bin"
if [ "$UPLOAD" = 1 ]; then
  # The sink has to speak HTTP/1.1: curl awaits `100 Continue` for a large PUT and python's default
  # (1.0) never sends it, which costs the client its one-second wait before the first byte.
  cat > "$TMP/sink.py" <<PY
import http.server, socketserver

class Sink(http.server.BaseHTTPRequestHandler):
    protocol_version = 'HTTP/1.1'
    def _sink(self):
        left = int(self.headers.get('Content-Length') or 0)
        while left > 0:
            chunk = self.rfile.read(min(65536, left))
            if not chunk:
                break
            left -= len(chunk)
        self.send_response(200); self.send_header('Content-Length', '0'); self.end_headers()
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
wait_port "$ORIGIN_PORT" "$!" || { echo "[ab] origin did not start"; exit 1; }

# ------------------------------------------- the Shadowsocks server (sing-box)
SS_PORT=$(freeport)
cat > "$TMP/ss_server.json" <<EOF
{
  "log": {"level": "error"},
  "inbounds": [{"type": "shadowsocks", "listen": "127.0.0.1",
                "listen_port": $SS_PORT, "method": "$CIPHER", "password": "$PASSWORD"}],
  "outbounds": [{"type": "direct"}]
}
EOF
sing-box run -c "$TMP/ss_server.json" >"$TMP/ss_server.log" 2>&1 &
SS_PID=$!; PIDS+=($SS_PID)
if ! wait_port "$SS_PORT" "$SS_PID"; then
  echo "[ab] Shadowsocks server failed to start:"; sed 's/^/    /' "$TMP/ss_server.log"; exit 1
fi
echo "[ab] origin :$ORIGIN_PORT, Shadowsocks server :$SS_PORT (sing-box)"

cat > "$TMP/sc.json" <<EOF
{"listen": "127.0.0.1:PORT",
 "servers": [{"type": "Shadowsocks", "host": "127.0.0.1", "port": $SS_PORT,
              "password": "$PASSWORD", "method": "$CIPHER"}]}
EOF

# One round: start the arm, run CONNS curls, write "<bytes> <total_s>" per
# connection plus the arm's CPU seconds and peak RSS for that round.
run_round() { # $1 arm name, $2 binary, $3 port, $4 outfile
  local name=$1 bin=$2 port=$3 out=$4
  sed "s/:PORT/:$port/" "$TMP/sc.json" > "$TMP/sc_$name.json"
  "$bin" -config "$TMP/sc_$name.json" >"$TMP/sc_$name.log" 2>&1 &
  local pid=$!
  if ! wait_port "$port" "$pid"; then
    echo "[ab] $name FAILED to start:"; tail -5 "$TMP/sc_$name.log" | sed 's/^/    /'
    return 1
  fi
  local before after rss=0 now
  before=$(cpu_seconds "$pid")
  : > "$out"
  local pids=() i
  for i in $(seq 1 "$CONNS"); do
    if [ "$UPLOAD" = 1 ]; then
      curl -s -o /dev/null --max-time 120 --socks5-hostname "127.0.0.1:$port" \
        -T "$TMP/www/blob.bin" -w '%{size_upload} %{time_total}\n' \
        "http://127.0.0.1:$ORIGIN_PORT/blob.bin" >>"$out" 2>/dev/null &
    else
      curl -s -o /dev/null --max-time 120 --socks5-hostname "127.0.0.1:$port" \
        -w '%{size_download} %{time_total}\n' \
        "http://127.0.0.1:$ORIGIN_PORT/blob.bin" >>"$out" 2>/dev/null &
    fi
    pids+=($!)
  done
  wait "${pids[@]}"
  now=$(rss_kib "$pid"); now=${now:-0}; [ "$now" -gt "$rss" ] && rss=$now
  after=$(cpu_seconds "$pid")
  kill "$pid" 2>/dev/null
  wait "$pid" 2>/dev/null
  python3 -c "print($after - $before)" > "$out.cpu"
  echo "$rss" > "$out.rss"
}

PA=$(freeport); PB=$(freeport)
for r in $(seq 1 "$RUNS"); do
  # Alternate which arm goes first, so a warming or cooling machine is shared.
  if [ $((r % 2)) -eq 1 ]; then order="A B"; else order="B A"; fi
  for arm in $order; do
    if [ "$arm" = A ]; then bin=$A; port=$PA; else bin=$B; port=$PB; fi
    if ! run_round "$arm" "$bin" "$port" "$TMP/round_${arm}_${r}.txt"; then exit 1; fi
    echo "[ab] round $r arm $arm done"
  done
done

python3 - "$TMP" "$SIZE_MB" "$CONNS" "$RUNS" <<'PY'
import glob, statistics, sys
tmp, size_mb, conns, runs = sys.argv[1], float(sys.argv[2]), int(sys.argv[3]), int(sys.argv[4])

def arm_stats(name):
    speeds, cpus, rsses = [], [], []
    for r in range(1, runs + 1):
        path = f"{tmp}/round_{name}_{r}.txt"
        try:
            rows = [l.split() for l in open(path) if l.strip()]
        except FileNotFoundError:
            continue
        if not rows:
            continue
        total_bytes = sum(float(x[0]) for x in rows)
        wall = max(float(x[1]) for x in rows)
        speeds.append(total_bytes / wall / 1048576 if wall else 0.0)
        cpu = float(open(path + ".cpu").read().strip())
        # CPU-s/GB for this round: the whole round moved SIZE_MB * CONNS bytes.
        cpus.append(cpu / (size_mb * conns / 1024))
        try:
            rsses.append(int(open(path + ".rss").read().strip()) / 1024)
        except (FileNotFoundError, ValueError):
            pass
    if not speeds:
        return None
    return (statistics.median(speeds), statistics.median(cpus), max(rsses or [0]), speeds, cpus)

a, b = arm_stats("A"), arm_stats("B")
if not a or not b:
    print("[ab] not enough rounds to report")
    raise SystemExit(1)
print()
# The series is printed, not just the median: a ratio of two medians hides whether
# the two arms actually separated, and that is the first thing a reader should check.
print("  per round: throughput MB/s (CPU-s/GB)")
for label, s in (("A", a), ("B", b)):
    print("  %-3s %s" % (label, "  ".join("%.0f (%.2f)" % (sp, cp) for sp, cp in zip(s[3], s[4]))))
print()
print("  arm            throughput          CPU-s/GB        peak RSS")
for label, s in (("A", a), ("B", b)):
    print("  %-10s %8.1f MB/s   %10.2f   %8.1f MiB" % (label, s[0], s[1], s[2]))
print()
print("  B/A: throughput %.3f   CPU-s/GB %.3f   RSS %.3f" %
      (b[0] / a[0] if a[0] else float("nan"),
       b[1] / a[1] if a[1] else float("nan"),
       b[2] / a[2] if a[2] else float("nan")))
print("  ratio > 1 means B is faster / costs more; only this run is comparable.")
PY
