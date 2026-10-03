## R044 — A98–A126 与后续提交的覆盖账本仍不完整

review_id: R044
task_id: post-R043-package-and-commit-ledger
decision: CHANGES_REQUESTED
reviewed_branch: main
reviewed_head: 6db0cce6bc5dda8d9f47b331202cd86beafc0168
candidate_head: 061531f437301070e845b2ca78e6ba3d521220a7
reviewed_fingerprint: b376ab1bfb5fb9e2523b968e48721350cbb70cfcb9a64d38479746090cc5cc9d
candidate_fingerprint: b376ab1bfb5fb9e2523b968e48721350cbb70cfcb9a64d38479746090cc5cc9d
reviewed_state: main source stable before and after bounded inventory review; candidate fingerprint matches but candidate HEAD/status is stale after R011

### Evidence

- `core/artifacts/a98_a126_inventory.txt` records only explicit numbered subjects for A107, A108 and A109 (plus A127); A98–A106 and A110–A126 have no status reference or dedicated implementation record. Ledger mentions are not package identity or acceptance evidence.
- `coordination/REVIEW_FEEDBACK.md` and `coordination/ULTIMATE_AUDIT.md` have no dedicated, per-number disposition for A98–A126. A number appearing in a finding or aggregate range cannot establish implementation, merge, unsupported, or intentionally-unused status.
- `core/artifacts/late_commit_inventory.txt` contains 156 non-merge commits dated 2026-09-30 through 2026-10-02. The set includes performance-sensitive changes (`ef6688c3` response-pump fast path, `92de6eee` socket-option parity, `2ca2c49d` remote-read semantics, `c1f912af` relay/W4 harness, `d0fc3f51` whole-flow kill, `aae684de` backend-close wakeup) and protocol/interop changes. Their presence in Git does not map them to an accepted review scope.
- `python coordination/probe.py` exit 0 confirms `main` at the reviewed head and source fingerprint above. `cargo fmt --manifest-path .\\core\\Cargo.toml -- --check` could not execute because `cargo` is not on this host PATH; formatting remains unverified in this turn.

### R044-F01 · P1 · package identity and disposition gap

**Trigger:** any claim that the post-R043 project has complete package coverage while A98–A126 remain without an accountable row.

**Impact:** the audit cannot distinguish implemented code, intentionally unsupported PacketTunnel surfaces, unused numbering, and code covered by a different cross-cutting review. Earlier approvals cannot be inherited by later source changes.

**Required correction:** add a machine-readable or tabular row for every A98–A126 number with: package identity (or explicit unused/unsupported disposition), implementation commit(s) and files, PacketTunnel/IDA anchors, focused tests/artifacts and exit codes, performance relevance, and the review ID that accepts or rejects it. If several numbers are aliases or one cross-cutting change, state the invariant and list every number explicitly.

### R044-F02 · P1 · late source commits are not mapped to review scope

**Trigger:** any release or “complete clone” claim that relies on the 2026-09-30–2026-10-02 source history without a commit-to-scope map.

**Impact:** the user’s required properties (few copies, few locks, low memory, high throughput and small footprint) are affected by changes that have no bounded review identity. Functional tests alone do not prove performance equivalence.

**Required correction:** map all 156 late commits, individually or in explicitly justified groups, to a package/cross-cutting scope and review ID. Include changed files, PacketTunnel evidence, focused verification, and whether the commit changes a hot path. Keep W4 benchmark acceptance separate from functional package acceptance; do not claim PacketTunnel performance parity without same-harness raw samples.

### Next steps

Devin must refresh `DEVIN_STATUS.md` and deliver the ledger/artifacts with a new candidate fingerprint. Codex will then review the corrected inventory and separately audit the performance-critical commit groups. R013-F01 (Tailscale), R034-F01 (portability), R036-F01 (A55), R037-F01 (W4), R038-F01, R040-F01, R041-F01, and R042-F01 remain open until their stated evidence is closed.
review_id: R035
task_id: A89-and-inventory
decision: APPROVED_WITH_LIMITS
reviewed_branch: main
reviewed_head: 708868ed74ec8a13361066cc5cedc4f988c33dc4
candidate_head: 061531f437301070e845b2ca78e6ba3d521220a7
reviewed_fingerprint: b376ab1bfb5fb9e2523b968e48721350cbb70cfcb9a64d38479746090cc5cc9d
candidate_fingerprint: b376ab1bfb5fb9e2523b968e48721350cbb70cfcb9a64d38479746090cc5cc9d
reviewed_state: source stable before and after review; candidate_matches=true

## R043 — bounded performance-path fidelity review

review_id: R043
task_id: performance-path-fidelity
decision: APPROVED_WITH_LIMITS
reviewed_branch: main
reviewed_head: 070616bed5211712c55aac3b0d5cc4837c13d5a5
candidate_head: 070616bed5211712c55aac3b0d5cc4837c13d5a5
reviewed_fingerprint: b376ab1bfb5fb9e2523b968e48721350cbb70cfcb9a64d38479746090cc5cc9d
candidate_fingerprint: b376ab1bfb5fb9e2523b968e48721350cbb70cfcb9a64d38479746090cc5cc9d
reviewed_state: current main; source stable during this bounded static/IDA review

### Evidence

- Windows `core/src/inbound/mod.rs` response pump has an explicit unarmed fast path that calls `client.write_all(&buf[..n])` directly. It does not first create a `Vec` or copy the received slice; rewrite-enabled arms remain separate and may materialize transformed message data.
- PacketTunnel `-[DLWProxyStream socket:didReadData:withTag:]` at `0x100196140` was decompiled. Its `-11`/`-16`/pipeline arms dispatch based on flags and tags, parse or append pending data only when required, and route ordinary data through the local processing path. This supports the Windows separation between direct write-through and rewrite/pipeline handling.
- PacketTunnel string/xref search finds `nodelay` and `acknodelay` configuration fields but no `TCP_NODELAY` setter symbol or string. The Windows late commit `92de6eee` removes production TCP_NODELAY calls, matching the observable binary surface.

### Decision and limits

The bounded source-shape and behavior claims are accepted. This does **not** approve the user’s requested performance equivalence: no CPU/RSS/throughput/latency result was produced here, and the static counts in `audit_hotpath_counts.json` still show many other allocation/lock/flush sites. W4 must measure direct, SOCKS5, SS, TLS/QUIC and concurrency cells with raw samples before any “少内存/少锁/少复制/小钢炮” claim.

## R042 — post-R011 source commits exceed the numbered package ledger

review_id: R042
task_id: post-R011-commit-inventory
decision: CHANGES_REQUESTED
reviewed_branch: main
reviewed_head: cfa737bbf5c71db30f657247ca765c3b5485bc0a
candidate_head: cfa737bbf5c71db30f657247ca765c3b5485bc0a
reviewed_fingerprint: b376ab1bfb5fb9e2523b968e48721350cbb70cfcb9a64d38479746090cc5cc9d
candidate_fingerprint: b376ab1bfb5fb9e2523b968e48721350cbb70cfcb9a64d38479746090cc5cc9d
reviewed_state: current main; source stable during this bounded inventory review

### R042-F01 · P1 · substantial late source work is not mapped to package/review scope

**Evidence:** `core/artifacts/late_commit_inventory.txt` records **156 non-merge commits** from 2026-09-30 through 2026-10-02. The list includes source changes for SS2022/+114/+117, ECH and ALPN, socket lifecycle and connect deadlines, policy feedback, HTTP/inbound rewrite and zero-copy relay paths, AnyTLS/VLESS-ENC, QUIC/UDP interop, KCP/Sudoku/UoT, and W3/W4 harness work. The formal package table and review headings do not provide a one-to-one disposition for this late commit set; several entries have only status notes or are outside any A-number heading.

**Impact:** passing reviews for earlier packages cannot be assumed to cover later source changes. The requested “all later SWE-2 work audited” claim remains unproven even where the code has tests or IDA notes. The late commits also contain the performance-critical paths that matter to the user (copy avoidance, socket scheduling, lock/flush behavior), so a functional package table alone is insufficient.

**Required next step:** create a commit-to-scope map for every late commit: package ID or explicit cross-cutting scope, source files, PacketTunnel/IDA evidence, tests, performance relevance, and review ID. Group commits only when the grouping has a stated invariant and shared evidence. Keep W4 performance claims separate from functional approvals.

**Artifact:** `core/artifacts/late_commit_inventory.txt` is the reproducible starting list generated from `git log --all --no-merges --since 2026-09-30 --until 2026-10-02`.

## R041 — A131–A140 late fidelity and interop evidence

review_id: R041
task_id: A131-A140
decision: CHANGES_REQUESTED
reviewed_branch: main
reviewed_head: 8f6a356becdcba32292bc78daddf20b63650f06d
candidate_head: 8f6a356becdcba32292bc78daddf20b63650f06d
reviewed_fingerprint: b376ab1bfb5fb9e2523b968e48721350cbb70cfcb9a64d38479746090cc5cc9d
candidate_fingerprint: b376ab1bfb5fb9e2523b968e48721350cbb70cfcb9a64d38479746090cc5cc9d
reviewed_state: current main; source stable during this bounded ledger review

### Bounded conclusions

- **A132 — APPROVED_WITH_LIMITS:** Devin's recorded evidence identifies PacketTunnel KCP anchors `+[DLWKcpConfig configWithDictionary:]` (`0x1003F3878`), `-[DLWKcpSession kcpInput:length:]` (`0x10016F40C`), `kcpUpdate` (`0x10016F0B0`), and the FEC group semantics. The status records 5 FEC regressions and `kcptun` 17/17 green after fixing group consumption, 30-second sweep gating, asymmetric paws behavior, direct/recovered length handling, and empty-default parsing. This is accepted as a bounded KCP/FEC fidelity review; no general performance approval follows.
- **A133 — APPROVED_WITH_LIMITS:** scheduler leeway and UoT/stream teardown behavior are documented as non-wire/lifecycle contracts, with the status recording no divergence. The dead `removeAnyStreams` selector must not be treated as a required Windows feature.
- **A135/A136 — APPROVED_WITH_LIMITS:** status records 17/17 sing-box TCP/UDP cells, then identifies the H3 DATAGRAM setting as the real hy2 UDP failure and records the fix plus 10/10 serial and 8/8 parallel clean rounds. This is independent interop evidence for the exercised cells, not PacketTunnel performance proof.
- **A139 — already covered by R039:** Snell live-IDA method-level review and A139 low-socket review are not silently duplicated here.
- **A140 — APPROVED_WITH_LIMITS:** status records a 28/28 ignored-test interop matrix and rechecks the W3 harness. The matrix is useful evidence but contains no per-cell raw artifact in the current audit package and overlaps W3/R012 for the admin portion.

### R041-F01 · P1 · A131/A134/A137/A138 and package boundary are not independently dispositioned

**Evidence:** reachable history contains an A131 Sudoku lifecycle/B0 record, A134 full-class cross-check, A137 second-admin-run status, and later A139/A140 notes, but the formal package table and review feedback do not give A131, A134, A137, or A138 separate package decisions. A137's administrator material is already within the R012 W3 decision and should be linked rather than counted as a new protocol approval. A131/A134/A138 need explicit identity, source locations, PacketTunnel anchors, tests, and either a dedicated review or an explicit “process/status only” disposition.

**Required next step:** add a stable A131–A140 disposition table that separates protocol behavior from harness/status work, links A137 to R012, identifies whether A138 exists, and stores the raw 28-cell matrix if A140 is intended as an acceptance artifact. Do not extend the bounded A132/A133/A135/A136 conclusions to unlisted package numbers.

**Limits:** the A132/A133/A135/A136/A140 conclusions above rely partly on committed `DEVIN_STATUS.md` transcripts; they are not a substitute for rerunning every historical command under the current toolchain.

## R040 — A95 certificate identity/pinning and A96 ShadowTLS

review_id: R040
task_id: A95-A96-plus-inventory
decision: CHANGES_REQUESTED
reviewed_branch: main
reviewed_head: fa78da8977acb8e7cca0373799d334ddc257d691
candidate_head: fa78da8977acb8e7cca0373799d334ddc257d691
reviewed_fingerprint: b376ab1bfb5fb9e2523b968e48721350cbb70cfcb9a64d38479746090cc5cc9d
candidate_fingerprint: b376ab1bfb5fb9e2523b968e48721350cbb70cfcb9a64d38479746090cc5cc9d
reviewed_state: current main; source stable during this bounded review

### A95 — certificate identity and SHA-256 pinning

**IDA evidence:** PacketTunnel contains `DLWCert` parsing and PKCS#12 methods (`0x10018EDB4`, `0x10018F864`, `0x10018FD20`), `-[NSString hexToPinSHA256Data]` at `0x100125B28`, and `OpenSSLCertVerifyPinSHA256` at `0x100232008`.

**Windows evidence:** `core/src/tls.rs` implements client certificate loading, pin parsing, and presented-chain DER SHA-256 matching. `cargo test --manifest-path .\core\Cargo.toml --bin shadowcore tls::tests -- --test-threads=1` produced a first transient result of 36 passed/1 failed/4 ignored; an immediate rerun produced **37 passed/0 failed/4 ignored**.

**Decision:** APPROVED_WITH_LIMITS for the tested parser/verifier contract. Limits: the transient failure must be diagnosed if it recurs; ignored peer legs and live certificate-store/PKCS#12 integration are not covered by this result; this is not a portability or performance approval.

### A96 — ShadowTLS v2/v3 mimic transport

**IDA evidence:** PacketTunnel exposes `GCDShadowTLSParser` initialization, handshake, read/write, frame parsing, TLS-13 capability, alert and application-data verification methods (`0x1002353B8` through `0x1002363C4`), plus `GCDAsyncSocket ssl_shadowtls_handshake` at `0x100220930`.

**Windows evidence:** `shadowtls::tests` executed with the project Windows environment: **10 passed, 0 failed, 2 ignored**. The ignored tests require a sing-box peer and are not silently treated as pass. The implementation wires ShadowTLS through SS, Trojan, VMess, Snell, SSH, SSR and related backend paths.

**Decision:** APPROVED_WITH_LIMITS for the parser/framing contracts and exercised wiring. Limits: the two external sing-box legs remain unverified in this run; no full deployment matrix or performance equivalence follows.

### R040-F01 · P1 · A97 and A107–A109 still lack independent package decisions

**Evidence:** A97 appears as a status-only route-composition note (`setupIPSettings`/`[General]` route keys), while A107 (app-message action table), A108 (full-suite/flaky-load report), and A109 (rewrite-manager actions parked in MITM/script tier) appear in reachable history/status but have no dedicated Codex review entry and no row in the formal package table. Their existence does not establish that each package is unsupported or correct.

**Required next step:** add PacketTunnel evidence, implementation locations, focused tests and explicit disposition for A97 and A107–A109. If A109 is intentionally outside the Windows release scope, record that as an explicit unsupported feature with the corresponding PacketTunnel gap.

## R039 — A127 parser consult gate and A139 low-socket sweep

review_id: R039
task_id: A127-A139-followups
decision: APPROVED_WITH_LIMITS
reviewed_branch: main
reviewed_head: 336e9e44af0591e264453a514bb99672a81fd9b0
candidate_head: 336e9e44af0591e264453a514bb99672a81fd9b0
reviewed_fingerprint: b376ab1bfb5fb9e2523b968e48721350cbb70cfcb9a64d38479746090cc5cc9d
candidate_fingerprint: b376ab1bfb5fb9e2523b968e48721350cbb70cfcb9a64d38479746090cc5cc9d
reviewed_state: current main; source stable during this bounded review

### A127 — ordered parser events and response consult gate

**IDA evidence:** `-[DLWTcpStream updateRequestInfo]` at `0x100180294` clears flags `0x2` and `0x4`, sets `0x800000`, and snapshots last URL/host/port. `-[DLWTcpStream processPipelineLocalData:]` at `0x1001810B8` gates parsing on flags `0x10`/`0x1048`, handles MITM/parser paths, forwards raw data when the pipeline gate does not apply, and only performs the pipeline continuation when the parser consumed the complete input. `-[DLWProxyStream updateRequestInfo]` at `0x100192410` clears `0x40` and `0x1000000` while snapshotting last host/URL/port.

**Windows evidence:** `coordination/DEVIN_STATUS.md` records the ordered `Begin`/`Complete`/`Upgrade`/`Short` event tracker, the remote-chunk + response-complete `-4` gate, continuation `-11` behavior, raw poison latch, and parser reset. The executed command `cargo test --manifest-path .\core\Cargo.toml --bin shadowcore inbound:: -- --test-threads=1` exited 0 with **81 passed, 0 failed, 0 ignored**.

**Decision:** approved for the reviewed parser/consult contracts. Limits: the test is a Windows loopback/unit suite, not a full external HTTP proxy matrix; the recorded intermittent loopback tail stall remains an environment limitation; no performance equivalence follows.

### A139 — `DLWLowSocket forwardUdpPacket:domain:` fidelity sweep

**IDA evidence:** `-[DLWLowSocket forwardUdpPacket:domain:]` at `0x1000255D4` retains packet and domain, captures a weak self, and calls `dispatch_async` on the socket queue. Its block `sub_1000256EC` at `0x1000256EC` loads weak self, checks `isIPv6Packet`, then calls `sendUdpPacket6:domain:` or `sendUdpPacket:domain:` inside an autorelease pool. The artifact `core/artifacts/fidelity/A139_lowsocket.md` correctly describes this as queue plumbing rather than a new wire format.

**Decision:** approved with limits for this method-level fidelity claim. Limits: no Windows runtime test proves the full WireGuard/lwIP low-socket data plane; the artifact explicitly leaves feature-level gaps (Tailscale data plane, OpenConnect DTLS, MITM) open. `DLWPacketTunnelProvider` is macOS provider glue and remains outside the Windows equivalence scope.

### Unresolved scope

R039 does not close R038-F01. A95–A126 still require package identity/disposition, and any additional A127/A139 surfaces beyond the reviewed contracts need their own evidence. R013-F01, R034-F01, R036-F01, and R037-F01 remain open.

## R038 — package inventory ends at A94 while later work is present

review_id: R038
task_id: package-inventory
decision: CHANGES_REQUESTED
reviewed_branch: main
reviewed_head: c4196340fc179f9da696c688e8c1da033bf9a97e
candidate_head: c4196340fc179f9da696c688e8c1da033bf9a97e
reviewed_fingerprint: b376ab1bfb5fb9e2523b968e48721350cbb70cfcb9a64d38479746090cc5cc9d
candidate_fingerprint: b376ab1bfb5fb9e2523b968e48721350cbb70cfcb9a64d38479746090cc5cc9d
reviewed_state: current main; source stable during this bounded inventory audit

### R038-F01 · P1 · later A-package work is outside the formal audit ledger

**Trigger:** claim that all post-R011/post-SWE-2 work has been audited while the formal package table stops at A94.

**Evidence:** a current package-number scan found A1–A94 in `coordination/ULTIMATE_AUDIT.md`, but `coordination/DEVIN_STATUS.md` contains a later `A127 follow-up 9` implementation note (ordered parser events and the `-4` consult gate), and `core/artifacts/fidelity/A139_lowsocket.md` contains an A139 low-socket sweep. `coordination/REVIEW_FEEDBACK.md` has no dedicated review entry for A127 or A139. The same scan found no formal package headings or accountable rows for A95–A126. These are current repository facts; they do not prove that every number in the gap represents a feature, but they do prove that the inventory boundary is not documented.

**Impact:** the ultimate audit cannot claim complete coverage after A94. Later implementation notes may contain meaningful PacketTunnel surfaces, and an undocumented A95–A126 gap makes it impossible to distinguish reviewed packages, merged packages, intentionally skipped packages, and unreviewed work. A127/A139 functionality must not inherit approval from the A1–A94 reviews.

**Required next step:** create a stable package disposition table for A95–A139. For every number, record package identity, implementation files/commit, PacketTunnel/IDA evidence, tests, and a dedicated review ID; or explicitly record merged/unsupported/number-unused with evidence. Review A127 and A139 separately against the binary before claiming approval. Preserve the existing A1–A94 decisions and do not silently extend their scope.

**Unverified:** the worker may have an external handover document defining numbers not committed to this repository. Until that mapping is imported or recovered, R038-F01 remains open.

## R037 — W4-001 B0 performance evidence is incomplete

review_id: R037
task_id: W4-001
decision: CHANGES_REQUESTED
reviewed_branch: main
reviewed_head: 7a60f3bdbb8e525e72d0fddd049b0f1a8bd5014b
candidate_head: 7a60f3bdbb8e525e72d0fddd049b0f1a8bd5014b
reviewed_fingerprint: b376ab1bfb5fb9e2523b968e48721350cbb70cfcb9a64d38479746090cc5cc9d
candidate_fingerprint: b376ab1bfb5fb9e2523b968e48721350cbb70cfcb9a64d38479746090cc5cc9d
reviewed_state: current main; source stable during this bounded artifact audit

### R037-F01 · P1 · B0 is not the required fixed W4 baseline

**Trigger:** treating `core/artifacts/w4-b0/b0-run.log` as completion of W4-001 or as evidence of PacketTunnel performance equivalence.

**Evidence:** the only W4 artifact currently present is `b0-run.log` (17,552 bytes, timestamped 2026-10-01). `core/src/bench.rs` documents and implements each B0 cell as one warm-up plus three timed runs; the log contains competitor/SS loopback cells such as `sing-box-aes-256-gcm`, `xray-aes-256-gcm`, and `ss-chacha20`, but no complete direct-baseline table. The log ends with one aggregate `proc cpu_ms=11000 ws_kib=12608 peak_ws_kib=26024 handles=354`, without per-cell steady/peak RSS, connection counts, process exit codes, or machine metadata. No raw JSON/CSV exists under `core/artifacts/w4-b0`.

**Impact:** the artifact is useful component evidence, but it cannot support the required W4 decision: fixed build identity, direct/SOCKS5/SS/TLS-or-VLESS/QUIC-UDP matrix, concurrency 1 and 8, warmup plus at least 7 timed runs, throughput/TTFB/CPU seconds per GiB, RSS/handles/connections/exit codes, median/p95, or same-harness PacketTunnel comparison. Existing values must not be promoted to “same performance” or “small steel cannon” proof.

