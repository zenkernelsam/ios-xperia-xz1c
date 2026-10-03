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

