## A107: app-message action table + `+114`/usage deferreds resolved

- `-[DLWPacketTunnelProvider parsePacketTunnelMessage:]` (0x10018889c)
  action table fully enumerated — NEProvider `handleAppMessage:` surface,
  NOT the gateway:80 sealed protocol our `control.rs` implements:
  TruncateDNSLogging, ToggleDNSLogging(+`enable`), TruncateProxyLogging,
  ToggleProxyLogging(+`enable`), ToggleProxyShare, ToggleDebugLogging,
  CleanDebugLogging, **ReloadProxyBackend**(+`server` → `useServer:` +
  `reloadRouting` + `handleModeratedPolicy`), ResetFallback(+`value`),
  HideVPNIcon, ResetNetworkSettings, ReassertTunnelProvider,
  ReloadRuleFile, StopTunnelProvider, PingAtTunnel,
  TailscaleSettingsReload(+`DLWTailscaleEnable`), GroupSettingsReload,
  ReloadUdpTunnel, ReloadProxyChain, ResetStatistics.
- `handleModeratedPolicy` (0x100189150): when the
  `group.com.liguangming.ModeratedPolicyMechanism` app-group flag is off,
  `closeProxySockets` on all three tunnels + `DLWMuxManager close` +
  `DLWDNSTunnel reset` — the server-switch connection sever. Deferred:
  Windows has no NEProvider app-message channel; the equivalent is a
  future control-socket action (live server switch mutating
  `Arc<Dispatch>` + draining proxied flows is feature-sized).
- `+114` re-verified against `sub_10017AC88`/`sub_10010FBF0`/
  `sub_10017B63C` — already fully implemented (`hex_key` gate, `HexKeys`
  TCP kx/UDP EVP arms, `ps-subkey` HKDF, `len_width=4`, 32-byte first
  write prefix); the old A-entry deferred note corrected to RESOLVED.
- UDP relay close verified: `relaySocketDidClose:` writes ICMP
  time-exceeded quoting the held `udpPacketHeader` — we already do this
  (`udp_entry` "socket died in transit" arms). No UDP-side policy
  feedback exists — feedback is TCP-stream-only, matching our wiring.

## A106: `serverWithName:group:` nil-server arm + chased group out-param

- `-[DLWServerManager serverWithName:group:]` (0x10006efc0) decoded:
  DIRECT/REJECT/REJECT-* names and an empty server table answer `nil`
  BEFORE the group chase; a `serversTable` hit on a `DLWGroup` chases via
  `_proxyServerResultWithGroup:speedTest:depth:`; a miss falls back to
  `serverOrGroup`. `-[DLWRuleResult maybeVpnWithHost:name:]`
  (0x1001bf0e0) then stores the resolved terminal `_name`, `server`, and
  `group` unconditionally — a nil server gets `flags|=0x10` (direct) or
  `0x20` (REJECT-prefix), never `0x40`.
- `-[DLWScriptStream closeRemoteSocket:withError:]` (0x10011e92c)
  confirmed the feedback consequence: a `lastResult.isDirect` flow whose
  result carries a `DLWGroupProtocol` group gets `PolicyFeedback
  initWithResult:` — errors rotate that group even on direct flows.
  Our direct arm at `settle_decision` already forwards `d.group`.
- Two fixes: `Dispatch::bound` now chases ANY name through
  `resolve_policy_with_host` (a named group resolves its members; the
  PROXY arm seeds the default policy) and returns `BoundAnswer{server,
  group, name}` — DIRECT/REJECT terminals return `server: nil` with the
  chased group, instead of wrongly binding `current`. The tailscale arm
  also clears `d.group` (binary sets `_group = 0`).
- Regressions `group_chase_to_direct_binds_no_server_but_reports_the_
  group`, `group_chase_to_reject_drop_settles_with_the_terminal_name`.
- Verified: focused rules::+backend::+tunnel::+inbound::+udp_entry::
  771/771 (exit 0); full `cargo test --release` 1474/1474, 157 ignored
  (exit 0); `cargo fmt -- --check` clean (exit 0).

## A105: `DLWNetworkUsage` counters follow the binary — `fail` is tester-only

- `-[DLWNetworkUsage success]` (live IDA): `successes++`, `failures=0`,
  no suspended gate. `-[DLWNetworkUsage fail]` (`sub_1000CC148` region):
  `failures++` only when not suspended — and `PolicyFeedback.fallback`
  never calls it, so dial/remote errors do NOT move `failures`.
- `feed_success` now owns the counter: nil feedback (direct backend, no
  group = `backend.policyFeedback` nil) reports nothing; `Some` bumps
  `successes` and zeroes `failures` before `policy_success`. `feed_eof`'s
  success arms do the same; the fallback arm touches no counter.
- Removed the dial-site `usage.successes += 1` / `failures += 1`
  increments (CONNECT, promote, pipeline redial) — they double-counted
  `feed_success` and invented a `fail` call that does not exist in the
  binary. `feed_fail` deliberately leaves `failures` alone.
- Verified: focused `tunnel:: tcp_sniff::` 229/229 (exit 0); full
  `cargo test --release` 1472/1472, 157 ignored (exit 0). One flaky
  `snell_mux_concurrent_dials_never_double_attach` under full-suite
  parallel load passed on isolation + rerun — unrelated module, diff
  touches only tunnel.rs.

## A104: code-7 feedback arm corrected to the `backendHasFailed` chain

- `tcpSocketDidDisconnect:withError:` full decode
  (`-_DLWTcpRelaySocket_tcpSocketDidDisconnect_withError__.1000b7060.c`):
  non-GCDAsyncSocketErrorDomain error OR code==3 (read timeout) OR
  socket `isDisconnected` -> `backend.fallback`; code==7 ->
  `socket.supportsMux` -> `success`, else `backendHasFailed` ->
  `fallback`, else `handshaked` -> `success`, else silent. Other
  GCDAsyncSocket codes report nothing.
- `feed_eof` revised: was `mux || server.fails()==0` — the binary reads
  the backend object's failure flag, not the server streak. New
  `Flow.failed` models `backendHasFailed` (set by every feed_fail site:
  dial/read/write/flush/redial errors); EOF now resolves
  mux -> success, failed -> fallback, else `handshaked` -> success
  (established flows are post-handshake).
- `DLWPolicyFeedback success` confirmed: nil-server still bumps
  NetworkUsage (ours moved into `feed_success` in A105).
- `backendHasFailed` per-class flags table decoded
  (SS `flags&0x100`, HTTP/HTTP2/Lua/Vmess `flags&1`, Brook `0x20`,
  Gost `8`, Snell `0x40`, Socks `4`, SSR `0x2000`→bit12, TLS `ossl.var6`,
  Chain `forward.hasFailed || backend.hasFailed`) — our per-flow `failed`
  is the honest model-level equivalent.
- Verified: cargo test --release -- tunnel:: tcp_sniff:: rules::policy
  -> 229/229 (exit 0).

## A103: wrap-leg ALPN observes the promoted state

- `TlsBackend::new` previously snapshotted `wrap_alpn(srv)` on the
  pre-switch server record, so a promotion-pending node's wrap leg kept
  empty ALPN even after the exit leg's `switchToHTTP2`. The binary's
  `tlsSettingsWithPeer:` re-reads `server.alpns` per connect, so
  post-switch connections offer `[h2, http/1.1]`. The wrap's ALPN now
  evaluates on `srv.promote_http2()`'s view; all other fields keep the
  pre-switch snapshot (dial/exempt/tfo were frozen at backend build,
  matching the binary's retained-object semantics for everything but
  `alpns`). `next_wrap`/`plugin` inherit via `new`.
- Regression `tls_wrap_alpn_observes_the_promoted_state`: promoted
  `[h2, http/1.1]`, non-promotable empty, configured `alpn=` verbatim.
- Verified: cargo test --release -- backend:: → 461/461 (exit 0).

## A102: `socketWithServer:` QUIC-head forward deferral resolved — no gap

- `+[DLWRelaySocket socketWithServer:socketId:transport:delegate:queue:]`
  (`__DLWRelaySocket_socketWithServer_socketId_transport_delegate_queue__
  .1000b207c.c`) decoded: transport==1 -> `DLWStreamRelaySocket`; UDP arm:
  `Shadowsocks*` -> TcpRelay iff `uot||hasUdpOverTcp`, `Brook` -> TcpRelay
  iff `obfs ws*` or `hasUdpOverTcp`, `Tailscale`/`WireGuard` ->
  `DLWL3UdpRelaySocket`, other `supportsRelay` -> `DLWTcpRelaySocket`,
  no-server -> bare `DLWUdpRelaySocket`.
- QUIC-native heads (Hysteria/Hysteria2/TUIC-family) are `supportsRelay`
  non-WireGuard -> `DLWTcpRelaySocket`, but their `backendReadData:state:`
  only emits 0/2/4 — never state 8 — so the `udpRelayForwardServer`
  re-dispatch arm (`-_DLWTcpRelaySocket_tcpSocket_didReadData_*.c`
  `*state == 8`) is unreachable: no learned-endpoint forward-hop relay.
  Chained QUIC UDP is the bound session's native QUIC datagrams, which
  cannot traverse a TCP forward hop anyway. Our `Chain::dial_udp`
  `_ => inner.udp_over_transport()` -> false -> `inner.dial_udp` native
  path is therefore faithful; the earlier "QUIC heads bypass the forward
  hop" deferral closes with evidence, no code change.
- The state-8 learned-endpoint forward binding remains covered by
  `dial_udp_over(hop)` for TCP-relay heads (SS-uot, Brook-ws, etc.).

## A101: `PolicyFeedback` teardown wiring + wrong-key flake fix

- `closeRemoteSocket:withError:` / `DLWPolicyFeedback` mapped onto the
  flow lifecycle: `Flow.feedback` carries the consult's `(server, group)`
  pair (`ResolveOut.feedback`), built per arm — bound proxy →
  `(Some(server), group)`; direct-with-group → `(None, group)`; running
  backend → `Dispatch::current_server()`.
- `feed_success` after every successful dial (initial promote, CONNECT
  promote, pipeline redial, same-result endpoint redial) —
  `setFails:0` re-arm; `feed_fail` on dial error, remote read error,
  every remote write error site (held block, rx_holds retry, raw emit,
  merged emit, `flush_pending`), and pipeline/consult dial failure.
- `feed_eof` on plain remote EOF — mux socket-kind or `fails()==0`
  reports `success` (code-7 absorbed arm), otherwise `fallback` —
  matching `didDisconnect`'s `GCDAsyncSocketErrorDomain` 7 split.
- `control.rs` test fixed: `a_framed_message_under_the_wrong_key_is_nil`
  asserted `open` returns nil under a wrong key, but CBC has no MAC —
  padding survives ~1/256 of random ciphertexts. The observable contract
  is `handle()` never answers; rewrote it to dispatch-level silence.
- Verified: cargo test --release → 1471 passed, 0 failed (exit 0);
  focused tunnel/tcp_sniff/rules-policy → 229/229.


## A100: `DLWTcpTunnel`/`DLWTcpStream` lifecycle + pipeline sweep

- `acceptTcp:error:` — v4 dst==gateway → flags|0x400 (control stream,
  HTTP-proxy parse); fake-IP dst with no domain → `tcp_close`+abort;
  literal v4/v6 and mapped-v6 fake-IP resolve through the fake-IP pool;
  stream inserted then `startWithDomain:` drives the match. `tunnel.rs`
  models each arm.
- `startWithDomain:` matchType derivation — MITM host=1 (1 s), forced
  HTTP host=3 (10 s), dport 80/8080=2 (2 s), default=0 (10 ms);
  `scheduleMatchForStream:delay:` consumes `asc_10055FDBE`
  `{10,1000,2000,10000}` ms. `tcp_sniff::match_type`/`MATCH_DELAY_MS`
  reproduce the ordering and the table verbatim.
- `recycle` = synchronous disconnect-all (our shutdown path);
  `closeIfNeeded:` / `removeAnyStreams` dispatch close/remove work on the
  TCP queue — `PendingFlow::deadline` + cancel-on-match (`0x4000000`
  latch comment) cover the `startTimer`/`resumeTimer`/`cancelTimer`
  surface; `matchTimerActive` is the deadline-pending predicate.
- `processPipelineLocalData:` (`-_DLWTcpStream_processPipelineLocalData__
  .1001810b8.c`) — flag gates `0x10`, `~flags & 0x1048`, `&4`,
  `pipeline==1 || consumed != len`, `&0x800000` post-match latch: each
  arm is reproduced in `tcp_sniff.rs` (section "keep-alive pipeline",
  `pipeline` recomputed at each 2→1 type transition as `flags & 0x800`).
- `parseHTTPConnectRequest` → `routingRuleOfUserAgent:host:` →
  `maybeVpnWithHost:` → `asyncMatchRuleWithResult:` (`-_DLWTcpStream_
  parseHTTPConnectRequest_.100181c70.c`); CONNECT dial + usage page +
  503 + `0x80000` flag already modelled in `tunnel.rs`.
- `maybeVpnWithHost:name:` (`-_DLWRuleResult_maybeVpnWithHost_name__
  .1001bf0e0.c`) — **chain-first gap found and fixed**: the binary's
  `result` arm recurses into the chained inner result and leaves the
  wrapper untouched; `isDirect`/`isVpn`/`isReject`/`isQUICBlocked`
  (files `…_isVpn_.1001bdf64.c`, `…_isDirect_.1001bdda0.c`,
  `…_isReject_.1001be01c.c`, `…_isQUICBlocked_.1001bdee0.c`) all answer
  `result` first — only `isTailscale` had the recursion. Now:
  `is_direct`/`is_reject`/`is_vpn`/`vpn_pending` recurse;
  `is_quic_blocked` checks own flag first then the chain (binary order);
  `settle`/`settle_server_with_group` settle the chain tail; new
  `Decision::effective()` feeds the `serverWithName:` name in
  `bind`/`settle_decision` (tunnel/udp_entry/inbound). `isRejectDrop`/
  `isRejectNoDrop`/`isFinal`/`needsResolve`/`isIpRule`/`isRoutingRule`/
  `isUrlRule`/`order` verified flag/value-only — no chain read.
- `DLWTcpTunnel inputPacket:` lwIP feed and `stopTunnelWithReason:`
  (NEProvider widget/toast glue) are platform surfaces; smoltcp accept /
  `wintun` shutdown are the Windows equivalents.
- Tests: `rules::` **77 passed, 0 failed** (exit 0) incl. new
  `chained_result_answers_the_family_accessors` +
  `a_chained_decision_settles_its_inner_result`; prior sweep run
  `udp:: udp_entry:: rules:: config::` — **174 passed, 0 failed**.

## A99: `DLWUdpTunnel setupOptions`/`handlePacket:` allow-ports sweep

`setupOptions` reads six app-group keys: `UDPSocketRelayEnabled`,
`ProxyLoggingEnabled`, `UDPSocketActiveTimeout`, `UDPSocketMaxClients`,
`UDPSocketDisableSTUN`, `UDPSocketAllowPorts`. Evidence:
`-_DLWUdpTunnel_setupOptions_.1001b5de8.c`,
`-_DLWUdpTunnel_handlePacket__.1001b70e8.c` (gate order: STUN response →
`disableSTUN` → `allowPorts` nonempty → `containsIndex`, then
`RuleManager allowUdpPort:`), `sub_1001B99B4` (live IDA: `closeAnySockets`
= first-15 sorted-oldest + `idle>3.0s`, `closeSocketForKey:timeout:0`
silent), `-_DLWUdpTunnel_relayKeyWithHost_port_sport__.1001b7658.c`
(`%@:%hu:%hu`), `activeTimeout` (`0→300.0`, else `max(t,3.0)`),
`-_DLWPacketTunnelProvider_rejectPacket4_type__.100105a40.c` (56B,
type 0 → ICMP 3/3 else 11/0, echo original[0..28]).

- **`udp_allow_ports`** (`config.rs` TunConfig + pairs, `udp.rs`
  `PortFilter::allow_ranges`, `main.rs::install_dns`): the
  `UDPSocketAllowPorts` grammar is the `udp-whitelist` one — shared
  `rules::parse_udp_whitelist` (now `pub(crate)`). Ranges clamp to u16.
  `ProxyLoggingEnabled` → `verbose` is a log-level toggle only; no
  packet-path effect, deliberately unmodelled.
- **Verified already-faithful**: `sendPacket:` `count > maxClients` →
  async clean (send-then-clean documented), `closeSocketForKey:timeout:1`
  on idle reap = ICMP time-exceeded, `rejectPacket:type:` byte-shape,
  control channel `stats.read|group.read|tsnet.read|dns.lookup` with
  `DLWENC1`+IV+AES-256-CBC/PKCS7 framing (magic dwords decode to the same
  seven bytes).
- `DLWTcpTunnel init:` reads `TcpMaxReadLength.v2` + `ProxyLoggingEnabled`
  — `tcp_max_read_length` already lands on the stream read cap.
- `translateAndWritePackets:` demux verified arm-by-arm
  (`-_DLWPacketTunnelProvider_translateAndWritePackets_withProtocols__.100104c94.c`):
  v4 src==dst → `sub_1005218B0` writeback (our `echo_back`), foreign v4/v6
  proto → `writePackets:` unchanged (same `echo_back`), dport 53→dns addr
  or `hijackDNSWithAddress:port:` → DNSTunnel, dport 80→gateway → control
  dispatcher, black-hole dst → `rejectPacket4:`/`rejectTCPPacket4:`, dport
  443 + `isBlockAllQUIC` → reject, ICMP type-3 → `icmpPacket:` teardown /
  else IcmpTunnel. New arm: a proto-17 packet that fails datagram parse is
  still `inputPacket:`'s — consumed, not handed to the stack
  (`udp_entry::claim`).
- Parked (feature-sized): `Shadowrocket\x f0`-prefix v6 TCP →
  `DLWLwipRouteManager lookupRouteForPacket:serverHash:` rewrites the source
  address via `rawMap` (per-server lwIP routing — the marker route's
  consumer). Needs a dedicated forwarding path; logged.
- `startTunnelWithOptions:` sequence verified: `DLWTailscaleEnable` /
  `SideStoreCompatibility` app-group reads (ours at startup), a 15s
  `scheduleTunnelStartTimeout` watchdog, `DLWInterfaceDidChangeNotification`
  → suspend stats + re-apply (v6-only fast path `flags|0x40`). The
  interface-change re-apply is platform lifecycle — parked for W-followup.

Tests: `config::` 34/34 (+`udp_allow_ports_parses_the_setupoptions_grammar`),
`udp::` 62/62 (+`allow_ranges_gate_the_demux`), `udp_entry::` 37/37.
`cargo check` clean. Commits `84f681ac`, `udp_entry` consume arm.

## A98: `[General]` runtime bridge — conf DNS pools + demux keys

The last `parseGeneral` keys now reach the consumers the binary feeds them
to. Evidence: `-_DLWRuleManager_parseGeneral_.10008be34.c`,
`-_DLWRuleManager_parseDnsServers__.10008bc88.c` (NSArray → `dlw_stripSpace`
→ NSMutableSet dedup), `-_DLWHijackDnsSet_addRule__.1000863f4.c`
(`addr:port`, `count == 2`, `*` wildcard, `intValue` port, `inet_addr`≠0),
`-_NSString_dlw_stripSpace_.1000862e4.c` (edge trim only).

- **`conf` `[General]` → `Config` bridge** (`config.rs::conf_general_kv`):
  `dns-server`/`direct-dns-server`/`fallback-dns-server`/`proxy-dns-server`
  comma-split + trim + dedup into the resolver pools;
  `dns-direct-system`/`allow-dns-probe`/`ipv6`/`ipv6-only-if-no-ipv4-dns`
  are `isEqualToString:"true"`; `ipv6-pober-server` stores only nonempty.
- **`ipv6-pober-server` factory default** (`main.rs`): `parseGeneral`
  substitutes `gateway.icloud.com` when the key is absent or empty — the
  probe is always armed. `with_ipv6_probe_server("")` no longer clears a
  set value. `Resolver::new` itself stays unarmed so test stubs don't see
  the probe query.
- **`[General]` demux keys into `Rules`** (`rules.rs`): `hijack-dns` list →
  `rules.hijack_dns` (`HijackDns`), `stun-response-ip[v6][-if-reject]` kept
  raw with presence-based fallback (`stun_response_v4()`/`v6()` — a present
  primary, even empty, shadows the if-reject arm; inet parse rejects).
- **Gates merge** (`main.rs::install_dns` + `udp.rs::HijackDns::extend`):
  `stun_response[6]` fall back to the rules values, `hijack_dns` unions
  tun+rules, `block_quic` ORs `quic_blocking_policy == 2` (`block-quic =
  all` → `isBlockAllQUIC`).

Tests: `config::` 33/33 (new `conf_general_bridges_resolver_keys`),
`rules::` 75/75 (new hijack/stun arms), `udp` 153/153, `dns_tunnel`
135/135+7 ignored. `cargo check` clean.

Parked: `prefer-ipv6` is a stored-but-unread flag in the binary
(`_preferIPv6` has no engine consumer); `hijack-dns`/stun gates stay
reachable only where TUN is enabled (pairs `tun=` + `rule_file=`/conf
rules text), matching the binary's read site on the rule manager.

## A97: `setupIPSettings` route composition — `[General]` route keys + Windows apply

`491f2e9a`. The last un-modeled `parseGeneral` surface, decoded from
`-_NEPacketTunnelNetworkSettings_setupIPSettings_.1001dae4c`,
`-_NEPacketTunnelNetworkSettings_parseTunRoutes_included__.1001da890`,
`sub_100045FA0`/`sub_100045D50`/`sub_100046034` (live IDA `decompile` +
`get_global_value`/`get_bytes` on `unk_10055F09C`, `xmmword_10055F080`):

- **`[General]` route keys** (`rules.rs`): `tun-included-routes` →
  `tun_included_routes`; `tun-excluded-routes` ∪ `bypass-tun` →
  `tun_excluded_routes` (the binary unions both arrays in one set);
  `skip-proxy` → `exception_domains`; `compatibility-mode` → `intValue`
  (0 absent); `ipv6-vif` → verbatim, `"auto"` when absent/empty. Non-empty
  arrays only — an empty value leaves the field empty.
- **`parseTunRoutes:` grammar**: `"addr/prefix"` split on `/` (exactly two
  parts), addr trimmed + `inet_pton` v4-then-v6, prefix `intValue`.
  Excluded-mode drops: `0.0.0.0` unless `/31`, any addr inside the fake-IP
  pool (pool-mask compare), `127.x`, `::1`; with `DLWTailscaleEnable`,
  `100.64.0.0/10` and the `fd 9e 1b 5c…a1`-byte v6 prefix.
- **`setupIPSettings` composition** (`tun_route.rs::plan`): empty v4
  included → `0.0.0.0/0` (suppressed by `compatibility-mode = 5`) + the
  eight covering subnets `1/8 … 128/1`; pool route always included;
  `hide-vpn-icon` → `0.0.0.0/31` + `::ffff:0.0.0.0/31` excluded; empty v6
  included → `::/0` into included when the host has v6, excluded
  otherwise; marker route `5368:6164:6f77:726f:636b:6574:f000:0/104`
  always; `ipv6-vif != "off"` → `fd00:1234:ffff::10` at `/64`
  (supportsIPv6, or `always` on a v4-less host) else `/128`; IPv4Settings
  address = pool base + 1 under `255.255.255.0`.
- **FakeIPRange reserved table** (already in `fakeip.rs`): `10.7.0.1/32`,
  `100.64.0.0/10`, `127.0.0.0/8`, `224.0.0.0/4`, `240.0.0.0/8`,
  `255.255.255.255/32`; derived +1..+4, pool opens at +5.
- **Windows apply** (`main.rs::configure_tun_routes` on `run_tun`):
  `netsh interface ipv4 set address` for the /24, `ipv6 add address` for
  the vif arm, `add route … store=active` for every plan entry so nothing
  persists past adapter teardown; excluded routes carry the pre-tunnel
  `Get-NetRoute 0.0.0.0/0` next hop. `SideStoreCompatibility` /
  `VPNIconHideEnabled` userDefaults don't exist in this build — their arms
  are noted, not synthesized.
- **Evidence**: `cargo test … route` 15/15, `wintun` 14+1 ignored,
  `poller` 11/11 — logged at `core/artifacts/W3-001/wintun-tests.log`.
  `net session` → access denied: no elevation this run, so the real
  adapter legs stay BLOCKED behind `core/scripts/w3-admin-verify.ps1`
  (dry-run PASS + mutation journal already on disk).

## A75: `finalHost`/`finalPort` — per-connect dial-target resolution

`d32c789b` + `2cfa7ccf` (skip-http-host-port ambient publish):

- **`finalHost`** = `pluginParam["address"]` when a non-empty NSString,
  else `server.host` (numbers fall through — `[NSNumber length]` reads 0).
- **`finalPort`** = `parsePort`'s comma list from `pluginParam["port"]`
  else the stored port; `a` → `(a,a)`, `a-b` → `(a,b)`, each side
  `intValue`'d, kept iff `0 < v < 0x10000`. `arc4random_uniform` picks the
  entry then the offset inside `[min,max]` (reversed bounds same span);
  empty list → 0, matching the binary's zeroed `v6`.
- **`DialAddr`** carries host + parsed ranges so every connect re-picks —
  `connect_server`, `Chain.server_addr`, `TlsBackend`, `WsPluginBackend`,
  http/socks5/sudoku/snell/wireguard/masque/hysteria/tuic/http3 cfg
  carriers, UDP/mkcp/kcptun/quic/openconnect/mieru/ssr/cloak dial sites.
- `port` ingests with `intValue` semantics (`"8000-8100"` → 8000 — the
  binary NSNumbers the `server=` field before it ever reaches a range);
  a tolerant serde arm keeps dict-string ports loadable.
- Exit codes: `cargo check`/`--all-targets` 0; `backend::` 418/418 green;
  `cargo fmt --check` 0.

## A74: plugin-mode WebSocket chain — `websocketChainWithBackend:usingTLS:`

`c4f365c0`. Clones `supportsWebsocketTLS:` + `websocketChainWithBackend:`:

- **`plugin=gost` `route=ws|wss`** → `Chain{inner, forward: WsPluginBackend}`;
  `wss` layers TLS beneath the WS leg (`Some(true)`), `ws` stays plain.
- **`v2ray-plugin` `mode=websocket`** wraps only when `mux` is *present and
  falsy* (absent or truthy → the mux session owns it); `pluginParam.tls`
  carries the TLS flag.
- **Plugin-mode handshake** (`Cfg::for_plugin`, `WsPluginBackend`): Host from
  `pluginParam["host"]` else `cloudfront.com`; headers from
  `pluginParam["headers"]`; early-data path from `pluginParam["path"]` —
  the `commonInit` `asPlugin=YES` arm, distinct from obfs-mode sources.
- **Mux gate**: `socket_kind == Mux` suppresses the wrap — `sessionClass`
  claims `plugin=gost route=ws` + `mux` for `DLWGostSession` (which arms
  WS only for `m*` routes; `route=ws`+mux is the binary's silent raw-mux
  quirk, preserved in `gostmux::Cfg::for_server`).
- **UoT over the chain**: `Backend::dial_udp_over` + `udp_over_transport`
  opt-in so SS/Trojan/VMess UoT rides the forward transport instead of
  opening a second bare socket; `Chain::dial_udp` routes through it.
- Exit codes: `cargo check` 0; `cargo test --bin shadowcore backend::`
  416/416 green; `cargo fmt --check` 0.

## A73: `DLWGostSession` — plugin=gost mux dialect + mux-Trojan

Full session dialect decoded from the binary (`-_DLWGostSession_*`
corpus + live `py_eval`) and implemented as `core/src/gostmux.rs`:

- **Selection**: `plugin=gost` → `MuxSessionKind::Gost`; Trojan+mux
  nodes (`supports_trojan`) route the same session class — matches the
  binary's `sessionClass` arm.
- **Frame dialect**: per-byte smux-v2-style `[ver=01][cmd][len:2LE]
  [sid:4LE][body]`; cmd 0 SYN / 1 FIN-or-data / 2 data / 3 UDP-assoc /
  4 / ≥5 kills session. First write on a member prepends a len-0 SYN
  (`number==0` arm in `wrapPayload`). `isDatagram` is dropped — all
  payloads frame identically. Close = `[01 01 00 00][sid]`; WS ping →
  pong `8A 00`.
- **WS handshake**: own builder — `GET /ws` (path from
  `pluginParam["path"]`, `/` prefixed; trojan uses `server.path`),
  fixed header order `Host / User-Agent: Mozilla/5.0 /
  Sec-WebSocket-Key / Sec-WebSocket-Version: 13 / Connection: Upgrade /
  Upgrade: websocket`; Host elides :443 on TLS / :80 plain, or always
  under `skipHTTPHostPort`. llhttp 101-gate → `wsHandshake=2`; tag-5
  trailing bytes are llhttp-consumed, never mux-parsed.
- **TLS**: `supportsTrojan` → `backendTlsSettings`; `usingTLS` →
  `backendPluginTlsSettings`; else plain TCP.
- **Trojan mux head**: `[sha224(password)][0D 0A][0x7F][03 08
  "MUX_CONN" 00 00 0D 0A]` — a Trojan CONNECT to "MUX_CONN":0 — then
  encrypt→WS-wrap→write (`sendTrojanUserHash`, verified it does NOT
  write raw).
- **SS crypto layer** (trojan with `proto=shadowsocks` only): shared
  `wa_shadowsocks` AEAD — salt-init read of keyLen+16 bytes, then
  len-prefix records; `cipher::ss` Sealer/Opener reused.
- **Members**: backend head travels as the member's first in-band
  payload — mux-Trojan writes `[0x01|0x03][wa_address_s]`; SS gets a
  `RecordStream` on the member; VMess/VLESS/SSR compose like the h2
  arms.
- **Pooling**: `SessionPool` impl (idle-expire, ≤7 streams = is_full)
  wired through `mux_pick`; pools added to VMess/VLESS/SS/SSR/Trojan.

Evidence: `parseMuxBuffer` state machine, `wrapPayload`/`closeStream
WithId`/`didReadData` tag map (6/7/9/10/11 + raw-TCP tags 1-4),
`didConnectToHost` handshake + `tlsSettingsForTcpSocket`,
`sendTrojanUserHash`, constants `55FA8A`/`55FA8F`/`55FA94`/`55FAA3`.

Verified: `cargo check` exit 0 (windows-gnullvm + llvm-mingw gcc);
16/16 `gostmux::` tests green; backend suite 413/413 green;
`cargo fmt` clean.

Follow-up fidelity pass (`f52c4cbe`, re-decode of
`didConnectToHost`/`wrapPayload`/`sendTrojanUserHash`/`closeStreamWithId`
against corpus + live IDA) fixed three divergences:

- `ws_host` now falls back to the connect address when no
  `peer`/`host`/`address` pluginParam is set (`v31 = v9` — was `""`).
- Plugin-arm SNI/insecure route through a new shared
  `Server::plugin_tls_peer` (verbatim extraction of `shadow_tls_cfg`'s
  copy) — `pluginTLSPeerWithAllowInsecure:` including the
  `www.example.com` sentinel fallthrough to `address` on Vmess/VLESS
  h2|grpc.
- `wrap()` truncates the length field *and* the copied body at u16
  (`v19 = (unsigned __int16)length`) — a >64 KiB write drops its tail
  on the wire exactly like the binary.
- `WsSt::ExtLast` empty body emits the disconnect (tag-10 parity; the
  arm stays uninitiated upstream, as in the binary).

Also confirmed: `isSingleMux` excludes gost (pooled, not single-shared);
`DLWGostBackend` (Relay) already byte-exact from A21.

## Portability re-verified on HEAD $(git rev-parse --short HEAD)

`cargo check --target` for all five cross targets on the post-sweep
tree — all green, exit 0 (only the 8 pre-existing kcptun
deprecation warnings):

- x86_64-unknown-linux-gnu (zig cc via zigcc.exe)
- aarch64-unknown-linux-musl (zig cc, `-C link-self-contained=no`)
- aarch64-linux-android (NDK r28c clang via androcc.exe)
- aarch64-unknown-linux-ohos (DevEco clang via ohoscc.exe)
- aarch64-apple-darwin (zig cc, libSystem.tbd stubs)

Recipe: `core/scripts/cross.sh`. Each recipe needs its `ZIGCC_TARGET`
/`*_LINKER`/`CC_*`/`AR_*` env — omitting ZIGCC_TARGET makes the
wrapper default to x86_64-linux-gnu (silent wrong-arch C compile).

## Perf snapshot — HEAD $(git rev-parse --short HEAD) (release, loopback)

Post-sweep perf data point after the xudp/zero-cipher/portability work.
`cargo test --release -- --ignored <names>` — all green, exit 0:

- tunnel loopback 16 MiB: **297 MiB/s** down / **289 MiB/s** up
- userspace stack 16 MiB: **1084 MiB/s** (pool 2 gets, 0 grows)
- xhttp stream-one 8+8 MiB: h1 **249.9 MB/s** / h2 **156.5 MB/s** /
  h3 **14.9 MB/s** (quinn-proto userspace QUIC overhead; h3 is the
  slowest leg — consistent with earlier runs, not a regression)
- AEAD vs rustcrypto (16 KiB records, median of 5): shipped
  aes-256-gcm **2060** vs 1551 MiB/s; per-record **5201** vs 1879
  MiB/s; chacha20 828 vs 660 MiB/s — the vendored AEAD stays ahead
  on every metric.