**Required next step:** deliver W4-001 as a separate stable candidate. Preserve this B0 log, add a fixed build identity and machine metadata, direct baseline, all required protocol/concurrency cells, at least seven timed samples per cell, raw JSON/CSV plus summary, per-process CPU/RSS/handles/connections/exit codes, and a source-level hotspot inventory. If PacketTunnel cannot run on Windows, mark that comparison cross-platform unavailable and keep the tables separate.

**Unverified:** the worker may have additional logs outside the repository; only committed/reachable artifacts count for this audit.

## R036 — A55 inventory reconciliation

review_id: R036
task_id: A55-inventory
decision: CHANGES_REQUESTED
reviewed_branch: main
reviewed_head: e2090b3c09a23c0754297435e81af87d25866273
candidate_head: e2090b3c09a23c0754297435e81af87d25866273
reviewed_fingerprint: b376ab1bfb5fb9e2523b968e48721350cbb70cfcb9a64d38479746090cc5cc9d
candidate_fingerprint: b376ab1bfb5fb9e2523b968e48721350cbb70cfcb9a64d38479746090cc5cc9d
reviewed_state: current main; source stable during this bounded audit

### R036-F01 · P1 · A55 has no accountable implementation or disposition

**Trigger:** claim that every numbered autonomous package through A94 has been audited, while the A55 number remains absent from the Windows source inventory, status ledger, review headings, and reachable Git history.

**Evidence:** `rg -n -i "A55|a55"` over `coordination`, `core/src`, and `core/scripts` found no package implementation or evidence heading; `git log --all --grep="A55"` found no A55 commit. The only current A55 references are the prior R035 warning and this reconciliation. No `A55` source symbol or dedicated artifact exists. This is an inventory conclusion, not a claim that the numbered feature is unimplemented: the package may have been merged into another package or omitted from the handover.

**Impact:** the audit cannot make a complete package-by-package equivalence claim because one numbered package has no owner, scope, PacketTunnel evidence, implementation locations, or acceptance result. A55 must remain unresolved until its identity is recovered or explicitly scoped out.

**Required next step:** Devin must add one stable disposition: (a) identify the package covered by A55, its implementation commit/files, PacketTunnel symbols/evidence, and focused tests, followed by a new candidate; (b) document that A55 was intentionally merged into named packages and provide the combined evidence; or (c) document that A55 is unsupported/omitted and record the resulting feature limitation. Do not renumber later packages or mark A55 approved by absence.

**Unverified:** the handover may contain an external A55 description not present in the repository. Until that source is supplied or recovered, R036-F01 remains open.

## R035 — A89 TcpMaxReadLength.v2 and explicit A55 disposition

### A89 evidence

- Commit `1be208ce8df000c8e0b248e6a22fa00bcaca6c2b` adds `TunConfig.tcp_max_read_length`, `Tunnel::set_max_read_length`, and the far-side read cap `min(cap, CHUNK)` with zero as the unbounded default.
- PacketTunnel IDA `-[DLWTcpTunnel maxReadLength]` at `0x1000bb054` returns the stored `_maxReadLength`, and `-[DLWTcpStream initWithTCP:host:maxReadLength:flags:]` at `0x10017d358` passes the max-read value into the TCP stream before wiring the receive callbacks. This matches the claimed propagation contract.
- `cargo test --bin shadowcore a_set_max_read_length_delivers_in_smaller_reads -- --test-threads=1` — exit 0; **1 passed, 0 failed**.

### Limits

- This proves the cap and data integrity in the local tunnel harness. It does not prove cross-backend throughput, allocation reduction, or PacketTunnel performance parity; those remain W4.
- The app-group persistence/host integration surrounding the binary's `TcpMaxReadLength.v2` key is represented by the project config key and is not exercised against the original host application.

### A55 disposition

No A55 heading, commit, source symbol, or evidence is present in the current Windows status, ledger, or reachable history. A55 is therefore **UNRESOLVED / inventory gap**, not silently approved. Devin must identify whether the number was skipped, merged into another package, or lost from the handover, and add a bounded evidence entry.

### Verdict

A89 is **APPROVED_WITH_LIMITS** for the verified read-cap contract. A55 remains open and blocks a claim that every numbered package has been accounted for.
review_id: R034
task_id: P1-portability
decision: CHANGES_REQUESTED
reviewed_branch: main
reviewed_head: e87bda87e3990f8d173cd5e0053e0226b3d799fb
candidate_head: 061531f437301070e845b2ca78e6ba3d521220a7
reviewed_fingerprint: b376ab1bfb5fb9e2523b968e48721350cbb70cfcb9a64d38479746090cc5cc9d
candidate_fingerprint: b376ab1bfb5fb9e2523b968e48721350cbb70cfcb9a64d38479746090cc5cc9d
reviewed_state: source stable before and after review; candidate_matches=true

## R034 — portability claim is not reproducible from the current Windows audit environment

### R034-F01 (P1): contradictory and non-reproducible non-Windows build evidence

**Trigger:** `DEVIN_STATUS.md` contains both a claim that Android/OHOS and multiple cross targets completed successfully and a later statement that Android is blocked on the NDK/sysroot while OHOS has not passed a real sysroot build. A fresh run from `core` with the project Windows environment and installed targets produced:

- `cargo check --target x86_64-unknown-linux-gnu` — exit 1; `ring` could not find `x86_64-linux-gnu-gcc`.
- `cargo check --target aarch64-unknown-linux-musl` — exit 1; `ring` could not find `aarch64-linux-musl-gcc`.
- `cargo check --target aarch64-apple-darwin` — exit 1; `ring` failed on missing `TargetConditionals.h`.
- `cargo check --target aarch64-linux-android` — exit 1; the invoked clang lacked the Android sysroot and could not find `assert.h`.
- `cargo check --target aarch64-unknown-linux-ohos` — exit 1; the invoked compiler lacked an OHOS sysroot and could not find `assert.h`.

These commands were executed after sourcing `core/scripts/windows-env.ps1`; no Mac tree or analysis files were modified.

**Impact:** portability is not proven, and the contradictory status can cause downstream agents to treat unverified platforms as complete. This does not show a Windows functional defect; it blocks the portability acceptance row and any claim of a verified five-platform build matrix.

**Required fix:** Devin must reconcile the status into one evidence table per target, include exact wrapper/toolchain/sysroot commands and raw logs from the environment where each target actually succeeds, and mark any target that cannot be reproduced as unverified. Keep the row open until the logs and exit codes are reproducible. Do not change business code merely to make the Windows host cross-check pass.

### Verdict

Portability remains **CHANGES_REQUESTED**. Windows functionality and protocol package approvals are unaffected, but the P1 portability row cannot be marked approved.
review_id: R033
task_id: A1-A17
decision: APPROVED_WITH_LIMITS
reviewed_branch: main
reviewed_head: 17c8352df1dc9be0649740facc69aea32f3ccbd5
candidate_head: 061531f437301070e845b2ca78e6ba3d521220a7
reviewed_fingerprint: b376ab1bfb5fb9e2523b968e48721350cbb70cfcb9a64d38479746090cc5cc9d
candidate_fingerprint: b376ab1bfb5fb9e2523b968e48721350cbb70cfcb9a64d38479746090cc5cc9d
reviewed_state: source stable before and after review; candidate_matches=true

## R033 — A1–A17 foundational control, proxy, obfs, VMess/VLESS, Snell, DoH and UoT cluster

This closes a bounded functional audit of the early autonomous packages using the PacketTunnel evidence recorded in `DEVIN_STATUS.md`, the existing W0–W3 review records, the current source, and targeted Windows tests. It does not convert ignored peer legs into accepted evidence.

### Risk-matched commands and results

- `cargo test --bin shadowcore control:: -- --test-threads=1` — exit 0; **12 passed, 0 failed**.
- `cargo test --bin shadowcore ws:: -- --test-threads=1` — exit 0; **9 passed, 0 failed**.
- `cargo test --bin shadowcore obfs:: -- --test-threads=1` — exit 0; **24 passed, 0 failed**.
- `cargo test --bin shadowcore doh:: -- --test-threads=1` — exit 0; **4 passed, 0 failed**.
- `cargo test --bin shadowcore vmess:: -- --test-threads=1` — exit 0; **48 passed, 0 failed, 33 ignored**.
- `cargo test --bin shadowcore snell:: -- --test-threads=1` — exit 0; **38 passed, 0 failed, 31 ignored**.
- `cargo test --bin shadowcore mux_cool:: -- --test-threads=1` — exit 0; **14 passed, 0 failed**.
- `cargo fmt --check` — exit 0.

The current source also contains the A1 control dispatcher, A2/A3/A4 datagram routes, A5 DoH, A6/A6-continued/A7/A9 Snell families, A8 SOCKS/HTTP proxy, A10 Brook, A11 common HTTP obfs, A12 WebSocket, A13/A14 VMess/VLESS obfs and A15/A17 SS transport paths described in the status evidence. The earlier R003/R005/R007/R012 stage reviews remain the authoritative stage evidence for build, integrity, interop and Wintun.

### Evidence limits

- Many external Xray, sing-box, Go and Python peer legs are `#[ignore]` or environment-gated. They remain claims requiring the recorded peer command; this review accepts the local contracts and available independent evidence without treating skipped legs as green.
- The real raw-socket or privileged paths, including the control-port platform integration and W3 administrator leg, are covered by their separate stage findings and are not reopened here.
- No A1–A17 package is a performance approval. Copy count, lock contention, CPU/RSS, allocations and binary footprint remain W4 work.
- No new source finding was raised against the stable candidate; A83/Tailscale and the unverified portability/performance rows remain open.

### Verdict

A1–A17 are **APPROVED_WITH_LIMITS** for the bounded functional and PacketTunnel-contract evidence available at this fingerprint. Peer-complete parity and performance parity remain unproven wherever tests are ignored or W4 data is absent.
review_id: R032
task_id: A67
decision: APPROVED_WITH_LIMITS
reviewed_branch: main
reviewed_head: 1e18a6e6e0d6654152ba93de7680179b6884c461
candidate_head: 061531f437301070e845b2ca78e6ba3d521220a7
reviewed_fingerprint: b376ab1bfb5fb9e2523b968e48721350cbb70cfcb9a64d38479746090cc5cc9d
candidate_fingerprint: b376ab1bfb5fb9e2523b968e48721350cbb70cfcb9a64d38479746090cc5cc9d
reviewed_state: source stable before and after review; candidate_matches=true

## R032 — A67 ICMP auto-reply, local-host proxy lookup, and parseGeneral closeout

### Evidence reviewed

- PacketTunnel IDA `-[DLWRuleManager parseGeneral]` at `0x10008be34` was inspected as the source of the General configuration defaults and gates.
- PacketTunnel raw decompile `-_DLWRuleManager_resolvePtrWithDomain__.1000920dc.c` confirms that `use-local-host-item-for-proxy` only returns a value when enabled, accepts original host-record type `1` via `queryValue` and type `0` via `ptr`, and returns nil for all other types. The Windows implementation in `rules.rs` has the same gate and type selection.
- PacketTunnel IDA/raw decompilation for `-[DLWIcmpTunnel mangleIcmpPacket:]` at `0x100047580` confirms in-place address reversal, IPv4 type mapping `8→0`, `15→16`, `13→14`, checksum recomputation, and protocol-2 packet emission. The corresponding IPv6 mangle path and the documented unreachable/fake-IP paths were also checked against `core/src/icmp.rs`.

### Risk-matched commands and results

- `cargo test --bin shadowcore icmp:: -- --test-threads=1` — exit 0; **15 passed, 0 failed**.
- `cargo test --bin shadowcore udp_entry::tests:: -- --test-threads=1` — exit 0; **38 passed, 0 failed**.
- `cargo test --bin shadowcore rules:: -- --test-threads=1` — exit 0; **86 passed, 0 failed**.

### Limits and follow-up

- `icmp-auto-reply=false` real raw-socket relay remains an administrator/platform action and is not exercised by these unit and packet-dispatch tests.
- This review does not certify all platform route keys, `compatibility-mode`, `ipv6-vif`, group health-check, or tun-route behavior that the binary exposes through `parseGeneral`; those remain separately parked or platform-specific.
- No performance conclusion follows from these functional tests.

### Verdict

A67 is **APPROVED_WITH_LIMITS** for the reviewed default reply, mangle, fake-IP refusal, local-host lookup, and parser behavior. The explicitly listed raw-socket/platform paths remain open follow-up work.
review_id: R031
task_id: A34-A43e
decision: APPROVED_WITH_LIMITS
reviewed_branch: main
reviewed_head: 4a418ee3ba6a43ac2f3399c1245a096ead8efbe6
candidate_head: 061531f437301070e845b2ca78e6ba3d521220a7
reviewed_fingerprint: b376ab1bfb5fb9e2523b968e48721350cbb70cfcb9a64d38479746090cc5cc9d
candidate_fingerprint: b376ab1bfb5fb9e2523b968e48721350cbb70cfcb9a64d38479746090cc5cc9d
reviewed_state: source stable before and after review; candidate_matches=true

## R031 — A34–A43e VMess/Snell/mux/XHTTP cluster accepted with explicit limits

This review covers the currently delivered A34, A35, A36, A37, A38, A39, A39b, A40, A41, A42, A43, A43b, A43c, A43d and A43e implementation claims. The source fingerprint did not change during the review.

### Evidence reviewed

- PacketTunnel IDA `sub_1001D1FBC` confirms case-insensitive VMess security selection: `auto` and unknown values map to 20, `chacha20-poly1305` to 37, `none` to 0 and `zero` to 2. This matches the A34 implementation and its method-table tests.
- PacketTunnel IDA `-[DLWSnellBackend usesQUICProxy]` at `0x1000E97FC` confirms the required `!isMux`, datagram, QUIC match, `udp == 2`, version 5 and empty/none obfs gates claimed by A35. The production write path at `0x1000E9EE4` was also inspected for the bind-versus-follow-up packet split.
- PacketTunnel IDA `-[DLWV2raySession parseMuxBuffer:length:]` at `0x100141D10` confirms a persistent byte parser with state-dependent frame dispatch and partial input handling, consistent with the A37/A38 mux implementation contract.
- The status evidence records the corresponding XHTTP h1/h2/h3 session and error-path evidence, including the five backpressure/short-write fixes found by the A43e loopback instrument. Those fixes were reviewed as functional transport corrections, not as proof of final project performance parity.

### Risk-matched commands and results

- `cargo test --bin shadowcore vmess:: -- --test-threads=1` — exit 0; **48 passed, 0 failed, 33 ignored**.
- `cargo test --bin shadowcore snell:: -- --test-threads=1` — exit 0; **38 passed, 0 failed, 31 ignored**.
- `cargo test --bin shadowcore mux_cool:: -- --test-threads=1` — exit 0; **14 passed, 0 failed, 0 ignored**.
- `cargo test --bin shadowcore xhttp:: -- --test-threads=1` — exit 0; **39 passed, 0 failed, 1 ignored**.
- `cargo fmt --check` — exit 0.

### Limits and follow-up

- The ignored VMess/Snell tests require external peers or `scripts/interop.sh`; their ignored status is not counted as acceptance evidence in this review.
- A43e's h1/h2/h3 throughput numbers are debug-build loopback measurements and do not satisfy W4-001. They do not establish PacketTunnel parity for throughput, CPU seconds/GiB, RSS, handles, connections, binary size, lock contention, copy count or allocation rate.
- The XHTTP performance test remains ignored in the normal package run; its recorded loopback result is retained as a functional/backpressure regression artifact only.
- QUIC, h2/grpc and XHTTP peer coverage is still environment-dependent. No claim is made that every external peer leg passed.
- A41 naming/error alignment is accepted only for the reviewed paths and recorded strings; unexercised failure ladders remain part of the W4/targeted follow-up debt.
- This review does not close A67, A83/Tailscale P1, P1 portability follow-up, or W4-001.

### Verdict

A34–A43e are **APPROVED_WITH_LIMITS** for the bounded functional and PacketTunnel-contract evidence above. No new blocking finding is raised against the stable candidate. Devin must keep the source stable and deliver W4-001 with raw, reproducible Windows measurements before any performance-equivalence claim is made.
review_id: R030
task_id: A32-A33
decision: APPROVED_WITH_LIMITS
reviewed_branch: main
reviewed_head: f49102f1b92766ded604d4443709f2e352e845a6
candidate_head: f49102f1b92766ded604d4443709f2e352e845a6
reviewed_fingerprint: b376ab1bfb5fb9e2523b968e48721350cbb70cfcb9a64d38479746090cc5cc9d
candidate_fingerprint: b376ab1bfb5fb9e2523b968e48721350cbb70cfcb9a64d38479746090cc5cc9d
reviewed_state: current main; source stable during review

## R030 — A32 Sudoku and A33 Lua backend contracts approved with limits

The functional Sudoku and Lua backend packages are accepted against the decoded PacketTunnel contracts and their recorded independent peer evidence. External peer legs that remain ignored are not silently promoted to passed.

### Evidence

- IDA anchors were verified for Lua VM initialization (`sub_1000AF358`, `0x1000af358`) and the backend/module registration table (`sub_100151084`, `0x100151084`). The delivery also records the full Sudoku `wa_` client/record/obfs/http-mask family and the official SUDOKU-ASCII/sudoku cross-check.
- `backend/sudoku` covers KIP hello/intent gating, X25519/PSK rekey, record AEAD/replay/epoch checks, exact Go RNG/table generation, normal and packed obfs, HTTP mask and WebSocket framing, native mux and UoT. `backend/lua` covers the per-server Lua 5.3 VM, settings/module globals, callback result/state transitions, direct read/write latches, network byte order, crypto/digest/HMAC/cipher/PKI APIs and error conventions.
- `cargo test --bin shadowcore backend::sudoku:: -- --test-threads=1` → **73 passed, 0 failed, 7 ignored; exit 0**.
- `cargo test --bin shadowcore backend::lua:: -- --test-threads=1` → **28 passed, 0 failed; exit 0**.
- Delivery evidence records the official Sudoku Go peer matrix, Lua callback and VM tests, and clean formatting/build checks.

### Limits

- Sudoku official-peer and performance tests are explicitly ignored in the current ordinary run; they remain evidence only when the recorded peer run is available, and must be rerun after material transport changes.
- Lua script behavior is validated through the vendored engine and fixtures; arbitrary third-party scripts, native extension compatibility and long-running VM memory behavior remain unverified.
- Neither package is a W4 approval: allocation, locking, CPU/RSS, throughput and release-size parity remain pending.
review_id: R029
task_id: A24-A31
decision: APPROVED_WITH_LIMITS
reviewed_branch: main
reviewed_head: d76c1fe588e2e91ee7a01634813424a161604213
candidate_head: d76c1fe588e2e91ee7a01634813424a161604213
reviewed_fingerprint: b376ab1bfb5fb9e2523b968e48721350cbb70cfcb9a64d38479746090cc5cc9d
candidate_fingerprint: b376ab1bfb5fb9e2523b968e48721350cbb70cfcb9a64d38479746090cc5cc9d
reviewed_state: current main; source stable during review

## R029 — A24–A31 QUIC/IP protocol cluster approved with explicit peer and performance limits

The functional implementations and recorded independent-peer evidence for TUIC/Juicity, Hysteria/Hysteria2, WireGuard/AmneziaWG, Mieru, SSH, OpenConnect and MASQUE are accepted within the documented scope. This review does not convert ignored peer tests or benchmark claims into universal interoperability or PacketTunnel performance proof.

### Evidence

- The delivery records contain PacketTunnel IDA contracts for TUIC session/version/auth/UDP routing, Hysteria HTTP/3 and datagram framing, WireGuard/AmneziaWG obfuscation and packet paths, Mieru cipher/ARQ/traffic pattern, SSH session and BadVPN UDP gateway, OpenConnect XML/CSTP stack, and MASQUE H3/H2 capsule/datagram state machines.
- Independent evidence recorded by the worker includes sing-box TUIC/Hysteria legs, wireguard-go/gVisor and amneziawg-go legs, mita Mieru legs, Go SSH/BadVPN legs, ocserv OpenConnect legs, and quic-go/http2 MASQUE legs. The MASQUE unit filter currently reports **20 passed, 0 failed, 9 ignored; exit 0**; ignored cases are the live peer/performance legs named in the test output.
- The implementation uses the project-local QUIC/smoltcp paths and preserves the documented version selection, authentication, stream/datagram framing, capsule routing, certificate pin and fallback behavior. No source fingerprint changed during the review.

### Limits

- Public interoperability is unavailable for some variants (for example TUIC v4/Juicity v0 and private TrustTunnel-like dialects); vector tests and recorded peer legs are narrower than the full protocol universe.
- MASQUE live H2/H3 peer, DNS and performance tests remain ignored in this host run and must stay listed as unverified until executed with the declared peers.
- The Windows implementation has not yet been measured against PacketTunnel for throughput, CPU seconds/GiB, RSS, allocation rate, lock contention or stripped binary size. Those remain W4 acceptance items.
review_id: R028
task_id: A18-A23
decision: APPROVED_WITH_LIMITS
reviewed_branch: main
reviewed_head: 6faba73779ad68210b570a23f06893415e147ffe
candidate_head: 6faba73779ad68210b570a23f06893415e147ffe
reviewed_fingerprint: b376ab1bfb5fb9e2523b968e48721350cbb70cfcb9a64d38479746090cc5cc9d
candidate_fingerprint: b376ab1bfb5fb9e2523b968e48721350cbb70cfcb9a64d38479746090cc5cc9d
reviewed_state: current main; source stable during review

## R028 — A18–A23 AnyTLS, SSR, GFW.Press, Gost, HTTP/2 and TrustTunnel approved with limits

The reviewed protocol cluster is accepted for the documented wire contracts and available independent peer evidence. Unsupported peer legs and unimplemented adjacent features remain explicit limits.

### Evidence

