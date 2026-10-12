# ShadowCore-Windows audit checklist

This is the auditor's de-duplication ledger. Read it before every review and update it in the same review commit as `REVIEW_FEEDBACK.md` and `ULTIMATE_AUDIT.md`. A row is not complete merely because code exists or a test is green: it needs a review ID, candidate fingerprint, evidence location, and an explicit limit/disposition.

## Review identity

- [ ] Confirm repository is `main`; no branch/worktree/reset/force-push.
- [ ] Confirm only `ShadowCore-Windows` is writable. `ShadowCore-Legacy`, `analysis`, and PacketTunnel IDA are read-only.
- [ ] Run `python coordination/git_sync.py pull`.
- [ ] Run `python coordination/probe.py`; record HEAD and source fingerprint before review.
- [ ] Run `python coordination/next_action.py --role reviewer`; do not deep-review a non-candidate or a stale candidate without documenting why.
- [ ] Re-run `probe.py` after evidence collection. If the source fingerprint changed, mark the review `INCONCLUSIVE`.
- [ ] Write a new review entry with stable finding IDs, commands and exit codes.
- [ ] Run `python coordination/probe.py --record Rxxx --expect-fingerprint <fp>`.
- [ ] Run `python coordination/git_sync.py publish`.

## Stage gates

| Scope | Current disposition | Review | Evidence/next action |
|---|---|---|---|
| W0 build/toolchain | approved | R003 | Re-open only if toolchain/build identity changes |
| W1 data integrity/close | approved | R005 | Re-open only for changed close/ownership paths |
| W2 independent interop | approved | R007 | Re-open only for changed harness or protocol paths |
| W3 Wintun/system integration | approved | R012 | Two real admin passes; no performance approval |
| W4 performance baseline | approved with limits | R049 (R037/R045/R046 closed) | 5 final fingerprint-bound suites, 44/44 cells, seven runs/cell, JSON↔CSV parity, clean cleanup, peer exits and exact-candidate full suite; PacketTunnel parity and footprint remain unproven |
| W5 release/portability | open | R034-F01 | Reconcile targets/toolchain and record reproducible commands |

## Package coverage

The formal ledger covers A1–A94 with reviews R014–R035 (with later bounded corrections R039–R041). Do not infer coverage from a range: use the matching row in `ULTIMATE_AUDIT.md` and `REVIEW_FEEDBACK.md`.

| Package set | Current disposition | Review | Recheck trigger |
|---|---|---|---|
| A1–A17 | approved with limits | R033 | changed source or missing per-package evidence |
| A18–A32 | approved with limits | R029 | changed source or missing per-package evidence |
| A33–A43e | approved with limits | R031 | changed source or missing per-package evidence |
| A44–A54 | approved with limits | R014–R020 | changed resolver/QUIC/TLS source |
| A55 | closed as unused/omitted with limits | R050 (closes R036-F01) | A54→A56 numbering gap, no A55 commit/source/heading; retain as an explicit unsupported/omitted history item |
| A56–A66 | approved with limits | R021–R024 | changed source or missing evidence |
| A67 | approved with limits | R032 | changed source or missing evidence |
| A68–A82 | approved with limits | R025–R027 | changed source or missing evidence |
| A83 | unsupported/limited: demux only, no Windows Tailscale data plane | R050 (bounded disposition; R013 feature limit remains) | flag/address recognition matches absent-socket behavior; control plane, MagicDNS, exit-node and UDP data plane remain unsupported |
| A84–A94 | approved with limits | R022–R035 | changed source or missing evidence |
| A95–A96 | approved with limits | R040 | changed TLS/certificate source |
| A97 | open disposition | R040-F01 | independent package evidence or explicit unsupported/merged status |
| A98–A126 | ledger present; semantic approval pending | R045 (ledger close; package review pending) | 30 explicit rows including A125b; each still needs bounded semantic review and evidence validation |
| A127 | approved with limits | R039 | only reviewed parser/consult-gate surface |
| A128–A130 | **unmapped unless a row is added** | R038-F01 | explicit identity/disposition |
| A131–A140 | bounded, mixed | R041 | close A131/A134/A138 identity; link A137 to R012; preserve A140 raw artifact gap |

## Cross-cutting audit debt

| Item | State | Owner/evidence | Required proof |
|---|---|---|---|
| A55 inventory | open | R036-F01 | merge/unsupported/omitted disposition |
| Portability | reconciled but unverified | R050 (R034-F01 bounded close) | Windows host target exit 0; five non-host targets exit 101 in ring/C toolchain/sysroot layer; target-cleanliness remains unverified |
| W4 B0 benchmark | open | R037-F01 | raw samples and direct baseline; no PacketTunnel parity claim from loopback |
| Later package inventory | open | R038-F01/R044-F01 | A95–A140 identity/disposition table |
| A131/A134/A138 boundaries | open | R041-F01 | package identity and review scope |
| Late commits | mapped and syntax-checked | R042-F01/R044-F02/R045-F04 | 156/156 objects mapped; row 113 is escaped and the current parser reports zero malformed rows |
| Performance fidelity | limited only | R043 | static/IDA shape accepted; CPU/RSS/throughput/latency still unproved |
| PacketTunnel performance parity | **unproven** | W4 | same-harness raw comparison or explicit unavailable limitation |
| Small footprint | measured, not equivalent | R050 | release/debug stripped+unstripped sizes, LTO/panic/CRT/dependency report; PacketTunnel comparison remains unverified |
| Tailscale real data plane | **unimplemented/unsupported** | R013-F01 | control plane, map, UDP4/UDP6, MagicDNS/exit-node evidence |

## Late-commit audit queue

