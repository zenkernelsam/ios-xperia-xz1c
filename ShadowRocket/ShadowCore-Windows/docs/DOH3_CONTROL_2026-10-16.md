# DNS HTTP3 control streaming and critical lifecycle — WIP audit

DNS HTTP3 now parses bounded unidirectional reads using the shared control
parser. Unknown control payloads stream-discard; stream classification retains
only a partial type varint. Duplicate critical roles, critical FIN/RESET/STOP,
invalid decoder instructions and peer-created bidirectional streams produce
explicit protocol errors.

## Contract

The PacketTunnel nghttp3 evidence is the same audited implementation used by
the proxy entry points: `_nghttp3_conn_read_uni.100461724.c`,
`_nghttp3_conn_read_control.100462120.c`,
`_nghttp3_conn_on_settings_entry_received.100462e1c.c`,
`_nghttp3_qpack_decoder_read_encoder.10046a52c.c` and
`_nghttp3_qpack_decoder_read_request.10046b03c.c` in the read-only corpus.
Details and numeric-mapping limits are in `H3_CONTROL_STREAMS_2026-10-16.md`.

- Each read is at most 8192 bytes and is parsed before granting more credit.
- The control stream uses the shared SETTINGS/GOAWAY parser. A subsequent
  query on a draining DNS channel is refused so its owner can reconnect.
  Complete concurrent GOAWAY retry semantics remain separate work.
- All local control/encoder/decoder IDs are kept for STOP detection. Duplicate
  peer critical streams and critical close are errors; unknown types stop
  using the native 0x103 policy, with no payload copy into type storage.
- Static local QPACK encoding allows peer cancellation but rejects impossible
  ACK/increment instructions. Encoder work is capped at 128 KiB between
  completed field sections; partial-instruction storage reuses its allocation.
- QUIC Opened events immediately process their initial bytes. Waiting for a
  separate Readable event can permanently miss a stream containing only its
  type byte. This was demonstrated by the independent duplicate-stream probe.

## Validation ledger

Evidence: `core/artifacts/packet-tunnel-audit-2026-10-12`.

- Baseline `doh3-control-unknown-before-v1`: correct DNS result, but private
  growth **10,752,000 bytes** for an 8 MiB unknown control extension; fails the
  resource limit. `doh3-control-encoder-fin-before-v1` fails to observe the
  required close. Both are preserved.
- `h2-receive-doh3-control-v1.json`: 37 selected DoQ/DoH3 tests pass, but the
  first independent debug batch fails `control-duplicate`. The unit fixtures
  supplied bytes directly and did not catch the previously ignored Opened
  event. The event-handling correction is preserved as a distinct revision.
- `h2-receive-doh3-control-v2.json`: 37 tests pass at source
  `b09634cceecc89c2e311d41722f17ad314e759dbc32ba951b201f3bc50b6c46b`.
  Six added control tests cover duplicate/closed roles, local critical STOP,
  static decoder feedback, partial/unknown types, streaming unknown payloads
  followed by GOAWAY, and encoder work reset/limits.
- Debug `doh3-control-v2`: build exit 0 / 8.08 seconds, SHA
  `340ab49e4b0751760782ed989f39261df322034ba9b4765cc241ed9241d76493`.
  All 21 control cases and six DNS regressions pass. Unknown control private
  growth is 270,336 bytes.
- Release `doh3-control-v1`: build/import exit 0 / 215.79 seconds, 12,198,912
  bytes, SHA `c161b9d800369afcc7c9f5d8ffea333dc3e73930b6ffdf41530db86b8c42ad9c`,
  no libunwind DLL. The same 27 independent cases pass; unknown control growth
  is 303,104 bytes versus the saved 10,752,000-byte release baseline. No broad
  throughput/CPU improvement is claimed. All children terminate and identities
  stay stable. `doh3-control-release-v1-assessment.json` consolidates results.
  All builds/probes serialize at affinity 0x3fff / BelowNormal / Cargo jobs <=14.

Timeout/late-answer ownership remains next. Native `DLWDNSBaseSocket
finishQueryId:otherId:` at 0x1001bfff4 is a no-op; the Windows synchronous
timeout's ownership requirements must therefore be documented separately,
not claimed as native stream cancellation. Broader retirement/GOAWAY/peer
limits, long-run/loss/reordering/256-flow and earlier unrelated failures remain
open. No full-suite or original-runtime parity claim is made. Goal WORKING.