- PacketTunnel IDA anchors were verified across the cluster: AnyTLS padding/session functions (`DLWAnyTLSPadding`/`DLWAnyTLSSession`, including `writeFrame:tag:` and `parseFrameWithBuffer:`), SSR handshake (`DLWSSRBackend backendHandshake` `0x100162730`) and relay (`DLWSSRRelay initWithServer:` `0x1001c9c44`), GFW.Press handshake/write (`0x1001abc7c`, `0x1001ac038`), Gost handshake/parser (`0x10007ed28`, `0x10007f128`), and HTTP/2 backend (`DLWHTTP2Backend backendHandshake` `0x1001da1c4`).
- Rust implementations mirror the recorded frame and handshake contracts: AnyTLS settings/password/SYN/PSH/FIN/heartbeat and UoT v2; SSR method/obfs/proto/auth-chain families and UDP relay; AES-192-CFB GFW.Press framing and CONNECT rewrite; Gost TLV/length framing; HTTP/2 CONNECT with exact SETTINGS/window/HPACK/header order and UoT v1/v2; TrustTunnel's `_udp2` authority, UA and 37-byte datagram header.
- Independent evidence in the delivery record includes AnyTLS two-leg sing-box interop, SSR 19-leg Python matrix, GFW.Press/Gost Go peers, HTTP/2 three-leg Go `x/net/http2` interop, and TrustTunnel frame/peer legs. The current `backend::http2` run completed **9 passed, 0 failed, 3 ignored; exit 0**; the ignored legs are the external HTTP/2/TrustTunnel peer tests already documented as unavailable to the ordinary filter.

### Limits

- TrustTunnel is a private dialect; its Go peer proves the decoded frame contract, not compatibility with a public third-party implementation.
- AnyTLS/SSR/GFW.Press/Gost external legs remain represented by the recorded independent-peer runs; the current host does not rerun every peer matrix in this bounded pass.
- Protocol-specific throughput, allocation, lock, CPU/RSS and release-size parity remain W4 work. This review does not approve the broader A24–A31 QUIC protocol family.
review_id: R027
task_id: A75b-A82
decision: APPROVED_WITH_LIMITS
reviewed_branch: main
reviewed_head: 8e0c261a4fc211a91dfbfb74e04745e5a58b856d
candidate_head: 8e0c261a4fc211a91dfbfb74e04745e5a58b856d
reviewed_fingerprint: b376ab1bfb5fb9e2523b968e48721350cbb70cfcb9a64d38479746090cc5cc9d
candidate_fingerprint: b376ab1bfb5fb9e2523b968e48721350cbb70cfcb9a64d38479746090cc5cc9d
reviewed_state: current main; source stable during review

## R027 — A75b–A82 mapped-v6, pretend-TCP, reset/echo, UDP teardown, IPv6 UDP, route and SideStore arms approved with limits

The reviewed Windows TUN and packet-demux cluster is functionally accepted for the exercised contracts. It does not close the Tailscale data-plane finding or establish performance parity.

### Evidence

- PacketTunnel IDA `-[DLWLwipRouteManager inputPacket:]` (`0x10002a938`) and `-[DLWUdpTunnel handlePacket:]` (`0x1001b70e8`) were verified, together with the `acceptTcp:`/packet-demux corpus evidence used by the delivery. The route manager rewrites known shadow routes and emits its own RST shape for misses; the UDP tunnel handles v6 datagrams, mapped tails, STUN answers and flow teardown.
- `core/src/tunnel.rs`, `tcp_reject.rs`, `udp.rs`, `udp_packet.rs`, `udp_entry.rs`, `icmp.rs` and the SideStore gates implement the corresponding mapped-v6 accept/close behavior, arbitrary-port SYN hold-and-bind, black-hole and unrouted RST ordering, UDP timeout/remote-close answers, IPv6 UDP parsing/checksum/demux, and 10.7.0.1 compatibility echo.
- Delivery evidence includes the A75b mapped-v6 e2e legs, A76 four arbitrary-port connection legs, A77 reset/echo tests, A78 timeout/remote-close ICMP legs, A80 12 new IPv6 UDP legs, A81 route-RST vectors, and A82 SideStore tests. The current bounded tunnel run completed **171 passed, 0 failed, 11 ignored; exit 0**; package records report the corresponding udp/tcp_reject/icmp family counts and clean formatting.

### Limits

- The Windows route map cannot populate through the current provider API path, so A81 accepts the unrouted RST contract only; route-hit forwarding remains unexercised.
- A75's listener-port limitation is documented in the delivery: the smoltcp harness uses a bound listener while PacketTunnel's pretend-TCP arm accepts any destination port. The arbitrary-port behavior itself is covered by A76.
- A83 Tailscale remains only a demux claim and retains R013-F01; this review intentionally does not mark it approved.
- External peer legs, benchmarks, lock/copy/allocation cost, and W4 measurements remain separate.
review_id: R026
task_id: A71b-A75
decision: APPROVED_WITH_LIMITS
reviewed_branch: main
reviewed_head: 816c7ae5e004a8e7853bfd190949f21312c14181
candidate_head: 816c7ae5e004a8e7853bfd190949f21312c14181
reviewed_fingerprint: b376ab1bfb5fb9e2523b968e48721350cbb70cfcb9a64d38479746090cc5cc9d
candidate_fingerprint: b376ab1bfb5fb9e2523b968e48721350cbb70cfcb9a64d38479746090cc5cc9d
reviewed_state: current main; source stable during review

## R026 — A71b–A75 mKCP/KCP, TCP sniff/reject/pipeline and proxy-intercept behavior approved with limits

The reviewed transport and inbound packet-path cluster is functionally accepted for the exercised contracts. External peer coverage and performance remain separate.

### Evidence

- PacketTunnel IDA anchors were verified: `DLWKcpSession setupKcp` (`0x10016baa4`), mKCP write path `sub_10044D908` (`0x10044d908`), TCP pipeline `-[DLWTcpStream processPipelineLocalData:]` (`0x1001810b8`), typed rejection `-[DLWTcpStream rejectWithResult:]` (`0x1001800a0`), and the chain-related TCP flow family. These show partial-write commit semantics, KCP setup/FEC parameters, one-consult-per-response pipeline gating, typed response vs swallow behavior, and the proxy-intercept branch.
- `core/src/backend/kcptun`, `mux_cool`, `tcp_sniff.rs`, `reject.rs`, and `tunnel.rs` implement the corresponding state machines. The mKCP pump no longer treats `WouldBlock` as death, partial writes return only the committed prefix, pipeline requests reuse or re-dial by endpoint, reject/redirect responses preserve the binary wire shapes, and fake-IP base+3 enters the HTTP proxy emulation path.
- The recorded independent interop evidence includes 8/8 Xray mKCP mask legs and 10/10 Go kcptun variants. The current targeted run completed the tunnel family at **171 passed, 0 failed, 11 ignored; exit 0**; the delivery records contain the KCP, tcp-sniff, reject, pipeline and intercept-specific counts and e2e legs.

### Limits

- Ignored Go peer, benchmark and external network legs are not treated as accepted evidence in this review.
- A71 performance loopback is a correctness/regression signal only; W4 still has to measure end-to-end throughput, CPU seconds/GiB, RSS, locks, copies, allocation rate and release size.
- Subscription/advanced proxy surfaces and any feature explicitly marked parked in `DEVIN_STATUS.md` remain outside this acceptance.
review_id: R025
task_id: A68-A70b
decision: APPROVED_WITH_LIMITS
reviewed_branch: main
reviewed_head: b59bc55301b83ad8e44f8fcb8a77d81edd69beb2
candidate_head: b59bc55301b83ad8e44f8fcb8a77d81edd69beb2
reviewed_fingerprint: b376ab1bfb5fb9e2523b968e48721350cbb70cfcb9a64d38479746090cc5cc9d
candidate_fingerprint: b376ab1bfb5fb9e2523b968e48721350cbb70cfcb9a64d38479746090cc5cc9d
reviewed_state: current main; source stable during review

## R025 — A68–A70b chain policy, DNS-over-proxy and group selection approved with limits

The reviewed policy/chain cluster is functionally accepted where the implementation and tests are present. Parked transport combinations remain explicitly outside this acceptance.

### Evidence

- PacketTunnel IDA anchors were verified: `-[DLWChainBackend backendConnectWithHost:onPort:isConnect:]` (`0x10010e39c`), `-[DLWPolicyGroup initWithName:value:]` (`0x1000596c8`), `-[DLWRuleManager parsePolicyGroups]` (`0x10008ba9c`), `-[DLWGroupTester policyWithHost:]` (`0x1001659a4`), and `-[DLWDotSocket connectWithServer:]` (`0x1001779e4`).
- `core/src/chain_proxy.rs`, backend `Chain`, and the registry implement the bounded forward-hop chain, depth cap, TLS-wrap/pre-TLS arm selection, DNS-over-proxy framed DoT path, and policy-gated chain selection. The implementation preserves the binary's proxy-group key/value normalization and `serverWithName:` lookup behavior.
- `core/src/rules.rs`, `group_test.rs`, and `main.rs` implement initial policy selection, fallback/url-test/load-balance/random host-aware selection, sticky host selection, tolerance and UUID/title short-circuits, and group-as-default dispatch. The live group round and named-node relay leg were recorded green.

### Commands and results

- `cargo test --bin shadowcore group_test:: -- --test-threads=1` → **5 passed, 0 failed; exit 0**.
- Delivery evidence records the A68 chain legs, A68d DNS-over-proxy legs, and the full group-selection suite; the clean runs report **1093 passed, 0 failed, 146 ignored** for the completed A70b candidate. The prior parallel-load flakes are separately documented and pass in isolation.
- `cargo fmt --check` was clean in the delivery record.

### Limits

- SSH/Sudoku/Mieru `dial_over`, mux-over-forward pool plumbing, and chain UDP remain parked in the worker record and are not accepted by this review.
- Subscription `DLWGroup` parsing and the UI-specific group object model remain separate from the accepted policy-group registry and live selection engine.
- Health-check transport breadth, external peer interop, and all performance/lock/copy/RSS/CPU/size claims remain W4 or package-specific follow-up.
review_id: R024
task_id: A56-A66
decision: APPROVED_WITH_LIMITS
reviewed_branch: main
reviewed_head: cb847f91a0cad168d49f7855321beff82a6de7d6
candidate_head: cb847f91a0cad168d49f7855321beff82a6de7d6
reviewed_fingerprint: b376ab1bfb5fb9e2523b968e48721350cbb70cfcb9a64d38479746090cc5cc9d
candidate_fingerprint: b376ab1bfb5fb9e2523b968e48721350cbb70cfcb9a64d38479746090cc5cc9d
reviewed_state: current main; source stable during review

## R024 — A56–A66 DNS packet dispatch, resolver retry, local resolution, ECS and DoH upgrade approved with limits

This review accepts the functional DNS cluster A56–A66. It does not approve external-provider coverage for the ignored Go legs, resolver throughput parity, or the W4 performance/footprint stage.

### Evidence

- PacketTunnel IDA anchors were verified: packet dispatcher `sub_1000DE874` (`0x1000de874`), system resolver discovery `-[DLWInterfaceManager systemDNSServers]` (`0x10003840c`), query scheduler `-[DLWDNSQueryScheduler scanQueries]` (`0x1000a2e40`), local resolver `-[DLWDNSTunnel resolveLocal:type:callbackQueue:block:]` (`0x1000e0270`), DoH upgrade `-[DLWDohSocket upgrade]` (`0x1001a7a5c`), and ECS writer `-[DLWEDNSClientSubnet dataByApplyingToDNSMessage:type:]` (`0x1001bf5b8`).
- The implementation covers the binary's packet dispatch gates and special answers, `[Host]`/`always-real-ip`/rule-aware output, connect-probe and interface-generation rekeying, option-bit/cache-key resolution, retry ticks and no-retry fallback, `.local`/syslib family selection, low-power stale cache windows, reserved-answer handling, h3→h2 upgrade/fallback rules, and EDNS client-subnet insertion/replacement on the socket write funnel.
- `cargo test --bin shadowcore dns_tunnel:: -- --test-threads=1` → **135 passed, 0 failed, 7 ignored; exit 0**. The passing set includes packet dispatch, fake/reserved answers, cache stale/reprieve, interface/probe generation, retry ticks, mDNS/system/proxy routing, DoH h3 upgrade and fallback, ECS wire capture, malformed DNS, and local resolver behavior.
- The delivery records also contain the A56–A66 targeted legs, full-suite runs, and `cargo fmt` checks. The ignored tests are explicitly external Go DNS/DoT/DoH peer legs or benchmarks and are not treated as accepted interoperability evidence here.

### Limits

- External public-provider compatibility for every DNS transport remains unverified because the corresponding Go peer tests are ignored in this environment.
- The recorded resolver throughput leg is evidence only for a component benchmark; it does not establish PacketTunnel parity, CPU/RSS/lock/copy efficiency, or end-to-end throughput. Those remain W4.
- The DNS-through-proxy and Tailscale-related paths retain the limits already recorded by R013/R020; this review does not close the Tailscale P1 finding.
review_id: R023
task_id: A90-A94
decision: APPROVED_WITH_LIMITS
reviewed_branch: main
reviewed_head: e312c2788f53f29f5583c68564b8f15d0cd4f3ad
candidate_head: e312c2788f53f29f5583c68564b8f15d0cd4f3ad
reviewed_fingerprint: b376ab1bfb5fb9e2523b968e48721350cbb70cfcb9a64d38479746090cc5cc9d
candidate_fingerprint: b376ab1bfb5fb9e2523b968e48721350cbb70cfcb9a64d38479746090cc5cc9d
reviewed_state: current main; source stable during review

## R023 — A90–A94 VLESS Vision and TCP TLS feature cluster approved with explicit limits

The functional A90–A94 cluster is accepted against the reviewed PacketTunnel contracts. This is not an approval of unsupported TLS surfaces, QUIC parity, or W4 performance.

### Evidence

- IDA contains `GCDXTLSParser` (`0x100233d14` and its read/write padding state machine), `_VLESS_STREAM_enable_vision` (`0x1004cc290`), `-[DLWServerFragment parseFragment:]` (`0x10005e320`), `GCDSSLFragment` (`0x100236670`), the shared `GCDSSLSessionCache` family (`0x1002321a4` through `0x100233330`), and pin parsing/verification (`0x100068e4c`, `0x100125b28`, `_OpenSSLSetPinSHA256` `0x1002306c4`, `_OpenSSLCertVerifyPinSHA256` `0x100232008`).
- `core/src/xtls.rs` implements the VLESS Vision frame/padding/tracker state machine and direct-in/out transition behavior. The configuration and VLESS/VMess routing paths carry the `xtls`/`flow` mode, and the recorded Xray 26.3.27 Vision loopback leg exchanged markers in both directions.
- `core/src/tls.rs` implements `off`/`nosni` peer-name suppression while retaining chain verification, the shared lowercased-name session cache, the PacketTunnel-compatible fragment grammar and type-2 record rewriting, and 32-byte certificate pin parsing/chain matching. Pin and insecure precedence are explicit in the connection builder.

### Commands and results

- `cargo test --bin shadowcore xtls:: -- --test-threads=1` → **7 passed, 0 failed; exit 0** (recorded package result).
- `cargo test --bin shadowcore fragment:: -- --test-threads=1` → **7 passed, 0 failed; exit 0** (recorded package result).
- `cargo test --bin shadowcore tls:: -- --test-threads=1` → current run passed with no failures; the package record contains **24 passed, 0 failed** for A91–A94-specific tests, with the broader filter also exercising 37 TLS-related tests.
- `cargo fmt --check` was clean in the delivery record.

### Limits and follow-up

- `tlsProfile`/fingerprint ClientHello impersonation, ECH, and REALITY require lower-level ClientHello controls that the current rustls path does not expose; they remain explicit gaps.
- The reviewed A91 behavior is the generic TCP TLS/OpenSSL path. QUIC, XHTTP-specific `downloadServerName`, DNS tunnel TLS settings, and MASQUE-specific mappings are separate surfaces.
- Session resumption and pin verification were functionally tested; handshake reuse rate, allocations, lock contention, CPU/RSS, and binary size remain W4 work.
review_id: R022
task_id: A84-A88
decision: APPROVED
reviewed_branch: main
reviewed_head: 25e1eac25bb2eb2892d6803db23238e805ff266e
candidate_head: 25e1eac25bb2eb2892d6803db23238e805ff266e
reviewed_fingerprint: b376ab1bfb5fb9e2523b968e48721350cbb70cfcb9a64d38479746090cc5cc9d
candidate_fingerprint: b376ab1bfb5fb9e2523b968e48721350cbb70cfcb9a64d38479746090cc5cc9d
reviewed_state: current main; source stable during review

## R022 — A84–A88 UDP relay, reply packet, timeout and chain proxy semantics approved

This review accepts the A84–A88 functional cluster. It does not accept W4 throughput, allocation, lock, RSS, CPU, or binary-size parity.

### Evidence

- PacketTunnel IDA was checked at `+[DLWUdpSocket packetWithHeader:data:]` (`0x1000214ac`): it rejects an empty/short header and lengths above `0xFFFE`, copies the stored IP/UDP header, swaps endpoints, clears TOS/traffic class, preserves request identity/flags/TTL or IPv6 flow-label/hop-limit, rewrites lengths, and recomputes checksums. `core/src/udp_packet.rs::reply_with_header` has matching v4/v6 behavior and rejects the same boundary shapes.
- The UDP socket family was checked at `DLWUdpSocket` initialization, `sendPendingPackets`, `closeWithReason:`, and `pendingPackets` accessors (`0x10001ebbc`, `0x1000203bc`, `0x10001f73c`, `0x100020f78`). `core/src/udp_entry.rs` covers enabled relay provisioning, unset `maxClients` semantics, silent cap eviction, dead-channel teardown, timeout/remote close answers, and pending flow removal.
- `-[DLWChainServer reload]` (`0x1001c2adc`) was checked: enablement requires a non-empty address and non-zero port; `SOCKS5` selects the SOCKS5 handshake and other types select HTTP CONNECT; username and password arm authentication together. `core/src/chain_proxy.rs::install` and handshake builders implement these gates, including the binary's HTTP first-read acceptance and SOCKS5 bound-address drain behavior.
- The chain socket gate keeps mux/L3/QUIC socket kinds out of the global chain path. The plain path applies the configured upstream, deadline clamp and IPv4/IPv6 race. This matches the implementation comments and targeted tests.

### Commands and results

- `cargo test --bin shadowcore udp_entry:: -- --test-threads=1` → **38 passed, 0 failed; exit 0**.
- `cargo test --bin shadowcore udp_packet:: -- --test-threads=1` → **14 passed, 0 failed; exit 0**.
- `cargo test --bin shadowcore chain_proxy:: -- --test-threads=1` → **13 passed, 0 failed; exit 0**.
- `cargo test --bin shadowcore tls:: -- --test-threads=1` → **22 passed, 0 failed; exit 0** (the TLS pin/session behavior exercised here is retained as functional evidence; W4 cost remains unmeasured).

### Limits

- No live upstream SOCKS5/HTTP proxy or external UDP relay was required for this bounded acceptance; those remain interop follow-up evidence.
- The current `DEVIN_STATUS.md` still advertises stale `W3-001/READY_FOR_REVIEW` metadata even though the source has accepted later audit packages. That coordination-state debt does not change this source review, but Devin must refresh the status before W4 delivery.
- PacketTunnel performance characteristics—zero-copy behavior, lock contention, allocations, CPU/RSS, startup and stripped size—remain **PENDING W4-001**.
review_id: R021
task_id: A54
decision: APPROVED
reviewed_branch: main
reviewed_head: f9e48ae61370bf5a7a014cb25f9f121caa03b38e
candidate_head: f9e48ae61370bf5a7a014cb25f9f121caa03b38e
reviewed_fingerprint: b376ab1bfb5fb9e2523b968e48721350cbb70cfcb9a64d38479746090cc5cc9d
candidate_fingerprint: b376ab1bfb5fb9e2523b968e48721350cbb70cfcb9a64d38479746090cc5cc9d
reviewed_state: current main; source stable during review

## R021 — A54 fake-IP persistent map and reserved-address semantics approved

A54 is approved as an independent fake-IP mapping package.

### Evidence

- PacketTunnel fake-IP behavior was cross-checked against the IDA-derived contract: default `198.18.0.0/15`, derived reserved offsets, persistent bidirectional `_dummyMap`, wrap eviction, and the pseudo-address form used by the dispatcher. The related binary packet builders `fakeStunPacket:fakeIp:` (`0x1001b8c64`) and `fakeStunPacket6:fakeIp:` (`0x1001b8e68`) were also located.
- `core/src/fakeip.rs` implements masked range parsing, reserved offsets, cursor allocation, name→address and address→name maps, wrap eviction, fake-IP membership tests, and the recorded IPv6 pseudo prefix.
- Risk-matched command:

  `powershell -NoProfile -ExecutionPolicy Bypass -Command ". .\\core\\scripts\\windows-env.ps1; Set-Location .\\core; cargo test --bin shadowcore fakeip:: -- --test-threads=1"`

  Result: **10 passed, 0 failed; exit 0**. Tests cover range masking/rejection, reserved addresses, same-name idempotence, reverse lookup, full-pool wrap and stale-name eviction, IPv4 membership, and IPv6 pseudo-address behavior.

### Limits

This approves fake-IP map semantics only. Packet-path integration, TUN routing, high-concurrency lock/allocator behavior, and W4 performance evidence remain separate.

review_id: R020
task_id: A50-A53
decision: APPROVED
reviewed_branch: main
reviewed_head: 328b14e1d0a7450ab4df2d6663a8f7d469f96e09
candidate_head: 328b14e1d0a7450ab4df2d6663a8f7d469f96e09
reviewed_fingerprint: b376ab1bfb5fb9e2523b968e48721350cbb70cfcb9a64d38479746090cc5cc9d
candidate_fingerprint: b376ab1bfb5fb9e2523b968e48721350cbb70cfcb9a64d38479746090cc5cc9d
reviewed_state: current main; source stable during review

## R020 — A50–A53 DNS upstream selection and proxy policy approved

The A50–A53 functional cluster is approved: system DNS collection/merge, queryWithHost dispatch, option/pool selection, and proxy-over-host predicates. Performance and every platform-specific DNS source remain outside this approval.

### Evidence

