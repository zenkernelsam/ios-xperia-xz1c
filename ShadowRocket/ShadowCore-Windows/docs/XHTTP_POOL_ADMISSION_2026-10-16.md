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

Final release, larger transfer/mode checks and renewed broad screening remain
pending. The earlier broad source passed 2023 tests (201 ignored, one previously
verified slow QUIC flight test omitted) and 21/22 protocol runs. VMess/TLS had
one local proxy-connect timeout; an unchanged targeted rerun passes all four
cells and idle64, but its original cause is not proven. Older VLESS/WS and
Hysteria1 anomalies also remain separately recorded. Goal WORKING.
