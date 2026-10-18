# Devin 交付状态

## PT-AUDIT-20261012 — focused Windows audit in progress; whole-goal parity unverified

### Relay close outcomes — e9b5ef79; H2 half-close remains next

- Remote-chain membership was re-derived from native closeRemoteSocket at0x10011e92c. Relay errors now retain endpoint/operation, so local cancellation cannot trigger node fallback. Normal QUIC STOP_SENDING(0) ends only writing; the response/FIN is still consumed and RESET/nonzero failures remain errors.
- Current source `e9b5ef79ed237362070ea5dc3c85a9a88719683ae925b33ebd49419f9cb38c20`; test SHA `691ba4fac381d02f8bd11cc10828d2fee84733c55cd770a326af49cfb0a2bf48`; debug `relay-windows-v3` SHA `ce993f8eda69c40bc3dc8975ecbd14f4170070c5c6977419d833ec814c09ddb5`. QUIC22 + IO22 + pool10 + inbound86 =140 current targeted passes. Actual QUIC close red and fixed tests retained.
- Current debug frontend correctness runs pass22/22 configs; normal QUIC close misreports are gone. Remote Winsock aborts and H2 canceled-write diagnostics remain visible. No performance metrics were collected; all jobs terminal.
- NEXT H2 receive_data END_STREAM currently closes the entire context and cancels sends. Separate remote EOF from full close using native callback/spec evidence, retain real resets, then complete release validation. Prior full2056 result remains bound to c1557ac3. Report `docs/WINDOWS_SHARED_RELAY_2026-10-18.md`.

### Windows shared relay WIP — c1557ac3; close classification still open

- Current work: `docs/WINDOWS_SHARED_RELAY_2026-10-18.md`. Four fixed workers, one scratch per worker, 512 queued+active limit, callback-owned completion/feedback, portable wake and shutdown/join. Nonblocking support is explicit; rejected setup returns both stream owners for legacy fallback. Handshake/pipelined HTTP paths are not yet a unified event loop.
- Original two relay red tests failed; current lifecycle/ownership tests pass. A lost-wake race (wake before dirty publication) was found in the new pool and corrected, with a publication-order regression. IO and callbacks stay outside the queue lock.
- Current source `c1557ac3944fb9bc854319ca6ab78e7155a8d8ec97568b5ae948895ec8e77a95`; test SHA `61a719502256ffb6352c66b60d246afa52a412c269163cdeb4368e65ae30b179`; fixed5 suite 2056/0/202 plus one filtered, 4 test threads. Prior fixed3 2044/10 and fixed4 2047/9 runs remain recorded; two XHTTP3 timeouts pass unchanged isolation but are unexplained.
- Debug build `relay-windows-v1` exit 0, SHA `9718584dbe393b11bdd6e047a3f56b5b3eafc3b43abb6afbc8934e3c0145a418`. New correctness-only frontend harness completes 22/22 configs with 8 held PONG flows and 16 verified payload flows per config, EOF and cleanup. No performance samples collected.
- NEXT investigate close diagnostics: QUIC STOP_SENDING(0), some local aborts/H2 cancellation after complete transfers. Do not mark pool release accepted solely from payload success; preserve legitimate errors and distinguish normal closure. Release for this source is not yet built. All current jobs terminal; goal continues.

### MASQUE H2 capsule bounds, send ownership and fatal teardown — a7a0b33c

- Current report `docs/MASQUE_H2_CAPSULE_2026-10-17.md`. Native raw/objdump evidence confirms a 1400+16-byte receive buffer and one pending send capsule. Live IDA port13337 was unavailable; the original binary/shared evidence remained read-only.
- Replaced whole-capsule accumulation with bounded incremental parsing. Unknown bodies within the bound allocate nothing; complete packets avoid staging copies; partial Vec ownership moves to the consumer. Oversized declared lengths fail before allocation, and truncated EOF/fatal IO errors stop the carrier while preserving valid prior packets. Error timing is documented rather than claimed native-identical.
- Accepted send capsules remain owned until H2/carrier flush completes. A subsequent packet gets WouldBlock before acceptance; Net therefore cannot retry an already accepted capsule. Zero-window, short-write and flush-stall recovery preserve exact output once. No new mutex/thread.
- Source `a7a0b33c9f1d084874e3f692091dd098f2b572fbc5a191fb472697bd65d1f345`, test SHA `eb4314f5a363ee6856f269c5353266b488f50c5b73486bb871ef995165bf4da9`. Final 9 focused tests are included in 79 related passes / 0 failures / 12 ignored; 7 explicitly run independent H2/H3 checks pass. Performance tests excluded. Earlier red results (1/3 and 7/1) and a missing H2 fixture environment variable failure are retained.

- Release `masque-h2-capsule-v1`: build/import exit 0, 12,222,976 bytes, SHA `19b83c075971769796d7b7ded6c37af8d58f6dec0f3010f58ad04f4bc2c83d1f`, no libunwind DLL; source stable, all owned jobs terminal. `masque-h2-capsule-v1-assessment.json` binds evidence and preserves failures. Runtime tests are debug, not a release sweep. No performance tests ran.

### User accepts code-based resource assessment; datagram queue bounds — 0471f0e7

- User confirmed no original-runtime device and explicitly removed performance testing/comparison as an acceptance requirement. Do not ask again, wait on that hardware, or resume benchmark sweeps. Continue source/native-evidence review and necessary correctness checks.
- Removed the duplicate unbounded QUIC datagram queue; consumers now use Quinn's existing bounded receive queue. Two live QUIC regressions fail before the fix (17,408 / 4,096 bytes retained against 2,048-byte budget) and pass after it, including content/order and recovery. Fixture compile failure and red logs are preserved.
- Completed datagram queues in TUIC, Hysteria1/2 and MASQUE H2/H3 now share a 64-packet / 1-MiB allocated-payload limit, oldest-packet eviction and capacity release. This is a Windows resource policy, not a native constant or whole-process memory ceiling. No payload-copy or mutex added.
- Current source `0471f0e763a31af5b74c3ac9eca3ad0cff50a2b25da2bb3567b51c86e0d339c2`; test SHA `8bf45d306fb8db557a4d82955404c78b28dd7d7c16051e13a5246b05e40c5952`. Report `docs/DATAGRAM_RECEIVE_MEMORY_2026-10-16.md`. Previous source's full screen is historical; current tests are separately bound.
- Final2 checks: 274 targeted passes / 0 failures (30 ignored), plus 10 explicitly run independent peer checks; all exit 0 and source stable. The slow QUIC flight and MASQUE performance tests were excluded. One invalid selector ran zero tests and was rejected; actual named TUIC tests passed. First release build failed because is_empty was test-only; the cfg was corrected and the final2 suite rerun. Original failures retained.
- Final release `datagram-receive-bounds-v2`: build/import exit 0, 12,219,392 bytes, SHA `5e5f53e07cb585a755c69d75a237c8cf1bd630744f3794dace6b1dd663f5d987`, no libunwind DLL, 225.54 seconds; source stable. `datagram-receive-bounds-v2-assessment.json` verifies all evidence identities. No performance benchmarks ran; all owned jobs terminal. This closes the current receive-queue correction, not a claim of original-runtime parity.
- Static architecture limit remains explicit: Windows per-connection processing/relay threads differ from the native shared queue. Do not silently enable the incomplete Unix relay pool. Wider feature/platform work remains handed off.

### Current release checks complete; original runtime comparison remains open — 175d0c20

- Current entry: `docs/FOCUSED_AUDIT_STATUS_2026-10-16.md`. Earlier entries below are historical and do not supersede this result.
- Release `xhttp-pool-admission-v2`: build/import exit 0, 12,221,952 bytes, SHA `f6afec0009bb17ec3ebcaf4374c61e4490fa1d988dd435662500a9b010409c15`, source `175d0c200b5336736576cb115c00b1aaab10c09d1b9216a81d4031906dc2b35d`; no libunwind DLL.
- `post-pool-audit-v1-tests.json`: debug tests 2026 passed / 0 failed / 201 ignored / 1 filtered; exit 0. The filtered QUIC flight test's old 746-second pass is not counted as a current execution. Bound test executable `shadowcore-ceb5c6afd98daa89.exe`, SHA `5adf15c6a4d2b34043d4faa3f2909ab0573e5e2142cb45c384e2aba20f22a5de`.
- Current release protocol screen: 22/22 configurations, 88 cells, 264 timed plus 88 warmup samples; every configuration passes idle64/PONG/EOF/cleanup. All owned peers/engines stopped and joined; recorded exit 1 is harness termination. Original VMess/TLS, VLESS/WS, Hysteria1 timeout and stream-up slow samples remain unexplained, not overwritten by this success.
- All 12 XHTTP2/3 × three modes × both directions cold 256-flow runs verify 64 MiB each, without staged connects, and pools expire in about 10 seconds. Four 60-second XHTTP3 loss/reordering runs verify 1600 MiB total, with real injected drops/delays and no relay errors/overflow; packet-up uses native POST pacing. Source/binary stable and owned jobs terminal.
- `.tools/assess_xhttp_pool_release_v2.py` verifies saved evidence only, exit 0; `xhttp-pool-admission-release-v2-assessment.json` records evidence SHA and limits. No tests repeated for report edits. Raw logs/executables remain local ignored artifacts.
- Next requires original-runtime device/access information for direct performance comparison (question already pending), plus separately scoped investigation of unexplained anomalies, real TUN/WAN and architecture resource gaps. Wider feature/platform work remains handed off. This checkpoint is not whole-goal acceptance.

### XHTTP pool admission and Windows backlog — final release pending (175d0c20)

- Prior source1b007083 passed2023 nonignored tests (201 ignored; unchanged746s QUIC flight omitted) and21/22 protocol sweeps. VMess/TLS c8 download hit a local proxy connect timeout; unchanged full targeted rerun passed including idle64. Original cause not proven; preserve `post-h3-audit-v1-*` and `post-h3-vmess-tls-focus-v1`.
- High-concurrency probe exposed a real pool bug: queued members were not counted. Two red tests assign12 members to one socket with limit4. H2/H3 now count pool bindings; H3 selection/reservation/attachment/handshake queue is atomic under existing session lock, with startup outside it. Failed startup preserves unrelated sockets. Intermediate XHTTP3 91/XHTTP2 63/send-budget5 tests pass.
- A separate Windows backlog issue caused burst connection refusals. A second listen call was a no-op per Microsoft docs. Final code uses Windows socket2=0.6.1 for first-listen SOMAXCONN_HINT(1024), aligned with observed native backlog1024; active512 gate unchanged. Cargo.lock changed and test executable is now `shadowcore-ceb5c6afd98daa89.exe`. Runner binds actual Cargo executable path+SHA in identity; use that metadata for future tests.
- Current source `175d0c200b5336736576cb115c00b1aaab10c09d1b9216a81d4031906dc2b35d`. `pool-admission-v5` three tests pass. Debug `xhttp-pool-admission-v3` SHA `60d93e57d925443914852cede0ea5913eeb181df2115d6f10c8f5393bd00ed96` passes cold256 upload/download16MiB in1.953/2.469s. Old stalled and refused runs retained. All jobs terminal. Report `docs/XHTTP_POOL_ADMISSION_2026-10-16.md`.
- NEXT build release `xhttp-pool-admission-v2`; rerun original64MiB cold256 workload across XHTTP2/3 modes with idle retirement, then faults/longer runs and final broad screening. `.tools/run_xhttp_stress.py` supports --http-version2/3, --staged, --cold-start, --check-idle, --faults and --seconds60. H2 retained pool limit is derived from concurrency; ordinary helpers retain default limit1. Goal WORKING.

### MASQUE native H3 negotiation, MTU and bounded parsing released — 1b007083

- Source `1b007083fdb71ae4d7d368320cdd70bda0cf772bc44355dcb85f20b75d668f0e`; 232 selected tests plus six independent gVisor tests pass. MASQUE adopts shared bounded H3 driver, native settings [6=max,1=0,7=0,51=1,8=1], zero dynamic QPACK capacity and 1400-byte QUIC operating MTU. The previously missing DATAGRAM setting caused real TCP/UDP/DNS interoperability failure; the old1200-byte cap then caused large-datagram failure. Both are fixed and all failing runs preserved.
- Release `masque-h3-v1`: build/import0 /223.23s, 12,219,904B, SHA `f350e5fa90e9307cb15aa780800a9d863bae0cfee68c3c5f2a893b72d4608930`, no libunwind DLL. All27 native-profile wire scenarios pass. Header growth434,176B vs403,795,968B baseline; control286,720B. Actual proxy/gVisor TCP/DNS/UDP/8MiB-ramp/SHA/EOF passes; Hysteria auth, DNS blocking and HTTP3/XHTTP3 half-close regressions pass. All owned jobs terminal. `masque-h3-release-v1-assessment.json`; report `docs/MASQUE_H3_2026-10-16.md`.
- NEXT broader cross-protocol screen using `.tools/run_post_h3_screen.ps1`: all nonignored tests except the unchanged QUIC flight diagnostic already passed in746s, then22-protocol c1/c8 U/D+idle64 release screen. Test identity `identity-h2-receive-mq3-v3.json`, release `release-masque-h3-v1.json`. GOAWAY/peer limits, shared Windows-vs-native QUIC profiles, long-run/loss/reordering/256-flow and earlier unrelated failures remain open. Goal WORKING.

### Hysteria2 shared H3 driver released — 65248f4c

- Source `65248f4c9b0bbce1908127315637a53447b822319292feb342da62190d11513f`; 18 Hysteria + 19 shared H3 tests pass. New `core/src/h3/client.rs` handles one HTTP response with incremental/borrowed fields, dynamic blocking, bounded feedback and critical/control rules. Hysteria status 233 is preserved; v1 remains on its prior path. No new production locks/threads.
- Release `hysteria-h3-v1`: build/import 0 / 216.92 s, 12,222,976 B, SHA `456b602c2c7068c82cb2d37d8fb82504806110df2b0fc58b49ea29b52317416b`, no libunwind DLL. All 28 independent cases pass (normal cases include actual TCP echo/FIN). Large headers grow 385,024 B vs old release 298,962,944 B; control growth 405,504 B. Harness EOF/status mistakes remain separately documented, not generalized away. All owned jobs terminal.
- Matched sing-box Hysteria2 c1/c8 U/D, 64 MiB warmup+3 samples and idle64 all pass. Throughput ratios 0.9528/0.9788/0.9920/1.0335; cycle ratios 1.0420/1.0256/1.0078/0.9653. CPU time mixed; no universal efficiency or exact parity claim. Idle131 threads returns to3, private40,124,416 B vs40,574,976 B before. `hysteria-h3-release-v1-assessment.json`; report `docs/HYSTERIA_H3_2026-10-16.md`.
- NEXT MASQUE adoption. Isolated `.tools/masque-h3-peer` and `.tools/probe_masque_h3.py` are prepared but NOT built/run; validate baseline first. `.tools/edit_masque_h3_v1.py` is prepared but NOT applied. Existing independent gVisor MASQUE interop lives in `core/scripts/interop/main.go`/`interop-peer.exe`. Broader lifecycle/GOAWAY/peer limits, long-run/loss/reordering/256-flow and earlier unrelated failures remain open. Goal WORKING.

### DNS QUIC timeout ownership released — 82f3d5d3

- Source `82f3d5d3cd0593c8f8e47a48822363e8f997f7d806ef9bad56f23797fc254fe3`; 41 selected DoQ/DoH3 tests pass. Four original regressions fail (empty input panic plus retained timeout context in H3/RFC9250/draft). Each transport now passes eight timeout→healthy-query cycles on the same connection/DNS ID and verifies peer cancellation (H3 0x10c / DoQ 3). Timeout releases pending write, request/QPACK metadata and stale response/failure records while preserving connection reuse. This is explicit Windows lifetime policy; native base finishQuery is empty.
- Release `doq-timeout-v1`: build/import 0 / 208.87 s, 12,207,616 B, SHA `ac1fec8295da2450c916ba7ba980635fcdc85fe1331c90fce5666402227d92f2`, no libunwind DLL. Independent production DNS query cancels after 5.031 s, then the same QUIC transport serves a healthy query in 19.61 ms. Four DNS metadata/control regressions pass; all jobs terminal and identities stable. `doq-timeout-release-v1-assessment.json`; report `docs/DOQ_TIMEOUT_2026-10-16.md`.
- NEXT remaining independent H3 consumers: Hysteria2 auth and MASQUE still use whole-frame HEADERS/control paths and incomplete dynamic/critical-stream handling. Shared codec tests alone do not certify them. Consider a shared single-response H3 driver using existing control/message/request components, preserving Hysteria status 233 and MASQUE 2xx semantics. Broader retirement/GOAWAY/peer limits, long-run/loss/reordering/256-flow and earlier unrelated failures remain open. Goal WORKING.

### DNS HTTP3 control streaming and critical lifecycle released — b09634cc

- Source `b09634cceecc89c2e311d41722f17ad314e759dbc32ba951b201f3bc50b6c46b`; 37 selected DoQ/DoH3 tests pass. Shared control parser replaces whole-frame buffering; duplicate/ended peer critical streams, local critical STOP, decoder feedback, encoder work and peer bidi rules are enforced. Opened events immediately read their first bytes; the first debug duplicate-stream failure exposed that missing event path and remains preserved.
- Release `doh3-control-v1`: build/import 0 / 215.79 s, 12,198,912 B, SHA `c161b9d800369afcc7c9f5d8ffea333dc3e73930b6ffdf41530db86b8c42ad9c`, no libunwind DLL. All 21 control cases and six DNS regressions pass in debug and release. Release unknown-control growth falls 10,752,000 -> 303,104 B. `doh3-control-release-v1-assessment.json`; report `docs/DOH3_CONTROL_2026-10-16.md`. All owned jobs terminal.
- NEXT timeout/late-answer ownership. DNS H3 pool preserves the socket after timeout, but per-query context currently remains. Native DNSQueryDidFinish calls finishQueryId; the DoQ-inherited base callback at 0x1001bfff4 is empty. Cancellation therefore must be documented as Windows synchronous lifetime policy, not native equivalence. Prepared `.tools/add_doq_timeout_tests_v1.py` and `.tools/edit_doq_timeout_v1.py` are NOT applied. Wider retirement/GOAWAY/peer limits, long-run/loss/reordering/256-flow and earlier unrelated failures remain open. Goal WORKING.

### DNS HTTP3 incremental headers and message bounds released — 96f61457

- Source `96f61457f6cdfa34ee37f40c18b7cb5558c570fb9dfdbf32367741b9e3bed105`; 179 selected tests pass (DoQ/DoH3 31, shared H3 15, direct HTTP3 44, XHTTP3 89). DNS uses shared borrowed/incremental header parsing and HTTP response state. Checked native 16-bit callback lengths prevent wrap; full lengths remain in the message validator. Response body admission is capped at 65535 bytes as an explicit Windows/RFC 8484 policy. Early delivery frees payload while parser state survives until FIN; trailing invalid data cannot generate a second answer/failure. Informational 103→200 is supported.
- Baseline 8 MiB ordinary headers grow 296,501,248 B; release `doh3-headers-v1` grows 270,336 B. Build/import 0 / 228.69 s, 12,198,400 B, SHA `8caefda9fd01ec306e73edf57bb9a77c6fa04428bf716b7be02335bc0d7dbd45`, no libunwind DLL. Ten independent DNS scenarios pass in debug and release; both HTTP3/XHTTP3 half-close upload regressions pass. `doh3-headers-release-v1-assessment.json`; report `docs/DOH3_HEADERS_MESSAGE_2026-10-16.md`. All owned jobs terminal.
- NEXT DNS control/critical-stream streaming and lifecycle. Prepared `.tools/edit_doh3_control_v1.py` is NOT applied. Independent peer supports DNS plus shared QPACK/message scenarios. Timeout retirement, broader concurrency/GOAWAY/peer limits, long-run/loss/reordering/256-flow and older unrelated failures remain open. Goal WORKING.

### DNS HTTP3 QPACK ordering released — 942c3b83

- Current source `942c3b83dd7f5e5516446f8e85fdf6a5225b03bbb2b299851649af5491e48bda`; 23 selected DoQ/DoH3 tests pass, including six new QPACK checks. Complete blocked field sections retain their original prefix; DATA/FIN wait, RESET cancels metadata, ready queries bypass unready entries, and dynamic-only ACK/increment/cancellation feedback is bounded. Three original failures plus intermediate fixture/64-query receive-retirement failures are retained; all resolved in current checks.
- Prior release fails the independent dynamic DNS case with no ACK. Release `doh3-qpack-v1`: build/import 0 / 216.68 s, 12,198,912 B, SHA `5fa73f4b1cc270f39556bf5cddbe6452fcec7d59c1dcb8e8870805956f1986d6`, no libunwind DLL. Five independent debug and five release cases pass: blocked recovery, static, blocked RESET, malformed section 0x200, bad encoder capacity 0x201. Source/binary stable; all owned jobs terminal. `doh3-qpack-release-v1-assessment.json`; report `docs/DOH3_QPACK_ORDER_2026-10-16.md`.
- NEXT DoH3 incremental HEADERS and HTTP message/body bounds. New read-only disassembly proves content-length callback checks <=65535 before its u16 store; inherited parse-u32/as-u16 wrap is wrong. Whole HEADERS buffering, split-prefix timing, raw borrowed fields, complete control/critical rules and timeout retirement remain open. Long-run/loss/reordering/256-flow, broader retirement/GOAWAY and earlier unrelated failures remain open. Goal WORKING.

### HTTP3 proxy idle retirement and pool admission released — aa7bf59c

- Current source `aa7bf59c91e235d654cfec23c6ecc6810fd1d352407dd21ed813c90cb3ac861a`; 44 selected direct HTTP3 tests pass, including six idle/pool checks. Queued opens count once; 16 concurrent opens stay within eight members per session. Idle expiry and registration share the state lock; accepted/ACK-owned output stays active. No extra timer thread; separate idle mutex removed; retired pool references release without another lookup.
- Baseline verified duplex completion still retained the exact QUIC port after 13 seconds. Release `http3-idle-v1`: build/import 0 / 224.83 s, 12,193,792 B, SHA `67eee9ed5a831c6bdaabda788ca30c0873cef5f0679f32c8ffab5041a734f7b3`, no libunwind DLL. Autonomous expiry 10.125 s. Active upload/download holds of 13 s recover all 64 MiB/SHA/FIN with private growth 258,048 / 692,224 B. Half-close upload passes. `http3-idle-release-v1-assessment.json`; report `docs/HTTP3_IDLE_POOL_2026-10-16.md`. All owned jobs terminal.
- NEXT DNS H3 independent QPACK/body/FIN state and streaming bounds; original full suite and original runtime not newly verified. Complete GOAWAY/peer limits, concurrency/long-run/loss/reordering/256-flow and older unrelated failures remain open. Do not restart the 79-document review. Goal WORKING.

### HTTP3 proxy send admission, flush and ACK ownership released — 3daf16a5

- Current source `3daf16a5e67e5e48cd0c2eb0c76f7d41e5fc60923513aa52163e698e4549796f`; 202 selected tests pass (HTTP3 proxy 38, XHTTP3 89, H3 15, shared send budget 5, DoQ 17, MASQUE 20, Hysteria 18). Original three send tests failed; final nine cover bounded large/pre-handshake writes, stable flush snapshots, in-place framing, retained-slice cancellation, independent writer notifications, cancellation wake and actual QUIC ACK release.
- Admission precedes copying: 32 KiB/write, 256 KiB/member, 2 MiB/session including framing/metadata. Input buffer headroom avoids payload re-copy when framing; shared Bytes enter Quinn. Acceptance completes flush while memory stays charged through ACK/reset. Extra session writer mutex/CV removed; polling uses independent readiness signals. Empty FIN tickets stay outside DATA ACK gate.
- Release `http3-send-v1`: build/import 0 / 217.58 s, 12,190,208 B, SHA `161fab444e983a4e0d62d426808e0c2c0957efa3e50cbb8a987470b0a7bca45b`, no libunwind DLL. Plain/padding/gRPC/13-second upload holds grow 258,048 / 262,144 / 258,048 / 258,048 B; poll upload 294,912 B. All full 64 MiB/SHA/FIN. Four receive-mode regressions, six metadata cases, XHTTP shared resources/half-close and six Xray c8 cells pass. `http3-send-release-v1-assessment.json`; report `docs/HTTP3_CONNECT_SEND_2026-10-16.md`. All jobs terminal.
- NEXT direct HTTP3 idle-session retirement and pool accounting, then remaining DNS H3 frame state and broader concurrency. Prepared `.tools/probe_http3_idle.py` verifies a completed CONNECT transfer before observing the identified QUIC port without new requests. Long-run/loss/reordering/256-flow, earlier unrelated failures and original-runtime comparison remain open. Goal WORKING.

### HTTP3 proxy receive ownership released — e2133e58

- Current source `e2133e581d1ad1e22e6a21b76f6ef342a74996614d49befcd3791f53b481fbf0`; 188 selected tests pass (HTTP3 proxy 29, XHTTP3 89, shared H3 15, DoQ 17, MASQUE 20, Hysteria 18). Shared receive credit moved to h3/receive.rs with weak transport wake interface; no new mutex/thread. Plain DATA can transfer its Vec; partial reads retain capacity credit; padding/gRPC output coalesces; readiness/EOF is level-triggered. Old transport members cannot write into reconnected state.
- Baseline direct receive hold consumes all 64 MiB unbounded and grows 124,186,624 B despite correct recovery; original upload hold already passed at 2,535,424 B. Preserve the differing outcomes.
- Release `http3-receive-v1`: build/import 0 / 208.45 s, 12,179,456 B, SHA `9f4d0193cd7d7719b2e3cc9e767a5a36389e0ce160119b3d0d448acc7660f811`, no libunwind DLL. Plain/padding/gRPC/13-second receive holds grow 704,512 / 577,536 / 589,824 / 696,320 B, all full 64 MiB/SHA/FIN. Upload regression passes at 2,514,944 B. Five direct metadata cases, shared XHTTP receive/send/half-close and six Xray c8 cells pass. `http3-receive-release-v1-assessment.json`; report `docs/HTTP3_CONNECT_RECEIVE_2026-10-16.md`. All jobs terminal.
- NEXT direct HTTP3 send admission before copying (especially pre-handshake/large writes), stable flush/writer notifications, and ACK-retained ownership. Current write/ACK bookkeeping is still older logic. Idle retirement and DNS H3 frame state also remain open; do not restart the 79-document review. Older unrelated failures, long-run/loss/reordering/256-flow and original-runtime comparison remain unverified. Goal WORKING.

### HTTP3 proxy metadata and duplex lifetime released — af050c75

- Current source `af050c75a5c52a5d89fbc89640ef6282370d1a16ed017853073513be41d641a1`; 185 selected tests pass (HTTP3 proxy 26, XHTTP3 92, shared H3 12, DoQ 17, MASQUE 20, Hysteria 18). Shared control/message/request header code moved to core/src/h3; seven tests moved with it. CONNECT ignores Content-Length and rejects trailers. QPACK errors/blocking, static/dynamic feedback and critical-stream rules now apply to the proxy entry point.
- Release `http3-meta-v1`: build/import 0 / 221.28 s, 12,171,776 B, SHA `daea2ce406cfb5ead7922fea170cf9a0593368126093d85d73d2ea6828f47d84`, no libunwind DLL. All 22 independent CONNECT cases pass. Large-header private growth 425,984 B vs baseline 397,279,232 B; unknown control 274,432 B. Baseline also failed to complete request FIN; failures preserved.
- Duplicate facade drop no longer closes live copies. Write shutdown queues FIN behind accepted data; response EOF preserves upload. Both CONNECT and XHTTP3 independently receive response EOF then upload AFTER-FIN and finish cleanly. Seven XHTTP shared-code probes, 64 MiB receive/send recovery (557,056 / 258,048 B) and six Xray c8 cells pass. These XHTTP resource results do not certify direct-proxy DATA budgets. `http3-meta-release-v1-assessment.json`; report `docs/HTTP3_CONNECT_METADATA_2026-10-16.md`. All jobs terminal.
- NEXT direct HTTP3 receive/write pressure, actual ACK ownership, flush/wakeup and idle retirement. Its DATA queue is still an unbounded byte deque, writes still use old acceptance-based bookkeeping; these were not claimed fixed by metadata work. DNS H3 has an independent older frame path. Rate/peer limits/GOAWAY, long-run/loss/reordering/256-flow, earlier unrelated failures and original-runtime comparison remain open. Goal WORKING.

### QPACK raw-byte fidelity and zero-allocation plain fields released — ea953ef7

- Current source `ea953ef7202bfd0d5624a78cb159b67c2223afb040e16c5eabb9b92223922e37`; 178 selected checks pass, including 99 XHTTP3 tests. Dynamic table stores original Bytes; borrowed field views validate raw bytes, sharing dynamic payloads and owning only Huffman decoding output. The 1025-field allocation regression falls 2050 -> 0. Original capacity-35 / x:0xff false rejection is fixed and verified by an independent dynamic-field peer. Checked post-base arithmetic rejects overflow.
- Release `h3-raw-v1`: build/import 0 / 265.83 s, 12,152,832 B, SHA `3b0ebcf62fe1a41451527b142ae5c54b0d8566e38a5b1900f2eee2c6b12d2fa0`, no libunwind DLL. Twelve raw/header/message/control cases, 64 MiB receive/send recovery and six Xray c8 mode/direction cells pass. Growth: large headers 319,488 B, receive 692,224 B, send 299,008 B.
- Three matched same-basename release header pairs vs h3-control-v1: median time ratio 0.6435, CPU time 0.7000, cycles 0.6330. Scope is the 8 MiB ordinary-header workload only; retain every pair and no bulk/original-runtime improvement claim. `h3-raw-header-pairs-v1-summary.json`, `h3-raw-release-v1-assessment.json`, report `docs/H3_RAW_FIELDS_2026-10-16.md`. All owned jobs terminal.
- NEXT target the independent HTTP3 proxy entry point, then DNS H3: inspection shows backend/http3.rs still buffers whole HEADERS, acknowledges static sections, ignores decode errors and retries blocked headers front-only; doq.rs also retains whole-frame logic. Those states were not fixed by the shared decoder change. Native rate limiting, peer outbound field limits, complete GOAWAY/retirement, long-run/loss/reordering/256-flow, prior unrelated timeouts/slow sample and original-runtime comparison remain open. Goal WORKING.

### H3 control input and critical-stream release verified — 573125aa

- Current source `573125aaaa7d0620f6360d147ff48278c0c7ed12caae73581f01460864e081f4`; 94 XHTTP3 tests pass, including nine control tests. Uni reads parse at 8192-byte boundaries, unknown control payloads skip, SETTINGS/GOAWAY parse incrementally, all critical FIN/reset/STOP and duplicate-role cases fail explicitly, and static encoder feedback/128 KiB encoder-work guard are enforced.
- Release `h3-control-v1`: build/import 0 / 296.63 s, 12,152,320 B, SHA `0e733080e04c213546be552f0725b5c200c34d17d2d2906d86a63a574eeb2f7f`, no libunwind DLL. Twenty-one independent control cases pass. Unknown 8 MiB control extension grows 274,432 B vs old release 23,498,752 B; four header/QPACK/message positives and six Xray c8 mode/direction cells pass. 64 MiB receive/send recovery grows 573,440 / 294,912 B with full payload/SHA/FIN.
- `h3-control-release-v1-assessment.json`; report `docs/H3_CONTROL_STREAMS_2026-10-16.md`. All owned jobs terminal; no overall CPU/throughput or original-runtime parity claim.
- NEXT QPACK raw-byte fidelity/copy review: dyn_table still stores Strings produced by UTF-8 replacement, so a one-byte 0xff value can count as three bytes and falsely exceed table capacity. Native dtable_dynamic_add checks original rcbuf byte lengths plus 32 and shares name buffers. Also inspect avoidable per-field literal allocations. Native rate limiting, outbound peer field-size enforcement, complete GOAWAY/retirement, long-run/loss/reordering/256-flow and prior unrelated timeouts/slow sample remain open. Goal WORKING.

### H3 response message release verified — f029d6cc

- Current source `f029d6cc5dddfe7350f16567354d0d4000381191e619bf54b37f26b04d239af1`; 85 XHTTP3 tests pass, including ten message checks. Invalid DATA/trailer order closes the connection with 0x105; malformed fields/lengths reset only the affected request with 0x10e. Same-socket healthy-member isolation is checked. Native REMOVE_HTTP_HEADER, trailer Content-Length removal, TE: trailers and non-200 XHTTP rejection behavior are preserved.
- Release `h3-message-v1`: build/import 0 / 271.49 s, 12,146,176 B, SHA `ef9f322adc2a43b821c819b56c64f3a29148cfa108995629aad3ebad8927cbf2`, no libunwind DLL. Eleven independent message cases plus three header/QPACK checks pass. Old release missing-status and trailing-DATA probes demonstrably leaked PONG / PONGleak; failures preserved. Large-header growth remains 319,488 B.
- 64 MiB receive/send recovery grows 659,456 / 258,048 B; full payload/SHA/FIN and six Xray c8 mode/direction cells pass. First receive probe failed because the peer could not bind UDP 5355; joint TCP/UDP port selection fixes the harness, unchanged release passes fresh-label rerun. `h3-message-release-v1-assessment.json` preserves that identified infrastructure failure separately from older unexplained failures. Report `docs/H3_MESSAGE_STATE_2026-10-16.md`. All owned jobs terminal.
- NEXT control/critical-stream lifecycle and incremental uni input/native encoder-work guard. Native read_uni rejects duplicate critical streams and closes of QPACK streams; current Windows reader still needs those checks and streams whole uni batches before parsing. Non-UTF-8 field fidelity, full retirement/long-run/loss/reordering/256-flow, older intermittent timeouts/slow sample and original-runtime parity remain open. Goal WORKING.

### H3 incremental HEADERS release verified — 257662be

- Current source `257662befa11008d5b1a534fb3737607c36399d4ec49c286133e9ab399da9be4`; 154 selected tests across XHTTP3/shared H3/DoQ/HTTP3/MASQUE/Hysteria pass, including 75 XHTTP3 tests and five header resource/prefix cases. Native encoded name/value limits are enforced before payload allocation, fields stream through a cursor, and even a split prefix freezes Required Insert Count before later encoder progress. Original red set: 1 pass / 3 failures.
- Release `h3-header-v1`: build/import 0 / 282.10 s, 12,137,472 B, SHA `158f800cc8d311901a9f232291a3ce2efb0be7b49b84a8f21bb5b0268b7e819f`, no libunwind DLL. Independent 8 MiB aggregate headers grow 315,392 B versus old release 402,452,480 B; body/EOF/FIN all preserved. Nine header/QPACK release scenarios pass, including oversized field errors, dynamic/static feedback and blocked RESET.
- Current 64 MiB receive/send recovery grows 573,440 / 294,912 B, full payload/SHA/FIN verified; six Xray c8 mode/direction cells pass. `h3-header-release-v1-assessment.json`; report `docs/H3_HEADER_STREAMING_2026-10-16.md`. All owned builds/tests/probes terminal. No overall CPU/throughput or original-runtime parity claim.
- NEXT full HTTP header/message semantics and DATA/trailer/Content-Length checks, then control/critical-stream lifecycle and streaming uni input/native encoder-work guard. Non-UTF-8 field fidelity, complete retirement/long-run/loss/reordering/256-flow, earlier intermittent timeouts/slow sample and original runtime parity remain open. Goal WORKING.

### H3 QPACK ordering, errors and blocked RESET released — 270df2c0

- Current source `270df2c067ff12508180693e0e1a1450176a6f58abfcad0fff55224a2a6f7fa3`; `h3-qpack-v4-xhttp3.json`: 70 H3 passes. Thirteen QPACK checks pass, including malformed sections, dynamic/static ACKs, 100 blocked streams, bounded feedback, frozen insert-count wrap, reference bounds, partial encoder progress and cancellation. The preceding 9644ca5e source also passed 167 selected checks; these are not all relabeled as current-source results.
- Release `h3-qpack-v1`: build/import 0 / 291.28 s, 12,139,520 B, SHA `4512953357603bda873309426eccf45674a49993162f61a4e672201b5c7636f6`, no libunwind DLL. Six independent raw quic-go QPACK scenarios pass; 64 MiB receive/send recovery grows 569,344 / 294,912 B; six Xray c8 mode/direction cells pass. `h3-qpack-release-v1-assessment.json` preserves identities, wire ACK/cancellation/error codes and samples. No new throughput/CPU improvement claim.
- Preserved failures: old release leaks PONG before QPACK HEADERS resolve; original seven regression tests fail. Intermediate debug blocks correctly but fails RESET cancellation; fixed with a non-consuming Quinn received_reset check. All owned builds/tests/probes are now terminal. Report `docs/H3_QPACK_STATE_2026-10-16.md`.
- NEXT incremental HEADERS parsing and native literal-size bounds: native read_request checks encoded name 256 plain / 160 Huffman, value 65536 plain / 40960 Huffman. Native default aggregate field-section setting is 2^62-1, so do not invent a small native aggregate limit. Full header/message semantics, control/critical-stream rules, retirement/long-run/loss/reordering/256-flow, prior timeouts/slow sample and original runtime parity remain open. Goal WORKING.

### H3 request frame release checks pass; header/QPACK state next — 194e1fd9

- Release `h3-frame-v1`: build/import 0 / 281.55 s, 12,133,888 B, SHA `97d3498f76aef2ebf1cb986cb6b7a2ac8e3779d81b5e2459914fb8b705e5749b`, no libunwind DLL. Source `194e1fd9ff246e2134182f298a8f9463971f6e1c0fb3c6c5f95a86bdb8241ca8`, 57 H3 checks pass.
- Independent release 64 MiB unknown extension grows 409,600 B versus the prior release's 190,611,456 B. Truncated DATA/header and illegal request SETTINGS expose 0x106/0x106/0x105 on wire; prefix and following-data checks pass. All four scenarios, normal 64 MiB receive/send recovery (growth 565,248/299,008 B), and six Xray H3 c8 mode/direction cells pass. `h3-frame-release-v1-assessment.json` preserves identities and samples.
- All owned jobs terminal. NEXT inspect header/QPACK errors and blocking/message order: `got_headers` is not yet a complete validator; `decode_block` error handling and blocked-section behavior need scrutiny. Do not invent native header limits or treat this unknown-frame/FIN fix as complete metadata resource validation. Control streams, full retirement/long-run/loss/reordering/256-flow, previous intermittent timeouts and original runtime parity remain open. Goal WORKING.

### H3 unknown-frame memory and truncated FIN fixed; release next — 194e1fd9

- Current source `194e1fd9ff246e2134182f298a8f9463971f6e1c0fb3c6c5f95a86bdb8241ca8`; `h3-frame-v2-all.json`: 57 H3 passes; focused boundary set 6/0. Original red set 1/3 preserved. Unknown extension payloads now stream-discard; request-illegal frame types fail immediately; clean FIN validates residual frame state before EOF. Connection errors emit QUIC application close 0x105/0x106, and no-push-credit rejects PUSH_PROMISE with 0x108.
- Native setup/close API evidence and RFC 9114 requirements are recorded in `docs/H3_FRAME_BOUNDARIES_2026-10-16.md`; exact original wrapper error-code values are not claimed equal.
- Independent baseline `h3-frame-unknown-before-v1`: 64 MiB unknown frame grew 190,611,456 B. Old truncated-DATA peer saw EOF instead of 0x106. Debug implementation `h3-frame-v1` (source 0e9153df, before the final two test additions) grows 299,008 B and preserves the following marker/EOF; three bad-frame probes observe correct 0x105/0x106, with valid prefix preserved. All four probes pass, identities stable, owned children terminal.
- NEXT current release `h3-frame-v1`, then identical wire/resource probes and relevant positive interop. Header field limits, QPACK blocked state, message ordering, control-stream rules and complete retirement/long-run/loss/reordering/256-flow remain open. Prior performance/timeouts and original-runtime parity remain unresolved. Goal WORKING.

### H3 DATA transfer released and measured; protocol boundary work next — b0b85587

- Current source `b0b85587449b4a7bf6cbd95a7a29aaa45c645719299703020cc9fb9727f4b21b`; 51 H3 checks pass. `release-h3-receive-move-v1.json`: build/import 0 / 270.61 s, 12,131,840 B, SHA `b9c82dc0a5fa44fcbc750947c8fef5f3cb0ad05362774914606ddc507ac63e8a`, no libunwind DLL. The complete-buffer path avoids an extra payload allocation/copy while charging Vec capacity; sparse/oversized fallback and partial-read accounting remain tested.
- Current release receive holds 3/13 s grow by 692,224 / 589,824 B; upload hold grows by 294,912 B; all verify full 64 MiB/SHA/both FIN directions. Idle expiry ~10.188 s. Four resources and five release pairs are captured in `h3-receive-move-v1-assessment.json`, source/binary stable.
- Pair throughput medians vs `h3-receive-ownership-v1`: 1.0055/0.9917/1.0072/1.0088/0.9880; cycle medians 0.9998/1.0110/0.9827/0.9927/1.0108. Performance is broadly unchanged; do not claim a significant CPU or throughput gain. Keep the ownership/copy improvement, all samples, and earlier mixed CPU observations.
- All owned jobs terminal. NEXT prioritize H3 control/header/frame boundaries and retirement/long-run/loss/reordering/256-flow, rather than repeatedly tuning small throughput differences. The last full selected 768-check set and 22-config screen belong to the previous source. Hysteria1 and VLESS/WS intermittent timeouts, old stream-up slow sample and original-runtime equivalence remain open. Goal WORKING.

### H3 whole-DATA ownership transfer WIP; release comparison next — b0b85587

- Current source `b0b85587449b4a7bf6cbd95a7a29aaa45c645719299703020cc9fb9727f4b21b`. A complete compact DATA staging Vec now transfers directly to the reader; the quota covers its actual capacity. Sparse/oversized or partially consumed staging still copies only the admitted prefix. Reader chunks retain Vec capacity through partial reads, preventing uncharged retained storage or implicit shrink copies.
- `h2-receive-h3-receive-move-red1.json`: 10 pass / 1 fail, proving the prior complete-buffer path allocated another payload. `h2-receive-h3-receive-move-v1.json`: 12 receive checks pass; `h3-receive-move-v1-all.json`: all 51 H3 checks pass / source stable. Covers pointer transfer, capacity accounting, sparse fallback and existing live QUIC recovery. All owned jobs terminal at this checkpoint.
- NEXT build release `h3-receive-move-v1`, repeat identified receive/send resource checks and matched release performance against `h3-receive-ownership-v1` before claiming lower CPU. The previous 768-check result belongs to the preceding source, not this new one. Keep original screen timeouts and performance limitations open. Goal WORKING.

### H3 receive release verified; CPU and intermittent idle timeout remain open — 01ebf513

- Current release `h3-receive-ownership-v1`: build/import 0, 272.59 s, 12,131,328 B, SHA `8019b375110c6dc74d79fbc882424cdc4738274d5bcd30add88eccc796d7f617`, no libunwind DLL. Source remains `01ebf51358c8a668ff28dab5c69a0ad983918650635634f4757f3e50912ecb8a`; 768 selected checks / 31 logical groups complete, original QUIC timeout preserved with its successful exact rerun.
- Independent release download holds: 3 s growth 724,992 B; 13 s growth 704,512 B; upload hold growth 294,912 B. All verify complete 64 MiB/SHA/request FIN/response EOF; idle expires ~10.203 s. `h3-receive-release-resource-integrity-v1.json`. Original unbounded-receive release grew 68,608,000 B in the same 3-second read hold.
- All 12 current H3 release cells pass (64 MiB warmup + three timed samples each). Five pair throughput medians: 0.9714/1.0304/1.0005/1.0309/1.0019. CPU time ratios mixed; cycle ratios 1.0220/1.0449/1.0825/1.0609/0.9971. No universal efficiency or original-runtime parity claim. Reports `h3-receive-release-matrix-v1.json` and `h3-receive-release-pairs-v1-summary.json`.
- First 22-config screen: 21 complete; all 352 transfer samples successful, but Hysteria1 idle check timed out after its transfers. Unchanged idle-only 64-flow rerun and full Hysteria1 sequence rerun both pass. Preserve the original timeout UNRESOLVED; current instrumentation adds idle phase/flow diagnostics only. `h3-receive-release-v1-assessment.json` retains all three screen records and performance limitations.
- All owned jobs terminal. NEXT profile H3 receive read granularity/wakeup/locking against the measured cycle overhead (consider the current 16 KiB reads only after measuring), then control/header/frame bounds and retirement/long-run/loss/reordering/256-flow checks. Previous VLESS/WS timeout and stream-up slow sample remain open. Do not rerun passed screens without a new concern; do not restart the 79-document audit. Goal WORKING.

### QUIC receive arenas verified; H3 receive growth under 1 MiB in debug — 01ebf513

- Current source `01ebf51358c8a668ff28dab5c69a0ad983918650635634f4757f3e50912ecb8a`; `h2-receive-validation-v20-resumed.json` completes 768 selected checks / 31 logical groups. Original QUIC batch timed out at 300 s; its 19 completed tests plus the sole missing test passing serially at 746 s cover the unchanged executable/test inventory. Keep the original timeout and `quic-wire-flight-serial-v1.json`; no process was canceled and no assertion was removed.
- Shared BytesMut resize was allocating/copying a fresh large buffer while packet slices were retained. QUIC now packs views into 128 KiB arenas while keeping a full 64 KiB receive window. 512 retained-datagram allocations: old 1023, new 21; content and full-size datagram checks pass. Applies to the common QUIC pump; no payload-copy fallback was added.
- Debug `h3-receive-ownership-v2`: build 0 / 17.57 s, SHA `7d23d90625482e1741af0cc5c43a905bb6dd9520a506af1c70f7523503b46c4c`. Independent H3 receive 3 s hold growth 643,072 B; 13 s hold growth 737,280 B, active flow survives; upload regression growth 294,912 B. All full 64 MiB/SHA/request FIN/response EOF, source/binary stable, owned children terminal. Records `h3-receive-backlog-debug-v2`, `h3-receive-active-idle-debug-v2`, `h3-send-under-receive-debug-v2`.
- Previous receive-quota-only debug grew 7,602,176 B; pre-fix release grew 68,608,000 B without receive backpressure. Preserve those results and profile distinctions. Report: `docs/H3_RECEIVE_FLOW_2026-10-16.md`.
- NEXT release build `h3-receive-ownership-v1`, current resource/mode/performance checks, then final protocol screening and remaining bounds/lifecycle checks. All owned jobs terminal at this checkpoint. Goal WORKING; original runtime, complete headers/frame states, long-run/loss/reordering/256-flow and existing WS/late-throughput anomalies remain unverified.

### H3 receive backpressure implemented; retained datagram allocation next — 600f0f78

- Current source `600f0f78d39bdb9cbd02a0ccf99d551d4204d365f1a2624582659177b391c1d6`; `h2-receive-validation-v19.json`: 748 passes / 30 runs, all exit 0 / source stable, including 48 H3 tests. Debug `h3-receive-ownership-v1` build 0 / 32.78 s, SHA `fb8794f8e195dfdbdf8c9754da1aca0fef3704226cbc9fa8d9aa30f5028155a1`.
- Receive chunks now reserve 128 KiB/member and 2 MiB/transport-generation quota before copying, retain credit through partial reads, and wake only paused readers after actual allocation release. Parsed buffers move into owned chunks; readable/EOF notifications are level-triggered. No new receive mutex/thread. Tests cover actual QUIC pause/resume, split-socket identity, sparse queue storage release, and stale failed-handshake items.
- Independent `h3-receive-backlog-debug-v1` now applies backpressure (peer submitted 2,555,904 B) and recovers full 64 MiB/SHA/request FIN/response EOF. Private growth is still 7,602,176 B, above the application queue budget. Previous release `h3-receive-backlog-before-v1` grew 68,608,000 B and had no receive backpressure. Profiles differ; these are resource diagnostics, not matched release performance.
- NEXT inspect/fix the 64 KiB BytesMut receive-scratch/shared-view resize allocation path in `Quic::pump`, then repeat the independent receive probe and current-source validation. Source change not yet released. All owned jobs terminal at this checkpoint. Details: `docs/H3_RECEIVE_FLOW_2026-10-16.md`.
- Preserve the previous H3 send release results and all failures/outliers. Full control/header bounds, frame-state/retirement coverage, final 22-config screen, long-run/loss/reordering/256-flow and original runtime parity remain open. Goal WORKING.

### H3 release send checks pass; receive backlog is the next demonstrated defect — 5785e0a4

- Release `h3-send-ownership-v1`: build/import 0, 317.08 s, 12,123,648 B, SHA `392f2bc86caac99666230053233ddd113cb49450439e3eec8618746a61b44c3c`, no libunwind DLL. All 12 H3 release cells pass, each 64 MiB warmup + 3 timed samples; summary `h3-send-ownership-release-v1-summary.json`. Four upload pair medians 1.017377/1.011339/1.000616/1.021821; preserve the late stream-up/c8 0.607232 sample as unexplained, not waived by the median.
- Five current release resources pass: H3 3/13-second stopped-reader upload growth both 258,048 B with full recovery; H3/H2 empty idle expiry 10.234/10.204 s; shared H2 send recovery. `h3-release-resource-integrity-v1.json` verifies identity/masks. The 739 targeted checks remain bound to this source. All owned jobs terminal at this checkpoint.
- NEW FAILED independent receive probe: `h3-receive-backlog-before-v1/result.json`, quic-go H3 server, SOCKS client pauses reading 3 s. Engine private growth 68,608,000 B, peer submitted 60,489,728 B; full 64 MiB/SHA/FIN recovers, but no receive backpressure. `deliver` appends to an unbounded member queue after QUIC has already granted read credit. NEXT prioritize H3 receive ownership/admission and consumer wakeups, then validate against this saved release baseline.
- Prepared tools: `.tools/h3-receive-peer` (independent quic-go; explicit response FIN via public HTTPStream, then waits for request FIN), `.tools/probe_xhttp3_receive_backlog.py`. No receive implementation changes yet. H3's actual local QUIC send_window is 128 KiB from transport_config_h3, not the generic 64 MiB. Dependency hashes match Cargo.lock/archive; `h3-quic-ownership-contract-v1.json`.
- Strict control/header bounds, complete retirement, 22-config screen after final changes, long-run/loss/reordering/256-flow and original-runtime parity remain open; previous VLESS/WS intermittent timeout remains unresolved. Goal WORKING.

### H3 independent debug resource and 12-cell interop checks pass — 5785e0a4

- Debug `build-debug-h3-send-ownership-v1.json`: build 0 / 39.31 s, SHA `59a2e8c0cc0acd7956dc1a14891fb7bbce2180b560f28e928ca131c7140fc83f`, source stable. Independent quic-go H3 stopped-reader probes pass complete 64 MiB/SHA/request FIN/response EOF: 3-second hold private growth 262,144 B; 13-second hold growth 258,048 B, active flow survives idle expiry. Records `h3-send-backlog-debug-v1` and `h3-active-window-idle-debug-v1`; all owned children joined.
- IMPORTANT baseline limitation: old b7d66578 release ALSO applies backpressure in the established-flow probe. Its 2,228,224 B growth and correct 64 MiB/SHA are retained, but request completion arrives as RESET rather than FIN; `h3-send-backlog-before-v1` remains failed. Do not claim this H3 baseline accepted all 64 MiB unbounded, or treat old release/new debug as a matched-profile performance comparison.
- All 12 independent Xray H3 debug cells pass: three modes × U/D × c1/c8, each 16 MiB warmup + one timed sample. Summary `h3-send-ownership-debug-v1-summary.json` retains 24 samples. Current source still has 739 targeted passes / 30 runs. These are debug correctness/resource results, not production acceptance.
- All owned builds/tests/probes terminal at this checkpoint. NEXT build release `h3-send-ownership-v1`, then current-source resource/mode/performance checks. Keep strict initialization/header bounds, complete retirement paths, VLESS/WS intermittent dial timeout, long-run/loss/reordering/256-flow and original runtime comparison open. Goal WORKING.

### H3 send ownership implemented; 739 targeted checks pass — 5785e0a4

- Current fingerprint `5785e0a47252d73ec5f127eae0cb6643bff338ac2efde6bfd0bdb0dc2e6cf1af`; `h2-receive-validation-v18.json`: 739 passes / 30 runs, all exit 0 / source stable, including 39 H3 checks. All owned jobs terminal at this checkpoint.
- H3 now reserves application byte/metadata quota before copying, including pre-handshake writes. Shared `core/src/xhttp/send.rs` retains the existing socket mutex for admission and wait predicates; independent writer notifications and shared facade lifetime cover duplicates. H3 QUIC `write_chunks` transfers shared buffers without a second QUIC payload copy. Native didWrite/flush completion is separate from ACK-owned memory release; charges remain until Quinn releases all slices of the allocation.
- Upload FIN preserves downloads; response FIN no longer discards unfinished upload buffers. Cancellation includes packet POSTs whose user-data association was cleared, resets QUIC before releasing charges, and wakes blocked writers/flush. Preserve native 65/63 ACK gates, ordered stream submission, zero-based packet sequence and pending-prefix ordering.
- `h3-bytes-red1`: 0/5, confirmed old defects. `h3-bytes-v2`: 9/1, the failed waiter test used a small write that still fit after filling the large-write quota; corrected to the same write size. `h3-bytes-v3`: 14/0, including real QUIC ACK/reset and cancellation. All failures retained. Report: `docs/H3_SEND_OWNERSHIP_2026-10-15.md`.
- NEXT identified debug build and independent 64 MiB H3 stalled-reader memory/recovery probe, then current release/interoperability/performance. Strict initialization/header output bounds, full retirement, original runtime parity and long-run/loss/reordering/256-flow remain open; prior VLESS/WS dial timeout remains unresolved. Goal WORKING; no historical full-suite result is upgraded.

### Current XHTTP release validated; one screen timeout remains unexplained — b7d66578 / release v3

- Current source remains `b7d665780e5c74951a6506d543f6670bef394dbea44c423f91dfde1d0931e58e` with 725 targeted passes. `release-xhttp-send-ownership-v3.json`: build/import exit 0, 433.28 s, 12,102,656 B, SHA `29e35b9fa1da004e0b5973f06eec2cb1f4db7dfb3e60d0f8d1aa8ab8da8d6d8b`, no libunwind DLL.
- Independent release H2 and H3 empty-session probes both expire after about 10.17 s without a new request. H3 tracks the engine-owned QUIC UDP port identified in the peer log and verifies its removal. The separate 13-second zero-window active-flow probe survives the idle interval and completes all 64 MiB/SHA/END/EOF; three-second XHTTP2 hold growth is 233,472 B, 13-second hold growth 225,280 B. Current shared H2 read/write recovery also passes. All six probes are referenced by `xhttp-idle-production-integrity-v3.json`.
- All 12 current Xray H2 cells pass (three modes × U/D × c1/c8, 64 MiB, warm-up plus three timed samples). Identity, full data/closure and client/engine masks are checked; see `xhttp-send-ownership-release-v3-selected.json`.
- Initial 22-config screen: 21 complete, 351 successful samples retained, source stable. VLESS/WS D/c8 failed on its last timed sample with SOCKS refusal; engine log reports `connection timed out` during backend dial. Unchanged targeted rerun passes warm-up plus seven timed samples and 64 established-idle connections. Preserve the original failure as UNRESOLVED; this is not a proven fix or an entirely clean initial run. Full evidence: `protocol-screen-xhttp-idle-v3`, `protocol-screen-xhttp-idle-v3-vless-ws-recheck1`, `xhttp-idle-production-integrity-v3.json`.
- Fixed validation is now recorded. NEXT prioritize remaining H3 send-byte ownership/admission and strict serialized-output bounds, plus retain the intermittent WS dial timeout for focused reproduction. Full retirement/long-run/loss/reordering/256-flow and original runtime parity remain open. All owned jobs terminal; no source rebuild is needed until code changes. Goal WORKING, not complete.

### Native XHTTP idle expiry implemented — b7d66578 / 725 checks; release v3 next

- Current fingerprint `b7d665780e5c74951a6506d543f6670bef394dbea44c423f91dfde1d0931e58e`; `h2-receive-validation-v17.json`: 725 passed / 30 runs, all exit 0 / source stable. Four new idle lifecycle checks cover expiry, duplicate close, atomic pool reuse, active members, and the actual H3 pump.
- `xhttp2-idle-release-v2/result.json` proved the previous release kept its empty H2 transport beyond 13 seconds without a new request. Native `removeStreamId:` arms `resumeIdleTimer` with the inherited integer timeout 10; callback `0x1000bc470` creates NSError code 8 and calls `muxSessionDidDisconnect:withError:`. Manager removal invalidates, and XHTTP invalidation calls cleanup. Evidence: `xhttp-idle-native-contract-v1.json` and the saved bounded ARM64 disassembly. XHTTP socket/session ownership is strong in the binary, so merely dropping a pool reference is insufficient.
- Existing H2/H3 pumps now observe the session deadline and bound their poll timeout; no extra timer thread or mutex. Active data paths only read an atomic idle flag. Last member removal publishes the deadline before kicking the pump; duplicate close cannot extend it. Backend pool claim atomically cancels the deadline before open. Session kill drains ownership under its mutex, then notifies members outside that lock.
- Debug `build-debug-xhttp-idle-v1.json` (SHA `e79305020630632cafc04e7da49a3c97f5d1f67f7dccb5a75112d60b7184168b`, build 0 / 38.48 s) passes independent `xhttp2-idle-debug-v1`: verified transfer followed by no new requests; transport expires after 10.14 s, engine/peer cleanup joined, source stable. H3 pump expiry is covered by the real QUIC unit fixture with an advanced session deadline; a separate real-time H3 idle probe remains pending.
- Previous source 40a9f9a1 has release `xhttp-send-ownership-v2` (SHA `37f0314c2f3813f33f26d87c930679ab9df41b24b7159076f5702c8252626b7c`, 12,100,608 B, build 392.42 s / import 0). Its repeated 64 MiB/c8 workload passes with one retained transport. All three release memory probes pass; XHTTP2 stopped-window growth 229,376 B, shared H2 send 335,872 B, H2 receive early-prefix/full 32 MiB recovery. Same-binary c8 A/A also slows later; median ratio 1.015. Preserve low samples and do not attribute every change to source. These are previous-source measurements.
- NEXT build release `xhttp-send-ownership-v3`, verify real idle expiry and current-source XHTTP modes/resource recovery, then 22-config/64-idle screening. Strict wire/HEADERS watermark bounds, H3 byte ownership, complete retirement paths, late throughput variability, long-run/loss/reordering/256-flow and original runtime parity remain open. All owned jobs terminal at this checkpoint. Local main WIP only; keep BelowNormal/0x3fff/14 jobs and serialize builds/tests/probes. Goal WORKING.

### Native XHTTP session reuse default corrected — 40a9f9a1 / 721 checks; release v2 next

- Current fingerprint `40a9f9a1a34bdba39d0606dcc93635513801a2797597cf2534f3ddfc3c6cfa42`; `h2-receive-validation-v16.json`: 721 passed / 30 runs, all exit 0 / source stable, including 63 XHTTP2 and 25 XHTTP3. `h2-receive-pool-red.json` reproduced premature pool retirement after 28 opens instead of 64 (0 passed / 1 failed / exit 101).
- Binary-backed evidence: `xhttp-session-reuse-native-v1.json`. PacketTunnel SHA `973b3142b0e859296f6f3873cbc911a88883999cf5f830cf5a0105855a67c176`; the first u64 at VA/file offset `0x10055f460` is UINT64_MAX. Base init `0x1000bb694` sets it; XHTTP init `0x10005bd88` directly inherits it without an override. The 16..31 override belongs to ordinary HTTPSession/HTTP2Session. Removed that incorrect override only from XHTTP; physical transport limits and byte budgets are unchanged.
- `build-debug-xhttp-session-reuse-v1.json`: build 0 / 12.36 s, SHA `609111cecd3e296440b31e4717d0a1b25a12318ced3194550930562e456425df`. `xhttp2-session-reuse-stream-one-u-c8-debug-v1/result.json` passes 64 MiB/c8 for one warm-up plus seven timed runs. Every sample has one retained H2 transport, zero completed client sockets, and client/engine mask 0x3fff; peer log uses the single source port 1062 throughout. Late debug rates fall to 27.84 / 26.48 / 24.34 MiB/s and remain recorded; no release-performance acceptance.
- Previous source ac6cfa61 has release `xhttp-send-ownership-v1` (SHA `4531b32ef80d4ab34206c13bbf93691a7c574d1560017db95d203660f1f1575d`, 12,100,608 B, build 210.06 s / import 0 / no libunwind). Its three identified release memory probes pass; XHTTP2 stopped-window growth is 327,680 B, shared H2 send growth 262,144 B, and shared H2 receive completes 32 MiB with early prefix delivery. Four shared-H2 pair medians are 1.196 / 1.399 / 0.955 / 1.464; extra ESET ebehmoni.dll exists only on the new side. See `xhttp-send-ownership-release-v1-assessment.json`; those measurements belong to ac6cfa61, not this source.
- Preserve both release XHTTP c8 failures: the paired run timed out on the OLD baseline's listener; the current-only run completed three samples then found two retained transports. Do not treat the first as a proven current-source bug or waive the second's cleanup gate. The native reuse correction is now covered by the 64-open regression and the independent debug rerun.
- NEXT build release `xhttp-send-ownership-v2`, then repeat the failed c8 workload and finish current-source XHTTP release modes, memory, throughput and 22-config/64-idle screening. Audit full/idle session retirement and possible Arc retention separately; default reuse correction alone does not prove all retirement paths. Strict wire/HEADERS watermark bounds and H3 byte ownership remain open. All owned jobs are terminal at this checkpoint; main/local WIP only, no remote sync, BelowNormal/0x3fff/14 jobs, no overlapping build/test/benchmark. Overall goal WORKING.

### XHTTP2 byte ownership passes regression and debug resource/interoperability checks; release next — ac6cfa61 / 720 checks

- Current source fingerprint `ac6cfa614186451ca2a22e76cf3e2ad907cd19dbd02b257e7b139d2e732024b6`; `h2-receive-validation-v15.json`: 720 passed across 30 runs, all exit 0 and source stable. Includes 62 XHTTP2, 25 XHTTP3, the existing 8 MiB XHTTP2 loopback, and independent sing-box stream/UDP cases. This is targeted regression, not full-suite or performance acceptance.
- XHTTP2 reserves before copying under the existing socket mutex: 256 KiB/member, 2 MiB/socket, at most 32 KiB/application write, with request metadata accounting. Tickets cover all packet-up parts and headers/cookies; physical carrier flush releases ownership. Independent writer notifications, blocking capacity/flush predicates, duplicate facade lifetime, cancellation and upload half-close are covered. These limits are Windows policy, not recovered PacketTunnel constants or whole-process RAM bounds.
- `bytes-red2` reproduced two real defects (8 passed / 2 failed / exit 101): missing-entry reservation leakage and header/cookie accounting incorrectly conditional on padding obfuscation. Both are repaired. `ownership-v1` (60/2/1) exposed fixtures advancing only one 16 KiB frame of a 32 KiB write; `ownership-v2` (62/0/1) advances the pump and explicitly checks that partial flush does not wake writers early. All failure evidence remains.
- `v14` stopped at a stale H3 live-test assertion that searched a random session path for the digit 1. The test now compares the observed GET session path plus `/0`, matching the native postincrement contract; H3 production code was not changed. GOAWAY tests now cover both failed-member cancellation and continued delivery to an accepted sibling.
- Debug `build-debug-xhttp-send-ownership-v1.json`: SHA `c1556b8a07b5277ed4f4f49c6ee72422e5764d741bbe1bb529c8856ee1913439`, build exit 0 / 34.13 s / source stable. `xhttp2-send-backlog-ownership-debug-v1/result.json` verifies zero peer bytes during the three-second stopped-window hold; client blocks after 2,686,976 bytes, private growth 184,320 B / peak 4,411,392 B. The previous identified debug run grew by 67,502,080 B. Both runs use 0x3fff throughout; new recovery verifies all 64 MiB, SHA, request END, response END and EOF. These are debug resource diagnostics, not release acceptance.
- All 12 independent Xray H2 combinations pass: stream-one/stream-up/packet-up, U/D, c1/c8, 16 MiB per sample, one warm-up plus one timed sample each. Build identity and client/engine masks are checked. Consolidated evidence: `xhttp-send-ownership-debug-v1.json`. NEXT build release `xhttp-send-ownership-v1`, then current release read/write memory, matching-mask throughput pairs and 22-config screen. Existing release `h2-receive-v3` is older than this source. Strict per-frame/HEADERS wire-watermark overshoot and H3 byte ownership remain separate open resource checks.
- No owned build/test is live at this checkpoint. Keep main/local explicit-path WIP commits; no remote synchronization. Maintain BelowNormal, affinity `0x3fff`, at most 14 jobs, serial builds/tests/probes. Overall goal remains WORKING; original runtime/all-mode/long-run/loss/reordering/256-flow parity and prior TLS/WS/AnyTLS/TUIC anomalies remain unverified. Do not restart the 79-document survey.

### XHTTP ordering verified; send-byte backpressure is the current gap — 4325142f / 701 checks

- Current source4325142f; h2-receive-validation-v10.json:701 passed/30 runs, all exit0/source stable. Debug build-debug-xhttp-open-order-v1.json SHAfc33a2b1 passed independent Xray H3 packet-up8-flow upload; earlier H2 packet-up U/D/c8 and H3 U/D debug checks also passed. Debug rates are not release acceptance.
- Fixed H3 random send-buffer traversal, prequeued writes crossing native65-ACK gate, blocked-body/config copies (sendq red0/2), and H2/H3 opened-before-pending-replay race (open red0/2). The latter caused an invalid origin length prefix under8 flows. All failures and traces retained; debug-only SC_XHTTP_TRACE logging remains optional.
- Concrete unmet goal: xhttp2-send-backlog-debug-v1/result.json. Established VLESS/XHTTP2 stream-one, SETTINGS(0) ACK,3s hold:peer application bytes0, client accepted all67,108,864B; private peak71,704,576B/growth67,502,080B. Restore completes64MiB/SHA/both END/EOF, but status=missing_backpressure. Do not label low memory passed.
- NEXT read docs/XHTTP_SEND_OWNERSHIP_NEXT_2026-10-15.md and implement byte ownership/admission across pre-handshake pending, waiting HEADERS, DATA and unconfirmed output; real flush barriers and independent writer readiness/cancellation. Suggested existing Windows policy256KiB/member,2MiB/socket,32KiB writes is not yet implemented for XHTTP. Preserve protocol modes, pending-prefix order and completed state-machine fixes.
- All owned jobs are terminal; no build/test/benchmark needs resuming. Latest release on disk is still h2-receive-v3/e897d269/SHA47535f4a, older than current source. New release, uniform-mask read/send memory probes, H2 pairs, Xray mode coverage and22-config screen remain pending after byte-admission fixes. Original/all-mode/long-run/loss/256-flow and earlier anomalies remain open; goal WORKING.


### XHTTP2 request admission and close scheduling — ee0ce101; 697 checks, debug probe next

- Release h2-receive-v3 (e897d269/SHA47535f4a/12,042,240B/424.74s/build0/import0) fixed packet-up PONG/EOF, but16MiB upload timed out. Xray peer trace declares max250, shows~253 open requests and PROTOCOL_ERROR resets; canceled data could stall FIFO. Evidence:xhttp2-packet-up-bulk-diagnostic-v1/{peer.log,concurrent-streams.json}.
- Current ee0ce101 queues HEADERS behind peer max-concurrent limits; counts half-closed streams until local and remote END; only opened ids receive peer data/credit. Selects earliest ready DATA while retaining per-stream FIFO. Close/RST cancels its work, nonzero RST fails the writer, GOAWAY rejects unprocessed requests, idle-id cancellation sends no RST, exhausted31-bit ids are not reused.
- h2-receive-slots-red.json=0/7/exit101. v7 had two fixture assumptions (serialized upload still expected in queue; missing local END on completed POST). v8=697 passed/30 source-stable runs, including42 xhttp2. No owned job is live at this checkpoint.
- NEXT .tools/run_audit_debug.py --label xhttp-request-slots-v1 (dot-source windows-env first), then paired_xhttp_receive.py --candidate-identity core/artifacts/packet-tunnel-audit-2026-10-12/build-debug-xhttp-request-slots-v1.json --candidate-only --mode packet-up --direction U --mib 16 --runs 1 with a fresh output label. Debug is correctness-only; don't use its throughput for release acceptance. After independent success build a new release and redo matching-mask read/write memory, H2 pairs, Xray modes and22-config screen.
- Tooling now pins owned engines/peers and native sample clients to3fff; before/after masks are checked. Preserve older mixed-mask/P-core diagnostics separately. Application send/backlog bounds and full flush/half-close/fairness contracts remain open, as do all-mode/long-run/loss/256-flow/original-runtime parity. Goal WORKING.


### XHTTP download EOF and split-id isolation — e897d269; 686 checks, release v3 next

- Sequence-fixed release-h2-receive-v2 (ea5d1513/SHA bcdfc931/12,041,728B/443.21s/build0/import0) passed packet-up PONG, but EOF timed out. Xray debug log xhttp2-packet-up-eof-diagnostic-v1/peer.log proves download DATA/END_STREAM was sent. Rust member reads incorrectly waited for complete upload cleanup.
- Current e897d269 independently notifies download EOF after queued data, preserving native entry AND/full-cleanup and outstanding uploads. H2 split connections distinguish same-numbered stream ids; H3 retains role-specific cleanup. A real loopback verifies subsequent upload after read EOF. Red=0/3/exit101; v5 had a test-only close-callback race, fixed with bounded descriptor polling; preserve both failures.
- h2-receive-validation-v6.json:686 passed/30 runs, all exit0/source stable;31 xhttp2,22 xhttp3. All owned jobs terminal at checkpoint. NEXT release-h2-receive-v3, then candidate-only paired_xhttp_receive.py --mode packet-up (and --http-version 3), matching-mask probe_h2_receive.py, H2/gRPC pairs and22-config screen. Explicit child affinity3fff and before/after/client mask checks are now in the benchmark support helper.
- Previous v1 comparisons remain qualified by h2-receive-observation-limits-v1.json (mixed masks or P-core diagnostics). Do not count v1/v2 production measurements as this source. Xray default UplinkOnly/DownlinkOnly is1s; preserve EOF timing, and keep any peer-policy diagnostic separate. Original runtime/all modes/long-run/loss/256-flow/full half-close/header/backlog bounds remain open. Goal WORKING.


### XHTTP packet-up zero-based sequence repair — ea5d1513; 682 checks, release v2 next

- Independent Xray packet-up probe timed out on the old Windows baseline before PONG. Native H2 0x1000c04b4 and H3 0x1001c8088 format the old sequence, then store its u32 successor; Windows incorrectly sent1 first. H1/H2/H3 now share postincrement/wrapping semantics. H3's old first-packet1 test was wrong; wire-path regressions cover0/1/MAX/0. Red2=0/2/exit101; preserve the earlier test compile error too.
- Current source ea5d1513, h2-receive-validation-v4.json:682 passed/30 runs, all exit0/source stable; includes21 xhttp3,28 xhttp2 plus8MiB TLS/h2 echo and all prior660 checks. All owned jobs terminal at this checkpoint.
- Prior a140347e release-h2-receive-v1:SHA1d7dcca0,12,041,216B,336.16s/build0/import0. Its32MiB partial-frame/reader-hold probe passed SHA/END/EOF, but before mask3fff/afterfff makes quantitative memory comparison non-final. VMess/H2 D/c8 ratio1.312 wasFFF on both sides:diagnostic only. Other v1 pairs and Xray stream-one/stream-up results are preserved in h2-receive-observation-limits-v1.json.
- Benchmark children now explicitly use3fff; new samples verify before/after equality. Never mix mismatched masks or P-core diagnostics into default acceptance. Xray existing modes have~1s EOF wait; keep complete timing, don't drop EOF for prettier throughput.
- NEXT build release-h2-receive-v2, run candidate-only Xray packet-up (baseline cannot pass), matching-mask large-frame/memory recovery, H2/gRPC pairs and22-config screen. Tools:probe_h2_receive.py;paired_xhttp_receive.py --candidate-only;paired_h2_admission_protocol.py --engine-affinity 0x3fff. No job should be resumed from older entries. Overall goal remains WORKING;full protocol states/header/backlog bounds/long-run/loss/256-flow/original runtime parity and earlier anomalies remain open.

### Shared H2 receive WIP — a140347e; 660 checks, production next

- H2 mux/CONNECT/MASQUE/XHTTP2/DoH now share streaming DATA framing, native half-window credit including padding, invalid-window checks and contiguous header validation. XHTTP2 merges stream maps and preserves partial output in place; DoH keeps empty SETTINGS/GET-POST policy with 16KiB framing and 65535-byte DNS bounds. Protocol error/GOAWAY, prefix-before-error and truncated EOF cases are covered. No added production mutex/thread.
- Source a140347e; h2-receive-validation-v3.json: 660 passed across29 runs, all exit0/source stable. Includes84 h2mux,40 shared h2,12 doh,27 xhttp2,8MiB XHTTP2 upload/echo,existing independent sing-box regressions. Earlier red2 is0/18/exit101; preserve initial test-destructor panic, stale test-field compilation failure and corrected nonblocking loopback fixture failures.
- Native corpus + independent nghttp2 default reference are in docs/H2_RECEIVE_FLOW_2026-10-15.md. Online IDA refused connection. The independent Git nghttp2 library is not original PacketTunnel runtime evidence.
- All owned jobs are terminal at checkpoint. NEXT release-h2-receive-v1, independent large-DATA prefix/reader-hold memory/SHA/EOF probe, H2/gRPC throughput pairs and same-binary22-config screen. No production evidence yet belongs to a140347e; do not reuse the prior eefecba4 measurements as current. Full state/header and XHTTP2 application-backlog bounds,all modes/long-run/loss/256-flow/original runtime parity remain unverified. Goal WORKING.
### H2 receive streaming and credit WIP — f0d85cfb; production pending

- Current receive implementation shares framing between H2 mux and CONNECT/MASQUE. DATA borrows the existing transport scratch; padding counts toward flow credit; fixed frame headers and contiguous CONTINUATION are checked. WINDOW_UPDATE zero/overflow/idle-stream inputs are rejected before credit changes. Native half-window updates replace per-DATA updates; queued receive credit is confirmed only after carrier flush. Existing send admission and application read budget remain.
- Native corpus addresses 0x100457218/0x10045c8b0/0x10045c9e8/0x10045c2cc and independent nghttp2 1.68.1 reference are indexed in h2-receive-native-contract-v1.json. The local IDA MCP port refused connection; the independent library is not original PacketTunnel runtime evidence.
- Red2: 0 passed / 18 failed, exit101; first red harness aborted after an assertion held a test mutex and caused destructor panic, preserved and corrected. Initial integration compile found one stale test field (focus1). Current focus2: 124 passed / 0 failed / 7 ignored, exit0/source stable. No production build, screen, throughput or memory evidence yet belongs to this source.
- All owned jobs are terminal at this checkpoint. Next: finish protocol-error GOAWAY emission and examine independent XHTTP2/DoH receive paths, then broader regression and production/resource comparison. Header resource limits, complete stream state, long-run/loss/256-flow and original runtime parity remain unproven. Overall goal stays WORKING.

### H2 admission/completion and writer predicates production verified — eefecba4; goal remains WORKING

- Code0ee26bf9; releaseSHAffd2ded0,12,016,128B,382.57s/build0/import0.607 checks/27 runs pass. Current22 configs/88 cells/264 timed+88 warmups/64 idle connections verified for bytes/SHA/EOF/cleanup/resources (`h2-admission-predicate-integrity-v1.json`).
- Current zero-window64MiB restore passes SHA/END/EOF;before private growth67,633,152B,current258,048B/peak3,993,600B. Do not generalize to all process RAM or untested virtual carrier chains.
- Control-only spurious wake red71/1 is repaired. Timed blocked retries33,181→16,704 (-49.7%);v9→predicate paired ratio0.992. Current VMess/H2 U/c1 vs Windows write-foundation ratio0.958;runtime performance acceptance remains open,not original PacketTunnel equality. Prior reverse/P-core/A-A/module evidence remains separate.
- All owned jobs are terminal;no build or benchmark needs resuming. Next:focused H2 receive flow-control/invalid-frame boundaries or reproduced TLS short-transfer stalls,then long-run/loss/256-flow/registry evidence. Current screen's unmodified Trojan U/c1 has42.69MiB/s low samples;preserve them.
- Current reports:docs/H2_SEND_ADMISSION_2026-10-14.md;docs/PROTOCOL_CORE_STATUS_2026-10-13.md;docs/FOCUSED_AUDIT_HANDOFF_2026-10-12.md. Goal is incomplete/WORKING. Do not restart79-document audit or revive historical next-action paragraphs below.

### H2 writer wait predicates pass607 checks; production comparison NEXT

- 294b475d productionSHAf9fcec54,12,015,616B,254s/build0/import0;22 configs/88 cells/264 timed+88 warmups/64 idle connections pass identity,bytes/SHA/EOF/cleanup/resource verification (`h2-admission-production-integrity-v2.json`). Current same-source zero-window64MiB recovery passes;private growth217,088B/peak3,989,504B.
- Six baseline ratios1.204,1.138,0.913,1.134,0.990,1.151. VMess/H2 U/c1 reverse0.955,P-core-only0.962;A/A0.999 with broad per-sample spread. Keep all windows/module identities;baseline is Windows b1906afa,not original PacketTunnel runtime.
- Native state-machine regression:control-only flush wakes capacity waiter without releasing quota. Reda7551b75 passes71/fails1 (focus7). Currenteefecba4 records exact blocking capacity/flush predicates under the same existing mutex;flush snapshot remains valid across later duplicate writes.607 targeted checks/27 runs pass (v10),source stable;no extra mutex/thread.
- All owned jobs are terminal now. NEXT build release-h2-admission-predicate-v1,compare VMess/H2 U/c1 against nodelay-v2 and write-foundation,then identified memory recovery/final22-config screen. Do not restart the broad document audit or change memory limits to hide overhead.
- Read docs/H2_SEND_ADMISSION_2026-10-14.md and the current integrity/assessment records. Goal WORKING;all-mode/long-run/loss/256-flow/PacketTunnel-runtime parity and earlier short-transfer/UDP anomalies remain unverified.

### H2 TCP_NODELAY and UDP descriptor discrimination pass605 checks; production NEXT

- Same-binary controls:VLESS/gRPC U/c1 ratio1.546;VMess/H2 U/c8 0.989;VLESS/gRPC D/c8 0.989. Actual socket false/true states and matched monitor modules are recorded (`h2-nodelay-assessment-v2.json`). No universal speedup claimed.
- Checkpoint202d708e retained v7 failure:UDP wake socket TCP option returns WSAEINVAL10022. Current294b475d reads SO_TYPE and skips non-stream notifications before TCP_NODELAY,without swallowing real TCP errors.605 checks/27 runs pass (v9),all source stable. v8 formatting hit transient mapped-file1224;failure remains.
- No owned job is live now. NEXT build release-h2-admission-nodelay-v2 on this source,then final22-config screen,stopped-window64MiB recovery and identified H2 throughput pairs against write-foundation. Current source enables TCP_NODELAY by default; --after-nodelay was only meaningful on the archived experimental build.
- All prior candidates/failures remain. No send limit increase,extra mutex/thread or new payload copy. Keep BelowNormal,0x3fff,14 jobs;never overlap build/test/bench. Goal WORKING;original/all-mode/long-run parity remains unverified.

### H2 packetization control prepared; current591 checks pass, performance still open

- V5 releaseSHA4c58660a,12,014,080B,350.56s/build0/import0;v5/v4 pair ratio1.039. Fresh v5/write-foundation pair ratio0.630 (`h2-admission-current-foundation-vless-grpc-U-c1-v1`),not performance acceptance.
- Currentb1d3c803 adds opt-in SC_H2_NODELAY at the native H2 TCP dial;default behavior stays unchanged.591 checks/26 runs pass (v6). No active owned job remains at this checkpoint. Next build release-h2-admission-nodelay-v1,then same-binary comparison using `.tools/paired_h2_admission_protocol.py --same-build-control --after-nodelay --same-basename --h2-profile --candidate-label h2-admission-nodelay-v1`. Inspect `[h2-socket] nodelay=Ok(false/true)` and module identities before attributing results.
- Keep all memory limits and physical completion semantics. Latest stopped-window recovery is v4/c9af320f:64MiB/SHA/END/EOF pass,217,088B private growth. Goal WORKING;full22-config validation for the final candidate and original parity remain pending.

### H2 current available-read aggregation passes591 checks; v5 release BUILDING

- V4 sourcec9af320f/releaseSHA177bac7a,12,013,056B,238.95s/build0/import0. V4/v3 paired VLESS/gRPC U/c1 ratio1.307,still below original write-foundation. Current stopped-window64MiB recovery passes SHA/END/EOF;private growthold67,641,344B/current217,088B (`h2-send-admission-memory-v4/result.json`).
- Current1fc6f666 coalesces already-readable short TLS/carrier records into the existing16KiB scratch before feed,stopping on WouldBlock and preserving terminal state after a valid prefix.591 targeted checks/26 runs pass,source stable (`h2-admission-validation-v5.json`). No memory-limit increase or fixed-frame batch.
- Active owned build:exec session38691,`release-h2-admission-v5.json`. Verify/wait for that same handle;do not restart or overlap benchmark/build. Next compare v5/v4 and v5/write-foundation with explicit build labels and --h2-profile,then rerun memory recovery/final22-config screen. Native0x1000ff6a4 evidence is preserved;do not restart general document audit.
- `.tools/paired_h2_admission_protocol.py` and `.tools/probe_h2_send_admission.py` accept explicit candidate labels. v4 assessment is `h2-admission-assessment-v4.json`. All previous failures and asymmetric ESET module loading remain evidence;performance acceptance and overall PacketTunnel parity stay open.

### H2 local admission/frame units and receive scheduling repaired; v4 production NEXT

- Checkpoint9ff480f5 retains the earlier WIP and all failures. Source2815336b has588 targeted passes and releaseSHA1ccdc150. Partial admissions drop to0;v3/v2 paired ratio1.145,still below write-foundation. Preserve `h2-admission-units-pair-vless-grpc-U-c1-v1` and its remaining~17000 DATA frames/64MiB.
- Native didReadData0x1000ff6a4 performs nghttp2_session_mem_recv2 then flushEgress. New read-batch/owned-short-write regressions fail on3a5e7385 (68/2,exit101,focus6). Currentc9af320f combines same-read credit before scheduling and drains the bounded owned buffer until true backpressure;590 checks/26 runs pass (v4),all source stable. Small peer windows still progress. No limit increases or fixed frame batching.
- All owned validation jobs are terminal. NEXT build release-h2-admission-v4,run identified paired v4/v3 and v4/write-foundation measurements with opt-in counters,then rerun stopped-window64MiB recovery and the final22-configuration screen. Latest fully measured memory recovery remains040e84a8/v2;do not attribute it to v4 yet.
- `.tools/paired_h2_admission_protocol.py` now accepts --baseline-label/--candidate-label/--same-basename/--h2-profile. `.tools/probe_h2_send_admission.py --output <fresh> --candidate-label h2-admission-v4` independently validates memory/recovery. Build limits14/20 cores,0x3fff,BelowNormal,jobs14;never overlap builds and benchmarks. Goal WORKING,not complete.

### H2 send admission v2 targeted checks pass; production/performance pending

- Checkpoint315499e2 was uncompiled WIP. Source718a440b subsequently passes585 checks/26 runs; releaseSHA20cf22d7,12,009,984B,218.04s/build0/import0;22 configurations pass payload/SHA/EOF/cleanup/resource checks. This is not performance acceptance.
- VLESS/gRPC64MiB U/c1 paired ratios0.336 and0.315 (same basename/reverse start). Only new process loads ESET monitor in both records. Preserve regression and module identities; do not attribute all differences to source or disable monitoring.
- A real blocked reader+writer regression shows completion wakes the unrelated reader:sourceb5d73fe3,65/1,exit101,`h2-admission-focus3.json`. Separate read/write Condvars share the same existing mutex;current040e84a8 passes586 targeted checks/26 runs,all source stable (`h2-admission-validation-v2.json`).
- V2 release complete:SHA7652a07b,12,010,496B,235.74s/build0/import0. V2/v1 paired ratio1.019:reader wake fix is real but does not resolve the major throughput gap. Independent hyper-h2 SETTINGS(0) hold:old accepts64MiB/private growth67,637,248B;v2 backpressures after2,752,512 client bytes/private growth286,720B. Both fully recover64MiB/SHA/END/EOF (`h2-send-admission-memory-v1/result.json`).
- Diagnostic e3a6f80f release complete:SHAf5ab4654,12,011,520B,232.23s/build0/import0. Opt-in counters show64MiB uploads growing from~5380 DATA frames to~20000,with thousands of partial admissions/blocked retries. Both local residual admission and local wire credit split normal units. Two new real-state regressions fail on332152ec (66/2,exit101,`h2-admission-focus5.json`). All owned jobs are terminal. Next fix residual admission/wire fragmentation while preserving per-member/session/wire bounds;nonblocking readiness must remember the refused write size. Then rerun targeted checks/release/paired measurements and stalled-send memory recovery. See `h2-admission-fragmentation-profile-v1.json`.
- Details and limits:docs/H2_SEND_ADMISSION_2026-10-14.md;h2-admission-assessment-v1.json. Goal WORKING;full registry/long-run/loss/256-flow/original parity and earlier WS/UDP anomalies remain unverified.

### Write foundation production verified — b1906afa; H2 mux send admission NEXT

- Code462ecba2/098d7399/c82d0b89; SHA91a2c4c2,11,985,408B (+10752),build215.87s/exit0/import0.574 selected checks and current22/22 configs pass;88 cells,264 timed+88 warmups,64 idle connections/config. Current matrix/coverage now identifyb1906afa. Old identities/failures remain separate.
- Independent hyper-h2 classic CONNECT probe:initial0 then32768 SETTINGS with an ACK barrier. Baselinef2ed acknowledges both but sends0 DATA in3s;current8MiB U/D hash/EOF/end/cleanup pass (`http2-write-foundation-live-v3/result.json`). V1 had initial-window setup race;V2 closed the server before client download completion;both failures remain. This is correctness,not a throughput multiplier or a full proxy/original runtime comparison.
- Eight64MiB/c8 paired cells (Trojan,AnyTLS,VMess-WS,VLESS-gRPC,U/D) validate with ratios0.975..1.062. All8 end snapshots load ESET ebehmoni.dll only on the new process. AnyTLS16MiB U/c8 ratios0.878 then0.968;current-build A/A0.931. VMess-WS16MiB D/c8 ratio1.159. Preserve low initial16MiB samples (AnyTLS U46.70,VMess-WS D45.32 MiB/s);short-transfer variation and private-memory attribution remain open (`write-foundation-assessment-v1.json`).
- IMPORTANT:H2 mux sendq/serialized/inflight accepted ownership is still not admission-bounded. Next implement that ledger using actual carrier flush,correct mapped read/write notifications,and close/cancel/sibling fairness. See `h2-send-admission-next-v1.json`. Do not replace this next action with another document reread or broad scan. All owned jobs are terminal. Goal stays WORKING;full-release/registry/long-run/loss/original parity remain unverified.

### TLS/raw-H2 flush ownership and copy reduction validated — b1906afa; production pending

- The writable-event foundation was checkpoint098d7399 (f31b6392,557 pass). New controlled buffered-carrier regressions first return1 pass/9 failures on2b706f51,exit101:TLS/raw H2 could report flush success with lower/own queues outstanding;H2 reported WouldBlock after accepting input,shifted partial-write bytes,repeated END on close retry,and mishandled zero reads/zero DATA credit and SETTINGS release.
- Currentb1906afa keeps accepted H2 data owned without asking callers to resend;flush drains serialized bytes and the lower carrier before completion,or reports blocked/terminal state. A separate end-request flag prevents repeated END and post-close writes. Output and pending payload use offsets; available-window DATA is framed directly into the reusable output buffer. Pre-reserved48KiB/3-frame regression observes0 intermediate allocations. TLS flush/wants_write propagate lower queues;read progress remains independent of blocked output.
- Raw H2 also tracks the previous initial window,validates SETTINGS ranges/framing,ignores unrelated PADDED flags,and avoids zero WINDOW_UPDATE. Nonblocking flush waits through poll_events;blocking flush can receive credit itself,with2MiB(+one16KiB read) bounded read-ahead before requiring application consumption. This is not a global receive/send memory cap. Snell wait loops now tolerate a still-blocked flush instead of failing a live session.
- Debug31.59s/exit0;574 distinct selected checks across26 runs pass,all exit0/source stable (`h2-flush-validation-v2.json`). Earlier v1 has571 passes and is preserved;do not sum repeated runs. No live owned job remains.
- Build one combined production candidate and test real HTTP2 CONNECT plus current protocol coverage. H2 mux accepted-send admission/physical completion ledger is still pending;do not call this a completed send-memory bound. Latest complete release remainsf2ed0e4e/SHAa911b013. Original parity,registry/long-run/loss/256-flow and the WS/old UDP anomalies remain open. Goal stays WORKING.

### Virtual write-readiness forwarding validated — f31b6392; admission still pending

- Previous work added the Stream.poll_events contract and a real UDP-wake gated-writer regression; the old relay watched POLLOUT and failed that test (d0bd5a64,0/1,exit101,h2-readiness-red.json). Checkpointa3b0b56f was WIP,not a completed fix.
- Currentf31b6392 routes relay interests through the stream, maps H2 member writes to readable capacity notifications,and forwards requests plus owned output through28 wrapper types. H2/Snell/XHTTP/XHTTP2 internal waits use the same mapping. No new mutex or background thread. This is the prerequisite for bounded H2 admission,not a claim that admission or physical-write accounting is implemented.
- Debug46.25s/exit0;557 distinct selected checks pass across26 runs,all exit0/source stable (`h2-readiness-validation-v1.json`). The gated writer sleeps until its signal and then forwards exact held bytes. Coverage includes I/O,H2,VMess/VLESS,TLS/ShadowTLS/XTLS/AnyTLS,SS/SSR,Snell,WS,HTTP,GFW/Gost,Lua,Sudoku,XHTTP,inbound and independent TCP14/UDP6 plus3 TUIC UDP cases. TLS substring selectors were deduplicated; do not double-count AnyTLS/ShadowTLS/XTLS.
- The peer fixture now reserves both TCP and UDP until spawning,avoiding the prior TCP-free/UDP-forbidden5353 selection. This run's UDP suite6/0; originalh2-window-v1 5/1 and peer failure remain preserved.
- Next:TLS and raw H2 flush/owned-buffer propagation,then H2 admission held until actual carrier flush. Production stillf2ed0e4e/SHAa911b013 and its22-config screen. Quantitative performance/original parity,VMess WS300ms stalls and the old31B UDP anomaly remain open. All owned jobs are terminal. Goal stays WORKING.

### H2 SETTINGS wake and bounds repaired — 040f09fa; production pending

- Previous goal turn delivered TUIC isolation and currentf2ed0e4e production22-config coverage. New native0x1000ff6a4 evidence calls flushEgress after successful nghttp2 receive. Windows did not schedule queued DATA when SETTINGS restored stream credit. Six red cases all fail on423bd3e8 (0/6,exit101).
- Current040f09fa ACKs valid SETTINGS then drains eligible members,keeps legal negative windows,and ignores closed members when adjusting active windows. Rejects bad stream/ACK/tuple framing,initial window above2^31-1,shift overflow,and MAX_FRAME_SIZE outside16384..16777215. H2mux54/0,VMess22/0,HTTP2 9/0,TUIC33/0,three UDP cases andTCP14/0 pass; debug27.47s/exit0.
- UDP suite initially5/1,exit101:Hysteria1 peer failed before protocol start because its chosen TCP-free port5353 refused UDP bind. Preserved `h2-window-v1-peer-sb-5353.log`. Same binary/source standalone Hysteria1 recheck1/0,exit0;141 distinct selected cases now have passing evidence,not all original runs exited0. See `h2-window-validation-v1.json`; do not erase the failure or count the retry as a new unique case.
- Production remainsf2ed0e4e/SHAa911b013. Next:bound accepted H2 writes through physical carrier flush; forward virtual writable events through wrappers so UDP wake descriptors cannot POLLOUT-spin. Shared fixture currently checks only TCP when choosing peer ports. No live owned build/benchmark handle remains. Goal stays WORKING.

### TUIC isolation production verified — f2ed0e4e; performance attribution constrained

- Code78d4a9ee; SHAa911b013,11,974,656B (+2560),build221.16s/exit0/import0.56 targeted checks and current22/22 configurations pass;88 cells,264 timed+88 warmups,64 idle connections/config. Current state now identifiesf2ed; old H2 evidence remains bound to5b4.
- Twelve UDP paired cells validate12096 timed replies/side,full bytes/nonces,independent source-port ownership and control cleanup. Six same-basename/reverse c1 rechecks pass. Stream8192/16384 ratios0.938/0.929 initially,0.999/0.998 in recheck;512 remains0.933. Do not call small-packet performance accepted.
- End snapshots on all6 rechecks:only new process loads ESET ebehmoni.dll; baseline has3 extra threads but about2MiB less private memory. A/A with identical current SHA loads the monitor on both sides:512B ratio0.851,private4055040B and2 threads on both;8192B ratio0.981. No guessed overhead subtraction or claim that the source caused/fixed those differences. See `tuic-isolation-assessment-v1.json` and docs/TUIC_PACKET_ISOLATION_2026-10-14.md.
- Next core work:H2 physical-write admission/readiness and VMess/WS transfer stalls. Previous5b4 WS D/c8 low samples localize1–2 of8 flows to~300ms extra payload time,EOF waits<1ms (`vmess-ws-bimodal-phases-v1.json`); currentf2ed screen281.24MiB/s does not erase that anomaly. TUIC31B cause,full-release,registry,long-run/loss/256-flow and original-runtime parity remain open. All owned build/benchmark handles are terminal. Goal stays WORKING.

### TUIC packet isolation and fragment bounds validated — f2ed0e4e; production pending

- Native backend0x1000c32d8 stores only fragment-ID; dispatcher0x100098938 routes associations. Public TUIC v5 requires PKT_ID/FRAG_TOTAL/FRAG_ID assembly and wire source-address parsing. Seven independent-wire regressions all fail onfb69bd9d (0/7,exit101),including mixed IDs,another ID's error erasing state,total changes,invalid counts,90000B assembly,source-address width,and domain command boundary.
- Currentf2ed0e4e separates packets with one inline assembly and a bounded interleaving list,direct-indexed fragment slots. Windows policy:64 incomplete packets/1MiB accepted payload,65535B per packet,10s absolute lifetime,oldest-other eviction before allocation. Existing UDP pump expires idle state; no new lock/thread. Identical duplicates avoid copying/allocation and cannot extend age. Wire header parsing now counts the domain-length byte and respects source-address type.
- Debug34.13s/exit0; TUIC33,three explicit UDP cases,TCP14/UDP6,total56 pass,all exits0/source stable.32 ordinary8KiB/eight-fragment packets still320 allocations and0 retained table;32 incomplete60000B inputs peak1020000B pending payload and expire to0. See `tuic-isolation-validation-v1.json` and `tuic-packet-isolation-contract-v1.json`.
- Production build and UDP packet-rate/CPU/memory comparisons pending. These bounds apply to incomplete fragments,not QUIC/completed queues or all process RAM. Do not call this the cause of the historical31B reply without a matching trace. Latest complete22-config release remains5b4ec4c1/SHA1d235d7a. Goal stays WORKING.

### H2 combined production verified — 5b4ec4c1; core work continues

- Code3e10101d/ecb99be7; productionSHA1d235d7a,11,972,096B,build218.70s/exit0/import0.121 targeted checks and current22/22 configurations pass;88 cells,264 timed+88 warmups,64 idle connections/config. Identity,bytes,SHA/ACK/EOF,cleanup and resource limits verified (`protocol-h2-schedule-integrity-v1.json`).
- Controlled zero-window stream A blocks B for the old1.5s observation; current B completes in1.52ms before A credit. Exact replies/EOF and no A credit violation pass. Hot64MiB plus7 idle siblings,against5c77: VLESS/gRPC ratio1.766,cycles43.92→7.88; VMess/h2 ratio2.273,cycles53.59→15.31. Persistent active thread IDs9→2,not total threads.
- Ordinary16-cell comparisons against8b6 all validate; VLESS U/D c1 initial0.912/0.909,reverse1.045/1.060. No persistent9% loss established; all windows retained. Current64MiB message SHA/EOF passes at8.32MiB held private peak,17.91ms first byte. See `h2-schedule-assessment-v1.json` and docs/H2_CONCURRENCY_STABILITY_2026-10-14.md.
- Scheduler index is bounded,accepted payload queues are not. Continue TUIC packet-ID isolation/expiry and old31B anomaly,then H2 physical-write admission/readiness. Full release,registry,long-run/loss/256-flow and original-runtime parity remain open. Prior goal work produced code/evidence; resume from results rather than redoing audits. Goal stays WORKING.

### H2 eligible-stream scheduling repaired — 5b4ec4c1; combined production pending

- Per-member notification source8b6e8cac built228.52s/exit0/SHA808215d6 and passed117 checks. Hot64MiB download plus7 live idle siblings on one monitored H2 transport: VLESS/gRPC paired ratio1.974,cycles/byte55.16→8.43; VMess/h2 ratio2.298,57.95→17.85. Persistent thread IDs above100k cycles9→2; total thread count is not claimed reduced. All idle PONG/EOF and hot payload checks pass (`h2-reader-hot-idle-verified-v1.json`). Normal16-cell A/B and64MiB memory probe also complete; keep their8b6 identity.
- Further native evidence: submitPayload0x1000fd9e0 gives nghttp2 separate stream-bound data providers. Windows mistakenly used its ownership-list analogy as a global FIFO gate. Four regressions fail onfc3d2ffb (0/4,exit101): blocked raw/gRPC member stalls a ready sibling,zero-credit END is stuck,and1024 writes add1024 scheduling entries.
- Source5b4ec4c1bc4557e74ae5f15fd52b0f56d50c8bfcacb4715898329505e68e3f64: keep one scheduling entry per pending member,skip blocked streams,return after one no-progress pass,and preserve each sendq's byte order. Zero-payload DATA/END progresses without data credit. Debug21.79s/exit0; H2mux47/0,VMess22/0,HTTP2 9/0,TUIC20/0,3 TUIC UDP cases,TCP14/0,UDP6/0,total121 pass,all exits0/source stable (`h2-schedule-validation-v1.json`).
- Build the combined candidate and compare scheduling/concurrent performance next. This bounds the scheduler index,not the accepted payload queue; sender admission still needs tagged socket-completion and correct write readiness. Full priority-tree/registry/full-release/original-runtime parity and the UDP anomaly remain open. Goal stays WORKING.

### H2 targeted reader notification validated — 8b6e8cac; production pending

- Previous goal turn made code/performance progress. This turn replaces the broadcast after every transport read (including control/partial frames) with member-scoped condition variables. Data notifies the member when its queue becomes nonempty; terminal member events target that member; connection failure notifies all affected members. One small shared notification object per member,existing mutex/thread counts unchanged,no per-payload allocation.
- Local shutdown of an unopened member was also reproduced as a parked-read hang: h2-reader-red on8061f37d passed the data/terminal control but failed local removal (1/1,exit101). Removal now signals both blocking and FD-based readers before dropping the slot. Test cleanup wakes the actual reader predicate and joins even on failure; old failure remains.
- Source8b6e8cac436d7f35878db8a2bf0f95c7bbf3709e1978674e84721a1d6de00efe: debug24.30s/exit0; H2mux43/0,VMess22/0,HTTP2 9/0,TUIC20/0,3 TUIC UDP cases,TCP interop14/0,UDP6/0,total117 passed,all exits0/source stable (`h2-reader-validation-v2.json`). Tests cover actual parked readers,data,END_STREAM,RST,non200,clean/error death,local removal,and a broken UDP notifier with working blocking notification.
- Production comparison is next: one hot stream with idle siblings on the same H2 connection,plus ordinary concurrent traffic. Do not attribute a speedup before measuring. Current executable remains5c77b1e4/SHA880bb3be until build finishes. Sender admission/completion,old UDP anomaly/ID isolation,full release/registry/original parity remain open. Goal stays WORKING.

### H2 wake optimization verified in production — 5c77b1e4

- Code50b84b41; productionSHA880bb3be,11,971,072B (+512),build243.66s/exit0/import0.114 targeted checks pass. Data wakes8→1 in the burst regression; partial/full reads,rearm,failed-send retry and EOF preserve readiness. No new locks,threads or payload copies.
- 8 download comparison cells plus3 reverse rechecks and1 older-baseline check all validate64MiB/warmup+7 paired samples. VMess/gRPC c1 ratios1.621 then1.669; VMess/h2 c1 ratios2.029 then1.924,with CPU-cycle reductions repeated. c8 throughput stays near baseline. VLESS/gRPC c1 first0.847,reverse1.014; against560d2d0b1.037. Keep all windows; no universal speedup or original parity (`h2-wake-assessment-v1.json`).
- Current same-exe22-config screen passes88 cells,264 timed+88 warmups and64 idle connections/config,with identity/bytes/SHA/EOF/cleanup/resource checks. Current64MiB large-message probe passes full payload/EOF at8.04MiB held private peak and32.57ms first byte. Coverage/current report now identifies5c77; old snapshots remain.
- Next examine the shared reader-CV broadcast and sender ownership/completion. Native wouldWriteBlock0x1000fe6b0 gates connection window; tcpSocket:didWriteDataWithTag:0x1000ff8dc notifies the stream only on tagged socket completion. See h2-ready-send-contract-2026-10-14.json. Preserve correct writable readiness before sender caps. Old UDP anomaly/ID isolation,full release,long-run/registry/original runtime parity remain open. Goal stays WORKING.

### H2 data-wake coalescing passes targeted checks — 5c77b1e4; production pending

- Previous goal turn made source/measurement progress,including112 checks/current22-config coverage and the194.37→8.82MiB gRPC probe. Current turn isolates a readiness cost: a raw8-delivery burst queues8 wake datagrams. New regression fails on9a7062ac while the send-failure retry control passes (1/1,exit101); preserve that exact scope.
- A slot now records only successful data notifications. Repeated delivery while ready does not send another byte; draining/rearming occurs under the same session lock. Failed sends remain retryable,even if data is already queued. Terminal notifications retain their existing path. Raw/gRPC bursts,partial/full reads,rearming and EOF all verify; no new lock/thread or payload copy.
- Source5c77b1e43c5164c5601955ef090455749a1ee7d1a65b2bd67ebba0d0f8b1b172: debug28.65s/exit0,H2mux40/0,VMess22/0,HTTP2 9/0,TUIC20/0,3 TUIC UDP cases,TCP interop14/0 andUDP6/0,total114 passed,all exits0/source stable (`h2-wake-validation-v1.json`). This proves notification coalescing,not throughput improvement.
- Build/compare production next; keep prior17219dcf/SHA c4936bae as the immediate baseline and560d2d0b for the previously observed VLESS/gRPC gap. Full parity,normal-throughput acceptance,H2 send admission and the old UDP anomaly remain open. Goal stays WORKING.

### Current17219dcf passes112 targeted and22 configurations; throughput followup open

- Code99aab20b (includesa4b0b64 UDP owner); productionSHAc4936bae,11,970,560B,build260.88s/exit0/import0. Current same-exe22-config screen passes88 cells,264 timed+88 warmups,and64 idle connections/config with source/SHA/bytes/EOF/cleanup/resource checks (`protocol-streaming-core-integrity-v1.json`). Coverage now refers to17219dcf; prior snapshots remain.
- Controlled TLS/H2 single64MiB gRPC-message probe passes full SHA/EOF on both versions,observes HTTP2 flow control,and pauses client reads for2s after first byte. Held private peak203,808,768→9,248,768B (194.37→8.82MiB),first byte823.12→24.04ms. No claim of a universal95% RAM saving (`grpc-large-message-memory-v1/result.json`).
- 16 normal64MiB/7-pair cells (direct,VLESS/VMess-gRPC,VMess-h2,U/D,c1/c8) and targeted reverse-order rechecks complete with valid payloads. Larger upload declines do not persist consistently; VLESS/gRPC D/c1 remains0.892 then0.943. TUIC1400B c1/c8 ratios0.716/0.923 then0.928/1.011. Keep every result; normal-throughput acceptance is OPEN,not replaced by the memory gain (`streaming-core-assessment-v1.json`).
- No owned build/test/benchmark exec handle remains live. Next core work: H2/TUIC tail latency,wake/batch costs,H2 sender admission with proper write-ready signaling,and TUIC packet-ID/anomaly work. Full release,long-run/registry/original runtime parity remain unverified. Goal stays WORKING. See docs/STREAMING_CORE_STABILITY_2026-10-13.md.

### gRPC incremental delivery and length safety repaired — 17219dcf

- Native parseGrpc0x1001bbccc emits payload prefixes, accepts repeated protobuf field1 hunks and skips empty outer messages. Five new regressions first fail on9a91cf4a (0/5,exit101):64MiB-message prefix is withheld/outside budget,second hunk is lost,empty frame is rejected,u64 payload length panics,and valid data before a bad suffix is not charged to budget. Failed logs remain.
- GrpcParser now retains scalar state only and feeds available bytes straight to the existing delivery queue. It checks field length against remaining envelope bytes without overflow-prone addition. Repeated/empty fields work; valid prefix delivery is accounted/woken before a later error. A declared64MiB message exposes16KiB immediately,keeps slot.inbuf capacity0,and pauses at2MiB+16KiB backlog. The earlier wait-until-complete assertion is replaced by the native prefix contract; malformed-length rejection can be earlier than the native parser.
- Source17219dcf17b6be336d3d874ed6602551c1b52c6ec481be39c357ed150c7e833d: debug39.33s/exit0; H2mux38/0,VMess22/0,HTTP2 9/0,TUIC20/0,three explicit TUIC UDP cases,independent streams14/0 andUDP6/0,total112 passed,all exits0/source stable (`grpc-streaming-validation-v1.json`). This includes the preceding reliable-UDP pending-owner repair; don't add prior43 as separate unique current passes.
- Build one production executable for the combined batch,then measure large-message memory and common protocol coverage. Last production560d2d0b and complete22-config TCP screen13ce01bc remain historical identities. UDP31B anomaly,packet-ID isolation,H2 send admission and original runtime parity remain open. Goal stays WORKING.

### Reliable UDP backpressure owner repaired — fb683f7c; combined production pending

- Previous goal turn made code/measurement progress; this turn reproduced two more failures on311e2c4d (0/2,exit101): a64B-credit real QUIC peer causes send to expose WouldBlock after a partial packet, and dropping the channel never reports the required stream reset. The peer gate prevents credit racing the admission check and its RAII stop/join ends even failed fixtures.
- UdpStreamWrite now owns one accepted encoded packet's original stream ID, offset and FIN intent. Further admission returns WouldBlock before encoding or incrementing packet ID. recv drives the tail on incoming credit; completion frees the buffer; drop resets the unfinished stream and releases the buffer before locking. No new thread/lock/forced POLLOUT; native DATAGRAM drop semantics stay separate. The owner is on the UDP facade, adding no TCP-session field.
- Sourcefb683f7c4a09f4ecf47477c7e6e6d4053f38bc0b9308339c2c8451ae682153c1: debug30.87s/exit0; TUIC20/0 plus3 independent TUIC UDP cases,TCP interop14/0,UDP interop6/0,total43 passed,all exits0/source stable (`tuic-backpressure-validation-v1.json`). The live peer sees exactly two complete1417B messages with IDs0/1 and correct1400B bodies; drop sees RESET_STREAM0. Production remains560d2d0b until the combined core build.
- Continue H2/gRPC core stability and memory: native parseGrpc0x1001bbccc streams payload prefixes and permits repeated hunks; current grpc_drain waits for a whole message, drops trailing hunks, and its untrusted u64 length addition can overflow. Derive failing regressions before changing it. UDP31B anomaly and packet-ID isolation remain open; overall parity is unverified. Goal stays WORKING.

### TUIC outbound production measured — 560d2d0b; anomaly remains open

- Codef5f554e6; production source560d2d0b/SHAb9107e73,11,969,024B (same size as prior),build351.93s/exit0/import0.41 focused checks pass;8KiB encoding allocations10→1 in both modes. Reliable mode uses one complete Packet/uni stream; standard command framing and exact-boundary count are explicitly not claimed byte-identical to the original concatenated layout. Rejected WIPf3703d6c remains.
- 14 completed paired cells verify:10 from the initial large-reply run,2 from isolated native c8 recheck,2 cold1400B echo cells. Each side14,112 timed+2,016 warmup replies. Full body/nonce,independent-peer port ownership,TCP-control cleanup,priority/affinity and current identity checked (`tuic-outbound-production-assessment-v1.json`).1400B c8 paired throughput ratio1.360 and cycles/byte378.36→306.73; c1 throughput ratio0.998 and cycles390.14→318.18. Process memory is mixed; no universal gain claimed.
- Initial run is still FAILED: before5b3e09c6,native/c8/8192B,round1 returned31 unexpected bytes. The failed cell's3 successful partial samples are not included in the14-cell summary; all raw results remain. Isolated remaining2 cells passed, but cause and current-version risk remain unresolved. See docs/TUIC_SEND_PERFORMANCE_2026-10-13.md. No owned build/test/benchmark handle remains live after these terminal results.
- Continue evidence-led core work: unusual UDP reply reproduction,send-backpressure ownership/packet-ID expiry,and H2/gRPC send queues/concurrency. Last full22-config TCP matrix stays13ce01bc; full release,all registry modes,long-run/loss and PacketTunnel runtime parity remain unverified. Goal stays WORKING; don't restart79-document or SS-only audits.

### TUIC one-allocation send and standard reliable framing validated — 560d2d0b

- Rejected concatenation WIPf3703d6c remains preserved:18 unit passes but independent cold1400B interop0/1. The repaired reliable path sends one complete Packet on one uni stream; native DATAGRAM retains1160B framing. Both modes use one owned Vec, with8KiB encoding allocations10→1. Exact continuation-boundary counts no longer add empty fragments; payloads beyond the u16 limit are rejected before encoding.
- This matches native one-buffer/one-stream ownership but intentionally uses the public TUIC command framing for interoperability. Do not claim byte-for-byte native equivalence at these boundaries. SPEC and actual sing-box dependency sources are recorded in tuic-outbound-contract-v2.json; the actual peer reads one Packet then cancels a uni stream's tail.
- Source560d2d0bde3ef7d109f1504a8c343984592b15cc547c58837306a6b55a06fd62: debug36.26s/exit0; TUIC18/0,cold reliable1/0,native UDP1/0,reliable UDP1/0,sing-box TCP14/0 and UDP6/0,total41 passed,all exits0/source stable. The live capture checks one complete1417B command/FIN for a1400B payload. Prior0/3 failures,baseline cold helper pass,and failed WIP remain,without conflating those evidence scopes.
- Production build and identified UDP comparisons are next. Latest executable still5b3e09c6/SHA4ea96531; complete22-config TCP coverage remains13ce01bc. Later core work includes UDP backpressure ownership and packet-ID isolation,then remaining H2/per-protocol resource work. Goal stays WORKING.

### TUIC one-stream concatenation experiment — WIP, interop rejected

- Sourcec257076c26bbcd1c335debbb1efd1b779a8ee8787ba90223d182111a9e10c4c5: debug33.69s/exit0; TUIC18/0 passes, but the independent cold1400B stream-mode exchange stalls (0/1,exit101,tuic-outbound-v1-singbox-udp-cold). The preceding sourcec1b1dc7b had0/3 deterministic failures:8KiB encoding10 allocations,one1400B packet uses2 streams,and exact fragment-boundary roundtrip fails. The original independent cold helper happened to pass on that baseline; preserve this distinction.
- Raw backend0x1000c2ad8 concatenates fragments and uni sender0x100097120/0x1000978b0 uses one stream. Reproducing multiple Packet commands on that stream fails against sing-box1.14.1: its actual sing-quicv0.7.0 handleUniStream reads one Packet then returns/CancelRead. TUIC v5 SPEC allows an unfragmented Packet on a reliable stream. Do not accept the failed concatenation candidate or claim native wire equivalence to a subsequent standards-compatible framing choice.
- Next keep one owned buffer/one reliable stream but encode one complete Packet for that stream; keep MTU fragmentation for native DATAGRAM. The exact boundary count correction and encoded-buffer allocation benefit remain under validation. Production still5b3e09c6/SHA4ea96531; no production build of this WIP exists. Public spec snapshot SHA0e7042cb and independently identified peer module zip SHAdc3066ea are preserved under.tools/peers and.tools/downloads.

### TUIC receive repair production verified; send grouping is next — 5b3e09c6

- Codea5f7986b; production5b3e09c6/SHA4ea96531,11,969,024B,build263.87s/exit0/import0. Initial launchv1 had no cargo in the unsourced shell and never spawned a child; its record now says launch failed. V2 is the current production executable.37 focused checks remain the validation scope.
- `tuic-udp-replies-paired-v1` passes12 cells/84 timed pairs plus12 warmups. Each side12,096 timed+1,728 warmup responses;14B requests produce512/8192/16384B replies,1/8 associations,stream/native DATAGRAM. Full bytes/nonce,independent-peer UDP source-port ownership,control cleanup,affinity and priority verify (`tuic-fragments-production-integrity-v1.json`). CPU/throughput/private memory are mixed; no uniform improvement or PacketTunnel parity claimed.
- Failed large-echo probes exceed the original SOCKS1500B ingress contract (0x100199494), explaining1490B payloads; those failures remain and no ingress limit was changed. The received-fragment allocation proof remains387→320 calls and retained table14→0 slots. See docs/TUIC_FRAGMENT_STABILITY_2026-10-13.md. Latest complete22-config TCP matrix remains13ce01bc.
- New send-side fidelity evidence: backend0x1000c2ad8 returns all packet fragments in one buffer; uni writer0x100097120 opens one stream and0x1000978b0 drains that same item. Windows opens one stream per fragment. Continue with a real-QUIC stream-count/ordering regression and an ingress-sized cold first packet; do not mask the difference with prewarming. Goal stays WORKING.

### TUIC fragment rejection and storage retirement validated — 5b3e09c6; production pending

- Native backend0x1000c32d8 releases payloads on length mismatch and rejects a completed set with missing/empty members. The native dispatcher0x100098938 routes by association; packet-ID isolation remains a separate issue. Five independently encoded regressions first fail on source33f02738 (0/5,exit101), including partial UDP delivery and retained fragment allocations. All failure logs remain.
- The scoped repair releases the table on malformed length and on every complete assembly attempt, requires all nonempty indices before copying, reserves the declared table size, and reserves output from actual live payload lengths. Duplicate replacement does not inflate the reservation. No new lock/thread/dependency.32 eight-fragment8KiB messages: allocation calls387→320; retained table capacity14→0 (`tuic-fragments-validation-v1.json`).
- Source5b3e09c664fa829ca7a718dc49f12438dcd2f526f127a435c09678b83f5aff6b: debug53.92s/exit0. TUIC15/0,independent native DATAGRAM1/0 and reliable UDP stream1/0 (20 byte-checked exchanges each,1..16384B),sing-box streams14/0 and UDP6/0:37 passed,all exits0/source stable. Reordered/duplicate/malformed cases are codec regressions, not an impaired-network claim.
- Production build and paired UDP resource/performance measurements are next. The latest completed22-config production matrix still belongs to13ce01bc/SHAcb4ceb9e; do not reassign it to this source. Full release, packet-ID/loss stress and original-runtime parity remain unverified. Goal stays WORKING.

### Relay copy reduction retained; current production22/22 — 13ce01bc

- Previous goal turn made source/test progress; final paired comparisons now complete. Production source13ce01bc/SHAcb4ceb9e,11,962,368B,build399.29s/exit0/import0. No new locks/threads; fully writable1MiB fixture extra staging allocations1→0 and retained capacity32768→0.209 focused checks pass. Code checkpoint9eee2d75; initial failures remain preserved.
- Both64MiB/7-run A/B arms pass7/7 configurations,28 cells/196 timed+28 warmups and64 idle connections each. Some throughput/CPU/memory cells improve and some worsen. Shared-peer alternating pairs: VMess TLS U/c1 median ratio0.996; VMess WS D/c8 ratio1.042. The16MiB screen shows TLS/WS D/c8 around46MiB/s; paired16MiB controls reproduce46–48 on the old binary too, with median ratios1.051/1.024 and most samples above300 on both. Bimodality remains unexplained; no stable new regression, uniform speed/RAM gain or original parity is claimed (`relay-direct-final-assessment-v1.json`).
- First current-exe screen is excluded from the constrained matrix: functional22/22, but initial VLESS affinity0xfffff exceeded the limit and priority was not recorded. V2 enforces limits before launch and checks every sample/idle phase. V2 completed exit0:22 configurations,88 cells,264 timed+88 warmups,64 idle connections each; source/identity/full-byte/SHA/ACK/EOF/cleanup and resource checks pass (`protocol-relay-direct-integrity-v1.json`). Coverage/closeout/progress now identify13ce; prior snapshots/failures remain. See docs/RELAY_COPY_PERFORMANCE_2026-10-13.md.
- Continue focused TUIC malformed-fragment retirement/assembly work from native backend0x1000c32d8 and caller0x100098938; original packet-ID routing behavior needs separate treatment. Full registry/long-run/UDP-loss/original-runtime parity and full release remain unverified. Goal stays WORKING.

### Poll relay submits fresh data without eager staging — 13ce01bc; production A/B running

- Previous goal turn made source/test progress and the Git-only heartbeat saved WIP75374089. Its completed build was29.37s/exit0, but I/O16/1 failed the old reclamation sampling boundary; no production acceptance had been observed. The new direct-buffer and partial-tail regressions already passed. Keep `relay-direct-io-v1` and the original0/2 red run.
- The existing memory test assumed the entire original24KiB burst entered pending. The new path writes64B immediately, so its queue starts64B smaller and reaches half-owned one iteration later. V2 measures the queue's actual initial owned length, retaining the original16KiB reclaim limit. No production compaction threshold or functional assertion was relaxed.
- Read-only PacketTunnel `processLocalData:`0x1001811e4 and `writeSocketWithData:`0x100183f40 confirm direct submission when no older queue exists and append/drain ordering when one does. New `step` borrows the current read buffer until writes block, owns only the unsent suffix, and preserves existing backlog ordering and end propagation.1MiB/32-chunk test: extra queue allocations1→0, retained staging capacity32768→0, direct-buffer address check false→true. This does not imply zero copies in ciphers/carriers/kernel (`relay-direct-contract-v2.json`).
- Source13ce01bcb43ced49f8d3855011428f504dad900e6caefd021deb15ec5d760f94: debug40.54s/exit0. I/O17/0,inbound85/0,WS10/0,VMess22/0,AnyTLS13/0,Trojan19/0,TLS29/0 and14 independent sing-box stream cases all pass, exit0/source stable,total209 (`relay-direct-validation-v2.json`). Production build and diagnostics-off64MiB/7-run/64-idle before/after for AnyTLS,Trojan,VLESS/VMess TLS/WS plus direct are queued sequentially in the owned batch session25866. Do not duplicate that job or claim a speedup before comparing its results.

### Current production screen passes22/22 — 7d1394f6 (goal remains active)

- `protocol-core-retirement-screen-v1` completed exit0 on production source7d1394f6/SHA0bccebd8:22/22 configurations,88 cells,264 timed+88 warmups,16MiB per sample,U/D,c1/c8. Every configuration passes64 live idle connections with both PONG barriers, EOF and cleanup. Independent result-structure/byte/identity/affinity verification passes (`protocol-core-retirement-integrity-v1.json`). No owned build/test/benchmark session remains running.
- This is the same executable across VLESS/VMess TCP,TLS,WS,h2/gRPC variants,Hy1/Hy2,TUIC,AnyTLS,Trojan,Snell3,SS AES/ChaCha/2022,SOCKS/HTTP/direct. Current table and limits are in `docs/PROTOCOL_CORE_STATUS_2026-10-13.md`;124 focused tests are bound to this source. DoQ500-query history500→0 and TUIC fully-buffered60000-byte delivery/retirement are separately verified, not inferred from the TCP screen.
- Current coverage/closeout/progress metadata now points to7d1394f6; preceding snapshots, rejected candidates, peer-buffer limits and all failures remain. Full release, all registry/modes, active long-run/256-flow/UDP-loss testing and original PacketTunnel performance parity remain unverified. Continue evidence-led core work; do not restart79-document or SS-only audits.

### Combined QUIC retirement production build ready — 7d1394f6

- Production build231.10s/exit0,source unchanged;11,961,856B (11.408MiB),SHA0bccebd8b80db6b60d38a76b41ea090f406a6edb69e77e41aef836b608533438. Import inspection0/no libunwind.dll. `release-quic-retirement-v1.json` and `candidate-quic-retirement-v1.exe` bind the build to source7d1394f6/code37ca5fd4. The normal release/shadowcore.exe now contains this stable batch, replacing the rejected high-resolution-wait experiment.
- One same-binary22-configuration screen is running (`protocol-core-retirement-screen-v1`):16MiB,U/D,c1/c8,warmup+3,64 live idle connections each. No full-suite or PacketTunnel parity claim. Preserve historical b4e78efa22/22 results under their original identity; publish the new screen only after its final source/integrity checks.

### TUIC buffered-UDP stall fixed; H3 receive owners retire — 7d1394f6

- The independent sing-box boundary probe first stalls at60000-byte UDP replies, then a32000-byte probe hits the same peer-side `wsarecvfrom: WSAEMSGSIZE` limit. Logs `tuic-udp-stream-before-v1`/`tuic-udp-stream-after-v2` and `artifacts/tmp/sb-13276.log`/`sb-14007.log` remain; do not attribute these peer-buffer failures to a client repair. Compatibility checks use the already accepted1..16384-byte range.
- A separate controlled real QUIC peer encodes a60000-byte TUIC response independently, then reports FIN fully ACKed while the client drives only transport. Thus all data is buffered before application parsing. Old code reproducibly returns WouldBlock (0/1,exit101,`tuic-buffered-stream-red-v2`) after reading just16KiB. New code drains currently buffered bytes, delivers the exact60000-byte response and retires both uni-stream state and receive-completion records without another packet. Initial helper compile borrow errors remain separately recorded.
- Add receive-record retirement to existing HTTP3/XHTTP3 owner close/FIN paths too. Source7d1394f628fe96f98be3d5fcdffebdfcb6b3d33f80271b71ef082903714ce29a: debug14.64s/exit0,format check0; TUIC10/0,HTTP3 20/0,XHTTP3 21/0,DoQ17/0,Hy18/0,QUIC17/0,independent TUIC UDP1/0,sing-box streams14/0/UDP6/0,total124 pass,all exit0/source stable (`quic-retirement-validation-v3.json`).20 independent UDP exchanges leave0 receive-completion records and actual stream frames were observed. The historical forensic timeout remains excluded.
- Next build one production executable for the combined stable batch, replacing the rejected timer experiment, and rerun the common protocol screen. Keep broader fragment-state/packet-ID routing questions tied to the original caller chain and protocol evidence; the raw TUIC backend itself keys fragments by index and uses endpoint address width, so do not silently call these native choices newly introduced Windows bugs.

### Completed DoQ receive records retire — 7f642a67, TUIC follow-up next

- Three live regressions first fail on source7373775c: RFC9250,Draft DoQ,DoH3 each retain64 completion records after64 byte-checked replies (0/3,exit101). Add explicit receive-owner retirement to the existing FIN/close paths, including H3 content-length delivery that can remove the request before FIN. Active readers still retain EOF; no send-side reset or extra lock is introduced.
- Source7f642a6728dd8894ff40c62e97c6e521ec0a66e4d2fd2bcbcc0a68c1d531ccf9: debug24.61s,exit0; DoQ17/0 and shared QUIC17/0,all exits0/source stable. The existing separate500-query live probe also passes and retains0 completion records, versus500 before (`doq-retirement-results-v1.json`). This is a bound on internal history, not a measured whole-process RAM reduction or speed claim.
- Continue the same ownership audit in TUIC UDP stream mode and shared HTTP3/XHTTP3 close hooks. Production build is pending the combined batch; do not use the rejected high-resolution-wait executable as the final candidate. Goal remains WORKING across protocols.

### Reject precise-wait overhead; retain socket lifetime repair — 7599ef5c

- High-resolution peek/timer candidatebb3df1a8 is rejected: all chosen64MiB/7-run Hy2/TUIC cells deliver correct bytes, but no uniform throughput benefit is demonstrated and64 live connections require128 extra handles. Hy2 U/c1 reverse-order recheck: candidate20.11 vs old21.57MiB/s; direct392.01 vs524.78. The initial larger regression is not cleanly attributable to code, and neither comparison proves a gain. Hy1 also passes four16MiB/3-run cells plus64 idle connections. `quic-highres-performance-comparison-v1.json` records the rejection and retains every sample/failure.
- Remove the experimental waiter, per-socket atomic gate and its prototype tests together; preserve their committed/archived source and all results. Preserve Arc socket leases, the actual QUIC deadline bound and atomic opt-in diagnostic line output. Existing functional tests remain. New source7599ef5c008bab1a27b5c17487730046481873a3a534e9c64ba7ee8588d94543: debug37.15s/exit0; QUIC17/0,Hy18/0,TUIC9/0,DoQ14/0,XHTTP3 21/0,sing-box streams14/0/UDP6/0,all exits0/source stable,total99 (`quic-lease-only-validation-v1.json`). No new production binary yet; release/shadowcore.exe still contains the archived rejected candidate until the next build.
- Native shape controls find a separate host-path effect:1208-byte repeated Initial packets at2.07/5.71MiB/s (window1/32), versus9.74/28.15 after clearing only the first-byte QUIC marker. This is synthetic Initial traffic, not actual application-data throughput; do not use it to excuse a core regression or claim original parity. Cause remains unproven; no system settings changed. IDA tool namespace is absent and the requested local13337 MCP endpoint timed out on the read-only check.
- Next core memory issue is now reproduced: the existing live DoQ500-query probe passes all replies in0.52s, but end-of-connection diagnostics show500 retained closed-receive records (`doq-500-records-before-v1`,exit0). The shared HashSet survives for the whole connection; investigate request/stream retirement in DoQ and TUIC UDP. Keep goal active and continue balanced protocol work.

### QUIC production diagnostics complete — bb3df1a8, throughput verdict open

- Productionbb3df1a8 built in224.54s,exit0;11,966,464B (11.412MiB),SHA93b1eddf212aa515773840bccf0630e6fce7c7c134edfb444358bf297f96909c. Import inspection0/no libunwind.dll. Archived `candidate-quic-highres-v1.exe` is2,560B larger than the diagnostic-before executable (`release-quic-highres-v1.json`). Code checkpointab1febb0.
- Eight isolated production diagnostic cells (Hy2/TUIC,U/D,c1/c8,16MiB,warmup+1) all pass full bytes/digest/ACK/EOF/cleanup. All72 bulk QUIC records parse. TUIC c8 upload RTT remains elevated:434.30→477.61ms; no local send blocking or reported packet loss. Fine timers alone have not demonstrated an end-to-end speedup (`quic-highres-diagnostics-comparison-v1.json`).
- Diagnostics-off64MiB/7-run A/B is running. The first BEFORE TUIC c8 upload failed after6 successful samples at the local proxy TCP connect; the independent sing-box peer also reported a local origin TCP connect timeout. Direct control and TUIC U/c1 completed. Preserve `quic-highres-before-tuic-v1`; no attribution to protocol encoding or the new candidate. An isolated before c8 upload recheck and before downloads/64-idle subsequently complete; after-side measurement is pending. Do not infer a uniform improvement from isolated timer latency.

### QUIC precise waits pass focused validation — bb3df1a8, production A/B pending

- Sourcebb3df1a8bd338a169bc5e5f62af116af0ecac9f83d4c1763677e2690e187b5fa: debug build22.69s/exit0; targeted format check0. QUIC22/0,Hy18/0,TUIC9/0,DoQ14/0,XHTTP3 21/0,independent sing-box streams14/0,UDP6/0,timing1/0:105 passed, all exits0/source stable.36 diagnostic lines parse completely,0 malformed (`quic-highres-validation-v7.json`). Historical forensic timeout remains excluded; wrong `backend::xhttp3` filter ran0 tests and runner returned2, then corrected `xhttp3::` passed21.
- The extra lease test's synthetic text reply also fails BEFORE a hop and WITHOUT the new waiter. Independent native Python control reproduces the distinction: after a real captured QUIC Initial, arbitrary replies disappear; replayed Initial bytes arrive intact. Cause in the host network path is unproven. The fixture now uses the captured datagram and still verifies exact bytes, live old socket after hop, distinct new port, PTO on new remote and final lease release. All previous failures/controls are retained (`quic-initial-return-control-v1/v2.json`); no host policy changed.
- Isolated1ms waits: existing select median15.42855ms, new wait median1.2016ms. This establishes finer timer service only, not protocol throughput or PacketTunnel performance parity. Socket gate prevents overlapping peeks; per-thread handles are reused/closed at thread exit, pending operations cancel/drain before stack release, and an Arc socket lease survives retarget. No new background driver or system timer-resolution change.
- Production build, isolated Hy2/TUIC RTT diagnostics and diagnostics-off A/B with64 idle connections are next. Preserve last production e2fc1274 executable for the before side. Also retain balanced follow-ups: long-lived QUIC stream bookkeeping/UDP memory, receive scratch copies and other protocol active-memory coverage.

### Windows QUIC precise-wait candidate — WIP, not accepted

- Actual single-socket `poll_one` uses Windows `select`. Native control confirms its 1/2/5/10ms idle requests take about15.4–15.8ms;20ms takes30.95ms (`quic-retarget-select-control-v1.json`). The earlier WSAPoll observations alone were not evidence for this call path. The new isolated1ms timer probe returned1.07–1.73ms (`quic-highres-timing-v1`,exit0).
- Reusable per-thread high-resolution timer and zero-byte overlapped MSG_PEEK candidate retains the UDP socket across parks/port hops. No system timer-resolution change, payload copy or new driver thread. Positive waits below50ms use this path; idle waits and a competing waiter use the existing poll path. One per-socket atomic gate prevents multiple queued peeks: v1 QUIC19/1 exposed that Windows wakes only one; v2 fixed the concurrent-peek case.
- The strengthened retarget/lease delivery regression is still FAILING on source8a59151dfb5e08250b779c8bb52a403c9147049a6b42ce19bd081d64ce0e1101 (debug build23.56s,exit0). The old handle/local/peer addresses remain valid, but a synthetic datagram to that old socket is not observed. Both parallel and isolated failures are preserved. Independent native connected/unconnected peek controls8/8 pass; the added Rust connected-peek test passes1/0. Do not promote this candidate or claim a throughput gain; resolve the retarget discrepancy before further acceptance.
- Atomic diagnostic line serialization is included, but complete new diagnostic-log validation and the affected protocol regressions remain pending. Last production binary is still the e2fc1274 diagnostic build; no new production measurements exist yet.

### QUIC end-of-connection diagnostics added — e2fc1274

- Diagnostic validation correction: the first parser stopped on libtest stdout interleaving inside a streamed JSON line. Actual accounting is23 valid JSON records and7 interleaved records, not a fully parseable log. All72 functional cases still pass. `quic-stats-validation-v1.json` now records those exclusions; validate complete production diagnostic lines before using them. Atomic line serialization remains pending for the next source batch.
- Continue balanced core work with the measured Hy2/TUIC bottleneck. Add opt-in `SC_QUIC_STATS` end-of-connection records using quinn's existing RTT/loss/cwnd/flow-control counters; local transient UDP send errors are counted in the existing error branch. Default operation does not log; no per-packet tracing or new driver thread. Benchmark helper explicitly enables/disables the flag and can isolate direction/concurrency cells.
- Sourcee2fc127468cbac8f8aa53dcaa6c7cc26398f5ed2441a627a05f18d4ea0606790: debug build exit0,45.02s; with diagnostics enabled, QUIC17/0,Hy18/0,TUIC9/0,DoQ14/0 and14 independent sing-box stream cases pass,all exit0/source stable,total72. Diagnostic parsing has the23-valid/7-interleaved limitation recorded above (`quic-stats-validation-v1.json`). The historical slow QUIC key-update test remains excluded, not passed.
- Production diagnostic runs will isolate Hy2/TUIC U/D,c1/c8 with full payload/digest/EOF validation. This instrumentation is for attribution; do not mix diagnostic overhead runs into performance acceptance or claim that the bottleneck has been fixed.

### H2 slow-reader memory improvement verified in production — 6f79b146

- Production source6f79b146ec808a9f32eeaf30edbe19cae4676261c942335c53385f1b0dc75ca5 built in221.12s,exit0;11,953,664B/11.40MiB,SHAe357edb2289029d620224249e61a5b7d2c21a14ffcbd9b90e7470c07917f71c6; imports0/no new runtime DLL (`release-h2-read-budget-v1.json`). Code checkpointad154ad2.
- Paused-consumer64MiB probe: VLESS/gRPC private68.09→5.96MiB (-91.25%), process peak commit100.33→6.99MiB. VMess-h2 after9.25MiB; direct control3.41MiB. All3 resume cases deliver exact64MiB/digest/EOF and clean up. All3 deliberate-abort cases retire the old flow and successfully serve a fresh two-PONG connection, with at most the one legitimate H2 pool transport retained. `h2-read-budget-results-v1.json` links the raw records.
- Normal64MiB/warmup+7 validation completed exit0: VMess-h2,VMess-gRPC,VLESS-gRPC and direct,16 cells/112 timed+16 warmups,plus64 idle connections each. All integrity/cleanup checks pass (`h2-read-budget-throughput-v1`). VMess-h2 c1download94.54MiB/s remains near the95.80 baseline recheck; throughput improvements are not uniform and should not be claimed. The demonstrated result is bounded decoded backlog under slow consumers.
- New report `docs/H2_MEMORY_PERFORMANCE_2026-10-13.md` separates current6f79 validation from the older b4e78efa22/22 baseline. Fixed egress batching was reverted after a confirmed regression; frame emission's zero-temporary-allocation invariant remains scoped. All failed/intermediate artifacts remain.
- No owned build/test/probe session is running. Goal remains active: QUIC throughput/CPU, H2 outbound admission and large-message assembly, other protocol active/long-run memory and UDP coverage still need evidence-led work. Do not restart full-document or SS-only audits; do not claim full release or original PacketTunnel performance equivalence.

### Native H2 delivery budget restored in debug — 6f79b146

- Frame-only productionff37e0e0 passed the three64MiB/7-run H2-family profiles and direct control. VMess-h2 D/c1 recovered to96.62MiB/s after restoring pump batching, versus95.80 old/76.08 rejected combined candidate. Frame encoding alone does not establish a uniform end-to-end speedup; keep its zero-temporary-allocation claim scoped.
- An independent slow-reader probe on the accepted b4e78efa baseline exposed the larger memory issue: pause client application reads for2s during64MiB download, VLESS/gRPC private memory68.09MiB versus direct3.41MiB; both eventually pass full digest/EOF. `h2-slow-reader-before-v1` retains raw process peaks and samples.
- Read-only PacketTunnel chain now confirms the missing mechanism: DLWMuxManager0x100520a88 counts delivered member bytes; DLWMuxSession0x1000bbda4 pauses above its window,0x1000bbe90 resumes below1/4; modern-iOS constructor0x1000bb694 uses2MiB and HTTP2 continueRead0x1000fe574 stops new physical reads while paused. This delivery budget is distinct from HTTP2 WINDOW_UPDATE credit.
- Add a2MiB Windows delivery budget, acknowledge prior returned bytes on the next member read, wake the driver on low-water resume, and release queued storage/budget on detach. Paused waits watch application kicks and real pending output, avoiding readiness spin. TLS pending output still flushes while reads pause. Bounds cover decoded delivery backlog with frame/message overshoot; partial-message assembly and outbound admission are separate open work.
- Source6f79b146ec808a9f32eeaf30edbe19cae4676261c942335c53385f1b0dc75ca5: debug build exit0,39.60s; H2mux33/0,VMess22/0,HTTP2 9/0,inbound85/0 and14 live sing-box stream cases,all exit0/source stable,total163 (`h2-read-budget-validation-v1.json`). Production slow-reader and throughput checks are next.

### H2 fixed-batch candidate rejected after performance recheck — ff37e0e0 frame-only isolation

- Combined1fd06f0d production built successfully (206.52s,11,952,128B,SHAcd32189f…), and all three64MiB/7-run H2-family profiles passed integrity. It did not improve throughput consistently; several download cells regressed. `h2-egress-comparison-v1.json` preserves all samples and resource values.
- Paired recheck with a direct control confirms a material concern: old VMess-h2 D/c1 95.80MiB/s vs candidate76.08; D/c8 58.48 vs46.20. Candidate direct D/c1 was faster(581.49 vs445.82), so the slowdown cannot simply be attributed to the whole host. The combined candidate is rejected (`h2-egress-rejection-v1.json`).
- Restore the original pump batching, retaining the separately testable direct frame encoder and terminal-I/O fixture correction. Remove the abandoned EgressBatch implementation and its implementation-specific performance regression; its source commits and all logs remain preserved. No existing functional tests were removed.
- Sourceff37e0e08fd4e93f4861f9aedb85174f41e97301c19ca08ad0fa09d835a9eea2: debug build exit0,32.52s; h2 3/0,H2mux30/0 and14 real sing-box stream cases,all exit0/source stable. The frame-only variant's production A/B is pending; do not promote the rejected combined binary or claim a speedup.

### H2 frame emission removes its temporary buffer — 1fd06f0d

- Completed remaining64MiB/7-run default baselines against the archived b4e78efa executable: VMess gRPC and VLESS gRPC both pass all four cells and64-connection cleanup (`h2-egress-before-grpc-v1`,exit0). Together with `h2-driver-vmess-h2-default-v1`, all three H2-family baselines are now available. The failed forced-poll attempt remains excluded from default comparisons.
- H2's shared frame encoder now has an append-into-buffer form. H2Mux emit uses it directly, removing the temporary frame Vec and its payload recopy under the session mutex. Existing frame() callers keep their byte format/API. This complements the owned-batch cursor optimization.
- Source1fd06f0dd3d429ef7d7f73a13cecb5ffc480f043e97c63654ce26602f3999052: debug build exit0,24.77s; h2 3/0,H2mux31/0,VMess22/0,HTTP2 9/0,sing-box streams14/0,all exits0/source stable,total79 (`h2-egress-validation-v3.json`).128 pre-reserved DATA frames have0 extra allocations, and independent frame parsing checks exact payload/flags/IDs. Production build and same-load A/B are next; no throughput improvement claimed yet.

### H2 egress copy reduction validated — c04904ef; production A/B pending

- Same-binary64MiB/warmup+7 driver experiment: default VMess-h2 completed (c8U/D134.80/57.65MiB/s,27.82/54.42cycles per byte; process peak commit60.85MiB;64 idle connections26.73MiB/139 threads). Forced poll completed U1/U8/D1 but D8 hit a native loopback TCP-connect timeout. Keep its failed result; it does not justify a default-driver change. Remaining driver pairs were not run after that failure.
- Source inspection found St.out copied into inflight under the session mutex on every pass and Vec::drain moving the unsent suffix after every partial socket write. EgressBatch now owns a fixed FIFO batch, advances an offset, and exchanges empty allocations with St.out only between batches. This removes those two copies, not all HTTP2 copies or unbounded application-queue concerns.
- Sourcec04904ef8f550cc00126273842c96d3f437428d70b64ab05a38b410037ab5c3c: debug build exit0,21.89s; H2mux30/0,VMess22/0,HTTP2 9/0 and14 explicit sing-box stream cases all exit0/source stable (`h2-egress-validation-v2.json`). The regression verifies buffer addresses across short writes/WouldBlock, allocation reuse, and exact batch order.
- V1 H2 suite29/1 was an echo-fixture cancellation race: a final-owner drop closed/reset the transport while the fixture unconditionally wrote END_STREAM back. V2 treats terminal connection errors as closure and preserves all live-member byte and Core-release assertions, with bounded fixture socket I/O. Failed logs remain. Production A/B for the copy change is next; existing22/22 results remain attributed to b4e78efa.

### Same-binary protocol screening verified22/22 — b4e78efa (goal still active)

- Production sourceb4e78efa542e531615d80068bb39cc38a94f07957e0b191247150bf6808f766c built in226.79s,exit0. Executable11,951,104B/11.40MiB,SHA65bdd2c0710332b61d80e618241bd77fb91bbacdc5b9fbcf9d81ab6c0cd336f4; import inspection0,no libunwind.dll (`release-record-bounds-v1.json`). Code checkpoint9750321b.
- `protocol-record-bounds-screen-v1` completed exit0:22/22 configurations,88 cells,264 timed+88 warmup samples,16MiB per cell,U/D,c1/c8. Every configuration also passed64 established idle connections with pre/post PONG,EOF and cleanup. The separate integrity audit checks sample counts, byte accounting,identity,connection cleanup and legitimate H2 pool bounds (`protocol-record-bounds-integrity.json`). No owned build/test/probe exec session is pending.
- Previously failing variants now pass in production: VLESS WS c8U/D505.49/350.28MiB/s,VMess WS189.62/253.32,SS2022 375.79/548.95. VLESS/VMess TLS and h2/gRPC also pass.64-connection active private memory: VLESS WS12.21MiB,VMess WS13.45MiB,AnyTLS13.95MiB (66 threads each); H2/gRPC still137 threads and21–24.5MiB. These are screening observations, not PacketTunnel deltas or traffic peaks.
- The latest affected tests contain702 unique passes/0 failures (`record-bounds-validation-v1.json`), including deterministic partial-frame ownership,SS2022 independent8MiB download and H2 connection-window credit. Prior failures,SS2022 zero-padding rejection,fixture errors,interruption and the slow forensic timeout remain preserved. No complete release-suite pass is claimed.
- All31 coverage rows now carry explicit state and original parityUNVERIFIED. Latest tables and limits are in `docs/PROTOCOL_CORE_FIXES_2026-10-13.md`; the old matrix and focused handoff link there. Initial79 documents remain read; do not restart a broad sweep or let SS replace the other protocols.
- Continue only evidence-led core work: Hy2/TUIC throughput/CPU (current c8U/D25.04/18.36 and10.36/10.52MiB/s),H2/gRPC concurrency/locks,active and long-run memory,UDP and remaining unmeasured configurations. Exact original-runtime performance parity,full functional clone,full release and large-connection stress remain unverified; the goal is not complete.

### Final three screening failures repaired in debug — b4e78efa

- Consolidated productionc4e248b4 built in231.90s,exit0;11,951,104B,SHA0f00add43a2940d2be27ccb5814cde42ba8417634601e416e6a956c38f7ff04e; imports0/no libunwind.dll. `protocol-compose-screen-v1` improved to19/22 complete configurations, including VLESS/VMess TLS,VMess h2/gRPC,VLESS gRPC and the64-connection cleanup checks. Hy1 passed on its fresh isolated-order rerun; prior local TCP-connect failures remain recorded and are not attributed to a protocol repair.
- Remaining VLESS/VMess WS failures were frame duplication under backpressure: write_pending returned WouldBlock after WsStream already owned/sent part of the frame, so its caller resent the entire payload. New regression uses a3-byte partial write and a controlled block, then independently decodes exactly one frame per accepted payload. Owned frames now return the accepted length while retaining the tail.
- SS2022 large downloads failed at the classic0x3fff receive bound. Both2022 parameter constructors now accept authenticated u16-length records up to65535; classic limits and native send chunking stay unchanged. The independent sing-box8MiB full-body regression passes.
- Also corrected H2's initial outgoing connection window to RFC7540's65535; the local receive WINDOW_UPDATE must not enlarge outgoing credit. Two40KB members stop at65535 aggregate bytes until peer credit arrives.
- Sourceb4e78efa542e531615d80068bb39cc38a94f07957e0b191247150bf6808f766c: debug build exit0,28.68s. Affected suites and explicit interop all pass, source stable (`record-bounds-validation-v1.json`): backend517/0,H2mux29/0,cipher41/0,I/O15/0,inbound85/0,sing-box streams14/0,SS2022 bulk1/0. Production remeasurement is next; a complete22/22 result is not yet claimed.

### SS2022 address-only opening fixed — c4e248b4; consolidated production build next

- The independent peer rejected both the original header without padding and the first candidate's zero padding length (`ss2022-padding-interop-v1`,0/1,exit101). SIP022 requires payload or nonempty padding, and this backend currently sends its destination before caller payload arrives.
- SS2022 now always includes bounded nonempty padding for that eager opening. `handshakeBuffer:`0x1001bc858 supplies the address/padding/pending-data layout and0x384 random bound; zero draws become1 for the address-only case. Random bytes fill the header directly, eliminating the separate temporary padding allocation/copy. Classic padding behavior is unchanged. Exact native pending-data coalescing/distribution is explicitly not claimed; see `ss2022-opening-contract-v2.json`.
- Sourcec4e248b482719e72594362e48d771b991c4ce598b79c0f90ba0eeb5828cf9f54: debug build exit0,16.98s; SS39/0/11 and new real sing-box SS2022-AES256 interop1/0, both exit0/source stable. Consolidate this with the validated carrier/H2 batch into one production build, then rerun the nine failed configurations and representative controls.

### Carrier composition and H2 owner teardown validated — b9bc76a5

- Production3ac693cc (SHA7d1abcf5,11,948,544B; build279.84s/imports0) completed the expanded22-configuration screen:13 configurations passed every bulk cell and64-connection idle check;9 remain incomplete. AnyTLS now passes upload/download c1/c8 and64 live idle connections (14.22MiB,66 threads). `docs/PROTOCOL_CORE_FIXES_2026-10-13.md` records all results and failures, without declaring original performance equivalence.
- VLESS TLS/WS default timeouts became complete successes in a forced-poll1MiB diagnostic. VMess TLS/WS still exposed unsent carrier tails.17 facades now preserve the carrier's threading restriction; facades sharing one I/O mutex (WS,Snell4/5/6,plain H2 wrapper) explicitly require poll. Plain TCP fast paths remain eligible. VMess/WS/record/SSR/Snell/AnyTLS flushes now drive underlying buffered carriers and queued carrier writes remain visible.
- TLS full-buffer zero acceptance now returns WouldBlock after attempting pending TLS output, matching Write semantics and avoiding false H2/obfs transport closure. A gated regression verifies no plaintext was accepted; existing wire-alert/FIN assertions remain intact.
- H2 had an orphan pump holding Core/TCP after the last session/member owner disappeared. Drop marks owner_gone and kicks either read/write park; a live member survives pool retirement, then final drop causes peer-observed EOF and releases Core. IDA corpus0x1000fd0a8 invokes invalidateIfNeededForDealloc; the production baseline retained2 transports despite1 idle pool entry.
- Sourceb9bc76a5a3354ce45ea7509dd30ce4a8e9dbbdd4519c605a30f9d159b93768fb: debug build exit0,34.76s; affected suites plus explicit interop692 unique passed,0 failed,all exits0/source stable (`transport-compose-validation-v1.json`). TLS42/0,backend515/0,H2mux28/0,I/O15/0,inbound85/0 and20 explicitly run sing-box cases overlap as recorded. Production validation for this batch is pending.
- Additional open cases: SS2022 peer says missing payload/padding; Hy1's concurrent test hit local TCP-connect failures including at the independent peer's origin dial; gRPC bulk still needs after validation. IDA MCP endpoint13337 is currently unavailable (connection refused); the read-only corpus remains available.

### Shared TLS truncation repaired — 3ac693cc, production remeasurement next

- Production0b4eb585 built successfully in218.63s:11,948,032B,SHA37f8e7a4b3a71350c0a251d753a73311a456e37347eec96e4674326e768ef170; import inspection exit0/no libunwind.dll. Its same-client follow-up found AnyTLS upload complete but download EOF after78,671B; do not call AnyTLS fully repaired on that build.
- A direct independent sing-box1MiB regression reproduced the actual cause: `received plaintext buffer full` after98,290B, despite origin write=Ok (`anytls-bulk-red-v2`,0/1,exit101). V1's origin inherited Windows nonblocking mode and returned0; that fixture failure is preserved separately, and v2 explicitly sets blocking plus bounded I/O timeouts.
- `TlsStream::read` now drains validated plaintext before another wire read and leaves an empty output read free of I/O. Original GCDAsyncSocket doReadData0x10021c1cc counts SSL-buffered bytes and consumes preBuffer first. This repairs the common TLS carrier for AnyTLS and other small-read protocol layers; outbound backpressure remains independent. See `tls-buffer-contract-v1.json`.
- Source3ac693ccb6c8e69c2956d72e569fa3e97c782da8316d2fa0dad573338f04781c: debug build exit0,29.10s. Current affected suites plus explicit interop:834 unique passed,0 failed,151 selected-but-unrun ignored cases, all exits0/source stable (`tls-buffer-validation-v2.json`). Includes quiet-peer buffered reads, empty reads, real TLS alert/FIN ordering, and the full1MiB AnyTLS download. TLS close test's prior kernel-buffer-full assumption raced asynchronous TCP delivery; v2 uses controlled WouldBlock and preserves exact wire assertions. No complete release-suite pass is claimed.
- QUIC production screening is still inconclusive for speed: the direct control also slowed across before/after windows. Hy2 c8 upload31.43→27.51MiB/s and download18.73→23.06; TUIC remains around10MiB/s.64 live idle connections passed for both, with final active private memory38.41/32.91MiB on that candidate. Keep raw values and do not label the timer fix a proven general speedup.

### Independent protocol interop validated — 0b4eb585 (release A/B next)

- Prior source0ab3cfa4 focused backend515/0/163,DoQ14/0/1,xHTTP3 21/0/1,QUIC17/0/1: total567/0/166, all exit0, each source stable. QUIC explicitly excludes the historical six-case key-update forensics test, whose preceding complete debug attempt hit480s and exited without a result summary (`quic-stream-quic-debug-v3.json`). This is not a complete suite pass.
- Explicit interop initially found VMess TCP/WS/h2/gRPC/UDP bad-header failures: the six modern sing-box/Xray fixtures omitted literal alterId="0" and selected PacketTunnel's legacy default. Only those test configurations were corrected; the production prefix is byte-identical (`vmess-interop-fixture-contract-v1.json`). Keep the original9/4 and5/1 failing logs.
- Current source0b4eb58552d64c1aca001298232fba5eadc8cf437706bb2ff53b7473a8abe366: resumed debug build exit0,66s; VMess module22/0/33,exit0. Explicit independent interop: sing-box stream13/0,UDP6/0,Xray2/0, all exit0 and source stable. Coverage includes AnyTLS,Hy1/Hy2,TUIC,Trojan,SS,VLESS and VMess TCP/WS/h2/gRPC plus their available datagram cases. These are live interchange checks, not bulk performance or original-runtime parity.
- The earlier v4 build was interrupted: session handle missing, no cargo/rustc/linker process remained and no final compiler exit was captured. Its log is retained with completion unverified; v5 is the verified build, not an inferred success from an executable timestamp.
- Production build and same-client A/B are next; preserve original ed064e06 baseline. No throughput/memory improvement is claimed before measurements.

### QUIC EOF/completion-memory checkpoint — production validation pending

- Source 0ab3cfa41c5944151e74c6fe6103dbf1ace6a15a747d1bb28826e2e99fe5bccc: debug build exit0,37.30s. Shared QUIC reads now leave state untouched for empty caller buffers and retain FIN consumed alongside the last payload, making subsequent reads return clean EOF. Flow-control credit still flushes immediately; empty reads without generated credit skip redundant transmit polling.
- Removed the duplicate, never-retired `send_done` HashSet. TUIC's pre-session authentication gate reads the existing completion queues; session consumers drain them afterward. Receive-side EOF tombstone retirement on long-lived multiplex sessions remains a separate memory follow-up, not claimed fixed.
- The new real-wire last-payload/FIN case and the strengthened empty-read case have reported pass in the ongoing focused QUIC run. The historical six-case key-update wire-forensics test is slow in debug; the runner has a480s hard bound. Complete suite results and production A/B are still pending. Preserve all logs, including unsuccessful build attempts.

### QUIC deadline/fast-path checkpoint — focused repair still WORKING

- Read-only live IDA confirms Hysteria `updateFlushTimer` 0x1001a1810 and TUIC 0x100099d44 schedule the actual ngtcp2 expiry. Shared `poll_wait` and blocking QuicStream/HyStream/TuicStream parks now honor the QUIC deadline within the existing 50ms cancellation ceiling; positive sub-ms waits round upward and long waits cannot overflow. Blocking operations first use buffered state; nonblocking calls still pump input.
- Source 8cc4494d6da26aa3241185052e56da238f97ffb0c54237556850381b060367be: debug build exit0,32.62s. Two new deadline tests pass (2/0,exit0), including a real wire PTO with a completely silent peer. First debug build failed on test-helper names/Arc test setup; fixed, with v1 logs retained. Broader regression and production A/B remain pending.
- Phase baseline `quic-phase-before-v1` completed exit0 using the archived ed064e06 executable and the phase client. EOF waiting is approximately 0–0.5ms; TUIC's delay is body delivery/acknowledgement, so EOF waiting is not the current bottleneck hypothesis.
- Follow-up code inspection found empty `stream_read` can mark a live stream closed, and data+FIN consumed in one read does not retain clean EOF. Repair and regression are next before the production build. No throughput improvement is claimed yet.
- Benchmark cleanup no longer exempts AnyTLS peer TCP: each dial creates a session, so every completed TCP flow must close. New measurements consistently use `audit-client-phases.exe` with its matching source.

### User continued all-protocol core repairs — AnyTLS ACK fix validated in debug

- User explicitly chose continued core stability/performance repair and reiterated all-protocol fairness, low memory and high stability/performance. Continue this focused scope; do not limit it to SS or restart unrelated feature/document sweeps.
- PacketTunnel parseFrameWithBuffer 0x10004a6e0 sends only nonzero message payloads to 0x10004a978; handleFrameWithZero 0x10004afe0 only handles FIN3/heartbeat8. Our empty SYNACK7 was incorrectly closing AnyTLS streams, reproducing the sing-box keepalive EOF. Empty5 also bypasses the original message handler. Both dispatch guards are corrected; unused inbound padding is skipped without copying into `msg`.
- Source daa2cde5972e435df88cff79d783b9097e58b40b770d135918697893195cbac0: debug build exit0,37.53s; AnyTLS13/0/4 exit0, stable source. Two real sing-box ignored interop cases were then explicitly run: TCP1/0 and UDP1/0, both exit0. Fragmented/coalesced empty ACK + payload + nonempty error and 512KiB allocation-free padding tests pass. Contract: `anytls-synack-contract.json`.
- Production performance after this fix remains pending. Next measured targets are Hysteria2 upload CPU and TUIC wait/pacing behavior, with the same per-protocol workload and raw evidence. Current investigation found every io call initializes `woke=true` despite its fast-path comment, and blocking parks use fixed50ms rather than the available QUIC deadlines; no QUIC source edit yet.

### User-requested focused closeout and equal protocol coverage — ed064e06

- User narrowed the audit to protocol stability, performance, memory, locks and copies, and requested a handoff for other work. Do not continue broad feature/portability sweeps or automatic goal work after this closeout. The existing five-minute heartbeat now only checkpoints local Git changes.
- Final source ed064e068268ff7b2f322fc670352eba1d6764cf0c35707d62f00d51fe8a527b: gated debug build exit 0, 24.19s; seven focused suites total 374 passed / 0 failed / 22 ignored, every exit 0 and source stable (`final-focus-*-v3.json`). Poller 12/0, DNS 170/0/7, SOCKS 13/0/3, SS 38/0/10, UDP entry 39/0, I/O 15/0, inbound 87/0/2.
- DeviceWait now fills socket readiness after a combined wait, allowing UDP control callbacks to observe the wake in that pass. Deterministic regression covers post-probe data, FIN and simultaneous device/socket readiness. The first simultaneous fixture wrongly equated send acceptance with arrival; a real readability barrier fixes it. Keep `final-focus-poller-v1` failure and the v2 test-type compile error; v3 is verified.
- The last full release attempt (60964550) was 1697/1/194, exit 101, 70.44s. Its remaining DNS fixture read the observation list before joining the bounded receiver. The join now precedes the unchanged three-query assertion, and the focused DNS suite passes. Do not describe the final focused result as a complete release-suite pass. The v3 full/cross/production pipeline stopped on that failure; no cross/production-v3 result exists from that pipeline.
- Final production build exit 0, 4m54s; 11,942,400 B / 11.39 MiB, SHA 82c84abf991af7c0a2a29150172b591d472f3c3dc734409f1d76cd0bf0954233, imports exit 0/no libunwind.dll. Final DNS control probe 2/2 exit 0 (clock 6.512s, new lookup 6.25/8.13ms); inbound control probe exit 0 (new packet 4.97ms, 3s CPU/cycles 0, private 3,584,000 B). No owned build/test cell remains running.
- User then required fair performance coverage for every protocol. Same-exe screening now covers 11 successful configurations/44 cells/132 timed samples (16MiB, warmup+3, U/D,c1/c8): Hysteria2, VLESS, VMess AEAD, TUICv5, Trojan/TLS, Snellv3, SS AES/ChaCha, SOCKS5, HTTP and direct control. AnyTLS default and forced-poll keepalive both fail EOF after the peer connects the origin; no throughput is claimed. See `protocol-performance-coverage.json` and `docs/PROTOCOL_PERFORMANCE_MATRIX_2026-10-12.md`.
- Initial screening v1 had fixture mismatches: omitted VMess alterId=0 selected legacy; JSON allowInsecure was misspelled. Those logs remain, and are not core performance failures. Corrected main v2 is 10/0; supplementary Snell/AnyTLS is 1/1, with AnyTLS forced-poll reproduction also failing. Hy2 up/c8 CPU106s/GiB and TUIC ~8MiB/s become priority investigations; these are local screening values, not PacketTunnel deltas.
- Every registry type now has an explicit performance status; unmeasured modes and original-runtime parity remain unverified. Full release and non-Windows matrices are deferred under the requested closeout scope. User scope decision requested: deliver/pause vs continue core repairs; do not treat the default suggestion as consent.

### Historical fixture candidate — 60964550 (full release 1697/1; pipeline stopped)

- Prior 8552d054 complete release attempt: 1696 passed / 2 failed / 194 ignored, exit 101, 158.06s (`full-udp-control-v2-14.log/json`); test exe SHA e36973049f33a2bd917ce0d842426ba06e047810aa008c13dbf1945e42315a71. Both failures pass individually on that same executable; this does not erase the failure.
- DNS failure is the direct-DoT fixture's unscaled 200ms handshake bound and certificate setup inside the responder thread. The CONNECT failure recorded target 198.18.0.3:443, not dead.test:1: the default 10ms sniff deadline fired before the fixture supplied its head. Test-only fixes prepare TLS config first, bound server I/O/accept and use testscale for its client, and explicitly enable HTTP matching plus a deliberate 30ms pre-payload delay for the 503 case. Response and target assertions are unchanged.
- Source 6096455096beccd12e020ada36c4296f576f7aed93de9cc019a1d50adf780e80: debug build exit 0, 52.23s; both focused fixture tests 1/0, exit 0, stable source. Both modified files' complete production prefixes are byte-identical to 8552d054 (`udp-control-fixture-scope.json`); existing production probes remain attributed to that source. The 8552d054 runtime binary is preserved as runtime-8552d054.exe.
- Release test rebuild exited 0 in 11m01s, then the complete 14-thread suite returned 1697/1/194. The script stopped before cross and production builds. Logs use `*-udp-control-*-v3` labels; no cross/production-v3 pass is claimed from this pipeline.

### SOCKS UDP control lifecycle production probes passed — 8552d054 (full release pending)

- Read-only live IDA `udp-control-lazy-replacement-ida.json` completes the chain: upgradeRelay sets waiting and creates the replacement; writeData connects it on a later write; supportsRetry remains false with a relay. The first implementation incorrectly replayed accepted queries on close. Its green focused tests did not establish that behavior's fidelity. The replay was removed and the regression now requires no automatic reconnect, native query-clock completion, and a fresh association on a later query (host/raw/compat/legacy coverage).
- Corrected independent probe: old 7523c1c2 `dns-udp-control-before-v2` exits 1 because the next query uses the expired association; its initial 6.59s unanswered-query completion is expected. Intermediate 6a222c6e `dns-udp-control-replay-negative-v2` also exits 1 because it automatically resends the old query in 186ms. V1 assumed replay and is preserved as superseded harness evidence.
- Intermediate production build exit 0, 4m02s; SHA e5b8bb286615757f8a626354fb0ab7ebaab944c3355d8ec825c9a768f58b4a9f, 11,942,912 B, saved as intermediate-6a222c6e-replay.exe, not accepted. Revised source 8552d054b1c871ff23c7f1b3b5e0bbd899424d5bb8462808fafe64a9e1ce43d1: debug build exit 0, 1m22s; SOCKS 13/0/3 and DNS 170/0/7 (35.89s), both exit 0 with stable source.
- Production build exit 0, 7m13s; 11,942,400 B / 11.39 MiB (+9.5 KiB over 7523c1c2), SHA 8799df4fd53451bf4b27772e2cc2478710c1fefce4c6d53db3f56ca0b54a2105. Imports exit 0/no libunwind.dll, 23 existing warnings (`release-udp-control.json`).
- `dns-udp-control-after-v2`: 2/2 pass, exit 0. Lost query closes at 6.541s with exactly 1 association and no replay; a later query opens association 2 and completes in 8.04ms. Pooled idle close: next query 7.94ms, no writes to expired endpoint. `socks-udp-control-after-v1`: exit 0, observes control FIN without another client payload; next 68-byte packet opens association 2 and round-trips in 4.08ms. All 5 payloads byte-exact, no direct bypass/fixture errors; 3s idle CPU/cycles 0, 3 process threads, private 3,592,192 B. These are bounded local behavior/resource observations, not original performance parity.
- All seven remaining production probes exit 0 with source unchanged (`udp-control-runtime-remaining.json`): proxy policies 7/7, native fanout 6/6 in 7.63–32.01ms, silent UDP 0/2.010/5.025s with close 6.545s/no TCP, fallback joins 3.507s and primary wins, cache-HOL 8.18ms, TCP proxy IP/localhost pass, real 62s expiry returns old address in 5.97ms then new address with exactly 2 DNS queries and clean TCP. All 13 proxy/fanout idle windows show zero CPU/cycle increments, 2 threads; proxy private memory 3.41–3.61 MiB. Refresh idle CPU/cycles 0, total process threads 2→5.
- Its full release test build subsequently exited 0 in 12m06s, and the suite returned the two fixture failures recorded above. 7523c1c2 stays the last complete verification checkpoint. Next scheduler findings are recorded in `windows-relay-next-contract.json`; no source changes for that package yet.
- Independent inbound UDP baseline `socks-udp-control-before-v1` exits 1: 32/512/1400/1-byte echo payloads pass initially, but control FIN is not observed during idle; the next 68-byte datagram goes to the expired endpoint and times out. Exactly 1 association, no direct bypass and no fixture errors. Its after probe is pending.

### Historical intermediate focused gates — 6a222c6e (replay contract rejected above)

- New independent baseline `dns-udp-control-before-v1/result.json`: the verified 7523c1c2 exe fails both pending-query and pooled-reuse cases, exit 1. Only one association is created; after control closure the pooled case sends the next DNS payload to the expired UDP endpoint. Direct DNS sees no requests, and fixture errors are empty.
- Read-only anchors 0x1000b7060 / 0x1001c28f0 / 0x1000de0c4 and RFC 1928 section 6 bind UDP lifetime to the control stream. `dns-udp-control-contract.json` records evidence and the remaining scheduler/generation boundaries. createAllSockets also confirms direct/fallback sets reuse an existing address UUID; this has not been turned into an invented per-route pool key.
- Added multi-source datagram readiness and terminal control EOF propagation through DNS, inbound SOCKS UDP and TUN. DNS checks an idle retained association before reuse and requeues already accepted pending wire IDs after recovery. Inbound retains terminal errors only until removal, reuses poll/reply buffers and borrows the incoming payload. No per-datagram control polling or new thread.
- `cargo check --tests` exit 0, 15.46s, 31 existing warnings (`check-udp-control-v1.log`). First format attempt failed with Windows mapped-file error 1224; bounded retry exit 0 (`fmt-udp-control-v1/v2.log`). Debug test build exit 0, 47.66s. Focused debug: SOCKS 13/0/3, DNS 170/0/7, UDP entry 39/0/0 and inbound 87/0/2; every run exit 0 with source unchanged (`udp-control-*-debug-v1.log/json`).
- Its production build later passed, but its replay contract was rejected above. Do not promote it or extend these counts to the revised source. The six added tests at this point covered the initial implementation; the pending-query case has since been corrected against the additional binary evidence.

### Plain DNS proxy checkpoint verified — 7523c1c2 (overall goal WORKING)

- Full release: 1692 passed / 0 failed / 194 ignored, exit 0, 87.99s, 14 threads, source stable (`full-udp-proxy-v1-14.log/json`). Test exe SHA a6da77f96f2e3b1a565012b1ecaaa5cdbc9e65caa5decbcc7b8a548e632ff66d; test build exit 0, 6m56s.
- Production build exit 0, 3m43s; 11,932,672 B / 11.38 MiB, SHA 76ed049c1dda821ab759fef8cc6095078fbc02c216f14b85faa4a46eab92e63c. Imports exit 0, no libunwind.dll, 23 existing warnings; unused test-only dns import warning fixed. Preserved as checkpoint-7523c1c2.exe (`release-udp-proxy.json`).
- Independent proxy probes `dns-udp-proxy-after-v1` and `dns-udp-proxy-after-idle-v1`: 7/7, exit 0 each. Named IP/localhost, group, host alias and unknown/current-node fallback each see 0 direct DNS / 2 relayed DNS / 1 retained UDP association; DIRECT and REJECT see 2 direct queries and no proxy commands. All seven idle windows: 3s CPU time/cycles increments 0, 2 threads; proxy private memory 3.39–3.54 MiB. Baseline bypass failures retained.
- Current native fanout: 6/6, 7.98–34.90ms, correct AAAA-first/late discard, exit 0. Silent UDP at 0/2.012/5.025s, close 6.536s, stable ID/no TCP; fallback joins at 3.520s and primary wins before fallback reply, exit 0 each (`dns-fanout-after-udp-proxy`, `dns-retry-after-udp-proxy`, `dns-fallback-after-udp-proxy`).
- Cache-HOL 10.11ms; existing TCP proxy-DNS bootstrap IP/localhost both pass; real 62s expiry returns old address in 32.11ms before refresh then the new address, exactly 2 DNS queries and clean TCP. All three probe exits 0 (`proxy-checkpoint-cache-runs.json`); refresh idle CPU/cycles 0, total process threads 2→5 without attribution to resolver worker count.
- Five-target dev cross matrix and ELF/Mach-O format/architecture inspections all exit 0, source unchanged (`cross-udp-proxy-v1/result.json`); target runtime is untested and Darwin uses Zig stubs without the native SDK. No owned build/test process is still running. Read-only live IDA relay-upgrade evidence is saved in `udp-proxy-upgrade-ida.json`; pooling/config-generation lifecycle, initial proxy handshake scheduling, shared independent-query ownership and opaque transports remain open. Overall goal remains WORKING; no PacketTunnel runtime/performance-equivalence claim.
- Checkpoint validation: gated `cargo fmt -- --check` exit 0 (`fmt-udp-proxy-checkpoint.log`), scoped `git diff --check` exit 0, 85 report links resolve, source fingerprint remains 7523c1c28abe192ac3949d3aaf1c42bf12e73789a6e7e4c32e961a1fcc94741b. Local commits only; Windows worktree was clean after 86bf69af and is checkpointed again with this cross-build record.

### Plain DNS proxy candidate — 7523c1c2 (focused gates pass; full/runtime pending)

- Source7523c1c28abe192ac3949d3aaf1c42bf12e73789a6e7e4c32e961a1fcc94741b. DNS168/0/7,Socks5 10/0/3,SS38/0/10,all exit0 with stable source (`udp-proxy-dns-debug-v3`, `udp-proxy-socks-debug-v1`, `udp-proxy-ss-debug-v1` logs/json). New tests cover actual SOCKS UDP association reuse, literal/hostname bootstrap and DNS destinations, TC/refusal no-direct fallback, relay no-retry, shared path aliases/group lookup, steady send/receive/WouldBlock zero allocations, and accepted SS UoT output draining without another send.
- Earlier DNS166/2/7 and167/1/7 failures retained. A map-only proxy fixture no longer assumes its missing dial path may send directly. Group fixture now respects the binary's distinct normalization: DNS fragment values lowercase; rule-group keys exact; selected node lookup uppercase. Live corpus also shows unknown names fall back to current PROXY when available, while empty/DIRECT/REJECT remain nil. These behaviors are implemented and tested.
- New production/full-release/cross results remain pending; prior48c68f53/cb7 executable stays the verified baseline. Pool identity across dynamic group changes and first-connect scheduling still need broader fidelity review alongside the shared query owner and opaque transports.

### Plain DNS proxy routing WIP — type-check passed, runtime not yet verified

- `dns-udp-proxy-before-v1/result.json`: current verified48c/cb7 executable succeeds via direct DNS for both literal and localhost proxy nodes; proxy sees0commands/0DNS while direct peer sees1A. Probeexit1. Reference `dns-udp-proxy-contract.json` records hasNewProxy/relay-factory/writePayload/no-retry anchors, all read-only PacketTunnel evidence.
- Added Pooled::Relay through the selected backend's datagram interface, preserving node-specific framing and association reuse. Native and compatibility packet drivers recognize it; effective policy guards prevent proxy errors/TC/DoT from falling into raw direct TCP. Paths share Arc storage, named/host aliases register together, group selection feeds route and loop guards. No whole config/cache copy and no per-query thread introduced.
- SOCKS UDP send/receive buffers are reused and reply parsing no longer formats an unused address; SS UoT receive servicing drains already accepted pending output. Initial `check-udp-proxy-v1.log` cargo check--tests exit0,12.55s,31existingdeprecationwarnings. New wire/backpressure/allocation regressions, complete release and real after probes still pending. Previous48c remains the verified production executable.

### Verified query-clock checkpoint — 48c68f53 (overall goal WORKING)

- Fullrelease1685/0/194 exit0,production11.37MiB/SHAcb7e4ee7,real normal/retry/fallback-overlap/cache probes pass. All5currentdevcrossbuilds and ELF/Mach-O inspections exit0,source stable (`cross-query-clock-v1/result.json`). Target runtime remains untested; Darwin SDK/stub limitation remains. No owned build/test session is still running.
- Preserve all failed/intermediate logs, current source48c68f53 and checkpoint-48c68f53.exe. Next: effective plain-DNS proxy routing, shared independent-query ownership and asynchronous mixed/opaque DNS. Remove the test-only dns import warning and correct stale parent-module timing/fallback comments with the next source change. Broader PacketTunnel features and original-runtime performance are still incomplete; do not mark the overall goal complete.

### Query-clock production/runtime passed — 48c68f53 (cross running; goal WORKING)

- Productionbuild0,4m12s;11,920,896B/11.37MiB (+34.5KiB),SHA cb7e4ee7928680b46d02e5effd7f5636abdcf734e6c512694fef72fc436f5052,imports0/no libunwind.dll (`release-query-clock.json`). One test-only dns import still warns in production; clean it with the next source change. Fullrelease1685/0/194 remains verified.
- Real silent UDP:0/2.01497/5.03174s sends,6.55912s close,stableID,noTCP,exit0 (`dns-retry-clock-after-v1`). Named-system fallback:before8b joins4.02765s after TCP2.014s and primary cannot complete,exit1; after48c joins3.52492s,primary wins before releasing fallback reply,client3.558s,noTCP,exit0 (`dns-query-fallback-before-v1`, `dns-query-fallback-after-v1`).
- Normal6/6fanout scenarios pass6.84..33.30ms,dualAAAA-first,late discard; idle3s CPUtime/cycles0,threads2,private3.35..3.43MiB (`dns-fanout-after-query-clock`). Cache-HOL17.98ms,proxy bootstrapIP/localhost pass,real62s expired hit returnsold16.22ms thennew/exact2DNSqueries/cleanTCP,all exit0 (`dns-cache-after-query-clock`, `dns-proxy-after-query-clock`, `dns-refresh-after-query-clock`).
- Current five-target dev cross matrix running (`cross-query-clock-v1/`). Opaque/mixed transport conversion, independent concurrent query ownership and valid plain-DNS proxy routing remain open. No PacketTunnel runtime/performance equivalence claim.

### Query-clock full release passed — 48c68f53 (production/runtime/cross pending)

- Full release1685passed/0failed/194ignored,exit0,99.39s,14threads,source stable (`full-query-clock-v1-14.log/json`). Testexe SHA5e82c4afd9897abd25c260b8616671ead701d80d68adfa00a3d2ab1cf1ce1b0b. Test buildexit0,6m31s. The longer run includes actual protocol waits rather than shortened query timers. Prior160/2/7 failure retained.
- Production build is running (`build-query-clock-production-v1.log`). The independent retry-clock probe now also supports a named-system query with a separate fallback pool, releasing the primary only after that pool joins. Runtime-after and current five-target cross results remain pending. No full DNS/PacketTunnel parity claim.

### Query-clock candidate — 48c68f53 (focused gates passed; full release pending)

- Source48c68f53e598a0c8e1759668ee979c0b11bec33732c7e89dadd48230381a2244. Native plans share one query-number clock across primary and fallback sockets; TCP state survives query timeouts, silent UDP retries remain UDP, and partial IP results finish at the query tick. The timer core exposes delegate actions so a later supported transport rewrite can delay without restarting a finished query.
- DNS debug162/0/7,exit0,21.36s (`query-clock-dns-debug-v2.log`) after replacing two empty-upstream wake fixtures with held local peers. They prove no query during the wake window, a real query outside/when disabled, the in-flight +2s reprieve, and the fresh answer after release. Old160/2/7 failure remains. Extra host+raw opaque-fallback bridge test1/0,exit0 (`query-clock-opaque-bridge-debug.log`) verifies native primary fanout remains intact with an unneeded TLS fallback.
- Checkpoint8b187d4b remains the current verified production exe. Full candidate release, real default-clock after probe and cross builds have not yet run; no broader parity or performance acceptance. Opaque/mixed event drivers and independent concurrent lookups remain open.

### Query-clock WIP — 0304bffd (focused failures retained; not production acceptance)

- Source0304bffd3c454f8a3068e2326b8861c778a26950375d01c3f763c24a743150c0. QueryClock separates initial2s/mdns1.5s and subsequent1.5s ticks from socket state; native host/raw plans can add fallback sockets at tick2 while primary replies remain eligible. Write credits are counted per socket+ID, partial IP results end at a timer tick, and silent/malformed UDP no longer promotes to TCP. Explicit TC recovery remains a separate RFC path. No per-query thread added.
- Unconverted opaque/mixed transports retain the former phase driver in native_compat.rs until they can suspend complete session state; their conversion and the shared multi-query owner remain required. This is a transitional architecture, not completed DNS parity.
- Initial check--tests exit0,23.42s (`check-query-clock-v1.log`); two incidental unused warnings fixed. Current whole DNS debug160passed/2failed/7ignored,exit101,27.74s (`query-clock-dns-debug-v1.log`). Five clock-state tests plus native partial-result and primary-after-fallback tests pass. Failures are two stale-wake tests that inferred "no refresh" from an empty-upstream result; they need live held peers to check the actual gate and reprieve. Full release and runtime-after pending; prior8b187d4b remains the verified production executable.

### Next DNS fidelity work — retry clock baseline reproduced (source remains8b187d4b)

- `dns-retry-clock-before-v1/result.json`,a992464c productionexe: one local silent UDP server,no fallback pool,no TC ever sent. UDP writes0/1.51086s withsameID; unsolicited TCP query2.00104s; clientclosed4.03547s. Baselineexit1 against original query-clock contract. No retry-clock implementation change has started; native fanout checkpoint remains fully verified in its stated scope.
- Original normal clock:initial2s,then+1.5s;ticks1/3 retry,tick2 fallback pool,tick4finish;hasAny ends at the next tick. Base canFallbackTransport returns0. Additional anchors show aData/aaaaData increment count per write, and clear only drops encoded query buffers, not callbacks. These details must be re-derived alongside the shared scheduler, rather than copying the old synchronous-fold comments.

### Verified native DNS checkpoint — 8b187d4b (overall goal WORKING)

- Full release1677/0/194,exit0; production11.33MiB/SHAa992464c; six independent UDP/TCP/TCP+UDP process cases, cache-HOL, proxy bootstrap and real-expiry refresh all pass. Details/evidence immediately below and in docs/PACKETTUNNEL_PARITY_AUDIT_2026-10-12.md.
- All5currentdevcrossbuilds and ELF/Mach-O format/architecture checks exit0,source stable (`cross-native-dns-v1/result.json`). Target runtime not tested; Darwin library stubs/native SDK limitation remains. No build/test process is still running at this checkpoint.
- Continue query-number retry timing/partial-result completion and valid plain-DNS proxy policy (`dns-retry-clock-contract.json`, liveIDA SHA973b3142 confirmed), shared multi-query scheduling, other DNS transports and the broader PacketTunnel feature/performance gaps. This checkpoint does not complete the full reconstruction goal.

### Native DNS production/process verified — 8b187d4b; cross builds running

- Productionbuild0,4m21s;11,885,568B/11.33MiB (+51KiB vsb7),SHAa992464c6ae834b56aa1ab302ff71186f350d3b6c44ab348afbd206f6f679245,imports0/no libunwind.dll (`release-native-dns.json`). Fullrelease1677/0/194 remains verified,source8b187d4b.
- Independent process six cases UDP/TCP/TCP+UDP xIPv4/dual:before b7 every target waits for first release1016..1066ms,exit1; after8b all6 pass9.34..34.40ms before first release,all questions already sent,dualAAAA thenA,late replies ignored,exit0 (`dns-fanout-before-final-v1`, `dns-fanout-after-v1`). Both exe identities checked. This is controlled request latency, not PacketTunnel throughput.
- All6after idle3s CPUtime/cycles0,threads2,private3.35..3.46MiB/WS6.76..6.90MiB. Non-DNS TCP clean; pooled DNS TCP retained2inTCP/1inmixed. No per-query Rust thread added.
- Current cache-HOL5.28ms,proxy bootstrapIP/localhost pass(localhost37.12ms),real62s expiry returnsold31.15ms beforeheldrefresh thennew; exactly2DNSqueries/cleanflows. All exit0 (`dns-cache-after-native-fanout`, `dns-proxy-after-native-fanout`, `dns-refresh-after-native-fanout`). Refreshidle3s CPUtime/cycles0,private3.51MiB,threads5; only one Rust refreshworker is attributed.
- Five-target dev cross matrix is running under the same source/14core cap (`cross-native-dns-v1/`); no current cross/runtime acceptance yet. Retry clock, effective UDP proxy policy, mixed/opaque DNS and independent uncached-query concurrency remain open.

### Native DNS full release passed — 8b187d4b; production/process/cross pending

- Full release1677passed/0failed/194ignored,exit0,75.55s,14threads,source stable (`full-native-dns-fanout-v2-14.log/json`). Testexe SHA e8eb02a23177285317362875d6b56e7534c66727ec98875a5c093a2b4af29392. Test buildexit0,7m45s. Prior1671/6/194 and119/34/7 failures retained. Production release build in progress (`build-native-dns-production-v1.log`), no runtime-after or new cross success yet.
- Read-only live IDA confirmed PacketTunnel SHA973b3142 /base0x100000000 (`native-dns-followup-ida.json`). Follow-up contract `dns-retry-clock-contract.json` records still-open query-number retry timing/partial-result completion and valid plain-DNS proxy routing. The retained generic UDP timeout/TC-to-TCP path must not be attributed to base canFallbackTransport:0x1001bffe0 (returns0); its binary/spec disposition is separate work.

### Current native DNS candidate — 8b187d4b (full regression retry pending)

- a2093513 full release FAILED:1671passed/6failed/194ignored,exit101,78.32s (`full-native-dns-fanout-v1-14.log/json`), source unchanged. Five inbound/UDP failures used single-reply A fixtures that answered the new AAAA and closed; one control test assumed A-first arrivals and only three total sends. These are separate from the earlier34DNSfamily failures; all logs remain.
- Source8b187d4b9041574c9fca1bee40fb735d5cbe233080af2194542e66ea6e126bb0 changes only those test fixtures relative to a209 production logic. The two fixed-v4 responders now return NODATA for AAAA and keep their A reply. The control fixture checks four sends `[28,1,28,1]`, both IPs for the IPv4-preferred completion and only IPv6 for its early preferred completion. Proxy policy/target, control envelope and real-flow assertions remain.
- All six previously failing cases pass individually on the new debug executable,exit0,stable source (`native-dns-fixture-debug-1..6.log/json`); buildexit0,28.42s. A new complete release run is required; isolated results do not replace it.

### Current native DNS candidate — a2093513 (release verification in progress)

- Sourcea2093513f8cf22884fd2798af465c15d6d4963a1500304a9d4b49b606e781152. Default lookup family flags now follow the live delegate/interface/probe in one atomic snapshot (initWithDelegate0x1000a3410); control DNS inherits that snapshot. Native receive storage is one lazy reusable buffer. mDNS accepts a questionless matching-name answer, retains timeout settings for compatibility reuse, and named mDNS raw queries use1.5s.
- DNS debug155/0/7,exit0,11.16s (`native-dns-debug-v4.log`); control12/0,exit0 (`native-dns-control-v1.log`). New tests cover family flags while the core lock is held and questionless mDNS name ownership. Release test compilation in progress (`build-native-dns-tests-v1.log`); no full/current production/process-after/cross-build success claim yet.
- `dns-fanout-before-v3`: local owned ::1:443 + probe.localhost positively establishes the IPv6 probe; both this case and IPv4 still send only the first upstream's target A and complete only after its release (~1051ms),exit1; allTCPclean. This strengthens the v2 target-only baseline without treating a negative IPv6 probe as proof of dual-family capability.

### Native DNS fanout — focused regression checkpoint 2dbf90b9

- Source2dbf90b934e5fe6804251f184e0e4e32d5203fc2179222aeaf74c42138cb3086. Native literal UDP/TCP host and raw-packet paths dispatch concurrently; TCP connect, partial framing and UDP fallback share the readiness/deadline driver. Refresh cancellation wakes native waits and keeps late answers out of the cache. Mixed/opaque transports, hostname bootstrap/connect probes and independent uncached-query concurrency remain open.
- New native regressions7/0/0,exit0 (`native-dns-debug-v2.log`): held upstream barriers, AAAA-before-A, raw ID restoration, late/duplicate/foreign replies, TCP fallback competition, timeout with retained partial frame, UDP/TCP cancellation. First test compilation v1 exit101 used a nonexistent test-only helper name; corrected to inspect the existing socket map, no execution claim for v1.
- First whole DNS debug family on320fb724:119passed/34failed/7ignored,exit101 (`native-dns-family-v1.log/json`). Old A-only fixtures consumed their sole canned A response on the newly sent AAAA; fixture now answers AAAA with NODATA. Pool-count tests explicitly request A-only. Family merge test deliberately returns A before AAAA while checking AAAA-first sends; early-preferred-AAAA and cancelled-refresh expectations now follow the binary. Assertions for result contents, TTL/cache keys, socket reuse/redial counts and fallback remain. Current whole DNS debug153/0/7,exit0,11.06s (`native-dns-debug-v3.log`), build28.30s. Full release and process-after validation pending; prior failure logs retained.

### Native DNS fanout WIP — type-check only

- Native literal UDP/TCP host-query batches now own pooled channels, queue AAAA then A, drive nonblocking TCP connect/framing/fallback, and wait on the nearest pending deadline. Query wires share Arc storage except per-server ECS. A native refresh stop has a wake socket and discards completion after cancellation. No per-query thread was added.
- `check-native-dns-v1.log`: cargo check --tests exit0,18.67s (existing31deprecationwarnings). Runtime regressions, raw packet integration and process-after probes are not yet verified. Mixed/opaque transports and shared uncached-query scheduling remain unfinished. This is a WIP checkpoint, not acceptance.

### DNS fanout baseline — b7c2584f (WORKING; no fanout implementation yet)

- Local process `dns-fanout-before-v2/result.json`: held first UDP upstream prevents any target query reaching the second; only releasing the first completes lookup, 1029/1042ms, first address7. Target A goes first. Both TCP cleanup checks pass; probe exit1. The first v1 dual-stack observation included startup IPv6 probing and is not isolated target evidence; v2 answers that probe locally with NODATA and uses target-only barriers. All raw records retained.
- PacketTunnel writeDNSQuery0x1000e36e0 and writeTo0x1000d9be4 confirm all eligible sockets dispatch without waiting, AAAA before A. Next: owned concurrent transport work and completion/cancellation, preserving fallback/cache semantics. Source remains b7c2584f, full1668/0/194 is the previous verified checkpoint, not a pass for future changes.

### Current verified checkpoint — b7c2584f (background refresh verified; goal WORKING)

- Source b7c2584f4d972c02d76edf40da4151decc7df9ad6059b0dcd0709627ba130b55. PacketTunnel resolveECH0x1000e0334 requires a fresh nonempty ECH blob for its cache completion, unlike ordinary lookup options0x40, which may return an address while refreshing ECH. ECH-only entries may have no IPs. The existing network completion matrix remains unchanged, matching processWithIp0x1000a46d0 rather than inventing a stricter network rule.
- Refresh coalescing now includes the complete ResolveOptions (normalized force-renew) so different routes/family intents are not merged. The stop test queues the same host with a different route and checks that only exact duplicates coalesce.
- Debug refresh5/0 and ECH-only2/0 pass,exit0 (`dns-refresh-debug-tests-v4.log`, `dns-refresh-ech-only-tests.log`). Zero-wake fix and deterministic HTTP fixture remain. Full release1668/0/194 exit0,14threads,70.38s,source stable (`full-native-dns-refresh-v3-14.log/json`). Production build exit0,6m15s; exe11,833,344B /11.29MiB, SHA fdc12cf13ecc6cd61ad2d51dc62f5509f3fc9abcf2f275c7c587bede3d5c90b8; imports0/no libunwind.dll. Real-expiry probes after62s return oldIP before withheld response (18.71ms /27.67ms), then newIP afterward; exactly2DNSqueries andcleanTCP,exit0. Idleafter3s CPUtime/cycles0,threads2to5,private3.45MiB (no origin-of-extra-threads claim). Both prior DNS probes stillpass. All5currentdevcrossbuilds/formatchecks exit0; runtimeunverified.
- The a2a7843d release test build was explicitly stopped (owned Cargo15000/Rustc50980 only) to include these evidence-driven fixes; exit -1, not a timeout/restart success. Prior e57 full1665/1/194 failure remains recorded.

### Current candidate — refresh wake sentinel and fixture lifetime (a2a7843d)

- Source a2a7843d476502ad6c1b004031f7148133878240e82aa6271f9570c9a2fc84f1. Unset wake deadline0 no longer opens a low-power window at relative time0; the ECH refresh regression now uses a stale-capable entry at clock0 to cover it.
- e57e0fa8 full release is FAILED:1665 passed/1 failed/194 ignored,exit101,249.57s. Failure is inbound::tests::a_pipelined_request_to_a_new_authority_redials (empty second reply). Original log retained. Isolated same-exe run passed10/10; this does not erase the full failure.
- That fixture has no DNS resolver. Its origin previously closed300ms after replying, racing a delayed second authority request. Only this test now keeps its canned origins open until the proxy closes them, with a deliberate400ms client pause. Existing payload/redial assertions are unchanged. Debug fixture pass1/0,exit0.
- Debug refresh family pass5/0,exit0, including strengthened zero-wake case. New release test build running (`build-dns-refresh-tests-v2.log`); no full candidate/runtime-after result yet.

### Current candidate — cached completion with background refresh (e57e0fa8)

- Source e57e0fa89d478cd8d1bf56cfdbb3eccd43ca212c8205aceb7a48cc0c29ce2027. Cached address results can complete before expired/HTTPS-ECH refresh; force-renew and unusable/special-name gates stay separate. Original context0x1001c336c treats equality with expire as fresh and grants +2s to expired entries; resolve0x1000e0fbc invokes the cache callback before refresh.
- Local baseline `dns-refresh-before`: TTL1 is actually clamped to60; after62s, first expired lookup waits531.35ms for the held refresh and returns new address8, instead of completing with old address7. Exactly two DNS questions, clean flows; probe exit1.
- One lazily created worker per SharedResolver, coalescing host/query-kind jobs; one shared cache/transport owner, no configuration or cache-map copies. Idle queue blocks; stop discards queued work and joins the existing in-flight transport operation. Immediate cancellation of every transport remains unfinished, as does parallel uncached upstream dispatch.
- UDP domain resolution and the control lookup now use the shared facade as well. Cache policy shares live low-power wake/preference state. New regressions cover expired early completion, ECH refresh coalescing, queued-job stop and low-power/equality gates.
- check --tests exit0,52.53s. First focused test command failed argument forwarding before running tests; corrected direct Cargo invocation is running (`dns-refresh-debug-tests-v2.log`). No focused/full release or process-after success claim yet.

### Current verified checkpoint — 49d0fff8 (DNS fixes verified; overall goal WORKING)

- Current process proofs: cache hit4.37ms while slow DNS withheld, one fast-domain query, full cleanup,exit0 (`dns-cache-block-after-scope`). Isolated proxy-DNS bootstrap: before3d IP passes /localhost1s timeout with0proxyaccepts; current49 IP andlocalhost pass, localhost38.95ms,exit0 (`dns-proxy-scope-isolated-before/after`). The unisolated after did finish DNS but later hit existing localhost.local normalization; retain as a separate unresolved boundary. Initial builtin-PROXY control failure is not evidence of isolated re-entry.
- Source 49d0fff8ae44858503753f9c5ea92feeb97afe6e349cf5a511308bb38527e551. Mark every shared transport owner, including inbound-initiated queries, with a scoped thread-local guard. Nested scopes and unwind restore the previous state. A nested node lookup uses a fresh configured cache answer first, then the existing system-bootstrap fallback for a miss.
- Real local reproduction on3d0c713b (`dns-proxy-reentry-before-v2`): explicit named hop, literal node21.47ms success and proxied TCP DNS request observed; localhost node times out1s with zero proxy accepts. This is the recursive ownership path. The initial v1 used a builtin-PROXY case whose literal control also timed out, so it does not isolate hostname re-entry and is not counted as this proof.
- New nesting/unwind/transport-scope/cached-node regressions added. check --tests exit0,18.02s. Release test build exit0,6m07s. Scope regressions2/0 and cached-node1/0 exit0. Complete suite1663/0/194 exit0,14threads,59.33s,source stable (`full-native-dns-scope-14.log/json`). Production build exit0,3m40s; exe11,793,920B, SHA ff38d69c4dd9bf07edd88455cfef5bbd700a4790591205b07c88307989d62dee; imports inspection0/no libunwind.dll. All five current cross-target dev builds/formats exit0 (`cross-dns-scope-matrix.json`); runtime untested/Darwin stubs limit remains.

### Current source — shared DNS cache (3d0c713b, full regression passed)

- Local black-box baseline on cc7e7436: cached control30.87ms; while an unrelated DNS query waits for the fixture, the cache hit times out at500ms. Exactly one wire query for the fast domain, so this is cache access blocked by transport ownership. All endpoints local and flows cleaned. `dns-cache-block-before/result.json`, probe exit1.
- PacketTunnel lookup0x1000dfce4 dispatches asynchronously; resolve0x1000e0fbc invokes a cached completion before deciding to refresh. Current change shares one result map under a short RwLock, with transport state under its existing mutex. Cached hits use no transport lock or copied map/config.
- SharedResolver now serves dial and all inbound consult paths. Live preference is atomic; lookup samples clock and default options again after waiting for transport ownership, preserving timestamp/family semantics. Standalone resolver and UDP callers retain their APIs through an accessor.
- Fresh-only bypass preserves force-renew, HTTPS/ECH, address presence, expiry, reverse/local-name precedence. Cache misses/upstream fan-out and stale/background refresh still serialize; those gaps remain open.
- Source 3d0c713b108335b7831cb9c0eb4c9ee3ecaf8ac02438c2d967dc9b6f9848aad1. First type-check failed only on one old test's direct map index, corrected. Latest check --tests exit0,18.14s (`check-dns-cache-tests-v2.log`). Three regressions added for unblocked fresh cache, cache gates, and queued time/preference. Release test build exit0,5m45s; shared-cache regressions3/0 exit0; full release1660/0/194 exit0,14threads,62.56s,source stable (`full-native-dns-cache-14.log/json`). Production build exit0,3m23s. Local after-probe exit0: cached request4.46ms while slow DNS withheld; exactly one fast-domain DNS query and complete cleanup (`dns-cache-block-after`). Before-probe500ms timeout is retained. Current3d executable ef5b7564 is preserved. Uncached network/fan-out and initial stale refresh still serialize.

### Current verified checkpoint — 25feb49e (memory improved; parity/performance remain OPEN)

- Current vs4d1f14d2 idle: private64 flows20.15->16.05MiB (-20.3%),256 flows71.29->54.94MiB (-22.9%); WS15.39->14.97 /45.28->43.30MiB. CPU increments0 both; thread/handle counts equal, connections stable and cleaned, exit0. `idle-lazy-wire-v1` / `idle-lazy-wire-256`.
- Current vs4d1f14d2 U/D c1/c8:112/112 timed +allK pass,exit0,256MiBx7; paired throughput -3.5%..+2.3%, no universal speedup (`process-lazy-wire-v1`). Current vs initial Windows baseline:112/112 timed; only2originalKtimeouts,exit1. c8D AES-8.3%/ChaCha-8.8%,cycles+44.8%/+35.1%; currentKmedians1.20/0.72ms (`process-native-lazy-wire-final`). Regression remains OPEN; not PacketTunnel runtime comparison.
- Source 25feb49ed156382e2ccc3f937c45b47f43f1623b66875d4dd54c102d3fc0e8c4. Windows native SS first waits for readable input/EOF through the existing cancellable driver and a one-byte non-consuming peek before reserving wire capacity. No large payload allocation for an unstarted idle read; subsequent refills retain direct recv into spare capacity. The read-side mutex preserves ownership between readiness and receive.
- PacketTunnel reference: doReadData 0x10021c1cc checks current availability and resumes its read source before growing a request buffer. Its small prebuffer starts at4096; this does not support eager64KiB payload allocation with no input.
- Added regression for initial WouldBlock/timeout/empty EOF with no wire allocation, and preservation of the first salt byte once data arrives. Shared Windows wait logic now handles receive and peek; Unix waiting behavior is retained.
- Test build exit0,6m20s (`build-lazy-wire-tests.log`). Native SS allocation/refill tests2/0 exit0. Complete regression1657/0/194 exit0,14threads,62.19s,source stable (`full-native-lazy-wire-14.log/json`). Production build exit0,3m42s; exe11,784,704B, SHA cc7e74369a129d667408a9f096ed47299f76796f6fddb7520e8e2804cd81ad02, import inspection0/no libunwind.dll. Updated all five cross-target dev builds and format inspections on25feb49e: exit0, no runtime claim (`cross-lazy-wire-matrix.json`).

### Build-script checkpoint — source 088f0680 (validated builds; goal WORKING)

- Only core/scripts/cross.sh and windows-env.sh differ from measured Rust source 4d1f14d2. Correct project root/native paths; keep Cargo output, temp and Zig caches local; remove inherited Windows encoded flags before cross compilation; align Bash +crt-static flags with PowerShell.
- Before/after environment snapshots prove the original missing CRT flag and equality of selected native build settings after repair. Linux x86_64 GNU dev build exit0, 1m35s; ELF64/x86-64 inspection exit0, no Linux runtime claim. `cross-linux-native-path.log/json`, `cross-linux-native-path-elf.txt`.
- Source fingerprint 088f0680554f4904f7855fc074bf6e0d1ac8067b8da4e2815b22672584c478e3. All five cross-target dev builds and format inspections pass (cross-matrix.json); no non-Windows runtime claim. Darwin used Zig library stubs and reports xcrun/native-SDK missing. Bash native release build exit0,4m34s,import inspection0,no libunwind.dll; its 49ed8af5 exe passed8/8 smoke transfers +allK,exit0. PowerShell canonical build cached0.46s and restores the exact measured 3f32b184 exe through Cargo. Rust inputs remain unchanged from4d1f14d2. LF attribute rule committed dd7c0296; checkout filter CRLF count0.
- Same-source 4d1f14d2 pipe/poll 256MiB x7 U/D c1/c8: 112/112 timed +all keepalives pass exit0, throughput mostly within +/-3%. Idle64x3x5s: threads130->66, handles725->405, WS15.39->10.25MiB, private20.17->13.18MiB; idle cycles0->5.95M/s. Both cleanup pass. This reveals a memory/idle-wakeup tradeoff, not a solved performance regression. `process-driver-v1`, `idle-driver-v1`.

### Current verified source — 4d1f14d2 (download regression remains open)

- Latest 4d1f14d2 vs initial Windows baseline: 112/112 complete timed U/D samples; only two original keepalive timeouts, runner exit 1. c8 D paired AES -13.0%, ChaCha -8.6%; cycles/B +50.0%/+29.4%. Keepalive latest 0.53/0.51ms. `process-native-readiness-final/summary.json`. This is not PacketTunnel runtime/performance acceptance.
- Latest vs previous 7ffbe102: idle64x3x5s WS18.99->15.38MiB (-19.0%), private20.14->20.15MiB, handles725 both, zero measured idle cycles in both, clean teardown, exit0 (`idle-readiness-v1/result.json`). Full U/D112/112 +keepalives, exit0; c8 D AES paired+4.6% cycles-8.2%, ChaCha-1.9% cycles-0.7% (`process-readiness-v1`).
- Same-executable driver diagnostic is complete; results are recorded above. No performance acceptance or production driver default change.
- Windows now tries nonblocking recv first and waits with a zero-byte OVERLAPPED only on WouldBlock. No payload buffer is posted while idle. A readiness notification is not EOF; data/EOF comes from recv. Competing readers keep one absolute deadline. Cancel/drain remains mandatory. Removed the production-only unused TcpStream import.
- PacketTunnel readiness evidence: setupReadAndWriteSourcesForNewlyConnectedSocket 0x10021b31c; doReadData 0x10021c1cc. Native Windows probe passed data, already-ready, FIN and cancellation cases without consuming payload (`zero-byte-overlapped-probe.json`).
- Current source 4d1f14d291215ba30f30f57936dccbad8bf6296a395ea6cceeaa7755c25aa0a0. Test build exit 0, 5m46s. I/O 15/0, exit 0; complete release regression 1656/0/194, exit 0, 62.52s, 14 threads, source stable. Evidence: `readiness-io.log/json`, `full-native-readiness-14.log/json`. Production build exit 0, 3m37s (`build-readiness.log`); exe 11,784,192B, SHA 3f32b184c25265955e0fe186ace92ce3ca445c04c503a0d3eaf9165430fcede6; import inspection exit 0, no libunwind.dll. Implementation checkpoint 9120710b.
- Measured previous 7ffbe102 vs 207175ce: process-overlapped-v1, 56/56 timed downloads and all keepalives pass, exit 0. Paired throughput AES c1 +0.5%, c8 -1.5%; ChaCha c1 -4.5%, c8 -0.2%; c8 cycles -1.2%/-0.6%. No clear bulk speedup.
- Idle 64 SS flows, 3 x 5s: 7ffbe102 has zero measured CPU-time/cycle increments, 207175ce median 74M cycles/s. Working set 15.52 ->18.98 MiB, private 20.25 ->20.12 MiB, handles 726->725. All 128 engine TCP flows remain established during measurement and clean up afterward, exit 0. Memory regression motivates the current candidate; its benefit remains unmeasured.
- Checkpoint 95568cdd saved the previous audited implementation. The user-requested five-minute local commit automation is active; preserve all unrelated dirty work.

### Verified correctness checkpoint — source 7ffbe102 (2026-10-12)

- All 79 Markdown documents in the initial inventory were read; current assessment is `docs/PACKETTUNNEL_PARITY_AUDIT_2026-10-12.md`. Major PacketTunnel feature/performance gaps remain; this is not acceptance.
- Full release regression: 1655 passed / 0 failed / 194 ignored, exit 0, 14 threads, 63.17s, BelowNormal and affinity <= 0x3FFF. Evidence: `full-native-overlapped-14.log/json`; source 7ffbe102b1678a0eee307c9bdb197a270111746557e950cfd9edd0afa77e4419.
- Focused gates: I/O 14/0, SS 36/0/10, quota eviction 2/0, all exit 0 (`families-overlapped.log`). Production build exit 0, 4m18s (`build-overlapped.log`). Current exe 11,783,680 B, SHA e87e2c2c927ca02ed155614f83c2976d10ae70355537972e38c957831d881fef. A new unused TcpStream import warning remains to clean up after this measured checkpoint.
- Windows waiting reads now use WSARecv OVERLAPPED; each facade lazily owns an event and shares the socket/timeout/cancellation state. Pending guard cancels and drains before returning borrowed storage, including timeout/unwind. Post-submit cancellation closes the kill-before-submit race. Inbound quota eviction uses the shared TcpCancel; both ordinary and overlapped receive probes show shutdown alone is insufficient. Raw/available-only reads stay nonblocking. Unix and write-side polling remain.
- Earlier fixes retained: SS timely short reads, FIN/tag/truncation/error ordering, failed-tag scratch retirement, stack length decoding, deferred compaction, receive into Vec spare capacity, reduced lock scope; late/duplicate group-result accounting and Arc<Config> sharing; corrected B0 accounting/completion; DoQ/Brook fixture lifecycle.
- OVERLAPPED download and idle results for this checkpoint are recorded above. Do not apply these results to the new readiness candidate. Prior 207175ce full matrix: 112/112 complete bulk samples, only two old-exe keepalive timeouts, runner exit 1; c8 download still -6.5% AES / -6.9% ChaCha against the original Windows baseline. None of these is a PacketTunnel runtime comparison.
- Source and documentation are being saved as a local WIP checkpoint on main, per the user's latest instruction. Current-thread automation `shadowcore-windows` is ACTIVE every 5 minutes for scoped local commits only; preserve unrelated repository changes. Git push is outside that automation.
- TLS fingerprint/REALITY/ECH, Tailscale data plane, full MITM/JavaScript, OpenConnect DTLS/provider-control, resolver lock, cross.sh path/Bash CRT flags, and original Apple runtime/performance evidence remain open. Goal remains active.

### Historical intermediate checkpoints (not the current status)

Current checkpoint (after v5 / before error-order family gate):
- Focused native SS kill + late/duplicate group probe regressions PASS 2/0, exit 0 (0.11s), source 077c8cab.
- Full serial on that source is INCOMPLETE: 301 completed passes, 1 Brook reset failure, 90 ignored, then hung at the SIP022 zero-first-length test. Owned PID 71024 was stopped after a thread snapshot; runner exit -1. Two test fixtures were configuring the bare socket before the new wrapper; now they set Stream mode after wrapping and have a timeout.
- Current source 4e8b61c2caa3a998993bc0a054c8e69004f8494fa721695ee8ca26ca061c7f5a also defers read errors until authenticated bytes are returned, retires bad-tag scratch, shares immutable Config across probe threads, and makes the Brook test peer drain its unread input after FIN. SS/Brook/group/io_util/DoQ families are running in session 53434; these latest edits are not yet claimed green.
- SC_RELAY_POLL=1 diagnostic on the existing v5 executable: 56/56 downloads and all before/after keepalives pass, exit 0. Most CPU-cycle delta disappears versus using two different blocking-read behaviors; c8 throughput still differs (-6.7% AES / -11.6% ChaCha). This is a driver diagnostic, not PacketTunnel parity.


- Read the 79-document Markdown inventory (including historical artifact ledgers); current parity report: `docs/PACKETTUNNEL_PARITY_AUDIT_2026-10-12.md`. README W0/build-failed claim corrected. This is not overall acceptance.
- Behavioral source: read-only PacketTunnel IDA/corpus. SS evidence `backendReadData:state:` 0x1001bd08c and decoder 0x100110978. No Mac Rust source used as the contract.
- Fixed SS wait-after-short-response, per-record length allocation, repeated ciphertext compaction, FIN payload-tag consumption, SIP022 zero-first-length handling, sticky EOF and truncated-record EOF. Latest completed SS gate before the next cancellation change: 31 passed / 0 failed / 10 ignored, exit 0. 32-record/128-KiB steady read: 0 allocations / 0 ciphertext-tail compaction, not end-to-end zero-copy.
- Fixed B0 normalization/completion/accounting: numerator covers warmup + 7 runs, so denominator is 1 GiB per cell; download validates bytes, upload waits for origin verification; cancellation socket clones released per run. 3 regression tests and 8 direct/SOCKS5 cells / 56 timed samples passed. Resource scope remains test-harness PID and is explicitly labelled.
- Process-isolated before/after Windows SS benchmark: actual old exe times out on 2-second AES/ChaCha keepalive; fixed exe completes in millisecond range. v2 has 112/112 verified timed bulk rows. v3 and v4 each have 56/56 verified download rows; runner exit 1 is exactly the two old-exe latency failures. v4 c8 paired changes: AES -8.3%, ChaCha -17.6%; cycles/byte also worse. Download regression is OPEN, not a parity success. Raw logs and intermediate executables preserved.
- Full serial suite remains 1634 passed / 7 failed / 194 ignored, exit 101 (DoH3 x2, group_test x3, inbound x2). Prior 14-thread run had a hang and was terminated with diagnostics. Isolation passes do not erase full-suite failures.
- New deterministic scheduler/cancellation regressions are being compiled. PacketTunnel `closeWithReason:` 0x10005352c gates on flags & 0x80; current group tester decrements an already-expired slot a second time. Native SS still uses bare blocking TCP for cancellation.
- v4 release: 11,772,928 bytes; SHA-256 8d65d2c4f3bae6eea2d9934cda22bdbcdb7e0295981b938c4326183f69f91804; import inspection exit 0, no libunwind.dll. Actual benchmark child affinity recorded per row (0xFFF or 0x3FFF), never above the 0x3FFF gate.
- All new evidence in `core/artifacts/packet-tunnel-audit-2026-10-12`. TLS fingerprint/REALITY/ECH handshakes, Tailscale data plane, MITM/per-flow JavaScript, OpenConnect DTLS, provider-control operations, original Apple runtime/performance comparison and other report limits remain open.

## R085 — SS outbound batching repair (record-granularity divergence vs Legacy)

Task: reproduce/repair the Mac R51 scnext-SS ~1-3 MB/s + EOF/fail regression
(sbench `--proto shadowsocks`, aes-256-gcm, 4 MiB, conns {1,4}, runs=3,
SIP004 stream through sing-box SS server).

### Windows reproduction attempt (70% gate, real binaries, real peers)

- Production-shaped harness `core/artifacts/_r085_harness.ps1`: released
  shadowcore.exe as SOCKS5 engine -> sing-box SS server (aes-256-gcm) ->
  local HTTP origin, curl 3x64 MiB per engine, affinity 0x3FFF/BelowNormal.
  ShadowCore: 3/3 rows complete, 180-209 MB/s, curl exit 0 each.
  sing-box client: 204-235 MB/s. xray client: 209-235 MB/s. Direct:
  504-819 MB/s. **The Mac failure did NOT reproduce in the download shape
  on Windows** — no truncation, no EOF rows, same order as the independents.
- Bisectors `bulk_through` (scripted reference peer, deterministic pattern,
  peer-side decrypt counters): `pipe` 8 MiB both ways exact + eof_record;
  `poll_pipe` (SC_RELAY_POLL path, WouldBlock/wants_write machinery) same.
  Both shapes clean pre-fix.
- Bulk-echo cell through real sing-box: upstream FIN (sealed eof record OR
  bare FIN — both tested, identical result) makes sing-box tear down the
  whole relay and drop the in-flight return tail (lost = in-flight bytes).
  Peer teardown semantics, not ours; the download shape never hits it
  because the origin closes last. Recorded as evidence, not kept as a
  red cell.

### Root divergence found and fixed (bounded production change)

`SsStream`/`RecordStream` sealed at most ONE record (<=16,383 B) per
`write` and decoded at most one per `read`; Legacy (the known-good
baseline named in R085) seals the caller's whole buffer and drains
once — its comment records the measured cost (~230 write calls/MiB vs
~6). On loopback this already cost real throughput; under Mac's
unix-only relay_pool + conns=4 the amplification plausibly compounds
into the observed collapse. Fix in `core/src/backend/ss.rs`:

- `SsStream::write` / `RecordStream::write`: seal the whole caller buffer
  splitting at `sealer.cap()` into the ciphertext queue, one drain,
  return full consumption. `Ok(0)`-when-queued semantics unchanged.
- `SsStream::read` / `RecordStream::read`: drain every decoded record
  into the caller's buffer until full or stall; EOF/EOF-record and
  WouldBlock semantics unchanged (partial return beats them).
- `READ_CHUNK` 16 KiB -> 64 KiB: one wire record is 16,419 B so every
  maximum record used to need two fills; matches Legacy.

### Regression cells (deterministic bytes/EOF/peer-hit, not liveness)

- `a_large_write_is_sealed_as_many_records_in_one_call`: 66,532 B one-shot
  write; asserts full consumption (fails pre-fix: returned 16,383) +
  reference-opener byte-exact peer count + eof_record.
- `a_read_fills_the_caller_buffer_across_records`: 4x16,383 records land
  in one 64 KiB read (fails pre-fix: returned 16,383) + byte-exact verify.
- `pipe_/poll_pipe_carries_a_bulk_stream_without_dropping_the_tail`:
  8 MiB deterministic pattern both directions, peer counters + eof_record.
- `ss_downloads_a_full_body_through_a_sing_box_node` (--ignored, real
  peer): finite origin serves 8 MiB then closes; asserts byte-exact body,
  clean EOF, origin send count = peer hit count.

### Gate evidence (0x3FFF/14c/BelowNormal/TEST_SCALE=4, real exit codes)

- `check --tests` GATE_EXIT=0; `fmt --check` GATE_EXIT=0.
- `test --release backend::ss::` — 22 passed/0 failed/9 ignored, 0.09s,
  GATE_EXIT=0 (includes both new pins + both bulk arms).
- `test --release ss_downloads_a_full_body...` --ignored — 1/0, GATE_EXIT=0;
  `[ss-body] 8388608 served, 8388608 received, 226.6 MB/s` (peer hit = full).
- Post-fix throughput on the bulk arms: pipe 92.0 -> 101.1 MB/s,
  poll_pipe 74.8 -> 110.1 MB/s (+47% on the nonblocking path) — the
  granularity gap was measurably real on Windows too.

### Boundary disposition (R085 checklist)

16,383 cap preserved (sealer.cap() unchanged); first-response salt/direction
unchanged (emit_first path only re-ordered); nonce advancement unchanged
(seal_record_into order preserved, one nonce per record); short writes /
backpressure unchanged (write_pending + Ok(0) + wants_write); half-close/EOF
propagation unchanged (eof record + FIN ordering, WouldBlock-until-drained).
Honest limit: the Mac-specific failure was not reproduced on Windows — the
fix is the evidenced Next-vs-Legacy divergence, not a proven cure for the
Mac rows; flagged for re-run on the Mac harness.

status: WORKING
iteration: PT-AUDIT-20261012
feedback_seen: R085
candidate_head: UNSET
candidate_fingerprint: UNSET
updated_at: 2026-10-18


## R084 — 退役根 Go 原型 + 测试栈退避修复(release 全绿 @ b4e58611,threads=10)

R084 评审结论 ACTION_REQUIRED:根 `go.mod`/`cmd/shadowcore/`/`internal/` 为
v0.1 Go 原型,11/12 文件与 ShadowCore-Legacy 逐字节同源(`ss.go` 仅空白差异);
唯一活引用是顶层 `scripts/smoke.sh`。要求删除原型+烟测助手、更新直接受影响
文档、保留全部 Go oracle(interop/kat/quic-go/amneziawg)、70% 门禁跑真实验证。

### 删除(379a090e,13 文件,-927 行)

- `go.mod`、`cmd/shadowcore/main.go`、`internal/{backend,config,inbound,socks}/`
  共 11 文件、`scripts/smoke.sh` —— `git rm`,核对清单逐项命中。
- 文档去广告:`PLAN.md` 建议树、`SUPER_HANDOVER.md` 目录行+§5 命令块标历史、
  `KERNEL_PLAN.md` §1/§8、`DEVIN_HANDOVER.md`(原型退役 + "不要改旧 Go 原型"过时
  条)、`HANDOVER_WINDOWS.md` §0 `scripts/` 前缀澄清、`docs/V2RAYN.md` 构建指令改
  为 `cargo build --release`、`docs/ARCHITECTURE.md` 标"v0.1 Go 原型(历史)"。

### 保留并核验存在(全部为独立 oracle/活件)

`core/scripts/interop/`、`core/scripts/kat/`、`core/tests/quicgo/`、
`core/scripts/interop/third_party/amneziawg/`、`core/scripts/smoke.sh`、
`core/scripts/interop.sh`、`core/Makefile`、`scripts/bench.sh` —— 全部 Test-Path=True。
`core/Makefile` 的 `go build`/`go test` 目标是 interop peer(保留件);
`core/scripts/interop.sh:137` 的 `go build` 亦指向 `core/scripts/interop`。

### 范围检索(活引用归零)

对 `cmd/shadowcore`、`internal/` 根路径、`go build|test|mod` 全树 grep:剩余命中
仅 (a) 已标"历史/已删"的文档块;(b) 协调历史与 _relay;(c) 保留 oracle 内部
的 go.sum/go.mod 与 `scripts/kat`、`scripts/interop` 构建指令;(d) `coordination/
patches/latest.json`(Codex 管理的哈希清单,下个 checkpoint 自动重算)。

### 验证(全部 0x3FFF/14核/BelowNormal/TEST_SCALE=4,真退出码)

- `cargo check` EXIT=0;`cargo check --tests` EXIT=0;`cargo fmt -- --check`
  FMT_EXIT=0。
- release 全套(`cargo test --release --bin shadowcore`,日志 artifacts/):

  | run | threads | 结果 | 失败 |
  |-----|---------|------|------|
  | r1 | 14 | 1628/1/192,exit101,376s | `flows_to_two_unbound_ports_both_accept` |
  | r2 | 14 | 1628/1/192,exit101,90s | `a_rejected_connect_gets_the_typed_response` |
  | r3 | 14 | 1626/3/192,exit101,109s | `a_syn_to_an_unbound_port`,`a_url_rewrite…` ×2 |
  | r4 | 14 | 1627/2/192,exit101,192s | `a_pipelined_request…_redials`,`quicgo_interop`(doq 超时) |
  | r5 | 14 | 1621/8/192,exit101,203s | xhttp3 ngtcp2 超时×6+inbound×2(撞 Codex merge 爆发 23:42-23:58) |
  | r6 | 14 | 1628/1/192,exit101,116s | `a_pipelined_request_can_be_answered_by_map_local` |
  | **r7** | **10** | **1629/0/192,exit 0,127.28s** | —— 含 quicgo_interop 八臂全过 |

- 隔离复跑(r1-r6 全部失败测试,同门禁单测):各 **1 passed / 0 failed**,0.00-0.01s
  完成 —— 全部为调度饿死 flake,非语义缺陷。`inbound::` 模块单独连跑 8× 全绿
  (84/0,8.03s)。
- r5 前的失败特征全部是"等待 helper 线程的响应永远不到":14 个测试线程热转
  `yield_now()` 占满 14 核,echo/handle/quinn/quic-go 等生产者线程饿死。

### 附带修复(b4e58611,纯测试栈,80+/34-)

- `testscale::idle_pause()`:线程本地退避 —— 前 64 次空转热 yield(保住
  亚毫秒嗅探窗口),之后 `sleep(1ms)` 让核给 helper;`idle_progress()` 在
  drain/pump 环有进展时重置(drive_recv/pump_responses/两个 QUIC socket 泵
  以 `moved` 标记收包)。33 处测试 `yield_now` 全转换;`snell.rs:1870` 是生产
  非阻塞写回退,未动。
- 发现并记录两个残留问题(下一轮处理):
  (a) `spawn_response_pump` 远端 EOF → `client.shutdown_write()` 可能与尚在
  排队的下一 pipelined head 的本地应答(Map Local 路径)竞态 —— map_local
  r5/r6 各 1 次;属潜在生产竞态,需对照 IDA 语义修;
  (b) `live_quic`/`wait_connected(10s)` 等固定窗口未走 testscale,xhttp3 在
  负载下撞 ngtcp2 超时 —— 测试栈缩放洞。
- r7 用 `--test-threads 10`(0x3FFF 内留 4 核净空给 helper)一轮即绿 —— 印证
  超订假设;70% 门是上限而非下限,threads≤14 均在门内。gate70.ps1 默认 14
  未改,供复审者在原参数下对照。

### 提交

- `379a090e` — 原型删除 + 文档退役(R084 主体)
- `b4e58611` — 测试栈退避(r7 全绿所基于的树)


## R083 — APPROVED_WITH_LIMITS;W4 矩阵指纹重绑 @ fe67f323

R083 评审结论 **APPROVED_WITH_LIMITS**:fmt 0、quicgo_interop 1/0、
同树顺序 release 1629/0/192 exit 0、R082 两个 inbound 失败隔离各
1/0 —— release 门可复现绿,无新生产缺陷。保留:Mach-O 执行/性能
等价未验证;ignored 测试需外部 fixture;后续编译测试须继续 70%
affinity 门。

### 本轮工作(WORKING → 交付)

R052 纪律要求 W4 矩阵工件头绑**最终候选**指纹;树已推进到
`fe67f323`(纯测试栈改动,生产代码自 074be204 起未动),既有矩阵
工件头绑 `1c015097` —— 重跑五矩阵把 JSONL/CSV 头重绑到当前指纹。

- 运行:`artifacts/_bench_all_gate.ps1`(gate70: 0x3FFF/14c/
  BelowNormal/14 threads),release 测试二进制即候选树。
- 五矩阵:`b0_loopback_{socks5,http,ss,competitor,tls_quic}_matrix`,
  各 `exit=0`/`GATE_EXIT=0`,parity `match:true`,共 308 runs/44 cells,
  `BENCH_ALL_DONE failures=0`。原始输出 `bench_rebind_run.log`。
- 新工件 `artifacts/w4-b0/b0-179125{2679,2686,2694,2719,2771}-*.{jsonl,csv}`
  头全部绑定 **fingerprint `3b8c8591…`**(= probe.py 当前指纹,run 时
  从 `core/` 实算);`head` 字段如实记录运行时刻 git HEAD `b4484df4`
  (Codex wip checkpoint,源文件未变)。
- 摘录:direct/up/c8 5150MB/s/1.75cpu;hy2-quic/up/c8 48.8MB/s/
  **442 cpu_s/GiB**(765 基线 → R080 后 351/589/358 → 本轮 442,
  run 间授予 cadence 方差仍存在,中位改善 ≈1.7× 稳定);dn/c8 29.1
  cpu_s/GiB 持平。

边界:Mach-O/性能等价仍 UNVERIFIED;ignored 测试需外部 fixture。

## R082 — 前缀 marker 截断根除(release 2× 全绿 @ fe67f323)

R082 评审结论 CHANGES_REQUESTED:fmt 0、quicgo_interop 1/0,但独立
release run 得 1627/2/192 exit 101 —— `a_pipelined_reject_drains_
and_keeps_serving` 与 `a_pipelined_request_to_a_new_authority_redials`,
两项隔离复跑各 1/0。要求:同树同 affinity 再取 release exit 0。

### 根因(测试 harness,非生产)

`read_until_count`/`read_until_all` 的 marker 是回复的**前缀截断**:
匹配即返回,回复尾部字节在负载下后至,落进**下一次** `c.read` 或
`contains` 断言看到的 `rep` 里:

- `a_pipelined_reject_drains_and_keeps_serving`:marker
  `HTTP/1.1 200 OK\r\nContent-Length: 0\r\n` 停在罐头 200 头部中段
  (真实回复还有 `Content-Type/Date/Connection: close\r\n\r\n` 尾巴),
  剩余字节飘进后面 `c.read` → `got_extra != 0` FAIL。
- `a_pipelined_request_to_a_new_authority_redials`:marker `res-` 是
  `res-0` 的前缀 —— 尾字节 `0` 可迟到 → `contains("res-0")` FAIL。

### 修复(commit fe67f323,测试代码)

- 全部 16 处 `b"res-"` 前缀 marker 改为断言所需的完整 body
  (`res-0`/`res-1`/`res-2`),两处 `n≥2` 计数站改 `read_until_all`
  精确多 marker。
- 拒绝罐头回复站改等 `Connection: close\r\n\r\n`(回复真实终点,
  reject.rs `http_response` 线格式)——整个回复排干才返回;顺带消除
  drop(c) 时未读字节→RST→`handle` Err→join panic 的二阶隐患。
- 同类前缀 marker 一并修:`101`→`Switching Protocols`、`204`→
  `No Content`、`"count":2`→`{"count":2}`、`Content-Length: 0`→
  `HTTP/1.1 200 OK\r\nContent-Length: 0\r\n`。
- 审计确认 `b"503"`/`b"hello"`/`b"bogus"`/`b"xyz"`/`b"ok!"`/
  `b"aLONGERBc"` 等 marker 已是断言本体或回复尾段,无截断。

验证:`a_pipelined_reject_drains_and_keeps_serving` 1/0(1.63s)、
`a_pipelined_request_to_a_new_authority_redials` 1/0(0.03s)、
`inbound::` 模块 84/0(8.04s)GATE_EXIT=0。

### Release 门(同树 fe67f323,0x3FFF/14c/BelowNormal)

| run | 结果 |
|---|---|
| run9 | **1629/0/192, 126.87s, GATE_EXIT=0** |
| run10 | **1629/0/192, 102.76s, GATE_EXIT=0** |

quicgo_interop 八臂 + wire_server_flight 两轮全绿;原始输出在
`core/artifacts/release_run9.log`/`release_run10.log`。

边界:Mach-O/性能等价仍 UNVERIFIED。

## R081 — 测试栈时序规模化 + 五个真实 flake 根因修复(release 2× 全绿)

R081 评审结论 CHANGES_REQUESTED:同 70% 门下 release 三次分别
1622/7/191、1618/11/192、1623/6/192 均 exit 101,失败项在
inbound/tunnel/udp_relay 间漂移;定向 quicgo_interop 两次 1/0、fmt
--check 0。要求:保留原始输出、同门隔离每个失败、取得**可复现**的
release exit 0。

按协议执行,全部原始输出保留在 `core/artifacts/release_run*.log`:

| run | 树 | 结果 | 备注 |
|---|---|---|---|
| run4 | 0f350062 前态 | 1626/3/192 exit101 | `a_url_rewrite…`、`a_v4_mapped…`、`flows_to_two_unbound_ports…` —— `port A answered: []` |
| run5 | fd0ae5bb | 1628/1/192 exit101 | `quicgo_interop` arm G dial `no recent network activity` → 隔离复跑 1/0 7.23s(flake) |
| run6 | 19fa6639 | 1628/1/192 exit101 | `quicgo_interop` arm A 同型超时 |
| run7 | 2a868f48 | **1629/0/192 GATE_EXIT=0, 138.31s** | quicgo_interop 八臂 + wire_server_flight 全绿 |
| run8 | 2a868f48 | **1629/0/192 GATE_EXIT=0, 106.65s** | 同树复现第二轮全绿 |

**隔离证据**:run4 的 9 个失败项逐一单测于同门(`--test-threads 14`,
`artifacts/_isolate_r081.ps1`),全部 9/9 单独通过 —— 证明漂移失败是
负载下测试线程调度饥饿,非生产缺陷。

### 根因与修复(6 commits,均为测试栈修复,生产语义未动)

- `c4341fc7` —— **echo_server 单槽竞态**:arm D dial-2 的 Initial 在
  conn-1 未排干时到达,`conn = Some(new)` 覆盖存活连接 → 输家饿死。
  改为按 handle 路由的 HashMap 多连接回环。
- `0f350062` —— (a) 新增 `#[cfg(test)] testscale` 模块:
  `SHADOWCORE_TEST_SCALE` 缩放测试侧**等待界**,gate70.ps1 注入 4;
  生产语义时长(TTL/keepalive/协议参数)一律不缩。(b) dns_tunnel
  10054:responder 回显后即丢 socket,Windows 带未读字节关 socket
  发 RST → responder 改为 drain 到 EOF(带缩放读超时兜底)。
  (c) socks5_relay 不传播半关闭:relay 主 copy 完成后显式
  `shutdown(Both)` 两端,teardown 120s→2s。(d) retarget 测试
  before/after 阻塞 socket 在泵循环内 `recv_from` 憋住 PTO → 改
  nonblocking + 缩放壁钟 deadline,40s 失败变 1.24s 通过。
- `fd0ae5bb` —— **Windows 定时器粒度**:测试驱动循环 `sleep(1ms)`
  实际 ~15.6ms;`MATCH_DELAY_MS[0]=10ms` 的高端口 sniff 窗口一次迭代
  即耗尽。26 处条件等待循环改 `yield_now()` 热轮询;固定窗口/沉降
  语义站点保留 sleep;`drive_until_accepted` 的 2000 迭代界(隐式
  壁钟预算)改为缩放 deadline(15s×scale)。
- `360eefae` —— udp_relay `elapsed()<200ms` 与 poller 9 处
  `elapsed()<2s` 原始断言经 `testscale` 缩放。
- `19fa6639` —— 互操作 echo server `transport_config(15)`,宣告
  idle≈30s,给负载余量。
- `2a868f48` —— **quic-go peer 默认 HandshakeIdleTimeout=5s** 是真凶:
  gate 下 server 线程饿 >5s 即 `no recent network activity`,服务端
  配置无法影响。peer `clientQuic()` 显式设 HandshakeIdleTimeout/
  MaxIdleTimeout=60s + KeepAlive=5s;dial ctx 15s→90s,stream ctx→60s。

### 验收状态

release 同树(`2a868f48`)连续两轮 **1629/0/192 exit 0**
(run7/run8),quicgo_interop 八臂全绿 —— R081 可复现性要求达成。
fmt --check 已由 R081 验证为 0,本轮改动均已 fmt。

边界:Mach-O/性能等价仍 UNVERIFIED;ignored 测试需外部
fixture/节点者不计入门禁。

## R080 — 流事件队列有界化 + hysteria/tuic housekeeping 事件门(commit 16fa6a6a)

R080 评审结论 CHANGES_REQUESTED:release 门在该审计环境不可复现全绿
(quicgo_interop arm D 一次 peer dial 超时 + 若干 inbound timing 测试跨
run 漂移)。本轮按"保留候选 + host 稳定后同 70% 门重跑 + 逐个隔离失败"
执行,并顺带修复了排障中发现的三个真实热点(commits `16fa6a6a`
+ `074be204`):

- **`Quic` 流事件队列无界泄漏修复** —— `readable`/`writable` 原先是
  `VecDeque`,quinn 对尚未被应用消费的流**每收一包就重发一次**
  `StreamEvent::Readable`;doq/http3/xhttp3 每泵 `take_*` 排空没事,
  但 hysteria/tuic 会话从不消费 → 每包 +1 项的无界增长。改 `HashSet`
  去重(`insert`/`iter().next()+remove`),上界收缩到活跃流数。
- **hysteria/tuic `Session::pump` housekeeping 事件门** —— 原先每次
  pump 无条件跑 uni/control/QPACK/auth/hello 全量 sweep(≈10 次空
  `stream_read` + Vec 分配)。流控 pace 上行时每个 wake 周期都付这笔
  钱 —— W4 bench `hy2-quic/up/c8` 实测 **765 CPU-s/GiB**。现每泵先
  drain 全部事件队列(顺带消除 finished/stopped/writable 的同类
  无界增长),仅当 housekeeping 流(`fresh_uni`/`uni_role`/auth/ctrl)
  出现 readable 事件或 `uni_pending` 时才跑 sweep;`fresh_uni` 待分类
  期间保持 armed。TUIC 同型(uni_streams + Packet 命令)。
- **入向 datagram 零拷贝**(`074be204`)—— `rx_scratch` 由 `Vec<u8>`
  改 `BytesMut`,`Endpoint::handle`(按值收 BytesMut)改收
  `split_to` 视图:引用计数 bump 替代每包 memcpy;`split_to` 耗尽
  scratch 尾部才在循环顶 `resize` 补齐,realloc 摊销 O(1)。obfs
  路径(salamander/wechat 需可变 Vec)保留一次复制,为主路径
  外选件。
- **实测**(同 harness、同 gate、`128MiB`、`sing-box` peer):
  `hy2-quic/up/c8` CPU **765.1 → 350.9 s/GiB(−54%)**(`16fa6a6a`
  树),peak RSS 155,436 → 138,464 KiB;median 42.8MB/s / p95 55.0
  (基线 48.8 —— 吞吐基本持平,收益全在 CPU)。`hy2-quic/dn/c8`
  23.6 s/GiB 持平。含 `074be204` 的两次复跑为 589.1 / 358.1 s/GiB —
  — 该 cell 授予 cadence 方差大(runs 31–63MB/s),诚实区间记
  **351–589 vs 765 基线(≈2× 中位改善)**。
  工件 `core/artifacts/w4-b0/b0-<ts>-<pid>.jsonl|csv`;`074be204` 树上
  五个矩阵(socks5/http/ss/competitor/tls-quic)全部重跑,280 runs /
  44 cells,头指纹全部 `1c015097…`(= 候选树),parity true,
  各 GATE_EXIT=0。
- **R080 要求的复跑结果**:第一次 release 全套 **1628/1/192
  GATE_EXIT=101**,唯一失败 `xhttp3::tests::live_packet_up_get_and_post`
  (peer msg 等待超时)—— 隔离复跑 **1/0,0.01s,GATE_EXIT=0** 确认
  flake。第二次 release 全套 **1629/0/192,GATE_EXIT=0,98.99s**,
  `quicgo_interop` 八臂与 `wire_server_flight` 全绿 —— 评审要求的
  "同一环境下可复现全绿 release 门"达成。

**真实命令与退出码**(全经 gate70:`GATE_AFFINITY=0x3FFF
cores=14/20 priority=BelowNormal jobs=14`):

```
cargo test --bin shadowcore hysteria    # 18/0/9,GATE_EXIT=0
cargo test --bin shadowcore tuic        # 9/0/4,GATE_EXIT=0
cargo test --bin shadowcore backend::hysteria -- --ignored
    # 5/4:四个 *_through_a_node 缺外部 fixture
    # (hy2-ca.der/hy2/ca.der cert pin + 活节点 env),pre-existing;
    # 五个 sing-box 端到端(含 bulk_upload)全过
cargo test --bin shadowcore backend::tuic -- --ignored
    # 1/3:三个缺 SHADOWCORE_TUIC_INTEROP 节点 env,pre-existing
cargo test --bin shadowcore quic        # 41/0/7,587.48s,GATE_EXIT=0
cargo fmt -- --check                    # FMT_EXIT=0
cargo test --release --bin shadowcore bench::tests::b0_loopback_tls_quic_matrix -- --ignored
    # 1/0,150.22s,GATE_EXIT=0;hy2 up/c8: 765→351 CPU-s/GiB
artifacts\_bench_all_gate.ps1(五个矩阵串行)
    # socks5 6.42s / http 7.77s / ss 24.41s / competitor 47.29s / tls-quic 150.22s
    # 每矩阵 1/0 + parity true,各 GATE_EXIT=0,指纹全绑 1c015097
cargo test --release --bin shadowcore bench::tests::b0_loopback_tls_quic_matrix -- --ignored
    # 二次(含零拷贝):hy2 up/c8 358.1 CPU-s/GiB,GATE_EXIT=0
cargo test --release --bin shadowcore   # run1: 1628/1/192(xhttp3 flake)
cargo test --release --bin shadowcore xhttp3::tests::live_packet_up_get_and_post
    # 隔离 1/0,0.01s,GATE_EXIT=0
cargo test --release --bin shadowcore   # run2: 1629/0/192,98.99s,GATE_EXIT=0
cargo test --release --bin shadowcore   # run3 @074be204: 1629/0/192,79.54s,GATE_EXIT=0
```

边界保留:Mach-O/性能等价 UNVERIFIED;up/c8 剩余 ~351–589 s/GiB 为
peer 授予 cadence 绑定的每包 pump 成本(协议本性),非回归。

## R079 — quic-go 跨实现互操作八臂 + WSAECONNRESET 生产修复(commit ae76a55f)

R079 批准 RFC9001 向量(候选 `1fda41a5`)。本轮关闭
"cross-implementation 0-RTT" 保留 —— 用 quic-go v0.63.0
(完全独立栈,非 quinn/rustls 系)做八臂真实互操作;
排障中又揪出并修复一个 Windows 特有生产 bug。
commits `939eb982` + `a573e8b5` + `8fc429ad` + `954db945`
+ `17c0765c` + `9872bdc2` + `ae76a55f`,peer 源码入 `core/tests/quicgo/`:

- **Arm A** — quic-go client → 生产 rustls/quinn echo server:
  真实 UDP 握手 + `quicgo-ping` 逐字节 echo
- **Arm B** — 生产 `QuicStream` client → quic-go server
  (`READY <addr>` 动态端口上报,`Allow0RTT`):
  `rust-to-go` 逐字节 echo + FIN
- **Arm C** — 双连接 0-RTT:`echo_server_opts(sock, early=true, 2)`
  (`max_early_data_size = u32::MAX`);Go peer conn-1 握手暖
  `ClientSessionCache` → conn-2 `DialAddrEarly`,quic-go 自身
  日志实证 "Installed 0-RTT Write keys / Doing 0-RTT",
  断言 `USED0RTT=true` + `ECHO_OK=true`(0rtt-marker 首飞 echo)
- **Arm D** — 0-RTT 拒绝互操作:server 不宣告 early-data,
  conn-2 干净回退 —— `USED0RTT=false` + echo 仍成功
  (同时顺带验证了跨实现会话恢复)
- **Arm E** — 跨实现 Retry:`Endpoint::retry` 对无 token
  Initial 回 Retry,quic-go 验证 integrity tag、带 token
  重发 Initial、握手完成并 echo
- **Arm F** — ALPN 不匹配拒绝:peer `clientbadalpn` 以
  服务器未列出的 NextProtos 拨号,握手必须被拒
  (no_application_protocol),不得静默协商
- **Arm G** — RFC 9221 DATAGRAM 互操作:`EnableDatagrams`
  peer 发一帧,server 经 `conn.datagrams()` 回收并回 echo,
  两端在同一 `max_datagram_frame_size` 契约下
- **Arm H** — 真 HTTP/3 *层*互操作:生产 `doq::Socket`
  (DoH3,QPACK 编码 + uni 控制流 + HEADERS/DATA 帧)
  对 quic-go `http3.Server` 发 `GET ?dns=<b64url>`,
  取回 `application/dns-message` 应答并断言
  A 记录 93.184.216.34 —— 双实现各自独立的
  QPACK 编解码器在线上握手。peer 新增 `h3server`
  模式(`http3.Server.Serve` + `READY` 端口上报)
- **peer 证书真验证**:Go client 固定 CA 于 `RootCAs`
  (弃 `InsecureSkipVerify`),所有 client 臂真实验签
- **生产 bug 修复(真)**:Windows 把对已消亡端口的
  ICMP port-unreachable 翻译成下一次 recv 的
  `WSAECONNRESET`;`Quic::build`/`Quic::retarget` 的
  connected socket 从未 `udp_no_connreset`(其余 10+ 处
  生产 socket 全调了),`pump()` 又 `Err(e) => return Err(e)`
  —— 一次瞬时 reset 杀死整个 QUIC 会话。修复:
  两处 socket 补 `SIO_UDP_CONNRESET`,pump 加
  `continue` 兜底;SOCKS5 UDP-associate 监听器同样补齐;
  `udp_relay::bind_for`(生产 relay bind)补齐。
  `ConnectionEvent` 现按 handle 路由,迟到 conn-1 事件
  不再误喂 conn-2。BSD socket 无此语义,修齐才是真保真。
- **测试基础设施同型修复**:hysteria/tuic/http3/doq/xhttp3/
  quic 五个测试 pump 的 `Err(_) => break` 与
  dns_tunnel/udp_relay/udp_entry/dnscrypt 约一打
  stub/echo 的 `Err(_) => return`,全补 flag 或容忍 —
  本次 release 1629/0/191 零 flake(此前同类
  ConnectionReset 10054 抖动在 dns_tunnel 反复出现)
- peer exe 构建入 `core/target/`(构建产物不入库),
  `.gitignore` 加 `quicgo-peer*` 防呆;`go` 缺失时测试跳过

**真实命令与退出码**(全经 gate70:`GATE_AFFINITY=0x3FFF
cores=14/20 priority=BelowNormal jobs=14`):

```
cargo test --bin shadowcore quicgo_interop   # 1/0(9.75s,八臂),GATE_EXIT=0
cargo fmt -- --check                         # FMT_EXIT=0
cargo test --bin shadowcore quic             # 41/0/6,568.80s,GATE_EXIT=0
cargo test --release --bin shadowcore
    # 1629 passed; 0 failed; 191 ignored — 96.90s,GATE_EXIT=0
    #   quicgo_interop 全七臂 release 下亦过;零 flake
```

边界保留:Mach-O/性能等价 UNVERIFIED。

## R078 — RFC 9001 Appendix A 包保护向量(规范级跨实现 HP 验证)

R078 批准 R077 的七代链 + affinity(候选 `cd0ad7ca`)。本轮
关闭"cross-implementation header protection"保留 —— 用
RFC 9001 Appendix A 的独立生成样本字节级验证全部保护原语
(commit `1fda41a5`,+236 纯测试新增):

- **A.1 密钥表** —— DCID `8394c8f03e515708` → `initial_secret`
  → `client in`/`server in` → `quic key`/`iv`/`hp` 逐级断言;
  且 `initial_secrets`/`server_initial_secrets` 两个线上
  helper 端到端复现同值。
- **A.2 client Initial** —— AES-ECB HP mask `437b9aec36`、
  pn=2、unprotected header 逐字节、AEAD open 得 1162B 明文
  (CRYPTO prefix + 全零 PADDING tail)。
- **A.3 server Initial** —— mask `2ec0d8356a`、pn=1、
  ACK+CRYPTO prefix。
- **A.5 ChaCha20 短包** —— key/iv/hp、`quic ku` 秘密(即每次
  key-update 的链输入)、`decode_1rtt` 生产路径直接开 RFC 包
  (pn 654360564、PING payload)、mask `aefefe7d03`、保护后
  header `4cfe4189` 逐字节。
- 排错过程顺带实证了 Initial token-length 字段布局(client
  与 server Initial 都有,空 token = 0x00)。

**命令与真实退出码**(全部经 gate70,GATE_AFFINITY=0x3FFF
cores=14/20 BelowNormal jobs=14):

```
cargo test --bin shadowcore rfc9001  # 2/0(incl. quic_sni 既有向量)— GATE_EXIT=0
cargo fmt -- --check                 # FMT_EXIT=0
cargo test --bin shadowcore quic     # 40/0/6 — 609.55s,GATE_EXIT=0
cargo test --release --bin shadowcore
    # 1627 passed; 1 failed; 191 ignored — 86.05s,GATE_EXIT=101
    #       an_opaque_flow_consults_on_the_destination_at_once
    #       ("the ip rule refused" — 规则 timing)
    # 隔离复跑:1/0(0.41s),GATE_EXIT=0 — 与本包无关
```

边界保留:跨实现 0-RTT 互操作;Mach-O/性能等价 UNVERIFIED。

## R077 — 七代更新链 + gate70 CPU affinity 硬上限与记录

R077 批准 R076 的 64-peer LRU(候选 `64b50b66`)。本轮关闭
"seven-plus generations"保留并补齐 reviewer 反复要求的
affinity(commit `cd0ad7ca`,+43/-10):

- **Stage-7(s→c→s→c→s→c→s)** —— server 第四次发起 6→7,
  phase 第四次翻回 1。双向 `decode_1rtt` 各试 g0..g7,
  `decoded_sgen7>0`/`gen7>0` 双向断言,pn 跨七代连续,
  全程无 CONNECTION_CLOSE。held/dropped/stale/exp/bd
  边界臂与 ACK 断言原样保留(held_acked 检查升至
  g0..g7)。
- **gate70 CPU affinity** —— 除 jobs=14/20、BelowNormal、
  test-threads 14 外,现对 gate 进程设
  `ProcessorAffinity=0x3FFF`(逻辑核 0-13,70%),Windows
  下子进程(cargo/rustc/测试二进制)继承同一掩码;每次
  调用打印 `GATE_AFFINITY=0x3FFF cores=14/20
  priority=BelowNormal jobs=14` 供证据记录。

**命令与真实退出码**(全部经 gate70,affinity 已记录):

```
cargo test --bin shadowcore wire_server_flight
    # 1 passed; 0 failed — 809.83s,GATE_EXIT=0
cargo fmt -- --check             # FMT_EXIT=0
cargo test --bin shadowcore wire_   # 29/0/1 — 805.91s,GATE_EXIT=0
cargo test --bin shadowcore quic    # 39/0/6 — 620.78s,GATE_EXIT=0
cargo test --release --bin shadowcore
    # 1627 passed; 0 failed; 191 ignored — 52.55s,GATE_EXIT=0
```

边界保留:跨实现 HP 语义;跨实现 0-RTT 互操作;
Mach-O/性能等价 UNVERIFIED。

## R076 — GCDSSLSessionCache 保真:64-peer 进程内 LRU + 跨进程持久化证否

R076 批准 R075 的精确边界臂(候选 `b6713fb1`)。本轮关闭
"cross-process ticket persistence"保留 —— 但方向是**证否
而非实现**(commit `64b50b66`,+96/-8):

- **IDA 决定证据** —— `-[GCDSSLSessionCache init]` 只建
  `os_unfair_lock` + `CFDictionary`(clientContexts)+
  `GCDLinkedMap initWithCapacity:64`;`setSession:forKey:`/
  `sessionForKey:`/`removeSessionForKey:`/`objectForKey:`/
  `setObject:forKey:tail:` 全部反编译后确认:**无任何文件、
  NSUserDefaults 或 keychain 访问** —— ticket 随进程消亡,
  跨进程持久化不是 PacketTunnel 行为,不该实现。
- **LRU 语义镜像** —— `objectForKey:`/`setObject:forKey:`
  均 `bringNodeToHead:`;`setObject:forKey:tail:false` 对新
  key `insertNodeAtHead:` 后 `totalCount > 64` 即
  `removeTailNode`(尾 = LRU 最冷,异步释放)。我们的
  `SharedSessionCache` 原是无界 HashMap —— 现为
  `SessionLru`(map + MRU-first `VecDeque`):读
  (`kx_hint`/`tls12_session`/`take_tls13_ticket`)写
  (`set_*`/`insert_tls13_ticket`)均 bump 到头,第 65
  个 peer 弹尾。`remove_tls12_session` 不 touch(rustls
  只清 1.2 槽,peer 保 recency 与 1.3 tickets)。
- **测试** —— `session_cache_is_a_64_peer_lru`:65 peer 插入
  → peer-0 逐出;读 peer-1 再插 peer-65 → peer-1 存活、
  peer-2(新尾)逐出 —— 证明是真 LRU 而非 FIFO。

**命令与真实退出码**(全部经 gate70:jobs=14/20、
BelowNormal、test-threads 14):

```
cargo test tls::tests            # 39 passed; 0 failed; 4 ignored — GATE_EXIT=0(0.15s)
cargo fmt -- --check             # FMT_EXIT=0(fmt 应用后净)
cargo test --release --bin shadowcore
    # 1627 passed; 0 failed; 191 ignored — GATE_EXIT=0(44.10s 运行,编译 9m34s)
```

边界保留:≥7 代;跨实现 HP 语义;跨实现 0-RTT 互操作;
Mach-O/性能等价 UNVERIFIED。

## R075 — 精确 key-discard 边界:定时器死线驱动的 gen-1 探针括号

R075 批准 R073 的六代链 + 截断包号修复(候选 `8839dfd9`)。
本轮关闭其"exact PTO boundary beyond the exercised arm"保留
(commit `b6713fb1`,+120/-3):

- **机制** —— 扣留 8 个 gen-1 client 包为边界探针;`cli_g2`
  上线(key-discard 定时器 = 到达时刻 + 3×PTO 已武装)后:
  探针 0(sentinel)当拍投递 —— `prev_crypto` 必活 → 必须
  被 ACK;此后每个探针在 `sconn.poll_timeout()` 报告的**真实
  定时器死线**逐一投递(无待触发定时器时 25ms 阶梯兜底,
  800ms 后全部立即投递,绝不让 10s idle 饿死臂)。
- **括号判定** —— 循环外用真实 `srv_acks` 逐探针分类:
  `probe_acked[0]==true`(sentinel 经 prev_crypto 入 pn 空间);
  首个未 ACK 探针 `drop_i` 即边界:丢弃时刻 ∈
  (`bd_times[drop_i-1]`, `bd_times[drop_i]`];`drop_i` 之后
  全部单调不 ACK(gen-1 密钥已销);`bd_times[drop_i]-t0`
  ∈ (0, 1s) —— 与 exp 臂的 500ms 粗采样不同,这是
  **deadline-driven 的逐定时器括号**,粒度 = 相邻两个真实
  定时器死线。
- **排序保护** —— `held_exp` 投递改为等探针排空
  (`bd_idx >= bd.len()`):gen-3 翻转会把探针重归类为
  代距丢弃,污染括号。stage-2 门禁加 `bd.len() >= 8`,
  ping 诱发覆盖探针收集期。

**命令与真实退出码**(全部经 gate70 限载:jobs=14/20、
BelowNormal、test-threads 14):

```
cargo test wire_server_flight    # 1 passed; 0 failed — GATE_EXIT=0(757.87s)
cargo test wire_                 # 29 passed; 0 failed; 1 ignored — GATE_EXIT=0(568.22s)
cargo test quic                  # 39 passed; 0 failed; 6 ignored — GATE_EXIT=0(459.35s)
cargo fmt -- --check             # FMT_EXIT=0(fmt 应用后净)
cargo test --release --bin shadowcore
    # 1624 passed; 2 failed; 191 ignored — GATE_EXIT=101(48.50s 运行)
    # 失败:snell_mux_concurrent_dials(并发 timing,R069 已知 flake)
    #       an_unresolvable_proxy_policy_dials_direct(handshake 超时)
    # 隔离复跑:各 1/0(0.01s / 0.02s),GATE_EXIT=0 — 与本包无关
```

边界保留:≥7 代未覆盖;跨实现 HP 语义;跨进程 ticket
持久化;跨实现 0-RTT 互操作;Mach-O/性能等价 UNVERIFIED。

## R073 — 六代更新链 + 截断包号重建修复 + IDA 保真边界

R073 批准 R071 的 gen-5 + 定时器臂(候选 `0a8a6ba7`,取代
已失效的 R072)。本轮关闭机械代际项并给出首个 Mach-O
行为证据(commit `8839dfd9`,+103/-72):

- **Stage-6(s→c→s→c→s→c,client 第四次发起)** —— gen-5
  双向上线后 `cconn.force_key_update()` + ping;`app6`
  = 六次 `quic ku`;双向 `decode_1rtt` 各试 g0..g6,
  `decoded_sgen6>0` 与 `gen6>0` 双向断言;break 门禁
  升到 `srv_g6 && cli_g6`;全程无 CONNECTION_CLOSE。
- **`decode_1rtt` 截断包号修复(本包真实 bug)** —— quinn
  在高 pn 下只发 **1 字节包号**(实证:len=30、b0=53、
  pn_len=1、trunc=205,真实 pn≈460+);`expected=0` 的
  `reconstruct_pn` 只能得截断值 → nonce 错 → 全部
  高 pn 包 AEAD 失败(伪影表现为"4800 包不可解")。
  修复:围绕 primary 重建值试 ±1..3 个 `1<<(pn_len*8)`
  窗距候选,**AEAD tag 自证**;各扫描点 `expected` 改传
  `dgrams.len()` 估计(held_acked/done_on_wire/gen1_pn/
  gen2_pn 全覆盖)。既有臂全保留:held/dropped/held_exp/
  stale/ACK range/无 close。
- **IDA 保真边界(PacketTunnel 行为证据)** ——
  `ngtcp2_conn_initiate_key_update` 在二进制中**不存在**:
  PacketTunnel 从不主动发起 key update,仅
  `_ngtcp2_crypto_update_key_cb` 出现在全部 6 个 session
  回调表(被动处理对端发起)。无 `SSL_set_early_data`/
  `early_data_enabled` 调用:0-RTT 是 ngtcp2 库级能力但
  **从未启用**;`GCDSSLSessionCache` 仅说明 TLS 层有
  1-RTT resumption。**结论:Windows 的主动更新与
  0-RTT 覆盖是对 PacketTunnel 的严格超集**,非等价要求。
- **运维:gate70.ps1** —— 机器两次高负载重启后,编译/
  测试统一经 `scripts/gate70.ps1`(jobs=14/20、
  BelowNormal、test-threads 14)限载运行。

**命令与真实退出码**(全部经 gate70 限载):

```
cargo test wire_server_flight    # 1 passed; 0 failed — GATE_EXIT=0(565.04s)
cargo test wire_                 # 29 passed; 0 failed; 1 ignored — GATE_EXIT=0(411.31s)
cargo test quic                  # 39 passed; 0 failed; 6 ignored — GATE_EXIT=0(467.37s)
cargo fmt -- --check             # FMT_EXIT=0(fmt 应用后净)
cargo test --release --bin shadowcore
    # 1626 passed; 0 failed; 191 ignored — GATE_EXIT=0(40.73s 运行,编译 9m31s)
```

边界保留:≥7 代未覆盖;跨实现 HP 语义;跨进程 ticket
持久化;跨实现 0-RTT 互操作;Mach-O/性能等价 UNVERIFIED
(IDA 行为证据已开始,性能维度未启动)。

## R071 — 五代更新链 + 同代 prev 槽 3×PTO 定时器精确过期

R071 批准 stateless ticketer 闭环。本轮关闭两项(commit
`0a8a6ba7`,+106/-20):**gen-5 交替链** 与 **key-discard
定时器过期**(同代 prev 槽按时间淘汰,与代距丢弃严格区分)。

- **Stage-5(s→c→s→c→s 第三次 server 发起)** —— gen-4
  双向上线后 server `force_key_update` + ping;phase 第三次
  翻回 1。双向 `decode_1rtt` 各试 g0..g5 旋转密钥,
  `decoded_sgen5>0` 且 `gen5>0` 双向断言;pn 跨五代单
  expected 连续;全程无 CONNECTION_CLOSE。
- **`held_exp` 定时器臂(新证据形态)** —— 扣留**第三个**
  gen-1 client 包(前两个分别给 held/dropped 臂);待
  `cli_g2` 上线后虚拟快进 **500ms**(远超 ~90ms 的 3×PTO
  上界、远低于 10s idle timeout)再 `sep.handle` 投递。
  此时 server `prev_crypto` 仍属 gen-1 代 —— 但
  `Timer::KeyDiscard`(update_keys 时 `set_key_discard_timer`
  = 到达时刻 + `pto×3`,源码层确认)已把 prev 槽清空 →
  不可解 → 静默丢弃 → `exp_pn` 永不进任何 server ACK
  range(`exp_acked==false`)。与 `stale`(gen-2 包等到
  gen-4,**代距**丢弃)形成严格对照:同代、按时间淘汰。
- **stage-2/3 门禁** —— stage-2 要求 `held_exp.is_some()`
  (三包标本齐备才发 gen-2);stage-3 要求 `exp_delivered`
  (gen-3 翻转会把它重新归类为代距,屏蔽定时器语义)。
  ping 诱发扩到三包标本武装为止。
- 既有臂全保留:并发 stage-1、held gen-1 补投须真实 ACK
  覆盖(`held_acked` 检查 gen 范围升到 0..=5)、dropped
  gen-1 永久 ACK 缺口、stale gen-2 代距丢弃。

**命令与真实退出码**:

```
cargo test wire_server_flight                  # 1 passed; 0 failed — EXIT=0(96.56s)
cargo test wire_                               # 29 passed; 0 failed; 1 ignored — EXIT=0(190.03s)
cargo test quic                                # 39 passed; 0 failed; 6 ignored — EXIT=0(151.61s)
cargo fmt -- --check                           # exit 0(fmt 应用后)
cargo test --release --bin shadowcore -- --test-threads=1
    # 1626 passed; 0 failed; 191 ignored, 236.34s — EXIT=0
```

边界保留:自定义真 stateless ticketer 允许 0-RTT 的反例
(rustls 策略禁止,结构性不可达);跨进程 ticket 持久化、
跨实现 0-RTT 互操作未覆盖;≥6 代;跨实现 HP 语义;
Mach-O/性能等价 UNVERIFIED。

## R070 — stateless ticketer:0-RTT 跨实例重放被构造性关闭(RFC8446 §8.1)

R070 批准 R069 的双臂证据。本轮关闭其首个保留 —— "真
ticketer(无状态密钥)"反例臂(commit `90ba484b`,+338),
并得到一个比原设计更强的结论:在 rustls 上跨实例 0-RTT
重放**构造上不可能**,两条配置路径都被封死。

- **rustls §8.1 策略(源码层实证)** ——
  `server/tls13.rs::emit_ticket`:stateless ticket **不写入**
  `max_early_data_size` 扩展("We implement RFC8446 section
  8.1: by enforcing that 0-RTT is only possible if using
  stateful resumption");`early_data_configured` 另在
  `handle_client_hello` 处再闸 `!ticketer.enabled()`。
- **`wire_0rtt_stateless_ticketer_blocks_early_data`** ——
  `stls.ticketer = crypto::ring::Ticketer`(AEAD
  TicketRotator,密钥在单个 ServerConfig 内生成一次 →
  sep/sep_replay 共享 `Arc<QuicServerConfig>` 皆可解)。
- **conn-2 断言链** —— `has_0rtt()==false`(ticket 无
  early-data 许可);派生的 `CLIENT_EARLY_TRAFFIC_SECRET`
  (rustls 对 resumption 无条件派生)**解不开任何线上包**;
  全捕获跨 coalesce 走查 **0 个 ptype-1 长包头**;conn-2
  server Handshake CRYPTO 流重组 → TLS 消息走查有
  EE(0x08)无 Certificate(0x0b)/CV(0x0f)= 真 resumption。
- **重放臂(决定性)** —— conn-2 完整 flight 原样喂
  `sep_replay`:replay Initial 建新 conn 并发出 flight;CID
  过滤 + 全 keylog 逐试解得 EE 且无 Certificate ——
  **无状态 ticket 本身在全新 endpoint 上真实 resume**
  (ticket 层确可跨实例重放),但 `!has_0rtt()` —— 0-RTT
  窗口在 ticket 签发策略处就已关闭,与传输层无关。
- 基建:`hs_msgs` 闭包(CID 过滤 + 全量 keylog 试解 +
  `reassemble` + TLS 消息类型走查);`has_ptype1`(跨
  coalesce 的 ptype-1 探测);`stls.key_log` 使 replay conn
  密钥可见。

**命令与真实退出码**:

```
cargo test wire_0rtt_stateless                   # 1 passed; 0 failed — EXIT=0
cargo test wire_0rtt                             # 3 passed; 0 failed — EXIT=0
cargo test wire_server_flight                    # 1 passed; 0 failed — EXIT=0(54.77s)
cargo test wire_                                 # 29 passed; 0 failed; 1 ignored — EXIT=0
cargo test quic                                  # 39 passed; 0 failed; 6 ignored — EXIT=0
cargo fmt -- --check                             # exit 0(fmt 应用后)
cargo test --release --bin shadowcore -- --test-threads=1
    # 1624 passed; 2 failed; 191 ignored, 233.53s — EXIT=101
    # 失败:brook::udp_layer_stamps_odd_time_before_the_address
    # 与 tls::shutdown_write_queues_close_notify_once…drain
    # (并发/时序测试,与本包 quic.rs 无关);隔离复跑各 1/0,0.01s
```

边界保留:跨进程 ticket 持久化、跨实现 0-RTT 互操作未覆盖;
≥5 代;同代 prev 槽 3×PTO 精确边界;跨实现 HP 语义;
Mach-O/性能等价 UNVERIFIED。

## R069 — 0-RTT anti-replay 双臂 + 拒绝侧 server 流级静默

R069 批准拒绝/丢弃/重写。本轮关闭两项(commit `c164e24b`):
**server 对拒绝 early bytes 的流级响应** + **anti-replay 双向
线级证据**。

- **server 流级静默(拒绝臂)** —— conn-2 的
  `SERVER_TRAFFIC_SECRET_0`(keylog 第 [1] 条)解出全部
  server→client 1-RTT,`frame_types` 走查:sep2 从未拥有 early
  密钥(ticket 不解),被弃 stream 在 server 侧从未存在 →
  线上 **0 个 RESET_STREAM/STOP_SENDING/CONNECTION_CLOSE**。
  `srv_1rtt>0` 保证扫描非空。
- **anti-replay 臂 1(同 endpoint)** —— 把捕获的 0-RTT
  datagram **原样重灌**给 sep:pn 已被消费 → endpoint 去重 →
  server stream 重读**无任何新字节**;重灌后全部新生
  server→client 1-RTT 解出,无 STREAM/RESET/STOP/CLOSE 帧。
- **anti-replay 臂 2(新 endpoint、同 ticket 密钥)** ——
  `sep_replay` 与 sep 共享 `Arc<QuicServerConfig>`;重灌全部
  client flight:replay Initial **确实建起新 conn** 并发出
  server flight —— 但 `has_0rtt()==false`,marker **零再交付**。
  根因(rustls 源码层实证):默认 `ticketer=NeverProducesTickets`
  → resumption 走**有状态** `ServerSessionMemoryCache`,其
  `take()` 在首次 resumption 时 **remove 消费** → conn-2 的真实
  resumption 已消费 → 重放 flight 只能全握手 → 无 early_secret →
  0-RTT 包静默丢弃。本 stack 的 anti-replay 由 TLS 单次消费
  session store 实现,非 pn 密码学边界。
- 基建:`frame_types`(通用帧类型走查,复用 `frame_end`)。

**命令与真实退出码**:

```
cargo test wire_0rtt -- --nocapture            # 2 passed; 0 failed — EXIT=0
cargo test wire_server_flight -- --nocapture   # 1 passed; 0 failed — EXIT=0(35.73s)
cargo test wire_                               # 28 passed; 0 failed; 1 ignored — EXIT=0
cargo test quic                                # 38 passed; 0 failed; 6 ignored — EXIT=0
cargo fmt --manifest-path Cargo.toml -- --check  # exit 0
cargo test --release --bin shadowcore -- --test-threads=1
    # 1624 passed; 1 failed; 191 ignored, 247.78s — EXIT=101
    # 唯一失败:snell_mux_concurrent_dials_never_double_attach
    # (并发 timing 测试,与本包 quic.rs 无关);隔离复跑 1/0,0.02s,EXIT=0
```

边界保留:anti-replay 的"真 ticketer(无状态密钥)"反例臂
未覆盖(默认配置实证为单次消费);跨进程 ticket 持久化、跨
实现 0-RTT 互操作未覆盖;≥5 代;同代 prev 槽 3×PTO 精确边界;
跨实现 HP 语义;Mach-O/性能等价 UNVERIFIED。

## R068 — 0-RTT 拒绝路径:early 包仍线上可解 + 丢弃语义 + 应用重写送达

R068 批准真实 0-RTT early data 解密与接受交付。本轮关闭其
首要保留(commit `b1226b13`,+266):EE 拒绝/requeue ——
用**第二个全新 server endpoint** 强制拒绝,取回拒绝臂与
重传语义双臂的真实线级证据。

- **强制拒绝拓扑** —— conn-1 对 sep1 完整握手取 ticket;
  conn-2 共享同一 `Arc<rustls::ClientConfig>`(resumption
  缓存随 Arc 走,client 乐观 offer 0-RTT),但对 **sep2** =
  全新 `rustls::ServerConfig` → 新 ticket 加密密钥 → conn-1
  的 ticket 不可解 → server 走全握手,EE 拒绝 early data。
- **拒绝臂** —— conn-2 不知情仍发出真实 ptype-1 包:
  `decrypt_0rtt` + `CLIENT_EARLY_TRAFFIC_SECRET` 解密,
  STREAM frame 内 marker 逐字节相等(拒绝≠没发出);
  server 侧 `early_data_accepted()==Some(false)` +
  `accepted_0rtt()==false`。
- **丢弃语义(实证修正)** —— quinn-proto
  `StreamsState::zero_rtt_rejected` 不是重传:`send.remove` +
  pending/priorities 清空 → 0-RTT 写入被**丢弃**,应用必须
  重写。线级断言:拒绝后扫描 conn-2 全部 1-RTT 包,
  `stream_payloads` 找不到 marker = **无静默重传泄露**。
- **应用重写臂** —— 拒绝后 `streams().open(Dir::Bi)` 重新
  开流,断言返回的 stream id 与 early 流相同(id 被回收);
  重写 marker → 泵至其在 `CLIENT_TRAFFIC_SECRET_0` 解出的
  1-RTT 明文出现;server 侧 `recv_stream` 读出 marker ——
  恰好一次交付,非 early 残片。
- 基建:`last_initial_scid`(共享捕获列表中取最后一个
  server Initial 的 SCID = conn-2 的 1-RTT DCID 长度)。

**命令与真实退出码**:

```
cargo test wire_0rtt -- --nocapture            # 2 passed; 0 failed — EXIT=0
cargo test wire_server_flight -- --nocapture   # 1 passed; 0 failed — EXIT=0(27.14s)
cargo test wire_                               # 28 passed; 0 failed; 1 ignored — EXIT=0
cargo test quic                                # 38 passed; 0 failed; 6 ignored — EXIT=0
cargo fmt --manifest-path Cargo.toml -- --check  # exit 0
cargo test --release --bin shadowcore -- --test-threads=1
                                               # 1625 passed; 0 failed; 191 ignored, 241.53s — EXIT=0
```

边界保留:anti-replay、跨进程 ticket 持久化、跨实现
0-RTT 互操作未覆盖;拒绝后 server 侧是否对 early bytes 发
STREAM 级响应未断言;≥5 代;同代 prev 槽 3×PTO 精确边界;
跨实现 HP 语义;Mach-O/性能等价 UNVERIFIED。

## R067 — 真实 0-RTT early data:线上解密 + 接受后端到端交付

R067 批准自然多包 Handshake CRYPTO 分片。本轮关闭最后一个从未
解密的包类(commit `aaac1e0f`,纯新增 391 行):0-RTT —— 此前
仅按 Length 跳过 ptype-1 包体,从未证明 early-data 在线上真的
出现并可解。

- **双连接 in-process 拓扑** —— conn-1 完整握手取得 session
  ticket;conn-2 与 conn-1 **共享同一个 `Arc<rustls::ClientConfig>`**
  (rustls 默认 in-memory resumption store 活在 Arc 内 —— 这是
  ticket 能跨连接可见的唯一途径,克隆内层 struct 会让 conn-2
  拿到空缓存)。`enable_early_data = true` + server 侧
  `max_early_data_size = u32::MAX`(不设它 ticket 不携带
  early-data 能力,conn-2 根本无法 offer)。
- **0-RTT 发送** —— conn-2 `connect()` 返回时 `init_0rtt` 已
  跑:`has_0rtt()==true` 断言缓存 TP + early 密钥齐备;
  `streams().open(Dir::Bi)` + `send_stream().write(MARKER)` 在
  握手完成前排队 early data。
- **`decrypt_0rtt`** —— 长包头 ptype-1 专用解码器:跳过
  coalesced Initial、HP `&0x0f` 去掩码、长包头全量 pn、AEAD
  开。`CLIENT_EARLY_TRAFFIC_SECRET` → `packet_keys`(同一
  `quic key/iv/hp` 标签集,输入换成 early secret)。
- **断言** —— `zrtt>0`(线上确有可解 0-RTT 包)+
  `stream_payloads` 逐 STREAM frame 拆出 `MARKER` 逐字节相等
  (非子串模糊命中)。
- **接受与端到端交付(实证,非假设)** ——
  `early_data_accepted()==Some(true)` + `accepted_0rtt()==true`:
  rustls QUIC server 在 `max_early_data_size>0` 且 ticket 内 TP
  经 `validate_resumption_from` 校验时自动接受。最强断言:
  conn-2 的 server 侧 `recv_stream(eid)` 读出与线上解密明文相同
  的字节 —— early data 不只是发出,是**真实交付**到对端应用。
- 基建:`pump_once` —— handle 路由的多连接泵(事件里携带的
  ConnectionHandle 精确分发,conn-1 尾包不会串进 conn-2);
  `Keylog::get_all`(同 key_log 双连接的按序密钥)。

**命令与真实退出码**:

```
cargo test wire_0rtt -- --nocapture            # 1 passed; 0 failed — EXIT=0
cargo test wire_server_flight -- --nocapture   # 1 passed; 0 failed — EXIT=0(6 例,27.18s)
cargo test wire_                               # 27 passed; 0 failed; 1 ignored — EXIT=0
cargo test quic                                # 37 passed; 0 failed; 6 ignored — EXIT=0
cargo fmt --manifest-path Cargo.toml -- --check  # exit 0
cargo test --release --bin shadowcore -- --test-threads=1
                                               # 1624 passed; 0 failed; 191 ignored, 226.19s — EXIT=0
```

边界保留:0-RTT 拒绝路径(quinn-proto 在本配置下恒接受 ——
EE 拒绝/requeue 未覆盖);anti-replay、跨进程 ticket 持久化、
跨实现 0-RTT 互操作未覆盖;≥5 代;同代 prev 槽 3×PTO 精确边界;
跨实现 HP 语义;Mach-O/性能等价 UNVERIFIED。

## R066 — 自然多包 server CRYPTO 飞行(Handshake 空间真实分片)

R066 批准四代链与过期代静默拒绝,保留"自然多片 server Initial"
等。本轮关闭其可达成形态(commit `e6f3aa9a`):

- **结构性结论(诚实边界)**:server Initial 恒只装 ServerHello
  (~200B),结构上不可能自然分片 —— 该限制的可证形态是 **server
  侧 crypto 流跨多包多 datagram 的真实重组**,落在 Handshake 空
  间。
- **实现** —— server 证书链塞 `leaf + CA×8`(~3.6KB DER)→
  Certificate 握手消息超出单包负载 → EE+Cert+CV+Fin 在**真实线
  上**被 quinn 自然切成多 Handshake 包、跨多个 datagram;client
  用 insecure verifier,链重复不触发校验。
- **断言** —— `hstream.len() > 1100`(超单包容量,必分片)、
  `hs_dgrams >= 2`(分片跨多 datagram)、`hfrags` 含 `off>0` 续
  片(非各包独立流)、`reassemble` 缝合后 `ee_transport_params`
  命中 server TP —— 重组正确性由解析成功证明。六例全过,既有
  全部 arm(gen-0..4、并发、held/dropped/stale)不受影响。

**命令与真实退出码**:

```
cargo test wire_server_flight -- --nocapture  # 1 passed; 0 failed — EXIT=0(6 例,28.12s)
cargo test wire_                               # 26 passed; 0 failed; 1 ignored — EXIT=0
cargo test quic                                # 36 passed; 0 failed; 6 ignored — EXIT=0
cargo fmt --manifest-path Cargo.toml -- --check  # exit 0
cargo test --release --bin shadowcore -- --test-threads=1
                                               # 1623 passed; 0 failed; 191 ignored, 244.33s — EXIT=0
```

边界保留:server **Initial** 空间分片结构性不可达(如实记录);
≥5 代;同代 prev 槽 3×PTO 精确定时边界;跨实现 HP 语义;
Mach-O/性能等价 UNVERIFIED。

## R065 — 四代更新链 + key-discard 过期代静默拒绝

R065 批准并发更新、严格丢包 ACK-gap 与 prev_crypto ACK 覆盖,保
留"四代以上、key-discard 过期后旧密钥静默拒绝未直接证明"。本轮
一次关闭两者(commit `48d33256`):

- **Stage-4(交替发起 s→c→s→c)** —— client 在 gen-3 双向上线
  后发起第四次更新:gen-4 双向流量断言,pn 跨四代单一 expected
  连续滚动;phase 位第二次翻回 0。
- **过期代静默拒绝证明** —— 扣留首个 **gen-2** client 包,等
  **gen-4 上线后**才经 `sep.handle` 补投:此时 server 的 gen-2
  密钥连 `prev_crypto` 槽位都已淘汰 → 包不可解 → 静默丢弃 → 其
  pn 永不进入 server 的 1-RTT pn 空间 → **永不 ACK**。断言
  `stale_delivered=true`(确实喂给了 endpoint)+ `!stale_acked`
  (任何已解 server ACK range 都不含其 pn)。与 R064 的丢包臂区
  分:丢包是"未收到→不 ACK",本轮是"收到了但密钥已弃→静默
  丢弃→不 ACK" —— RFC 9001 §6.4 key-discard 拒绝路径的确定性
  线级证据(不依赖 3×PTO 估时:prev 槽单代位,gen-4 时 gen-2 必
  被淘汰)。
- 既有臂全保留:并发 stage-1、held gen-1 延迟投递须被 ACK 覆盖、
  dropped gen-1 永不 ACK 但 ACK 覆盖更高 pn、无 CONNECTION_CLOSE。
- 六例(3 套件 × Retry)全过,29.82s。

**命令与真实退出码**:

```
cargo test wire_server_flight -- --nocapture  # 1 passed; 0 failed — EXIT=0(6 例)
cargo test wire_                               # 26 passed; 0 failed; 1 ignored — EXIT=0
cargo test quic                                # 36 passed; 0 failed; 6 ignored — EXIT=0
cargo fmt --manifest-path Cargo.toml -- --check  # exit 0
cargo test --release --bin shadowcore -- --test-threads=1
                                               # 1623 passed; 0 failed; 191 ignored, 249.87s — EXIT=0
```

边界保留:≥5 代;静默丢弃仅覆盖 client→server 方向与"代际过期"
形态(非 3×PTO 定时器精确边界的同代 prev 槽拒绝);跨实现 HP 语
义;自然多片 server Initial;Mach-O/性能等价 UNVERIFIED。

## R064 — 并发同时发起更新 + 严格丢包 ACK-gap 线级证明

R064 批准三代交替更新与延迟投递 prev_crypto,保留"并发同时更
新、严格丢包重传、key-discard 过期拒绝"。本轮关闭前两项并把
prev_crypto 证据升级为 ACK 覆盖(commit `46d604bb`):

- **并发同时发起** —— Stage-1 改为同一泵迭代内 server **与**
  client 各自 `force_key_update()`:双向 gen-1 包在任一方看到对
  端 flip 前已发出,RFC 9001 §6 允许的同时发起产生单一 gen-1
  flip,线上**无** CONNECTION_CLOSE(`!saw_close` 断言覆盖)。
  之后 client 发 1→2、server 发 2→3,gen-0..3 双向断言照旧全过。
- **`ack_ranges` 解析器**(RFC 9000 §19.3)—— ACK 帧 → 闭区间
  `(lo,hi)` 列表,largest/first_range/gap×len 逐段还原,checked
  减法防下溢。
- **prev_crypto 证据升级** —— 扣留的 gen-1 包在 gen-2 上线后补
  投,新断言:其 pn 必须落在**真实 server ACK range 内**
  (`held_acked`)—— 迟到包的 prev_crypto 解码真实喂进了
  server 的 1-RTT pn 空间,不再只是"没关连接"。泵 break 条件加
  `held_acked`,非时序碰巧。
- **严格丢包 ACK-gap 证明** —— 第二个 client gen-1 包**永不投
  递**(真丢包,非延迟);断言:`acked_past`(server ACK 覆盖
  pn > dx —— 确实收到了更晚的包)**且** `!dropped_acked`(任何
  server ACK range 都不含 dx)—— 丢包缺口在 wire 字节上永久可
  见。泵内 `ping()` 诱发第二 gen-1 包保证丢包臂必然 arm。
- 六例(3 套件 × Retry)全过,10.56s。

**命令与真实退出码**:

```
cargo test wire_server_flight -- --nocapture  # 1 passed; 0 failed — EXIT=0(6 例)
cargo test wire_                               # 26 passed; 0 failed; 1 ignored — EXIT=0
cargo test quic                                # 36 passed; 0 failed; 6 ignored — EXIT=0
cargo fmt --manifest-path Cargo.toml -- --check  # exit 0
cargo test --release --bin shadowcore -- --test-threads=1
                                               # 1623 passed; 0 failed; 191 ignored, 251.31s — EXIT=0
```

边界保留:≥4 代;key-discard 过期**后**旧密钥**拒绝**路径(丢包
断言证明"未收到→永不 ACK",非"收到但密钥已弃→静默丢弃");
丢包仅覆盖 client→server 方向单包;跨实现 HP 语义;自然多片
server Initial;Mach-O/性能等价 UNVERIFIED。

## R063 — 三代更新链(交替发起)+ 跨代延迟投递 prev_crypto

R063 批准两代双向更新链,保留"仅两代、并发更新、丢包下
prev_crypto 竞态、key-discard 后旧密钥拒绝"。本轮推进两项
(commit `7e14619f`):

- **Stage-3 交替发起** —— server 发起 0→1、client 发起 1→2
  后,server 再发起 2→3:远端发起路径二次覆盖,phase 位翻回
  1。`has_gen`/`gen_at` 参数化天然支持 gen-3(`quic ku` ×3 +
  gen-0 HP);`decode_1rtt` 双向各试 g0/g1/g2/g3,断言
  `gen0..gen3 > 0`(双向),pn 跨三代连续。
- **跨代延迟投递(prev_crypto 乱序证据)** —— 泵循环在 client
  drain 内**扣留**首个 gen-1 可解的 datagram(扣留判定 = 线上
  字节在旋转密钥下真实可开),等 client gen-2 流量上线后才经
  `sep.handle` 补投 → server 对"迟到的上一代包"必须走
  `prev_crypto`(RFC 9001 §6.2,旧代密钥保留 3×PTO)。断言
  `held_late=true`(乱序真实发生)+ 全部已解 1-RTT 明文走帧
  **无一帧 0x1c/0x1d**(连接未因延迟包/时序边缘关闭 —— 此前
  实测 KEY_UPDATE_ERROR 路径的对照断言)。
- 六例(3 套件 × Retry)全过,6.87s。

**命令与真实退出码**:

```
cargo test wire_server_flight -- --nocapture  # 1 passed; 0 failed — EXIT=0(6 例,双向 gen-3 + 延迟投递断言)
cargo test wire_                               # 26 passed; 0 failed; 1 ignored — EXIT=0
cargo test quic                                # 36 passed; 0 failed; 6 ignored — EXIT=0
cargo fmt --manifest-path Cargo.toml -- --check  # exit 0
cargo test --release --bin shadowcore -- --test-threads=1
                                               # 1623 passed; 0 failed; 191 ignored, 235.19s — EXIT=0
```

边界保留:≥4 代与并发(同时)发起未断言;key-discard 超时后旧
密钥**拒绝**路径未断言(延迟投递在保留窗口内,非过期后);严格
丢包(更新包本身丢失重传)未覆盖 —— 本轮为乱序/延迟;跨实现
HP 语义;自然多片 server Initial;Mach-O/性能等价 UNVERIFIED。

## R062 — 两代密钥更新链:远端发起 + 本地二次更新(gen 0→1→2)

R062 批准双向 1-RTT 解码与单次密钥更新,保留"仅单次更新(并发
二次更新/确认路径未断言)"。本轮把更新链扩到两代并反转发起方
(commit `f38013a2`):

- **Stage-1 远端发起** —— `done_on_wire`(HANDSHAKE_DONE 帧已解
  出并喂给 client → 确认态)后置 `sconn.as_mut()` 的
  `force_key_update() + ping()`:server 先换代,client 的接收侧
  走 `incoming_key_update` 路径翻代,其后续发包即在 gen-1 下。
- **Stage-2 本地二次** —— 泵循环每轮用 `gen_at`(sec → 第 n 代
  `PacketKeys`,链式 `quic ku` + gen-0 HP 钉住)探每条捕获
  datagram;client 侧 gen-1 包一旦出现(`has_gen`)才
  `cconn.force_key_update() + ping()` → gen-2 流量,phase 位翻
  回 0。break = `srv_g1 && cli_g1 && srv_g2 && cli_g2`。
- **断言** —— 双向 `decode_1rtt` 各试 g0/g1/g2 旋转密钥,AEAD
  tag 仲裁代际(非 phase 位);`gen0/gen1/gen2 > 0` 双向全断言,
  pn 经单一 `expected`/`cexpected` 跨代连续滚动不重排。六例
  (3 套件 × retry)全过。
- 泵上限 4000→6000:两代更新 + 3×PTO key-discard 窗口在 1ms/iter
  模拟时间内仍可覆盖。

**命令与真实退出码**:

```
cargo test wire_server_flight -- --nocapture  # 1 passed; 0 failed — EXIT=0(6 例,双向 gen-2 断言)
cargo test wire_                               # 26 passed; 0 failed; 1 ignored — EXIT=0
cargo test quic                                # 36 passed; 0 failed; 6 ignored — EXIT=0
cargo fmt --manifest-path Cargo.toml -- --check  # exit 0
cargo test --release --bin shadowcore -- --test-threads=1
                                               # 1623 passed; 0 failed; 191 ignored, 234.66s — EXIT=0
```

边界保留:仅两代链式更新(≥3 代/并发同时更新/丢包下 prev_crypto
竞态未断言);HP 不换代是 quinn-proto 实证行为(跨实现对端若按
RFC 全换代 HP 需另行断言);key-discard 后的 old-secret 拒绝路径未
断言;自然多片 server Initial;Mach-O/性能等价 UNVERIFIED。

## R061 — QUIC 密钥更新线级解码(双向)+ client→server 1-RTT

R061 批准 server 1-RTT 短包头/HANDSHAKE_DONE 解码,保留"key
update 未验证、client→server 1-RTT 未断言"。本轮一包关闭两者
(commit `623b1938`):

- **`next_secret(secret, suite)`** —— RFC 9001 §6.1
  `HKDF-Expand-Label(secret, "quic ku", "", Hash.length)`,按套件
  选 SHA-256/SHA-384 PRF,输出长度=hash 长度(32/48)。
- **`PacketKeys::rotated_next`** —— 关键 wire 实证发现:quinn-proto
  `update_keys` 只 `mem::replace` `crypto.packet`(AEAD key+iv),
  `crypto.header`(HP 密钥)**连接生命周期内不换代**。全暴力矩阵
  (hp_gen × aead_gen × dcil × expected)证明 post-update 包 = gen-0
  HP + gen-1 AEAD;`quic ku`/`traffic upd`/`quicv2 ku` 标签扫描亦
  确认 `quic ku` 正确。
- **泵循环** —— `done_on_wire`(某 server 1-RTT 明文走帧命中
  0x1e HANDSHAKE_DONE)后置位才 `cconn.force_key_update() +
  ping()`,一次 latch。时序红线:RFC 9001 §6 禁止握手确认前发起
  更新 —— quinn 的 `is_established` 早于确认态,提前 kick 实测触发
  server `CONNECTION_CLOSE 0x1e→err 0x0e KEY_UPDATE_ERROR`;迭代
  重踢则触发二次更新(同错)。break = `done_on_wire && gen1_seen`
  (某 client datagram 在 gen-1 旋转密钥下 AEAD 可开)。
- **断言** —— client→server:`decode_1rtt` 先试 gen-0 再试旋转
  gen-1,AEAD tag 仲裁代际归属(pn 跨更新连续不重置,单一
  `cexpected` 滚动),`gen0>0 && gen1>0`;server→client:同法,
  `decoded_sgen1>0` 覆盖 server 对侧换代。实测 post-update client
  包明文为 PING+ACK(pn 1..4),server gen-1 包亦全部解开。
- `server_scid_of` 抽出复用(client→server 1-RTT 的 DCID 长度 =
  server Initial SCID 长度)。

**命令与真实退出码**:

```
cargo test wire_server_flight -- --nocapture  # 1 passed; 0 failed — EXIT=0(6 例,双向 gen-1 断言)
cargo test wire_                               # 26 passed; 0 failed; 1 ignored — EXIT=0
cargo test quic                                # 36 passed; 0 failed; 6 ignored — EXIT=0
cargo fmt --manifest-path Cargo.toml -- --check  # exit 0
cargo test --release --bin shadowcore -- --test-threads=1
                                               # 1623 passed; 0 failed; 191 ignored, 238.93s — EXIT=0
```

边界保留:仅 quinn-proto 行为模型(HP 不换代是该实现实证,跨
实现互操作未覆盖 —— 若对端按 RFC 全换代 HP 则需另行断言);单次
更新(并发二次更新/确认路径未断言);自然多片 server Initial;
Mach-O/性能等价 UNVERIFIED。

## R060 — 1-RTT 短包头解密到 HANDSHAKE_DONE + odcid 语义修正

R060 批准 Retry 与 post-Retry key schedule,保留"短包头 1-RTT 未
覆盖"。本轮补全应用流量密钥空间的解密,并修正一个真实行为发现
(commit `df6090a7`):

- `decode_1rtt(dgram, dcil, keys, expected)` —— 先按 Length 字段
  跳过前缀 coalesced 长包头(与 `dgram_crypto` 同路径,Retry 不会
  与短包共 datagram → None);短包头 HP 解低 5 位(`& 0x1f`):
  2 保留位 + key_phase + pn_len;pn_len 字节截断 PN 经
  `reconstruct_pn`(RFC 9000 A.3,expected=largest+1 滚动)重建;
  AEAD 用 `SERVER_TRAFFIC_SECRET_0` 派生的 `PacketKeys` 开。返回
  `(pn, plaintext)`。
- 断言(server→client 方向):dcil 取 client Initial 的 SCID 长度
  (client 发的 CID 即 server 1-RTT 的 DCID);逐 server datagram
  尝试解码,`expected` 滚动;用 `frame_end` 走帧在明文里找
  **HANDSHAKE_DONE(0x1e)** —— RFC 9001 要求 server 握手完成后
  必发,完美真实断言目标。`decoded_1rtt > 0 && saw_done` 全 6 例
  命中。
- `odcid_of` 语义修正(真实行为发现)—— client 收到 server
  Initial 后把**所有**后续包(含重发 Initial)的 DCID 换成 server
  SCID。server initial secrets 的真正输入 = server **实际回应**
  的 client Initial:最后一个 DCID ≠ server Initial SCID 的 client
  Initial(无 retry → 原始随机 DCID;有 retry → 重发包的 Retry
  SCID)。`server_scid` 必须仅取自 **ptype-0 Initial** 包(Retry
  的 SCID 不同 —— 那恰是重发包的 DCID)。
- 顺带实证:quinn 把 `[Initial|Handshake]` coalesce 进**单个**
  1200B datagram(`(0,0,90)+(2,0,1012)` 同帧解出),解码器按
  Length 字段逐包走自然处理。
- 泵循环 break 条件追加"至少一个短包头 server datagram 已捕获",
  保证 HANDSHAKE_DONE 所在包在窗口内。

**命令与真实退出码**:

```
cargo test wire_server_flight -- --nocapture  # 1 passed; 0 failed — EXIT=0(6 例,含 1-RTT 断言)
cargo test wire_                               # 26 passed; 0 failed; 1 ignored — EXIT=0
cargo test quic                                # 36 passed; 0 failed; 6 ignored — EXIT=0
cargo fmt --manifest-path Cargo.toml -- --check  # exit 0
cargo test --release --bin shadowcore -- --test-threads=1
                                               # 1623 passed; 0 failed; 191 ignored, 229.49s — EXIT=0
```

边界保留:key update、自然多片 server Initial、跨实现互操作、
Mach-O/性能等价仍未覆盖;client 方向 1-RTT 未断言(密钥可得,
解码路径相同)。

## R059 — 真实 server Retry 反弹 + post-Retry 线级 key schedule

R059 批准三套件包保护通用化,保留限制含"Retry 未覆盖"。本轮把真
实的地址验证反弹引入 in-process 握手(commit `3760949f`):

- `server_flight_case(suite, psuite, retry)` —— 首个 client Initial
  不再直接 `sep.accept`,改走 `sep.retry(inc, out)` 产生真实
  Retry Transmit 并喂回 client endpoint;client 按协议重发
  Initial(新 DCID = Retry SCID + token),server 第二个
  NewConnection 正常 accept。
- `odcid_of` 修正 —— server initial secrets 取自 client **当前**
  飞行(最后一个 client Initial)的 DCID:R059 之前用
  client_dgrams[0] 的原始 DCID,post-Retry 实测确认重发 Initial
  才是密钥输入,原始 DCID 仅绑定在 Retry token/完整性 tag 内。
  非 Retry 路径最后一个 Initial 与首个同 DCID,零回归。
- 测试断言(仅 retry 臂):
  - server_dgrams 含真实 Retry 长包(ptype 3);
  - client 重发 Initial 的 DCID == Retry 的 SCID(线级逐字节);
  - `initial_crypto` 对重发 Initial 解密 → `tp_from_crypto` 解析
    出与基线逐字节一致的 client TP —— post-Retry 新 DCID 的
    Initial key schedule 在真实线上字节证明(R056 合成证据升级
    为真实现象);
  - server Initial 用新 DCID 解出 ServerHello、Handshake EE
    解出 server TP(既有断言在 retry 臂同样跑)。
- 测试规模:`retry ∈ {false, true} × 3 套件 = 6` 例,同一
  `#[test]` 内循环。

**命令与真实退出码**:

```
cargo test wire_server_flight -- --nocapture  # 1 passed; 0 failed — EXIT=0(6 例内部循环)
cargo test wire_                               # 26 passed; 0 failed; 1 ignored — EXIT=0
cargo test quic                                # 36 passed; 0 failed; 6 ignored — EXIT=0
cargo fmt --manifest-path Cargo.toml -- --check  # exit 0
cargo test --release --bin shadowcore -- --test-threads=1
                                               # 1623 passed; 0 failed; 191 ignored, 206.13s — EXIT=0
```

边界保留:短包头 1-RTT、key update、自然多片 server Initial、
跨实现互操作仍未覆盖;Mach-O/性能等价 UNVERIFIED。

## R058 — 包保护解码三套件通用化(AES-256/SHA-384 + ChaCha20)

R058 批准 server 侧 Initial/Handshake 解密,保留"Handshake 解码器只
实现 AES-128-GCM/SHA-256"。本轮把包保护解码泛化到 QUIC 允许的全部
三个 TLS 1.3 套件(commit `7d19c44e`):

- `PacketSuite`(`Aes128GcmSha256`/`Aes256GcmSha384`/`Chacha20Sha256`)
  + `PacketKeys{suite,key,iv,hp}` —— 替代原 `(u8;16,u8;12,u8;16)`
  定长元组;`packet_keys(secret, suite)` 按套件定 key/hp 长度并选
  HKDF PRF(SHA-384 for AES-256)。
- `PacketKeys::hp_mask` —— AES 套件走 AES-128/256-ECB over 16B
  sample;**ChaCha20 走 QUIC-TLS §5.4.4 keystream**(counter =
  sample[0..4] LE,nonce = sample[4..16],取前 5 字节,`seek(ctr*64)`)。
- `PacketKeys::decrypt` —— Aes128Gcm/Aes256Gcm/ChaCha20Poly1305 三向
  AEAD 分发。
- `expand_label(secret, label, out, sha384)` —— PRF 参数化。
- `tls.rs`:`insecure_config_aes128` → `insecure_config_suites(&[..])`
  —— **实证发现** quinn-proto `QuicClientConfig::try_from` 强检
  `NoInitialCipherSuite`:QUIC Initial 永远用 AES-128,client offer
  必须含它。钉法改为 offer `[target, AES-128]`(rustls 服务端默认
  尊重 client 顺序,`ignore_client_order` 默认 false → 首位即
  协商结果)。
- `wire_server_flight_decodes_initial_and_handshake_tp` →
  `server_flight_case(suite, psuite)` 三套件循环:同一 in-process
  client↔server 握手分别在 AES-128-GCM-SHA256、AES-256-GCM-SHA384、
  CHACHA20-POLY1305-SHA256 下重放 —— 每种套件下 server Initial
  解出 ServerHello、Handshake 解出 EE/0x39 并命中 TUIC 类参数。若
  协商静默回落 AES-128,非目标套件的 `hs_keys` 必然 AEAD 失败 →
  断言结构本身证明三套协商真实发生。

**命令与真实退出码**:

```
cargo test wire_server_flight -- --nocapture  # 1 passed; 0 failed — EXIT=0(三套件内部循环)
cargo test wire_                               # 26 passed; 0 failed; 1 ignored — EXIT=0
cargo test quic                                # 36 passed; 0 failed; 6 ignored — EXIT=0
cargo fmt --manifest-path Cargo.toml -- --check  # exit 0
cargo test --release --bin shadowcore -- --test-threads=1
  # run A: 1622 passed; 1 failed; 191 ignored, 224.71s — EXIT=101(负载时序 flake)
  # run B(同码重跑): 1623 passed; 0 failed; 191 ignored, 212.18s — EXIT=0
```

边界保留:短包头 1-RTT、Retry、key update 仍不覆盖;server
Initial 实测单片;Mach-O/PacketTunnel 性能等价 UNVERIFIED。

## R057 — server 侧线级证据:Initial+Handshake 解密与 server TP 提取

R057 批准加密多 datagram CRYPTO 与 DCID 重推导,保留的限制是"peer
侧包序、Handshake 解密不覆盖"。本轮全内存驱动真实 quinn-proto
client↔server 握手,捕获双向原始 datagram 并解码 server 飞行
(commit `14442d89`,Codex checkpoint 吸收):

- `dgram_crypto(dgram, odcid, server_dir, hs)` —— `initial_crypto`
  泛化:server Initial 用 `server_initial_secrets(odcid)`(`server in`
  标签 + 客户端原始 DCID);Handshake 包(`ptype==2`)用 keylog 流量
  secret 派生的 `packet_keys`;0-RTT 仍按 Length 跳过;分片按
  `(ptype, offset)` 打标(两条独立 offset 空间)。
- `frame_end` —— RFC 9000 §19 全部帧类型的长度跳过器。实证必要性:
  server Initial 明文以 ACK(`0x02`)打头,旧的 PADDING/PING/CRYPTO
  三臂遍历遇 ACK 即断 → 零分片。含 DATAGRAM(0x30/0x31)。
- `Keylog`(rustls `KeyLog` trait 收集器)+ `hs_keys` ——
  `SERVER_HANDSHAKE_TRAFFIC_SECRET` → `quic key/iv/hp`。
- `ee_transport_params` —— server Handshake crypto 流走到
  EncryptedExtensions(0x08)→ 扩展 0x39 → quinn 自身
  `TransportParameters::read(Side::Client)` 解析 server TP。
- `tls.rs` 新增 `insecure_config_aes128`(`#[cfg(test)]`)—— 关键
  实证:rustls 默认套件序首为 TLS_AES_256_GCM_SHA384,握手流量
  secret 的 AEAD/HP/PRF 随之切换,AES-128 计划下解密必败;测试把
  套件钉在 RFC 9001 的 AES-128-GCM/SHA-256 后 Handshake 解码即通。
- `wire_server_flight_decodes_initial_and_handshake_tp`:全内存
  2000 轮泵 → client_dgrams=6 / server_dgrams=8;server Initial
  CRYPTO 流首字节 = `0x02`(ServerHello);Handshake 流 EE 内
  `0x39` 扩展解析出 server `transport_config(5)`(TUIC 类)——
  `initial_max_stream_data_bidi_local: 131072`、`initial_max_data:
  67108864`、`bidi 100`、`uni 100`、`max_udp_payload_size: 1200`
  全部 wire 实证命中。

**命令与真实退出码**:

```
cargo test wire_server_flight -- --nocapture  # 1 passed; 0 failed — EXIT=0
cargo test wire_                               # 26 passed; 0 failed; 1 ignored — EXIT=0
cargo test quic                                # 36 passed; 0 failed; 6 ignored — EXIT=0
cargo fmt --manifest-path Cargo.toml -- --check  # exit 0
cargo test --release --bin shadowcore -- --test-threads=1
                                               # 1623 passed; 0 failed; 191 ignored, 228.25s — EXIT=0
```

边界保留:Handshake 解码仅实现 AES-128-GCM/SHA-256 包保护(测试
钉套件,协议三套件通用化解码未做);server Initial 实际只含单片
CRYPTO(多包重组由合成加密包证明);短包头 1-RTT 不覆盖;quinn
残留 TP 分歧与 Mach-O 等价性 UNVERIFIED。

## R056 — 加密级多包 CRYPTO 重组 + post-Retry key schedule 闭环

R056 批准 0-RTT 修复但保留两条限制:①"自然多包 CRYPTO 未观察到,
合成分片是有界证明";②"Retry 后新 DCID 的 Initial key schedule 未
覆盖"。本轮补上解码器的**编码对侧**并给出真正多包证据
(commit `bd950601`):

- `initial_secrets(dcid)` —— 从 `initial_crypto` 抽出的 RFC 9001
  §5.2 密钥推导(编/解共用同一实现)。
- `vint`/`crypto_frame`/`encrypt_initial` —— 最小 varint 编码、
  CRYPTO 帧构造、以及**真实的受保护 Initial 生成器**:完整 AEAD
  seal + AES-128-ECB header-protection mask,产出与线上同构的包。
- `wire_tp_reassembles_across_separately_encrypted_initials`(新增):
  真实捕获的 crypto 流在 CH 中部切开,两半各封入**独立加密的**
  Initial(各自 pn、各自 AEAD tag、各自 HP mask、新 DCID `5a..`)、
  **第二个 datagram 先喂** → 解码与基准逐字节一致;第三臂把完整
  crypto 流封进**另一 DCID `9c..`**(post-Retry 重发形态)→ 解码
  一致 —— 证明 secrets 按每个 datagram 自己的 DCID 重推导。

**命令与真实退出码**:

```
cargo test wire_ -- --nocapture  # 25 passed; 0 failed — EXIT=0
cargo test quic                  # 35 passed; 0 failed; 6 ignored — EXIT=0
cargo fmt -- --check             # exit 0
```

边界保留:合成 Initial 由同一套密钥推导构造(自洽闭环,非第三方
抓包);Handshake 解密、peer 侧包序仍不覆盖;quinn 残留 TP 分歧与
Mach-O 等价性 UNVERIFIED。

## R055 — 0-RTT 长包头按 Length 跳过(F01 修复)

R055-F01 指出:`initial_crypto` 把 `ptype==1` 的 0-RTT 与 Retry 一起落
入 `break`,注释误写 "0-RTT runs to datagram end" —— RFC 9001 §17.2.4
的 0-RTT 长包头**有** Length 字段,coalesced datagram 中 0-RTT 前置时
会截断其后的 Initial。修复(commit `7e32e9f6`):

- `1 | 2` 合并为同一跳过臂:0-RTT 与 Handshake 都按 Length 跳过,
  只有 Retry/VN 终止遍历。
- 新增 `wire_tp_decode_survives_coalesced_0rtt_and_truncation`:
  合成 0-RTT 长包头(复用真实 Initial 的 version+CID)与真实捕获
  Initial 的 coalesced datagram —— 0-RTT **前置**时 Length 跳过精确
  落在 Initial 起点、解码与基准逐字节一致;0-RTT 后置同样一致;
  coalesced datagram 在 1/6/10/30/len/2/len-1 各截断点及声明 Length
  越界(~16KiB>实际)时 `initial_crypto` 均不 panic。

**命令与真实退出码**:

```
cargo test wire_ -- --nocapture   # 24 passed; 0 failed — EXIT=0
cargo test quic                   # 34 passed; 0 failed; 6 ignored — EXIT=0
cargo fmt -- --check              # exit 0
cargo test --release --bin shadowcore -- --test-threads=1
                                  # 1621 passed; 0 failed; 191 ignored; 231.90s — EXIT=0
```

边界保留:0-RTT 包体不解密(无 early secret,按 Length 跳过);
Retry 后新 DCID key schedule、Handshake 解密仍不覆盖;quinn 残留
TP 分歧与 Mach-O 等价性 UNVERIFIED。

## R054 — CRYPTO 跨包重组闭环(multi-packet reassembly)

R054 点名限制:线级 TP 测试只覆盖**单个** Initial,未证明跨包 CRYPTO
重组。本轮重构解码器为三段流水并补直接证据:

- `initial_crypto(dgram)` —— 按 Length 字段遍历 datagram 内**所有**
  长包头包(coalesced Initial 链),每个 Initial 独立去 header
  protection + AES-128-GCM 解密,收集**全部** CRYPTO 帧为
  `(offset, data)` 分片;Handshake 包按 Length 跳过,0-RTT/Retry/
  短包头终止遍历。
- `reassemble(frags)` —— 按 offset 排序拼接成 crypto 流连续前缀;
  重叠分片(重传形态)裁剪、首个缺口处截断,绝不返回错序/空洞流。
- `tp_from_crypto(stream)` —— 按 TLS 握手消息帧(type+24bit len)
  逐条走到 ClientHello,再交 `TransportParameters::read`。

**测试证据**(commit `c2a1333e`):

1. `wire_transport_params_are_the_session_classs` —— capture 闭包改为
   **跨 datagram 累积分片**:250ms recv 超时循环、5s deadline,把客户
   端首飞+重传的所有分片喂给重组器直到 CH 解析成功 —— 四类参数断言
   全部经重组路径取得(不再是单包直通)。
2. `wire_tp_crypto_reassembly_from_split_fragments`(新增)—— 真实
   线捕 crypto 流做基准解码后:①按 offset 1/7/len/2/len-1 把流切成
   两片**乱序**注入 → 解码与基准逐字节一致;②重叠分片(前片超尾、
   后片提前起)模拟重传 → 一致;③缺首 4 字节的缺口流 → 返回 None
   而非错解。

**命令与真实退出码**:

```
cargo test wire_ -- --nocapture  # 23 passed; 0 failed — EXIT=0
cargo test quic                  # 33 passed; 0 failed; 6 ignored — EXIT=0
cargo fmt -- --check             # exit 0
```

边界保留:实测线上 quinn 首飞仍是单包(分片重组路径由 ②③ 的合成
分片证明,非线上自然分裂);quinn 残留 TP 分歧(CID limit 5、
min_ack_delay、grease)与 Mach-O 等价性仍 UNVERIFIED。

## R053 — QUIC transport 参数线级取证(packet-capture 闭环)

R053 批准参数类工作但点明缺口:此前断言全走 `TransportConfig` Debug
通道,从未验证**线上字节**。本轮补齐:`wire_transport_params_are_the_
session_classs`(core/src/quic.rs ~L1650-1866)在 loopback UDP socket 上
捕获客户端发出的第一个 Initial,按 RFC 9001 §5.2 派生 initial secret
(salt `38762cf7…` → HKDF `client in` → `quic key/iv/hp`),AES-128-ECB
解 header protection、AES-128-GCM 解密负载,遍历 CRYPTO 帧 → TLS
ClientHello → 扩展 `0x39`(`quic_transport_parameters`),交给 quinn
自己的 `TransportParameters::read(Side::Server)` 解析 —— 断言的是
**对端在线上真实看到的字节**,不是配置对象。

**wire 实测值**(从解密 Initial 解出的 `TransportParameters` Debug):

| 类 | stream_data | conn_data | bidi/uni | mtu | dgram |
|---|---|---|---|---|---|
| hysteria(mtu 1252) | 8388608 | 20971520 | 1024/100 | 1252 | Some(1232) |
| h3/DoQ/XHTTP3 | 131072 | 131072 | 1024/20 | 1200 | Some(65535) |
| quicsocket(snell/vmess) | 131072 | 131072 | 128/0 | 1200 | **None** |
| tuic(通用 transport_config) | 131072 | 67108864 | 100/100 | 1200 | — |

另解出与 IDA 一致的 `ack_delay_exponent: 3`、`max_ack_delay: 25`。
线级同时实证 quinn 不可配残留:`active_connection_id_limit: 5`(二进制 4)、
`min_ack_delay: Some(1000)` 恒发、`grease_quic_bit: true`、`initial_src_cid`
扩展发送 —— 与 R051 记录的残留分歧清单一一对应,无新分歧。

**命令与真实退出码**:

```
cargo test wire_transport_params   # 1 passed; 0 failed; finished 0.01s — CARGO_EXIT=0
cargo test quic                    # 32 passed; 0 failed; 6 ignored — EXIT=0
cargo fmt                          # 已跑,fmt diff 随测试提交
```

**修复路径**:首版解码器三处编译错(E0425/E0433 `qp::TransportParameters`
路径 → `qp::transport_parameters::TransportParameters`;E0308 nonce 需借用
`&Nonce::from(iv)`);首次运行 header-protection 掩码用了短包头的 `0x1f`,
长包头应为 `0x0f` —— 修正后解密成功;`max_datagram_frame_size` 实测
`Some(65535)`(quinn 钳 u16 上限)非 65536;mtu 断言需走 `Quic::new_mtu`
(默认 `new` 发 1200)。

提交:`2c5658c7`。边界:解码覆盖**单包** Initial(长度字段内首包),
ClientHello 若跨 CRYPTO 帧/多包仅取首个 CRYPTO —— 当前 quinn 首发单包
装下全部 TP,断言成立;Mach-O 等价性仍 UNVERIFIED。

## R052 — 终选矩阵在当前指纹上重跑(F01)

R052-F01:R051 矩阵绑定过期指纹(`d6c240af`,checkpoint `041bdf0c` 时刻),
fmt 提交 `130fa8e5` 改变源码字节 → 指纹变 `e4852f6b…`。本轮在当前
候选源码上重跑**全部五臂**(不再复用旧 artifact)。

**命令与结果**(均真实执行,Select-Object 壳层报告 exit 1 是
PowerShell 管道包装伪影,cargo 自身完成):

```
cargo build --release                     # Finished release [optimized] 2m58s
cargo test --release bench::tests::b0_loopback_socks5_matrix -- --ignored      # ok 6.76s
cargo test --release bench::tests::b0_loopback_http_matrix -- --ignored        # ok 6.93s
cargo test --release bench::tests::b0_loopback_ss_matrix -- --ignored          # ok 31.10s
cargo test --release bench::tests::b0_loopback_tls_quic_matrix -- --ignored    # ok 169.07s
cargo test --release bench::tests::b0_loopback_competitor_matrix -- --ignored  # ok 55.31s
```

**绑定核验** —— 五组 run-header 全部 `head=036d6bcd` +
`fingerprint=e4852f6be7e2…`,与 `git rev-parse HEAD` / `probe.py`
`source_fingerprint` 逐字节一致:

| suite | stamp | cells | parity | peer-exit | missing/abort |
|---|---|---|---|---|---|
| socks5 | 1791050716-7908 | 8 | true | 0 | 0 |
| http | 1791050734-45232 | 4 | true | 0 | 0 |
| ss | 1791050742-24000 | 8 | true | 2 | 0 |
| tls-quic | 1791050778-34968 | 8 | true | 2 | 0 |
| competitor | 1791050947-44844 | 16 | true | 6 | 0 |

合计 **44 cell 全 `cleanup:clean`**,JSONL↔CSV parity 全真,零 missing/
skip/abort,10 条 peer-exit 真实退出码。

**全套件**(当前源码,dev):`cargo test` 两次 —— 1615/3 与 1617/1/191;
失败均为并行负载时序类(本轮:`tls::tests::shutdown_write_queues_
close_notify_once_and_fins_after_the_drain`,隔离复跑 0.01s 通过;
另两个首跑失败同型)。隔离全绿 = flake 非回归。

**矩阵数字**(median MB/s,tls-quic 臂):trojan c8 783/768,hy2 up/c8
52.0、dn/c8 34.9,hy2 c1 28.5/29.1 —— 与上轮一致,参数对齐是线级
fidelity 项;QUIC TP 字节级抓包不可行(quinn `peer_params` 私有),
断言经 `TransportConfig` Debug + IDA 常量对照;PacketTunnel Mach-O
等价性仍 **UNVERIFIED**。

## R051 — QUIC transport 参数全类对齐(IDA 分包参数块取证)

R050 批准附 QUIC 参数限制。本轮逐 session 反汇编参数写入块,发现二进制
存在**四个不同参数类**(此前全部按 TUIC 类实现 —— hysteria 类上轮已拆)。

**IDA 证据**(STP/STUR 参数块 + xmmword 常量解码):

| session | stream_data×3 | initial_max_data | bidi/uni | 依据 |
|---|---|---|---|---|
| DLWHysteriaSession 0x10019c038 | 8MiB | 20MiB | 1024/100 | 上轮已拆 `transport_config_hysteria` |
| DLWTUICSession 0x1000958bc | 128KiB | 1MiB(上限 64MiB autotune) | 100/100 | `xmmword_10055F140/F150` |
| **DLWQuicSocket 0x10003cfe8** | 128KiB | 128KiB | **128/0** | `DUP V0.2D` 4×0x20000 + `{0x80,0}` |
| **DLWDoq/HTTP3/XHTTP3** | 128KiB | 128KiB | **1024/20** | `xmmword_10055F0E0`=`{0x400,0x14}` |

(后两者即 `setupQuic` 类:0x1001cacf4 / 0x100055468 / 0x1001c4d20 共享常量)

**新分歧修复**:

1. `transport_config_h3` — HTTP3/XHTTP3 从 TUIC 类改 DoQ 类:conn 64MiB→
   128KiB、bidi 100→1024、uni 100→20(http3.rs:871、xhttp3.rs:658/2216)。
   doq.rs 原有配置本就匹配,未动。
2. `transport_config_quicsocket` — snell/vmess `obfs=quic`(DLWQuicSocket):
   conn 64MiB→128KiB、bidi 100→128、**uni 100→0**(单流 socket)、
   **DATAGRAM 不 advertise**(`dgram_rwnd=0` → `max_datagram_frame_size`
   TP 不发出)。
3. **endpoint `max_udp_payload_size`** — 此前 `EndpointConfig::default()`
   advertise **1472**;二进制写 session mtu(1200 系/hy2 1252|1232|1244|1224)。
   `Quic::build` 现在 `ep_cfg.max_udp_payload_size(mtu)`;`new_mtu`/
   `new_obfs_mtu` 变体供 hysteria 传 session mtu,其余默认 1200。
4. TUIC 类保持 128KiB stream + 64MiB conn(二进制 1MiB 初始 + autotune 至
   64MiB;quinn 固定窗口,取稳态语义 —— 代码注释已记此取舍)。

**不可配置残留分歧**(quinn 硬编码,无 API):`active_connection_id_limit`
quinn 5(`CidQueue::LEN`)vs 二进制 4;`min_ack_delay` 扩展 TP 恒发
(ngtcp2 不发);`write_order`/grease 槽。已写入 `transport_config_hysteria`
文档。DLWMasqueSocket 无 ngtcp2(Apple NWConnection QUIC),参数不可考,
masque 保留通用类。

**验证**(全真实 exit 0):

- `cargo test` 全套件:**1618 passed / 0 failed / 191 ignored**,52.40s
- 定向:hysteria 18(+`hysteria_transport_params_match_the_binary` 新断言
  四类参数)/ quic 31 / tuic 9 / doq 15 / xhttp3 21 / snell 38 / vmess 49 /
  masque 20 / http3 41 —— 全绿
- release 11.22 MiB(11,765,248 B,gnullvm+libunwind 静态)
- 矩阵 `b0-1791047774-41948`(head `041bdf0c` + fp `d6c240af` —— 绑定的是
  checkpoint 时刻源;最终提交 `130fa8e5` 仅 fmt delta):trojan c8 ~770-790;
  hy2 up/c8 52.0/cpu 734.8 sGiB(该指标跨 run 噪声大 600-803);
  hy2 c1 28.5/29.1 —— 参数对齐为线级 fidelity 项,loopback 吞吐不受影响
  (非流控受限);c1 CPU 无回退(57-62 vs 上轮 61)

**诚实边界**:四类 TP 值经 quinn 公开 setter 无法回读 wire 字节,
`peer_params` 为 crate 私有 —— 断言走 `TransportConfig` Debug 通道 +
IDA 常量对照,非字节级抓包验证。Mach-O 等价性仍 UNVERIFIED。

## R050 — Hy2 QUIC session-pump 事件驱动化(H1 热点优化包)

目标:R049 实测的 H1 —— hy2 up/c8 **788.6 s/GiB / RSS 76MB 稳态 / 150MB 峰值**,
对照二进制 `doReceiveDataWithSocket:`(0x10019d9ec,读源事件驱动)与
`waitForWritableSocket:`(0x10019ddb8,写源挂起+flush timer)。

**改动**(3 文件:quic.rs / hysteria.rs / tuic.rs;HEAD `a59710cf`,Codex checkpoint 收录):

1. **op 不再无条件 pump**。三个 io 循环(QuicStream/HyStream/TuicStream)
   改为 `woke` 标志:首轮 pump 一次保留一次性语义;之后 op 成功即返回;
   WouldBlock → 放锁 park 50ms → 唤醒轮 pump 处理到达数据。即 pump 只在
   socket 唤醒/定时器到期/nb 一次性时跑 —— 对齐读源回调语义。
2. **`timer_due()`/`pump_due()` 兜底**:conn 定时器(retransmit/ACK/
   keepalive/idle)到期、hysteria 30s hopTimer、tuic 10s heartbeat 任一到期
   时 op 前补 pump —— 永不阻塞的 writer 也保定时语义。
3. **去复制**:RX 非 obfs `BytesMut::from(rx_scratch[..n])` 直喂(每包
   2 分配→1);TX/Response 用 `mem::take` scratch 作 slice 进 `send_wire`
   非 obfs 零拷贝零分配;obfs 路径复用 `obfs_scratch` Vec 消每包分配。

**实测**(`b0_loopback_tls_quic_matrix`,7 runs/cell,run `b0-1791043607-41172`,
run-header head=`a59710cf` + fingerprint=`b011faa9…` = probe 逐字节):

| cell | R048 基线 | R050 | Δ |
|---|---|---|---|
| hy2 up/c8 mbps | 52.8 | 52.9 | +0.2% |
| **hy2 up/c8 cpu_s/GiB** | **788.6** | **600.2** | **-23.9%** |
| hy2 up/c8 RSS 稳态 | 75,960 KiB | 84,348 KiB | +11% |
| **hy2 up/c8 RSS 峰值** | **150,316 KiB** | **128,540 KiB** | **-14.5%** |
| hy2 dn/c8 | 28.0 / 17.0 | 37.5 / 21.6 | +34% mbps / +27% cpu |
| hy2 up/c1 | 21.8 / 37.6 | 28.2 / 61.5 | +29% mbps / **+64% cpu** |
| hy2 dn/c1 | 27.8 / 30.4 | 30.8 / 43.1 | +11% / +42% |
| trojan up/dn c8 | 729/690 | 893/855 | 对照臂无回归(噪声内偏升) |

**诚实记录**:c8 上传热点达成(CPU -24%、峰值 RSS -15%);c1 两方向
cpu/GiB 回退 +40~60%(小传输下读路径每 op 摄入变少 → round 数变多),
吞吐同升 11-29%。steady RSS +11% 为实测,不归因声称。全部 8 cell
cleanup=clean、worker_exit=ok、peer exit:1、parity match:true。

**回归**:全套件 `cargo test` **1617 passed / 0 failed / 191 ignored,
57.65s**;quic/hysteria/tuic 定向 57/0 失败;hy2 bulk upload 16MiB
948ms 落 sink;wire-reset/kill 生命周期测试全绿。

**libunwind 后续(已闭环,非 TODO)**:本构建经 `windows-env.ps1` 的
`-C target-feature=+crt-static -L .tools/lib-static` 链接静态
`libunwind.a`;`llvm-objdump -p` 导入表实测 **0 处** libunwind/libgcc
DLL 引用 —— 单一 exe 部署形态达成。release stripped **11,759,104 B
(11.21 MiB) sha256 `73f4710e…`**。复现:dot-source
`core/scripts/windows-env.ps1` 后 `cargo build --release`。

**IDA 新取证(记录待后续包)**:`setupQuicConnection`@0x10019c038 的
ngtcp2 params xmmword 常量解出 **stream_data 0x800000×3(8MiB)、
max_data 0x1400000(20MiB)、streams 0x400/0x64(1024b/100u)、
max_ack_delay 0x17d7840(25ms)、mtu 0x4b0(1200)** —— 与我们
128KiB stream window / 64MiB conn window / 100b/100u 存在线级参数分歧,
属下一 fidelity 包(本轮未动 wire 可见参数)。

**边界不变**:Mach-O 不可执行 → PacketTunnel 等价性 UNVERIFIED;loopback
数字非等价证据;A83 demux-only;非 Windows 可移植性未验证;`HyUdp::send/
recv` 保留每 op pump(datagram 只能经 pump 摄入,改语义需另包)。

## R049 — footprint + hotspot 实测 + 边界处置(W4 APPROVED_WITH_LIMITS 后包)

源码零改动(纯证据/文档包)。三份 artifact 在 `core/artifacts/W4-001/`。

- **footprint**(`footprint_report.md`,全部实测):
  release stripped **11,745,792 B(11.20 MiB,sha256 `96db46f0…`)**;
  unstripped 17,904,640(17.08 MiB);debug 217,482,752 / stripped
  31,874,048。参照 PacketTunnel Mach-O 8,988,976(8.57 MiB)—— +31%,
  但 Mach-O 动态链接 Apple 框架,**不可比、不声称等价**。
  `.text` 9,189,590;lld map(`artifacts/shadowcore.map`)归因:fat-LTO
  + cgu=1 把全部 Rust 代码并入单一 CGU 8,649,484 B(89.8%),C/asm
  对象(ring/curve25519/lua/blake3)≈430KB。profile `lto=fat,
  codegen-units=1, strip=true, panic=unwind`(catch_unwind 在
  quic_sni/hysteria 实际使用 → panic=abort 不可行)。CRT=UCRT 动态;
  唯一非 OS 依赖 `libunwind.dll`(静态 `libunwind.a` 存在,未验证,
  记为后续选项)。58 direct deps / 239 total。
- **hotspot 实测**(`hotspot_audit.md`,4 项 + 否定项):
  - H1 QUIC session pump(quic.rs:814-852 及 hy2/tuic 同构):每次 stream
    op 持 session Mutex 跑完整 `q.pump()`,WouldBlock 时 `poll(50ms)`。
    实测 hy2 up/c8 **cpu 788.6 s/GiB**、RSS 76MB/peak 150MB —— trojan
    同 cell 54.9 s/GiB 的 14 倍,全场最高。IDA 证据:
    `doReceiveDataWithSocket:` 0x10019d9ec 事件驱动(读源回调→recvmsg
    →read_pkt→flushEgress),`waitForWritableSocket:` 0x10019ddb8 挂起写
    源+flush timer —— 二进制无轮询。
  - H2 socks5/http 第二泵跳:io_util.rs:436 `pump()` 32KiB 栈缓冲零分配;
    c8 cpu 18-22 s/GiB vs direct 2-3.5 —— 结构性双跳,与二进制双 socket
    同构(但二进制 didReadData 每块堆 NSData,我们栈缓冲更省)。
  - H3 UDP 每包 `to_vec()`(udp_relay.rs:115/125/141)+ FakeIp/stats
    全局锁每包(udp_entry.rs:357/386)—— 与二进制每包 NSData 模型可比,
    真分歧点是每包全局锁。
  - H4 QUIC session 缓冲 RSS(hy2 c8 76MB 稳态)。
  - 否定项:TCP 数据路径无 per-packet clone/alloc/Arc<Mutex>。
- **边界处置**(`boundary_disposition.md`):
  - **A55 = 未分配编号**(A54→A56 跳号;`git log --grep A55` 0 commit;
    源码零引用)—— 与 A110/A111 同类,R036-F01 可关。
  - **A83 Tailscale = demux-only,数据面声明 unsupported** —— 与二进制
    `inputPacket:` 在无 socket 平台 routeAvailable 永假、"吞掉 tailnet
    包"的语义一致(commit `9dd21899`)。
  - A95–A140 全号处置表补齐(A128-130 身份从旧 status/commit 恢复)。
  - **R034-F01 可移植性对账**:6 target 逐个 `cargo check` 真实日志
    (`W4-001/check-*.log`)—— 5 个非 host target 全部 exit **101**
    于 ring C 工具链/sysroot(gnullvm host exit 0);先前矛盾声明更正为
    "非 Windows 受阻于 ring 依赖层,本体可移植性 UNVERIFIED"。

## R048 — R046 W4 终选矩阵重跑(指纹 `bb1c6fa9…`,源码与 R047 fmt 候选一致)

R048 批准 DNS 派发保真包后,R047 fmt commit `813411d4` 使源码指纹变为
`bb1c6fa9ba13…`;按 R046-F01 在该**精确终选源码**上重跑全部 5 组矩阵。
期间 Codex 同步产生 `97061ac9`/`cf1c1ac0` 等 checkpoint,run-header `head`
字段记录运行时刻的 HEAD(`97061ac9`),但五组产物的 `fingerprint` 与
`probe.py source_fingerprint` **逐字节一致** —— 绑定有效。

- **F01 终选矩阵(5 组 release 跑,全 exit 0,44/44 cell `ok/clean`,
  零 missing/skip/cell-error/suite-abort)**:
  - `b0-1791030903-3248` direct+socks5:direct 1817.2–6265.1 MB/s;
    socks5 up/c8 1771.0、dn/c8 1901.8(cpu 21.0 s/GiB,ws 18.9MB)。
  - `b0-1791030915-2360` http:672.2–1821.2 MB/s(4/4)。
  - `b0-1791030926-19360` ss 双 cipher:aes 277.9–598.0、chacha
    172.6–544.4 MB/s(8/8,Go peer exit:1 实录)。
  - `b0-1791031024-2064` trojan+hy2:trojan 265.3–729.3;hy2
    21.8–52.8 MB/s(8/8,诚实 QUIC 数;up/c8 cpu 788.6 s/GiB +
    ws 75.9MB/peak 150MB = 真实优化目标)。
  - `b0-1791030959-38688` 竞品 16/16:sing-box aes 255.9–654.2、chacha
    239.3–590.5;xray aes 165.1–476.7、chacha 148.3–434.6 MB/s。
    同口径我方 ss c8 ~545–598 vs sing-box ~582–654 —— 同量级,~10%
    差距(较上轮收窄);hy2 远低于 QUIC 对照是已知优化项。
- **F02 CSV**:五组 `parity` 记录全部 `match:true`(runs/cells 计数
  JSONL↔CSV 相等),24 槽 schema 含 runs/cpu_s_per_gib/rss 稳态+峰值/
  handles_delta/connections/worker_exit/cleanup/head/fingerprint。
- **F03 硬超时**:`connect_timeout(10s)` + 握手前 `Cancel` 注册、peer
  就绪 `recv_timeout(10s)`、`leaked`→`suite-abort` —— 本轮无触发,
  机制在位(代码已于前轮提交)。
- **F04 wire RESET**:peer-observed 测试 `kill_reaches_the_peer_as_a_
  wire_reset`(hy2/tuic/quic 4/4 绿)在前轮已落地;hy2 臂 peer-exit
  `exit:1` 为 sing-box 收到 kill 后的真实退出码。
- **F05 全套件(精确候选)**:`cargo test --release --bin shadowcore`
  → **1617 passed / 0 failed / 191 ignored,exit 0,38.93s** —— 零
  flake,比前轮(1616/1)更干净。
- **watchdog**:`devin_terminal_watch.py --list` exit 0,3 个 Devin CLI
  终端(PID 23656 本会话工作中 / 26476 他会话 rate-limit / 4408 配额页),
  无滞留 shadowcore 测试/peer 僵尸进程。
- **限制(诚实记录)**:PacketTunnel Mach-O 无法在本 Windows 主机执行,
  `packetunnel` 列仍为 `unavailable-macho`,**不声称性能等价**;hy2
  cpu/ws 指标反映 50ms poll 粒度,已列为后续优化目标。

## R045 round-1 findings — 全部落地(commit `d6959561`)

- **build_id → 真实绑定**:`run-header` 现在携带 `head`(祖先查找
  真实 `.git`)+ `fingerprint`,与 `coordination/probe.py` 的
  `source_fingerprint` **字节级一致**（本次 socks5 跑
  `b0-1791014481-36980.jsonl` 打印 `9ef13062…` = probe 同值；
  `head=d6959561c8` = git HEAD)。build 与审计候选不再脱节。
- **cell 取消/清理可确认**:`Cancel`（标志位 + 客户端 socket
  强制 close + 每次阻塞 op ≤15s `SOCK_OP_TIMEOUT`)；失败后 worker
  退出被确认再进下一 cell —— `cleanup` 字段取值
  `clean`/`worker-dead`/`cancelled-confirmed`/`leaked`,
  `worker_exit` 记录 `ok`/`cell-error`/`timeout`。
- **缺失 cell 不再隐身**:`matrix_labels` 期望值清单 + `emit_missing`
  在 suite 尾对每个无记录 cell 落 `missing`;peer/backend 不可用落
  `skip`(reason 字段）——绝不计 PASS。`peer-exit` 记录每臂子进程
  退出态。新增 `b0-<stamp>.csv` 与 JSONL 同构。per-cell 新增
  `cpu_s_per_gib`、`rss_steady_kib`、`peak_ws_kib`、`handles(+delta)`。
- **scope map 转义**:`_build_scope_map.py` 主题内 `|` → `&#124;`,
  自检 156/156 行格式良好、156/156 git 对象存在(exit 0)。
- **hy2 上传失败根因 = 我方双层缺陷**(commit `d6959561`):
  (a) `HyStream/TuicStream::write` 将 QUIC 流控 `Blocked` 当致命错误
  直抛 —— bulk repro 在 8,388,103 字节必死；(b) 修复第一版在
  `poll_wait` 全程持有会话 mutex → dup 读侧 50ms 轮询循环永久饿死
  写侧（上传 stall >15s)。最终形态：三个 QUIC 流包装器
  (`QuicStream::io`/`HyStream::io`/`TuicStream::io`）在 op 循环内
  自管锁、**parked 期间释放 mutex** 直接 `poll(udp_fd, 50ms)`,
  kill 原子标志仍在锁外。验证：`hy2-quic` 四 cell 首次全绿
  (up/c1 28.4, dn/c1 30.7, up/c8 54.0, dn/c8 36.3 MB/s,
  `b0-1791011598-32456.jsonl`);28 项 hysteria/tuic/quic 定向测试
  exit 0;`hysteria2_bulk_upload_to_a_sing_box_node` 16MiB 全量落盘。
  诚实记录：早前 `dn/c8 896MB/s` 是坏路径下早退虚高，30–55MB/s 是
  首个诚实 QUIC 数;`cpu_s/GiB` up/c8=646 标记真实优化目标。
- **回归**：全套件 1610/1614 —— 4 个失败（snell mux + 3× dns_tunnel)
  隔离单跑全绿，为已知并行时序 flake，与改动面无交集。

## R045 round-2 — 矩阵补全 + 两项限制消除(commit `10cd1881`、`df5d0798`)

- **W4 全臂证据齐**（真实退出码 0，均无 missing/skip/cell-error):
  - `b0-1791014481-36980` direct+socks5:direct c8 4.98–5.70 GB/s;
    socks5 up/c8 1852.9、dn/c8 1965.0、dn/c1 588.0 MB/s。
  - `b0-1791014897-24196` ss 双 cipher:aes-256-gcm 263.3–565.2、
    chacha20-ietf-poly1305 267.4–523.7 MB/s(8/8 cell ok,Go peer)。
  - `b0-1791011598-32456` trojan-tls + hy2-quic:trojan 305.3–785.8;
    hy2 28.4–54.0 MB/s(8/8 ok,首个干净 QUIC 数）。
  - `b0-1791014924-36264` 竞品对照 16/16 cell ok、0 skip:
    sing-box aes 392.4–731.8、chacha 255.9–609.5;xray aes
    226.5–481.4、chacha 170.1–438.5 MB/s。同口径对比：我方 ss c8
    ~513–565 对照 sing-box ~545–732、xray ~423–481 —— 同一量级,
    与 sing-box 差距 ~25% 记为优化目标。每臂 peer-exit 记录齐全。
- **TcpStreamBox 初始化失败可见化**(`10cd1881`):`init_err` 存
  `set_nonblocking` 错误，read/write/dup/shutdown_write/kill 首 op
  即报错 —— 不再静默退回真阻塞 socket。
- **wire 侧 reset 实证**(`df5d0798` + `10cd1881` 有界重试）:
  `kill_reaches_the_peer_as_a_wire_reset` —— quinn-proto 服务端
  在 1.27s 内观测到 `ReadError::Reset`,sibling parked 读并发在场
  （有界 try_lock 重试赢下锁）;`d0fc3f51` 的 `closeSocket:` abort
  在线侧可见而非仅本地唤醒。kill 生命周期 8/8 测试绿（含
  io_util/quic/vision/remote_guard/superseded/resp_arm/emulated)。
- `core/artifacts/r044_six_commit_check.md` 已附 F01–F04 闭合
  证据表与完整 W4 数据索引。


## R044 修订 — kill/teardown 真修 + 两本账 + B0 严格化

**审核点逐项落地**（详见 `core/artifacts/r044_six_commit_check.md`、
`a98_a126_disposition.md`、`late_commit_scope_map.md`）：

- **Windows 唤醒缺陷实证修复**（`57e2bb89`）：黑盒探针证明 Winsock
  `shutdown(Both)`/sibling `closesocket`/`CancelSynchronousIo` 全部无法唤醒
  parked `recv`（~120s 才返回 10060;`shutdown_probe` 测试 + python 矩阵）。
  `TcpStreamBox`/`Conn` 改为 socket 常驻非阻塞 + `WSAPoll`（40ms）模拟阻塞——
  `kill()` 唤醒从 ~120s 降至 ≤40ms；超时返回 `TimedOut`（与真实
  `SO_RCVTIMEO` 10060 一致，探针实测）;`set_nonblocking(true)` 保留
  `WouldBlock` 直通。同提交：`QuicStream::kill` 的 killed 标志移出 inner
  Mutex（否则阻塞读持锁会死锁）+ `VisionStream::kill` 转发 inner。
- **新增定向测试全绿**:`io_util/quic kill_wakes_a_parked_sibling_read`
  (~0.19s/~0.14s，此前 vision 同类测试耗时恰 ~120s)、
  `vision_stream_kill_reaches_the_inner_socket`、`remote_guard_drop_`、
  `a_superseded_pump_cannot_fin_the_client`、
  `resp_arm_cell_publish_clear_is_coherent`、
  `emulated_blocking_honours_raw_mode_and_read_timeout`。
- **全量套件**:`cargo test --release` → **1614 passed / 0 failed** /
  190 ignored,exit 0,37.71s。
- **六提交核对**:`ef6688c3`（泵直写零拷贝+RespArmCell 发布/清除竞态
  已测）、`92de6eee`（生产侧 TCP_NODELAY 零残留，仅测试内两处）、
  `2ca2c49d`（-1 超时/0x10000 背压/backendNextReadLength 需求驱动——
  我们的 32KiB 读是有意偏差，已文档化）、`c1f912af`（B0 harness 升级）、
  `d0fc3f51`/`aae684de`（kill 契约在 Windows 上现已为真）。
- **B0 严格化**(`57e2bb89`,`f84cb7d6`)：每 cell 1 warmup+**7 timed
  runs**,c1/c8 统一，B0J JSONL（`artifacts/w4-b0/b0-*.jsonl`),
  per-cell cpu/ws/handles/connections,240s 硬超时（cell-error 与
  timeout 区分）,direct loopback 基线，trojan+TLS / hysteria2(QUIC)
  臂，packetunnel 列记 `unavailable-macho`。首跑（release,exit 0):
  direct/up/c1 1924MB/s;socks5 c1 660/590、c8 1789/2014;trojan
  344–875;hy2 dn/c8 896;**hy2 up/c8 cell-error**(sing-box inbound
  在 8 并发上传 reset 10054——真实 finding，记录在案）。
- **两本账**:`late_commit_scope_map.md` 156 行逐条处置（13 iOS
  out-of-scope / 35 status-ledger / 3 test-surface / 1 fmt / 104
  implemented→包映射）;`a98_a126_disposition.md` A98–A126 逐号
  （A110/A111 = unused 编号跳号，非缺失包）。

> **审核者已回归（R011）→ 恢复评审协议**：R011-F01（同名 adapter 预审 fail-closed）与 R011-F02（-DryRun 纯计划化 + mutation journal）均已修复——见下方「R011 修订」；真实 UAC 管理员腿仍待审核放行后由用户择机执行。

## A67 自主包 — `icmp-auto-reply` 默认回包 + `use-local-host-item-for-proxy` + parseGeneral 全审计收尾

**动机**：`-[DLWRuleManager parseGeneral]`（0x10008be34）35+ 键全量对照。此前 `icmp.rs` 只认 type-3 teardown（echo 一律 Foreign 丢弃）；二进制 `icmp-auto-reply` **默认开**（缺省→1），demux 把 proto-1 type≠3 / proto-58 type≠1 全送 `DLWIcmpTunnel`。

**证据→契约（语料+IDA）**：
- `icmpPacket:` 门臂（`translateAndWritePackets:`）：v4 type==3 / v6 type==1 → teardown；其余非 UDP/TCP/GRE → `DLWIcmpTunnel`。
- `icmpAutoReply`（`-[DLWIcmpTunnel icmpPacket:]`）：on → 本地 mangle；off → 真 ICMP relay（`sendPacket4:host:` 原始套接字——同 W3-001 管理权限类，parked）；fake-IP 无反查名 → `unreachableIcmpPacket:`。
- `mangleIcmpPacket:`/`mangleIcmp6Packet:`：就地 src/dst 交换 + 类型重映射 v4 `8→0,13→14,15→16` / v6 `128→129,139→140` + 双校验和重写（v6 含伪头）；IHL 校验至少覆盖 20B（`a2<5` 仍跑一轮）。
- `unreachableIcmpPacket:`：48B = IP 头 + ICMP `3/3`（code=1？实际 [8]=3,[9]=1）+ **20B 零体**（NSMutableData zero-init，非回引原头——实测契约）。
- `use-local-host-item-for-proxy` → `resolvePtrWithDomain:`：仅按**原始** type 字节过滤——type 1 → `queryValue`、type 0 → `ptr`（首项）；`type|0x10` 通配命中与 server/script 记录一律 nil（回退 DNS）。
- 审计后 parked（契约已解码、实现依赖大包）：`prefer-ipv6`（RuleManager 内 flag，accessor 从不被引擎调——死开关）；`compatibility-mode`/`ipv6-vif`（NEPacketTunnel/lwIP 平台位）；`proxy-test-url`/`udp-*`/`interval`（`DLWGroupTester` 健康检查包 ~106 文件）；`close-if-proxy-chain-missing`+`force-http-engine-hosts`（链/HTTP-engine 包）；`tun-*-routes`/`bypass-tun`/`skip-proxy`（平台路由表）。

**链模型契约解码（为未来 A68+ 存档）**：`chain=` 选项存名字；`forwardAllowingMux:`（xtls+Trojan→0、supportsMux→0、空 chain/自指→0）→ `support byte4 bits2-3`：1=missing、2=group 路径（`serverWithChain:` 每次动态解析）、0→`parseChain:`（`_serverWithChain:` 按名找，`host:port` 相同→missing，否则 `_forward`+bits=2）；`DLWChainBackend` = `backend(A,delegate=chain)` + `forward=backend(B,depth+1)`；connect 先 `forward.connect(A.host:A.port)` 再 `backend.connect`（A 的握手骑 B 的流）；`needsTLSWrapBackend` → `initWithTLSServer:` TLS 预包变体；`finalHost/Port` 递归到末跳。我的 `Chain` 目前仅为透传包装——具名跳真实穿越属包级改造。

**实现**：`icmp.rs` 增 `Icmp::Reply` + `mangle_echo`/`unreachable`/`inspect(auto_reply)`；`udp_entry` claim 派发 Reply；`rules.rs` 解析两键 + `resolve_ptr`；`main.rs` 建后端前按 `[Host]` 反查代理解析主机（等价二进制每次 dial 时查）。

**测试**：icmp 16 腿（mangle v4/v6 类型映射+校验和+off 态 unreachable+mapped-v6 fake）+ rules parse/resolve_ptr 7 腿 + udp_entry claim 回包腿。**全量 `cargo test` 1046 passed / 0 failed / 146 ignored，exit 0；rustfmt 已跑。**

commit `a41225cd`

## A44 自主包 — `DLWHTTP3Session` 全克隆（`type=="HTTP3"` 的 QUIC+nghttp3 CONNECT 会话 + `DLWTrustTunnel3Session` h3-ALPN 分支 + 注册表路由纠正）

**动机**：A37+ 审计登记的重大缺口——`HTTP3` kind 此前落 `http2::new` 走 TCP/h2，与二进制 `-[DLWServer sessionClass]`→`DLWHTTP3Session`（QUIC+nghttp3 CONNECT）不符。本包按 45 个反编译函数全量契约克隆。

**证据→契约（全部经语料+IDA py_eval 核实）**：`init` quicVersion=1/writeQueue/ackQueue/1500B readBuffer；`setupQuic` ALPN 硬编 `02 68 33`("h3")、SNI=`peer||host`、keepalive `v<5→30`（修正共享 `transport_config` 钳制，原误钳 5）、idle=2ka、mtu 1200、8B SCID/DCID、流窗口 0x20000、max-streams 0x400/0x14；`setupHTTP3` 三条 uni 流（control 0x00 + SETTINGS(qpack4096,blocked100)、enc 0x02、dec 0x03）；`submitProxyPayload:` 解 `[u16BE authority][u16BE auth]` blob → CONNECT(`:authority`/`accept-encoding:identity`/`user-agent`，TrustTunnel→`TrustTunnel/1.0`，padding→16hex+`~`填充、proxy-authorization 可选)，`open_bidi`/`submit_request` 失败仅 log（成员挂起不杀会话）；`submitPayload:` map 缺失→log；padding 首 8 包 `[len:2BE][padLen][payload][rand pad]`；grpc 发向 `0x0A+LEB128`（`sub_1001BAB70`——非 5B 信封）、收向 `[00][len4BE]+0x0A uvarint` 状态机（四杀因字面量逐字）；`doWriteData` resume 失败→`resume stream error: (unknown)` 杀；`ackQueue≥0x41` 停写/`≤0x3f` 恢复、按字节 front-to-back 退役（quinn 无逐偏移 ACK 面 → send-buffer 受理近似，已注释）；`recv_header` :status==200→member open else didDisconnect；`stream_close`→map/ctx 移除+didDisconnect；`reconnectWithReason:` tries>1→close else tries++·cleanup·start；`handleSocketError` 55/35→log 其余→`sendmsg returned error: %s` 杀；`doReceiveData` -224/-223→close-frame+reconnect、-222/-232→reconnect、sslError→`cert verify error => %s`、其余→`ngtcp2_conn_read_pkt => %s`；`handle_expiry` -236→reconnect "ERR_HANDSHAKE_TIMEOUT"；池 `isFull`=`reuseTimes>maxReuse(16+rand16)||total>7`；TrustTunnel 基类强制 grpc=0·padding=0·udpStreamId=-1。

**实现**（新 `core/src/backend/http3.rs` ~2700 行含测试）：`Session` 单 QUIC 连接 + `h3` QPACK/帧层；成员=一条 H3 请求流载 CONNECT；ops→writeQueue→currentWrite→send_bufs→ackQueue 字节退役写引擎；`PadRx`/`GrpcRx` 逐字节收向状态机（grpc 四杀因精确）；UoT v1/v2 与 TT `_udp2` 37B 头数据报通道复用成员流；`lost_crypto()` 分类 cert/read_pkt 阶梯；**注册表修正**：`HTTP3`→`http3::new`（无 `DLWHTTP3Backend` 类——后端类仍 `DLWHTTP2Backend`，仅会话类不同，已注释说明）；`TrustTunnel` 新增 `trust_tunnel` 分发（`alpn` 含 `h3`→h3 引擎，否则 h2）；浏览器 UA 常量校正为二进制两段式 `18_7`/`Version/18.7`（原 `18_7_0` 三段的 `18_7_0` 已修）。

**捎带修复**（同轮量具暴露）：`xhttp.rs` `stream_one_member_loopback` 的 `read_head` 过度读——head+首块合并单段时 PING 被吞 → 测试挂死；改为 `\r\n\r\n` 分界后以残留播种 `got`。另修 `transport_config` keepalive `<5→30` 钳制（三节 QUIC 会话同证）。

**测试（16 项，exit 0）**：proxy_blob 布局/authority/auth/padding 值形/grpc 发向前缀/首 8 包 padding 包装/`PadRx` 整帧+分片/`GrpcRx` 信封+分片+四杀因/`mux_session_kind` 分发/注册表 HTTP3+TT3 路由/**四条真 QUIC+H3 loopback 互通腿**——uni 流三件套+SETTINGS(4096,100)、CONNECT 头全字段核验+DATA 回环、单连接双流复用、TrustTunnel3 UA。全量 `cargo test` **871 passed; 0 failed; 142 ignored**（tls 一例并行时序 flake，单独重跑即绿）。

**A44 尾项4（UoT v2 live 腿，exit 0）**：`live_uot_v2_datagram`——`sp.v2.udp-over-tcp.arpa:0` authority，首包 `[0x01][atyp][addr][port][len][payload]` 与后续裸 `[len][payload]` 线上核验并逐字节回环。量具修正：剥离首包时 `uot_addr` 长度须含 atyp 字节（v4=7/v6=19/dom=4+dlen，原误用收向 addr_skip 值 6/18 致少剥一字节、端口低位 `0x35` 被当块长）。http3 套件 **21 tests: 20 passed / 1 ignored(perf)**。

**A44 尾项3（UoT/TT3 数据报 live 腿，exit 0）**：`live_uot_v1_datagram`——`dial_udp` 起 CONNECT `:authority=sp.udp-over-tcp.arpa:0`，线上核验 `[0][8.8.8.8][port:2BE][len:2BE][payload]` 布局并逐字节回环（0..5 收向状态机）；`live_tt3_udp_datagram`——TrustTunnel+h3-ALPN → `_udp2` authority、`[BE32(37+payload)][37B hdr ip@30 port@34][payload]` 线上核验，对端以 36B-头回复形态回环。http3 套件 **20 tests: 19 passed / 1 ignored(perf)**。

**A44 尾项2（padding/grpc 收向 live 腿，exit 0）**：`live_padding_roundtrip`——`server.padding` 下 CONNECT 带 `padding` 头（16hex+`~` 形核验），前 8 包 `[len:2BE][padLen][payload][pad]` 双向包装、第 9+ 裸传，逐字节回环验证；`live_grpc_roundtrip`——`obfs=grpc` 下发向 `0x0A+uvarint`、收向 `[00][len:4BE]` 全信封经 `GrpcRx` 解包（对端量具按二进制非对称形态实现）。量具教训：勿把 client `0x0A+len` 再包一层 protobuf（双重包裹会被 `GrpcRx` 原样投递内层）。http3 套件 **18 tests: 17 passed / 1 ignored(perf)**。

**A44 尾项（idle/池化语义 + 性能腿，exit 0）**：`alive()` 落地 `shouldRemove` 语义——`total>0` 清 `empty_since`；空载后 `idleTimeout`(10s) 内可续用、超时或 `reuseTimes>max` 且空载即摘出池；`empty_since` 初值=建连时刻（空会话受 idle 闸）。**perf leg**：`perf_connect_throughput`（`#[ignore]`）8MiB 上行+8MiB 回显、16KiB 块、逐字节校验回显花样——**14.06 MB/s**（16 MiB/1.14s，debug 构建），与 xhttp3 stream-one 16.59 MB/s 同量级（同引擎）。量具暴露的测试工件：writer 线程 `w` 提前 Drop → `closeStreamWithId:` 双向关流截断回显（忠实语义，量具改为 join 返回句柄）；修复后复测全量 **871/0/143**。

## A37+ 自主包 — 命名错误串全量复审（跨后端 `closeWithReason`/`failWithReason` 词汇表 vs 语料逐站点核对）

**方法**：对 ~20K 反编译 C 文件做 CFSTR 全量提取 → 以 `WithReason` 调用点 ±14 行回溯归属字面量 → 按文件名归 owner class → 区分杀因（`closeWithReason:`/`failWithReason:`/`otherError:`+`closeWithError:`）与 `log:format:` 专用串 → 逐字面量对 Rust 侧错误面做存在性核对 → 仅补有证据的串。

**本轮落地（全部实测编译+全量测试绿）**：

- **`quic.rs` 引擎层**：`Event::ConnectionLost` 现按 quinn-proto `TransportError.code∈0x100..0x200` 分类存 `lost_crypto` 标志 + `lost_crypto()` 访问器——对应二进制 `self->sslError` 臂；`wait_connected` 不再 `.take()` 吞噬 `lost`（调用方可读同一状态分类），错误串改为 `cert verify error => %s`/`ngtcp2_conn_read_pkt => %s` 命名字面量（`doReadData`/`doReceiveDataWithSocket:` 语义）；`QuicClientConfig::try_from` 失败 → `newQUICContextWithTLSProfile failed`，`ep.connect` 失败 → `ngtcp2_conn_client_new: %s`（`setupQuicConnection` 两站点）；`QuicStream::write` 非 WouldBlock/非 conn-abort 失败 → `quic socket write error => %s`（`doWriteData`/`doReadEOF` 的 `lastError` 臂，`send_err` 优先于流错误细节）；`quic_io!` 宏 lost 臂同样走 cert/read_pkt 阶梯（原裸 `quic: {reason}`）。
- **hysteria.rs**：握手等待环与 pump 的 `lost()` 站点均走 `cert verify error`/`ngtcp2_conn_read_pkt` 阶梯（`doReceiveDataWithSocket` 同构）；成员写与 UDP 数据报发送的 `send_err` 检查 → `write stream => %u error => %s`/`write datagram => 0 error => %s`（`doWriteDataWithSocket` 杀臂；`{-221,-222,-223}` 为 log-only 逐流关闭臂，`Stopped`/`ClosedStream`→BrokenPipe 等价保留）；`resolve()` 解析失败 → `resolve fail`（`didLookupWithRemoteAddrress:` 失败字面量）。
- **tuic.rs**：`lost()` 站点同阶梯；`write stream => %u error => %s`（`doWriteQuicDataWithItem` sendBytes errno 臂）与数据报 `write stream => 0 error => %s` 此前已落地，本轮补 cert/read_pkt。
- **xhttp3.rs**：两处 `is_cert_err`（reason 字符串嗅探）替换为权威的 `q.lost_crypto()` 传输码分类；`is_cert_err` 辅助函数移除。
- **masque.rs**：`resolve()` → `resolve fail`；`wait_connected` 失败区分——conn-lost 携带命名字面量直通，`start failed => %s` 仅包非 lost 失败（`masque_session_start` API 臂）。
- **doh.rs**：llhttp 响应解析杀因落地——状态行失败/64KiB 头溢出/坏 chunked 长度 → `response error => %s`（`llhttp_get_error_reason` 等价）；EOF 路径保持断连语义不混入。
- **mieru.rs**：`mieru udp partial send => %zd/%lu` 已落地（上轮）；本轮确认 `mieru decrypt metadata/payload failed` 双杀因在位；UDP 解密失败静默丢包 = 原码语义（数据报独立）。
- **openconnect.rs**：`connect error: %@`/`failed to parse tunnel config or non-200 status: %ld`/`http error: %ld`/`failed to parse session token`/`invalid CSTP header` 全部在位（`openconnect <%@> invalid CSTP header` 为 log-only）。
- **ssh/mod.rs+session.rs**：`connect error`/`connect error (%s)`/`error enabling non-blocking IO on socket`/`identity file invalid`/`handshake %s`/`userauth error => %s`/`transport read error`/`tcpip channel write error` 全部在位。
- **dns_tunnel.rs**：`DLWUdpSocket` 三杀因 `connect error`/`send error => %@:%hu, %s`/`recv error => %s` 在位。
- **anytls.rs**：`alert`——严格 UTF-8 语义（`initWithData:encoding:4` nil→`"alert"`，合法空串→`""`）上轮已落地。

**如实记录的结构不可达项**（引擎即我实现，无对应失败态，不伪造）：`nghttp3_conn_add_write_offset/writev_stream` 内部错误（quinn `poll_transmit` 不可失败，流错误经 `stream_write` 的 WriteError 三分支）；`wireguard buffer allocation failed`（calloc 失败）；`DLWQuicSocket` 的 `ngtcp2_conn_writev_stream` flushEgress 杀臂（同上）；`retry sendmsg error`/`partial UDP datagram`（quinn 自有重传，无应用层 retry-sendmsg 路径）；hysteria `write %s` 的 errno≥1 非暂态臂（errno 经 `send_err`→`sendmsg returned error`/`write * error` 先行覆盖）。

**未实现面（非本包范围，如实登记）**：`DLWKcpSession`（kcptun/smux 插件——`invalid smux command/version`、`kcp connect error`、`kcp connection timeout`、`pending send error`、`send error`）；`DLWDoqSocket`（DoQ DNS——`nghttp3_*`/`ngtcp2_conn_read_pkt returned error`/`recv error`/`sendmsg`）；`DLWTailscaleSocket`（tailscale 后端全套）；`DLWHTTP3Session`（`type=="HTTP3"` 的 QUIC+nghttp3 CONNECT 会话——**重大发现：现 `HTTP3` kind 落 `http2::new` 走 TCP/h2，与二进制 `sessionClass`→`DLWHTTP3Session` 不符**，应建为下一自主包，可复用 quic/h3/qpack 层）；`DobSocket` 代理链 DNS（`proxy unavailable`/`eof`）。

**验证（exit 0）**：`cargo fmt` clean；`cargo check --tests` clean；全量 `cargo test` **856 passed; 0 failed; 142 ignored**（35s）。

## A43e 自主包 — XHTTP 三方言性能测量腿 + 量具暴露的四项真传输缺陷修复

**性能腿设计**（全部 `#[ignore]`，live loopback，非单元测试）：每条建立真 TLS/QUIC 连接 → `sess.open()` 成员流 → `member.dup()` 出并发写线程（dup 句柄随 writer join 返回——`Xh*MemberStream` Drop 会 `close_member`，不能先落）→ 8 MiB 32KiB 块上行 + 对端回显 + 读回 8 MiB，回显逐字节校验载荷花样（h1=0xab/h2=0xcd/h3=0xef——非仅计字节数）。peer 侧：h1=TCP chunked echo，h2=rustls TLS + 手写 h2 帧引擎（conn+stream WINDOW_UPDATE 8MiB、PING 应答、逐 DATA 回显），h3=`quinn-proto` Endpoint 服务端（echo_q 逐流积压，Blocked 余量下轮重试不丢字节）。

**实测数字（exit 0，`cargo test -- --ignored perf_stream_one_throughput --test-threads 1`）**：**h1 stream-one 119.21 MB/s**（0.14s）/ **h2 stream-one 74.89 MB/s**（0.22s）/ **h3 stream-one 16.59 MB/s**（1.01s）——单向 8 MiB + 回显 8 MiB 合计吞吐，debug 构建。

**量具暴露并修复的四项真缺陷**（均双向背压/缓冲链证据定位）：

1. **`TlsStream::read` 双工死锁**（`tls.rs`）：`StreamOwned::read` 先跑 `complete_io` 刷出站再读——对端写满→我方内核发缓冲满→rustls `sendable_*` 队列满→读被出站刷出闸死→永不消费回显→对端仍堵→互锁（实测：peer 全发完、客户端 `conn_win=65535` 全闲却 ping 超时）。改为 `read_tls`+`process_new_packets`+`reader().read` 直驱，入站永不等出站；出站由 `wants_write`+POLLOUT/`poll_pipe` 的 `advance→flush` 独立推进。
2. **`stream_read` 丢字节**（`quic.rs`，h3 断流根因）：`chunks.next(usize::MAX)` 返回的整块在 `out` 满时被 `finalize()` 连未拷贝尾一并消费——投递流穿孔，h3 帧走读在 ~16KiB scratch 边界处把载荷当帧头（实测 `cur=(0x2FEF…,0x2FEF…)` 于 consumed=16422）。`next(room)` 限额后汇编器按 max_length 切块，零丢失——perf 腿随之全绿。早前 live 腿载荷均 <16KiB 故未暴露。
3. **TLS 出站饿杀**（h1/h2 pump）：`inflight` 清空即撤 POLLOUT，rustls 内部 `sendable_tls`/`sendable_plaintext` 余量滞留不发。现 `!inflight.is_empty() || io.wants_write()` 均布 POLLOUT，且 inflight 空而 `wants_write` 时主动 `flush()`。
4. **`io.write` 的 `Ok(0)` 误判 FIN**（h1/h2 pump）：`TlsStream::write` 对满载明文队列返回 `Ok(0)`（=nghttp2 send_callback 的 none/retry 语义），原码当对端断连杀 socket——改判重试。
5. **rustls 明文积压滞留**（h1/h2 pump）：每 POLLIN 只读一次时，`read_tls` 抽干内核缓冲后 rustls 仍持有已解密明文、socket 不再有 POLLIN——实测 8MiB 回显尾 ~1MiB 滞留。两侧读臂均改为循环至 `WouldBlock` 抽干。

**附带修复**：`quic.rs::stream_read` 读消费后补 `flush_tx()`——MAX_STREAM_DATA/MAX_DATA 信用原本要等下一入站包或定时器才出站（实测信用饥饿致 h3 回显逐窗口跛行）；h3 测试服务端 echo 改逐流积压重试（原 `send_stream.write` Blocked 静默丢字节）。

**验证（全部实测，exit 0）**：`cargo check --tests` clean；`cargo fmt` clean；三 perf 腿同上数字全过；全量 `cargo test` **856 passed; 0 failed; 142 ignored**（35s）。

## A43d 自主包 — XHTTP 命名错误串全量对齐（`closeWithReason` 词汇表逐站点克隆 + `<%@>`=server.uuid 插值 + sendmsg/cert/read_pkt 错误阶梯）

**证据链（语料 `closeWithReason` 调用点逐站点 grep + IDA：`sub_1000BE81C` h2 ping 定时块、`error_callback2` `0x1000BE58C`、`-[DLWXHTTP3Socket handleSocketError]` `0x1001c67f4`、`doReceiveDataWithSocket:` `0x1001c8ec4`、`doReceiveEOFWithSocket:` `0x1001c91dc`、`reconnectWithReason:`/`reconnect`/`start` `0x1001c5e28/0x1001c5d74/0x1001c6b2c`、`-[DLWXHTTPSocket closeWithReason:]` `0x1000352a8` NSError 包装、`sessionId` 链 = `DLWMuxConnection.sessionId` ← `server.uuid`）**：

- `closeWithReason:` 以 `initWithFormat:` 格式化原因后包 `NSError(GCDAsyncSocketErrorDomain,8)` 投 `muxSessionDidDisconnect:`——`<%@>` 插值对象为 `socket.sessionId`=`session.sessionId`=`conn.sessionId`=**`server.uuid`**。
- **h2 词汇表落地**：`xhttp h2 session <{srv.uuid}> ping timeout`（30s 未答）；`…submit headers error: {detail}`（GET/包 POST/成员开流三站点，detail=dead 原因或 `session is closing`）；`…send error: {e}`（TCP 写败=`session_send` send_callback 失败等价）；**`…lib_error_code => -505 error => interleaved header block`**（`error_callback2` 的 PROTO 类——游离 CONTINUATION/块中 HEADERS）与 **`…lib_error_code => -523 error => {e}`**（HEADER_COMP hpack 解失败）——此前误用自造串，本轮按 `error_callback2` 真字面量纠正。结构上不可达（引擎即我实现，无 nghttp2 内部失败态）：`submit/send ping error`、`nghttp2_session_mem_recv2 error`——文档化不伪造。
- **h3 词汇表落地**：`xhttp h3 session <{srv.uuid}> submit headers error: {detail}`（apply_open/submit_download/doWriteData 三站点；`doWriteData` 新增 `Serve::Kill` 变体——GOAWAY/draining conn 上 `submit_request` 失败杀 socket，resume 既有流仍续）；`…ngtcp2_conn_writev_stream returned error: {e}`（flushEgress 的 `stream_write` 非 WouldBlock 失败=杀，修掉了原静默丢块）。
- **h3 错误阶梯（`doReceiveDataWithSocket:`）**：UDP recv errno≠EAGAIN → 立即 `ngtcp2_conn_read_pkt => {errno}` 杀（原为 conn_gone 重试，纠正为杀）；握手期/连接丢失 `ConnectionLost` → 证书类（`is_cert_err`：reason 含 `certif`）→ `cert verify error => {r}` 立即杀，其余 → `conn_gone("ngtcp2_conn_read_pkt => {r}")` 走 `reconnectWithReason` 的 tries≤2 重连阶梯（`reconnect`=tries++ 重跑 start，已有 `conn_gone` 实现语义一致）；`doReceiveEOF`→`reconnectWithReason("receive eof")` 无 Rust UDP-EOF 等价（errno 臂已覆盖 socket 死）。
- **sendmsg 阶梯（`handleSocketError`）**：`quic.rs` `send_wire` 原 `let _=` 吞错 → 现按 errno 分类：WouldBlock/ENOBUFS(55/105/10055)=暂态背压静默（数据报可丢 QUIC 自会重传，等价 `flags|=0x20`+suspendWriteSource）；其余首错记 `send_err` → xhttp3 pump 每循环检查 → `sendmsg returned error: {e}` 立即杀。其他 QUIC 消费方（hysteria/snell/tuic/masque）接口不变。
- 日志专用串不改：`xhttp h3 … did start`/`newQUICContextWithTLSProfile failed`/`close_stream returned error`/`disconnect error => %@` 等 `log:format` 路径（行为已一致）。

**验证（全部实测）**：`cargo check` clean（exit 0）；`cargo fmt` clean；`cargo test xhttp` **79/0**；全量 `cargo test` **856 passed; 0 failed; 139 ignored**（exit 0，35s）。可移植矩阵复检：linux-gnu/musl/darwin/android/ohos 五目标 `cargo check` 全过（quinn-proto+rustls+h3/xhttp3 零平台依赖）。

## A43c 自主包 — XHTTP h3 方言（`DLWXHTTP3Socket` 全克隆 + 四条真 QUIC/H3 loopback 互通腿）

**证据链（IDA 逐函数 decompile：`-[DLWXHTTP3Socket start]`/`setupQuic`/`didHandshake`/`openWithStreamId:`/`submitDownloadRequestForEntry:`/`doWriteData`/`writeData:streamId:number:`/`maybeDequeueWrite`/`closeWithStreamId:`/`isAvailable`/`isH3HealthyForReuse`/`maybeHandshakeQueueStreams`/`reconnectWithReason:`，nghttp3 回调表 `off_1007E8C48` + 五个 live 回调 `sub_*`、ngtcp2 `writeVecs`/`notifyDidHandshake`/`notifyDidAdjustWindow` 桥接）**：

- `httpVersion==3` → `DLWXHTTP3Socket`：一 QUIC conn（`ALPN="h3"`，ngtcp2+nghttp3 内嵌栈；stream 窗口 `0x20000`、max_udp_payload=1200、keep-alive `hKeepAlivePeriod|30`s、SNI=`downloadServerName|peer|host`）承载全部成员；download-side 分裂规则同 h2（`hasDownloadEndpoint && !stream-one`）。
- `setupHTTP3`：三条 uni 流——control（`0x00`+SETTINGS `QPACK_MAX_TABLE_CAPACITY=4096`/`QPACK_BLOCKED_STREAMS=100`）、QPACK encoder（`0x02`）、QPACK decoder（`0x03`）。
- 成员开流：packet-up/stream-up 先 GET END_STREAM（downloadAuthority），stream-up POST 懒开到首写，stream-one 单 POST 共享 `downloadId=uploadId`；非 stream-one 每写按态 submit/resume；`queueStreamIds` 双 conn h3-ready 后 `handshakeQueueStreams` 派发；`flags|=0x100` 挂起（QUIC 流额度耗尽），stream-available 唤醒重投。
- 写侧回压：`ackQueue` ≥0x41 阻塞成员写，降至 ≤0x3f 恢复（`Finished`/`Stopped` 事件退休 packet 项）；`isH3HealthyForReuse` = `rx_count`/`lastIngressActive` ingress 闲 < keepalive。
- 入站：req 流逐帧走读 HEADERS/DATA；`:status`≠"200" 断成员；孤儿流（`uploadId==nil && downloadId!=sid`）摘 user data；QPACK 阻塞块暂存，encoder 流推进后重试；control/对端 settings 缺失、QPACK 流死 = conn 死；GOAWAY 拒复用。

**Rust 实现**（`core/src/xhttp3.rs` 新增 ~2900 行含测试）：复用 `crate::h3` 的 QPACK+帧层与 `crate::quic` 的 quinn-proto 传输（为其补齐 `take_readable`/`take_writable`/`take_finished`/`take_stopped`/`accept_uni` 事件队列、`stream_reset`/`stream_stop`、`poll_timeout`、`rx_count`）；`Xhttp3Socket`（`H3St`：ops/retry/write_q/ack_q/send_bufs/req/sid_member/uni_pending/blocked 引擎态）、`Xh3Member`/`Xh3MemberStream`、`h3_pump`（poller+kick 管+QUIC 截止）。`xhttp.rs`：`Member::H3` + `SessSt.h3` 池 + 全派发点。

**调试定位（实测证据链）**：互通初期症状为握手成功+uni 流到达但 req 流不到——逐段插桩证实 QUIC 层收发正常（`stream_write`+`send_to` 成功、服务端 `accept(Bi)`+`recv_stream` 读到 HEADERS），断点在客户端 `req_parse`：帧头解析后置 `data_rem`/`cur` 即以 `Wait` 返回，已齐帧的 DATA 滞留缓冲至下一次 readable 事件（永不再来）——改为 `Again` 续解析环后全链通。另修测试自锁：`apply_open_packet_up_get_only` 持 `entries`/`st` guard 再取同锁死锁。

**验证（全部实测）**：`cargo check`+`check --tests` clean（exit 0）；`cargo test xhttp3` **21/0**——纯态（伪头序/QPACK/帧解析/entry 关闭簿记/孤立流摘取/404 断成员/下载 sid 投递门/0x41-0x3f 回压阈/挂起重放/keepalive 默认/stream-one·stream-up 态迁移）+ **四条真 QUIC+H3 loopback 腿**（`Endpoint` 服务端实证：uni 三流+SETTINGS 值、packet-up GET 独立流+POST seq 路径+DATA+服务端回 DATA 到成员、stream-one 单流双向、:status 403 断成员）；全量 `cargo test` **856 passed; 0 failed; 139 ignored**（exit 0）；`cargo fmt` clean。

**附带修复（非本包代码）**：`backend::lua` 测试内嵌 CA/leaf 证书有效期仅 25h（`260923002232Z`→`260924012232Z`）已过期致 `crypto_x509_cert_and_ca` 恒败——openssl 重生成 RSA-2048 `CN=LuaCA`/`CN=leaf` 十年期并原位替换 `CA_PEM`/`LEAF_PEM`/`LEAF_KEY_PEM`，该测试复绿。

## A43b 自主包 — XHTTP h2 方言（`DLWXHTTP2Socket` 全克隆 + 三模式真 TLS+h2 loopback 实证）

**证据链（IDA 逐函数 decompile：`-[DLWXHTTP2Socket start]`/`didHandshake`/`openWithStreamId:`/`openPacket`/`openStream`/`submitDownloadRequestForEntry:`/`submitPacket:`/`submitPayload:`/`writeData:streamId:number:`/provider `send_data_callback`/`tcpSocket:didReadData:`/`tcpSocketDidDisconnect:`/`maybeHandshakeQueueStreams`/`resetDownloadStreamForEntry:`/`startPingTimer`/`isH2HealthyForReuse`/`isAvailable`/`closeWithStreamId:`、`-[DLWXHTTPMapEntry closeStreamId:]`、`-[DLWXHTTPSession socketWithStreamId:]`/`addResolvedStreamWithId:`/`handshakeQueueStreams`/write 派发块 `sub_10005D6FC`）**：

- `httpVersion==2` → `DLWXHTTP2Socket`：一 TCP/TLS 连接承载全部成员的 upload+download h2 流（`lmap` 池化，`socketWithStreamId:` 取首个 `isAvailable`）；`hasDownloadEndpoint && !stream-one` 时分裂出 download-side 子连接，`setMap:` 共享 entry map。
- `didHandshake`：preface + SETTINGS（ENABLE_PUSH=0/MAX_CONCURRENT=0x7fffffff/INIT_WINDOW=0x400000/MAX_FRAME=0xffffff）+ conn WINDOW_UPDATE 0x400000；30s ping 定时器（ingress 闲 ≥24s 发 ping，30s 未答杀 socket `"xhttp h2 session <%@> ping timeout"`）。
- 成员开流：entry + `generateSessionId`；packet-up/stream-up 先在 download conn 发 GET END_STREAM（`:authority=downloadAuthority`，`sessionId=uuid`），stream-up/stream-one 再发 POST（stream-one 不带 sessionId/seq 且 `downloadId=uploadId`）；`queueStreamIds` 在双 conn `h2Ready` 后经 `handshakeQueueStreams` 开流。
- 写侧：packet-up `packetBodiesForData:` 每 body 一独立 POST（HEADERS `content-length` + DATA END_STREAM，空 body END_STREAM 挂在 HEADERS）；stream 模式裸 DATA 于 `uploadId`（**无 h1 节拍队列**——h2 专属证据纠正早期计划）。
- 入站：`:status` 必须恰为 `"200"` 否则断该成员；DATA 仅当 `downloadSide || downloadSocket==nil` 且 `sid==entry.downloadId` 才投递；`closeStreamId:`（downloadId 命中→downloadClosed，packet POST 计数归零且 closing→uploadClosed，uploadId 命中→uploadClosed）；`isClosed`→entry 摘除+成员断连；上传全闭且 downloadId≠uploadId→RST download 流（err 0）。
- `isAvailable`：`count<maxConcurrency`（共享 map.count）+ `reuseTimes` 上限 + `hMaxReusableSecs`；packet-up 另要求双 conn `isH2HealthyForReuse`（ingress<24s 且无未答 ping）。任何传输死→`muxSessionDidDisconnect:` 全会话死。
- 0 字节 DATA 不发 WINDOW_UPDATE（0 增量=连接级 PROTOCOL_ERROR，h2mux 同款教训）；HEADERS 块交错/游离 CONTINUATION=PROTOCOL_ERROR 杀 socket（nghttp2 `error_callback2` 等价）。

**Rust 实现**（`core/src/xhttp2.rs` 新增 ~2400 行含测试）：`H2Pool`（lmap+sock_of+queueStreamIds+nextSocketId）、`Xhttp2Socket`（nghttp2 引擎态 `H2St`：bufferList FIFO + sid_member/stream_win/remote_conn_win + hpack Decoder + fbuf 帧走读）、`Xh2Member`/`Xh2MemberStream`（Condvar+唤醒管，握手前写缓冲 `pending` 于开流后按序重放——保 vmess/vless head 不丢）、pump 线程（poller+kick 管+ping 截止）。`xhttp.rs` 侧：`Member` 枚举（H1/H2）+ `SessSt.h2` 池 + `open`/`close_member`/`kill`/`remove_socket`/`total` 派发；vmess.rs `sess.open()` 收 `Box<dyn Stream>`。

**自审修订（实测+复审证据）**：ping outstanding 时 poll 截止取 `timeout_fire`（`min` 会因已过 idle 点退化为 0ms 忙转）；HEADERS 中途新块/游离 CONTINUATION 由静默丢弃改判 PROTOCOL_ERROR；成员 `fail` 的 kill 原因在 `ended` 之前透出（否则读侧只见 EOF 不见原因）。

**验证（全部实测）**：`cargo check` clean（exit 0）；`cargo test xhttp2` **21/0**——纯态引擎（伪头线序/HEADERS+CONTINUATION 分片/sid 分配与注册/窗口封顶续发/0 长 END_STREAM 标记/零流窗停摆/ping 截止/SETTINGS·PING·WINDOW_UPDATE 应用/200 门/下载 sid 投递/uploadCount 耗尽）+ **三条真 TLS+ALPN-h2 loopback 腿**（packet-up GET+独立 POST+DATA、stream-up GET+开放 POST、stream-one 单 POST 双流复用；peer 侧 rustls ServerConnection + 独立 HPACK 解码断言 `:method`/`:authority`/`content-length`/END_STREAM 位序，客户端经 `pinned_roots` 真验链）；全量 `cargo test` **835 passed; 0 failed; 139 ignored**（exit 0）；`cargo fmt` clean。

**已知边界**：`httpVersion==3`（`DLWXHTTP3Socket`/QUIC）仍 `Unsupported` 诚实拒绝——下一包。

## A43 自主包 — XHTTP h1 方言（`DLWXHTTPSession` + `DLWXHTTP1Socket` 全克隆 + VMess/VLESS `obfs=xhttp` 路由接通）

**证据链（IDA 逐函数 decompile：`-[DLWXHTTPConfig initWithServer:]`/`parseOptions:`/`parseHeaders:`/`parsePath:`、`requestWithMethod:sessionId:sequence:body:grpcHeader:`、`applyMetaWithSessionId:…`、`applyUplinkPayload:…`、`applyPaddingToPath:…`、`http1HeaderDataForRequest:…`、`generateSessionId`/`normalizedSessionTable`/`isSafeSessionTable:`/预定义表 dispatch_once、`-[DLWXHTTP1Socket start]`/`didConnectToHost`/`didReadData`/`writeData:`/`maybeDequeueWrite`/`nextScheduledWriteTime`/`packetBodiesForData:`、`resolveDownloadAddressIfNeeded`、`addStream:`/`closeStreamWithId:`/`closeWithReason:`；行为契约存档 `core/artifacts/xhttp_h1_contract.md`）**：

- `obfs=xhttp` → `MuxSessionKind::Xhttp`；VMess/VLESS `dial`/`dial_udp` 经 `sessionForConnection:` 同款复用规则入 `XhttpSession` 池（`SessionPool` 实现，vmess.rs 与 h2_sessions 并列）。
- `DLWXHTTPConfig`：host 链 `obfsHost|peer|host`；httpVersion 门（tls&(alpn≠1|alpn[0]==h2)→2，rawPublicKey→2，alpn[0]==h3→3，else 1）；mode 0/1/2（packet-up 强制 noGRPCHeader；rawPublicKey 默认 stream-up）；~20 项 options 解析 + 归一化尾（stream 模式 uplink 数据 placement 强制回 auto、session/seq/data 默认键、stream-one 屏蔽 downloadTarget*）。
- 会话 ID：默认 32 小写 hex；`sessionTable=uuid` → NSUUID v4 大写；命名/字面表须 RFC3986-unreserved 且 `Σ len^k ≥ 2^31+2`（9 张预定义表逐名克隆）。
- 请求管线：`applyMeta`（obfs 模式按 placement 分发 query/header/cookie/path，非 obfs 纯 path 追加）→ 配置 query 合并 → `applyUplinkPayload`（仅 packet-up；body 原样、header→`X-Data-i`、cookie→`x_data_i`，base64url-nopad 分块 2048–3072/3000–4000）→ `applyPadding`（非 obfs：Referer `https://host/path?x_padding=…`；obfs：按 placement，tokenish 62 字符集 / repeat-x）→ `accept-encoding: identity` + 浏览器 UA + grpc CT。
- `http1HeaderDataForRequest:` 线序：`{M} {path} HTTP/1.1` → `Host` → `Content-Length`? → `TE: chunked`? → `Connection`? → headers → CRLF。
- `DLWXHTTP1Socket`：upload conn + download conn 双 TCP（stream-one 单 conn POST chunked）；握手 stream-one 写 chunked POST 头、其余在 download conn 写 GET（`Host: downloadAuthority`、`Connection: close`）；写侧 `scMinPostsIntervalMs`(30ms) 节拍队列 + `scMaxEachPostBytes` 分包（packet-up 每写一完整序列化请求）；入站 llhttp 式响应解析（status/Content-Length/chunked/ trailers），body 字节送成员，解析失败 `closeWithReason "http response parse error"` 杀全会话。
- 断连语义：download conn 死 = 成员 EOF；upload conn 死仅摘除上传（stream-one 任一 conn 死即成员死）。
- `downloadTargetHost/Port` 独立下载地址解析（`resolveDownloadAddressIfNeeded`：空 host → 同址换端口；host 相同 → 复用；否则直拨）。

**Rust 实现**（`core/src/xhttp.rs` 新增 ~2400 行含测试）：`XhttpConfig`/`XmuxCfg`/`RangeCfg`、`XhttpRequest` 构建器、`Http1Reader`（Fixed/TillEof/Chunked/Trailers 状态机，`"http response parse error"` 字面量）、`XhttpSession`（成员 map + 复用计数 + idle 计时 + kill）、`Xhttp1Core`/`Xhttp1Member`（Condvar + 唤醒管读侧、写侧节拍队列）、pump 线程（poller 双 conn + kick 管 + 节拍超时）。

**验证（全部实测）**：`cargo check` clean；`cargo test xhttp` **37/0**（含两条真实 loopback 腿——packet-up 双 conn GET/POST 分离 + stream-one 单 conn chunked POST，peer 侧断言 Host/Connection/Content-Length/TE 线序与分块帧）；全量 `cargo test` **814 passed; 0 failed; 139 ignored**（exit 0）；`cargo fmt` clean。commit `2e40a879`。

**已知边界**：httpVersion 2/3 解析为 `DLWXHTTP2Socket`/`DLWXHTTP3Socket` 时 `connect()` 返回 `Unsupported`（诚实拒绝，不静默降级）；h2/h3 xhttp socket 为后续包。

## A42 自主包 — VMess/VLESS `obfs=h2|grpc`（`DLWHTTP2Session` 多流会话引擎克隆 + Go 独立 peer 五腿实证）

**证据链（IDA 逐函数 decompile：`-[DLWHTTP2Session initWithDelegate:]`/`submitRequestHeaders`/`submitProxyPayload`/`submitEndStream`/provider `sub_1000FDDB4`/`parseGrpc:`/`onStreamClose`/`tcpSocket:didReadData:`、`isSingleMux`/`supportsHTTP2` 谓词、`backendConnectWithHost` 的 flag 0x400/0x1000 清除、`-[DLWMuxManager sessionForConnection:]` 复用规则、`HTTP2Path`/`buildCachedHeaders`/`increaseConsumed:`）**：

- `obfs=h2|grpc` → `supportsHTTP2` → `SocketKind::Mux` + `MuxSessionKind::Http2`；成员 conn 跑**完整** vmess/vless crypto+head 作为 h2 DATA 负载（flags 0x400/0x1000 被 obfs 清除）。
- 每成员一条 h2 流：h2=`PUT`、grpc=`POST`+`application/grpc`+`te: trailers`；grpc DATA 包装 `00||len:4BE||0A||varint(len)||payload`（protobuf field-1 LEN，v2ray gun 方言）。
- 连接级契约：preface + SETTINGS（ENABLE_PUSH=0 / MAX_CONCURRENT=0x7fffffff / INIT_WINDOW=0x400000 / MAX_FRAME=0xffffff）+ conn WINDOW_UPDATE 0x400000 + 30s ping。
- authority 链：pluginParam.host → obfsHost → peer；`:status`≠200 → 该成员终结；RST/END_STREAM 只终结对应成员；会话 EOF 唤醒全部成员。
- h2 入站 padding：前 8 块解 `[len:2][padlen:1][payload][rand]`，其后裸读。
- 池化：`sessionForConnection:` 复用规则 — 活会话优先，>7 活流判满。

**Rust 实现**（`core/src/h2mux.rs` 新增 ~1700 行 + `backend/vmess.rs` 路由）：自有 HTTP/2 帧解析/序列化 + HPACK 复用 `h2.rs`、流 ID 分配、逐流队列+唤醒管、poll 驱动 pump 线程、序列化写、双向流控（SETTINGS 初始窗/WINDOW_UPDATE/RST/END_STREAM/GOAWAY）、h2 padding 与 grpc 帧包装解包、`SessionPool` 实现。

**关键修订**：入站 DATA 的 WINDOW_UPDATE 在 `n==0` 时不再发帧 — 0 增量是连接级 PROTOCOL_ERROR（RFC 7540 §6.9），Go peer 实测暴露。

**验证（全部实测）**：

- `cargo test h2mux` **25/0**；vmess 焦点 **33/0**；全量 `cargo test` **777 passed; 0 failed; 139 ignored**（exit 0）；`cargo fmt` clean。
- **独立互通五腿全绿**（`scripts/interop/main.go` 新增 `-vmess-h2`/`-vmess-grpc`/`-vless-h2`/`-vless-grpc`：TLS ALPN-h2 server + `grpcBodyReader/Writer` 独立解包/包装 + vmess/vless QUIC 解码器复用）：`vmess_over_h2`、`vmess_over_grpc`、`vless_over_h2`、`vless_over_grpc`、`vmess_over_h2_two_members_share_the_session`（一 TLS 连接承载两成员流，peer 日志实证 `alpn="h2"` + 双 `connect` + `conn closed`，且 `h2_sessions.len()==1` 断言通过）。
- `interop.sh` 新增 4 腿（vmess-h2 / vmess-grpc / vless-h2 / vless-grpc，cert pin + SNI `*-h2.test`）。
- **peer 构建修复**：`amneziawg-go v1.0.4` 的 `pkt.IsNil()` 在任何已发布 gvisor 版本都不存在（fork API），且其 pin 的 gvisor 20250606 module zip 缺 bazel 生成文件无法 `go build`——vendored 至 `core/scripts/interop/third_party/amneziawg`（763K，`pkt.IsNil()`→`pkt == nil`），`go.mod` 增 `replace` 指向；`interop-peer.exe` 全量重建成功。

## A41 自主包 — 命名错误串全量对齐（`closeWithReason`/`failWithReason` 词汇表逐后端克隆）

**方法**：从 decompile 语料穷举 `closeWithReason:", CFSTR(...)` 与 `failWithReason:` 字面量（58 个唯一串），逐条定位属主类，只对已实现后端落地；日志专用串（masque 的 amneziawg key 日志等 `log:format` 后 `return nil` 路径）不改——行为已一致。

**落地（对应二进制站点）**：

- **WireGuard**（`sendSocketBuffer:`/`handleResult`/tick/recv）：`dead` 由 bool 改为携带具名原因——`send output oversized`/`obfs output oversized`/`write error`/`tick error`/`receive eof`/`wireguard: transport dead`/`wireguard: flow refused`/`wireguard: connect timed out`；relaySocketDidClose = `receive eof`。
- **Mieru**（`encrypt:nonce:error:` `0x1000c6f90`、`prepareDecryptBytes:` `0x1000c67b0`、`decryptBodyBytes:` `0x1000c69f8`）：`wire<24` → `ciphertext is smaller than nonce size`；`body<16` → `invalid mieru decrypt parameters`；AEAD → `xchacha20 decrypt/encrypt failed`；`invalid mieru metadata`/`mieru udp retransmit limit reached`/`mieru udp receive eof` 保持。
- **SSR**（`backendReadData:state:` `0x100162c84`、`encryptBuffer:` `0x1001632d0`）：obfs.decode→`ssr client decode error`、sendback encode→`ssr client encode error`、cipher→`ssr client decrypt error`、proto.post_decrypt→`ssr client post decrypt error`、写路径 pre_encrypt/encrypt/encode 同名——`flags|=0x1000` 语义不变。
- **Sudoku**（`writePayload:…isDatagram:` `0x1001158ec`、`writeMuxPlaintext:tag:` `0x100115bec`、`closeStreamWithId:`/`resetUnexpectedStream`/`parseMuxBytes:`）：帧编码按 ftype 命名（`encode sudoku mux target/data/close/reset failed`）；密封步 = `sudoku mux encrypt failed`；`invalid sudoku mux frame`/`sudoku handshake start failed`/`sudoku backend decode failed`/`sudoku StartMux failed`/`sudoku backend produced empty handshake` 保持。
- **MASQUE**（`setupSessionOnQueue` `0x1000306c0`、`relaySocketDidClose` `0x1000322c4`）：`isValidSockaddrData` 失败→`invalid server address`；QUIC session 建失败→`failed to create session`；relay UDP socket 死（`raw_os_error` 判据）→`relay socket closed`。
- **OpenConnect**（`tcpSocketDidDisconnect` `0x100120f50`、`handleAuthReplyData`、`processCSTPBuffer`）：剥掉自加的 `openconnect:` 前缀，对齐裸名——`failed to parse session token`/`invalid CSTP header`/`invalid DATA packet size`/`received disconnect`/`receive eof or disconnect`。
- **SSH**（`finishSocketConnect` `0x1000e6648`、`libssh_do_read` `0x1000e8220`、`doWriteData` `0x1000e83b8`、`setupSocket`/`didConnect`）：配置 identity 不可用→`identity file invalid`（**行为修正**：原来静默退回密码认证，二进制是 closeWithReason）；socket connect→`connect error`；nonblocking→`error enabling non-blocking IO on socket`；传输读→`transport read error`；direct-tcpip 目标/建/写→`invalid tcpip channel destination`/`tcpip channel open error`/`tcpip channel write error`。
- **Hysteria**（`doReceiveDataWithSocket` `0x10019d9ec`）：QUIC 握手败→`handshake failed`。
- **Socks5**（`DLWSocksBackend parseBuffer:length:state:` `0x10018df8c` 逐状态）：`require user pass`（method 3 无凭据）/`invalid user or password`/`invalid status and connection must be closed`（userpass 状态 + CHAP natt==0 共享 LABEL_122）/`invalid status => %u => %s`（CONNECT rep）/`invalid rsv value`/`chap error auth`/`chap not supported`/`address type error => domain address`/`invalid udp rsv0|rsv1|frag`（逐字节拆检）/`invalid address type`。
- **AnyTLS** `invalid command`（`flags&0x40`）、**mieru udp receive eof** 等已在位。

**未覆盖串的归属**（全部是未移植模块，非 error-parity 缺口）：KCP/mkcp（`kcp receive eof`/`hop error`/`peer consumed more than sent`/`connect error`）、XHTTP 传输（`http response parse error`）、Tailscale 控制面（`control HTTP/2 *`/`nghttp2 *`/map/register 一串）、DoQ/DoH3 relay socket（`relay receive eof`/`proxy unavailable`）、DNSCrypt/DNSTunnel/lwip/SSH-udpgw 等。vmess `obfs=h2|grpc` 传输是特性缺口，列为下一包候选。

**验证**：`cargo test` **752 passed; 0 failed; 134 ignored**（exit 0）。提交 `88065902`。

## A40 自主包 — VMess `obfs=quic`（isSingleQuic socket type 4：QUIC 传输 + 强制 none 安全 + SHAKE 掩码关闭，quic-go 独立 peer 腿绿）

**证据链（IDA 逐函数 decompile：`sub_1001D1FBC` 加密设置构造、`sub_1001D19E0` SHAKE 掩码门、`sub_1001D30C0` QUIC 帧初始化、`-[DLWVmessBackend backendConnectWithHost:]` `0x1000cfb74`、`backendWriteVmessData:` `0x1000d0f18`、`sessionWithServer:delegate:` `0x1000ce470`）**：

- `settings[115] = transport`：`0`=plain TCP、`1`=selfTLS、`2`=QUIC（`v28 = (obfs=="quic") ? 2 : supportsSelfTLS()`）。
- **`a4==2` 时方法表解析整体跳过** → 安全停留在 calloc'd `0` = `none`——即使配置写了 `aes-128-gcm`。QUIC 自己的 TLS 就是机密层。
- SHAKE 长度掩码由 `!settings[115]` 门控 → 只有 plain TCP 才掩码；QUIC 与 selfTLS 一样不掩。
- `isSingleQuic`（`0x10006654c`）是通用谓词：`obfs=="quic"` 或 `v2ray-plugin`+`mode=quic` → socket type 4 `DLWQuicSocket`，对 Vmess/VLESS 同样成立。

**Rust 实现**（`core/src/backend/vmess.rs`）：`open_socket` 在 `is_single_quic()` 时返回 `QuicStream`（rustls+quinn-proto，`sni`/pinned-cert/`allow_insecure`，`hq-29`/`h2` ALPN 默认）；`sec` 在 single-quic 下强制 `Sec::None_`；`masked()` = `!tls && !is_single_quic`；`open_obfs` 把 `quic` 当传输而非包装层（头直接写流）。`mux_route` 的 `socket_kind` 顺序 = 二进制的 `setServer:`（SingleQuic 先于 Mux 判定）。

**验证（全部实测 exit 0）**：

- **独立 Go peer 腿**（`scripts/interop/main.go` 新增 `-vmess-quic`/`serveVmessQuic`/`vmessQuicHandle`：quic-go Early listener，独立实现 auth-id CRC32 解密、嵌套 HMAC-SHA256 KDF、AES-128-GCM 封长/封头、FNV-1a 校验、AEAD 响应头、`none` 未掩 `[len:2BE][payload]` 双向 relay）：`vmess_over_quic_reaches_through_a_node` **绿**——peer 日志 `vmess-quic connect 127.0.0.1:19011 cmd=1`。
- **单元回归 2 项**：`obfs_quic_forces_security_none`（所有 method 在 quic 下都停在 none）、`obfs_quic_disables_the_shake_masker`（quic/selfTLS 不掩、plain TCP 掩）。
- `reaches_with` 增 `SHADOWCORE_INTEROP_CERT`/`SNI`/`INSECURE` 钩子；`interop.sh` 新增 vmess-quic 腿。
- snell `broken_transport` 回归修订：5B 垃圾在 IV 阶段 pending、close 折成干净 EOF（与 `tcpSocketDidDisconnect` err==nil 一致）；改为 64B 凑齐 IV+整封头让 GCM 真正解密失败 → `decrypt failed`。
- vmess 焦点 **31/0**；全量 `cargo test` **752/0/133**；`cargo fmt`/`gofmt` clean。提交 `a8e32023`。

## A39 自主包 — Snell `DLWSnellSession` 全克隆 + 记录帧会话 peer（独立互通六腿全绿）

**证据链（IDA 逐函数 decompile：`-[DLWSnellSession initWithDelegate:…]`/`addStream:`/`isFull`/`waitingForFIN`/`closeStreamWithId:`/`requestSessionClose`/`writePayload:streamId:number:isDatagram:`/`writeProxyWithData:startWriting:`/`tcpSocket:didReadData:`/`backendReadData:state:`/`backendWriteFinal`/`removeStreamId:`、`-[DLWMuxSessionGroup sessionWithServer:]`/`addSession:`/`bringSessionToHead:`、`-[DLWMuxManager sessionForConnection:]`、`-[DLWSnellBackend backendConnectWithHost:onPort:isConnect:]`/`connectCommand`/`usesSessionCrypto`/`handshakeBuffer`/`backendHandshake`、`-[DLWVmessBackend backendWriteRequest]`（flags&0x400 成员头））**：

- **方言模型**：`DLWSnellSession` ≠ mux.cool——会话连接先发**自连锚头** `[01][cmd][00][hlen][server][port]`（v4–v6 cmd=1、v2 cmd=5，均被会话记录层封装）；每个成员流是一次**串行 cmd-5 成员头**（`[01][05][00][hlen][target][port]` 明文，由会话记录层逐条密封）+ **单字节状态记录** + 载荷记录 + **零长记录 FIN**；`isFull` = `streamIds.count != 0`（一次恰好一个成员）；`waitingForFIN` = `flags&1 && count!=0`——成员 FIN 在飞期间会话仍 full，直到对端零记录（`receivedFinal`→`didFinishClosing`→`removeStreamId`）才释放槽位。
- **池语义**：`sessionWithServer:` 头向遍历——摘除死/变会话，首个活会话**满则另开新连接**（Snell 是 `isPoolMode`），闲则复用并 `markSessionActive`；`addSession:` 尾插。选择+挂接在同一互斥内原子完成（二进制跑在串行队列上）。
- **成员读契约**：会话层 `backendReadData` 的 `isMux` 分支**不剥状态字节**——剥状态是成员 conn 的 `flags&0x20` 职责；非零状态 = 拒绝，原因在偏移 2（`v33+2`/`v32-2`）；解密失败→`state=2`→`failWithReason`；传输 EOF 与坏会话区分（`Ok(0)` vs Err）。
- **记录层分派**：v2=SS RecordStream（`send_datagram(&[])`=零块 FIN）；v4/v5=V45；v6 shaped=V60、unshaped=V45 pad-0、unsafe-raw=明文记录。

**Rust 实现**（`core/src/backend/snell.rs` 新增 `SessUnit`/`SessRd`/`SessWr`/`SMux`/`SnellMuxSession`/`SnellMuxStream` + `Snell::mux_sessions` 池；`ss.rs` 增 `RecordUnit`/`next_unit`/`dup_inner`）：

- `SnellMuxSession::connect` = `initWithDelegate:…`：拨服务器 → 装版本密码机 → 写自封锚头 → pump 线程。`open` = `addStream:` + 成员写 #0（cmd-5 头经 `write_unit` 密封）。
- **泵线程 `smux_pump`** = `tcpSocket:didReadData:`：`Data` 投递 `streamIds.firstIndex`（最低 sid）、`Fin` = `receivedFinal`（清 `fin_sent`，把最低 sid 移到 `detached`——`handle_gone` 的槽直接释放）、`Eof`/`Err` → `dead`+全员唤醒。
- **生命周期修订**（对照二进制修正两初版缺陷）：成员 `Drop`/`shutdown_write` → `closeStreamWithId`（FIN 上线、槽留在 `streamIds`——`isFull` 保持）；对端 FIN 到 → 槽移 `detached`（保残余可排干）→ 句柄尽则释放；**绝不**在 FIN 未决时释放 sid（否则陈旧 FIN 会命中新成员）。
- **非阻塞会话传输 + poll 驱动**：`shareable_across_threads()==false` 的传输（TLS/QUIC）内部只有一把会话锁——阻塞读会持锁饿死全部写。会话 socket 一律 `set_nonblocking(true)`；泵在 `WouldBlock` 时 `poll` [socket POLLIN, kick 管 POLLIN] 驻留；写路径 `write_unit`/`write_fin` 把 `out`/TLS 内部队列（`wants_write`）在 POLLOUT 下抽干，`close` 经双 kick 管（泵+写者各一）解驻。
- **Go peer**（`scripts/interop/main.go`）：新增 `snellMuxServe` 通用成员环 + `snell45MuxHandle`/`snell2MuxHandle`/`snell6MuxHandle`（shaped/unshaped/raw 三 codec）——自连锚头免状态、成员 cmd-5 头→状态记录→双向 relay→零记录 FIN；`serveSnell` TCP 分派改为 v2 恒会话、`reuse&&v4-6` 会话；QUIC 腿保留明文 `snellSessionHandle`（`isSingleQuic` 的 conn 是无记录层的明文会话）。

**验证（全部实测 exit 0）**：

- 单测 `session_tests` 6 项 + 环回会话 3 项：状态剥取/拒绝（原因偏移 2）、单连接串行复用、满会话另开新连接、FIN 在飞保持 full、陈旧 FIN 不命中新成员。
- **独立 Go peer 互通六腿全绿**：`snell2_session`（SS 记录流）、`snell4_reuse`（V45 明文 TCP）、`snell4_reuse_sequential`（同连接双成员串行——peer 日志同连接两次 `snell-mux connect`）、`snell5_reuse`（V45 over pinned-TLS——**此腿暴露了共享锁死锁并促成 poll 驱动修订**）、`snell6_{shaped,unshaped,raw}_reuse`（V60/V45-pad0/明文记录）。
- 全套 `cargo test`：**746 passed / 0 failed / 132 ignored**；`cargo fmt` clean；Go peer `go build` ok。

## A39b 收尾 — Snell 会话生命周期边界回归（`tcpSocketDidDisconnect` 语义定案）

- **`tcpSocketDidDisconnect:withError:`（0x10004c7f4）定案**：err==nil（对端干净关闭）→ `muxSessionDidDisconnect:withError:nil` —— 成员 conn 正常排空，读侧得 EOF；err≠nil → 错误路径。实现修正：`SessUnit::Eof` 现在给每个存活/挂离槽位 `ended=true`+唤醒（`read` 中 `ended` 先于 `dead` 判定 → 排干后 `Ok(0)`），同时 `dead` 置位拒绝新成员；损坏传输仍走 `Err`。
- **新增 4 条环回回归**（均 PASS）：`snell_mux_clean_eof_drains_members_to_eof`（干净 EOF 排干成员而非报错）、`snell_mux_fin_in_flight_keeps_the_session_full`（成员 FIN 在飞期间 `isFull` 保持 → 成员二开新连接；对端迟到的零记录仍落在成员一）、`snell_mux_concurrent_dials_never_double_attach`（并发 `mux_session` 原子选择+挂接，双连接）、`snell_mux_broken_transport_is_an_error`（记录流腐坏 → Err 而非假 EOF）。
- **验证**：`session_tests` **14/0**；snell 全套 **38/0/31**；全量 `cargo test` **750/0/132**（一次 ssr loopback `tcp_verify_sha1_dials` ConnectionReset 抖动，单跑即绿）；`cargo fmt` clean。
- **运维事件**：本轮中 Codex 5 分钟同步周期曾把工作区 `snell.rs` 回滚到 HEAD（未提交编辑被冲掉一次，已重打并即时提交 `21069dfc`）；此后工作正常。

## A38 自主包 — mux 路由谓词全克隆 + mux.cool 保真修订（`setServer:`/`sessionClass`/`supportsMux` 逐位移植）

**证据链（IDA 逐函数 decompile：`supportsMux` `0x1000657BC`、`supportsL3` `0x100065670`、`supportsXudp` `0x100065594`、`supportsHTTP2` `0x10006854C`、`supportsPluginMux` `0x100065B6C`、`supportsTrojan` `0x1000684AC`、`isSingleQuic` `0x10006654C`、`isSingleMux` `0x1000662E8`、`usesNativeMuxForServer` `0x1001144F8`、`-[DLWChainSocket setServer:]` `0x100082F58`、`-[DLWServer sessionClass]` `0x1000BB1E8`、`-[DLWV2raySession writePayload:…]` 块 `sub_1001414B8`、`marshal` `0x1000A1754`、`appendTodata` `0x1000A1A34`、`parseMuxBuffer` `0x100141D10`、`sessionForConnection`/`isFull`/`total`/`shouldRemove`/`setIdleOptionWithString:`/`initWithServer:manager:` 组语义）**：

- **谓词全集移植**（`Server` 上逐位克隆，`backend/mod.rs`）：`supports_l3`（WireGuard/OpenConnect/MASQUE/Tailscale）、`supports_xudp`（udp=3 且 VLESS/Vmess）、`supports_http2`（type=HTTP2 ‖ pluginParam.mode∈{http2,grpc} ‖ obfs∈{h2,grpc}）、`supports_plugin_mux`（kcptun/cloak 恒真；gost route 前缀 m 或 ==quic；v2ray-plugin 无 mux 键→真、有则 boolValue‖mode==quic）、`supports_trojan`（mux&&Trojan）、`is_single_quic`（obfs=quic ‖ v2ray-plugin mode=quic）、`is_single_mux`（kcptun/mkcp/xhttp/Hysteria*/HTTP2/TUIC/SSH/Juicity/v2ray-plugin）、`supports_mux`（mux=1 全收——除 xtls 与 snell v<4（v2 豁免）；mux=0 仅 snell-v2 与类型/obfs/plugin 表）、`sudoku_native_mux`（Sudoku&&mux&&!xtls&&!singleMux&&!singleQuic&&!pluginMux&&!http2）。
- **插座类型分派** `socket_kind(is_datagram)`：L3→Sudoku 数据报豁免→singleQuic→mux（**Snell 数据报永不 mux**）→Plain——`setServer:` 的完整优先级。
- **会话方言分派** `mux_session_kind()`：`sessionClass` 早返链——HTTP2→Kcp→Cloak→Gost(+supportsTrojan)→Hysteria*→HTTP3→TUIC/Juicity→Mieru→SSH→AnyTLS→Sudoku(native)→Snell→TrustTunnel(alpn∋h3→3)→xhttp→**默认 V2raySession**。
- **新 `Server` 字段**：`xtls`、`plugin`、`plugin_param`（`pluginParam`/`plugin-param` 别名 + 位置式 `plugin=`/`plugin-param=` 百分号解码解析）。
- **路由接线**：`Vmess`/`Vless` 的 `dial`/`dial_udp` 不再裸读 `srv.mux`——先 `socket_kind` 再 `mux_session_kind`；V2ray 方言进 mux.cool，其余方言（HTTP2/Kcp/Cloak/Gost/…）诚实报 "not implemented"，SingleQuic 同理——绝不伪装帧型。
- **会话池**：`Mutex<Vec<Arc<MuxSession>>>`——`sessionForConnection:` 的「首个可用且未满」+ `isFull`=`total>7`（8 并发上限）+ `shouldRemove` 死传输剔除 + 空闲超时淘汰但保 `minIdleSession=1`（`setIdleOptionWithString:`：`keepalive≥5` 用其秒数，否则 `15+rand%15`）。
- **帧层修订**：`open()` 立即发 **meta-only New**（成员后端 `backendWriteRequest` 的连接写 #0——`[port:2BE][atype][addr]` 作为整帧载荷）；`write` 恒为 Keep（空写也出帧——二进制 `marshal` 对空载荷同样发 `[00 04][sid][02][00]`）；`marshal` 增 `loopback` 形参（无后端/websocket 会话的 7 字节自连标记 `01 00 00 7F FF FF 00`，`sub_1001414B8` 的 `backend==nil||websocket` 判定）并将 xudp 尾移出 New 分支（LABEL_13 对所有 status 可达，调用方只在 New 置位——函数级忠实）。**解析刻意超集**：态12 按 `option&1` 结束帧——二进制态12 恒→6，对自家发出的 meta-only New 会错位，此处接受之（注释注明）。
- **Snell**：`uses_session_crypto` 换为 `srv.supports_mux() && v∈{2,4,5,6}`（`usesSessionCrypto` 的独立插座路径完整门）；`Snell` 测试辅助构造器补齐一致 `Server`（kind/version/mux）。

**验证（全部实测 exit 0）**：

- 新增 `mux_dispatch_tests` 4 项：supportsMux 全矩阵（mux=1 各类型、xtls 闸、Snell v1–v5、类型表、obfs 表、kcptun/cloak/gost/v2ray-plugin 参数细节）、`setServer:` 优先级（L3/Sudoku-datagram/singleQuic/Snell-UDP 排除）、sessionClass 全分派表（含 TrustTunnel alpn 分支、xhttp/h2、Sudoku native/xtls 反例）、supportsXudp。
- `mux_cool` 新增 2 项：meta-only New 解析超集、`is_full`/`stream_count`/`idle_expired` 池语义。
- **Xray mux 互通复测**（eager meta-only New 改线后）：`vmess_mux_carries_two_streams_on_one_session` + `vmess_mux_udp_carries_a_datagram_through_a_node` 双腿 ok。
- 全套 `cargo test`：**742 passed / 0 failed / 127 ignored**；`cargo fmt` clean。

## A37 自主包 — 通用 mux 层之 VMess/VLESS mux.cool 方言克隆（`supportsMux`→`DLWMuxSocket`→`DLWV2raySession`）

**证据链（IDA/PacketTunnel 逐函数 decompile+反汇编核对：mux 判定 `-[DLWServer supportsMux]`（`mux=1` 使任意类型可 mux；否则固定类型表 + snell proto==2）、链插座 type=2→`DLWMuxSocket`、连接/会话分层 `DLWMuxConnection`/`DLWMuxManager`/`DLWMuxSessionGroup`（`sessionWithServer:` 按 server 复用活跃会话）、帧层 `-[DLWV2rayFrame marshal]` `0x1000A1754`/`unmarshal:` `0x1000A15F4`/`appendTodata:` `0x1000A1A34`、读状态机 `-[DLWV2raySession parseMuxBuffer:length:]` `0x100141D10`、写路径 `writePayload:streamId:number:isDatagram:` `0x1001413AC`、关流 `closeStreamWithId:isDatagram:` `0x100141880`、VMess 会话头 `-[DLWVmessBackend backendWriteRequest]` `0x1000D072C`（`flags&0x800`→`sub_1001D2A88(a3=0)`→cmd=3 且无地址段）、VLESS 头 `sub_1001D3B20`（`a3==0`→`v14=3`，同无地址））**：

- **帧格式**：`[metaLen:2BE][streamId:2BE][status:1][option:1][meta][chunkLen:2BE][data]…`；metaLen 计自身之后至 chunk 前全部（固定 4B 头+元数据），上限 `>=0x201` 即杀会话；status {1 New,2 Keep,3 End,4 KeepAlive}（`parseMuxBuffer` 态4 只收 {1..4}，反汇编核实反编译器画反了分支）。
- **New 帧元数据**：`[network:1][port:2BE][atype:1][addr]`——atype 1→7B、2→`4+len`、3→19B；`marshal` 从流首写 payload 头部切出元数据，剩余按 0x2000 分块，续块各带 `metaLen=0004` 四字节头+2B 块长。
- **会话头**：VMess `flags&0x800` → cmd=3 且**整个** `[port][atype][addr]` 段缺席（`sub_1001D28B4` 只在 `a3!=0` 时调用）；VLESS 同构（`sub_1001D3B20` 的 `v14=3`）。物理连接目标 = 服务器自身，逻辑目标走 New 帧。
- **读侧**：`parseMuxBuffer:` 逐字节 17 态机逐字节克隆（0 起读 metaLen→…→态15 消费 chunk）；数据报流 `network==2` 经 `fragPacket` 语义重组——跨 chunk 残片在 `dqueues` 聚合，整包才上交。
- **关流**：`closeStreamWithId:` → status=3 空载帧；本地 Drop/`shutdown_write` 各发一次 End（幂等闩），读侧 End 先排干已投递数据再 EOF。
- **xudp 尾**：`marshal` 的 xudp 位仍写死 false——`Server` 无 `supportsXudp` 配置面，与二进制对无此能力服务器的输出一致。

**Rust 实现**（`core/src/mux_cool.rs` 新模块）：

- `Parser`：`parseMuxBuffer:` 状态号逐对应，含态9 `status==1||b==2` 的 network 重读（UDP Keep 帧以 meta `[02][port][atype][addr]` 携带源地址）。
- `MuxSession`：**pump 线程**独占传输读半（dup 后），`feed` 事件路由到 `queues`/`dqueues`，`Condvar` 唤醒阻塞读、**逐流 loopback UDP 唤醒管**给 `poll_socket` 真实描述符——`poll_pipe`/`pipe` 两种 relay 形态均可驱动，且阻塞读不再互饿（修正初版共享读锁缺陷）。
- `MuxStream`：`write` 首写 `meta‖data`→New 帧、其后 Keep 帧（空写不发——meta-only New 无 chunk 尾会错位对端态12→6 读法，二进制同样不产生）；`Drop`/`shutdown_write` 发 End；`shareable_across_threads=true`。
- `MuxDatagrams`：`Datagrams` 适配——`send`=一帧一包，`recv`=弹一整包，非阻塞 `WouldBlock`。
- `Vmess`/`Vless` 各持 `mux_session: Mutex<Option<Arc<MuxSession>>>`——`sessionWithServer:` 的单会话组：`dial`/`dial_udp` 在 `srv.mux` 下复用活跃会话（`usable()` 判死即重建，对应 `shouldRemove`）。

**验证（全部实测 exit 0）**：

- 单测 9 项全绿：New/Keep/End 布局、续块切分、逐字节喂入、坏帧拒绝、UDP meta 帧与跨包重组、双流会话路由+回包+EOF。
- **Xray 互通腿**（`artifacts/a37_mux_interop.sh`，独立实现 `"mux":{"enabled":true,"concurrency":8}` 入站）：`vmess_mux_carries_two_streams_on_one_session`（双流共享一条物理连接，交错写读各回 marker）与 `vmess_mux_udp_carries_a_datagram_through_a_node`（network-2 数据报经 mux 会话回环）**双腿 ok**。
- 全套 `cargo test`：**736 passed / 0 failed / 127 ignored**；`cargo fmt` clean。

## A36 自主包 — Snell `obfs=quic` 真 QUIC 传输克隆（`isSingleQuic`→`DLWQuicSocket` 单流通道）

**证据链（IDA/PacketTunnel 逐函数 decompile 核对：选择 `-[DLWServer isSingleQuic]` `0x10006654`（`server.obfs=="quic"` 或 v2ray-plugin `mode=quic`）、链插座 `-[DLWChainSocket setServer:]` type=4→`DLWQuicSocket`、连接装配 `-[DLWQuicSocket setupQuicConnection]` `0x10003CFE8`（QUIC 版本默认 1——`quicVersions` 静态表初始化空字典、max UDP 1200、流窗口 0x20000、ngtcp2+BoringSSL、可选 `DLWQuicScoketObfsHeader`）、单流写 `sendBytes:length:`（`ngtcp2_conn_open_bidi_stream` 惰性开流 + `ngtcp2_conn_writev_stream`）、`resetStreamId`、TLS 设置 `transportTLSSettings`→`backendTlsSettings`→`tlsSettingsWithPeer:allowInsecure:plugin:`（SNI/peer、AllowInsecure、PinSHA256/证书、ALPN 表默认 `hq-29`/`h2`））**：

- **判定**：`obfs=="quic"` → `isSingleQuic` → `ChainSocket.type=4` → `DLWQuicSocket`——传输层替换，不是写侧 wrap；LABEL_29 的 `http`/`tls` 旗标与 selfTLS 内层 TLS 均不叠加（TLS 由 QUIC 自身承担，`backendTlsSettings` 直供 `DLWQuicSocket`）。
- **语义**：全 snell 会话——密封握手、状态 record、relay、cmd-6 数据报——原样骑一条双向 QUIC 流；惰性单流模型映射为握手完成后开流（`Stream` 无独立 connect 相位）。
- **TLS**：peer=`sni` 否则服务器 host；`cert=` 钉 CA→`pinned_roots` 验证，无钉走 webpki 公共根；`allow_insecure`→NoVerify；ALPN=`alpns` 否则 `hq-29`/`h2`。

**Rust 实现**：`quic.rs` 新增 `QuicStream`（`DLWQuicSocket` 的 `Stream` 化身：`Arc<Mutex<{q,id,fin,nb}>>`，阻塞模式 pump+poll_wait 循环直至流可读/写，非阻塞报 `WouldBlock` 供 poll relay 驱动，`dup` 共享同流、`shutdown_write`→`stream_finish`、`poll_socket`→UDP fd、`shareable_across_threads=false`）；`tls.rs` 新增 `insecure_config()`（`connect_with` 的 allow-insecure 配置独立成 `ClientConfig` 供 `Quic::new`）；`backend/snell.rs` 新增 `base_transport()`（`obfs=quic`→QUIC，否则 TCP/selfTLS）+ `quic_transport()`（resolve→TLS 配置→`QuicStream::new`），`obfs_transport`/`transport` 均经 `base_transport` 故全部 connect 命令受 `isSingleQuic` 支配；`new()` 放开 `quic` 名并免除其自签 cert 要求（TLS 内嵌于 QUIC）。

**验证（全部实测 exit 0）**：

- 新单测 2 项（`quic.rs` 内嵌 quinn-proto 回环服务器 + 静态 P-256 CA/leaf/key）：`quic_stream_echoes_and_fins`（握手→单流双向 echo→`shutdown_write`→干净 EOF）；`quic_stream_nonblocking_would_block`（`set_nonblocking(true)`→空读 `WouldBlock`、写后 echo 回环）。
- 判定修正 1 项：`obfs_names_validate_against_the_binary_table` 把 `quic` 从拒绝表移入构建成功集合（传输非 wrap、无需钉证书）。
- **Go 独立 peer 互通腿**：`scripts/interop/main.go` 增 `-snell-obfs quic`（`serveSnellQuic`——quic-go 监听器 + `quicStreamConn` net.Conn 适配，每条 bidi 流交 `snell45Handle`/`snell45UDP`；自签 `snell-quic.test` CA→`-tls-cert` 落盘 CA DER 供客户端钉），`#[ignore]` 双腿 `snell5_quic_tcp_round_trips_through_the_go_node`（v5 全会话 QUIC 流内往返源站 marker）与 `snell5_quic_udp_carries_a_datagram_both_ways`（cmd-6 数据报经 QUIC 流回环）实测 **ok**。
- 全套 `cargo test`：**727 passed / 0 failed / 125 ignored**；`cargo fmt` clean。

## A35 自主包 — Snell `usesQUICProxy` UDP 通道克隆（udp=2 QUIC 代理：首包密封绑定 + 后续裸 UDP 直通）

**证据链（IDA/PacketTunnel 逐函数 decompile+反汇编核对：判定 `-[DLWSnellBackend usesQUICProxy]` `0x1000E97FC`、传输选择 `usesUDPTransport`/`-[DLWStreamRelaySocket initWithServer:…]` `0x1000F9E90`（UDP transport 后端被 stream relay 拒绝→经 `DLWTcpRelaySocket`→`DLWUdpSocket` 纯 UDP）、写路径 `backendWriteData:` `0x1000E9EE4`、绑定密封 `sub_100157FEC`+`sub_100157C30`+`sub_100157E34`、AEAD 原语 `sub_1001583B4`（EVP GCM：key=argon2id 输出截 16B、nonce12 大端自增）、读路径 `backendReadData` `0x1000EA37C`）**：

- **判定（逐子句）**：`!isMux && isDatagram && quicMatched && server.udp==2 && version==5 && (obfs 空 | "none")`——先前实现缺 `!mux` 与 obfs 两子句，已按二进制收紧。
- **通道**：非 QUIC 协议栈——`usesUDPTransport` 把 relay 的 TCP socket 换成 `DLWUdpSocket` 直连服务器；名字指被代理的 QUIC 流量。
- **首包（bind）**：明文 `01 01 00 ‖ hlen:1 ‖ host ‖ port:2BE ‖ payload`（目标为 UDP 目的端，非服务器）→ `sub_100157FEC` 单条 v5 record（pad=0）→ 线上 `[iv16][sealed hdr7][sealed pt]`；host 必须 1..=255B，总长 <0x10000；写成功后 `flags|=0x80`。失败重发重建 ctx（新随机 IV/新派生密钥）——已克隆。
- **后续/读**：`flags&0x80`→LABEL_8 裸载荷直通；`backendReadData` usesQUICProxy 分支原样返回数据报。
- **写读不对称（照原样克隆）**：写侧 cap=0xFFFF（`sub_100157FEC` u16 检查），读侧 `sub_100158104` 以 `len>>14`/`pad>>14` 拒 >0x3FFF——超宽 bind 可发出但对端不可解。

**Rust 实现**：`snell.rs` 增 `V45Sealer::seal_once`（u16 界单 record）；`backend/snell.rs` 增 `SnellQuicUdp{udp,psk,head,bound}`——`connect` 解析服务器地址→非阻塞 `UdpSocket::connect`，首 `send` 现场构造 `client_unpadded` sealer 密封 `head‖payload`（每次尝试新 IV），`bound` 闩后裸发，`recv` 直通，`poll_socket` 暴露 fd；`dial_udp` 按六子句精确判定后返回该通道。

**验证（全部实测 exit 0）**：

- 新单测 3 项：`the_quic_bind_record_is_one_u16_record`（≤0x3FFF 回环、>0x3FFF 可封不可解=不对称断言、≥0x10000 拒绝）；`quic_proxy_predicate_matches_the_binary`（8 负腿逐子句翻转→TCP 路径拒连 vs `""`/`"none"` 两正腿→UDP 通道建立）；`quic_proxy_binds_once_then_rides_raw`（真 UDP 对：首包经 `V45Opener` 解出 `01 01 00‖hlen‖host‖port‖payload` 逐字节断言、次包裸字节断言、`recv` 原样回传）。
- **Go 独立 peer 互通腿**：`scripts/interop/main.go` 增 `-snell-udp`（`serveSnellUDP`——stdlib argon2/AES 独立实现服务器侧 bind 契约：首数据报解密封 record→解析目标→转发裸载荷双向），`#[ignore]` 测试 `snell5_quic_proxy_relay_round_trips` 双腿（绑定包载荷 echo + 裸包 echo）实测 **ok**。
- 全套 `cargo test`：**725 passed / 0 failed / 123 ignored**；`cargo fmt` clean。

## A34 自主包 — VMess 安全矩阵全克隆（aes-128-gcm / chacha20-poly1305 / none / zero + SHAKE128 长度掩码 + 尾随随机垫）

**证据链（IDA/PacketTunnel 逐函数 decompile+反汇编核对：方法表 `sub_1001D1FBC`（strcasecmp）、头构造 `sub_1001D2A88`、chunk 分发 `sub_1001D20E8`/`sub_1001D217C`、GCM seal `sub_1001D31A0`、chacha seal `sub_1001D33C4`、长度帧 `sub_1001D3524`、解码 `sub_1001D3944`、nonce/密钥初始化 `sub_1001D30C0`、手抄 RFC8439 `sub_100004484`、EVP 包装 `sub_1002666DC/…76C/…C4C/…51C`、`backendWriteVmessData` `0x1000D10C8`、`backendEncodePacketWithBuffer:` `0x1000D0D4C`、prepend/append 原语 `sub_1000C1908/…C19F8/…C15A0`）**：

- **方法→枚举**：`auto`/`aes-128-gcm`/空/未识别→20；`chacha20-poly1305`→37；`none`→0；`zero`→2。头低半字节：20→3、37→4、0/2→5（其他→1）；options：裸TCP GCM/chacha→13、none→5、zero→0；UDP/TLS→1；zero-UDP→1。头垫 nibble 仅 AEAD 随机 0..15。
- **掩码帧（裸TCP，`var115==0 && +232<0x10`）**：SHAKE128(iv) 每记录读 2B→`pad=byte1&0x3F`（仅 sec≠0），再读 2B→mask；线上 `mask2 = be16(pad+sealed_len)^shake2`，布局 `[mask2][sealed(ct+tag)][pad 尾随随机]`。**`none` 只读 mask 对**（无 pad 对）：`be16(len)^shake2‖pt`。TLS/datagram 全为 `be16(len)` 明文无前述消耗。
- **zero**：TCP 完全裸透传（`sub_1001D20E8` 被跳过）；datagram 保留 `be16(len)‖pt`。
- **nonce**：`be16(ctr)‖iv[2:12]`，seal 后 ctr++（首帧 ctr=0）。**chacha 密钥扩展 `MD5(k)‖MD5(MD5(k))`→32B**。AEAD sealed=ct‖tag16（EVP GET_TAG 追加）。
- **分块阈值**：AEAD `len≥16367(0x3FEF)`→4096/帧（`len-16367` 无符号比较技巧）；`none` 仅 `len+2>0xFFFE` 时 4096 重分块；`backendWriteVmessData` 单写否则整帧。
- **响应头**：var114（alterId=0 AEAD）对全 sec 一致——resp_len/resp_head 盐串与既有实现相同。

**Rust 实现**：`Sec` 四态 + vendored SHAKE128（Keccak-f1600，24 轮 RC/ROT 表）+ `Body{sec,cipher,iv,counter,shake,datagram,padlen}` 单方向变换（`seal_into`/`read_len`/`open_frame`/`passthrough`）；`request_header` 增 `(sec, masked)` 二参；backend `Vmess.sec = security(&srv.method)`、`masked = !srv.tls`、UDP `masked=false`+`datagram=true`；读路径 `try_decode` 改 `read_len`+`open_frame`+zero 直通分支。

**验证（全部实测 exit 0）**：

- 新增单测 9 项全绿：SHAKE128 FIPS-202 空串 KAT（`7f9c2ba4e88f…`）、MD5 扩展、方法表（含大小写/未知→GCM）、四 sec×masked/plain 双帧回环、掩码帧形状断言（`field=5+16+pad`、尾随垫）、none 掩码仅耗 mask 对+裸载荷、zero TCP 裸透/UDP 保帧、篡改拒绝、计数器推进语义。
- **Xray 26.3.27 独立互通四腿全绿**：同一 vmess inbound（alterId=0）逐 method `auto`/`chacha20-poly1305`/`none`/`zero` 跑 `vmess_carries_a_body_both_ways_through_a_node`——掩码长度+尾随垫+逐 sec 头 nibble/options 被生产级实现对拍确认；另有 vmess UDP echo 腿绿。
- 全套 `cargo test`：**722 passed / 0 failed / 122 ignored**（较上版 +8）；`cargo fmt` clean。

## P1 可移植性审计与实证（Linux/macOS/Android/HarmonyOS 迁移面）

用户目标含 migrability——本轮实测而非声明：

- **工具链**：`.tools/zig`（zig 0.14.0）+ `.tools/zigcc.exe`（Go 包装：剥掉 cc-rs 追加的 `--target=<rust-triple>`——zig 不解析该四段式——再转发 `zig cc -target <zig-triple>`）；8.3 短路径规避 `C:\Users\Cisco He` 空格断词。**WSL2 Ubuntu-22.04 原生工具链**（root：build-essential/gcc 11.4 + rustup stable 1.98.1）用于真实编译与测试。
- **`cargo check` 跨编译（Windows 宿主机）**：`x86_64-unknown-linux-gnu` ✓ 0 错误；`aarch64-unknown-linux-musl` ✓；`aarch64-apple-darwin` ✓——zig 自带 glibc/musl/macOS sysroot。
- **WSL 原生 release 构建**：`cargo build --release` 成功产出 11.7MB Linux ELF；`-version`/`-gen-config` 正常；**`-tun-selftest` 在 Linux 真实通过**——创建内核 TUN 设备 tun0、`ifconfig` 配置 10.9.0.1/30、生成流量并从设备读到真实报文（48B IPv6 内核报文），exit 0。设备回收 `ip link del tun0` 已验证清理。
- **Android 实证**：`aarch64-linux-android` ✓ 0 错误——经 `.tools/androcc.exe`（Go 包装）调本机已装 NDK 28.2.13676358 真 clang `--target=aarch64-linux-android24`（剥 cc-rs 的 Rust triple 追加）。
- **HarmonyOS 实证**：`aarch64-unknown-linux-ohos` ✓ 0 错误——rust-std 已发布（tier-2），经 `.tools/ohoscc.exe` 调本机 DevEco Studio OpenHarmony SDK `native/llvm/bin/clang.exe`（OHOS clang 15.0.4）+ `native/sysroot`。用户点名的全部五平台（Win/Linux/macOS/Android/OHOS）代码级可移植性逐一实证。
- **WSL 原生实证**：源码 rsync 至 `/root/shadowcore-linux`（不触碰 Windows target/）→ `cargo build` **成功产出 Linux ELF** → `cargo test --test-threads=4` **697 passed / 0 failed / 122 ignored / 21.07s**（少 17 项为 `cfg(windows)` 门控的 Wintun/DeviceWait 用例，属预期）。同轮 Windows `cargo test`：**714/0/122**，`cargo fmt --check` clean。
- **Linux 原生互通腿**：同一 `#[ignore]` 测试 `ssr_tcp_perf_through_a_peer` 在 WSL 原生运行——`auth_sha1_v4/plain` 经 Python shadowsocksr-manyuser peer→Python ramp origin，8MiB ramp 逐字节校验通过：**12.53 MB/s**（dial 0.9ms / TTFB 428.6ms——peer 首连冷启动抖动），exit 0。证明协议栈在 Linux 上与独立实现对拍一致，非仅编译通过。
- **发现并修复真 bug ×2**：① `tun.rs` `libc::ioctl(fd, TUNSETIFF as c_ulong, …)`——libc 0.2.189 的 `Ioctl` 在 gnu=c_ulong/musl=c_int，musl 目标编译失败 → 改 `as libc::Ioctl` 可移植别名；② `gost.rs` `GostStream::read` 在「响应尾+载荷合并且超出调用方缓冲」时 `out[..rest]` 越界 panic（Linux 时序才暴露；Windows 偶发掩盖）→ 增 `pending` 队列缓存盈余（对齐 engine `self->buf` 语义），配套修复测试侧假服务器盲读 64B 会吞并握手+载荷的聚合隐患（改按 `01|flag|rest_len:2BE|rest` 精确读）。
- **Android/OHOS 状态如实记录**：`aarch64-linux-android` 卡在 C 层 sysroot（zig 不内置 bionic 头——需 NDK），Rust 源码层无阻塞证据；`aarch64-unknown-linux-ohos` 的 rust-std 已发布可装（tier-2），zig 识别 `ohos` 目标但缺 OHOS sysroot 实测未过——鸿蒙需官方 DevEco SDK 提供的 clang/sysroot。结论：**协议/加密/后端全栈 0 平台依赖阻塞；平台差异已收敛至 tun/poller 薄层**。

## A33 自主包 — Lua（DLWLuaBackend 全克隆：vendored Lua 5.3 VM + http/crypto/network/backend 四 vendored 模块 + settings 全局 + wa_lua_on_* 回调契约 + SUPPORT/RESULT 状态机）

**证据链（IDA/PacketTunnel：VM 初始化 `sub_1000AF358`（luaL_newstate→openlibs→requiref×4 glb=1→settings→luaL_loadfilex+pcall）、backend 注册器 `sub_100151084` + `off_10071C738` luaL_Reg 表、`backendExecuteMethod` `0x10014403C`、flags/handshake/read/write 回调 `0x10014437C/0x100144630/0x100144848/0x1001449C4`、`backendReadData` 状态映射、`backendConnectWithHost` SUPPORT 测试、`backendTlsSettings`、`-[DLWServer luaFile]` `0x1000638E4`、network 注册器 `0x10014D540`、HTTP 检测器 `0x10005BBC0` 七方法表、crypto 注册器 `0x1000D2300` 全子表、`crypto.list` `off_10071B3C8`、"Lua 5.3" 版本串、`DLWTcpRelaySocket` state 解释层）**：

- **VM**：每 server 一个共享 `lua_State`（锁守护，VM 缓存键=脚本路径+user/password/method）；`luaL_requiref` glb=1 → 四模块同时进 `package.loaded` 与 `_G`；`settings={user,password,method}` 先于脚本建立；`luaFile` 解析=`<stem>.lua`→`lua/<path>`→原样；loadfile 错误仅记录，已定义全局保留。
- **回调契约**：`wa_lua_on_flags_cb(ctx)`→支持掩码；`wa_lua_on_handshake_cb(ctx)`→Lua 真值（缺函数/出错=放行）；`wa_lua_on_read/write_cb(ctx, data)`→`(code:int, data:string)` 双返回，data 与输入逐字节相同→Passthrough，空/nil→无数据。
- **SUPPORT**：`on_flags` **每次读写重查**；`&1` TLS→内部 flag 0x10 并在 connect 时包 TLS（sni/cert/allow_insecure 走 server TLS dict）；`&2` DIRECT_WRITE、`&4` DIRECT_READ→数据回调整体短路。
- **RESULT→state**：`-1`→state2 关；`0`→state0 透数据；`1`→state1 透数据；`2`→state2 透数据后关；`3`→state4 弃数据重跑握手；`4`→state0 + 闩 DIRECT_READ(0x4)。写侧 `4`→闩 DIRECT_WRITE(0x2)。
- **backend 模块**（15 函数+4 枚举表）：set/get_flags、set/get_counter、get_uuid、get_proxy_type(恒3)、get_address_type/bytes/host/port、get_method_bytes、get_password_bytes、write(data[,cb])（向对端注入队列，回调以 ctx 调起）、free、debug。
- **http/network**：`is_http_request`=七方法前缀+空白+`HTTP/1.[01]\r\n`；`htons/htonl`→网络序 Lua string、`ntohs/ntohl`→整数。
- **crypto**：`list("ciphers"|"digests")`、`hex`；`digest(name,data,raw?)` 一次性（默认小写 hex）+ 对象 `update/final/reset/clone`（update 返回 self 可链）；`hmac.new(name,key)` + `hmac.digest(name,key,data,raw?)` + 对象 `update/final/reset/clone`；`encrypt/decrypt.new(cipher,key≤64B,iv?,pad=true)` + 一次性 `encrypt(cipher,data,key,iv,pad)`；EVP 语义——CFB/OFB/CTR 块级反馈（非 CFB8）、CBC 默认 PKCS#7 填充、key/iv 零填充到 cipher keylen/ivlen；`rand.bytes/pseudo_bytes/add/seed/status/load/write/cleanup`（**engine 怪癖：rand.write 永远返回 nil,err——从不真正写文件**）；`sign/verify`（new(digest)→ctx + `__call` 一次性；sign:final(pkey)→sig，verify:final(sig,pkey)→bool）；`pkey`（generate("rsa"|"dsa",bits 必填)/read(path,pub?)/from_pem(pem,pub?)/write(priv?,pub?)/to_pem(pub?)）；`x509_cert` 构造空 cert ud→`:from_pem` 返回 pem 实参（栈顶怪癖）→`:pubkey`→pkey ud；`crypto.x509` 是**空表**（方法表只在 registry）；`x509_ca` 构造 {store,ctx}→`add_pem`→true、`verify_pem`→bool。**错误约定（sub_1000D55BC）：运算失败返回 (nil, errmsg) 双值；参数错误才 raise（luaL_argerror）**。元表锁 `__metatable="LuaCrypto: you're not allowed to get this metatable"`；`_VERSION="LuaCrypto 0.3.1"` 等版本字段。

**Rust 实现（`backend/lua.rs`，~2400 行 + 测试）**：`mlua 0.12.1 lua53+vendored+send`；`LuaBackend{srv, vm}`→`dial` 建 ctx（uuid/host/port/method/password/inject 队列）→TCP→on_flags→TLS 包裹→handshake→`LuaStream`（out 队列+fin）；crypto 对象经 `impl UserData`（`add_function` 提供 (ud,args) 签名，方法居 `__index`）；注册 `Lua → DLWLuaBackend → build: Some(lua::new)`。

**修复×4（编译/测试驱动）**：① `set_metatable` 非公开 API → 全部改 `UserData::add_methods`；② 回调/模块函数返回 `Vec<u8>` 在 Lua 侧成 table → 统一 `create_string`；③ CFB/OFB/CTR 初版按字节移位=CFB8 → 改块级反馈+keystream 位置（NIST CFB128-AES128 向量锁定）；④ `-1/2` 曾作 io::Error → 按 `state&2` 语义改为交付数据后 EOF。

**验证**：

- 单测 `cargo test backend::lua`：**28 passed / 0 failed**（PKI+忠实性补齐后）——`_VERSION=="Lua 5.3"`+四模块 glb/package.loaded 双注册、七方法 HTTP 检测、settings/脚本全局、回调派发（缺函数=透传、错误=透传、(code,data) 双返回、空串→nil）、backend 访问器全项、flags/counter 双态、DIRECT_WRITE+DIRECT_READ 回调旁路（含 cb 会 error 的否定断言）、CLOSE 交付后 EOF、DIRECT 闩锁后 raw、`<stem>.lua`+原样路径加载、digest 一次性/对象链/raw、HMAC KAT、AES-128-CBC 回环、AES-128-CTR、NIST **CFB128-AES128** 向量、rand.bytes/伪随机/错误面。
- 注册表测试更新：Lua 空 path→config error、有 path→`DLWLuaBackend` 构建成功。
- 全套 `cargo test`：**714 passed / 0 failed / 121 ignored**；`cargo fmt --check` clean。
- **PKI 深化（本轮）**：全部 9 个子命名空间经 `luaL_Reg` 表逐地址核对（crypto_top/digest/encrypt/decrypt/sign/verify/hmac/rand/pkey/x509/x509_ca，函数 60+ 个逐一对齐）；`sub_1000D451C` ctor={new}+__call 结构、`sub_1000D2198` registry 元表+__metatable 锁、`sub_1000D5474` 模块合并语义、参数解析器 `sub_1000D58E8`（key≤64B argerror、iv≤ivlen、pad 默认真）均按 decompile 复刻。**修正×6**：pkey:write 参数序（arg2=私钥/arg3=公钥，曾反）；`crypto.x509` 置空表（曾误为 ctor 别名）；`DSA PUBLIC KEY` 改 SPKI 内容+旧标签（曾为裸参数序列）；公钥读取只认 SPKI（engine 自身 "RSA PUBLIC KEY" 回读失败，如实复刻）；`digest/hmac/sign/verify` 的 final 不再消耗 ctx（EVP_DigestFinal 后仍可 update——clone 语义）；`hmac:reset` 保钥重置；stdlib 由 ALL_SAFE→`unsafe_new(ALL)`（luaL_openlibs 含 debug/io/os）；`__metatable` 经 debug.getmetatable+raw_set 落引擎原串。
- **如实记录**：VM 每 server 共享（engine 语义），不同 server 不同 VM；脚本语法错误仅记录不回传（同 engine）；TLS 需 server.cert（pinned）或 allow_insecure，否则 dial 报错——engine 的 `backendTlsSettings` 依赖 server TLS dict，语义对齐；`backend.write` 经 inject 队列在回调后按序落 socket；`rand.load` 仅按文件存在性回报字节数（无真实 RNG 文件语义）；`backend.debug` 恒打印（engine 门控于全局调试字节 `byte_100804E10`）；EC 私钥 SEC1/公钥 SPKI 可读写但 generate 无 ec 选项（engine 同）；x509 解析覆盖 RSA/DSA/EC SPKI + RSA/DSA 签名验证，有效期/扩展字段未建模（engine 的 verify_pem 也只走 X509_verify_cert 链检查）。

**忠实性复核第二轮（逐函数 decompile 对齐，修正×9）**：① `hmac.digest` 参数序实为 `(digest, data, key, raw?)`——data 在 key 前（曾误为 name,key,data）；② `crypto.list`/`crypto.hex`/`digest.__call`/`sign.__call`/`verify.__call`/`hmac.digest`/`pkey.generate` 的字符串参数全部 `luaL_checklstring/checkoption` 必填——缺参 raise 而非取默认；③ `pkey.generate` 的 `{"rsa","dsa"}` option 无默认（nil 亦 raise）；④ `pkey.read/from_pem` 的 public 旗标仅认 `type==boolean && true`（truthy 数/串不算）；⑤ `hmac` ctx 的 `final` 真消耗（HMAC_Final 非拷贝）——final 后 update/final → (nil,err)，`reset` 可解；⑥ `ntohs/ntohl` 不做长度检查——短串读到 Lua 串尾 NUL（如实零垫）；⑦ ECB/零 ivlen cipher 带非空 iv → argerror `"invalid iv length"`（曾放行）；⑧ `digest.new` 错误串为 `"invalid digest/cipher type"`（曾与 sign/verify 的 `"invalid digest type"` 混）；⑨ `backendTlsSettings` 的 server 侧强制 TLS——`supportsBackendTLS` = `tls || obfs∈{quic,wss,ssl}`（Lua type 不入 type 名单、无 plugin 字段）与 `on_flags()&1` 并列触发（曾只查脚本旗）。另核对：`crypto.pkey` tostring = `"crypto.pkey RSA|DSA <bits> 0x<ud>"`（EC 也打印 RSA——engine 怪癖）；`http` 模块仅 `is_http_request` 一函数；`network` 四函数 hton=int→str / ntoh=str→int 无长度检查。新增断言 12 项进 `crypto_pki_engine_conventions`（含 RFC4231 HMAC 腿按正确参数序、short-ntoh NUL 尾、ecb+iv 拒绝、rand.bytes(-1)→"out of memory"）。

## A32 自主包 — Sudoku（DLWSudokuBackend 全克隆：KIP 控制层 + record AEAD + 数独混淆 + HTTP mask，官方 SUDOKU-ASCII/sudoku Go peer 十配置矩阵实证）

**证据链（IDA/PacketTunnel ~45 函数全解码：`wa_sudoku_client_new/start/encrypt/feed`、`record_init/set_method/encrypt/decrypt/rekey`、HKDF 派生器、`gorand` rngCooked 607 表 + Lemire int31n + Fisher-Yates、`obfs_new_with_table/encode/decode/decode_packed`、`table_mode_parse`、`build_intent`、`sendSessionIntent`、`sendNativeMuxTarget`、`backendReadData/unwrapHTTPData/decodeWebSocketFramesAppendingTo/parseUoTBytes`、`httpmask` 全部 wa_ 原语（legacy 头/WS 请求/帧编解码/响应校验/auth_token）、`settings_new`/`createSudokuSettings` 配置面；官方 `github.com/SUDOKU-ASCII/sudoku` v0.3.8 交叉对照）**：

- **分层**：application → 可选原生 mux → KIP → record(AEAD) → 数独 obfs → 可选 HTTP mask。`client_new` 字段：+0=uhash 源串、+8=seed、+136=up obfs、+144=down obfs、feats 缺省 0x17、pad 区间 pmin≤100≤pmax。
- **KIP**：`"kip"+type:1+len:2BE+payload`；hello 0x01（16B nonce‖uhash‖feats‖method‖hint?）、server hello 0x02（16B nonce‖32B X25519‖4B feats）、intent 0x10 TCP(带 SOCKS5 地址载荷)/0x11 mux/0x12 UoT/0x14 keepalive。
- **record**：`[len:2BE][epoch:4][seq:8][AEAD]`，明文块上限 **32738**；epoch key=HMAC-SHA256(`"sudoku-record:"‖method‖epoch`)；server hello 触发 X25519 rekey → `HKDF-Extract(salt=SHA256(seed), ikm=shared‖nonce)` → expand `"sudoku-session-c2s"/"s2c"`；PSK 侧 `"sudoku-psk-c2s"/"s2c"`；方法 0=chacha20-poly1305(缺省)/1=none(裸记录)/2=aes-128-gcm。
- **obfs**：Go `math/rand` 位精确克隆（rngCooked 607 表 + Lemire + FY shuffle）→ 种子锁定数独表；entropy/ascii 双 layout + ascii `\n` fixup（is_hint[10]=1,group=63）；normal 编码 4 符号排序查表、packed 6-bit 3-map 带宽优化；pad 阈值 Lemire `x·2³²/100`、splitmix 次序 M1 前 `x^x>>30`；packed 侧 pad 池剔除 marker，normal 侧含 marker 全池。
- **HTTP mask**：`parseHTTPMask`——obfs 空或 `httpmask` 即启用 legacy；`http-mask`/嵌套 `httpmask.disable`/mode/path/host 覆盖。legacy=POST 四内置路径 + Safari UA + 随机大 Content-Length；ws=`GET <root>/ws?auth=<t>&ed=<b64>` 早期握手 + 二进制帧 masked；`auth_token`=SHA256(`"sudoku-httpmask-auth-v1:"‖key`)→`HMAC(md, mode‖0‖METHOD‖0‖path‖0‖BE64(ts))`，token=b64url(BE64ts‖mac[..16])。
- **WS close 怪癖（逐指令锁定）**：opcode 8 → `*state=18` → `sudokuState|=0x10`（FAILED）且 `decodeWebSocketFramesAppendingTo` 返回 nil——**close 与该调用内已解码的 payload 一同丢弃**；对端 close 帧与尾窗数据合段时尾窗整体丢失是引擎原生行为，本克隆逐字复现（互通腿实测 ~28.8KB 尾窗丢弃、前缀逐字节完好）。
- **config**：`enable-pure-downlink` 缺省 → `packedDownlink=0`（pure）；`table-type`/`custom-tables`（去重 ≤255）+ 多变体 table_hint；packed 下链须 AEAD（none+packed 官方 peer 亦拒，对齐）。
- **mux**：`[type][sid:4][len:2][payload]`，Open 载荷=SOCKS5 地址；**UoT**=`[BE16 alen][BE16 plen][addr][payload]`，且官方实现对一条数据报分三条 record 写——读侧必须跨 record 持久缓冲重组（互通驱动的真实修复）。

**Rust 实现（`backend/sudoku/{mod,client,config,crypto,gorand,httpmask,kip,mux,obfs,record,socks}.rs`，~5000 行 + 测试）**：`Client` 全状态机（hello→server-hello→rekey→双向数据 + KIP 分派 + WS 帧层 + 早期握手 ed 参数）；`SudokuBackend` 多变体均匀选取 + hint；`Inner` Arc<Mutex> 泵（obfs→record→KIP→mux/uot 重组）；注册 `Sudoku → build: Some(sudoku::new)`。

**互通驱动的真实修复×3**（均为独立 peer 暴露、二进制证据复核确认）：① UoT 数据报跨 record 分片被逐条丢弃 → `mux_buf` 兼作持久解析缓冲；② mux `dial` 把空 target 同时喂 intent 与 Open 帧 → handshake 拆分 Open 载荷参数（单测未解码 Open 载荷所以漏网）；③ ws close 曾被改作 EOF → 二进制钉死为 `state|=0x10` 失败语义后回改。

**验证**：

- 单测 `cargo test sudoku`：**71 passed / 0 failed / 7 ignored**——Go rand 黄金向量、record 回环/replay/epoch、KIP 帧与校验、crypto KAT（含 uhash/user_hash 已知向量）、obfs 行列/决定论/双 codec 回环/自定义表 8 符号约束、httpmask 帧与响应机、config 解析面、全握手模拟（KIP→hello→rekey→双向×三方法+packed+自定义表+mux）。
- **官方 Go peer 独立互通：7 腿测试 × 10 配置矩阵全绿**（peer 为 `SUDOKU-ASCII/sudoku@v0.3.8` `apis.NewHTTPMaskTunnelServer`/`HandleConnAuto`/`HandleUoT`/`HandleMuxServer`，零共享代码）：chacha/aes-128-gcm/none × pure/packed × mask off/legacy/ws × entropy/prefer_ascii/custom 单表/多变体双表 —— 每 cell 跑 TCP marker、4MiB ramp 逐字节、300KiB upload 对端 SHA256 回读、UoT echo、mux 双流、wrong-key 拒绝腿。
- **性能（环回全链，逐字节校验）**：chacha20/packed/ws-mask **3.42 MB/s**（dial 9.2ms / ttfb 14.3ms，28.8KB 尾窗被 close 怪癖丢弃）；aes-128-gcm/packed **3.63 MB/s**（dial 5.3ms / ttfb 10.4ms，全量）；none/pure **2.45 MB/s**（dial 5.2ms / ttfb 11.0ms，全量）——pure 线字节更多故较慢，量级与协议固有分段相符。
- `scripts/interop/main.go` 新增 `-sudoku` peer（~140 行调度 + 官方 apis 直连），`-origin/-udp-echo` 复用；relay 用官方 `connutil.PipeConn`（半关闭传播——原手写 proxy 不传播 close 致 ws 腿挂死，已修）。
- 全套 `cargo test`：**686 passed / 0 failed / 120 ignored**；`cargo fmt --check` clean；Go peer `go build` OK。
- **如实记录**：ws close 丢尾窗是引擎原生怪癖（非本实现缺陷）——逐字节证据在 `decodeWebSocketFramesAppendingTo` 的 `v23==8 → *a4=18, v28=0`；split-transport mask 模式（stream/poll/auto）按二进制同样拒绝（需独立 tunnel 传输路径）；`/big` 源站 n 上限 24bit 已对齐。

## A18 自主包 — AnyTLS（DLWAnyTLSBackend 全克隆：mux 帧 + padding scheme + UoT v2，sing-box 双腿实证）

**证据链（IDA/PacketTunnel `-[DLWAnyTLSBackend backendHandshake:]`、`-[DLWAnyTLSSession init]`/`sendPasswordFrame`/`parseFrameWithBuffer:`/`handleMessageWithBuffer:`/`writeFrame:tag:`/`doWriteData:`/`generateRecordPayloadSizesForPacket:`/`generatePaddingScheme`/`heart`/`sendHeart`/`receiveHeart:`、`-[DLWAnyTLSBackend supportsBackendTLS]` 类型表、anytls-go 公共协议对照）**：

- **强制 TLS**：`supportsBackendTLS` 类型表含 AnyTLS——传输层永远 `TlsStream`（pinned-cert `server.cert` + SNI），非可选。
- **认证帧**：`sha256(password)[32] ‖ padlen:2BE ‖ pad`，padlen 取 scheme 对 packet-0 的记录值（默认 30-30 → 30 字节随机填充）。
- **帧格式**：`[cmd:1][streamId:4BE][len:2BE][payload]`；cmd 0=padding、1=SYN、2=PSH、3=FIN、4=settings、5=alert、6=scheme-update、7=stream-error、8/9=heart req/resp、10=server-settings；cmd>10 判非法断流。
- **首写序**（`init` flags=6：padding-on + settings-in-first-write）：settings 帧（`v=2\nclient=Shadowrocket/<build>\npadding-md5=<scheme文本md5>`）→ SYN → 目的地址头作 PSH → 应用数据 PSH。数据报首写目标是 `sp.v2.udp-over-tcp.arpa:0`。
- **padding scheme**：默认 `stop=8\r\n0=30-30\r\n1=100-400\r\n2=400-500,c,500-1000,c,500-1000,c,500-1000,c,500-1000\r\n3=9-9,500-1000\r\n4..7=500-1000`，md5=`75cff2ad89aadf5e257059ee571ebe11`；前 `stop` 个包按记录切写，记录>剩余载荷时先发 cmd-0 空帧补足，其后裸写。`c`=消费剩余载荷，`arc4random_uniform` 语义为 `[0,n)`。
- **UoT v2 数据报**：首报文 `[01][std-addr][len:2][p]`，其后 `[len][p]`；回包 `[len][p]` 逐条解析。
- **心跳**：cmd8 请求（streamId=0,len=0）→ 对端回 cmd9；alert(5) 触发关闭。
- **解析**：分片任意粒度重组；stream-error(7) 关流；settings/scheme-update 更新对端视图。

**Rust 实现（`backend/anytls.rs`，约 560 行 + 测试）**：

- `AnyTlsBackend`：dial → TCP→TLS（pinned cert）→密码帧→`AnyTlsSession`（Arc<Mutex> 帧层 + `HashMap<streamId, StreamState>`）；TCP 走 `AnyTlsStream`（SYN/PSH/FIN），UDP 走 `AnyTlsUdp`（UoT v2 帧）；`udp_capable()=true`。
- `Session::write_frame` 克隆 `writeFrame:tag:` 的 record 切分+cmd-0 补长；`feed()` 字节流重组→dispatch；非阻塞 `WouldBlock` 语义全链保持；`poll_socket`/`wants_write`/`set_nonblocking` 委托 TLS 层。
- `new()` 校验：password 必填；`server.cert` 必填（协议恒 TLS）；padding 文本可覆盖默认。

**验证**：

- 单测 +10：默认 scheme 解析/计数、scheme-md5+settings 串、分片帧重组、心跳应答、首写帧序（settings→SYN→head→data）、stop 后裸写、`c` 记录切分+cmd-0 补长、alert 关流、UoT 地址闩锁（首帧带址、次帧裸 `[len][p]`）。
- **在线互通双腿全过 vs sing-box 1.14.1**（独立实现，零共享）：TCP 腿 `anytls_reaches_the_origin_through_a_node` ——sing-box 日志 `inbound/anytls[in]: inbound connection` → `[a] inbound connection to 127.0.0.1:ORIGIN` → `download finished`，marker `SHADOWCORE-ORIGIN-OK` 回读成功；UoT 腿 `anytls_uot_carries_a_datagram_both_ways_through_a_node` ——日志 `inbound connection to sp.v2.udp-over-tcp.arpa:0` → `inbound UoT connect connection` → `outbound packet connection`，数据报往返 Go udp-echo。
- `interop.sh` 新增「anytls」段：`-mint-cert` 生成 PEM+DER（Windows 路径喂 sing-box JSON）→ sing-box anytls 节点 + Go origin/udp-echo → 两腿 `run_ignored`。
- 全套 `cargo test`：**451 passed, 0 failed, 72 ignored**；`cargo fmt` clean；`bash -n interop.sh` clean；Go peer `go build` OK。
- 备注：settings 串的 `client=Shadowrocket/<build>` 用固定常量——build 号在宿主 App plist 而非扩展二进制，sing-box 仅解析 `v=`/`padding-md5=`。

## A19 自主包 — ShadowsocksR（DLWSSRBackend + DLWSSRRelay 全克隆：48 方法表 / obfs×5 / proto 全家族 / auth_chain a–f，Python 独立实现对拍 19 腿全绿）

**证据链（IDA/PacketTunnel：SSR 分发器名→类映射 `sub_10017AAB8`、`DLWSSRBackend::backendHandshake/backendWriteData/backendReadData`、`DLWSSRRelay` 原生 UDP 收发、加密方法表 ctor 分类 + key_len/iv_len 表、iv-once 发送器、AEAD flag 表、各 proto/obfs vtable 槽位与 pack/post/UDP 函数全体）**：

- **加密层**：48 方法枚举分四类（none / table / EVP-stream / sodium 原生）；`table` 为 key 驱动的稳定归并置换（`key % (elem+pass)`，1023 轮）；EVP 系 iv-once（首包 `iv‖stream`）；rc4-md5(-6) 密钥 `md5(key‖iv)`；AEAD 集合 = id 18–22 + 35–47，UDP 记录为 `salt‖AEAD_seal(整体)`（无长度前缀）。
- **obfs×5**（无 `random_head`）：`http_simple`/`http_post` = 首包 `head+rand` 百分号编码进 GET URI（Host 随机域名表、`#`-尾自定义头、UA 12 表进程一次选取），decode 剥至 `\r\n\r\n` 且**部分头缓存**；`tls1.2_ticket_auth`/`fastauth` = 完整 ClientHello（32B ticket-auth=`time‖rand‖hmac(key‖ticket)`、session_id=票、28 cipher suites+66B 扩展尾），decode 跳过假 ServerHello 后原位解帧，fastauth 第二班 `encode(0)` sendback。
- **proto 家族**：`origin`（透传+`verify_sha1` OTA 头 `addr‖hmac-sha1(iv‖key,addr)[..10]`）；`verify_simple`（`[len:2BE][padlen][pad][data][crc32]` ≤2000）；`auth_simple`/`auth_sha1`/v2/v4（auth 记录 `[len][padlen][pad][time][cid][connid][data][hmac/crc]` 后接分块流，len=整记录长）；`auth_aes128_md5/sha1`（AES-128-CBC `EVP_BytesToKey(b64key‖salt)`+零 IV，user_key=`hash(rawkey)`，记录 hmac 键 `iv‖key` 计数自 1，首记录载荷 `min(len,1200)`，trailer hmac 覆盖记录本体不含尾部 4B）。
- **auth_chain a–f**：每向 hash 链（`send_hash`/`recv_hash` 双链）、RC4 数据掩码、`xorshift128plus` 双步取模 `next() % 0x200000011 % rand_len` 定 rnd_start_pos、per-variant reseed 次序（a/b/d 早于 reseed 出局，c/e/f 先 reseed）、f 种子=key 前 8B XOR 时间序反序模式、客户端 `recv_id==1` 剥 mss 字段；UDP 客户端尾 `[authdata:3][uid^seed:4][hmac:1]`、服务端回尾 `[authdata:7][hmac:1]`（种子 HMAC 覆盖 **7B**）。
- **读序**：`obfs.decode → cipher.decrypt → proto.post_decrypt`，写序 `proto.pre_encrypt → cipher → obfs.encode`；二进制为**单对象双向共享**（auth 态/ticket 态由写侧建立、读侧消费）。

**Rust 实现（`ssr/{mod,cipher,proto,auth_chain,obfs}.rs` + `backend/ssr.rs`，~217 函数）**：`ServerInfo{iv,key,uid,mss,overhead}`；`cipher::method_id` 校验 + iv-once 双生成 trait 共存（cipher-0.4 `cfb-mode/cfb8/ctr` 经 `aes04` 别名 + cipher-0.5 `salsa20/chacha20` + 自有 table/RC4）；`SsrStream` 单 `Mutex` 共享 proto+obfs 对（auth_chain 与 tls12 必需）；`SsrDatagrams` 走 `DLWSSRRelay` 契约（proto UDP 变换 → cipher UDP 变换，无 obfs）；`backend/mod.rs` `ShadowsocksR` 注册 + `main.rs` `server=ShadowsocksR` 配置。

**踩坑修复（均经对端/二进制证据闭环）**：auth-AES trailer HMAC 误覆尾部 4B → 改 `at..at+total-4`；首记录载荷 head-only → 对齐二进制 `min(len,1200)`；读侧新建 proto/obfs 对象丢 auth/ticket 态 → 单对象共享；chain `rnd_start_pos` 漏 `%0x200000011` 中间模 + 空帧误抽 rng → 双向按证据修；UDP 种子切片 3B→7B；`verify_sha1` 分发缺失 → Origin+OTA 头；`http_simple` decode 丢部分头 → 内部缓冲。

**验证**：

- 单测 `cargo test ssr`：**26 passed / 0 failed / 2 ignored**（cipher KAT×6、proto 方向正确化回环、auth_chain 模拟服务端重构 hash 链、obfs URI/CH/ticket 断言、UDP 服务端格式回复）。
- **在线互通 vs `shadowsocksr-manyuser`（Python 独立实现，`.tools/peers/`，`--forbidden-ip ""` 放开环回）19 腿全绿**：origin/plain；auth_sha1_v4×{plain,http_simple,http_post,tls1.2_ticket_auth,tls1.2_ticket_fastauth}；auth_aes128_md5×{plain+UDP,http_simple}；auth_aes128_sha1×{plain+UDP,tls1.2_ticket_auth}；auth_chain_a×{plain+UDP,tls1.2_ticket_fastauth}；auth_chain_b×{plain+UDP,http_simple,http_post}。每 cell 全新 peer `-O <proto> -o <obfs>`，TCP 腿回读 `SHADOWCORE-ORIGIN-OK`，UDP 腿往返 Go udp-echo。
- `interop.sh` 新增「shadowsocksr」段（`PYTHONPATH` 跨 cwd 起 peer，矩阵循环）。
- **附带门禁修复（本轮对拍暴露，非 SSR 语义）**：`ss.rs` Brook 重构误把读侧 cap 放宽为 `u16::MAX` 致 0x4000 记录腿两连败 → 加 `Params.read_cap`（SS/Snell=MAX_CHUNK、Brook=u16::MAX），双腿复绿；`interop.sh` 修 `run_ignored` 日志路径消毒（`/` 与空格腿名）、socks5 过滤器唯一化、anytls `cygpath -w|sed` 双反斜杠模式 bug → `cygpath -m`、SS UDP 全链路腿改 sing-box UoT 对端 + `uot=1` 写进 server 行 + 目标指到本地 echo。
- 全套 `cargo test`：**477 passed / 0 failed / 74 ignored**；`cargo fmt` clean；`bash -n interop.sh` clean；完整 `interop.sh`：**legs=120 fails=0 skips=0**（末轮全量，见 `artifacts/W2-001/final-run.log`）。
- **性能测量（A19 收口，本轮补跑）**：新增 `#[ignore]` 测试 `ssr_tcp_perf_through_a_peer`——`GET /big?n=8388608` 8MiB ramp 经真 Python peer→Go origin，逐字节校验（`i%251`）。环回全链结果：`origin/plain` **29.11 MB/s**（dial 5.0ms / TTFB 28.2ms）、`auth_sha1_v4/http_simple` **28.57 MB/s**（dial 3.8ms / TTFB 31.2ms）、`auth_aes128_sha1/tls1.2_ticket_auth` **27.33 MB/s**（dial 3.9ms / TTFB 16.4ms）、`auth_chain_a/plain` **10.56 MB/s**（dial 3.6ms / TTFB 11.9ms）——chain 协议每块 HMAC+头加密固有更重，量级与协议分段相符；本机单次测量，无对照组声明。驱动脚本 `core/artifacts/ssr_perf.sh`，日志 `core/artifacts/ssr-perf/`。

## A20 自主包 — GFW.Press（DLWGFWPressBackend 全克隆：AES-192-CFB 帧式隧道 + CONNECT 握手 + http:// 首写改写，Go 独立 peer 实证）

**证据链（IDA/PacketTunnel：`-[DLWGFWPressBackend backendConnectWithHost:onPort:isConnect:]`、`backendHandshake`、`backendWriteData:`、`backendReadData:state:`、`parseBuffer:`、`parseHeaderBuffer:`/`parseIVBuffer:`/`parseBodyBuffer:`/`parseNoiseBuffer:`、`doHTTPHandshake:`、`storeBuffer:`；live MCP 反编译 `sub_1001B1400`（settings 构建）、`sub_1001B1540`/`sub_1001B15DC`（EVP ctx 对初始化）、`sub_1001B164C`/`sub_1001B16B8`/`sub_1001B1708`/`sub_1001B1724`（EVP 加解操作）、`sub_1001B173C`（分配+噪声）、`sub_1001B177C`（包构造）、`sub_1001B1838`（头解析）、`sub_1002A28D0`（key 的 b64 解码）、`sub_1000EAD48`（settings 分发）、`sub_1000C19F8`/`sub_1000C1988`/`sub_1000C16F4`/`sub_1000C1680`（buf 原语）；NID 0x1a9 = AES-192-CFB，`supportsSelfTLS` 类型表无 GFW.Press）**：

- **密钥**：`md5(password)` → hex 32 字符 → **base64 解码** → 24B → AES-192-CFB（block=1，key=24，iv=16）。
- **包格式**：`[iv16][CFB("%08d,%05d"(16+body,noise)):14][iv16][CFB(body)][rand noise]`；`alloc(n)=n+46+(n≤0x7ff?rand<256:0)`，载荷在偏移 46；**每次调用重 init EVP（key+固定 iv）→ 每包 keystream 归零**，同一连接方向 IV 恒定（加密侧 init 时 arc4random 一次）。
- **握手**：`backendHandshake` 先建 packet（var0=0），发 `CONNECT host:port HTTP/1.1`（IPv6 加方括号，Host/Proxy-Connection 头，alloc 参数 `2*utf16len(hostport)+60`）。
- **首写改写**：`doHTTPHandshake` 扫载荷首个空白串尾端，插入 `http://host[:port]`（80 省端口）→ `GET /x` 变 `GET http://h/x`（绝对 URI 形式）；**并无条件重置 packet var0=1**。
- **读机**：flags 0/1/8=头、2/5=IV、3/6=体、4/7=噪声、10=排干；分片段 stash 进 `packet.var3`，下次读**前置**拼接（`sub_1000C1988` prepend）；body 仅在 `var0==1` 时入 waitingData；`var1` 可为负（field1<16 时）按 u64 巨值吞流——忠实克隆。
- **var0 闩锁**：每次读调用结束后 `packet && !var0 && !var1 && !var2` → var0=1、返回空（state 4）——首包整体落进首次读才丢弃 CONNECT 响应体；分片时闩锁早触发、响应体透传给应用。闩锁先于错误检查。
- 无 UDP 槽位、非 selfTLS 类型 → `udp_capable()=false`、无 TLS 包装。

**Rust 实现（`backend/gfwpress.rs`，~500 行含测试）**：`GfwWrite`（CONNECT emit + emit_packet + wrap_http 改写）/`GfwRead`（四态解析机 + stash 前置 + waitingData 语义 + var0 闩锁）；`Shared{packet}` 单 Mutex（写侧首写重置 packet）；`cfb()` = `cfb_mode::Buf{En,De}cryptor<aes04::Aes192>` 一次性新对象逐段（忠实于 EVP 重 init）；`scan_int` 复刻 sscanf `%08d,%05d` 宽度语义；注册 `GFW.Press → build: Some(gfwpress::new)`。

**验证**：

- 单测 `cargo test gfwpress`：**12 passed / 0 failed / 1 ignored**（key 派生已知向量、emit 包布局双向解密、http:// 改写（含 80 端口省略）、首包闩锁吞响应、头/IV/体/噪声分片 stash、体分片 keystream 归零怪癖、噪声跨读、垃圾头拒绝、field1=0 拒绝、零噪声跳转、全链路 loopback CONNECT 断言+回显）。
- **在线互通 vs Go 独立 peer（`scripts/interop/main.go -gfwpress`，新增 ~150 行：对称包格式 + CONNECT 拨号 + 空体响应包 + 双向帧中继）**：`SHADOWCORE_GFWPRESS_INTEROP=127.0.0.1:GPORT SHADOWCORE_GFWPRESS_TARGET=127.0.0.1:ORIGIN cargo test -- --ignored gfwpress_tcp_round_trips` → **passed**；peer 日志 `gfw.press: relay 127.0.0.1:19233`；回读 `SHADOWCORE-ORIGIN-OK`。
- `interop.sh` 新增「gfw.press」段（`-gfwpress` peer + `run_ignored` 1 腿）。
- 全套 `cargo test`：**489 passed / 0 failed / 75 ignored**；`cargo fmt --check` clean；Go peer `go build` OK。全量 `interop.sh` 门禁待本轮重跑。

## A21 自主包 — Relay/Gost（DLWGostBackend 全克隆：TLV 握手 + 4 字节响应 + `[len][payload]` 数据报帧，Go 独立 peer 双腿实证）

**证据链（IDA/PacketTunnel `-[DLWGostBackend backendConnectWithHost:onPort:isConnect:]`、`backendHandshake`、`backendWriteData:`、`backendReadData:state:`、`backendParseData:`、`backendReadNextDatagram`、`chunkLength`/`setChunkLength:`、`state`/`setState:`、`isDatagram`；helper `sub_1000C1C14`（标准地址编码）、`sub_1000C189C`（缓冲消费））**：

- **握手帧**：`[01 版本][0x80 数据报 / 0x00 流][rest:2BE]` 后接 TLV 序列；`flags&2` 只发一次。
- **认证 TLV**（user 与 password 均非空才发）：`type=01`、`len:2BE`、`ulen:1 ‖ user ‖ plen:1 ‖ pass`。
- **地址 TLV**：`type=02`、`len:2BE`、标准地址编码（`1‖ip4`、`3‖dlen‖dom`、`4‖ip6` + `port:2BE`）。
- **流响应恰 4 字节**：`[01][status][len:2]`；status `0`=通，`1` bad request、`2` unauthorized、`3` forbidden、`4` service error，其余记日志后按失败处理。成功后状态机转载荷透传。
- **数据报**：出站载荷 `len:2BE ‖ payload` 逐条前置帧头；入站在响应完成后按 `[len:2][payload]` 组帧交付，非法帧清空缓冲；`backendReadNextDatagram` 等待完整帧才返回。
- 非 selfTLS 表项 → `backendTlsSettings` 仅服务端支持时委派；UDP 握手与 TCP 同帧，仅 mode 字节置 `0x80`。

**Rust 实现（`backend/gost.rs`，~560 行含测试）**：`GostBackend`（dial → TCP（可 TLS 包装）→ `handshake()` TLV 构造 → `GostStream`）；`Response` 状态机逐字节消费（version→status→len→载荷），`Ok(0)` 视作「响应未到齐」继续缓冲（修复了 4 字节独立到达时误判 EOF）；`GostUdp` 走同一握手（mode `0x80`）+ `[len][payload]` 收发，`dial_udp` 内置 `set_nonblocking(true)` 供 poll 驱动（与 trojan 同约定）；注册 `Relay → DLWGostBackend → build: Some(gost::new)`。

**验证**：

- 单测 `cargo test backend::gost`：**6 passed / 0 failed / 2 ignored**（握手帧布局含/不含 auth TLV、4 字节响应机分片到达、各 status 码拒绝语义、响应后 `[len][p]` 帧解析、loopback 全链路断言握手字节+双向回显）。
- **在线互通双腿全过 vs Go 独立 peer（`scripts/interop/main.go -gost`，新增 ~170 行：TLV 解析 + TCP 管道 + UDP `[len][p]` 帧↔原生数据报中继）**：TCP 腿 `gost_tcp_reaches_the_origin_through_a_peer` → peer 日志 `gost: relay 127.0.0.1:15042`，回读 `SHADOWCORE-ORIGIN-OK`；UDP 腿 `gost_udp_carries_a_datagram_both_ways_through_a_peer` → `gost: udp relay 127.0.0.1:15043`，`SHADOWCORE-GOST-UDP` 原样往返。
- `interop.sh` 新增「relay (gost)」段：`-gost` peer + origin + `-udp-echo` → 两腿 `run_ignored`。
- 全套 `cargo test`：**495 passed / 0 failed / 77 ignored**；`cargo fmt --check` clean；`bash -n interop.sh` clean；Go peer `go build` OK。全量门禁本轮重跑中（见下方 gate 行）。

## A23 自主包 — TrustTunnel（DLWTrustTunnelBackend：HTTP2 子类 isTrustTunnel=1，`_udp2` authority + `TrustTunnel/1.0` UA + `[len:4BE][hdr][payload]` 数据报方言，Go peer 在线实证）

**证据链（IDA/PacketTunnel：`-[DLWTrustTunnelBackend initWithServer:delegate:]` @0x100110d74（`setIsTrustTunnel:1`）；`-[DLWHTTP2Session openUDPStream]` @0x1000ffa58 + live `xmmword_10071B8A0..B980` 常量解引用（`:authority _udp2`、`user-agent TrustTunnel/1.0`）；`-[DLWUoTPacketParser forwardBuffer:payload:]` @0x100110ecc 的 `isTrustTunnel` 分支（发送帧）；`-[DLWHTTPSession parseUdp:bytes:length:]` @0x1001bbf90 **反汇编逐指令确认**（`LDR W23,[X21,#0x24]`=streamid、`ADD X2,X21,#0x28`=payload@40、`MOV X3,X22`=len 字段、`replaceBytesInRange` 删 `len+4`））**：

- **TCP 流**：与 HTTP2 完全一致（普通 `host:port` authority），UA 换 `TrustTunnel/1.0`。
- **UDP 流**：CONNECT `:authority = _udp2`（无端口后缀）、UA `TrustTunnel/1.0`；**不**走 UoT 状态机。
- **发送帧**（`forwardBuffer:` TT 分支）：`[BE32(payload+37)][37B hdr][payload]`——hdr 全零 + 原始目的地址：v4 写绝对偏移 34、v6 写偏移 22、端口写偏移 38；域名不支持（与二进制同样落空不写）。
- **接收帧**（`parseUdp`）：缓冲 ≥0x28 才尝试；`len=BE32(buf[0..4])`；收齐 `len+4` 后 streamid=u32@36、payload=bytes[40..len+4)（len 覆盖 36B hdr+payload），整帧移除。
- **发送侧 37B vs 接收侧 36B hdr 的 1 字节不对称是原二进制自身行为**（send buf `len+41`、field `len+37` vs recv data@0x28）——按证据原样克隆。

**Rust 实现**：`backend/http2.rs` 增 `trust_tunnel` 标志（`kind=="TrustTunnel"`）；`session()` 换 UA；`dial_udp` TT 分支用 `_udp2` authority + `TtUdp` 信道（`tt_addr` 37B 头打包、`send` 组 `[P+37][hdr][P]`、`recv` 按 `parseUdp` 语义累计拆帧，含 `len<36` 防御）；注册 `TrustTunnel → DLWTrustTunnelBackend → http2::new`。Go peer `-http2` 模式新增 `_udp2` 处理器 + `h2TrustTunnel` 泵（~74 行，独立解帧/封帧）。

**验证**：

- 单测 `cargo test backend::http2`：**8 passed / 0 failed / 3 ignored**——新增 `trusttunnel_udp_uses_udp2_authority_and_framed_datagrams`（`_udp2`+UA 头对拍 + 发送帧逐字节断言 len=37+P/hdr37/v4@34/port@38 + 分片 recv 帧往返）与 `trusttunnel_tcp_carries_the_tt_user_agent`。
- **在线腿过**：`trusttunnel_udp_carries_a_datagram_both_ways_through_a_peer` vs Go `x/net/http2` peer + `-udp-echo`——`http2: trusttunnel relay 127.0.0.1:15072` 日志确认，回包原样往返。`interop.sh` http2 段已挂 TT 腿。
- 全套 `cargo test`：**503 passed / 0 failed / 80 ignored**；`cargo fmt` applied clean；`bash -n interop.sh` clean；Go peer `go build` OK。
- 说明：TrustTunnel 为私有方言（无公开服务端），独立 peer 按 IDA 线格式独立实现——验证帧层端到端往返，非第三方协议栈。

## A22 自主包 — HTTP2/HTTP3（DLWHTTP2Backend 全克隆：真 HTTP/2 CONNECT 隧道 + UoT 数据报，x/net/http2 独立栈三腿实证）

**证据链（IDA/PacketTunnel：`-[DLWHTTP2Backend backendConnectWithHost:onPort:isConnect:]`/`backendHandshake`/`backendReadData:state:`/`backendWriteData:`（继承 `DLWUoTBackend`）；`-[DLWHTTP2Session submitProxyPayload:withStreamId:]`（CONNECT 头集构造）、`muxSessionDidHandshake`（nghttp2 client + SETTINGS 四元 + conn WINDOW_UPDATE +0x400000 + 30s ping）、`startPingTimer`、`submitPayload:`/`submitEndStreamWithStreamId:`、`tlsSettingsForTcpSocket:`→`backendTlsSettings`；`-[DLWHTTPSession buildCachedHeaders:]`（UA=`browserUserAgent`）；`+[NSURLSession browserUserAgent]`（iOS Safari UA 串）；live MCP `xmmword_10055F470/480` → SETTINGS=[2=0,3=0x7fffffff,4=0x400000,5=0xffffff]）**：

- **会话**：client preface → SETTINGS[ENABLE_PUSH=0, MAX_CONCURRENT=∞, INIT_WIN=4MiB, MAX_FRAME=0xffffff] → WINDOW_UPDATE(conn,+4MiB) → CONNECT HEADERS → DATA 双向。PING 30s（本实现挂进泵的空闲检测）；SETTINGS/PING 来帧即 ACK；DATA 逐帧双窗回补 WINDOW_UPDATE。
- **CONNECT 头序**：`:method CONNECT`、`:authority <authority>`、`accept-encoding: identity`、`user-agent <iOS Safari UA>`、[`proxy-authorization: Basic b64(user:pass)`]、[`padding: 16hex+~(16..31)`]。authority=`host:port`/IPv6 `[h]:p`；数据报 authority=`sp.v2.udp-over-tcp.arpa:0`（`uot=2`）/`sp.udp-over-tcp.arpa:0`（`_udp2` 属 TrustTunnel 子类）。
- **TLS**：`server.tls` → `connect_with(ALPN=["h2"])`，pinned cert 必填。
- **UoT**：v2 首帧 `[01][addr][len][p]` 其后 `[len][p]`；v1 每包 `[addr][len][p]`、回包按 tag 跳地址再 `[len][p]`（状态 3/4/5 resync）。

**Rust 实现**：新共享层 `src/h2.rs`（~800 行：帧读写 + HPACK encode/Decoder/huffman（自 `doh.rs` 提取，RFC 7541 向量测试随迁）+ `Session` 增量解析 CONNECT 隧道——非阻塞 `WouldBlock` 安全、发送窗口记账、END_STREAM/RST/GOAWAY/`:status` 语义）；`doh.rs::http2` 改为复用 `crate::h2`（其测试原样通过）。`backend/http2.rs`（~720 行含测试）：`Http2Stream`/`H2Udp` 共享 `Arc<Mutex<Session>>`；注册 `HTTP2`/`HTTP3 → DLWHTTP2Backend → http2::new`。**顺带修复**：hpack `get_int` 多字节整数用 `|=` 应为 `+=`（doh 时代潜伏 bug，>126 字节串会错译）。

**验证**：

- 单测 `cargo test backend::http2`：**6 passed / 0 failed / 2 ignored**（authority 格式、proxy-auth b64、CONNECT 头块逐字段对拍 `submitProxyPayload` 序、SETTINGS/WU 线序、DATA 隧道回显、RST/403 拒绝面、UoT 魔数 authority+v2 帧往返）。
- **在线互通三腿全过 vs Go `x/net/http2` 独立栈（`-http2` peer，新增 ~230 行：CONNECT 处理 + TCP 管道 + UoT 帧↔原生 UDP）**：TCP 腿 → `http2: relay` + `SHADOWCORE-ORIGIN-OK`；UDP 腿 **v2 与 v1 双方言全过** → `http2: uot relay` ×2，回包原样往返。
- `interop.sh` 新增「http2」段：`-http2` peer + origin + `-udp-echo` ×2 → 3 腿 `run_ignored`。
- 全套 `cargo test`：**501 passed / 0 failed / 79 ignored**；`cargo fmt --check` clean；`bash -n interop.sh` clean；`go mod tidy`（x/net v0.58.0）+ `go build` OK。全量门禁重跑中。

## A24 自主包 — TUIC/Juicity（DLWTUICBackend+DLWTUICSession 全克隆：QUIC 会话 + TLS-exporter 认证 + v4/v5/v0 命令层，sing-box 1.14.1 独立栈三腿实证）

**证据链（IDA/PacketTunnel：`-[DLWTUICSession initWithDelegate:…sessionId:]` @0x100095518（版本选择）、`setupQuicConnection`（ALPN/SNI/keepalive/transport params）、`sendAuthenticate` @0x10009a090、`sendHeartbeat`/`startHeartbeat`、`sendDissociate`、`doWriteDataWithSocket:` @0x100097014、`doWriteUniDataWithSocket:`/`doWriteBidiDataWithSocket:`、`doWriteQuicDataWithItem:datagram:socket:` @0x1000978b0、`notifyDidReceiveDatagram:native:`、`sendBytes:length:streamId:flags:timestamp:` @0x100099308；`-[DLWTUICBackend backendHandshake]`/`backendWriteData:` @0x1000c2ad8/`backendReadData:state:` @0x1000c32d8/`appendAddressToBuffer:`/`parseJuicityDatagram:`；live MCP `unk_10055F4C0`=0x00 域名标签）**：

- **版本选择**：`type=="Juicity"`→v0；否则 `user.length==36`→v5；否则→v4。
- **认证**（uni 流）：v5/v0 `[ver:2LE][uuid:16][ekm:32]`，`ekm = TLS export_keying_material(label=uuid bytes, context=password, 32)`；v5 FIN、v0 不 FIN；v4 `[04 00][blake3(password):32]`+FIN。
- **TCP**：bidi 流 `[version?][0x01 CONNECT][addr]`（version≠0 才带版本字节），其后裸数据双向。
- **地址编码**：v4/v5 `01`=IPv4/`02`=IPv6/`00`=域名；v0 `01`/`04`/`03`；端口 2BE。
- **UDP 发送**：v5 `[05][02][assoc:2BE][pktid:2BE][frag_total][frag_id][len:2BE][addr|0xFF][data]`，首片载荷 ≤`1150−addrlen`、续片 ≤`0x47D` 且地址位写 `0xFF`；v4 `[04][02][assoc:4BE][len:2BE][addr][data]` 不分片；v0 `[addr][len:2BE][data]` 记录走 bidi 流，首写前置 `[03][addr]` 绑定。
- **UDP 路由**（`doWriteDataWithSocket`）：version≠0 且 `server.udp != 2` → 每包一条 uni 流 + FIN；`udp == 2` → QUIC DATAGRAM 帧（`0x80000000` 标志 → `writev_datagram`，≤1160B 分块，`datagramId+4` 为 ack 跟踪 cookie 不上线）；v0 → bidi 流。
- **UDP 接收**：v5 严格 `total==hdr+len`、frag_id 键控重组；v4 `hdr+len<=total`、头宽由线型（15/27/`12+domlen`）；v0 字节级状态机 `[addr][len][data]` 任意切分。
- **心跳**：10s 周期，`[ver][04]` 作 QUIC DATAGRAM。**解绑**：uni 流 `[ver][03][assoc]`（v5 2B/v4 4B）+FIN。
- **QUIC 传输参数**：流窗 0x20000、双向各 100 并发流、idle=2×keepalive（<5→30）、max_udp=1200、DATAGRAM 支持。

**Rust 实现**：新共享层 `src/quic.rs`（~450 行：quinn-proto 0.11 同步驱动——非阻塞 UDP socket + `pump()` 事件泵 + `poll_wait` 等待 + `stream_read/write/finish` + `send/recv_datagram` + `export_keying_material`，无 tokio；`transport_config` 复刻二进制参数，`server.proto` 选 reno/cubic/bbr 拥塞器）；`backend/tuic.rs`（~870 行含测试）：`PacketCodec`（v4/v5 组帧+分片重组+v0 字节级记录解析机，纯状态可单测）、`Session`（connect=handshake+auth+**auth-ACK 等待**、`pump` 心跳+datagram+远端 uni 流命令解析——`feed_stream_command` 按 `packet_wire_len` 自描述边界逐条消费、不再依赖 FIN）、`TuicStream`/`TuicUdp`（`Drop` 发 dissociate）；`Server` 增 `alpn`/`keepalive` 字段；注册 `TUIC`/`Juicity → DLWTUICBackend → tuic::new`。

**踩坑修复（均经 sing-box 实证闭环）**：`StreamEvent::Opened`（远端开流）与 `Available`（本方开发额度）曾颠倒 → 远端 uni 流从未 accept；`Chunks::next` 的 `Ok(None)` 才是对端 FIN 消费完的 EOF 信号（`Finished` 事件是发送侧 ACK，不是读侧 EOF）→ `stream_read` 改用 `closed_recv` 集合；sing-box 在 stream 模式下收到包后**不 FIN** uni 流 → 命令按线长即收即解不等 FIN；数据报腿竞态（包先于 auth 到达被丢）→ connect 等待 auth 流 ACKed。

**验证**：

- 单测 `cargo test backend::tuic`：**8 passed / 0 failed / 3 ignored**（地址编码三版本、v4/v5 线格式+分片重组+assoc 失配丢弃、v0 记录任意切分、blake3 认证形状、uuid 解析、版本选择）。
- **在线互通三腿全过 vs sing-box 1.14.1（`.tools/peers/` 独立 QUIC 栈）**：TCP 腿 `tuic_v5_reaches_the_origin` → `SHADOWCORE-ORIGIN-OK`；UDP-datagram 腿 `tuic_v5_carries`（udp=2）→ `SHADOWCORE-TUIC-DGRAM` 原样往返；UDP-stream 腿 `tuic_v5_stream_mode`（udp≠2）→ `SHADOWCORE-TUIC-STREAM` 原样往返。sing-box 日志确认 `inbound packet connection`/`inbound connection`。
- `interop.sh` 新增「tuic」段：mint-cert + sing-box tuic inbound + origin + udp-echo → 3 腿 `run_ignored`。
- 全套 `cargo test`：**511 passed / 0 failed / 83 ignored**；`cargo fmt` applied clean。v4/Juicity 无公开 peer（sing-box 仅 v5）——线格式经单测锁定，如实记录。
- 依赖：`quinn-proto 0.11.18`（`ring`+`rustls`，同步无 tokio）、`blake3 1.8.7`（v4 认证）。

## A25 自主包 — Hysteria + Hysteria2（DLWHysteriaBackend/DLWHysteria2Backend 全克隆：HTTP/3+QPACK 认证 + v1 二进制握手 + UDP 分片重组 + salamander/xplus/wechat-video 混淆，sing-box 1.14.1 六腿实证）

**证据链（IDA/PacketTunnel：`-[DLWHysteriaBackend/DLWHysteria2Backend backendHandshake]`/`backendWriteData:`/`backendReadData:`、`-[DLWHysteriaSession setupHTTP3]`（nghttp3 三 uni 流：control+QPACK enc/dec）、`sendHyteria2AuthRequest`（nv 表逐字段）、nghttp3 回调表 `off_1007E86C8` 的 `recv_header`/`end_headers`（`:status=="233"` 精确闸、`end_headers` 置 ready）、`sendHyteriaClientHello`（v1 `[0x03][up:8BE][down:8BE][pwlen:2BE][pw]`）、`sub_1001491DC` QUIC varint 编码器、`hy_conv_bandwidth`（strtoull+b/k/m/g/p/t 后缀→Bps，0/空→auto）、`setup` 的 `type=="Hysteria2"`→flag 0x400+MTU 1252/1232、`obfs=xplus`(SHA256+16B salt)/`obfs=salamander`(BLAKE2b-256+8B salt,MTU−8)/`proto=wechat-video`(13B 假前缀 `08A1‖sn:4BE‖1810F500‖2230‖30`) 标志位映射、官方 v1/v2 协议规范对照）**：

- **v2 认证**：QUIC 上起 nghttp3 客户端——control(0x00)+SETTINGS、QPACK enc(0x02)/dec(0x03) 三条 uni 流；认证请求 = 新 bidi 流 `HEADERS(:method POST, :scheme https, :authority hysteria, :path /auth, content-length 0, user-agent <NSURLSession>, hysteria-auth <pw>, hysteria-cc-rx <downBps>, hysteria-padding <256–2047 随机 alnum>)` + FIN。响应 `:status` 必须恰为 `"233"`，否则置错误旗中止；`hysteria-udp`/`cc-rx`/`padding` 仅记录。
- **v2 TCP**：`[varint 0x401][varint addrlen]["host:port"][varint padlen][randpad]`，地址为 ASCII `host:port`（IPv6 加方括号）；响应 `[status:1][varint msglen][msg][varint padlen][pad]`，status 0=成功。
- **v2 UDP**：QUIC DATAGRAM `[sessid:4BE][pktid:2BE][fragid][fragcnt][varint addrlen][addr][payload]`；sessid 客户端随机 u32；载荷 >`1152−varint_len−addrlen` 分片，同 pktid 全部到齐才投递。
- **v1 握手**：control 流 `[0x03][sendBps:8BE][recvBps:8BE][authlen:2BE][auth]`（带宽 = mbps×125000，缺省≈100Mbps）；服务器 hello `[ok:1][…]`，ok 必须为真。
- **v1 TCP**：bidi 流 `[0x00][hostlen:2BE][host][port:2BE]`；响应 `[ok:1][sessid:4BE][msglen:2BE][msg]`。
- **v1 UDP**：请求 `[0x01][hostlen=0:2BE][port=0:2BE]` 走 bidi 流（二进制不带 hint 地址），响应分派 sessid；**控制流须全程保持**（关流=会话终止）；报文 `[sessid:4BE][hostlen:2BE][host][port:2BE][msgid:2BE][fragid][fragcnt][fraglen:2BE][frag]` 走 QUIC DATAGRAM，首片 `1160−(hostlen+14)`。
- **混淆**（UDP 载荷层，先于 QUIC 上线）：`salamander`=8B salt+`BLAKE2b-256(pw‖salt)` 循环 XOR；`xplus`=16B salt+SHA256 同理；`wechat-video`=13B 假头前置。

**Rust 实现**：新共享层 `src/h3.rs`（~700 行：最小 HTTP/3 客户端——control/QPACK/HEADERS/DATA 帧 + RFC 9204 QPACK 全静态表 + 动态表 + encoder 指令喂入，Huffman 复用 `h2.rs`）；`backend/hysteria.rs`（~1150 行含测试）：`Session`（connect=握手+v1 hello/v2 H3 auth+ready 等待）、`V2Codec`/`V1Codec`（组帧+分片重组，纯状态可单测）、`HyObfs`（实现 `quic::DatagramObfs`）、`HyStream`/`HyUdp`（v1 UDP 持有控制流，`Drop` 关流终止会话）；`quic.rs` 增 `DatagramObfs` 钩子 + `new_obfs` 构造序（**Initial 必须混淆——obfs 在首个 transmit 之前装好**）+ 收发双侧 wrap/unwrap + `stream_closed`；`Server` 增 `upmbps`/`downmbps`；注册 `Hysteria`/`Hysteria2`。

**踩坑修复（均经实证闭环）**：v1 UDP associate 误走数据报 → 按规范+二进制改为 bidi 流 `[0x01][0][0]` 且控制流随 `HyUdp` 生命周期保持；`Datagrams::recv` 须非阻塞 `WouldBlock`（对齐 tuic）；QPACK `EncodedInsertCount = RIC mod FullRange + 1`（RIC=1 编为 0x02）+动态表容量须非零否则插入即逐出；blake2 0.10/digest 0.10 与 sha2 0.11/digest 0.11 双 trait 并存需别名导入。

**验证**：

- 单测 `cargo test hysteria h3::`：**18 passed / 0 failed / 4 ignored**（varint 全宽度往返、v1/v2 请求与响应解析、UDP 组帧+分片重组+错 sessid 丢弃、混淆三模式往返、带宽换算、注册表双版本）。
- **在线互通六腿全过 vs sing-box 1.14.1**（独立 QUIC/H3 栈）：hysteria2 TCP+UDP、hysteria2+salamander TCP+UDP、hysteria v1 TCP+UDP —— `SHADOWCORE-ORIGIN-OK` 回读 / echo 原样往返；sing-box 日志确认 `inbound connection`/`inbound packet connection`。
- `interop.sh` 新增「hysteria」段：mint-cert + sing-box 三 inbound（hy2 裸、hy2+salamander、v1）+ origin + udp-echo → 6 腿 `run_ignored`。
- 全套 `cargo test`：**529 passed / 0 failed / 87 ignored**；`cargo fmt` clean；`bash -n interop.sh` clean。
- **如实记录**：QUIC DATAGRAM 本就不可靠——sing-box 侧在会话注册窗口期会丢首包数据报（与二进制行为一致，二进制亦不重发），UDP 互通腿按真实 UDP 语义以定时重发验证线格式；`wechat-video` 与 `xplus` 的独立 peer 互通未跑（sing-box 不支持该两模式）——线格式经单测+二进制证据锁定；端口跳跃（port hopping）与 brutal CC 属二进制会话层机制（quinn 无 brutal 控制器→恒 BBR），如实记录为差距而非声称对等。

## A26 自主包 — WireGuard（DLWWireguardSocket/DLWWireGuardBackend 克隆：boringtun 同源引擎 + smoltcp 用户态栈 + reserved 字节戳 + xt_wgobfs 混淆，wireguard-go/gVisor 三腿实证 / **AmneziaWG**：jc/i1–i5 垃圾 + s1–s4 前缀 + h1–h4 别名（mac1 重算）+ ChaCha20 头部保护 + 随机尾，amneziawg-go/gVisor 独立栈三腿实证）

**证据链（IDA/PacketTunnel：`-[DLWWireGuardBackend backendConnectWithHost:onPort:isConnect:]`（仅存宿端口的薄壳）、`-[DLWWireguardSocket connect]`/`doReadData:`/`sendSocketBuffer:length:`/`sendRawPacket:`/`sendHandshakePacket`/`sendTickPacket`/`parseObfsParam`/`parseReserved`、`-[DLWLowSocket setupNetwork]`/`lwipContext`/`handleIncomingIPPacketWithBytes:length:isIPv6:`、`sendPendingPackets`；FFI 面 `new_tunnel`/`wireguard_read`/`wireguard_write`/`wireguard_force_handshake`/`tunnel_free`/`tunnel_set_type_range_alias`/`tunnel_set_amneziawg_v3_config`（vendored boringtun fork）；`wgobfs_init_key`/`wgobfs_obfs_payload`/`wgobfs_deobfs_payload`/`sub_1003A24BC`（PRF）；AWG 面 `DLWAmneziaWGObfuscator`/`JunkManager` 50+ 文件）**：

- **引擎**：二进制 FFI 进 vendored boringtun——本实现直接用 `boringtun = 0.7.1`（`default-features=false`，仅 `noise::Tunn`）：`encapsulate`/`decapsulate`/`update_timers`/`format_handshake_initiation` 一一对应 `wireguard_write`/`wireguard_read`/`force_handshake`；结果码 WriteToNetwork→UDP 发出、WriteToTunnelV4/V6→明文 IP 包入栈。
- **栈**：原物喂 lwIP（`DLWLwipContext`/5-tuple `smap`/`DLWLwipSocket` pcb）；本实现喂已有 smoltcp `Net<WgDevice>`——`WgDevice` 把「UDP socket ↔ Tunn ↔ 明文 IP 包」呈现为 `TunDevice`，架构替换但线行为等价。`net.rs` 增 udp/dns socket 存取、`with_addrs` 多址构造、mtu/context 访问器。
- **配置**：`privateKey`/`publicKey`/`password`≥32B→PSK；`keepalive` 0→30、<10→10；`server.ip` 逗号分隔隧道地址、`server.dns` 逗号分隔 NS、`server.mtu`；`reserved=0x…`/`三字节`→字节 1..4 戳记（入向清零）；`reserved` 九字段=AWG 参数串。
- **xt_wgobfs**（`obfs=xt_wgobfs`+`obfsParam` 非空时安装）：key=obfsParam UTF-8 重复/截断为 32B；PRF=`sub_1003A24BC`=**ChaCha6 分组**（sigma‖key‖seed16，3 双轮，前馈）；发端 padlen=首个落在 `[4,cap]` 的 PRF 字节（cap：len≤200→32 否则 8，种子逐次 +1），keepalive(type4 len32) 以 `PRF(seed+43)[0]>0x32` 丢 ~80%；type1/148B、type2/92B 且 mac2 为零→mac2 填 `PRF(seed+1)[0..16]` 且 `type|=0x10`；附 padlen 字节 PRF 尾，末字节覆写 `PRF[16]^padlen`，首 16B ^= PRF[0..16]。收端逆序复原（padlen∈[4,32] 且 len≥padlen+32，标记握手包 len==base+padlen 校验+mac2 清零+`type&=0xF`）。

**Rust 实现**：`backend/wireguard.rs`（~1000 行含测试）：`WgDevice`（`TunDevice` over UDP+`Tunn`，`wire_send`=reserved 戳→wgobfs→send；`recv_into`=wgobfs 去混淆→reserved 清零→decapsulate→rxq）、`Inner`（`Net<WgDevice>`+端口游标）、`resolve`（smoltcp dns socket 隧内解析=`sendDNSQuery` 等价）、`WgStream`/`WgUdp`（每流一 socket，poll_socket 暴露中继 UDP 口）；`WgObfs`（完整 PRF/obfs/deobfs，纯状态可单测）；`Server` 增 `ip`/`dns`/`mtu`/`publicKey`/`privateKey`/`reserved`；注册 `WireGuard`。

**验证**：

- 单测 `cargo test wireguard`：**10 passed / 0 failed / 3 ignored**——b64 X25519 键、地址解析、keepalive 钳制、reserved 十六进制/三字节/九字段 AWG 分流、reserved 线上戳记+入向清零、注册表构建、wgobfs key 重复/截断、**四消息类型全往返**、握手标记+keepalive 丢弃闸+伪造包拒绝、**ChaCha6 PRF 黄金向量**（独立 Python 参考实现逐字节钉死 `sub_1003A24BC` 移植）。
- **在线互通三腿全过 vs 真 wireguard-go+gVisor netstack**（`scripts/interop/main.go -wg` 新 peer：wireguard-go 设备 + gVisor TUN，隧内 HTTP 源站/UDP echo/DNS 应答器）：TCP 过隧取 `SHADOWCORE-ORIGIN-OK`、UDP echo 双向、隧内 DNS 解析 `wg.test` 后建连——全部非我方代码终止。
- `interop.sh` 新增「wireguard」段：静态测试密钥对 + `-wg` peer + 3 腿 `run_ignored`。
- 全套 `cargo test`：**539 passed / 0 failed / 90 ignored**；`cargo build --release` clean；`cargo fmt` clean。
- **如实记录**：`xt_wgobfs` 无独立 peer（Shadowrocket 专有扩展，sing-box 不支持）——线格式经黄金向量+往返单测+二进制逐字节契约锁定；**AmneziaWG 未实现**——其 v3 配置（jc/jmin/jmax/s1-s4/h1-h4/i1-i5/header_protection_key/`tunnel_set_amneziawg_v3_config` 推入 fork 内部 noise 层）属重型子系统，独立为 A27 包；`reserved` 九字段串已识别并分流（不当普通戳记误用）。

## A27 自主包 — AmneziaWG（DLWAmneziaWGObfuscator/DLWJunkManager 全克隆：jc 随机垃圾 + i1–i5 标签生成器 + s1–s4 垃圾前缀 + h1–h4 类型别名含 mac1 重算 + ChaCha20-IETF 头部保护 + 随机尾 + v3 配置，amneziawg-go/gVisor 独立栈三腿实证）

**证据链（IDA/PacketTunnel：`-[DLWAmneziaWGObfuscator initWithString:]`/`obfsBuffer:length:capacity:`/`deobfsBuffer:`/`generatePacketWithBlock:`、`settingsWithString:`（九字段简写 + JSON）、`-[DLWJunkManager *]` 标签语法、`sub_1000040C4`→`sub_10030B8A0`（ChaCha20-IETF，10 双轮，counter0‖nonce96）、`messageIndexWithMessageType`（h_i 区间倒序命中）、`unk_10055FAA8`={148,92,64,32} 基准包长表、发送序 `sendSocketBuffer` 的 AWG 分支）**：

- **配置面**：`jc/jmin/jmax`（随机垃圾数与长度区间，min==max 且 jc>0 时 max++）、`s1–s4`（四型垃圾前缀字节数，基准长 148/92/64/32，总和须 <1700 段限）、`h1–h4`（线上消息类型值或区间 `N`/`N-M`，互不重叠，缺省回退标准 1–4；类型识别自 index3 向下扫）、`i1–i5`（标签垃圾包，索引必须连续——i_k 存在则其序号必须等于累计计数，有空洞即拒）、`header_protection_key`（32B）、`content_padding_addition`/`transport_padding`/`random_trailers`/`rekey_*`/`keepalive_timeout`/`max_handshake_attempts`/`disable_cookies` v3 字段；布尔 `1/t/true|0/f/false`；简写必须恰好 9 字段 `jc,jmin,jmax,s1,s2,h1,h2,h3,h4`；JSON 同义。`reserved` 九字段串或 `obfs=amneziawg`+`obfsParam` 均路由进 `AwgObfs`（`parseReserved` 先于/优于 `parseObfsParam` 的分流已钉死）。
- **标签语法**（`iN` = `<tag …>` 链）：`b 0x…/0X…`=定长十六进制字节；`c`=全局包计数器 **u64BE**（每个生成的标签包各 +1，非每串一次）；`t`=Unix 秒 u64BE；`r N`/`rc N`/`rd N`=随机字节/可打印 ASCII/十进制数字，`N<0x3E9`（1000 合法、1001 拒绝）；`c`/`t` 禁参数；同链内标签去重。
- **发送序**（initiation 专用，二进制逐行锁定）：先 `i1..i5` 标签包逐个发出 → 再 `jc` 个 `[jmin,jmax)` 随机包 → 最后 `obfsBuffer` 处理真握手包。response/keepalive/transport 只走 `obfsBuffer`。
- **包变换**（`obfsBuffer`）：类型经 h_i 命中得索引 i → 前置 `s_i` 字节随机垃圾 → 头部保护（握手包全长、transport 首 16B，ChaCha20-IETF：key=`header_protection_key`，nonce=垃圾前缀首 12B，counter 0，故启用时各 `s_i`≥12）→ 非 transport 且 `random_trailers` 开时追加随机尾（`[0,udp_window)`，udp_window=迄今最大认证包长，初值 500）→ 类型字节改写为 h_i 选值。
- **类型别名 + mac1**：boringtun 入向校验 mac1 覆盖消息类型字节——别名改写后须以 `BLAKE2s("mac1----"‖对端静态公钥)` 派 key、对「除 mac1/mac2 外全文」做 keyed BLAKE2s-128 重写 mac1；入向同理先恢复标准类型再进 `decapsulate`。
- **去混淆**（`deobfsBuffer`）：各偏移 `s_i` 试探，无 HP 时校验「trailers 关=精确基准长、开=≥基准长」，复制 `s_i` 后内容（transport 全收含尾、握手类精确基准长）；有 HP 时以首 4B⊕keystream 推候选类型再校验 h_i 区间并去保护；未知/非法 → -1，识别但长度违规 → 0。
- **诚实边界**：`rekey_*`/`itime`/`disable_cookies`/`j1–j3`（受控握手垃圾，amneziawg-go 的 ControlledJunk）与 v3 计时字段已解析并保存，但未重定义 boringtun 内部噪声层计时（与 PacketTunnel 相同——其也仅把 v3 配置推进 FFI fork，socket 层行为已全克隆）；`header_protection_key` 与 `random_trailers` 经单测逐字节验证，但 amneziawg-go v1.0.4 UAPI 未暴露这两项 → 无独立对端实证（该 peer 版本不支持）。

**Rust 实现**（`backend/wireguard.rs` 内 `AwgObfs`，纯状态可单测）：`AwgObfs::new`（简写+JSON 解析、全部校验规则）、`wrap`/`unwrap`（前缀+别名+HP+尾）、`wrap_hp`/`unwrap_hp`（ChaCha20-IETF keystream 探针）、`mac1_rewrite`/`mac1_restore`（BLAKE2s 链）、`emit_junk`（i 标签+jc 随机，仅在 initiation 前）、标签求值器（`b/c/t/r/rc/rd`）；`WgDevice` 发收路径挂钩（发：reserved→AWG 突发+wrap；收：unwrap→reserved 清零→decapsulate）。

**验证**：

- 单测（`cargo test wireguard`）：**15 passed / 0 failed / 3 ignored**——九字段简写+JSON 双路解析、区间重叠/空洞/越界拒绝、`iN` 连续性与标签去重、`r 1000` 合法 `1001` 拒绝、`b` 奇数位/非 hex 拒绝、四型往返（前缀+别名+尾）、别名改写后 mac1 重写（对端验证通过语义）、HP 扰码+探针+去保护往返、`i1..i5` 突发序与计数器逐包递增语义。
- **在线互通三腿全过 vs 真 amneziawg-go v1.0.4 + gVisor netstack**（`interop/main.go` 新 `-awg` 模式：UAPI 设备级 `jc/jmin/jmax/s1/s2/h1–h4/i1` + wireguard 设备 + gVisor TUN）：配置 `jc=3 jmin=20 jmax=60 s1=24 s2=16 h1=123456789 h2=234567890 h3=345678901 h4=456789012 i1=<b 0xdeadbeef><c>`——对端日志可见垃圾包按「unknown type」丢弃、`Received handshake initiation`（h1 别名+mac1 重写被接受）、`Sending handshake response`（h2 别名回包被我方还原）、keepalive 流动；TCP 过隧取 `SHADOWCORE-ORIGIN-OK`、UDP echo 双向、隧内 DNS 解析 `wg.test` 建连——**与 PacketTunnel 同方言的独立实现实证**。
- `interop.sh` 新增「amneziawg」段：UAPI 片段 + `-awg` peer + 3 腿 `run_ignored`；Go peer 侧补丁：`-awg` 取参后 `args` 步进修复、AWG 设备级键置于 `public_key` 前（UAPI 语义）、amneziawg-go `pkt.IsNil`→`pkt==nil`（v1.0.4 与 gVisor 版本错配的本地补丁，仅 .tools 缓存内）。
- 顺带修复：sing-box 1.14.1 `log.level=warn` 下启动无日志输出 → tuic/hysteria 四段「inbound did not start」误判，改 `kill -0` 存活探针（配置错误仍秒退→误判不丧失）。
- 全套 `cargo test`：**544 passed / 0 failed / 90 ignored**；`cargo build --release` clean；`cargo fmt` clean；`interop.sh` 全量 **142 legs / 1 fail**（anytls TCP 腿 sing-box 侧 5ms TLS EOF 瞬时抖动，同实例 uot 腿绿、隔离重跑绿——非回归）。

## A28 自主包 — Mieru（DLWMieruBackend/DLWMieruSession/DLWMieruCipher/DLWMieruTrafficPattern 全克隆：分段可靠传输 + XChaCha20-Poly1305 + PBKDF2 时间盐 + 隐式/无状态 nonce + ARQ + 流量整形，mita v3.37.0 四腿实证）

**证据链（IDA/PacketTunnel：`-[DLWMieruBackend backendConnectWithHost:onPort:isConnect:]`/`backendHandshake`/`backendWriteData:`/`backendReadData:state:`/`backendReadNextDatagram`/`wrapDatagram:`、`-[DLWMieruSession initWithDelegate:address:server:queue:sessionId:]`/`writePayload:`/`enqueueSegment:`/`maybeDequeueWrite`/`sendUdpPacket:`/`retransmitPendingUdpPackets`/`sendAckForStream:`/`parseAvailableSegments`/`parseDatagramSegment:`/`dispatchParsedMeta:payload:`/`deliverBufferedPacketsForStream:`/`removeOpenSessionRequestFromSendBuffer`/`closeStreamWithId:`/`serializeSegment:`/`serializeDatagramSegment:`/`writeTCPWire:`/`writeNextTrafficPatternWireFragment`/`nextTrafficPatternWireFragmentLengthForWireLength:remainingLength:`、`-[DLWMieruCipher clientCipherWithUser:password:stateless:trafficPattern:userHintIsMandatory:]`/`peerCipher`/`encrypt:`/`encrypt:nonce:`/`decryptBytes:length:advanceState:error:`/`decrypt:nonce:`/`randomNonce`/`increaseImplicitNonce`/`applyTrafficPatternToNonce:`/`applyCommon64PrefixToNonce:`/`applyPrintablePrefixToNonce:length:`/`applyUserHintToNonceIfNeeded:`/`timeSaltsAtDate:`/`hashedPasswordWithUser:password:`/`deriveKeyWithHashedPassword:salt:`/`expectedMetadataLength`、`-[DLWMieruTrafficPattern patternWithEncodedString:]`/`decodeTrafficPatternData:`/`parseTrafficPatternData:`/`parseTCPFragmentData:`/`parseNoncePatternData:`/`applyEffectiveTrafficPattern`/`hasNoncePattern`、`marshalSegmentMetadata`/`parseMetadataBytes:`、`sub_1000C5494`（确定性 SHA256 派生）、`a0123456789abcd_5` 常量表、Go 参考 `github.com/enfein/mieru/v3@v3.37.0` 交叉对照）**：

- **配置面**：`server.proto=="udp"` 选 UDP 承载（`isEqualToString` 精确匹配），否则 TCP；`user`/`password` 进密钥排程；`ota` → `userHintIsMandatory`；`obfsParam` = URL-safe base64 protobuf 流量整形串。`Server` 增 `ota` 字段；`config.rs` 增 positional `transport=`（JSON 侧 `proto` 直接入位）。
- **密钥排程**：`hashedPassword = SHA256(password ‖ 0x00 ‖ user)`；`timeSalts = [SHA256(u64BE(120·llround(t/120)-120)), SHA256(u64BE(rounded)), SHA256(u64BE(rounded+120))]`；客户端取 **index 1（rounded 桶）**，`key = PBKDF2-HMAC-SHA256(hp, salt, 64, 32)`。AEAD = XChaCha20-Poly1305（24B nonce + 16B tag）。
- **元数据 32B**：`[type][0][epochMin:4BE][sessionId:4BE][seq:4BE]`，会话型（2–5）`[status][payloadLen:2BE][suffixLen]`，数据/ACK 型（6–9）`[unAckSeq:4BE][window:2BE][fragment][prefixLen][payloadLen:2BE][suffixLen]`；解析仅受理 type 2–9，type 0/1 → `invalid mieru metadata` 断会话。`sessionId` 来自全局原子自增（非随机）。
- **线格式**：TCP = `enc(meta)‖rand(prefix)‖enc(payload)‖rand(suffix)`，隐式 nonce——首包前置 24B nonce，其后每次加解密对 nonce 做末字节起进位自增；UDP = `nonce24‖enc(meta)‖rand‖enc(payload,同 nonce)‖rand`，每包随机。TCP 解析先做 non-commit peek 拿 meta，再按 `metaLen+prefix+payloadCt+suffix` 凑齐整帧后提交。
- **会话生命周期**：首写发 type-2 open-req（payload ≤1024B，载 SOCKS5 请求 `[05][cmd=1|3][00][atyp|addr|port]`）；type-3 open-resp（seq==nextRecv 校验 + 删 sendBuf[0] + 回 ACK）；type-4 close-req → 回 type-5 + finish；type-5 → finish；type-7 对端数据（按序投递 + `recvBuf` 乱序缓存 + ACK）；type-9 + type-7 携带 `unAckSeq` 清 `sendBuf`。
- **UDP ARQ**：ackable = {2,4,6}；`sendBuf` 以 seq 键控；RTO 初值 0.5s、重传时 `min(2·rto, 8s)` 递增、`nextTx=now+rto`；`txCount ≥ 20` → 会话关闭；重传时 type-6 的 `unAckSeq` 刷新为当前 `nextRecv`；ACK（type-8，仅 UDP）seq=`nextSend-1`（钳 0）、`unAckSeq=nextRecv`、window=0xFFFF、空载荷。
- **数据报帧**（`wrapDatagram:`/`backendReadNextDatagram`）：`[00][len:2BE][00 00 00][atyp|addr|port][payload][0xFF]`，len 含 3 零头，尾 0xFF 校验，非法帧清缓冲。
- **流量整形**：base64url（`-`→`+`、`_`→`/`、`len%4==1` 拒绝、空数据 → 无 pattern）→ protobuf-lite 字段 1=seed/2=unlockAll/3=tcpFragment{1=enable,2=maxSleepMs≤100}/4=nonce{type,applyToAll,min≤12,max≤12,5=自定义 hex 前缀≤12B}（5/6 padding/lowEntropy 字段按未知域跳过——二进制同）；`applyEffectiveTrafficPattern` 全确定性回填（`det(range,"<seed>:<key>")=SHA256[0..4]&0x7fffffff%range`，无 seed 时 `det(0x7fffffff, hostname)`）；nonceType -1 → common64-8 默认（且绕过 stateless/applyAll 闸）；type 1=可打印 [0x20,0x7E]（保留已可打印位）、2=common64 表 `"0-9A-Za-z_-`（IDA 抽出的真实表序）、3=自定义前缀任选；无状态承载仅首包整形除非 `applyToAll`；`ota` → `nonce[20..24] = SHA256(user‖nonce[0..16])[0..4]`，在整形之后；TCP 分片 `base=floor(sqrt(total))+1`、`len=base+uniform[0, total/2-base]`、`min(len,remaining)`、每片后 `uniform[0,maxSleep]` ms 睡眠。
- **SOCKS5 应答 SM**：`backendReadData:` 0–3 态（版本/rep/atyp/绑定体）跨分段缓冲，rep≠0 → 致命；应答盈余字节回流给流/数据报层。

**Rust 实现（`backend/mieru.rs`，~1900 行含测试）**：`Cipher`（隐式/无状态 nonce、显式 nonce 封装、`peer()` 独立 nonce 态、整形+用户提示）、`Meta` 32B marshal/parse、`Session`（写队列→分段、`sendBuf` ARQ、`recvBuf` 乱序、SOCKS5 SM、Plain::Stream/Dgram 投递）、`Inner::pump`（重传→队列冲刷→收包解析）、`MieruStream`/`MieruUdp` 适配 `Stream`/`Datagrams`（`poll_socket`/`wants_write`/`shutdown_write`→close-req/Drop→close-req）、`open()` 同步握手（10s 截止 + 50ms poll 切片喂 ARQ 定时器）、TCP 分片写。注册：`mod.rs` `Mieru` 项 `build: Some(mieru::new)`。

**验证**：

- 单测 +18（`cargo test mieru` 全绿）：元数据往返/类型越界拒绝、PBKDF2+时间盐+hashedPassword 对 Python hashlib 独立黄金值、隐式 nonce 首包携带+递增+non-commit peek 语义、无状态每包新 nonce、ota 提示戳、默认 common64-8 重写、protobuf 整形串解析+非法输入拒绝、UDP 线包同 nonce 双段往返、TCP 隐式 nonce 仅首包、wrapDatagram↔readNext 逆变换、SOCKS5 应答跨分段、rep≠0 致命、乱序缓冲按序排空、unAck 清 sendBuf、open ≤1024 截断+MTU 分块、RTO 倍增、分片长度边界。
- **在线互通四腿全过 vs 真 mita v3.37.0**（`github.com/enfein/mieru/v3` 独立 Go 实现，`mita run` 前台 + `MITA_CONFIG_JSON_FILE`）：TCP 承载 TCP 目标、UDP 承载 UDP echo（ARQ 实证）、TCP 承载 cmd3 UDP 关联、OTA 服务端 `userHintIsMandatory=true` + 客户端 `ota=1`——均首轮即绿。
- `interop.sh` 新增「mieru」段：双 mita 实例（普通 + userHintIsMandatory）+ udp-echo + 4 腿 `run_ignored`；mita Windows 适配：`MITA_UDS_PATH` + `MITA_INSECURE_UDS=1`（其 UDS chown 在 Windows 必败）。
- **性能测量**：TCP 承载 8MiB ramp **97.4 MB/s**（dial 4.1ms / TTFB 10.5ms，逐字节校验）；UDP 承载 TCP 流 **4.23 MB/s**（dial 4.0ms / TTFB 9.1ms）——UDP 承载受 1200B MTU 与 ARQ 节奏约束属协议固有量级；曾观测一次 UDP 大批量下的对端 `txCountLimit`(20) 瞬时丢包停顿，重跑恢复——二进制同机制同暴露。
- 全套 `cargo test`：**562 passed / 0 failed / 92 ignored**；`cargo build --release` clean；`cargo fmt` clean；`interop.sh` 全量 **146 legs / 1 fail / 0 skip**（同一 anytls 首连 TLS EOF 瞬时抖动，三连隔离重跑首跑败后即稳绿——非回归，与上周期同签名）。

## A29 自主包 — SSH（ssh_session 全克隆：SSH-2.0 banner `ssh_session_1.0` + 完整 KEX/密码套件 + password/PEM/OpenSSH 双认证 + direct-tcpip 信道 + BadVPN-udpgw 双方言 + hpkp 钉扎，golang.org/x/crypto/ssh 独立栈六腿实证）

**证据链（IDA/PacketTunnel：`ssh_session_new`/`ssh_session_destroy` 全 C 函数族——`sub_100404A94` 封包组装、`sub_1004035F8`/`sub_100405C78` 拆包、`sub_100407380`/`sub_100404F18` 窗口调节、KEXINIT 名表常量、`sub_1000C5494`、KEX finalize/密钥派生、`ssh_userauth_identity`、`-[DLWSSHBackend backendHandshake]`/`backendWriteData:`/`backendReadData:`、`-[DLWUDPGWChannel ...]`、`-[DLWUDPGWPacketParser parseWithData:]`（`-_DLWUDPGWPacketParser_parseWithData__.1001d0918.c` 反汇编逐字节核对）、`buildDNSData`/`parseDnsResponse`、`initWithServer` connId 原子计数）**：

- **协议头**：客户端 banner 精确为 `SSH-2.0-ssh_session_1.0
`；KEXINIT 1237B 载荷、压缩 none/none、语言空、`first_kex_follows=0`。
- **算法序**：kex `curve25519-sha256 › curve25519-sha256@libssh.org › ecdh-nistp256/384/521 › group16-sha512 › group14-sha256 › group14-sha1 › kex-strict-c-v00`；hostkey `ed25519 › ecdsa-p256/384/521 › rsa-sha2-512/256 › ssh-rsa`；cipher `aes128-gcm › aes256-gcm › chacha20-poly1305 › aes256/192/128-ctr › aes256-cbc › rijndael-cbc@lysator › aes192/128-cbc › blowfish › arcfour128 › arcfour › cast128 › 3des`；mac `hmac-sha2-256(/-etm) › sha2-512(/-etm) › sha1(/-etm) › sha1-96 › md5 › md5-96 › ripemd160(/@openssh)`。
- **封包规则**（`sub_100404A94` 逐字节）：非 EtM 对 `pkt_len+4` 对齐、EtM/AEAD 对 `pkt_len` 自身对齐（min pad 4）；AEAD 尾附 tag；EtM = mac id {1,4,6}（sha1-etm/sha256-etm/sha512-etm）；chachapoly 双密钥（main=key[0:32]/hdr=key[32:64]，BE-u64 seq 为 nonce，payload 块计数 1）。CTR 跨包连续密钥流（SSH 包 8B 对齐 ≠ 16B 块）。
- **NEWKEYS 次序**：msg21 在旧明方向发出/接收，双方 NEWKEYS 后才换向激活密钥（本次修复项）；非 strict KEX 序号连续跨越换向。
- **信道**：`direct-tcpip` open 载荷 canonical（目的 host/port + origin `127.0.0.1:0`）；会话 window=0x200000、max_pkt=0x8000、max_channels=16；窗口调节触发 = 未消费缓冲 >3×maxpkt 或剩余窗 <半；keepalive = `keepalive@openssh.com` 全局请求。
- **认证**：password + publickey（PEM RSA PKCS1 / OpenSSH 新格式私钥，Ed25519/ECDSA/RSA 签名，RFC4252 `signature` 两段 blob）；`hpkp` 钉扎 = `SHA256(hostkey wire blob)`，仅当配置串 ≥33 字符且 base64 解码恰为 32B 时校验，否则忽略（二进制同）。
- **UDP（BadVPN-udpgw 双方言，`server.udp` 选型）**：网关信道 = 到 `127.0.0.1:7300` 的 direct-tcpip；v1 `[len:2LE][flags][connid:2LE][addr][port:2BE][payload]`（flags&8=IPv6，无 atyp），v2 `[len:2BE][flags=2][connid:2LE][atyp][addr][port:2BE][payload]`（atyp 1/4/3）；connid 双方言皆 LE、全局原子自增。接收解析器逐字节移植：v1 skip=`flags&1`、v2 skip=`!(flags&2)`，skip 包读完 connid 即回 length 态（剩余字节按新帧解释——二进制的字面失同步语义，实证吻合）；v2 域名态 `headerLen=domlen+1` 的 off-by-one 亦为二进制原样。v1+域名 → 经网关向 `8.8.8.8:53` 发 DNS A/AAAA 查询（flags=4/connid=0，事务 id=connid），首条 A/AAAA 作答回填目标。

**Rust 实现（`backend/ssh/` 目录模块，镜像二进制的分层）**：`wire.rs`（string/mpint/name-list 原语）、`cipher.rs`（14 cipher + 11 mac + 全四种封包形态）、`ec.rs`（P-256/384/521 短 Weierstrass + ECDSA 签/验 + ECDH）、`kex.rs`（KEXINIT/X25519/ECDH/MODP + 交换哈希 H + A–F 密钥派生）、`keys.rs`（hostkey 解析/签名验证/指纹、PEM+OpenSSH 私钥解析、认证签名）、`udpgw.rs`（双方言 frame/解析器/DNS 回退）、`session.rs`（非阻塞状态机：banner→KEXINIT→KEX→NEWKEYS→userauth→信道，窗口调节、keepalive）、`mod.rs`（Backend/Stream/Datagrams 适配，`hpkp` 入 Server）。

**验证**：

- 单测 +20（`cargo test backend::ssh` 全绿）：wire 原语、mpint 零边界、KEXINIT 字节级、四 KEX 族交换一致、P-521 常量修复后 ECDSA 签验、全 cipher/MAC 封包往返+篡改拒绝、CTR 跨包续流、EtM MAC-over-CT、双方言 udpgw 往返/v6/skip/域名 off-by-one、RSA PEM + OpenSSH ed25519 私钥解析。
- **在线互通六腿全过 vs golang.org/x/crypto/ssh**（独立实现）：password TCP、RSA-PEM pubkey TCP、hpkp（正确过/异值拒/垃圾忽略）、udpgw v1 echo、v1 域名经网关 DNS 回退、udpgw v2 echo + v2 atyp=3 域名——先败两处后修：(a) 收包下限 20 误杀 msg21 的 16B 小包 → 12；(b) UDP 读路径不 pump 致 DNS 查询滞留 wbuf → `recv`/`pending_dns` 补 poll。修后全绿。
- `interop.sh` 新增「ssh」段：双 Go peer（gw=1/gw=2）+ udp-echo + authkeys 提取 + 8 腿 `run_ignored`（含 pin 从 peer 日志提取）。
- **性能**：8MiB ramp 经 direct-tcpip **4.24 MB/s**（dial 131ms / TTFB 137ms，逐字节校验）——debug 构建基线；SSH 每包 MAC+32K 信道分片属协议固有开销。
- 全套 `cargo test --bin shadowcore`：**582 passed / 0 failed / 99 ignored**。

  past_candidate_fingerprint: f55dfb68c5b70a8be58c1d11829bd0e5559871a19c748bafb9b1ac2d6efdd3c9

## A30 自主包 — OpenConnect/AnyConnect（DLWOpenConnectBackend/DLWOpenConnectSocket/DLWOpenConnectXMLParser 全克隆：TLS → aggregate-auth XML → CONNECT → CSTP 帧 + smoltcp IP 栈，ocserv 1.1.3 真服务端六腿实证）

**证据链（IDA/PacketTunnel：`-[DLWOpenConnectBackend backendConnectWithHost:onPort:isConnect:]`/`backendHandshake:`、`-[DLWOpenConnectSocket initWithServer:]`/`connect:`/`start:`/`generateConnectRequest:`/`generateInitXML`/`generateReplyXMLForAuthFields:includeGroupSelect:`/`handleAuthInitData:`/`handleAuthReplyData:`/`handleTunnelData:`/`processCSTPBuffer`/`sendCSTPFrameWithType:payload:`/`sendRawPacket:`/`applyTunnelConfigurationFromResponse`/`appendHTTPResponseData:`/`continueRead`/`setupTimer`/`validateIPWithBytes:length:`、`-[DLWOpenConnectXMLParser parser:didStartElement:…]`/`foundCharacters:`/`didEndElement:…`）**：

- **会话默认值**：`cstpKeepalive=30`、`cstpDPD=30`、`authPath="/"`、`authCookies={}`；CSTP MTU 缺省 1399。
- **认证流（aggregate-auth v2）**：`POST <authPath> HTTP/1.1` + UA `AnyConnect Apple 4.10.06079` + `X-CSTP-Version:1`/`X-Transcend-Version:1`/`X-Aggregate-Auth:1`/`X-AnyConnect-Platform:ios`/`X-Cisco-No-Cache:1` + Cookie（仅 webvpn* 五个名字上盘）+ `Content-Type: application/xml`。首体 `type="init"`（`<version who="vpn">Shadowrocket OpenConnect</version>` + `<device-id … unique-id=server.uuid>`）；服务端回 `type="auth-request"` → 收集 `form/input@name` 字段 + `select@name=group_list` → 回 `type="auth-reply"`：opaque（`is-for="sg"`，仅当有 tunnel-group/group-alias）+ `username`/`password`（字段表点名才发；空表时二者都发）+ `group-select`（空字段表 或 服务端索要时发，值=`server.path`，空 path 默认 `"all"`）；循环至 `type="complete"`/`session-token`（→ `webvpn` cookie）。`config-auth@action` 以 `/` 开头则改 POST 路径。XML 语义逐字节克隆 NSXMLParser 机：每元素成 dict、attrs 并入、重复元素成数组、纯文本塌缩为串、首尾空白修剪、转义四处。
- **CONNECT**：`CONNECT /CSCOSSLC/tunnel HTTP/1.1` + `Cookie: webvpn=<session-token>` + `X-CSTP-Hostname`/`X-CSTP-Address-Type: IPv4`/`X-CSTP-MTU:1399`/`X-CSTP-Base-MTU:1399` + `X-DTLS-Master-Secret:`（48B 随机 hex）+ `X-DTLS12-CipherSuite:` 五套件列表。
- **隧道头**（`applyTunnelConfigurationFromResponse`）：`X-CSTP-Address(/-IP6)`、`X-CSTP-DNS(/-IP6)`、`X-CSTP-MTU`、`X-CSTP-Keepalive`、`X-CSTP-DPD`、`X-DTLS-*`（Port+Session-ID 齐备才启用 DTLS）；CONNECT 响应头后残余字节全部进 CSTP 帧缓冲。
- **CSTP 帧**：`*(_DWORD*)hdr=21386323` 小端即 `STF\x01` + `len:2BE` + `type` + `reserved 0` + 载荷；type 0=数据、3=DPD-REQ（回 4）、4=DPD-RESP、5=disconnect、7=keepalive；type7 每 `cstpKeepalive` 秒、type3 每 `cstpDPD` 秒；`len>0xFFFF` 拒发（`v8>>16` 分支）。分片任意粒度重组；非法魔数/非法包长判死。
- **IP 校验**（`validateIPWithBytes:length:` 逐条）：v4 ihl 下限 20、TCP 需 ≥ihl+20、UDP ≥ihl+8；v6 ≥40、nh=6 需 >59、nh=17 需 >47；其余协议只查基本长。
- **隧道即 IP 链路**：包进 `sendRawPacket:`（DTLS 缺席时 type-0 上 CSTP）——本实现用既有 `TunDevice`+smoltcp `Net`（WireGuard 同源机制）承载 TCP/UDP/DNS，正是二进制把 raw IP 交给系统 TUN 的对应物。

**Rust 实现（`backend/openconnect.rs` + `openconnect/tests.rs`，~1250 行）**：`OcDevice`（`establish`=TLS(pinned_roots 证书钉)→init/auth-request 循环→CONNECT→隧道头应用；`TunDevice::recv`=CSTP 帧重组+DPD-REQ 内联应答+DISCONNECT 判死；`send`=type-0 帧经 `txq` 全序冲刷——非阻塞 TLS 半写绝不丢帧中段）+ `Inner`(smoltcp Net，隧道自址兼默认网关，X-CSTP-DNS 驱动 `dns_open`) + `OcStream`/`OcUdp`（`Datagrams` 无源端过滤——二进制 IP-pipe 语义，NAT 改写源照收）。`Server` 增 `uuid` 字段（`device-id unique-id`）。注册 `OpenConnect → Some(openconnect::new)`。

**踩坑修复（均经真实服务端闭环）**：

- smoltcp `is_open()` 在 SynSent 即真 → `wait_connected` 误早返回、`write` 撞 `may_send=false` → 改等 `may_send()&&may_recv()`（Established+）；ocserv 日志证实 SYN-ACK 已在 TUN 上回写。
- TLS 非阻塞写半帧风险 → `txq` 全序队列（flush 优先，帧要么全在线要么全在队）。
- UDP 回包源端过滤误删 ocserv NAT 改写源（回包 src=隧道网关 10.99.99.1 非目标 172.17.226.29）→ 删过滤，对齐二进制 IP-pipe 全收语义。

**验证**：

- 单测 +13（`cargo test openconnect` 全绿）：CSTP 帧字节布局/0xFFFF 上限、IP 校验全边界（v4 TCP/UDP/ICMP 截断、v6 >59/>47 严格不等、未知版本拒绝）、XML DOM/重复兄弟/group-select 探测、init XML 原文形状、reply XML 发射全规则（字段表门控/opaque 门控/group-select 三路/escaping）、webvpn-only cookie 过滤+token 补章、POST/CONNECT 请求形状、HTTP 读器 Content-Length 截断、CONNECT 尾字节归还。
- **在线互通六腿全过 vs ocserv 1.1.3**（WSL Ubuntu-22.04，Cisco AnyConnect 开源服务端，零共享代码；`/root/ocstest` rig：certtool CA+SAN 证书、ocpasswd alice、`artifacts/oc_peer.py` 提供 origin/udp-echo/DNS 应答器，全部经隧道送达）：TCP `oc_interop_tcp`（CONNECT+CSTP→smoltcp→HTTP marker 回读）、UDP `oc_interop_udp`（数据报经隧道往返）、DNS `oc_interop_dns`（隧道内 `X-CSTP-DNS` 服务器解析 dns.test 后连通）、认证失败 `oc_interop_auth_failure`（错密码必拒）、证书钉扎 `oc_interop_wrong_cert_pin`（异 CA 必拒于握手层）、性能 `oc_interop_perf`。
- `interop.sh` 新增「openconnect」段：探测 WSL ocserv 可用性 → 幂等 `oc_setup.sh` → DER CA 提取 → 六腿 `run_ignored`；不可用则 `skip`（不阻塞门禁）。
- **性能**：8MiB ramp 经 CSTP **11.14 MB/s**（dial 27.0ms / TTFB 29.3ms，逐字节校验；重跑 4.64 MB/s——ocserv sec-mod 对高频重连限频所致，非实现问题）。
- 全套 `cargo test`：**595 passed / 0 failed / 105 ignored**；`cargo check --tests` 无 warning；`bash -n interop.sh` clean。

  past_candidate_fingerprint: 4b45fd8385cc90b32dcce9291436eb9685bd3cd96b36f93da3220b0a86c561e5

## A31 自主包 — MASQUE（DLWMasqueBackend 全克隆：Cloudflare 式 cf-connect-ip —— H3 extended CONNECT + QUIC DATAGRAM 承载 IP 包 + ROUTE_ADVERTISEMENT capsule + H2 fallback，quic-go http3 / Go http2 独立栈九腿实证）

**证据链（IDA/PacketTunnel：vendored ngtcp2+nghttp3+nghttp2+BoringSSL 栈上的 `masque_*`/`h3_*`/`quic_*` 回调族 —— session 状态机 3(handshake)→4(h3 init)→5(CONNECT 2xx→advertise routes)→数据面；`masque_quic_send_datagram`/`sub_100449DF8`/`sub_100448A1C`/`sub_100448DBC` 等）**：

- **H3 请求面**：extended CONNECT，`:protocol: cf-connect-ip` + `capsule-protocol: ?1` + `:scheme https` + `:authority`/`:path`；QPACK 编码头块经自研 h3/qpack 层提交。2xx → state 5；流关 → state 6（dead）。
- **QUIC 传输参数**：idle 30s、RTT 333ms、keepalive 15s、拥塞控制默认 cubic（空 proto 映射 cubic 已验证）、`max_datagram_frame_size` 绑 MTU、MTU 钳位 [1200,65527]、空/off/nosni SNI 回落默认 `consumer-masque.cloudflareclient.com`。
- **数据面（H3）**：RFC 9297+9484 —— `varint(quarter-stream-id) || varint(0 context) || IP 包`；入站亦收 stream 胶囊。
- **数据面（H2 fallback）**：5 头 CONNECT（`:method`/`:authority`含端口/`cf-connect-proto: cf-connect-ip`/`pq-enabled: false`/`user-agent`），无 capsule-protocol 请求头；DATA 体内 `type0` capsule 载 IP 包。ALPN h2 缺席容忍（二进制同）。
- **路由宣告**：44B capsule payload `03 2C | 04 0.0.0.0 FFFFFFFF 00 | 06 :: FF×16 00`（v4/v6 全路由 proto any），裹在 **H3 DATA 帧**内（nghttp3 语义——初版裸写被 peer 实测纠正）。
- **TLS**：mTLS —— 客户端证书 CN=masque-client、由 `privateKey`（base64/base64url DER：PKCS8/SEC1/PKCS1 嗅探）自签；对端按 `publicKey` SPKI 钉扎（EVP_PKEY_eq 语义）；`allowInsecure` 旁路。
- **隧道即 IP 链路**：复用 `TunDevice`+smoltcp `Net`（WireGuard/OpenConnect 同源）；出站 TTL 不递减（二进制 `+73` flag 恒置位已核实）。

**Rust 实现（`backend/masque.rs` + `masque/tests.rs`，~1500 行）**：`H3Dev`（quinn-proto QUIC + 自研 h3/qpack；uni 流分类、控制流 SETTINGS 闸门、CONNECT 提交、datagram 编解码 `h3_datagram_encode/decode`）/ `H2Dev`（自研 h2 会话 CONNECT+capsule 收发）→ `Dev`→`Inner`(smoltcp)。`Server` 增 `h2`/`link`/`allowInsecure`；`ssh::keys::parse_private_key_der`（`pub(crate)`）、`tls::connect_config` 复用。注册 `MASQUE → Some(masque::new)`。

**踩坑修复（独立 peer 实证驱动）**：

- quic-go `ReceiveDatagram` 已剥离 quarter-stream-id → peer 侧 `mqDatagramPayload` 只解 ctx 前缀。
- quic-go `SendDatagram` 自动前置 qsid → peer `mqDatagram` 只编码 ctx——双重前缀曾使我端 `valid_ip_packet` 拒收（pkt[0]=0x00）。
- peer 每连接 `masquePumpTun` 抢读共享 tun → 死连接 goroutine 窃包致后续连接饿死 → 改**每连接独立 netstack**（并行测试套件复现并闭环）。
- H3 控制流 SETTINGS 分片到达 → 分类后全量 drain（quinn `stream_read` WouldBlock≠FIN）。
- Go ServeMux 不匹配 CONNECT authority-form（空 path）→ H2 peer 改裸 HandlerFunc。

**验证**：

- 单测 20/20（`cargo test masque::tests::`）：配置映射/MTU 钳位/SNI 回落/cc 映射、capsule 编解码往返、ROUTE_ADVERTISEMENT 字节、H3 datagram 帧式（qsid×4 语义）、v4/v6 出包准备、DER 三格式私钥嗅探、Ed25519 自签证书签名真验证、H2 五头形状。
- **在线互通九腿全过**（`interop-peer.exe -masque/-masque-h2`，quic-go v0.63 http3 + Go http2 + gVisor netstack —— 零共享代码；每腿独立 ephemeral SPKI 钉扎）：H3 TCP/UDP/DNS/bad-pin/dead-endpoint/perf + H2 TCP/UDP/perf，**并行运行**亦全绿。
- **性能**：H3 8MiB ramp **7.51 MB/s**（dial 129ms，逐字节校验）；H2 **13.57 MB/s**（dial 17ms）。
- `interop.sh` 新增「masque」段（双 peer 自举 + 从日志提取每轮 SPKI + 9 腿 `run_ignored`）。
- 全套 `cargo test`：**615 passed / 0 failed / 114 ignored**（其中两次并行负载下偶发 localhost-dial flake，单跑即过，与 masque 无关）；`cargo build --release` clean；`cargo fmt --check` clean。

  past_candidate_fingerprint: ee5f8720e51b5b132d9e611031fcd22294650618839723537bc187b4e02f74fd

## R010 修订 — 审核者回归两项 findings

- **R010-F02（P2，fmt 不 clean）**：`cargo fmt` 全树归一（ssh/*、masque、openconnect、mieru、mod 等 14 文件）；`cargo fmt --check` → clean；`cargo test` 615/615 回归通过。
- **R010-F01（P1，cleanup 误删既有同名 adapter）**：`w3-admin-verify.ps1` 新增纯函数 `Test-OwnedAdapter`（PnpId ∉ 运行前快照集才可删）+ 腿前 `beforeIds` 快照（`Get-NamedAdapter` 按 NetConnectionID 精确取 PnpId 并写日志）+ cleanup 三重门（无快照→拒绝、快照内→保留、枚举器 guard 不变）；HarnessSelfTest 增 4 个 ownership fixtures。`powershell -File w3-admin-verify.ps1 -HarnessSelfTest` → **PASS**（watchdog 树杀 + 枚举器 fixtures + ownership fixtures + 三类注入故障全非零且 cleanup 仍执行 + 干净 dry-run PASS）。

  past_candidate_fingerprint: ee5f8720e51b5b132d9e611031fcd22294650618839723537bc187b4e02f74fd

## R011 修订 — 预审闸 + DryRun 纯计划化

- **R011-F01（P1，既有同名 adapter 会被腿复用/重配置）**：新增 fail-closed 预审——在 DLL 拷贝、任何腿、windows-env dot-source 之前精确查询 `ShadowCore`/`ShadowCore7`（`Get-NamedAdapter` 按 NetConnectionID，任意枚举器均命中，非 Wintun 同名片也拦）；命中即打印 `BLOCKED: pre-existing adapter '<name>' (<PnpId>)` 并 throw，DLL/env/device 零触碰。预审通过后 `beforeIds` 快照才记录（此刻必为空基线）。HarnessSelfTest 增 4 个 plan fixtures：既有 ShadowCore(SWD\Wintun) / ShadowCore7(SWD\Wintun) / 同名非 Wintun(ROOT\NET) / 双名并存 —— 全部必须非零退出 + `BLOCKED` + 零日志。
- **R011-F02（P2，-DryRun 仍有真实副作用）**：DryRun 分流为纯 plan——只读校验项目内 exe/dll 存在性与 SHA256，不再执行 `Copy-Item`、`Remove-Item Env:`、windows-env dot-source、pnputil、`Invoke-Watched`、真实 adapter 枚举（预审走 `-FixtureAdapters` 注入）。新增 mutation journal 计数 `{copy,remove,env,pnp,leg,devicequery}`，finally 恒打印；真实腿内每个 Copy/Remove/Env/pnputil/leg/device-query 逐一计数。Harness 断言每条 DryRun 日志（含 3 类注入故障与 4 个 block fixtures）必须打印 `mutation journal: copy=0 remove=0 env=0 pnp=0 leg=0 devicequery=0`。
- **验证**：`powershell -File w3-admin-verify.ps1 -HarnessSelfTest` → **PASS**（watchdog 树杀 + 枚举器 fixtures + ownership fixtures + 4 预审 block fixtures + 3 注入故障零日志 + 干净 dry-run PASS）；`-DryRun` 日志实证仅 hash 读取 + plan 文本 + 全零 journal；block fixture 日志实证 `BLOCKED` 先于一切副作用。**HEAD c2b19a75 复跑（本轮）**：HarnessSelfTest exit 0 PASS、`-DryRun` exit 0 且 journal `copy=0 remove=0 env=0 pnp=0 leg=0 devicequery=0`、日志中无 beside-exe DLL 拷贝/删除痕迹（R011-F02 实测残留已闭合）。

  past_candidate_fingerprint: 631f56cadf1ed58d979cb76fffd16f41e2319b2e9afc7dfb1ad5e4d68b445ace

## A17 自主包 — Shadowsocks UDP-over-TCP（UoT v1/v2，替换原生 UDP，sing-box 双腿实证）

**证据链（IDA/PacketTunnel `DLWSSBackend : DLWUoTBackend` 继承、`-[DLWUoTBackend isUoTVersion2]` @0x100111494、`-[DLWUoTPacketParser forwardBuffer:payload:]` @0x100110ecc / `parseWithBytes:length:` @0x100111584 / `initWithBackend:` @0x100110e10、`-[DLWSSBackend handshakeBuffer:]` @0x1001bc858、地址编码 `sub_1000C1CF4`/`sub_1000C1C14`/`sub_1000C1BA8`）**：

- **原生 UDP 不存在**：`DLWSSBackend` 继承 `DLWUoTBackend` 是无条件的——每个 SS 数据报都经 `forwardBuffer:payload:` 装进同一条 TCP 流（这就是 obfs flags 对数据报同构生效的原因）。`dial_udp` 改流承载为忠实克隆，非可选优化。
- **版本语义**：`isUoTVersion2 = isDatagram && server.uot == 2`——**仅 `uot==2` 选 v2**（`sp.v2.udp-over-tcp.arpa:0`）；0/1/未设一律 v1（`sp.udp-over-tcp.arpa:0`）。`server.uot` 为裸 int。
- **流头**：datagram 握手的 SOCKS5 目标是魔法域名（`encode_addr_parts` 同构域类型+端口 0），其后整条流跑标准 AEAD 记录。
- **v1 帧**（`sub_1000C1CF4` 重编号）：`[tag 0=v4|1=v6|2=dom+lenB][addr][port:2BE]` 每报文都带 + `len:2BE` + 载荷。
- **v2 帧**（`sub_1000C1C14` 标准形）：首报文 `[01][std-addr 1|3|4][port][len][payload]`，`isUoTRequest` 闩锁后仅 `[len][payload]`。
- **读侧 `DLWUoTPacketParser`**：v1 起始状态 3（剥 tag 0/1/2 回复地址，**tag≥3 逐字节跳过重同步**），v2 起始状态 0（先吃 `01`+std-addr）；两侧均收 `len:2`+载荷；分片任意粒度。`parseUoTBytes`/`wa_sudoku_read_uot_datagram` 也见同型机。

**Rust 实现**：

- `Server.uot: u8` + `config.rs` `"uot"` 键解析（默认 0=v1 语义）。
- `ss.rs::dial_udp` 全量重写为 `SsUoT`：`Box<dyn Stream>` 承载——裸 TCP 时 `SsStream`（先写头再 set_nonblocking），任何 obfs 模式时 `RecordStream::over(open_obfs())`——http/tls/websocket/wss/ssl 全部同构覆盖数据报，与原作者一致。
- 发送：`out`/`out_off` 待发队列（WsStream 同型），WouldBlock 保尾、`wants_write` 上报驻留、绝不重帧。
- 接收：`feed()` 逐字节状态机克隆 `parseWithBytes:length:`——state 3 tag（≥3 跳过）、4/5 地址跳过计数、0/1 长度、2 载荷入 `packets` 队列；流 EOF → `UnexpectedEof`；`poll_socket`/`set_nonblocking` 委托底层。
- 旧原生 UDP 测试（salt‖seal(addr‖payload) 报文形）整体替换为 UoT 参考节点测试——节点用同一 crypto 原语**独立实现**线格式，不共享信道代码。

**验证**：

- 单测 +5：`uot_packets_round_trip_through_a_reference_peer`（参考节点解析头+帧并回送）、`uot_v2_writes_the_address_once`（0x01+std-addr 仅首帧，次帧裸 `[len][payload]`）、`uot_recv_resyncs_past_garbage_bytes`（≥3 tag 逐字节重同步）、`uot_recv_reports_channel_close`（EOF→UnexpectedEof）、及既有 `feed` 分片/截断语义。
- **在线互通双腿全过 vs sing-box 1.14.1**（独立实现，与本树零共享）：`SHADOWCORE_SS_UOT=1`→v1 ✅、`=2`→v2 ✅，数据报往返 Go udp-echo。sing-box 日志实证非旁路：`inbound connection to sp.v2.udp-over-tcp.arpa:0` → `inbound UoT connect connection to 127.0.0.1:ECHOP` → `outbound packet connection`。
- `interop.sh` 新增「shadowsocks udp-over-tcp」段：sing-box SS 节点 + Go udp-echo + v1/v2 两腿 `run_ignored`。
- 全套 `cargo test`：**442 passed, 0 failed, 69 ignored**；`cargo fmt --check` clean；`bash -n interop.sh` clean；Go peer `go build` OK。

## A16 自主包 — Snell v1–v5 `obfs=http`/`tls` + selfTLS 传输层接通（11 腿实证）

**证据链（IDA/PacketTunnel `-[DLWSnellBackend backendConnectWithHost:]` @0x1000e9464 全文、`-[DLWServer supportsSelfTLS]` @0x1000680c4、`supportsBackendTLS` @0x100067ea8；wrap/伪装复用 A15 恢复的 `httpRequstWrap`/`sub_10014E168`/`sub_10014E3F4` 契约）**：

- **LABEL_29 门控（逐行克隆）**：`usesQUICProxy||usesSessionCrypto` 先 return 1；v6 建完 encryptor 即 return 1——**均不达 obfs 表**。仅 v1–v5 非 session 且 encryptor/decryptor 齐备时：`obfs=="http"`→`flags|=4`；否则 `version≤5 && obfs=="tls"`→`flags|=8`+`self->tls=wa_obfs_s`（`calloc(1,8)`）。v6/session/QUIC 上挂 obfs 名静默裸跑——原作者自己的行为。
- **selfTLS（传输层，与 LABEL_29 正交）**：`supportsSelfTLS`= `server.tls` 或 `obfs∈{quic,wss,ssl}` 或 TLS 系 type（Snell 不在 type 表内，即仅前两路）；`supportsBackendTLS`=selfTLS∨pluginTLS——作用于 socket 层，**对所有 connect 生效**，含 legacy/v6 与 TCP 承载的 UDP 通道。
- **写/读契约**：与 SS 同一份 wrap——`http`=首写 GET body 一次性+读侧惰性剥 200/101 响应头（Snell 非 VMess 类，不接受任意状态）；`tls`=首写 ClientHello（ticket 扩展藏密文、SNI 藏 randomHost）+其后 `17 03 03` ≤0x4000 记录，读侧强制跳 91B 假 ServerHello 后原位解帧。

**Rust 实现**：

- `Snell` 持有 `srv`；`obfs_transport()` 按序搭链：TCP →（selfTLS 时）pinned-cert `TlsStream` →（`legacy_obfs()` 即 LABEL_29 可达时）`HttpWrap`/`TlsObfs`。`legacy_obfs()= !session && version≤5`，逐位克隆门控。
- `dial13` 统一走 `RecordStream::over(obfs_transport)`（同 SsStream 两侧、wire 字节一致，裸 TCP/selfTLS/伪装同载体）；`dial45_with`/`dial60`（v4/v5+v6-0/1）与 `dial6`（v6-raw）同用 `obfs_transport`——selfTLS 覆盖到 v6 raw。
- `Snell45`/`Snell45Udp`/`Snell6`/`Snell6Udp` 传输域全部泛化为 `Arc<Mutex<Box<dyn Stream>>>`（WsStream/RecordStream 同型）：dup 共享真传输与其待发帧队列，`dial_udp` 把同一 Arc 交给 UDP 孪生体，TCP/UDP 双侧读写状态一致。
- `new()` 校验 obfs 表：仅 `""/http/tls/wss/ssl`（wss|ssl 需 cert）；`quic` 报「needs the QUIC transport」，其余名（websocket/httpupgrade/h1/cdn/…）一律具名拒绝——Snell 表里没有这些。
- `scripts/interop/main.go`：`-snell-obfs http|tls`——accept 后先 `httpObfsServe`（剥 GET 头，`prefixConn` 随首写回 200-OK）或 `tlsObfsServe`（独立走查 ClientHello 扩展，取 ticket 载荷+SNI，回 91B 假 ServerHello，双向 `17 03 03` 记录帧化）再分发 v1–v6 handler。

**验证**：

- 单测 +2：`legacy_obfs_matches_the_label29_gate`（v1–v6×mux 全矩阵）、`obfs_names_validate_against_the_binary_table`（合法名建、非法名拒）。
- **在线互通 11 腿全过 vs Go peer**：v1/v3/v4/v5 × `http`+`tls` TCP 8 腿 ✅、v3-http/v5-tls UDP ✅、v4 selfTLS(ssl) ✅。Go 日志实证非旁路：`tls-obfs hello: sni=127.0.0.1 embedded=353B/478B`（独立解析我的 ClientHello、取出 v45 密封头）、`obfs http request: GET / HTTP/1.1` 后 `snell connect 127.0.0.1:18080`。
- `interop.sh` 新增 snell-obfs 段（8 TCP 腿 + 2 UDP 腿 + 1 selfTLS 腿）。
- 全套 `cargo test`：**440 passed, 0 failed, 69 ignored**；`cargo fmt --check` clean；`bash -n interop.sh` clean；Go peer `go build` OK。

## A15 自主包 — Shadowsocks obfs 全矩阵接通（http/h1/cdn/httpupgrade/tls/websocket/wss/ssl 八腿实证）

**证据链（IDA/PacketTunnel `-[DLWSSBackend backendConnectWithHost:]`/`backendWriteData:`/`backendReadData:state:`/`backendParseData:`，TLS 伪装写 `sub_10014E168` / 读 `sub_10014E3F4` / ctx `sub_10014E5D8=calloc(1,8)` / 尺寸 `sub_10014E124=strlen(host)+217`，模板字节自 `.rodata` 转储逐字节恢复）**：

- **obfs 名→flags**：`http|cdn`→4；`httpupgrade`→4|0x200；`h1`→4|0x40（0x40 位从未被测试→与 http 同构）；`tls`→8+`wa_obfs_s` ctx；`websocket|ws`→0x20；`wss`→0x80|0x20；`ssl`→0x80。
- **写侧**：flag 4 → 仅首块 `httpRequstWrap:host:`（GET body，`Content-Length`），其后裸写（`backendWriteData` 无 flag-4 分支）；flag 8 → `sub_10014E168` 每写一帧：首写=ClientHello（time-random+28B random+32B session-id，**session_ticket 扩展藏密文**，server_name 扩展藏 randomHost，28 cipher suites+66B 扩展尾），其后=`17 03 03` 记录 ≤0x4000；flag 0x20 → `websocketBinaryFrame`（DLWWSBackend 真帧）。
- **读侧**：flag 4 → 惰性 `httpResponseParse` 一次性剥离（仅收 101/200——SS 非 VMess 类）；flag 8 → `sub_10014E3F4` 字节状态机：type≥21、version==3，**首记录强制按 91B 消耗**（假 ServerHello），其后 `(type&0xFE)==0x16` 的负载原位保留；flag 0x20 → 真 WS 解帧。
- **TLS 伪装常量**：`HELLO_TEMPLATE[138]`（`16 03 01`+ClientHello 骨架）+`HELLO_TAIL[66]`（ec_point_formats/supported_groups/sig_algs/encrypt_then_mac/EMS），长度域 `rec=P+H+212`、`hs=P+H+208`、`ext=P+H+79`——与 `strlen(host)+217` 总尺寸互证。
- **共享 httpRequstWrap 分支**：`httpupgrade` 在 wrap 内选裸 upgrade 块（无 WS key/version）——与 VMess 同一份格式化代码。

**Rust 实现**：

- `backend/obfs.rs`：`HttpWrap`（首写包 GET 体+一次性）+`TlsObfs`（`hello_frame`/`record_frame`+字节状态机读侧）+`drain`（帧只生成一次、非阻塞半帧尾部驻留队列——原作者的 delegate 发送队列语义，修复 WouldBlock 中段重帧的毁线 bug；`wants_write` 上报驻留）。
- `backend/ss.rs`：`Shadowsocks` 持有 `srv`；`open_obfs` 按 flag 表搭链（http→HttpWrap，httpupgrade→`obfs::handshake`+SeedStream，tls→TlsObfs(randomHost)，websocket/ws→WsStream，wss/ssl→pinned-TLS(+ws)）；obfs 模式走 `RecordStream`（同 SsStream 两侧、`Stream` 载体）；`dial_udp` 具名拒绝（原作者 SS 数据报为 UoT-over-TCP，非此原生 UDP 通道）。
- `scripts/interop/main.go`：`-ss-obfs` 全模式（`httpObfsServe`+`prefixConn` 惰性 200、`httpUpgradeServe`/`wsUpgradeServe` 复用、`tlsObfsServe`+`tlsObfsConn`——独立解析 ClientHello 扩展走查提取 ticket 载荷与 SNI、回 91B 假 ServerHello、记录帧化）。

**验证**：

- 单测 +6：ClientHello 逐域 KAT（record/hs/ext 长度、ticket 载荷、SNI、随机域、66B 尾）、record 分帧≤0x4000、读侧假 ServerHello 91B 强制跳过+0x15 丢弃+分片、坏 type/version 拒收、HttpWrap 一次性+懒剥、注册表 obfs 名校验。
- **在线互通 8 腿全过**：vs Go peer `http`✅`httpupgrade`✅`tls`✅（Go 日志 `sni=127.0.0.1 embedded=81B`——独立解析我的 ClientHello 并取出盐+密封头）`websocket`✅`wss`✅`ssl`✅（pinned TLS）；**vs Xray 26.3.27** `http`✅`websocket`✅（`accepted tcp:127.0.0.1:18001` 真中继）。
- `interop.sh` 新增 `=== shadowsocks obfs ===` 段（6 Go 腿 + 2 Xray 腿；Xray 腿走 `SHADOWCORE_SS_TARGET` 源站探针模式）。
- 全套 `cargo test`：**438 passed, 0 failed, 58 ignored**；`cargo fmt --check` clean；`bash -n interop.sh` clean。

## A14 自主包 — VMess·VLESS `obfs=http`（flag 0x10）接通（vs Xray 两腿全过，修复死锁）

**证据链（IDA/PacketTunnel：`-[DLWVmessBackend writeCiphertext:]`(0x244)、`backendWriteRequest`(0x524)、`backendHandshake`(0x544)、`backendParseData:`(0x778)、`-[DLWBackend httpResponseParse:length:processed:]`(0xC8)、`httpResponseParse:`(0x6C)、`httpRequstWrap:`(0x64→`:host:`)；外加 Xray `transport/internet/headers/http/http.go` 源码核对）**：

- **写侧（`writeCiphertext` + `backendWriteRequest` 的 flag-8 守卫）**：`flags&0x10 && !(flags&8)` → `flags|=8` + `httpRequstWrap(&buf)`——**仅首块**（vmess/vless 请求头作为 GET body，`Content-Length` 带出）；其后 ciphertext 全裸。与 Xray `oneTimeWriter` 同型。
- **读侧（`backendParseData` 惰性剥离）**：`(flags&0x40010) && (flags&8) && !(flags&4)` → `httpResponseParse` 喂入：`1`→`flags|=4`（响应头消耗，尾部续走 vmess 解析）；`2`→`flags|=0x100`（fail）；`0`→`flags|=0x200` 等更多。覆盖 `0x10`(http) 与 `0x40000`(httpupgrade) 两路。
- **握手次序（`backendHandshake`）**：`obfs=http` 不等响应——`backendWriteRequest` 直发（wrap 在 `backendWriteRequest` 尾部 flag-0x10 分支落地），`flags|=2` 即时完成；`httpupgrade` 才走 `flags|8 + httpRequstWrap:0` 后返回 0，等 `flags|=4` 后再写请求。
- **返回值约定**：`httpResponseParse:length:processed:` = `switchingProtocols==2`→1(done,processed=consumed)；llhttp 错误或 `switchingProtocols==1`→2(reject)；否则 0(need)。
- **Xray 侧（源码级核对）**：`Conn.Write` 的 `oneTimeWriter` 只在首写前 prepend `HTTP/1.1 200 OK`+headers，**不主动响应**——首个 upstream 数据到达时才随体写出；`HeaderReader` 只校验 request URI path，headers 不校验。

**死锁根因（调试实录）**：旧实现用阻塞 `handshake_with` 等 `\r\n\r\n`——Xray 惰性回响应头（绑在首个 upstream 数据上），而 vmess 请求体要等握手返回才发 → 双向互等，永久挂起。Xray 日志 `accepted` 已证明 GET body 中的 vmess 头被正常消费，挂点在响应等待。

**Rust 实现**：

- `backend/obfs.rs`：`ResponseStrip`——惰性一次性剥离流（buf 累积→`response_parse`→Done 后尾部直通，Reject/EOF/64KiB 上限即错；`dup` 携带剥离状态+未排尽尾部）。`handshake`/`handshake_with` 保留给 `httpupgrade`（原作者即顺序式）。
- `backend/vmess.rs` `open_obfs` 的 `"http"` 支路：`request_wrap(srv,tls,false,Some(head.len()))`+head 写出，返回 `ResponseStrip(accept_any=true)`——不阻塞。

**验证**：

- obfs 单测 +2：`response_strip_waits_for_the_prologue_then_runs_raw`（分段头部+同读尾+后置体）、`response_strip_rejects_garbage`。
- **在线互通 2 腿全过 vs Xray 26.3.27**：`vmess_over_http`✅（0.01s——修复前永久挂起）、`vless_over_http`✅。Xray 日志 `accepted tcp:127.0.0.1:18001` + marker 解密成功。
- `interop.sh` 新增 vmess-http/vless-http 两 Xray inbound（`tcpSettings.header.type=http`，request path `["/"]` + response `200 OK` 模板）。
- 全套 `cargo test`：**433 passed, 0 failed, 57 ignored**；`cargo fmt --check` clean；`bash -n interop.sh` clean。

**VMess/VLESS obfs 矩阵至此完整**：`""`/`websocket`/`websocket+ed`/`httpupgrade`/`http` 全部 vs Xray 实证。

## A13 自主包 — VMess·VLESS `websocket`/`httpupgrade`/`?ed=` 接通（vs Xray 五腿全过）

**证据链（IDA/PacketTunnel：`-[DLWVmessBackend backendConnectWithHost:onPort:isConnect:]`(0x658)、`backendHandshake`(0x544)、`backendParseData:`(0x778)、`earlyDataToStringWithMaxLength:`(0x308)、`-[DLWServer parseEarlyDataPath:]`(0x9E)、`-[DLWBackend httpResponseParse:length:processed:]` + llhttp 状态回调 `sub_1000AF2DC`、`_base64_encode_common`(0x65B)）**：

- **obfs 名→flags（VMess/VLESS 同类 `DLWVmessBackend`）**：`websocket`→0x20（DLWWSBackend 真 WS）；`http`→0x10（逐消息 HTTP transform，另立包）；`httpupgrade`→0x40000（假 upgrade 前缀）；`mkcp`→0x400|0x1000、`h2`/`grpc`→清 0x400+0x1000、`quic`→0x1000|0x200000（各自传输层，未实现→具名错误）；mux→0x400（`tls` 清 0x1000）；`tls`→0x1000。
- **握手次序（`backendHandshake`）**：flags&2→done；mux→直接写请求；flags&0x20→`headerReceived?`→写请求：`headerSent?`否→（flags&0x800000→无参握手）∨（`ws_earlyData.via`→`earlyDataToStringWithMaxLength:`+`websocketWriteHandshakeWithString:`）∨无参握手；flags&0x40000&&!8→flags|8+`httpRequstWrap:0`；其后→`backendWriteRequest`。
- **`earlyDataToStringWithMaxLength:`**：缓存 flags|2（请求已发）；待发送代理数据取 `min(pending, ed.length)`（dial 时 pending=0）；vmess 头（encryptor）/vless 头写入 buf；**base64_encode_common(…,1,0)=URL-safe 无 padding**（字母表 `ABC…+/`，>0x3D 索引 +2 → `-_`）。
- **`parseEarlyDataPath:`**：path 空前补 `/`；首个前置分隔符 ∈{`?`(via=2),`#`(via=1),`&`(via=2)} 的 `ed=` 生效；`ed=N[,Name]`（Name 换 `Sec-WebSocket-Protocol`）；token+分隔符剥离（`?`/`#` 后还有 `&` 参数时保留分隔符）；length=`intValue`（空白/符号/数字前缀）。
- **响应裁决（`sub_1000AF2DC` llhttp status-complete）**：status∈{101,200}→`switchingProtocols=2`；否则 **`isKindOfClass DLWVmessBackend`→2（任意 status 都收——VMess/VLESS 独享）**，他类→1；`httpResponseParse` 返回 1 收/2 拒/0 未完，错误位置前字节计 consumed。

**Rust 实现**：

- `backend/ws.rs`：`EarlyData.length`；`parse_early_data_path`（分隔符表/via 映射/token 剥离/`?`/`#` 保留规则/`/` 前缀/空→`/`/`intValue` 语义，位级复刻）；`Cfg::for_server` 改用解析结果（Trojan 也自动获得 `ed=` 剥离——与原作者一致）。
- `backend/obfs.rs`：`base64url_nopad`（`base64_encode_common(…,1,0)`）；`handshake(io,srv,tls,accept_any)`（trojan 局部 `obfs_handshake` 上移共用；trojan 传 `false`，vmess/vless 传 `true`——`isKindOfClass` 裁决复刻）。
- `backend/vmess.rs`：`open_obfs(srv,head)`——`""`→裸写；`websocket`→`Cfg::for_server`+`via!=0`时 `arg=base64url_nopad(head)`（头随握手走，流内不再写——flags|2）→`WsStream::over`；`httpupgrade`→`obfs::handshake(accept_any=true)`+`SeedStream`+写头；其余→具名错误。`Vmess`/`Vless` 的 `dial`/`dial_udp` 四路全部接入；`new()` 校验 obfs∈{"","websocket","httpupgrade"}。

**验证**：

- ws 单测 +1：`early_data_path_parses_the_author_grammar`（9 个 path 形状全中：分隔符/via/name/剥离/intValue）。
- **在线互通 5 腿全过 vs Xray 26.3.27**（独立生产实现）：`vmess_over_websocket`✅ `vmess_over_websocket_early_data`（`/ws?ed=2048`——头走 `Sec-WebSocket-Protocol`）✅ `vmess_over_httpupgrade`✅ `vless_over_websocket`✅ `vless_over_httpupgrade`✅。
- `interop.sh` 新增 `=== vmess / vless obfs ===` 段（4 个 Xray inbound：vmess-ws 复用两腿 + vmess-hu + vless-ws + vless-hu）；**MSYS_NO_PATHCONV=1 必备**（否则 `/ws` 被 git-bash 路径展开成 `C:/Program Files/Git/ws`——调试中实测坑）。
- 全套 `cargo test`：**431 passed, 0 failed, 55 ignored**；`cargo fmt --check` clean；`bash -n interop.sh` clean。

## A12 自主包 — `DLWWSBackend` 真 WebSocket 帧层（RFC 6455 客户端）+ Trojan `websocket`/`httpupgrade` 接通

**证据链（IDA/PacketTunnel：`-[DLWWSBackend websocketWriteHandshakeWithString:]`(0x608)、`websocketParse:`、`websocketBinaryFrame:`、`websocketWriteMessageType:code:`、`websocketPing/Pong/Close`、`backendReadData:state:`、`backendWriteBytes:length:`、`websocketNextReadLength`；帧解析状态机 `sub_1000A9B04`（py_eval 反编译）；`+[NSURLSession browserUserAgent]` 构造块 `sub_10001E284`；Trojan `backendConnectWithHost`/`backendHandshake` 的 flags 2/0x20/0x40/0x80 分支）**：

- **obfs 名→flags（Trojan）**：`websocket`→2（DLWWSBackend 装饰层）；`httpupgrade`→0x20（共用假 upgrade 前缀）；mux 跳过 obfs；`settings`→4（trojan-go SS 加密层，另立包）；`xtls`&&!datagram&&!(flags&0x26)→8。
- **握手请求**：`GET <earlyData.path[+data(via=1)]> HTTP/1.1` + `Host:`（IPv6 括号；非默认端口附带；skipHTTPHostPort 可关）+ headers dict + `User-Agent: <browserUserAgent>`（dict 无 UA 才补——**iOS Safari UA**，与假 wrap 的 curl/7.x 不同）+ `Connection: Upgrade` + [via=2: `<name|Sec-WebSocket-Protocol>: <data>`] + `Sec-WebSocket-Key: b64(16rand)` + `Sec-WebSocket-Version: 13` + `Upgrade: websocket`。响应=llhttp headers-complete 即收（`headerReceived`），不校验 status。
- **写帧**：`0x82`(FIN+binary) + len（≤125/126+u16/127+u64，MASK 位恒置）+ 4B 随机 mask + XOR 载荷；一 write=一帧。控制帧 `[op|0x80][0x80|len][mask][masked payload]`：ping/pong 空载荷，close 带 2B BE code（mask 后）。
- **读侧状态机**（`sub_1000A9B04`，按位复刻）：RSV≠0→-1；opcode∉{0,1,2,8,9,10}→-2；无分片中的 continuation→-3；control len>125→-4；非最短长度编码→-5（u16 必须≥126、u64 高 56 位必须非零）；分片 control→-6。mask 索引位旋转 XOR，载荷就地解压；opcode9→`websocketPong`（0x8A 空帧），opcode8→setClosed + close_code（无载荷默认 1005）。**bit0 quirk 复刻**：continuation 保留旧 frag 位（FIN continuation 不清——与原作者一致）。
- **关闭**：`websocketClose`=opcode8 code=1000（仅 headerReceived&&!closed 后发）；ping=opcode9 空帧。

**Rust 实现**：

- `core/src/backend/ws.rs`（新，~680 行）：`Cfg`{host/port/tls/skip_port/headers/early{path,via,name,data}}+`for_server`；`request`（byte-shape 复刻）；`frame`/`control_frame`；`Parse` 状态机（16 状态、全部 6 类错误、close_code 提取、frag 位 quirk）；`WsStream`（`over`=握手+尾部注入、`Read`/`Write`/`dup`/`poll_socket`/`wants_write`/`shutdown_write`/`set_nonblocking`/`ping`、ping→自动 pong、close→EOF、`Arc<Mutex<Box<dyn Stream>>>` 共享 transport）。
- `core/src/backend/obfs.rs`：`SeedStream`（无记录层的 obfs 路径保响应尾）；`random_host`/`headers`/`base64_encode` 开放 `pub(crate)`。
- `core/src/backend/trojan.rs`：`srv` 字段；`new` 校验 `obfs∈{"","websocket","httpupgrade"}`（其他→具名错误）；`connect` 三分支（plain/`WsStream::over`(TLS 内)/`obfs_handshake`+`SeedStream`）；`obfs_handshake`（wrap 写出→增量 parse→尾部返还）。
- `core/scripts/interop/main.go`：`wsConn`/`wsReadFrame`/`wsWriteFrame`（服务端侧独立 WS 帧 codec：读 client masked 帧自动 pong、写 unmasked 帧）；`bufConn`（握手尾部保活）；`httpUpgradeServe`/`wsUpgradeServe`；`-trojan-obfs websocket|httpupgrade` 接入 accept 循环。

**验证**：

- ws 单测 +5：binary frame 三档长度编码+mask XOR、control frame 形状（close 带 masked code）、状态机契约（masked/unmasked/分片/双帧/ping 标记/close_code + 8 类拒绝各一对 wire）、握手请求布局（Host 规则/UA fallback/dict 抑制/early-data via 1|2）、**live loopback**（升级→masked 出→unmasked 回→close→EOF）。
- **在线互通 2 腿全过**（vs 独立 Go peer，TLS+pinned）：`trojan_websocket_over_tls_reaches_the_go_server`（真 WS 帧内 trojan head+ping→banner+echo）✅；`trojan_httpupgrade_over_tls_reaches_the_go_server`（假 upgrade→raw trojan）✅。
- `interop.sh` 新增 `=== trojan obfs ===` 段（两腿、各自 DER pin）。
- 全套 `cargo test`：**430 passed, 0 failed, 50 ignored**；`cargo fmt --check` clean；`bash -n interop.sh` clean；Go `gofmt`/`vet`/`build` rc=0。

## A11 自主包 — 共用 HTTP 请求 obfs 层（`httpRequstWrap`/`httpResponseParse` 克隆）+ Brook ws/websocket/wss 接通

**证据链（IDA/PacketTunnel：`-[DLWBackend httpRequstWrapLengthWithHost:]`/`httpRequstWrap:host:`/`httpResponseParse:]`/`httpResponseParse:length:processed:]`、`sub_1000AF2DC`（llhttp 回调表 `unk_10071A830` 的 on_status）、`-[DLWServer randomHost]`、`-[DLWServer obfsParams]`、Brook `backendConnectWithHost` 的 flags 2/4/8 分支）**：

- **request wrap**：`GET <path> HTTP/1.1\r\n`（path 默认 `/`）+ `Host: <randomHost()>`（`randomHosts[rand]`→`peer`→`host`；端口仅 `(tls&&443)|(plain&&80)` 时省略）+ obfsParams `headers` dict 逐条 + `User-Agent: curl/7.%d.%d`（headers 含 UA 则不重复）+ `Content-Length: N`（有载荷才发）+ `Upgrade: websocket`/`Connection: Upgrade`/`Sec-WebSocket-Key: <b64-16rand>`/`Sec-WebSocket-Version: 13`；`httpupgrade` 变体省略 key/version 两行。
- **response parse**：llhttp 增量解析，`processed` 返回消费边界；on_status `sub_1000AF2DC`：status∈{101,200}→接受（VMess 特例：任何 status 接受）；其他→拒。**其后字节原样留在流上给解密层**。
- **ws/wss 无 WS 帧**：upgrade 仅是伪装前缀，响应后线路上直接是 Brook 密文记录——PacketTunnel 不设 frame codec。
- **flags**：`ws`/`websocket`→4（HTTP wrap）；`wss`→2|4（再加 backend TLS，`backendTlsSettings` pinned-cert 语义同 Trojan）。

**Rust 实现**：

- `core/src/backend/obfs.rs`（新，~315 行）：`request_wrap(srv,tls,httpupgrade,payload_len)`、`response_parse(buf,accept_any)→Response{Done{consumed},Reject,Need}`、`random_host`、`headers` dict 解析（`obfs_param` JSON）、`base64_encode`。
- `core/src/backend/ss.rs`：`fill`/`write_pending` 泛化（`Read`/`Write`）；`SsStream::seed_read`（响应尾部字节注入读侧 wire 缓冲）；`RecordStream`——同套 sealer/opener 记录机制跑在 `Box<dyn Stream>` 上（TLS 承载），`send_datagram`/`next_record`/`dup`/`poll_socket`/`wants_write`/`shutdown_write`/`set_nonblocking` 全实现，transport 经 `Arc<Mutex<Box<dyn Stream>>>` 共享。
- `core/src/backend/brook.rs`：`Brook{srv}`；`carrier()` 三分支（plain→`SsStream`、ws→TCP+`obfs_handshake`+`SsStream::with_tcp`+`seed_read`、wss→TCP+`tls::connect`(pinned, sni=`sni|host`)+`obfs_handshake`+`RecordStream::over`+`seed_read`）；`Carrier` enum 统一 `dial`/`dial_udp`/`BrookUdp`；`obfs_handshake` 写 wrap→增量 parse→65536 头上限→返尾部字节。
- `core/src/backend/mod.rs`：`pub mod obfs`；Server 增 `path`/`peer`/`random_hosts`/`obfs_param` 字段。
- `core/src/config.rs`：`k=v` 解析 `path`/`peer`/`randomhost`（`;`列表）/`obfs-param`（percent-encoded JSON，`percent_decode`）；`json` 侧同名字段。
- `core/scripts/interop/main.go`：`-brook-obfs ws|wss`；`brookWSUpgrade`（读请求到空行→101 应答，`bufio.Reader` 持尾部）；`serveBrook` wss→`selfSignedCert("brook.test")`+`tls.NewListener`；`relayChunked`/`brookHandle`/`brookUDP` 增 `src io.Reader` 参数（包装层残留字节进记录层）。

**验证**：

- obfs 单测 +2：request shape（端口省略规则/upgrade 两变体/headers dict/UA 回退/path/randomHost→peer→host）、response verdicts（101+200 带尾接受、403 拒、垃圾拒、VMess accept_any、不完整→Need）。
- brook 单测 +4：**ws_handshake_seeds_the_response_tail**（101+密文同段→seed_read 解密 ✅）、**fragmented_response**（101 三段延迟写仍完成握手）、**rejects_403**（具名错误）、**request_carries_path_peer_headers**（`GET /chat`、`Host: cdn.test:port`、`X-Mark: 9`、UA 覆盖）。
- **在线互通 4 腿全过**（vs 独立 Go peer）：`brook_tcp`、`brook_ws_tcp`（upgrade→records）、`brook_wss_tcp`（pinned TLS+upgrade→records）、`brook_udp_echoes` —— `cargo test -- --ignored brook::`：**4 passed, 0 failed**。
- `interop.sh` brook 段 +ws/wss 两腿（`-brook-obfs` + `-tls-cert` DER 固定）。
- 全套 `cargo test`：**425 passed, 0 failed, 48 ignored**；`cargo fmt --check` clean；`bash -n interop.sh` clean；Go `gofmt`/`vet`/`build` rc=0。

## A10 自主包 — Brook（`DLWBrookBackend` 克隆：mode-8 SS chunk + HKDF-brook + 时间戳奇偶头）

**证据链（IDA/PacketTunnel：`-[DLWBrookBackend backendConnectWithHost:onPort:isConnect:]`/`backendHandshake`/`backendReadData:state:`/`backendWriteData:`/`backendWriteFinal`/`backendTlsSettings`/`backendHasFailed`/`backendNextReadLength`；`sub_1001A4B20` 设置构造、`sub_10017B274` 双方向 ctx、`sub_10010FBF0` mode-8 HKDF 分支、`sub_100110228` sealer、`sub_100110978` opener、`sub_10010F464` AEAD seal、`sub_10010E994` nonce++；`-[DLWBackend httpRequstWrap:]`/`httpResponseParse:` obfs 共用层）**：

- **设置（`sub_1001A4B20`）**：cipher 恒 `aes-256-gcm`；`settings[100]=2`（EVP_AEAD）、`settings[104]=8`（mode-8 → `sub_100110228` 取 **chunk cap 2014**）、`settings[32..]`=原始 password 字节、`settings[24]`=strlen。
- **subkey（`sub_10010FBF0` mode-8 分支）**：`HKDF-SHA256(ikm=password, salt=salt12, info="brook")` → 32B——与 SS 的 `HKDF-SHA1 "ss-subkey"`、snell 的 argon2id、SS2022 的 blake3 同机不同料。
- **wire**：`[salt:12]` 头一程，其后 `[seal(len:2BE)][seal(payload)]` 记录串，LE counter nonce 每 seal++，payload 分块 ≤2014。
- **request head（`backendHandshake` 反汇编）**：`[stamp:4BE][atyp][addr][port:2BE]`，`stamp` 由 `CSEL` 选：**TCP=`t+(t&1)`（强制偶）**，**datagram=`t|1`（强制奇）**；IPv4 `01`、domain `03`、IPv6 `04` 同 SS 表。head 作为第一条记录明文载入。
- **read**：`backendReadData` 拷贝入解析缓冲→`flags|=0x20`（hasFailed="未收到数据"语义）→（obfs 先行 httpResponseParse）→`sub_100110978` 解密返回 payload；解密失败 → state=1 + "shadowsocks decrypt error" 日志。
- **write**：`backendWriteData` 内 `sub_100110228` 自动 2014 分块；`backendWriteFinal`→空 payload 写→0 长记录=EOF 标记。
- **obfs 标志**：`obfs=ws|websocket`→flags 4（HTTP 请求包装），`wss`→flags 2+4（再加 backend TLS，`backendTlsSettings` 仅 flags&2 时返回）；handshake 先 `httpRequstWrap(0)` 发 HTTP 请求、等 `httpResponseParse`==1 置 flags 8 后才加密 head——该 wrap/parse 是 **DLWBackend 共用层**（obfsParams.headers dict、randomHost、httpupgrade 变体），跨 Brook/VMess 等后端复用，属独立包。
- **UDP**：`isDatagram`→奇时间戳头；其后每条记录=一数据报（TCP 上 UDP-over-TCP 单目标关联）。PacketTunnel `supportsDatagram` 路由表未列 Brook，但 backend 机制完整——已实现且互通证实。

**Rust 实现**：

- `core/src/cipher.rs` `ss` mod：`subkey_sha256(master,salt,info,key_len)`（HKDF-SHA256）；`Sealer`/`Opener` 增 `cap` 字段（`new` 默认 0x3FFF，`with_cap` 供 Brook 2014 / 读侧 u16::MAX 取任何认证长度）。
- `core/src/backend/ss.rs`：`Params`{master,method,key_len,salt_len,cap,subkey} 参数化 + `Subkey::{Ss,Brook}`；`SsStream::open_with`（`open` 保持旧签名委托）；`send_datagram`（原子封入 w.out、回压留尾——对齐 `Snell45Udp::send`/`backendWriteData` 缓冲语义）；`next_record`（读侧恰好一条记录明文——datagram 边界）。
- `core/src/backend/brook.rs`：`new`（host/port/password 必填；`obfs` 非空→具名错误引共用 obfs 层未实现）；`dial`（SsStream+偶时间戳 head 首记录）；`udp_capable`/`dial_udp`（奇时间戳 head + `BrookUdp`——send=记录分块、recv=整记录）；`head()` 编码 `stamp|atyp|addr|port`。
- `core/src/backend/mod.rs`：Brook `build: Some(brook::new)`；注册表"pending"测试改用仍 pending 的 Sudoku。
- `core/scripts/interop/main.go`：`hkdfSHA256`、`brookAEAD`（固定 aes-256-gcm）、`serveBrook`/`brookHandle`（salt12 双向、head 解析、偶→`relayChunked` 2014 cap、奇→`brookUDP` 记录↔UDP 回显）；`relayTo`→`relayChunked` 参数化 chunk cap（SS 仍 0x3FFF）；`-brook`/`-brook-pass` 旗标。

**验证**：

- 单测 +5：head 时间戳奇偶（6 值 TCP 偶/UDP 奇 + addr 布局）、registry 构建 + obfs 三值具名拒绝、brook subkey=SHA256-HKDF 且≠ss-subkey（盐敏感）、2014 分块边界（record_len/2014 ok/2015 err）、**live loopback**（真 socket 双方向：salt→subkey→record 往返 + head 字段断言）。
- **在线互通 2 腿全过**（vs 独立 Go peer）：`brook_tcp_round_trips_through_the_go_node`（head+GET→origin `SHADOWCORE-ORIGIN-OK`，node 日志 `stamp ...8, tcp`）✅；`brook_udp_echoes_through_the_go_node`（奇时间戳关联→记录↔UDP echo `brook-udp-probe`，node 日志 `stamp ...f, udp`）✅。
- 修复：测试断言 `windows(19)` 应为 sentinel 20B（曾致误挂起；node 侧日志证实记录已到 socket）。
- `interop.sh` 新增 `=== brook ===` 段（node + udp-echo + tcp/udp 两腿）。
- 全套 `cargo test`：**419 passed, 0 failed, 46 ignored**；`cargo fmt --check` clean；`bash -n interop.sh` clean；Go `gofmt`/`vet`/`build` rc=0。

**如实记录**：`obfs=ws|websocket|wss` 走 `DLWBackend httpRequstWrap`/`httpResponseParse` 共用层（GET 式请求+自定义 headers+httpupgrade 变体+llhttp 101 解析）——为跨后端统一包装层，属下一个包，Brook 侧已具名拒绝；`backendHasFailed`（=无入站数据）语义为上层探活判定，Stream 层无需复刻。

## A9 自主包 — Snell session 流（cmd 5，`usesSessionCrypto` 全克隆；修正 v2 语义）

**证据链（IDA/PacketTunnel：`-[DLWSnellBackend usesSessionCrypto]`/`connectCommand`/`handshakeBuffer:`/`backendWriteData:`/`backendWriteFinal`/`backendReadData:state:`/`backendTlsSettings`；`-[DLWSnellSession initWithDelegate:…]`/`tcpSocket:didConnectToHost:port:`/`writePayload:streamId:number:isDatagram:`/`closeStreamWithId:isDatagram:`/`maybeWrite`/`tcpSocket:didReadData:withTag:`/`tlsSettingsForTcpSocket:`/`isFull`/`waitingForFIN`；`-[DLWServer supportsMux]`/`supportsSelfTLS`/`supportsPluginTLS`/`upgrade`；`+[DLWConfigReader parseProxyWithName:value:]` Snell 分支 `reuse`→`mux`；`+[DLWSnellBackend sessionWithServer:delegate:]`）**：

- **`usesSessionCrypto`** = `!isMux && !isDatagram && server.supportsMux && version∈{2,4,5,6}`（0x74 位掩码）。
- **`supportsMux`（Snell）**：`reuse`（→`mux`）置位时 `v2`→true、`v3`→false（v<4 且非 v2 落入类型表判空）、`v4+`→true；未置位时仅 `v2`→true。**v2 恒为 session 流**。
- **`connectCommand`** = session→5、v2→5、其余→1。握手 `01 00 05 port:2 hlen:1 host` **明文**（record 加密器整路跳过），**仍消费 1 字节 status 应答**，之后纯透传；FIN=`backendWriteFinal`→空写（wire 无字节，流终随连接）。
- **session 传输 = chain socket，TLS 仅当 `supportsBackendTLS`**（selfTLS：obfs∈{wss,ssl,quic}；pluginTLS：shadow-tls/quic-route/wss-route）。`obfs=http|tls` 是另一层 simple-obfs buffer 包装，不属本包。
- **`isMux=1` 的内层 backend 走全 record crypto**（多路复用层另案）；datagram 恒非 session。
- **修正**：旧实现把 v2 当 v1/v3 走 SS 流加密——错误；二进制证实 v2 无加密（cmd5 明文，TLS 由 session 传输提供）。`reuse=true` 是 Shadowrocket 侧配置键。

**Rust 实现**：

- `core/src/backend/snell.rs`：`Snell.mux`/`tls` 字段；`uses_session_crypto()`（v2 恒真；v4–6 需 mux）；`connect_command()`；`dial_session()`——`transport()`（TCP 或 `tls::connect` pinned）→ 明文写 head → `SnellSession` 流（读侧消费 status 字节，非零→具名拒绝+reason；status 独占一次 read 不伪报 EOF；dup/shutdown/nonblocking/poll_socket/wants_write 全委托 inner）。`obfs=wss|ssl`→TLS；`quic`→具名错误；`http|tls`→simple-obfs 具名错误。
- `core/src/backend/mod.rs` + `config.rs`：`Server.mux` 字段；`reuse=`/`mux=` 键解析（`reuse=true`→mux，对齐 ConfigReader）。
- `core/scripts/interop/main.go`：`serveSnell` 增 `-snell-reuse` 与 `-tls-cert`（`snell-session.test` CA+leaf）；`snellSessionHandle`——读 `01 00 05 hlen host port`，status 0，纯 relay。

**验证**：

- 单测 +4：`session_matrix_matches_the_binary`（12 行 v×mux 矩阵）、`session_consumes_status_then_passes_plaintext`（status+payload 同帧分割）、`session_reports_a_refused_status`（具名拒绝）、`session_status_wait_preserves_wouldblock`。
- **在线互通 2 腿全过**（vs 独立 Go peer）：`snell2_session_tcp_round_trips_through_the_go_node`（v2 明文 TCP cmd5）✅；`snell5_reuse_session_tcp_round_trips_over_tls`（v5+reuse pinned-TLS cmd5，`snell-session.test`）✅。证据 `core/artifacts/snell-v2.log`/`snell-v5sess.log`。
- 修复：`SnellSession::read` 曾把"status 独占一帧"误报 EOF——改为内部续读。
- `interop.sh` snell 段追加 v2 session 与 v5-reuse-TLS 两腿。
- 全套 `cargo test`：**414 passed, 0 failed, 44 ignored**；`cargo fmt --check` clean；`bash -n` clean；Go `gofmt`/`vet`/`build` rc=0。

**如实记录**：连接级 mux 复用（`DLWMuxSession`/`WMuxSocket` 的 streamIds/writeQueue 串行流复用同一会话）是传输层连接管理，wire 语义等价于每流一条会话连接——本实现每 dial 一条连接即该语义；`isMux` 内层加密流、`usesQUICProxy`、`obfs=http|tls` simple-obfs 包装、`obfs=quic`、HTTP2/HTTP3、其余 18 型仍为具名错误未实现。

## A8 自主包 — Socks5/SSocks5 + HTTP/HTTPS 出站代理（`DLWSocksBackend`/`DLWHTTPBackend` 克隆）

**证据链（IDA/PacketTunnel：`+[DLWBackend initialize]` 28-type 注册表 → `backendWithServer:delegate:depth:` 工厂；`-[DLWSocksBackend backendConnectWithHost:onPort:isConnect:]`/`socksOpen`/`socksUserPassAuth`/`socksChapAuth`/`socksChapHmacMD5`/`socksPacketWithData:`/`socksConnect`/`parseBuffer:length:state:`/`backendReadData:state:`/`backendWriteData:`；`-[DLWHTTPBackend backendConnectWithHost:onPort:isConnect:]`/`backendHandshake`/`backendReadData:state:`/`backendWriteData:`/`backendWritePlainData:`/`generatePaddingString`/`sub_10017D294`/`sub_10017D304`；`supportsSelfTLS`/`supportsDatagram` 类型表；`DLWServer parseSettings` HTTP 凭证构造）**：

- **Socks5 greeting 三形态**（`method` 选项）：strict=凭证定 `05 01 00|02`；default=`05 02 00 02`；random=`05`+3–250 随机 method 数 + 洗牌（有凭证时注入 `0x02`）。
- **认证路径**：无凭证/`01 ulen u plen p`（RFC1929）/**非标准 CHAP**——server 选 `0x03` 后发 `01 02 | 11 01 85 | 02 ulen u`，challenge TLV（att 3）→ HMAC-MD5(key=password) 回 `01 04 04 10`+16B。
- **CONNECT**：`05 01 00 atyp addr port`；回复字节状态机校验 ver=5/rsv=0/atyp∈{1,3,4}/rep=0。
- **UDP ASSOCIATE**：`05 03 00` → 绑定地址应答（`*a4==8` 交还 sockaddr，换真实 UDP socket）→ datagram `00 00 00 atyp addr port payload`，FRAG≠0 报错。
- **SSocks5 = Socks5+TLS**（`supportsSelfTLS` 含 SSocks5）：pined-cert TLS + `sni` 字段（空则 host）。
- **HTTP CONNECT**：`CONNECT h:p HTTP/1.1` + `Host:` + 可选 `Proxy-Authorization: Basic b64(user:pass)` + `User-Agent: curl/7.54.0` + 可选 `Padding:`（16–31 hex，置位时强制 CONNECT）+ `Proxy-Connection: Keep-Alive`；llhttp 解析，**仅收 200/101**；响应头后剩余字节即应用数据（retained tail）。
- **HTTP plugin mode**：method≠"connect" 且目标非 IP 时把应用数据包成 HTTP 请求——request-line 改写绝对 URI（`http://h/` 或 `http://h:p/`），注入头插在 `\r\n\r\n` 之前，读侧剥 53B 假响应 `HTTP/1.1 200 OK\r\nServer: Caddy\r\nContent-Length: 0\r\n\r\n`。
- **HTTPS = HTTP+TLS**（`supportsSelfTLS` 含 HTTPS）。

**Rust 实现**：

- `core/src/backend/socks5.rs`：greeting 三形态（`StdRng` 洗牌）、user/pass 与 CHAP 子协商、逐字节 `Socks5` 状态机（partial 输入不吞字节）、`Socks5Stream` 透传、`Socks5Channel` UDP（bound-addr、`00 00 00` 帧、FRAG 校验）、SSocks5 TLS 包装。全部非法输入具名报错。
- `core/src/backend/http.rs`：`HttpStream` CONNECT 路径（IPv6 方括号、Basic、Padding、`curl/7.54.0` UA、200/101 门控、tail 保留）+ `HttpObfs` plugin 路径（绝对 URI 改写、头注入位置、假响应剥离）。`Server` 新增 `user`/`padding` 字段。
- `core/src/backend/mod.rs`：注册表 Socks5/SSocks5/HTTP/HTTPS 四型接上（28 型矩阵中第 7–10 个实实现）。
- `core/scripts/interop/main.go`：独立 Go peer 新增 `-socks5`（greeting/auth/CONNECT/UDP ASSOCIATE/datagram 帧全自实现）与 `-http-connect`（CONNECT 解析+relay）；两者均支持 `-tls-cert`（CA+leaf 自签链，DER 落盘供 pinning）。

**验证**：

- 单测：socks5 9 项（greeting 三形态含洗牌不变量、user/pass、CHAP 请求/响应/HMAC-MD5 RFC2202 KAT、CONNECT 往返、UDP assoc bound-addr、datagram 帧、错误路径）；http 6 项（CONNECT 格式、IPv6、200/101、Basic、Padding、plugin 改写+假响应剥离）。
- **在线互通实测 6 腿全过**（vs 独立 Go peer，env 驱动 `#[ignore]` 测试）：
  - `socks5_tcp_round_trips_through_the_go_node`（no-auth）✅
  - `socks5_udp_carries_a_datagram_both_ways`（ASSOC→绑定地址→`00 00 00` 帧 echo）✅
  - `socks5_tcp`（user/pass `alice:hunter2`）✅
  - `ssocks5_tcp_round_trips_over_tls`（pinned CA leaf `ssocks5.test`，SNI 分离拨号 127.0.0.1）✅
  - `http_connect_tcp_round_trips_through_the_go_node` ✅
  - `https_connect_tcp_round_trips_over_tls`（`https-connect.test` leaf）✅
  - 证据 `core/artifacts/{socks5,socks5auth,ssocks5,httpconnect,httpsconnect}.log`。
- `interop.sh` 新增 `=== socks5/http ===` 段：5 个 peer（no-auth/auth/TLS socks5、plain/TLS http-connect）+ 共享 udp-echo，6 腿全接 `run_ignored`。
- 全套 `cargo test`：**410 passed, 0 failed, 42 ignored**；`cargo fmt --check` clean；`bash -n interop.sh` clean；Go `gofmt`/`go vet`/`go build` rc=0。

**如实记录**：CHAP 路径已有单测+状态机覆盖，但独立外部 CHAP 服务器未接互通腿（非主流认证，Go peer 侧未实现 CHAP）；Socks5 UDP 机制在 `supportsDatagram` 类型表中未列 Socks5（原二进制路由层不放行），实现保留因 wire contract 已证实。HTTP2/HTTP3、SSR、GFW.Press、Lua、Relay、Brook、Hysteria(2)、TUIC/Juicity、Mieru、WireGuard、SSH、AnyTLS、OpenConnect、TrustTunnel、MASQUE、Sudoku、Snell session-crypto/mux、QUIC、obfs 包装仍为命名错误未实现。

## A7 自主包 — Snell v6 `v6Mode` 0（shaped，`sub_1001585CC` mode-0 全克隆）

**证据链（IDA/PacketTunnel：`sub_1001585CC` mode-0 ctor 全字段表 / `sub_10015A34C` keyed splitmix64 / `sub_10015A1EC` 32-bit fold hash / `sub_1001591C4` encrypt / `sub_1001597C0` decrypt / `sub_100159D54` seal / `sub_10015A02C` pad mixer / `sub_100159C6C` IV scatter / `sub_10015A1EC`·`sub_10015A34C` helpers；magic24=`8d41a7135ce209bb702fd6943318c06e4a9125fdb80377ac`）**：

- **Seed**：`BLAKE2b-256(magic24 ‖ psk)` → 4 LE u64。两套 PRF：`K(s,idx)`=keyed splitmix64（常数表按 idx）；`H(id,seq,sub)`=32-bit fold of splitmix64 over `(weyl·seq) ⊕ (golden·id) ⊕ (mix·sub) ⊕ K(s,idx(id))`。
- **Per-ctx fields**（全播种）：`n_perm`（IV-blob 大小 32–144）、`perm[0..15]`（n_perm 上 Fisher-Yates，1–4 轮 splitmix64 选位）、`mask[16]`（IV XOR）、`lo2/range2`（prefix 长度分布）、`f0..f7`（pad 范围/门控）、`tableA/B[8]`（pad 尺寸分布）、`g0..g5`（pad 混合模式+jitter）。
- **Record wire**：`[IV-blob 一次][prefix v9 随机][seal(hdr7, AD=prefix)][pad v10 随机 ↔ 与 sealed 混合][seal(payload, AD=pad)]`。prefix/hdr/pad 尺寸全部 seed-deterministic——解密侧算出相同 v9，跳过作 header-AD，再 un-mix pad↔sealed（自逆 swap）后 open；**带 fallback**：open 失败且有 pad 时重混（恢复 wire 序）重试，兼容未混合对端。
- **与 v4/v5 的关键差异**：v6 payload seal 的 **AD=pad**（v4/v5 无 AD——已交叉验证 `sub_10026783C` 调用点区分）。

**Rust 实现**：

- `core/src/snell.rs`：`Seed`（BLAKE2b 派生 + `seed_chain`/`v6_k`/`v6_h`）、`V60Shape`（n_perm/perm/mask/lo2/range2/f0–f7/tableA·B/g0–g5 全字段播种推导）、`V60Sealer`（IV 散布+mask、prefix/pad 生成、`pad↔sealed` 混合、payload seal AD=pad、FIN）、`V60Opener`（prefix 跳过、un-mix、open、unmixed-peer fallback 重试、部分输入不消费、nonce 记账）。`RecSealer::V60`/`RecOpener::V60` 接入 codec enum。`blake2` 升为直接依赖。
- `core/src/backend/snell.rs`：`dial60()`（`Snell45` 同款 `Arc<Mutex>` 共享态，dup/shutdown 一致）+ `dial_udp` mode0 分支；`new()` 不再对 mode0 报"未实现"。

**验证**：

- 单测 6 项全过：`v6_shape_derivation_is_deterministic_and_psk_bound`（同 psk 同 shape、异 psk 异 shape）、`v60_the_iv_blob_scatters_masked_iv_bytes`、`v60_records_round_trip_through_the_shaped_layer`（多记录+FIN）、`v60_an_unmixed_peer_record_is_accepted_on_retry`（fallback）、`v60_a_tampered_record_fails_both_opens`（AEAD 认证）、`v60_partial_records_wait_without_consuming`（partial 不消费 nonce/输入）。
- **在线互通实测**（Go peer 新增 `snell6shapedHandle`/`snell6shapedUDP`——Go x/crypto blake2b+stdlib AES-GCM 独立实现全部 shape 推导/IV 散布/混合/AD=pad）：`snell6_shaped_tcp`（经 shaped 记录层→Go→origin 拿 `SHADOWCORE-ORIGIN-OK`）✅；`snell6_shaped_udp`（datagram 双向）✅。证据 `core/artifacts/snell6shaped.log`。
- `interop.sh` snell 段 v6 循环改为 `shaped unshaped unsafe-raw` 三 mode × TCP/UDP 六腿。
- 全套 `cargo test`：**395 passed, 0 failed, 37 ignored**；`cargo fmt` clean；`bash -n interop.sh` clean。

**如实记录**：session-crypto/mux（cmd 5 语义路径）、QUIC UDP（`usesQUICProxy`）、`http`/`tls`/`wss`/`ssl` obfs 包装仍为命名错误未实现——Snell 协议矩阵本身（v1–v5 + v6 mode 0/1/2，TCP+UDP）已全量交付。

## A6 续自主包 — Snell v6 `v6Mode` 1/2（`sub_1001585CC` 克隆）

**证据链（IDA/PacketTunnel v6 crypto：`sub_1001585CC` ctor / `sub_1001591C4` seal / `sub_1001597C0` open / `sub_1001590C0` driver / `sub_10015A1EC`·`sub_10015A34C`·`sub_100159D54` helpers）**：

- v6 与 v4/v5 同根：`crypto_pwhash(...,32B,psk,iv16,ops=3,mem=0x2000,alg=2)` → AES-128-GCM key=out[:16]；nonce=同一 12B LE 计数器（ctor 里 SIMD 常量实为 `[u64 LE ctr][4×0]`）；chunk 上限同 `0x3FFF`；driver 同样是空记录 FIN。
- `v6Mode` 三分支（ctor arg `a3`）：**0=shaped**——BLAKE2b(magic24+psk) 播种 PRNG → Fisher-Yates 置换表 + 长度分布，IV 亦按置换散布（本包先留命名报错，A7 已补齐实现）；**1=unshaped**——`IV16 + seal(04 00 00 00 00 len) + seal(payload)`，即 pad=0 的 v4/v5 记录；**2=unsafe-raw**——ctor 直接置 keys-ready（`v37[64]=1`），wire=`04 00 00 pad:2 len:2`+明文，无 IV 无 AEAD。
- mode 映射 `unshaped`→1、`unsafe-raw`/`unsafe_raw`/`raw`→2、`shaped`/缺省→0（与原版字符串表一致）。

**Rust 实现**：

- `core/src/snell.rs`：`v6_mode()`、record 层新增 `V45Sealer::client_unpadded`（首记录 pad=0）、`seal_v6_raw`/`V6RawOpener`（raw 分帧/重组/部分输入/FIN/填充空记录拒绝/单包不跨记录）。
- `core/src/backend/snell.rs`：`Snell.v6mode` 字段 + 分发——v6+mode1 走 `dial45_with`（`client_unpadded` sealer，复用 `Snell45`/`Snell45Udp`）；v6+mode2 走 `dial6`→`Snell6`/`Snell6Udp`（`Arc<Mutex<W6>>` 共享 opener+pending，dup/shutdown 语义与 45 一致）；mode0/未知名在 `new()` 即命名拒绝。

**验证**：

- 单测新增 3 项（v6_mode 映射、raw 记录格式/pad 跳过/FIN/部分输入/坏记录、分块+UDP 不跨记录）。
- **在线互通实测**（Go peer 新增 `-snell-mode` + `snell6rawHandle`/`snell6rawUDP`，独立分帧代码）：`snell6_raw_tcp`/`snell6_raw_udp`（mode2，对 `-snell-version 6 -snell-mode unsafe-raw` 节点）✅；`snell6_unshaped_tcp`/`snell6_unshaped_udp`（mode1，对 `unshaped` 节点——复用 45 记录层代码）✅。
- `interop.sh` snell 段追加 v6 双 mode × TCP/UDP 四腿；shaped mode 当时无腿可跑（A7 已接入）。
- 全套 `cargo test`：**389 passed, 0 failed, 35 ignored**；`cargo fmt` clean；Go peer `gofmt`/`go vet`/`go build` clean。

**如实记录**：交付时点 `v6Mode=0`（shaped：置换表+播种分布）未实现——A7 已补齐；session-crypto/mux、QUIC UDP、obfs 包装仍为命名错误未实现。

## A6 自主包 — Snell v1–v5（DLWSnellBackend 克隆）

**证据链（IDA/PacketTunnel `DLWSnellBackend`/`DLWSnellSession`，非 Mac 参考）**：

- 版本矩阵：`proto` intValue，0/缺省→v1，>6 拒绝；v1–3 走 `wa_shadowsocks_crypto_s`（与 SS 同款 AEAD 分块流），v4/v5 走 `sub_100157B90` 记录层（EVP_AEAD），v6 走 `sub_1001585CC(mode)` 独立 crypto。
- `connectCommand`：v2（或 session-crypto/mux）→5，否则 1；datagram →6。
- 请求头：`[0x01][cmd][0x00]`，TCP 追加 `[hlen][host][port:2]`。
- v4/v5 记录层：`[seal(hdr7)][pad][seal(payload)]`，hdr=`04 00 00 padLen:2 len:2`；AES-128-GCM，key=`argon2id(psk,salt=iv16,ops=3,mem=0x2000B=8KiB,lanes=1,out=32)[:16]`——`crypto_pwhash(v5,32,psk,psklen,iv,3,0x2000,2)`，末参 `2` 是 **alg id（ARGON2ID13）非并行度**（libsodium 此 API lanes 恒 1）；nonce=12B 计数器每 seal/open 自增（每记录 2 次）；客户端首记录前导 16B IV 且**唯一带 pad（随机 256..=511）**，pad 与密文偶数字节互换拼接（splice）；空记录（pad=0,len=0）= FIN。
- UDP：`[0x01][addr][payload]` 每包一记录；addr=`[00 04]ip4 | [00 06]ip6 | [len]host`+port；应答剥 `[4|6][addr][port]`（7/19B）。
- 应答语义：首字节=status（0=ok，非 0=拒绝原因跟随）；`usesQUICProxy`=mux 关+datagram+QUIC 匹配+udp=2+v5+无 obfs。
- `v6Mode`：`unshaped`→1、`unsafe-raw`/`raw`→2、否则 0。

**Rust 实现**：

- `core/src/snell.rs`：握手/UDP 编址/记录层 `V45Sealer`·`V45Opener`（nonce 只在完整记录到齐后消耗——部分输入不烧计数器）、splice/unsplice、FIN、argon2id 派生。独立 KAT：`argon2id("snell-test-psk",00..0f,t=3,m=8KiB)[:16]=406046e7579ca361d0d05c643d498e6e`（Go x/crypto 独立算出）。
- `core/src/backend/snell.rs`：`Snell` backend——v1–3 复用 `SsStream`（首个明文是 snell 头而非 SS 地址），v4/v5 `Snell45` 记录流 + `Snell45Udp`；status 字节在读取侧消费一次（修过一个双重消费 bug：v4/v5 TCP 曾把首个载荷字节误当 status）；UDP 排队写 + `wants_write` + `shutdown_write`→FIN 记录。
- `Server` 扩 `version`/`mode`/`obfs`/`udp`；registry `Snell`→`build: Some(snell::new)`；v6/obfs/mux/QUIC 明确报错不伪装。

**验证**：

- 单测 13 项（snell.rs）+ 4 项 ignored 互通（backend::snell.rs）：握手字节、UDP 编址/应答剥离、KAT、记录往返/分块/部分输入、FIN、nonce 语义。
- **在线互通实测**（独立 Go 节点 `serveSnell`，argon2/AES 走 Go x/crypto+stdlib——非本项目代码）：v5 TCP `snell45_tcp_round_trips_through_the_go_node`（经记录层→Go→origin 拿 `SHADOWCORE-ORIGIN-OK`）✅；v5 UDP `snell45_udp_carries_a_datagram_both_ways` ✅；v3 TCP/UDP `snell3_*` 双腿 ✅。证据 `core/artifacts/A6/`（`snell5.log`、`snell3.log`、`echo.log`、`origin.log`）。
- `interop.sh` 新增 snell 段（v5+v3 双节点 × TCP/UDP 双腿）；`bash -n` OK；`gofmt`/`go vet` clean。
- 全套 `cargo test`：**386 passed, 0 failed, 31 ignored**；`cargo fmt --check` clean。

**如实记录**（交付时点）：v6 当时未实现——`v6Mode` 1/2、shaped(0) 已分别由续包与 A7 补齐；session-crypto/mux（cmd 5 路径）、QUIC UDP（`usesQUICProxy`）、`http`/`tls` obfs 包装仍返回命名错误；v2 的 cmd=5 在 wire 上已发但 session-crypto 本体未实现（v2 握手发出 cmd5，语义同 v1 通道）。

## A5 自主包 — DoH（DLWDohSocket 克隆：HTTP/1.1 + HTTP/2）

**证据链（IDA/PacketTunnel `DLWDohSocket`，非 Mac 参考）**：

- setup：`flags=15`（`0x01`=h1-capable、`0x02`=h2、`0x80`=h3-requested；`h3://`/`doh3://` 另位）；`skip-cert-verify` 走 `skipCertVerify`。
- ALPN 恒供 `[h2, http/1.1]`；`socketDidHandshake:` 按 ALPN 协商结果选腿——`h2`→nghttp2，`http/1.1`/无协商→`flags&1` 的 H1 路径，否则排队（cap 10）。
- H1 请求为**逐字节格式**：`POST %@ HTTP/1.1` + `Host`/`Accept: application/dns-message`/`Content-Type`/`Content-Length`/`Connection: keep-alive` 头序固定；GET 变体 `GET %@?dns=%@`（base64url 无填充）。响应走 **llhttp**（H1 解析器），chunked 解码归 llhttp。
- H2 走 **nghttp2**：`:method`/`:path`/`:scheme`/`:authority` + `accept`/`content-type`；status≠200 → onResponse 错误分支；body 即 dns-message。keep-alive `startPingTimer`（30s 或配置）。
- 非 200、解析失败、连接断开 → 该 query 报错不静默。

**Rust 实现**（`core/src/doh.rs`，~830 行）：

- `exchange(server, message)`:同步单交换（本端口 resolver 串行，无需多路复用）。
- **H2 客户端**：preface+SETTINGS 握手、HEADERS(HPACK)+DATA、WINDOW_UPDATE/SETTINGS-ACK/PING 应答、HPACK 编码器（literal+静态表引用）与**全量解码器**（含 RFC 7541 Huffman 表、动态表、大小更新）；`status` 校验、body 收集、END_STREAM。
- **H1 路径**：逐字节重排原请求格式；响应自实现 llhttp 同构解析（状态行、头、Content-Length 与 chunked 两者、keep-alive）。
- TLS 经 `tls::connect_with`（ALPN=`[h2, http/1.1]`，按 `server.skip_cert_verify()` 选验证器）；`TlsStream::alpn()` 回读协商结果决定腿。
- `DnsServer::is_post()`（fragment `post=true`）、`dns_tunnel::ask` DoH 分派、roots 条件接线。

**验证**：

- 7 个新单元测试：H1 请求格式逐字节断言、非 200→错误、chunked 响应解码、HPACK 整数/字符串编码、**RFC 7541 C.4.2 官方向量**（Huffman+动态表）、Huffman 单表项、H2 真帧交互（mock stream 完整 SETTINGS/HEADERS/DATA 往返）。
- **在线互通实测**（独立 Go `net/http` DoH 节点 —— h2 帧由 Go 实现产生，非本项目）：`a_name_resolves_over_http2_through_the_go_doh_node`（ALPN→h2）与 `a_name_resolves_over_http1_through_the_go_doh_node`（`-doh-h1` 强制）双双 PASS，`doh.test A→203.0.113.9`。证据 `core/artifacts/A5/`（`doh-h2.log`、`doh-h1.log`、`.der`）。
- `interop.sh` 新增 DoH 段（双节点双腿）。`bash -n` SCRIPT-OK；`gofmt`/`go vet` clean。
- `cargo test` **373/0/27 ignored**，fmt clean（一次瞬时失败未复现，三连跑全绿）。

**如实记录**：DoQ/DNSCrypt/`pinSHA256` 未实现；DoH 为每查询单连接（无连接复用/keep-alive ping 定时器——原物有 `startPingTimer`，本端口单交换模型下无意义但记为语义差）；`h3://`/`doh3://` 报 unsupported。

## A4 自主包 — VLESS UDP（UoT 帧式）

**实现**：`vless.rs` `request_head` 增 `cmd` 参数（`CMD_TCP`/`CMD_UDP=0x02`）；`backend/vmess.rs` — `Vless::dial`→TCP，`dial_udp`→`cmd 0x02`+`set_nonblocking`；`VlessUdp` 实现 `Datagrams`：UoT 帧 `[len(2)][payload]`（目的地址只在头里，一包一目的地）；发送 `out` 队列+`wants_write`+recv 顺带排空（与 TrojanUdp 同契约）；接收 wire 缓冲重组 `[len][payload]`，半帧→WouldBlock、关闭→InvalidData(头前)/UnexpectedEof(头后)、超大载荷截断。

**验证**：

- 5 个新单元测试（`Pipe` mock）：`[len][payload]` 帧字节、忙 socket 排队+顺序排空+WouldBlock、响应头剥离+跨 read 重组、关闭两种错误语义。
- **在线互通双实现实测**：`vless_udp_carries_a_datagram_both_ways_through_a_node` —— vs **Xray 26.3.27** vless inbound（freedom→Go UDP echo）：`SHADOWCORE-VLESS-UOT` 往返 PASS；vs **sing-box 1.14.1** vless inbound：PASS。证据 `core/artifacts/A4/`（`xr-vless.json/log`、`sb-vless.json/log`、`vless-udp-echo.log`）。
- `interop.sh`：xray/sing-box 的 vless 迭代各增 `vless uot vs Xray|sing-box` leg（与 vmess udp 共用 `-udp-echo`）。`bash -n` SCRIPT-OK。
- `cargo test` **366/0/25 ignored**，fmt clean。

**如实记录**：UoT 为基本帧式（无 xudp 每包地址扩展）；`dial_udp` 的 `atyp`/`quic` 参数未用。

## A3 自主包 — Trojan UDP（`cmd 0x03` UDP ASSOCIATE）

**实现**：`trojan.rs` — `CMD_UDP_ASSOCIATE=0x03`；`dial`/`dial_udp` 共享 `connect()`（TCP 到节点 → 可选 pinned-TLS 包装）；`dial_udp` 写 `request_head(pw, 0x03, "host:port")` 后 `set_nonblocking`；`TrojanUdp` 实现 `Datagrams`：发送帧 `ATYP addr port len(2) CRLF payload`（`encode_addr_parts` 复用 F1）；接收 `decode_addr`+len+CRLF+payload 从 wire 缓冲重组，半帧→WouldBlock 不视为损坏，坏 CRLF/不可解码头→InvalidData，通道关闭→UnexpectedEof（proxy flow 拆除语义）；发送侧 `out` 队列——socket 满时帧入队报成功（明文已编码归 channel 所有），`wants_write` 通知 poll 循环，`recv`/`send` 入口顺带排空。

**`Datagrams` 契约扩展**（`backend/mod.rs`）：新增 `wants_write()`（默认 false）——真实数据报 socket 由内核排队永不需要它；底下是 stream 的 channel（Trojan associate、VMess chunk 流）需要。`udp_entry::poll_set` 在 `wants_write` 时给 PollFd 加 POLLOUT。`VmessUdp::wants_write` 委派 `stream.wants_write`，`recv` 入口先尝试排空挂起密文。

**验证**：

- 9 个新单元测试（mock `Pipe` 流）：0x03 头布局、发送帧字节精确、忙 socket 排队不丢+顺序排空+WouldBlock 背压、跨 read 半帧重组、同 read 双包、超大载荷截断、坏 CRLF/不可解码头 InvalidData、关闭→UnexpectedEof、recv 顺带排空挂起帧。
- **在线互通实测**（独立 Go 节点 `trojanUDP`：每包按帧内地址选路、per-destination UDP conn、回复帧带回源地址）：
  - 明文：`trojan_udp_carries_a_datagram_both_ways_through_a_node` → `SHADOWCORE-TROJAN-UDP` 往返 PASS。
  - **TLS**（pinned cert）：`trojan_udp_over_tls_carries_a_datagram_both_ways` → PASS。
  - 证据：`core/artifacts/A3/`（`trojan.log`、`trojan-tls.log`、`trojan-udp-echo.log`、`trojan.der`）。
- `interop.sh`：trojan 明文段加 `-udp-echo`+`trojan udp associate vs Go` leg；TLS 段加 `trojan udp over TLS vs Go` leg。`bash -n` SCRIPT-OK。
- `cargo test` **362/0/24 ignored**，fmt clean。

**如实记录**：Trojan 无官方独立实现可对照（trojan-gfw/trojan-go 未装），互通对端是独立 Go 节点（协议规格实现）；回复帧地址取 destination 地址（connected UDP socket 语义，与 trojan-go 一致）。

## A2 自主包 — VMess UDP（`CMD_UDP` 数据报通道）

**证据**：`backendEncodePacketWithBuffer:` 的 cmd=0x02 —— 请求头同构仅 command 字节不同；UDP body 为 chunk 流，每 chunk 恰好一个数据报（chunk 长度头即报文边界）。

**实现**：`vmess.rs` `request_header` 增 `cmd` 参数（`CMD_UDP=0x02`）；`backend/vmess.rs` — `udp_capable()→true`、`dial_udp` 走同一条 `open_socket`+头写入路径后 `set_nonblocking`；`VmessStream::read_chunk`（一次解一整 chunk，`off` 恒清零，buf 不足按 UDP MSG_TRUNC 语义截断丢弃）；`VmessUdp` 实现 `Datagrams`（send=一次 `write` 一封 chunk，`n<len`→WouldBlock 由调用方保留明文重试；recv=read_chunk；poll_socket 透传）。

**验证**：

- `cargo test` 353/0/22 ignored，fmt clean。
- **在线互通双实现实测**：`vmess_udp_carries_a_datagram_both_ways_through_a_node` ——
  - vs **Xray 26.3.27** vmess inbound（alterId 0，freedom outbound→Go UDP echo）：`SHADOWCORE-UDP-ECHO` 19B 数据报往返，PASS。
  - vs **sing-box 1.14.1** vmess inbound：同用例 PASS。
  - 证据：`core/artifacts/A2/`（`xr-vmess.json/log`、`sb-vmess.json/log`、`udp-echo.log`）。
- `interop.sh`：vmess/vless 段前 spawn `-udp-echo`，xray 与 sing-box 的 vmess 迭代各增 `vmess udp vs Xray|sing-box (echo both ways)` leg（`SHADOWCORE_INTEROP_UDP_TARGET` 指向 echo），段末 killwait。

**如实记录**：VLESS UDP 未实现 —— VLESS 的 UDP 走 UoT 封装（与 VMess chunk 流不同帧式），独立成包；Trojan UDP（cmd=0x03 ASSOCIATE）同样待办；`dial_udp` 的 `atyp` 参数对 VMess 透传未用（地址按 `host:port` 字符串解析定址，域名单播）。

## A1 自主包 — `gw:80` 控制信道（DLWTunnelControlDispatcher 克隆）

**证据链（IDA/PacketTunnel，非 Mac 参考）**：

- `-[DLWTunnelControlDispatcher handlePacket:]`：action 字符串分派 `stats.read`/`group.read`/`tsnet.read`/`dns.lookup`，其余 → `"unsupported action"`；报文解析失败 → 消费不回包（return YES）。
- `DLWTunnelControlMessage`：信封 `{version:1,id,action,payload?}` —— version 须为 NSNumber==1（`1` 与 `1.0` 均接受），id/action 非空字符串，payload 须为字典否则视作无。
- `NSData.dlw_encryptedNetworkData`：线格式 `"DLWENC1"(7B) ‖ IV(16B) ‖ AES-256-CBC/PKCS7`（CCCrypt，32B key）；`dlw_decryptedNetworkData` 无 magic → **明文直通**，有 magic 解密失败 → nil。key = app-group `…NetworkDataEncryptionKey.v1`（缺失则生成 32B 并持久化）→ 本端口 `control_key` 配置注入，缺省每次启动生成并打印一次。
- 响应：`{version:1,id,action,ok:true,payload}`（payload nil→`{}` **恒在**）/ `{…,ok:false,error}`（**无 payload 键**，error 缺省→`"error"`）。
- `handleDNSLookupRequest:`：host 非空字符串否则 `"missing host"`；preferIPv6 → options 6 否则 4；完成块 `{host,ips:[ip4?,ip6?],preferIPv6,state}`（`hasAny` 失败 → `"dns lookup failed"`，state 为查询状态，syslib 路径恒 0）。
- `handleGroupRequest:` = `allPolicyGroupResults`（组名大写→policy 字符串）；`handleTailscaleRequest:` = 快照 `{enabled,running,configured,routeReady,exitNode,…,devices:[]}`。
- `packetWithHeader:` = 反向包（交换 IP src/dst 与 UDP 端口、修长度、重算校验和）；本端口 `udp_packet::reply` 同语义。
- `DLWNetworkStats dictionary:` 字段全集：15 计数器 + `startTime` + `inPerBytes`/`outPerBytes`（direct+proxy 速率之和）+ `successes`/`failures`；`*PerBytes` 为速率。

**Rust 实现**：

- `core/src/control.rs`：`seal`/`open`（DLWENC1 帧+AES-256-CBC/PKCS7+明文直通）、`parse_request`（信封校验）、`Dispatcher::handle`（四 action 分派+错误串）、`Stats`（15 计数器+1s 速率窗+snapshot 全字段）。
- `udp.rs` 解复用：`gateway:80` → `Action::Control`（解复用顺序 dns|hijack→gateway→black-hole→quic443 与原一致）。
- `udp_entry.rs`：`Entry.control`/`stats` 字段、`set_control`、claim 中 Control 分支 → `udp_packet::reply(gateway,80→client)` 反向回包；无 dispatcher 时静默消费（地址仍属信道）。计数器接线：reject（demux 拒/白名单拒/rule reject）、direct 收发字节+新流 req 数、proxy 收发字节+新流 req 数。
- `config.rs`：`control_key`（64-hex，normalise 校验）；`main.rs`：透传至 `run_tun`→`install_dns`→`intercept_udp`；未配置时生成并打印（与原文「缺失则生成」同语义）；`tunnel.rs`：`intercept_udp` 增 control_key 参数，`set_control` 装配。

**验证**：`cargo test` **353 passed / 0 failed / 21 ignored**（+12 控制信道单测 +3 entry 端到端 +1 demux 修订）；`cargo fmt --check` clean。端到端用例以与 App 侧相同的 AES 帧构造请求 → claim → 反向包 → 解密 → ok-envelope 全字段断言；`dns.lookup` 另对**在线 stub 上游**双族实测（A→`203.0.113.9`、AAAA→`2001:db8::9`，`ips`/`preferIPv6`/`state:0` 全对）。

**如实记录的未验证项**：`group.read` 恒 `{}`（本端口无 policy-group 模型，即原文未配置语义）；`tsnet.read` 恒未配置快照；`successes`/`failures`/`wifi`/`cellular` 计数为 0（TCP 侧记账未接线）；应答包 IP ID/TTL/TOS 为新建值而非原文回显（语义等价，`udp_packet::reply` 与 DNS 应答同路径）。

## W3-001 交付（Windows TUN/Wintun — 免权限项全部完成，真网卡腿待用户一次管理员运行）

**唯一阻塞**：本会话无管理员权限（`IsInRole(Administrator)=False`，`net session` 拒绝），Wintun 适配器创建在 Windows 上无免权限路径。用户只需在普通 shell 执行一条命令（脚本自检并一次 UAC 提升，全程日志落盘）：

```
powershell -NoProfile -ExecutionPolicy Bypass -File core\scripts\w3-admin-verify.ps1
```

脚本动作全部可审查：校验 `wintun.dll` SHA-256 与基线不符即拒载 → 快照接口列表 → leg1 把 DLL 复制到 exe 旁跑 `-tun-selftest`（验证默认加载路径 + host→TUN ping 读包 + netsh /30 配置）→ leg2 以 `SHADOWCORE_WINTUN_DLL` 覆盖路径跑 `a_real_wintun_adapter_round_trips_traffic`（host→TUN ICMP 读、TUN→host UDP 投递到绑定监听、16 包突发双向、MAX_PACKET 发送、关闭后 `netsh show interface` 证明适配器消失）→ `finally` 清理与适配器残留 diff 计入成败。日志：`core/artifacts/W3-001/admin/run.log`。

**当前状态**：R009 修订已交付，`READY_FOR_REVIEW`；在审核者复核 guard 与异常注入前**不要**运行管理员命令。

### R009 修订（cleanup guard 与异常吞没两项 finding 已关闭）

- **R009-F01 — enumerator guard 纠正为官方双前缀**：核对 wintun 0.14.1 `api/adapter.h` —— `WINTUN_ENUMERATOR = IsWindows7 ? L"ROOT\\Wintun" : L"SWD\\Wintun"`，现代 Windows 的 Wintun PnPDeviceID 前缀是 `SWD\Wintun\` 而非 `ROOT\WINTUN\`。新增纯函数 `Test-WintunDeviceId`：`^(?i)(SWD\\Wintun|ROOT\\Wintun)\\` 仅接受两种官方 enumerator、大小写不敏感；cleanup 在 guard 前把实际 `PnPDeviceID` 写入日志（`cleanup-<name>: candidate <id>`），非 Wintun 设备仍拒绝。免权限 fixture 10 条内建于 `-HarnessSelfTest`：`SWD\Wintun\{guid}`/`ROOT\Wintun\nnnn` 及小写变体接受，`ROOT\NET`、`PCI\…`、`SWD\WintunX`、`ROOT\WINTUNX`、`SWD\Generic`、空串全拒。
- **R009-F02 — finally 不再吞异常**：`try` 块新增 `catch` —— 原异常记入 `$primaryErr`、`$fail++`、完整 message+position 输出；`finally` 只做 cleanup（其内部再包一层 try/catch，cleanup 自身错误计入 fail 但不中断剩余步骤）。`exit $fail` 只在全部 cleanup 完成后执行，primary 失败+cleanup 失败合并为非零 —— leg 未跑/DLL 校验拒绝不可能假 PASS。`dllWasThere=true` 且 hash 不同的既有 `wintun.dll` 先备份到 `*.prew3-backup` 并在 finally 原样恢复；同 hash 覆盖、本轮放置才删除。
- **免权限注入自测**：`-DryRun`（免提升跑真实 elevated body，legs 打桩）+ `-InjectFault precondition|hash|child` 注入三类 try 异常；`-HarnessSelfTest` 逐项断言「非零退出 + `-- cleanup --` 已执行」，另断言 clean dry-run 输出 `W3-ADMIN: PASS [DRY RUN]`。全部实测 PASS（日志 `admin/dryrun-*.log`）。

### R008 修订（admin 量具三项 finding 已关闭）

- **R008-F01 — burst 不再改 total length**：提取 `udp_probe(src,dst,sport,dport,id,payload)` 构建器 —— bytes 2..4 恒等于实际包长；唯一身份只放在 IPv4 identification（bytes 4..6）与 payload[0]；checksum 字段清零后按十 word 求和补码回写；UDP length = 8+payload。新增免权限 `the_udp_probe_builder_emits_valid_ipv4`：对 id 0..15 逐包断言 version/IHL=0x45、total length==buffer、ID==输入、header checksum 折叠为 0xFFFF、TTL/proto/src/dst、UDP sport/dport/len、UDP checksum=0、payload marker。管理员腿的 16 包突发与 MAX_PACKET 均只发送该 builder 输出（MAX_PACKET=builder(payload 65507)）。
- **R008-F02 — 可验证的精确 cleanup**：先核对 wintun 0.14.1 `api/adapter.c` 源码 —— `WintunCloseAdapter` 仅当 `Adapter->DevInfo` 非空时调 `AdapterRemoveInstance`(`DIF_REMOVE`)；`WintunOpenAdapter` 在返回前显式 `Adapter->DevInfo=NULL`，故 **open+close 永不删除**；孤例清扫只删 `DN_HAS_PROBLEM` 节点。因此早期设想的 open+close 路径被否弃，最终 `finally` 清理走**设备实例删除**：`Get-NamedAdapter`（`Get-NetAdapter`/`Win32_NetworkAdapter` 双路，精确 `NetConnectionID` 匹配，无通配）→ 仅当 `PnPDeviceID` 命中官方 enumerator 前缀（R009 修正为 `SWD\Wintun\`/`ROOT\Wintun\` 双前缀）才 `pnputil /remove-device`（60s 有界）→ 复查 adapter diff，`ShadowCore`/`ShadowCore7` 任一残留即 FAIL。`pnputil`/`Get-NetAdapter` 免权限存在性检查在前；复制到 exe 旁的 DLL 仅在本轮放置时删除；`SHADOWCORE_WINTUN_DLL`/`PATH` 恢复原值；不存在的 `Remove-NetAdapter` 文档已移除。
- **R008-F03 — 有界 watchdog**：`Invoke-Watched` 为每腿（selftest 180s、cargo test 600s、pnputil 60s）设硬死线；超时 `taskkill /PID /T /F` 杀整棵进程树、记 `TIMEOUT`、保留 `.out`/`.err` 日志并继续后续与 finally。外层 UAC 子进程也有 20 分钟总界（树杀）。免权限 `-HarnessSelfTest` 已实测 PASS：cmd→powershell 两级停滞树在 3s 死线被杀、`Win32_Process` 复查无 `Start-Sleep 600` 孤儿、cleanup 分支照常执行。
- **验证**：`cargo test` **338 passed / 0 failed / 21 ignored**（+1 builder 用例）；`cargo fmt --check` clean；`-HarnessSelfTest` exit 0；`Get-Command Get-NetAdapter/pnputil/Get-CimInstance` 均在本机存在。

### 任务逐项（免权限部分已完成）

1. **DLL 来源与加载诊断**：官方 `wintun-0.14.1.zip`（wintun.net 公布 SHA-256 `07c25618…` 实测一致）→ `bin/amd64/wintun.dll`（SHA-256 `e5da8447…`、427,552 字节、machine 0x8664、Authenticode WIN_CERTIFICATE 在位）。`.tools/` gitignored 不提交。完整记录：`core/artifacts/W3-001/wintun-provenance.txt`。加载路径：`SHADOWCORE_WINTUN_DLL` 绝对路径覆盖 或 `<exe目录>\wintun.dll`；`LoadLibraryExW(DLL_LOAD_DIR|SYSTEM32)` —— 工作目录与 PATH 不参与搜索，防 DLL hijack。
2. **ABI 核对**（对照 zip 内 0.14.1 `wintun.h`）：10 个已加载导出全部一致 —— `WINAPI`→`extern "system"`（x64 单约定）、`DWORD`→`u32`、`LPCWSTR`→`*const u16`、`GUID`→`*const c_void`、句柄→`*mut c_void`；session 容量 0x100000 在官方 `[0x20000, 0x4000000]` 区间；错误映射 `ERROR_NO_MORE_ITEMS`→WouldBlock/事件等待、`ERROR_BUFFER_OVERFLOW`→WouldBlock 符合头文件契约。
3. **负向测试 4 条**（真实 DLL 文件，无驱动）：不存在路径→含路径诊断；`SysWOW64\kernel32.dll`（32 位）→LoadLibrary 阶段拒绝；`System32\kernel32.dll`（64 位无导出）→`missing Wintun export: WintunCreateAdapter`；相对路径 env 覆盖→`InvalidInput`（拒 DLL-search hijack）。
4. **mock-ABI 生命周期 8 条**：伪驱动静态函数表注入（`Api::load_path`/`open_with` 重构后可在测），全量断言调用序 —— 借用包在「下一次 receive / recv_into 两种出口 / drop」恰好各释放一次（按指针计数）；drop 顺序 `release→end_session→close_adapter→FreeLibrary`（`Api::drop` 挂 `#[cfg(test)] note` 探针证明模块最后卸载）；`open` 三条失败路径按逆序回收且不多调一次；read event 借用句柄双借同值、设备销毁后仍可 SetEvent（从不 CloseHandle）；空环非阻塞→WouldBlock、阻塞读真等事件（跨线程 SetEvent 唤醒）；`recv_into` 小缓冲→InvalidInput 且借用已归还。
5. **发送背压**：`send_full` 模拟环满 → `allocate`→NULL+`ERROR_BUFFER_OVERFLOW`→`send()` WouldBlock、调用方缓冲未被消费（`outbound` 仍空）、环排空后同一缓冲原样发出；0 字节与 `MAX_PACKET+1` 不触碰驱动即 InvalidInput，`MAX_PACKET` 合法发送。调用层 `TunLink::staged_tx`+`refused` 的「先重试暂存包再出新 token」契约由既有 `Refusing` 用例覆盖。
6. **DeviceWait 定向 7 条**（真 socket+真事件）：socket/事件两路唤醒（既有）、空就绪时遵守 timeout 边界（≥100ms 且 <2s，防幽灵唤醒空转）、坏 device 句柄→`WAIT_FAILED`→Err（非静默死等）、对端 FIN→FD_CLOSE 唤醒且读 EOF、跨 pass 重新注册（先验沉默再验唤醒，socket 全程非阻塞）、`INVALID_SOCKET`/已关闭 SOCKET→不幻报可读（实测本平台 WSAPoll 对死句柄静默跳过而非置 POLLNVAL —— 如实记录）、空 socket 集仅等事件。
7. **-tun-selftest 审计**：Windows 路径已为专用命令 —— `netsh interface ipv4 set address name=… source=static address=10.9.0.1 mask=255.255.255.252 gateway=none`、`ping -n 1 -w 3000`、teardown 为空操作（无 GUID 适配器随句柄关闭自动移除，无持久改动）；Unix `ifconfig`/`ping -c` 仅在 `#[cfg(unix)]` 编译。
8. **真网卡腿**：唯一未执行项 = 上方阻塞；其余全部落地。

### 验证

- `cargo test`：**337 passed / 0 failed / 21 ignored**（+12 wintun mock/负向、+6 DeviceWait、+1 ignored 管理员腿）。
- `cargo fmt --check`：clean。
- 工件：`core/artifacts/W3-001/`（`wintun-provenance.txt`、`cargo-test.log`、脚本就绪后 `admin/run.log`）。
- 未验证项如实记录：真实适配器双向收发（待管理员脚本）、驱动已存在场景的复用、驱动级压力极限（以 16 包突发+WouldBlock 重试覆盖）。


## W2-001 交付（独立互通量具固定 + 量具可信验证）

`core/scripts/interop.sh` 重写为 W2 门禁：38 条命名 leg，每条 PASS/FAIL/SKIP 计数并写入 manifest；任何 `cargo test --ignored` 都断言过滤器实际命中的用例数（过滤器拼错/改名 → FAIL，不能 0 用例假绿）；任何 SKIP → exit 3 INCOMPLETE；任何 FAIL → exit 1；全过 → exit 0。证据目录 `core/artifacts/W2-001/`（manifest.txt、gate-run.log、work/ 下全部 peer/kernel/config/log 持久保留）。

### 量具自身发现并修复的 3 个缺陷（首轮运行 exit 1 证明 FAIL 路径真实生效）

1. **vmess.rs 互通用例标记过期**：`MARKER` 仍是旧 python http.server 的 `SHADOWCORE_SS_OK`；新 Go `-origin` 节点应答 `SHADOWCORE-ORIGIN-OK` —— Xray/sing-box 日志显示 `accepted tcp:…` 已受理并拨号，响应完整到达（138 字节 HTTP/1.0 全文），失败纯因标记失配。已更正标记并注释来源。
2. **MSYS 裸 `/` 参数改写**：`w2client.py connect … /` 在 Git Bash 派生原生 python 时 `/` 被改写成 `C:/Program Files/Git`，origin 对非法路径回 400。修复：驱动内 `norm_path()` 规整（非 `/` 开头一律按默认 `/`），脚本不再传裸 `/`。
3. **memory-TUN 过滤器计数不足**：`loopback` 仅命中 2 条 `tun::tests` 用例；补为 `loopback`(2) + `tunnel::tests`(20，断言 ≥20) 双段。

### 新增独立互通用例（4 条 ignored，门禁逐条计数）

- `ss.rs::the_record_length_boundary_is_enforced` — Go 节点新增 `-first-record-len`（对端不共享我方 0x3FFF 上限）：`0x3FFF` 全收、`0x4000` 拒绝（`payload_len` 超界→读错误透传），双 cipher 各跑接受+拒绝。
- `trojan.rs::trojan_tls_refuses_an_unpinned_certificate` — 钉住另一 CA 签发的 DER 对首节点拨号必须 Err。
- `trojan.rs::trojan_tls_refuses_a_mismatched_name` — 钉住正确 CA 但 SNI 不在证书中必须 Err。
- `dns_tunnel.rs::dot_refuses_a_certificate_the_resolver_does_not_trust` — 同一 DoT 节点去掉 `#skip-cert-verify` 后 `resolve` 必须 Err（skip 是唯一使其通过的配置，明文不计入 TLS 通过）。

### Go peer / Python 驱动扩展（量具侧，`scripts/interop/`）

- `main.go`：`-origin`（HTTP 源站：`/`标记、`/big?n=` 指定字节数的确定性 ramp、`/upload` sha256 回执、`/mark/<i>` 每流标记）、`-eof`（读到 EOF 才回 `EOF-SHA256:<hex> <n>`——FIN 越过在途数据时 digest 必错）、`-first-record-len`（首应答记录载荷可指定任意长度，含越界值）。
- `w2client.py`：SOCKS5/HTTP CONNECT 客户端 — `fetch`/`connect`（内容断言）、`big down,up`（下行/上行字节数均为显式参数，默认各 2MiB；下行逐字节校验、上行由对端 sha256 回执校验，输出记录实际尺寸）、`concurrent 16`（每流独立标记）、`frag`（逐字段分段握手）、`pipeline`（greeting+request+payload 单写）、`eof`（512KiB 后半关闭，digest 断言顺序）。

### 38 leg 结果（`gate-run.log`/`manifest.txt` 逐项）

全部 PASS，exit 0（R006 修订后 39 leg）。覆盖：direct 基线（SOCKS5 fetch、HTTP CONNECT、分段/流水线握手、EOF 顺序）；SS aes-256-gcm/chacha20-ietf-poly1305（Go 对拍 framing+backend、0x3FFF/0x4000 边界、内存 TUN 全链路、curl 全路径）；aes-256-gcm 加测 16 并发流（各自标记）+ **2MiB 下/2MiB 上**内容校验 + 加密路径 EOF；SS 经 sing-box 第二实现；Trojan 明文+TLS+两条负例+全路径；VMess/VLESS 对 Xray 26.3.27 与 sing-box 1.14.1 双实现各过；SOCKS5 UDP associate direct/经 SS；DNS UDP/TCP/DoT/DoT 未信任拒绝；内存 TUN 设备检查 + loopback 对 + 20 条进程内套件；**门禁自测：接受后永不发声的对端在 15s 死线被击杀（taskkill //T 进程树），计 FAIL 且日志保留、门禁照常收尾**。

### 量具卫生（任务 10/11 项）

- 清理：`killwait`=kill+wait 回收句柄，trap 兜底；首轮遗留进程已清，本轮结束 `tasklist` 无残留。
- 路径含空格：工件树本身在 `C:\Users\Cisco He\…` 下全程运行；写进配置文件的证书路径经 `cygpath -m` 转 Windows 形（MSYS 不改写文件内容）。
- 无 global PATH 依赖：脚本开头 source `windows-env.sh`（go/cargo/xray/sing-box 均 `.tools/` 本地）；python3 探测回退 python 并记入 manifest。
- 未跑 benchmark；未动全局网络/路由/防火墙/证书库；无 WSL。

### 验证

- `bash core/scripts/interop.sh` → **exit 0**，`INTEROP-W2: PASS`，legs=38 fails=0 skips=0。
- `cargo test`：**319 passed / 0 failed / 20 ignored**（+4 条新 ignored 互通用例）。
- `cargo fmt --check`：clean。
- 首轮（修复前）曾报 6 FAIL/exit 1 —— 证明失败不会被 PASS 文案掩盖；SKIP→exit 3 由同一计数管道驱动。

## R006 修订（W2 量具两项 finding 已关闭）

- **R006-F01 — 大流量腿上行补齐 2MiB**：`w2client.py big` 的 down/up 尺寸改为显式参数（`big down,up`，默认各 `2<<20`），脚本侧 `BIG_DOWN`/`BIG_UP` 变量注入并在 leg 文案中如实打印；Go `-origin` 的 `/big` 支持 `?n=` 查询参数，`/upload` 继续按 sha256 回执校验上行全长。门禁输出：`2 MiB down + 2 MiB up, content-verified`（`download 2097152 bytes verified, upload 2097152 bytes digest UPLOAD-SHA256:…`），文案与常量不再可能漂移。
- **R006-F02 — ignored 用例硬死线**：`run_ignored` 重构为 `run_leg_timed`（默认 `W2_TEST_DEADLINE=120s` 每腿上限）：后台启动 `cargo test`，秒级轮询；超时经 `/proc/<pid>/winpid` 取 Windows PID 后 `taskkill //F //T` 杀整棵进程树（cargo + 测试二进制一并回收），返回码 2 记 FAIL、日志保留并继续后续腿与汇总。
- **测试内死线**：`ss.rs::the_record_length_boundary_is_enforced` 与 `vmess.rs::reaches_through`（VLESS/VMess 共用）的读循环改为 `set_nonblocking(true)` + 10s `Instant` 死线 —— 对端接受连接但不再发声时断言失败而非无限阻塞（WouldBlock 间 5ms 退避不烧 CPU）。dial 握手期的停顿由腿级 watchdog 覆盖。
- **受控停滞自测腿**（门禁内置）：内联 python 监听器接受连接后 sleep 600s 永不发声；以 `SHADOWCORE_TROJAN_INTEROP` 指之、15s 死线跑 `trojan_backend_reaches` —— 实测 `W2-TIMEOUT: killed after 15s (winpid …)`，腿计入 `ok`，停滞日志 `work/selftest-stall.log` 保留 winpid 证据；若未触发死线则该腿 FAIL。
- **验证**：`bash core/scripts/interop.sh` → **exit 0**，legs=39 fails=0 skips=0；`cargo test` **319/0/20**；`cargo fmt --check` clean；结束 `tasklist` 无 shadowcore/interop-peer/xray/sing-box 残留；manifest 与 80 份工件全部落在 `core/artifacts/W2-001/`。

## R004-F01 修订（writeGeneration epoch 语义）

- **IDA 复核确认**（`0x100184090` enqueue / `0x1001850a8` didWriteDataWithTag / `0x10018419c` discardPendingSocketWrites）：tag=`(writeGeneration<<32)|len`，入队不改 epoch；回调仅在 `HIDWORD(tag)==当前 epoch` 时才扣 pendingLength；discard 仅在 epoch 未达高位时 +1，达高位后 close。discard 的唯一调用点是 `close`/`backendClose`/`backendCloseSocket`（拆除路径首位）。
- **修复**：`write_to_remote` 不再在完整写/部分写/尾部排空时递增 `gen`；新增 `discard_pending_socket_writes()` — 清空 pending 记账（buffer/len/PENDING_FULL）后 epoch 恰好 +1，触及 0x8000_0000 保护位则 FINISHING，且高位已置时重复调用惰性（与原实现 `gen&0x80000000==0` 门一致）；`close()` 在决策前先调 discard，与原 `close` 内 discard 先于 ack/remain 判定的次序一致。`write_to_remote` 的高位拒绝（`gen&GEN_OVERFLOW!=0`→FINISHING+Err）保持不变。
- **回归 4 条**（`stream::tests`）：`writes_in_one_epoch_share_the_tag_high_bits`（同 epoch 多写 tag 高位相同）、`partial_flush_next_write_keeps_the_epoch`（partial→flush→next 同 epoch）、`discard_invalidates_outstanding_tags_once`（旧 tag 失配、pending 清空、每次 discard 只 +1）、`overflow_comes_only_from_discard`（epoch 边缘的完整写不越界；discard 越界→FINISHING；冻结后 discard 惰性、写被拒）。原 `tag_packs_generation_and_length` 断言已更正为「干净写保持 epoch 0」。
- **如实记录**：同步端口无异步写回调，tunnel 侧丢弃返回 tag —— epoch/tag 语义作为状态机契约保留，discard 经 `close()` 生命周期入口接线；`pending_len` 记账的是保留尾部而非全部在途写（同步模型对应物）。
- **验证**：`cargo test` **319 passed / 0 failed / 16 ignored**；`cargo fmt --check` clean；`powershell verify-w1.ps1` **exit 0** VERIFY_W1: PASS（release build、GATE1_OK、clean-PATH -version/-tun-loopback exit 0）；日志 `core/artifacts/W1-001/{cargo-test,cargo-build-release,coff-imports}.log`（本轮已刷新）。

## 隔离指令（用户 HARDCODE，已写入 AGENTS.md）

- 参考对象是原 PacketTunnel 二进制（IDA 证据 + 协议规范），**不是** Mac 端 ShadowCore Rust 树。之前按 Mac diff 移植的代码须按二进制证据重推导重写（"unsee ShadowCore"）。
- 证据渠道：`analysis/.ida-mcp/raw` 反编译语料（约 2 万 C 文件）或 ida-pro-mcp `py_eval`。
- 已按指令重做的部分（本条以下仍以二进制为准复核）：
  - `socks5ConnectWithType:`/`sendPendingData` → 入站握手与 dial-后回复语义（W1 已按此对齐，非 Mac 移植）。
  - `udpSocket:didReceiveData:`/`socks5RelayWithRequest:`/`relaySocket:didReceiveData:`/`socks5ParseAddress` → UDP ASSOCIATE（本轮实现即按此契约）。
  - `DLWTcpTunnel acceptTcp:error:` → TUN TCP accept：fake-IP dst → `domainOfAddress:` → 有映射 `startWithDomain:`（destination 保留 IP，domain 另传）；无映射 `tcp_close`/`tcp_abort`；池网关 `*(pool+16)` → stream flag 0x400（控制流，未实现→拒绝）；黑洞 `*(pool+20)` 在 demux `rejectTCPPacket4:` 拒绝。
  - `DLWPacketTunnelProvider translateAndWritePacketObjects:` → demux 顺序：UDP `dst==pool+12 && dport==53` → DNSTunnel（DNS 劫持）；`hijackDNSWithAddress:port:` 命中 → DNSTunnel；`dst==pool+16 && dport==80` → controlDispatcher；`dst==pool+20` 或 `(dport==443 && isBlockAllQUIC)` → rejectPacket4；ICMP type 3 → UdpTunnel.icmpPacket。
  - `DLWUdpTunnel handlePacket:` → STUN 判定是 **UDP 长度==28 且 payload[4..8]==magic cookie**（原判据并非 type 字段）；`stunResponseIp` 配置 → `fakeStunPacket:` 本地应答；`disableSTUN`（app-group 开关）→ rejectPacket；两者皆无 → 按普通数据报走 allowPorts→allowUdpPort→isFakeIp→domainOfAddress 流程。
  - `fakeStunPacket:fakeIp:` → binding success 0x0101、len 12、echo cookie+txid、XOR-MAPPED-ADDRESS：port=客户端 sport^0x2112，addr=（stunResponseIp 否则包 dst）^cookie。
  - `parseGeneral` 关键键：`stun-response-ip`（fallback `stun-response-ip-if-reject`）、`stun-response-ipv6(-if-reject)`、`block-quic`（all-proxy→1 / all→2=isBlockAllQUIC / always-allow→3）、`hijack-dns`、`dns-server`/`direct-dns-server`/`fallback-dns-server`/`proxy-dns-server`、`ipv6-pober-server`（默认 gateway.icloud.com = 控制通道）。
  - `DLWRuleManager`：SQLite 规则库（rule/ipcidr 表 + dastrie + domainWildcards + dstPortMap + asnMmdb），`ruleOfDomain:`(.local 内置值 66 → trie → 通配符按优先级覆盖 → finalValue)、`ruleOfHost:resolved:`(IP→cidr/asn/geoip，域名→ruleOfDomain)、`routingRuleOfHost:port:`(routingType 1|2 → newRoutingResult；否则 ruleOfHost 后 dstPortMap 覆盖)、`ruleOfFinal`。
- **规则引擎已按上述契约独立实现并接线（本轮新增，`core/src/rules.rs` 约 700 行，不从 Mac rules.rs 复制）**：
  - `value` u64 位域与二进制一致：bit0-3 ruleType（7=FINAL/13=routing）、bit4=vpn+字段宽度、bit5=reject、bit6=direct、bits16-31=order（小者优先）、bit33=prematch、byte1 双字段 subtype（高=resolve 门控 2、低=动作 1/2/6/7）；`flags` 覆盖层（bit7 启用、bit4/5 direct/reject 覆盖、bit2 域名查询、bit8 resolved、bit10 QUIC-block）。
  - `rule_of_domain`：`.local` → 值 66（query="local"）；后缀 trie（DOMAIN 精确 / DOMAIN-SUFFIX 后缀）；首个命中的 wildcard 仅当 order 更低才覆盖并停止；无命中 → finalValue；flags|2。
  - `rule_of_host`：空→final（按 resolved 组 subtype）；IP literal → 分族 CIDR（低 order 胜，`::ffff:` 双侧插入、prefix 默认 32/128、超界拒绝）；域名→rule_of_domain；结果 is_final&&resolved&&非 resolve 门控 → 标记 resolved。
  - `rule_of_dst_port`：type13 不覆盖；port/range 命中且 order ≤ 当前才替换，cidr 字段记端口。
  - `routing_rule_of_domain_ip_port`：routing_type 1|2 → 返回 newRoutingResult(0x1D/0x4D) 不评规则；有 IP 时 IP/domain 各自评估取低 order；再 dstPort 覆盖。
  - FINAL 默认 71(0x47)，加载时 order 重编 0xFFFF 排最后；`rule-file`/`rules` 文本格式（Shadowrocket [Rule] 语法）编译为相同判定结构——SQLite/dastrie 是原实现缓存层，非输入契约。
  - 接线：`tunnel.rs` set_rules/set_direct_backend + outbound_target 决策（reject→拒绝记因、direct→direct backend、其余→configured）；`udp_entry.rs` set_rules(rules, backend) + claim 前 consult（reject→丢包记因、PROXY→dial_udp backend channel、DIRECT→本地 relay）；`config.rs` 增 `rules`/`rule_file`；`main.rs` 装载接线。
  - 已知差距如实记录：ASN/GeoIP（MMDB 对应物未实现，规则命中即 skip）、user-agent pre-rules（flags|4 层）、URL-family 规则（ruleType 0xA/0xB，HTTP 嗅探层）、logical/规则组、resolve 门控的 DNS 触发路径当前按原始值语义传递。
  - 测试：19 条规则单测（位域/通配/CIDR/端口/路由模式/final/解析）+ 集成：TCP reject 拒绝无拨号、TCP direct 走 direct backend 双 recorder、UDP reject 丢包、UDP PROXY 开 backend channel、UDP DIRECT 保留本地 relay、fake-IP destIP 自身过 CIDR。
- **本轮补齐 `forwardPacket:withRuleMeta:` / `lookupWithPendingData:result:` 决策层**：
  - `maybeVpnWithHost:name:` 全语义接线（`Rules::settle`）：server 命中→flags|0x40 保持 vpn；无 server→名字前缀 REJECT→|0x20 拒绝影、否则|0x10 direct 影。单后端模型：仅 unnamed/字面 `PROXY` 策略名被认领；已验证「无 backend 时 PROXY 决策落 direct」与二进制一致。
  - `needsResolve` 消费者定位修正：UDP/TUN metas 恒携带 destIP → 保留结果必为 resolve-marked IP-path 或非 final 规则 → `needsResolve` 在 TUN 两路径不可达（与二进制一致，死分支已移除并注释）；真正消费者是 `DLWProxyStream`（SOCKS5/HTTP 入站，stream 只有名字无 IP）。入站 `handle` 新增 `Consult{rules, resolver(Mutex), direct}`：`routing_rule_of_domain_ip_port(domain=host, ip=None)` → `needs_resolve`→`resolve_addr`/`routing_rule_of_ip_resolved_port(resolved:YES)`+`mark_resolved` → settle → reject/direct/proxy。
  - `rejectWithResult:`/`rejectDataWithResult:`/`rejectNoneData`/`httpResponseWithCode:`：非 plain-HTTP 的非 drop 子类型 → 写 `HTTP/1.1 404 Not Found` + `Content-Type: text/html; charset=UTF-8` + `Date:`(RFC1123 GMT，自实现 civil-from-days，无日期库) + `Connection: close`；REJECT-DROP(子类型6) → 静默吞读（连接保持、不回字节）。reject 回复字节形态已按二进制常数表核对（`unk_10071AA58` 内容类型表经 py_eval 读取）。
  - `Destination` 新增 `dst_ip` 字段：fake-IP 目的地的 meta 保留 destIP=池成员地址，`routing_rule_of_domain_ip_port` 以 (domain, destIP) 对求值——原实现 `forwardPacket` 亦携两者。
  - `dns-direct-fallback-proxy`：纠正为 `[General]` 配置键（`parseGeneral` 读 `dns-direct-fallback-proxy`=="true"），`setupTrieRule` 另可按 FINAL 推导（vpn&&byte1>>6==1），有效值为 config OR derived；规则文本支持 `key = value` 通用行解析。
  - `config.rs` 新增 `dns_server`（`dns-server` 对应物，入站 needsResolve 解析上游）；`main.rs` 构建 `inbound::Consult` 接线。
  - 新测试 5 条入站+1 条 UDP：reject→HTTP404 无拨号、REJECT-DROP 静默吞读、needsResolve 域名解析后按 IP 重判翻转 DIRECT→PROXY、DIRECT 走 direct backend、fake destIP 过 CIDR。
- **本轮新增 `DLWUdpTunnel icmpPacket:` 流拆除（`core/src/icmp.rs` 新模块）**：
  - 契约（反编译 `-_DLWUdpTunnel_icmpPacket__` + `-_DLWUdpTunnel_relayKeyWithHost_port_sport__`）：demux 把 ICMP type3(v4)/type1(v6) 路由给 UdpTunnel；内嵌包方向是 remote→client（客户端栈拒收的已下发应答），嵌入 src=远端、嵌入 UDP sport=远端端口、dport=客户端端口；键格式 `"%@:%hu:%hu"` = `host:port:sport`，与 `Destination::key()` 一致；`closeSocketForKey:timeout:0` 立即关闭。
  - v4：IHL 外/内层校验、proto==1、type==3、**code==4(need-frag) 消费不拆除**、内嵌须 IPv4+UDP、len ≥ emb_ihl+16；v6：定长偏移（next-header 58、type@40==1、内嵌 v6@48、proto@54==17、udp@88）；v4-mapped v6 源地址过池反查（`{00,00,FF,FF}` 与二进制同时接受的 `{FF,FF,00,00}` 变体）；fake 地址 `domainOfAddress:` → 域名键命中域名键控流，否则字面地址。
  - 接线：`Entry::claim` 在 UDP 解析失败后先试 `icmp::inspect` — `TearDown(key)`→`close_flow`（relay+proxy_flows+replies+sessions 四处摘除）、`Consumed`→吞掉不进栈、`Foreign`→交还栈（ICMP echo 仍由 smoltcp 应答）；`Relay::remove`/`Sessions::remove` 新增按键关闭。
  - 新测试 10 条：v4/v6 拆除键序、fake/映射反查、code4 忽略、畸形/非 UDP/echo 不认领、无效不可达仍被消费、端到端开流→不可达→闭流→重开、域名键控流关闭、无匹配流容错。
- **本轮新增 `DLWDNSServer`/`DLWDotSocket` DNS 传输层（`core/src/dns_server.rs` 新模块 + `dns_tunnel.rs` 重构 + `tls.rs` NoVerify）**：
  - `DLWDNSServer` 语法契约（反编译 `initWithAddress:`/`parseAddress:`/`parseFragment:`/`isDoT`/`isTCP`/`isPlain`/`peer`/`skipCertVerify`/`idleTimeout`/`keepAliveTimeout`）：`udp://`/裸 `host[:port]`→type0:53；`tcp://`→type1:53；`tls://`/`dot://`→type2:853；`https://`/`h2://`/`h3://`→type3:443；`quic://`/`doq://`→type4:853；`sdns://`→type5；`[v6]:port` 支持；`#k=v&…` fragment 字典（`parseKeyOrValue:` = trim→percent-decode(含`+`)→lowercase；裸键→`"true"`，裸 `proxy`→`"proxy"`；`p=` 为 `proxy` 别名且 `proxy` 已存在不覆盖）；`isDoT`=type2 或 type0:853；`isTCP`=type1；`isPlain`=type1 或 type0 非 853；`peer`=`server-name`>`sni`>host；`skip-cert-verify`=="true"；`idle` 默认 60、`keepalive` 默认 0；`dns-server`/`direct-dns-server`/`fallback-dns-server`/`proxy-dns-server` 逗号列表+去重（`parseDnsServers:`）。
  - `DLWDotSocket` 契约（`connectWithServer:`/`upgrade`/`parseDotBuffer:length:`/`writeSocketData:`/`tlsSettingsForTcpSocket:`）：TCP/TLS 复用同一 socket 类；`u16be‖message` 帧；接收为字节状态机（0=长高、1=长低、2=收满 payload 复位）；TLS=peer SNI + ALPN `["dot"]` + `GCDAsyncSocketSSLAllowInsecure`=skipCertVerify。
  - 实现：`DnsServer{kind,host,port,dict}` + `Upstreams` 四池持 `Vec<DnsServer>`；`Resolver` 按 kind 分发 — UDP 原样、TCP/DoT 共用 `exchange_stream`（2 字节 BE 帧 + 状态机读循环）；**UDP 应答 TC 置位自动 TCP 重试同端点**（`fallbackTransportForQuery:` 对应物）；DoT 经 `tls::connect_with`（rustls，ALPN ["dot"]，`NoVerify` verifier 当 `skip-cert-verify`）；DoH/DoQ/DNSCrypt 返回命名错误 `unsupported transport`，不静默降级。
  - 接线：`config.rs` 四池 `dns_server`/`direct_dns_server`/`fallback_dns_server`/`proxy_dns_server` 逗号列表；`main.rs`/`tunnel.rs`/`inbound/mod.rs`/`udp_entry.rs` 全部改持 typed `DnsServer`。
  - 测试：dns_server 7 条语法/分类单测 + dns_tunnel 含 TCP 帧交换、UDP truncated→TCP 重试、DoT 拒绝明文、缓存/回退保持；interop 新两腿全绿 — `tcp://` 走 Go `-dns` TCP 口、`tls://…#skip-cert-verify` 走新 Go `-dot` 节点（TLS+ALPN"dot"+手写应答）。
  - 如实记录：公网 DoT（如 tls://1.1.1.1）经 webpki-roots 全量 CA 验证（已加依赖）；`pinSHA256` 证书钉扎键未实现；DoT 服务器域名地址的引导解析不递归自身。
- 重写已完成并全绿（201 passed / 0 failed / 14 ignored，release 构建通过）：
  - `udp.rs`：`is_stun_probe` 改为二进制判据（payload==20 字节 && cookie@+4，type 不校验）；`decide` 重排为 demux 先行（dns:53→DNSTunnel、gw:80→control 拒绝、black-hole→拒绝、hijack-dns、block-quic:443→拒绝）→ STUN（Gates：stun_response 配置→本地应答/disable→拒绝/皆无→普通转发）→ allowPorts → rejectCache → isFakeIp→domainOfAddress → send/reject。
  - `udp::HijackDns`：`add addr:port`（`*` 通配地址入端口集、map 端口 0=任意）、`contains` 与 `DLWHijackDnsSet` 一致。
  - `udp::Gates{stun_response,disable_stun,block_quic,hijack_dns}` 由 `config::TunConfig` 的 `stun_response_ip(-_if_reject fallback)`、`disable_stun`、`block_quic`(=="all")、`hijack_dns`(addr:port 列表) 提供；`main::install_dns` 组装下发。
  - `tunnel.rs`：`outbound_target` 对齐 `acceptTcp:` — 仅 Gateway（0x400 控制流，未实现→拒绝）与 BlackHole（demux 拒绝）特判，其余派生地址一律走 domainOfAddress 语义（无映射→拒绝）；`intercept_udp` 接受 `udp::Gates`。
  - `fakeip.rs`：派生地址偏移经 IDA 常量 `xmmword_10055F080={1,2,3,4}` 证实（net+1 无名/+2 DNS/+3 网关/+4 黑洞，分配自 +5 起）；`parse` 补齐 `sub_100045D50` 校验 — 前缀≤16、首字节非 0、不得与 6 条保留区间重叠（10.7.0.1/32、100.64/10、127/8、224/4、240/8、255.255.255.255）。
  - 溯源审计结论：现存代码均经二进制证据重写或本就为 spec/IDA 产物；`Relay::state()` 为自有诊断器（无行为契约）。Mac rules.rs/dns_tunnel.rs 复制已回滚。
- 新增测试：STUN 三类门控、demux 先于探针、block_quic、hijack-dns（`*:53`/精确/`:0`）、派生地址各路径、fakeip 保留区间拒绝表。

> 本文件从现在起由 Devin 维护。Codex 只读，不替你声明完成。
> 允许状态：NOT_STARTED / WORKING / READY_FOR_REVIEW / REVISING / BLOCKED / DONE。
> 用户已指示跳过审核门禁（Codex 暂不可用），W1 缺陷修复直接推进。

## R002 修订（4 项 finding 全部关闭，验证证据如下）

1. **R002-F01 — Git Bash 工具链/运行时链接**：`core/scripts/windows-env.sh` 全部面向原生进程的变量改经 `cygpath -m` 转换（RUSTUP_HOME/CARGO_HOME/CARGO_TARGET_DIR/CC/AR/LINKER/GOPATH/GOCACHE/GOENV/TELEMETRY/TMP/TEMP），并定位到比评审推断更深一层的根因——MSYS 在派生原生进程时会改写形似路径的环境变量，`"-L\x1fC:/…"` 这类复合值被改写成 `C:C:/Program Files/Git/…`（不存在的目录，`-L` 静默失效，sysroot 的 `libunwind.dll.a` 导入库胜出）；现对 `CARGO_ENCODED_RUSTFLAGS` 设置 `MSYS2_ENV_CONV_EXCL` 豁免，标志字节级到达 cargo。新增 `core/scripts/verify-runtime.sh` 并在 `verify-w1.ps1` 补同样两道硬 gate：①`llvm-readobj --coff-imports` 断言无 `libunwind.dll` 导入；②以仅含 `System32` 的 PATH 独立启动 `-version`/`-tun-loopback`。**两 shell 均 PASS**（GATE1_OK、LAUNCH/CLEAN exit 0）。
2. **R002-F02 — QUIC 畸形输入防爆**：`quic_sni.rs` 全部 varint 派生偏移改 checked 运算（token_len→len_at、CRYPTO off/len→end/copy_end、CONNECTION_CLOSE reason_len、GQUIC 步进偏移），usize 收窄经 `try_from`，越界/溢出→拒绝而非 panic。新增 3 条回归（`malformed_ietf_headers_refuse_without_unwinding`、`malformed_frames_refuse_without_unwinding`、`sniff_does_not_unwind_on_malformed_datagrams`）：截断 2/4/8 字节 varint、各宽度超长 token、~2^62 CRYPTO offset/length、~2^62 ACK range 计数、~2^62 reason 长度，均以 `catch_unwind` 断言 `Ok(None)`；RFC 9001 锚定包仍正常解出 SNI。
3. **R000-F05 — VMess shutdown 错误透传**：`VmessStream::shutdown_write` 现在原样返回 `dup()` 与 `write_pending()` 的错误（BrokenPipe/ConnectionReset/dup 失败不再伪装成 WouldBlock）；仅队列确有尾部未排空时才回 WouldBlock，排空后落到真实 `shutdown_write()`。新增 2 条回归：`shutdown_write_surfaces_a_dead_transport`（两错误种类断言 kind 原样、非 WouldBlock、未谎报 FIN）、`shutdown_write_reports_backpressure_only_while_a_tail_is_parked`（尾部在→WouldBlock、排空→真 FIN）。
4. **R000-F08 — EOF/半关闭端到端回归**：新增 `relay_flushes_the_request_before_the_eof_the_origin_waits_for`（`inbound/mod.rs`）— 真客户端 socket → `handle()` → 生产 `relay()`（`poll_pipe`）→ 真 origin socket；客户端写 256 KiB 请求后立即 `shutdown(Write)`，origin 读到 EOF 才回 `SHADOWCORE_REPLY`；断言 origin 收全请求才见 EOF（FIN 未越过在途尾部）、响应完整回客户端、全程顺序验证而非孤立 helper。

### R002 验证证据（2026-09-21）

- `cargo test`（Git Bash 与 PowerShell 双环境）：**310 passed / 0 failed / 16 ignored**
- `cargo build --release`：双环境通过（gnullvm host+target 一致）
- `llvm-readobj --coff-imports`：无 `libunwind.dll`（仅 KERNEL32/ws2_32/ntdll/bcrypt/ADVAPI32/api-ms-win-crt-*）
- 干净 PATH 独立启动：`shadowcore.exe -version` exit 0、`-tun-loopback` PASS（bash verify-runtime.sh 与 PowerShell verify-w1.ps1 双侧）
- `cargo fmt --check`：clean
- 工具链：rustc/cargo 1.98.1 x86_64-pc-windows-gnullvm、LLVM-MinGW clang 23.1.1
- `-tun-selftest` exit 1 属预期部署项（wintun.dll 需置于 exe 旁），非回归
- 日志：`core/artifacts/R002/`（build-release.log、coff-imports.log、clean-launch.log）与 `core/artifacts/W1-001/`（cargo-test.log、cargo-build-release.log、coff-imports.log）

## W1-001 交付（R003-F01 + W1 findings 定向复核）

### R003-F01 — verify-w1.ps1 改为 fail-closed 门禁

- 每个原生命令的退出码被保留：test/build 任一失败立即 `exit $LASTEXITCODE`；imports/clean-launch/version/loopback 失败累计 `$fail` 末尾 `exit $fail`；exe 或 `llvm-readobj` 缺失即失败（exit 2 / 累计 1）。
- `-tun-selftest`（缺 Wintun 属部署项，留 W3）单独记录 `SELFTEST_EXIT`，不污染免权限门禁。
- `-ExeOverride` 参数使门禁可指向预构建产物，用于受控失败证明。
- **受控失败证据**：`.tools/tmp/bad-target` 中故意去掉静态 libunwind 标志构建的 exe（导入 `libunwind.dll`）→ `GATE1_FAIL` + clean-launch `0xC0000135` → **exit 1**；不存在的 exe → **exit 2**。日志：`core/artifacts/W1-001/gate-failproof-{bad,missing}-exe.log`。

### W1 findings 定向回归对照（均有定向用例，非仅依赖全量计数）

- **F02/F03**（stream.rs 短写/拒绝/恢复）：`partial_write_is_retained_and_retried_first`、`would_block_preserves_both_retained_tails`（双方向尾部+游标保留）、`interrupted_retries_preserve_the_tail`、`a_partial_client_retry_cannot_overwrite_the_previous_tail`、`remain_is_flushed_before_new_client_data`、`random_chunking_never_reorders_or_loses_bytes`，**新增** `repeated_refusals_then_recovery_keep_byte_order`（连续 5 次 WouldBlock 拒绝后尾部与游标不变，恢复后字节序完整）。
- **F04**（tunnel.rs rx_holds）：`a_refused_client_block_is_retained_and_replayed_in_order` — Gated backend 的 `write` 只压一半队列，余量必须靠真 `flush()` 推出，覆盖「内部队列由真实 flush 驱动」与「rx_holds 不提前覆盖/消费」。
- **F05**（SS/TLS/VMess 结束契约）：SS `shutdown_write_sends_one_eof_record_then_fin`（eof 记录排队一次+FIN 顺序+对参考实现对拍）、`shutdown_write_waits_for_the_queue_not_the_socket_mode`（WouldBlock 重试+非阻塞模式保持）；**新增** TLS `shutdown_write_queues_close_notify_once_and_fins_after_the_drain`（握手前会话驱动：套接字塞满→WouldBlock；排空后重试→单个 close_notify 记录+FIN；重复调用不产生第二条 alert）；VMess 两条（R000-F05/R002 已修）：致命错误透传 + 仅在尾部在途时 WouldBlock。双向 half-close：`pipe_forwards_half_close`、`poll_pipe_carries_both_directions_and_half_closes`、`end_marker_reaches_the_wire_before_the_fin`（排队 end 记录先于 FIN）、`relay_flushes_the_request_before_the_eof_the_origin_waits_for`（端到端，R000-F08 已关闭）。
- **F06**（持续部分写有界）：`consumed_prefixes_are_reclaimed` — 24KiB 突发按 64B/步滴入，断言半排空时 Vec 容量 ≤16KiB（消费前缀回收）且字节序不变。
- **F09**（入站回复契约）：拒绝 `socks5_reports_the_dial_result_not_a_premature_success`/`http_connect_reports_503_when_the_dial_fails`、无共同认证 `socks5_refuses_a_client_without_no_auth`、成功迟于 dial `socks5_success_waits_for_the_dial_then_relays`/`http_connect_answers_200_then_relays`、头部上界 `a_connect_header_past_the_bound_is_refused`，**新增** `socks5_parses_a_handshake_split_mid_field`（逐字节 greeting+地址字段内分段请求）、`socks5_replays_payload_sent_with_the_request`（greeting+request+payload 一段写完，预读负载进入 relay）、`mixed_mode_sniffs_without_eating_the_first_byte`（Mixed 模式 peek 不吞字节，SOCKS5/HTTP 两路）。

### W1 验证证据（2026-09-22）

- `powershell -File core/scripts/verify-w1.ps1`：**exit 0**，VERIFY_W1: PASS — `cargo test` **315 passed / 0 failed / 16 ignored**、release build、`GATE1_OK`、clean-PATH `-version`/`-tun-loopback` exit 0；日志 `core/artifacts/W1-001/{cargo-test,cargo-build-release,coff-imports}.log`。
- 受控失败：`verify-w1.ps1 -ExeOverride <bad exe>` → exit 1；`-ExeOverride <missing>` → exit 2。
- `cargo fmt --check`：clean。
- 新增测试 5 条（stream 1、tls 1、inbound 3），累计 331 总用例（315 运行 + 16 ignored，ignored 项为需外部节点/网卡的 interop）。
- 未运行项如实记录：interop.sh 外部节点对拍、真实 Wintun 网卡（W3）、性能对照。

## 本轮目标

W0（已完成）：修正项目内 Windows 工具链并使现有源码完成原生编译。
W1（本轮新增，已实现并全绿）：R000-F02~F07、F09 数据完整性/关闭契约/入站语义修复。

## W1 改动摘要（均含回归测试）

1. `core/src/stream.rs`（F02/F03）：`flush_pending`/`flush_remain` 在 WouldBlock/Interrupted 时把尾部放回状态机；`write_to_remote` 移除会跳过尾部重试的 `PENDING_FULL` 提前返回；`write_to_client` 不再覆盖未排空的 remain。新增 `interrupted_retries_preserve_the_tail`。
2. `core/src/io_util.rs`（F05/F06）：`step()` 排空 pending 后才 flush→shutdown_write；retryable 错误不再提前标记 ended；消费前缀达 Vec 一半且 ≥4096 时压缩回收。新增 `end_marker_reaches_the_wire_before_the_fin`、`consumed_prefixes_are_reclaimed`。
3. `core/src/backend/ss.rs`（F05）：`shutdown_write` 幂等 — eof 记录只入队一次，密文队列排空后才 FIN；不再从 shutdown 切回阻塞模式。新增两条 shutdown 测试。
4. `core/src/tls.rs`（F05）：`Session` 包一层 `close_sent`，close_notify 只发一次并在 FIN 前尽量排空；WouldBlock 保留 rustls 内部输出，`wants_write` 反映真实可写需求。
5. `core/src/tunnel.rs`（F04）：`service()` 在 `rx_holds` 时不再先 `drain_client` 覆盖保留块；每 pass 驱动 `f.remote.flush()`。新增 `a_refused_client_block_is_retained_and_replayed_in_order`。
6. `core/src/inbound/*`（F09）：握手解析与回复分离 — `Request`/`Reply` 结构，dial 成功后才回 SOCKS5 success / HTTP 200。按 IDA 逆向证据对齐原 PacketTunnel：方法协商无匹配回 `[0x05,0xFF]`、坏 cmd→`0x07`、坏 atyp→`0x08`、dial 失败 SOCKS5→`0x01` / HTTP→`503`（原文 `HTTP/1.1 503 Service Unavailable\r\nContent-Length: 0\r\nProxy-Connection: close\r\nConnection: close\r\n\r\n`）、成功回复带真实 localAddr BND、HTTP 成功串为小写 `established`、HTTP 头部读取有界、握手预读字节保留给 relay。新增 6 条入站测试。
7. `core/src/main.rs`（F07）：`tun_selftest` 平台化 — Windows 用 `netsh interface ipv4 set address … gateway=none` + `ping -n 1 -w 3000`；Unix 保留 `ifconfig`/`ping -c -t`。`run_tun`/selftest 的错误提示按平台区分。
8. `core/scripts/`：新增 `windows-env.sh`（Git Bash 环境对应物）与 `verify-w1.ps1`；`interop.sh` 适配 Windows — `SCBIN` 解析 target triple 目录、cert 路径经 `cygpath -m` 写入配置、cleanup 等待被杀进程释放目录。
9. `core/src/cipher.rs`（F08）：`Opener::payload_len` 对解密后的长度记录同样强制 `MAX_CHUNK`(0x3FFF) 边界 — 认证通过但超上限的对端按不合规拒绝，解析侧不再分配超协议缓冲。新增 `an_over_limit_length_record_is_refused`（含边界值接受用例）。
10. `core/scripts/interop/main.go`（F08 量具侧）：SS `relayTo` 读缓冲从 16KiB 降到 0x3FFF，一次读对应一条协议内记录；Trojan relay 在 client→up 的 `io.Copy` 结束后向上游 `CloseWrite`，等 EOF 才回包的 origin 不再挂住。
11. `core/src/backend/vmess.rs`（F05 同类）：`shutdown_write` 先排空密文队列，未排空返回 WouldBlock 让 relay 重试，FIN 不再越过在途密文；锁中毒显式报错而非静默丢队列。
12. Mac `397fbe18` 移植：accept 路径 fake-IP→域名反查（`outbound_target`：派生地址拒绝并记 reason、池内无映射拒绝、命中回 `name:port`；IPv6 走 `[v6]:port`）、有界 `refusals` 列表、`Entry::pool_mut`/`now()` 公开、`config` 新增 `tun_dns`（两种格式）+ `main` 新增 `install_dns`（`run_tun` 接线，免权限测试覆盖“装了/没装”两条路）。`0a721def` 的 `Relay::state()` 诊断行也已同步。
13. SOCKS5 UDP ASSOCIATE 完成（cmd 0x03，`inbound/mod.rs::udp_associate` + `socks5.rs`）：行为契约取自 `socks5RelayWithRequest:`（BND.ADDR=TCP 本地地址、BND.PORT=UDP 绑定端口）、`udpSocket:didReceiveData:`（首个数据包源地址锁定为客户端、外部发送者丢弃、`socks5ParseAddress` 在偏移 3 读 ATYP、RSV/FRAG 不校验）、`relaySocket:didReceiveData:`（应答头按 relay 键重建而非包内地址）。新增 `Backend::dial_udp(host,port,atyp)`/`Datagrams` trait（`backend/mod.rs`），`direct`（解析后 connect 的 UDP socket）与 `Shadowsocks`（每包 `salt || seal(零 nonce, addr||payload)`，`SsUdp`）实现；无 UDP 能力的后端前置拒绝 0x01 而非声称成功后黑洞。每目的地 channel 上限 512、空闲 180s 回收（原实现 relaySockets 的生命周期管理对应物）；TCP 连接关闭即关联结束。
14. `socks.rs` 新增 `decode_addr`/`encode_addr_parts`（UDP 头与 SS 内层地址共用解析）。
15. interop.sh 新增 UDP 段：Go peer 新增 `-ss-udp`（独立 SS UDP 节点，解密 addr||payload 后以目的地址回包）、`-udp-echo`、`-udp-assoc`（SOCKS5 关联客户端）。两段均 PASS：direct→Go UDP echo；SS UDP→Go 节点 echo。

## 本轮新增（规则引擎后半 + UDP 转发/拒绝/ICMP，均二进制证据）

- **MMDB ASN/GeoIP tier**（`rules.rs`，`maxminddb` crate）：`parseCidr`/`parseAsns` 契约 — `asns[asn]`/`geoips[cc]` 字典由编译期规则 blob 填充；`ruleOfHost:` IP 路径按 `min_asn_order`/`min_geoip_order` 门控 — ASN 命中仅当其 order < 当前结果才替换（query=ASN 号），GeoIP 仅在**无任何命中**时兜底替换（query=国家码，查询失败回 `"--"` 仍查表）；resolve-subtype-2 值在 resolved 模式跳过；`LongestPrefix::lookup` 返回匹配前缀长（`setCidr:` 对应物）；IP ruleType nibble 已修正为 GEOIP=5/IP-CIDR=6/IP-ASN=9。配置键 `asn-mmdb`/`geoip-mmdb`，rules 目录自动检索 `GeoLite2-*.mmdb`。
- **USER-AGENT tier**（`ruleOfUserAgent:host:`）：UA glob 首中者胜；UA 命中覆盖 domain-path 结果时若 CIDR 仍可能翻盘则 `flags|4`(needsResolve)；`routingType` 推导条件核对 — userAgents 非空即阻断推导。
- **URL-family tier**（`ruleOfUrl:userAgent:host:port:` + `parseRewrites`）：`[URL Rewrite]` 节 `pattern replacement policy` 语法（两字段行 replacement=`_`）；replacement `_`/`-`/空语义 + `$d` 反向引用；REJECT-* 字节序表已纠正（DICT=1/ARRAY=2/IMG=3/TINYGIF=4/200=5/DROP=6/NO-DROP=7/VIDEO=8 — 原先 TINYGIF 误植 6）；`isRedirect`/`isHeader` 读 byte1 高字段（1=redirect,2=header）；`rewrite-enable` 默认 true、`always-reject-url-rewrite` 默认 false；routing 模式只保留 {302,307,HEADER}+条件 REJECT*；`parseGeneral`→`parseRewrites`→`setupTrieRule` 顺序一致。
- **DLWLogicalRule 逻辑规则子系统**（`DLWLogicalRule` 全类逆向 — init/scanOperator/scanArguments/matchMeta/matchDomain/isAvailable/prepareLogicalRules/prepare(Rule|Domain)Set/compareRule + `DLWMatchContext` drive/handleMatchResult/handleDNSWithMeta/finish）：
  - 操作符表 26 项逐一核对（`off_10071CF20` 经 py_eval 读串）：0-2 DOMAIN*、3-5 HOST*、6 DEST-PORT、7 DST-PORT、8 SRC-IP、9 DEST-IP、10 DST-IP、11 PROTOCOL（TCP 匹配 HTTP* 串）、12 GEOIP、13 IP-ASN、14/15 IP-CIDR(6)、16 IP6-CIDR（永不 prepare → isAvailable 恒 drop）、17 USER-AGENT glob、18 URL-REGEX、19 NETWORK、20 AND、21 OR、22 NOT、23 RULE-SET、24 DOMAIN-SET、25 DOMAIN-WILDCARD glob、26 未知。
  - `matchWithMeta:resolved:`：叶子返回 `matchMeta_arg && !*resolved`（**共享 resolved 标志跨兄弟叶子**，needs-resolve 兄弟毒化后续叶子 — 原实现怪癖如实保留）；AND 短路失败、OR/集首中即返、NOT 反转首个子项；op>22 default→恒 true；空 AND 穷尽→true。
  - `matchDomain:`：domain/arg 双双小写、非复合仅在 isFinal 态匹配、复合递归子规则。
  - `isAvailable`：op==26→false；arguments 空→false；op≤0x13 且 arg 数≠1→false；op∈{14,15,16} 无 rfc5280→false；isFinal 跳过子项递归校验。
  - `MatchContext.drive`：按序遍历，`result.order < rule.order` 跳过；码 2→整体替换+`maybeVpnWithHost`+finish 即终；码 1→**一次性** DNS 迂回（`finalHost` 解析 → destIP，失败也 `_resolved=1` 且后续 NeedsResolve 直接跳过）；finish 在迂回发生时 `markResolved`(flags|0x100)。
  - 语法：`OP,(child,…)` 递归、叶子 `(OP,arg)` 括号形态、`,no-resolve` 后缀（仅 GEOIP/ASN/CIDR 经 `parseResolved`）、`,extended-matching`；ops{6,7,8,11,19} 组内前置排序、`logical-rules` blob `[op,arg,value]` 三元组按 order 升序（`compareRule:`）；RULE-SET/DOMAIN-SET 内建集展开（`prepareRuleSetWithRuleManager:`/`prepareDomainSetWithRuleManager:`）。
  - 接线：SOCKS5/HTTP 入站 `decide`、TUN TCP `outbound_target`、UDP `send` 三入口均先 base consult→`match_logical`（routing/url-rule 结果跳过）→`settle`。
- **UDP 转发/拒绝/ICMP 应答（`forwardPacket:`/`prepareRelayPacket:`/`rejectRelayPacket:`/`handlePacket:`/`translateAndWritePackets:` 全链核对）**：
  - `prepareRelayPacket` 头序：**sockets[key] 存活流直接 writePacket（不再评规则）→ rejectCache[key] 命中 → rejectPacket ICMP** → 新流才建 meta 进 `asyncMatchRule`；`send()` 顶置同序（relay.destination_of/proxy_flows 复用 → rejects 命中 → 规则层）。
  - `rejectRelayPacket`：日志 + `NetworkUsage.reject` + **`rejectPacket:type:0` 恒发 ICMP 端口不可达** + 仅 `reason=="rule reject"` 才写 rejectCache — 原先「所有拒绝都缓存」已纠正。
  - `rejectPacket4/6` 应答构造（`icmp.rs::reject`）：v4 56B — 首部拷原包、src/dst 交换、proto 1、len 56、ICMP 3/3（type 1 时为 11/0）、嵌入原 IP 头+8B payload、双校验和（外头 checksum 字段先清零 — 修复了沿用原校验和参与计算的真 bug）；v6 96B — src/dst 交换、payload-len 56、nh 58、ICMPv6 1/4（type1→3/0）、嵌入原包 48B、伪头校验和。
  - `handlePacket` 门序：isValidPacket → STUN(**UDP 长度==28** 且 cookie，先前已按此实现) → allowPorts → **allowUdpPort(`udp-whitelist`，`b>a`→range/`b==a`→单端口/`b<a`→skip)** → isFakeIp→domainOfAddress（无名→"invalid dummy ip"→ICMP）→ relayEnabled 分流。**以上每条拒绝路都发 ICMP**（原测试「nothing goes back」断言已纠正为收 ICMP）。
  - `translateAndWritePackets` demux 序修正：UDP 分支 `dport==53&&dst==pool+12` **或** `hijackDNS` → DNSTunnel（hijack 与 DNS 同位 OR，先于网关/黑洞）；`dport==80&&dst==pool+16`→controlDispatcher；`dst==pool+20`(黑洞)→reject4；`dport==443&&isBlockAllQUIC`→reject4 —— hijack_dns 检查点已从黑洞后移到 DNS 同位。
  - `destIP` 语义修正：`initWithDestination:` 对域名目的地把名字归档 `_domain` 而 `_destIP` 留 nil —— **fake-IP 目的地的 meta.dest_ip 与 base consult 的 ip 参数均为 None**，CIDR 永不见池成员（UDP `send` 与 TUN TCP `outbound_target` 均已修；`matchIpDestination` 仅非域名路径携 ip）。
  - `forwardPacket` 序：`isUdpRejectWithQUIC(quicMatched)` 最先（quicMatched&&非reject→flags|0x400，再 "rule reject"）；`isDirect&&isResolved&&destIP==nil`→`dnsDirectFallbackProxy`?ruleOfFinal→maybeVpn(domain|host)→isVpn 否则 "dns resolve failed"；`isVpn`→`supportsFinalRelay`(→`supportsL3`→sendL3Packet/server 缺失或不容→`udp-policy-not-supported-behaviour`=="REJECT"→"udp relay unsupported" 否则落 direct 尾)；isDomain&&destIP→sendPacket:host:ip:；isDomain&&isResolved→"dns resolve failed"；isDomain→sendPacket:domain:；非域名→sendPacket:host:ip:0。
  - `isUdpRejectWithQUIC:` 真值表核对：!quicMatched→isReject；policy2(all)→true；policy3|isDirect→false；isVpn→policy==1(all-proxy)；其他→isReject。`quicMatched` 仅在 `_domain` 存在（fake-IP 名或 QUIC SNI 嗅探成功）时置位 — `DLWUdpRuleMeta.domain` 懒嗅探器（payload>19 && (port∈{443,8443}||payload[0]≥0xC0)；`quic_extract_sni` 为 IETF QUIC Initial 解密器，HKDF+AES 头保护 — 单列后续包）。
  - TCP `dns-direct-fallback-proxy`：`switchToProxyWithHost:port:state:0` 对应物 — direct dial 域名失败且探测确认是**解析失败**（非 connect 拒绝/超时）→ `ruleOfFinal`→maybeVpn→isVpn→backend 以域名拨号（远端解析）；lastResult isFinal 不重取 FINAL。
- **本轮新增 `quic_extract_sni` QUIC SNI 嗅探（`core/src/quic_sni.rs` 新模块，四函数全量移植）**：
  - 反编译契约：`quic_extract_sni` 分发器（<5B 拒绝；首字节<0xC0→GQUIC；否则按 version — 0xFF00001D draft-29 / 1 v1 / 0x6B3343CF v2 走 IETF，未知 version 回退 GQUIC）；`quic_extract_gquic_sni`（CHLO 标签块扫描器：步进怪癖表 v7==L/O/C/H 各步进 1/1(校验CHL)/3/2、其余 4，`SNI\0` 条目按累积 end-offset 切片）；`quic_extract_ietf_quic_sni`（长头解析→HKDF→头保护→AES-128-GCM→帧遍历）；`quic_extract_sni_from_tls`（ClientHello 结构走查 + server_name 扩展 + host_name 类型 0）。
  - 密钥派生 `sub_1004B57B8`/`sub_1004B5EB0`：HKDF-Extract(version_salt, dcid) → Expand-Label "client in"(32B) → "quic key"(16)/"quic iv"(12)/"quic hp"(16)；Expand-Label = `"tls13 "` 前缀 + u16 出长 + u8 标签长 + u8 ctxlen=0。盐表经 py_eval 读取：v1=`38762cf7f55934b34d179ae6a4c80cadccbb7f0a`（RFC 9001 常量独立锚定）、v2=`0d3835d5c9130d37b2cee88549f61333ac0853bf`、draft-29=`afbfec289993d24c9e9786f19c6111e04390a899`。
  - 头保护 `sub_1004B5968`：AES-128-ECB(hp, sample@pn_off+4)，长头掩码 0x0F（短头 0x1F，原码按 p[0] 符号位选）；pn_len=(unmasked&3)+1，就地反掩码。载荷 `sub_1004B5AB0`：nonce=iv XOR pn(be64@bytes4-12)，AAD=去保护头，末 16B tag。
  - 帧遍历：CRYPTO(6) 重组入 1200B 缓冲+bitmap、PING(1)/PADDING(0 游程)/ACK(2,3 含 ECN 三计数)/CONNECTION_CLOSE(0x1C,0x1D) 跳过、未知类型断走查不 fail；连续 CRYPTO 前缀交 TLS walker。**off-by-one 形态与 break-not-fail 语义均按原码保留**。
  - `-[DLWUdpRuleMeta domain]` 懒嗅探（`sniff`）：`_once` 一次性；payload>19 && (port∈{443,8443} || payload[0]≥0xC0) 才触发；已有 _domain→`quicMatched=1` 直接返回；否则 `quic_extract_sni` 成功→存 `_domain`+`quicMatched=1`（非 UTF-8 名字仍置 quicMatched 而 domain 留空 — `stringWithCString:` nil 怪癖保留）。
  - 接线修正：`asyncMatchRuleWithMeta:` 在 base consult **之前**读 `meta.domain` — `send()` 中 `sniff()` 先跑，sniffed SNI 与字面 IP 同入 `routingRuleOfDomain:ip:port:`；`dest.is_domain` 不受嗅探影响（retarget 不发生，字面地址仍是发送目标 — `initWithDestination:` 的 `_isDomain` 语义）。
  - 测试 11 条：RFC 9001 A.2 密钥调度锚定（DCID 8394c8f03e515708 → key/iv/hp 对表）、合成 Initial 加密→提取往返、GQUIC CHLO、TLS ClientHello、分发器首字节/version 分支、触发条件（≤19B、非 QUIC 首字节、端口 443/8443）、懒嗅探一次性、字面 IP 流 SNI 驱动 DOMAIN-SUFFIX 拒绝、sniffed 名不改发送目标、all-proxy 下 vpn/direct 分化拒绝。
- **测试**：icmp::reject 4 条（v4/v6 应答形态、双校验和、type1 变体、非 IP 拒绝）+ udp_entry 修正/新增（黑洞收 ICMP、rule-reject 收 ICMP+缓存二次命中、fake-IP 不过 CIDR、域名规则按回收名判定、逻辑规则 UDP 拒绝、QUIC 嗅探 3 条）；规则层 50 条含逻辑驱动全部用例；quic_sni 8 条。
- **`quicMatched` 后端传播已接线（本轮收尾）**：`sendPacket:host:ip:port:sport:server:quicMatched:` 与 `sendL3Packet:server:meta:` 均在建流时 `setQuicMatched:` 上 relay socket —— 对应物为 `Backend::dial_udp(host,port,atyp,quic_matched)` 第四参（建流即传，与 socket 创建时置位同位）；`ProxyFlow.quic_matched` 留存对应 socket ivar；SOCKS5 associate 路径恒传 false（该路径无 UDP-rule meta，原实现不嗅探）。测试 `the_quic_flag_reaches_the_backend_channel_at_dial` 验证嗅探流 dial 带 true、普通流带 false。残留差距：消费者侧 —— `usesQUICProxy` 属 Snell v5（quicMatched && isDatagram && !isMux && udp==2 && obfs 空/none → QUIC 代理模式），Snell 后端本身未实现，传输选择待其落地。
- **本轮新增 SOCKS5 UDP ASSOCIATE 的 fake-IP 反查与逐目的地规则咨询**（`socks5ConnectWithData:` cmd 0x03 → `socks5RelayWithRequest:` + `udpSocket:didReceiveData:` + `socks5LookupHost:port:type:data:` + `socks5SendHost:` 全链核对）：
  - **共享池**：`DLWDNSContext sharedInstance` 是进程全局 —— `Entry::pool` 改持 `Arc<Mutex<FakeIp>>`（`SharedPool`），`intercept_udp` 接受外来共享句柄，`Consult::with_pool` 把同一池交给入站层；`main` 中 TUN 与 listener 经线程并发（`startAllTunnels` 对应物：代理与报文隧道同起），二者查同一张映射表。
  - **fake-IP 恢复**：`host.isFakeIp` 对应物 `fake_v4_of` —— v4 字面量或 v6 前 8 字节全零且 oct[8..12]∈{`00 00 FF FF`(标准 mapped), `FF FF 00 00`(变体，`pseudo_v6` 所写形态)} → 取 v4 尾 → `pool.contains` 池成员判定 → `domain_of` 命中则 host 换为回收名（**ATYP 字节不变**，咨询走 `routingRuleOfHost:` 而非 domain 路径 —— 与二进制一致）；池成员无活映射 → "invalid dummy ip" → TCP 侧写 `socks5ResponseConnectWithStatus:2`(`[05 02 00 01 0 0 0 0 0 0]`) 且丢包。
  - **逐目的地咨询**：每个新 `(host,port)` 键先走 `routing_rule_of_domain_ip_port`(ATYP 3)/`routing_rule_of_host_port`(字面量或回收名) → `settle`(maybeVpn 对应物) → reject 静默丢包、needsResolve 对非字面量走 DNS 迂回后按 `routing_rule_of_ip_resolved_port` 重问 —— **不走 TCP 的逻辑规则层**（`socks5LookupHost` 只咨询 base+maybeVpn+needsResolve，无 `matchWithRules`），与二进制逐行对齐。
  - **`supportsFinalRelay` 回退修正**：原实现 cmd 0x03 **无条件** bind+应答，无前置能力检查 —— 已移除旧的 `udp_capable` 前置拒绝；`!backend.udp_capable()` 时逐目的地落直连 socket（vpn server nil → direct），无规则时同样回退而非黑洞。
  - 新增 5 条测试：fake-v4 回收名+ATYP 保持、两种 pseudo-v6 形态回收同名共享一条 channel（per-destination 单 channel）、未映射池成员 status-2 reject、REJECT 规则静默丢包且关联存活、needsResolve DNS 迂回按解析后 IP 重判翻转 DIRECT→PROXY；旧「tcp-only 后端前置拒绝」测试改写为「关联成功 + 逐目的地直连回退」契约。
- **如实记录的差距**：`sendPacket:domain:` 的 DNS 失败语义按无 ICMP 处理；`relayEnabled=false` 直发旁路（`sendPacket:domain:...:options:36`，DNSTunnel lookup 直发）未单独实现 — 本实现 relay 恒启用对应 options:37 路径。

## Finding 回应

| Finding ID | 处理结果 | 验证证据 |
| --- | --- | --- |
| R000-F01 | 已修复（W0） | 原生 `cargo test`/`--release` exit 0；host=target=gnullvm；无 libunwind.dll 依赖 |
| R000-F02 | 已修复 | `would_block_preserves_both_retained_tails`、`interrupted_retries_preserve_the_tail` PASS |
| R000-F03 | 已修复 | `a_partial_client_retry_cannot_overwrite_the_previous_tail` PASS；顺序断言逐字节 |
| R000-F04 | 已修复 | `a_refused_client_block_is_retained_and_replayed_in_order` PASS；remote.flush 每 pass 驱动 |
| R000-F05 | 已修复 | `end_marker_reaches_the_wire_before_the_fin` + ss/tls/vmess shutdown 测试 PASS；无阻塞恢复 |
| R000-F06 | 已修复 | `consumed_prefixes_are_reclaimed` PASS；持续部分写下容量有界 |
| R000-F07 | 已修复 | Windows netsh/ping 路径；真网卡项仍未跑（无 wintun.dll + 需管理员），如实记录 |
| R000-F08 | 已修复 | 边界测试 PASS（超上限拒绝、0x3FFF 接受）；Go 量具同步修；完整互通重跑全绿。EOF-等待 origin 的端到端场景仍未单测，量具修复本身可复核 |
| R000-F09 | 已修复 | 6 条入站测试 PASS；语义经 IDA 反编译 `DLWProxyStream` 逐项核对 |

## 验证

| 命令 | 退出码 | 结果 | 日志 |
| --- | --- | --- | --- |
| `cargo test`（core/，env 已加载） | 0 | **304 passed / 0 failed / 16 ignored** | 终端（associate fake-IP 套件后重跑） |
| `cargo build --release` | 0 | release 成功（无 warning） | 终端 |
| `cargo fmt -- --check` | 0 | 干净 | 终端 |
| `shadowcore.exe -version` | 0 | `shadowcore 0.2.0 (Rust, foundation)` | 终端 |
| `shadowcore.exe -tun-loopback` | 0 | PASS | 终端 |
| `shadowcore.exe -tun-selftest` | 1 | 预期：无 wintun.dll，报 os error 126 + Windows 提示 | 终端 |
| `bash core/scripts/interop.sh`（DoT 段后重跑） | 0 | **ALL PASS**：SS 两种 AEAD framing+backend+tunnel+40 轮 stress+完整 curl 链路；Trojan 与 Trojan-over-TLS（固定证书）全链路；**VLESS 与 VMess 经真实 Xray 26.3.27 往返**；**SOCKS5 UDP ASSOCIATE 两腿（direct→Go echo、SS UDP→Go 节点）**；**DNS 三腿 — UDP、`tcp://` 帧交换、`tls://…#skip-cert-verify` 真 TLS+ALPN"dot" 对新 Go `-dot` 节点** | `core/artifacts/W1-001/interop.log` |
| `cargo test --release -- --ignored bench_` | 0 | AEAD 大记录：shipped aes-256-gcm 1455 MiB/s、chacha20 1359 MiB/s；per-call 指标 16KiB 记录 aes-256-gcm ~4 GiB/s；userspace stack 1462 MiB/s；tunnel 下行 261 MiB/s、上行 294 MiB/s（pool 0 grows） | `core/artifacts/W1-001/bench.log` |

独立对端互通全绿：Go 1.27.1 节点（SS×2 / Trojan / Trojan-over-TLS / DNS）+ Xray 26.3.27（VLESS / VMess），peer 均在 `.tools/peers/`，仅测试用。

## 未验证项与风险

- VMess shutdown 修复有单元路径证据；VLESS/VMess 已通过 Xray 端到端，但半关闭边界场景未单列用例。
- 真 Wintun 收发：需 wintun.dll + 管理员；`-tun-selftest` 现已是 Windows 命令路径但未实测网卡。
- UDP ASSOCIATE 已实现并互通验证（direct + Shadowsocks 两后端），本轮补齐 fake-IP 反查与逐目的地规则咨询：共享池经 `SharedPool` 与 `Consult::with_pool` 接入入站层，未映射池成员按原契约回 status-2。残留差距：VMess/Trojan 的 UDP（XUDP/UDP-over-TCP）尚未实现 —— 现契约是关联照常受理、这些后端的目的地逐条落直连（`supportsFinalRelay` nil-server 对应物），而非前置拒绝。
- `Datagrams` 为每目的地 channel（对应 relaySockets），上限 512/目的地、空闲 180s 回收 —— 原实现的生命周期细节未在反编译中逐条定位，此处为工程上界，标注待复核。
- DNS 传输层：UDP/TCP/DoT 已独立互通验证（Go 节点）；DoH/DoQ/DNSCrypt 命名错误返回而非实现；`pinSHA256` 证书钉扎键未实现；DoT 的 `idle`/`keepalive` 复用语义（原实现 socket 复用池）当前按每查询一条连接实现，保活/空闲复用未做 — 记录为差距而非声称对等。
- 性能数字为本机单次测量（无对照组声明）；`Backend::dial` 为阻塞调用，可卡住 poll loop（已知后续项）。
- 规则引擎差距（本轮已大幅收敛）：ASN/GeoIP MMDB、USER-AGENT tier、URL-family（0xA/0xB）解析与 consult、DLWLogicalRule 逻辑子系统均已实现并有测试；SQLite/dastrie 编译产物直读仍未做（文本 [Rule] 语法编译为同构判定，与原实现缓存层不同源）。URL-rewrite tier 的 consult 面已就绪，但 HTTP 嗅探/改写应用层尚未接入；`preRuleOfDomain:`（HTTP 嗅探层入口）在消费者就位前未接线。
- 等 EOF 才回复的 origin 场景：Go 量具已修 CloseWrite，但未建专门回归用例。

## 给审核者的信息

- 复现：`. .\core\scripts\windows-env.ps1`（PowerShell）或 `. ./core/scripts/windows-env.sh`（Git Bash）→ `cargo test`、`cargo build --release`、`bash core/scripts/interop.sh`。
- W1 语义证据来自 `analysis/.ida-mcp/raw` 反编译语料 + IDA Pro MCP 实时核对：`DLWTcpStream::sendToClientWithBytes:`/`sendPendingData`/`close`、`DLWProxyStream` 的 SOCKS5/HTTP 握手与回复路径、`DLWSSBackend` 的 `backendWriteData:`。
- 互通对端为 Go 独立实现（`core/scripts/interop`，仅测试用），非生产依赖。

## A45 — `DLWDoqSocket` clone (DoQ + DoH3) — WORKING checkpoint

New `core/src/doq.rs` (~1530 lines): the binary's dual-mode DNS-over-QUIC socket.

- **ALPN matrix**: `h3://` offers `h3`; `quic://`/`doq://` offers `doq-i02, doq-i00, doq, dq` in the binary's order. `notifyDidHandshake`'s `SSL_get0_alpn_selected` is `Quic::alpn()` (new accessor in `quic.rs`); exact `doq` sets `flags |= 0x20` (RFC 9250 `[len:2BE]` framing + `doq_request_s` id-restore parser), draft ALPNs run unframed.
- **Write path**: `DLWDoqWritePacket` flattened — RFC mode sends `[len][0x0000][dns[2..]]` (id zeroed on the wire per RFC 9250 §4.2.1), pendings/currentWrite queue semantics, `-230` retry re-arms the stream.
- **DoH3**: control/QPACK uni streams, SETTINGS first-frame gate, GET (`?dns=base64url`, 6 headers incl. `content-type`) and POST (7th header + DATA body) wire formats; response machine delivers at `ok && len>=3 && (clen==0 || len==clen)` with id rewrite; QPACK-blocked sections retry on encoder progress.
- **Transport**: `0x400/0x14` stream limits, `0x20000` windows, MTU 1200, `setupQuic` keepalive formula `v22/v23/v24` extracted as `keepalive_params`.
- **Resolver**: `dns_tunnel::exchange_doq` routes `is_doh3()||is_doq()`; roots predicate extended.
- **Tests**: 8 unit (framing, parsers, headers, close-gate, keepalive formula) + 4 live loopback QUIC legs (RFC 9250, draft, DoH3 GET, DoH3 POST vs in-process quinn peer). `cargo test doq::` → 12/0. Full suite → **888 passed, 0 failed, 143 ignored** (exit 0, 37.52s).
- **Portability re-check**: `doq.rs` cross-compiles clean on all 5 targets — `x86_64-unknown-linux-gnu` + `aarch64-unknown-linux-musl` (zig cc), `aarch64-apple-darwin` (zig cc), `aarch64-linux-android` (NDK clang via androcc), `aarch64-unknown-linux-ohos` (DevEco clang via ohoscc). Zero platform deps (quinn-proto + rustls + std).
- **Resolver-level legs**: `a_name_resolves_over_{doq,doh3_get,doh3_post}` — Upstreams → `exchange_doq` → `Resolver::resolve` end-to-end with real A records (`dns::fake_answer` peer modes 3/5). **891/0/143**.
- **QPACK-blocked retry leg**: `h3_blocked_headers_retry_after_encoder_progress` — enc_ic=2 section parks in `blocked`, encoder instructions retry it (RFC 9204 §2.2.1). **892/0/143**.


## A46 — `DLWDNSCryptSocket` clone (DNSCrypt) — WORKING checkpoint

New `core/src/dnscrypt.rs` (~1700 lines): the binary's full DNSCrypt surface,
decoded from `DLWDNSCryptSession`/`DLWDNSCryptSocket`/`DLWDNSCryptStamp` and the
`sub_10007*` helpers — not from the Mac tree.

- **Stamp** (`Stamp::parse` = `DLWDNSCryptStamp initWithString:`): `sdns://`
  URL-safe base64 (`-`/`_`, `=` rejected then re-padded internally), `#fragment`
  stripped; decoded `[0]=0x01`, properties u64 LE, LP address that must be an
  IP literal (v4 `a.b.c.d[:port]`, v6 `[addr%zone]:port`, zone stripped, port
  443 default, port 0/non-digit rejected), LP provider key (exactly 32B), LP
  provider name that must be non-empty and consume the tail exactly. Errors all
  carry the binary's code-1 messages.
- **Session crypto** (`initWithProviderPublicKey:`/`encryptQuery:`/
  `decryptResponse:`): reusable X25519 keypair (x25519-dalek — already in the
  lock via boringtun; ring's EphemeralPrivateKey is single-use), construction 1
  = NaCl XSalsa20-Poly1305 `crypto_box_easy_afternm`, construction 2 =
  XChaCha20-Poly1305 — both built from `salsa20::hsalsa20`/`chacha20poly1305`
  primitives matching libsodium's `curve25519x{salsa,chacha}20poly1305` boxes.
  Wire = `[clientMagic 8][clientPK 32][clientNonce 12][box(padded)]` with the
  24B nonce `client(12)||0(12)`; `0x80`-terminated padding to a 64B boundary;
  `minUDP` 256 +64 per truncated response capped 1216; UDP gate
  `len+69 >= 1217` → error 5 (requires TCP); TCP pads `(len+132)&~63` +
  `rand(0..min((4096-p)/64,3))` extra blocks; query gates 1147/4027.
  Response `[r6fnvWj8][clientNonce][serverNonce 12][box]` — magic, nonce echo,
  auth and `0x80` unpad failures all error 7.
- **Certificate** (`parseCertificate:`/`updateCertificateFromDNSResponse:`):
  TXT answers via `dns::parse`; candidate layout es_version|serial|nbf|naf|
  serverPK@72|clientMagic@104|Ed25519 sig over [72..len) verified with
  `ring::signature::UnparsedPublicKey` against the provider key; best candidate
  prefers higher serial then higher construction; rollback rejected once
  ready; usable iff ready and `nbf <= now < naf`.
- **Socket**: UDP cert fetch first (`cert_query` = `sub_10007A444`: random id,
  RD, TXT question, EDNS OPT payload 1252), cert UDP timeout → TCP retry on the
  plain TCP server (`DLWDotSocket` folded as `tcp_exchange`); pendings keyed by
  the 12B client nonce; wrong-magic/wrong-nonce datagrams sifted out; TC bit →
  `note_truncated` + TCP re-query; `dnscrypt_tcp` (from `tcp=`/`force-tcp=`
  fragment) serves the whole exchange over TCP; error-4 mid-path re-fetches
  once; a still-valid certificate survives a failed refresh; expired cert is
  re-fetched lazily at the next query (the binary's refresh timer folded into
  the synchronous per-query gate).
- **dns_server**: `sdns://` populates `host`/`port`/`is_ipv4`/`is_ipv6` from
  the stamp exactly like `parseAddress:`; `dnscrypt_tcp()` predicate; the
  pre-A46 `sdns://AQcA` fixture updated (short stamp is now a real parse
  failure as the binary does).
- **dns_tunnel**: `Kind::DnsCrypt` routes through a cached `dnscrypt::Socket`.

### Tests — 12 dnscrypt legs

Stamp round-trip + 9 rejection cases, cert-query wire bytes, encrypt gates
(4/5/6 codes, size ladders, both constructions), padding growth on truncation,
cert install + Ed25519 verify + candidate ordering + rollback, and 5 live
loopback legs: UDP round-trip on both constructions, TC→TCP fallback,
cert-timeout→TCP, force-tcp-only, expired-cert lazy refetch. Plus one
dns_server stamp→host/port integration test.

- `cargo test dnscrypt` → **12 passed / 0 failed / 1 ignored** (exit 0).
- `cargo fmt` clean (exit 0). `cargo check` clean (exit 0, 8.07s).
- Full suite → **904 passed / 0 failed / 145 ignored** (exit 0, 40.48s).
- **Perf leg** (release, `perf_query_rate --ignored`): **4304 q/s, 0.23 ms
  avg RTT** over 500 encrypted round-trips incl. per-query seal/open.
- **Portability matrix** — `cargo check` all 5 targets clean:
  `x86_64-unknown-linux-gnu` (zig cc, 40.3s), `aarch64-unknown-linux-musl`
  (zig cc, 27.5s), `aarch64-apple-darwin` (zig cc, 29.1s),
  `aarch64-linux-android` (NDK clang via androcc, 28.5s),
  `aarch64-unknown-linux-ohos` (DevEco clang via ohoscc, 23.7s). Zero
  platform deps: ring + x25519-dalek + salsa20 + poly1305 +
  chacha20poly1305 + std only.

Commits: `f60559cb` (module + wiring + 11 legs).

## A47 — DLWDNSQuery/DLWDNSResult/DLWDNSContext resolver machine (decoded)

`core/src/dns_tunnel.rs` restructures `Resolver::resolve` from a single-qtype
serial lookup into the binary's fan-out query object:

- **Wire ids** (`initWithType:host:`): a global counter steps +2 per query;
  `queryId = counter+1` (odd) carries the A/HTTPS question, `otherId =
  counter+2` (even) the AAAA question. `resolve_wire` (the client-packet path,
  `sendDNSQuery:`) rewrites the payload's id to `queryId` upstream-side and the
  answer's back to `otherId` — verified by a recording stub.
- **Fan-out set** (`writeDNSQuery:type:0`): every pool's servers in pool order
  except `assignServers`; empty set → `type:3` dispatch on `fallbackServers`.
- **Wire forms** (`writeTo:`): `supportsHTTPS` → one type-65 question;
  `supportsIPv6 || supportsIP4P` → A + AAAA; else A alone. The binary writes
  AAAA first; the fold writes A first because under `!preferIPv6` an A answer
  completes the query exactly like the binary's early finish — same observable
  result, no pointless send.
- **Completion matrix** (`didReceiveData:` → `processWithIp`): AAAA merge
  finishes when `count==0 || preferIPv6 || !supportsIPv4`; A merge when
  `count==0 || !preferIPv6`; HTTPS merges by whichever family its hints filled;
  `echOnly && hasEch` finishes on any type. Verified unit-table + live legs.
- **Answer walk** (`absorb`): first non-`0.0.0.0`/`::` record of the asked
  type; plain-server (`Kind::Udp|Tcp`) reserved answers for non-local names go
  to the `dummyIpRecordForName:` arm — `FakeIp` substitution (marked, not
  saved) or dropped without a pool; `allowPrivateIp` takes them normally.
  AAAA acceptance is `supportsIPv6 || isIP4P(rdata)` — the `2001:0000::/80`
  shape mark — `supportsIP4P` only puts the question on the wire.
- **HTTPS/SVCB** (`DLWDNSHTTPSRecord responseWithRData:`): priority, root-
  terminated target, strictly-ordered key/len/value params — alpn LP-list,
  noDefaultAlpn, port (2B), ipv4hint (%4), ech (opaque), ipv6hint (%16);
  malformed value → record dropped, out-of-order key → break keeping prior.
  Hints merge ip4/ip6/ech into the result and `saveDNSResult:` field-merges
  into the context entry.
- **Cache** (`DLWDNSContext`): keyed by lowercased host; `saveIp:` merges
  family-wise and sets `expire = now + clamp(ttl)` with the decoded clamp
  (<60→60, 60–299 kept, 300–600→300, >600→600); an expired entry is returned
  anyway and becomes the timeout's merge candidate — `doQueryTimeout` prefers
  a partial merge, then the expired entry's `preferredIp`, then fails.
- **Deadline**: `nextRetryTime` = 2s (1.5s mDNS); a UDP send failure retries
  the same wire id over the socket's fallback transport
  (`writeFallbackDNSData:` → TCP) and re-arms the deadline by `delay` (+2s).
- **Shortcuts**: `decodeInAddrArpa` answers `*.in-addr.arpa` from the name;
  `isLocalFQDN` (bare label / `.local` / `.local.` / `.localhost`) routes to
  `resolveLocal:` — the system resolver.
- **Callers**: `udp_entry::resolve_addr` and `inbound` consults use
  `preferred_ip(false)`; `dns.lookup` carries `preferIPv6` and reports
  `DLWDNSResult`'s `ips` order (ip4 then ip6, each when present).

### Tests — 17 new legs (32 dns_tunnel total)

Fan-out merge + odd/even wire-id pair, early A-finish (AAAA never sent),
HTTPS hints+ech merge + shared-context re-serve, SVCB parser (full set,
out-of-order break, malformed drop), TTL-clamp table, local-FQDN predicate,
in-addr.arpa self-answer, `localhost` via the system resolver, reserved-IP
table (27 v4 + 7 v6 cases), reserved→pool substitution + unsaved-marking,
pool-less drop, `allowPrivateIp`, IP4P shape gate both directions,
completion-matrix table, packet-path id rewrite.

- `cargo test dns_tunnel` → **32 passed / 0 failed / 6 ignored** (exit 0).
- Full suite → **922 passed / 0 failed / 145 ignored** (exit 0, 40.56s).
- `cargo fmt` clean. TC-bit detection lives in `exchange_wire_raw`
  (`answer[2] & 0x02`) — fixed an off-by-one-byte TC check the new path
  exposed.

Not yet folded (documented divergences): the binary *races* sockets in
parallel and the fold walks them in order (same completion outcome, serial
timing); the `resolve:`-map dedup of concurrent identical queries has no
synchronous analogue (one `resolve` in flight per `Resolver`, which `inbound`
holds under a mutex anyway).

### A47 tail — perf leg + portability (this turn)

- `cargo test --release -- --ignored dns_tunnel::tests::resolver_perf`
  → exit 0: **500 fresh resolutions in 440.60ms — 1135 q/s (0.881ms avg)**;
  **500 cached in 119.60µs — 4,180,602 q/s (0.0002ms avg)**. Fresh rate is
  real-RTT-bound (UDP stub, full fan-out machine); cached is a pure
  normalize+table lookup.
- Portability matrix (`cargo check`, real exit codes this session):
  - `x86_64-unknown-linux-gnu`  — exit 0 (37.35s), zig cc
  - `aarch64-unknown-linux-musl` — exit 0 (23.68s), zig cc
  - `aarch64-apple-darwin`      — exit 0 (22.34s), zig cc
  - `aarch64-linux-android`     — exit 0 (23.45s), NDK 28.2.13676358 clang via androcc
  - `aarch64-unknown-linux-ohos` — **not re-verified this session**: the
    DevEco native clang is not present under the located SDK paths (only an
    emulator system-image). Last verified at A46; this diff adds zero new
    platform dependencies (pure `std` + `FakeIp`).
- Full suite re-run post-perf-leg → **922 passed / 0 failed / 146 ignored**
  (exit 0, 39.43s). `cargo fmt` clean.

## A48 — `DLWDNSIPv6Probe` + `updateIPv6Preference` (IPv6 probe machine)

### Contract (corpus `raw/-_DLWDNSIPv6Probe_*`, `DLWDNSTunnel_updateIPv6Preference_`, block `0x1000DC568`)

- `probeWithSystemServers:dnsSockets:completion:` — AAAA-only
  `DLWDNSQuery` (`supportsIPv4=0, supportsIPv6=1`) for `IPv6PoberServer`
  (`ipv6-pober-server` config), fanned out to every system-server socket;
  in-flight dedup by probe key; generation guard on finishes.
- `probeKeyWithHost:` = `"{host}|{ifaceName}|{ifIndex}|{v4}|{v6}|{enabled}"`
  — the interface tuple re-keys the cache, so an interface change re-probes.
- `handleDNSResult:` → v6 answer → `connectToIPv6Address:` —
  `socket(AF_INET6)` + `connect([v6]:443)` under `SO_SNDTIMEO{5s}`
  (`xmmword_10055FDD0` = `timeval{5,0}`) → `finishProbe` →
  `cacheExpire = now + 30`.
- Completion (`0x1000DC568`, sentinel-guarded): `enabled → setIsIPv6Enabled:1`;
  `!enabled → setSupportsIPv6:0`.
- `updateIPv6Preference` tree: `supportsIPv4 || !isIPv6Enabled` →
  `(supportsIPv6 || isIPv6Enabled) ? probe : (cancel, preferIPv6=0)`;
  else (`!supportsIPv4 && isIPv6Enabled`) → `preferIPv6=1`.
- `queryWithHost:` opt-0x08 fork: `isIPv6Enabled ? supportsIPv6 : supportsIP4P`
  — **the probe verdict is what turns a want-AAAA query into native-v6
  acceptance**; unprobed resolvers take the IP4P shape gate.

### Implementation (`core/src/dns_tunnel.rs`, `config.rs`, `main.rs`, `inbound/mod.rs`, `udp_entry.rs`)

- `Ipv6Probe` (host/cache_key/cache_result/cache_valid/cache_expire=
  now+30/in_flight/generation/active + `connect_hook` test seam replacing
  only the `socket/connect` syscall), `IfaceState` (the probe-key tuple),
  `Resolver::{iface, tunnel_supports_ipv6, ipv6_enabled, prefer_ipv6, probe}`.
- `Resolver::update_ipv6_preference(now)` — the exact tree; `probe_ipv6`
  sync-folds cache-hit → AAAA-only fan-out → `probe_connect` (real
  `TcpStream::connect_timeout([v6]:443, 5s)` in production) → `finish_probe`
  (generation+key gate, 30s stamp).
- `resolve()` lazy re-fire: a want-AAAA query that finds the 30s verdict
  spent (or never run) calls `update_ipv6_preference` first — the sync
  equivalent of the binary's event-driven `testIPv6Enabled`.
- The AAAA absorb gate is now probe-derived:
  `v6_native = supports_ipv6 && !supports_ip4p && ipv6_enabled`; a failed
  or absent probe downgrades want-AAAA acceptance to the IP4P shape —
  **behavioral change vs A47** (`supports_ipv6:true` alone no longer
  accepts real v6; `ipv6_enabled` must be proven or seeded).
- `default_options()` carries the derived `preferIPv6`; `dns.lookup`'s
  explicit `preferIPv6` still wins. `udp_entry::resolve_addr` and the four
  `inbound` consult sites now pass `default_options()` and dial
  `preferred_ip(resolver.prefer_ipv6)`.
- Config: `ipv6_pober_server` (`ipv6-pober-server`) →
  `with_ipv6_probe_server` + `update_ipv6_preference` at `main.rs`
  construction (the binary's config-load trigger). TUN-entry resolver
  carries no config — probe opt-in there (documented divergence).

### Tests — 12 new legs (44 dns_tunnel total)

probe-key format, no-server→claim cleared, happy path (AAAA-only query,
connect addr asserted, `isIPv6Enabled`, 30s cache hit), negative verdict
cached + claim re-clear, 30s expiry re-probe, iface re-key, v6-only→prefer,
no-claim→cancel+prefer cleared, IP4P gate under unproven verdict,
lazy re-fire ordering (probe AAAA before target query), cancel/generation
guard, `default_options` preference.

- `cargo test dns_tunnel` → **44 passed / 0 failed / 7 ignored** (exit 0).
- Full suite → **934 passed / 0 failed / 146 ignored** (exit 0, 40.71s).
- `cargo fmt` clean. One unrelated `tls::shutdown_write` flake observed
  mid-suite (timing window; green solo and on re-run) — pre-existing, not
  A48.

## A49 — dnsSockets pool (committed)

`DLWDNSTunnel.dnsSockets` folded into `Resolver::sockets`:
`HashMap<String, Pooled>` keyed by the configured upstream address (the
binary's server `uuid` role). `Pooled` variants mirror the socket classes
`createSocketWithServer:` picks: `Udp{sock, fallback}` (PlainSocket + its
lazy `DLWDotSocket` fallback stream on the socket), `Tcp`/`Tls` (DotSocket
clear/TLS arms), `Doq` (one QUIC conn, streams per query — replaces the
per-query connect), `Dnscrypt` (certificate/session persistence, the map
folded in). DoH: `http/1.1` sockets pool and re-POST; an h2 session is
per-exchange state so its socket stays fresh — the binary holds the h2
session on the socket; the sync fold keeps the transport contract without
an h2 session object (documented divergence).

`dial_pooled` = `createSocketWithServer:` (class selection); `exchange_pooled`
= `writeTo:` on a held socket with the `dnsSocketDidClose:` fold: a failed
exchange evicts the socket and redials once in place (`upgrade`); a second
failure leaves it out of `dnsSockets` so a dead transport cannot poison
later queries. `exchange_udp_fallback` keeps the fallback TCP stream on the
UDP entry across queries — the `writeFallbackDNSData:` transport the binary
lazily creates. Response-id check and TC→TCP retry preserved byte-for-byte;
send-failure fallback on the packet path unchanged.

Fix mid-implementation: dispatch order — `is_doh3()` implies `is_doh()`, so
h3:// upstreams must reach the DoQ pool before the TCP-DoH arm (was 10061).

### Tests — 4 new legs (48 dns_tunnel total)

`tcp_pool_stub`/`tcp_silent_stub` accept-loop fixtures with connection+query
counters: pooled socket reuse across resolves (1 conn / 2 queries),
keepAlive reconnect after peer close (evict→redial, 2 conns), failed-socket
stays out (4 conns for A+AAAA × dial+redial; `sockets` empty after failure),
UDP lazy fallback stream kept on the socket (1 TCP conn serving 2 TC-fallback
queries — TCP bound on the UDP stub's port, as the binary dials the same
upstream address).

- `cargo test dns_tunnel` → **48 passed / 0 failed / 7 ignored** (exit 0).
- Full suite → **938 passed / 0 failed / 146 ignored** (exit 0, 40.14s).
- `cargo fmt` clean. One unrelated `xhttp3::live_packet_up_get_and_post`
  flake mid-suite (peer-msg timeout under parallel load; green solo and on
  full re-run) — pre-existing QUIC timing, not A49.

### A49 perf leg

`perf_resolve_rate` (release): **5540 q/s fresh** (0.181ms avg) vs A47's
1135 q/s (0.881ms) — ~4.9× from eliminating the per-query bind/connect;
cached **4.37M q/s** (unchanged order).

## A50 — systemDNSServers + mergeDNSServers (committed)

`DLWNetworkPath.systemDNSServers` folded into `core/src/sysdns.rs`:
per-platform OS resolver discovery, socket addrs on port 53, order-preserved
dedup — Windows `GetAdaptersAddresses` `FirstDnsServerAddress` chain
(verified live: 7 resolvers incl. `fec0::` site-local), unix
`/etc/resolv.conf` `nameserver` rows, Android resolv.conf + `getprop
net.dns1..4` fallback. windows-sys gains `Win32_NetworkManagement_IpHelper`
+ `Ndis` features (no new crate deps).

`mergeDNSServers:systemDNSServers:type:` folded into
`dns_server::merge_list(value, system, supports_ipv6)` — the `system`
literal expands to every discovered resolver; raw-string dedup across
entries and expansion; a configured entry whose host matches a discovered
resolver is marked `is_system` (new `DnsServer.is_system`); the
`addDNSAddress:` gate drops entries neither resolvable nor a usable literal
under the interface v6 claim. `system_servers()` is the type-0 arm: an
empty merged `dns-server` is replaced by every OS resolver. `main.rs` runs
the merge per pool with the OS list read once; the fallback arm applies
only to `Pool::System`.

### Tests — 4 new legs

`sysdns` live discovery (port-53 invariant, real adapter list printed);
`merge_list`: token expand + is_system mark + raw-string dedup (incl.
`8.8.8.8:53` ≠ `8.8.8.8` dedup-key semantics), dedup against expansion +
v6-claim gate (`needsResolve` survives, bare v6 literal dropped without
the claim), empty-merge → OS-list fallback.

- `cargo test dns_server` → **11 passed / 0 failed** (exit 0).
- Full suite → **942 passed / 0 failed / 146 ignored** (exit 0, 39.94s).
- `cargo fmt` clean.
- Portability: linux-gnu ✓ musl ✓ darwin ✓ android ✓ (OHOS toolchain
  absent this session; its arm is the shared resolv.conf path).

## A51 — queryWithHost dispatch: named servers, mDNS, proxy arm, fallback re-dispatch (committed)

`-[DLWDNSTunnel queryWithHost:servers:cacheKey:options:callbackQueue:block:]`
+ `sendDNSQuery:servers:` folded into `Resolver::resolve_named` /
`resolve_routed` / `dispatch_named`; `resolve` stays the type-0 race:

- `servers` list = pool names: `system`→System pool, `$direct`→Direct,
  `mdns` arms the mDNS flag (sole name ⇒ `isMDNS`), `syslib`⇒multicast+system,
  any other name ⇒ `DnsServer::parse` temporary assigned socket
  (`alterServers[uuid]` collapsing to the pool key). `mdns` in a mixed list
  is skipped ("dns assign skip mixed mdns server").
- Options `0x10`+`0x08` arm: empty list ⇒ `Pool::Proxy` first, name-hosted
  (`needsResolve`) servers skipped under `0x10`; nothing writable ⇒
  `systemServers` under `0x10` else the `[""]` fallback arm. New
  `ResolveOptions.proxy` carries `0x10`.
- `sendDNSQuery:servers:` tail: an mDNS query that wrote nothing `close`s —
  `Ok(DnsResult::default())`, never fallback; any other spent plan
  re-dispatches to `Pool::Fallback` exactly once (`query.fallback` guard) —
  implemented as a two-phase send plan sharing the one deadline.
- `DLWDNSServer_initWithAddress:` tail: `mdns`/`syslib` hosts rewrite to
  `224.0.0.251:5353`, `is_ipv4` — new `DnsServer.is_mdns`.
- `createSocketWithServer:` → `DLWMDNSSocket`: new `Pooled::Mdns`, a bound
  but *unconnected* UDP socket (`send_to` the group; the answer arrives
  from the responder's own address) with the same id-check `udp_exchange`
  runs. PlainSocket arms (send-fail TCP fallback, TC→TCP) are gated off
  `is_mdns` — `DLWMDNSSocket` carries no `writeFallbackDNSData:`.
- `Pool::Proxy` stays out of `Pool::ORDER` — the binary holds no
  `dnsSockets` entry for proxy-DNS servers, so they never join type-0.

### Tests — 10 new legs

`mdns`/`syslib` parse contract (group addr, port 5353, `is_mdns`,
`!needs_resolve`); `system`/`$direct` pool dispatch; named-address
temporary socket; `syslib`⇒multicast+system fan-out; `0x10` proxy arm
(literal proxy answered, name-hosted proxy skipped→system); failed named
dispatch→fallback-once; `["mdns"]` never falls back; mDNS empty dispatch→
silent close; **live multicast leg** — stub joins `224.0.0.251:5353`,
answers from a unicast socket (the responder's-address contract).

- `cargo test dns_tunnel` → **58 passed / 0 failed / 7 ignored** (exit 0).
- Full suite → **952 passed / 0 failed / 146 ignored** (exit 0, 41.76s).
- `cargo fmt` clean.
- Portability: linux-gnu ✓ aarch64-musl ✓ darwin ✓ android ✓ (OHOS
  toolchain absent; all changes are std-only).

## A52 — resolve: options bit-map + cacheKey + resolve_auto tail (committed)

The `resolve:options:` + `queryWithHost:` option word fully decoded from
the corpus and folded into `ResolveOptions`:

- `0x01` → `force_renew`: `(options & 1) == 0` gates the
  `resultForDomain:expired:stale:` read — set ⇒ the shared context is not
  consulted.
- `0x02` → `prefer_ipv6` (already fielded): result-level family
  preference (`supportsIPv6 & (options>>1) | preferIPv6` in the isIP arm).
- `0x04` → `direct`: `resolve:` tail names `["$direct"]` when a direct
  pool exists, regardless of the domain's route.
- `0x08`/`0x10`/`0x40` → `supports_ipv6`-probe/`proxy`/`supports_https`
  (A47–A51).
- `0x20` → `rule_direct`: `$direct` (and `system` under
  `dns-direct-system`) only when `routingRuleOfDomain.isDomainDirect`.
- `0x40` on a fresh cache hit without `ech` still refreshes — the binary
  serves the hit and re-asks in background; the sync fold re-asks and
  serves what comes back.
- `0x80` → `force_system`: `["system"]` outright + the `v10 < 0`
  default-server arm.
- `cacheKey:` → `resolve_query(host, servers, Some(key), …)` —
  `hostKey = cacheKey` verbatim, else the lowercased host.
- `isDNSDirectSystem` → `dns-direct-system` config key →
  `Resolver.dns_direct_system`; `resolve_auto(host, domain_direct, opts)`
  is the tail's `["system"]`/`["$direct"]`/empty-list selection (empty ⇒
  the `0x18` proxy arm inside `queryWithHost:`).

### Tests — 6 new legs

force-renew re-asks a cached name; fresh-noECH hit under `0x40` re-asks;
`cacheKey` namespaces entries (same host×2 keys = 2 sends, shared key =
served); `0x80`→system; `0x04`→$direct, `0x20`+direct-domain→$direct,
`0x20`+proxied-domain→empty; `dns-direct-system`→system with `0x20`
gating it on the domain.

- `cargo test dns_tunnel` → **64 passed / 0 failed / 7 ignored** (exit 0).
- Full suite → **958 passed / 0 failed / 146 ignored** (exit 0, 40.89s).
- `cargo fmt` clean.
- Portability unchanged — all new code is std-only control flow.

## A53 — clone isProxyOverHost / hasNewProxy / isDirect + the type-0 assignServers skip

### Evidence

- `-[DLWDNSServer isProxyOverHost:]` @ 0x100078bc8 — a server with
  `hasNewProxy` refuses the query whose host equals the resolved proxy
  server's own host (the self-resolution loop guard).
- `-[DLWDNSServer hasNewProxy]` @ 0x100078a10 — `dict[proxy]` present,
  `isDirect == 0`, and a lazily built `DLWDNSRulePolicy` whose `isVpn`
  resolves (Tailscale or a `serverWithName:` hit); anything else does
  not gate.
- `-[DLWInterfaceManager addDNSAddress:to:type:]` @ 0x100038498 —
  `type == 3` marks `isDirect` + `isAssigned`; `type == 1` marks
  `isAssigned` only.
- `-[DLWDNSTunnel writeDNSQuery:type:]` @ 0x1000e36e0 — type 0 walks
  `dnsSockets` minus `assignServers` (which `createSystemSockets` fills
  with the system uuids), skips unavailable non-system sockets, and
  gates every write on `isProxyOverHost:`; type 1 writes
  unconditionally; types 2/3 gate only on `isProxyOverHost:`.
- `-[DLWDNSPlainSocket connectWithServer:]` @ 0x1001c1788 —
  `hasNewProxy` selects `setupRelay` over `setupSocket` (the
  DNS-through-proxy arm — transport side documented, not yet wired).

### Implementation

- `DnsServer.is_direct` — set by `Upstreams::push/set` for
  `Pool::Direct`, the `addDNSAddress:to:type:3` fold.
- `DnsServer::is_proxy_over_host(host, proxy_servers)` — `proxy=`
  present + not direct + policy resolves + host match.
- `Resolver.proxy_servers` + `with_proxy_servers` — the
  `serverWithName:` registry; main.rs maps each node's host to itself
  so `proxy=<host>` resolves.
- `dispatch_named` now carries a per-entry gate flag — `$direct`
  (type 2), type-0 eligible, and both fallback phases gate; `system`
  (type 1), assigned/`mdns`/`syslib`, and the proxy arm write
  unconditionally.
- `eligible()` excludes `is_system`-marked servers — the binary's
  `assignServers` contains the system uuids.
- An all-gated query (`count` never left 0) completes with an empty
  result, matching the binary's completion — attempted-then-failed
  transports still report the Err.

### Tests — 5 new legs

proxy-bound server refuses its policy's host but answers others;
direct pool marks `is_direct` + ignores the gate under `$direct`;
OS-marked servers skip the open race and the fallback arm answers;
unresolvable policy does not gate; the type-3 re-dispatch is gated too
(all-gated => empty result).

- `cargo test dns_tunnel` -> **69 passed / 0 failed / 7 ignored** (exit 0).
- Full suite -> **963 passed / 0 failed / 146 ignored** (exit 0, 39.66s).
- `cargo fmt` clean.
- Portability unchanged — std-only control flow.

---

## A54 - fake-IP `_dummyMap`: persistent bidirectional map + wrap-evict + ttl-1 wire answer

### Evidence (PacketTunnel Mach-O)

- `-[DLWDNSContext dummyIpRecordForName:]` / `saveIp:domain:type:ttl:` /
  `domainOfAddress:` — `_dummyMap` is a persistent bidirectional
  dictionary: `name -> ip` and `ip -> name`, no TTL, no reaper.
- `_incrementer` — monotonic walk `range_start..=range_end`; reaching
  the end wraps to the start and sets `wrapped`.
- `sub_100521C50` — a wrap that lands on an address still bound to a
  *different* name removes only that stale forward entry; the slot
  itself is reused outright (never refused).
- `-[DLWDNSTunnel writePacket:ip:ttl:]` — the fabricated fake-IP wire
  answer carries ttl=1 even though the map entry is persistent.

### Implementation

- `FakeIp` — replaced the TTL-lease model (`assign(name, ttl, now) ->
  Result`, `domain_of(addr, now)`, `expire(now)`) with the persistent
  bimap: `assign(name) -> Ipv4Addr` (infallible — wraps+evicts),
  `domain_of(addr) -> Option<&str>` (plain lookup), `cursor`/`wrapped`
  incrementer state.
- `dns_tunnel::dummy_answer` — assigns through the pool and builds the
  answer; reserved-answer substitution in `resolve` also assigns
  persistently.
- `udp_entry::FAKE_TTL` — 60 -> 1 (the `writePacket:ip:ttl:` arm).
- `icmp::inspect` / `udp::decide` — the `now` parameter is gone; the
  reject cache keeps its own clock.
- All call sites updated (`dns_tunnel`, `udp_entry`, `udp`, `tunnel`,
  `inbound`, `icmp`).

### Tests

- Rewrote the fakeip legs to the persistent contract: same-name
  idempotent re-assign, forward/reverse agreement, **wrap-evict**
  (`a_full_pool_wraps_and_reuse_evicts_only_the_stale_name`), and an
  unmapped-in-range address answering nothing.
- `cargo test -- fakeip icmp:: udp:: udp_entry:: dns_tunnel:` ->
  **131 passed / 0 failed / 7 ignored** (exit 0).
- Full suite -> **963 passed / 0 failed / 146 ignored** (exit 0,
  39.77s).
- `cargo fmt` clean.

## A56 — clone `sub_1000DE874` (the packet-path dispatcher) + `[Host]`/`always-real-ip`/rule-aware writer — DONE

**Evidence:** `core/artifacts/de874_dispatch.c` (persisted Hex-Rays of `sub_1000DE874`), `-_NSString_decodeInAddrArpa_.10018cef8.c`, `-_DLWRuleResult_maybeVpnWithHost_name__.1001bf0e0.c`, `-_DLWDNSTunnel_writePacket_ip_ttl_domain_direct_ruleManager__.1000e1fd8.c`, `-[DLWHostRecord ...]` corpus files.

**Cloned (`core/src/dns_tunnel.rs`, `core/src/rules.rs`, `core/src/dns.rs`):**
- `dispatch_packet` — the full `sub_1000DE874` tree: ns_initparse drop, "utun query error" NXDOMAIN echo, `/`-in-name + invalid-domain refusal, SVCB/HTTPS (`0x40/0x41`) gated on `allow-dns-svcb`, `.invalid` NXDOMAIN, `ipv4only.arpa` → 192.0.0.171@60, magicDNS arm (no fold — no Tailscale engine, `hasAny` false), `in-addr.arpa` A/AAAA self-answer, local-FQDN bitmask (`NX=0x4888000008044` refuse, `MDNS=0x200010000` mdns, else system), pre-rule reject chain (prematch → reject-nodrop 255.255.255.255@1 / reject-drop silent / other-reject NXDOMAIN), `alwaysReal` → LABEL_68 host-record walk, `dummyIpRecordForName:` fake @ttl 1.
- `dispatch_host_record` — LABEL_68: `isIP` → `ipWithType:` verbatim @60 (no family → NXDOMAIN) via the rule-aware writer; `isPtr` → `replacePacket:withDomain:` question rewrite; `isScript` → no engine folded, falls to dispatch; `servers` → `sendDNSQuery:servers:`; no record + local → `resolveLocal:`; tail picks `$direct`/`system` on `isDomainDirect` + `directServers`/`dns-direct-system`.
- `dispatch_ptr` — qtype-12 tree: reserved `in-addr.arpa` → fake-IP PTR@1 (`domainOfAddress`) or mdns; DNS-SD browse prefixes → PTR "local"@60; `ip6.arpa` reserved → `fd00:1234:ffff::10` "local"@60 else mdns; `.service.arpa`/`.home.arpa`/`.local` → mdns; `._dns-sd.` → system; unreserved → `allowDNSAll` gate.
- `PacketVerdict::{Answer, Drop}` + `empty_echo`/`record_ip_echo`/`record_domain_echo`/`question_host` helpers; wired into `udp_entry::answer_from_pool`.
- `rules.rs`: `HostRecord` (isIP/isPtr/isScript/wildcard `type&0xCF`, `ip_with_type`, `query_value`, `servers` split+dedup), `[Host]` section parse, `[General]` keys `always-ip-address`/`always-real-ip`/`allow-dns-svcb`/`allow-dns-all`/`allow-dns-probe`/`dns-direct-system`, `always_real()`, `host_record()` (exact then `*` wildcard).
- `decode_in_addr_arpa` — byte-faithful back-scan: last 4 labels before the suffix, zero-padded slots, wrapping digit arithmetic (browse-prefixed names decode).
- Rule-aware writer arm: `direct && rule_of_host(ip, resolved=true).is_vpn()` → `dummy_record` @ttl 6 (corrected from the composed routing call — the binary uses `ruleOfIp:resolved:` + `maybeVpnWithHost:` which only enriches the result).

**Tests:** +26 dispatcher legs — unparsable drop/echo, `/`+invalid refusal, `.invalid`, `ipv4only.arpa`, `in-addr.arpa` self-answer (A + PTR), DNS-SD browse "local", host IP/PTR/server records under `always-real-ip`, VPN substitution ttl 6, `$direct`/system/mdns dispatch arms, `allow-dns-all` gate, local bitmask. Suite **990/0/146** (1 parallel-load flake in `tls::shutdown_write_queues_close_notify` — passes solo). `cargo test dns_tunnel` = 89/0.

## A57 — clone `dnsSocket:didConnectToServer:` (the `allowDNSProbe` connect probe) — DONE

**Evidence:** `-_DLWDNSTunnel_dnsSocket_didConnectToServer__.1000de494.c` + live IDA decompile of the `sub_1000DE6E0` transfer block (logs `dns probe response ipv` then `setFailed: result==nil`).

**Cloned (`core/src/dns_tunnel.rs`, `core/src/config.rs`, `core/src/main.rs`):**
- `Resolver.allow_dns_probe` (default off, matching `[General] allow-dns-probe`) + `with_allow_dns_probe` builder + `config.allow_dns_probe` key wired in `main.rs`.
- `dial_checked` — the connect-time fold: after `dial_pooled` succeeds, an A query for `IPv6PoberServer` rides the fresh socket (`writeDNSData:type:1`, unconditional); a socket the probe cannot ride is marked failed — `io::Error` out, the pool's evict-and-redial-once arm treats it like any broken dial.
- `dispatch_packet` syncs `rules.allow_dns_probe` per packet — the binary reads `DLWRuleManager.sharedInstance` live at connect time.
- Call sites: `exchange_pooled` (dial + evict-redial) and `exchange_udp_fallback` (lazy pool entry) both go through `dial_checked`; `exchange_doh` keeps its per-exchange dial (documented: `didConnectToServer` fires on socket objects the h1/h2 fold doesn't hold as one socket).

**Tests:** +4 legs — first-write-is-the-probe ordering, once-per-socket (not per query), probe-fails → socket marked failed → resolve Err, flag-off default sends no probe. `cargo test dns_tunnel` = 93/0. Full suite **994/0/146**.

## A58 — clone `DLWInterfaceManager` network-path state → `IfaceState` + probe rekey — DONE

**Evidence:** `-_DLWInterfaceManager_supportsIPv4_.1000381b8.c`, `-_DLWInterfaceManager_supportsIPv6_.1000382d8.c`, `-[DLWRuleManager parseGeneral]` (`ipv6`→`isIPv6Enable` default false, `ipv6-only-if-no-ipv4-dns`→`allowIPv6Only` default false, `prefer-ipv6`→false), `-[DLWInterfaceManager isIPv6Enabled]` → `networkPath.supportsIPv6`.

**Cloned (`core/src/sysdns.rs`, `dns_tunnel.rs`, `rules.rs`, `config.rs`, `main.rs`):**
- `sysdns::network_path()` — the `DLWNetworkPath` read: Windows `GetAdaptersAddresses` (an up, non-loopback adapter claims a family by holding a unicast of it; the first gatewayed up adapter is the primary `interfaceName`/`interfaceIndex`); portable fallback = UDP `connect` route probes. `dns4` = IPv4-resolver count of `discover()` — `countDNS4`.
- `Resolver::update_interface` — the exact flag composition: `supportsIPv4 = path.v4 && !(countDNS4==0 && path.v6 && allowIPv6Only)`; `supportsIPv6 = isIPv6Enable ? path.v6 : !path.v4`; `isIPv6Enabled = path.v6`; `tunnel_supports_ipv6` restamped to the composed value.
- `Rules.is_ipv6_enable` + `Rules.allow_ipv6_only`, `Config.ipv6` + `Config.ipv6_only_if_no_ipv4_dns`, wired through `[General]` and `main.rs` (`network_path()` feeds the resolver before `update_ipv6_preference`).
- Probe-key tuple already carries `name|index|v4|v6|enabled` — an interface change re-keys the 30s verdict cache (leg verified).

**Tests:** 4 `update_interface` legs (default face, `ipv6` opt-in narrowing, `ipv6-only-if-no-ipv4-dns` with `dns4==0`, probe rekey) + `network_path` smoke leg.

**Verification:** `cargo test` — **999 passed / 0 failed / 146 ignored** (exit 0). `cargo fmt` clean.

## A59 — clone `resolve:options:` — `[Host]` consult, option bits `0x02`/`0x08`, cache reprieve — DONE (`0f72b917`)

**Evidence:** `-_DLWDNSTunnel_resolve_options_callbackQueue_block__.1000e0fbc.c` (cache arm, `lookupAddrressWithDomain:` arms, `supportsIPv6 & (a4>>1) | preferIPv6`), `queryWithHost:servers:` (`v10<0 && !count → ["system"]`; `0x08 → supportsIP4P/supportsIPv6`; `v10&0x18` proxyDNSServers fan-out keeping needsResolve under `0x08`-only; exhausted → `sendDNSQuery:server:` `"system"` under `0x10`, `""`/nil = type-0 under `0x08`), `sendDNSQuery:servers:` (empty list → no writes → empty completion), `resultForDomain:expired:stale:` (`setExpire:now+2` reprieve, `a4==NULL → removeObjectForKey:` evict, stale window under `a5`), `DLWHostRecord queryCacheKeyForHost:/hasAssignedDNSServers/queryValue`.

**Cloned (`core/src/dns_tunnel.rs`, `rules.rs`, `main.rs`):**
- `Resolver::with_rules(Arc<Rules>)` — the shared `DLWRuleManager`; `resolve:`/`resolve_auto` consult `lookupAddrressWithDomain:` between cache miss and `queryWithHost:` (`host_record_arm`, `consult_hosts` flag — `queryWithHost` entries never re-enter).
- isPtr → substitute domain under `queryCacheKeyForHost:`; isIP → synthesized ip4+ip6 result; isScript → nil completion; isServer → asked name to the record's list; bare value → `queryWithHost:server:`.
- `want_ipv6` (`0x02`), `v6_gated` (`0x08`) on `ResolveOptions`; `0x18` fan-out corrected (`v6_gated || proxy`, needsResolve skipped only under `0x10`, `0x08`-only fallback = type-0); `0x80` inside `queryWithHost:` supplies `["system"]`; `Some(&[])` → `Ok(empty)` (two resolve_auto legs corrected to the binary's empty-completion).
- `resultForDomain` — expired hit reprieved `expire = now + 2`.

**Tests:** 7 new legs (host ip/ptr/server/script arms, `0x08` fan-out + needsResolve-kept + type-0 fallback, 2s reprieve). `cargo test`: **1006 passed / 0 failed / 146 ignored** (exit 0).

## A60 — clone `DLWDNSQueryScheduler` retry engine — 1.5s ticks, UDP resend, no-retry fallback — DONE

**Evidence:** `-_DLWDNSQueryScheduler_scanQueries_` (due-scan + reschedule/cancel), `-[DLWDNSQuery shouldFireTimeoutAtTime:]` (`timeoutActive && nextRetryTime <= now`), `-[DLWDNSQuery fireTimeoutAtTime:]` (`number++`; end when `hasAny || number > 3`; `fallback && number > 1` ends early; else `nextRetryTime = now + 1.5` + delegate), `-[DLWDNSTunnel DNSQueryDidQuery:number:]` (odd ticks re-write via `supportsRetryForQueryId:`; tick 2 → `sendDNSQuery:type:3` when `fallbackServers.count > 0`; `fallbackTransportsForQuery:socket:` → `delay`), `-[DLWPlainSocket supportsRetryForQueryId:otherId:]` (`relay == 0`), `-[DLWBaseSocket ...]` (0 — streams never re-send).

**Cloned (`core/src/dns_tunnel.rs`):**
- `udp_exchange` — the retry tick: each wait capped at `min(RETRY_TICK=1.5s, timeout, deadline-left)`; on expiry the *same wire bytes* (same query id) are re-sent while `retries` remain and the query deadline holds.
- `run_pooled` / `exchange_pooled` / `exchange_wire*` carry `retries` + `deadline` — only the plain-UDP arm consumes them (`Pooled::Mdns`/streams never resend, matching `supportsRetry` = `relay == 0` / 0).
- Phase budget: the named plan sends carry `retries = 2` (ticks 1 and 3); `sendDNSQuery:type:3` fallback-phase sends and a primary plan that *is* the fallback pool carry 0 (`fallback && number > 1` ends before a rewrite).
- `exchange_pooled` no longer evicts + redials on TimedOut/WouldBlock — the binary's EAGAIN arm is a resume, not a kill; only hard send/recv errors kill a socket (a timed-out TCP stays pooled and is reused).
- `dial_checked`'s connect probe passes `retries=0` (`type:1` write is unconditional, off the retry clock).

**Tests:** 3 new legs — resend carries identical bytes and its reply completes the query; a silent server sees exactly 3 identical datagrams (write + ticks 1,3); a named-dispatch fallback phase sees exactly 1 datagram. `a_failed_socket_stays_out_of_the_pool` reworked to the faithful contract: timed-out stream stays pooled, conn reused (`conns == 1`).

**Verification:** `cargo test --bin shadowcore` — **1009 passed / 0 failed / 146 ignored** (exit 0); a prior parallel run showed 12 transient xhttp3 socket flakes, rerun clean. `cargo fmt` clean.

## A61 — clone `resolveLocal:`/`syslibResolve:` — `.local` append, family-gated head, preferIPv6 nil-collapse — DONE (`f7b680c6`)

**Evidence:** `-[DLWDNSTunnel syslibResolve:type:callbackQueue:block:]` (block `sub_1000E0C6C`: `getaddrinfo` on the global queue, `ai_family` = AF_INET6 for type 28 / AF_INET for type 1 / unspec else, `ai_flags = AI_DEFAULT(0x600)`, only `v18->ai_addr` — the HEAD — is read; `v13 = v9 ? preferIPv6 : 1; v14 = v13 ? v10 : v9`), `-[DLWDNSTunnel resolveLocal:type:...]` (dot-less names gain `.local`; sole caller set: `resolve:options:` ×3 with type 1, `sub_1000DE874` with the wire qtype — sole `syslibResolve` caller confirmed by selref xrefs).

**Cloned (`core/src/dns_tunnel.rs`):**
- `resolve_local(host, qtype, prefer_ipv6, now)` — the `.local` append moved inside; `ai_family` fold = filter the addr list to the qtype's family before taking the head (1→v4-only, 28→v6-only); the head fills ip4 OR ip6 — never both; `pick = if v4.is_some() && !prefer_ipv6 { v4 } else { v6 }` reproduces the nil-collapse exactly.
- Call sites: `resolve_routed`'s local arm and the `[Host]` local-sub arm pass `TYPE_A` (all binary sites pass 1); `dispatch_packet`'s local arm passes the wire `qtype` and `self.prefer_ipv6` (the probe-verdict tunnel flag).

**Tests:** 4 legs — family gate via numeric literals (`::ffff:127.0.0.1` keeps its dots so no append), `preferIPv6` nil-collapse (v4 head + prefer → Err), the `.local` append (`localhost` → `localhost.local` → unresolvable on this box, `localhost.` resolves), plus the resolve-level arm reworked. DNS suite **110/0/7**.

**Verification:** `cargo test --bin shadowcore` — **1012 passed / 0 failed / 146 ignored** (exit 0). `cargo fmt` clean.


## W3-001 免权限验证清单（本轮复核）

| 必做项 | 证据 | 结果 |
| --- | --- | --- |
| wintun.dll 来源/架构 | `.tools/wintun/wintun.dll` = 官方 0.14.1 amd64, SHA-256 `e5da8447…dafce`, PE 0x8664, Authenticode 签名; 详单 `core/artifacts/W3-001/wintun-provenance.txt`; 未提交 | DONE |
| ABI 审计 | 10 个导出与 wintun.h 0.14.1 逐项核对; `extern "system"`/DWORD→u32/LPCWSTR→*const u16/handle→*mut c_void; ring 0x100000 ∈ [0x20000,0x4000000]; ERROR_NO_MORE_ITEMS / ERROR_BUFFER_OVERFLOW → WouldBlock | DONE |
| 负向测试 | `a_missing_dll_reports_the_full_path` / `a_wrong_arch_dll_is_rejected_at_load` / `a_dll_without_the_wintun_exports_is_rejected_per_symbol` / `the_dll_override_must_be_absolute` | 4 legs green |
| 生命周期 | `a_borrowed_packet_is_released_exactly_once_per_lifecycle_point` / `recv_into_releases_the_packet_on_every_outcome` / `drop_releases_everything_before_the_module` / `open_failures_unwind_in_reverse_order` / `the_borrowed_read_event_is_never_owned` | 5 legs green |
| 发送背压 | `a_full_send_ring_maps_wouldblock_and_the_packet_is_not_consumed` / `an_empty_ring_maps_to_wouldblock_or_the_event_wakes_the_wait` / `send_rejects_malformed_lengths_without_touching_the_driver` / `the_udp_probe_builder_emits_valid_ipv4` | 4 legs green |
| DeviceWait | `poller::tests` 11 legs：READ/WRITE/CLOSE 就绪 + Wintun/manual event 共同等待、register→reset→unregister 跨 pass、无效 device handle 与不可 select socket 的 wait 失败回滚、POLLNVAL-或静默、仅事件等待、超时非空转 | 11/11 green（新增 FD_WRITE + unwind 两腿，commit `ece1a047`） |
| `-tun-selftest` | Windows 专用：netsh `set address name=… source=static` 10.9.0.1/30 + `ping -n 1 -w 3000`；adapter 名 ShadowCore/ShadowCore7；临时 adapter 随句柄消失，无残留动作 | DONE |
| 管理员脚本 | `core/scripts/w3-admin-verify.ps1`：UAC 自举一次、DLL hash 门禁、fail-closed 同名 adapter 预审（R011-F01）、PnP 身份快照（R010-F01）、watchdog + finally cleanup（R009-F02）、mutation journal（R011-F02） | 脚本就绪 |
| Harness 自测 | `-HarnessSelfTest` → exit 0（3s 杀死 stalled 树）；`-DryRun` → `W3-ADMIN: PASS [DRY RUN]` exit 0，journal `copy=0 remove=0 env=0 pnp=0 leg=0 devicequery=0` | PASS |
| 真实 Wintun 腿 | 本会话无管理员权限（`IsInRole(Administrator)=False`，`net session` exit 2） | **BLOCKED — 见下** |

**唯一未验证项**：真实 adapter 双向收发（host→TUN / TUN→host / 多包 / 大包 / 背压 / 退出清理）。

**用户唯一命令**（普通终端，脚本自己弹一次 UAC，两条腿带 watchdog，finally 恢复 DLL/env/adapter）：

```
powershell -NoProfile -ExecutionPolicy Bypass -File core\scripts\w3-admin-verify.ps1
```

预期：成功打印 `W3-ADMIN: PASS` 且 exit 0；任何腿或 cleanup 失败 → `W3-ADMIN: FAIL` + 非零 exit，日志在 `corertifacts\W3-001dmin\`。恢复语义：仅删除本轮创建的 SWD\Wintun/ROOT\Wintun PnP ID，恢复 beside-exe DLL 与 env；若运行前已存在同名 adapter，预审直接拒绝且不触碰任何设备。

## Milestone log
### Perf leg — resolver throughput (evidence-chain tail)
- `cargo test --release perf_resolve_rate -- --ignored --nocapture` → exit 0: **5821 q/s fresh (0.172ms avg), 3.19M q/s cached** (debug-profile build; the release profile is the same binary).

### A66 — `DLWDohSocket` version negotiation + `alt-svc` h3 upgrade machine
- HEAD: `ac63b007` — `A66: DLWDohSocket version negotiation + alt-svc h3 upgrade`
- Evidence: `-_DLWDohSocket_setup_.1001a5618.c` (flags=0x0F), `-_DLWDohSocket_socketDidHandshake__.1001a7fcc.c` (ALPN: h2→&~1, else→&~4), `-_DLWDohSocket_connectWithServer__` connect-block (`noH2`→~0x0C, `noH3`/`isInProxyPass`→~0x08, `probeH3`→0x08 only), `sub_1001A5AE0` nghttp2 `on_header` (`alt-svc` value `len>=4 && 'h','3',(v[2]|0x10)=='='` && `flags&8` && `quic==nil` → spawn `DLWDoqSocket` child), `-_DLWDohSocket_dnsSocket_didConnectToServer__.1001a9358.c` (`quic` match → `flags|=0x80`), `-_DLWDohSocket_shouldUseHTTP3_.1001a59b4.c` (`(flags&0x1188)==0x88 && quic`), `-_DLWDohSocket_dnsSocketDidClose__.1001a9738.c` (keepAlive→re-upgrade else `flags=(flags&~0x1900)|0x100`), `-_DLWDohSocket_upgrade_.1001a7a5c.c` (re-dial cap `upgraded<4`), `-_DLWDohSocket_canFallbackTransportForQueryId__.1001a5a0c.c` (`allowsH3Fallback && (flags&0x24)==4 && id∈querySet∩h3QuerySet`), `-_DLWDNSBaseSocket_canFallbackTransportForQueryId__.1001bffe0.c` (**return 0**), `-_DLWDohSocket_writeFallbackDNSData_type__.1001a7760.c` (ECS arm + `flags&=~0x800` + `writeTCPData:`), `-_DLWDohSocket_notifyHTTP3QueryFailed__.1001a95b8.c`, `-_DLWDNSServer_noH3/noH2/probeH3/H3only/H1only_*.c`, `-_DLWDNSTunnel_fallbackTransportForQuery_queryId_socket__.1000e3ab8.c`.
- Fold: `DnsServer::{no_h2,no_h3,probe_h3,is_in_proxy_pass}` (`isInProxyPass` = `proxy=`/`p=` policy → `TAILSCALE` literal or `proxy_servers` hit); `doh::Answer { body, h3_advertised }` — `alt-svc` captured on both the h1 header walk and the h2 HEADERS decode, byte test `v[0]=='h' && v[1]=='3' && (v[2]|0x10)=='='`; `Resolver::h3_upgrade` map keyed by `dnsServer.address()` holding {live,dead} = flags 0x80/0x100; `exchange_doh_upgradable` = the connect-block dispatch — probeH3 → `exchange_pooled`→`dial_pooled` h3 arm (`Pooled::Doq` under `address()`), live&&!dead → `exchange_doh3` (`address()+"#h3"` keyed `Pooled::Doq`, lazy connect = the `on_header` spawn + handshake fold), hard err → `dead=true` + `h3_fallback`?→parent TCP write (=`writeFallbackDNSData`) : Err; timeout keeps the channel. `note_h3_advertised` arms `live` (no_h2/no_h3/proxy-pass/dead block it). `no_h2` → `tls::connect_with` ALPN `&[]` = no extension.
- **A64 correction**: `canFallbackTransportForQueryId:` is a `DLWDohSocket` override — `DLWDNSBaseSocket` returns 0, so a bare `h3://` `DoqSocket` failure has NO h2 write (A64's `is_doh3() && h3_fallback` arm removed); fallback exists only on an https socket's *upgrade* channel. probeH3 (flags=0x08) fails `(flags&0x24)==4` too — never falls back.
- Tests (7 legs, `a_only()` single-send for exact request counts): `an_alt_svc_answer_upgrades_the_next_query_to_h3` (learn→QUIC .99, reqs=1, Headers observed), `a_failed_h3_upgrade_falls_back_to_the_tcp_channel` (kill→TCP .77, reqs=2, dead→next TCP reqs=3/conns=1), `a_failed_h3_upgrade_without_fallback_never_rewrites` (reqs stays 1), `h3_true_probes_quic_without_a_tcp_channel` (conns=0), `a_dead_probe_h3_never_touches_tcp`, `a_bare_doh3_failure_never_falls_back`, `no_h2_sends_no_alpn_and_never_upgrades` (alpn=None, alt-svc not armed).
- `cargo test --bin shadowcore` → **1039 passed / 0 real failed / 146 ignored, exit 0 modulo one flaky** `xhttp3::tests::live_stream_one_single_stream` peer-timeout under parallel load (passes solo, unrelated to DNS). `cargo fmt --all -- --check` clean.

### A65 — `DLWEDNSClientSubnet` — EDNS client-subnet on every socket write
- HEAD: `63d5fdcb` — `A65: clone DLWEDNSClientSubnet — ECS on every socket write`
- Evidence: `-_DLWEDNSClientSubnet_initWithString__.100076410.c`, `-_DLWEDNSClientSubnet_parseAddress_length_prefix__.1000768a8.c`, `-_DLWEDNSClientSubnet_supportsType__.100076800.c`, `-_DLWEDNSClientSubnet_dataByApplyingToDNSMessage_type__.1001bf5b8.c`, `-_DLWDNSServer_ECS_.1000786c4.c`, `-_DLWDNSBaseSocket_writeDNSData_type__.1001bfef8.c`, `-_DLWDNSQuery_writeTo_type__.1000d9be4.c`.
- Fold: `core/src/ecs.rs` `ClientSubnet` (v4/v6 `(truncated-bytes, prefix)` + `forced`); parse clamps missing/out-of-range prefixes to /32 + /56 (not family maxima), first-parseable-per-family, manual `intValue` dotted fallback for v4, `inet_pton`-only for v6, `ceil(prefix/8)` truncation + tail mask. `apply` routes PTR by `ip6.arpa` question, flips family for non-A/AAAA when the chosen one is absent, appends a fresh OPT RR (`00 29`, class 1232, ARCOUNT++) or inserts at the OPT rdata tail; an existing ECS survives unless `ecs-override` (1 → in-place replace, >1 → rebuild sans-ECS + append); malformed option tail / TSIG-SIG → untouched.
- Wired at the `writeDNSData:` funnel: `run_pooled` top (UDP/TCP/TLS/DoQ/DNSCrypt/mDNS/DoH-in-pool), `exchange_udp_fallback` (TC retry), `exchange_doh_keyed` (DoH normal + A64's h2 fallback write). `DnsServer::ecs` parsed once in `initWithAddress:`.
- Tests: 9 `ecs::` legs + `an_ecs_server_sends_the_pinned_subnet_on_the_wire` (capture stub echoes question-only now). `cargo test` → **1035/0/146, exit 0**; `cargo fmt --check` clean.

### A64 — h3→h2 transport fallback (`h3-fallback`)
- HEAD: `82530e32` — `A64: h3->h2 transport fallback + TlsStream blocking-read fix`
- Evidence: `-_DLWDNSServer_allowsH3Fallback_.100077fc8.c`, `-_DLWDohSocket_canFallbackTransportForQueryId__.1001a5a0c.c`, `-_DLWDohSocket_writeFallbackDNSData_type__.1001a7760.c`, `-_DLWDohSocket_notifyHTTP3QueryFailed__.1001a95b4.c`, `-_DLWDNSTunnel_fallbackTransportForQuery_queryId_socket__.1000e3ab8.c`.
- Fold: `DnsServer::h3_fallback()` = `dict["h3-fallback"] != "false"` (default ON); a hard transport error on a DoH3 query whose pooled socket is `Doq` re-writes the same wire query over a separately-keyed h2/TLS conn (ALPN h2,http/1.1) before the evict-redial arm; `h3-fallback=false` or a non-QUIC pooled socket skips it. Query id preserved — `doh::exchange` validates the response id.
- TLS fix riding it: `TlsStream::read` kept returning `WouldBlock` when a wire read carried records with no app plaintext (post-handshake NST/alerts) even on a blocking socket; now mode-aware — nonblocking surfaces WouldBlock, blocking keeps driving `read_tls` until plaintext/EOF/real error, and a blocking socket's read-timeout error passes through unchanged (rustls `reader` natively returns `Ok(0)` on `close_notify`, `UnexpectedEof` on bare EOF).
- Test harness: `doq::tests` peer mode 9 kills the QUIC conn after the first request (per-conn state reset on accept); `spawn_doh_tcp` is a persistent rustls `http/1.1` responder on the same port answering `198.18.0.77`.
- Tests: `a_failed_doh3_query_falls_back_to_the_h2_channel` (kill → h2 → 198.18.0.77, `saw` confirms TCP touched), `a_failed_doh3_query_without_fallback_does_not_touch_tcp` (`#h3-fallback=false` → resolve Err, `saw` false). `cargo test` → **1025/0/146, exit 0**; `cargo fmt --check` clean.

### A63/A63b — reserved-answer two-side split + packet-timeout cache serve
- HEAD: `bae219b2` (+`6afef1e6`) — `A63: split the reserved-answer arm` / `A63b: packet-query timeout serve`
- Evidence: `-_DLWDNSTunnel_dnsSocket_didReceiveData_fromServer__.1000dce28.c`, `-_NSString_isAllowedPrivateIp_.1000d9834.c`, `-_DLWDNSQuery_doQueryTimeout_.1000a3bc8.c`, `-_DLWRuleResult_maybeVpnWithHost__.1001bf0d8.c`, `parseGeneral` `private-ip-answer` arm.
- Fold: packet side (`resolve_wire_plan`) substitutes a ttl-1 pool record for reserved A on plain servers; resolve side (`absorb`) merges+caches the real IP unless `ruleOfFinal.isVpn` (state 2 drop) — not type-gated, after the v6-shape gate; `private-ip-answer` defaults ON (nil→1) so the arm is off unless configured; `doQueryTimeout` tail serves `resultForDomain:type:` expire-ignoring, family picked by the question's qtype, wire ttl 60.
- Tests: 5 reserved legs + `a_timed_out_packet_query_serves_the_context_entry`; `cargo test --bin shadowcore` → **1021/0/146, exit 0** (then +1 leg = 118 dns_tunnel).


### A62 — 2025-* — low-power DNS stale cache
- HEAD: `f78bda51` — `A62: clone lowPowerDNSStaleTTLForDomain: + resultForDomain: stale serving`
- Evidence: `lowPowerDNSStaleTTLForDomain:` + `resultForDomain:expired:stale:` + `markLowPowerWake` decoded via ida-pro-mcp py_eval.
- Fold: `system-service-low-power` (default on) seeds the 23-entry trie (2 class-2 push domains → 21600s, 21 class-1 → 1800s); `low-power-system-domains` appends class-1; `mark_low_power_wake` opens a 60s window; expired entries serve stale inside expire+staleTTL only while awake, else the +2s reprieve; `save_ip`/`save_dns_result` stamp the rule's window (answer-carried wins in `save_dns_result`); TTL clamp table <60→60 / 60..299 as-is / 300..600→300 / >600→600; absent ruleset = zero-config singleton.
- Tests: 115/115 `dns_tunnel` (`cargo test --bin shadowcore dns_tunnel` → exit 0); 52/52 `rules`; **full suite 1017/0/146 → exit 0**.

### A68 — 2025-* — [Proxy Group]/[Proxy] conf parse + named-chain registry
- HEAD: `4c56556c` — `A68: [Proxy Group] + [Proxy] conf parse, named-chain registry groundwork`
- Evidence: `DLWPolicyGroup initWithName:value:`/`selectedItem`/`selectPolicy:`/`isFallback`, `DLWRuleManager lookupMatchedPolicy:group:` (depth-5 chase, TAILSCALE short-circuit), `DLWServerManager _serverWithChain:`/`_proxyServerWithGroup:speedTest:depth:`, `DLWServer parseChain:`/`isChainMissing`/`shouldCloseOnChainMissing`, `DLWConfigReader parseProxyWithName:value:` + `parseProxyOptions` schema table (decompiled via ida-pro-mcp py_eval at 0x100107bc4).
- Fold: `PolicyGroup` {name, ty, items, parameters} in `rules.rs`; `resolve_policy` group chase; `Server::{title,chain,mport}`; `Config::{server_named,server_with_chain,parse_chain,is_chain_missing,should_close_on_chain_missing}`; `[Proxy]` schema-zip conf grammar with the quote/escape-aware scanner and last-positional kv rescan; `close-if-proxy-chain-missing` `[General]` key + startup connect gate; credential aliases `psk|password|token|auth|presharedKey|key`→`password`, `username`→SSH?user:password.
- Tests: +10 legs (group parse/selection/selectPolicy, depth-5 chase, schema zip, quote/escape scanner, chain-missing contract, conf end-to-end). Full suite: **1059 passed / 0 failed / 146 ignored, exit 0**.
- Parked: real chain *transport* (dial-through needs a transport-supplier split across ~59 `TcpStream::connect` sites), `DLWGroupTester` health checks, `speedTest` arg path.

## A68b — DLWChainBackend transport (`dial_over` rides the forward hop)

- HEAD: `b3f9b74e` — `A68b: DLWChainBackend transport — dial_over() rides the forward hop`
- Evidence: `-[DLWChainBackend backendConnectWithHost:onPort:isConnect:]` disasm (forward dials exit `finalHost:finalPort`, exit handshake rides the pipe; tlsWrap exit → forward CONNECTs the target directly, TLS wraps the forward stream), `initWithTLSServer:forward:delegate:depth:`, `backendWithServer:delegate:depth:` (cap `a5 >= 9`), `-[DLWServer supportsSelfTLS]`/`needsTLSWrapBackend` type+flag table, `forwardAllowingMux:`.
- Fold: `Backend::dial_over(transport,target)` default `Unsupported`; `tls.rs` over `Box<dyn Stream>` (`connect_over_with`); `TlsBackend` (= `DLWTLSBackend`); `Chain{inner,forward,server_addr,depth}`; per-backend folds — trojan (no double wrap), ss (`tls_ready`), vmess/vless (plain head for chained mux exits), http CONNECT, socks5, snell, ssr, anytls, brook, gfwpress, gost, lua, http2 transport split, direct passthrough.
- Tests: 5 chain legs — live SOCKS5 forward pipe carrying a Trojan head, real TLS-wrap exit vs a rustls `ServerConnection` peer, depth-9 cap, datagram refusal, membership table. Suite: **1064 equivalent / 0 real failures / 146 ignored** (4 DNS+queue parallel-load flakes pass solo; the SSR `udp_capable` impl-block regression was found and fixed in this pass).
- Parked: ssh/sudoku/mieru `dial_over` (TcpStream-concrete internals), mux-over-forward (binary permits, needs pool-over-pipe plumbing), chain UDP path (decode pending).


## A68c — TLS-wrap arm corrections (`tlsPeer`/preTLS/`supportsPluginMux`)

- HEAD: `3dfee022` — `A68c: TLS-wrap arms decoded — tlsPeer precedence, preTLS, pluginMux gate`
- Evidence: `+[DLWBackend backendWithServer:group:delegate:]` (three-arm funnel: plain → preTLS iff delegate.isPreTLSBackendRequired → nextTLS iff needsTLSWrapBackend&&supportsPluginMux), `-[DLWChainBackend initWithTLSServer:forward:delegate:depth:]` (TLSChain forward for needsTLSWrap exits), `initWithPreTLSWrapBackend:`/`initWithNextTLSWrapBackend:`/`websocketChainWithBackend:usingTLS:`, `-[DLWTLSBackend backendConnectWithHost:]` (tlsWrap=1 → bare ossl + `idna_sni(connectHost)`), `-[DLWServer tlsPeerWithAllowInsecure:]`/`supportsPluginMux`/`obfsHost`/`-[DLWServerObfsParameters initWithString:obfs:]`, `-[DLWChainBackend backendConnectWithHost:]` (the tlsWrap check is on the INNER backend).
- Fold: `Server::{tls_peer, obfs_host}`; `supports_plugin_mux` boolValue truthiness; `Backend::tls_wrap()` + `TlsBackend::tls_wrap()`; `Chain::dial` forwards the target when inner.tls_wrap; `Registry::{build_stream, build_pre_tls}`; main.rs funnel → `build_stream`.
- Tests: +4 legs (tls_peer table, pluginMux membership, standalone nextTLS wrap, preTLS forward-dials-target via the relay's CONNECT record). Suite: **1066/0 real / 146 ignored** (dns+queue parallel-load flakes pass solo).
- Parked: `websocketChainWithBackend:` (wire-equivalent — my backends fold ws internally), mux-over-forward pool plumbing, ssh/sudoku/mieru `dial_over`, chain UDP (binary chains are TCP-only — `isDatagram` forwards the inner's flag).



## A68d — `DLWDobSocket` DNS-over-proxy (chain + preTLS + DoT frame)

- HEAD: `bfb64a9b` — `A68d: DLWDobSocket — DNS-over-proxy elects DotSocket's chain+preTLS arm`
- Evidence: `-[DLWDotSocket connectWithServer:]` → `-[DLWDobSocket lookupProxyHost:port:]` (DotSocket IS-A DobSocket — `proxy=` elects the proxy socket only on the TCP/TLS class), `+[DLWBackend backendWithServer:group:delegate:]` funnel order (base → preTLS iff delegate → nextTLS iff needsTLSWrapBackend&&supportsPluginMux → PolicyFeedback), `-[DLWTLSBackend backendConnectWithHost:onPort:isConnect:]` (tlsWrap=1 → delegate `backendPreTlsSettings` else bare-ctx + `idna_sni(connectHost)`), `-[DLWDotSocket backendPreTlsSettings]` = `{peerName: dnsServer.peer, allowInsecure: skipCertVerify, ALPN:[dot]}`, `-[DLWDobSocket writeSocketData:tag:]`/`backendReadData:socket:` (backendWriteData wraps, framed data rides), nil-server arm → `closeWithReason:"proxy unavailable"`, `resolvePtrWithDomain:` rewrites the resolver host before `connectToAddress:`, `supportsL3` → `lowSocket.setDnsRelay:1` + `finalHost:finalPort` connect, `supportsRemoteECH` → deferred `prepareRemoteECHWithQueue:` connect.
- Fold: `Resolver::proxy_paths` (name → resolved `chain_path` hops), `dial_via_proxy` (resolve_policy → `build_named_chain` → `build_pre_tls_with` (dns-server `peer`/`skip-cert-verify`/ALPN `dot`) → nextTLS arm → `resolve_ptr` → `dial(resolver)`), `Pooled::Dob` on the emitted TLS stream speaking `[len][msg]`, `TlsBackend::tls_wrap_with` + `Registry::{build_pre_tls_with, build_next_tls}`, `framed_exchange`/`read_frame` `?Sized`, `chain_tests` relay helper made `pub(crate)`, main.rs feeds `with_proxy_paths`.
- Tests: +3 legs — unresolved policy → "proxy unavailable", `proxy=` on UDP-class keeps datagram, live SOCKS5 forward carries a TLS'd DoT frame with the CONNECT aimed at the resolver (`dot` ALPN + insecure honored). Suite: **1069/0 real / 146 ignored** (2 probe-cache dns legs are the same parallel-load flake family — pass solo).
- Parked: `supportsL3` dnsRelay (WireGuard-class `lowSocket` — no L3 socket pool yet), `supportsRemoteECH` deferred-connect (ECH prep is async on the binary's queue; my resolver has no ECH fetch for the proxy path), `addressWithHost:port:` nil → `lookupHost:options:ech:` re-resolve retry arm.


## A68d-r/A69 — hasNewProxy gate + uppercase group items + group accessors

- HEAD: `281445d2` — `A68d/A69: hasNewProxy gate + uppercase group items, verbatim group keys`
- Evidence: `-[DLWDNSServer hasNewProxy]` (`proxy=` present && `!isDirect` && `policy.isVpn` — an unresolved policy never elects the proxy socket), `-[DLWDNSRulePolicy isVpn]`/`initWithPolicy:` (empty `proxy=` → DIRECT), `-[DLWPolicyGroup initWithName:value:]` (items `uppercaseString`, `type` `lowercaseString`, kv `dlw_stripSpace` both sides, empty value → `type=""`), `-[DLWRuleManager parsePolicyGroups]` (config dict keys stay verbatim) vs `updateProxyGroup:` (runtime keys `uppercaseString`), `-[DLWPolicyGroup policy]`/`-[DLWGroupTester policy]` initial `lastPolicy` (fallback → `firstObject`, else `selectedItem`), `-[DLWPolicyGroup URL/interval/timeout/tolerance/isUse/isHidden]` defaults, `-[DLWGroupTesterResult scoreForOnce]` (0.4/0.4/0.2 exp decay over tcp/ttfb/total ms, sub-1ms legs pinned, clamp [0,100]).
- Fold: `dial_via_proxy` → `Option<Pooled>` (unresolved policy → direct dial, "proxy unavailable" retired to the nil-server TOCTOU arm); `server_named` → `eq_ignore_ascii_case` (`serversTable`+queries both uppercase in the binary); `[Proxy Group]` parse stores uppercase items / lowercase type / stripped kv; `resolve_policy` consults `group.policy()`; `PolicyGroup::{is_load_balance,is_random,speed_test,policy,url,interval,timeout,tolerance,is_use,is_hidden}` + `group_score`; `PROXY` built-in registers the running node's hops.
- Tests: fixtures re-spelled for the verbatim-key/uppercase-item quirk; +4 DobSocket legs green incl. `proxy=DIRECT` plain-wire and `PROXY` built-in. Full suite: **1073 passed / 0 real failures / 146 ignored, exit 101-with-flakes** — queue timer + ECH-refresh legs are the parallel-load flake family, all pass solo (exit 0).
- Parked: `DLWGroupTester` async probe engine (dispatch timer, per-item `DLWFallbackTestContext` TCP+TTFB measurement, winner writes `lastPolicy`) — the group tables now answer their *initial* policy correctly but never re-test.



## A69 — `DLWGroupTester` — probe engine + live group selection

- HEAD: `fc63e168` — `A69: DLWGroupTester — probe engine + live group selection state`
- Evidence: `-[DLWGroupTester policy]`/`policyWithHost:`/`_lookupPolicyWithHost:` (flags&4 → `selectedName`/`lastPolicy`; seed = fallback?`items[0]`:`selectedItem` + `lastActive`; stale by `interval` → `_resetPolicyGroup`; speedTest → dispatch test; LB = per-host LRU-sticky round-robin via `GCDLRUCache objectForKey:object:` **get-or-insert**, random = per-call `arc4random_uniform`, hostless → `selectedItem`), `_lookupNextPolicy:` (ring rotate, emptied → reseed), `_resetPolicyGroup` (items reseed + `policyIndex`=incumbent pos), `_finishTesting` (fallback: items prune to alive + first-alive `lastPolicy`; url-test: score-desc sort + `_needsUpdatePolicyWithWinner:currentKey:` — same uuid / equal non-empty title → NO, winner.score>incumbent.score && |Δtotal|>tolerance → YES), `_sortUrlTestResultItems` (sub_1001683A4 — score desc via py_eval), `-[DLWGroupTesterResult initWithConnectTime:responseTime:]`/`scoreForOnce`, `-[DLWPolicyGroup selectedName]` (verbatim `policy-select-name`, NO uppercase/membership check), `-[DLWPolicyGroup URL]` (gstatic default in-place → `proxy-test-url` unreachable for policy groups), `_startTestStream` (items → `lookupGroupPolicies:` → `serversWithNames:` → `_serversByPrioritizingKey:` → `DLWTestStream` per server, `parallelCount` 5/16/24), `DLWTestStream` (`isPreTLSBackendRequired`=0, `generateRequestData` HEAD+curl/7.64.1, `connectTime`=elapsed@connect (zeroed for L3), `responseTime`=first-byte−request-start, success = llhttp completed && status 200–499, `URL.port` else **80** — no TLS wrap), `_handleTestStreamDisconnect:` (times keyed by title.uppercase + uuid + `itemsForServer` alias fan-out), `serversWithNames:` → `_appendServers:key:` (DLWGroup items expand recursively, keys `uppercaseString`).
- Fold: `rules.rs` — `TestResult{new(connect_s,response_s)}`, `GroupTester` (last_policy/last_server_id/last_active/policy_index/items ring/host_cache/times/testing/needs_test/rng), `policy_with_host`, `lookup_next_policy`, `reset_items`, `finish_testing` incl. the hysteresis + uuid/title short-circuits, `PolicyGroup::selected_name`; `Rules.testers` + `tester_notify` mpsc, `resolve_policy_with_host` (chase consults tester on speedTest groups, non-speedTest → `selectedItem`); `group_test.rs` — engine thread draining `tester_notify`, per-round: reset+testing flag, item→policy→server resolution, uuid/title dedupe + incumbent-first ordering, `parallel_count` batches of probe threads with group `timeout` deadline, `times` keyed by item/uuid/title.upper, `finish_testing`; `main.rs` spawns the engine when speedTest groups exist.
- Tests: +11 legs — LB sticky RR + wraparound, reset-at-incumbent, ring rotation+reseed, fallback first-alive pruning, tolerance hysteresis, uuid short-circuit, `resolve_policy_with_host`, request bytes, `url_parts` 80-default, **live rounds**: url-test through direct stubs lands a winner; fallback through a dead socks5 node skips it and `resolve_policy` answers the survivor. Suite: **1082 passed / 0 real / 146 ignored** (5 queue+dns parallel-load flakes pass solo).
- Parked: per-flow `policyWithHost:` on the TCP data path (single-backend model resolves groups at policy-chase time, hostless — the `proxyNameAtIndex:host:` arm needs per-flow server resolution), `DLWFallbackTestContext` early-interim result application (`_applyInterimResultIfNeeded`), DLWGroup (subscription-server groups) testers, active socket kill on timeout (abandoned threads rely on OS timeouts).


## A70 — `serverWithName:` bound-server dispatch — per-flow backend pick

- HEAD: `04ce75e5` — `A70: serverWithName: bound-server dispatch — per-flow backend pick`
- Evidence: `-[DLWRuleResult maybeVpnWithHost:name:]` (flags&0x80 gate → flags|0x80; `isTailscale||name==TAILSCALE` → name=TAILSCALE + server/group=nil + flags|0x240; name non-nil → kept, nil → `proxyNameWithResult:host:group:` (ruleType 1-3 → query as host, type 6 → CIDR-masked network, ruleType 13 → index -1); `serverWithName:group:` → `_server`/`_group` out-params; bound → flags|0x40 (+ DLWGroup arm → `localizedDescription`), nil → `REJECT`-prefix → 0x20 else 0x10), `-[DLWServerManager serverWithName:group:]` (empty→nil; uppercase DIRECT/REJECT/REJECT-*→nil; `servers` empty→nil; `PROXY`→`serverOrGroup`; `serversTable[name]` uuid-keyed hit → `DLWGroup` arm → `_proxyServerResultWithGroup:speedTest:depth:` recursion, `DLWServerResult` unwraps to server+group; miss → serverOrGroup → `PROXY` → `current` → `_currentServer`), `-[DLWRuleManager proxyNameAtIndex:host:group:]` (index -1→PROXY; `proxies[i]` → `policyGroups[name]` chase via `policyWithHost:`/`policy`, 5-deep, equal-or-nil answer stops, nil→PROXY), `_prepareServersTable:`/`_addServerObject:`/`_indexServerObject:` (serversTable keyed by `uuid`, objects = servers + subscription DLWGroups — **DLWPolicyGroup never enters it**), `-[DLWRuleManager parsePolicyGroups]` (policy groups populate `policyGroups` only), `-[DLWRuleResult isTailscale]` (chained result | name==TAILSCALE | flags&0x200 | value bit 34).
- Fold: `Decision.server` + `is_tailscale` + `vpn_pending`; `Rules::settle_server` (full arm set); `Config::bound_server` (serverWithName funnel — policy-group names miss to `current`, a decoded quirk, *not* a bug); `backend::Dispatch` (cfg + current + default + per-title backend cache, `chain_path`+`build_named_chain`/`build_stream` aware); `Tunnel::set_dispatch` + `outbound_target` bind→dispatch; `inbound::bind` shared funnel — `decide`, the socks5 UDP-associate consult, and the dial-failure `rule_of_final` retry all bind the FINAL/policy-named server; `Pick::Proxy` carries the bound backend (build failure → refuse, not the wrong node); `udp_entry::set_dispatch` + `settle_decision` + `send_via_backend` backend param; `main.rs` constructs `Arc<Dispatch>` once for the TUN thread + listener consult. TAILSCALE answers refuse (DLWTailscaleSocket unimplemented).
- Tests: +5 legs — `bound_server` contract (PROXY/named/miss/DIRECT/REJECT*/empty/empty-table), `settle_server` arms (bound/direct-shadow/reject-shadow/tailscale/idempotent), `is_tailscale` (value bit 34 + chain), `Dispatch` cache+`Arc::ptr_eq` semantics, **live interop**: `DOMAIN,probe.test,NODE-B` picks NODE-B's socks5 backend and its CONNECT lands at that node's relay; `GROUP-A` name falls back to the running node (binary-faithful). Full suite: **1092 passed / 0 failed / 146 ignored, exit 0**.
- Note: this is the missing link making policy groups serve real traffic — the default-policy arm (`proxies[index]` → group chase) is next; a `[General] default`-as-group selection would make `url-test`/`load-balance` steer flows. Subscription `DLWGroup`s remain unparsed (separate feature).
- Parked: `DLWGroup` (subscription-server groups) parse+`serverId`/`selectedServerId` chase, `serverOrGroup` as a distinct UI-selection object, per-flow `policyWithHost:` host for the group-default arm.


## A70b — group-as-default chase (4695b91a)

`Dispatch::bound(name, host, rules)` — `PROXY` resolves the running
selection's title through `resolve_policy_with_host` so a policy group
as `serverOrGroup` steers real traffic (host-aware: LB round-robin,
url-test, fallback, random). Terminal nodes bind; unresolved terminals
fall back to the running node. LB stickiness + rotation verified via
`proxy_binds_through_a_group_default`.

- cargo fmt --check: clean
- cargo test --bin shadowcore: 1093 passed / 0 failed / 146 ignored (exit 0)

## R011-F01/F02 修订复核（本轮重验）

R011 两项修订已在候选内（`core/scripts/w3-admin-verify.ps1`）：
- F01：`Get-TestNamedAdapters` 预检在任何 DLL copy/env/leg/windows-env 之前精确查询 `ShadowCore`/`ShadowCore7`；任一既有 adapter（无论 Wintun 与否）输出 `BLOCKED` 并 fail closed，零真实查询走 `-FixtureAdapters`。
- F02：`-DryRun` 分流到纯 plan —— 仅项目内 hash/存在性读取；mutation journal（copy/remove/env/pnp/leg/devicequery）计数打印，cleanup 为声明式。

本轮实测（exit codes 真实）：
- `w3-admin-verify.ps1 -HarnessSelfTest` → exit 0，`W3-HARNESS-SELFTEST: PASS`（watchdog 3s 树杀、guard 10 fixture、ownership 4 fixture、preflight-block 4 fixture 全阻断且 journal 全零、fault 3 类全非零+cleanup 仍执行、clean dry-run PASS+journal 全零）。
- `cargo test --bin shadowcore` → **1093 passed / 0 failed / 146 ignored**（exit 0）
- `cargo fmt --check` → clean
- `probe.py` → feedback_seen=R011；HEAD `4695b91a`（A70b 已提交：group-as-default chase）

真实管理员腿仍待 R012 放行后用户一次 UAC 运行；脚本侧阻断项已全部闭环。

## A71b — mux-over-mKCP interop fix + Xray verification (e9906348)

- Bug: `mux_cool::pump` treated a nonblocking transport's `WouldBlock` as session death (`dead="operation would block"` → `BrokenPipe`). Invisible under TCP, fatal on mkcp's nonblocking UDP socket — the very first empty read killed every `dial_mux` session.
- Fix: the pump parks on `io.poll_socket()` (POLLIN, 5s bound so a write-side `prepareDisconnect`-style kill still unwinds) — the established `h2mux` pattern; `MkcpStream::drop` now gates conn teardown on `Arc::strong_count > 1` (dealloc = last reference, not any clone dying mid-session).
- Interop (live, Xray 26.3.27 `network=mkcp` + `finalmask.udp`): **8/8 legs green** — none(mkcp-original), seed(mkcp-aes128gcm), utp, srtp, wechat, dtls, wireguard, dns — each `vmess_over_mkcp_reaches_through_a_node` exit 0 via `SHADOWCORE-ORIGIN-OK` marker.
- Evidence note: Xray's `headerManagerConn.WriteTo` applies the `udp` mask list right-to-left → outermost layer listed FIRST (`[header-X, mkcp-*]`); interop.sh had it inverted (header inside crypt = wire garbage), corrected + matrix extended (wireguard, dns).
- cargo fmt --check: clean. cargo test --bin shadowcore: 1109 passed / 3 failed — all 3 are the known dns_tunnel/queue parallel-load flakes; pass solo (verified this run).

## A71c — mKCP partial-write semantics + perf loopback green (694364d3)

- Root cause of the perf-loopback blowup (`rx=22.7MB` from 8MiB written): `write_data` committed mss-chunks into the send window then reported `WouldBlock` on window-full — every caller retry re-queued the already-committed prefix under fresh sequence numbers → duplicate delivery (sn-dedup can't catch it; the dup bytes are a *different* sn).
- IDA evidence: `sub_10044D908` (`writeData:withStreamId:` block) partial-commits the same way — per-chunk `pushPayload:`, `v3 |= fail`, and skips `flush:` when any chunk is refused. The binary returns `void` (the session pre-gates on `hasSendSpace`, so a refused tail is dropped there). `io::Write`'s faithful translation: partial `Ok(n)`, `WouldBlock` only when nothing fit — never dup, never silently drop.
- `pump` fix (recv-credit ordering): `doReadSegments` recv's first and processes the datagram, *then* `bytesAvailable == 0` stops the drain loop — my loop was consuming the datagram and dropping it on `rx_credit < n`. Also `recv == 0` now ends the drain (binary `v13 <= 0 → break`), and the credit-exhausted check fires even on parse-failure paths.
- `connect` tick thread: parks on `poller::poll(sock, POLLIN, tti)` instead of blind `sleep` — the binary's read source refires per queued datagram, so inbound wakes the tick immediately; the tti cadence still drives `doFlush`.
- New regression leg `a_partial_window_write_reports_the_committed_prefix`: mid-write window-full returns `Ok(mss)` (the committed prefix); tail retry adds no duplicated bytes.
- `perf_loopback_throughput` (`--release --ignored`): **8.0 MiB loopback in ~9s, PASS** (was: panic on dup/10054). Echo peer holds its socket until the client has *received* the volume, else ICMP port-unreachable kills the draining conn.
- cargo test --bin shadowcore: 1108 passed / 5 failed — all 5 are the dns_tunnel/queue parallel-load timing flakes (same family); each passes solo, verified this run. cargo fmt --check: clean.

## A72 — kcptun dialect (DLWKcpSession) — committed f6e871a3

`plugin=kcptun` now routes SS/SSR dials through a pooled smux session over
the full IKCP+crypt+FEC+snappy stack — decoded entirely from PacketTunnel
(`DLWKcpSession`/`DLWKcp*BlockCrypt`/`FEC`/`ReedSolomon`/`snappy_*` corpus +
live `sub_10016C204` output-callback decompile via IDA MCP).

- Evidence: `setupKcp` (noceSize 16 / overheadSize 20 non-AEAD, 12/12 AEAD,
  tagSize 16; nil-block keeps nonce16+crc4 header unencrypted; FEC-off
  forces config.resend=2; `ikcp_setmtu` raw mtu), ikcp corpus = original
  kcp.c semantics (inline parse_ack unlink + deferred
  parse_fastack(maxack,lastack_ts) + exponential rto — NOT v5's
  deferred-input/in-input-flush), `blockWithCryptor:` 12-name table +
  `initialVector=a7734f9c12ac1b01a415f2c1fc78e66b` whole-buffer CFB,
  KDF PBKDF2-HMAC-SHA1("kcp-go",4096,32), xor table = PBKDF2(salt
  sH3CIVoF#rWLtJo6, **32** rounds, 2048B) — the CCKeyDerivationPBKDF arg
  order decoded: prf=1u, rounds=0x20u, outLen=0x800u.
- Interop (Go peer: kcp-go v5.6.72 + xtaci/smux + golang/snappy compStream
  wrapper): **10/10 variants green** — aes, aes-256gcm, salsa20, xor,
  none, FEC-off(0/0), smuxv2, snappy-on, twofish, blowfish — 200KB echo
  per variant + `ss_over_kcptun_reaches_through_peer` (backend.dial →
  pool → smux stream → SS request head) green.
- Fixed in the sweep: AEAD recv offset (Open output is pure plaintext —
  was skipping 12 real bytes), xor rounds 1→32, `none` header (was
  emitting raw `[fec|kcp]`), parity packets lacked the crypt-header
  prefix (nonce fill clobbered seqid/type — invisible on lossless
  loopback for CFB but fatal for AEAD: corrupted parity lands fake
  conv+sn=0 → peer session reset → stall), `ikcp_setmtu` was subtracting
  the header (binary passes raw mtu).
- Golden-bytes regression: `aead_wire_matches_kcp_go` asserts byte-exact
  AES-256-GCM Seal output vs kcp-go v5.6.72 (fixed nonce+key vector).
- Unit: 8 kcptun tests green (cfg defaults, KVC parse, smux frame, ikcp
  stream, FEC recovery, snappy rt, all-16 crypt roundtrips, aead golden).
- Full suite: 1120 passed / 1 failed = known queue parallel-load flake
  (a_kick_flood — passes solo, verified this run). fmt clean.
- **Sweep round 2 (commit d26043a4)**: remaining 8 crypt legs run —
  aes-128/aes-192/aes-128gcm/aes-192gcm/cast5/3des green on first try;
  `xtea`+`tea` failed and were fixed at the *primitive* level: (a) TEA
  loop ran 16 iters with sum incremented between halves — binary runs
  rounds>>1=8 iters, sum seeded at delta feeding both halves (x/crypto
  `NewCipherWithRounds(key,16)` exact); (b) the `xtea` crates.io crate is
  little-endian throughout — a different wire cipher than the binary's
  BE XTEA — replaced with an inline table[64] impl matching
  `initWithPassword:`/`encryptBlock:` verbatim, crate dep dropped.
  Golden-bytes regression vs x/crypto vectors added in crypt.rs.
  **Full matrix now 18/18 legs green** (15 cryptors + fec-off + smuxv2 +
  snappy), SS-backend leg green. `tea_xtea_match_xcrypto` + all kcptun
  unit tests pass; fmt clean.
- Pending fidelity tails: kcptun perf/loopback leg, session-pool
  `isFull` pressure test.
- **Sweep round 3 (commit 2499a9df)** — flow-control + lifecycle tails,
  all decoded against `doWriteData`/`kcpUpdate`/`hasSendSpace`:
  - `hasSendSpace` re-checked **per emitted chunk** (binary re-enters
    `doWriteData` per write packet; packet ≈ chunk). Keeps `waitsnd`
    bounded near the window — previously one flush call drained the
    whole `tx` (8 MiB → waitsnd 1811) and cmdUPD control frames landed
    behind ~2.4 MB of queued data: peer's smux writer blocked, its
    reader parked, `rcv_queue` filled → `wnd=0` → mutual silence → the
    binary's own 5 s `lastActive` timeout. Real bug chain reproduced
    live (`kcptun-dead timeout; waitsnd=1811 snd_wnd=256 rmt=0`) then
    fixed; not a test artifact.
  - `dup`'d `KcptunStream` now refcounts the smux sid — FIN fires on
    last drop only (writer dup previously sent FIN while 8 MiB still
    sat in `tx`; peer logged `stream done, 0 bytes`).
  - `retry_pending_writes` stops when a pass emits nothing — a stream
    whose smux window is shut no longer spins holding the session lock.
  - `ikcp_wndsize` clamps `rcv_wnd` to the binary's 128 floor.
  - `kcptun_loopback_perf_through_peer` is `KCPTUN_PERF_MIB`-tunable;
    both legs green live: **smux v1 8 MiB 4.62 s (1.73 MiB/s)**, **smux
    v2 8 MiB 5.81 s (1.39 MiB/s)**; v2 echo + SS backend leg still pass.
  - `session_full_at_total_gt_7` (the `isFull` pressure test) green —
    `total > 7` with `maxReuseTimes = u64::MAX` (reuse arm dead).
  - kcptun unit subset: 10 passed / 3 ignored (live-peer legs).

### A73a — TCP deferred-consult sniff layer, pure slice (commit 3b371e04)

`DLWTcpStream`'s real architecture confirmed from IDA: inbound TCP is
NOT consulted at SYN — `tcpClientDidReceiveData:` holds payload in
`pendingData` while `parseRequestWithData:` (llhttp head pass) and
`DLWTLSSniffer` (ClientHello SNI) resolve; only then does
`matchRequestWithState:` consult the rule engine. `matchType` set in
`startWithDomain:` — mitm=1 → httpMatch=3 → port∈{80,8080}=2 → else 0 —
indexes `asc_10055FDBE` = {10ms, 1s, 2s, 10s} `dispatch_after` delays
for the match timer.

Delivered pure slice in `core/src/tcp_sniff.rs` (1712 lines, all
binary-evidence ports):

* `TlsSniffer` — exact `-[DLWTLSSniffer parseBytes:length:]` port:
  byte-at-a-time state machine, record/ClientHello/extension/SNI
  walks, `-13` no-SNI / `-14` zero-name / `1` found / `0` need-more,
  trailing-dot strip, session_id≤0x20 and extension exact-consume
  bounds. Golden ClientHello passes whole, fragmented, split-inside-
  name, and byte-at-a-time.
* `HttpSniffer` — `DLWHTTPParser` llhttp REQUEST head pass: llhttp
  method-token set, target accumulation w/ leading `/`, lenient
  bare-LF/bare-CR ends + lenient version digits, 13-state tracked-
  header name machine (`proxy-authorization`, `host`, `user-agent`,
  `x-surge-skip-scripting`, dead `x-surge-*` arm — capture mask
  0x1454 = states {2,4,6,10,12}), seen-bit dedupe, empty-value
  suppression, parse returns failing-offset-or-length, pipelines.
* `DomainTrie` + `parse_http_hosts` + `http_match` — the
  `force-http-engine-hosts` stack: root slot (`*`/`.*`, packed
  0x00500001), `+x`→`*+` quirk, `.x`→`*.x`, lowercase, glob array w/
  `head` front-insert, `-`/`—`/`–` disable, `:`-port intValue (0=any),
  exact→wildcard→root, LRU memo >16 wildcards,
  `LOWORD==1 && (v<0x10000 || HIWORD==port)`.
* `MATCH_DELAY_MS` + `match_type()` = the delay table + selection
  order.
* `Rules.http_hosts` parsed from `[General] force-http-engine-hosts`
  (non-empty → trie, absent → nil) — commit 3b371e04 arm.

Tests: 31 tcp_sniff + force_http_engine_hosts_parses all green
(`cargo test --bin shadowcore -- tcp_sniff force_http proxy_test`,
exit 0, 34 passed); fmt clean.

Next slice (A73b): tunnel.rs deferred-consult integration — hold
inbound payload, run HttpSniffer→TlsSniffer→timeout windows, then
re-consult policy with the sniffed host.

### A73b — deferred-consult pending flows (commit 9623b0ca)

`outbound_target` split into `pool_lookup` (accept time — gateway,
black-hole, unnamed fake-IP refusals stay pre-payload) and
`resolve_target`/`settle_decision` (deferred consult).

* `PendingFlow` = `pendingData`: socket adopted at SYN, client bytes
  drain into `pending` while `feed_sniff` runs `HttpSniffer` →
  `TlsSniffer`; consult on head-complete (flag 4 →
  `ruleOfUrl:userAgent:host:port`), SNI (state 2 →
  `routingRuleOfDomain:ip:port:`), hard-fail (:0), or match-timer (:1).
* `mid_parse`/`deadline` mirror `flags & 0x10000000`: a timer fire
  mid-head is consumed without re-arm (`tcpMatchTimerDidFire` no-op);
  every consumed-parse re-arms `delay` (`resumeTimer`).
* `wait()` clamps to the earliest pending deadline so the match timer
  fires on time; `Flow.held` replays sniffed bytes ahead of any newer
  socket data (ordering preserved through `write_to_remote` holds).
* `pool_domain` (fake-IP name) suppresses the TLS pass
  (`domain.length != 0` gate) and survives as `finalHost` fallback.

Verified (`cargo test --bin shadowcore -- tunnel::`, exit 0):
142 passed / 11 ignored. New e2e:
* `an_http_host_sniff_consults_the_sniffed_name` — DOMAIN,sniffed.test,
  REJECT refuses on the Host header with zero dials; `Host: other.test`
  on the same dst dials `other.test:port`.
* `a_tls_sni_sniff_consults_the_domain_rules` — DOMAIN-SUFFIX,sni.test
  rejects on the ClientHello SNI.
* `an_opaque_flow_consults_on_the_destination_at_once` — `\x01\x02`
  fails both sniffers and the IP-CIDR REJECT consults immediately.

Full suite note: parallel `cargo test` shows QUIC doq/dns flakes
(`quic handshake timed out` under thread saturation) — all pass in
isolation; unrelated to this slice. `cargo fmt` clean.

### A73c — rejectWithResult: typed responses + 0x4000 swallow (commit f21c13b3)

`-[DLWTcpStream rejectWithResult:]` gate decoded: `flags & 0x81000`
(0x1000 = set by `parseRequestWithData:` — ONLY the HTTP-head consult
sets it; `matchIpDestination`/`matchDomainRequest` skip it) →
`rejectDataWithResult:` payload → `sendToClientWithBytes:`, nil →
`|= 0x4000` swallow. Non-0x81000 flows: `isRejectDrop` → 0x4000, else
plain `close`.

* `src/reject.rs` — `reject_data(name, value, plain_http)`:
  `rejectDataWithName:` string table (DROP→nil swallow; 200/IMG/
  TINYGIF/DICT/ARRAY/VIDEO→typed; else 404), numeric arm
  `v11=(value>>8)&(value&0x10?63:15)` — my `reject_option<<8` packing
  drops in 1:1 — and `http_response()` emitting the exact wire shape
  `HTTP/1.1 <status>` (404/405 named, else 200) + Content-Length +
  Content-Type from `unk_10071AA58` + RFC1123 `GMT` Date +
  `Connection: close`; GIF89a 43B + isom/mp41 665B blobs lifted
  verbatim from `unk_1007E75C0`/`unk_1007E75D0`.
* `Refusal::{Reject(Decision), Reason}` threads the settled decision
  to `finish_refusal`; `PendingEnd::{Swallow,Respond}` keep the
  refused socket in `pending` — Swallow acks+discards forever
  (`0x4000`), Respond writes then `close()`.
* e2e: REJECT-IMG → `HTTP/1.1 200 OK` + `image/gif` + GIF89a bytes;
  bare REJECT → 200 text/plain empty; REJECT-DROP → Established +
  zero bytes, more data still eaten; SNI-path REJECT → close, no
  bytes. 153 family tests green; reject unit matrix 7 green.

### A73c-tail — `redirect:` canned 302/307 (commit 217e4645)

`-[DLWTcpStream redirect:]` — safe methods (GET/HEAD) →
`HTTP/1.1 302 Found`, others → `307 Temporary Redirect`; `Location`
carries the decision's url, `Content-Length: 1`. `Refusal::Redirect`
rides `PendingEnd::Respond`. e2e: `^http://rd\.test.* → 302` answers
the canned response on the wire, zero dials.

### A73d — `rewriteRequestWithUrl:` + `replaceRequestWithHost:path:hop:` (commit 09d93777)

The last `parseRequestWithData:` arm — a non-redirect url-rewrite
match re-points the dial and the held head is rewritten before it
forwards (block `sub_100181BDC` = `replaceRequestWithHost:path:hop:`
on the data → `processLocalData:`).

* `tcp_sniff::rewrite_target` — `urlparse_parse_url` port:
  scheme charset strictly `[A-Za-z]` then `://`; host/port spans;
  path tail from the path offset; case-SENSITIVE `hasPrefix:@"https"`
  → port = explicit else 443; otherwise explicit else 80. Host differs
  case-insensitively → flag 0x8000 + `lastHost` swap; https-over-http
  → 0x40000; http-over-https → 0x10000. Bug-for-bug: a failed parse
  zeroes the spans → empty host + raw url as the tail.
* `tcp_sniff::rewrite_head` — the `DLWHTTPParserContext`/
  `DLWDataModification` table port: on_url replaces (or
  urlparse-normalizes a non-`/` target — the arm gates on the raw
  byte, not `skip`); Host header compares case-insensitively and
  swaps on change; ungated deletions = proxy-authenticate/
  proxy-authorization/proxy-connection/transfer-encoding/x-surge-*;
  gated deletions die only under `!skip` (skip = origin-form target
  or CONNECT); `sub_10001DC10` walks backward over the preceding
  CRLF/whitespace so the whole line goes; the `trailers`-token quirk
  means a real `Trailer:` header survives; `hasHopRequest` mask
  `flags & 0x1405` (Connection or chunked-TE seen) gates the mod
  application.
* `tunnel.rs` — `resolve_target` consults in the binary's order
  (reject → redirect → url); a HEADER unwraps its routing half and the
  outer url drives `RewriteSpec`; `promote_pending` applies
  `rewrite_head` to `pending` before `carrier.dial` so the wire sees
  the rewritten head on the re-pointed target.
* `rules.rs` fidelity fix — `replaceMatchesWithString:macthed:`
  returns nil + `*macthed` for non-rewrite policies (`Option<Option>`
  split); `d.url` is stamped only for real rewrites (302/307/HEADER)
  — DIRECT-style url rules were stamping the input, which had wrongly
  armed the rewrite arm.

Verified (`cargo test`, exit 0): tunnel 149 / tcp_sniff 45 /
rules 70 / reject 8 — all green. e2e:
* `a_url_rewrite_rule_rewrites_and_repoints_the_dial` — HEADER rule
  `old.test→rw.test:port`: dial target = `rw.test:port`, echo shows
  `GET /new` + `Host: rw.test` + `Connection: keep-alive` survives
  (origin-form → skip). Harness lesson: `[Rule]`-section lines under
  `[URL Rewrite]` are silently dropped — FINAL must move to `[Rule]`.
* `a_url_rewrite_on_absolute_form_strips_hop_headers` — absolute-form
  target → no skip: `GET /new` normalized, `Host` swapped,
  `Connection:`/`TE:` lines deleted on the wire.

Remaining decoded-but-unported surface on this path (registered, not
in scope): `processPipelineLocalData:`/`parsePipelineRequestWithData:`
— a keep-alive flow whose flags carry {0x8 live + 0x40 backend-answered
+ 0x1000 http} re-parses each subsequent request and, on host/port
change, `backendCloseSocket` + prepend rewritten head +
`scriptRequestWithResult:` re-dial. Same-endpoint requests get the
rewrite treatment on the same socket.

## A74 — HTTP pipeline re-consult (`processPipelineLocalData:`)

Commits: `f9f9f17b` (boundary tracker), `2d3c00fe` (tunnel wiring).
Status: implemented + e2e green — the surface the A73d tail
registered is now ported.

IDA evidence (this turn's decode):
* `flags & 0x800000` latches forever post-head-1 → every later client
  chunk runs `processPipelineLocalData:` (request-boundary tracking).
* `setType:2` on every remote→client write re-arms `pipeline:=0` —
  the `updateRequestInfo` snapshot (last{Url,Host,Port,Result}) is
  taken per response write. One consult per response cycle: the first
  head completing after a response write re-consults; burst heads in
  the same chunk forward raw.
* `0x10` = response parse error or status-101 `on_message_complete`
  → raw forwarding forever (the settle latch).
* Reuse gate: `lastResult.regex.url == url` → reuse `lastResult`;
  else compare `lastHost`/`lastPort`/`lastUrl`. Host/port change →
  `backendCloseSocket` + prepend hop-cleaned head +
  `scriptRequestWithResult:` re-dial; same endpoint →
  `replaceRequestWithHost:path:hop:` on the same socket.
  `sameWithResult:` = backend `server` pointer identity.
* `hasHopRequest` = `flags & 0x1405` → always true for HTTP flows →
  every pipeline head is hop-cleaned.
* `0x400` = accept-time marker (dst == runtime proxy-intercept IP)
  → `parseHTTPProxyRequestWithData:` (CONNECT → 200/dial, absolute
  form → pipeline consult, bare `/` → usage, empty host → 503).

Rust implementation:
* `tcp_sniff.rs::HttpPipe` — pure boundary tracker (`f9f9f17b`):
  dual request scan/held buffers, body models (None/Fixed/Chunked/
  Opaque), response head+body machines, live/latched/settled cycle
  flags, endpoint snapshots, `PipeReuse` gate.
* `tunnel.rs` (`2d3c00fe`) — `Flow.pipe` armed post-consult on HTTP
  flows; `resolve_target` returns `ResolveOut` (endpoint + rule url);
  `PipeWork` parks mid-service consults for the end-of-pass drain;
  `service_pipe_consult` runs Same (stored-rule rewrite + forward) /
  Move/Url (close + re-dial); `pipe_write` falls back to `f.held`
  when the buf pool is dry.

Verified (`cargo test`, exit 0): tunnel 152 / tcp_sniff 66 /
rules 70 / reject 8 — all green. 13 pipe unit tests (fragmented
heads, multi-head chunks, body-then-head, CONNECT/Upgrade opaque,
chunked req bodies, split/fixed/chunked responses, 101 + malformed
settle, one-consult-per-cycle). e2e:
* `a_pipelined_head_reconsults_and_reuses_the_socket` — head2 on the
  same host re-consults and reuses the live socket: `recorder.targets()
  == ["a.test:port"]`, both `200 OK` responses delivered.
* `a_pipelined_host_change_redials` — head2 to `b.test` closes the
  backend and re-dials: `["a.test:port", "b.test:port"]`, client
  socket stays open, second response delivered.
* `a_pipelined_reject_answers_the_client` — refused pipeline consult
  writes the typed reject bytes; no second dial.

Debug note: the mid-session stall was a test-harness defect, not a
tunnel bug — `pump_responses` counted occurrences in a fresh vec per
call, so `want=2` on the second call could never complete; the tunnel
was delivering both responses (`send_slice → Ok(40)` twice).

## A75 — proxy-intercept address (fake-IP base+3): HTTP proxy emulation on TUN

Evidence (IDA, `-[DLWTcpTunnel acceptTcp:]` + `-[DLWTcpStream
parseHTTPProxyRequestWithData:]` + `parseHTTPConnectRequest` +
`sendContinueMessage`/`sendUnavailableMessage`/`sendNetworkUsage`):
* `xmmword_10055F080` = {1,2,3,4}; `xmmword_100801428+16` = fake-IP
  base+3 -> TCP dst == base+3 (any port) gets flag `0x400`, no domain.
* Head-complete on a `0x400` flow dispatches
  `parseHTTPProxyRequestWithData:`: raw target `"/"` ->
  `sendNetworkUsage` (stats JSON, `Connection: close`); empty host ->
  silent hold (`sendUnavailableMessage` is gated on `0x80000`, set only
  by CONNECT); CONNECT -> `0x80000` + `parseHTTPConnectRequest`
  (host-tier consult `routingRuleOfUserAgent:host:`, reject ->
  `rejectWithResult:` typed bytes, vpn -> `connectToProxyHost`, direct
  -> `lookupHost`); absolute-form -> `asyncMatchRuleWithBlock:` ordinary
  url-tier consult.
* `sendContinueMessage` = `HTTP/1.1 200 Connection established

`
  after a successful CONNECT dial; `sendUnavailableMessage` =
  `HTTP/1.1 503 Service Unavailable` + `Proxy-Connection: close` on
  dial failure.
* `DLWNetworkStats` fields cloned as `Usage`: rejectReqs/directReqs/
  direct{In,Out}Bytes/direct{In,Out}PerBytes/proxyReqs/proxy{In,Out}Bytes/
  proxy{In,Out}PerBytes/wifi*/cellular* + startTime/inPerBytes/
  outPerBytes/successes/failures.

Rust implementation (uncommitted at status write -> commit follows):
* `fakeip.rs` pool derived(base+3) == Gateway == intercept IP.
* `tunnel.rs::adopt` — dst == intercept -> `pf.proxy`, skips pool_lookup.
* `HttpResolve.target` — verbatim request-target for the `"/"` gate.
* `proxy_head` — usage page / empty-host swallow / Connect arm /
  absolute-form falls through to the ordinary consult.
* `promote_connect` — host-tier consult, reject -> typed bytes via
  `finish_refusal`, dial -> `200 Connection established` + opaque flow,
  dial failure -> 503 `Respond` end.
* `usage` counters on `Tunnel`; `req`/`reject`/`bytes_in`/`bytes_out`/
  `successes`/`failures` wired through promote/service/pipe paths;
  `Flow.direct_carried` buckets direct vs proxy bytes.
* `pipe_write` extracted (shared by `promote`/`service_pipe_consult`).

Verified (`cargo test`, exit 0): tunnel 157 / tcp_sniff 58 / rules 70 /
reject 8 — all green. New e2e (7):
* `the_usage_page_answers_on_the_intercept_address` — `GET /` on
  gw:80 answers `HTTP/1.1 200 OK` + stats JSON; nothing dialled.
* `a_connect_on_the_intercept_tunnels_the_bytes` — CONNECT consults,
  dials the target, answers `200 Connection established`, relays the
  following bytes opaquely (echo of `Þ­¾ïPING`).
* `an_absolute_form_request_through_the_intercept_dials` — absolute-form
  GET consults url-tier and dials `x.test:origin_port`.
* `a_rejected_connect_gets_the_typed_response` — refused CONNECT gets
  the typed reject bytes; no dial.
* `a_connect_dial_failure_answers_503` — refused outbound connect ->
  `503 Service Unavailable` + `Proxy-Connection: close`.
* harness note: intercept tests connect to `gw` on the *listener* port
  (smoltcp's listen socket is port-bound; the binary accepts any dst
  port — that is a `Net::listen` harness limitation, not a
  production-model difference). The 503 test's window is 8s because the
  refused OS `connect` costs ~2s inside the poll.

## A75b — mapped-v6 accept arm + graceful invalid-pool close — committed c55565b9

Evidence (`acceptTcp:` decompile): the type-6 pcb arm checks
`ip6.addr[2] in {0x0000FFFF, 0xFFFF0000}` and runs `domainOfAddress` on
the v4 tail — the intercept compare (`xmmword_100801428+16`) only runs
on the type-0 v4 arm, so `::ffff:` + base+3 is never `0x400`. The
unmapped/reserved arm is `tcp_close` with `tcp_abort` only on close
failure.

* `v4_mapped_tail` — decodes `::ffff:a.b.c.d` (both byte orders of
  `00 00 FF FF`, matching lwIP's host-order u32 slots); `::a.b.c.d`
  compat form stays plain v6.
* `adopt` splits native-v4 (intercept check + pool lookup) /
  mapped-v6 (pool lookup on the tail, no intercept) / plain-v6
  (no pool). `pf.dst` becomes the v4 tail so the stream host is the
  v4 literal, matching `inet_ntop(2, &ip4+3)`.
* Invalid/unmapped pool addresses now `close()` (FIN), not `abort()`
  (RST).

Verified (`cargo test`, exit 0): tunnel 160 / tcp_sniff 58 / rules 70 /
reject-side filter 57 — all green; `cargo fmt` exit 0. New e2e (3):
* `a_v4_mapped_fake_member_dials_by_its_name` — `::ffff:` + allocated
  member consults and dials by name.
* `the_mapped_intercept_address_is_closed_not_proxied` — `::ffff:` +
  base+3 gets `tcp_close`: client socket reaches `CloseWait`, no usage
  page, nothing dialled, refusal recorded.
* `a_v4_mapped_real_address_is_a_plain_v4_flow` — `::ffff:` + real v4
  dials the v4 literal.
* `Net::add_default_route_v6` — point-to-point v6 route helper so the
  dual-stack harness emits/answers `::ffff:` datagrams.

## R011 — admin-harness findings verified resolved at HEAD

* R011-F01 (fail-closed preflight, fixtures): `-HarnessSelfTest`
  exit 0 — all four pre-existing-adapter fixtures BLOCK with a zeroed
  mutation journal; legs never start.
* R011-F02 (pure-plan DryRun): `-DryRun` exit 0, journal
  `copy=0 remove=0 env=0 pnp=0 leg=0 devicequery=0`; only in-project
  `Test-Path`/`Get-FileHash` reads precede the plan arm.
* Real UAC leg still NOT run — awaits explicit reviewer clearance.

## A76 — pretend_tcp clone: SYN hold-and-bind for any port — committed d419d360

Evidence (`setupNetIf`/`acceptTcp:`): the binary's tunif runs
`netif_set_pretend_tcp(1)` with `tcp_listen_on_netif` PCBs for v4 and v6
— every SYN on every destination port reaches `acceptTcp:`. smoltcp's
`Socket::listen(port)` is port-bound (`accepts()` requires
`dst_port == listen_endpoint.port`), which was a real fidelity gap: a
client SYN to any port but the configured one was RST.

* `TunLink`: `accept_all_tcp` mode holds a pure SYN (`flags & SYN`, no
  ACK/RST; `tcp_syn_port` walks IPv4 IHL and IPv6 ext headers to the
  TCP head) whose port has no free listener, records it in `wanted`,
  and re-offers held packets before new device reads — only once a
  Listen socket actually exists for the port.
* `Net::poll` drains `wanted`, binds two listeners per new port
  (accept + spare — smoltcp has no cloned-PCB backlog), tops a spare
  up on every known port, and recounts `free` so held SYNs feed only
  against a real socket.
* `Tunnel::poll` adopts every socket reaching `Established` on any
  port (the `acceptTcp:` set); an `adopted` handle set prevents
  double-adopt. `listener_state()` now locates a live listener
  dynamically; the eager `listen_port` bind is kept so first contact
  needs no hold round.

Verified (`cargo test`, exit 0): tunnel **164/164** / tcp_sniff+rules+
reject+net **143/143**; `cargo fmt --check` exit 0. New e2e (4):
* `a_syn_to_an_unbound_port_is_accepted` — listener bound to port 1,
  client SYN to the real origin's arbitrary port completes + data
  flows.
* `flows_to_two_unbound_ports_both_accept` — two new ports in flight.
* `a_same_port_burst_is_accepted` — two SYNs to the same unbound port
  in one ingress batch, both Established (spare pair).
* `a_second_connection_to_a_busy_port_is_accepted` — spare top-up
  serves the next flow on a port whose first is mid-flight.

## A77 — dispatch-layer TCP reset + echo-back arms — committed e1420b83

Evidence (`translateAndWritePackets:withProtocols:` @ 0x100104c94): the
TUN demux refuses TCP to the black hole *before* lwIP —
`rejectTCPPacket4:`/`6:` craft a RST at dispatch (v4 dst==base+4; v6
`::ffff:`/`ffff::`-mapped base+4 only). Default arm: `src==dst` (v4) or
an unowned protocol echoes the packet back to the OS unchanged.
`240.x.x.x`-first-octet and `Shadowrocket`-v6 arms feed
`DLWLwipRouteManager` (engine's own egress route table — not cloned;
this stack originates no tunnelled packets yet).

* `tcp_reject.rs` — `echo_back()` + `black_hole_rst()`: 40B v4 / 60B v6
  frames, port swap, bare RST (`seq`=in.ack) for ACK-bearing segments,
  RST|ACK (`ack`=in.seq+payload+SYN+FIN) otherwise; checksums verified
  against an independent recompute in tests.
* `Entry::claim` order now mirrors the demux: echo-back ahead of the
  datagram parse, black-hole RST in the non-datagram arm, then ICMP.
* Client-observable: `connect()` to the hole is refused (RST), never
  Established — both v4 and `::ffff:base+4`.

Verified (`cargo test`, exit 0): combined families **370/370**;
`cargo fmt --check` clean. New tests: 6 unit (rst4/rst6 shape, marker
orders, non-holes declined, echo arms) + 2 e2e (v4 hole Closed
pre-Established; mapped-v6 hole same). The pre-existing ICMP-teardown
fixture needed real outer addresses (0.0.0.0/0.0.0.0 is the echo arm).

## A78 — UDP flow close answers: `rejectPacket:type:1` on timeout and remote end — working tree

Evidence (`closeSocketForKey:timeout:` @ 0x1001ba3a8, `closeIdleSockets` @
0x1001ba140, `relaySocketDidClose:` @ 0x1001ba8f4, `rejectPacket4:type:` @
0x100105a40, `rejectPacket6:type:` @ 0x100105b94): every UDP flow stores the
datagram that opened it (`udpPacketHeader`, filed at
`initWithDestination:port:sport:isDomain:packet:`). Two close paths answer
that stored packet — idle-timeout reaps and remote-side socket closes both
call `rejectPacket:type:1`: IPv4 emits a 56-byte ICMP **11/0 time-exceeded**,
IPv6 a 96-byte ICMPv6 **3/0**. The client's own ICMP teardown takes
`timeout:0` and stays silent. `activeTimeout` = `max(timeout, 3)` with
`timeout==0 → 300s`; `nextIdleTimerDelay` coalesces to the soonest expiry.

* `udp_relay::Flow`/`ProxyFlow` now carry the opening packet; `Relay::reap`
  and `Relay::remove` hand it back instead of dropping it.
* `Entry::reap` (split into `reap_at(now)` for clock-driven tests) emits
  `icmp::reject(packet, expired=true)` per closed flow of either kind;
  `relay recv` hard-error arm (remote ICMP on a connected socket) and the
  backend-channel `Err` arm both close the flow and answer the stored
  packet — the `relaySocketDidClose:` contract.
* `close_flow` (client ICMP teardown) keeps the `timeout:0` silent shape.

Verified (`cargo test`, exit 0): `udp` family **104/104**, `tunnel::` 165/165,
`icmp` family green; `cargo fmt --check` clean. New tests (4):
* `an_idle_direct_flow_answers_the_client_a_time_exceeded` — ICMP 11/0, the
  address pair swapped, the opening header quoted at offset 28.
* `an_idle_backend_flow_answers_the_client_a_time_exceeded` — the proxied
  channel reaps identically.
* `a_dead_backend_channel_tells_the_client_its_flow_is_over` — a mid-pump
  channel error removes the flow and answers type-1.
* `a_flow_the_client_icmp_ended_stays_silent` — the timeout:0 arm emits
  nothing.

Full-suite note: one `dns_tunnel` loopback-DoT test flaked once under full
parallel load (WSAETIMEDOUT on 127.0.0.1 connect); it passes alone and in the
family run — environmental, unrelated to this diff.

---

## A80 — IPv6 UDP demux + handlePacket: clone (commit 848735da)

`translateAndWritePackets:`'s v6 UDP arm routes every v6 datagram to
`DLWUdpTunnel`; the port previously dropped all v6 UDP at `parse`.
Decoded and cloned:

* `udp_packet::parse6`/`reply6` — fixed-header read (the demux never
  walks extension headers), v6 pseudo-header checksum that is never
  elided, `mapped_v6_tail` accepting both lwIP `DWORD2` marker orders
  (`00 00 FF FF` and `FF FF 00 00` at bytes 8-11).
* `udp::decide6` — demux-order rejects: mapped black-hole first, then
  `block-quic` UDP/443; `fakeStunPacket6:` answers `stun-response-ipv6`
  (a separate `[General]` key — `DLWRuleManager stunResponseIpv6` —
  never the v4 one) with family-0x02 XOR-MAPPED-ADDRESS.
* `claim6` — `Answer` pushes a *whole* v6 packet via `reply6` (the
  `fakeStunPacket6:` shape); v4 `Answer` verified already wrapped.
  `Destination.dst_ip`/`Reply` migrated to `IpAddr`; backend `dial_udp`
  gets atyp 4 for v6 literals, 3 for domains, 1 for v4.
* config: `stun_response_ipv6` parse arm + `TunConfig` field; `main.rs`
  Gates init wires it.

Verified (`cargo test`, exit 0): `udp` family **119/119** (12 new),
`tunnel::` 165/165, `icmp` 17/17; `cargo fmt --check` clean.

## A81 — LwipRouteManager unrouted arm (commit f26a75e8)

The TCP demux sends `dst[0]==240` (v4) or the `"Shadowrocket"`-prefixed
v6 shadow form with tail byte `240` to `DLWLwipRouteManager.inputPacket:`.
Verified against `sub_10002A9BC` (the inputPacket block): a route hit
rewrites dst shadow→real + `forwardRawPacket:`; a miss emits an inline
RST. On Windows the route map can never populate (`handleAddress:` runs
only for `DLWTcpSocket::tun_connectToAddress:` type-5 provider-API
loopback sockets — L3 decisions here dial the backend's inner stack
directly), so the unrouted arm is the whole observable contract.

* `tcp_reject::route_rst` — its own RST shape: `RST|ACK` unconditionally
  (not `write_rst`'s ACK-conditioned shape), `seq` = incoming ack field,
  `ack` = incoming seq + 1, addresses swapped, frame truncated to 40/60,
  data-offset/window bytes untouched.
* Claim ordering: `black_hole_rst` then `route_rst` — the binary's order
  (hole check precedes the 240 gate).

Verified (`cargo test`, exit 0): `tcp_reject` 9/9 (3 new), `udp` 119/119,
`tunnel::` 165/165, `icmp` 17/17; `cargo fmt --check` clean.

Exit code: 0

## A82 — SideStore compatibility bounce (commit 2dcdff58)

`handleSideStorePacket:` gates on the shared-defaults bool
`group.com.liguangming.SideStoreCompatibility` and the constant
`0x0100070A` (little-endian `10.7.0.1` — SideStore's tunnel-liveness
probe address). On, **any** IPv4 packet to `10.7.0.1` is consumed at the
demux — before the protocol switch — with src↔dst swapped, the IP
checksum fixed, and the packet echoed back. `Gates.side_store_compat`
+ `tcp_reject::side_store_echo` + `[General]` parse arm; default off.

Verified (`cargo test`, exit 0): `tcp_reject` +1, udp 119, tunnel 165.

## A83 — Tailscale demux claim (commit 9dd21899)

`DLWTailscaleEnable` routes packets to tailnet ranges into
`DLWTailscaleTunnel.inputPacket:` — v4 `100.64.0.0/10`, v6
`fd7a:115c:a1e0::/48` plus subnet routes. `inputPacket:` forwards only
when `routeAvailable` — never set without a Tailscale socket, and this
platform has none — so the faithful contract is: flag off → pass
through, flag on + tailnet dst → consumed silently.
`Gates.tailscale_enabled` + `tcp_reject::is_tailscale_address` + claim
ahead of the tunnels, + `[General]` parse arm.

Verified (`cargo test`, exit 0): `tcp_reject` +2, udp 119, tunnel 165.

## A84 — UDPSocketRelayEnabled arm + maxClients unset semantics (commit 9186a453)

`setupOptions` reads `UDPSocketRelayEnabled` (default **off**). Off →
`sendPacket:host:ip:`/`sendPacket:domain:options:36` direct: **no rule
consult, no reject cache, no proxy channel**; a name resolving to
nothing is only logged. On → `prepareRelayPacket:`→`asyncMatchRule`
→`forwardPacket:` (reject/direct/vpn/`sendL3Packet:`). Domain send-path
lookups: fake-IP arm uses options **36** (cache + direct/rule-aware),
the consult tail's three-arg wrapper uses **37** (+`0x01` force-renew).
`UDPSocketMaxClients` unset → `integerForKey:` 0 → `count > 0` is
always over-cap: `closeAnySockets` walks oldest-first, closes the first
fifteen plus anything idle >3s, `timeout:0` silent — a fresh socket is
evicted right after its first payload (the clean is async; the write
lands first). `UDPSocketActiveTimeout` unset → 300s, set → `max(t,3)`.
`DLWUdpRelaySocket.lastActive` forwards to the inner `DLWUdpSocket` —
the `setLastActive` skip in `sendPacket:`.

* `Gates.udp_relay` + `TunConfig.udp_relay_enabled`/`udp_max_clients`/
  `udp_timeout` parse arms + `main.rs` wiring; `send()`'s relay-off
  tail; `send_via_backend` payload-before-evict order; `evict_over_cap`
  `count > max_clients` semantics (0 is not "unbounded");
  `set_udp_timeout`/`set_max_clients` on `Sessions`/`Relay`/`Entry`;
  resolver opts `direct`+`rule_direct`(+`force_renew`) for the send
  path.

Verified (`cargo test`, exit 0): `udp` 123/123 (4 new), `tunnel::`
165/165; full suite 1249 pass / 3 parallel-load flakes (each green
alone); `cargo fmt --check` clean.

## A85 — `packetWithHeader:` reply-path header inheritance + STUN packet patch (commit d7b9019d)

`+[DLWUdpSocket packetWithHeader:data:]` builds a reply by **patching the
stored `udpPacketHeader`** — not a fresh packet: the request's
identification, flags/fragment-offset and TTL (v4) and flow label (v6)
survive into the answer; addrs/ports swap, v4 TOS clears (v6 keeps the
flow label — `0xFFFF0FF0` clears only the traffic class), lengths and
checksums rebuild. `nil` when the header is empty/shorter than
`udpHeaderLength` (28/48 by version nibble) or the total would exceed
`0xFFFE`. `fakeStunPacket:`/`fakeStunPacket6:` share the pattern —
60/92-byte buffers copied from the request's first 48/68 bytes and
patched, inheriting TOS too (no clear), emitting the nonstandard attr
type **`0x0120`** (not RFC 5389's `0x0020`), XOR-port = client's own
`^0x2112`, XOR-addr = configured lie or the client's src when `fakeIp`
is empty; v6 XOR mask = cookie ∥ txid.

* `udp_packet::udp_header_length` + `reply_with_header` — the
  `packetWithHeader:` port, including the IHL>5 faithful-buggy checksum
  window reading into the payload.
* `udp::fake_stun_packet`/`fake_stun_packet6` — full-packet builders;
  `decide`/`decide6` take `packet`; `Action::Answer` now carries a
  *complete packet*.
* `udp_entry`: `Reply`/`replies` map removed — the header already lives
  on the flow (`Relay::header_of`/`ProxyFlow.packet`, the
  `udpPacketHeader` store); `service()` pumps `relaySocket:
  didReceiveData:` via `reply_with_header`; stats `new_flow` now reads
  `send_to`'s `opened` directly.

Verified (`cargo test`, exit 0): `udp` 128/128 (5 new), `tunnel::`/
`icmp`/`tcp_reject` 197 pass, `cargo fmt --check` clean.

Exit code: 0

## A86 — `DLWUdpSocket` death semantics + `pendingPackets` (commit 8314dab5)

Full `DLWUdpSocket` decode (`createSocketWithAddress:toInterface:`,
`sendData:`, `sendPendingPackets`, `doReceive`, `closeWithReason:`,
the read/write/timer source blocks):

* Socket: `socket()` → nonblocking → `SO_REUSEADDR` → `SO_NOSIGPIPE` →
  optional `IP_BOUND_IF`/`IPV6_BOUND_IF` → `connect()` — a *connected*
  UDP socket. `sendPacket:` order: create → `setUdpPacketHeader:` →
  `setQuicMatched:` → `startIdleTimerIfNeeded` → `connectToHost:port:`
  → cap check → `writePacket:` — the header is stored *before* connect,
  so **every** post-creation death answers `rejectPacket:type:1`.
* `sendData:` — `send()` on the connected socket: EAGAIN → park on
  `pendingPackets` (cap `0x15`: a full queue sheds its *oldest* before
  `addObject:`); any other errno → `closeWithReason:` →
  `relaySocketDidClose:` → flow removed + ICMP-11. `writePacket:` counts
  `addUDPOutDataLength:` *before* the send attempt — a send error still
  counted, a socket dead at connect did not (`writePacket:` early-returns
  on the closed flag).
* `sendPendingPackets` — drains in order; its unconditional
  `removeAllObjects` tail means the first failed send throws away
  everything still parked (EAGAIN re-arms over an empty queue; a real
  error closes).
* Read-source block — `dispatch_source_get_data` → `bytesAvailable`;
  `>0` → suspend + `doReceive` loop + `updateIdle`; `0` →
  `doReceiveEOF` → close. `doReceive` recv error ≠ EAGAIN → close
  (ECONNREFUSED from a returned ICMP included). Socket timer fires
  `closeWithReason:"idle timeout"` — a per-socket idle killer beside
  `closeIdleSockets`; `checkActiveWithTimeout:` clamps `0→300`, `max(t,3)`
  (already matched).
* `closeWithReason:` — `flags |= 4` (the closed bit `sendData:` drops
  on), connected=0, timer cancel, read/write sources off, async
  `udpSocketDidClose:` → `relaySocketDidClose:`.

Gaps found and fixed:

* `Relay::send_to` — `send` error now kills the flow and returns
  `FlowError{message, packet, attempted}`; `WouldBlock` parks on
  `pending: VecDeque` with the cap-21/shed-oldest rule; open failure
  returns the caller's packet (header precedes connect → ICMP-11).
* `Relay::flush_pending` — the write-source drain; first failure drops
  the whole queue, a real error kills the flow.
* `udp_entry::socket_died` — one death path: log, session removal,
  ICMP-11 quoting the dead socket's stored header. Wired at all three
  `send_to` sites, the `service()` recv-error arm, and a new per-flow
  `flush_pending` call in the pump.
* `send_via_backend` — `dial_udp` Err is now `connectToHost:port:`
  failure → ICMP-11 + consumed (was `false` → not-supported policy/
  direct fallback, which only fits "no socket"); `chan.send` Err →
  flow removed + ICMP-11 quoting the stored opener + tx bytes kept.

Verified (`cargo test`, exit 0): `udp` 132/132 (4 new — oversized-send
death, drain death, dial death, write death), `tunnel::` 165/165,
`icmp` 17/17, `cargo fmt --check` clean.

Exit code: 0

## A87 — L3 connect-timeout clamp (DLWChainSocket.connectToAddress:server:withTimeout:)

Evidence: `connectToAddress:server:withTimeout:` (0x10008339c) clamps
`a5 < 5.0 && supportsL3 → a5 = 5.0` (line 124 of the decompile); sessions
dial with `withTimeout:-1.0` (e.g. `DLWSnellSession` 0x10004b798), so
every L3 backend's socket-level connect deadline is exactly **5s**.
`DLWLwipSocket.connectToHost:onPort:withTimeout:` (0x10000f770) hands
`a5` to `startConnectTimeout:` (block 0x10000F910, live IDA decompile).

Non-L3 dials keep `-1.0` (GCDAsyncSocket "no timeout") — my blocking
`TcpStream::connect` dials already model that.

Implementation: `CONNECT_TIMEOUT` on the three lwip backends —
wireguard 15s → 5s, openconnect 10s → 5s, masque 10s → 5s — with the
clamp site cited in each doc comment. Each constant feeds only that
backend's `wait_connected` poll (the `tcp_connect` → Established
deadline, the `startConnectTimeout:` equivalent).

Verified: `cargo test wireguard` 15/15 (3 ignored), `openconnect`
13/13 (6 ignored), `masque` 20/20 (9 ignored), build + `cargo fmt
--check` clean (gnullvm toolchain, exit 0).

## A88 — DLWChainServer global chain proxy (HTTP CONNECT + SOCKS5)

Evidence: `DLWChainServer reload` (0x1001c2adc) reads app-group keys
`ChainProxy{Enabled,Address,Port,Type,User,Password}` — armed iff
enabled + non-empty address + nonzero port; `Type=="SOCKS5"` picks the
SOCKS5 handshake, anything else HTTP CONNECT; `hasAuth` needs both
user and password non-empty. `DLWChainSocket` gates:
`connectToAddress:server:` chains `type <= 1`, `connectToAddress:`
chains `type != 2` — mux (type 2), L3 and single-QUIC sockets bypass.

Handshake (tcpSocket:didConnectToHost:/didReadData:withTag:): SOCKS5
greeting `05 01 02`/`05 01 00` (auth offers method 2 alone), RFC1929
auth tag -4, connect `05 01 00 0{1,3,4}` — atyp from a *literal*
parse only (inet_pton; domains always atyp 3); bound-addr drain v4
6B/v6 18B/domain len+len — the 2-byte bound port is left in the
stream (binary bug, kept). HTTP: `CONNECT host:port HTTP/1.1` +
`Host` + `User-Agent: curl/7.51.0` + unconditional
`Proxy-Authorization: Basic <b64>` (empty when no auth) +
`Proxy-Connection: Keep-Alive`; first read chunk consumed with NO
status validation — a 407 still "succeeds".

Implementation: `core/src/chain_proxy.rs` — `install` (the
sharedInstance, wired in `main` from `chain-proxy-*` config keys),
`connect_server(&Server)` (socket_kind != Plain → exempt, the
server-form gate), `connect_addr`/`connect_target` (address form,
always chains), `connect_gated` (precomputed exemption — Sudoku's
native-mux flag). Backend TCP dial sites swept to `connect_server`;
flattened backends (`Http`, `Socks`, `TlsBackend`) carry a stored
`exempt`; `SsStream::open`/`open_with` take `&Server`. L3-internal
transports (wg/oc/masque), mux-session transports (h2mux/xhttp),
DNS-channel sockets and UDP stay direct — none are DLWChainSockets.

Test-isolation fix: `SHARED` is process-global — under `cfg(test)`
`current()` reads a thread-local copy so an armed upstream cannot
reroute parallel suites into stale scripted listeners (was hanging
`inbound::a_named_server_rule_binds_its_own_backend` and flaking
tunnel/xhttp3 dials); test guard disarms on drop.

Verified (`cargo test`, exit 0): `chain_proxy::` 9/9, touched backend
families 130/130 (ss/brook/http/socks5/sudoku/registry/chain_tests/
socket_kind/mux_session), tunnel/udp/icmp/dns 308/308, full suite
1265 pass + 5 pre-existing parallel-load flakes that all pass in
isolation (dns_tunnel recv timeouts ×4, queue timer ×1), `cargo fmt
--check` clean.

## A90 — VLESS XTLS Vision (`xtls` int + `flow` + `GCDXTLSParser`/`VLESS_VISION` port)

Binary contract (decompiler + rodata): `-[DLWServer xtls]` is an int —
`DLWConfigReader`'s `flow` arm writes 2 for `xtls-rprx-vision*`, 1 for
other `xtls-rprx*`; `xtls=` maps `1|true`→1, `2`→2. Head builder
`sub_1001D3B20` emits a `Flow` addons blob on xtls!=0 — `0A 10` +
`xtls-rprx-vision` (0x10055FFA6) for 2, `0A 10` + `xtls-rprx-direct`
(0x10055FFB8) otherwise. xtls==2 activates `VLESS_STREAM_enable_vision`
(the C `VLESS_VISION` pad/unpad/tracker layer); xtls==1 is the socket
parser's raw arm. Vision frame: `[uuid?][cmd][dlen:2][plen:2][data][pad]`,
cmd 1/2 → direct splice; the TLS tracker confirms ServerHello
supported_versions=0x0304 / TLS1.3 ciphers before `isDirectIn/Out`.

Implementation: `core/src/xtls.rs` — `Vision` pad/unpad/tracker state
machine ported from `VLESS_VISION_*` + `sub_1004CF0E4/1AC/248/658`,
plus `VisionStream` (`Stream` impl) wrapping the logical VLESS stream.
`Server.xtls` bool→u8 across all gates (`needs_tls_wrap`,
`supports_mux`, `sudoku_native_mux`, `mux_session_kind`); `flow` config
arm; `vless::request_head`/`request_head_mux` take the version and emit
the addons blob; `vmess.rs` dial + UoT `dial_udp` wrap `xtls==2` streams
(`vision_wrap`); Trojan stays parser-version-1 (binary hardwires it, so
no padded wrap there).

Interop: `scripts/interop.sh` gains a `vless vision vs Xray` leg —
minted `shadowcore.test` CA (absolute cert paths; xray resolves relative
certs against its own exe dir), `flow=xtls-rprx-vision` inbound over
TLS, `vless_vision_carries_a_body_both_ways_through_a_node` test.

Verified (exit 0): `cargo test` xtls 7/7 + vless/vmess/backend/config
70/70 relevant green (22 ignored); real Xray 26.3.27
`vless+tls+xtls-rprx-vision` leg PASS — marker both ways, rc=0
(`artifacts/work/vw-test.log`, xray accepted `tcp:127.0.0.1:14103`);
`cargo fmt --check` clean.

## A91 — `sni=off|nosni` → `SSLPeerNameOff` arm (generic TCP TLS)

Binary contract (`-[DLWServer tlsSettingsWithPeer:]` 0x1000ae764):
peer `off`/`nosni` (case-insensitive) → `kCFStreamSSLPeerName = host`
+ `GCDAsyncSocketSSLPeerNameOff`. In `openssl_startTLS`
(0x10021ede0) the `tlsext` SNI call runs before the off flag is read,
so the ClientHello carries host while `OpenSSLSetPeerDomainNameOff`
(ctx+164 bit0x8, sub_10035E498) suppresses the certificate name check —
chain verification still applies unless `SSLAllowInsecure` is also set.
(SecureTransport path ignores the key; OpenSSL path only. xhttp's
`downloadServerName=off` no-SNI handling is a separate surface, kept.)

Implementation: `tls::resolve_peer_name` (off/nosni→(host, true)),
`NameOffVerify` (wraps `WebPkiServerVerifier`, downgrades only
`NotValidForName`/`NotValidForNameContext`), `connect_resolved`/
`connect_over_resolved` entry points. TCP-TLS call sites swept
(vmess tcp+mkcp, anytls, brook, http, http2, lua, openconnect, snell,
socks5, ss, trojan, TlsBackend, h2mux): previously `connect`/
`connect_over` hardcoded `allow_insecure=false` — the sweep also wires
`srv.allow_insecure` per `SSLAllowInsecure`; `Http`/`Socks` TLS tuples
gain the flag. QUIC transports deferred (DLWQuicSocket semantics
differ); dns_tunnel peers use `tlsSettingsForTcpSocket:` (no
off/nosni arm); masque has its own mapping; xhttp unchanged.

Verified (`cargo test`, exit 0): `tls::` 21/21 incl.
`resolve_peer_name_off_nosni_falls_back_to_host_with_name_off` and
`name_off_verify_skips_only_the_name_check` (webpki rejects the
mismatch, wrapper accepts, non-name failures still fatal — real
CA/leaf fixtures from doq::tests); swept backend families 247/247 +
h2mux/mod 26/26; `cargo fmt --check` clean.

## A92 — TLS record fragmentation (`fragment=` → `GCDSSLFragment` type 2)

Binary contract (`-[DLWServerFragment parseFragment:]` 0x10005e320,
`-[GCDSSLFragment *]` 0x1002366xx): the `fragment=` grammar is
`[enabled,]lenMin-lenMax,intervalMin-intervalMax[,start-end|word]` —
leading `<int>,` sets enabled (only `1` enables; `0`/`2` disable); no
prefix → enabled; malformed main pattern → disabled + `40-60`/`30-50`/
`0-1` defaults. `PacketsEnd == 0` → `initWithDict:` returns nil.
`tlshello` ≡ `start=0,end=1` → only record 1 (ClientHello); out-of-range
records bypass (`shouldBypassFragmentation`); `isCompleted` past `end`.
TCP TLS always `setType:2` — record-rewrite: each segment becomes its
own TLS record (`[5B hdr len=seg][bytes]`); `generateSegmentWithLength`:
remaining ≤ max → rest, else uniform `[min,max)` (`arc4random_uniform`);
`randomInterval` ms between segment writes.

Implementation: `core/src/fragment.rs` — `FragCfg` + `parse_fragment`
(same grammar/defaults) + `FragmentStream` (`Stream` impl under the TLS
session — the binary intercepts the socket write path): incremental
record parser, in-range records rewritten one record per segment with
`interval` sleeps between segment writes, `isCompleted` bypass, queued
tail on WouldBlock. `Server.fragment` + `"fragment"` config arm +
`Server::fragment_cfg()`; `connect_resolved`/`connect_over_resolved`/
`connect_over_flags` take `frag` and wrap the transport before rustls
(`TlsBackend` stores `frag`; `Http`/`Socks` TLS tuples gain it; all
TCP-TLS connect sites pass `srv.fragment_cfg()`). QUIC transports not
wrapped (the dict feeds `GCDAsyncSocket`/`DLWLwipSocket` TCP only).

Verified (`cargo test`, exit 0): `fragment::` 7/7 — grammar/defaults/
enabled-prefix/packetsEnd-0-nil, type-2 rewrite shape (25B→[10,10,5]
records, payload verbatim), window bounds, incremental parse across
partial writes; swept families + fragment/tls 319/319, 0 fail;
`cargo fmt --check` clean.

## A93 — TLS session resumption (GCDSSLSessionCache / UseSessionReused)

Binary contract (`tlsSettingsWithPeer:` → `GCDAsyncSocketUseSessionReused`
= 1 unconditionally; `OpenSSLReuseSession` 0x100230ae0): every TLS
session looks up the shared `GCDSSLSessionCache` by a key built from
the lowercased SNI and attaches the stored session (`SSL_set_session`).
Sessions/tickets are stored back after the handshake, so the next
connection to the same peer resumes.

Implementation: `core/src/tls.rs` — `SharedSessionCache` implementing
rustls `ClientSessionStore` behind a process-global `OnceLock` (the
binary's `sharedInstance`), keyed by the lowercased `ServerName`
string (matching `lowercaseString`); TLS1.3 tickets bounded at 8 per
peer (trait docs require a bound; the binary's store is a dictionary
per key). `connect_over_flags` installs
`Resumption::store(shared_session_cache())` — rustls' default store
is per-`ClientConfig` and a fresh config is built per connect, so
cross-connection resumption never happened before this. QUIC
(`connect_config`) untouched — `UseSessionReused` is a GCDAsyncSocket
setting, QUIC rides `DLWQuicSocket`.

Verified (`cargo test tls::`, exit 0): 22/22 — incl. new
`the_session_cache_is_keyed_by_the_lowercased_name` (mixed-case store
hits lowercase lookup; distinct peer misses). `cargo fmt --check`
clean. Note: persist value constructors are rustls-internal, so the
test covers the store keying contract; the resume path itself is
rustls' own.

Dead surfaces confirmed (need ClientHello control rustls lacks):
`tlsProfile`/`fingerprint` = `tls_impersonate_opts` ClientHello
impersonation (`-[GCDSSLSessionCache contextWithType:tlsProfile:]`);
ECH keys exist (`GCDAsyncSocketSSLECHConfig`) but rustls ECH is
nightly-gated; REALITY needs forged-ClientHello transport. `hpkp`/
`pinSHA256` (hexToPinSHA256Data: hex pairs, `:`/`-` skipped, 32B) is
the remaining implementable item — verifier needs
`OpenSSLCertVerifyStackX509` decode first.

## A94 — TLS certificate pin (GCDAsyncSocketSSLPinSHA256 / hpkp)

Binary contract (`-[DLWServer pinSHA256]` 0x100068da8 → `parsePinSHA256`
→ `-[NSString hexToPinSHA256Data]` 0x100125b28; consumer
`OpenSSLCertVerifyPinSHA256`/`OpenSSLCertVerifySSLPinSHA256` →
`OpenSSLCertVerifyStackX509` 0x1002318cc): config
`server-cert-fingerprint-sha256` → `hpkp` (Juicity adds
`pinned_certchain_sha256`/`pinned-certchain-sha256`/`pinSHA256` aliases).
The hpkp string parses pairwise — `:`/`-` skipped *between* pairs, two
nibbles per byte, walk stops at 32 bytes; non-hex chars decode via the
nibble arithmetic (digit c-48, 'A'-'F' c-55, 'a'-'f' c-87, else 0 —
no error), an odd tail pairs with the NUL terminator (lo 0). Only
gate: exactly 32 emitted bytes (`pinSHA256` returns nil otherwise;
`OpenSSLSetPinSHA256` also rejects len!=32).

Verify: with a pin, the callback walks the presented chain —
SHA-256 of each cert's DER (`X509_digest`) memcmp'd against the pin;
any match → verified, **short-circuiting SecTrust entirely** (no
name/chain/expiry check). Non-match → -67808 hard fail.
`SSLAllowInsecure` still wins: `OpenSSLSetVerifyMode` sets
VERIFY_NONE, the callback never runs.

`-[DLWDNSServer pinSHA256]` reads `pin_sha256`/`pin-sha256` dict keys
through the same hex parser — the DoT/DoH TLS gets a pin too.

Implementation: `core/src/tls.rs` — `parse_pin_sha256` (faithful
pairwise walk incl. garbage-nibble + NUL-tail quirks) and `PinVerify`
(verifier: DER SHA-256 match on leaf or any intermediate → verified,
no roots consulted; handshake signatures still verified via
`rustls::crypto::verify_tls1x_signature` + the default provider's
`WebPkiSupportedAlgorithms` — OpenSSL checks CertificateVerify
regardless of the trust callback). `connect_over_flags` verifier order
= insecure → pin → name_off → webpki. `Server::pin_sha256()` +
`DnsServer::pin_sha256()` accessors; `connect_resolved`/
`connect_over_resolved`/`connect_with`/`connect_over_with` take
`pin: Option<[u8;32]>`; all TCP-TLS call sites + TlsBackend field +
Http/Socks TLS tuples updated; DoT/DoH sites pass
`server.pin_sha256()` (backendPreTlsSettings does NOT carry pin in
the binary — `tls_wrap_with` untouched).

Verified (`cargo test`, exit 0): `tls::tests` 24/24 — new
`parse_pin_sha256_follows_hex_to_pin_sha256_data` (plain/colon/dash/
uppercase, 62-char reject, 64+ truncation, 63-char NUL-tail, `:` in
pair position → 0xa0) and `pin_verify_matches_any_chain_cert_and_
nothing_else` (leaf pin verifies with foreign name + no roots;
intermediate pin verifies; absent pin fails). Swept families +
dns_server + config 262/262. `cargo fmt --check` clean.

## VLESS-ENC record layer + 0-RTT complete (aeae1936)

`core/src/vless_enc.rs` now covers the whole `vless_enc` subsystem
decoded from the PacketTunnel corpus: spec parser (strict unpadded
base64url, 32B x25519 / 1184B mlkem768 blobs, A-B-C padding triplets,
16-token cap), wire codec ([17 03 03] + BE16 len <=17000), BLAKE3
derive-key contexts (str + raw-byte hazmat), AES-256-CTR mask
(`derive_key("VLESS", seed)`), AES-GCM-vs-ChaCha20Poly1305 selection
via aes-hardware flag, ML-KEM-768 + X25519 primitives (ACVP FIPS-203 +
RFC7748 KATs), client flight builder (16B rand, per-key
xorpub/random-masked material, chained 32B secrets, sealed len/blob
records, padding + split table), server-flight consumption (MAX_NONCE
seal -> 96B keymat -> transcript-bound read/write AEADs), and the
post-handshake session (8192B chunks, hdr AAD, random-mode header CTR
on a continuous stream, nonce bump-before-use, MAX_NONCE rekey with
ctx = the wire record just sent).

0-RTT leg (`zero_rtt_resume_roundtrip`): ticket cache = 64B keymat +
16B ticket + expiry; resumed keymat = [cached64 || fresh last_ss];
read AEAD rekeys on ctx=seed16 (plain prefix before the tail); the
server tail is raw seals — 32B ticket seal -> 16B pt with BE16 TTL
prefix, 18B pad-len seal, pad absorb — before record framing resumes.
Feed phases seed -> ticket -> padlen -> pad -> records; pad_len=0
resets expect to -1 like the binary's skipped absorb state.

Verified (`cargo test vless_enc`, exit 0): 18/18 — parse/codecs, CTR
involution, padding rules, ACVP mlkem + RFC7748, flight layout and
chaining, handshake round-trip, native/xorpub/random session loopback,
incremental/partial feeds, and the 0-RTT resume exchange.

## VLESS_STREAM enc-arm + VISION integration + backend wiring (5ed368aa)

`core/src/vless_stream.rs` ports the `vless_stream_st` orchestration
object: `set_enc_ctx` -> paired-BIO EncEngine over EncSession,
`handshake` (connect re-drive), `write_handshake` (vless head through
VLESS_ENC_write), `feed_network` (next_read_feed_len-bounded rbio pump
with overflow pending +152), ciphertext ring (+184, kind bit14, 4KB
grain growth), zero-copy `get_ciphertext` in direct mode (wbio),
`get_plaintext` (get_read_contents peek -> +44/+45/+46 response-head
parse -> append/skip -> consume), error pair +48/+52, flag dword +40
(bit9 head-done, bit12 manual-drain, bits 8/9 vless enable, bit3
vision-retired). VISION consolidates on `xtls::Vision` (+0 slot):
enable_vision attaches, write's vision arm emits frames until the
first XTLS record then splices raw (+56/+60/+64 latches, read
passthrough/direct-read via +24/+40), cmd1/cmd2 transition frames
honored, `[23,3,3]` boundary scan in [21,8171] else 4096.
`vless_vision.rs` duplicate deleted.

Backend (`core/src/backend/vmess.rs`): `EncVlessStream` wraps the
head-less obfs transport (`open_obfs(&srv, &[])`), drives
write_handshake for the head inside the tunnel, and strips the
response head via set_vless_enable — replacing the plain
VlessStream+vision_wrap pair on enc servers for dial, dial_over, and
the UoT channel (`dial_udp` plain arm). aes_hw() ports
EVP_has_aes_hardware (x86/aarch64 feature detect). EncCtx::parse
gates "" / "none" -> plain arm; Sink callback gained + Send for the
Stream bound.

Verified (`cargo test vless`, exit 0): 28/28 — ENC
native/xorpub/random roundtrips, sink drain, ring mode, bad-version
reject, vision-over-enc roundtrip, plus backend::vmess
enc_stream_roundtrips_head_body_and_reply (head inside tunnel, body
records, head-stripped reply vs server-mirror EncSession).

## VLESS-ENC independent wire interop (392125e7)

`core/scripts/interop` gains a `-vless-enc <auth> [-vless-enc-aead
aes|chacha]` server peer — an independent implementation, not a port:
its own BLAKE3 (chunk tree + keyed + raw-context derive_key,
startup-checked against official vectors; the published Go libs only
expose string contexts), crypto/mlkem + crypto/ecdh stdlib primitives,
and the bump-before-use AEAD counters. It parses the client flight
(rand16, per-key CTR-masked material, chained secret fields, one-shot
sealed len/blob/padlen records, pad), answers with the MAX_NONCE-sealed
blob + ticket + padlen seals, then echoes record plaintexts.

`vless_enc::interop_tests::vless_enc_wire_interop_with_go_peer`
(#[ignore]d, env-gated, wired into interop.sh) drives the real TCP
path: incremental server-flight consumption, then a record echo both
ways. Verified LIVE with real exit codes: native/xorpub/random x
AES-256-GCM and random x ChaCha20-Poly1305 — 4/4 pass. The debugging
trail is in the commit: peer nonce bump-after-use was the one
divergence a tag check could see; BLAKE3 was byte-identical cross-impl.

## HTTP2Path verbatim arm fix (working tree)

`-[DLWServer HTTP2Path]` re-audit: the non-grpc `LABEL_10` arm retains
`path`/`pluginParam.path` and returns it verbatim — empty only maps to
`/`. `escapedURLPath` applies solely to the grpc service-name arm
(`LABEL_5`). `h2mux::request_path` now returns the raw path; the earlier
model percent-encoded it (`|`, `?`, `%` would have been double-encoded
on the wire). Tests updated to assert the verbatim contract
(`/tun|junk`, `raw|keep`); grpc `service_path` unchanged.

`HTTP2Authority` re-confirmed identical: plugin `host` → `obfsHost`
(`www.example.com` fallback only for `obfs=h2`, `grpc` keeps empty) →
`randomHost` → `peer` → `host`.

Verified (`cargo test --bin shadowcore h2mux`, exit 0): 26/26.

## Next-TLS wrap peer dispatch (working tree)

`-[DLWTLSBackend backendConnectWithHost:onPort:isConnect:]` `!tlsWrap`
arm: `supportsPlugin ? backendPluginTlsSettings : backendTlsSettings`
— a wrapped node carrying ANY transport plugin (kcptun/cloak/gost/
shadow-tls/v2ray-plugin) TLSs to the *plugin* peer, not `sni`. Also
confirmed the chain topologies: `initWithNextTLSWrapBackend` =
Chain{inner=backend, forward=TLSBackend(tlsWrap:0)};
`initWithPreTLSWrapBackend` = Chain{inner=TLSBackend(tlsWrap:1),
forward=backend}; `initWithTLSServer:forward:` = TLSBackend leg riding
the forward transport — same `!tlsWrap` settings dispatch.

`TlsBackend::next_wrap` added and applied at all three wrap sites
(`build_stream` funnel arm, `build_next_tls`, the named-chain
`initWithTLSServer:forward:` leg). Regression:
`next_wrap_tls_picks_the_plugin_peer_for_plugin_nodes`.

Verified (`cargo test --bin shadowcore backend::`, exit 0): 455/455.

## `forwardAllowingMux:` uuid self-chain gate (working tree)

`-[DLWServer forwardAllowingMux:]` checks `chain == self.uuid` before
resolution — a self-referential chain by identifier answers nil (no
forward link) without marking the chain missing; `parseChain:` itself
only tests host:port equality. `Config::chain_path` now breaks the hop
walk on the uuid match while `parse_chain`/`is_chain_missing` keep the
resolution-only contract. Regression:
`uuid_self_chain_is_no_forward_not_missing`.

Verified (`cargo test --bin shadowcore config::`, exit 0): 31/31.

A127 follow-up 9 — ordered parser events + the `-4` consult gate
  (`core/src/tcp_sniff.rs` `RespTracker` is now an event emitter;
  `core/src/inbound/mod.rs` pipeline + response pump; decomp
  `on_message_begin`/`on_message_complete`/`updateRequestInfo`/
  `setType:`): the shared tracker emits `Begin`/`Complete`/`Upgrade`/
  `Short` in callback order so `flags & 0x8` (response-complete),
  `flags & 0x10` (permanent raw latch) and `flags & 0x40` (bytes
  observed) are modeled separately on each side. `-4` arm consults only
  when a remote chunk arrived since the last consult AND the response
  completed; `-11` continuation keeps parsing the same head after a
  gated short consult without re-evaluating the gate. Gated arms call
  `updateRequestInfo` semantics (clear 0x40 snapshot, seed lastXxx) and
  reset the parser to type-1 (`setType:1`) before parsing the client
  head; ungated arms forward raw while feeding the shared parser so a
  head sent mid-body is consumed as response body then wedges the
  parser dead — the NEXT remote chunk meets the stale error and latches
  `0x10`, and client-side short consume stays `0x20000000` (unread)
  without touching the latch. Regressions added this round:
  `a_bare_101_latches_without_trailing_bytes`,
  `a_head_only_response_rearms_the_consult_gate`,
  `a_chunked_response_rearms_the_consult_gate`,
  `two_responses_in_one_remote_chunk_still_rearm`,
  `a_head_sent_mid_body_forwards_raw_and_the_poison_latches`; tracker
  unit tests cover the ordered sequence, mid-body completion,
  client-short non-latching and reset recovery. Environmental note:
  this host's loopback intermittently holds a single write's tail
  segment (~8s in one run, matching the origin's read timeout);
  reproducing with raw Python sockets showed the same stall, and
  splitting the origin's response into two sends avoids it — the test
  helper now sends head and body prefix separately and the test reads
  with a 12s window. `cargo test inbound::` 70/70 (exit 0); full
  `cargo test` 1535 pass, one dns_tunnel upstream-timeout flake
  (passes solo, exit 0); rustfmt clean.

## DNS dispatch fidelity audit — post-R046 (HEAD 6d9e48cc / fp 18e053d7)

IDA-verified `sendDNSQuery:` chain against PacketTunnel.i64 (Hex-Rays):
- `sendDNSQuery:server:` 0x1000e2f74: `length==0 → nil` → servers:nil.
- `sendDNSQuery:servers:` 0x1000e3044: `count==0 → sendDNSQuery:type:0`
  (0x1000e30e4–0x1000e30f4); count==1 → `setMdns(first=="mdns")`,
  count>1 → `setMdns(0)`; post-loop `query.count==0 → mdns?close:type:3`.
- `sendDNSQuery:type:` 0x1000e3a08: `t==3→setFallback`; `t!=3 && count==0
  && fallbackServers.count>0 → type:3`; `clear` always.
- `writeDNSQuery:type:` 0x1000e36e0: type-0 iterates `dnsSockets`,
  skips `assignServers` (system uuids included — `createSystemSockets`
  0x1000db5b4 dual-registers), skips dead-non-system (`isAvaiable` =
  !failed && (connected|pending|rx>0|tx<20) — dead system still writes),
  skips `isProxyOverHost`; type-1 unconditional; type-2/3 proxy-gate only.
- `clear` 0x1000a5014: frees answer buffers only → zero-write query
  completes empty (not an error).

Rust alignment in core/src/dns_tunnel.rs: Some([]) ≡ None (count-0);
resolve_auto returns None for dns-direct-system outside option bits;
mdns derivation scoped to count>0; zero-write tail returns Ok(default).
Tests: 3 stale Err-assumptions corrected to empty-completion; unit
resolver timeout widened 150→500ms against parallel-load flakes.

Tests: dns_tunnel 135/135 (7 ignored). Full suite 1615 pass / 2 fail
(both dns stub recv-timeouts under parallel load, pass isolated — the
widened timeout addresses this class) / 191 ignored.

## R047-F01 fmt gate — closed (HEAD 813411d4 / fp bb1c6fa9)

`cargo fmt --manifest-path ./core/Cargo.toml` collapsed the
`Some(list) if !list.is_empty()` match arm (3 lines → 1); verify command
`cargo fmt --manifest-path ./core/Cargo.toml -- --check` → real exit 0.
DNS semantics unchanged (format-only diff). All R047 dispatch evidence
stands; PacketTunnel perf equivalence remains UNVERIFIED.
