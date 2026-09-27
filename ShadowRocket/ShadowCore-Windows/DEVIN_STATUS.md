
## A84 — `UDPSocketRelayEnabled` arm + `UDPSocketMaxClients` unset semantics

`handlePacket:` branches on `relayEnabled` after `allowUdpPort:` — off
(the `boolForKey` unset default) sends `sendPacket:host:ip:` for a
literal or `sendPacket:domain:port:sport:options:36` for a fake-IP name
straight to the direct relay: no `asyncMatchRuleWithMeta:`, no
`rejectCache`, no proxy channel, and a name that resolves to nothing is
only logged. On, `prepareRelayPacket:` runs the full consult +
`forwardPacket:` dispatch the entry already had.

* `Gates.udp_relay` + `TunConfig.udp_relay` + `udp_relay` [General] key +
  `main.rs` wiring — the `send()` gate sits after the shared socket-table
  reuse (both modes feed existing flows) and before the reject cache.
* `resolve_send_addr` — the send-path `lookup:options:` bits: `0x04` +
  `0x20` always (options 36), `0x01` `force_renew` only for the consult
  tail's three-argument wrapper (options 37); other `resolve_addr`
  callers keep `default_options()`.
* `maxClients` correction: `integerForKey:` unset reads 0 and
  `count > 0` still runs `closeAnySockets` — removed the `==0` early
  return. The clean is `dispatch_async`'d while `writePayload:` already
  ran, so `send_via_backend` now evicts *after* the payload goes out
  (a just-killed flow kept its first write, the binary's order).
* Config: `udp_max_clients` / `udp_timeout` [General] keys →
  `set_max_clients` / `set_udp_timeout` in `install_dns`
  (`UDPSocketActiveTimeout` semantics already cloned: 0→300, max(t,3)).

Verified (`cargo test`, exit 0): `udp` family **123/123** (4 new —
never-consults, consults, ignores-cached-reject, unset-cap reaps),
`tunnel::` 165/165; `cargo fmt --check` clean. Full suite 1249 pass +
3 unrelated parallel-load flakes (`dns_tunnel` x1, `queue` timer, `tls`
shutdown) — each passes in isolation, none touch this diff.