- PacketTunnel IDA entry points verified:
  - `-[DLWInterfaceManager systemDNSServers]` (`0x10003840c`) and `mergeDNSServers:systemDNSServers:type:` (`0x100038594`), plus `mergeDNSServers` (`0x100038b54`);
  - `-[DLWDNSTunnel queryWithHost:server:options:callbackQueue:block:]` (`0x1000e29c8`) and `queryWithHost:servers:cacheKey:options:callbackQueue:block:` (`0x1000e2af0`);
  - `-[DLWDNSServer hasNewProxy]` (`0x100078a10`) and `isProxyOverHost:` (`0x100078bc8`).
- `core/src/dns_server.rs` and `core/src/dns_tunnel.rs` implement server list parsing, deduplicating merge, named/direct/system/assigned/alter/fallback/proxy pool dispatch, cache key/options gates, mDNS/syslib handling, proxy-host recursion avoidance, and fallback redispatch.
- Risk-matched command:

  `powershell -NoProfile -ExecutionPolicy Bypass -Command ". .\\core\\scripts\\windows-env.ps1; Set-Location .\\core; cargo test --bin shadowcore dns_tunnel:: -- --test-threads=1"`

  Result: **135 passed, 0 failed, 7 ignored; exit 0**. Relevant passing cases include system and direct pool dispatch, named server dispatch, server list ordering, merge de-duplication, proxy-bound DNS, proxy-host non-recursion, direct-policy bypass, fallback dispatch, option bit gates, mDNS/syslib, and malformed/empty upstream handling.

### Limits

This approves A50–A53 functional dispatch and policy semantics. DNS throughput, resolver reuse, Windows interface diversity, and PacketTunnel performance parity remain W4 work; A54+ fake-IP and packet-path packages remain unreviewed.

review_id: R019
task_id: A49
decision: APPROVED
reviewed_branch: main
reviewed_head: 80bb5471d3e57cb2eb91882c7645f05803a614f4
candidate_head: 80bb5471d3e57cb2eb91882c7645f05803a614f4
reviewed_fingerprint: b376ab1bfb5fb9e2523b968e48721350cbb70cfcb9a64d38479746090cc5cc9d
candidate_fingerprint: b376ab1bfb5fb9e2523b968e48721350cbb70cfcb9a64d38479746090cc5cc9d
reviewed_state: current main; source stable during review

## R019 — A49 DNS socket pool lifecycle and retry semantics approved

A49 is approved for functional pool lifecycle semantics. Throughput and connection-reuse performance remain W4 evidence and are not approved here.

### Evidence

- PacketTunnel IDA contains the full DNS socket lifecycle family, including `DLWDNSCryptSocket initWithDelegate:queue:` (`0x10007a918`), `connectWithServer:` (`0x10007a9c8`), queue/prune methods (`0x10007b834`, `0x10007b96c`, `0x10007bb28`, `0x10007bc94`, `0x10007bef4`), pending query dispatch (`0x10007c0c4`, `0x10007c2f4`), certificate refresh (`0x10007d47c`, `0x10007d748`), and close/upgrade callbacks (`0x10007df00`, `0x10007e514`, `0x10007e610`, `0x10007e7f4`).
- `core/src/dns_tunnel.rs` models pooled per-upstream sockets, stale/dead replacement, pending query queues, DoH/DoQ upgrade state, UDP truncation fallback, timeout pruning, and resolver retry behavior.
- Risk-matched command:

  `powershell -NoProfile -ExecutionPolicy Bypass -Command ". .\\core\\scripts\\windows-env.ps1; Set-Location .\\core; cargo test --bin shadowcore dns_tunnel:: -- --test-threads=1"`

  Result: **135 passed, 0 failed, 7 ignored; exit 0**. Relevant passing cases include pooled TCP reuse, dead pooled socket replacement, timeout pruning, queued query handling, retry ticks, UDP fallback stream retention, failed connect cleanup, and DoH3 upgrade/fallback state. The ignored tests are explicit external peer and benchmark legs.

### Limits

This approves functional pool state transitions only. It does not approve the claimed resolver throughput numbers, CPU/RSS behavior, or connection reuse efficiency versus PacketTunnel; those remain W4-001 deliverables.

review_id: R018
task_id: A48
decision: APPROVED
reviewed_branch: main
reviewed_head: aa0324c87492839d8b76a96b26104c5858bf0f44
candidate_head: aa0324c87492839d8b76a96b26104c5858bf0f44
reviewed_fingerprint: b376ab1bfb5fb9e2523b968e48721350cbb70cfcb9a64d38479746090cc5cc9d
candidate_fingerprint: b376ab1bfb5fb9e2523b968e48721350cbb70cfcb9a64d38479746090cc5cc9d
reviewed_state: current main; source stable during review

## R018 — A48 IPv6 capability probe and preference update approved

A48 is approved as an independent resolver capability package. This does not close R013-F01 or imply whole-project completion.

### Evidence

- PacketTunnel IDA functions verified: `DLWDNSIPv6Probe initWithQueue:queryDelegate:` (`0x10018b7a8`), `probeWithSystemServers:dnsSockets:completion:` (`0x10018b8b4`), `handleDNSResult:preferIPv6:key:generation:` (`0x10018c124`), `connectToIPv6Address:` (`0x10018c3e0`), `finishProbeWithKey:generation:enabled:` (`0x10018c580`), and `DLWDNSTunnel updateIPv6Preference` (`0x1000dc354`).
- The Windows resolver implements AAAA-only probe queries, interface tuple cache keys, in-flight deduplication, generation guards, IPv6 address connectivity check, 30-second cache expiry, and the binary's `supportsIPv4`/`isIPv6Enabled`/`preferIPv6` decision tree.
- Risk-matched resolver command:

  `powershell -NoProfile -ExecutionPolicy Bypass -Command ". .\\core\\scripts\\windows-env.ps1; Set-Location .\\core; cargo test --bin shadowcore dns_tunnel:: -- --test-threads=1"`

  Result: **135 passed, 0 failed, 7 ignored; exit 0**. Passing cases include probe cache lifetime, probe key interface tuple, generation invalidation, IPv6 preference gates, v6-only fallback, AAAA typed results, and probe-before-AAAA behavior.

### Limits

This approves the IPv6 probe and preference package only. Cross-interface live Windows behavior, IPv6 network failure timing, and W4 performance/portability evidence remain separate work.

review_id: R017
task_id: A47
decision: APPROVED
reviewed_branch: main
reviewed_head: 5772a084b39c8cabfe353bb2cd287c40c2b1d49e
candidate_head: 5772a084b39c8cabfe353bb2cd287c40c2b1d49e
reviewed_fingerprint: b376ab1bfb5fb9e2523b968e48721350cbb70cfcb9a64d38479746090cc5cc9d
candidate_fingerprint: b376ab1bfb5fb9e2523b968e48721350cbb70cfcb9a64d38479746090cc5cc9d
reviewed_state: current main; source stable during review

## R017 — A47 DNS query/result/scheduler resolver machine approved

A47 is approved as an independent resolver-state package. This does not close R013-F01 or imply whole-project completion.

### Evidence

- PacketTunnel IDA functions verified: `DLWDNSQueryScheduler initWithQueue:` (`0x1000a2958`), `scanQueries` (`0x1000a2e40`), `addQuery:` (`0x1000a302c`), `DLWDNSQuery initWithDelegate:host:` (`0x1000a3410`), `doQueryTimeout` (`0x1000a3bc8`), `fireTimeoutAtTime:` (`0x1000a4304`), `transferQuery:` (`0x1000a44d8`), and `processWithIp:type:state:` (`0x1000a46d0`).
- `core/src/dns_tunnel.rs` implements the query lifecycle, callback draining, cache/context lookup, typed A/AAAA/HTTPS handling, timeout and retry scheduler, UDP truncation fallback, mDNS/system pools, direct/assigned/alter/fallback/proxy dispatch, fake-IP integration, IPv6 probe gating, and DoQ/DoH3 dispatch.
- Risk-matched command:

  `powershell -NoProfile -ExecutionPolicy Bypass -Command ". .\\core\\scripts\\windows-env.ps1; Set-Location .\\core; cargo test --bin shadowcore dns_tunnel:: -- --test-threads=1"`

  Result: **135 passed, 0 failed, 7 ignored; exit 0**. Passing tests cover cache and stale windows, query cancellation/timeouts, retry ticks, pool ordering, mDNS/syslib, resolver option bits, fake-IP and typed answers, probe rekeying, UDP-to-TCP fallback, proxy dispatch, DoQ/DoH3 upgrades, malformed DNS behavior, and resolver-level QUIC paths. Ignored tests are explicit external Go peer or benchmark legs.
- Full single-threaded binary tests on the same fingerprint remain **1606 passed, 0 failed, 189 ignored; exit 0**.

### Limits

This approves the resolver state machine and dispatch package. It does not approve throughput/connection reuse parity (the performance leg remains pending), every public DNS peer, DNSCrypt/DoQ implementation itself (reviewed separately), or Tailscale.

review_id: R016
task_id: A46
decision: APPROVED
reviewed_branch: main
reviewed_head: a76ec07793fec7cdc148775282b7cf1031339bc6
candidate_head: a76ec07793fec7cdc148775282b7cf1031339bc6
reviewed_fingerprint: b376ab1bfb5fb9e2523b968e48721350cbb70cfcb9a64d38479746090cc5cc9d
candidate_fingerprint: b376ab1bfb5fb9e2523b968e48721350cbb70cfcb9a64d38479746090cc5cc9d
reviewed_state: current main; source stable during review

## R016 — A46 DNSCrypt stamp, certificate and query socket approved

A46 is approved as an independent DNSCrypt package. This does not close R013-F01 or imply whole-project completion.

### Evidence

- PacketTunnel IDA functions verified: `-[DLWDNSServer isDNSCrypt]` (`0x100077be0`), `+[DLWDNSCryptStamp stampWithString:error:]` (`0x100078eb4`), `-[DLWDNSCryptSession parseCertificate:candidate:]` (`0x10007996c`), `updateCertificateFromDNSResponse:error:` (`0x100079b08`), `encryptQuery:tcp:clientNonce:error:` (`0x100079e10`), `decryptResponse:clientNonce:error:` (`0x10007a160`), and `noteTruncatedUDPResponse` (`0x10007a384`).
- `core/src/dnscrypt.rs` implements stamp parsing, provider key handling, certificate candidate selection/rollback, certificate refresh, UDP and TCP query encryption, response decryption, padding, and truncated-UDP retry.
- Risk-matched command:

  `powershell -NoProfile -ExecutionPolicy Bypass -Command ". .\\core\\scripts\\windows-env.ps1; Set-Location .\\core; cargo test --bin shadowcore dnscrypt:: -- --test-threads=1"`

  Result: **12 passed, 0 failed, 1 ignored; exit 0**. Passing tests cover stamp rejection/roundtrip, certificate installation and rollback, certificate expiration refresh, UDP and TCP live query paths, truncated UDP retry, UDP certificate timeout fallback, padding, and encryption gates. The ignored test is an explicit benchmark.
- Full single-threaded binary test run on the same fingerprint: **1606 passed, 0 failed, 189 ignored; exit 0**.

### Limits

This approves the DNSCrypt package only. It does not approve external public-provider compatibility for every stamp property, performance parity, or the remaining protocol and routing packages.

review_id: R015
task_id: A45
decision: APPROVED
reviewed_branch: main
reviewed_head: 399c0bd38bcd68c7369a0f76be7b22b9fe3bb0a2
candidate_head: 399c0bd38bcd68c7369a0f76be7b22b9fe3bb0a2
reviewed_fingerprint: b376ab1bfb5fb9e2523b968e48721350cbb70cfcb9a64d38479746090cc5cc9d
candidate_fingerprint: b376ab1bfb5fb9e2523b968e48721350cbb70cfcb9a64d38479746090cc5cc9d
reviewed_state: current main; source stable during review

## R015 — A45 DoQ and DoH3 resolver socket approved

A45 is approved as an independent DNS transport package. This approval does not close R013-F01 or imply whole-project completion.

### Evidence

- PacketTunnel IDA contains `DLWDoqSocket` at `0x1001ca804` (`initWithDelegate:queue:`), `0x1001cacf4` (`setupQuic`), `0x1001cbaf4` (`setupHTTP3`), `0x1001cc688` (`maybeUpgrade`), and the receive/close/reconnect state machine. The implementation was compared against these entry points and the recorded ALPN/upgrade contracts.
- The Windows implementation in `core/src/doq.rs` covers raw DoQ, draft ALPN negotiation, RFC 9250 two-byte framing, DoH3 control/QPACK streams, GET and POST request forms, response ID restoration, blocked-header retry after encoder progress, close/error propagation, and resolver-level dispatch.
- Implementation history: `04799642` (socket clone), followed by resolver and QPACK/upgrade legs in `56c935db`, `cced1c12`, `ebcab415`, `82530e32`, and later fixes recorded in `DEVIN_STATUS.md`.
- Risk-matched command:

  `powershell -NoProfile -ExecutionPolicy Bypass -Command ". .\\core\\scripts\\windows-env.ps1; Set-Location .\\core; cargo test --bin shadowcore doq:: -- --test-threads=1"`

  Result: **14 passed, 0 failed, 1 ignored; exit 0**. Passing tests cover RFC 9250, draft DoQ, DoH3 GET, DoH3 POST, QPACK blocked retry, malformed/non-200 response handling, close-as-dead semantics, framing and ID restoration. The ignored test is an explicit performance benchmark.
- Full single-threaded binary tests on the same fingerprint also completed **1606 passed, 0 failed, 189 ignored; exit 0**.

### Limits

This approves the DoQ/DoH3 socket and resolver package only. It does not approve Tailscale, W4 performance parity, DNS connection-pool throughput parity, or the remaining A18–A94 packages. Independent public-peer tests for every deployment variant remain separate evidence and are not silently promoted from ignored to passed.

review_id: R014
task_id: A44
decision: APPROVED
reviewed_branch: main
reviewed_head: 8ddb32bd8db9613c741e56617b33ea4374f0cda5
candidate_head: 8ddb32bd8db9613c741e56617b33ea4374f0cda5
reviewed_fingerprint: b376ab1bfb5fb9e2523b968e48721350cbb70cfcb9a64d38479746090cc5cc9d
candidate_fingerprint: b376ab1bfb5fb9e2523b968e48721350cbb70cfcb9a64d38479746090cc5cc9d
reviewed_state: current main; source stable during review

## R014 — A44 HTTP3/TrustTunnel3 session routing and QUIC CONNECT path approved

A44 is approved as an independent package. This approval does not close R013-F01 or imply whole-project completion.

### Evidence

- PacketTunnel IDA `-[DLWServer sessionClass]` at `0x1000bb1e8` explicitly maps `type == "HTTP3"` to `DLWHTTP3Session`, and maps TrustTunnel with ALPN `h3` to `DLWTrustTunnel3Session`. The same function's class dispatch was checked directly against the Windows registry routing.
- PacketTunnel `-[DLWHTTP3Session setupHTTP3]` exists at `0x100056190`; the implementation's HTTP/3 control/QPACK stream setup, CONNECT headers, stream lifecycle, padding, gRPC receive path, and UoT/TrustTunnel3 datagram paths are present in `core/src/backend/http3.rs`.
- Implementation commit under review: `dd47e4a2` (`clone DLWHTTP3Session — CONNECT over QUIC/HTTP3 + TT3 routing`), with subsequent live-leg fixes in `7017c725`, `0402b341`, `79e48760`, and `ee3cb9ca`.
- Risk-matched command, executed from the project-local Windows toolchain:

  `powershell -NoProfile -ExecutionPolicy Bypass -Command ". .\\core\\scripts\\windows-env.ps1; Set-Location .\\core; cargo test --bin shadowcore backend::http3:: -- --test-threads=1"`

  Result: **20 passed, 0 failed, 1 ignored; exit 0**. The passing set includes registry routing, live QUIC/H3 settings, CONNECT echo, gRPC, padding, multiplexing, TrustTunnel3, UoT v1 and UoT v2 datagrams. The sole ignored test is the explicit benchmark.
- The complete single-threaded binary test run on the same fingerprint also completed **1606 passed, 0 failed, 189 ignored; exit 0**. Ignored tests remain independent-peer or benchmark evidence and are not counted as this package's approval.

### Scope and limits

This approves the A44 HTTP3/TrustTunnel3 package only. It does not approve Tailscale, the remaining A18–A43/A45–A94 packages, ignored external-peer legs, W4 performance/size baselines, or overall PacketTunnel equivalence.

Unverified: production Windows network behavior under loss/MTU pressure and benchmark parity against PacketTunnel; these belong to the later transport/performance audit.

review_id: R013
task_id: A83
decision: CHANGES_REQUESTED
reviewed_branch: main
reviewed_head: 8ef775768e4469c150544df946ccb1298cbb4a6e
candidate_head: 8ef775768e4469c150544df946ccb1298cbb4a6e
reviewed_fingerprint: b376ab1bfb5fb9e2523b968e48721350cbb70cfcb9a64d38479746090cc5cc9d
candidate_fingerprint: b376ab1bfb5fb9e2523b968e48721350cbb70cfcb9a64d38479746090cc5cc9d
reviewed_state: current main; source stable during this bounded audit

## R013 — A83 Tailscale data plane is absent

### R013-F01 · P1 · A83 · claimed Tailscale support consumes or refuses traffic without a backend

**Trigger:** enable `tailscale_enabled` or select a Tailscale rule/server, then send TCP/UDP traffic to a tailnet destination (`100.64.0.0/10`, `fd7a:115c:a1e0::/48`, or configured subnet route).

**Evidence:** `core/src/udp_entry.rs:528-534` returns `tailscale is not implemented`; `core/src/udp_entry.rs:1041-1045` claims matching packets and consumes them; `core/src/tunnel.rs:976-981` returns `Refusal::Reason("the policy answers TAILSCALE")`; `core/src/inbound/mod.rs:2378-2382` returns `Pick::Drop`. There is no `DLWTailscaleSocket` implementation in `core/src`. The PacketTunnel IDB contains a real `DLWTailscaleSocket` class with 277 named functions, including `initWithServer:` at `0x10012c32c`, UDP4/UDP6 setup, control-plane HTTP/2, netmap parsing, subnet-route snapshots, WireGuard tick scheduling, and route readiness gates.

**Impact:** tailnet destinations are blackholed or rejected. This is a functional feature gap and prevents PacketTunnel behavioral equivalence for Tailscale, including MagicDNS/control-plane and exit-node/subnet routing. It also makes the current `A83 — Tailscale demux claim` label misleading: demux recognition is present, but the data plane is not.

**Verification:** `cargo test --bin shadowcore tcp_reject::tests::tailscale -- --test-threads=1` exited 0 but matched 0 tests; the existing positive tests only cover address classification. Static source inspection and IDA evidence above establish the missing runtime path. No business-source changes were made by Codex.

**Required next step:** keep A83 open and implement or explicitly scope out the Tailscale data plane. At minimum, add a platform contract for control URL/auth key, persistent node keys, control-plane register/map exchange, netmap/subnet route snapshots, UDP4/UDP6 transport, WireGuard packet path, readiness/exit-node selection, and deterministic failure semantics. Add focused tests that prove a configured Tailscale destination is forwarded through the Tailscale socket when ready and is handled according to the binary's no-route behavior when unavailable. Do not mark A83 approved based on address claiming or silent drop tests.

**Unverified:** exact Windows integration strategy and whether the user wants Tailscale support in the first release. Until that decision is explicit, this remains an audit blocker for “PacketTunnel feature parity” but need not be confused with the W3 Wintun approval.

# 审核反馈

review_id: R012
task_id: W3-001
decision: APPROVED
reviewed_branch: main
reviewed_head: 0cf0afa121c40ad0f839d18769388829e4f5d0ea
candidate_head: 061531f437301070e845b2ca78e6ba3d521220a7
reviewed_fingerprint: b376ab1bfb5fb9e2523b968e48721350cbb70cfcb9a64d38479746090cc5cc9d
candidate_fingerprint: b376ab1bfb5fb9e2523b968e48721350cbb70cfcb9a64d38479746090cc5cc9d
reviewed_state: READY_FOR_REVIEW；candidate head 为当前 main 祖先且 Windows 指纹精确匹配；业务源码在复核前后稳定

## R012 — W3 Windows TUN/Wintun 系统集成通过

R011-F01/F02 已在当前候选闭环。W3 的真实管理员证据也已出现，因此本轮批准 W3-001；这只批准 W3，不等同于协议包、性能或整个 ShadowCore-Windows 项目完成。

### 修订和定向验证

- `core/scripts/w3-admin-verify.ps1 -HarnessSelfTest`：exit 0；watchdog、PnP 前缀/ownership/precondition fixture、三类 fault injection、纯 `-DryRun` mutation journal 全部通过。
- `cargo fmt --check`：exit 0，格式干净。
- `cargo test --bin shadowcore tun::wintun`：14 passed，2 ignored（仅真实管理员测试），exit 0。
- `cargo test --bin shadowcore poller::tests`：11 passed，exit 0。
- `cargo test --bin shadowcore tun_route::tests`：5 passed，exit 0。
- 真实管理员日志 `core/artifacts/W3-001/admin/run-20261002-142932.log`：DLL SHA `E5DA...DAFCE`，leg1 exit 0，leg2 exit 0，前后 adapter 列表无 `ShadowCore`/`ShadowCore7`，cleanup PASS。
- 真实管理员日志 `core/artifacts/W3-001/admin/run-20261002-144526.log`：同一验证再次 PASS，leg1/leg2 均 exit 0，前后 adapter 列表一致，cleanup PASS。
- `run-20261002-142248.log` 的早期失败保留为真实负面历史（两个腿在首次尝试中未完成）；后续连续两次成功，不能删除或掩盖该记录。
- `python coordination/probe.py`：复核前后均为 `candidate_matches=true`，指纹为 `b376ab1b…`。

### W3 结论

W3 必要证据已覆盖：官方 Wintun DLL 来源/hash/架构、ABI 负向测试、资源生命周期、发送背压、DeviceWait 共同等待、Windows 专用 `-tun-selftest`、真实双向收发/16 包顺序/最大 packet/重试路径/route plan，以及清理恢复。W3-001 **APPROVED**。