The source list is `core/artifacts/late_commit_inventory.txt` (156 non-merge commits, 2026-09-30 through 2026-10-02). The working row-by-row artifact is `core/artifacts/late_commit_scope_map.md`; its rows remain UNREVIEWED until evidence and a review ID are added.

Priority groups:

- [~] `ef6688c3` response-pump fast path: static source + IDA evidence captured in `core/artifacts/ef6688c3_response_pump_audit.md`; focused toolchain tests, measurements and formal review ID still pending.
- [~] `92de6eee` TCP_NODELAY removal: source + IDA evidence captured in `core/artifacts/92de6eee_sockopt_audit.md`; focused tests, measurements and formal review ID still pending.
- [~] `2ca2c49d` remote read `-1`: source + IDA `readRemoteData`/backpressure evidence captured in `core/artifacts/2ca2c49d_remote_read_audit.md`; focused tests and formal review ID still pending.
- [~] `c1f912af` relay/B0 harness: `core/artifacts/c1f912af_b0_audit.md` confirms warmup+3 only, no direct baseline/raw JSON/CSV/full matrix/per-cell resources; W4 evidence remains open under R037-F01.
- [~] `d0fc3f51` whole-flow kill: IDA/source evidence captured in `core/artifacts/d0fc3f51_whole_flow_kill_audit.md`; `QuicStream`/`VisionStream` kill forwarding is a potential P1 pending focused tests and formal review.
- [~] `aae684de` backend-close wakeup: source + IDA ownership/close evidence captured in `core/artifacts/aae684de_backend_close_wakeup_audit.md`; wrapper kill coverage, failure tests and formal review ID still pending.
- [ ] Map all remaining commits from `late_commit_inventory.txt` to package or cross-cutting scope.

## Per-review record template

```text
review_id:
task_id:
reviewed_head:
candidate_head:
source_fingerprint:
decision:
checklist items completed:
items intentionally deferred:
commands and exit codes:
PacketTunnel/IDA anchors:
artifacts:
open findings:
next action:
```

## R045 checkpoint (2026-10-03)

- Candidate reviewed: `f84cb7d6966a594dfe42a609e6f5e05aaba3066c`; Windows fingerprint `170b10b9f149a3f1892af46285d013888e7f935af413d24f13b62cbf414c9f12`; `candidate_matches=true` before and after review.
- Identity, branch, pull, next-action, format, full unit-suite, feedback, checkpoint, and publish steps are recorded for R045. Full suite: 1614 passed / 0 failed / 190 ignored, exit 0.
- R045-F01 through F04 remain open; no W4 or PacketTunnel performance-equivalence approval was granted.

Last updated: R045, 2026-10-03. Current reviewed HEAD: `f84cb7d6966a594dfe42a609e6f5e05aaba3066c`. Current source fingerprint: `170b10b9f149a3f1892af46285d013888e7f935af413d24f13b62cbf414c9f12`.

## R046 checkpoint (2026-10-03)

- DevinWatchdog screen summary was read first from PID `23656` (ShadowCore-Continue-in-CLI); it reported the `df5d0798` handover and wire RESET result. The other CLI PID was rate-limited and excluded.
- Candidate reviewed: `df5d0798795fcc6061ff26eaacf4cbeb010987b1`; Windows fingerprint `8940272f10c429e22f851fd02d98bace5c22d66830d4fba093fde9a00c559378`; `candidate_matches=true` before and after tests.
- Format and targeted TCP/QUIC/Hy2/TUIC tests passed. R046 remains `CHANGES_REQUESTED` for stale W4 artifacts, incomplete CSV schema, non-hard connect timeout/cleanup, unproven Hy2/TUIC wire resets, and missing final-candidate full-suite evidence.

Last updated: R046, 2026-10-03. Current reviewed HEAD: `df5d0798795fcc6061ff26eaacf4cbeb010987b1`. Current source fingerprint: `8940272f10c429e22f851fd02d98bace5c22d66830d4fba093fde9a00c559378`.

## R047 checkpoint (2026-10-03)

- Candidate reviewed: `be17f4ca4c7d29209a4683f32a20975ac4d53197`; Windows fingerprint `18e053d7e53f2c2e0c9e0626e74d59fd08187c158d22708c1773429d369ec0e2`; `candidate_matches=true` before and after testing.
- DevinWatchdog PID `23656` was read first and matched the DNS handover. DNS focused tests: 135/0/7; full suite: 1617/0/191, both exit 0.
- R047 decision: `CHANGES_REQUESTED` only for F01 formatting (`cargo fmt --check` exit 1). DNS semantic scope is bounded-supported; the W4/R046 findings remain open.

Last updated: R047, 2026-10-03. Current reviewed HEAD: `be17f4ca4c7d29209a4683f32a20975ac4d53197`. Current source fingerprint: `18e053d7e53f2c2e0c9e0626e74d59fd08187c158d22708c1773429d369ec0e2`.

## R048 checkpoint (2026-10-03)

- Candidate reviewed: `813411d4896bc7ed9bb4b353452e82d3141a77e5`; Windows fingerprint `bb1c6fa9ba13abb4eae668bfcd06f77357a276d7918040c8a9ca42d3ccbf8a47`; `candidate_matches=true` before and after review.
- DevinWatchdog PID `23656` was read first and matched the DNS delivery. `cargo fmt --check` passed; DNS tests were 135 passed / 0 failed / 7 ignored.
- R048 decision: `APPROVED_WITH_LIMITS` for DNS dispatch fidelity. R046 W4/performance findings remain open.

Last updated: R048, 2026-10-03. Current reviewed HEAD: `813411d4896bc7ed9bb4b353452e82d3141a77e5`. Current source fingerprint: `bb1c6fa9ba13abb4eae668bfcd06f77357a276d7918040c8a9ca42d3ccbf8a47`.

