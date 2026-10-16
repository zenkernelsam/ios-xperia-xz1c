# XHTTP queued admission and Windows accept backlog — WIP audit

The XHTTP2/3 connection pool now counts assigned members, including queued
opens, when enforcing each connection's concurrency limit. H3 selection,
reservation, attachment and handshake queuing share the existing session
mutex. Transport startup remains outside that lock. Startup failure removes
only the failed socket's members and preserves healthy sockets.

Native `DLWXHTTPSocket isAvailable` (0x100035454) compares its explicit `count`
against `maxConcurrency`; the H2/H3 overrides add their health gates. Counting
only asynchronously created request entries was not equivalent. Both Windows
implementations now use their existing pool bindings and avoid the former
entry-map mutex acquisition during selection. No production mutex is added.

## Failure evidence and tests

All evidence is under `core/artifacts/packet-tunnel-audit-2026-10-12`.

- Prior release 64-flow upload passes, but the 256-flow upload stalls. The
  diagnostic rerun accepts 95 origin connections, completes nine, reaches
  3,932,007 bytes and stops progressing for the rest of the 15-second client
  deadline; 247 flows fail. The Xray log shows one overloaded QUIC transport.
  Files: `xhttp3-stress-256-u-v1` and `xhttp3-stress-256-u-diag-v1`.
- `h2-receive-pool-admission-red1.json`: both H2/H3 regressions fail. Twelve
  simultaneous queued members all choose the first socket despite a limit of
  four: `[12,0,0]` instead of `[4,4,4]`.
- The admission correction makes those tests pass. A third test verifies
  failed-start cleanup preserves the other sockets and their eight members.
  `pool-admission-v2` also passes 91 XHTTP3, 63 XHTTP2 and five shared-budget
  tests; these belong to that recorded intermediate fingerprint.

The first debug 256-connection burst also exposes a separate listener limit:
some TCP connects are refused. Staged setup (16 connects at a time, then 256
simultaneous payload flows) passes both directions. Cold and ready burst
failures are preserved, not relabeled as staged successes.

## Correct Windows listener setup

The native call at 0x1002119e8 passes backlog 1024 (`native-listen-backlog-v1.txt`).
An initial attempted Windows adjustment called `listen` on an existing
`TcpListener`. Microsoft documents that this succeeds without changing its
backlog; a later release burst still fails. Those results remain in the ledger.

The final code uses a Windows-only socket2 dependency to bind a socket and issue
its **first** listen using `SOMAXCONN_HINT(1024)` before converting ownership to
`TcpListener`. Address iteration and error reporting remain explicit, and the
existing 512-active-stream gate is unchanged. Microsoft reference:
`https://learn.microsoft.com/en-us/windows/win32/api/winsock2/nf-winsock2-listen`
(saved as `.tools/winsock-listen-doc.html`).

Adding the dependency changed Cargo.lock and the test executable filename. The
first identity check correctly refused the old identity. The runner now obtains
the actual executable from Cargo output, records its SHA in the identity, and
verifies it before running tests; it does not accidentally reuse the old binary.

- Current source `175d0c200b5336736576cb115c00b1aaab10c09d1b9216a81d4031906dc2b35d`.
- `h2-receive-pool-admission-v5.json`: all three admission/failure tests pass.
- Debug `xhttp-pool-admission-v3`: build exit 0 / 34.07 s, SHA
  `60d93e57d925443914852cede0ea5913eeb181df2115d6f10c8f5393bd00ed96`.
  Cold 256-flow upload/download both verify 16 MiB and complete in 1.953 /
  2.469 seconds. These debug runs are not paired with the old 64 MiB release
  workload for a throughput claim.

## Final release evidence

Release `xhttp-pool-admission-v2` uses the source fingerprint above. Build and
import inspection exit 0; build time 215.63 seconds; 12,221,952 bytes; SHA-256
`f6afec0009bb17ec3ebcaf4374c61e4490fa1d988dd435662500a9b010409c15`.
No libunwind DLL is imported. Build affinity was 0x3FFF, BelowNormal, 14 jobs;
builds and measurements were serialized.

- All 12 cold-start cases pass: XHTTP2/3 × stream-one/stream-up/packet-up ×
  upload/download, each with 256 simultaneous flows and 64 MiB total. Payload,
  digest, acknowledgement and EOF are verified. No staged-connect workaround
  is used. Each run returns to zero pooled transports after about 10 seconds.
  Evidence: `xhttp{2,3}-pool-{mode}-256-{u,d}-release-v2/result.json`.
- Four XHTTP3 loss/reordering runs pass: stream-one and packet-up, both
  directions, eight concurrent flows, 16 MiB per round, 24/26/24/26 rounds and
  60.50/62.03/60.64/62.13 seconds respectively. Total verified transfer is
  1600 MiB. The relay drops every 97th packet per direction and delays every
  23rd by 8 ms; recorded drops and delays are nonzero, with no relay error or
  queue overflow. Packet-up uses native POST pacing. All pools expire and
  owned processes/relay threads terminate. These are controlled correctness
  checks, not long-duration WAN or throughput-comparison claims.
- `post-pool-audit-v1-tests.json`: debug tests exit 0, **2026 passed, 0 failed,
  201 ignored, one filtered**. The unchanged QUIC flight diagnostic previously
  passed serially in 746 seconds; it was not rerun on this source. The test
  executable path and SHA are bound to `identity-h2-receive-pool-admission-v5.json`.
- `post-pool-audit-v1-protocols/result.json`: current release completes
  **22/22 configurations, 88 cells, 264 timed samples plus 88 warmups**, and
  64-connection idle/PONG/EOF/cleanup checks for every configuration. The
  matrix uses independent sing-box peers except the project Go Snell3 fixture
  and direct control. All owned peer/engine processes are stopped and joined;
  recorded termination exit 1 is not presented as normal application exit 0.

The consolidated, SHA-bound evidence is
`xhttp-pool-admission-release-v2-assessment.json`. Evidence verification itself
does not rerun tests. Source and release identities remained stable.

The earlier broad source passed 2023 tests and completed 21/22 configurations.
Its VMess/TLS local connect timeout remains unexplained despite its unchanged
targeted rerun and the latest complete screen passing. Older VLESS/WS,
Hysteria1 and slow stream-up observations remain separately recorded.
Original-runtime performance parity, real TUN concurrency and extended WAN
reliability are unverified. See the [current focused report](FOCUSED_AUDIT_STATUS_2026-10-16.md).
