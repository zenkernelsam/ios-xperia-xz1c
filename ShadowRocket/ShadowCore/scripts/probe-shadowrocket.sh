#!/usr/bin/env bash
# Read-only probe: is the original Shadowrocket installed, is its tunnel up, and
# which of its two entry points can a benchmark drive?
#
# It never changes state: no routes, no VPN toggles, no installs, no sudo, and no
# network traffic unless TARGET is set.
#
# Background, from the static analysis of PacketTunnel, because it decides what a
# number from this machine would even mean:
#
#   Entry A (packet level)  packetFlow -> -[DLWTcpTunnel inputPacket:] -> lwIP.
#     The utun fd is handed over by the system; lwIP terminates the TCP. This is
#     the path KERNEL_PLAN's F2-F5 target.
#   Entry B (connection level) -[NEPacketTunnelNetworkSettings setupHTTPProxySettings:]
#     publishes NEProxySettings, and -[DLWProxyTunnel] accepts connections on the
#     published proxy via GCDAsyncSocket -> DLWProxyStream -> backend. No lwIP.
#
# Which one a tool exercises is a property of the tool, not of the tunnel:
#   - curl ignores the macOS system proxy configuration (it reads env vars and
#     --proxy only), so `curl <url>` through the tunnel goes over entry A.
#   - Safari, NSURLSession and anything else honouring the system proxy goes over
#     entry B while the tunnel is up.
#   - `curl -x <proxy from scutil --proxy>` also goes over entry B.
# This script prints both handles so the two can be measured separately instead
# of being mixed into one number.
#
# Usage:
#   bash scripts/probe-shadowrocket.sh
#   TARGET=https://example.com bash scripts/probe-shadowrocket.sh   # adds a drive test
set -uo pipefail
cd "$(dirname "$0")/.."

APP="${APP:-/Applications/Shadowrocket.app}"
TARGET="${TARGET:-}"

say() { printf '\n== %s\n' "$1"; }
ok()  { printf '   %-28s %s\n' "$1" "${2:-}"; }

# ---------------------------------------------------------------- the bundle
say "app bundle"
if [ ! -d "$APP" ]; then
  ok "installed" "NO - $APP not found"
  echo "   After installing from the App Store, rerun this script. It reports"
  echo "   whether you got the iOS app or a native Mac build, and that decides"
  echo "   whether the number belongs to the engine being ported."
  exit 0
fi
ok "path" "$APP"

# An iOS app on Apple Silicon keeps Info.plist at the top level (and is wrapped
# in Wrapper/); a native Mac build has Contents/Info.plist. The platform key is
# the authoritative check either way.
PLIST=""
if [ -f "$APP/Contents/Info.plist" ]; then PLIST="$APP/Contents/Info.plist"; fi
if [ -f "$APP/Info.plist" ]; then PLIST="$APP/Info.plist"; fi
if [ -z "$PLIST" ]; then
  ok "Info.plist" "NOT FOUND (unexpected layout)"
else
  ok "Info.plist" "$PLIST"
  get() { plutil -extract "$1" raw -o - "$PLIST" 2>/dev/null || echo "?"; }
  ok "version" "$(get CFBundleShortVersionString) ($(get CFBundleVersion))"
  ok "platform" "$(get DTPlatformName)"
  ok "min OS" "$(get MinimumOSVersion)"
  ok "device family" "$(get UIDeviceFamily)"
  case "$(get DTPlatformName)" in
    iphoneos|*iphone*) echo "   -> iOS app running on Apple Silicon: same binary family as"
                       echo "      the 2.2.92 appex being ported. Comparable." ;;
    macosx|*macos*)    echo "   -> native Mac build: a DIFFERENT binary from the iOS appex"
                       echo "      being ported. Same vendor, not the same artifact." ;;
    *)                 echo "   -> platform is unknown here; treat the row as its own subject." ;;
  esac
fi