## R049 checkpoint (2026-10-03)

- Candidate reviewed: `cf1c1ac039fb8e1bea92ebbe3ae968bca653f620`; fingerprint `bb1c6fa9ba13abb4eae668bfcd06f77357a276d7918040c8a9ca42d3ccbf8a47`; candidate matched before and after review.
- DevinWatchdog PID `23656` summary was read first. Final W4 artifacts were independently parsed: 44/44 cells, 7 runs/cell, all cleanup clean, no missing/skip/error/timeout/leak, five CSV/JSON parity records, and exact-candidate full suite 1617/0/191 exit 0.
- R049 decision: W4 `APPROVED_WITH_LIMITS`. PacketTunnel performance parity, release footprint, A83, A55, portability and other historical findings remain open.

Last updated: R049, 2026-10-03. Current reviewed HEAD: `cf1c1ac039fb8e1bea92ebbe3ae968bca653f620`. Current source fingerprint: `bb1c6fa9ba13abb4eae668bfcd06f77357a276d7918040c8a9ca42d3ccbf8a47`.

## R050 checkpoint (2026-10-03)

- Candidate `9834ee31e80581909469f9a384d5a3481f65b03e`, fingerprint `bb1c6fa9ba13abb4eae668bfcd06f77357a276d7918040c8a9ca42d3ccbf8a47`; matched before and after review.
- DevinWatchdog PID `23656` was read first. R050 approved the evidence/disposition package with limits: footprint/hotspots measured, A55 explicitly unused, A83 explicitly unsupported data plane, portability reconciled but unverified.
- Open performance work: optimize Hy2 QUIC pump (788.6 CPU-s/GiB, 75.9/150.3 MiB RSS), reduce measured hotspot cost, and preserve the honest PacketTunnel-unavailable limit.

Last updated: R050, 2026-10-03. Current reviewed HEAD: `9834ee31e80581909469f9a384d5a3481f65b03e`. Current source fingerprint: `bb1c6fa9ba13abb4eae668bfcd06f77357a276d7918040c8a9ca42d3ccbf8a47`.

## R051 checkpoint (2026-10-03)

- Candidate: `a59710cf519aa01760b9ea0ded2b52300134ec6f`; fingerprint `b011faa9027b4ba016bef95b27ec741a122161e72474ed625f3d1c3e44d9edc7`; candidate matched before/after review.
- DevinWatchdog PID `23656` summary read first. Hy2 c8 CPU improved ~24% and peak RSS ~15%; full suite and kill/bulk tests passed.
- R051 decision: `APPROVED_WITH_LIMITS`; next work is QUIC parameter fidelity and small-transfer CPU regression, while PacketTunnel equivalence remains unproven.

Last updated: R051, 2026-10-03. Current reviewed HEAD: `a59710cf519aa01760b9ea0ded2b52300134ec6f`. Current source fingerprint: `b011faa9027b4ba016bef95b27ec741a122161e72474ed625f3d1c3e44d9edc7`.

## R052 checkpoint (2026-10-04)

- Candidate reviewed: `130fa8e550aa5d3589a1f7817367e609ad9fcd72`; fingerprint `e4852f6be7e2352259f5107ce92b700e8143e031d9856312c1428e84a94127a3`; candidate matched before and after review.
- DevinWatchdog PID `23656` was read first. QUIC class anchors were found in the read-only corpus; format and targeted tests passed.
- R052 decision: `CHANGES_REQUESTED` for R052-F01: the matrix header fingerprint `d6c240af…` predates source changes in `quic.rs`/`hysteria.rs` on the reviewed candidate. Re-run final-candidate matrix before claiming parameter-aligned performance.

Last updated: R052, 2026-10-04. Current reviewed HEAD: `130fa8e550aa5d3589a1f7817367e609ad9fcd72`. Current source fingerprint: `e4852f6be7e2352259f5107ce92b700e8143e031d9856312c1428e84a94127a3`.








## R053 checkpoint (2026-10-04)

- Candidate reviewed: `036d6bcd6b78d6a83fdd0c9f2172c5c2d5f569a4`; fingerprint `e4852f6be7e2352259f5107ce92b700e8143e031d9856312c1428e84a94127a3`; candidate matched before/after review.
- DevinWatchdog PID `23656` summary read first. Final five W4 suites are now bound to the exact fingerprint: 44 cells, 7 runs/cell, parity true, no missing/abort/leak; full exact-candidate suite 1618/0/191 exit 0.
- R053 decision: `APPROVED_WITH_LIMITS`; QUIC transport-class and final matrix identity accepted, wire-byte TP and PacketTunnel equivalence remain unverified.
## R054 checkpoint (2026-10-04)

- Candidate `2c5658c78fd38a8bb84428b41b983658fecc30c7`; fingerprint `e59f0401d58e5a9179e8974452521023462808c9c91c44b78c39577489aeabf1`; candidate matched before/after review.
- DevinWatchdog PID `23656` summary read first. QUIC Initial wire decoder: 1/0; QUIC suite 32/0/6; exact full suite 1619/0/191 exit 0.
- R054 decision: `APPROVED_WITH_LIMITS`; wire TP evidence is stronger but single-Initial/multi-packet and PacketTunnel-equivalence limits remain.

## R055 checkpoint (2026-10-04)

- Candidate c2a1333eecfa3d686de46368967879c42027b257; fingerprint db479c80d1c59950cf8e10c560ecd7f33c50adac13a8deacf74319032332aae8; candidate matched before and after evidence.
- PID 23656 ShadowCore screen was read first; ClientBench PID 26476 was not used.
- R055 decision: CHANGES_REQUESTED for R055-F01. initial_crypto handles Initial and Handshake Length fields but breaks on 0-RTT, so a coalesced 0-RTT→Initial datagram is not fully walked. Fix skip-by-Length, add a coalesced regression and truncated-input safety, then re-deliver with feedback_seen: R055.
- Evidence: fmt 0; reassembly 1/0; wire TP 1/0; QUIC 33/0/6; exact release suite 1620/0/191; all exit 0. R054 TP evidence and limits remain.

