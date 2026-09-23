# amneziawg-go v1.0.4 (fork-patched)

Vendored copy of github.com/amnezia-vpn/amneziawg-go v1.0.4 with one fix:

- tun/netstack/tun.go: `pkt.IsNil()` -> `pkt == nil` — upstream calls a
  gVisor fork API that does not exist in any published gvisor.dev/gvisor
  pseudo-version; wireguard-go’s `pkt == nil` is the canonical form.

The vendored copy exists because the module requires gvisor
v0.0.0-20250606233247, whose module zip lacks bazel-generated sources
(pkg/waiter autogen, pkg/bits templates) and cannot be built by the go
tool at all. go.mod instead pins gvisor v0.0.0-20250503011706 — the
release wireguard-go builds against — via a `replace`.
