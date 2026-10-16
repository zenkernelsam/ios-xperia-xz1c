# HTTP3 proxy metadata and duplex lifetime — WIP audit

The independent `type: HTTP3` / TrustTunnel3 session now uses the same bounded
header and control components as XHTTP3. This closes separate defects in its
old frame loop; fixing the shared QPACK decoder alone had not fixed this entry
point.

## Contract and scope

PacketTunnel's `DLWHTTP3Session` submits CONNECT requests (`submitProxyPayload`,
0x100057958), initializes QPACK capacity 4096 / blocked streams 100 (`setupHTTP3`,
0x100056190), and uses nghttp3 field/control callbacks. The checked nghttp3
response state rejects invalid metadata/frame order and keeps CONNECT framing
distinct: successful CONNECT ignores Content-Length and does not accept HTTP
trailers. References include `_nghttp3_http_on_header.100464c4c.c` and
`_nghttp3_stream_transit_rx_http_state.10046ddc0.c` in the read-only native corpus.

Existing padding, protobuf/gRPC, UoT and TrustTunnel datagram formats remain
covered by their current tests. This milestone does not claim that the direct
proxy's DATA queue, write admission, or actual-ACK ownership is complete.

## Changes

- Shared code now lives in `core/src/h3/control.rs`, `message.rs`, `request.rs`.
  The control/message files moved from `xhttp3/`; no Mac Rust code was used.
  A request header step borrows field octets and retains only partial bounded
  literals/prefix state. CONNECT-specific message rules are explicit.
- The proxy parses each 16 KiB request read and 8 KiB uni read before consuming
  more QUIC data. It skips unknown extension payloads, reports malformed QPACK,
  parks blocked streams before DATA, retries all ready streams, acknowledges
  only dynamic sections, and releases/cancels blocked state on retirement.
- Critical streams/control rules and the encoder-work/feedback bounds now apply
  to this entry point too. Connection errors send an application close; malformed
  responses reset only their request stream.
- Response FIN ends the read direction without removing the upload mapping.
  Explicit write shutdown queues FIN behind already accepted writes. Complete
  retirement waits for both directions; send FIN submission and FIN acknowledgment
  are distinct. Malformed input is not turned into ordinary EOF.
- Duplicate facades have their own lifetime count. Dropping a duplicate does not
  close another live facade. A last facade after write shutdown detaches reading
  while allowing its accepted output/FIN to drain; session failure drains member
  registry ownership instead of retaining a member/session cycle.

## Validation

Evidence directory: `core/artifacts/packet-tunnel-audit-2026-10-12`.

- Prior release `h3-raw-v1` fails all four independent CONNECT probes:
  `static` waits after an invalid static ACK; `blocked-ok` exposes PONG before
  QPACK can decode HEADERS; `malformed` never reports the required close; and
  `large-headers` grows **397,279,232 bytes** and never completes request FIN.
  The latter delivers the response body/EOF but fails the full-duplex completion
  check. These records are `http3-connect-*-before-v1` and remain preserved.
- The first extraction build failed because shared module declarations were in
  the QPACK namespace; it was corrected. `http3-meta-v3` then passes **185 selected
  tests**: HTTP3 proxy 26, XHTTP3 92, shared H3 12, DoQ 17, MASQUE 20, Hysteria 18.
  Seven tests moved with their shared modules; no assertions were removed.
- Current source:
  `af050c75a5c52a5d89fbc89640ef6282370d1a16ed017853073513be41d641a1`.
- Debug `http3-meta-v1` passes 21 independent CONNECT metadata/control scenarios.
  Large-header growth is 471,040 bytes, unknown-control growth 270,336 bytes.
  A separate half-close probe passes for both CONNECT and XHTTP3: the client first
  reads response EOF, then sends `AFTER-FIN`, and the peer verifies those bytes
  and the subsequent request FIN.
- Release `http3-meta-v1`: build/import exit 0, 221.28 seconds, 12,171,776 bytes,
  SHA `daea2ce406cfb5ead7922fea170cf9a0593368126093d85d73d2ea6828f47d84`, no
  libunwind DLL. All 22 CONNECT cases pass. Release growth is 425,984 bytes for
  large headers and 274,432 bytes for unknown control payloads.
- Seven XHTTP3 shared-code probes, its 64 MiB receive/send recovery and six Xray
  c8 mode/direction cells pass. Receive/send growth is 557,056 / 258,048 bytes,
  with full payload/SHA/FIN. These XHTTP3 resource results are not attributed to
  the separate direct-proxy DATA queue.

All owned jobs are terminal and identities stable. Builds/tests/probes are
serialized under affinity 0x3fff / BelowNormal / Cargo jobs <=14. No overall
throughput improvement or original runtime parity is claimed.

## Next

Direct HTTP3 DATA receive buffering is still a byte deque without admission;
write admission/flush/actual-ACK accounting and idle-session retirement require
their own pressure checks. DNS H3 has its own older frame-state path as well.
Native rate behavior, peer outbound field limits, GOAWAY/retirement, long-run/
loss/reordering/256-flow, earlier timeouts/slow sample and original runtime
comparison remain open. Goal WORKING.