## R056 checkpoint (2026-10-04)

- Candidate 013b88e866f869c5ce45c9e4680a857603275482; fingerprint 38e6aee338afbfeae862971dcc7d97a9b1de91aaaada6efe293ba6f8649e9a75; candidate matched before and after testing.
- PID 23656 ShadowCore screen was read first; ClientBench PID 26476 was not used.
- R056 decision: APPROVED_WITH_LIMITS. R055-F01 is closed by Length skipping for 0-RTT/Handshake plus coalesced and truncation regressions.
- Evidence: fmt 0; new regression 1/0; wire 24/0/1; QUIC 34/0/6; exact release 1621/0/191; all exit 0. Retry/new-DCID, 0-RTT payload, natural multi-packet capture and PacketTunnel equivalence remain limited.

## R057 checkpoint (2026-10-04)

- Candidate bd950601503f4e085db22db1bbf8aaa724b1d709; fingerprint e23a6e07e1c68c95fa3f4866d27272e056cf027c602a46b115c7b999d48251cb; candidate matched before and after testing.
- PID 23656 ShadowCore screen was read first; ClientBench PID 26476 was not used.
- R057 decision: APPROVED_WITH_LIMITS. New encrypted multi-datagram test covers out-of-order CRYPTO and DCID-specific Initial secrets; synthetic encoder and decoder share RFC helper, so it is not independent peer evidence.
- Evidence: fmt 0; new test 1/0; wire 25/0/1; QUIC 35/0/6; exact release 1622/0/191; all exit 0. Real Retry control/Handshake/peer order, Mach-O and PacketTunnel equivalence remain limited.

## R058 checkpoint (2026-10-04)

- Candidate 0e9710b2062f4621167179be7e56c3876da95bbb; fingerprint 59531483db344c41fcfc03ba36b1bfdff0b8c943bbf5df0b1d6f28af751a7ddb; candidate matched before and after testing.
- PID 23656 ShadowCore screen was read first; ClientBench PID 26476 was not used.
- R058 decision: APPROVED_WITH_LIMITS. Real in-process quinn client/server captures decode server Initial ServerHello and Handshake EncryptedExtensions TP. AES-128-only, single server Initial, 1-RTT/Retry/peer order and PacketTunnel equivalence remain limited.
- Evidence: fmt 0; server-flight 1/0; wire 26/0/1; QUIC 36/0/6; release 1623/0/191; all exit 0.

## R059 checkpoint (2026-10-04)

- Candidate b86070aa4697ec864de67ba84d39e29ba85fc55b; fingerprint 60bcf50d0111613e6822b3466cc1079bd46f1ec0476a36c653c62b850508a89c; candidate matched before/after.
- PID 23656 read first; PID 26476 not used.
- R059 decision: APPROVED_WITH_LIMITS. Handshake packet protection now covers all three QUIC TLS suites with real negotiation and TP decode. Directional tests: fmt 0; server 1/0; wire 26/0/1; QUIC 36/0/6. Release run A flaked 1622/1/191 exit 101; same-code run B passed 1623/0/191 exit 0.
- Limits: 1-RTT, Retry, key update, natural server fragmentation, Mach-O and PacketTunnel performance equivalence.

## R060 checkpoint (2026-10-04)

- Candidate 7c3858d1febfd3a4d9b5fda910f74d68790d3ec3; fingerprint 8af1b295296132de2c7da2161e3445fc248e79a8c95e7516d26e6694910f441f; candidate matched before/after.
- PID 23656 read first; PID 26476 not used.
- R060 decision: APPROVED_WITH_LIMITS. Real Endpoint::retry produces Retry; reissued Initial DCID equals Retry SCID and decodes with current-flight key schedule across all three suites.
- Evidence: fmt 0; server 1/0; wire 26/0/1; QUIC 36/0/6; release 1623/0/191; all exit 0. Limits: 1-RTT/key update/natural fragmentation/interop/Mach-O/performance.

## R061 checkpoint (2026-10-04)

- Candidate 6b9c7af08b724f8882e92a9b6f827d2f3cd2e301; fingerprint 029740b91f497d44fb5218a9f4d825ec11e10b7ec5c87ac814bb0aab482ba131; candidate matched before/after.
- PID 23656 read first; PID 26476 not used.
- R061 decision: APPROVED_WITH_LIMITS. Server 1-RTT short-header HP/PN/AEAD decode found HANDSHAKE_DONE in all six suite/retry cases.
- Evidence: fmt 0; server 1/0; wire 26/0/1; QUIC 36/0/6; release 1623/0/191; all exit 0. Key update, client 1-RTT, natural fragmentation, interop, Mach-O/performance remain limited.

## R062 checkpoint (2026-10-04)

- Candidate f0c1beeadafcf95255612a5f5745fb02930a8cba; fingerprint 7a0b174321db32a1f5e1264ad8950d2862fb596f09d89aa0897a11c5ac6bee4c; candidate matched before/after.
- PID 23656 read first; PID 26476 not used.
- R062 decision: APPROVED_WITH_LIMITS. Bidirectional 1-RTT and one key update are wire-decoded across all three suites and Retry on/off.
- Evidence: fmt 0; server 1/0; wire 26/0/1; QUIC 36/0/6; release 1623/0/191; all exit 0. Limits: one update, implementation-specific HP behavior, interop, natural fragmentation, Mach-O/performance.