# ------------------------------------------------------------- tunnel state
say "tunnel state"
if command -v scutil >/dev/null; then
  echo "   VPN configurations (scutil --nc list):"
  scutil --nc list 2>/dev/null | sed 's/^/     /' || true
fi
echo "   utun interfaces:"
ifconfig 2>/dev/null | grep -E '^utun[0-9]+' | sed 's/^/     /' || echo "     (none)"
echo "   default route:"
route -n get default 2>/dev/null | grep -E 'gateway|interface' | sed 's/^/     /' || true
echo "   system proxy settings (scutil --proxy) - this is what entry B advertises:"
scutil --proxy 2>/dev/null | sed 's/^/     /' || true

# --------------------------------------------------------- provider process
say "provider process and its listening sockets"
PIDS=$(ps -Ao pid=,comm= 2>/dev/null | grep -iE 'packetTunnel|shadowrocket' | awk '{print $1}' | tr '\n' ' ')
if [ -z "$PIDS" ]; then
  ok "provider" "not running (tunnel is down)"
else
  ok "pids" "$PIDS"
  ps -Ao pid=,comm= 2>/dev/null | grep -iE 'packetTunnel|shadowrocket' | sed 's/^/     /'
  echo "   listening TCP ports owned by it:"
  lsof -nP -a -p "${PIDS// /,}" -iTCP -sTCP:LISTEN 2>/dev/null | sed 's/^/     /' \
    || echo "     (none readable; try: sudo lsof -nP -iTCP -sTCP:LISTEN | grep -i shadow)"
fi

# ------------------------------------------------------------- drive tests
say "drive handles"
PROXY_HOST=$(scutil --proxy 2>/dev/null | awk '/HTTPProxy/{h=$3} /HTTPPort/{p=$3} END{if(h)printf "%s:%s", h, p}')
if [ -n "$PROXY_HOST" ]; then
  ok "entry B proxy" "$PROXY_HOST (from scutil --proxy)"
  echo "     measure B:  curl -x http://$PROXY_HOST -o /dev/null -w '%{speed_download}\n' <url>"
else
  ok "entry B proxy" "not published (expected while the tunnel is down)"
fi
echo "     measure A:  curl -o /dev/null -w '%{speed_download}\n' <url>   (curl ignores the system proxy)"
echo "     a SOCKS listener here would also be drivable directly:"
echo "       lsof -nP -iTCP -sTCP:LISTEN | grep -i -e shadow -e packetTunnel"

if [ -n "$TARGET" ]; then
  say "drive test against $TARGET"
  for label in A B; do
    if [ "$label" = A ]; then
      out=$(curl -sS -o /dev/null --max-time 20 -w '%{http_code} %{speed_download} %{time_starttransfer}' "$TARGET" 2>&1)
    else
      [ -n "$PROXY_HOST" ] || { ok "B" "skipped (no published proxy)"; continue; }
      out=$(curl -sS -o /dev/null --max-time 20 -x "http://$PROXY_HOST" \
              -w '%{http_code} %{speed_download} %{time_starttransfer}' "$TARGET" 2>&1)
    fi
    ok "entry $label" "$out"
  done
  echo "   If A works but B does not, the tunnel is serving raw IP only."
  echo "   If both work, they are separate paths and must be measured separately."
fi

say "next"
cat <<'EOF'
   With the tunnel up, the three things worth recording are:
     1. entry A throughput (curl, which bypasses the system proxy) - the path
        that KERNEL_PLAN's F2-F5 target, and the one comparable to a TUN case.
     2. entry B throughput (curl -x <published proxy>) - the connection-level
        path, which has no lwIP in it.
     3. CPU seconds per GB of the provider process for each, sampled the way
        scripts/bench.sh samples a client.
   A SOCKS listener that shows up in the lsof output would be the cheapest
   handle of all: it is drivable by the same bench.sh row shape as the others.
EOF