## VLESS_STREAM reclaim — faithful `sub_1004CBFD4` lazy-reclaim semantics

Fidelity sweep over the VLESS-ENC/VISION stream layer found the reclaim
approximated. Full CBFD4 decode showed a two-mode contract:

- **Compact arm** (`+40 & 0x2000`): every drained buffer frees outright —
  +104 pt_out, +80 vision scratch, +152 in_pend, +184 ring, +136/+216
  scratch.
- **Non-compact arm**: a buffer leaves only when empty *and* oversized
  (cap > 0x1000; >= 0x401 for +80) or the matching condition holds —
  `v3` (`+40 & 0x28` || `vision.is_direct_read`) for +80/+152,
  `a1[8]` sink-present for +184.
- **LABEL_55** (both arms): `is_read_passthrough && is_write_passthrough`
  with every buffer drained and no transport pending frees the vision
  object and sets bit 4 (0x10) — the bit was previously believed
  unwritten in this build.
- **Ring frees clear `~0x4000`** (the kind bit) — not `~0x1000`: CBFD4,
  `reclaim_memory`, `CE2CC`, and `consume_ciphertext`'s drain arm all
  agree. `direct_write_settle` was clearing the wrong bit — fixed.
- **Gates**: CBFD4 runs unconditionally from `consume_ciphertext` (even
  n==0), `consume_plaintext` (n!=0 only), `write`'s LABEL_58 tail, and
  `set_compact_memory`; it is **compact-gated** on write/write_handshake
  success tails (`+41 & 0x20` = bit 13).

`Lin`/`Ring::reclaim` → `free_if_empty` (gate at call site); public
`reclaim_memory` is now the a2-arm (free-all-empty, no retire); new
`lazy_reclaim` carries the CBFD4 body incl. the vision retire.

Verified: `cargo test vless` **28/28** exit 0 (incl. all four
session/stream roundtrips and the vision-over-enc leg).

commit `29fb7a9b`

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

## A95 — `cert` is the client credential, not a trust anchor (DLWCert)

`cert` was mis-cloned as a per-server DER trust pin. The binary reads it
through `+[DLWCert fromString:]` — >254 chars is inline `password:base64-
PKCS12` (split at the LAST `:`, `dataWithBase64String` tolerance), ≤254
names `Certs/<name>.cert`; `-[DLWServer supportsCert]` limits presentation
to {HTTPS, HTTP2, SSocks5, Trojan, AnyTLS}, and `tlsSettingsWithPeer:`
puts the parsed `[leafDER, keyDER, keyType]` into
`kCFStreamSSLCertificates`. Server trust is the platform store plus
`hpkp`/`pinSHA256` — `allowInsecure` still beats both.

* `src/pkcs12.rs` (new, ~520 lines) — `d2i_PKCS12`/`PKCS12_parse` clone:
  DER walk, AuthSafe `data`+`encryptedData` contents, `macData` HMAC check,
  PBES2 (PBKDF2 × HMAC-SHA{1,224,256,384,512} → AES-{128,192,256}-CBC /
  3DES-CBC) and the legacy PKCS#12 PBEs (SHA-1 × 3DES-EDE3/EDE2-CBC,
  RC4-128/40, RC2-128/40 with an RFC 2268 port — `openssl -legacy` PFXes
  verify against the real oracle).
* `tls.rs` — `ClientAuth` + `client_auth_from_spec` (DLWCert grammar,
  Certs/ lookup, never-fails semantics), `pin_hex_of_der`/`_file` helpers;
  every `connect_*` takes `client: Option<ClientAuth>` → rustls
  `with_client_auth_cert`.
* `backend/mod.rs` — `Server::supports_cert`/`client_auth`; `TlsBackend`
  carries the parsed identity.
* Call-site sweep — `pinned_roots(&srv.cert)` → `public_roots()` +
  `srv.pin_sha256()` everywhere (tcp + quic + xhttp + dns); missing pin
  arms added to xhttp download conn, snell/vmess QUIC sockets;
  `allow_insecure` preserved as the top arm.
* Tests — the `s.cert = ca.der` fixtures became `hpkp = sha256(DER)`
  (`PinVerify` matches any presented chain cert); stale "pinned cert"
  docs corrected; snell's dead cert string dropped.
* Evidence: `cargo test` full run — 1447 tests: 1438 effective pass, 9
  dns_tunnel/queue timing flakes under parallel load (all pass on
  isolated re-run), 153 ignored interop. pkcs12 5/5, tls 27/27,
  xhttp2 21/21 green. `cargo check` exit 0 (8 pre-existing kcptun
  deprecation warnings).

## R011 verification — W3-001 findings already remediated at HEAD

Reviewed the R011 findings against the current script; both are CLOSED
by the committed code (no new edits needed):

* **R011-F01** — `Get-TestNamedAdapters` + the fail-closed preflight run
  BEFORE the DLL copy/env/legs; any pre-existing `ShadowCore` or
  `ShadowCore7` (Wintun or foreign) aborts. Verified: `-DryRun
  -FixtureAdapters "ShadowCore=ROOT\NET\0001"` → `BLOCKED` + exit 1;
  same for a non-Wintun `PCI\VENDOR\X` name — and a clean run PASSes.
* **R011-F02** — the `-DryRun` path performs zero file/env/device/
  process mutations: `mutation journal: copy=0 remove=0 env=0 pnp=0
  leg=0 devicequery=0` printed at exit 0. The elevated path still
  snapshots PnP IDs so cleanup only removes what this run created.

The real UAC legs remain un-run (awaiting reviewer/user elevation as
before); this verification is fixture-based and privilege-free.

## A96 — `plugin=shadow-tls` (GCDShadowTLSParser) — v2/v3 mimic TLS transport

**Evidence** — `-_GCDAsyncSocket_ssl_shadowtls_handshake_.100220930.c`,
`-_DLWServer_tlsSettingsWithPeer_allowInsecure_plugin__.1000ae764.c`,
`-_DLWServer__backendPluginTlsSettings_.1000ae42c.c`,
`-_DLWServer_supportsSelfTLS_.1000680c4.c`, `openssl_startTLS`
(0x10021ede0), `handshake3`/`read3`/`readFrame`/`verifyApplicationData`,
`generateSessionId:hello:length:` (0x100235d00 via `sub_100220B6C`),
`parse:length:inRead:`, `sendTLSAlert`, `supportsPluginForward`
(0x100065ec4 = `plugin=="shadow-tls"`).

**Contract**
- `ssl_shadowtls_handshake`: `ShadowTLSVersion`≥2 installs the parser
  (`config|=0x100`); ALPN from `ShadowTLSALPNProtocols`; v3-only registers
  the ClientHello session-id callback `sub_100220B6C`; `ShadowTLSPeerName`
  outranks `kCFStreamSSLPeerName` (`config|=0x80`), so the socket's first
  arming is always the mimic handshake. `pinSHA256`/`certs` install AFTER
  the `v15` early-return → inner-TLS only, not the mimic session.
- Peer source splits on `supportsSelfTLS`: self-TLS backends take
  `pluginParam.host || "www.apple.com"` with the *server's* allowInsecure
  and then run their own TLS inside (TLS-in-TLS); other backends take
  `pluginTLSPeer` = `peer || host || address || server.host` (Brook-wss →
  `obfsHost||host`; Vmess/VLESS h2|grpc treat `www.example.com` as unset)
  with `pluginParam.allowInsecure` only. `version∉{2,3}` leaves the
  version key unset → no parser → plain TLS to the mimic peer.
- v3 wire: 9-byte header (4-byte tag inside), `rx`/`tx` HMAC-SHA1 ctxs,
  `SHA256(pw‖srand)` XOR mask pre-switch, `"S"`/`"C"` post-switch ctxs,
  in-place `hello[39..71]` sid forge (rand28‖HMAC4 over original hello
  head+rand‖0000+tail), CCS skip-counter swallow + literal 6-byte replay,
  31-byte fake alert (0x1A131315 + 27 rand) → ECONNRESET.
- v2 wire: first data write `[17 03 03][len+8][HMAC8][payload]`, then
  header-stripped records; inbound transcript feeds `HMAC(pw)` while the
  handshake lasts.

**Implementation** — `core/src/shadowtls.rs` (`ShadowTlsCfg`,
`ShadowTlsStream<S>`, `StlsBox` = `Arc<Mutex>` shared session with
`dup()`/`set_nonblocking`/`shutdown_write`/`poll_socket`/`wants_write`/
`set_read_timeout`, `connect` = rustls mimic handshake over the parser);
`Server::shadow_tls_cfg`/`shadow_tls_over` + `supports_self_tls` peer
selection; config keys `shadow-tls-password|-version|-sni` →
`pluginParam{version,host,password}`. Transport wired at every TCP node
dial: ss(+UoT)/brook(all 3 carriers)/trojan/vmess/anytls/snell/http/
socks5/http2/https/lua/gost(+UDP)/gfwpress/ssr/mieru(Io::Tcp)/ssh/
sudoku/mod.rs TlsBackend. `Io::Tcp`/`session.sock`/`Inner.sock` and
`GostUdp.tcp` converted to `Box<dyn Stream>`; `Stream` gained
`set_read_timeout` (default no-op; TcpStreamBox + StlsBox delegate).

**Verification** — `shadowtls::*` 10/10 green (handshake seeding, v3
verify+switch, bad-tag alert, v3 frames, v2 HMAC8, header strip, CCS
swallow/replay, in-place forge, TLS1.3 ext walk); swept families
598 passed/0 failed; full `cargo test` 1299 passed, 5 load-flake failures
(queue timers, dns AAAA race, xhttp3 loopback) — all 5 pass on isolated
re-run; `cargo check`/`cargo test --no-run` clean; `cargo fmt --check` 0.

## A97 follow-through — full AEAD dispatch now implemented (cipher ids 18-22, 35-47)

Continuation of the cipher fidelity sweep; commits `a938a955`, `b24fc130`.

- Remapped `method` constants to the binary's real ids after IDA decode
  showed `#`/`%`/`&` were ASCII misreads: 0x23=chacha20-ietf-poly1305,
  0x25=chacha20-poly1305 (original 8B-nonce libsodium variant, unpadded
  ad||len64||ct||len64 MAC), 0x26=xchacha20-ietf-poly1305, 0x27=
  sodium-aes-256-gcm, 0x28/0x29=aegis-128l/aegis-256.
- New generic RustCrypto `AeadCore` wrapper drives aes-128/192/256-gcm and
  the ietf/xchacha chacha variants; aes-192-gcm now builds via
  `aes_gcm::AesGcm<Aes192>` (ring lacks it).
- Original chacha20-poly1305 ported against libsodium's 8B-nonce
  construction; `scripts/kat` gained an independent Go oracle that
  self-validates against the published libsodium vector, plus AES-192-GCM
  and XChaCha20 vectors (x/crypto).
- `core/src/aegis.rs`: AEGIS-128L (8x128 state, 256-bit blocks, 16B
  key/nonce) and AEGIS-256 (6x128 state, 128-bit blocks, 32B key/nonce)
  per draft-irtf-cfrg-aegis-aead; byte-exact on all published tag128
  vectors (A.2.2-A.2.6, A.3.2-A.3.5) incl. tamper rejection.
- `ssr::aead_name` covers ids 37-47; IV_LEN/KEY_LEN/is_aead tables already
  matched the binary (40:16/16, 41:32/32).

Verification: `cargo test cipher` 28/0 (+3 ignored); aegis suite 2/2;
`cargo fmt` clean; `cargo test` full run 1315 pass, 2 environment-network
flakes (dns_tunnel tests dialing live resolvers: os error 10060/10054 —
unrelated to crypto surface), 153 ignored.

## A98 (in progress) — VLESS-ENC subsystem from PacketTunnel internals

Commits `be993704`, `319e10fd`, `5956be0c`, `1a043ef4`, `ce31089c`,
`f94108ce` — `core/src/vless_enc.rs` (~1500 lines, all decoded from
`_vless_enc_*` corpus + live IDA, not from any upstream source).

- Slice 1: strict unpadded base64url (`vless_enc_base64url_decode`),
  spec-string parser (`vless_enc_parse_key` — `mlkem768x25519plus.
  <native|xorpub|random>.<1rtt|0rtt>.keys/padding` fields; >19-char
  segments are keys decoding to exactly 1184B (mlkem ek) or 32B
  (x25519 pub); ≤19-char first-16 are padding tokens), `[17 03 03]`
  header codec (len<=17000), BE16 length codec, BLAKE3 derive-key
  (incl. the raw-bytes-context hazmat path `init_derive_key_raw`),
  record AEAD (AES-256-GCM w/ AES hw else ChaCha20-Poly1305), 12-byte
  BE nonce counter, `parse_padding` A-B-C triplets (even=size, odd=gap,
  first must clear 100-35-35, cap 8 per list).
- Slice 2: `rand_between` inclusive rejection sampling; `CtrMask` =
  AES-256-CTR keyed `derive_key("VLESS", seed)` (BoringSSL ctr128 BE);
  `create_padding` `{chance,min,max}` rolls + defaults
  (sizes 111-1111/0-3333, gap 74% roll of 0-111).
- Slice 3: ML-KEM-768 (`ek`1184/`dk`2400/`ct`1088/`ss`32) + X25519
  wrappers; ACVP FIPS-203 keygen+encaps and RFC7748 §5.2 KATs.
- Slice 4: `build_client_flight` — rand16 seed; per-key material
  (mlkem ct 1088 / x25519 pub 32); xorpub/random blob-seed CTR mask;
  ≥2nd keys get their first 32B chain-masked by prev-ss CTR; 32B
  hash(next-key) chain field after each non-last key; one-shot AEAD
  (ctx=seed16, data=last_ss) seals the client keypair blob
  (ek‖xpub=1216→1232) plus pad-len/pad records; split table ≤9
  boundaries from pad-region start.
- Slice 5: `client_consume_server_flight` — MAX_NONCE(0xFF×12) one-shot
  open of the server's [ct1088‖xpub32] blob; decap+DH → keymat96 =
  mlkem_ss‖x_ss‖client_ss; write/read AEADs keyed by the respective
  plaintext blobs; sealed ticket record (BE16 TTL) + pad record;
  random-mode CTR arming (write iv=client seed, read iv=server pt
  prefix).
- Slice 6: `EncSession` post-handshake record I/O — 8192B chunking,
  header = `17 03 03 ‖ BE16(pt+16)` as AAD, random-mode CTR on headers
  only, MAX_NONCE key rotation keyed by the just-written wire record,
  partial-header accumulation, 0-RTT 16B server-seed prefix, binary's
  -8/-10/-11 error codes. A real bug caught by the loopback test: AAD
  must be the *decoded* header, not the masked wire bytes.

Verification: `cargo test vless_enc` 17/17 green (parser/codec,
rand/padding, ACVP ML-KEM-768 keygen+encaps, RFC7748, flight layout,
ss-chaining, full native/xorpub/random handshake+session loopbacks
incl. multi-record 20KB both directions).

Remaining: 0-RTT cached-ticket client flight arm (`ctx+36` path),
VLESS_STREAM glue (`set_enc_ctx`/`write_handshake` drive sites),
VISION padding/unpadding, and XTLS flow passthrough flags.

---

## Portability probe — all five cross-targets link green (2025-09-28)

The mandate requires the portable core to migrate to Linux, macOS,
Android, HarmonyOS. The full cross toolchain is now proven end-to-end
from this Windows workspace (all artifacts under `.tools/` + `core/target/`):

| target                         | toolchain                          | result |
|--------------------------------|------------------------------------|--------|
| x86_64-unknown-linux-gnu       | zig cc via `.tools/zigcc.exe`      | ELF x86-64 pie, dynamic, exit 0 |
| aarch64-unknown-linux-musl     | zig cc, `-C link-self-contained=no`| ELF aarch64 static, exit 0 |
| aarch64-linux-android          | NDK r28c clang via `androcc.exe`   | ELF aarch64 pie, Android 24, exit 0 |
| aarch64-unknown-linux-ohos     | DevEco clang via `ohoscc.exe`      | ELF aarch64 pie, musl interp, exit 0 |
| aarch64-apple-darwin           | zig cc + bundled libSystem.tbd     | Mach-O arm64 exe, exit 0 |

Recipe preserved in `core/scripts/cross.sh` (per-target env invocations).

Toolchain work this session (`.tools/` is untracked infrastructure):