## R063 checkpoint (2026-10-04)

- Candidate baa22527d20edb221c6acb4f2a3e27068ebcd9c2; fingerprint ee796f93d3c01b8ce59421c2e8994dd698b627fe92a8213f4715995b12cf745f; candidate matched before/after.
- PID 23656 read first; PID 26476 not used.
- R063 decision: APPROVED_WITH_LIMITS. Remote-initiated plus local second key update gives two generations; both directions decode gen0/gen1/gen2 across all suites and Retry cases.
- Evidence: fmt 0; server 1/0; wire 26/0/1; QUIC 36/0/6; release 1623/0/191; all exit 0. Limits: third/concurrent update, loss races, old-secret rejection, cross-implementation HP, natural fragmentation, Mach-O/performance.

## R064 checkpoint (2026-10-04)

- Candidate 55ee8b5f47cc4f4737d966e55665146bb1412e81; fingerprint fc18f19d7bcb056fb2d030080ffa3dd916c81825b8d095853e03332a5c29afd8; candidate matched before/after.
- PID 23656 read first; PID 26476 not used.
- R064 decision: APPROVED_WITH_LIMITS. Three-generation alternating updates and a held gen1 datagram delivered after gen2 prove prev_crypto delayed handling.
- Evidence: fmt 0; server 1/0; wire 26/0/1; QUIC 36/0/6; release 1623/0/191; all exit 0. Limits: four-plus generations, concurrency, expired old-secret rejection, strict loss/retransmit, interop HP, natural fragmentation, Mach-O/performance.

## R065 checkpoint (2026-10-04)

- Candidate a7f1931c733afc65242a25ba4b4d96927e43c49e; fingerprint 9899ba642783ac05e35f7614afeda4560140770f8777b0dd393cc7531247168b; candidate matched before/after.
- PID 23656 read first; PID 26476 not used.
- R065 decision: APPROVED_WITH_LIMITS. Concurrent update, strict client-to-server loss ACK gap, and delayed prev_crypto packet ACK coverage are all wire asserted.
- Evidence: fmt 0; server 1/0; wire 26/0/1; QUIC 36/0/6; release 1623/0/191; all exit 0. Limits: expired old-secret reject, four-plus generations, cross-implementation HP, natural fragmentation, Mach-O/performance.

## R066 checkpoint (2026-10-04)

- Candidate d497094b8adfd1d560791014b23d561045915274; fingerprint c8cd4d2e626f770f3c27c5a1a1adaea392ebf4030aeb9c4e49da0e6a1df5ce07; candidate matched before/after.
- PID 23656 read first; PID 26476 not used.
- R066 decision: APPROVED_WITH_LIMITS. Four-generation bidirectional chain and expired gen2 key-discard rejection are wire asserted.
- Evidence: fmt 0; server 1/0; wire 26/0/1; QUIC 36/0/6; release 1623/0/191; all exit 0. Limits: fifth-plus generation, exact PTO boundary, cross-implementation HP, natural fragmentation, Mach-O/performance.

## R067 checkpoint (2026-10-04)

- Candidate 60260c51eee2d6b385ad65dc8ed78fc9235e8a21; fingerprint 73435ebf7befc734c4d6a8ae457d75e814e11db3d6c3a85d46c18e37a8ebeed6; candidate matched before/after.
- PID 23656 read first; PID 26476 not used.
- R067 decision: APPROVED_WITH_LIMITS. Real server Handshake CRYPTO naturally spans multiple packets/datagrams with offset continuation and successful TP reassembly; server Initial fragmentation is structurally unreachable and remains explicit.
- Evidence: fmt 0; server 1/0; wire 26/0/1; QUIC 36/0/6; release 1623/0/191; all exit 0.

## R068 checkpoint (2026-10-04)

- Candidate b0516897a2b12719dc1ac8a514eef8189624f362; fingerprint f6dd54072885632da80b55282b07059dcddc96b3b3345a155a534796aa298a6b; candidate matched before/after.
- PID 23656 read first; PID 26476 not used.
- R068 decision: APPROVED_WITH_LIMITS. Real 0-RTT ptype-1 STREAM decrypts and reaches server application stream via resumed conn-2.
- Evidence: fmt 0; 0-RTT 1/0; wire 27/0/1; QUIC 37/0/6; release 1624/0/191; all exit 0. Limits: rejection/requeue, anti-replay, cross-process ticket/interop, five-plus key generations, PTO, Mach-O/performance.

## R069 checkpoint (2026-10-04)

- Candidate 3996640086e975ce5e4e164255557bf1b50bb08b; fingerprint ce414d090912d19907fb9e24f4b2eb8543d50457d753363c98a09d811864a0e7; candidate matched before/after.
- PID 19428 read first; ClientBench PID 20416 not used.
- R069 decision: APPROVED_WITH_LIMITS. Real rejected 0-RTT is decoded then discarded; application rewrite on the same stream id reaches server once via 1-RTT.
- Evidence: fmt 0; 0-RTT 2/0; wire 29/0/1; QUIC 38/0/6; release 1625/0/191; all exit 0. Limits: server response to rejected early bytes, anti-replay, ticket persistence/interop, five-plus/PTO, HP, Mach-O/performance.

## R070 checkpoint (2026-10-04)

- Candidate c164e24bbee85ac246a802b6f86e1e3c844748b3; fingerprint fb1c4c1fa9228064669546eeb9de08c95eb821a769719960d54ec693a6d5a553; candidate matched before/after.
- PID 19428 ShadowCore read first; ClientBench PID 20416 not used.
- R070 decision: APPROVED_WITH_LIMITS. Rejection endpoint decodes ptype-1 but drops early stream state; application rewrite on same stream id reaches server once via 1-RTT.
- Evidence: fmt 0; 0-RTT 2/0; wire 29/0/1; QUIC 38/0/6; release 1625/0/191; all exit 0. Limits: server response to rejected early data, anti-replay, ticket persistence/interop, five-plus/PTO/HP, Mach-O/performance.