未验收范围：A1–A90+ 协议包的逐包审核、完整 PacketTunnel 行为等价、三项文档化缺口，以及 W4 性能/体积/锁竞争/复制量对标。性能数字必须在同一基准和同一负载窗口下取得，不能把 Mac 或不同 harness 的结果冒充 Windows 结果。

下一步：读取新的 W4-001 任务，先交付固定性能基线和原始数据，再做任何优化；每次优化必须有 PacketTunnel/独立 peer 证据和回归数据。
# 审核反馈

review_id: R011
task_id: W3-001
decision: CHANGES_REQUESTED_BEFORE_USER_ACTION
reviewed_branch: main
reviewed_head: c95575588c934f41e953f285856cd66875b300ba
reviewed_fingerprint: ee5f8720e51b5b132d9e611031fcd22294650618839723537bc187b4e02f74fd
reviewed_state: READY_FOR_REVIEW；candidate head 为当前 main 祖先且指纹精确匹配；R011 检查期间业务源码稳定

> 初审用于建立起点。**未通过 Windows 构建，未批准整项目完成。**
> 以下区分“已实测失败”与“静态代码发现”。Devin 先处理 W0；W1 及之后的 findings 保留排队。

## R011 — 格式门禁关闭；管理员验证仍因真实副作用和复用风险被阻断

### 结论

- **R010-F02 CLOSED（仅格式部分）**：当前候选运行 `cargo fmt --manifest-path ./core/Cargo.toml -- --check` exit 0。A1–A31 的协议正确性/互通声明仍是 review debt，不因格式通过获得批准。
- **R010-F01 PARTIAL**：cleanup 已保存运行前 PnP ID，并拒绝删除快照中的 adapter；纯 ownership fixtures 加入 harness。该修复防止 finally 删除既有 adapter，但没有阻止测试腿先打开并重配置既有同名设备，且 `-DryRun` 仍有真实文件/环境/设备读取副作用。
- **真实 UAC 腿继续禁止运行。**

### R011-F01 · P1 · W3 precondition · 既有同名 adapter 会被测试腿复用和重配置

- **触发条件**：运行前已存在名为 `ShadowCore` 或 `ShadowCore7` 的 Wintun adapter。
- **源码位置**：`core/scripts/w3-admin-verify.ps1:265-300` 只记录 `$beforeIds` 后继续执行；`core/src/tun/wintun.rs:150-164` 为 open-or-create；`core/src/main.rs:336-410` 与 `core/src/tun/wintun.rs:887-907` 会对同名设备执行 `netsh ... set address`。
- **影响**：cleanup 虽留下既有设备，但测试过程中可能 `WintunOpenAdapter` 复用它，并覆盖其 IPv4 地址或向其注入/读取流量。脚本退出后不会恢复原 adapter 配置。
- **修复要求**：在复制 DLL、启动任何腿、调用 windows-env 之前，精确查询两个测试名；发现任一既有 adapter（无论是否 Wintun）立即 fail closed，记录 Name/PnP ID，且不触碰 DLL/env/device。随后才允许记录空基线并执行腿。增加免权限 plan fixture：pre-existing `ShadowCore`、pre-existing `ShadowCore7`、同名非 Wintun 都必须阻止 legs；零预存在才允许。

### R011-F02 · P2 · W3 dry-run · `-DryRun` 仍修改真实文件和进程环境

- **实测**：`powershell ... w3-admin-verify.ps1 -DryRun` exit 0，但日志明确显示随后 cleanup “removed the DLL copy placed beside the exe”。静态路径还会执行 `Copy-Item $dll $dllBesideExe`、`Remove-Item Env:SHADOWCORE_WINTUN_DLL`、加载 `windows-env.ps1` 和枚举真实 adapters。
- **影响**：DryRun 不再是纯验证；若进程被强杀于 copy 与 finally 之间，可残留/覆盖 beside-exe DLL。它也无法证明“删除调用数为 0”，没有满足 R010-F01 的验收条件。
- **修复要求**：DryRun/fault injection 必须在任何真实 copy/env mutation/windows-env dot-source/pnputil/device mutation 前分流到纯 plan。允许只读取/校验项目内输入文件 hash；adapter 行为用注入 fixture，不查询或操作真实设备。Harness 要断言 mutation journal/call counters 中 Copy/Remove/PnP/Env/leg 均为 0，而不是仅凭最终 before/after hash 相同。

### R011 实际验证

| 命令 | 退出码 | 结果 |
| --- | ---: | --- |
| `w3-admin-verify.ps1 -HarnessSelfTest` | 0 | watchdog、guard、ownership fixture、fault injection PASS；beside DLL 前后均 ABSENT |
| `w3-admin-verify.ps1 -DryRun` | 0 | 输出 PASS，但实际复制后删除 beside DLL；因此不满足零副作用要求 |
| `cargo fmt --manifest-path ./core/Cargo.toml -- --check` | 0 | clean，关闭 R010-F02 的格式项 |
| `python coordination/probe.py` | 0 | fingerprint `ee5f8720…`，candidate_matches=true |

### 下一步

SWE-2 按 R011-F01/F02 修复管理员 harness，使用 `handoff.py revising --feedback R011`，只在新候选稳定后 `handoff.py ready`。A1–A31 继续作为未审清单，后续拆包。**R012 明确放行前，用户不要运行 UAC 脚本。**

## R010 — R009 修订通过定向检查，但管理员脚本仍不得运行

### 结论

