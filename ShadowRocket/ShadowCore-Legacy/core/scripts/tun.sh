#!/usr/bin/env bash
# F2 acceptance: TUN abstraction.
#
# Two halves, because creating a real interface needs root:
#   1. contract check through the in-memory pair (always runs)
#   2. real utun: read one IP packet (runs as root; without root we assert the
#      open path reaches the privileged syscall and fails cleanly)
set -uo pipefail
cd "$(dirname "$0")/.."

fail=0
echo "[tun] cargo test (framing + af word + privileged-open contract)"
cargo test --quiet 2>&1 | grep -E 'test result|FAILED' || true
cargo test --quiet >/dev/null 2>&1 && echo "  PASS: unit tests" || { echo "  FAIL: unit tests"; fail=1; }

echo "[tun] loopback pair (kernel side <-> stack side)"
cargo build --quiet 2>/dev/null || { echo "  FAIL: build"; exit 1; }
if target/debug/shadowcore -tun-loopback; then
  echo "  PASS: loopback contract"
else
  echo "  FAIL: loopback contract"; fail=1
fi

echo "[tun] real utun"
if [ "$(id -u)" -eq 0 ]; then
  if target/debug/shadowcore -tun-selftest; then
    echo "  PASS: read one IP packet from a real utun"
  else
    echo "  FAIL: real utun"; fail=1
  fi
else
  # Expected as an unprivileged user: EPERM proves socket()+CTLIOCGINFO worked
  # and connect() is the only step blocked by privilege.
  out=$(target/debug/shadowcore -tun-selftest 2>&1)
  if printf '%s' "$out" | grep -q 'Operation not permitted'; then
    echo "  SKIP: needs root (run: sudo target/debug/shadowcore -tun-selftest)"
    echo "        unprivileged open reports EPERM as expected, so the control"
    echo "        socket path is wired and only connect() is gated on root"
  else
    echo "  FAIL: unexpected non-root result: $out"; fail=1
  fi
fi

[ $fail -eq 0 ] && echo "[tun] ALL PASS" || echo "[tun] FAILURES"
exit $fail