## R071 checkpoint (2026-10-04)

- Candidate 90ba484b4ecd2c477f0b4c67b05115d5a9ebdd3f; fingerprint 1fa9c7c14baef94f17c4b4a4ddd8bfce690164115ae857f78e24314fd4b5bf79; candidate matched before/after.
- PID 19428 read first; ClientBench PID 20416 not used.
- R071 decision: APPROVED_WITH_LIMITS. Stateless Ticketer cross-endpoint resume is real, but rustls omits max_early_data_size and blocks 0-RTT; replay flight has no ptype-1 and no early delivery.
- Evidence: stateless 1/0; 0-RTT 3/0; wire 29/0/1; QUIC 38/0/6; release initial 1624/2/191 with two unrelated flakes, isolated reruns green. Limits: custom true-stateless 0-RTT counterexample, cross-process persistence/interop, five-plus/PTO/HP, Mach-O/performance.

## R072 checkpoint (2026-10-04)

- Candidate 90ba484b4ecd2c477f0b4c67b05115d5a9ebdd3f; fingerprint 1fa9c7c14baef94f17c4b4a4ddd8bfce690164115ae857f78e24314fd4b5bf79; candidate matched before/after.
- PID 19428 read first; ClientBench PID 20416 not used.
- R072 decision: APPROVED_WITH_LIMITS. Stateless Ticketer resumes across endpoints but omits max_early_data_size, so no 0-RTT ptype-1 or early delivery; stateful accepted/rejected arms remain.
- Evidence: fmt 0; stateless 1/0; 0-RTT 3/0; wire 30/0/1; QUIC 39/0/6; release 1626/0/191; all exit 0. Limits: custom stateless 0-RTT counterexample, persistence/interop, five-plus/PTO/HP, Mach-O/performance.

## R073 checkpoint (2026-10-04)

- Candidate 0a8a6ba79a7bd61e3887f9437fcbb76126ba3a0f; fingerprint 5f8f87b2ec489aaf3484163a5a068acc44483caa84094b2dbed61b04c2e71325; candidate matched before/after.
- PID 19428 read first; ClientBench PID 20416 not used.
- R073 decision: APPROVED_WITH_LIMITS. Stateless Ticketer cross-endpoint resume omits max_early_data_size, so no 0-RTT ptype-1 or early delivery.
- Evidence: fmt 0; stateless 1/0; 0-RTT 3/0; wire 30/0/1; QUIC 39/0/6; release 1626/0/191; all exit 0. Prior R072 stale candidate is explicitly superseded.

## R074 checkpoint (2026-10-04)

- Current candidate 0a8a6ba79a7bd61e3887f9437fcbb76126ba3a0f; fingerprint 5f8f87b2ec489aaf3484163a5a068acc44483caa84094b2dbed61b04c2e71325; candidate matched before/after.
- PID 19428 read first; ClientBench PID 20416 not used.
- R074 decision: APPROVED_WITH_LIMITS. Stateless TicketRotator resumes without max_early_data_size, blocking 0-RTT ptype-1 and delivery.
- Evidence: fmt 0; stateless 1/0; 0-RTT 3/0; wire 30/0/1; QUIC 39/0/6; release 1626/0/191; all exit 0. Older R073 candidate was superseded and not reused.

## R075 checkpoint (2026-10-04)

- Candidate `8839dfd9023ab381153f6a803495c968ad2ce3ac`; fingerprint `65c297882726e9d711881349d0f75e5f136f497cf4f1a60f88a93fd3428c0d08`; candidate matched before and after testing.
- PID 4964 ShadowCore screen was read first; ClientBench PID 7320 was not used.
- R075 decision: APPROVED_WITH_LIMITS. Six-generation bidirectional key update and high packet-number truncated decode are covered by real encrypted wire tests. The decoder uses AEAD validation across adjacent packet-number windows and the probes pass a datagram-count expectation.
- Evidence: gate70 fmt 0; server-flight 1/0; wire 29/0/1; QUIC 39/0/6; release 1626/0/191; all exit 0.
- Limits: seven-plus generations, exact PTO boundary, cross-implementation HP, cross-process ticket persistence, Mach-O/PacketTunnel runtime and performance equivalence. All future compile/test runs must use the 70% CPU gate.

## R076 checkpoint (2026-10-05)

- Candidate `b6713fb12ba2d386cf2985acaf114eaa7474390e`; fingerprint `a1a2ace9849053fc78c84422c0ed36fe9126813a784cee09c7d8aad278c21501`; candidate matched before and after testing.
- PID 4964 ShadowCore screen was read first; ClientBench PID 7320 was not used.
- R076 decision: APPROVED_WITH_LIMITS. Eight generation-1 boundary probes are released at real server `poll_timeout()` deadlines after generation 2 is armed. The sentinel must be ACKed through `prev_crypto`; the first dropped probe brackets the 3×PTO key-discard deadline and all later probes remain unacknowledged.
- Evidence: gate70 fmt 0; server-flight 1/0; wire 29/0/1; QUIC 39/0/6; release initial 1624/2/191 exit 101, two unrelated failures isolated to 1/0 reruns exit 0.
- Limits: seven-plus generations, cross-implementation HP, cross-process ticket persistence, cross-implementation 0-RTT, Mach-O/PacketTunnel runtime and performance equivalence. All future compile/test runs must use the 70% CPU gate.

## R077 checkpoint (2026-10-05)

