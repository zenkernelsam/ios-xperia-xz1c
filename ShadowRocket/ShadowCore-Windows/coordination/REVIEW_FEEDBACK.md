## R052 — QUIC transport参数对齐通过定向验证，但终选矩阵仍绑定旧指纹

review_id: R052
task_id: QUIC-transport-parameter-fidelity
decision: CHANGES_REQUESTED
reviewed_branch: main
reviewed_head: 130fa8e550aa5d3589a1f7817367e609ad9fcd72
candidate_head: 130fa8e550aa5d3589a1f7817367e609ad9fcd72
reviewed_fingerprint: e4852f6be7e2352259f5107ce92b700e8143e031d9856312c1428e84a94127a3
candidate_fingerprint: e4852f6be7e2352259f5107ce92b700e8143e031d9856312c1428e84a94127a3
reviewed_state: READY_FOR_REVIEW; fingerprint matched before and after review

### Evidence

- DevinWatchdog screen was read first from PID `23656` (`ShadowCore-Continue-in-CLI`); it reported the four QUIC parameter classes and the R052 handover. Other sessions were excluded.
- Project-local format check: `cargo fmt --manifest-path .\core\Cargo.toml -- --check` exit 0.
- Valid targeted runs: `quic::tests::` 5 passed, `hysteria_transport_params_match_the_binary` is included in the Hysteria suite, HTTP3 suite 20 passed/1 ignored; all selected commands exit 0. The earlier one-command multi-filter invocation was a cargo CLI misuse, not a code failure.
- IDA/raw anchors `0x10019c038`, `0x1000958bc`, `0x10003cfe8`, `0x1001cacf4`, `0x100055468`, `0x1001c4d20` were found in the read-only corpus. The transport class split in the source matches the reported anchors: Hysteria, TUIC, QuicSocket, and DoQ/HTTP3/XHTTP3.

### R052-F01 · P1 · final matrix is stale relative to the reviewed candidate

**Trigger:** using `b0-1791047774-41948` as performance evidence for candidate `130fa8e5` / fingerprint `e4852f6e…`.

**Evidence:** the matrix header records `head=041bdf0c2df6…` and fingerprint `d6c240afe01b…`. The reviewed candidate fingerprint is `e4852f6be7e2…`, and `git diff 041bdf0c..130fa8e5` includes business source changes in `core/src/quic.rs` and `core/src/backend/hysteria.rs`, not only coordination files. Thus the matrix was produced before source changes in the reviewed candidate.

**Impact:** the claimed parameter-alignment performance and Hy2 numbers cannot be attributed to the final reviewed source. This violates the fingerprint binding required by W4 and prevents using the matrix as final performance evidence.

**Acceptance:** rerun the affected complete W4 QUIC/Trojan/Hy2 matrix (and competitor/control cells if the run harness uses them) on the exact candidate fingerprint `e4852f6be7e2352259f5107ce92b700e8143e031d9856312c1428e84a94127a3`; every JSONL/CSV header must carry that fingerprint, and parity/cleanup/peer-exit checks must be reverified. Do not relabel the old artifact.

### Bounded result

The source-level transport-class split is supported by IDA anchors and targeted tests: Hysteria uses 8 MiB/20 MiB/1024/100 with session MTU; TUIC retains its class; QuicSocket uses 128/0 streams without DATAGRAM; HTTP3/XHTTP3 use the DoQ class. This is a bounded fidelity approval only. QUIC wire bytes remain unverified because quinn-private transport parameters cannot be directly captured in the current test.

R049/R050 footprint and hotspot limits remain open. No PacketTunnel performance equivalence or whole-project completion is granted.

### Next action

Re-run the fingerprint-bound matrix, update `DEVIN_STATUS.md`, then deliver via `handoff.py ready` with `feedback_seen: R052`, `candidate_matches: true`, and the exact final `(handover to codex now)` sentinel.

## R053 — QUIC 参数对齐与最终 fingerprint-bound 矩阵闭合

review_id: R053
task_id: QUIC-transport-parameter-fidelity-final-matrix
decision: APPROVED_WITH_LIMITS
reviewed_branch: main
reviewed_head: 036d6bcd6b78d6a83fdd0c9f2172c5c2d5f569a4
candidate_head: 036d6bcd6b78d6a83fdd0c9f2172c5c2d5f569a4
reviewed_fingerprint: e4852f6be7e2352259f5107ce92b700e8143e031d9856312c1428e84a94127a3
candidate_fingerprint: e4852f6be7e2352259f5107ce92b700e8143e031d9856312c1428e84a94127a3
reviewed_state: READY_FOR_REVIEW; candidate matched before and after review

### Evidence

- DevinWatchdog PID `23656` was read first and reported the ShadowCore handover; other sessions were excluded.
- Final five matrix artifacts are now bound to the exact candidate fingerprint `e4852f6be7e2…`: socks5 `b0-1791050716-7908`, HTTP `b0-1791050734-45232`, SS `b0-1791050742-24000`, TLS/Hy2 `b0-1791050778-34968`, and competitor `b0-1791050947-44844`.
- Independent artifact parse: 44 cells, seven runs per cell, zero missing/skip/error/timeout/leaked/suite-abort, all parity records `match:true`; JSONL/CSV counts are 8/56, 4/28, 8/56, 16/112 and 8/56.
- `cargo fmt --manifest-path .\core\Cargo.toml -- --check`: exit 0. Exact-candidate full suite rerun: 1618 passed, 0 failed, 191 ignored, exit 0 (1809 discovered).
- QUIC targeted suite passed (5), and transport-class assertions cover Hysteria/TUIC/QuicSocket/HTTP3 classes. IDA/raw anchors for all six reported setup sites were found.

### Decision and limits

R052-F01 is closed: the final matrix is now bound to the reviewed source. R053 approves the QUIC parameter-class implementation and final evidence with limits. The TP comparison uses public `TransportConfig` debug assertions plus IDA constants; quinn-private peer parameters were not captured byte-for-byte on wire. PacketTunnel Mach-O remains unavailable, so performance equivalence and whole-project completion remain unproven.

### Next action

Advance to the next bounded fidelity/optimization package. Preserve the strict READY_FOR_REVIEW handshake and do not claim the measured loopback matrix is PacketTunnel parity.