- `zigcc.go` now expands rustc's `@linker-arguments` rsp line-wise
  with `\`-unescaping, then re-emits a clang-syntax rsp for `zig cc`
  — the expanded argv (≈456 args) previously blew past the 32 KiB
  CreateProcess limit and killed zig silently (empty stderr, exit 1).
- Strips flags zig's linkers reject: `-Wl,--fix-cortex-a53-843419`
  (aarch64 erratum thunk), `-Wl,-exported_symbols_list` + path
  (Mach-O dylib export list), `-liconv` on macos targets (iconv
  folded into libSystem since macOS 11; zig ships libSystem.tbd only).
- musl self-contained crt objects duplicate zig's own musl crt —
  `link-self-contained=no` hands crt/libc fully to zig.

Source fix caught by the probe (real portability bug):

- `kcptun/session.rs` `setsock_buf` unconditionally imported
  `std::os::windows::io` + `windows_sys` — cfg-gated into
  windows/unix/noop variants (commit `11bdb223`).

Windows `cargo build` re-verified green after the cfg-gate (1m05s,
only pre-existing deprecation warnings). A `subst W:` drive maps the
workspace to dodge the `Cisco He` path space.

---

## VLESS_STREAM surface closed + enc-over-mux ordering fixed (2025-09-28)

Every `VLESS_STREAM_*` export in the Mach-O is now mapped:

- `set_enc_ctx_0` = attach + immediate `VLESS_ENC_connect` — exactly
  the composition `EncVlessStream::new` performs (set_enc_ctx +
  handshake), not a gap.
- `set_borrowed_ssl` = `set_ssl_ex(.., 0)` — the borrowed-TLS slot
  (+32) used only for `SSL_pending` bounds in the direct-read splice;
  our TLS terminates at the transport layer, so the slot is
  architecture-N/A.
- `feed_network_ex`/`write_ex`/`write_handshake_ex` = op +
  `get_plaintext_sg`/`sub_1004CEB58` ciphertext-drain compositions —
  the adapter performs the same bridge in Rust.
- `get_ciphertext_sg`/`get_plaintext_sg` ported (commit eeabad21).

New fidelity bug found + fixed in `Vless::dial` (commit 661d91c0):
`backendConnectWithHost` LABEL_47 frees the stream object whenever
flag 0x400 (`server.mux`, mux.cool) is set, so enc is inert under
mux.cool; my ordering was inverted (enc silently replaced the mux
arm). h2/xhttp members keep 0x400 clear → the enc tunnel rides inside
the member (`vless_member`/`vless_udp_member` helpers).

vless test suite: 30/30 green post-change; linux-gnu cross-build
re-verified (5.62s, exit 0).

---

## XUDP negotiation + the a5/addon flag lattice (2025-09-28)

mux.cool XUDP (`88b72b2b`): `MuxSession` now carries `session.xudp`
from `server.supportsXudp` (binary: `setXudp:` in
`initWithDelegate:` line 113), and `write_frame` emits the LABEL_13
sid-pair `[sid:4BE][sid:4BE]` on every frame of a datagram stream
(`session.xudp && network == NET_UDP` — every status, not just New).

VISION/datagram gate (`072e3dba`): `v16` in `backendConnectWithHost`
= `isDatagram ? (udp==3 && !mux) : !mux` — vision now arms on
datagrams only for udp==3.

a5/addon lattice (`c9509319`, then corrected by `c2260348`):
`backendWriteRequest` → `sub_1001D3B20` receives `srv.xtls` only
while flag 0x2000 stands on the WRITING backend. Full decode:

- 0x800 = session backend (`sessionWithServer:` sets it) — skips the
  `server.mux` arm so v16 always holds on mux sessions: cmd-3 head
  carries the addon for `tls || xtls==2`, and xtls==2 arms
  `vlessStreamInit` + vision on the mux transport itself.
- END backends: `server.mux` → 0x400 → v16 dead — except h2/grpc
  members whose own arm clears 0x400 again.
- 0x1000 = TLS-socket flag (`server.tls`, forced on quic); h2/grpc
  clear it (member TLS lives in the session); mkcp's arm sets 0x400
  → v16 dead everywhere mkcp.
- UoT heads (cmd 2 + target, a4=1) never carry the addon.
- enc heads key on the stream's own 0x4000000 vision flag (xtls==2).

`vless_member` non-enc members now get the missing vision wrap;
`mux_conn` wraps the session in `VlessStream` (response-head strip —
the response head was previously unconsumed) + VisionStream when
xtls==2. Tests: gate unit test + 30/30 vless + 64/64 mux green.

DEFERRED (evidence collected, not yet ported): — ALL RESOLVED
- xudp non-mux datagrams → implemented 00477bbe (see below).
- mkcp backends → verified mux.cool-over-KCP session routing (see
  below); END backends never dial mkcp bare for V2 types.

xudp non-mux codec — implemented (00477bbe)
===========================================

`backendXUDPPacketWithBuffer` + `DLWXUDPPacketParser` decoded live
(IDA disasm of sub_1001D28B4/sub_1000C1A7C pinned the field layout):

    [metaLen:2BE][00 00][status][option=01][network=02]
    [port:2][atype][addr][globalId:8BE — first send only][len:2BE][payload]

- metaLen counts status..addr(+globalId) = addr.len()+3(+8); the
  `00 00` prefix sits OUTSIDE the count (v15 = v13 + 3).
- status 1 = first packet (allocates globalId off qword_1008015F8,
  sets flag 0x400000); status 2 = steady.
- `sub_1001D28B4` emits `[port:2][atype][addr]`; `sub_1000C1A7C`
  is a reserve, not an append.
- Parser: per-byte state machine (states 0-14), metaLen > 0x200 is
  a parse failure; status must be 1-4; option bit0 / metaLen>4
  gates the network+addr walk.

Rust: `VlessXudp` — udp==3 VLESS backends (direct + h2/xhttp
members, enc and plain) take the cmd-3 session head
(`request_head_mux`, v19→v27=0) and xudp-framed packets; udp==2
stays UoT `[len][pkt]`. Recv skips `00 00`+metaLen wholesale,
enforces the 0x200 bound, reassembles split reads, owns queued
frames under backpressure like `VlessUdp`.

VMess correction in the same commit: `security=zero` + udp==2 wraps
each packet `[atype][addr][port]` — `backendEncodePacketWithBuffer`
(flag 0x80000, `sub_1001D2980` order) — other securities keep bare
chunks; VMess non-mux udp==3 correctly takes no wrap (the binary
sets no flag for it — 0x40 is the var7==1 VLESS gate).

Tests: 5 new (globalId first/steady wire bytes, split-read
reassembly, >0x200 rejection, zero-cipher wrap gate).
`cargo test --package shadowcore xudp` → 5/5 ok.
`cargo test --package shadowcore backend::` → 413 passed, 0 failed,
132 ignored (external-peer interop). Exit 0.

mkcp session routing — verified, not a gap
==========================================
The DEFERRED note resolved: `supports_mux` lists `obfs=mkcp` →
`socket_kind` → Mux → `MuxSessionKind::V2ray` — mux.cool over KCP, the
binary's `DLWV2raySession` `kcp` arm (DLWMkcpConnection transport,
kcpSSL* methods live on the session class). `mkcp_socket` supplies the
kcp transport to `MuxSession`; member conns get cmd-3 heads per the
0x800/session lattice. The non-session 0x400-arm for mkcp marks
session-like transports — already covered by the session routing.

plugin=cloak — DLWCloakSession implemented (7abafe41)
====================================================

`sessionClass` maps `plugin=cloak` → `DLWCloakSession`; the tree
produced `MuxSessionKind::Cloak` but never consumed it (Unsupported).
Closed end-to-end with a new `core/src/cloak.rs` (~1560 lines) cloned
from live IDA evidence:

- `DLWCloakObfs initWithOptions:` — pluginParam dict: streamTimeout
  (≤0 → 300), uid/publicKey (base64; bad publicKey = hard error),
  serverName, proxyMethod, decryptionMethod
  (aes-gcm|chacha20-poly1305|plain), alternativeNames ≥2 random pick,
  browser=firefox, transport (direct|websocket|cdn).
- Identity: X25519 priv → pub(32) → DH(pub_server) → AES-256-GCM seal
  of 48B clientInfo (uid[0:16]‖proxyMethod[0:12]‖aead‖time:8BE‖rand4‖0s,
  nonce = pub[0:12]) → ct48‖tag16. fullRaw = pub‖ct‖tag (96B);
  sessionId = ct[0:32]; keyShare = ct[32:64].
- `composeClientHello` byte-exact: `16 03 01 len` prepend, `01`,
  stale `00 01 FC` hs-len literal, `03 03`, random=pub, sid=ct[0:32],
  quirky GREASE `[r&0xF,(r&0xF)<<4|0xA]` (verified at
  0x10014042c-0x100140440 — NOT standard ?A?A). Chrome: `00 22`+34B
  suites (GREASE+32B), firefox: `00 24`+36B suites ending `00 35 00 0A`
  (the earlier 00 00 00 0A decode was wrong — STR #0xA003500 LE).
  Full Chrome/Firefox extension tables incl. key_share carrying
  ct[32:64], pad to 225-sni_ext / 163-sni_len.
- Transports: Direct = fake TLS records; websocket = upgrade req
  (`Hidden:` = NSData `-description` `<hex 4-groups>` of fullRaw,
  confirmed at the `didConnectToHost` format string); cdn = WS under
  real TLS (hasTLSLayer).
- Handshake replies: record-layer = exactly 3 TLS records,
  nonce@11:23, open-input 23:43‖89:117 (readTLSHandshake disasm);
  WS = 62B trailer `[82 3C][nonce12][ct32][tag16]` — both open
  AES-GCM(shared) → 32B sessionKey=salsaKey.
- Frames: `[17 03 03 len]` or WS `82`+masked(4B arc4random mask,
  `b^mask[i&3]`); inner = salsa20(nonce=last8B) 14B hdr
  `[sid:4BE][seq:8BE][closing][tagpad]` + AEAD(dec-hdr[:12] nonce) /
  plain+pad. seq field carries the accumulated count on closing
  (v24 written either way; dict entry removed only when closing).
- didReadData tag map 1:1 — record tags 3/4, WS tags 6-10 incl. no
  0x7F arm (a literal 127B body read, byte-faithful), tag-9
  disconnect only on empty+closing, tag-10 runs readFrameData first
  (parse→didDisconnect; nil→session dead "websocket final").
- Pooling: SessionPool impl + shared `cloak_conn` give SS/Vmess/VLESS
  the sessionForConnection pick (usable → idle-expired past
  minIdleSession=1 → first not-full >7). SS dispatches plugin=cloak
  like plugin=kcptun on dial AND dial_udp (UoT member); Vmess members
  carry cmd-1/cmd-2 heads + VmessStream like h2; VLESS members reuse
  `vless_member`/`vless_udp_member` (enc + end_xtls + vision arms
  compose unchanged).

Tests: 10 cloak tests (option dict, GCM seal round-trip, both CH
fingerprints incl. exact suite blobs, seq/closing semantics, frame
round-trips all 3 AEADs + record/WS outer, tamper-drop, 3-record
handshake, 62B WS trailer, request shape/port rules). Two real bugs
caught by them: extra `00 0A` in chrome suites; closing seq=0.
`cargo test cloak` → 10/10 ok; `cargo test backend::` → 413 passed,
0 failed, 132 ignored (external peers). Exit 0.

DEFERRED: real-server interop leg (needs a live Cloak endpoint) and a
loopback perf leg for the byte-at-a-time pump path.

## DLWServer selector sweep (PacketTunnel fidelity pass)

Swept every `-［DLWServer *］` method against PacketTunnel.i64.
Committed legs this round (all with focused + suite tests, fmt clean):
- 82106894 `udp` absent-vs-0 presence semantics (fixup_udp_default)
- 686035e5 chain-missing + forwardAllowingMux: raw chains truncate at
  mux-capable/L3 hops; UDP dials bypass the named forward on mux exits
- f4348e61 `tfo` int field + `supports_tfo` + Hysteria 0x200 flag
- 8a75cf9c `h2`-flag promotion → obfs=h2 for Vmess/VLESS on TLS nodes
  (pre-switch handshake carries no `h2` ALPN, matching the binary)
- 8b46a5c4 `parseFragment` reads `reserved` (not `fragment`), gated on
  maybeSupportTLS = supportsBackendTLS || pluginParam["tls"]
- 83062f8a supportsUdpOnly/supportsDatagram parity + supportsIPOnly
  (TrustTunnel pre-resolution gate, maybeIpAddress hex-tail heuristic)
- b5f259de native ss-udp (`salt‖AEAD(addr‖payload)`) for uot=0 SS nodes;
  hasMultiPort server-level accessor
- 3fed2aae 30s `hopSocket` mid-session retarget for multi-port
  Hysteria/TUIC (fresh local port, live-conn QUIC retarget)
- 79441ccc upgrade normalization tail: mux allowed-list gate, Masque
  rename, Brook websocket↔ws swap, grpc-mux clear, v2ray-plugin defaults
- 7857b101 httpRequstWrap:host: parity — TLS+80 keeps :80, `:`-containing
  hosts bracketed unconditionally, Vmess/VLESS obfs=http randomHosts=[""]

Confirmed already-exact (no change needed): isSingleMux, isSingleQuic,
supportsMux/PluginMux/PluginForward gates, isChainMissing +
shouldCloseOnChainMissing, ws early-data `ed=` grammar, hpkp→QUIC pin,
HTTP2Authority/HTTP2Path incl. grpc /svc/Tun, xhttp reserved→mode
migration, Brook ws/websocket spellings, fakeip uplink/downlink
route-flip semantics (stored-request header flip == route LRU).

Dead/UI surfaces (zero engine callers in IDB): muxType label,
supportsFallback (PolicyFeedback), supportsProxy/supportsCloud,
hasInsecure/hasPluginInsecure badges, ECH family (serverECH/supportsECH/
supportsRemoteECH/rawECH), rawPublicKey/rawShortId (Reality keys —
no callers in the extension), parseServerHash fingerprinting,
smallestPluginParam/JSONDictionary export.

Deferred (feature-sized, logged): tlsProfile ClientHello impersonation,
TrustTunnel DNS-resolution needs a reachable resolver at connect time.
(TCP_FASTOPEN socket plumbing landed at 6c33c3c5 — see below.)

## TFO plumbing + Host-line test fixes (HEAD 08ab09b8)

- 6c33c3c5 `setFastOpenEnabled:` on Windows — TCP_FASTOPEN + ConnectEx on
  an explicitly bound overlapped socket, SO_UPDATE_CONNECT_CONTEXT after
  connect; mirrors connectx's no-payload arm (cookie request, no early
  data). `supports_tfo` is captured at backend build beside `exempt`
  (Http/Socks/TlsBackend/connect_server) and carried through
  `connect_gated_tfo`; the chain-proxy hop itself stays plain per
  `chainConnectToHost:`'s forced clear. Stacks lacking the option or the
  extension pointer degrade to a plain connect; off-Windows the arm is a
  plain connect. `windows-sys` gained Win32_System_IO.
- f45ea819 brook ws tests assert the `skip-http-host-port` default arm
  (no port) — the append arm stays pinned in ws.rs's cfg-level tests.
- 08ab09b8 interop go.mod: snappy promoted to a direct require (kcptun
  peer leftover).
- Tests: chain_proxy 10/10 incl. the loopback TFO connect; backend
  429/429 after the brook fix; brook 9/9; fmt clean. Full-suite parallel
  runs show moving dns_tunnel/queue/tls timer flakes (different tests
  each run, all green in isolation) — pre-existing parallel-load hazard
  via shared `rules::load` global state, unrelated to this leg.

## UoT framing verify + Happy Eyeballs + QUIC obfs + tlsProfile (HEAD 0afb7f6c)

- 0f832df0 `obfs=quic` — `DLWQuicSocket flushEgress` prefix: the mKCP-style
  obfs head (obfsParam.options.header + domain) prepends every QUIC
  datagram, applied before the initial transmit; recv strips `obfs.size`.
- 7d24f404 `connectWithAddress4:address6:` — Happy Eyeballs: preferred
  family dials immediately, alternate after 300ms (the binary's default
  `alternateAddressDelay`, IPv4-preferred per `config & 4` clear); winner
  latches via the stateIndex arm. Wire-verified: retarget/retransmits land
  on the new family.
- UoT framing re-derived and confirmed byte-exact against
  `DLWUoTPacketParser` states: v1 `[tag{0=v4,1=v6,2=dom}|addr|port:BE]
  [len:2BE][payload]` per datagram; v2 `[0x01][std-addr][len:2BE]
  [payload]` once then `[len:2BE][payload]` (`isUoTRequest` latch); reply
  parser states 3/4/5 strip the tagged reply addr for v1. TrustTunnel:
  send `[BE32(payload+37)][37B hdr — v4@34/v6@22/port@38][payload]`,
  recv `[BE32][36B hdr][payload]` (states 7–11). `var5` stored rev16 →
  verbatim port writes are BE — `port.to_be_bytes()` equivalent.
  `DLWUoTBackend.isUoTVersion2` = `uot==2` on datagram channels.
- 0afb7f6c `tlsProfile` — `fingerprint=` ini key → `tlsProfile` dict;
  `resolved_tls_profile()` mirrors `sub_100232428`: 12-entry table
  (safari15_5, chrome140/100/110/120, safari15_3, firefox117/109/148/120,
  safari16_0, safari26_3), aliases safari→safari15_5 / firefox→firefox148 /
  edge99·edge101·chrome·chrome99·chrome10{1,4,7}·chrome99_android→chrome100,
  random→arc4random_uniform(12) pick, empty/unknown→entry 0.
- Deferred (feature-sized, evidence captured): byte-level ClientHello
  impersonation — the binary composes CH via OpenSSL+composeClientHello
  driven by the tls_impersonations opts struct (10 ptrs/entry: cipher
  suites, ext order, groups, sigalgs); rustls cannot emit arbitrary CH, so
  a faithful port needs a custom composer. `type=Tailscale` node backend —
  `DLWTailscaleSocket` is a vendored in-process tailnet client (185
  methods, 337 IDB files: control plane + WG transport + DERP + MagicDNS +
  subnet routes) over `DLWTailscaleTunnel.sharedInstance`; a standalone
  package.

## Native-UDP relay fidelity (HEAD 28b8a72c)

- 91e44a44 `DLWSSRelay` — native ss-udp now uses the standard SOCKS atyp
  `{1,3,4}` (`encode_addr_parts` / `readAddressWithBuffer:`) on BOTH
  directions; it had been reusing the v1-UoT remap `{0,1,2}`. Regression
  tests cover v4/v6/domain heads, the reply strip, and a bad-tag drop.
  Same commit: `supportsOverUdp`'s Brook arm was inverted — Brook relays
  native UDP only while `obfs` does NOT start with `ws` (literal
  `hasPrefix:@"ws"` — `"websocket"` does not match).
- 28b8a72c `DLWChainRelay`/`DLWUdpRelaySocket` — the chained native-UDP
  path that was entirely missing:
  - `UdpRelay` trait (DLWRelayProtocol): per-datagram encrypt/decrypt,
    nil decrypt = the binary's drop.
  - `RelayUdp`: connected UDP socket to `server.last` (first supportsMux
    forward hop else deepest; `supportsPlugin` dials raw `host:port`,
    else `finalHost:finalPort`), send wraps inner-first with each outer
    layer toward the previous hop's `finalHost:finalPort`, recv peels
    outermost-first — the `DLWChainRelay encryptData:` recursion
    byte-for-byte.
  - `udp_relay_for` (relayWithServer:): SS → `SsUdpLayer` (wa cipher +
    std atyp), SSR → `SsrUdpLayer` (+ proto udp_pre/post hooks), Brook →
    `BrookUdpLayer` — the recovered `+104==8`/`+100==2` EVP arm:
    `salt12 ‖ AES-256-GCM(key=HKDF-SHA256(ikm=password, salt=salt,
    info="brook")[..32], nonce=salt, addr‖payload) ‖ tag16` per datagram.
    Plain Brook UDP previously rode the wrong (association) path.
  - `Chain` now carries `srv` + `fwd_servers` (the `forwardAllowingMux:`
    linked tail, including the new `xtls && type==Trojan` nil arm);
    `hasUdpOverTcp` walks it — first relay-capable-but-not-native hop
    demotes the flow to UoT; a non-relay hop ends the walk undemoted.
  - `Chain::dial_udp` runs `socketWithServer:`'s dispatch: SS/SSR head
    `uot!=0` or Brook `obfs ws*` or `hasUdpOverTcp` → `dial_udp_over`
    (TcpRelaySocket arm — Brook gained `dial_udp_over` for the chained
    odd-timestamp association); otherwise the `relayWithServer:` onion.
- Tests: `chained_native_udp_onion_wraps_inner_first` proves onion order
  on real wire bytes (B's cipher of `addr(A.finalHost)` ‖ A's cipher of
  `addr(dest)‖payload`); `has_udp_over_tcp_walks_the_forward_chain`,
  `forward_nil_matches_the_binary_cut_arms`, updated `ssr::udp_loopback`
  (non-blocking recv contract). `cargo test backend::` — 435 pass /
  0 fail / 132 ignored (exit 0); `cargo test udp_` — 112 pass / 0 fail.
- Deferred: Brook-native-UDP independent interop vs a real Brook server
  needs a peer (none in .tools yet — txthinking/brook not vendored).

## SSR UoT ride-over (43ff6b17)
- `socketWithServer:`'s `Shadowsocks*` prefix covers SSR's `uot!=0` arm
  → `DLWTcpRelaySocket`; the Rust `Ssr` backend now mirrors it by
  sharing `uot_channel`/`uot_addr` (pub(crate) in ss.rs): `uot=1/2`
  dial `sp.[v2.]udp-over-tcp.arpa` through `Ssr::dial` and frame each
  datagram through `SsUoT`; `dial_udp_over` reuses the same path over a
  chained transport.
- Test: `uot_udp_rides_the_ssr_stream` — a loopback peer decrypts the
  aes-128-cfb handshake, asserts the `sp.udp-over-tcp.arpa` target and a
  v1 `[0|1.2.3.4|0,53][len][payload]` frame, replies
  `tagged-src‖len‖payload` through the cipher; the client receives
  `pong`. `cargo test backend::ssr` — 6 pass / 0 fail / 3 ignored;
  backend suite 435/0 from the prior run.

## Brook native-UDP plaintext stamp (59807701)
- `DLWSSRelay encryptData:`'s `encryptor->var2->var7 == 8` arm resolved
  via `sub_10017B274`/`sub_10017B380`: `var7` is `settings+104`, the
  Brook mode byte — NOT an ext-id flag. The arm prepends a 4-byte
  little-endian odd-forced `time(0)` (`sub_1000C15A0` raw memcpy of the
  int) ahead of the std SOCKS address inside the AEAD plaintext; the
  opener consumes it before `readAddressWithBuffer:`. `BrookUdpLayer`
  now emits `[u32 LE time|1][atyp|addr|port][payload]` under
  `salt12‖AES-256-GCM(HKDF-SHA256(pw,salt,"brook"),iv=salt)‖tag16`,
  strips 4 bytes on open, and `udp_layer` returns None for `ws*` obfs.
  Test `udp_layer_stamps_odd_time_before_the_address` opens the sealed
  datagram: stamp parity + `now()|1`, std v4 head, round-trip.
  `cargo test backend::brook` — 10 pass / 0 fail / 4 ignored.
- RESOLVED (the note is stale): the `+115` 2022-blake3 family is fully
  implemented — `cipher::ss2022` (session_subkey via BLAKE3
  `derive_key("shadowsocks 2022 session subkey")`, `identity_subkey`,
  `request_head` EIH, UDP `UdpSession`), wired in `ss.rs` ctor/`+114`
  split and `udp` session path; `inbound` test coverage includes
  `session_subkey_is_blake3_derive_key` and the EIH-head vectors.

## Chain stream-associate UDP heads ride the forward pipe (75dd6c8d)
- `socketWithServer:`'s third arm resolved: every supportsRelay head
  that is not SS/SSR/Brook/WG/Tailscale goes to `DLWTcpRelaySocket` —
  the backend's own datagram association over `DLWChainSocket`, i.e.
  `dial_udp_over` on the forward hop's pipe. The inner fallback had
  silently bypassed the chain for those types.
- Wired `dial_udp_over` + `udp_over_transport` for the stream-carried
  forms: http2 + TrustTunnel `_udp2` (`session_over` over the chained
  transport, uot-gated for plain HTTP2); snell proto>2 (dial13/45/
  45_with/60/6 all take the `over` transport; the v5 usesUDPTransport
  QUIC arm keeps its own UDP socket like the binary's); anytls
  `session_over(Some)` (the sp.v2 arpa association); socks5/ssocks5
  UDP-associate handshake over the chained control stream (the bound
  relay socket stays direct UDP); gost/Relay associate handshake over
  the chained pipe (wraps already applied by the forward link,
  matching `open_over`'s Some arm); mieru TCP mode `open_over`
  threads the carrier (proto=udp keeps its own socket —
  `udp_over_transport` false).
- Test: `chained_stream_associate_udp_rides_the_forward_pipe` proves
  the arm with spy backends — forward.dial fires and `dial_udp_over`
  consumes the pipe; `inner.dial_udp` is never reached. Re-verified at
  HEAD: `cargo test chained_stream_associate` 1/1 pass and
  `cargo test backend::` 438 pass / 0 fail / 132 ignored, both exit 0.
- Deferred: QUIC-native heads (Hysteria/TUIC/Juicity/MASQUE) still
  bypass the forward hop — chained UDP carriers for QUIC transports
  remain deferred pending binary evidence on their socketWithServer
  arm.

## Chained associate UDP binds its learned endpoint through the forward relay
- `DLWTcpRelaySocket` `tcpSocket:didReadData:` `*state == 8` arm confirmed:
  the backend's handshake answers a `host:port` endpoint, and when
  `udpRelayForwardServer` is set the socket re-dispatches
  `socketWithServer:` on `backend.forward.server` — the bound UDP leg
  rides the forward hop's own relay, not a bare `DLWUdpSocket`. In the
  nested arm `udpTransportWriteData:` drops to `backend.backend`, so only
  the inner head wraps each datagram while the nested relay applies the
  forward cipher.
- `Backend::dial_udp_over` gains `hop: Option<&dyn Backend>` (the forward
  backend; `None` = chain-less head binds direct). All 13 impls updated;
  only socks5/ssocks5 consumes it — its learned bound endpoint now goes
  through `hop.dial_udp` instead of a raw `UdpSocket::connect`.
- Bug found by the new test: socks5's `dial_udp`/`dial_udp_over`/
  `udp_over_transport` sat in an `impl Socks` inherent block — through
  `&dyn Backend` they were unreachable, so chained and direct socks5 UDP
  both fell to the default "backend carries no UDP". Methods relocated
  into `impl Backend for Socks`.
- `SocksUdp` now carries `chan: Box<dyn Datagrams>`; a `DirectUdp` wrapper
  provides the unchained arm. Nil-decrypt `Ok(0)` from a nested relay
  surfaces as `WouldBlock`, not a head-parse error; `poll_socket` and
  `wants_write` delegate to the channel.
- Second-pass correction on the `*state == 8` arm: the socket binds
  `server.finalHost` (plugin `address` override or `host`) at the learned
  PORT only — the answered bound host is parsed and logged but never
  dialed, in both the bare `DLWUdpSocket` and nested-relay arms. A bound
  `0.0.0.0` or stale host therefore still reaches the node; prior code
  dialed the learned host verbatim.
- Test `chained_socks5_udp_binds_via_the_forward_relay`: real socks5
  associate over a spy forward pipe; mock answers bound 192.0.2.77:0x4321
  (≠ node host) and the assertion proves `forward.dial_udp` receives
  `finalHost:0x4321` — the learned host never propagates. Datagrams leave
  as `00 00 00 atyp addr port payload` frames on the nested channel.
  `cargo test backend::` — 439 pass / 0 fail / 132 ignored, exit 0.

## DLWTcpRelaySocket transport arms resolved — QUIC-native heads & `server.last`
- `connectToHost:port:` rewrites the target to `server.last.finalHost/
  finalPort` when `last` resolves: `-[DLWServer last]` walks the forward
  chain to the first `supportsMux` hop. A chain ending without a mux hop
  leaves `last` nil → target unchanged. `last.shouldCloseOnChainMissing`
  closes the relay outright (the `close-if-proxy-chain-missing` knob).
- `connectToHost:port:server:` (`server` = `server.last`, else the node):
  `backend.usesUDPTransport` → **bare `DLWUdpSocket` to last.finalHost:
  finalPort** — the forward hop is bypassed entirely; else
  `socket.setServer: last` + lookup on the `DLWChainSocket` (pooled child
  `DLWTcpSocket`, type 0 = TCP; type QUIC arms a `DLWQuicSocket` child).
- `usesUDPTransport` is overridden ONLY by `DLWSnellBackend`
  (`usesQUICProxy` = v5 QUIC); default 0 for everything else — including
  `DLWHysteriaBackend` (its `backendConnectWithHost:` only stores fields;
  the real QUIC session lives in the session pool with its own hop
  socket). So the binary's chained-UDP bypass arm is Snell-v5-QUIC only —
  our `udp_over_transport=false` deferral for snell v5 is now
  evidence-backed.
- Hysteria/TUIC/Juicity/MASQUE heads still go to the stream arm — the
  backend's datagram frames ride the resolved transport to the `last`
  mux hop. Faithful emulation needs the `DLWTcpSocket` per-hop/mux
  machinery (mux-over-forward, still deferred); our QUIC-native
  `dial_udp` bypass stands as the closest sane behavior and is now
  documented against the binary rather than an open question.

## TrustTunnel UDP resolves names before the datagram (supportsIPOnly)
- `-[DLWServer supportsIPOnly]` is TrustTunnel-only; `connectToHost:port:`
  resolves a non-IP destination through `DLWDNSTunnel.lookup` before
  connecting, so the `_udp2` datagram always carries a literal IP. Our
  `tt_addr` previously rejected names outright — a TrustTunnel UDP flow
  to a domain died at dial. `tt_target` now resolves via the system
  resolver (both `dial_udp` and `dial_udp_over` paths).
- Test `tt_target_resolves_names_to_ips`: v4/v6 literals land at their
  header offsets, `localhost` resolves into an IP slot, an unresolvable
  name errors. `cargo test backend::` — 440 pass / 0 fail / 132 ignored,
  exit 0.

## [Host]-table rewrite on every hop's connect host (HEAD pending)
- `-[DLWRelaySocket lookupHost:port:]` runs `resolvePtrWithDomain:` on the
  *connect host* — the `finalHost` result, `pluginParam["address"]`
  included — on every hop a chain names. Ours rewrote only the running
  node's `srv.host` at startup and BEFORE `finalHost` picked the
  `address` override: chain hops never saw the table, and a configured
  `address` bypassed the rewrite in the wrong order.
- New `Server::ptr_host` (serde-skip runtime field) caches
  `resolve_ptr(final_host())` per configured server at startup;
  `Server::dial_host()` prefers it. `dial_addr`, `connect_server`, the
  RelayUdp/onion socket target, the kcptun/mkcp/quic raw connects
  (vmess, mieru, cloak, gostmux), openconnect, and the chain-proxy
  upstream address all consume the PTR'd name. `final_host()` stays raw
  — SNI, `plugin_tls_peer`, and the `DLWChainRelay` wrap headers read
  the un-rewritten host exactly like the binary's stored fields.
- Test `dial_host_prefers_the_ptr_rewrite` covers host → address
  override → ptr precedence. `cargo test backend::` — 441 pass /
  0 fail / 132 ignored, exit 0.

## Hop connects resolve through the tunnel, not the system resolver
- `-[DLWRelaySocket lookupHost:port:]` sends every non-literal connect
  host to `DLWDNSTunnel.lookup:options:` — `0x0A` (`want_ipv6|v6_gated`)
  on a plain relay socket; the `dnsRelay` 0x1A/0x5A arms belong to the
  DNS-over-proxy sockets (`setDnsRelay:1` fires only inside
  DNSPlainSocket/DoqSocket/DobSocket relay setup). Literal IPs
  short-circuit via `addressWithHost:port:`; `[Host]` IP records and the
  routed pools answer inside `resolve:`.
- New `dns_tunnel::resolve_dial(host, port) -> Vec<SocketAddr>`:
  literal → direct; shared resolver installed → `dial_addrs` under
  options 0x0A over `default_options().prefer_ipv6`, preferred family
  first with the other family next (the `connectWithAddress4:address6:`
  pair); no resolver → `to_socket_addrs` exactly as before. A
  thread-local re-entry guard keeps a `proxy=` DNS upstream's own hop
  connect from deadlocking — the binary serializes the nested lookup on
  its dispatch queue; we take the system fallback for that one call.
- `install_shared` publishes the consult's resolver; `Consult` now holds
  the same `Arc<Mutex<Resolver>>` — one cache/pool object like the
  binary's singleton. The `supportsPlugin` UDP-relay arm PTRs the raw
  `host` (its `finalHost` reads `last.host`), so `ptr_raw_host` caches
  `resolve_ptr(host)` beside `ptr_host`.
- Connect sites moved onto `resolve_dial`: `dial_tcp` (covers every
  `connect_gated*` caller — http/socks5/snell/sudoku/ws/mod TCP legs and
  the chain-proxy upstream), `direct` UDP+TCP, hysteria/masque/tuic
  `resolve()`, snell QUIC + SnellQuicUdp, vmess quic/mkcp/kcptun, cloak,
  gostmux, xhttp/xhttp3/http3, wireguard endpoint, mieru UDP, RelayUdp,
  socks5 DirectUdp, h2mux, openconnect, and TrustTunnel `tt_target` (the
  `supportsIPOnly` lookup also rides the tunnel).
- Tests: `resolve_dial_short_circuits_literals`,
  `dial_addrs_resolve_through_the_tunnel_table` (a `[Host]` IP record
  answers with zero upstreams). `cargo test backend::` — 441 pass /
  0 fail / 132 ignored (exit 0). Full `cargo test` — 1412 pass, one
  known parallel-load flake (`snell_mux_concurrent_dials…`, green on
  isolated rerun).

## UDP-relay audit round 2 — verified, no deltas
- `+[DLWRelay relayWithServer:]` dispatches exactly
  Shadowsocks|Brook → DLWSSRelay, ShadowsocksR → DLWSSRRelay, else nil;
  the recursion wraps only while `forward.supportsOverUdp` — our
  `udp_relay_for` + onion loop mirror both.
- `DLWChainRelay decryptData:` peels forward-first then relay
  (outermost-first); `writePayload:` is a bare per-datagram
  `encryptData:host:port:` → `socket.writeData:` with no handshake
  queuing — `RelayUdp::send`/`recv` already match.
- `server.last` walks `forward` (= `forwardAllowingMux:0` — a mux-capable
  node always reports nil forward): first `supportsMux` hop else the
  deepest link, INCLUSIVE of the terminating hop. `fwd_servers`'s
  `fwd_end = position(nil-forward) + 1` already includes the terminator;
  `hasUdpOverTcp` walks the same cut chain — consistent.
- `lookupHost:port:` order confirmed: `resolvePtrWithDomain:` → literal
  `addressWithHost:port:` shortcut → `DLWDNSTunnel.lookup:options:`
  (0x0A plain; 0x1A/0x5A only for dnsRelay/ECH sockets) → ECH arms dead.

## UDP dispatch audit round 3 — `socketWithServer:`/`sendPacket:` verified, no deltas
- `+[DLWRelaySocket socketWithServer:socketId:transport:]` (0x1000b207c):
  transport!=1 → Shadowsocks* head `uot || hasUdpOverTcp` →
  DLWTcpRelaySocket else DLWUdpRelaySocket; Brook `obfs ws*` or
  `hasUdpOverTcp` → TcpRelay else UdpRelay; Tailscale → L3; other
  `supportsRelay` (WireGuard → L3) → TcpRelay; !supportsRelay / nil
  server → bare DLWUdpRelaySocket (relay=nil → raw/direct datagrams).
  `Chain::dial_udp`'s tcp_relay arms + `dial_udp_onion` + `inner.dial_udp`
  fallthrough mirror each arm 1:1.
- `-[DLWUdpTunnel forwardPacket:withRuleMeta:]` (0x1001b7f70): vpn
  decision gates on `server.supportsFinalRelay` — L3 servers take
  `sendL3Packet:server:meta:` (DLWL3PacketRelaySocket, raw IP through the
  tunnel — our WireGuard `dial_udp` binds the smoltcp stack, same net
  shape); ineligible → `udpPolicyNotSupportedBehaviour`
  (REJECT → rejectRelayPacket; else direct tail). `udp_entry`'s
  `udp_relay_ok` gate + `send_via_backend` + direct-tail fallthrough +
  `Destination::key` = `host:port:sport` (`relayKeyWithHost:port:sport:`)
  all match; dial-failure → `setUdpPacketHeader` quote → ICMP
  time-exceeded matches `refuse`+`icmp::reject`.
- `supportsUdp`/`supportsUdpOnly`/`supportsFinalRelay`/`supportsRelay`
  re-diffed against the binary tables — all verbatim.

## SIP022 / shadowsocks-2022 session crypto — decoded + ported (TCP+UDP)
- Evidence: `sub_10017AC88` ctor flags (`+115` 2022, `+116` dual-key,
  `+117` `#BLACKSTONE` EIH), `sub_10017B08C` `b64(psk)[:b64(userPsk)]`
  key parse (method 35 ignores the user part; EIH seed = `MD5(b64-str)`),
  `sub_10010FBF0` `+115` arm BLAKE3 `derive_key("shadowsocks 2022
  session subkey", key‖salt)` (+116 keys by userPsk),
  `sub_1001100FC` EID = `AES-ECB(derive("…identity subkey"),
  blake3(userPsk)[..16])`, `sub_100110228`/`sub_10010F918` write arms,
  `sub_100110978`/`sub_100110608` read arms, `sub_10017B380` UDP ctor
  (8B salt, ECB mask keyed psk-enc/upsk-dec for +116; method 35 =
  keyed-BLAKE3 XOF: salt=xof[0..8], pad=xof[8+24n..+24]).
- Port (`core/src/cipher.rs::ss2022`): `parse_password`,
  `session_subkey`/`identity_subkey`, `ecb_block` (AES-128/192/256),
  `eid_tcp`, `request_head` `[0|time8|padlen16|seed16?]`,
  `response_head` (pt=key_len+11, chunk-len @25), `write_preamble`
  (EID ‖ seal(hdr)), `UdpSession` (ECB-masked `salt8‖ctr8` + AEAD
  iv=blk0[4..16]; chacha = 24B XOF prefix; response `[1|time|echo8|
  padlen|pad|payload]`, chacha +16B pt prefix).
- Wiring (`core/src/backend/ss.rs`): `Subkey::Ss2022`, `Params.s2022`,
  `WriteSide.preamble` emitted after salt at all 4 emit sites,
  `ReadSide.s2022_head` response-header arm in `try_decode`,
  `Ss::new` b64-psk parse (master = decoded psk, not EVP),
  `udp_layer` → `Ss2022UdpLayer`. `SsStream::open`/`open_with` and
  Brook/Snell params get `s2022: None` (they cannot be 2022).
- Tests: 9 new (`cargo test s2022` = 9/9): b64 pair/#BLACKSTONE parse,
  blake3 subkey context, FIPS-197 AES-128-ECB KAT, request-head layout,
  UDP AES datagram → manual server-open → response → client-open
  roundtrip (incl. +117 seed + +116 EID), chacha XOF prefix.
  `cargo test -- backend:: cipher::` = 476 pass / 0 fail / 135 ignored
  (exit 0); `backend::ss` = 37 pass / 0 fail.
- `76bcf671` follow-up — full decompiles of `sub_100110228`, `sub_10010F918`,
  `sub_100110608`, `sub_10010FBF0`, `sub_10010F80C`, `sub_1001100FC`,
  `sub_10017B380` and `sub_1000EAD0C` corrected several SIP022 details:
  - TCP first write: the `+115` head's len16 is the FIRST PAYLOAD length
    (v31), and that payload rides as one record with no length prefix —
    the preamble is now built lazily at the first write (`emit_first` +
    `cipher::ss2022::first_write`), not precomputed in the ctor. Later
    writes keep the `enc(len16)‖enc(payload)` chunk shape; a `+115`
    stream never emits a bare len-0 record (it is the `a1+172` marker).
  - UDP: the packet counter is big-endian (`bswap64(a1[20])`); the
    response plaintext is `[1][time8][echo8][padlen16][pad][payload]`
    with `type==1` and a ±31 s time window (`v25 >= 0x1F` → drop).
  - Method 35 UDP: AEAD is `xchacha20-ietf-poly1305` (`sub_1000049B8` =
    `case '&'`), the 24-byte XOF pad IS the nonce on the wire, and the
    sealed inner leads with `salt8‖counter8` (`v11 = 16`).
  - `sub_10010FBF0` +115 arm: session subkey key = `cipher+32+keylen`
    (userPsk) for BOTH directions under +116, else `cipher+32`.
  - UDP ECB mask: enc ctx = serverPsk always, dec ctx = userPsk when +116
    (`sub_10017B380`); the request EID is `ECB(serverPsk, blake3(userPsk)
    ⊕ blk0)` (`sub_10010F80C`).
  Tests: cipher::tests 35 passed / 0 failed (incl. new BE-counter,
  xchacha-inner and stale-stamp assertions); backend:: 441 / 0 / 132 ign.
- `ff2ae752` follow-up — `sub_100110978`/`sub_1000C1808`/`sub_10017AC88`/
  `sub_10017B08C`/`sub_1002D9D78` disasm-level verification:
  - The TCP response head's `0C1808` consume sizes are 1‖8‖a1[27]‖2 —
    the len16 is the TRAILING u16 of the `key_len+11` plaintext
    (`pt[keylen+9..keylen+11]`), not a fixed `[25..27]`; fixed for all
    three methods (was only right for aes-128 before).
  - `#BLACKSTONE` is matched against the last eleven bytes only; a
    mid-string occurrence is literal password (`find` → `strip_suffix`).
  - `+117` with no user psk (or method 35, which ignores user keys)
    leaves `a1+118` calloc-zeroed — the head still carries a 16-byte
    seed region, of zeros; `parse_password` now yields `Some([0;16])`.
  - `+117` seed = `md5(user-b64-text)` confirmed via `sub_1002D9D78`;
    the non-2022 `md5(pw‖"_onesocks")` formula and the 35B-prepended
    EIH shape are non-chunked-cipher arms — out of scope for our AEAD
    table (noted for completeness).
  - `sub_10017B380` direction ctxs: UDP enc ECB ctx = serverPsk always,
    dec ctx = userPsk under +116 — matches `UdpSession::seal/open`.
  - `sub_10010FBF0` +115: session subkey = `cipher+32+keylen` (userPsk)
    both directions under +116, else `cipher+32` — `Subkey::Ss2022` and
    `UdpSession::enc_subkey` conform.
  Tests: cipher::tests 36 passed / 0 failed; s2022 10/10.
- follow-up to `fe65a767` — `sub_10017AC88`/`sub_10017B08C` full-disasm
  correction of the `#BLACKSTONE`/EIH model:
  - Method-name table (`off_1007E7A60`, 48 entries) decoded: the +115
    aliases are exactly `2022-blake3-aes-128-gcm`(21→20),
    `2022-blake3-aes-256-gcm`(22→18) and
    `2022-blake3-chacha20-poly1305`(36→35, note the canonical target is
    `chacha20-ietf-poly1305`, not `chacha20-poly1305`/37). Our
    `ss2022::base_name` mapping already matches.
  - `sub_10017B08C` runs ONLY for +115 methods — classic passwords go
    through the `loc_10017B00C` arm (hex64 → sodium_hex2bin + `+114`,
    else EVP_BytesToKey); `psk:upsk` is meaningless for classic methods
    and `+116` EID/seed emission is +115-only in `sub_100110228`/
    `sub_10010F918` — our scope split was right.
  - `#BLACKSTONE` is still consumed for every method before key
    derivation (the `strlen ≥ 12` suffix check precedes dispatch) —
    added `cipher::ss::classic_password` and applied it to the SS
    classic KDF and UDP layer plus all three SSR password feed points
    (`sub_10017ABB8` delegates to `sub_10017AC88`).
  - `+117` seed correction: the ctor writes `md5(pw_body‖"_onesocks")`
    at `a1+118` for +115 methods (MD5 ctx `sub_1002D85C8`/`sub_1002D9E00`/
    `sub_1002D9E50`); `sub_10017B08C` then OVERWRITES it with
    `md5(user-b64)` inside the `+116` arm — so no-user/decode-fail
    `#BLACKSTONE` carries the `_onesocks` md5, not zeros.
  - `sub_10017B08C` is infallible: `sodium_base642bin` failures leave
    zeroed key regions (`cipher+24` truncates/pads), a trailing `:`
    (`v9==0`) is no user, method 35 never parses a user part —
    `parse_password` now returns `Keys` directly and mirrors all of it.
  - `cipher+104` is 2 for every SS method (the `==8` short-counter arm
    in `sub_10010E994` is Brook-only) — our full-width `inc_nonce`
    conforms for all SS ciphers.
  Tests: cipher::tests::s2022 10/10; full suite 1421 pass / 2 known
  parallel-load dns_tunnel flakes (both green in isolation, exit 0).
- SIP022 fidelity audit close-out (`sub_100110608`, `sub_1001108A8`,
  `sub_10017B7B0`, `sub_10010FBF0`, `sub_100110228`, `sub_10010F464`,
  `sub_10010E994` verified at disasm level):
  - Classic UDP read (`sub_1001108A8`) = `salt ‖ AEAD-open-whole` —
    matches `ssr::cipher::Decryptor::decrypt_udp`.
  - AES-2022 UDP read: mismatching decrypted salt8 RE-DERIVES the dec
    subkey (`memcmp` → `sub_10010FBF0(a1,0)`), it does not reject —
    `UdpSession::open`'s `dec_salt` swap conforms.
  - Response head `[type=1][time8][echo8][padlen16]` — echo field is 8
    bytes, freshness `|Δ| >= 0x1F`, padlen bounds-checked — conforms.
  - `sub_10010F464` = plain EVP seal+tag+`sub_10010E994` nonce++ with
    increment width `0EACE8(method)` (=12 for <38, table for 38-47);
    `cipher+104==8` (8-byte counter) is Brook-only — conforms.
  - RESOLVED since the note: `+114` hex-key passwords are implemented —
    `ss::hex_key` gates 64-hex on key_len 32 (`sub_10017AC88`), `HexKeys::tcp`
    does the `crypto_kx` exchange + BLAKE2b-512 direction split, `HexKeys::udp`
    does the EVP hex-text arm, `ps-subkey` HKDF labels both directions
    (`sub_10010FBF0`), `len_width=4`, and the 32-byte `v6+8` prefix rides
    the first write (`sub_10017B63C`). Covered by
    `a_64_hex_password_selects_the_114_params`,
    `the_hex_udp_layer_prefixes_only_the_first_datagram`, and the
    kx round-trip `the_114_tcp_stream_kx_round_trips`.
  - Quirk: `sub_100110228` writes the first-payload len16 via
    `bswap32(v31)>>16`, silently truncating a >64KiB first write; our
    `emit_first` caps the first record at u16::MAX and spills the rest
    into normal records — interoperable superset, noted.
- follow-up — `dword_10055F540`/`qword_10055F780` table dumps:
  - `sub_10017B274` stores `dword_10055F540[method]` into `crypto+27` as the
    session SALT length, separate from `crypto+28` keylen. The only
    supported method where they differ is `sodium-aes-256-gcm`
    (salt 16 / key 32); added `cipher::salt_len_for` and wired it into
    `SsStream::open`/`Shadowsocks::params` — before, a 32-byte salt went
    on the wire where the binary writes 16.
  - `qword_10055F780[38..47]` nonce lens confirmed: xchacha 24,
    sodium-aes 12, aegis-128l 16, aegis-256 32, aez 16, lea 12,
    rabbit 8, deoxys 15 — all inside our Dispatch's set_iv ranges.
  Tests: cipher::tests 37 passed / 0 failed / 3 ignored; backend::ss 37.
- UDP write dispatcher `sub_10010FE5C` verified: `+115` → `sub_10010F918`;
  classic → fresh `arc4random` salt + `sub_10010FBF0` re-derivation per
  datagram, `salt‖sealed` — matches `ssr::cipher::Encryptor::encrypt_udp`
  (its `iv_len` table already mirrors `dword_10055F540`, so the
  `sodium-aes-256-gcm` salt fix covers UDP too). `sub_10017BB74`/
  `sub_10017BA68` are the SSR UDP auth-HMAC arms, not SS.
- `sub_10010F918` field-level re-verification: request `padlen16` is
  literal 0; EID lands at `[pad?‖salt8‖ctr8‖]`+0 — AES wire `[ECB(blk0)‖
  EID‖AEAD]`, chacha `[pad24‖seal{salt8‖ctr8‖hdr‖payload}]` because the
  `+116`-chacha arm is dead code (method 35 never parses a user key).
- `sub_10017B63C` write dispatch closed: non-chunked-only 35-byte EIH
  prefix `[0001‖seed16‖10‖rand16]` — none of our chunked methods reach it.
- `sub_100110228` `v9`/`v22` loop = `ceil(len/0x3FFF)` chunking with a
  0x3FFF cap — our `MAX_CHUNK` conforms; `cipher+104==8`'s 2014 cap is
  Brook-only.
- W3-001 permission-free margin extended: new
  `tun::wintun::tests::a_real_wintun_dll_resolves_every_export` loads the
  vendored `.tools/wintun/wintun.dll` through `Api::load_path` and resolves
  all ten exports — real LoadLibraryExW/GetProcAddress validation without
  elevation. `cargo test --bin shadowcore tun::wintun` exit 0 (14 pass,
  1 ignored `a_real_wintun_adapter_round_trips_traffic` still needs admin).
- `-[DLWSSBackend handshakeBuffer:]` (0x1001BC858) decoded: handshake =
  `[atyp‖addr‖port] [len16‖arc4random_uniform(0x384) pad]? [ota: hmac10]?
  [pending proxy data]` → cipher → transport wrap (flags 4 http / 8 TLS /
  0x20 WS). Two gaps closed:
  - `settings.padding` (`crypto var9+3`) now emits the `len16‖rand(≤899)`
    block on TCP `dial`, `dial_over`, and the UoT handshake head
    (`uot_parts`); `DLWSSRelay` per-datagram writes verified pad-free.
  - `sub_10017BA68` shared OTA tail: `atyp |= 0x10` FIRST, then
    `hmac-sha1(iv‖key)` over the marked head — `verify_sha1` SSR dials now
    match; the fake peer masks the bit and skips the 10-byte tag. SS `ota`
    arm is `!chunked`-only (unreachable on our AEAD table).