- Candidate `64b50b6644ef72365e6dffba385a075a75d85313`; fingerprint `2d1f0fe15aa77de70249c3bdebc5e27acdd941b7fc2291a08cd80f1c54a3b04c`; candidate matched before and after testing.
- PID 4964 ShadowCore screen was read first; ClientBench PID 7320 was not used.
- R077 decision: APPROVED_WITH_LIMITS. `SharedSessionCache` mirrors the IDA-observed process-lifetime `GCDLinkedMap` with a 64-peer MRU LRU; no cross-process persistence path is added. TLS 1.2 removal preserves peer recency and TLS 1.3 tickets.
- Evidence: gate70 fmt 0; debug TLS 38/1/4 exit 101 with an isolated timing-sensitive shutdown test; release targeted rerun 1/0 exit 0; release 1627/0/191 exit 0.
- Limits: seven-plus generations, cross-implementation HP, cross-implementation 0-RTT, Mach-O/PacketTunnel runtime and performance equivalence. All future compile/test runs must use the 70% CPU gate.

## R078 checkpoint (2026-10-05)

- Candidate `cd0ad7cafb69b35d91a8257f120c7cdd93db0818`; fingerprint `30ba6a6a7202c4d0d7bfdcb264cb9f08b16864dfb098169a0eca876b67a38a96`; candidate matched before and after testing.
- PID 4964 ShadowCore screen was read first; ClientBench PID 7320 was not used.
- R078 decision: APPROVED_WITH_LIMITS. Seven-generation bidirectional QUIC key-update wire coverage is green. `gate70.ps1` now enforces and prints the 14/20-core affinity mask inherited by cargo, rustc and tests.
- Evidence: gate70 fmt 0; server-flight 1/0; wire 29/0/1; QUIC 39/0/6; release 1627/0/191; all exit 0.
- Limits: cross-implementation HP, cross-implementation 0-RTT, Mach-O/PacketTunnel runtime and performance equivalence. All future compile/test runs must use the affinity gate.


## R079 checkpoint (2026-10-05)

- Candidate `1fda41a535a53d7ed892d4e61c190dcde0be8ce7`; fingerprint `e4a5498d8ee8dc15219a3e181fcde0f5a401834db658ec8d013c1c419956ccbc`; candidate matched before and after testing.
- PID 4964 ShadowCore screen was read first; ClientBench PID 7320 was not used.
- R079 decision: APPROVED_WITH_LIMITS. RFC 9001 Appendix A AES-128 Initial and ChaCha20 short-header packet-protection vectors assert keys, IVs, HP masks, headers, packet numbers and plaintext byte-for-byte, including the production `decode_1rtt` path.
- Evidence: gate70 fmt 0; RFC vectors 2/0; QUIC 40/0/6; release initial 1627/1/191 exit 101 with one unrelated rule timing failure isolated to 1/0 exit 0.
- Limits: cross-implementation 0-RTT, Mach-O/PacketTunnel runtime and performance equivalence. All future compile/test runs must use the affinity gate.

## R082 checkpoint (2026-10-06)

- Candidate `2a868f48c15a12d8bdb352ef1c9e176fd33a7f04`; fingerprint `9f8f002d2cb6ca9fcd34069b783abf7785578ba280eb63f44d7f12c16a3df720`; candidate matched before testing.
- PID 18428 ShadowCore screen was read first; ClientBench PID 27620 was not used.
- R082 decision: CHANGES_REQUESTED. Targeted quicgo 1/0 and fmt 0, but independent release 1627/2/192 exit 101; the two failures isolate to 1/0 reruns. Full release reproducibility remains unresolved.
- Required: preserve raw failures and obtain a same-tree full release exit 0 under the 70% affinity gate before approval.

## R083 checkpoint (2026-10-06)

- Candidate `2a868f48c15a12d8bdb352ef1c9e176fd33a7f04`; fingerprint `3b8c8591c730efdeb8a6356ea435ce18a73093c8227337c6373989056fe2813a`; candidate matched before and after testing.
- PID 18428 ShadowCore screen was read first; ClientBench PID 27620 was not used.
- R083 decision: APPROVED_WITH_LIMITS. Sequential same-tree release now passes 1629/0/192 exit 0; quicgo_interop 1/0; fmt 0; the two prior inbound failures isolate to 1/0 runs.
- Limits: Mach-O/PacketTunnel runtime and performance equivalence; ignored external-fixture tests. All future compile/test runs must use the affinity gate.

## R081 checkpoint (2026-10-06)

- Candidate `074be2049cb65a3d8db5c1ab8746fbb7ca4e152e`; fingerprint `1c015097ef7dc0da5c0d65bb24ff0861ff20dd83c19a5e82c0499639a80d7166`; candidate matched before testing.
- PID 18428 ShadowCore screen was read first; ClientBench PID 27620 was not used.
- R081 decision: CHANGES_REQUESTED. Targeted quicgo interop passes 1/0 and fmt passes, but three independent release runs returned 1622/7/191, 1618/11/192 and 1623/6/192, all exit 101. Failures drift across inbound/tunnel/UDP relay tests.
- Required: preserve raw failures, isolate individually under the affinity gate, and obtain a reproducible release exit 0 before re-review.

## R080 checkpoint (2026-10-06)

- Candidate `7ac4325542add24f236883bce9e659bb79464c39`; fingerprint `96122b8febf24d1cba6813c005ca3cf63c6a0ce96eff5ce47e8e619b9d29b0f0`; candidate matched before testing.
- PID 18428 ShadowCore screen was read first; ClientBench PID 27620 was not used.
- R080 decision: CHANGES_REQUESTED. Targeted quicgo interop 1/0 and fmt 0, but independent release runs returned 1622/7/191 exit 101 and 1618/11/192 exit 101. Targeted quicgo rerun passed 1/0; full release reproducibility remains unresolved.
- Required: stable-host rerun and individual isolation of every release failure under the 70% affinity gate before approval.

