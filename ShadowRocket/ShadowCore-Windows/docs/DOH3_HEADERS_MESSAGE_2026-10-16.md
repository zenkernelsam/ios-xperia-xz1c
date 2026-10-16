# DNS HTTP3 incremental headers and message bounds — WIP audit

DNS over HTTP3 now uses the shared incremental field-section and HTTP message
parsers. Plain/static/dynamic fields are borrowed instead of collecting every
field into Strings. A request retains only an incomplete bounded literal and
its parser cursor; DATA, unknown frame payloads and field sections advance
incrementally. The split-prefix Required Insert Count is reconstructed on first
receipt by the shared parser, not after an aggregate HEADERS frame arrives.

## Native and protocol contract

The prior H3 audit established nghttp3's encoded field bounds and message rules;
this entry point now uses those same shared implementations. Native literal
limits apply before the literal payload arrives. RFC 9114 frame/message errors
close the transport or the individual request as appropriate (0x105/0x106 for
frame order/truncation; 0x10e for a malformed response).

Read-only PacketTunnel disassembly is preserved in
`native-doh3-response-v1.txt` and `native-doh3-length-tail-v1.txt` under the audit
artifact directory. At 0x1001d0744, the callback loads 65583 (65535 + ASCII '0');
0x1001d0764–0x1001d0774 checks the next decimal step before the u16 store at
0x1001d079c. Oversized values are ignored by the native callback, not truncated.
The Rust callback now uses checked conversion; its HTTP message validator
separately retains the full declared length, so an oversized length cannot
become a small successful answer.

The callback at 0x1001d0464 delivers when body size reaches the accepted length,
rewrites the DNS ID, and removes its user-data context while nghttp3 still owns
HTTP state. Rust now similarly releases the answer buffer at early delivery
while retaining parser metadata until FIN. Extra DATA and malformed trailers
are checked; an already delivered query never receives a duplicate failure.
Valid information responses can precede the final response. CONNECT/XHTTP keep
their existing non-200 rejection policy.

The application response buffer admits at most 65535 bytes, checked before
copying. This is an explicit Windows policy matching RFC 8484's DNS message
size, not a claim that the native callback itself caps its dynamic buffer.

## Validation ledger

Evidence directory: `core/artifacts/packet-tunnel-audit-2026-10-12`.

- `doh3-headers-before-v1`: the prior release produces the correct DNS answer
  but grows private memory **296,501,248 bytes** for 8 MiB of ordinary fields.
  The resource check fails and the failure remains preserved.
- `h2-receive-doh3-headers-red1.json`: 23 existing tests pass, three new tests
  fail (aggregate storage, Content-Length wrap, uppercase field acceptance).
- `...doh3-headers-v1.json` retains the same three failures after an edit helper
  stopped before applying the DNS migration. The helper was corrected; no test
  assertion was weakened to hide an implementation failure.
- `h2-receive-doh3-headers-v3.json` and its three sibling test records cover
  **179 selected passing tests**: DoQ/DoH3 31, shared H3 15, direct HTTP3 44,
  XHTTP3 89. Eight new DNS checks cover bounded incremental fields, checked
  length, uppercase fields, early-answer trailing validation, length under/
  overrun, admission before allocation, 103→200, and early native literal bounds.
  Older tests that injected callback-only state now also initialize valid HTTP
  parser state; early-answer tests explicitly require metadata until FIN.
- Source `96f61457f6cdfa34ee37f40c18b7cb5558c570fb9dfdbf32367741b9e3bed105`.
- Debug `doh3-headers-v1`: build exit 0 / 25.55 seconds, SHA
  `006df3bd0e3d8cced15af264c4b6cef7192c389aa6123effb43ac1fa23578298`.
  All ten independent DNS scenarios pass: large headers, valid trailers,
  informational response, uppercase field, length overrun, missing status,
  wrapped-length regression, oversized name, QPACK blocked recovery and RESET.
  Large-header private growth is **405,504 bytes**. This debug/resource result
  is not a matched production-performance comparison.

Release `doh3-headers-v1` passes: build/import exit 0 / 228.69 seconds,
12,198,400 bytes, SHA
`8caefda9fd01ec306e73edf57bb9a77c6fa04428bf716b7be02335bc0d7dbd45`,
no libunwind DLL. All ten independent DNS scenarios and both HTTP3/XHTTP3
post-response-EOF upload regressions pass. The matched release large-header
workload grows **270,336 bytes**, versus the saved **296,501,248-byte**
baseline. This is a resource comparison for that workload, not a throughput or
CPU claim. `doh3-headers-release-v1-assessment.json` contains every identity and
result. All owned jobs are terminal. Builds and probes are serialized with
affinity 0x3fff / BelowNormal / Cargo jobs <=14.

 DNS control/critical streams, timeout retirement,
broader concurrency/GOAWAY/peer limits, long-run/loss/reordering/256-flow and
earlier unrelated failures remain open. No full-suite, original-runtime or
general throughput/CPU parity claim is made. Goal WORKING.
