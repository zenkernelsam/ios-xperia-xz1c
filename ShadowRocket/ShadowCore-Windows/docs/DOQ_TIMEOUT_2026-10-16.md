# DNS QUIC timeout ownership — WIP audit

When a synchronous DNS query times out, its pending write, response state,
blocked QPACK section and queued answer/failure records now release. The
connection stays reusable. Cancellation uses H3_REQUEST_CANCELLED (0x10c) for
HTTP3 and DOQ_REQUEST_CANCELLED (3) for raw QUIC. The draft-mode stream registry
now includes its query ID so cancellation can target it too.

This is a Windows lifetime policy, not a claim of native wire cancellation.
Read-only `DLWDNSTunnel DNSQueryDidFinish:success:` at 0x1000e4304 calls each
socket's `finishQueryId:otherId:`. The DoQ-inherited base implementation at
0x1001bfff4 is empty. The synchronous Windows API has already returned to its
caller on timeout; keeping a query with no caller retained memory and allowed
late data to survive into subsequent queries. Both protocols permit request
cancellation while preserving the connection.

No production thread, timer or mutex was added. Query IDs also clear on a
socket-wait error. Invalid input lengths fail before queueing (the query-ID
access requires two bytes, and the wire message length cannot exceed 65535).

## Validation ledger

Evidence directory: `core/artifacts/packet-tunnel-audit-2026-10-12`.

- `h2-receive-doh3-timeout-red1.json`: 37 existing tests pass; four new tests
  fail. Empty input panics, and DoH3/RFC9250/draft requests retain their context
  after a real loopback timeout.
- `h2-receive-doh3-timeout-v1.json`: **41 selected DoQ/DoH3 tests pass**.
  Each transport completes eight timeout→healthy-query cycles on the same
  connection, reusing the DNS ID and observing the peer's cancellation code.
  No failed-query metadata remains at the return boundary, and the healthy
  response's ID/flags are correct. Existing 64-query retirement checks pass.
- Source `82f3d5d3cd0593c8f8e47a48822363e8f997f7d806ef9bad56f23797fc254fe3`.
- Debug `doq-timeout-v1`: build exit 0 / 19.54 seconds, SHA
  `520f2fd6189049772ae447410a746d3330a00773a41d36b269eb0909ae516140`.
- `doq-timeout-reuse-debug-v1`: the independent quic-go peer sends a blocked
  DNS field section. The production proxy's first lookup fails after 5.031
  seconds, the peer observes cancellation, and a healthy second lookup on the
  same QUIC connection reaches a local echo server in 30.79 ms. Stream IDs,
  response and request FIN are verified. This is a correctness test, not a
  DNS latency benchmark.

Release `doq-timeout-v1` passes: build/import exit 0 / 208.87 seconds,
12,207,616 bytes, SHA
`ac1fec8295da2450c916ba7ba980635fcdc85fe1331c90fce5666402227d92f2`,
no libunwind DLL. The independent first query cancels after 5.031 seconds;
its healthy successor completes on the same connection in 19.61 ms. Large
headers, unknown control payload, blocked RESET and valid trailers pass too.
All source/binary identities stay stable and all owned jobs terminate.
`doq-timeout-release-v1-assessment.json` preserves the evidence. Builds and
probes remain serialized at affinity 0x3fff / BelowNormal / Cargo jobs <=14.

 Complete post-answer/connection retirement,
remaining MASQUE/Hysteria H3 paths, wider GOAWAY/peer limits, concurrency and
long-run/loss/reordering/256-flow remain open, along with older unrelated
failures. No full-suite or original-runtime parity claim is made. Goal WORKING.