## R085 checkpoint (2026-10-08)

- Candidate a5f8db975151e15636aee1d0a7a486290b35c74b; fingerprint 0eed41be6b4e521e310aeedc4af75fd8e5d48cab31e4cc9ddef82a79dd16fc5d; candidate matched before review.
- PID 24372 ShadowCore screen was read first; ClientBench PID 12384 was not used.
- R085 decision: APPROVED_WITH_LIMITS. SS record batching/reads have deterministic byte/EOF tests and a real 8 MiB sing-box download; Mac R51 symptom was not reproduced on Windows and requires Mac rerun.
- Evidence: gate70 fmt 0; focused SS release 22/0/9 exit 0; ignored real-peer download 1/0 exit 0; all work under 14/20 affinity.
- Limits: Mac-specific EOF/1–3 MB/s cure unproven; PacketTunnel runtime/performance equivalence remains unverified.

## PT-AUDIT-20261012 — user-requested whole-project parity audit (in progress)

- Documentation: read the 79-file initial Markdown inventory. Current report is `docs/PACKETTUNNEL_PARITY_AUDIT_2026-10-12.md`; original inventory/hashes in the audit artifacts. Existing review approvals remain limited to their recorded candidates/scopes.
- New blocking claims: no complete PacketTunnel clone or original-performance parity. TLS fingerprint/REALITY/ECH actual handshakes, Tailscale data plane, MITM/per-flow JS, OpenConnect DTLS, provider control and Windows event-loop architecture retain explicit gaps.
- SS short-response read regressions reproduced (0/2, exit 101), repaired, and native/real sing-box verification recorded. Allocation/compaction pin: 32 records / 128 KiB, 0 steady allocations and 0 ciphertext-tail compaction, not end-to-end zero-copy.
- B0 accounting/completion defects fixed and three regressions passed. Do not reuse historical normalized CPU figures as speedups. Harness-PID and engine-PID scopes must remain separate.
- New scheduler/cancellation regressions: `late-and-kill-before.log`, 0 passed / 2 failed, exit 101. Native SS kill does not wake its parked duplicate; expired group probes publish late and consume another slot. IDA 0x10005352c's close flag 0x80 is the one-close contract. Repairs implemented; post-fix execution pending.
- Latest production A/B v5 source `d309d84af30622d83e3d235a18b1fdd79b786b35305d3417a3870f8c411725ea`: 112/112 verified U/D c1/c8 timed samples, two expected baseline keepalive failures, runner exit 1. Fixed latency medians 0.53/0.73 ms. Download c8 still regresses AES -10.4%, ChaCha -18.4%; CPU cycles/byte also higher. Performance finding remains OPEN.
- Serial full suite previously 1634/7/194, exit 101. A real test-infrastructure defect was found: DoQ peer spins on nonblocking recv and retains its worker up to testscale(90s). Receiver-owned stop/join and readiness waits are now implemented; exact-candidate full serial validation is running. Prior failures are not erased or called load-only without that result.
- Evidence directory: `core/artifacts/packet-tunnel-audit-2026-10-12`. Main branch retained; no commit/push/release claimed in this audit.

### Verified checkpoint — source 207175ce (2026-10-12)

- Initial documentation inventory fully read: 79 Markdown files. Current user-facing report: `docs/PACKETTUNNEL_PARITY_AUDIT_2026-10-12.md`; README refreshed.
- Full release with 14 test threads under 0x3FFF/BelowNormal: 1651 passed / 0 failed / 194 ignored, exit 0, 56.22s. `full-native-direct-recv-14.log/json`. Source 207175ce32d76ce25bcd96c5d6510bba0af8abac2c614cab10b9f964e20e22db.
- Current native Go-client SS U/D c1/c8 process matrix: 112/112 timed samples byte/digest/EOF verified; only the two expected OLD-exe keepalive timeouts fail, runner exit 1. Current keepalive medians AES0.605ms / ChaCha0.555ms. Current c8 downloads still regress against audit-before Windows: paired -6.5%/-6.9%; cycles/B 6.05->8.62 and6.63->8.70. This is NOT a PacketTunnel runtime comparison or a performance acceptance.
- Current release 11,778,048B /11.23MiB, SHA d1ba2454863ce2abdeadaa748e25e69ad03bc75510fcce5c4857446a399107c6. Import inspection exit0, no libunwind.dll; Wintun dependencies still apply.
- Implemented: SS timely short reads, FIN/header/truncation/error ordering, failed-tag scratch retirement, stack length decoding, deferred compaction, native recv into bounded Vec spare capacity, smaller transport lock scope, cancellable read facade; late/duplicate tester-result guard and Arc<Config> sharing; reliable B0 accounting/completion; DoQ/Brook fixture cleanup. Generic TLS/caller Read still has staging and the native wait loop still polls.
- Performance remains OPEN. Same-HANDLE blocking recv does not wake promptly on local shutdown; do not revert to blocking recv based only on Arc. WSARecv OVERLAPPED + CancelIoEx probe worked (~0.23ms cancellation) but is NOT integrated. Future implementation must cancel AND drain every outstanding request before any borrowed buffer/OVERLAPPED lifetime ends, preserve timeouts/nonblocking mode, and undergo full validation/A-B.
- Major TLS fingerprint/REALITY/ECH, Tailscale data-plane, MITM/JS, OpenConnect DTLS/provider-control and original Apple performance gaps remain. Cross.sh root and Bash CRT flags still need repair; SDKs exist. Goal is active, no complete/acceptance claim, no commits/pushes in this audit.
