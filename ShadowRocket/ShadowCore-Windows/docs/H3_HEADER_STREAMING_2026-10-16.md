# Incremental H3 field parsing — WIP audit

XHTTP3 now consumes HEADERS a field at a time. A large aggregate section no
longer requires retaining the whole compressed section and a second list of
all decoded fields. This is a resource/fidelity milestone; complete HTTP header
and message semantics are still open.

## Native contract

Read-only PacketTunnel evidence in `../analysis/.ida-mcp/raw`:

- `_nghttp3_qpack_decoder_read_request.10046b03c.c`: incremental prefix and field
  state machine. Encoded literal names are limited to 256 plain / 160 Huffman
  bytes; values to 65536 plain / 40960 Huffman bytes. Limits are checked before
  field allocation. Required Insert Count is reconstructed before Delta Base.
- `_nghttp3_qpack_decoder_read_encoder.10046a52c.c`: matching individual literal
  limits and a separate 128 KiB encoder-work guard. The latter is still a
  follow-up in the Windows unidirectional stream reader.
- `_nghttp3_conn_on_headers.10046310c.c`: receives individual decoded fields,
  parks blocked streams, and invokes the field/end-section callbacks.
- `_nghttp3_settings_default_versioned.10046c648.c`: aggregate field-section
  setting defaults to 2^62-1. No invented small aggregate limit is attributed
  to the native client.

RFC 9204 supplies the field representation grammar, required-insert-count
rules and acknowledgments. The Windows request reader uses H3_EXCESSIVE_LOAD
(0x107) for the observed literal-size policy. The exact native wrapper mapping
from its internal -109 error to the application close value remains unproven.

## Implementation

- `h3::qpack::Decoder` exposes incremental prefix and single-field operations
  while preserving its complete-block API for other protocol consumers.
- A `PrefixState` fixes the absolute Required Insert Count as soon as its first
  integer arrives, even when the rest of the prefix is delayed across encoder
  progress. This prevents interpreting RIC=1 as RIC=257 after a table cycle.
- Literal lengths are scanned and checked before reading/copying their bodies.
  Incomplete fields do not repeatedly allocate decoded names. Plain strings
  are copied once into their final String; valid UTF-8 Huffman output retains
  the decoder's allocation. Existing lossy non-UTF-8 handling is not claimed
  to be complete byte-preserving HTTP field semantics.
- XHTTP3 retains the prefix and an incomplete field in its normal request
  buffer. Blocked queues now retain stream IDs/prefix state, not complete
  section payloads. Required inserts pause reading before the whole section
  arrives. Existing DATA/FIN ordering and RESET cancellation remain in effect.
- A cursor advances through complete fields; compaction happens at a read
  boundary or section end, avoiding a tail move for every small field. Large
  spare allocations are released after their literal is consumed. No new
  receive mutex or thread was added.
- Status is inspected per field, as in the native callback. Abandoned readers
  stop parsing immediately so queued stream cancellation can be applied.

## Validation so far

Evidence directory: `core/artifacts/packet-tunnel-audit-2026-10-12`.

- `h2-receive-h3-header-red1.json`: old implementation passes the valid maximum
  literal case but fails three new checks: early prefix blocking, incremental
  field disposal, and early rejection of excessive literal lengths.
- `h3-header-v1` test build failed because three existing callback tests still
  referred to the old combined helper. A test-only adapter now invokes the
  same field/end callbacks; no assertions were removed.
- `h2-receive-h3-header-v4.json`: five header checks pass, including fragmented
  256-byte names / 65536-byte values and the split-prefix insert-count cycle.
- Current source `257662befa11008d5b1a534fb3737607c36399d4ec49c286133e9ab399da9be4`
  passes 154 selected tests across XHTTP3 (75), shared H3 (4), DoQ (17), HTTP3
  backend (20), MASQUE (20), Hysteria (18). The QPACK state regressions remain
  part of the XHTTP3 group. These are selected checks, not a full-suite claim.
- Independent raw quic-go peer sends 8 MiB of legitimate small `x: y` fields
  after `:status: 200`, then verifies PONG, response EOF and request FIN.
  Prior release `h3-qpack-v1` grows by **402,452,480 bytes** and fails the 8 MiB
  memory-growth gate (`h3-header-large-before-v1`). Data delivery still succeeds.
- Debug `h3-header-v1`, source `3f4e4669…`, grows by **471,040 bytes** in the same
  scenario (`h3-header-large-headers-debug-v1`) and passes. Also passes early
  oversized-name/value rejection with 0x107 and existing blocked-success/reset
  scenarios. Source/binary identity stays stable; all owned children terminate.
  The old-release/new-debug resource diagnostic is not a matched performance
  comparison. Debug SHA:
  `78ec736beac46a08c3f511976fca98cd53424360b18c2cc65da592748cb8dd24`.

Current-source release `h3-header-v1` is complete: build/import exit 0,
282.10 seconds, 12,137,472 bytes, SHA
`158f800cc8d311901a9f232291a3ce2efb0be7b49b84a8f21bb5b0268b7e819f`,
no libunwind DLL. All nine independent header/QPACK scenarios pass. The 8 MiB
aggregate-header case now grows by **315,392 bytes** in release versus the
previous release's 402,452,480 bytes, while preserving body/EOF/request FIN.

Current 64 MiB receive/send recovery grows by 573,440 / 294,912 bytes, verifies
payload and SHA/FIN, and all six Xray c8 mode/direction cells pass. The ledger
`h3-header-release-v1-assessment.json` binds all tests and peer results to the
current source/binary and confirms owned processes are terminal. These scoped
resource/correctness results do not claim an overall speed or CPU improvement.
Builds/tests/probes remain serialized, affinity 0x3fff / BelowNormal / Cargo
jobs <=14 on the 20-logical-CPU host.

## Remaining work

HTTP pseudo-header/field semantics, DATA/trailer ordering, Content-Length,
control/critical-stream lifecycle and streaming unidirectional input remain
open. Native encoder-work guarding and byte-preserving non-UTF-8 field handling
need scrutiny. Complete retirement, long-run/loss/reordering/256-flow tests,
prior intermittent failures/slow sample and original runtime comparison remain
open. The earlier 79-document review is complete and is not restarted.
Goal WORKING.