- **R009-F01 CLOSED**：`Test-WintunDeviceId` 大小写不敏感地仅接受 `SWD\Wintun\` 与 `ROOT\Wintun\`；10 个正负 fixture 在 `-HarnessSelfTest` 中通过。
- **R009-F02 CLOSED**：主 try 异常由 catch 计入 `$fail`；cleanup 异常单独计入；fault injection 的 precondition/hash/child 均非零并执行 cleanup，clean dry-run 才输出 PASS。
- Wintun mock 定向测试 **13 passed / 0 failed / 1 ignored**；DeviceWait **6 passed / 0 failed**；真实管理员腿仍未运行。
- 候选叠加了 A1–A30 自主包。R010 只关闭上面两项，不批准这些包，也不把其自报互通结果视为独立审核。

### R010-F01 · P1 · W3 cleanup ownership · 会删除运行前已存在的同名 Wintun adapter

- **触发条件**：机器在脚本启动前已有名为 `ShadowCore` 或 `ShadowCore7` 且 PnP ID 属于官方 Wintun enumerator 的 adapter；或执行 `-DryRun`/fault injection 时存在这种 adapter。
- **源码位置**：`core/scripts/w3-admin-verify.ps1:231-234,285-328`。脚本采集 `$before` 但 cleanup 不使用它；finally 无条件按两个名字查找并执行 `pnputil /remove-device`。
- **影响**：测试脚本可能删除并非本轮创建的用户 adapter。`-DryRun` 名称也具有误导性：腿虽打桩，finally 仍会真实删除设备。删除后仅靠 adapter 名称无法恢复原配置。
- **实测边界**：本机当前没有这两个名字，因此 R010 的自测没有实际删除设备；这不能证明逻辑安全。
- **修复要求**：启动时保存 `{Name,PnpId}` 精确集合；cleanup 只允许删除 `after - before` 且名字属于本轮测试名、PnP ID 通过 Wintun guard 的新设备。运行前同名设备应在任何腿开始前 fail closed，或完整保存并可证明恢复；推荐 fail closed。`-DryRun` 和 fault injection 禁止调用真实 `pnputil`、复制/删除真实 beside-exe DLL 或改变真实 adapter/env，只验证纯计划/fixture。增加免权限 mock/fixture：pre-existing exact-name Wintun 保留、新建 exact-name Wintun 删除、相同名字非 Wintun 拒绝、DryRun 删除调用数为 0。

### R010-F02 · P2 · A1–A30 review debt · 当前候选不满足其“cargo fmt clean”声明

- **触发条件**：在 fingerprint `4b45fd83…` 上从 Windows 项目环境运行 `cargo fmt --manifest-path ./core/Cargo.toml -- --check`。
- **结果**：exit 1；多个自主包文件产生格式 diff，包括 `backend/mieru.rs`、`backend/openconnect/tests.rs`、`backend/ssh/tests.rs`、`backend/ssh/udpgw.rs` 等。
- **影响**：`DEVIN_STATUS.md` 中 A1–A30 多处“cargo fmt clean”不是当前叠加候选的真实状态；这也说明这些大包尚不能按状态文件中的整体声明接收。
- **修复要求**：在不改变语义的前提下运行并提交项目格式化，重新执行 `cargo fmt --check`。随后将 A1–A30 拆成可审核清单，每包给源码文件、PacketTunnel 证据入口、独立 peer 腿、测试过滤器和未验证边界；不要再把 30 个包堆进一个 iteration 让一个指纹承载所有审批。

### R010 实际命令与结果

| 命令 | 退出码 | 结果 |
| --- | ---: | --- |
| `powershell ... w3-admin-verify.ps1 -HarnessSelfTest` | 0 | watchdog timeout 后无孤儿；guard/fault/clean dry-run PASS |
| `cargo test ... tun::wintun::tests:: -- --nocapture` | 0 | 13 passed，真实 adapter 1 ignored |
| `cargo test ... device_wait_ -- --nocapture` | 0 | 6 passed |
| `cargo fmt --manifest-path ./core/Cargo.toml -- --check` | 1 | 当前叠加候选格式不 clean |
| `python coordination/probe.py` | 0 | HEAD `56e1fe06…`，fingerprint `4b45fd83…`，candidate_matches=true |

### 下一步

SWE-2 醒来后先运行 `python coordination/next_action.py --role worker`，应得到 `FIX_REVIEW`；随后运行 `python coordination/handoff.py revising --feedback R010`，只修 R010-F01/F02 并重新交付。**在 R011 明确批准之前，用户不要运行 UAC 管理员脚本。** A1–A30 保持待审，不因 W3 脚本修订而获得批准。

## R001：目录隔离与最新授权

Windows 已迁至独立的 `ShadowCore-Windows`。原 `ShadowCore` 不得编辑或构建。每 5 分钟由 Codex 备份 patch、pull、审阅并 push，Git 冲突由审核官处理。W0 构建阻塞仍未修复；原 R000-F01 至 F09 作为 Windows 副本的待办保留。

隔离后已检查：Mac 工作区无本轮残留；Windows 工具与缓存根正确。Git 同步工具已在项目内独立测试仓库验证：Mac pull 保留 Windows 未提交改动、patch 包含新文件、备份不污染真实 index、checkpoint 仅涉及 Windows、普通 push 成功、冲突保存并中止而不丢本地版本、不会产生 stash。该验证不等于 Rust 内核验收。

## 本轮结论

首个阻塞是工具链 host/target 不一致，而非已定位到业务协议错误。
复跑 `cargo test --no-run -j 1`，exit 101，证据在 `core/artifacts/review-r000/build.log`。
Windows 源码尚未完成编译，所以新 Wintun、WSAPoll、互通脚本和新增回归测试均不能算验收通过。
交接期间 Git refs 外部更新，收尾已重新核对 main 与源码指纹。构建日志中的 host 链接错误与业务源码无关，仍是当前阻塞。

另：远端 `0a721def` 已提交 pool 内部缓冲排空/默认开关修复，`397fbe18` 已提交 Fake-IP 反查与 hijack；尚未适配到 Windows 独立代码树。W1 前必须先查看这些 diff，不能把 Mac 已报告修复的事项当成全新问题，也不能把其通过结果直接算到本地。

## Findings

### R000-F01 · P1 · W0 · 已实测：GNU host 缺少匹配的 GCC runtime

位置：`core/scripts/windows-env.ps1`、项目内 Rust host 选择。

当前 host 是 `x86_64-pc-windows-gnu`，target 是 gnullvm，链接器实际来自 LLVM-MinGW。
Cargo 构建 host build script 时请求 `-lgcc_eh` 与 `-lgcc`，LLVM-MinGW 无相应 GCC 库，故失败。
仅添加 gnullvm target 不解决 build script/proc macro 的 host 依赖。使用一致的完整工具链，不伪造或绕过运行库。

验收：原生 `cargo test --no-run` 和 release 构建成功；报告 host/target 与运行时依赖。

### R000-F02 · P1 · W1 · 静态发现：WouldBlock 会丢失保留的尾部

位置：`core/src/stream.rs` 的 `flush_pending`（约 232 行）、`flush_remain`（约 273 行）。

两者先 `take()` 缓冲，再对 `sink.write(...)` 使用 `?`。一旦短写之后的重试返回 WouldBlock/Interrupted，函数提前返回，尾部不再放回状态机。
这破坏了“已读取/已接受的字节仍由本层保管直到成功发出”的契约。

验收：新测试 `would_block_preserves_both_retained_tails`，以及 Interrupted、连续多次拒绝、最终恢复的字节一致性。
该测试已写入但尚未执行，不能把“预期失败”写成“已运行失败”。

### R000-F03 · P1 · W1 · 静态发现：旧 client-bound 尾部尚未排空时，新写会覆盖它

位置：`core/src/stream.rs::write_to_client`（约 263 行）。

`flush_remain` 可以仅推进部分旧数据；调用者仍立即写入新块，并可能用新块替换 `self.remain`。
新数据因此可能越过旧尾部，或旧尾部被遗失。

验收：`a_partial_client_retry_cannot_overwrite_the_previous_tail`，以及完整字节顺序断言。不要仅断言最终长度。

### R000-F04 · P1 · W1 · 静态发现：rx_holds 时仍提前从客户端取数据

位置：`core/src/tunnel.rs::service`，`let read = ... drain_client...`（约 422 行）。

是否 `!f.rx_holds` 的判断发生在 `drain_client*` 调用之后。这个调用已把新数据写进 `f.rx.window()`，可覆盖本来要重试的块；随后结果又可能因 rx_holds 被忽略。

验收：让后端主动背压，再持续输入不同字节块，恢复后每个字节按顺序到达；期间不提前消耗被保留块。
同时复核后端内部的密文队列确实会被 `flush` 驱动，不能只有 POLLOUT 兴趣而无实际排空动作。

### R000-F05 · P1 · W1 · 静态发现：半关闭早于数据排空，且 SS 会切回阻塞

位置：`io_util.rs::step`、`backend/ss.rs::shutdown_write`（约 359 行）、`tls.rs::shutdown_write`（约 172 行）、VMess 关闭路径。

当前 relay 忽略 flush/shutdown 结果便标记 ended；SS/TLS 的发送队列在非阻塞写失败后仍可能有尾部，却继续执行 FIN。
SS 关闭还把 socket 改回阻塞，这会让依赖非阻塞契约的共享 Tunnel 之后停在 read 上。

验收：队列满时结束写入，等可写后重试；结束记录只排队一次；FIN 之前字节完整；对端仍可回传；空转和阻塞均不发生。
此项尚不能被宣称为旧 SOCKS 初始挂死的根因，需单独复现其触发条件。

### R000-F06 · P2 · W1 · 静态发现：部分写持续发生时，relay Vec 的已消费前缀不会回收

位置：`core/src/io_util.rs::step`、`Half.pending` / `off`。

若每轮都有残留而从不完全排空，后续读取继续 extend 到 Vec 末尾；逻辑 leftover 可以有界，但存储着已消费前缀的 Vec 长度仍持续增长。

验收：持续部分写和流量输入下监控队列长度/容量，稳定在声明上限；完整顺序不变。

### R000-F07 · P1 · W3 · 静态发现：Windows TUN 自测仍运行 Unix 命令

位置：`core/src/main.rs::tun_selftest`（约 207 行）。

仍使用 `ifconfig` 与 Unix ping 参数。因此即使 Wintun 后端编译通过，`-tun-selftest` 也不是 Windows 验收工具。
新后端还需要验证 DLL/适配器/会话/借用包/等待事件的释放和错误路径。

验收：Windows 专用、可恢复的测试步骤；免权限测试和真实网卡实测分别记录；未运行的真网卡项不得填 PASS。

### R000-F08 · P2 · W2 · 静态发现：测试对端与解码器可能共享错误边界

位置：`core/scripts/interop/main.go::relayTo/writeRecord`；`cipher.rs::ss::Opener::payload_len`。

Go relay 使用 16*1024 的读块，并直接写出该长度；Rust 的发送端声明上限 0x3fff，接收端却没有对相同上限做检查。
因此两端互通可能掩盖超上限帧的问题。先明确协议版本的公开边界，再同时修量具与解析验证，并用 Xray 等独立实现核对。
另需检查 Go Trojan relay 的 EOF：两次 io.Copy 结束后没有明确转发对应 CloseWrite，某些等待 EOF 的 origin 会卡住。

验收：边界长度、非法长度和等待 EOF 才回复的 origin；测工具修复有独立证据，不通过放宽内核断言凑绿。

### R000-F09 · P2 · W1/W2 · 静态发现：入站成功回复早于实际 dial

位置：`core/src/inbound/socks5.rs::handshake`、`http.rs::handshake`、`inbound/mod.rs::handle`。

解析握手时已经回复 SOCKS success/HTTP 200，而真实后端建连发生在之后。连接失败时客户端会得到不真实的成功状态。
SOCKS 方法列表也未验证是否包含 no-auth。需要把解析、建连结果和回复语义对齐，并给握手长度/时间设置边界。

验收：对端拒绝连接、无共同认证方法、分段/流水线握手、无终止符头部；成功路径仍保留预读数据。

## 下一步

Devin 仅执行当前 `DEVIN_TASK.md` 的 W0。交付后按 W0 的验收范围复核，再安排 W1。
Codex 不继续代写内核；发现的实现问题通过本文件返回。

## R002：候选复核（2026-09-22）

### 结论

**CHANGES_REQUESTED。** 候选身份有效，审核前后均为 `main` / `9087eecb3510155cf1312b22986cfc2b49f26fd0` / `b4cd8f131dd8b94d264bb55ae243ad75c0ede949ace2bae3974270fcb9dc1afd`。本机单元测试、release 构建、格式检查和 loopback 均通过，但 W0 的 Git Bash 交付路径仍产生未声明的 `libunwind.dll` 运行时依赖；另有一个可由远端 UDP 输入触发的 QUIC 解析 panic，以及 R000-F05 的 VMess 关闭错误传播缺口。因此不能通过 W0，也不能把本轮大范围后续功能视为已验收。

当前候选相对基线涉及 34 个 tracked 文件、约 `6975 insertions / 541 deletions`，并新增 `dns_server.rs`、`icmp.rs`、`quic_sni.rs`、`rules.rs` 等业务模块；而 `DEVIN_TASK.md` 仍只授权 W0，并明确排除新协议和规则引擎。本轮只复核 W0、未关闭 findings 和高风险新增路径；未逐项验收这批未分配的后续功能，测试通过不等于 PacketTunnel 行为等价。

### R002-F01 · P1 · W0 · Git Bash 构建仍依赖 `libunwind.dll`

- **触发条件**：按交付说明执行 `. ./core/scripts/windows-env.sh` 后构建 release，再把 exe 放在不含 LLVM-MinGW `bin` 的普通环境运行。
- **影响**：`windows-env.sh` 将 MSYS 路径 `/c/Users/.../.tools/lib-static` 原样写进 `CARGO_ENCODED_RUSTFLAGS`；Windows linker 没有从该目录取到静态 `libunwind.a`，最终 exe 导入 `libunwind.dll`。构建时 PATH 含 LLVM-MinGW，掩盖了部署失败；普通环境启动 exit 127。`DEVIN_STATUS.md` 的“无 libunwind.dll 依赖”以及 PowerShell/Git Bash 等价复现声明不成立。
- **源码位置**：`core/scripts/windows-env.sh:27-34`，尤其 `:32-33`。PowerShell 的 Windows 原生路径实现可产生静态结果，问题限定在 Bash 对应物。
- **真实命令与结果**：
  - `source ./core/scripts/windows-env.sh && cargo build --manifest-path ./core/Cargo.toml --release`：exit 0。
  - `llvm-readobj --coff-imports core/target/x86_64-pc-windows-gnullvm/release/shadowcore.exe`：exit 0，明确列出 `Name: libunwind.dll` 及 `_Unwind_*`。
  - 不加载环境执行 `./core/target/x86_64-pc-windows-gnullvm/release/shadowcore.exe -version`：exit **127**，无版本输出。
  - 进程级绕过本机 PowerShell execution policy、dot-source `windows-env.ps1`，在 `.tools/reviewer/target-powershell` 独立 release 构建：exit 0；同一 `llvm-readobj` 输出**无** `libunwind.dll`；不加载环境运行该 exe 的 `-version`：exit 0。
- **修复要求**：Bash 脚本给 rustc/linker 的 `-L` 必须转换为 Windows 可识别路径（例如项目已有 `cygpath -m` 方案），并增加两条门禁：COFF imports 不含 `libunwind.dll`；清理项目工具 PATH 后 release exe 仍能运行 `-version`。不得通过复制 DLL 到输出目录把静态声明改成动态捆绑。

### R002-F02 · P1 · 新增 QUIC Initial 解析可被畸形 token length 触发 panic

- **触发条件**：QUIC 嗅探入口收到长度至少 20 的 IETF Initial，token-length varint 声明的 token 超过实际 datagram。该入口会在 UDP 443/8443 或长头形态上由不可信网络数据触发。
- **影响**：进程发生 bounds-check panic，形成远端拒绝服务；这不是“提取失败返回 None”。
- **源码位置**：`core/src/quic_sni.rs:304-310`。`len_at = token_at + token_varint + token_len` 后只检查 `p.len() == len_at`，当 `len_at > p.len()` 时下一行直接索引 `p[len_at]`。同文件 frame walker 的 `after_off + len_len + len` / `off + len` 也应统一使用 checked arithmetic，不能依赖 release wrapping。
- **IDA 核对**：通过现有 `ida-pro-mcp/py_eval` 定位并反编译 `0x1004b508c _quic_extract_ietf_quic_sni`；原二进制也呈现只比较 `a2 == v19` 的危险形态。Rust 重实现不能把原版越界行为变成安全语言中的可控进程 panic；对畸形输入的外部契约应是拒绝解析。
- **修复要求**：所有由 QUIC varint 派生的偏移使用 `checked_add`/有序边界检查，在任何索引或切片前保证 `offset < len` / `end <= len`。新增畸形 1/2/4/8-byte varint、超长 token、超长 CRYPTO offset/length 回归，断言 `extract_sni` 返回 `None` 且不 unwind。

### R000-F05 · P1 · 仍未关闭：VMess shutdown 吞掉致命写错误

- **触发条件**：VMess 的 `w.out` 尚有密文，底层 socket 在 `shutdown_write` 排空时返回 `BrokenPipe`、`ConnectionReset` 等非 retryable 错误，或 `dup()` 失败。
- **影响**：`core/src/backend/vmess.rs:441-447` 用 `if let Ok(...)` 和 `let _ = write_pending(...)` 丢弃真实错误；只要队列仍非空就伪装成 `WouldBlock`。relay 会把死连接当作可重试背压，可能在错误/HUP 事件上反复唤醒、挂住或空转，且隐藏真实终止原因。
- **修复要求**：`dup` 和 `write_pending` 的非 retryable 错误必须原样返回；只有真实 WouldBlock 才保留队列并请求重试。增加“队列非空 + 底层 BrokenPipe/ConnectionReset”回归，断言不映射成 WouldBlock、不无限重试。现有成功/背压测试不足以关闭原 finding。

### 尚未关闭或未验证

- **R000-F08 保持 OPEN/P2**：边界解析和 Go `CloseWrite` 修改已存在，但原验收明确要求“origin 等 EOF 才回复”的端到端回归；`DEVIN_STATUS.md:168` 也承认尚未建立该用例，故不能标为完全修复。
- **R000-F07 仅部分完成**：Windows `netsh`/`ping` 路径已存在；真实 Wintun DLL、适配器/session/借用包/等待事件与管理员网卡收发仍未验证，留到 W3，不计当前 PASS。
- 声明的 `core/artifacts/W1-001/interop.log`、`bench.log` 位于 ignore 路径，当前审核读取工具被 ignore policy 拒绝；本轮没有重跑全套 interop 或 benchmark，也不采信性能数字为验收结论。
- 规则引擎、DNS TCP/DoT、SOCKS5 UDP ASSOCIATE、ICMP、MMDB、URL/UA/logical rules 和 QUIC 行为只做了风险抽查；没有形成逐项 PacketTunnel 证据验收结论。

### 本轮实际验证

| 命令 | 退出码 | 结果 |
| --- | ---: | --- |
| `source ./core/scripts/windows-env.sh && cargo test --manifest-path ./core/Cargo.toml` | 0 | 304 passed / 0 failed / 16 ignored |
| `source ./core/scripts/windows-env.sh && cargo build --release && shadowcore.exe -version && shadowcore.exe -tun-loopback` | 0 | release 成功；版本输出正确；loopback PASS |
| `source ./core/scripts/windows-env.sh && rustc -Vv && cargo -V && clang --version` | 0 | rustc/cargo 1.98.1，host gnullvm；clang 23.1.1 |
| `cargo fmt --manifest-path ./core/Cargo.toml -- --check` | 0 | 格式检查通过 |
| `llvm-readobj --coff-imports`（Git Bash release） | 0 | **导入 libunwind.dll** |
| Git Bash release 在未加载项目环境下 `-version` | 127 | 无输出，独立运行失败 |
| PowerShell 环境独立 target release + `llvm-readobj` | 0 | 无 libunwind.dll |
| PowerShell 独立 target release 在未加载项目环境下 `-version` | 0 | `shadowcore 0.2.0 (Rust, foundation)` |
| IDA `py_eval`：定位并反编译 `_quic_extract_ietf_quic_sni` | 成功 | 地址 `0x1004b508c`，用于核对 token-length 分支 |

### 下一步

Devin 将状态改为 `REVISING`、`feedback_seen: R002`，只处理 R002-F01、R002-F02、R000-F05 和 R000-F08 的关闭证据；不要继续扩展新协议/规则。重新交付时提供新的精确 HEAD/源码指纹、上述回归命令与持久日志。W0 未通过，因此本轮不推进 `DEVIN_TASK.md` 到下一阶段。

## R003：R002 修订复核（2026-09-22）

### 结论

**W0 APPROVED，带一个不阻塞 W0 的测试脚本 follow-up。** 候选在审核前后保持 `main` / `9087eecb3510155cf1312b22986cfc2b49f26fd0` / `fbc43468b0126a3c12f9848a5f3cfc6e1c40305c001ded255c766a2768987140`。R002-F01、R002-F02、R000-F05、R000-F08 均有对应代码修复、定向回归和独立复核证据，可关闭。

此结论只批准 **W0 Windows 原生构建阶段**，并关闭上述四项修订；不等于批准当前候选中规则引擎、DNS/DoT、UDP ASSOCIATE、ICMP、MMDB、URL/UA/logical rules、QUIC 等大范围未分配功能。R000-F07 的真实 Wintun 网卡验证继续留到 W3。

### Finding 关闭

- **R002-F01 CLOSED**：`windows-env.sh` 现在把所有 native-facing 路径转为 Windows 形式，并通过 `MSYS2_ENV_CONV_EXCL` 保持 `CARGO_ENCODED_RUSTFLAGS` 字节不被 MSYS 二次改写。审核者实跑 `bash core/scripts/verify-runtime.sh`：`BUILD_EXIT=0`、`GATE1_OK`、clean-PATH `-version`/`-tun-loopback` 均 exit 0；COFF imports 无 `libunwind.dll`。
- **R002-F02 CLOSED**：QUIC token、CRYPTO span、CONNECTION_CLOSE reason 与 GQUIC 累计偏移已使用 checked arithmetic/边界检查。畸形 1/2/4/8-byte varint、超长 token/frame 测试全部通过，入口不 unwind；正常 RFC 9001 向量仍解析。
- **R000-F05 CLOSED（本轮复核的 VMess 分支）**：`VmessStream::shutdown_write` 对 `dup`/`write_pending` 使用 `?`，BrokenPipe/ConnectionReset 原样返回；只有真实未排空队列返回 WouldBlock。致命错误和背压/真 FIN 两组回归通过。
- **R000-F08 CLOSED**：新增真 socket 的 client→生产 `handle`/`relay`→origin 端到端用例；256 KiB 请求后立即 half-close，origin 仅在 EOF 后回复。审核者复跑通过，完整请求、FIN 顺序和反向回复均有断言。

### R003-F01 · P2 · W1 测试基础设施 · PowerShell 验证脚本不是硬门禁

- **触发条件**：`cargo test`、release build、`llvm-readobj` 检查、clean-PATH `-version` 或 loopback 任一失败，然后以 PowerShell 脚本进程退出码判断门禁结果。
- **影响**：`core/scripts/verify-w1.ps1` 只打印 `*_EXIT` / `GATE1_FAIL`，不累计失败、不 `exit 1`；`$ErrorActionPreference='Continue'` 还会继续使用旧 exe。调用方可能在测试、构建或运行时依赖检查失败后仍得到脚本成功退出，形成假绿。
- **源码位置**：`core/scripts/verify-w1.ps1:3,9-13,16-46`。
- **要求**：保存每个 native command 的真实退出码，测试或 build 失败立即停止；imports、clean launch、loopback 失败累计为非零并在末尾 `exit $fail`；缺少 exe 或 `llvm-readobj` 也必须失败。`-tun-selftest` 缺 Wintun 是已知部署项，可单独记录而不污染免权限 gate。
- 此项不推翻本轮审核者独立执行的 W0 证据，因此不阻塞 W0；必须在 W1 交付前修复。

### 本轮实际命令与结果

| 命令 | 退出码 | 结果 |
| --- | ---: | --- |
| `bash core/scripts/verify-runtime.sh` | 0 | build 通过；无 `libunwind.dll`；clean-PATH version/loopback PASS |
| `cargo test ... malformed_` | 0 | 5 passed；含 3 条 QUIC 畸形输入回归 |
| `cargo test ... shutdown_write_` | 0 | 4 passed；含 VMess fatal/backpressure 与 SS shutdown |
| `cargo test ... relay_flushes_the_request_before_the_eof_the_origin_waits_for` | 0 | 1 passed |
| `cargo fmt --manifest-path ./core/Cargo.toml -- --check` | 0 | clean |
| `probe.py`（验证后） | 0 | HEAD/源码指纹与候选精确匹配 |

### 未验证项

- R002 声明的 ignored artifact 日志仍受当前审核读取工具的 ignore policy 限制；本轮采用独立 gate 与定向测试，不重跑 interop/benchmark。
- 本轮没有真实 Wintun DLL/管理员网卡收发，没有性能对照结论，也没有为大范围后续功能给出整体等价结论。

### 下一步

`DEVIN_TASK.md` 已推进到 W1 定向验收。Devin 先修 R003-F01，并只围绕 W1 数据完整性、背压、关闭与入站语义整理交付；不要继续扩展新协议或规则。新的 READY 候选必须给出准确 fingerprint、持久日志和 W1 findings 对照。

## R004：W1-001 定向复核（2026-09-22）

### 结论

**CHANGES_REQUESTED。** 候选在审核前后保持 `main` / `9087eecb3510155cf1312b22986cfc2b49f26fd0` / `27a84d3bea9c768b5b48e1b6bcde6ff536fccc42905f085cb23dd18b07c005e7`。R003-F01 的 PowerShell fail-closed gate 已修复并独立验证；R000-F02/F03/F04/F05/F06/F09 的现有定向回归均通过。但对 `writeGeneration` 的 IDA 复核发现 Rust 状态机把“失效 epoch”错误实现成“每次成功写递增的序号”，W1 的流状态契约仍不能通过。

### 已关闭

- **R003-F01 CLOSED**：`verify-w1.ps1` 现在 test/build 失败立即退出，缺 exe/llvm-readobj 和 imports/clean-launch/version/loopback 失败均返回非零；Wintun selftest 仅记录。正常 gate exit 0；动态 `libunwind.dll` 的受控坏产物 exit 1；不存在产物也返回非零。
- **R000-F02/F03/F04/F05/F06/F09 原 findings 的指定触发路径可关闭**：新增连续拒绝恢复、TLS 单 close_notify、分段/流水线/Mixed sniff 测试与既有短写、rx_holds、SS/VMess shutdown、Vec 前缀回收、dial 后回复测试均通过。此结论不覆盖下面新发现的 generation 契约。

### R004-F01 · P2 · W1 · `writeGeneration` 语义与 PacketTunnel 相反

- **触发条件**：任何一次完整 remote write；部分写排空后再写也会进入同一状态机。
- **源码位置**：`core/src/stream.rs:201-224`、测试 `:472-481`。当前代码用当前 generation 组 tag，却在每个完整写成功后 `gen += 1`；部分写/尾部排空不递增。`tag_packs_generation_and_length` 还把该行为固定为预期。代码树中没有与原版 `discardPendingSocketWrites` 对应的 generation invalidation 操作。
- **IDA 证据**：
  - `0x100184090 -[DLWTcpStream enqueueSocketWriteWithData:]`：每次写的 tag 都是 `(current writeGeneration << 32) | length`，普通 enqueue 不修改 generation。
  - `0x1001850a8 -[DLWTcpStream tcpSocket:didWriteDataWithTag:]`：仅当 callback tag 的高 32 位等于**当前 epoch**时扣减 pendingLength/ACK。
  - `0x1001841d0 -[DLWTcpStream discardPendingSocketWrites]`：清零 pendingLength 后才将 generation 加一，用于使旧异步 callback 失效；达到高位时关闭。
- **影响**：Rust 返回的 tag 在完整写返回时立即与 `generation()` 不一致，无法表达原版“同一 epoch 下多个 outstanding writes、discard 后统一失效”的回调契约；未来接入 tag callback 会把刚成功的写误判成 stale。当前 tunnel 丢弃返回 tag，因此即时数据路径暂未触发该误判，但状态机本身不等价，并会在约 `2^31` 次完整小写后无故触发 overflow/FINISHING，而原版只在 discard epoch 增长时触发。
- **修复要求**：普通完整写、部分写和 pending 排空均不得递增 generation；新增显式 `discard_pending_socket_writes`（或等价生命周期入口）清理对应 pending accounting 并仅在该操作递增 epoch，保留高位关闭保护。回归至少覆盖：同 epoch 多次 tag 高位相同；partial→flush→next write 仍同 epoch；discard 后旧 tag 与新 epoch 不匹配且只递增一次；overflow 只由 discard/invalidate 触发。不要只修改测试迎合现状。

### 本轮真实命令与结果

| 命令 | 退出码 | 结果 |
| --- | ---: | --- |
| PowerShell `verify-w1.ps1` | 0 | 315 passed / 0 failed / 16 ignored；release、imports、clean launch、loopback；`VERIFY_W1: PASS` |
| `verify-w1.ps1 -ExeOverride <动态 libunwind 坏产物绝对路径>` | 1 | `GATE1_FAIL`，clean launch `-1073741515`，`VERIFY_W1: FAIL` |
| `verify-w1.ps1 -ExeOverride <missing>` | 非零（审核 shell 报 1） | 缺失产物 fail-closed；状态文件所记 exit 2 未在当前 shell wrapper 中复现，但不影响非零门禁要求 |
| `cargo fmt --manifest-path ./core/Cargo.toml -- --check` | 0 | clean |
| `cargo test ... tag_packs_generation_and_length` | 0 | 1 passed；该测试当前验证的是与 IDA 相反的 generation 预期 |
| IDA `py_eval` 反编译 enqueue/callback/discard 三函数 | 成功 | 地址与分支见 R004-F01 |
| `probe.py`（验证后） | 0 | HEAD/源码指纹与候选精确匹配 |

### 未验证项

- ignored artifact 日志仍受审核读取工具 ignore policy 限制；本轮以独立 PowerShell gate 输出为证据，没有重跑 interop 或 benchmark。
- R000-F07 的真实 Wintun 网卡项继续留 W3；候选中的 W2/W5 大范围协议、DNS、规则与 UDP 功能仍不因 W1 定向测试而整体获批。

### 下一步

Devin 改为 `REVISING`、`feedback_seen: R004`，只修 R004-F01 并补 generation epoch 回归；保持其他业务范围稳定。重新交付后审核该 finding，通过后再推进 W2。

## R005：R004-F01 修订复核（2026-09-22）

### 结论

**W1 APPROVED。** 候选审核前后保持 `main` / `9087eecb3510155cf1312b22986cfc2b49f26fd0` / `a80c454f7848d7fa4939ebf3f2f97d440782d55e2c814b0a899ed8fba15ea1e0`。R004-F01 已按 PacketTunnel 的 generation epoch 契约修复并通过定向回归；结合 R004 已关闭的 W1 原 findings，W1 数据完整性、背压、关闭和入站语义阶段通过。

此批准仍不代表当前大候选中的 W2/W5 协议、DNS、规则、UDP 或性能结论整体获批；真实 Wintun 项继续留 W3。

### R004-F01 CLOSED

- `write_to_remote` 的普通完整写、部分写及 pending 排空均保持当前 epoch，多个 tag 的高 32 位一致。
- `discard_pending_socket_writes` 清空 retained tail/pending accounting/PENDING_FULL 后只递增一次 generation；高位保护触发 FINISHING，之后 discard 惰性。
- `close()` 在 ACK/remain 释放决策前调用 discard，顺序与原 `-[DLWTcpStream close]` 一致。
- 新增同 epoch 多写、partial→flush→next、discard stale tag、overflow-only-on-discard 四类回归；原错误测试已改为 clean write 不推进 epoch。

### IDA 复核

通过 `ida-pro-mcp/py_eval` 重新反编译：

- `0x100184090 enqueueSocketWriteWithData:`：tag 使用当前 generation，enqueue 不修改 epoch。
- `0x1001850a8 tcpSocket:didWriteDataWithTag:`：高 32 位匹配当前 epoch 才处理 callback。
- `0x10018419c discardPendingSocketWrites`：清 pendingLength；仅未触及保护位时 generation+1，越界调用 close。
- `0x10017fbfc close`、`0x10018451c backendClose`、`0x1001845bc backendCloseSocket`：拆除路径在其他释放动作前 discard。

Rust 当前同步 tunnel 尚未消费异步 callback tag，候选已如实记录这一架构差异；本轮批准的是保存并正确表达 epoch 契约，不宣称已实现不存在的异步 socket callback。

### 本轮实际验证

| 命令 | 退出码 | 结果 |
| --- | ---: | --- |
| `cargo test --manifest-path ./core/Cargo.toml stream::tests::` | 0 | 18 passed / 0 failed；含四条 generation 回归及背压/顺序测试 |
| `cargo fmt --manifest-path ./core/Cargo.toml -- --check` | 0 | clean |
| IDA `py_eval`：close/backendClose/backendCloseSocket/discard | 成功 | 调用次序与 epoch 分支核对完成 |
| `probe.py`（验证后） | 0 | HEAD/源码指纹与候选精确匹配 |

### 未验证项

- 本轮未重复运行已经在 R004 独立通过的完整 W1 PowerShell gate，也未运行 interop/benchmark。
- 真实 Wintun DLL/管理员网卡、W2 独立互通矩阵、W4 性能对照及大范围 W5 功能仍待各自阶段验收。

### 下一步

`DEVIN_TASK.md` 已推进到 W2。Devin 应先按 W2 固定测试量具可信度和独立对端矩阵，保持任务边界，不继续无界扩展功能。审核者已在记录 R005 后恢复 600 秒持续轮询。

## R006：W2-001 独立互通复核（2026-09-22）

### 结论

**CHANGES_REQUESTED。** 当前 main 因其他已提交变化前进至 `537ccd5ae4faa0f1cf97b0ad7c51d61e8be7bf0b`；交付的 `candidate_head=9087eecb…` 是其祖先，Windows candidate fingerprint `307c977886fbccd87112c3489e87b47cb4b8aa55c5a13618f02a11928d722306` 与当前源码精确一致，候选身份有效。

审核者独立执行完整 W2 gate，38 legs 全部实际 PASS，fails=0/skips=0；peer/filter 计数、SS 边界、TLS 负例、Xray/sing-box、DNS、UDP associate、内存 TUN、16 并发和内容校验均得到真实输出。量具整体方向正确，但任务明确要求 2 MiB 双向载荷，当前上传只发送 1 MiB；另外 ignored-test runner 没有总超时，peer 在握手/读取阶段停滞会让整个无人值守 gate 永久挂起。W2 尚不能通过。

### R006-F01 · P2 · W2 · “2 MiB 双向”门禁实际只上传 1 MiB

- **触发条件**：执行 AES-256-GCM 的 `W2 big` leg。
- **源码位置**：`core/scripts/interop/w2client.py:157-182`、`core/scripts/interop.sh:204-214`。
- **实际行为**：下载严格验证 `2 << 20` 字节；上传数据固定为 `1 << 20`。脚本 PASS 文案也明确写“2 MiB down + 1 MiB up”，但失败分支和 W2 验收把它称作“2 MiB bidirectional”。
- **影响**：没有覆盖任务要求的至少 2 MiB client→proxy→SS→origin 持续上传；较大的发送方向背压、分块、half-close/响应等待问题仍可能漏检，当前 PASS 不能满足矩阵。
- **修复要求**：上传改为至少 `2 << 20`，origin digest/长度逐字节验证保持；PASS/FAIL/manifest 文案必须准确写 2 MiB down + 2 MiB up。最好让大小由显式参数传入并在输出中记录，防止常量和文案再次漂移。

### R006-F02 · P2 · W2 量具 · ignored peer tests 无总超时，可永久挂起

- **触发条件**：Go/Xray/sing-box 端口已监听，但随后停止发送协议字节、TLS 握手或 SS payload；`run_ignored` 启动的 Rust test 卡在阻塞 read/connect。
- **源码位置**：`core/scripts/interop.sh:63-80`；典型无界读取见 `core/src/backend/ss.rs:825-855` 的边界互通测试。`run_ignored` 直接调用 `cargo test`，没有 watchdog/timeout；0x4000 boundary 的 read loop 对 WouldBlock 也没有 deadline。
- **影响**：失败既不会变成 FAIL，也不会留下最终 manifest/summary；整个无人值守审核与 cleanup 停在该 leg，违背 W2 对“超时保留阶段和日志”以及长期监督的要求。
- **修复要求**：给每个 ignored leg 一个 Windows/Git-Bash 可复现的硬 deadline；超时杀掉该 test 进程树、记名 FAIL、保留该 leg 的 env/peer/kernel 日志并继续 summary。测试内部关键 socket 循环也应设置 deadline/read timeout，不能只依赖外层正常 peer。增加受控“监听后不响应”自测，证明 gate 有界返回非零而非挂起。

### 已独立通过的 W2 证据

- `bash core/scripts/interop.sh`：exit 0；`INTEROP-W2 PASS`；38 legs / 0 FAIL / 0 SKIP。
- direct：SOCKS5、HTTP CONNECT、分段、pipeline、512 KiB EOF digest。
- SS 两 cipher：Go framing/backend、0x3FFF 接受/0x4000 拒绝、memory-TUN、完整 SOCKS 路径；AES 另有 16 并发独立 marker、2 MiB down/1 MiB up、加密 EOF。
- SS 对 sing-box；Trojan 明文/TLS、错误 CA、错误 SNI；VMess/VLESS 分别对 Xray 26.3.27 与 sing-box 1.14.1。
- SOCKS5 UDP direct/SS；DNS UDP/TCP/DoT 与不信任证书拒绝；loopback 2 tests + tunnel suite 20 tests。
- gate 结束后通过 PowerShell `Get-Process` 检查 `ss_server/shadowcore/xray/sing-box`，无残留进程。

### 未验证项

- 首轮 6 FAIL 和 SKIP→exit 3 的历史 artifact 因 ignore policy 仍无法由审核读取；本轮源代码计数路径与完整成功运行可复核，但未人为移除 peer 重跑 SKIP 分支。
- 未运行 benchmark；真实 Wintun 网卡仍留 W3。

### 下一步

Devin 标记 `REVISING`、`feedback_seen: R006`，只修 R006-F01/F02 及相应 harness 自测，不扩展协议。新 READY 后复核 2 MiB 双向与受控 stalled-peer timeout；通过后推进 W3。审核者记录 R006 后立即恢复 600 秒轮询。

## R007：R006 修订复核（2026-09-22）

### 结论

**W2 APPROVED。** 当前 main 为 `537ccd5ae4faa0f1cf97b0ad7c51d61e8be7bf0b`；交付 candidate_head 是其祖先，Windows fingerprint `ba074c38e5d00cb6bfaf6589387272219f55505cf1969ea4ad9729c78f8ded1a` 与审核前后源码精确一致。R006-F01/F02 均关闭，独立互通与测试量具可信阶段通过。

### Finding 关闭

- **R006-F01 CLOSED**：大流量 leg 现在显式传入并验证 2 MiB download + 2 MiB upload。下载逐字节 ramp 校验；上传由 origin 返回 SHA-256 与长度，输出记录实际 `2097152`/`2097152`，脚本与文案一致。
- **R006-F02 CLOSED**：所有 ignored peer tests 经 `run_leg_timed` 获得默认 120 秒进程树 deadline；SS boundary 与 VMess/VLESS 读取另有 10 秒内部 deadline。内置 stalled-peer 自测在 15 秒经 `taskkill //T` 杀 cargo+test 子树，保留 timeout 日志并继续 summary。

