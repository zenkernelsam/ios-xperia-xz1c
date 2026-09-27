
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
