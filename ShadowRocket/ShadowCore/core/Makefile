.PHONY: all test bench bench-tunnel smoke tun interop check clean

# F9: one command for the gates, one for the numbers.
all: test

# Everything that must be green before a commit.
test: check smoke tun interop

# Compile + unit/integration/property tests.
check:
	cargo test

# F1 gate: mixed inbound (SOCKS5 + pipelined HTTP CONNECT) over the direct backend.
smoke:
	bash scripts/smoke.sh

# F2 gate: loopback contract plus the real utun path (root-only branch is skipped
# without privilege; run `sudo target/debug/shadowcore -tun-selftest` to cover it).
tun:
	bash scripts/tun.sh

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