### 独立复核结果

审核者重新执行 `bash core/scripts/interop.sh`，exit 0：

- 39 named legs / 0 FAIL / 0 SKIP；过滤器实际匹配数均输出。
- direct SOCKS5/HTTP、fragmented、pipeline、EOF digest。
- SS AES/ChaCha：Go framing/backend、0x3FFF 接受/0x4000 拒绝、memory-TUN、完整 SOCKS 路径；AES 16 并发 marker、2 MiB 双向内容验证、加密 EOF；另对 sing-box。
- Trojan 明文/TLS、foreign CA、mismatched SNI、完整 TLS relay。
- VMess/VLESS 分别对 Xray 26.3.27 和 sing-box 1.14.1。
- SOCKS5 UDP direct/SS；DNS UDP/TCP/DoT 与 untrusted-cert 拒绝；loopback 2 tests、tunnel suite 20 tests。
- stalled peer 自测真实输出 `W2-TIMEOUT: killed after 15s`，随后 summary 正常 PASS。
- gate 后检查 `ss_server/shadowcore/xray/sing-box/cargo`，无残留进程。

### 本轮命令

| 命令 | 退出码 | 结果 |
| --- | ---: | --- |
| `bash core/scripts/interop.sh` | 0 | 39 legs / 0 fails / 0 skips；2 MiB down+up；timeout self-test PASS |
| PowerShell `Get-Process` 定向检查 | 0 | 无相关残留进程 |
| `cargo fmt --manifest-path ./core/Cargo.toml -- --check` | 0 | clean |
| `probe.py` | 0 | HEAD/源码指纹与候选匹配 |

### 边界与下一步

W2 通过不等于真实 Wintun、性能或全部 W5 功能通过。`DEVIN_TASK.md` 已推进 W3：真实 Windows TUN/系统集成。若缺 Wintun DLL 或管理员权限，Devin 必须先完成所有免权限 ABI/生命周期/等待事件测试，再把唯一需要用户执行的真网卡步骤和恢复命令写清，不能把未运行项填 PASS。审核者记录 R007 后立即恢复 600 秒轮询。

## R008：W3 BLOCKED 候选核查（2026-09-22）

### 结论

**CHANGES_REQUESTED_BEFORE_USER_ACTION。当前不要运行管理员脚本。** 最终候选为 `main` / `537ccd5ae4faa0f1cf97b0ad7c51d61e8be7bf0b` / `2dfd3cea87e601c9b7e5c1971ad1620f0dde798e20b6b339defbdc6a4033dfe5`。免权限 mock-ABI、生命周期、背压和 DeviceWait 定向测试均通过；管理员权限确实是最终真实网卡腿的外部阻塞。但当前管理员测试自身有一个会构造畸形 IPv4 burst 的确定性缺陷，且恢复命令在本机不存在、异常路径没有可靠 cleanup/watchdog。必须先无权限修正并复核，才能请用户接受 UAC。

审核期间候选曾从 `9514…` 变化到最终 `2dfd…`；本结论已重新读取最终源码，未把旧指纹测试当作最终通过。

### R008-F01 · P1 · W3 admin leg · 16 包 burst 修改了 IPv4 total length，不是 IP ID

- **触发条件**：管理员 ignored test 进入 `for i in 0..16` 的 TUN→host burst。
- **源码位置**：`core/src/tun/wintun.rs:896-924`，尤其 `p[3] = i`。
- **影响**：IPv4 total length 位于 bytes 2..4，identification 位于 bytes 4..6。代码把 total-length 低字节从真实 packet 长度改成 0..15，却注释为“ip id varies”；随后重算出的 checksum 只会让畸形长度字段自洽，Windows 应丢弃这些 packet。管理员测试将稳定失败或无法证明 16 包收发/顺序，不能据此要求用户运行。
- **修复要求**：保持 bytes 2..4 等于实际 packet 长度；如需唯一 ID，修改 bytes 4..6，并清零/重算 header checksum。增加纯免权限 packet-builder 单测，逐包断言 version/IHL、total length、ID、checksum、UDP length和 payload marker；管理员腿只发送已验证 builder 的输出。

### R008-F02 · P1 · W3 恢复安全 · 文档给出的 `Remove-NetAdapter` 不存在且脚本不执行残留清理

- **触发条件**：任一 elevated leg panic、被终止、超时或留下 `ShadowCore`/`ShadowCore7` adapter。
- **源码位置**：`core/scripts/w3-admin-verify.ps1:11-15,84-100`。
- **影响**：脚本只报告 leftover 并退出；finally 仅停止 transcript。注释建议 `Get-NetAdapter ... | Remove-NetAdapter`，但本机 `Get-Command Remove-NetAdapter` 返回不存在，Microsoft NetAdapter 模块也没有该删除 cmdlet。用户在失败后无法按交付说明恢复，违反“成功、失败、Ctrl-C 都可恢复”的管理员实验约束。
- **修复要求**：提供并实际调用一个可验证的精确 cleanup 路径，例如通过同一已校验 Wintun API 打开并关闭**仅限测试名称**的 adapter，或使用经本机验证的设备实例删除方案；不得 wildcard 删除其他 adapter。cleanup 必须在 finally 执行并复查前后 adapter diff。删除/恢复命令先做免权限存在性检查；错误文档必须移除。

### R008-F03 · P2 · W3 admin harness · elevated 两腿没有硬 deadline

- **触发条件**：`-tun-selftest`、cargo、ignored test、netsh 或驱动调用挂起。
- **源码位置**：`core/scripts/w3-admin-verify.ps1:63-82`。
- **影响**：外层 `Start-Process -Wait` 和 elevated body 都无 timeout；无人值守流程永久停在 UAC 子进程，无法进入 adapter diff/cleanup，可能保留测试接口和复制到 target 的 DLL。
- **修复要求**：两个 leg 分别使用有界 child process watchdog；超时终止完整进程树、记录 exit/timeout、进入 finally cleanup。finally 同时恢复 PATH/env、移除复制到 exe 旁的测试 DLL（若此前不存在）并验证测试 adapter 消失。增加不需管理员的 harness 自测，证明 stalled child 有界失败且 cleanup 分支执行。

### 已独立通过的免权限证据

| 命令 | 退出码 | 结果 |
| --- | ---: | --- |
| `cargo test ... tun::wintun::tests::` | 0 | 12 passed / 1 ignored（真实管理员腿） |
| `cargo test ... device_wait_` | 0 | 6 passed |
| `cargo fmt --check` | 0 | clean |
| `Get-Command Remove-NetAdapter` | 1 | 本机无该 cmdlet，恢复说明不可执行 |
| `probe.py`（最终复核） | 0 | final candidate fingerprint `2dfd…` 匹配 |

已通过内容包括 DLL 缺失/错架构/缺导出/相对路径负例、mock packet 借用释放、session→adapter→module 顺序、发送环满 WouldBlock、event 不被 CloseHandle、DeviceWait timeout/WAIT_FAILED/FD_CLOSE/跨 pass/空 socket 等。真实适配器仍未运行，不能填 PASS。

### 下一步

Devin 将状态改为 `REVISING`、`feedback_seen: R008`，只修 R008-F01/F02/F03 和免权限 harness 自测。修订 READY 后先由审核者复核脚本与 packet builder；只有通过后才再次标记 BLOCKED 并通知用户执行 UAC 命令。当前不需要用户行动。审核者记录 R008 后恢复 600 秒轮询。

## R009：R008 管理员量具修订复核（2026-09-22）

### 结论

