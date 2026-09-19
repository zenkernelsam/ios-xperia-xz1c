#!/usr/bin/env bash
# U1 interop: does the Shadowsocks AEAD wire format interoperate with an
# implementation that is not this one?
#
# The server is Go (standard library only, no code shared with the kernel), so
# a pass means the salt, the HKDF subkey, the record boundaries and both nonce
# counters match what a different SS implementation expects.
#
# Two levels run:
#   - interops_with_the_go_shadowsocks_server: the framing directly
#   - ss_backend_reaches_the_go_server: through the Shadowsocks backend the
#     relay uses, so salt generation and the address header are covered too
set -uo pipefail
cd "$(dirname "$0")/.."

TMP=$(mktemp -d)
BIN="$TMP/ss_server"
# shellcheck disable=SC2064
trap "kill \${SRV:-} 2>/dev/null; rm -rf '$TMP'" EXIT

echo "[interop] build the Go server"
( cd scripts/interop && go build -o "$BIN" . ) || { echo "  FAIL: go build"; exit 1; }

PORT=$(python3 -c 'import socket;s=socket.socket();s.bind(("127.0.0.1",0));print(s.getsockname()[1]);s.close()')
"$BIN" "$PORT" >"$TMP/server.log" 2>&1 & SRV=$!

for _ in $(seq 1 60); do
  python3 -c 'import socket,sys;s=socket.socket();sys.exit(0 if s.connect_ex(("127.0.0.1",int(sys.argv[1])))==0 else 1)' "$PORT" && break
  sleep 0.1
done

echo "[interop] Rust client <-> Go server on 127.0.0.1:$PORT"
# A filter matching both test names; cargo's exit status decides the result,
# because grepping its output would report success on a failing run.
LOG="$TMP/test.log"
if SHADOWCORE_SS_INTEROP="127.0.0.1:$PORT" cargo test --quiet the_go -- --ignored --nocapture >"$LOG" 2>&1; then
  grep -E '^test result' "$LOG" | sed 's/^/  /' || true
  echo "[interop] PASS - the Go server decrypted and re-encrypted our records"
  grep -E 'target|echoed' "$TMP/server.log" | sed 's/^/  server: /' || true
else
  echo "[interop] FAIL"
  cat "$LOG"
  cat "$TMP/server.log"
  exit 1
fi
