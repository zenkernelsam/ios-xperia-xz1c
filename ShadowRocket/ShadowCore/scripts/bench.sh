#!/usr/bin/env bash
# Benchmark: ShadowCore vs Xray-core vs sing-box, proxying a local download.
# - Starts a local HTTP origin serving a N-MB file.
# - For each available core, starts a SOCKS5 inbound (direct outbound) and
#   measures throughput (MB/s) and TTFB (ms) for K runs via curl.
# Cores that are not installed are skipped gracefully.
set -uo pipefail
cd "$(dirname "$0")/.."
TMP=$(mktemp -d)
SIZE_MB=${SIZE_MB:-64}
RUNS=${RUNS:-3}
PIDS=()
cleanup() { for p in "${PIDS[@]:-}"; do kill "$p" 2>/dev/null; done; rm -rf "$TMP"; }
trap cleanup EXIT

freeport() { python3 -c 'import socket;s=socket.socket();s.bind(("127.0.0.1",0));print(s.getsockname()[1]);s.close()'; }
ORIGIN_PORT=$(freeport)

echo "[bench] build shadowcore"
go build -o "$TMP/shadowcore" ./cmd/shadowcore || { echo "build fail"; exit 1; }

echo "[bench] origin: ${SIZE_MB}MB file on :$ORIGIN_PORT"
mkdir -p "$TMP/www"
head -c $((SIZE_MB*1024*1024)) /dev/urandom > "$TMP/www/blob.bin"
( cd "$TMP/www" && python3 -m http.server "$ORIGIN_PORT" >/dev/null 2>&1 ) & PIDS+=($!)
sleep 1

# --- core launchers: each starts a SOCKS5 inbound on $1 and echoes nothing ---
start_shadowcore() { # $1 port
  cat > "$TMP/sc.json" <<EOF
{"inbounds":[{"type":"socks5","listen":"127.0.0.1","port":$1}],"servers":[{"type":"direct"}]}
EOF
  "$TMP/shadowcore" -config "$TMP/sc.json" >/dev/null 2>&1 & PIDS+=($!)
}
start_xray() { # $1 port
  local B; B=$(command -v xray || true); [ -z "$B" ] && return 1
  cat > "$TMP/xray.json" <<EOF
{"inbounds":[{"port":$1,"listen":"127.0.0.1","protocol":"socks","settings":{"udp":false}}],
 "outbounds":[{"protocol":"freedom"}]}
EOF
  "$B" -c "$TMP/xray.json" >/dev/null 2>&1 & PIDS+=($!)
}
start_singbox() { # $1 port
  local B; B=$(command -v sing-box || true); [ -z "$B" ] && return 1
  cat > "$TMP/sb.json" <<EOF
{"inbounds":[{"type":"socks","listen":"127.0.0.1","listen_port":$1}],
 "outbounds":[{"type":"direct"}]}
EOF
  "$B" run -c "$TMP/sb.json" >/dev/null 2>&1 & PIDS+=($!)
}

bench_one() { # name startfunc
  local name=$1 start=$2 port; port=$(freeport)
  if ! $start "$port"; then echo "  - $name: SKIP (not installed)"; return; fi
  sleep 2
  local best=0 ttfb=99999 r t s
  for r in $(seq 1 "$RUNS"); do
    read -r s t <<<"$(curl -s -o /dev/null --socks5-hostname "127.0.0.1:$port" \
      -w '%{speed_download} %{time_starttransfer}' \
      "http://127.0.0.1:$ORIGIN_PORT/blob.bin" 2>/dev/null | awk '{print $1, $2}')"
    s=${s%.*}; t=${t%.*}
    [ "${s:-0}" -gt "$best" ] && best=$s
    [ "${t:-99999}" -lt "$ttfb" ] && ttfb=$t
  done
  printf "  - %-10s  %.1f MB/s   TTFB %d ms\n" "$name" "$(echo "$best/1048576" | bc -l 2>/dev/null || echo 0)" "$ttfb"
}

echo "[bench] results (direct outbound, local origin, ${SIZE_MB}MB x${RUNS})"
bench_one "ShadowCore" start_shadowcore
bench_one "Xray-core"  start_xray
bench_one "sing-box"   start_singbox
echo "[bench] done. (Install xray/sing-box in PATH to include them.)"