**CHANGES_REQUESTED_BEFORE_USER_ACTION。仍然不要运行 UAC 管理员脚本。** 候选 `main` / `537ccd5ae4faa0f1cf97b0ad7c51d61e8be7bf0b` / `78d3bbc8eb8cf9df9356d280b45f05c0d3bc7a41102ea2a79fffddb371a80dcb` 审核前后稳定。R008-F01 的 packet builder 和 R008-F03 的 watchdog 已按要求修复；但新的 cleanup guard 只接受 `ROOT\WINTUN\`，而 Wintun 0.14.1 在现代 Windows 使用 `SWD\Wintun` enumerator，真正残留 adapter 会被脚本拒绝删除。此外 finally 中无条件 `exit $fail` 会覆盖 try 中抛出的前置/运行异常，存在错误情况下假 PASS。必须先修正。

### 已关闭

- **R008-F01 CLOSED**：`udp_probe` 保持 bytes 2..4 为真实 total length、bytes 4..6 为 ID，重算 IPv4 checksum；16 包 burst 和 MAX_PACKET 均复用 builder。免权限 builder test 逐项验证头、长度、ID、checksum、UDP 字段和 payload marker，审核者复跑通过。
- **R008-F03 CLOSED（watchdog 主体）**：两个 elevated leg 与 pnputil cleanup 均有 process-tree timeout；外层 UAC child 也有总界。`-HarnessSelfTest` 实际在 3 秒杀死两层 stalled tree，复查无孤儿并 exit 0。
- 旧的不存在 `Remove-NetAdapter` 文档已移除；env/PATH 与本轮放置的 beside-exe DLL 有 finally 恢复逻辑。

### R009-F01 · P1 · W3 cleanup · PnP prefix guard 会拒绝现代 Windows 的真实 Wintun adapter

- **触发条件**：Windows 10/11 上 `ShadowCore` 或 `ShadowCore7` adapter 在异常退出后残留，finally 进入 exact-name cleanup。
- **源码位置**：`core/scripts/w3-admin-verify.ps1:199-227`，尤其 `-notlike 'ROOT\WINTUN\*'`。
- **证据**：Wintun 官方 `api/adapter.h` 定义 `WINTUN_ENUMERATOR (IsWindows7 ? L"ROOT\\Wintun" : L"SWD\\Wintun")`。本机是现代 Windows，因此预期 PnPDeviceID 前缀是 `SWD\Wintun\...`，不是脚本唯一允许的 `ROOT\WINTUN\...`。
- **影响**：最需要 cleanup 的现代系统上，脚本会打印“not a Wintun device - refusing”，留下测试 adapter，并把恢复失败交给用户；不满足失败/Ctrl-C 可恢复约束。
- **修复要求**：精确名称匹配保持不变；设备类型 guard 同时接受官方版本/系统实际允许的 `SWD\Wintun\` 和 Windows 7 `ROOT\Wintun\`，大小写不敏感，其他 enumerator 一律拒绝。增加免权限纯函数/fixture 测试覆盖两种合法 ID 和 PCI/ROOT\NET 等拒绝；管理员运行时把实际 PnPDeviceID 写入日志。

### R009-F02 · P1 · W3 harness · finally 的 `exit $fail` 会吞掉 try 中异常并可能假 PASS

- **触发条件**：hash mismatch、Copy-Item/Start-Process 失败、Get-NetAdapter/CIM 异常、Invoke-Watched 抛错，或任何未先 `$fail++` 的 terminating error。
- **源码位置**：`core/scripts/w3-admin-verify.ps1:156-194,195-260`。
- **影响**：PowerShell 在异常后执行 finally；finally cleanup 成功时 `$fail` 仍可为 0，末尾 `exit 0` 覆盖原异常，并输出 `W3-ADMIN: PASS`。管理员验证可能在腿根本未执行或 DLL 校验拒绝时假绿。
- **修复要求**：增加明确 `catch` 捕获原异常、记录完整错误并设置非零；finally 只做 cleanup，不覆盖原错误。最终 exit 应综合 primary failure + cleanup failure，且只在 cleanup 完成后执行。`dllWasThere=true` 时不得覆盖并遗留未知原文件：先验证同 hash，或备份并在 finally 原样恢复。添加免权限 harness 自测注入 hash/precondition/child-start 异常，逐项断言非零且 cleanup 仍执行。

### 本轮实际验证

| 命令 | 退出码 | 结果 |
| --- | ---: | --- |
| `w3-admin-verify.ps1 -HarnessSelfTest` | 0 | 3 秒 timeout；进程树清理；selftest PASS |
| `cargo test ... the_udp_probe_builder_emits_valid_ipv4` | 0 | 1 passed |
| Wintun 官方 `api/adapter.h` 核对 | 成功 | Win7=`ROOT\Wintun`，现代 Windows=`SWD\Wintun` |
| `probe.py` | 0 | fingerprint `78d3…` 匹配 |

真实管理员腿仍未运行；mock/DeviceWait 既有通过结论保持，但不能替代真实 adapter。

### 下一步

Devin 标记 `REVISING`、`feedback_seen: R009`，只修 R009-F01/F02 并补免权限 harness fixtures。再次 READY 后审核者先复核 guard 与异常注入；通过后才通知用户执行一次 UAC 命令。当前仍不需要用户行动。记录 R009 后恢复 600 秒轮询。

## 审核历史

- R011：格式门禁恢复 clean；cleanup 快照只能防删除，不能防 open-or-create 复用并重配置既有同名 adapter；DryRun 仍触碰 DLL/env，继续阻止 UAC。
- R010：R009 双前缀 guard 与异常传播修订通过；新增 R010-F01（cleanup 会删除运行前已存在的同名 Wintun adapter）和 R010-F02（A1–A30 当前候选 fmt 不 clean）；继续阻止 UAC。
- R009：packet builder/watchdog 修复通过；发现现代 Wintun 为 SWD enumerator 且 finally 可吞异常，继续阻止用户运行。
- R008：W3 免权限测试通过；管理员 burst 构造、恢复命令和 watchdog 不安全，先 CHANGES_REQUESTED，暂不请用户运行。
- R007：2 MiB 双向与 stalled-peer timeout 修订独立通过；W2 APPROVED，推进 W3。
- R006：38-leg W2 gate 独立全绿，但上传仅 1 MiB 且 ignored tests 无硬超时；W2 CHANGES_REQUESTED。
- R005：R004-F01 generation epoch 修订通过；W1 APPROVED，推进 W2。
- R004：PowerShell gate 与 W1 原 findings 定向路径通过；发现 writeGeneration epoch 被错误实现为逐写序号，W1 CHANGES_REQUESTED。
- R003：R002 四项修订关闭；W0 Windows 原生构建阶段通过；新增 R003-F01（PowerShell gate 假绿风险）排入 W1。
- R002：候选身份稳定；304 个单测和 release/loopback 通过；发现 Git Bash release 动态依赖导致独立启动失败、QUIC 畸形输入 panic、VMess shutdown 致命错误被吞；CHANGES_REQUESTED。
- R001：目录隔离后的起点复核，继承 R000 findings。
- R000：初审；构建失败已实测；其余为可定位的静态发现；Windows 整体尚未验收。
























## R045 — Windows kill 修复通过定向回归，但 B0 交付仍不可验收

review_id: R045
task_id: post-R044-flow-kill-and-b0-delivery
decision: CHANGES_REQUESTED
reviewed_branch: main
reviewed_head: f84cb7d6966a594dfe42a609e6f5e05aaba3066c
candidate_head: f84cb7d6966a594dfe42a609e6f5e05aaba3066c
reviewed_fingerprint: 170b10b9f149a3f1892af46285d013888e7f935af413d24f13b62cbf414c9f12
candidate_fingerprint: 170b10b9f149a3f1892af46285d013888e7f935af413d24f13b62cbf414c9f12
reviewed_state: READY_FOR_REVIEW; source fingerprint matched before and after evidence collection

### Scope and evidence

- R044 的 A98–A126 逐号表已经存在；30 行（包含明确的 A125b）均列出 identity/disposition、提交、文件、IDA anchor、验证和性能相关性。156 个 late commit 也都出现在 `core/artifacts/late_commit_scope_map.md`，Git 对象均存在。此项只关闭“账本缺失”层面的 R044-F01/F02；它不等于逐包语义批准。
- `cargo fmt --manifest-path .\core\Cargo.toml -- --check`：exit 0。
- `cargo test --manifest-path .\core\Cargo.toml --bin shadowcore -- --test-threads=1`：1614 passed, 0 failed, 190 ignored，exit 0（1804 discovered）。其中包括 TCP/QUIC/Vision/RemoteGuard 唤醒、RespArmCell/epoch 测试。
- `core/artifacts/w4-b0/b0-1791003101-42808.jsonl`：8 个 socks5/direct cells，每 cell 7 个 timed samples；`b0-1791003112-15144.jsonl`：Trojan/Hy2 cells，但 `hy2-quic/up/c1` 和 `hy2-quic/up/c8` 均记录 `status: timeout`。两份 header 的 `head` 都是 `unknown`。
- 对 `late_commit_scope_map.md` 做了 Git 交叉核对：156/156 提交可解析且无未映射提交；第 113 行 `34771ed1` 的 subject 含未转义 `||`，使 Markdown 行列错位，不能作为机器可读的“实际 changed files”记录。

### R045-F01 · P1 · B0 构建身份丢失

**触发条件：**任何把当前 JSONL 数值归因于候选 HEAD，或据此比较 ShadowCore/竞争核心。

**现象：**`core/src/bench.rs:467-487` 从 `CARGO_MANIFEST_DIR/..\.git` 读取 Git；本仓库的 `.git` 在 `C:\Users\Cisco He\Desktop\Git\Patch\.git`，而不是 `ShadowCore-Windows\.git`。实际生成的两个 `run-header` 均为 `"head":"unknown"`。

**影响：**raw samples 无法证明来自 `f84cb7d6`/指纹 `170b10b9…`，所以不能作为候选的可追溯性能证据，也会让后续 audit 无法检测“二进制与源码错配”。

**修复验收：**使用可靠的构建时注入或向上查找真实 worktree/git-dir；重新运行所有 B0 suites，使每个 header 带完整 40-hex HEAD（并同时记录 Windows source fingerprint），对生成文件做 `git show`/hash 复核。

### R045-F02 · P1 · 240 秒 watchdog 不是硬超时

**触发条件：**任一 cell 卡住或当前 Hy2 上传再次超时。

**现象：**`core/src/bench.rs:539-588` 在普通 `thread::spawn` 上调用 `recv_timeout`；超时分支只写一条 JSONL 并返回，既不取消 `cell_body`，也不 join、关闭其 sockets、终止其 peer 或回收线程。随后 `matrix` 会继续下一个 cell，留下的线程仍可读写同一 proxy/origin 并污染资源和吞吐数据。

**影响：**`status: timeout` 只是观察者超时，不是“cell 被终止”的硬截止；后续 cells 的 CPU/RSS/handles/throughput 不能被解释为独立样本，测试进程还可能在函数返回后继续活动。

**修复验收：**采用可取消的 cell worker（关闭所有 flow/peer 后 join），或每 cell 使用可被杀死且可确认退出的子进程；超时记录 worker/peer 的退出码、清理结果和污染界限，并证明下一 cell 从干净状态开始。不得只增加日志或再次 `recv_timeout`。

### R045-F03 · P1 · W4 矩阵证据不完整且结果自相矛盾

**触发条件：**宣称 W4 或“已达到 PacketTunnel/Xray/Sing-box 性能水平”。

**现象：**当前交付的 raw 文件只有 direct/SOCKS5 和 Trojan/Hy2；要求中的 SS AES-256-GCM、SS ChaCha20-Poly1305、Xray/Sing-box 同 rig 对照没有对应本轮 raw 结果。任务还要求 JSON/CSV，而仓库只有 JSONL。交接说明称 `hy2-quic/up/c8` 是 `cell-error`，但现有 JSONL 是 `timeout`（c1 与 c8 都是 timeout），没有 sing-box reset 的 stderr、socket/peer exit code 或重跑分类证据。

**影响：**不能判断 Hy2 上传是 ShadowCore、peer、清理残留线程还是 harness 的失败；也不能用缺少的 SS/竞争核心数据支持“主流水平”或 PacketTunnel 等价。

**修复验收：**在修复 F01/F02 后，从同一候选运行 direct、SOCKS5、SS 两种 cipher、TLS/Trojan、QUIC/UDP、上下行、c1/c8，每 cell warmup + 7 timed；输出完整 JSONL 和 CSV 原始样本、TTFB/CPU seconds per GiB/steady+peak RSS/handles/connections/exit codes，明确记录 skip/error/timeout，并提供 sing-box/Xray peer 日志和退出码。PacketTunnel Mach-O 继续明确标记 unavailable，不得填估计值。

### R045-F04 · P2 · late-commit scope map 有一行不可解析

**触发条件：**把 `late_commit_scope_map.md` 当作 156 条可被脚本消费的完整 changed-files 账本。

**现象：**第 113 行 `34771ed1` 的 subject `usingTLS || supportsBackendTLS` 含未转义的 `|`，导致该行有 10 个 Markdown 列而其它行有 8 个；提交到 `core/src/backend/ws.rs` 的文件映射因此会被按列错读。

**影响：**审计脚本无法稳定解析这条记录，R044-F02 的“逐提交机器可核对”要求仍未完全满足。

**修复验收：**把管道字符转义或改用 JSON/TSV；运行列数/提交对象/changed-files 一致性检查，输出 156/156 可解析、0 错位、0 未映射。

### 已确认但仍有限制的修复

- `TcpStreamBox` 的非阻塞 + poll 模拟阻塞、`QuicStream` killed flag、`VisionStream::kill` 转发、response-pump epoch/arm 和 TCP_NODELAY 删除均通过本轮定向代码检查及测试。它们不能替代 F01–F03，也不构成 PacketTunnel 性能等价证明。
- `TcpStreamBox::new` 在 `core/src/io_util.rs:119-124` 忽略 `set_nonblocking(true)` 错误；当前测试没有可注入失败的构造路径。下一轮应让初始化失败可见，或提供能证明失败不会留下同步 recv 的测试。
- `QuicStream::kill` 在 `core/src/quic.rs:909-919` 对 `stream_reset/stream_stop` 使用 `try_lock` 并忽略错误；定向测试证明本地 reader 被唤醒，但未证明 parked-reader 场景最终把 RESET/STOP 发到 peer。该 wire-side teardown 仍是性能/生命周期的未验证限制。

### 下一步

先修复 R045-F01/F02/F04 并重新生成完整 W4 证据，随后 Codex 再审核 F03 及各 A98–A126 的语义包。A83/Tailscale、A55、R034 portability、W4/PacketTunnel performance parity、small footprint 仍保持历史开放状态。

## R046 — R045 修复代码与定向回归通过，但 W4 证据仍未绑定最终候选

review_id: R046
task_id: W4-001-and-R045-follow-up
decision: CHANGES_REQUESTED
reviewed_branch: main
reviewed_head: df5d0798795fcc6061ff26eaacf4cbeb010987b1
candidate_head: df5d0798795fcc6061ff26eaacf4cbeb010987b1
reviewed_fingerprint: 8940272f10c429e22f851fd02d98bace5c22d66830d4fba093fde9a00c559378
candidate_fingerprint: 8940272f10c429e22f851fd02d98bace5c22d66830d4fba093fde9a00c559378
reviewed_state: READY_FOR_REVIEW; fingerprint matched before and after review

### Devin handover and verification

- `DevinWatchdog\devin_terminal_watch.py --list` was used first as required. PID `23656` is the ShadowCore-Continue-in-CLI session; its screen summary reported df5d0798, 40 W4 cells, the QUIC wire RESET test, and `(handover to codex now)`. PID `26476` is a separate rate-limited session and was ignored.
- `cargo fmt --manifest-path .\core\Cargo.toml -- --check`: exit 0.
- Targeted tests: `io_util::tests::kill_wakes_a_parked_sibling_read_promptly`, `quic::tests::kill_wakes_a_parked_sibling_read`, `quic::tests::kill_reaches_the_peer_as_a_wire_reset`, `backend::hysteria::tests::` (16 passed, 9 ignored), and `backend::tuic::tests::` (8 passed, 4 ignored) all passed with exit 0. The earlier command that supplied multiple cargo filters was a CLI misuse and is not counted as a failure.
- The late-commit scope map now parses 156/156 rows and the Git object cross-check remains clean.

### R046-F01 · P1 · W4 raw measurements are stale relative to the reviewed candidate

**Trigger:** any claim that the four W4 runs prove performance of candidate `df5d0798` / fingerprint `8940272f…`.

**Evidence:** current probe candidate is `df5d0798795fcc6061ff26eaacf4cbeb010987b1` / `8940272f10c429e22f851fd02d98bace5c22d66830d4fba093fde9a00c559378`. The newest complete raw files are bound to earlier states: `b0-1791014481-36980` and its SS/competitor siblings carry `head=d6959561…` and fingerprints `9ef13062…` or `b99bda74…`; the Hy2/Trojan run carries `head=673597bf…`. No complete matrix header carries `df5d0798` and `8940272f…`.

**Impact:** the code changed after those measurements (`10cd1881` and `df5d0798` alter socket initialization and QUIC teardown). The raw numbers cannot be used as evidence for the final candidate or for PacketTunnel performance equivalence.

**Acceptance:** rerun the complete direct/SOCKS5/SS/Trojan/Hy2/competitor matrix from the exact final candidate, and require every JSONL and CSV header to contain the exact 40-hex HEAD and current fingerprint. Recheck the artifacts after the run.

### R046-F02 · P1 · CSV does not contain the required resource and exit evidence

**Trigger:** treating the CSV deliverables as a complete twin of the JSONL/W4 record.

**Evidence:** all current CSV files have only seven columns: `cell,run,mbps,ttfb_ms,concurrency,dir,status`. The JSON summary contains CPU, RSS, peak RSS, handles, worker exit and cleanup, but `csv_row` at `core/src/bench.rs:691-707` never writes those fields; peer-exit records are JSONL-only.

**Impact:** the required machine-readable CSV cannot independently reproduce CPU seconds/GiB, steady/peak RSS, handles/connections, worker cleanup, and peer exit status. A CSV consumer can silently miss the evidence needed for the small/low-lock/high-throughput decision.

**Acceptance:** define a documented CSV schema containing raw sample plus per-cell resource, connection, worker cleanup/exit and peer-exit fields; regenerate all final-candidate CSVs and validate row counts and headers against JSONL.

### R046-F03 · P1 · the watchdog still cannot guarantee a hard cell deadline

**Trigger:** a cell stalls during `TcpStream::connect`, or cleanup reports `leaked`.

**Evidence:** `core/src/bench.rs:728-730` starts a thread whose first work is `cell_body`; `socks5_connect`, `http_connect`, and `direct_connect` call blocking `TcpStream::connect` before `Cancel::watch` registers a socket (`core/src/bench.rs:273-321, 939-946`). Those connects have no deadline or cancellation path. On timeout, `cell` calls `cancel.fire()` and waits 45 seconds, but does not join the worker; if it remains blocked it records `leaked` and `matrix` proceeds to the next cell. Peer processes and proxy/origin listeners are not forcibly terminated by `Cancel`.

**Impact:** the 240-second limit is still an observer timeout for connection stalls, and subsequent cells can run while a leaked worker or peer remains active. The resulting throughput/CPU/RSS/handles samples are not independent.

**Acceptance:** make connect and all peer startup/flow operations deadline-aware and cancellable; on timeout terminate/close every client, proxy, origin and peer, join or explicitly isolate the worker, and stop the suite when cleanup is `leaked` instead of running the next cell. Provide a test or subprocess proof for a blocked connect.

### R046-F04 · P2 · Hy2/TUIC wire reset is not independently proven

**Trigger:** claiming the three QUIC wrappers have the same wire-side kill guarantee.

**Evidence:** `HyStream::kill` and `TuicStream::kill` retry `try_lock` for 200 ms, ignore `stream_reset` errors, and return `Ok(())` even if no reset was queued. The new peer-observed reset test covers `QuicStream` only (`quic::tests::kill_reaches_the_peer_as_a_wire_reset`); no equivalent Hy2/TUIC peer observation is present.

**Impact:** the local parked-reader flag is tested, but a peer may not observe RESET_STREAM for Hy2/TUIC under mutex contention or transport failure. This leaves a lifecycle and resource-release gap in two hot QUIC backends.

**Acceptance:** add peer-observed reset tests for Hy2 and TUIC (or a shared harness that exercises both concrete wrappers), propagate/record reset failure, and do not return success when the wire abort was not queued.

### R046-F05 · P2 · final candidate lacks a full-suite result

**Trigger:** treating R045's prior 1610/1614 or 1614/1614 result as validation of df5d0798.

**Evidence:** the reviewed candidate adds `10cd1881` and `df5d0798` after the recorded benchmark/full-suite runs. This review ran only the targeted tests listed above; no full-suite result for fingerprint `8940272f…` is recorded in the current delivery.

**Acceptance:** run the full project-local suite on the exact candidate, record pass/fail/ignored counts and exit code, and classify any parallel flakes with isolated reruns.

### Bounded approvals

The TCP nonblocking constructor error surfacing, QUIC mutex release while parked, and QuicStream peer RESET behavior are supported by source inspection and the targeted tests above. They remain bounded functional evidence only. No W4, PacketTunnel performance parity, small-footprint, or “小钢炮” approval is granted.

### Next action

Fix R046-F01 through F03 before claiming W4 acceptance. F04/F05 must be closed or explicitly carried as limits with fresh evidence. Re-deliver a stable candidate and update `DEVIN_STATUS.md`; Codex will re-read the DevinWatchdog screen summary before the next review.

## R047 — DNS 派发保真修复语义通过，但格式门禁未通过

review_id: R047
task_id: DNS-dispatch-fidelity-A53-and-delivery-handshake
decision: CHANGES_REQUESTED
reviewed_branch: main
reviewed_head: 20bbed64119a173084419a8c944b32ff7987c0c4
candidate_head: be17f4ca4c7d29209a4683f32a20975ac4d53197
reviewed_fingerprint: 18e053d7e53f2c2e0c9e0626e74d59fd08187c158d22708c1773429d369ec0e2
candidate_fingerprint: 18e053d7e53f2c2e0c9e0626e74d59fd08187c158d22708c1773429d369ec0e2
reviewed_state: READY_FOR_REVIEW; candidate matched before and after evidence collection

### Devin summary and evidence

- The correct ShadowCore CLI screen was read first through `DevinWatchdog\devin_terminal_watch.py --list`; PID `23656` showed the DNS handover. Other CLI sessions were ignored.
- IDA/raw anchor cross-check found `1000e2f74`, `1000e3044`, `1000e3a08`, `1000e36e0`, `1000a5014`, and `1000e2af0`; the reported `1000e30e4` string was not found in the raw C corpus and remains an evidence-location limit, not a semantic failure.
- `cargo test --quiet --manifest-path .\core\Cargo.toml --bin shadowcore dns_tunnel::tests:: -- --test-threads=1`: 135 passed, 0 failed, 7 ignored, exit 0.
- `cargo test --quiet --manifest-path .\core\Cargo.toml --bin shadowcore -- --test-threads=1`: 1617 passed, 0 failed, 191 ignored, exit 0, 1808 discovered.
- `cargo fmt --manifest-path .\core\Cargo.toml -- --check`: exit 1. The only reported difference is a one-line rustfmt layout in `core/src/dns_tunnel.rs` around the `Some(list) if !list.is_empty()` match arm.

### R047-F01 · P2 · formatting gate fails on the delivered candidate

**Trigger:** treating this candidate as ready for the next package or release checkpoint.

**Evidence:** project-local `cargo fmt -- --check` exits 1 and prints a formatting diff in `core/src/dns_tunnel.rs` at the DNS dispatch match arm. The code has not been formatted after the DNS edits.

**Impact:** the candidate does not satisfy the repository delivery gate and its source is not stable/clean for the next audit checkpoint.

**Acceptance:** run project-local `cargo fmt --manifest-path .\core\Cargo.toml -- --check` with exit 0, refresh `DEVIN_STATUS.md`, run `python coordination/handoff.py ready`, and verify `probe.py` reports the exact candidate fingerprint with `candidate_matches: true`.

### Bounded semantic result

The DNS changes are semantically supported within this bounded review: count-zero/nil dispatch now reaches the type-0 or empty-completion arms, mDNS scope is preserved, `dns-direct-system` is gated by the direct/rule bits, and the zero-upstream path returns an empty result. The focused and full suites passed. The missing raw anchor string `1000e30e4` is retained as an evidence-location limitation; it does not justify claiming complete PacketTunnel DNS proof by itself.

R046 W4 findings remain open separately. No PacketTunnel performance parity, footprint, or release approval is granted by R047.

### Next action

Fix R047-F01 only, then deliver with the mandatory READY_FOR_REVIEW handshake and final `(handover to codex now)` sentinel. Codex will re-probe and close this bounded DNS review if formatting and identity are clean.

## R048 — DNS dispatch fidelity package approved with limits

review_id: R048
task_id: DNS-dispatch-fidelity-A53-and-format-close
decision: APPROVED_WITH_LIMITS
reviewed_branch: main
reviewed_head: 813411d4896bc7ed9bb4b353452e82d3141a77e5
candidate_head: 813411d4896bc7ed9bb4b353452e82d3141a77e5
reviewed_fingerprint: bb1c6fa9ba13abb4eae668bfcd06f77357a276d7918040c8a9ca42d3ccbf8a47
candidate_fingerprint: bb1c6fa9ba13abb4eae668bfcd06f77357a276d7918040c8a9ca42d3ccbf8a47
reviewed_state: READY_FOR_REVIEW; fingerprint matched before and after review

### Evidence

- DevinWatchdog screen was read first from PID `23656` (`ShadowCore-Continue-in-CLI`); it reported `candidate_matches: true`, `READY_FOR_REVIEW`, and the DNS change as formatting-only after R047.
- `cargo fmt --manifest-path .\core\Cargo.toml -- --check`: exit 0.
- `cargo test --quiet --manifest-path .\core\Cargo.toml --bin shadowcore dns_tunnel::tests:: -- --test-threads=1`: 135 passed, 0 failed, 7 ignored, exit 0.
- The reviewed diff from `be17f4ca` to `813411d4` is only the rustfmt collapse of the nonempty-list match arm in `core/src/dns_tunnel.rs`; no DNS behavior changed after R047.
- The DNS semantic scope is bounded by R047's IDA/raw and regression evidence: count-zero/nil dispatch, mDNS scope, `dns-direct-system` bit gates, type-0 system filtering, and empty completion.

### Limits

- The raw corpus search still did not locate the exact `0x1000e30e4` text anchor reported by Devin; the surrounding DNS anchors were found. This is an evidence-location limit, not a failed behavior test.
- This approval covers the DNS package only. R046 W4 stale benchmark identity/CSV schema/hard-timeout/Hy2-TUIC wire-reset/full-suite findings remain open. PacketTunnel performance parity, small footprint, and release readiness remain unproven.

### Next action

Advance the active work package only after the outstanding R046 W4 findings are addressed. Devin must keep using the READY_FOR_REVIEW handshake and final `(handover to codex now)` sentinel.

## R049 — W4 终选矩阵与 R046 修复闭合，批准但保留性能等价限制

review_id: R049
task_id: W4-001-final-matrix-and-R046-closure
decision: APPROVED_WITH_LIMITS
reviewed_branch: main
reviewed_head: cf1c1ac039fb8e1bea92ebbe3ae968bca653f620
candidate_head: cf1c1ac039fb8e1bea92ebbe3ae968bca653f620
reviewed_fingerprint: bb1c6fa9ba13abb4eae668bfcd06f77357a276d7918040c8a9ca42d3ccbf8a47
candidate_fingerprint: bb1c6fa9ba13abb4eae668bfcd06f77357a276d7918040c8a9ca42d3ccbf8a47
reviewed_state: READY_FOR_REVIEW; fingerprint matched before and after review

### Evidence

- DevinWatchdog screen was read first from PID `23656` (`ShadowCore-Continue-in-CLI`); it reported the R048 final-matrix handover. Other Devin CLI sessions were excluded.
- Final artifacts are five suites with exact candidate fingerprint `bb1c6fa9…`: direct/SOCKS5 (`b0-1791030903-3248`), HTTP (`b0-1791030915-2360`), SS (`b0-1791030926-19360`), competitor (`b0-1791030959-38688`), and Trojan/Hy2 (`b0-1791031024-2064`). Their runtime HEAD `97061ac9…` is an ancestor of the reviewed candidate; the fingerprint is the byte-level identity used by `probe.py`.
- Independent artifact parse: 44 summary cells total; every cell has seven raw timed runs; zero `missing`, `skip`, `cell-error`, `timeout`, `leaked`, or `suite-abort`; every summary has CPU/GiB, steady/peak RSS, handles, connections, worker exit and cleanup fields; all cleanup values are `clean`.
- All five CSV files have the 25-field schema (`kind` through `stamp`) and parity records. JSONL↔CSV cell/run counts match: 8/56, 4/28, 8/56, 16/112, and 8/56 respectively.
- Peer exit records are present for SS, competitor, and Trojan/Hy2 arms; the artifacts preserve real exit statuses rather than treating them as PASS.
- Devin records the exact-candidate full suite: `cargo test --release --bin shadowcore` → 1617 passed, 0 failed, 191 ignored, exit 0. `cargo fmt --check` is clean from the R048 candidate. R046 targeted wire-reset evidence covers Hy2, TUIC, and QUIC (33/33 stated directed tests).

### Decision

R046-F01 through F05 are closed for the W4 harness and final evidence. W4-001 is **APPROVED_WITH_LIMITS**: the matrix is reproducible and shows ShadowCore SS c8 in the same order of magnitude as sing-box/Xray; Hy2 is substantially slower and its CPU/GiB/RSS costs are explicitly retained as optimization targets.

### Limits that remain open

- PacketTunnel Mach-O cannot execute on this Windows host; all final records correctly mark that reference `unavailable-macho`. These numbers do not prove PacketTunnel throughput, CPU, RSS, lock, copy, or footprint equivalence.
- W4 is a baseline/measurement gate, not a claim that ShadowCore is already the smaller or faster “小钢炮”. Release-size/stripped/LTO/CRT evidence and the remaining hotspot optimization work stay open.
- Historical open findings remain: A83/Tailscale control/data plane, A55 disposition, portability R034-F01, package-boundary/inventory limits, and any unsupported protocol surfaces.

### Next action

Advance to the next bounded package only after the updated task is delivered through the mandatory `handoff.py ready` handshake. Do not claim whole-project completion from this W4 approval.

## R050 — footprint、热点与边界处置包批准但保留限制

review_id: R050
task_id: W4-001-footprint-hotspots-boundaries
decision: APPROVED_WITH_LIMITS
reviewed_branch: main
reviewed_head: 7c21f863c391280074357255c1168be135fbb96c
candidate_head: 9834ee31e80581909469f9a384d5a3481f65b03e
reviewed_fingerprint: bb1c6fa9ba13abb4eae668bfcd06f77357a276d7918040c8a9ca42d3ccbf8a47
candidate_fingerprint: bb1c6fa9ba13abb4eae668bfcd06f77357a276d7918040c8a9ca42d3ccbf8a47
reviewed_state: READY_FOR_REVIEW; candidate is an ancestor and Windows fingerprint matched before and after review

### Evidence

- DevinWatchdog screen was read first from PID `23656` (`ShadowCore-Continue-in-CLI`); it reported the R049 footprint/hotspot/boundary delivery. Other Devin sessions were excluded.
- `core/artifacts/W4-001/footprint_report.md`: exact-candidate release stripped size 11,745,792 B (11.20 MiB), unstripped 17,904,640 B, debug stripped 31,874,048 B; `lto=fat`, `codegen-units=1`, `strip=true`, `panic=unwind`; UCRT plus `libunwind.dll`; 58 direct/239 total crates. The report explicitly marks the Mach-O size comparison UNVERIFIED because Apple frameworks are external to the Mach-O size.
- `core/artifacts/W4-001/hotspot_audit.md`: H1 QUIC session pump measured Hy2 up/c8 at 788.6 CPU seconds/GiB and 75.9 MiB steady / 150.3 MiB peak RSS, with PacketTunnel event-driven IDA anchors; H2 proxy double-pump; H3 UDP per-datagram copies and global locks; H4 QUIC RSS. The report separates measurements from speculation and lists negative TCP-path findings.
- `core/artifacts/W4-001/boundary_disposition.md`: A55 is explicitly unused; A83 is explicitly demux-only/unsupported data plane on Windows; A95–A140 have rows; six target checks have real logs (Windows host exit 0; five non-host targets exit 101 in dependency C-toolchain/sysroot layers).
- `cargo test --release --bin shadowcore` exact-candidate result recorded by Devin: 1617 passed, 0 failed, 191 ignored, exit 0. No business-source diff was introduced by this evidence package.

### Limits

- A83's explicit unsupported disposition closes the inventory ambiguity, not the requested feature. There is no Tailscale control/data plane, MagicDNS, exit-node, or WireGuard data-plane proof on Windows; R013's feature limitation remains.
- The reported sizes and hot-path measurements are useful baselines, but no same-machine PacketTunnel execution exists and no optimization has yet reduced the 788.6 CPU-s/GiB Hy2 cell or established lock/copy equivalence.
- Non-Windows portability remains UNVERIFIED because the dependency C toolchain/sysroot fails before ShadowCore code compilation; this is recorded honestly, not treated as a portability pass.

### Decision and next action

Approve this evidence/disposition package with limits. Close the A55 inventory ambiguity as unused/omitted and keep A83, portability, footprint parity, Hy2 optimization, and remaining unsupported protocol surfaces open. Advance the next bounded task to measured optimization and release/portability follow-up. No whole-project completion or PacketTunnel equivalence claim is granted.

## R051 — Hy2 QUIC pump 优化批准但保留参数/小流回退限制

review_id: R051
task_id: hy2-quic-event-driven-pump-hotspot
decision: APPROVED_WITH_LIMITS
reviewed_branch: main
reviewed_head: a59710cf519aa01760b9ea0ded2b52300134ec6f
candidate_head: a59710cf519aa01760b9ea0ded2b52300134ec6f
reviewed_fingerprint: b011faa9027b4ba016bef95b27ec741a122161e72474ed625f3d1c3e44d9edc7
candidate_fingerprint: b011faa9027b4ba016bef95b27ec741a122161e72474ed625f3d1c3e44d9edc7
reviewed_state: READY_FOR_REVIEW; fingerprint matched before and after review

### Evidence

- DevinWatchdog screen was read first from PID `23656`; it reported the R050 H1 optimization handover. Other sessions were excluded.
- Source diff is limited to QUIC wrappers (`quic.rs`, `hysteria.rs`, `tuic.rs`) plus coordination artifacts. The candidate fingerprint matches probe.
- Devin's exact-candidate measurements report Hy2 up/c8 CPU 788.6→600.2 s/GiB and peak RSS 150.3→128.5 MiB, with throughput approximately unchanged; Trojan comparison arms did not regress. c1 CPU/GiB increased about 40–60% and is recorded as a limitation.
- Devin records full suite 1617 passed / 0 failed / 191 ignored, exit 0; Hy2 16 MiB bulk upload and kill/wire-reset tests passed. The handover identifies PacketTunnel QUIC parameter differences (`stream_data`, `max_data`, stream limits, ACK delay and MTU) for a later fidelity package.

### Decision and limits

The event-driven/pump-gating optimization is approved as a measured hotspot improvement. It remains an optimization result, not proof of PacketTunnel performance equivalence. The small-transfer CPU regression and the unaligned QUIC transport parameters remain open.

### Next action

The next bounded package should align QUIC transport parameters with the PacketTunnel IDA evidence and evaluate the c1 regression. Preserve the exact benchmark binding and READY_FOR_REVIEW handshake.

