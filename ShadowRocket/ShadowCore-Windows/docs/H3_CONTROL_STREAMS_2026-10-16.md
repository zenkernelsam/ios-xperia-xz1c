# H3 control input and critical stream lifecycle — WIP audit

The XHTTP3 pump now parses each bounded unidirectional read before granting
more QUIC receive credit. Unknown control-frame payloads stream-discard;
SETTINGS pairs and GOAWAY IDs parse incrementally. Duplicate critical streams,
critical FIN/reset/STOP_SENDING, invalid decoder feedback and peer bidirectional
streams produce explicit connection errors.

## Reference contract

Read-only PacketTunnel corpus under `../analysis/.ida-mcp/raw`:

- `_nghttp3_conn_read_uni.100461724.c` permits one control/encoder/decoder stream,
  rejects push streams, returns critical-stream errors for encoder/decoder FIN,
  distinguishes empty streams from incomplete type varints, and stops unknown
  stream types with literal application code 259 (0x103).
- `_nghttp3_conn_read_control.100462120.c` streams unknown payloads, parses
  SETTINGS integers incrementally, and validates decreasing GOAWAY IDs.
- `_nghttp3_conn_on_settings_entry_received.100462e1c.c` rejects HTTP/2 reserved
  setting IDs and invalid CONNECT/DATAGRAM values. The Windows parser preserves
  its native parameter guards, including repeated zero QPACK capacity/blocked
  values and ignored unknown settings. It does not retain an unbounded set of
  arbitrary setting IDs or claim stricter duplicate-unknown validation.
- `_nghttp3_qpack_decoder_read_encoder.10046a52c.c` enforces a 128 KiB encoder-work
  allowance; `_nghttp3_qpack_decoder_read_request.10046b03c.c` resets it after a
  completed field section. Windows now enforces that same allowance.
- `_nghttp3_strerror.1004641b4.c` identifies native internal error categories.
  RFC 9114/9204 supply the selected wire error codes; original wrapper-level
  numeric connection-close mapping is not independently claimed proven.

## Implementation

- `control.rs` retains only a bounded read buffer, one frame remainder, one
  pending setting ID, and the known settings/GOAWAY state. Unknown payloads
  after their first chunk can skip directly without another payload copy.
- Stream-type classification retains at most one eight-byte varint; unknown
  stream payloads are not copied into classification storage. Empty untyped
  streams are allowed; a partial type at FIN is a protocol error.
- All three local critical send-stream IDs are retained so peer STOP_SENDING
  cannot silently disable control/QPACK. Connection regeneration resets this
  state and its encoder-work counter.
- Since the local encoder never references a dynamic table, peer Section ACKs
  and Insert Count Increments are errors. Stream Cancellation remains valid
  even with no dynamic references. Partial cancellation instructions retain
  only their bounded integer tail.
- Decoder input and encoder partial-instruction buffers reuse their allocations
  instead of repeatedly copying tails. No additional receive mutex/thread was
  introduced; each read is bounded to 8192 bytes before parsing.

Wire errors include 0x101 (partial stream type), 0x103 (stream creation), 0x104
(critical closure), 0x105/0x106 (control frame order/layout), 0x108 (invalid ID),
0x109/0x10a (SETTINGS), 0x201 (encoder stream/work) and 0x202 (decoder stream).

## Validation ledger

Evidence directory: `core/artifacts/packet-tunnel-audit-2026-10-12`.

- Old release `h3-message-v1` grows by **23,498,752 bytes** while receiving an
  8 MiB unknown control extension; delivery itself succeeds. The old duplicate
  control, encoder-FIN and invalid-decoder-ACK scenarios time out instead of
  observing the required close (`h3-control-*-before-v1`). All four failures
  remain preserved.
- `h2-receive-h3-control-v2.json`: nine focused control cases pass, including
  byte-fragmented SETTINGS, unknown payload disposal, native setting guards,
  duplicate/ended critical roles, partial stream types, cancellation feedback,
  and the encoder-work allowance resetting only after a completed HEADERS.
- `h3-control-v2-xhttp3.json`: 94 XHTTP3 tests pass; one historical ignored test.
  Source fingerprint:
  `573125aaaa7d0620f6360d147ff48278c0c7ed12caae73581f01460864e081f4`.
- Debug `h3-control-v1` (same source) passes 21 independent quic-go wire cases:
  control/encoder/decoder duplicates and FINs, all three client critical stream
  STOPs, decoder ACK/cancellation, first/repeated/bad SETTINGS, illegal request
  frames, invalid GOAWAY IDs, encoder flood, unknown/partial stream types,
  peer bidi creation, and large unknown control extensions.
- Debug large-control growth is **270,336 bytes**, with PONG, response EOF and
  request FIN preserved. Debug SHA:
  `751cdc53739a09524ff342f3cb91e15e176b54818740fe54756ebd0b56ed2508`.
  All owned debug children terminate; source/binary identity stays stable.
  Old-release/new-debug numbers are resource diagnostics, not matched throughput
  or CPU evidence.

Current-source release `h3-control-v1` is complete: build/import exit 0,
296.63 seconds, 12,152,320 bytes, SHA
`0e733080e04c213546be552f0725b5c200c34d17d2d2906d86a63a574eeb2f7f`,
no libunwind DLL. All 21 independent control scenarios pass. The 8 MiB unknown
control frame grows by **274,432 bytes** in release versus the old release's
23,498,752 bytes. Four header/QPACK/message positive cases also pass.

64 MiB receive/send recovery grows 573,440 / 294,912 bytes, with complete
payload/SHA/FIN verified. Six Xray c8 mode/direction cells pass. The ledger
`h3-control-release-v1-assessment.json` binds these results to the source and
binary; all owned processes terminate. No overall throughput/CPU claim is made.
Build/test/probe work remains serialized at affinity 0x3fff / BelowNormal /
Cargo jobs <=14 on the 20-logical-CPU host.

## Remaining scope

Native frame/stream rate limiting, applying peer MAX_FIELD_SECTION_SIZE to
outbound fields and complete GOAWAY request retirement/retry still need review.
Non-UTF-8 QPACK table/field fidelity, complete retirement, long-run/loss/reordering/
256-flow checks, earlier intermittent failures/slow sample and original runtime
comparison remain open. Goal WORKING.