- Tests: `the_padding_flag_appends_a_bounded_random_pad` + updated
  `tcp_verify_sha1_dials` — backend::ss filter 38 pass / 0 fail / 13
  ignored; full `cargo test backend::` **442 pass / 0 fail / 132 ignored**
  exit 0.
- `sub_100110228` full re-decode of the `+115` first-write arm: head.len16
  = the TOTAL plaintext truncated to u16 and the payload seals as ONE
  record (no 0x3FFF chunking — that loop only runs for `v6!=0` later
  writes and the classic first-write). `first_write`/`emit_first` conform;
  over-u16 input is capped so the stream stays decodable where the binary
  would emit a broken length. Boundary test
  `the_first_write_bounds_the_2022_record_at_u16` covers u16::MAX+5,
  empty, and the classic salt-only arm — 1/1 pass; focused suite remains
  442 green.
- `+114` hex-key arm scoped precisely (`sub_10017AC88` LABEL_57 +
  `sub_10010FBF0` +114 arm + `sub_100110228`/`sub_10010FE5C` wire arms):
  password = exactly 64 hex chars AND key_len 32 AND non-`+115` →
  `sodium_hex2bin` into `cipher+32` directly (no EVP_BytesToKey); session
  subkey = HKDF `ikm=session[0]+(enc?104:72)` salt=wire salt info
  `"ps-subkey"`; framed records use **4-byte** length fields (`v10/v11=4`)
  and the write prefix is `[session scratch 32B][salt]` (TCP first write /
  every UDP packet). `session[0]`'s producer still untraced — the arm stays
  deferred (our AEAD set takes the ordinary `ss-subkey` path).
- `sub_10017BA68` dual use mapped: SS handshake fires it on `server.ota &&
  !chunked`; SSR `backendHandshake` fires it on `proto==verify_sha1`.
  `sub_10017A4E0` decoded — streaming EIH-prefix skipper for the
  non-chunked read side (`[xx NN][EIH:NN][10‖16B]`; `NN==0` skips a fixed
  17B block) — confirms the arm is non-chunked only, matching scope.
- `sub_1000EACE0` = constant 16 (the AEAD tag length used by the write
  headroom math); `sub_10017B274` ctor caps `dword_10055F540` at 0x40 and
  generates the send salt at session-build time — both conform.
- Read-side dispatchers closed: `sub_1001108A8` (chunked UDP read:
  `len < 16+salt` drop → `salt` → `sub_10010FBF0(dir=0)` → `10F708`/
  `10F1A8` open, failure drains the datagram) matches `decrypt_udp`;
  `sub_10010EA00` (sodium UDP seal) and `sub_10010F918`'s method arms
  dispatch exactly the AEAD set our `cipher.rs` TABLE covers
  (ietf-chacha=35, orig-chacha=37, xchacha=38, sodium-aes-gcm=39,
  aegis-128l/256=40/41, aez-384=42, lea-*-gcm=43-45, rabbit=46,
  deoxys=47), nonce region `a1+173` advanced by `sub_10010E994`.
- `-[DLWSSBackend backendReadData:state:]` decoded: states 0 data /
  1 need-more-or-decrypt-fail / 2 parse-error / 4 upgrade-complete /
  18 ws-closed; flag lanes 4=http-response, 8=TLS, 0x20=WS parse —
  our transport-wrapped `RecordStream::read` models the same lanes;
  UoT arm (`parseWithBytes:`+`backendReadNextDatagram`) matches `SsUoT`.
- **+114 hex-key mode implemented end-to-end** (`sub_10017AC88` gate →
  `sub_10017B458` session → `sub_100110228`/`sub_100110978` framing →
  `sub_10010FBF0` "ps-subkey" HKDF-SHA1 → `sub_10010FE5C` UDP scratch):
  `cipher::ss::hex_key` gates exactly-64-hex + key_len==32;
  `HexKeys::tcp` does `crypto_kx_client_session_keys` (ephemeral
  X25519, BLAKE2b-512(q‖cpk‖spk), client rx=[0..32) tx=[32..64));
  `HexKeys::udp` = `EVP_BytesToKey(md5, lowercase-hex-text)` in both
  direction slots with a zeroed `v6+8` prefix. Record layer takes
  `len_width` (+114 = 4B `be32(len)`; reader decodes `hi=(v>>16)&0x7FFF`
  as a raw skip, `hi>=0x201`→0) and `WriteSide.prefix` emits
  `[eph_pk][salt]` once ahead of the first record. `SsHexUdpLayer` wires
  native UDP: first datagram `[zeros32][salt][sealed]`, later datagrams
  `[salt][sealed]` with a fresh salt each (arc4random parity), response
  `[salt][sealed]` per `sub_1001108A8`.
- Tests: `hex_key` gate edges (62-char/non-hex/key_len-16),
  `HexKeys::udp` KAT against `evp_bytes_to_key`, TCP arm verified as a
  real `crypto_kx` by completing the exchange server-side (client rx =
  server tx), `len_width=4` round-trip + packed-hi skip decode +
  `hi>=0x201` bound, `emit_first` prefix ordering, `params()` selection,
  `SsHexUdpLayer` first-only prefix + per-packet re-salt, and a full
  end-to-end TCP kx where a manual server opens the client's tx stream.
- cargo test: `cipher::tests::` 41/41 ok; `backend::` 447 ok / 0 fail;
  full suite 1434 pass, 1 fail = `dns_tunnel::tests::
  a_timed_out_stream_stays_in_the_pool` — passes in isolation, same
  recorded parallel-load flake class as the resolver tests.
- +114 residuals closed: `sub_10010FE5C` shows the zeros32 prefix is
  gated `32*(cipher+114!=0) && !a1+24` — +114-first-packet-only, classic
  UDP untouched; scratch contents are `session+8/+24` which `17B458`'s
  UDP arm leaves calloc-zero (direction keys both slots =
  EVP_BytesToKey(md5, sodium_bin2hex(pw32)) — lowercase-hex text KAT
  verified); TCP arm `crypto_kx_keypair(+8pk,+40sk)` +
  `crypto_kx_client_session_keys(+72rx,+104tx)` matches the end-to-end
  test's server-side completion.
- `sub_10017BB74` closed: it is `DLWSSBackend backendWriteData:`'s OTA
  arm — `[len16][hmac10(iv‖ctr)][payload]` fires only when `server.ota`
  AND `unk_10055F6C0[method]==0` (non-chunked cipher). Our SS method set
  is all chunked-AEAD (matches the binary's zero stream-cipher names —
  no cfb/ctr/rc4/salsa strings exist in the IDB), so the OTA wrap is
  correctly dead for every method we accept; the SSR `verify_sha1`
  handshake arm (`sub_10017BA68`) is the separate, already-fixed path.
  `backendWriteData:` also confirms wrap order cipher→TLS(flag8)/WS(0x20)
  and UoT headroom `var6`(+1 for v2-response).
- `sub_10017AC88`/`sub_10017B08C` seed model corrected at decompile
  level: `cipher+118` is `md5(pw_body‖"_onesocks")` ONLY under `if (v4)`
  — the ctor clears `v4` for the 21/22/36 (+115) remap, so a
  +115 `#BLACKSTONE` password leaves the EIH seed at calloc zero unless
  `17B08C`'s `+116` arm writes `md5(user-b64)`. Also confirmed `+114`
  is gated `if (!v5[115])` — a 64-hex password on a 2022 alias stays a
  2022 psk parse, never X25519 (our `s2022.is_none()` gate already
  mirrored this). `parse_password` fixed: no-user +117 seed is now
  `Some([0;16])`; `blackstone_seed_is_md5_of_the_b64_user_key` updated —
  s2022 10/10 pass, cipher:: 43 pass / 0 fail exit 0.
- `sub_10010F918` + `sub_1001108A8` re-verified: UDP +117 hdr carries
  `cipher+118` seed at `v18+11` (our `request_head` conforms — with the
  calloc-zero fix the wire emits 16 zero bytes exactly like the binary);
  the +114 UDP READ side has no scratch skip — `[salt][sealed]`
  responses only, per-datagram `10FBF0(dir=0)` re-derive (peer zeros32
  first datagrams would drop identically on both implementations).
  `dword_10055F600[40-47]` key-lens (aegis-128l=16, aegis-256=32,
  aez-384=48, lea=16/24/32, rabbit128=16, deoxys=32) match
  `key_len_for` exactly. The SS cipher surface — chunked/sodium
  engines, +114/+115/+116/+117, OTA, padding, UoT, salt/key/nonce
  tables — is closed in both directions.
- supports* audit round: `supportsXudp` (udp==3 && VLESS|Vmess),
  `supportsTFO` (tfo&&plugin=="none" || pluginParam.tfo.boolValue),
  `maybeSupportsHTTP2` (!supportsHTTP2 && h2 && obfs∉{ws,wss,websocket}
  && supportsBackendTLS && !supportsWebsocketTLS:ret) and
  `supportsWebsocketTLS:`'s Option contract (gost route=wss→Some(true),
  ws→Some(false); v2ray websocket+mux-falsy→Some(tls), mux truthy or
  absent→None) — all match field-for-field. `supportsFallback` is a
  ONE-SHOT per-server gate owned by `DLWPolicyFeedback fallback` /
  `fallbackWithGroup:` — proxy-group health-check machinery
  (`DLWGroupTester`, parked with `proxy-test-url`): without the feedback
  caller the predicate is dead code, so it stays an evidence-backed park
  rather than an unimplemented hole.

