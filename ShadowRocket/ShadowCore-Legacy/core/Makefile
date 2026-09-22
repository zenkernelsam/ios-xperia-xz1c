.PHONY: all test lint docs check smoke tun preflight interop bench bench-tunnel clean

# F9: one command for the gates, one for the numbers.
all: test

# Everything that must be green before a commit.
test: lint check smoke tun preflight interop docs

# F1 gate: the compiler's own opinions at the same bar as the tests. `fmt --check`
# rather than `fmt`, so a gate never rewrites the tree it is judging; the formatting
# is a commit of its own when it changes (see the handover's note on rustfmt).
# `--all`/`--workspace` rather than the defaults: the workspace's members are the kernel and the
# frontend, and a gate that judged only the package in this directory would let the other one drift.
lint:
	cargo fmt --all --check
	cargo clippy --workspace --all-targets -- -D warnings

# Compile + unit/integration/property tests.
check:
	cargo test --workspace

# r7 gate: the two handovers must describe the tree that is here - every module, every path they
# name, every interop section and every config key. A stale file list reads exactly like a current
# one, so this is a check rather than a habit.
docs:
	python3 scripts/check_docs.py

# F1 gate: mixed inbound (SOCKS5 + pipelined HTTP CONNECT) over the direct backend.
smoke:
	bash scripts/smoke.sh

# F2 gate: loopback contract plus the real utun path (root-only branch is skipped
# without privilege; run `sudo target/debug/shadowcore -tun-selftest` to cover it).
tun:
	bash scripts/tun.sh

# F9 gate: the three TUN adapters' configs checked by the tools that own their schemas
# (`shadowcore` parses it and stops at the privilege boundary, `sing-box check`, `xray -test`).
# Unprivileged on purpose: this is the half of ../scripts/bench-tun.sh that needs no root, which is
# what makes it a gate at all. The script re-cds to ShadowCore/ itself, so the paths hold here.
preflight:
	cargo build --release --quiet
	PREFLIGHT=1 bash ../scripts/bench-tun.sh

# U1 gate: interop with an independent Shadowsocks implementation, including the
# whole path (curl -> SOCKS5 -> SS AEAD -> a Go node -> origin).
interop:
	bash scripts/interop.sh

# F9: throughput through the userspace stack (pooled buffers + smoltcp TCP,
# in-memory TUN pair, no root). The three-way comparison against Xray and
# sing-box on a real TUN needs root and lives in ../scripts/bench.sh.
bench:
	cargo test --release -- --ignored --nocapture bench_

# F9: throughput through the assembled path (TUN, stack, F5, backend, origin),
# with the cipher when scripts/interop.sh provides a node.
bench-tunnel:
	cargo test --release -- --ignored --nocapture bench_tunnel

clean:
	cargo clean
