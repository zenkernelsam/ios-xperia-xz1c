# H3 QPACK state and cancellation — WIP audit

The XHTTP3 receiver now treats malformed field sections as connection errors,
pauses a request while its preceding HEADERS is QPACK-blocked, and resumes that
physical receive socket when the required insertions arrive. DATA and FIN do
not overtake the blocked section. This milestone does not complete HTTP message
validation or header resource bounds.

## Evidence and contract

Read-only PacketTunnel corpus: `../analysis/.ida-mcp/raw`.

- `-_DLWXHTTP3Socket_setupHTTP3_.1001c5b48.c` constructs an nghttp3 client with
  QPACK dynamic table capacity 4096 and blocked-stream allowance 100.
- `_nghttp3_conn_on_headers.10046310c.c` propagates decoder failures, compares
  the blocked-stream queue size with its allowance, and pauses blocked streams.
- `_nghttp3_qpack_decoder_read_request.10046b03c.c` emits a section acknowledgment
  only for a nonzero Required Insert Count. It parses individual fields
  incrementally; that incremental resource behavior is still a follow-up here.
- `_nghttp3_qpack_decoder_write_section_ack.10046baf0.c` and
  `_nghttp3_qpack_decoder_cancel_stream.10046bd98.c` encode acknowledgment and
  cancellation instructions and guard queued feedback at
  `20 * max(decoder[37], 100)` bytes. Windows currently uses the minimum
  2000-byte threshold, allowing one final instruction past the threshold before
  closing with H3_EXCESSIVE_LOAD. Equality with larger native runtime allowances
  is not claimed.
- `_nghttp3_qpack_decoder_reconstruct_ricnt.10046b83c.c` reconstructs the wrapping
  count. The Windows blocked section now retains its original reconstructed
  prefix instead of reinterpreting the same bytes against a later insert count.
- RFC 9204 §§2.2, 3.2.2, 4.4 require blocked-stream enforcement, correct dynamic
  references, insertion-capacity errors, section acknowledgments and stream
  cancellations. RFC 9114 §8.1 defines the excessive-load application code.
  Cached official references: `.tools/rfc9204.txt`, `.tools/rfc9114.txt`.

The selected wire codes are QPACK_DECOMPRESSION_FAILED (0x200),
QPACK_ENCODER_STREAM_ERROR (0x201), and H3_EXCESSIVE_LOAD (0x107). The exact
original wrapper's numeric close-code mapping is not claimed proven.

## Implementation

- A blocked field section moves its existing payload allocation into a queue;
  retry scans the bounded queue once and moves unready sections to the back.
  It neither clones every payload on retry nor stalls ready streams behind an
  earlier unready stream. The limit remains 100 blocked streams.
- Decoding errors terminate the connection. Both immediate and retried dynamic
  sections are acknowledged; static-only sections are not. Insert Count
  Increment reports insertions not already covered by acknowledgments.
- Cancellation and retirement remove pending sections and emit at most one
  cancellation for an unfinished receive direction. Normal completed FIN needs
  no cancellation. `Quic::stream_received_reset` observes peer RESET without
  consuming payload or granting DATA credit, so QPACK/receive-quota pauses do
  not delay cancellation indefinitely.
- The shared QPACK decoder rejects inserts larger than the current dynamic
  table capacity and dynamic references at or above the section's Required
  Insert Count. Existing callers retain the previous complete-block API.

## Validation ledger

Evidence directory: `core/artifacts/packet-tunnel-audit-2026-10-12`.

- `h2-receive-h3-qpack-red3.json`: original behavior fails all seven targeted
  regressions. Earlier `red1` and `red2` runs aborted because failed assertions
  held mutex guards during test teardown; these records remain preserved.
  `red3` fixes test teardown only and produces seven ordinary test failures.
- `h2-receive-h3-qpack-v4.json`: 13 QPACK tests pass. Includes blocked DATA/FIN,
  invalid status, ready-stream fairness, 100-stream boundary, cancellation,
  feedback bound, frozen count wrap, partial encoder instructions, and invalid
  references/inserts.
- `h3-qpack-v4-xhttp3.json`: all 70 XHTTP3 tests pass (one historical ignored
  test). Current source fingerprint:
  `270df2c067ff12508180693e0e1a1450176a6f58abfcad0fff55224a2a6f7fa3`.
- The preceding source `9644ca5e…` passes 167 selected tests across XHTTP3,
  shared H3, DoQ, HTTP3 backend, MASQUE, Hysteria and 19 QUIC tests. The slow,
  unrelated in-memory QUIC key-rotation flight test was explicitly excluded;
  its earlier 746-second successful run is not a current-source result.
- Independent fixture `.tools/h3-qpack-peer` uses quic-go 0.63.0 and a raw H3
  response stream with RFC QPACK bytes. Client request headers are decoded by
  the independent Go qpack library. `.tools/probe_h3_qpack.py` verifies identity,
  terminal child processes, receive ordering, wire errors and decoder feedback.
- `h3-qpack-blocked-before-v1`: the prior release delivered PONG before its
  dynamic response HEADERS could decode. `h3-qpack-static-before-v1` also fails;
  retain its timeout rather than treating it as a complete wire-code proof.
- Debug v1 passes blocked success, bad status, malformed section, invalid
  encoder capacity, and static-no-ack. Its new blocked-reset case fails:
  the peer reports no cancellation and the client times out.
- Debug v2 passes blocked-reset cancellation and blocked-success recovery,
  with all owned children terminal. Source `9644ca5e…`, binary SHA
  `cc7680398f50e5981402b31b43ce276ad4e2e4ff380c9505aca7750781cd8ff3`.

Release `h3-qpack-v1` is complete: build/import exit 0, 291.28 seconds,
12,139,520 bytes, SHA
`4512953357603bda873309426eccf45674a49993162f61a4e672201b5c7636f6`,
no libunwind DLL. All six independent QPACK release scenarios pass, including
RESET while blocked. Current release 64 MiB receive/send holds recover the
complete payload, SHA and FIN directions, with private growth 569,344 / 294,912
bytes. All six Xray c8 mode/direction cells pass (64 MiB warmup and one timed
sample each). These are correctness/resource checks, not matched A/B claims.

`h3-qpack-release-v1-assessment.json` collects the source/binary identities,
terminal processes, wire instructions, resource checks and samples. Full goal
acceptance remains open.
Build/test/probe work is serialized with affinity 0x3fff, BelowNormal priority,
and at most 14 Cargo jobs on the 20-logical-CPU host.

## Remaining audit scope

HEADERS is still buffered as a complete field section before decoding. Native
incremental field parsing and the observed encoded literal limits (plain name
256 / Huffman name 160 bytes; plain value 65536 / Huffman value 40960 bytes)
need a dedicated implementation and validation pass. The native default field
section setting is 2^62-1; do not invent a small native aggregate header limit.

Full HTTP message/header semantics, control and critical-stream rules, complete
retirement, long-run/loss/reordering/256-flow tests remain open. Earlier
Hysteria1 and VLESS/WS intermittent timeouts, the stream-up slow sample and
original-runtime performance equivalence also remain unresolved. Goal WORKING.