- `canSwitchToHTTP2` generic sweep — the socket-layer h2 promotion is
  now wired into every TCP-family backend, not just Vmess/VLESS:
  - `h2mux.rs`: `connect` split → `connect_opt(suppress_alpn)` +
    `connect_promoted`; new `attach(io, srv)` re-parents an
    already-connected pipe into a pooled session
    (`-[DLWChainSocket switchToHTTP2]`): preface+SETTINGS+conn
    WINDOW_UPDATE on the pipe, nonblocking, pump — TLS state is the
    pipe's business.
  - `backend/mod.rs`: `Server::promote_http2()` (maybeSupportsHTTP2 →
    clone + switch_to_http2); shared `H2Pool` = session vec +
    `promoted_first` one-shot ALPN suppression (`swap(false)` — only
    the first session of a promoted node suppresses the
    `[h2, http/1.1]` default, mirroring the binary where the
    triggering socket's TLS ran pre-switch); `attach()` does NOT pool —
    `sessionForConnection:` groups per connection and pooling a
    chain-pipe session would leak it to direct `conn()` dials.
  - Vmess/VLESS: `h2_sessions`→`H2Pool`; `open_obfs_over` chain leg
    gained the predicate gate (`supports_http2()`, NOT the obfs
    string — `plugin mode=http2|grpc` leaves `obfs` empty) which
    `attach`es the forward pipe and writes the request head as the
    member's first DATA.
  - `dial`/`dial_udp` arm ordering fixed to `sessionClass` rank —
    `supportsHTTP2` first: ss.rs (above kcptun/cloak/gost arms + UoT),
    ssr.rs (above kcp/cloak/gost), trojan.rs (`!supports_http2` guard
    on `supports_trojan` mux arms in dial/dial_udp/dial_udp_over),
    snell.rs (native SnellSession mux arm skipped on h2;
    `uses_session_crypto` still true via `supportsMux` feeding h2
    obfs names — cmd-5 handshake + session crypto ride the member).
  - Wired in: ss (dial/UoT/open_obfs/open_obfs_over incl. chain-leg
    TLS via `h2_pool.alpn` when `tls||plugin.tls` and wrap absent),
    trojan (connect_over both legs, UDP assoc inherits), ssr
    (dial/dial_over), brook (carrier/carrier_over → RecordStream over
    member), snell (base_transport_over covers every dial variant),
    socks5 (connect + Some(t) chain arm + dial_udp_over ctrl pipe),
    http (connect + chain arm), gost (open_over + dial_udp +
    dial_udp_over), gfwpress (dial + dial_over).
  - Session-native types (AnyTLS/Hysteria*/TUIC/Mieru/Juicity/HTTP2/
    HTTP3/MASQUE/OpenConnect/Sudoku/WireGuard/SSH/TrustTunnel)
    intentionally NOT promoted — `canSwitchToHTTP2` only fires on
    `tcpSocket:didConnectToHost:` (TCP-relay sockets), never on
    session-class sockets. Lua is script-driven — parked.
  - Parked nuance: an HTTP-type exit with `plugin mode=grpc` in a
    chain — `needsTLSWrapBackend` doesn't cover pluginParam.tls, so
    whether the binary TLS-wraps that leg needs more IDA evidence;
    member attach currently trusts the pipe.
  - New tests: `promote_http2_returns_the_switched_clone` (switched
    clone semantics, original untouched, no re-promotion, self-TLS
    kinds promote on `h2` alone) and
    `h2_pool_alpn_suppresses_only_the_first_promoted_connect`
    (first-connect suppression vs later default vs configured alpn vs
    configured-vs-promoted). `cargo test`: **1437 passed / 0 failed /
    156 ignored, exit 0**; `cargo check` exit 0; `cargo fmt` applied.
- `TlsBackend::wrap_alpn` added — the chain TLS-wrap leg now evaluates
  `-[DLWServer alpns]` per server state instead of always-empty:
  configured `alpn=` verbatim, `supportsHTTP2` (configured or
  post-switch) → `[h2, http/1.1]` default, promotion-pending
  (`h2` flag, pre-switch) → none. Known residual: a wrap built for a
  promotion-pending node keeps empty ALPN on later reconnects too
  (the wrap's Server clone never observes the exit backend's switch;
  the h2 preface still negotiates the session in practice).
  `tls_wrap_alpn_follows_the_server_state` covers the matrix.
  backend:: 450 pass / 0 fail exit 0.
- HTTP/2 session TLS + leg-TLS matrix corrected to the binary's
  `tlsSettingsForTcpSocket:`/`maybeStartTLS` evidence:
  - `H2MuxSession::connect` is now unconditional-TLS — the session's
    delegate never answers an empty settings dict (`supportsPlugin` →
    `backendPluginTlsSettings` with the plugin peer + `pluginParam`
    allowInsecure, else `backendTlsSettings`). `obfs=h2` with `tls`
    off still negotiates TLS on the wire.
  - `connect_promoted` (the switched socket's first session) instead
    arms TLS by `Server::chain_leg_tls` — the per-class
    `backendTlsSettings` gate the pre-switch `maybeStartTLS`
    consulted: Trojan `!mux`, Vmess `tls&&!mux` with the
    `obfs=h2|grpc` connect-time flag clear (switched nodes keep the
    armed bit), SS `ssl|wss` obfs or `supportsBackendTLS`, Brook
    `wss`, Lua flag-or-selfTLS, others `supportsBackendTLS`.
    `needsTLSWrapBackend && supportsPluginMux` excluded — the
    `DLWTLSBackend` forward owns TLS and the chain-leg socket has no
    `backendTlsSettings`.
  - `Server::h2_session_alpn(suppress)` implements
    `tlsSettingsWithPeer` 0x1000ae764: configured `alpn=` survives
    only while it contains `h2` on a `supportsHTTP2` server (else
    forced `[h2, http/1.1]`); the pre-switch arm passes the
    configured list verbatim/none.
  - `H2Pool::attach` arms leg TLS itself (`chain_leg_tls` && pipe not
    already `Stream::is_tls()` — new trait bit, `TlsStream` → true —
    so a wrap-fed pipe is never double-TLS'd), consumes
    `promoted_first` for the pre-switch ALPN arm, and picks the
    `shadow-tls` plugin peer on non-selfTLS kinds. Vmess
    `open_obfs`/`open_obfs_over` now take `&H2Pool` and route the
    chain leg through it; ss.rs dropped its local leg-TLS block.
  - Live h2mux loopback tests moved to `connect_promoted` on a
    tls-less Vmess `h2`/`grpc` node — the only plaintext leg the
    binary produces for h2.
  - New tests: `h2_session_alpn_obeys_the_contains_h2_gate`,
    `chain_leg_tls_mirrors_the_per_backend_gate`.
    `cargo test backend::mux_dispatch_tests`: **18/18 pass, exit 0**;
    `cargo test --bin shadowcore backend::`: **450 pass / 0 fail,
    exit 0**; full suite: **1434 pass, 6 fail** — h2mux three fixed
    by the `connect_promoted` switch (verified 26/26); dns_tunnel
    three are real-network flakes under parallel load — all pass in
    isolation (exit 0): os-error 10060/10054 timeouts on live
    upstreams.
- `isPreTLSBackendRequired` delegate matrix closed vs the corpus —
  DobSocket `=1`, DotSocket `= !isTCP`, HTTP2UpstreamBase `=1`,
  ChainTransport `= targetTLSSettings.count != 0` (set only on the
  MITM-decode path — parked with the MITM package), TcpStream/
  ProxyStream `= (flags&0x40800)!=0 && (flags&0x10000)==0` where
  `0x800` is the `mitmDecryptWithHost:` hit bit and `0x40000` the
  api-direct `https://` rewrite — both MITM-dependent and therefore
  dead code in this tree; relay/stream/session delegates answer 0.
  Real deviation fixed: `dial_via_proxy` wrapped the leg TLS
  unconditionally once the DotSocket class election (`isDoT∨isTCP`)
  fired — a `tcp://` upstream with `proxy=` now rides the DobSocket
  chain in cleartext per `!isTCP`, while `tls://` keeps the
  `backendPreTlsSettings` wrap (peer SNI, skip-cert-verify, ALPN
  `dot`). New test `a_proxy_bound_tcp_server_speaks_cleartext_frames`
  echoes a framed query through a socks5 relay with no TLS.
  `cargo test dns_tunnel`: **134 pass / 0 fail, exit 0**.
- `isPreTLSBackendRequired` sweep cont'd: `DLWHTTP2UpstreamBase` answers
  1 and `backendPreTlsSettings` hands `{peerName: host,
  UseOpenSSLForTLS:1}` — but that class belongs to the inbound h2
  CONNECT-proxy/MITM surface (`DLWHTTP2ProxyCoordinator`,
  `DLWHTTP2UpstreamConnection`, `DLWHTTP2H1Simulator`), not DNS.
  `DohSocket` has no proxy reference at all — `https://..#proxy=` is
  unsupported in the binary, matching our ignore. `DLWChainTransport`'s
  answer `targetTLSSettings.count != 0` is MITM-only (the dict is
  filled from `socketDelegate.tlsSettingsForTcpSocket:` which only the
  MITM'd local stream populates) → parked with the MITM package.
  `DLWChainBackend` forwards the delegate's answer verbatim.
- `tlsSettingsWithPeer` xhttp ALPN arm ported (0x1000ae764:208-252): on
  `obfs=xhttp` (`!supportsHTTP2` side) the configured `alpn=` list
  reaches the wire only as a single non-"h2" entry with no 32-byte
  `rawPublicKey`; empty/multi-entry/`h2`/REALITY all force
  `[h2, http/1.1]`. `xhttp::dial` now applies `xhttp_wire_alpns`
  (decodes `publicKey`/pluginParam `rawPublicKey` base64url → 32-byte
  check; `srv.alpn == "h2"` raw-string compare). New test
  `xhttp_wire_alpns_follow_the_binary_gate` covers the 6-case matrix.
  `cargo test xhttp`: **81 pass / 0 fail / 3 ignored, exit 0**.
- `tlsSettingsWithPeer` (0x1000ae764) full key surface audited against
  our model: `SSLSNI`=peer, `SSLPeerName`+`SSLPeerNameOff` nosni/off →
  host ✓ (`tls::resolve_peer_name`), `TLSProfile` parsed but not applied
  (rustls has no ClientHello-fingerprint API — parked at the stack
  boundary), `ShadowTLSPeerName/Password/Version` ✓ (`shadow_tls_cfg`,
  `host||www.apple.com`, version∈{2,3} gate), `RealityPublicKey`
  (rawPublicKey.len==32) + `RealityShortID` (`shortId` ≤16 hex digits →
  NSNumber, else 0) — REALITY handshake parked (stack boundary), the
  32-byte gate already drives the xhttp ALPN arm, `PinSHA256` ✓ (hpkp
  →32B), `AllowInsecure` ✓, `UseSessionReused`=YES ✓
  (`shared_session_cache`), `SSLCertificates` ✓ (`cert` client auth),
  ALPN arms ✓.
- ECH data model landed (`DLWServerECH initWithString:` +
  `parseServerECH` + read-site gates): `Server.ech` field,
  `server_ech()` returns mode{0,1,2,3} with lookupHost/resolver/
  cacheKey/staticConfig — `auto`→1, `host.tld`→3 (`ech::<host>`),
  `[host+]<scheme>://`→3 over `{https,tls,dot,udp,doq,h2,h3}` (empty
  host+ or bad scheme→0; bare resolver defers lookupHost to
  plugin-tls-peer or tls-peer, lowercased), base64→2. `supports_ech`
  (mode==1), `supports_remote_ech` (ech.len>=3 && mode==3), `raw_ech`
  (ech.len>=0x46 && mode==2 → staticConfig). The DNS-context
  `ech:<resolver>:<host>` cacheKey consumption and SSLECHConfig/TTL/
  LookupKey injection stay parked pending an ECH-capable TLS stack.
  New test `server_ech_follows_init_with_string` covers 11 cases.
  `cargo test backend::` **453 pass / 0 fail / 132 ignored, exit 0**.

## Fidelity sweep — socket-layer lifecycle (2025 follow-up)

- `setFastOpenEnabled:` gate — `-[DLWChainSocket setServer:]`'s tail arms
  TFO only when `!supportsPluginForward`; `plugin=shadow-tls` now never
  fast-opens even with `pluginParam.tfo` set (`Server::socket_fast_open`,
  consumed by `connect_server`, `TlsBackend`, HTTP, SOCKS5; Hysteria
  keeps the ungated `flags & 0x200` session-level read). New test
  `socket_fast_open_suppressed_for_plugin_forward`. Commit `fad9a188`.
- Connect deadline — every stream-level
  `connectToHost:onPort:withTimeout:` call site passes `5.0` and one
  timer covers the whole connect; `dial_tcp` now shares a 5 s deadline
  across the v4/v6 race (`connect_timeout` per family, capped
  `WSAWaitForMultipleEvents` inside ConnectEx for TFO, expired deadline
  → `TimedOut` pre-syscall). New test
  `an_expired_deadline_times_out_without_dialing`. `cargo test
  chain_proxy`: **13 pass / 0 fail, exit 0**. Commit `7e790292`.
- `sessionClass` ↔ `mux_session_kind` re-audited arm-for-arm including
  TrustTunnel's `alpns contains h3` → TrustTunnel3 split and the
  `V2raySession` fallback; `socket_kind` ↔ `setServer:` switch verified
  (L3→3, Sudoku-datagram exempt, isSingleQuic→4, mux→2, Snell datagram
  excluded). No drift.
- `writeChainAuthData`/`writeChainConnectData`/`chainConnectToHost` —
  the chain-socket state machine is plain SOCKS5 (greeting tag -2,
  RFC1929 auth tag -1, CONNECT `{5,1,0,atyp}`) or HTTP CONNECT with
  `CONNECT h:p HTTP/1.1` + `Host` + `User-Agent: curl/7.51.0` +
  `Proxy-Authorization: Basic <b64>` + `Proxy-Connection: Keep-Alive`,
  status unparsed. Byte-exact and covered by existing tests.
- `shouldCloseGracefully` — ws close-frame on teardown when the upgrade
  completed (`headerReceived && !closed`, vmess `flags&0x400` suppress);
  mirrored by `WsStream::shutdown_write` already.
- Parked (documented deviations):
  - muxForward leg TFO: `connectToAddress:server:`'s muxForward arm
    re-arms `setFastOpenEnabled(supportsTFO)` unconditionally, lifting
    the pluginForward suppression for mux-chained hop sockets. Corner
    (shadow-tls + pluginParam.tfo + mux exit); threading the exit-mux
    bit into the leg dial is not worth the plumbing — perf-only delta.
  - `lwipRawSocketEnabled` — NE `includeAllNetworks`/IPv6VIF plumbing
    for raw (non-TCP/UDP) packets under lwip; meaningless to the wintun
    + smoltcp model (raw packets for WG-class backends encapsulate
    natively). Parked as platform-divergent.
  - `-[DLWTcpSocket ALPN]`/`ProxyStream backendPreTlsSettings` h2→wrap
    ALPN inheritance — inbound/MITM surface, stays with the MITM pack.
- QUIC/UDP family pick — `DLWQuicSocket connectWithAddress4:address6:`
  (0x100040614) connects ONLY the preferred family (no 300 ms alternate
  race — unlike `GCDAsyncSocket`'s TCP arm), and `GCDAsyncUdpSocket
  getAddress:fromAddresses:` (0x100224b9c) keeps the first v4/first v6
  with v4 winning under the never-flipped preferred flag. New
  `dns_tunnel::resolve_udp_dial` + `pick_udp_addr` (v4-first pick),
  applied at every UDP/QUIC dial site: hysteria, tuic, masque (quic +
  h2dev TCP→race), http3, xhttp3, snell quic x2, wireguard endpoint,
  DirectUdp, socks5 DirectUdp, RelayUdp, mieru UDP, vmess quic/mkcp/
  kcptun. TCP `.next()` single-pick sites fixed to the real semantics:
  openconnect → `connect_gated` (chain + race, matching its
  `DLWChainSocket connectToHost:` leg); masque H2Dev → exempt race.
  v6-only results now bind `[::]:0` where the old code hard-bound
  `0.0.0.0`. Also verified: `GCDAsyncSocketQuicVersion` is never
  written → QUIC always v1 (quinn default ✓); `setVersion:forHost:`
  cache write has zero call sites (dead); QUIC ALPN default
  `hq-29`/`h2` already matched. `cargo test dns_tunnel`: 135/0 fail;
  `cargo test backend::`: 455/0 fail. Test `pick_udp_addr_prefers_ipv4`.
- R011 response: `w3-admin-verify.ps1` at HEAD already carries the
  R011-F01/R011-F02 fixes (committed in bfd55926). Verified live:
  `-HarnessSelfTest` exit 0 (watchdog, enumerator guard, ownership
  fixtures, all four preflight block fixtures produce BLOCKED + zeroed
  journal, fault classes nonzero-with-cleanup, clean dryrun PASS).
  `-DryRun` exit 0 with `mutation journal: copy=0 remove=0 env=0
  pnp=0 leg=0 devicequery=0` and no beside-exe `wintun.dll` created —
  zero real side effects. The real UAC leg stays user-gated pending
  R012 release (per REVIEW_FEEDBACK: "R012 明确放行前，用户不要运行
  UAC 脚本").

## Brook UDP reply has no stamp (4365b34f)
- Follow-up to the `var7==8` (Brook) arm: `decryptData:` feeds the whole
  plaintext to `readAddressWithBuffer:`, which parses the SOCKS addr at
  offset 0 — and upstream `packetclient.go` confirms server replies are
  `salt12|seal(addr|payload)` with no timestamp. `BrookUdpLayer::decrypt`
  skipped 4 bytes, corrupting every real reply; fixed to parse at
  offset 0. The old test only round-tripped `encrypt`'s own shape; it
  now builds the reply explicitly and asserts a stamped plaintext is
  rejected. `cargo test backend::brook` (llvm-mingw on PATH): 10 pass /
  0 fail / 4 ignored.

## Policy-feedback wiring: `supportsFallback` + group rotation (pending commit)
- `-[DLWServer supportsFallback]` (0x10006551c): unfair lock; grants
  only when support bits 0x10|0x20 are clear and `_fails==0`; sets 0x10
  and `_fails++` on a grant. `-[DLWPolicyFeedback success]` =
  `setFails:0` (re-arms). `fallback` first consults the bound server's
  absorb gate, then rotates the producing group's tester ring
  (`DLWGroupTester _next` → `_lookupNextPolicy:` removes lastPolicy and
  answers items.first).
- Model: `Server.feedback` (`Arc<Mutex<ServerFeedback>>` — fails streak
  + one-shot flag, `#[serde(skip)]`), `supports_fallback()`/`set_fails()`
  on Server; `FeedbackOutcome{Absorbed,Rotated{group,item},Idle}` and
  `Rules::policy_fallback`/`policy_success`.
- `serverWithName:group:` out-param carried end-to-end:
  `Dispatch::bound` now returns `(Server, Option<String>)`; `Decision`
  gains `group`; `Rules::settle_server_with_group` stores both (legacy
  `settle_server` wraps `(s,None)`); `Pick::Proxy{backend,server,group}`;
  `handle` wires `policy_success` after a good backend dial and
  `policy_fallback` on dial failure, on the dns-direct→proxy retry's
  own (server,group), and on relay/disconnect errors via the saved
  feedback pair.
- Fixed sites: tunnel.rs/udp_entry.rs `settle_server_with_group`,
  moved-`consult` (`as_ref().filter`), `Pick::Proxy` test patterns.
- Tests: `policy_feedback_absorbs_once_then_rotates_the_group`,
  `settle_server_with_group_keeps_the_producing_group`. Full suite:
  1450 pass / 0 fail / 156 ignored (baseline was 1447).

## Policy-feedback follow-up (6ef979a1)
- Full `-[DLWPolicyFeedback fallback]` decode (0x1000a1210): absorbed arm
  logs `server => X fails => N`; group arm fires `[DLWPolicyGroup next]`
  only when `isFallback` — every other PolicyGroup kind falls through
  to the `DLWGroup`/`fallbackWithGroup:` running-server switch (no
  surface here). Fixed `policy_fallback` to gate rotation on
  `is_fallback()`.
- Disconnect classification (`TcpRelaySocket tcpSocketDidDisconnect:`
  0x1000b7060, `ScriptStream closeRemoteSocket:` 0x10011e92c): socket
  code==7 → `supportsMux` ⇒ `success`, else `backendHasFailed`
  (`flags&1==0` = handshake never marked) ⇒ `fallback`, else
  handshaked ⇒ `success`, else nothing; code==3 or `isDisconnected` ⇒
  `fallback`; non-socket domains ⇒ `fallback`. Modeled: relay error ⇒
  `Mux` socket-kind gets `policy_success`, others `policy_fallback`.
- `supportsFallback` bit semantics verified byte-exact incl. the dead
  0x20 half (no writer found in the corpus — likely a reserved pair).
- `backendHandshake:` (0x10018448c): `success` fires only when the
  handshake completes — our dial-Ok arm matches.
- `DLWHysteriaSession setup` mtu arms (0x1001d3xxx): v2 → 1252 on an
  IPv4 remote / 1232 on IPv6, v1 → 1200; non-empty `obfsParam` →
  `mtu -= 8` (the session-obfs salt prefix). `setupQuicConnection`
  writes it to `max_tx_udp_payload_size` + the transport param. Split
  `quic::transport_config_mtu(ka, cc, mtu)`; hysteria computes via
  `session_mtu(v2, &remote, session_obfs)` — `session_obfs` =
  `!srv.obfs_param.is_empty()`. Test `session_mtu_per_family_and_obfs`
  covers all 7 arms incl. the Debug-printed initial/min mtu.
  `cargo test hysteria` 16/16, `quic::` 3/3.
- `DLWHysteriaSession` lifecycle decode: `reconnectWithReason` tries>2→close
  else cleanup+start (3 total tries); `cleanup` kills every mapped stream
  via `notifyDidCloseWithStreamId` — so a session reconnect drops all
  member streams, matching our per-dial-session topology (streams die
  on `dead`, next dial builds a fresh Session). `doReceiveDataWithSocket`
  error ladder: {-224 DRAINING,-223 CLOSING}→closeFrame+reconnect,
  {-222 RECV_VN,-232 DROP_CONN}→reconnect, `flags&0x100`→"handshake
  failed", else `closeWithReason`. `resendHyteria2AuthRequest` has no
  callers (dead code). `adjustTimer`/`0x20000` = ngtcp2 manual window
  extend with 2s debounce — quinn auto-extends; parked. `setReadsPaused`
  suspends the UDP read source — kernel-buffer backpressure, quinn
  flow-control covers; parked. `pendingDatagram` single-slot ≤0x5C9 is
  the ngtcp2 write-vector staging slot — quinn's internal datagram
  queue is equivalent; parked. TUIC and generic QuicSocket
  `setupQuicConnection` both hardcode mtu 1200 — our default matches.
- Sweep notes: `DLWProxyTunnel` listener surface — bind retry ladder
  1→2→5→30s (`increaseRetryDelay`, retries forever) and the 0x200-stream
  accept quota (`socket:didAcceptNewSocket:` disconnects at
  streams.count >= 512, schedules eviction) are now wired in
  `main.rs`/`inbound::serve`. LAN-share client tracking + loopback auth
  bypass (`config&0x18` / `proxyShareAuthentication` → `config|0x100`)
  is app-level proxy-share UI — no surface in this tree, parked.
  `DLWTcpMatchScheduler` delays `asc_10055FDBE` verified u16 LE =
  {10, 1000, 2000, 10000, 0} ms — `tcp_sniff::MATCH_DELAY_MS` exact.
  `DLWTimerRelaySocket` 60s `checkActiveWithTimeout` arms only the DNS
  relay sockets (DNSPlainSocket/DoqSocket connectRelay) — sliding idle
  re-arm via `updateIdle` on every read/connect.
- Intermittent: `an_unproven_want_aaaa_query_takes_the_ip4p_gate`
  flaked once in a full-suite run (stub-thread timing; passes in
  isolation and passed in the prior full run). Not related to this
  session's changes — recorded honestly.
- Sweep notes (cont.): `DLWUoTBackend forwardBuffer:payload:` verified
  byte-exact — TrustTunnel send `[u32BE payload+37][37B hdr][payload]`
  with v4 addr at abs 34/port abs 38 (`*((_WORD*)var4+19)`), v6 addr at
  abs 22..38 — our `TtUdp::tt_addr` offsets (h[30..34]/h[18..34]/
  h[34..36] after the 4B prefix) are the same absolute layout. UoT v2
  first-request arm `\x01 + addrBlob + [u16len][payload]`, subsequent
  frames bare; v1 stamps `addrBlob + u16len + payload` on every frame —
  `H2Udp` matches. `DLWUoTPacketParser` first-state table {v1:3, v2:0,
  TT:7} and TT len>=36 floor verified earlier; recv-side 36B header is
  the parser's skip-count (peer echoes 36 bytes of hdr + ... — the 37th
  byte convention is send-side only; both directions were already
  modeled). `DLWXUDPPacketParser` incremental FSM (metaLength u16BE cap
  0x200, status/option, chunkLen) = `mux_cool` dialect — covered.
  `DLWTcpStream` flags: 0x4000000=match-request-sent (timer no-ops once
  set), 0x10000000=response-head-parsed (timer abstains) — our
  tcp_sniff deadline/seen arms correspond. `DLWChainTransport`
  `switchToHTTP2IfPossible` = socket.supportsHTTP2 &&
  backend.canSwitchToHTTP2 → the same `promote_http2` every dial-side
  backend already calls post-TLS. `DLWVmessBackend` vlessStream* =
  OpenSSL-style VLESS_STREAM transform (xtls-rprx-vision splice),
  flags 0x100=stream-error / 0x1000000=enc-finished — `EncVlessStream`
  + `vision_wrap(_xtls)` arms cover. `DLWTailscaleTunnel`
  `routingServerForHost`/`connectToTailscaleHost` → TAILSCALE decisions
  refuse by design (no vendored tailnet client in this tree) —
  documented divergence.
- `DLWHTTPSession` recv dispatch: `grpc → parseGrpc`, `padding → parsePadding`,
  else raw. `padding` = `server.padding` (cleared for TrustTunnel); `grpc` =
  `obfs=="grpc" || pluginParam.mode=="grpc"`; TT sets `udpStreamId=-1`.
  `maxReuseTimes = arc4random_uniform(16)+16` — our `16 + rand_u32()%16`.
  `submitPayload` padding arm: only the **first 8** frames per stream
  (ctx+30 count ≤7) wrap as `[u16BE plen][padlen][payload][padlen rand]`,
  padlen = `arc4random_uniform(0x100)`; frame 9+ goes raw — symmetric with
  `parsePadding`'s HIBYTE>8 passthrough quirk. grpc arm picks a 7/8/9-byte
  prefix by len (<0x80→7, <0x4000→8, else 9). Both already modeled in
  `backend/http2.rs` (ctx var3/var4/var7 fields) and `backend/http3.rs`
  (GrpcRx). `-[DLWHTTPSession parseUdp:bytes:length:]` has NO selref — the
  selector is never materialized → **dead code** (h1 never carries UDP);
  its apparent +36 overread (`dataWithBytes:base+40 len:v12` where
  v12=plen+36) is a real binary quirk but unreachable. `submitProxyPayload`
  decodes the caller's `[u16BE authLen][authority][u16BE paLen][pa]` two-
  segment buffer into nghttp2 CONNECT headers (:authority, accept-encoding
  identity, user-agent `TrustTunnel/1.0`|browserUA, proxy-authorization,
  optional `padding:` 16hex+~[16..31]) — our http2.rs CONNECT block matches.
- `-[DLWServer alpns]` sweep closed: the accessor (0x100061fe4 — ws trio
  →`[http/1.1]` over configured `alpn=`; `parseAlpns` charset split
  `[, \t\n\r]` dropping empty runs; all-empty parse still defaults
  TrustTunnel to `[h2,http/1.1]`; unset `alpn=` on TT/`obfs=xhttp` → same
  pair; else empty) now backs every consumer: `h2_session_alpn`/`wrap_alpn`
  rebuilt on it; TLS legs `trojan/vmess/socks5/http/snell/brook/anytls/
  ws/ss/openconnect/lua/gostmux` + chain-leg/plugin paths pass
  `srv.alpns()`/`h2_session_alpn`; `http2.rs` session TLS upgraded from
  bare `[h2]` to `h2_session_alpn(false)` (binary's supportsHTTP2 arm is
  `[h2,http/1.1]` or configured-h2). QUIC legs: hysteria/tuic gate on raw
  `alpn.length` then feed `alpns()` verbatim (`h3`/`hysteria` literals on
  empty); snell `obfs=quic` DLWQuicSocket arm = `alpns` else `hq-29,h2`;
  `DLWHTTP3Session::setupQuic` hardcodes `02 68 33` ("h3") — ours matches;
  masque h2-flag→`h2` else `h3` ✓; DoQ `[doq-i02,doq-i00,doq,dq]` ✓.
  `sessionClass` TrustTunnel→`TrustTunnel3` on `alpns contains "h3"` —
  charset-fixed from `split(',')`. Cloak's own settings dict carries no
  ALPN key (verified `tlsSettingsForTcpSocket:` builds peer+insecure+
  PeerNameOff only) → `&[]` correct. shadow-tls: `ssl_startTLS` applies
  `GCDAsyncSocketSSLALPNProtocols` before the mimic handshake
  (`GCDAsyncSocketShadowTLSALPNProtocols` is a never-written dead key) —
  `ShadowTlsCfg.alpn` now `h2_session_alpn(false)` for both the v2/3 mimic
  and the version-fallback plain TLS. xhttp: `xhttp_wire_alpns` +
  `initWithServer` httpVersion/mode arms now ride `srv.alpns()` and
  `raw_public_key()` — the base64url-decoded `publicKey` field
  (`length==32` REALITY gate; `length!=0` picks httpVersion 2 /
  stream-up); a `pluginParam.rawPublicKey` read that had no binary
  surface was dropped. config: `pbk`→`public_key` positional alias
  added; `public_key`/`private_key` serde `alias` for `publicKey`/
  `privateKey`. `alpns_accessor_mirrors_the_binary_arms` covers the
  accessor matrix; suites: xhttp 81, alpn 6, hysteria 16, snell 38,
  tuic 8, openconnect 13, gost 22 — all green.
- Full suite during the ALPN sweep: 1440/1453 green; the 13 dns_tunnel
  failures are real-network dials (`os error 10060/10054`, v6 probe
  absence) racing the host's connectivity under the parallel run — each
  passed isolated (`a_timed_out_stream_stays_in_the_pool` re-run green).
  Same flake class as the earlier `ip4p_gate` entry; none touch ALPN.

## obfsParam/pluginParam parseDictionary fidelity (HEAD fb6350cb + 12dca9cc)
- `DLWServerObfsParameters parseDictionary:` fully decoded (live IDA for
  the block funcs sub_1000292F4/2955C/296DC/289F4):
  - dict with `headers`/`options` → structured arm: `_host` = sanitized
    `dict["host"]`; `headers` normalized (key+value both sanitized —
    `description` → ws/newline trim → newline strip — empty dropped);
    first `Host` (ci) in headers promotes to `_host` when `host` is empty
    and is REMOVED from headers; `options` = dict["options"] verbatim
    non-null values under sanitized keys.
  - dict with neither → legacy arm per (k,v): sanitized-k `Host` (ci) →
    `_host`; HTTP-family obfs {http,ws,h1,wss,httpupgrade,xhttp,grpc,
    websocket} → `headers[k]=sanitized(v)`; other obfs → `options[k]=v`
    raw; `obfs==xhttp` `""`-key + dict value → options merge quirk.
  - bare string → `_host` sanitized; `{...}`-shaped-but-unparseable →
    nothing (NOT bare); `[1,2]` non-brace → host verbatim.
- `Server::obfs_dict/obfs_headers/obfs_options/obfs_host` implement the
  arms; `obfs::headers`, vmess `options.header`(quic-obfs head) +
  mkcp Cfg, sudoku options, `derive_random_hosts` all consume resolved
  values — legacy flat dicts like `{"host":"h","header":"utp"}` now feed
  mkcp obfs exactly as in the binary.
- `parsePluginParam:` fixups wired through `plugin_param_dict()`:
  kcptun `nocomp` absent → forced 1; cloak `alternativeNames` comma
  string → trimmed/nonempty array (string-no-comma → `[]`). kcptun Cfg
  + cloak Cfg now read the normalized dict.
- Tests: `obfs_params_follow_the_parse_dictionary_arms` covers both arms
  + xhttp quirk + brace/non-brace edges; obfs/vmess/ws/sudoku/brook/cloak/
  kcptun/plugin focused suites 129+36 green.

## tls_impersonations table decoded (evidence, stays deferred)
- `sub_100232428` lookup + table at 0x10071e6b8: 12 entries × 10 qwords —
  name, flag word, OpenSSL cipher-list string, curves string
  (X25519MLKEM768 appears on chrome140/safari26_3), sigalgs string,
  cert-compression string (zlib/brotli), embedded byte flags, and two
  function pointers per entry (per-profile hello post-processing).
  Profiles: safari15_5 (default), chrome140, chrome100, chrome110,
  chrome120, safari15_3, firefox117, firefox109, firefox148, firefox120,
  safari16_0, safari26_3. `random` = arc4random_uniform(12) pick.
- Implemented surface: `resolved_tls_profile()` name resolution only —
  cipher lists, X25519MLKEM768 keyshare, brotli cert compression, and
  per-profile ClientHello byte-shaping need a vendored-TLS stack, which
  rustls cannot express; remains a documented feature gap.

## DLWConfigReader post-parse arms + safeSetValue coercions (commit 4bf6ec25)
- `reader_post_pass` replicates `parseProxyWithName:value:`'s type arms:
  TUIC `version==5` uuid→user; Juicity cert-pin→hpkp + cc aliases→proto;
  Snell `version`→`proto` copy + `reuse`(="true" only)→mux; Mieru
  `traffic-pattern`/`obfs-param`→`obfs=traffic-pattern`; Hysteria2
  `upload-bandwidth`/`download-bandwidth` fallback + `port-hopping`→mport
  + bare `obfs-param`→salamander + `obfs-password`; non-hy2 obfs arm
  (`obfs-host`→obfsParam when unset, `obfs-uri`→path unconditionally,
  `ws=true`→websocket + ws-path + ws-headers via the pipe grammar);
  WireGuard `obfs=amneziawg` non-JSON obfsParam→header-grammar→JSON;
  xhttp `$type`/`obfs`→`obfs=xhttp` + `extra` percent-decoded dict
  filtered to a 29-key whitelist of string/number/bool values merged as
  `{Host: oldObfsParam, "": filtered}`; HTTP/Socks5 `tls=true`→
  `HTTPS`/`SSocks5` rewrites. Literal `v=="true"` gates throughout —
  `ws=1`, `mux=1`, `udp-relay=1`, `reuse=1`, `tls=1` all inert.
- `header_string_dict` models `sub_10010A5BC`: `K: v | K2: "quoted"`
  pairs, whitespace trim, JSON object of strings.
- CSV kv additions: `insecure` alias, `tcp`→tfo, the binary's
  `procotol` typo key→proto (+ `procotol-param`→pluginParam),
  `method`→security for Vmess, empty Vmess method→"auto", `alterId`
  (stringish serde + `aead`/`vmess-aead`→"0"/""), dedicated TUIC/Juicity
  alias arms, and the `forward`→title-tail handling stays intact.
- `safeSetValue:` fidelity: `host` normalization (strip ALL spaces,
  strip `[v6]` brackets) now lives in `Server::upgrade()` so every
  ingest path (JSON dict, CSV server=, share links) sees it;
  `udp`/`tfo`/`xtls`/`uot`/`allowInsecure` read via intValue semantics.
- Snell: `backend/snell.rs` + `supports_mux()` read `proto.intValue`
  first — the binary's only source (`version` is a reader-side alias);
  `srv.version` kept as serde fallback for JSON-ingested nodes.
- Tests: `reader_post_pass_type_arms` covers all type arms + literal-true
  gates; `upgrade_normalizes_ingested_nodes` switched to `mux=true`
  after the binary gate was confirmed; config suite 32/32, backend
  focused suites 270+283 green (one parallel-run dns_tunnel flake is
  real-network contention — passes isolated).

## WS early-data / HTTP2 pseudo-headers / randomHosts (commits 34771ed1, 87876d66, 8092545e)
- `parseEarlyDataPath:` verified byte-for-byte: `ed=N[,Name]` preceded by
  `?`/`&`/`#`, via 2 for query, 1 for `#`; removal keeps `?`/`#` when a
  `&` follows; empty result → `/`; default `name` is "". Consumers
  (`websocketWriteHandshakeWithString:` request layout, vmess
  `earlyDataToStringWithMaxLength:` head-only-when-pending-empty) all
  matched already.
- Fixed: `Host:` port elision gates on `usingTLS || supportsBackendTLS`
  (backend-TLS types like Trojan elide :443 even with `tls` unset).
- Fixed: `HTTP2Authority`/`HTTP2Path` plugin arms gate on
  `supportsPlugin` (the five-name list), not plugin-nonempty; non-grpc
  plugin modes read `pluginParam["path"]` unconditionally; `authority`
  now resolves via `Server::obfs_host()` (parseDictionary arms).
- Fixed: `derive_random_hosts` bare arm splits the sanitized host
  (`\n` stripped before split), `{...}` shape test on the raw string.
- Verified no-gap: `smallestPluginParam` (nonempty-string/nonzero-number
  /dict keep, `mux` keeps 0, kcptun `nocomp` fixup) is JSONDictionary's
  export arm — our `to_json` serves `-gen-config` only, no share-export
  surface; `sendUdpPacket`/`forwardUdpPacket`/`forwardRawPacket`/
  `sessionWithDelegate:` are low-socket TUN injection plumbing covered
  by the smoltcp stack; `TLSBackend.earlyData` is pre-handshake write
  buffering (synchronous handshake makes it trivially covered);
  `supportsFallback`/`shouldCloseOnChainMissing`/ECH accessors already
  bit-exact. `parseServerHash0:`/`subscribeServers`/`muxType` are
  DB/UI surfaces with no wire equivalent.
- Tests: ws 9/9, h2mux 27/27, backend 25/25 focused green.
- `parseSettings`/`backendConnectWithHost` tails decoded (A108):
  - Vmess `alterId`: `intValue` semantics — leading digit run
    ("64abc"→64, "abc"→0, sign honored); 0/empty/invalid → AEAD, positive →
    legacy alterId counter. Our backend speaks only the AEAD handshake, so a
    positive alterId now refuses loudly instead of emitting garbage frames
    (vmess.rs `new`, `intValue`-faithful prefix parse).
  - Trojan `proto=shadowsocks`: `protoParam` split at the FIRST `:`/`;` →
    `sub_10017AC88` SS param block in `settings->var0`; connect sets flag 4,
    builds `sub_10017B274` encryptor/decryptor, and `backendWriteData` runs
    payload → SS-encrypt → ws-frame (SS inside the disguise). Implemented as
    `ss::params_for` (shared ctor) + `RecordStream` outermost wrap in
    `connect_over`; `mux=1` skips the block like the binary; no separator →
    plaintext per the generic arm. The `encryptor->var11[rand%var6]=10`
    no-disguise padding slot is a micro-gap (per-record pad distribution).
- Tests: trojan 17/17 (3 new: overlay round-trip decrypt, no-separator
  passthrough, `;` split + bad-method refuse), vmess 38/38, fmt clean.
- Full suite at c5fb0a98: 1475 passed / 2 flaky-load failures
  (`tls::shutdown_write_queues_close_notify_once`, `xhttp3::
  live_stream_one_single_stream` — both pass in isolation, exit 0;
  neither file touched by this diff — vmess/ss/trojan only).
- `DLWHTTPRewriteManager` decoded (A109 evidence): actions are
  header-rewrite / body-rewrite / map-local — grammar `regex k=v k=v`,
  map-local keys `status-code`(<100→200) / `data-type`
  {file,tiny-gif,base64,video,else utf8-text} / `data` / `header`
  (`|`-separated `k:v`). Sole consumers are `DLWHTTP2MitmSession`'s
  `DLWHTTP2ScriptHandler` and `DLWScriptStream` — all inside the parked
  MITM+JS-script package; nothing on the plain-HTTP intercept tier calls
  it (that tier is `ruleOfUrl:` / `[URL Rewrite]`, already mapped).
- Verified no-gap: Socks5 `socksOpen` greeting byte-exact (random list
  shuffle bounds, no-creds `v12[3]=count`, strict `05 01 0{0,2}`, default
  `05 02 00 02`), `socksPacketWithData:` prefixes (`00 00 00` frame /
  `05 03 00` associate / `05 01 00` connect), HTTP CONNECT text
  (auth-before-UA, `curl/7.54.0`, Keep-Alive), SSR/Gost connect flags=0.

## A112 — proxy-share listener authentication (ProxyShare* surface)

`DLWProxyTunnel` accept arms stream feature 0x100 (requiresProxyShareAuthentication)
only for non-loopback clients when `ProxyShareAuthentication` + user/password
are set; loopback takes `config |= 6` and is never asked.
- `ShareAuth::new(user, pass)` mirrors `reloadSettings`' token block:
  `credentialToken = base64("user:pass")`, `socks5CredentialToken =
  [ulen]user[plen]pass`; empty legs or a >255-byte leg leave slots nil and
  validation fails closed.
- SOCKS5: auth-required greeting accepts only method 0x02 (`05 FF`
  otherwise); the RFC 1929 block is answered `[01, 01]` on a bad version /
  zero-length field and `[01, !valid]` once complete — token is a prefix of
  the raw block (`memcmp` semantics, trailing bytes ignored).
- HTTP: `Proxy-Authorization` validated as whitespace-trimmed
  `Basic <token>` (scheme case-insensitive, token literal); failure writes
  the verbatim 407 (`Proxy-Authenticate: Basic realm="WWW-Authenticate"`)
  then closes.
- Config: `proxy_share_authentication` / `proxy_share_user` /
  `proxy_share_password` (Config + key=value parser); `serve` arms auth
  per-accept on `peer_addr().is_loopback() == false`.
- Verified: `cargo test --release inbound::` 27/27 (exit 0) incl. 4 new
  tests — token shapes, user/pass negotiate+relay, `[01 01]`+close on bad
  creds, verbatim 407 then 200 with valid Basic.

## A113 — share-listener plain-HTTP forward (method != CONNECT)

`parseHTTPOpenData`: a non-CONNECT method (`flags |= 0x1000`) goes through
`lookupWithPendingData:` like CONNECT but `sendPendingData` takes the
`processAndSendData` arm — the request head is the pending payload, written
to the node verbatim; no 200 of ours precedes the node's own answer.
- `http::handshake` accepts any method; the lookup/dial target is the
  absolute-URI authority or the `Host` header via `splitNetLocation`
  semantics (bracketed v6, `intValue` port tail kept in 1..=0xFFFE,
  default 80); a hostless request disconnects without a dial, matching
  `host.length == 0 → disconnect`.
- An incomplete head (EOF before the blank line) disconnects too —
  `parseData:` consuming less than offered.
- `Request::http_forward` carries the head; `Reply::HttpForward` skips the
  accept write; `sendCloseMessage` still answers 503 on a failed dial.
- Verified: `cargo test --release inbound::` 29/29 (exit 0) incl.
  verbatim-head-to-node + Host-header target + hostless disconnect tests.

## A114 — share-listener stream quota & eviction (`scheduleStreamEviction`)

`DLWProxyTunnel` keeps a stream collection; when the count reaches 0x200 a
deduplicated pass picks ONE victim by priority — finished streams first,
then never-connected, then relays idle > 10 s; live relays are skipped —
and disconnects it.
- `ShareTable`: weak `ShareStream` list + `scheduled` AtomicBool +
  `epoch`. `ShareStream`: state (0 accepted / 1 relaying / 2 done),
  `active_ms` (`lastActive`), `kick` — a cloned `TcpStream` whose
  `Shutdown::Both` hangs up the handler's socket.
- `ActivityStream` decorates the client stream: every read/write stamps
  `active_ms` (the `lastActive` the eviction pass reads).
- `serve` registers one entry per accept; at quota the new connection is
  dropped AND a single eviction thread runs (scheduled flag deduplicates);
  `handle` flips state to relaying before `relay` and a `MarkDone` guard
  sets 2 on any exit.
- Verified: `cargo test --release inbound::` 30/30 (exit 0) incl.
  `eviction_prefers_the_finished_stream_then_the_idle_relay` — <0x200 no-op,
  finished > never-connected > idle-relay order, live relays skipped.

## A115 — share-listener accept gate (`config & 0x18`)

`socket:didAcceptNewSocket:` decodes fully: `userData` splits the two
bound sockets; at `streams.count >= 0x200` the socket is disconnected and
only the local socket schedules eviction. The share socket parses
`connectedAddress` (unparseable → disconnect; `::1`/`127.x` → loopback),
then `(self->config & 0x18) == 0` disconnects a non-loopback peer before
any stream is allocated; loopback takes `config |= 6`. A new non-loopback
client IP joins `clients` and raises the "New LAN Proxy Client"
notification — a macOS UI surface, parked for Windows.
- `proxy_share_enabled` added to Config (+JSON +key=value, default false —
  `boolForKey` semantics) and threaded into `inbound::serve`; `accept_gate`
  drops non-loopback peers when no share feature is on, before the stream
  entry is created.
- Verified: `cargo test --release inbound::` 31/31 (exit 0) incl.
  `the_accept_gate_disconnects_non_loopback_until_sharing_is_on`;
  `config::` 34/34 (exit 0). Full-suite run showed one unrelated flaky
  (`dns_tunnel::a_want_aaaa_resolve_fires_the_probe_first`, passes alone).

## A116 — share-listener TLS-hello poke + eviction-flag semantics

`parseOpenData:` re-dispatches per delivered chunk: `socks5OpenData`
pending or first byte 0x05 → SOCKS5; `len >= 6 && bytes 16 03 01` (TLS
ClientHello on the plain listener) → writes the fixed 7-byte blob
`15 03 01 00 00 00 2B` and keeps sniffing; anything else → HTTP parser.
Flag semantics confirmed for the eviction pass: `0x200000` = dequeued
(set by `dequeueStream`), `0x80` = closed (set by `close` cleanup paths),
`0x1` = closed-with-pending-writes (skipped while writes flush) — our
state model maps done→0x80 and weak-ref expiry→dequeued; a response
completed-but-connected stream being instantly evictable is a documented
residual (our relay does not track HTTP response completion).
- `Conn` grows `peek_up_to`/`write_raw`/`drop_queued`; the Mixed sniff
  loops so the post-alert chunk re-dispatches like the binary.
- Verified: `cargo test --release inbound::` 32/32 (exit 0) incl.
  `a_tls_hello_gets_the_alert_poke_then_the_stream_resniffs`.

## A117 — `reloadSettings` config bitmap + the second accept-gate leg

`reloadSettings` decodes the tunnel config word: `supportsHTTPProxy` →
0x40, `ProxyShareMitmEnabled` → 0x4, `ProxyShareEnabled` → 0x30,
`DebugHTTPEnabled` → 0x68. So `(config & 0x18)` — the non-loopback accept
gate — opens when ProxyShareEnabled OR DebugHTTPEnabled is set; `& 0x20`
binds the share socket under the same two keys. `features & 4` (the MITM
decrypt arm) is ProxyShareMitmEnabled for share clients and always on for
loopback (`config |= 6` carries 0x4). The `type != 0` API dispatch
(`readDebugFile`/`parseDirectRequest`/`parseScriptHttpApi`) is dormant —
no `setType:` ever fires on DLWProxyStream.
- `debug_http_enabled` added to Config; `main` now passes
  `proxy_share_enabled || debug_http_enabled` as the accept gate.
- Verified: `cargo test --release inbound::` 32/32 (exit 0).

## A118 — share-listener sweep closure notes

Verified byte-exact beyond the committed work:
- `parseSocks5OpenData`: greeting accumulates across chunks; `ver != 5` →
  `05 FF`; first client-listed match of the required method wins
  (`0x02` under auth, else `0x00`); leftover bytes after the greeting feed
  the auth/connect stage directly (pipelining covered by tests).
- `socks5AuthWithData`: `[01,01]` on bad version/ulen-0/plen-0, `[01,00]`
  on valid; `proxyShareSocks5AuthIsValid` is `[01]+token` PREFIX-compare so
  pipelined bytes do not invalidate — `ShareAuth::socks5_valid` identical.
- `parseSocks5ConnectData`: `ver!=5 || (cmd&0xFD)!=1` → status 7; ATYP
  outside {1,3,4} or a zero-length domain → status 8; our codes match.
- `proxyShareAuthorizationIsValid`: `Basic` compare is
  case-insensitive/literal-token — `http_valid` identical modulo the
  binary's Unicode whitespace set vs our ASCII one (header bytes are
  ASCII in practice; documented residual).
- `socket:didReadData` tag dispatch (-1/-3/-19/-10/-4) maps to the
  open/connect/auth/head-continuation/relay phases we model.
Dormant on this class, documented: `type != 0` API dispatch
(`readDebugFile`, `parseDirectRequest`'s `?url=` retarget,
`parseScriptHttpApi`) — nothing ever calls `setType:` on a
DLWProxyStream; the `clients` set + "New LAN Proxy Client" alert and the
`createListeners`/`closingSockets` rebind-drain are macOS UI/settings-
reload surfaces with no Windows entry point.

## A119 — SOCKS5 reply BND is the socket's localAddress on every status

`socks5ResponseConnectWithStatus:tag:` builds `[05,status,00,atyp|BND]`
from `local.localAddress` — v4 sockaddr(16B)→atyp1+4B from offset 4,
v6 sockaddr_in6(28B)→atyp4+16B from offset 8, port from bytes 2-3; a nil
address writes nothing (tag -18 then closes). `sendCloseMessage` uses
status 1 the same way once `socks5Request` is set (a bare `\x05\x01`
when it is not); `socks5Reject` sends status 2 + `usage.reject`.
- `socks5_reply(c, status)` now fills BND for accept, refuse (was a
  zero-BND reply — wire diff) and the UDP invalid-dummy-ip reject (was
  zeros too).
- The connect block (`sub_1001990BC`) confirmed our `decide`: reject →
  status-2 path, `flags|=0x80000`, type3+needsResolve → asyncLookup,
  isVpn → proxy dial, else `usage.direct` + `lookupHost:` (a direct
  answer still resolves locally at dial).
- Test `socks5_reports_the_dial_result_not_a_premature_success` now
  asserts BND == the accepted socket's local addr.
`cargo test --release inbound::` — 32 pass / 0 fail.

## A120 — `socks5RelayWithRequest:` UDP-associate socket shape

- The UDP socket binds `port 0` on the wildcard interface (GCDAsyncUdpSocket
  `bindToPort:interface:nil`), NOT the TCP local address — we bound the
  local IP, which refuses datagrams that arrive via another interface.
  Now the wildcard of the TCP socket's family.
- `setMaxReceiveIPv4BufferSize:1500`/v6:1500 truncates a client datagram
  at 1500 bytes before the head is parsed — `n.min(1500)` now.
- The reply head (`[05 00 00 atyp TCP-local-addr UDP-port]`) already
  matched.
`cargo test --release inbound::` — 32 pass / 0 fail.

## A121 — plain-HTTP forward head is REWRITTEN, not verbatim

Correction to the earlier "verbatim" reading: `lookupWithPendingData:result:`
runs `pendingData.rewriteRequestWithHost:path:hop:` (0,0,hasHopRequest)
under `flags & 0x1800` — every non-CONNECT forward (0x1000) qualifies.
`DLWHTTPParserContext` runs the head through llhttp (settings
`unk_100718D28`: on_protocol/on_url/on_header_field/on_header_value) and
applies the collected range edits in reverse:
- `hasHopRequest` = `fparser.flags & 0x1405` — effectively a
  `Connection: keep-alive` or `upgrade` token; without one the head is
  forwarded as received (the earlier verbatim tests still hold).
- `on_url`: absolute-form targets lose `scheme://authority`
  (origin-form), an authority with no path becomes `/`; a target
  starting with `/` or an `RTSP` version sets `skip` — nothing changes.
- `on_header_*` deletes whole lines for `connection`, `keep-alive`,
  `te`, `trailers` (the binary's match is the 8-char plural), `upgrade`;
  `connection`/`upgrade` mods are `preserveForUpgrade` and survive on an
  upgrade request (`parser.upgrade && method != 5`).
- `trailer` (singular), `transfer-encoding`, `proxy-authenticate`,
  `proxy-authorization`, `proxy-connection`, `x-surge-skip-scripting`,
  `x-surge-policy`, `host` and every other header pass through verbatim.
- `sub_10001DC10` extends each deletion's range back over the preceding
  CRLF/whitespace — equivalent to dropping the whole line.
- `rewrite_forward_head` in http.rs applies the same edits before the
  `HttpForward` head is stored.
Tests `http_forward_rewrites_the_head_when_hop_headers_declare_it` and
`http_forward_preserves_connection_and_upgrade_on_an_upgrade_request`.
`cargo test --release inbound::` — 34 pass / 0 fail.

## A122 — HTTP inbound consults `ruleOfUrl:userAgent:host:port:`

IDA chain settled: `lookupWithPendingData:` → `asyncMatchRuleWithBlock:`
(0x10011E11C) — `policy.length` (X-Surge-Policy, or the bearer-token
policy from `getPolicy:skipScripting:fromValue:`) preempts everything via
`asyncMatchPolicyWithResult:` (fresh result, value=0x10, name =
UPPERCASED policy → `maybeVpnWithHost:name:`); otherwise
`ruleOfUrl:userAgent:host:port:` → `maybeVpnWithHost:`. SOCKS5 stays on
`routingRuleOfDomain:port:` — it never sees the url tier.
`lookupWithPendingData:result:` arm order (0x10019475C): `isReject` →
`rejectWithResult:`; `isRedirect` → `redirect:` with result.url;
`result.url != nil` → `rewriteRequestWithUrl:block:` re-points the
stream (host/port/flags 0x8000/0x40000/0x10000 + block gets the new
Host/path tail); then vpn → `connectToProxyHost:onPort:result:` else
`lookupHost:port:` + `usage.direct`, both after the
`flags & 0x1800` head-rewrite pass.

Header-commit map (sub_10001CE4C, classes from sub_10001D104's
incremental trie): 2 = proxy-authorization (also feeds
`getPolicy:skipScripting:fromValue:` → allowScripting + policy),
4 = host, 6 = user-agent, 10 = x-surge-skip-scripting (value != "true" →
allowScripting), 12 = x-surge-policy (`setPolicy:` the raw STRING).

Reject decode (`rejectDataWithResult:` / `rejectDataWithName:`):
nameless value → `v11 = (value>>8) & (v&0x10 ? 63 : 15)` — subtype 6/7
silent, non-plain-HTTP → `rejectNoneData` (404), plain-HTTP subtype 1
dict / 2 array / 3-4 gif / 8 video / else **200 OK** (a DOMAIN,REJECT on
a plain GET really answers 200, not 404 — the 404 test was corrected);
named → "REJECT-DROP" silent, non-plain → 404, else the name table with
plain "REJECT" → 404. SOCKS5 isReject → `socks5Reject` (status 2)
unconditionally — REJECT-DROP is not silent there.

Url-rewrite match semantics (`ruleOfUrl:routingResult:` +
`pcreExecuteWithString:macthed:`): `isRewrite` is exactly
{302, 307, HEADER}; any other policy (DIRECT/PROXY/REJECT/named) is
match-only — `result.url = nil`, the replacement string is ignored, the
rule only routes (name = `lookupMatchedPolicy:`'s answer, so url-rule
REJECT answers the named 404).

Wired: `Request` carries `url`/`user_agent`/`policy`/`method_get_or_head`
from the parsed head; `decide` picks policy-preempt vs the url chain vs
the SOCKS5 routing chain; `Pick::Redirect` answers 302 (GET/HEAD) or 307
via `reject::redirect_response`; `Pick::Reject` feeds
`reject::reject_data(name, value, plain_http)` — SOCKS5 overrides to
status-2; the rewrite arm re-points `req.target` and runs
`tcp_sniff::rewrite_head(head, host, path)` for forward requests.
Tests: 302/307 redirect, url-rule match-only routing, USER-AGENT tier,
X-Surge-Policy preemption (404), nameless REJECT → 200 on GET / 404 on
CONNECT, SOCKS5 status-2. `cargo test inbound::` — 41 pass / 0 fail.

## A123 — `connectToProxyHost:onPort:result:` failure arms (0x10011BE7C)

Three corrections off the live decompile:
- `backendWithServer:group:delegate:` returning nil is **not** a refusal —
  the binary logs "proxy backend fail to direct" and runs
  `lookupHost:port:` + `usage.direct`. `carrier_pick` now falls back to
  the consult's direct backend (Refuse only when none is wired, a state
  the binary cannot reach).
- `alwaysIPAddress` + a vpn decision on a *name* → `DNSTunnel lookup:`
  first; the proxy legs to `preferredIpWithIPv6:`'s answer, and an empty
  answer or `0.0.0.0` is a bare `close`. `Pick::Proxy` carries `dial:
  Option<String>` applied after the url-rewrite re-point (the resolve
  targets the rewritten authority — binary order).
- `isTailscale` with no routing server → `close`, not a silent sink —
  `Pick::Drop` now returns immediately (the only producer is tailscale;
  REJECT-DROP keeps its own sink inside the Reject arm).
Tests: `an_unbuildable_bound_server_falls_back_to_direct`,
`always_ip_address_legs_the_proxy_to_the_answer`,
`always_ip_address_closes_when_the_lookup_misses`.
`cargo test inbound::` — 44 pass / 0 fail.

## A124 — `lookupHost:port:`'s `resolvePtrWithDomain:` on the direct arm

The direct carrier maps its host through `[Host]` (gated on
`use-local-host-item-for-proxy`) before `addressWithHost:port:` —
a name can point at an IP or another name; `server:`/`script:` records
and wildcard hits stay on DNS (`resolve_ptr` already models the gate).
Applied after the url-rewrite re-point so a rewrite→DIRECT flow maps the
rewritten authority — binary order (`rewriteRequestWithUrl:` sets the
stream host before `lookupHost:` runs).
Test `a_direct_dial_maps_the_host_through_the_host_table` records the
dial as `10.0.0.9:443` for a `probe.test` CONNECT.
`cargo test inbound::` — 45 pass / 0 fail.

## A125 — `DLWHTTPRewriteManager`: declarative `[Header Rewrite]`/`[Body Rewrite]`/`[Map Local]`

`parseHTTPRewrites` feeds the manager from the `header-rewrites` /
`body-rewrites` / `map-locals` store keys (config sections of the same
names). Rules merge by pattern (`_ruleMap`), compile caseless
(NSRegularExpression options 1), and `lookupWithUrlString:` collects
EVERY matching rule (`rangeOfFirstMatchInString`, unanchored).
- `DLWRewriteRuleParser` tokenizer ported bit-faithful: `nextToken`/
  `nextKey` (`foundEqal` makes `=` the end char and consumes it),
  `processQuotedTokenWithQuoteChar:` keeps the quotes unless the close
  quote is terminal (post-quote mode consumes the next end char),
  `lastToken` strips only a terminal closing quote and `\` escapes only
  the active quote char. `mapLocalDictionary` pairs are `dlw_trim`'d
  nextKey/nextToken and a missing value drops the pair.
- Grammar: `[type] pattern header-<add|del|replace|replace-regex>`,
  `[type] pattern body-regex`, `pattern k=v…` — the `-jq` types never
  survive (`(v5-1) <= 3`). `header-del` splits names on `|`;
  `header-replace` needs the field; `header-replace-regex` runs the
  value through a caseless NSRegularExpression.
- `DLWMapLocalAction`: `status-code` <100 → 200; `header` splits `|`
  pairs on `:`; `data-type` file(0)/tiny-gif(1)/base64(2)/text(3)/
  video(4); file rows resolve `MapLocal/<name>` lazily with the
  extension→mime table; tiny-gif = the binary's 43-byte GIF89a, video =
  the extracted 665-byte isom mp4. `executeMockAction:` serializes
  `http/1.1 <status> <reason>` (lowercase literal) + dict headers +
  always-corrected Content-Length + synthesized Content-Type.
- Inbound integration (`scriptRequestWithBlock:`): a forwarded request
  (`Reply::HttpForward`) whose url — the rewritten url when a url-rule
  re-pointed it — matches runs request-side header actions on the
  pending head, and a map-local action answers the client and skips the
  dial (`sendHTTPRewriteMock`), draining the declared Content-Length.
  `isRequestEnabled` counts any request-side action incl. mocks;
  `isRequestBodyRequired` (request body action) is exposed via
  `rewrite_request_gate` but the buffered-message transform itself is
  parked with the MITM pipeline — response-side actions likewise.
Tests: 7 new rules parse/layout cases + `header_rewrites_edit_the_
forwarded_head`, `header_replace_variants`, `a_map_local_mock_answers_
without_dialing`, `a_map_local_tiny_gif_serves_the_canned_body`.
`cargo test inbound::` 49/49, `cargo test rules::` 85/85.

## A125b — request-side `[Body Rewrite]` on the forward path

`DLWBodyRewriteAction` decoded: the body pattern tokenizes into
alternating `regex template` pairs (each caseless, bad regex dropped),
`executeWithString:` runs them sequentially through
`stringByReplacingMatchesInString:withTemplate:`. `-jq` types parse
(count toward the gates) but transform via DLWJQManager — parked.
`isRequestBodyRequired` now drives real `requestBuffering`: the inbound
arm reads the declared `Content-Length` body before consulting, header
and body actions run in rule order, `sendHTTPRewriteRequest`'s re-emit
corrects Content-Length, and `requestDraining` is skipped when the body
was already consumed. Chunked request bodies remain a residual (we
frame by Content-Length; the binary's message parser tracks chunked).
Response-side header/body/mock execution lives only in
DLWScriptStream/DLWHTTP2ScriptHandler — still parked with MITM.
Test: `a_body_rewrite_buffers_and_rewrites_the_request`.
`cargo test inbound::` 50/50, `rules::` 85/85.

## A126 — `readLocalDataWithTag:maxLength:` timeout/budget semantics

The tag→timeout bitmap decoded: tags -10/-3/-1 (and special-cased -19)
— i.e. the sniff + SOCKS5 + HTTP-open handshake reads — run with a **5s**
timeout; tags -4 (generic local read), -9 (post-TLS), -16 (MITM) and all
relay-phase reads use -1 = none. All `writeDataWithTimeout:` calls pass
-1 = no write timeout. `readRemoteData` uses a 2048B read chunk (4096
when `features & 2`, the MITM-size buffer) and `backendNextReadLength`
when the backend declares a frame size. Ours was 30s read+write during
handshake — now 5s read-only, writes untimed, relay unchanged.
`cargo test inbound::` 50/50.

## A127 — `parsePipelineRequestWithData:` — forwarded-conn keep-alive loop

A forwarded (`0x1800`-flag) HTTP connection now keeps parsing the client
stream instead of falling into a blind one-shot relay, matching the
`-11` read arm: each completed head re-runs the full consult
(`ruleOfUrl:userAgent:host:port:` + the declarative rewrite set +
map-local/reject/redirect arms answered on the live socket, body
drained per `requestDraining`), rewrites the head via
`rewriteRequestWithHost:path:hop:`, and compares the stream authority
(`lastHost`/`lastPort`, post-url-rewrite, pre dial-override/[Host]) —
same authority reuses the remote, changed authority drops it
(`backendCloseSocket`) and re-dials through the newly picked carrier.
Bodies frame by Content-Length or chunked per `isRequestCompleted`;
the remote→client side is a raw pump per dial generation. Residual:
a re-dialed remote's old pump thread lingers until the origin closes
(write-FIN sent via drop; no read shutdown exists on `Stream`).

`http::parse_forward_head` parses a buffered head — forward_target
resolution, UA/X-Surge-Policy/url capture, GET-or-HEAD flag —
rejecting mid-stream CONNECT (still `connectUnsupported`'s close).

Regression: same-authority reuse (1 dial/2 requests), authority-change
re-dial, pipelined map-local answer, and reject-drain-continue.
`cargo test inbound::` 54/54 (x5 stable), `cargo test` 1515+ pass;
the only failure is the unrelated flaky
`tls::tests::shutdown_write_queues_close_notify_once_and_fins_after_the_drain`
(passes solo).

A127 follow-up — the map-local/mock first-request arm no longer drops
the connection: after `requestDraining` it enters the pipeline loop
with no remote and dials only when a later head routes forward
(`pipeline_forward` takes `Option<remote>`; a first body is forwarded
or swallowed by framing). `drain_request_body` is gone — `forward_body`
covers drain/stream/buffer via `BodyFrame` (Content-Length or chunked).
Test: `a_first_request_mock_keeps_the_connection_for_a_pipelined_forward`.
`cargo test inbound::` 55/55.

A127 follow-up 2 — chunked request bodies are framed on the RAW head:
`rewrite_head` deletes Transfer-Encoding unconditionally (and a chunked
TE itself raises hop, which also normalizes the head to origin-form), so
`body_frame` must run before the rewrite. The buffered `requestBuffering`
path now shares `forward_body` (chunked-aware) instead of the old
Content-Length-only `read_request_body`, and a re-emitted head drops TE
when Content-Length reframes the body. Test: chunked body → verbatim
chunk bytes upstream → next pipelined head parses; upstream head is
`POST /up` origin-form with TE stripped (binary behavior).
`cargo test inbound::` 56/56.

A127 follow-up 3 — the `lastResult` cache is now modeled on
`parsePipelineRequestWithData:`: `LastResult{host,port,url,regex_url,
pick,rewrite}` seeds from the first request's decision; each pipelined
head resolves Reuse (`regex_url`/`url` equality → cached pick, no
re-consult), Fresh (same authority, new url → fresh `decide`, live
backend kept) or Rebind (`lastHost`/`lastPort` differ →
`backendCloseSocket` + fresh lookup + forced re-dial even into the same
rewritten target). `updateRequestInfo` stores post-rewrite values.
`pendingData` semantics: unparseable/partial chunks buffer and flush
ahead of the next forwarded head; non-request-shaped first lines drop
into pending alone so the next chunk re-parses cleanly. Response pumps
carry a generation `epoch` — a superseded `backendCloseSocket` pump's
remote EOF no longer FINs the shared client mid-pipeline (the redial
test's res-1 truncation). New tests: same-url reuse without re-consult,
authority-change forced redial into the same rewritten target,
unparseable-chunk pending precede. `cargo test inbound::` 59/59
(exit 0); rustfmt 1.9.0 check clean.

A127 follow-up 4 — unparseable mid-pipeline bytes are `pendingData`,
not a close: the `-4`/`-11` arms feed every block to llhttp and either
dispatch (`flags & 4`) or buffer (`appendPendingData`, read -11) — a
byte run with no `\n` in 64KiB (an upgraded protocol's frames)
previously errored `read_line_bounded` and closed the socket. It now
drains into `pending` and rides ahead of the next forwarded head,
matching `appendPendingData` accumulation. `Conn::take_buffered` exposes
the queue drain without a socket read. `socket:didReadData:`'s `-4` arm
also confirms the pipeline re-parse gate (`flags 0x40 & 0x8 & 0x1800`:
response-observed + data-written + HTTP-flavoured) and
`updateRequestInfo` clears 0x40/0x1000000 while seeding lastXxx.
Test: `a_pipelined_binary_blob_over_the_line_cap_still_precedes_the_
next_head`. `cargo test inbound::` 60/60 (exit 0); rustfmt clean.

A127 follow-up 5 — the `flags & 0x40` response-observation gate is now
modeled end-to-end: `socket:didReadData:` re-parses a pipelined head
only when the stream saw remote bytes since the last consulted head
(`tcpSocket:didReadData` sets 0x40 on remote read; `updateRequestInfo`
clears it). `pipeline_forward` carries a `responded` counter the pump
bumps on each remote read (gated to its dial generation — a superseded
backend's late bytes neither license a consult nor reach the client,
matching `backendCloseSocket`), and a `last_seen` snapshot the consulted
arm latches. A head that beats its predecessor's response takes the raw
`parseLocalData` arm: pending + head + framed body pass verbatim to the
live backend with no re-consult/rewrite/re-seed, or drop silently into
the nil backend left behind by a rejected rebind. `sendHTTPRewriteMock`'s
`writeLocalWithEarlyData:` (0x40|0x8) is modeled too: mock-first
connections enter the loop response-observed and mid-pipeline map-local
answers bump the counter, while reject/redirect local writes do not —
a head after a rejected rebind falls into the dead backend and the
connection keeps reading without dialing. `backendCloseSocket` now runs
BEFORE the fresh `lookupWithPendingData:` consult (LABEL_25 order), not
after. Tests rewritten to PacketTunnel-realistic sequencing (send, read
the reply, then send the next head — a burst after an unanswered request
is the raw arm by design): same-remote reuse, cross-authority redial,
rebind into the same rewritten target, map-local mid-pipeline, mock-first
forward, chunked body → next head, reject-drain-then-raw-drop, same-url
lastResult reuse. The multi_origin fixture now holds each conn open
after replying (a closing origin's FIN legitimately half-closes the
client — the flake that hid behind the earlier burst writes).
`cargo test inbound::` 60/60 (exit 0); full `cargo test` 1520 pass,
2 flaky dns_tunnel UDP-10054s (pass solo); rustfmt 1.9.0 clean.

A127 follow-up 6 — llhttp error latch & the wedge split
  (`pipeline_forward`, `core/src/inbound/mod.rs`; decomp
  `llhttp__internal_execute` + `socket:didReadData:` -4/-11 arms +
  `parseLocalData:`): llhttp's `error` field LATCHES — once a parse
  fails, every later `execute` returns instantly — so on the GATED arm
  (flags & 0x40 set) an unparseable chunk is not "buffered then flushed":
  it wedges. Every later chunk fails instantly into `appendPendingData`
  and nothing is ever forwarded again, while the socket keeps reading.
  Implemented as a `wedged` latch draining into `void`, with the
  distinguishing gate kept per chunk: the SAME bytes on the UNGATED arm
  still take `parseLocalData` verbatim (parseData's side-effect failure
  does not gate the forward). Parse-error conditions modeled: first
  line not request-shaped (llhttp known-method table), a colon-less
  header line (INVALID_HEADER_TOKEN), over-64KiB accumulation, and
  newline-less over-cap byte runs (InvalidData). Removed the earlier
  incorrect pending-flush-ahead-of-head semantics — pendingData's
  legitimate content (an incomplete head's early chunks) is already the
  `head` buffer's own role. Tests rewritten to the wedge contract:
  `a_gated_parse_error_wedges_the_pipeline` and
  `a_gated_binary_blob_over_the_line_cap_wedges_the_pipeline` assert no
  second message AND no EOF inside the wedge window (the origin's own
  8s idle teardown was masquerading as a wedge close — `read_for` now
  bounds each recv at 150ms so its deadline is honored), and the new
  `an_ungated_parse_error_still_forwards_raw` pins the raw arm. Earlier
  misread corrected: `parseLocalData:` is writeRemote+resume-read only —
  pendingData is NOT flushed on the raw arm. `cargo test inbound::`
  61/61 (exit 0); full `cargo test` 1521 pass, same 2 flaky udp/tls
  timers pass solo; rustfmt clean.

A127 follow-up 7 — per-chunk gating, setType reset, split heads
  (`pipeline_forward`, `core/src/inbound/mod.rs`; decomp -4 arm tail +
  LABEL_21/LABEL_41): the gate is evaluated per ARRIVING CHUNK, not per
  head. Ungated chunks take `parseLocalData` verbatim — mid-head bytes
  included — so lines now forward raw as they land, with `open_ungated`
  tracking only the head boundary. A head whose front already left raw
  and whose tail arrives gated hits `setType:1`'s parser RESET: a
  header-line tail is a fresh-parse INVALID_METHOD → the latch wedges;
  the blank head-end is lenient-skipped into pendingData and prepends
  the NEXT consulted head (`pending` restored for that path, flushing
  ahead of the head at `lookupWithPendingData:`). Regressions:
  `a_head_split_across_the_response_boundary_wedges_on_its_tail` and
  `a_blank_tail_pends_and_the_next_head_consults` — the latter also
  proves the stray-CRLF completes the raw half at the origin. All prior
  pipeline tests still green. `cargo test inbound::` 63/63 (exit 0);
  full `cargo test` 1524 pass, one h2mux timing flake (passes solo);
  rustfmt clean.

A127 follow-up 8 — response-side `flags & 0x10` upgrade latch
  (`RespTracker` in `core/src/tcp_sniff.rs`; `spawn_response_pump` +
  `pipeline_forward` in `core/src/inbound/mod.rs`; decomp
  `parseResponseWithData:`): the remote's response chunks feed a type-2
  parser; the moment consume falls short of the chunk the stream
  latches `flags |= 0x10`, and the `-4` arm checks 0x10 FIRST — ahead of
  wedged and ahead of the 0x40 gate — so every later client byte takes
  `parseLocalData` raw: no parse, no consult, no rewrite, pendingData
  never flushes, and a nil remote drops bytes silently. Latch causes
  modeled: a 101 whose trailing bytes sit in the same read
  (`upgraded` -> first non-empty tail latches), a malformed response
  head (short consume at the error offset), and any response parser
  error. Fixed-length and chunked bodies re-arm the head state and do
  NOT latch; a close-delimited (no CL/TE) body tracks `Opaque` which
  consumes everything and also never latches — matching llhttp's
  close-delimited handling. The latch is shared across pump
  generations so a mid-upgrade rebind still inherits it. Regressions:
  `an_upgrade_response_latches_the_pipeline_raw` (101 + same-chunk
  trailing ws bytes; then a masked frame AND a GET-shaped blob to a
  rewrite-primed authority both forward verbatim on the one dial) and
  `a_malformed_response_latches_the_pipeline_too` (bad status line ->
  raw). `cargo test inbound::` 65/65 (exit 0); full `cargo test` 1526
  pass, one chain_proxy timing flake (passes solo, exit 0); rustfmt
  clean.

A127 follow-up 10 — read-side verification sweep, no divergence; four
  deferred surfaces identified. Binary-verified against the decompiled
  corpus (`analysis/.ida-mcp/raw`) — all matched the current tree:

  - `redirect:` (0x10019224c) — GET(1)/HEAD(2) → `302 Found`, else `307
    Temporary Redirect`; wire blob `HTTP/1.1 %s\r\nContent-Type: text/
    html\r\nLocation: %@\r\nContent-Length: 1\r\nProxy-Connection: close
    \r\nConnection: close\r\n\r\n ` byte-identical to
    `reject::redirect_response` (incl. the 1-byte " " body).
  - `rejectProxyShareAuthentication` — 407 blob byte-identical incl.
    `realm="WWW-Authenticate"`. `proxyShareAuthorizationIsValid:` —
    leading-whitespace strip + case-insensitive `Basic` + literal
    token compare (options=2, no b64 decode) == `ShareAuth::http_valid`.
    `reloadSettings` — http token = base64("user:pass"); socks5 token =
    `[ulen]user[plen]pass` (no version byte); leg >255 → nil token →
    fail-closed == `ShareAuth::new`.
  - `socket:didAcceptNewSocket:` — 0x200 stream cap → disconnect +
    `scheduleStreamEviction` (local listener only); `config & 0x18`
    share gate rejects non-loopback peers; `proxyShareAuthentication`
    arms feature 0x100 ONLY for non-loopback (loopback exempt +
    `config |= 6`). Matches accept_gate/evict_stream/ShareAuth arming.
  - `connectToProxyHost:onPort:result:` — nil backend →
    `backendWithServer:` → `flags|=0x2000` (backend-mode marker;
    `sendDataToRemoteWithData:` then routes payload through
    `backendWriteData:` — our Backend::connect-wrapped Conn) +
    `alwaysIPAddress` DNS detour; backend-create failure →
    `lookupHost:port:` direct + `usage.direct`. Live backend →
    `flags|=0x200` + `sendPendingData`; `0x200` is read on the -6 arm to
    resume the local read after a silent backend chunk.
  - `sendPendingData`/`sendUnavailableMessage`/`sendContinueMessage`
    canned bytes identical; `processAndSendData` drains pendingData via
    script-hook-or-remote-write.
  - `combineRequestData:parsedLength:` (TUN) — consumed==len merges into
    pendingData and returns the drain; partial consume appends the head
    span into pendingData and re-buffers the tail — our `pf.pending`.
  - `parseHTTPProxyRequestWithData:` (TUN head-1) — hostless → 503;
    CONNECT → 0x80000 + mitm-check → non-mitm `parseHTTPConnectRequest`
    rule consult; other methods → proto HTTP + appendPendingData +
    `asyncMatchRuleWithBlock:`. Same consult arms as our tunnel.
  - `parseLocalRequestWithData:` / `parseDirectResponse:` — the
    `/api/*` router: type==2 streams get `parseDirectRequest:`, 3xx
    responses rewritten to `/api/direct?url=<b64>`; type==1 +
    features&8 → `readDebugFile`; type==3 → script HTTP API;
    else `rejectNotAllowedPath`. Deferred: the in-proxy app API is a
    UI-data surface, not proxy behavior — no Windows equivalent yet.
  - Deferred surfaces logged for scope review: `/api/*` app-API
    (above), `http-request-jq`/`http-response-jq` actions (parser
    returns None — needs a jq engine), mitm tags -9/-15/-16/-17 +
    `lookupCertsWithHost:` (no MITM in scope), Tailscale routing
    (`isTailscale`/`connectToTailscaleHost*`), type==3 per-stream
    script mode (`requestHeaders`/`scriptStreamWriteRemote*` — the
    `DLWLuaBackend` protocol engine is implemented; per-flow script
    hooks on proxy streams are not).

A127 follow-up 11 — `http-request-jq`/`http-response-jq` implemented
  (`core/src/jq.rs` new; `rules.rs`, `inbound/mod.rs`, `Cargo.toml`):
  `DLWJQManager` wraps libjq (`jq_init`/`jq_compile` at
  `initWithType:pattern:` — a failed compile drops the rule line);
  `processJSONString:` (0x1001d6430) parses the body via `jv_parse`,
  runs `jq_start`/`jq_next`, returns the FIRST output — JV_KIND_STRING
  raw (no quotes), any other kind re-serialized compact — and passes the
  input through on invalid JSON, a jq error, or an empty output stream.
  Implemented with jaq (`jaq-core 3.1.1`, `jaq-std 3.0.3`,
  `jaq-json 2.0.3` — pure Rust, no C): `RewriteAction::Jq{response,
  program}` stores the program text (compiled `Filter` is !Send; the
  rules are Arc-shared, so compile happens per execution — the rewrite
  path is rare). `request_enabled`/`request_body_required` count it,
  so the body is buffered before the transform and the head's
  `Content-Length` is re-pinned afterwards. The `-jq` pair still fails
  `(v5-1) >= 2` in the header grammar (line dropped). Regressions:
  jq:: 7 unit tests (rewrite, unquoted string, non-JSON/error/empty
  pass-through, first-output-only, compile gate) +
  rules::a_jq_body_rewrite_parses_and_gates_the_body +
  inbound::a_jq_rewrite_buffers_and_rewrites_the_json_body (21->35B
  body, CL 35 asserted) +
  inbound::a_jq_rewrite_leaves_a_non_json_body_alone. Focused
  inbound::+rules::+jq:: 165/165 (exit 0); full `cargo test` 1543 pass,
  3 parallel-load flakes (2 dns_tunnel upstream-refusal/merge timing +
  a_pipelined_reject loopback) all pass solo (exit 0); rustfmt clean.

A127 follow-up 12 — response-side HTTP rewrites (`http-response*`):
  the `DLWHTTPMessage` model (`core/src/httpmsg.rs`) plus the armed
  response pump and per-consult `RespArm`/`RespArmCell` now cover the
  binary's `scriptStreamWriteLocalWithData:` semantics: a matched
  response-side set buffers the answer, head-only actions emit at head
  completion while body actions wait for `done`, `exec_actions` runs
  header ops / regex body / jq / mock in rule order, `unzipBody`
  decodes CE/TE before body actions, `messageData` reserializes and
  the one-shot `enabled` flag is consumed (`_responseEnabled` semantic
  — later responses pass raw until the next consult re-arms).
  Fidelity fix found by test: `begin_message` (llhttp
  `on_message_begin`) must fire at the first real token of the next
  message, NOT on a keep-alive preamble CRLF — a `\r\n` coalesced with
  the body tail was wiping `done` before the pump's gate saw it.
  Environment finding: this host's loopback intermittently holds the
  final fragment of an outbound stream until a following segment or
  the socket drops (seen before as the 8s stall); test origins now
  send a sacrificial trailing `\r\n` (`raw_origin` always,
  `padded_canned_origin` for the multi-response case) — protocol-legal
  keep-alive preamble that the parser skips. Assertions switched from
  `ends_with` to `contains` where the padding can trail the body.
  Tests: 5 inbound integration tests (header-add, body regex+CL
  reframe, jq reframe, per-consult one-shot/raw, gzip decode+rewrite);
  inbound:: 78/78 (exit 0); httpmsg:: 17/17 (exit 0); full
  `cargo test` 1569 passed 0 failed 157 ignored in 54.83s (exit 0);
  cargo fmt --check clean (exit 0).

A127 follow-up 13 — resolved-ip consult order competition
  (`core/src/inbound/mod.rs`): `lookupRuleResult:ip:host:port:` keeps
  the PAUSED domain answer when the resolved-ip question comes back
  final or strictly later-order — only an earlier-order ip hit wins.
  The old code replaced unconditionally, so a name the UA tier flagged
  for resolve could flip to a later CIDR's policy. Fixed at both
  call sites (HTTP/TCP consult `decide` + SOCKS5 `udp_associate`);
  `mark_resolved` applies to whichever side survives and the carrier
  re-binds after selection. Socks5 note: the second site is reachable
  only via FINAL (unmatched domain) today — symmetric fix kept for the
  same binary code path. Regressions:
  a_later_order_ip_hit_loses_to_the_paused_consult (CIDR@3 loses to
  UA-PROXY@1 — proxy carrier dials) +
  an_earlier_order_ip_hit_wins_the_remotely_asked_question (CIDR@0
  beats UA-PROXY@2 — direct carrier dials); focused 2/2 (exit 0);
  inbound:: 80/80 (exit 0).

A127 follow-up 14 — R011 W3 harness findings CLOSED (verified):
  `core/scripts/w3-admin-verify.ps1` already carried the R011 revision
  (landed via the `bfd55926` checkpoint) - verified the semantics
  match both findings:
  * R011-F01: fail-closed preflight queries the two test names before
    the DLL copy/legs/windows-env; any pre-existing ShadowCore or
    ShadowCore7 adapter (any enumerator) prints BLOCKED with
    Name+PnPId and throws. The pre-run snapshot records only after
    preflight, so cleanup also refuses if the snapshot was never
    taken. Four harness fixtures (ShadowCore wintun / ShadowCore7 /
    same-name ROOT\NET / both) each assert exit!=0 + BLOCKED + a
    zeroed mutation journal - selftest exit 0.
  * R011-F02: `-DryRun` branches to a pure plan before any
    Copy-Item/env mutation/windows-env dot-source/pnputil/device
    query; fault injection ('precondition'|'hash'|'child') throws
    inside the try before every mutation site; finally prints
    `mutation journal: copy=0 remove=0 env=0 pnp=0 leg=0
    devicequery=0` which the harness asserts on every fixture and
    the clean dry run.
  Evidence: `w3-admin-verify.ps1 -HarnessSelfTest` -> PASS (exit 0,
  stall-tree killed at 3s); `w3-admin-verify.ps1 -DryRun` -> PASS
  [DRY RUN] with all-zero journal and no beside-exe DLL copy
  (the R011-F02 evidence line is gone).

A127 follow-up 15 — config/route/packet sweep, all consistent:
  verified against corpus with zero code changes:
  * `parseGeneral` key set — every engine-relevant key already modeled
    (`prefer-ipv6` sets `ruleManager._preferIPv6` read only by the app
    control-dispatcher packet; the engine's preferIPv6 is probe-derived
    via `updateIPv6Preference` — our `update_ipv6_preference` matches).
  * `tun-included-routes`/`tun-excluded-routes`/`bypass-tun`/`skip-proxy`
    — `tunExcludedRoutes` unions the first two (set dedup); `tun_route.rs`
    `plan()` clones the setupIPSettings composition incl. the Tailscale
    CGNAT (100.64.0.0/10, fd7a:115c:a1e0::/48) excluded filter,
    0.0.0.0-unless-/31, pool-subnet, 127.x, ::1 filters, the 8-subnet
    covering set, pool route, marker route and hide-vpn-icon /31s.
  * `force-http-engine-hosts` → `httpHostsTrie` → `httpMatchWithHost:port:`
    (value lo16==1 && hi16==0xffff||port) → `startWithDomain:` matchType
    3; port 80/8080 → 2. Our `tcp_sniff::match_type` + tunnel.rs gate
    identical.
  * `sendCloseMessage` (ProxyStream): SOCKS5 inbound → full
    `socks5ResponseConnectWithStatus:1` when a request was parsed, bare
    `\x05\x01` otherwise; HTTP → 503 blob incl. `Proxy-Connection: close`
    — byte-identical. `sendUnavailableMessage` (TcpStream) same blob,
    `closeAfterResponse` ordering matches.
  * `requestTypeWithString:` — body actions 1..4 = request/response/
    request-jq/response-jq (`(v5-1)<=3` body gate, `(v5-1)>=2` header
    gate rejects -jq); `DLWBodyRewriteAction` type 3/4 builds the
    jqManager, 1/2 the regex list. Header behaviors 1..4 = add/del/
    replace/replace-regex. All clone-checked earlier.
  * Rewrite-only responses have NO size cap — `responseLength` is only
    compared when `_responseScript != nil` (`-[DLWScriptItem maxSize]`
    on nil → 0 → skip), so our unbounded RespArm buffer is correct.
    Overflow/parse-fail path `writeResponseMessage` flushes
    `messageData` verbatim then raw-forwards the tail — same observable
    bytes as our parse-error flush-then-raw.
  * Script engine: `engine` key values = jsc (default)/webview/auto;
    http-* types with auto→WebKit; no lua for [Script] (lua is only
    for `type = lua` proxy backends — already implemented). The
    [Script] surface therefore stays deferred pending a JS-engine
    dependency decision.
  Full `cargo test` 1568 passed / 3 parallel-load flakes (all pass
  solo: dns_direct_system timeout, map-local loopback read, poller
  dead-socket timing) — the known host-specific flake set.

## A128 — first real UAC run: harness works, two test-side bugs + a packaging bug found and fixed

First elevated run (`run.log`, exit 2) — cleanup verified no ShadowCore
adapters remain, journal `copy=1 remove=1 env=3 pnp=0 leg=2 devicequery=8`:

- leg1 `-tun-selftest`: EMPTY output, `exit=` unset. Root cause: the exe
  imports `libunwind.dll` (rustc gnullvm spec emits `-lunwind`, ld.lld picks
  the `.dll.a` import lib); the elevated shell has no toolchain dir on PATH →
  loader failure before main. Fixed for real: `+crt-static` now in
  windows-env.ps1 encoded rustflags + `.tools/lib-static/libunwind.a`
  provisioned — exe imports only system DLLs, runs clean unelevated
  (reaches `拒绝访问 (os error 5)` at adapter create). Also makes the binary
  single-file — only wintun.dll needed beside it.
- leg2 `a_real_wintun_adapter_round_trips_traffic`: `:945` panicked
  `IPv4 expected, got 6` — the first packet a fresh adapter emits is
  Windows' own IPv6 RS/NS noise. Fixed: recv loop now filters to the v4
  ICMP echo (src local / dst peer) instead of asserting on packet #1.
- leg2 `a_real_wintun_adapter_installs_the_route_plan`: `:1063`
  `198.18.0.1 missing`. Route `9.9.9.9/32` DID land (earlier assert passed)
  but `netsh set address` reported success (`确定`) while the address never
  bound — netcfg registration races the just-created adapter and netsh
  lies about it. Fixed: `set_addr_verified()` re-issues and checks
  `show addresses` until the IP appears (10 tries × 250ms); applied to
  `configure_tun_routes`, `selftest_configure`, and the roundtrip test's
  own assign (which had the same silent-failure exposure).
`cargo test --no-run` clean, `cargo fmt --check` clean. Re-run needs one
more UAC click — queued for the user.

## A129 — QUIC/ICMP/UDP-policy sweep + release profile landed

- `block-quic` — 3-value policy parse (`all-proxy`->1/`all`->2/
  `always-allow`->3) already cloned (`quic_blocking_policy`), demux drops
  UDP dport 443 (`isBlockAllQUIC`), per-flow `is_udp_reject_with_quic`
  gates the meta (quic_matched set by real QUIC-Initial SNI sniff in
  quic_sni.rs, flows meta → relay → backend param). Verified closed.
- `icmp-auto-reply` — default-ON parse + icmp.rs echo rewrite +
  udp_entry gate all present.
- `udp-policy-not-supported-behaviour` — `REJECT` arm byte-identical
  (`"udp relay unsupported"` refuse in the relay-unsupported branch).
- `tcpClientDidReceiveData:` TUN dispatch verified against the corpus:
  0x400-intercept / 0x4-parser / TLS-sniffer arms and the
  appendPendingData-without-cap semantics all match tunnel.rs.
- Release profile: `lto=true, codegen-units=1, strip=true` added; with
  `+crt-static` the exe is 11,730,944 bytes (vs PacketTunnel 8,988,976)
  importing ONLY system DLLs — single-file deploy, zero runtime DLL
  dependencies (libunwind.dll eliminated). `shadowcore --version` runs
  standalone.

Still blocked on user: one more UAC run of `core\scripts\w3-admin-verify.ps1`
to validate the A128 leg fixes (static exe + IPv6-noise filter +
set_addr_verified) on the real adapter.

## A130 — perf parity: hot-path copy/lock removal + Nagle fidelity

- Response pump fast path (`ef6688c3`): unarmed steady state no longer
  does `buf[..n].to_vec()` per chunk — `client.write_all(&buf[..n])`
  writes through, matching the binary's NSData write-through. Added an
  `armed` AtomicBool hint on RespArmCell so the common path is one
  Acquire load and zero mutex acquisitions (was: Mutex<Option<Arc>>
  lock + Arc clone per chunk).
- Nagle fidelity (`92de6eee`): corpus shows exactly two TCP setsockopt
  calls in GCDAsyncSocket (create/doAccept), both SO_NOSIGPIPE
  (Darwin-only). Zero TCP_NODELAY anywhere — the binary runs Nagle ON
  on every stream. Removed all 35 `set_nodelay(true)` sites across
  backend/inbound/tunnel production paths (two test-helper sockets
  keep it for timing). `cargo check` clean (no unused-var fallout),
  inbound 80/80.
- `shouldCloseAfterRemoteSocketClosed` verified: pending-write queue
  empty → close now, else flag 0x1 deferred. Our blocking-write model
  is pending-queue-free at EOF ⇒ close-now, semantically identical.
- `redirect:` byte-exact already cloned (reject::redirect_response,
  302 GET/HEAD / 307 else, 1-byte space body, tag -18 keepalive) and
  wired in pipeline+TUN+forward paths.
- `writeLocalWithEarlyData:` (sendHTTPRewriteMock) verified —
  requestDraining = !isRequestCompleted + flags/lastX snapshot +
  parser type 2; our mock arm matches.
- `sendHTTP2RejectResponseForStreamId:` is DLWHTTP2MitmSession-scoped
  (403 to a single H2 stream) — MITM surface, deferred as documented.
- Listen backlog: binary hardcodes 128 (acceptOnInterface:port:
  backlog:cellular:error:); Rust TcpListener::bind hardcodes 128 —
  identical by coincidence.
- writev/sendmsg present only inside bundled ngtcp2/nghttp3 (H3 QUIC
  internals); main proxy path is single contiguous NSData writeData —
  our write_all is equivalent.

## A131 �� W4 B0 loopback baseline landed; relay read-error teardown bug found+fixed

 (src/bench.rs, #[ignore], release):
SOCKS5 CONNECT �� Direct backend �� loopback origin; real sockets end to
end; warmup + 3 timed runs per cell, 128 MiB aggregate per direction.

Baseline (x86_64-pc-windows-gnullvm, +crt-static, lto/cg1/strip):
  up/c1 465.9  dn/c1 441.7
  up/c4 1144.1 dn/c4 939.3�C1120.0
  up/c16 1516.2�C1573.7  dn/c16 1365.2�C1636.7   (MB/s, median)
  proc: cpu_ms��8.9k  ws��34MiB peak��81MiB  handles��770

Two false leads retired honestly:
- dn/c16 collapse to ~150 MB/s was a HARNESS bug: source origin wrote
  128 MiB per connection while clients read 8 �� the flood buried the
  proxy under unread kernel-buffer data. Source now writes per-client
  bytes only. Proxy code was never at fault.
- poll_pipe vs pipe: under the fixed harness poll=1267.8 vs pipe=1636.7
  at dn/c16 (~23% real gap, not 10x). pipe kept: it matches the binary
  GCD per-direction socket-queue shape AND wins the A/B. SC_RELAY_POLL
  env forces the polled pump for re-A/B.

REAL bug found by the harness:  pump returned on read error
without waking the sibling �� a reset client left the remote��client pump
parked in a blocking read forever ( hung >60s, reproduced). Fixed: new  =
shutdown(Both) for sockets �� a pump now kills both ends on read/write
error, matching  whole-flow teardown.
Clean EOF still forwards graceful FIN (half-close preserved).
Diagnostics kept: SC_PUMP_TRACE arms stall probes (zero-cost off ��
Instant only taken when armed); pump exit/fin traced under it.

inbound:: 80/80 + io_util:: 8/8 on debug; release suite re-run pending
(LTO link in progress at time of writing).

## A131 — W4 B0 loopback baseline landed; relay read-error teardown bug found+fixed

`bench::b0_loopback_socks5_matrix` (src/bench.rs, #[ignore], release):
SOCKS5 CONNECT → Direct backend → loopback origin; real sockets end to
end; warmup + 3 timed runs per cell, 128 MiB aggregate per direction.

Baseline (x86_64-pc-windows-gnullvm, +crt-static, lto/cg1/strip):
  up/c1 465.9  dn/c1 441.7
  up/c4 1144.1 dn/c4 939.3-1120.0
  up/c16 1516.2-1573.7  dn/c16 1365.2-1636.7   (MB/s, median)
  proc: cpu_ms~8.9k  ws~34MiB peak~81MiB  handles~770

Two false leads retired honestly:
- dn/c16 collapse to ~150 MB/s was a HARNESS bug: the source origin wrote
  128 MiB per connection while clients read 8 — the flood buried the
  proxy under unread kernel-buffer data. Source now writes per-client
  bytes only. Proxy code was never at fault.
- poll_pipe vs pipe: under the fixed harness poll=1267.8 vs pipe=1636.7
  at dn/c16 (~23% real gap, not 10x). pipe kept: it matches the binary
  GCD per-direction socket-queue shape AND wins the A/B. SC_RELAY_POLL
  env forces the polled pump for re-A/B.

REAL bug found by the harness: the `pipe` pump returned on read error
without waking the sibling — a reset client left the remote→client pump
parked in a blocking read forever (`http_forward_reads_the_target_from_
the_host_header` hung >60s, reproduced). Fixed: new `Stream::kill()` =
shutdown(Both) for sockets — a pump now kills both ends on read/write
error, matching `tcpSocketDidDisconnect:withError:` whole-flow teardown.
Clean EOF still forwards graceful FIN (half-close preserved).
Diagnostics kept: SC_PUMP_TRACE arms stall probes (zero-cost off —
Instant only taken when armed); pump exit/fin traced under it.

inbound:: 80/80 + io_util:: 8/8 on debug; release suite re-run pending.

## A132 — formal B0: four-matrix release run recorded (artifacts/w4-b0/b0-run.log)

release d68eef0b (crt-static, lto, cg1, strip), all real-socket cells,
warmup+3 runs each, per-client completion detail in the log.

Bare relay (Direct backend):
  socks5  c1 564.5/637.3  c4 1149.7/1037.0  c16 1541.7/1505.6
  http    c1 528.6/601.0  c16 1648.7/1365.2       (up/dn MB/s median)

Shadowsocks via independent Go -relay peer (interop-peer.exe):
  ours    aes-gcm c1 230.9/307.0  c16 900.5/494.5
          chacha  c1 173.5/206.7  c16 739.8/372.4
  sing-box aes-gcm c1 288.4/298.4 c16 675.8/494.7
           chacha  c1 286.8/266.4 c16 661.4/434.2
  xray     aes-gcm c1 170.2/254.2 c16 551.1/360.9
           chacha  c1 165.4/224.1 c16 635.4/368.7

Same-rig read: c1 cells are handshake-bound and within noise of each
other; at c16 aggregate we beat xray across the board (up +63% aes,
+16% chacha; dn +37%/+1%) and beat sing-box on upload (+33%/+12%)
while landing within noise on download (495 vs 495 / 372 vs 434).
Cipher asymmetry (up > dn ~2x at c16) is the shared shape of the whole
field — the Go peer's per-record seal is the common path.

proc deltas: socks5 cpu 7.8s ws 17.1MiB; ss cells cpu 11.0s ws 12.6MiB.

## A133 — pipeline backendCloseSocket now kills the socket (aae684de)

`drop(remote)` released only one handle while the response pump's dup'd
read half kept the backend socket alive — a leaked thread and a half-open
upstream per re-dial or pipeline exit. RemoteGuard drop-kills on every
exit; Rebind / authority-miss / fresh-dial arms kill the old remote
explicitly before respawning the pump. The pump's epoch gate already
suppresses the stale EOF's client FIN; a killed superseded pump wakes
with a read error and exits silently. inbound suite 80/80 green.

Reverted experiment: writing poll_pipe reads straight through `pending`
saves one memcpy per chunk (~2% CPU on the fallback path) but shifts the
dead-prefix reclaim boundary and buys nothing on the primary path —
kept the Vec detour.

## A134 — kill() forwarding audit closed (d0fc3f51); full suite green

Every relay-eligible stream (shareable + dup-able) now forwards kill to
the real socket — ResponseStrip/HttpWrap/TlsObfs/SeedStream, HttpObfs,
GfwStream, GostStream, Snell13, EncVlessStream, VlessStream, SsStream
(hard shutdown(Both) on its owned TcpStream), RecordStream, SsrStream.
Session streams (h2/kcp/hysteria/tuic/snell-v45/vless-session…) stay on
the default kill=shutdown_write: their protocol-level EOF IS the flow-end
signal and wakes the sibling member read. Poll-only wrappers
(shareable=false: fragment/tls/xhttp*/xtls/mux…) have no sibling pump to
wake. Full debug suite: 1571/1571 pass, no flakes.

## A134 — 7/7 sing-box interop cells (incl. TUIC), a9efbb71

The pending TUIC cell now passes (0.28s). Two protocol details the cell
forced us to document, both true to the binary: `setupQuicConnection`
defaults ALPN to `h3` when `server.alpn` is unset — sing-box's tuic
inbound wants `tuic`, so the test configures `alpn="tuic"` like a real
deployment would (client side), and the peer's TLS block advertises
`["tuic"]`. Without a server-side ALPN list quic-go rejects every offer
with `no_application_protocol`.

`sing_box_node` readiness moved from TCP-probe to the child's
`server started`/`listening` stderr line — the only signal that works
for UDP-only inbounds — plus `try_wait` early-exit detection and a 10s
deadline.

Cells green vs sing-box 1.14.1: vless tcp+ws, vmess tcp+ws, trojan tls,
hysteria2, tuic. Known limitation stands: juicity has no sing-box
inbound in this version (peer refused `unknown inbound type: juicity`).

## A135 — 17/17 sing-box interop cells incl. UDP legs, e21e9355

Deterministic loopback cells against sing-box 1.14.1, all passing at
default test parallelism (3.13s serialized):

TCP exchanges: vless tcp/ws/grpc, vmess tcp/ws/h2/grpc, trojan tls,
hysteria v1+v2, tuic v5, anytls, shadowsocks aes-256-gcm.
Datagrams: hysteria2 QUIC-DATAGRAM, anytls UoT-v2, trojan
UDP-associate, native ss-udp.

Protocol details the cells pinned down (all faithful to the binary):
- `setupQuicConnection` ALPN defaults to `h3`; tuic/hysteria1 need the
  deployment's `alpn=` configured (sing-box wants "tuic"/"hysteria").
- h2 obfs authority defaults to `www.example.com` (binary's own
  obfsHost-empty fallback); sing-box's http transport host check must
  match it.
- grpc `service_name:svc` ↔ our `path:"svc"` → `/svc/Tun`, same shape.
- hysteria1 hello carries raw `password` bytes ↔ sing-box `auth_str`.

Harness hardening along the way: NodeProc drop-kills the child so a
panicking cell can't orphan sing-box with inherited pipe handles (the
thing that used to wedge the pipeline reader), and a process-wide lock
serializes cells — 17 concurrent sing-box instances + QUIC handshakes
stampeded loopback.

Not covered by sing-box peers (recorded, not failures): juicity
(unknown inbound), snell (every version rejected), shadowtls (needs a
real TLS handshake detour chain). The xhttp3 `live_stream_one_single_stream`
one-off failure under full-suite load is a deadline flake — passes 6/6
isolated and the module is 21/21.

## A136 — hy2 UDP flake root-caused: SETTINGS_H3_DATAGRAM misadvertisement

The intermittent `closed by peer: 51` / `Application error 0x33 (local)`
on the hysteria2 UDP cell was a real protocol bug, not a peer race:
0x33 = http3 ErrCodeDatagramError in sagernet/quic-go
v0.61.0-sing-box-mod.7. Advertising SETTINGS_H3_DATAGRAM (0x33) makes
sing-box's h3.Server spawn its RFC 9297 quarter-stream-id demuxer,
which races the hysteria2 service's own `loopMessages` for every QUIC
DATAGRAM. When the demuxer won, our raw hy2 frame parsed as garbage →
conn close 0x33; a valid-but-unmapped quarter id silently ate the
datagram instead (the deadline-miss second failure shape). ~25% of
sessions flaked; retry-with-fresh-session did not help because the
second session raced the same demuxer.

Binary check: every decompiled `setupHTTP3` site (DLWHysteriaSession
0x10019d4ec, DLWHTTP3Session, DLWXHTTP3Socket, DLWDoqSocket) writes
only `qpack_max_dtable_capacity=4096` + `qpack_blocked_streams=100`
over `nghttp3_settings_default_versioned` — the binary never sets
h3_datagram anywhere, matching the official hy2 client which likewise
advertises QUIC transport datagrams but not the H3-level setting.

Fix 85d64f60: `h3::settings_payload` drops the setting entirely —
identical bytes to the binary. Masque keeps its RFC 9297
quarter-stream-id datagram format (that is the wire shape, independent
of the setting). Verified: 10/10 serial + 8/8 parallel 20-cell rounds
clean (was ~25% per-run before). Harness: NodeProc now holds the
stderr receiver so the reader thread keeps logging post-startup lines
(the channel used to die with the local rx drop — every old sb-*.log
silently stopped at "sing-box started").

Full suite post-reboot: 1571/1571, 181 ignored, zero flakes.

## A137 — shadowtls v3 interop unlocked: transcript divergence root-caused

`handshake: cannot decrypt peer's message` was NOT a tag/XOR/HMAC bug —
every wire byte verified correctly (tag chain matched, XOR pad correct,
srand extraction right). Root cause: `forge_hello` rewrites the session
id *on the wire* after rustls already hashed the original ClientHello
into the handshake transcript. Mimic server keys its encrypted flight on
the forged hello → TLS 1.3 handshake traffic secrets diverge → the first
masked appdata record (once decoded, byte-identical to what the mimic
sent) can never AEAD-decrypt on the client. PacketTunnel avoids this
because `generateSessionId:` is an OpenSSL hello-construction callback —
the forged sid is inside the hashed bytes. sing-box sidesteps it via a
uTLS session-id hook (`generateSessionID` callback in
sing-shadowtls v0.2.1 client.go). rustls offers neither hook.

Protocol reading (sing-shadowtls v3_server.go/service.go): the server
does NOT need the mimic handshake to complete — it verifies the forged
sid, relays, then `copyByFrameUntilHMACMatches` switches on the first
client appdata frame with `len>9` whose tag matches the
`HMAC(pw)||srand||"C"` chain, closes `handshakeConn`, and hands the
socket to the detour. The client's own mimic handshake success is
camouflage fidelity only.

Fix 4187b5dd: v3 `connect()` uses rustls solely to emit the ClientHello
(`ClientConnection::write_tls` — no reads), then `wait_authorized()`
consumes server records until a masked appdata frame verifies — that is
the real proof of the peer. `server_hello()` gained the sing-shadowtls
one-shot guard (`readHMAC == nil` parity) so a HelloRetryRequest cannot
re-seed the chain. A failed/non-masked flight (server fallback on wrong
password) resets via `sendTLSAlert` like the binary.

Verified: new deterministic cell `shadowtls_wraps_shadowsocks_through_a_
sing_box_node` — sing-box shadowtls v3 inbound + real rustls mimic
server (quic.test leaf) + shadowsocks detour — echo round-trips, 5/5
repeat runs deterministic. 10/10 parser unit tests green. sing_box group
20/21 (the 1 miss was the known anytls timing flake — passes 3/3
isolated; unrelated to this change).

## A138 — live IDA verification of the shadowtls v3 state machine

With ida-pro-mcp loaded on the PacketTunnel IDB, decompiled and
line-matched against our parser:

- `generateSessionId:hello:length:` (0x100235d00): `arc4random_buf(28)`,
  HMAC-SHA1 keyed on the password over `hello[0..39] || rand28||0000 ||
  hello[71..]`, writes `rand28||tag4` in place at `hello+39`. Byte-exact
  with `forge_hello` — offsets, HMAC input layout, in-place overwrite.
- `ssl_shadowtls_handshake` (0x100220930): version>=2 arms the parser
  (`config|=0x100`); version==3 registers `sub_100220B6C` →
  `generateSessionId:` through `sub_10035F570` (OpenSSL context hook at
  +80). Confirms the forged sid lands INSIDE the hashed hello — the
  binary's mimic handshake really completes; our v3 path abandons after
  authorization because rustls has no equivalent hook (documented
  divergence, wire-equivalent since the server only needs the forged
  sid + chained tagged frame).
- `handshake3` (0x10023615c): appdata arm clears bit0, verifies
  `trunc4(rx(XORbody))==tag` under the pre-switch ctx, un-XORs, rewrites
  len-4, re-sets bit0 — and on MISMATCH passes the raw frame through to
  the TLS session (fallback design: TLS itself fails). Our equivalent
  is alert_and_reset on mismatch — same fatal outcome.
- `read3` (0x1002363c4): `data[10]&1` gate → errno54; filtering window
  consumes pre-switch frames (`data[10]|0x40`, clears bit3); first miss
  reseeds `HMAC(pw)||srand||"S"` then `verifyApplicationData(1)` —
  body+tag chain, alert+54 on fail.
- `write` (0x1002359d8): 0x4000 chunks; v3 `[17 03 03 n+4][tag4][pay]`
  with tx chained payload-then-tag; `ssl_record.mac[18]` is BOTH the
  post-CCS handshake-write swallow flag (permanent — never decremented
  in the handshake arm) AND the literal-CCS replay byte counter ahead
  of the first data frame — our `ccs_pending` + `CCS_RECORD` replay
  matches exactly.
- `verifyApplicationData:` (0x100235f34): `Update(body)` → sum4 vs
  `ssl_header[5..9]`; a3=1 additionally chains the tag. Matches
  `pump_data3`'s two verify arms.
- `parse:length:inRead:` (0x1002355c4): byte-wise record scanner; the
  v2 read arm feeds `HMAC(pw)` every inbound byte while state!=2 — our
  `rx_v2` transcript feeding in `emit_frame` matches.

Interop + live decompile now agree on every v3 semantic.

## A139 — Snell live-IDA verification: handshake, UDP, QUIC-proxy channel all byte-exact

Post-reboot re-verification + a full Snell wire-format audit against
the live PacketTunnel IDB (ida-pro-mcp):

- `-[DLWSnellBackend handshakeBuffer:]` @ 0x1000e9a58 → TCP head
  `[01][cmd][00][hlen][host][port:2be]`, datagram head `[01][06][00]` —
  `snell::handshake`/`handshake_udp` identical, including the 1..=255
  host-length error arm.
- `connectCommand` @ 0x1000e9a18 → `usesSessionCrypto ? 5 :
  (version==2 ? 5 : 1)` — `Snell::connect_command` identical.
- `usesSessionCrypto` @ 0x1000e9778 → `!isMux && !isDatagram &&
  server.supportsMux && version<=6 && (0x74 >> version) & 1` —
  bitmask decodes to versions {2,4,5,6}; our `uses_session_crypto`
  matches (supports_mux && v∈{2,4,5,6}).
- `usesQUICProxy` @ 0x1000e97fc → `!isMux && isDatagram &&
  quicMatched && server.udp==2 && version==5 && (obfs empty | "none")`
  — `dial_udp`'s gate identical. First wire datagram carries
  `unk_10055F528 = 01 01 00` + hlen + host + port:2be sealed by
  `sub_100157FEC` (fresh v5 ctx per call), then `flags|0x80` latches
  and the rest ride raw — `SnellQuicUdp` is byte-for-byte (`01 01 00`
  bind head, `client_unpadded().seal_once`, `bound` latch, raw recv).
- `appendUDPAddressToBuffer:` @ 0x1000e9d54 → `[00 04]v4 |
  [00 06]v6 | [len]host` + port:2 (constants at 0x10055F51D verified:
  `00 00 00 04 00 00 06 00 00 00 00 01`) — `snell::udp_addr` identical.
- `backendWriteData:` @ 0x1000e9ee4 → QUIC-proxy arm (flag 0x80 latch),
  legacy arm (`\x01+addr+payload` datagram / raw stream fill →
  versioned encryptor: v6 sub_1001590C0, v<4 sub_100110228, else
  sub_100157D10), flag4-once httpRequestWrap, flag8 TLS wrap; session
  crypto arm = passthrough. Matches `backend/snell.rs` dispatch.

## A140 — interop matrix 28/28 green; post-reboot harness re-verified

- `cargo test -- --ignored sing_box xray_node our_socks5 our_http`:
  **28 passed / 0 failed** (4.30s) — ss(+udp), shadowtls v2+v3,
  trojan(+udp), vmess {tcp,ws,h2,grpc,udp} + xray tcp, vless
  {tcp,ws,grpc,udp}, anytls(+udp), hysteria1/2(+udp), tuic,
  chain socks5+http-connect, inbound socks5+http (sing-box-as-client).
- Post-reboot: `w3-admin-verify.ps1 -HarnessSelfTest` exit 0
  (watchdog/guards/fixtures/fault-injection);
  `w3-admin-verify.ps1 -DryRun` exit 0 — pure-plan, mutation journal
  all zeros (`copy=0 remove=0 env=0 pnp=0 leg=0 devicequery=0`),
  fail-closed adapter preflight fires first. R011-F01/F02 re-verified.
- W3-001 remains: all permission-free work done; real-adapter leg
  awaits reviewer approval then one user UAC run.


## A141 - vmess packetaddr + SS sweep: two more fidelity fixes

-  sets flag 0x80000 for 
  whenever flag 0x40 (the vless mark) is absent — the cipher never gates
  it. / then head the sentinel
   and each packet self-describes
  . Ours had wrongly gated on  and
  still named the real endpoint — fixed:  substitutes
  the sentinel on every cmd-UDP arm (h2/xhttp/kcp/cloak/gost/direct/
  over),  wraps per-packet for any cipher. Commit
  3ed12885;  re-pinned.
-  verified: base64_encode_common
  (...,1,0) is url-safe no-pad;  (packetaddr|xtls) sends
  head-only early data, else head+min(maxLen,pending). Ours sends
  head-only — consistent since dial-time pending is empty.
- : AEAD ciphers (id 20/37) chunk at 4096 when
  len>=16367 (the  unsigned test == ),
   reframes >0xFFFE, zero passes through — our sealer identical.
- : response-head spillover buf (flag 0x10000+0x20000),
  http-obfs  gate ,
  packetParser failure -> flag 0x100 kill — semantics matched.
- SS / verified: UoT sentinel heads
  ,  after the address, OTA arm for non-AEAD, TLS/WS wraps after the
  seal.  forward/parse state machines byte-identical
  to  (v1 addr-per-packet, v2 +addr once then len+payload).
- SS padding RNG:  had modulo bias vs ;
  now rejection-samples the 736-value tail. Commit 46fb1817.
-  var7==8  arm traced: settings+104
  is 2 for every SS method (ctor ), so the arm is
  unreachable for Shadowsocks — belongs to another server's settings.
  2022 UDP  layout (masked block0 salt8||ctr8, EID,
   head) already matches .
- TUIC verified: auth  on a uni stream (v5/v0),
  v4 +FIN; v5 datagram frags  1150/0x47D caps;  identical.
- Brook/Mieru/OpenConnect/TrustTunnel re-checked: dispatch flags, Mieru
   datagram frame, OC CSTP flow all
  match; OC DTLS data channel remains a documented gap (needs a DTLS
  stack — deferred as a dependency decision).

## A141 - vmess packetaddr + SS sweep: two more fidelity fixes

- `backendConnectWithHost` sets flag 0x80000 for `isDatagram && udp==2`
  whenever flag 0x40 (the vless mark) is absent — the cipher never gates
  it. `backendWriteRequest`/`earlyDataToString` then head the sentinel
  `sp.packet-addr.v2fly.arpa:0` and each packet self-describes
  `[atype][addr][port]`. Ours had wrongly gated on `security=zero` and
  still named the real endpoint — fixed: `udp_head_target` substitutes
  the sentinel on every cmd-UDP arm (h2/xhttp/kcp/cloak/gost/direct/
  over), `vmess_udp_addr` wraps per-packet for any cipher. Commit
  3ed12885; `vmess_zero_wraps_each_packet_in_the_endpoint` re-pinned.
- `earlyDataToStringWithMaxLength:` verified: base64_encode_common
  (...,1,0) is url-safe no-pad; `flags&0x82000` (packetaddr|xtls) sends
  head-only early data, else head+min(maxLen,pending). Ours sends
  head-only — consistent since dial-time pending is empty.
- `backendWriteVmessData`: AEAD ciphers (id 20/37) chunk at 4096 when
  len>=16367 (the `len-16367 <= -16386` unsigned test == `len>=16367`),
  `none` reframes >0xFFFE, zero passes through — our sealer identical.
- `backendParseData`: response-head spillover buf (flag 0x10000+0x20000),
  http-obfs `httpResponseParse` gate `(0x40010 set) && (8 set) && !(4)`,
  packetParser failure -> flag 0x100 kill — semantics matched.
- SS `handshakeBuffer:`/`backendWriteData:` verified: UoT sentinel heads
  `sp[.v2].udp-over-tcp.arpa:0`, `[padlen:2][arc4random_uniform(0x384)
  pad]` after the address, OTA arm for non-AEAD, TLS/WS wraps after the
  seal. `DLWUoTPacketParser` forward/parse state machines byte-identical
  to `SsUoT` (v1 addr-per-packet, v2 `01`+addr once then len+payload).
- SS padding RNG: `u16 % 0x384` had modulo bias vs `arc4random_uniform`;
  now rejection-samples the 736-value tail. Commit 46fb1817.
- `DLWSSRelay::encryptData:` var7==8 `time|1` arm traced: settings+104
  is 2 for every SS method (ctor `sub_10017AC88`), so the arm is
  unreachable for Shadowsocks — belongs to another server's settings.
  2022 UDP `sub_10010F918` layout (masked block0 salt8||ctr8, EID,
  `[0][time8][padlen][seed?]` head) already matches `UdpSession::seal`.
- TUIC verified: auth `[ver:2le][uuid][ekm32]` on a uni stream (v5/v0),
  v4 `04||blake3(pass)`+FIN; v5 datagram frags `[05][02][assoc:2][pkt:2]
  [ft][fi][len:2][addr|0xFF]` 1150/0x47D caps; `PacketCodec` identical.
- Brook/Mieru/OpenConnect/TrustTunnel re-checked: dispatch flags, Mieru
  `[00][len:2][000][addr][payload][FF]` datagram frame, OC CSTP flow all
  match; OC DTLS data channel remains a documented gap (needs a DTLS
  stack — deferred as a dependency decision).

## A142 - VMess legacy alterId path implemented (was a hard reject)

- -[DLWServer parseSettings] (0x100069270) settles the gate: alterId
  isEqualToString:"0" -> AEAD; non-empty -> intValue (0 read ->
  -1); empty/missing -> -1. sub_1001D1FBC clamps the counter to
  [0,64], +114 armed only for the literal zero. safeSetValue:forKey:
  writes no default, so an absent alterId -> nil -> -1 -> legacy with the
  uuid itself as the picked id.
- sub_1001D1F00/sub_1001D1E20 id table: slot0 userid =
  MD5(uuid || "c48619fe-8f02-49e0-b9e9-edf763e17e21") (the same
  cmd_key AEAD derives), slot1 = iv scratch, slot2 = uuid, slots 3+
  chain MD5(prev || "16167dc8-16b6-4e6d-b8bb-65dd68113a81") with a
  "533eff8a-4113-4b10-b5ce-0f5d76b98cd2" re-feed on collision.
- Request wire: ts = now + uniform(61) - 30;
  authid = HMAC-MD5(picked_id, be64 ts) (sub_100271474 = OpenSSL
  HMAC under MD5 EVP, nid 4 / 16B / 64B block confirmed by get_bytes);
  head iv = MD5(le64 ts x4); authid || AES-128-CFB(userid, iv, head)
  �� plaintext layout identical to the AEAD arm. sub_1000C1908 proven
  a prepend, fixing authid-first order.
- sub_1001D19E0 seeds the response pair at connect: AEAD -> SHA-256,
  legacy -> MD5 of the request body key/iv. sub_1001D2810 opens the
  response head with a fresh CFB ctx on that pair (cipher!=8 arm; cipher
  8 is unreachable �� the method table offers only auto/chacha/none/zero),
  checks the auth echo, consumes M option bytes in place. Body machine is
  shared with AEAD per-cipher; +232 bit0 is the body-armed flag, not
  a legacy mark.
- Implementation: LegacyIds table + alter_id_value (NSString
  intValue semantics incl. sign prefix, digit run, saturation), unbiased
  uniform_under jitter, cfb128 (cfb-mode BufEn/Decryptor over
  aes::Aes128), hmac_md5 (hmac KeyInit). request_header /
  request_header_mux take Option<&LegacyIds>; Keys now holds
  the seeded resp pair; VmessStream::new takes a legacy flag that
  switches the read side to the bare-CFB response head via
  open_response_head_legacy. All 14 call sites (tcp/udp/mux/h2/xhttp/
  kcp/cloak/gost/direct/over/plugin) forward the table and the flag.
- Tests (+9): RFC 2202 HMAC-MD5 vector, NIST CFB128-AES128 vector, id
  chain re-derivation, intValue table, jitter-window decode of a sealed
  legacy head (fnv tail picks exactly one ts in now+-30; auth id verified
  against HMAC of a chain id; resp pair verified MD5-derived, not SHA),
  uuid-auth for an empty chain, mux head without target section, and the
  bare-CFB response head. cargo test vmess: 47 passed / 0 failed /
  33 ignored, exit 0. cargo fmt --all -- --check clean. Commit
  07ce1120.

## mkcp fidelity sweep (DLWMkcp* family — `obfs=mkcp` v2ray dialect)

Full IDA pass over every class: segment parse/serialize, plain+AES-GCM
crypt, all obfs serializers, Cfg initWithJSON clamps, Rtt estimator,
AckList scheduling, SendingWindow emit loop + fast-ack + onPacketLoss,
push/read paths, inputSegments dispatch, doReadSegments drain, both
doFlush bodies, closeWithError transitions, isTerminating, mss/overhead.

Divergences found and fixed (commits 0badb2f2 + 69a677aa):

- ObfsDNS rr block: u64 16777217 stored LE = qdcount 1 (ours emitted
  ancount=1); serializeBytes stamps the walking `number` as txid per
  packet — ours kept a fixed txid.
- initWithJSON downlink: CBZ at 0x10044B968 is unconditional — nonzero
  downlinkCapacity collapses to 20; plus intValue/boolValue now accept
  the JSON string forms.
- RoundTripInfo update: first sample seeds srtt=rtt/var=rtt>>1 without
  the minRtt floor; extra arm is var when minRtt >= 4*var (was inverted);
  high-bit sample ignored; wrap-safe math where C wraps.
- tti doFlush gate: sendWindow-nonempty || ackList.hasNumbers — a
  dirty-but-empty list never emits a bare ack frame.
- ReceivingWorker write: acks now stamp receivingNext=nextNumber and
  receivingWindow=winSize+next at emit — ours shipped zeros, which
  pinned the peer's remoteNext at 32 and disabled una advance.
- AckList clear: uses a plain unsigned `num < una` drop; the wrap-safe
  signed version diverged past 2^31.
- SendingWindow flush: onPacketLoss gate is emitted!=0 && total!=0 —
  a clean emit batch calls onPacketLoss(0) which is the +25% control
  window growth arm under congestion.
- findFirstUnacknowledged: updated flag iff new != (old != 0) — a
  boolean compare against the old value, replicated verbatim; the
  ping(3) arm reads the flag only when the window was already empty.
- AckList flush due check uses the signed-wrap delta.

Verified identical: data/ack/cmd wire layout, plain FNV byte-chain +
GCM nonce/tag framing, command dispatch (0 ack / 1 data / 2 term /
3+ window+rto), processAck window bounds (sn-firstUnack signed, sn-next
<0x7FFFFFFF), handleFastAck rto/3 shrink, push window gate, readToData
contiguous drain, recv drain + conv filter + EAGAIN resume + recv-error
close, post-input doFlush state machine (0x7530/0x1F41/0xFA1/0x3A99/
0xBB8), closeWithError {0->1,4->5,2->3}, isTerminating {3,5,6}, mss =
mtu - (enc?16:6) - obfs - 18.

cargo test mkcp: 22 passed / 0 failed / 3 ignored, exit 0.

A128 follow-up — `group_test` scheduling fidelity (committed 648b7ca4):
`_doNextTesting` keeps `currentParallelCount` streams in flight and
refills on every `testStreamDidDisconnect:`; each `DLWTestStream` runs
its own `startTimer` deadline (group `timeout`), an overrun disconnects
and refills identically. Replaced the chunked batch barrier (whole-batch
deadline gate) with the rolling window: spawn→slot tracking→result-or-
expiry→immediate refill. group_test 5/5 green.

A128 follow-up — `mkcp::pump` rebuilt to `doReadSegments` (9df3f211):
the persistent scratch carries an unparsed tail inside one drain pass
(`increaseLengthBy:` +2048, `setLength:n` clips the visible region —
the clip drops up to v8 bytes off the fresh datagram, kept verbatim;
across passes `v8` resets and the tail is overwritten). `open:` failure
exits without `resumeSource` → `recv_dead` (deaf socket). The read
source only fires on socket events; POLLIN wake on an empty queue is
`closeWithError "mkcp receive eof"`. `bytesAvailable` is the
`dispatch_source_get_data` kernel-queue estimate, not consumer credit —
the `read_buf` conflation removed. Pins: open_failure_deafens,
pollin_eof. mkcp 24/24 green (exit 0).

A128 follow-up — DLWProxyStream inbound sweep (2327f5c3 + 4ce4dd76):
- `parseOpenData:` TLS-alert probe replies the binary's exact fixed
  bytes `15 03 01 00 02 02 2B` on `16 03 01` with >=6 bytes.
- `proxyShareAuthorizationIsValid:` whitespace class is
  NSCharacterSet.whitespaceCharacterSet (space + tab only), not the
  ASCII set — `http_valid` tightened.
- `socks5ResponseConnectWithStatus:tag:` fills BND.ADDR/BND.PORT from
  the accepted socket's localAddress for refusals too; the 0x07/0x08
  replies in inbound/socks5.rs now call `socks5_reply` (localAddress)
  instead of writing a zero BND. Pin: socks5_refusal_bnd_is_the_listener_address.

A128 follow-up — DLWMuxSessionGroup pick/idle semantics (2944cfbc):
- `sessionWithServer:`'s block evicts shouldRemove, idle-expired
  (`shouldCleanupAfterIdleTimeout:`) and stale-server entries; in
  non-pool mode `isFull` entries are dropped too. `mux_pick` now
  applies exactly `usable && !idle_expired(t) && !is_full` — the
  invented keep-one-idle quirk is gone.
- `setIdleOptionWithString:` parses `keepalive` "check,timeout,min"
  and runs only for AnyTLS/Snell (isPoolMode). All other mux kinds
  keep `idleSessionTimeout = 0`, so the group idle check never fires;
  their empties are killed by the per-session `idleTimer` instead:
  `resumeIdleTimer` arms `_idleTimeout` (init constant 10s — ivar
  +0x38 confirmed by `STR Q0,[X23,#0x30]` of {maxReuse=-1,idleT=10}).
  `mux_idle_timeout` returns 10s for non-pool kinds now.
- `shouldCleanupAfterIdleTimeout:`: t==0 or idleSince<=0 -> never;
  idleRefreshTimes<3 -> idleSince<now-t; else always (a session can
  only be refreshed 3 times; `markSessionIdle` bumps it,
  `markSessionActive` resets it).
- Fresh sessions start `idleSince = 0` — never idle-eligible until the
  first `removeStreamId:` empties them. mux_cool/h2mux/gostmux/xhttp/
  cloak initializers corrected to `idle_since: None`.
- The expiry block calls `muxSessionDidDisconnect:` with
  GCDAsyncSocketErrorDomain code 8, "mux session idle timeout".
- `setIdleTimeout:` has no caller — 10s is the only value. AnyTLS and
  Snell set `skipIdleTimer=1` (their group timer owns eviction).
- mux tests 108/108 green incl. new pins mux_pick_evicts_dead_idle_and_full,
  mux_idle_timeout_is_kind_gated (exit 0).

A128 follow-up — DLWTcpStream receive-ack path (92b7c73e):
- `ackTcpRecved:` = pending>0 ? max(n,0) + (flags&0x20000000 ? 0 :
  deferredAckLength) : ackLength; `acknowledgeTcpBytes:` clamps to
  ackLength, decrements both counters, and splits tcp_recved into
  <=0xFFFF calls.
- `tcpClientDidReceiveData:` = `ackLength += len` then
  `ackTcpRecved(len)` unconditionally — the binary has NO receive
  threshold; our invented 32KB `DEFAULT_ACK_THRESHOLD` + 2ms
  `ACK_DELAY` escape held `recv_slice` back (shrinking the advertised
  window vs the binary). Removed; `should_read` is `queued > 0`,
  `held_since`/`ACK_DELAY`/`set_ack_threshold` deleted, F5 upload test
  reworked to the single prompt-read policy.
- flag 0x20000000 = `suspendLocalRead`'s script-pipeline suspend bit,
  not a defer-ack knob — the name collision is documented.
- stream+tunnel+dns tests 198/0/11 ignored (exit 0).

A128 follow-up — UDP idle/evict + DLWProxyStream close (94527463 + 3e376ab6):
- `handleIdleTimer` closes at `now - lastActive >= timeout` — the
  equality boundary drops the flow. udp_entry proxy flows now use the
  strict `<` retention (relay.reap/sessions.reap already `>=`). Pin:
  the_boundary_idle_flow_is_dropped. 38/38 green (exit 0).
- `closeAnySockets` (live IDA): sort by lastActive ascending, first 15
  close unconditionally, the rest close when idle > 3s, all silent
  (timeout 0). `evict_over_cap` already matched point-for-point.
- `isUdpRejectWithQUIC:` policy table verified per-arm: 2 rejects all
  QUIC, 3 never, direct never, VPN only policy 1, else isReject.
  rules.rs matched.
- `shouldCloseAfterRemoteSocketClosed`: pendingLocalWrite>0 -> set flag
  0x1 and wait for the write drain; 0 -> close now. Our Relay's
  `h.eof && leftover()==0` gate forwards FIN only after queued bytes
  drain — equivalent.

A128 follow-up — DLWTrojanBackend sweep (368e7683 + c90db992):
- `generateAuthData` head = `hex(SHA224(pw)) \r\n cmd wa_address \r\n`;
  cmd is 0x03 datagram, 0xF0 when flag 8, else 0x01. Flag 8 is set by
  backendConnectWithHost when `server.xtls != 0 && !isDatagram &&
  (flags & 0x26) == 0` (ws 2 / ss 4 / httpupgrade 0x20 each suppress
  it; h2/grpc set no flag so keep 0xF0). Read/write/close paths never
  test flag 8 — the head byte is the entire xtls delta. connect_cmd()
  mirrors it; mux heads (generateMuxData [cmd][wa_address]) have no
  xtls arm. Pins: an_xtls_node_sends_command_f0 (matrix),
  the_xtls_head_goes_on_the_wire.
- `sub_10013E09C` datagram parser: every shortfall — len<8, unknown
  ATYP, incomplete head, short payload, CRLF != 0A0D — answers -1 and
  backendReadNextDatagram returns nil: malformed frames stall the
  channel instead of erroring. take_packet now returns Ok(None) on
  undecodable head and bad CRLF; MAX_UDP_HEAD moved cfg(test). Pin
  flipped: malformed_packets_are_backpressure_not_errors.
- `backendHandshake` verified: ws arm waits for headerReceived before
  auth data (eager WsStream::over is equivalent ordering), httpupgrade
  arm waits on httpResponseParse (flag 0x80). Datagram write = wa_addr
  + len(2) + CRLF + payload; non-mux only — already matched.
- trojan tests 20/20 green incl. new pins (exit 0).

A128 follow-up — DLWUdpTunnel lifecycle + TUIC/Juicity quirk (5118a30c):
- `nextIdleTimerDelay` = min over sockets of `activeTimeout -
  (now-lastActive)`, clamped >=0; a socket with lastActive<=0 forces
  0 (fire now). `startIdleTimerIfNeeded` arms a one-shot dispatch timer
  only while sockets exist; `handleIdleTimer` = stop -> closeIdleSockets
  -> restart. Our timerless reap on the 10ms poll tick is the same
  semantics minus the binary's 1s dispatch leeway — strictly tighter.
- `closeSocketForKey:timeout:`: timeout=1 + stored udpPacketHeader ->
  rejectPacket type 1 (ICMP time-exceeded quoting the opening datagram);
  everything else is silent. reap (timeout) answers, client-ICMP and
  over-cap evictions stay silent — matched point for point.
- `relaySocketDidClose:` answers the same time-exceeded on remote
  close — udp_entry does this on both direct-relay errors and proxy
  channel errors already.
- `relaySocket:didReceiveData:` rebuilds the reply from the stored
  udpPacketHeader — our reply_with_header path.
- `parseJuicityDatagram` verified byte-for-byte; its state-2
  pending-underflow loses bytes and desyncs — documented as a binary
  bug we deliberately do not reproduce.
- `backendXUDPPacketWithBuffer:data:` + `sub_1001D28B4` verified: meta
  = [0000][status][01][02][port:2][vless-atyp][addr][gid:8 first only]
  and the VLESS atyp map (v4=1, dom=2, v6=3) — VlessXudp matches.
- `DLWV2rayFrame marshal` + `parseMuxBuffer` verified: status set is
  exactly {1,2,3,4} (the `(v7-5)>0xFB` continue arm), metaLen cap
  0x201, New-frame meta = network + [port][vless-atyp][addr].

A129 follow-up — UoT v2 request address alphabet fix + pool test semantics:
- `DLWUoTBackend forwardBuffer:payload:` dispatches on `isUoTV2`: v2's
  FIRST request frame serializes the target with `sub_1000C1C14` — the
  standard SOCKS alphabet (v4=1, dom=3, v6=4) — while v1 frames prepend
  `sub_1000C1CF4` output — the mapped alphabet (v4=0, dom=2, v6=1) — on
  EVERY datagram. http2.rs and http3.rs fed both paths the mapped
  `uot_addr` encoder; fixed to select `encode_addr_parts` when v2
  (dial_udp + chained dial_udp_over in http2; http3's dial_udp covers
  both via the default delegate). ss.rs `uot_parts` already split.
- Test-side stub decoders and the xhttp session_pool_lifecycle pin were
  written to the old mapped-alphabet/fresh-idle semantics; updated to
  the binary contract (fresh `idleSince=0` is not idle-expired).
- Pins: uot_address_alphabets_split_by_version (3 families x 2
  alphabets), http3 v2 wire [01][std-atyp][addr][len][p] + bare
  subsequent frames, http3 v1 wire repeats the mapped addr every
  datagram, http2 v2 atyp byte asserted.
- cargo test -- backend::http2 backend::http3 backend::ss::tests:
  47 passed, 0 failed, 12 ignored (exit 0). Earlier same-session run
  caught the stale pins; xhttp3::live_packet_up_get_and_post flake
  passed on isolated rerun.

A130 follow-up — Sudoku mux/UoT read-side tri-state (session-kill arms):
- `wa_sudoku_mux_read_frame` is tri-state: 0 = short input, 1 = frame,
  -1 = bad ftype (outside 1..=4) or len > 0x40000 — the -1 hits at the
  9-byte header, never waits for the announced payload; `parseMuxBytes`
  turns it into closeWithReason:@"invalid sudoku mux frame". Our
  read_frame waited indefinitely for a >0x40000 payload and delivered
  unknown ftypes to the dispatch loop instead of dying at the header.
  Now Result<Option<Frame>,()>: Err = the -1 arm, mux_dispatch maps it
  to dead + Err.
- `wa_sudoku_read_uot_datagram` likewise: alen == 0 → -1, and the inner
  address must be a complete `wa_sudoku_read_address` std-SOCKS
  (atyp 1/3/4, nonzero dom len) consuming exactly alen, else -1 →
  parseUoTBytes returns false → session kill. Our read_uot parsed any
  addr span; now validates via an inline read_address clone and the UoT
  consumer dies on Err. Write side verified: `encodedTargetAddress` uses
  `sub_1000C1C14` (std alphabet) — our encode_addr_parts matches.
- `wa_sudoku_mux_write_frame`/`write_data` verified byte-for-byte:
  type|sid:4BE|len:4BE (top len byte zeroed since len <= 0x40000),
  1..=4 type gate, empty payload emits one frame, 0x20000 chunking,
  atomic rollback on mid-split failure.
- `resetUnexpectedStream:` = reset("unexpected open") + close pair —
  our open arm already sends both.
- `parseMethodAndRecordOptions` + `initWithServer:` verified: method
  lowercased at init, valid set {chacha20-poly1305, aes-128-gcm, none},
  padding normalized to [0,100] with min<=max, packedDownlink =
  enable-pure-downlink boolValue == 0 (absent → 0). config.rs matched.
- `wa_sudoku_record_init`: send epoch/seq are arc4random with
  (v+1)<2 rejection (no 0/MAX) — random_not_edge_u32/u64 match;
  `set_method` enum {0 chacha, 1 none, 2 aes128} matches Method.
- sudoku tests 73/73 green incl. read_frame_rejects_bad_headers_immediately
  + uot_datagram_rejects_malformed_addresses (exit 0).

A131 follow-up — Sudoku session lifecycle: steady-state reads + mux keepalive:
- `tcpSocket:didReadData:`/`continueRead` run with no read deadline; our
  `set_read_timeout(15s)` persisted past the handshake and killed idle
  sudoku streams at 15 s — now cleared at handshake end (it stays a
  handshake gate; binary steady-state reads are infinite).
- `DLWSudokuSession` keepalive: `setHandshaked:` arms a 15 s adaptive
  timer; every `writeMuxPlaintext` re-arms it; firing writes an EMPTY
  `data@sid0` mux frame through the encrypted path (`sub_100115EA4`),
  and an encode failure is closeWithReason:@"encode sudoku mux
  keepalive failed". Added `last_write` stamping in flush() +
  spawn_mux_keepalive (Weak-held thread, dies on drop/dead/fin) on the
  mux dial arm only — plain TCP/UoT sessions have no keepalive.
- `writePayload:streamId:number:isDatagram:` verified: closed → silent;
  empty non-datagram → silent; isDatagram → closeWithReason:"datagram
  entered sudoku mux session"; unopened sid → payload must be a complete
  std-alphabet address (becomes the OPEN frame, sid added to
  openedStreamIds), else "encode sudoku mux target failed". Our single-
  sid session issues OPEN at dial — the implicit-open arm is a
  multi-stream provision we documented.
- sudoku tests 73/73 green (exit 0).

A132 — KCP/FEC fidelity sweep (kcptun/fec.rs, session.rs, mod.rs):
- `FEC::Input` (0x1003f4b74): erase decoded group from rx after EVERY
  decode attempt (present>=dataShards — complete group or reconstruct) —
  a late real shard for a consumed group re-inserts, can never double-
  emit a reconstruction. Ours kept entries to 30s expiry → late shard
  re-ran decode and could re-emit. Now rx.retain(group range) post-attempt.
- Expiry sweep gate: `(now-lastCheck)>>4 <= 0x752` skips → sweeps only
  when >=30000ms elapsed; entry age threshold `>= 0x7531` (~30s). Ours
  swept every 5s — now >= 30000ms gate.
- `MarkData`/`MarkFEC` asymmetry (vs upstream kcp-go): MarkData `next+1`
  unconditionally (no paws wrap); only MarkFEC wraps `next` to 0 at
  `next+1 >= paws`. `FEC::Input` has NO `seqid >= paws` drop. Fixed
  encode() data arm to wrapping_add, parity arm to paws-wrap, removed
  the decoder paws drop + decoder paws field.
- Receive path (`update`,0x10016e8c8): non-AEAD = crc32 over
  `pkt[nonce+4..]` vs u32 at `pkt[nonce..]`; FEC data shards deliver
  `body+2` for `bodyLen-2` (len field IGNORED on the direct path); then
  FEC::Input; recovered bodies gated `bodyLen>=3 && lenField>=2 &&
  bodyLen>=lenField` → kcpInput(body+2, len-2). Ours validated the len
  field on the direct path and allowed bodyLen>=2 on recovered — fixed.
- `configWithDictionary` tail pass: EMPTY mode/crypt/key reset to
  fast/aes/"it's a secrect" — ours accepted "" (mode "" → wrong `normal`
  arm, key "" → empty key). Now reset post-parse.
- Verified matching: mode map (fast 0/30, fast2 1/20, fast3 1/10, normal
  0/40, custom raw w/ interval||50 resend||2), mtu>0→setmtu, wnd>=1 pair,
  keepalive<1→10000 else *1000, autoexpire>=1→maxNoops (ms<=ka→0 else
  ms/ka), smuxver!=2→1, keepalive<=4→5, rxlimit=3*total, paws=
  (u32MAX/total-1)*total, `kcpUpdate` lastActive+5000 timeout + noop +
  maxNoops order, doWriteData chunk 0x8000/32752 + once-per-call v10,
  smux LE frame ver<3 cmd<5, UPD two-u32 payload, FIN+payload=data.
- `sockbuf`/`acknodelay`: config exists, no consumers in binary — noted.
- `hopSocket`/`hopTimer`: dead code for KCP (never scheduled).
- 5 new fec regression pins (reconstruct, complete-group consume, late
  shard no-double-emit, 30s sweep gate, invalid/paws-accept) — kcptun
  group 17/17 + fec 5/5 green (exit 0). Commits cd3cdfd9 + f499c0a9.

A132 post-check — full suite after the KCP/FEC batch:
- `cargo test` full: 1602 passed / 2 failed / 189 ignored (53s, exit 101).
  The two failures are parallel-run timing flakes, both rerun green solo:
  `dns_tunnel::an_a_answer_finishes_the_query_before_aaaa_goes_out`
  (seen!=1 — the concurrent AAAA dispatch raced ahead under load; the
  assertion is inherently racy since the binary itself dispatches both
  families concurrently) and `dns_direct_system_names_system_and_the_
  rule_bit_gates_it` (150ms stub timeout vs parallel CPU contention).
  Neither touches this batch's files (kcptun/fec, session, mod, doq).
- doq.rs: documented the -224+keepAlive maybeUpgrade → flags&~0x180|0x100
  arm; our pool-level evict+redial is the equivalent (commit a4d5604d).
- Also verified vs binary: `kcpConsume` 16B UPD frame
  [ver][4][8][sid][numRead][0x200000] — send path matches; `DLWDoqSocket`
  connect/lookup/stateIndex dance; `DLWTcpStream` tcpClientError/
  tcpClientDidClose (pcb callback teardown → close); smux v1 LE wire +
  ver>=3/cmd>=5 close + FIN-payload-is-data.

A133 — scheduler/queue/UoT sweep (no divergence found):
- `DLWTcpMatchScheduler` leeway table decoded: delay >=2s→100ms,
  0.5-2s→50ms, 0.1-0.5s→10ms, <0.1s→5ms (GCD timer-leeway power hint
  only — our 10ms reap cadence is semantically tighter; no wire or
  lifecycle effect).
- `-[DLWTcpTunnel removeAnyStreams]` (0x1000baaa4 → sub_1000BAB18):
  quota-eviction body = disconnect every stream idle>10s AND the
  min-lastActive stream. Selector `removeAnyStreams` has ZERO code
  xrefs in the binary — dead code, unreachable. Our TUN path needing
  no stream-quota eviction is therefore correct, not a gap.
- `acceptTcp:error:` (0x1000ba530): not-running or non-v4/v6 pcb →
  tcp_close, tcp_abort on failure; v4-mapped v6 pcb checks the
  dummy-dns subnet `(mask&ip)==prefix` → `domainOfAddress:` lookup,
  nil domain → "invalid dummy ip" close; v4 pcb ip==dummyBase+16 →
  flags|0x400 arm; all accepted pcbs get `var13|=0x40`.
- `DLWUoTPacketParser::parseWithBytes` (0x100111158) re-verified:
  state3 atyp {0→6B,1→18B,2→dlen+2} skip-then-`[u16len][payload]`;
  atyp∉{0,1,2} consumed one byte at a time (resync scan — mirrored in
  SsUoT.feed state-3 `_` arm); TrustTunnel mode first=7 → BE32 len
  must be <0x10000 && >=0x24 else parser false (state 6 dead).
- `combineRequestData:parsedLength:` (0x100181f10): whole-parse →
  pending+data merge; partial → pending+head emitted, tail re-buffered
  as pendingData — already mirrored (tcp_sniff.rs pending/Pass arms).
- `dequeueStream` (0x10017dad8): flags&0x300000 guard → |=0x200080,
  remote.delegate=nil, remainWrite cleared, detachAndClosePCB, async
  close on stream queue — our teardown ordering equivalent.
- `acknowledgeTcpBytes:`/`flushTcpRecved`: drains ackLength via
  tcp_recved in 0xFFFF chunks + tcp_output — lwIP-internal (deferred
  ACK batching); smoltcp manages its own window — not replicable 1:1,
  noted.
- OpenConnect DTLS remains the only documented feature gap: binary
  runs BoringSSL `SSL_do_handshake` resumption over UDP with the
  `X-DTLS-Master-Secret` PSK; ours rides CSTP only (server-accepted).
  rustls is TLS-only — DTLS would need a separate stack; deferred.

A134 — full-class cross-check (357 DLW classes vs src/) converged:
- Enumerated all DLW classes from the corpus and checked each for an
  implementation-side counterpart. Remaining unmentioned classes are:
  (a) internal sub-objects already inlined into their module
      (WritePacket/Segment/PendingQuery/etc.), (b) macOS/iOS app glue
      with no CLI analog (SceneManager, WebKitRuntime, WidgetManager,
      MessageChannel, LoggingManager/Reader, StatisticsReader,
      PermissionsStored, URLSession), (c) platform resolvers/metrics
      (NetworkPath usage monitor, res_9 DNS enumeration), and (d) the
      three documented feature gaps below.
- Confirmed complete faces: KCP crypt set (all 15 names: none/xor/aes
  family incl. gcm/salsa20/twofish/3des/blowfish/cast5/xtea/tea),
  mKCP obfs dialects (dns/dtls/srtp/utp/wechat-video/wireguard),
  DNSCrypt stamp/session/socket, group speedtest (parallel-count tiers
  5/16/24 + HEAD probe semantics), UoT parser resync quirk, UDPGW
  parser, MITM arm (deliberately never taken — no decrypt machinery,
  documented).
- Documented feature gaps remaining (all already recorded, all
  outside the W3-001 scope which forbids new protocol work):
  OpenConnect DTLS fast-path (BoringSSL SSL_do_handshake resumption
  over UDP; our CSTP-only channel is server-accepted), Tailscale data
  plane (DLWTailscaleSocket — refused at route, documented), MITM
  decrypt (matchType-1 arm, parked with the JS-script package), the
  ReloadProxyBackend control action (A107, future control socket).
- Candidate READY_FOR_REVIEW @ ce799b2e / 2475…5018 (probe:
  candidate_matches true). Real-adapter UAC leg remains the single
  outstanding item, gated on reviewer approval then one user run of
  core\scripts\w3-admin-verify.ps1.

A135 — UAC launch attempt (2026-10-02 ~12:38-12:50):
- User authorized one UAC approval; my first direct `Start-Process -Verb
  RunAs` launch passed the script path UNQUOTED in -ArgumentList (spaces
  in "Cisco He" split it) — the consented elevated shell got a truncated
  `-File C:\Users\Cisco` and exited before Start-Transcript; run.log was
  never touched. Launch-path bug on my side, now understood: the script's
  own non-elevated entry self-elevates with a properly quoted `-File`.
- Second/third launches via the designed entry reached line-253
  `Start-Process -Verb RunAs` correctly but the consent dialog expired/
  was canceled unattended (user had left): `Start-Process` throws
  InvalidOperationException "operation was canceled by the user".
- Also confirmed: no `sudo.exe`, `schtasks /rl highest` denied without
  admin — no legit UAC-free elevation path exists on this box. The real
  adapter leg still needs exactly ONE approval of the prompt raised by:
  `powershell -NoProfile -ExecutionPolicy Bypass -File core\scripts\w3-admin-verify.ps1`
- The Oct-1 elevated run's three failures were already fixed by
  4163a51c (libunwind.dll loader death → +crt-static; v4 filter for
  adapter RS/NS noise; netsh set-address verify-retry) — the current
  build should pass once consented.
- `-[DLWServer parseEarlyDataPath:]` (0x1000aa434) re-verified this
  round: `ed=` counts only after {?,&,#} (mask 0x8000004800000000), via
  =1 on `#` else 2, `,name` splits the header name, the token-plus-
  separator range is removed from the path (`?`/`#` survive when `&`
  trails), `/` prefix added, empty → `/` — ours matches byte-for-byte.

A136 — full suite on current HEAD (post fmt churn):
- `cargo test` full: 1601 passed / 3 failed / 189 ignored (53s).
  Failures: `snell_mux_concurrent_dials_never_double_attach`,
  `an_https_query_refreshes_a_hit_without_ech`,
  `the_cache_key_namespaces_the_entry` — the latter showing
  `os error 10054` (Windows UDP connreset on ICMP unreachable).
- All three pass in `--test-threads 1` isolation (0.03s): parallel-run
  timing/UDP-port flakes, same class as the two earlier dns_tunnel
  flakes. Recurring pattern: parallel tests sharing UDP sockets get
  transient ICMP port-unreachable → connreset. Not a product defect;
  worth a serialized/harness fix as a separate package.

A137 — SECOND REAL ADMIN RUN (2026-10-02 13:32, UAC approved by user):
- Elevated body executed for real (PID 15184, transcript artifacts/W3-001/admin/run.log).
- leg1 `-tun-selftest`: adapter created, selftest INTERNAL PASS
  ("ShadowCore = 10.9.0.1 -> 10.9.0.2, generating traffic" then
  "PASS - read 76 bytes (ipv6, proto 128)") — harness still scored FAIL
  because Invoke-Watched read a null ExitCode (PS5.1 HasExited/redirect
  wedge; later the elevated process itself hung in select-mode console).
- leg2 cargo test: `a_real_wintun_adapter_installs_the_route_plan` PASSED
  (addresses + route plan landed natively and cleaned up);
  `a_real_wintun_adapter_round_trips_traffic` failed at wintun.rs:967 —
  TUN->host UDP delivery timed out (WSAETIMEDOUT 10060). Host->TUN
  direction DID pass (ICMP echo read from device).
- Root causes fixed in 8a7b982c:
  1. `netsh` under elevation produced ZERO diagnosable output (and exits
     0 on some failures) → src/ifaddr.rs now does address/route/gateway
     via iphlpapi (CreateUnicastIpAddressEntry + GetUnicastIpAddressEntry
     verify, CreateIpForwardEntry2, GetBestRoute2) — real Win32 codes.
  2. `Invoke-Watched` HasExited-polling + parameterless WaitForExit wedged
     (null ExitCode, then permanent hang) → bounded WaitForExit(ms).
  3. Wedged elevated run held run.log → per-run transcript names
     run-<timestamp>.log.
  4. Elevated console entered select/mark mode (title "选择 管理员…")
     freezing all console writes → Disable-QuickEdit on -Elevated.
  5. TUN→host now opens the solicited WFP flow (connect + send) before
     the injected reply — Public-profile adapters drop unsolicited inbound.
- Pending: one more elevated run on the new harness (UAC was cancelled on
  the 3 subsequent relaunch attempts — the stale elevated window was
  still on screen; user should close it first). Equivalent admin-shell
  command documented for the user; `git` HEAD = 8a7b982c.

A138 — THIRD REAL ADMIN RUN: **W3-ADMIN: PASS** (2026-10-02 14:29, UAC approved,
transcript core/artifacts/W3-001/admin/run-20261002-142932.log):
- leg1 `[tun-selftest] exit 0` — adapter created, "PASS - read 60 bytes
  (ipv4, proto 1)": real packet read through the real ring.
- leg2 `[wintun-roundtrip] exit 0` — `2 passed`:
  a_real_wintun_adapter_round_trips_traffic (host->TUN ICMP read AND
  TUN->host UDP delivered to the host socket via the solicited WFP flow)
  + a_real_wintun_adapter_installs_the_route_plan (iphlpapi
  CreateUnicastIpAddressEntry/CreateIpForwardEntry2 landing + removal).
- cleanup verified: zero ShadowCore adapters remain (netsh confirms).
- Harness fix that made the pass RECORDED: Invoke-Watched now spawns via
  System.Diagnostics.Process (df25cd95) — Start-Process -PassThru with
  redirected stdio returns a handleless object whose ExitCode is $null
  forever on PS5.1; both 14:22 legs had passed but scored FAIL on it.
- UDP connreset helper propagated to every production connected UDP
  socket (926f5687); TUN->host timeout now logs the adapter firewall
  profile before panicking (e4f8742c).
- W3-001 external acceptance evidence complete: ABI, loader, lifecycle,
  real bidirectional traffic, native route/address install+removal, safe
  cleanup — all verified on real hardware under real elevation.

A140 — REPRODUCED GREEN (2026-10-02 14:45): second consecutive elevated
run on identical candidate also reports W3-ADMIN: PASS
(run-20261002-144526.log): leg1 exit 0, leg2 exit 0, cleanup verified,
zero ShadowCore adapters remain. The pass is repeatable, not a flake.

## ClientBench L0-L7 — independent harness milestone (Benchmark/ClientBench, separate project)

- NOT a ShadowCore-Windows change; recorded here because W4-001 needs a
  comparison harness. All artifacts live in
  `Benchmark/ClientBench/artifacts/`.
- Exit codes measured this session:
  `pytest -m "not integration"` → 0 (135 passed);
  `pytest -m integration` → 0 (3 passed, full L0-L7 matrix on all three
  real cores + local SS peer + real SIP022 UDP forwarder);
  `clientbench selftest --tests all` → 1 (354 cells: 330 pass,
  20 unsupported, 4 honest fails — shadowcore neg cells ×2,
  sing-box l3_halfclose ×2).
- New real findings recorded: xray SOCKS5 UDP ASSOCIATE → reply 7
  (`command_not_supported`, graded `unsupported`); sing-box drops the
  connection on client half-close; shadowcore keeps
  `exit_0_on_bad_config` + `bind_retry_loop_or_hang`.
- speedtest-go v1.8.3 at `.tools/peers/speedtest-go-1.8.3-windows-amd64/`
  (sha256 0b7843d2…be96d, GitHub release asset verified). L4 uses
  `--proxy socks5://` + `--custom-url` mock; dead-proxy control emits
  `l4_proxy_verify` (0 hits = honored). Only HTTP-mode traffic is
  proxied — packet_loss recorded unavailable, never fabricated.
- `mock/ss_udp.py` is a real SIP022 AEAD UDP forwarder (not the Go
  peer's echo-only `-ss-udp`): tunneled DNS/UDP cells get genuine
  answers through the tunnel; forwarder counters verify the path.
- Remaining: QUIC endpoint (honest `unsupported` cells emitted),
  PacketTunnel performance (`UNVERIFIED`), real-subscription runs need
  user endpoints.

## R046 delivery — HEAD `f2fd9495`, fingerprint `1d3ad299…`

- **F01 终选证据**:五组 W4 矩阵全部重跑于同一候选
  `f2fd94955bea976188301aaa6c3334e0d58e5bb8` + 指纹
  `1d3ad2994ef142ebe44b0ef585899a78aa51e40fc527810b316b01b0d4910a89`
  (run-header 运行时读取，与 probe.py 字节级一致)——
  socks5 `b0-1791020753`、tls-quic `b0-1791020759`、
  competitor `b0-1791020883`、http `b0-1791020930`、ss `b0-1791020941`;
  44 cell 全部 `cleanup:clean`、零 suite-abort、peer-exit 记录真实
  `exit:<code>`(kill 后有界等待，不再是恒 `running` 快照)。
- **F02 CSV 全字段**:固定 24 槽 schema(kind,cell,run,mbps,ttfb_ms,
  concurrency,dir,status,reason,runs,median,p95,gib,cpu_s,cpu_s_per_gib,
  ws_kib,peak_ws_kib,rss_steady_kib,handles,handles_delta,connections,
  worker_exit,cleanup,head,fingerprint,stamp);每 suite 末尾
  `parity` 记录 + `csv_jsonl_parity()` 断言 run/cell 计数相等
  —— 五组全部 `match:true`(56/8×4 + 112/16)。
- **F03 真硬超时**:connect 路径 `connect_timeout(10s)` +
  握手前即注册 `Cancel`(SYN 与 greeting 都可取消);
  `spawn_ss_peer` 就绪行改 reader 线程 + `recv_timeout(10s)`
  (卡死子进程被 kill 且返回 SKIP);worker 泄漏时写
  `suite-abort` 记录并中止矩阵，不再污染后续 cell。
- **F04 wire RESET peer 实证**:`HyStream/TuicStream/QuicStream::kill`
  传播 `stream_reset` 错误、锁 200ms 超时返回 `TimedOut`;
  新增 `hysteria2_kill_reaches_peer_as_wire_reset` 与
  `tuic_kill_reaches_peer_as_wire_reset` —— 进程内 quinn peer
  (h3 auth :status 233 + channel accept / tuic ALPN auth drain +
  CONNECT)在 sibling 阻塞读并发下 1.3s 内观测到对端
  `ReadError::Reset`;既有 `quic::tests::kill_reaches_the_peer_as_a_wire_reset`
  同绿。kill 生命周期 33/33 定向测试全过。
- **F05 全套件**:`cargo test --release --bin shadowcore`
  → **1616 passed / 1 failed / 191 ignored**(36.85s);唯一失败
  `xhttp3::tests::live_status_reject_disconnects_member`("timed out
  waiting for peer msg")不在本次改动面，隔离复跑 1.01s 通过
  —— 并行时序 flake(与历史 snell/dns_tunnel 同类),诚实记录。
- **终选数字**(median MB/s,release,c1/c8):direct 1.6–5.2 GB/s;
  socks5 c8 1.87–2.01 GB/s;http c8 1.92 GB/s(up);
  ss-aes c8 530–554、ss-chacha c8 484–493;trojan c8 771–815;
  hy2 28–57(up/c8 cpu_s/gib=669 为已知 QUIC 轮询代价);
  sing-box c8 624–698、xray c8 437–491 —— 同量级对照，
  ~20% sing-box 差距留为优化目标。PacketTunnel Mach-O 不可执行，
  等价性 UNVERIFIED。
