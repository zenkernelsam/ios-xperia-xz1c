
## R045 current audit checkpoint (2026-10-03)

Candidate `f84cb7d6966a594dfe42a609e6f5e05aaba3066c` was reviewed on `main` at Windows source fingerprint `170b10b9f149a3f1892af46285d013888e7f935af413d24f13b62cbf414c9f12`; the fingerprint matched before and after evidence collection. R045 records `CHANGES_REQUESTED`.

The flow-kill repair is supported by the focused tests and the full local suite (1614 passed, 0 failed, 190 ignored, exit 0): TCP sockets now use nonblocking `poll` emulation, QUIC observes a lock-free killed flag, and Vision/RemoteGuard/response-pump teardown paths are covered. This is a bounded functional approval only.

R044's inventory debt is materially improved: A98–A126 now have 30 explicit disposition rows (including A125b), and all 156 late commits map to a row with an existing Git object. The scope map still has one malformed Markdown row (`34771ed1`, unescaped `||`), so R045-F04 remains open.

W4 is still not accepted. The current B0 headers emit `head: unknown` because `bench.rs` looks for `.git` under the Windows project while the repository Git directory is at the monorepo root (R045-F01). The watchdog returns after `recv_timeout` without cancelling or joining its cell worker (R045-F02). The delivered raw files omit SS and Xray/Sing-box comparator runs and CSV, and record Hy2 upload as timeout despite the handover saying cell-error (R045-F03). Consequently no claim of PacketTunnel performance parity, mainline parity, small footprint, low lock/copy count, or “小钢炮” status is supported.

## R046 current audit checkpoint (2026-10-03)

Candidate `df5d0798795fcc6061ff26eaacf4cbeb010987b1` was reviewed after first reading the ShadowCore Devin CLI screen through `DevinWatchdog`; the screen summary matched the handover and the candidate fingerprint was `8940272f10c429e22f851fd02d98bace5c22d66830d4fba093fde9a00c559378`. R046 records `CHANGES_REQUESTED`.

The R045 code changes have bounded support: format check passed; TCP wake, QUIC wake, peer-observed `QuicStream` RESET, Hysteria unit tests (16 passed/9 ignored), and TUIC unit tests (8 passed/4 ignored) passed. The scope map is now syntactically clean for 156/156 rows.

W4 remains open. Every complete raw matrix artifact currently predates the reviewed candidate: the newest headers carry `d6959561`/`673597bf` and fingerprints `b99bda74…`, `9ef13062…`, or `5db10f94…`, never `df5d0798`/`8940272f…`. CSV output has only seven columns and omits the required resource and worker/peer exit fields. The cell watchdog still cannot cancel a blocking `TcpStream::connect` that occurs before socket registration, and a leaked worker does not stop the next cell. Hy2/TUIC wire reset is not peer-observed, and the final candidate has no full-suite result. These are R046-F01 through F05; no performance-equivalence or release approval is granted.

## R047 current audit checkpoint (2026-10-03)

Candidate `be17f4ca4c7d29209a4683f32a20975ac4d53197` was reviewed after reading the correct ShadowCore Devin CLI screen through `DevinWatchdog`; Windows fingerprint `18e053d7e53f2c2e0c9e0626e74d59fd08187c158d22708c1773429d369ec0e2`. R047 records `CHANGES_REQUESTED` for one formatting gate.

The DNS dispatch changes have bounded semantic support from the PacketTunnel anchors listed by Devin and the code review: count-zero/nil dispatch, mDNS flag scope, `dns-direct-system` option gating, type-0 system filtering, and empty completion are covered by 135 focused passing tests. The full local suite also passed 1617 tests with 0 failures and 191 ignored. However `cargo fmt -- --check` exits 1 on a one-line match-arm layout in `dns_tunnel.rs`; the candidate must be reformatted and re-delivered before this DNS package can be closed. One reported raw anchor (`1000e30e4`) was not found by the read-only corpus search and remains an evidence-location limit. R046 W4/performance findings remain open.

## R048 current audit checkpoint (2026-10-03)

Candidate `813411d4896bc7ed9bb4b353452e82d3141a77e5` at fingerprint `bb1c6fa9ba13abb4eae668bfcd06f77357a276d7918040c8a9ca42d3ccbf8a47` closes R047-F01. The diff is formatting-only; project-local fmt passes and the DNS focused suite is 135/0/7. R048 approves the DNS dispatch fidelity package with limits. The missing exact raw anchor `0x1000e30e4` remains an evidence-location limitation, and all R046 W4/performance findings remain open.

## R049 current audit checkpoint (2026-10-03)

Candidate `cf1c1ac039fb8e1bea92ebbe3ae968bca653f620` at fingerprint `bb1c6fa9ba13abb4eae668bfcd06f77357a276d7918040c8a9ca42d3ccbf8a47` closes R046's W4 evidence findings. After first reading the correct DevinWatchdog screen, Codex independently parsed five final JSONL/CSV suites: 44/44 cells, seven timed samples each, all clean, no missing/skip/error/timeout/leak, complete 25-field CSV and parity records, peer exits, and exact-candidate full suite 1617 passed / 0 failed / 191 ignored, exit 0. W4 is approved with limits.

The limits are material: PacketTunnel Mach-O is unavailable on Windows, so the matrix proves neither PacketTunnel performance equivalence nor the user's small/low-lock/low-copy/low-memory target. Hy2's CPU/GiB and RSS costs remain optimization targets; release-size/LTO/CRT evidence, A83/Tailscale, A55, portability, and other historical package boundaries remain open. Whole-project completion is not claimed.

## R050 current audit checkpoint (2026-10-03)

Candidate `9834ee31e80581909469f9a384d5a3481f65b03e` at fingerprint `bb1c6fa9ba13abb4eae668bfcd06f77357a276d7918040c8a9ca42d3ccbf8a47` was reviewed after reading the correct DevinWatchdog screen. R050 approves the evidence/disposition package with limits. The footprint report records an 11.20 MiB release-stripped Windows binary, 17.08 MiB release unstripped, LTO/codegen/strip/panic/CRT/dependency details; the hotspot report measures Hy2 up/c8 at 788.6 CPU-s/GiB and 75.9/150.3 MiB steady/peak RSS and ties the event-driven comparison to PacketTunnel IDA. Boundary evidence explicitly closes A55 as unused, marks A83 demux-only/unsupported data plane on Windows, reconciles portability logs, and supplies A95–A140 rows.

These are evidence approvals, not equivalence claims. PacketTunnel Mach-O remains unavailable for same-harness execution; Hy2 optimization, small-footprint parity, non-Windows target cleanliness, A83 real data plane, and other unsupported surfaces remain open. The ultimate project goal is not complete.

## R051 current audit checkpoint (2026-10-03)

Candidate `a59710cf519aa01760b9ea0ded2b52300134ec6f` at fingerprint `b011faa9027b4ba016bef95b27ec741a122161e72474ed625f3d1c3e44d9edc7` was reviewed after reading the correct DevinWatchdog screen. R051 approves the Hy2 QUIC pump optimization with limits: Hy2 up/c8 CPU fell about 24% and peak RSS about 15% with stable throughput, while c1 CPU/GiB regressed 40–60%. Full suite, 16 MiB bulk upload and kill/wire-reset evidence are recorded as passing. PacketTunnel QUIC transport parameters still differ and require a later fidelity package; no equivalence or completion claim is made.

## R052 current audit checkpoint (2026-10-04)

Candidate `130fa8e550aa5d3589a1f7817367e609ad9fcd72` at fingerprint `e4852f6be7e2352259f5107ce92b700e8143e031d9856312c1428e84a94127a3` was reviewed after the correct DevinWatchdog screen. The four QUIC transport classes are supported by IDA/raw anchors and targeted tests, but the supplied matrix `b0-1791047774-41948` is bound to older fingerprint `d6c240af…` while source changes in `quic.rs`/`hysteria.rs` occurred afterward. R052 therefore requests a final-candidate matrix rerun; no new performance-equivalence claim is accepted.

## Performance evidence backlog (updated 2026-10-02)

The following late commits now have bounded source/IDA evidence notes, but none is a formal acceptance review because Devin's candidate metadata is still the R011-era delivery:

- `ef6688c3`: [response-pump fast path](../core/artifacts/ef6688c3_response_pump_audit.md) — raw write path and `RespArmCell` lock hint; no zero-copy or resource measurement.
- `92de6eee`: [socket-option parity](../core/artifacts/92de6eee_sockopt_audit.md) — production TCP_NODELAY removals match the discovered binary surface; no latency/throughput result.
- `2ca2c49d`: [remote read -1](../core/artifacts/2ca2c49d_remote_read_audit.md) — IDA `readRemoteData` uses `-1.0`, with 0x10000 backpressure and dynamic read length still requiring Windows verification.
- `c1f912af`: [W4 B0 audit](../core/artifacts/c1f912af_b0_audit.md) — existing log is warmup+3, lacks direct baseline/raw JSON/CSV/full matrix/per-cell resource data.
- `d0fc3f51`: [whole-flow kill](../core/artifacts/d0fc3f51_whole_flow_kill_audit.md) — potential missing `kill` forwarding for `QuicStream` and `VisionStream`.
- `aae684de`: [backend-close wakeup](../core/artifacts/aae684de_backend_close_wakeup_audit.md) — epoch/kill sequence is structurally plausible; wrapper-specific abort and failure tests remain open.

These notes improve traceability but do not close R037-F01, R042-F01, R044-F01/F02, or the performance-parity requirement.
## R044 current audit state (2026-10-03)

R044 is **CHANGES_REQUESTED** at `main` `6db0cce6bc5dda8d9f47b331202cd86beafc0168` with source fingerprint `b376ab1bfb5fb9e2523b968e48721350cbb70cfcb9a64d38479746090cc5cc9d`. The stable source is reviewable, but the worker's candidate metadata still points at the older R011-era delivery (`061531f...`, `feedback_seen: R011`). `core/artifacts/a98_a126_inventory.txt` shows no accountable package identity for A98–A106 or A110–A126, and only status-only entries for A107–A109. `core/artifacts/late_commit_inventory.txt` contains 156 non-merge commits from 2026-09-30 through 2026-10-02 without a complete commit-to-scope/review map. These are P1 audit blockers. The local `cargo` command was unavailable during this turn, so formatting is unverified here.# ShadowCore-Windows Ultimate Audit Ledger

Updated: 2026-10-02
Scope: `ShadowCore-Windows` only; `ShadowCore-Legacy` and `analysis` remain read-only evidence.

## Current audit checkpoint (2026-10-02)

- Current `main`: `070616bed5211712c55aac3b0d5cc4837c13d5a5` after the R043 performance-path checkpoint; Windows source fingerprint remains `b376ab1bfb5fb9e2523b968e48721350cbb70cfcb9a64d38479746090cc5cc9d`.
- Formal reviews added after the old R011 handoff: **R031** (A34–A43e, APPROVED_WITH_LIMITS), **R032** (A67, APPROVED_WITH_LIMITS), **R033** (A1–A17, APPROVED_WITH_LIMITS), and **R034** (P1 portability, CHANGES_REQUESTED: R034-F01), and **R035** (A89, APPROVED_WITH_LIMITS), and **R036** (A55 inventory, CHANGES_REQUESTED: R036-F01), and **R037** (W4 B0 evidence, CHANGES_REQUESTED: R037-F01), and **R038** (later package inventory, CHANGES_REQUESTED: R038-F01), and **R039** (A127/A139, APPROVED_WITH_LIMITS), and **R040** (A95/A96 approved with limits; A97/A107–A109 inventory finding), and **R041** (A131–A140 bounded evidence; A131/A134/A137/A138 disposition finding), and **R042** (late commit inventory, CHANGES_REQUESTED: R042-F01), and **R043** (bounded performance-path fidelity, APPROVED_WITH_LIMITS).
- A83 Tailscale remains **FINDING R013-F01 (P1)**; the implementation evidence is a demux/recognition path, not a real Tailscale control/data plane.
- W4-001 remains **CHANGES_REQUESTED (R037-F01)**. A partial `core/artifacts/w4-b0/b0-run.log` exists, but no candidate has delivered the required fixed Windows matrix, seven-run raw JSON/CSV, RSS/CPU/handles/connections, hotspot evidence, or size/dependency report. Existing A44/A43e/SSR/resolver loopback numbers are component measurements and do not satisfy W4.
- Inventory gaps: A55 remains open under R036-F01, and the formal table stops at A94 even though A127 and A139 implementation evidence is present. R038-F01 keeps A95–A139 open until every later number has an explicit disposition and dedicated review scope.
- The worker status still says `iteration: W3-001` and `feedback_seen: R011`, even though the auditor has reached R034. Devin must refresh the coordination state before the next candidate is accepted.

The project is **not complete** against the PacketTunnel equivalence target: functional coverage is broad and many bounded packages are accepted with limits, but portability evidence is contradictory, A83 is unresolved, A55 needs disposition, and W4 performance/footprint evidence is missing.
## Static performance pre-audit (2026-10-02)

The current source was scanned at the exact fingerprint above without changing business code. The machine-readable counts are in `core/artifacts/audit_hotpath_counts.json`; contextual matches are in `core/artifacts/audit_hotpath_scan.txt`. The scan reports 1,232 `clone(` calls, 652 `to_vec(` calls, 304 `Vec::with_capacity` calls, 108 `Arc<Mutex` declarations, 1,067 `.lock(` calls, 185 `.flush(` calls, and 67 `mpsc::` references under `core/src`. These are inventory signals, not proof of per-packet cost or non-equivalence.

The first hot-path evidence requiring W4 measurement is: `core/src/cipher.rs` constructs owned buffers for AEAD seal/open paths; `core/src/tcp_sniff.rs` protects its wildcard-rule LRU with a `Mutex` and clones parsed HTTP fields during resolution; `core/src/udp_entry.rs` holds a mutex around fake-IP pool and shared statistics operations. PacketTunnel IDA confirms a bounded TCP read-cap contract at `-[DLWTcpTunnel maxReadLength]` (`0x1000BB054`) and a scheduler/stream model at `acceptTcp:error:` (`0x1000BA530`), but the available binary evidence does not establish equivalent allocation or lock costs for the Rust paths. W4 must measure these paths before any performance-equivalence claim.

This pre-audit does not create a release decision and does not replace a fingerprinted W4 candidate.

### R043 performance note

The response-pump direct write-through path and removal of TCP_NODELAY have bounded PacketTunnel/IDA support, but they do not replace W4 measurements. Static source counts and the W4 matrix remain open.

### R042 late-commit note

`core/artifacts/late_commit_inventory.txt` contains 156 non-merge commits from September 30 through October 2, 2026. They include source and harness changes beyond the current numbered package rows; a commit-to-scope map is required before the ultimate audit can claim complete post-R011 coverage.

### R038 package boundary note

The formal inventory currently ends at A94. `DEVIN_STATUS.md` contains A127 follow-up work and `core/artifacts/fidelity/A139_lowsocket.md` exists. R039 now reviews those bounded surfaces; A97 and A107–A109 still lack independent package decisions; A95/A96 now have R040 bounded approvals. A98–A106 and A110–A126 still require a disposition table and dedicated reviews. R041 additionally keeps A131/A134/A138 package identity open and links A137 to R012. R042 keeps the 156-commit late-source set open until every commit has a package or cross-cutting review scope.

### R037 artifact note

`core/artifacts/w4-b0/b0-run.log` is retained as partial component evidence. It uses warmup plus three timed runs and one aggregate process sample; it does not close W4 or establish PacketTunnel performance equivalence.

## Evidence policy

- `APPROVED`: formal Codex review with fingerprint, commands, and bounded acceptance criteria.
- `CLAIMED`: implementation/status evidence exists, but no separate Codex acceptance for that package.
- `PENDING`: current task or required evidence has not been delivered.

## Formal stage decisions

| Stage | Review | Current evidence | Status |
| --- | --- | --- | --- |
| W0 build/toolchain | R003 | Windows build and gate evidence | APPROVED |
| W1 data integrity/close contract | R005 | targeted regressions and gate | APPROVED |
| W2 independent interop | R007 | 39 named legs, 2 MiB, timeout self-test | APPROVED |
| W3 Wintun/system integration | R012 | two consecutive elevated PASS logs plus no-admin tests | APPROVED |
| W4 performance/footprint | R037 | partial B0 loopback log only; required fixed matrix and raw evidence missing | CHANGES_REQUESTED |

### Explicit inventory gaps

| Package | Status | Required disposition |
| --- | --- | --- |
| A55 | **CHANGES_REQUESTED R036 (R036-F01)** | Identify the package, document an explicit merge, or record it as unsupported/omitted with evidence. |
| A89 | **APPROVED_WITH_LIMITS R035** | `TcpMaxReadLength.v2` cap and IDA contract verified; performance remains W4. |
| A95–A126 | **CHANGES_REQUESTED R038 (R038-F01)** | Package identity/disposition and dedicated reviews are missing. |
| A131 | **APPROVED_WITH_LIMITS R041** | KCP/FEC/scheduler/interop evidence bounded; package boundaries still require disposition. |
| A132 | **APPROVED_WITH_LIMITS R041** | KCP/FEC fidelity sweep; no performance approval. |
| A133 | **APPROVED_WITH_LIMITS R041** | scheduler/UoT lifecycle sweep; dead selector is not a feature. |
| A135–A136 | **APPROVED_WITH_LIMITS R041** | sing-box matrix and H3 DATAGRAM fix evidence. |
| A137 | **LINK TO R012 / disposition required** | W3 admin rerun, not a new protocol package. |
| A138 | **CHANGES_REQUESTED R041 (R041-F01)** | No independent package identity/disposition found. |
| A140 | **APPROVED_WITH_LIMITS R041** | 28/28 interop transcript; raw matrix artifact still required. |
| A127 | **APPROVED_WITH_LIMITS R039** | Ordered parser events and response consult gate; 81 inbound tests pass. |
| A139 | **APPROVED_WITH_LIMITS R039** | `DLWLowSocket` UDP queue dispatch method-level fidelity; full data plane remains separately limited. |
## Protocol/package inventory

| Package/status heading | Codex status | Evidence source |
| --- | --- | --- |
|    A67 自主包 — `icmp-auto-reply` 默认回包 + `use-local-host-item-for-proxy` + parseGeneral 全审计收尾 | **APPROVED_WITH_LIMITS R032** | coordination/DEVIN_STATUS.md |
|    A44 自主包 — `DLWHTTP3Session` 全克隆（HTTP/3 QUIC CONNECT + TrustTunnel3） | **APPROVED R014** | coordination/REVIEW_FEEDBACK.md#R014
|    A37+ 自主包 — 命名错误串全量复审（跨后端 `closeWithReason`/`failWithReason` 词汇表 vs 语料逐站点核对） | **APPROVED_WITH_LIMITS R033** | coordination/DEVIN_STATUS.md |
|    A43e 自主包 — XHTTP 三方言性能测量腿 + 量具暴露的四项真传输缺陷修复 | **APPROVED_WITH_LIMITS R031** | coordination/DEVIN_STATUS.md |
|    A43d 自主包 — XHTTP 命名错误串全量对齐（`closeWithReason` 词汇表逐站点克隆 + `<%@>`=server.uuid 插值 + sendmsg/cert/read_pkt 错误阶梯） | **APPROVED_WITH_LIMITS R031** | coordination/DEVIN_STATUS.md |
|    A43c 自主包 — XHTTP h3 方言（`DLWXHTTP3Socket` 全克隆 + 四条真 QUIC/H3 loopback 互通腿） | **APPROVED_WITH_LIMITS R031** | coordination/DEVIN_STATUS.md |
|    A43b 自主包 — XHTTP h2 方言（`DLWXHTTP2Socket` 全克隆 + 三模式真 TLS+h2 loopback 实证） | **APPROVED_WITH_LIMITS R031** | coordination/DEVIN_STATUS.md |
|    A43 自主包 — XHTTP h1 方言（`DLWXHTTPSession` + `DLWXHTTP1Socket` 全克隆 + VMess/VLESS `obfs=xhttp` 路由接通） | **APPROVED_WITH_LIMITS R031** | coordination/DEVIN_STATUS.md |
|    A42 自主包 — VMess/VLESS `obfs=h2|grpc`（`DLWHTTP2Session` 多流会话引擎克隆 + Go 独立 peer 五腿实证） | **APPROVED_WITH_LIMITS R031** | coordination/DEVIN_STATUS.md |
|    A41 自主包 — 命名错误串全量对齐（`closeWithReason`/`failWithReason` 词汇表逐后端克隆） | **APPROVED_WITH_LIMITS R031** | coordination/DEVIN_STATUS.md |
|    A40 自主包 — VMess `obfs=quic`（isSingleQuic socket type 4：QUIC 传输 + 强制 none 安全 + SHAKE 掩码关闭，quic-go 独立 peer 腿绿） | **APPROVED_WITH_LIMITS R031** | coordination/DEVIN_STATUS.md |
|    A39 自主包 — Snell `DLWSnellSession` 全克隆 + 记录帧会话 peer（独立互通六腿全绿） | **APPROVED_WITH_LIMITS R031** | coordination/DEVIN_STATUS.md |
|    A39b 收尾 — Snell 会话生命周期边界回归（`tcpSocketDidDisconnect` 语义定案） | **APPROVED_WITH_LIMITS R031** | coordination/DEVIN_STATUS.md |
|    A38 自主包 — mux 路由谓词全克隆 + mux.cool 保真修订（`setServer:`/`sessionClass`/`supportsMux` 逐位移植） | **APPROVED_WITH_LIMITS R031** | coordination/DEVIN_STATUS.md |
|    A37 自主包 — 通用 mux 层之 VMess/VLESS mux.cool 方言克隆（`supportsMux`→`DLWMuxSocket`→`DLWV2raySession`） | **APPROVED_WITH_LIMITS R031** | coordination/DEVIN_STATUS.md |
|    A36 自主包 — Snell `obfs=quic` 真 QUIC 传输克隆（`isSingleQuic`→`DLWQuicSocket` 单流通道） | **APPROVED_WITH_LIMITS R031** | coordination/DEVIN_STATUS.md |
|    A35 自主包 — Snell `usesQUICProxy` UDP 通道克隆（udp=2 QUIC 代理：首包密封绑定 + 后续裸 UDP 直通） | **APPROVED_WITH_LIMITS R031** | coordination/DEVIN_STATUS.md |
|    A34 自主包 — VMess 安全矩阵全克隆（aes-128-gcm / chacha20-poly1305 / none / zero + SHAKE128 长度掩码 + 尾随随机垫） | **APPROVED_WITH_LIMITS R031** | coordination/DEVIN_STATUS.md |
|    P1 可移植性审计与实证（Linux/macOS/Android/HarmonyOS 迁移面） | **CHANGES_REQUESTED R034-F01** | coordination/DEVIN_STATUS.md |
|    A33 自主包 — Lua（DLWLuaBackend 全克隆：vendored Lua 5.3 VM + http/crypto/network/backend 四 vendored 模块 + settings 全局 + wa_lua_on_* 回调契约 + SUPPORT/RESULT 状态机） | **APPROVED R030 (limits)** | coordination/DEVIN_STATUS.md |
|    A32 自主包 — Sudoku（DLWSudokuBackend 全克隆：KIP 控制层 + record AEAD + 数独混淆 + HTTP mask，官方 SUDOKU-ASCII/sudoku Go peer 十配置矩阵实证） | **APPROVED R030 (limits)** | coordination/DEVIN_STATUS.md |
|    A18 自主包 — AnyTLS（DLWAnyTLSBackend 全克隆：mux 帧 + padding scheme + UoT v2，sing-box 双腿实证） | **APPROVED R028 (limits)** | coordination/DEVIN_STATUS.md |
|    A19 自主包 — ShadowsocksR（DLWSSRBackend + DLWSSRRelay 全克隆：48 方法表 / obfs×5 / proto 全家族 / auth_chain a–f，Python 独立实现对拍 19 腿全绿） | **APPROVED R028 (limits)** | coordination/DEVIN_STATUS.md |
|    A20 自主包 — GFW.Press（DLWGFWPressBackend 全克隆：AES-192-CFB 帧式隧道 + CONNECT 握手 + http:// 首写改写，Go 独立 peer 实证） | **APPROVED R028 (limits)** | coordination/DEVIN_STATUS.md |
|    A21 自主包 — Relay/Gost（DLWGostBackend 全克隆：TLV 握手 + 4 字节响应 + `[len][payload]` 数据报帧，Go 独立 peer 双腿实证） | **APPROVED R028 (limits)** | coordination/DEVIN_STATUS.md |
|    A23 自主包 — TrustTunnel（DLWTrustTunnelBackend：HTTP2 子类 isTrustTunnel=1，`_udp2` authority + `TrustTunnel/1.0` UA + `[len:4BE][hdr][payload]` 数据报方言，Go peer 在线实证） | **APPROVED R028 (limits)** | coordination/DEVIN_STATUS.md |
|    A22 自主包 — HTTP2/HTTP3（DLWHTTP2Backend 全克隆：真 HTTP/2 CONNECT 隧道 + UoT 数据报，x/net/http2 独立栈三腿实证） | **APPROVED R028 (limits)** | coordination/DEVIN_STATUS.md |
|    A24 自主包 — TUIC/Juicity（DLWTUICBackend+DLWTUICSession 全克隆：QUIC 会话 + TLS-exporter 认证 + v4/v5/v0 命令层，sing-box 1.14.1 独立栈三腿实证） | **APPROVED R029 (limits)** | coordination/DEVIN_STATUS.md |
|    A25 自主包 — Hysteria + Hysteria2（DLWHysteriaBackend/DLWHysteria2Backend 全克隆：HTTP/3+QPACK 认证 + v1 二进制握手 + UDP 分片重组 + salamander/xplus/wechat-video 混淆，sing-box 1.14.1 六腿实证） | **APPROVED R029 (limits)** | coordination/DEVIN_STATUS.md |
|    A26 自主包 — WireGuard（DLWWireguardSocket/DLWWireGuardBackend 克隆：boringtun 同源引擎 + smoltcp 用户态栈 + reserved 字节戳 + xt_wgobfs 混淆，wireguard-go/gVisor 三腿实证 / **AmneziaWG**：jc/i1–i5 垃圾 + s1–s4 前缀 + h1–h4 别名（mac1 重算）+ ChaCha20 头部保护 + 随机尾，amneziawg-go/gVisor 独立栈三腿实证） | **APPROVED R029 (limits)** | coordination/DEVIN_STATUS.md |
|    A27 自主包 — AmneziaWG（DLWAmneziaWGObfuscator/DLWJunkManager 全克隆：jc 随机垃圾 + i1–i5 标签生成器 + s1–s4 垃圾前缀 + h1–h4 类型别名含 mac1 重算 + ChaCha20-IETF 头部保护 + 随机尾 + v3 配置，amneziawg-go/gVisor 独立栈三腿实证） | **APPROVED R029 (limits)** | coordination/DEVIN_STATUS.md |
|    A28 自主包 — Mieru（DLWMieruBackend/DLWMieruSession/DLWMieruCipher/DLWMieruTrafficPattern 全克隆：分段可靠传输 + XChaCha20-Poly1305 + PBKDF2 时间盐 + 隐式/无状态 nonce + ARQ + 流量整形，mita v3.37.0 四腿实证） | **APPROVED R029 (limits)** | coordination/DEVIN_STATUS.md |
|    A29 自主包 — SSH（ssh_session 全克隆：SSH-2.0 banner `ssh_session_1.0` + 完整 KEX/密码套件 + password/PEM/OpenSSH 双认证 + direct-tcpip 信道 + BadVPN-udpgw 双方言 + hpkp 钉扎，golang.org/x/crypto/ssh 独立栈六腿实证） | **APPROVED R029 (limits)** | coordination/DEVIN_STATUS.md |
|    A30 自主包 — OpenConnect/AnyConnect（DLWOpenConnectBackend/DLWOpenConnectSocket/DLWOpenConnectXMLParser 全克隆：TLS → aggregate-auth XML → CONNECT → CSTP 帧 + smoltcp IP 栈，ocserv 1.1.3 真服务端六腿实证） | **APPROVED R029 (limits)** | coordination/DEVIN_STATUS.md |
|    A31 自主包 — MASQUE（DLWMasqueBackend 全克隆：Cloudflare 式 cf-connect-ip —— H3 extended CONNECT + QUIC DATAGRAM 承载 IP 包 + ROUTE_ADVERTISEMENT capsule + H2 fallback，quic-go http3 / Go http2 独立栈九腿实证） | **APPROVED R029 (limits)** | coordination/DEVIN_STATUS.md |
|    A17 自主包 — Shadowsocks UDP-over-TCP（UoT v1/v2，替换原生 UDP，sing-box 双腿实证） | **APPROVED_WITH_LIMITS R033** | coordination/DEVIN_STATUS.md |
|    A16 自主包 — Snell v1–v5 `obfs=http`/`tls` + selfTLS 传输层接通（11 腿实证） | **APPROVED_WITH_LIMITS R033** | coordination/DEVIN_STATUS.md |
|    A15 自主包 — Shadowsocks obfs 全矩阵接通（http/h1/cdn/httpupgrade/tls/websocket/wss/ssl 八腿实证） | **APPROVED_WITH_LIMITS R033** | coordination/DEVIN_STATUS.md |
|    A14 自主包 — VMess·VLESS `obfs=http`（flag 0x10）接通（vs Xray 两腿全过，修复死锁） | **APPROVED_WITH_LIMITS R033** | coordination/DEVIN_STATUS.md |
|    A13 自主包 — VMess·VLESS `websocket`/`httpupgrade`/`?ed=` 接通（vs Xray 五腿全过） | **APPROVED_WITH_LIMITS R033** | coordination/DEVIN_STATUS.md |
|    A12 自主包 — `DLWWSBackend` 真 WebSocket 帧层（RFC 6455 客户端）+ Trojan `websocket`/`httpupgrade` 接通 | **APPROVED_WITH_LIMITS R033** | coordination/DEVIN_STATUS.md |
|    A11 自主包 — 共用 HTTP 请求 obfs 层（`httpRequstWrap`/`httpResponseParse` 克隆）+ Brook ws/websocket/wss 接通 | **APPROVED_WITH_LIMITS R033** | coordination/DEVIN_STATUS.md |
|    A10 自主包 — Brook（`DLWBrookBackend` 克隆：mode-8 SS chunk + HKDF-brook + 时间戳奇偶头） | **APPROVED_WITH_LIMITS R033** | coordination/DEVIN_STATUS.md |
|    A9 自主包 — Snell session 流（cmd 5，`usesSessionCrypto` 全克隆；修正 v2 语义） | **APPROVED_WITH_LIMITS R033** | coordination/DEVIN_STATUS.md |
|    A8 自主包 — Socks5/SSocks5 + HTTP/HTTPS 出站代理（`DLWSocksBackend`/`DLWHTTPBackend` 克隆） | **APPROVED_WITH_LIMITS R033** | coordination/DEVIN_STATUS.md |
|    A7 自主包 — Snell v6 `v6Mode` 0（shaped，`sub_1001585CC` mode-0 全克隆） | **APPROVED_WITH_LIMITS R033** | coordination/DEVIN_STATUS.md |
|    A6 续自主包 — Snell v6 `v6Mode` 1/2（`sub_1001585CC` 克隆） | **APPROVED_WITH_LIMITS R033** | coordination/DEVIN_STATUS.md |
|    A6 自主包 — Snell v1–v5（DLWSnellBackend 克隆） | **APPROVED_WITH_LIMITS R033** | coordination/DEVIN_STATUS.md |
|    A5 自主包 — DoH（DLWDohSocket 克隆：HTTP/1.1 + HTTP/2） | **APPROVED_WITH_LIMITS R033** | coordination/DEVIN_STATUS.md |
|    A4 自主包 — VLESS UDP（UoT 帧式） | **APPROVED_WITH_LIMITS R033** | coordination/DEVIN_STATUS.md |
|    A3 自主包 — Trojan UDP（`cmd 0x03` UDP ASSOCIATE） | **APPROVED_WITH_LIMITS R033** | coordination/DEVIN_STATUS.md |
|    A2 自主包 — VMess UDP（`CMD_UDP` 数据报通道） | **APPROVED_WITH_LIMITS R033** | coordination/DEVIN_STATUS.md |
|    A1 自主包 — `gw:80` 控制信道（DLWTunnelControlDispatcher 克隆） | **APPROVED_WITH_LIMITS R033** | coordination/DEVIN_STATUS.md |
|    W3-001 交付（Windows TUN/Wintun — 免权限项全部完成，真网卡腿待用户一次管理员运行） | **APPROVED R012** | coordination/DEVIN_STATUS.md |
|    W2-001 交付（独立互通量具固定 + 量具可信验证） | **APPROVED R007** | coordination/DEVIN_STATUS.md |
|    W1-001 交付（R003-F01 + W1 findings 定向复核） | **APPROVED R005** | coordination/DEVIN_STATUS.md |
|    W1 findings 定向回归对照（均有定向用例，非仅依赖全量计数） | **APPROVED R005** | coordination/DEVIN_STATUS.md |
|    W1 验证证据（2026-09-22） | **APPROVED R005** | coordination/DEVIN_STATUS.md |
|    W1 改动摘要（均含回归测试） | **APPROVED R005** | coordination/DEVIN_STATUS.md |
|    A45 自主包 — `DLWDoqSocket`（DoQ + DoH3） | **APPROVED R015** | coordination/REVIEW_FEEDBACK.md#R015
|    A46 自主包 — `DLWDNSCryptSocket`（DNSCrypt） | **APPROVED R016** | coordination/REVIEW_FEEDBACK.md#R016
|    A47 — DLWDNSQuery/DLWDNSResult/DLWDNSContext resolver machine | **APPROVED R017** | coordination/REVIEW_FEEDBACK.md#R017
|    A47 tail — perf leg + portability | **APPROVED_WITH_LIMITS R017** / W4 performance evidence pending
|    A48 — `DLWDNSIPv6Probe` + `updateIPv6Preference` | **APPROVED R018** | coordination/REVIEW_FEEDBACK.md#R018
|    A49 — dnsSockets pool | **APPROVED R019 (functional lifecycle)** | coordination/REVIEW_FEEDBACK.md#R019
|    A49 perf leg | **APPROVED_WITH_LIMITS R019** / W4 performance evidence pending
|    A50 — systemDNSServers + mergeDNSServers | **APPROVED R020** | coordination/REVIEW_FEEDBACK.md#R020
|    A51 — queryWithHost dispatch | **APPROVED R020** | coordination/REVIEW_FEEDBACK.md#R020
|    A52 — resolve options/cache dispatch | **APPROVED R020** | coordination/REVIEW_FEEDBACK.md#R020
|    A53 — isProxyOverHost / hasNewProxy policy | **APPROVED R020** | coordination/REVIEW_FEEDBACK.md#R020
|    A54 — fake-IP `_dummyMap`: persistent bidirectional map + wrap-evict + ttl-1 wire answer | **APPROVED R021** | coordination/REVIEW_FEEDBACK.md#R021
|    A56 — clone `sub_1000DE874` (the packet-path dispatcher) + `[Host]`/`always-real-ip`/rule-aware writer — DONE | **APPROVED R024** | coordination/DEVIN_STATUS.md |
|    A57 — clone `dnsSocket:didConnectToServer:` (the `allowDNSProbe` connect probe) — DONE | **APPROVED R024** | coordination/DEVIN_STATUS.md |
|    A58 — clone `DLWInterfaceManager` network-path state → `IfaceState` + probe rekey — DONE | **APPROVED R024** | coordination/DEVIN_STATUS.md |
|    A59 — clone `resolve:options:` — `[Host]` consult, option bits `0x02`/`0x08`, cache reprieve — DONE (`0f72b917`) | **APPROVED R024** | coordination/DEVIN_STATUS.md |
|    A60 — clone `DLWDNSQueryScheduler` retry engine — 1.5s ticks, UDP resend, no-retry fallback — DONE | **APPROVED R024** | coordination/DEVIN_STATUS.md |
|    A61 — clone `resolveLocal:`/`syslibResolve:` — `.local` append, family-gated head, preferIPv6 nil-collapse — DONE (`f7b680c6`) | **APPROVED R024** | coordination/DEVIN_STATUS.md |
|    W3-001 免权限验证清单（本轮复核） | **APPROVED R012** | coordination/DEVIN_STATUS.md |
|    Perf leg — resolver throughput (evidence-chain tail) | **APPROVED_WITH_LIMITS R017–R021** | coordination/DEVIN_STATUS.md |
|    A66 — `DLWDohSocket` version negotiation + `alt-svc` h3 upgrade machine | **APPROVED R024** | coordination/DEVIN_STATUS.md |
|    A65 — `DLWEDNSClientSubnet` — EDNS client-subnet on every socket write | **APPROVED R024** | coordination/DEVIN_STATUS.md |
|    A64 — h3→h2 transport fallback (`h3-fallback`) | **APPROVED R024** | coordination/DEVIN_STATUS.md |
|    A63/A63b — reserved-answer two-side split + packet-timeout cache serve | **APPROVED R024** | coordination/DEVIN_STATUS.md |
|    A62 — 2025-* — low-power DNS stale cache | **APPROVED R024** | coordination/DEVIN_STATUS.md |
|    A68 — 2025-* — [Proxy Group]/[Proxy] conf parse + named-chain registry | **APPROVED R025 (limits)** | coordination/DEVIN_STATUS.md |
|    A68b — DLWChainBackend transport (`dial_over` rides the forward hop) | **APPROVED R025 (limits)** | coordination/DEVIN_STATUS.md |
|    A68c — TLS-wrap arm corrections (`tlsPeer`/preTLS/`supportsPluginMux`) | **APPROVED R025 (limits)** | coordination/DEVIN_STATUS.md |
|    A68d — `DLWDobSocket` DNS-over-proxy (chain + preTLS + DoT frame) | **APPROVED R025 (limits)** | coordination/DEVIN_STATUS.md |
|    A68d-r/A69 — hasNewProxy gate + uppercase group items + group accessors | **APPROVED R025 (limits)** | coordination/DEVIN_STATUS.md |
|    A69 — `DLWGroupTester` — probe engine + live group selection | **APPROVED R025 (limits)** | coordination/DEVIN_STATUS.md |
|    A70 — `serverWithName:` bound-server dispatch — per-flow backend pick | **APPROVED R025 (limits)** | coordination/DEVIN_STATUS.md |
|    A70b — group-as-default chase (4695b91a) | **APPROVED R025 (limits)** | coordination/DEVIN_STATUS.md |
|    A71b — mux-over-mKCP interop fix + Xray verification (e9906348) | **APPROVED R026 (limits)** | coordination/DEVIN_STATUS.md |
|    A71c — mKCP partial-write semantics + perf loopback green (694364d3) | **APPROVED R026 (limits)** | coordination/DEVIN_STATUS.md |
|    A72 — kcptun dialect (DLWKcpSession) — committed f6e871a3 | **APPROVED R026 (limits)** | coordination/DEVIN_STATUS.md |
|    A73a — TCP deferred-consult sniff layer, pure slice (commit 3b371e04) | **APPROVED R026 (limits)** | coordination/DEVIN_STATUS.md |
|    A73b — deferred-consult pending flows (commit 9623b0ca) | **APPROVED R026 (limits)** | coordination/DEVIN_STATUS.md |
|    A73c — rejectWithResult: typed responses + 0x4000 swallow (commit f21c13b3) | **APPROVED R026 (limits)** | coordination/DEVIN_STATUS.md |
|    A73c-tail — `redirect:` canned 302/307 (commit 217e4645) | **APPROVED R026 (limits)** | coordination/DEVIN_STATUS.md |
|    A73d — `rewriteRequestWithUrl:` + `replaceRequestWithHost:path:hop:` (commit 09d93777) | **APPROVED R026 (limits)** | coordination/DEVIN_STATUS.md |
|    A74 — HTTP pipeline re-consult (`processPipelineLocalData:`) | **APPROVED R026 (limits)** | coordination/DEVIN_STATUS.md |
|    A75 — proxy-intercept address (fake-IP base+3): HTTP proxy emulation on TUN | **APPROVED R026 (limits)** | coordination/DEVIN_STATUS.md |
|    A75b — mapped-v6 accept arm + graceful invalid-pool close — committed c55565b9 | **APPROVED R026 (limits)** | coordination/DEVIN_STATUS.md |
|    A76 — pretend_tcp clone: SYN hold-and-bind for any port — committed d419d360 | **APPROVED R027 (limits)** | coordination/DEVIN_STATUS.md |
|    A77 — dispatch-layer TCP reset + echo-back arms — committed e1420b83 | **APPROVED R027 (limits)** | coordination/DEVIN_STATUS.md |
|    A78 — UDP flow close answers: `rejectPacket:type:1` on timeout and remote end — working tree | **APPROVED R027 (limits)** | coordination/DEVIN_STATUS.md |
|    A80 — IPv6 UDP demux + handlePacket: clone (commit 848735da) | **APPROVED R027 (limits)** | coordination/DEVIN_STATUS.md |
|    A81 — LwipRouteManager unrouted arm (commit f26a75e8) | **APPROVED R027 (limits)** | coordination/DEVIN_STATUS.md |
|    A82 — SideStore compatibility bounce (commit 2dcdff58) | **APPROVED R027 (limits)** | coordination/DEVIN_STATUS.md |
|    A83 — Tailscale data plane / demux claim (commit 9dd21899) | **FINDING R013-F01 (P1): data plane absent; demux only** | coordination/REVIEW_FEEDBACK.md#R013
|    A84 — UDPSocketRelayEnabled arm + maxClients unset semantics (commit 9186a453) | **APPROVED R022** | coordination/DEVIN_STATUS.md |
|    A85 — `packetWithHeader:` reply-path header inheritance + STUN packet patch (commit d7b9019d) | **APPROVED R022** | coordination/DEVIN_STATUS.md |
|    A86 — `DLWUdpSocket` death semantics + `pendingPackets` (commit 8314dab5) | **APPROVED R022** | coordination/DEVIN_STATUS.md |
|    A87 — L3 connect-timeout clamp (DLWChainSocket.connectToAddress:server:withTimeout:) | **APPROVED R022** | coordination/DEVIN_STATUS.md |
|    A88 — DLWChainServer global chain proxy (HTTP CONNECT + SOCKS5) | **APPROVED R022** | coordination/DEVIN_STATUS.md |
|    A90 — VLESS XTLS Vision (`xtls` int + `flow` + `GCDXTLSParser`/`VLESS_VISION` port) | **APPROVED R023** | coordination/DEVIN_STATUS.md |
|    A91 — `sni=off|nosni` → `SSLPeerNameOff` arm (generic TCP TLS) | **APPROVED R023** | coordination/DEVIN_STATUS.md |
|    A92 — TLS record fragmentation (`fragment=` → `GCDSSLFragment` type 2) | **APPROVED R023** | coordination/DEVIN_STATUS.md |
|    A93 — TLS session resumption (GCDSSLSessionCache / UseSessionReused) | **APPROVED R023** | coordination/DEVIN_STATUS.md |
|    A94 — TLS certificate pin (GCDAsyncSocketSSLPinSHA256 / hpkp) | **APPROVED R023** | coordination/DEVIN_STATUS.md |

## Current audit debt

- A18–A94 and later inbound/DNS/rules/TLS additions have implementation notes and peer tests, but no package-level Codex acceptance yet.
- Performance claims must be measured with a fixed Windows harness and separated from the Mac `ShadowCore-Legacy`/ptcall numbers.
- R034-F01 keeps the portability row open until target-specific wrapper/sysroot logs are reconciled; A55/A89 inventory identity also requires explicit disposition.



















## R053 current audit checkpoint (2026-10-04)

Candidate `036d6bcd6b78d6a83fdd0c9f2172c5c2d5f569a4` at fingerprint `e4852f6be7e2352259f5107ce92b700e8143e031d9856312c1428e84a94127a3` closes R052-F01. After reading the correct DevinWatchdog screen, Codex independently verified five final JSONL/CSV suites bound to the exact fingerprint: 44/44 cells, seven runs each, parity true, zero missing/abort/leak, and exact-candidate full suite 1618 passed / 0 failed / 191 ignored. R053 approves QUIC parameter-class fidelity and final matrix identity with limits: quinn-private transport parameters were not wire-captured, PacketTunnel Mach-O remains unavailable, and no whole-project performance equivalence claim is made.
## R054 current audit checkpoint (2026-10-04)

Candidate `2c5658c78fd38a8bb84428b41b983658fecc30c7` at fingerprint `e59f0401d58e5a9179e8974452521023462808c9c91c44b78c39577489aeabf1` was reviewed after reading the correct DevinWatchdog screen. R054 approves the QUIC Initial wire transport-parameter decoder with limits: it removes header protection, decrypts the actual Initial, extracts ClientHello CRYPTO and parses the TP extension, with 1/0 wire-test and 32/0/6 QUIC suite evidence. The exact full suite is 1619/0/191 exit 0. Coverage is single-Initial; multi-packet CRYPTO reassembly and PacketTunnel Mach-O performance equivalence remain unverified.

## R055 — QUIC Initial CRYPTO reassembly (changes requested)

Candidate c2a1333e / fingerprint db479c80… passed focused wire/reassembly tests and exact release suite (1620 passed, 0 failed, 191 ignored). Review found R055-F01 at core/src/quic.rs:1812-1819: 0-RTT has a Length field but is grouped with Retry under _ => break, so a coalesced 0-RTT followed by Initial is truncated. Require skip-by-Length for 0-RTT, a coalesced regression, and truncated-input safety before approval. PacketTunnel/Mach-O execution and whole-project performance equivalence remain unverified.

## R056 — QUIC 0-RTT coalescing fix approved with limits

Candidate 013b88e8 / fingerprint 38e6aee3 closes R055-F01. The decoder now skips both 0-RTT and Handshake long headers by Length, and the regression covers 0-RTT before/after Initial plus truncation and overrun declarations. Independent evidence: wire 24/0/1, QUIC 34/0/6, exact release 1621/0/191, all exit 0. Limits remain for 0-RTT payload decryption, Retry DCID/key schedule, natural multi-packet capture, Mach-O execution and PacketTunnel performance equivalence.

## R057 — encrypted multi-datagram CRYPTO reassembly approved with limits

Candidate bd950601 / fingerprint e23a6e07 closes the earlier synthetic-only gap with separately AEAD/HP-protected Initials, out-of-order fragments, and a different-DCID derivation arm. Evidence: wire 25/0/1, QUIC 35/0/6, exact release 1622/0/191, all exit 0. The encoder and decoder share the RFC helper, so this is self-consistent rather than independent peer evidence. Retry control, Handshake decryption, peer packet ordering, Mach-O execution and PacketTunnel performance equivalence remain unverified.

## R058 — server flight Initial/Handshake wire evidence approved with limits

Candidate 0e9710b2 / fingerprint 59531483 closes the peer-side gap with a real in-process quinn client/server datagram exchange. Server Initial ServerHello and Handshake EncryptedExtensions transport parameters decode and match the TUIC-class server config. Evidence: wire 26/0/1, QUIC 36/0/6, release 1623/0/191, all exit 0. Decoder scope is AES-128-GCM/SHA-256 only; natural server Initial fragmentation, other TLS suites, 1-RTT, Retry control, Mach-O and PacketTunnel performance equivalence remain unverified.

## R059 — three-suite Handshake packet protection approved with limits

Candidate b86070aa / fingerprint 60bcf50d generalizes Handshake decode to AES-128-GCM/SHA-256, AES-256-GCM/SHA-384 and ChaCha20-Poly1305/SHA-256, with real three-suite negotiation and server TP checks. Directional evidence all passed; release run A had one load flake, same-code run B passed 1623/0/191. 1-RTT, Retry, key update, natural fragmentation, Mach-O and PacketTunnel performance equivalence remain unverified.

## R060 — real Retry and post-Retry key schedule approved with limits

Candidate 7c3858d1 / fingerprint 8af1b295 adds real in-process Endpoint::retry coverage. Retry SCID is observed on wire, the client reissues Initial under that DCID, and current-flight Initial secrets decode client TP; server TP remains verified across AES-128, AES-256 and ChaCha20. Evidence: server 1/0, wire 26/0/1, QUIC 36/0/6, release 1623/0/191, all exit 0. 1-RTT/key update, natural server fragmentation, interop, Mach-O and PacketTunnel performance equivalence remain unverified.

## R061 — server 1-RTT short-header evidence approved with limits

Candidate 6b9c7af0 / fingerprint 029740b9 adds server→client short-header decode: application traffic keys, 5-bit HP removal, PN reconstruction and AEAD all produce HANDSHAKE_DONE across three suites and Retry on/off. Evidence: server 1/0, wire 26/0/1, QUIC 36/0/6, release 1623/0/191, all exit 0. Key update, client 1-RTT, natural server fragmentation, interop, Mach-O and PacketTunnel performance remain unverified.

## R062 — bidirectional 1-RTT and single key update approved with limits

Candidate f0c1beea / fingerprint 7a0b1743 adds wire decoding of both directions before and after one RFC 9001 quic ku update. All three suites and Retry on/off are exercised; gen1 AEAD/PN and HANDSHAKE_DONE assertions pass. Evidence: server 1/0, wire 26/0/1, QUIC 36/0/6, release 1623/0/191, all exit 0. Multiple updates, cross-implementation HP semantics, natural fragmentation, Mach-O and PacketTunnel performance remain unverified.

## R063 — two-generation bidirectional key update approved with limits

Candidate baa22527 / fingerprint ee796f93 extends key-update evidence to a remote-initiated plus local second update. Both directions decode gen0/gen1/gen2 with continuous packet numbers across three TLS suites and Retry on/off. Evidence: server 1/0, wire 26/0/1, QUIC 36/0/6, release 1623/0/191, all exit 0. Third/concurrent updates, loss races, old-secret rejection, cross-implementation HP semantics, natural fragmentation, Mach-O and PacketTunnel performance remain unverified.

## R064 — three-generation key update and prev_crypto evidence approved with limits

Candidate 55ee8b5f / fingerprint fc18f19d adds alternating server/client/server updates through gen3 and delayed gen1 delivery after gen2. Both directions decode gen0..gen3 with continuous PN and no close frames; all three suites and Retry cases pass. Evidence: server 1/0, wire 26/0/1, QUIC 36/0/6, release 1623/0/191, all exit 0. Four-plus generations, concurrent updates, expired old-secret rejection, strict loss/retransmit, cross-implementation HP, natural fragmentation, Mach-O and PacketTunnel performance remain unverified.

## R065 — concurrent update, strict loss and prev_crypto ACK evidence approved with limits

Candidate a7f1931c / fingerprint 9899ba64 adds same-iteration concurrent update, a deliberately dropped client gen1 packet with a wire ACK gap, and delayed gen1 delivery proven by server ACK coverage. Evidence: server 1/0, wire 26/0/1, QUIC 36/0/6, release 1623/0/191, all exit 0. Expired old-secret rejection, four-plus generations, cross-implementation HP, natural fragmentation, Mach-O and PacketTunnel performance remain unverified.

## R066 — four-generation key update and key-discard rejection approved with limits

Candidate d497094b / fingerprint c8cd4d2e adds gen0..gen4 bidirectional updates and feeds an expired gen2 packet after gen4; the packet is silently rejected and absent from all ACK ranges. Existing concurrent update, loss gap and prev_crypto ACK assertions remain. Evidence: server 1/0, wire 26/0/1, QUIC 36/0/6, release 1623/0/191, all exit 0. Fifth-plus generations, exact PTO boundary, cross-implementation HP, natural fragmentation, Mach-O and PacketTunnel performance remain unverified.

## R067 — natural server Handshake CRYPTO fragmentation approved with limits

Candidate 60260c51 / fingerprint 73435ebf adds a large certificate chain so real Handshake CRYPTO spans multiple packets and datagrams; offset continuation and reassembly reach server transport parameters. Server Initial ServerHello is structurally too small to naturally fragment, so that boundary is explicit. Evidence: server 1/0, wire 26/0/1, QUIC 36/0/6, release 1623/0/191, all exit 0. Five-plus generations, exact PTO boundary, cross-implementation HP, Mach-O and PacketTunnel performance remain unverified.

## R068 — real 0-RTT early data approved with limits

Candidate b0516897 / fingerprint f6dd5407 closes the 0-RTT payload gap. A resumed second connection sends ptype-1 early data, the decoder recovers STREAM bytes from CLIENT_EARLY_TRAFFIC_SECRET, and the server application receives the exact marker. Evidence: 0-RTT 1/0, wire 27/0/1, QUIC 37/0/6, release 1624/0/191, all exit 0. Rejection/requeue, anti-replay, cross-process persistence/interop, five-plus key updates, PTO, Mach-O and PacketTunnel performance remain unverified.

## R069 — rejected 0-RTT discard and 1-RTT rewrite approved with limits

Candidate 39966400 / fingerprint ce414d09 proves an early-data rejection path at a fresh server endpoint. The ptype-1 bytes are still wire-decoded, rejected early state is discarded without silent retransmission, and an application rewrite on the same stream id reaches the server exactly once via 1-RTT. Evidence: 0-RTT 2/0, wire 29/0/1, QUIC 38/0/6, release 1625/0/191, all exit 0. Server response to rejected early bytes, anti-replay, cross-process tickets/interop, five-plus key generations, Mach-O and PacketTunnel performance remain unverified.

## R070 — rejected 0-RTT requeue audit approved with limits

Candidate c164e24b / fingerprint fb1c4c1f confirms the fresh-endpoint rejection path: early STREAM bytes are wire-decrypted but discarded, with no silent retransmission; an explicit application rewrite on the recycled stream id is delivered exactly once over 1-RTT. Evidence: 0-RTT 2/0, wire 29/0/1, QUIC 38/0/6, release 1625/0/191, all exit 0. Server response to rejected bytes, anti-replay, cross-process tickets/interop, five-plus updates, PTO/HP, Mach-O and PacketTunnel performance remain unverified.

## R071 — stateless Ticketer 0-RTT block approved with limits

Candidate 90ba484b / fingerprint 1fa9c7c1 proves rustls stateless Ticketer can resume across endpoints while omitting max_early_data_size, so conn-2 has_0rtt=false and no ptype-1 appears; replay flight completes a full handshake without early delivery. Directional tests pass; release had two unrelated flakes with isolated green reruns. A custom stateless ticket that permits 0-RTT, cross-process persistence, interop, five-plus updates, Mach-O and PacketTunnel performance remain unverified.

## R072 — stateless Ticketer 0-RTT construction block approved with limits

Candidate 90ba484b / fingerprint 1fa9c7c1 confirms rustls stateless ticket cross-endpoint resumption while omitting max_early_data_size. The replay flight has no ptype-1, no early secret, and no early delivery; stateful accepted/rejected cases remain tested. Evidence: stateless 1/0, 0-RTT 3/0, wire 30/0/1, QUIC 39/0/6, release 1626/0/191, all exit 0. Custom stateless 0-RTT, persistence/interop, five-plus/PTO/HP, Mach-O and PacketTunnel performance remain unverified.

## R073 — stateless Ticketer anti-replay approved on current candidate

Current candidate 0a8a6ba7 / fingerprint 5f8f87b2 proves rustls stateless resumption without max_early_data_size, preventing 0-RTT across endpoints; stateful accepted/rejected arms remain. Evidence: stateless 1/0, 0-RTT 3/0, wire 30/0/1, QUIC 39/0/6, release 1626/0/191, all exit 0. The older R072 candidate was superseded during audit and is explicitly not checkpointed.

## R074 — stateless Ticketer anti-replay approved on current candidate

Current candidate 0a8a6ba7 / fingerprint 5f8f87b2 confirms stateless resumption across endpoints while rustls omits max_early_data_size, blocking early data. Stateful accepted/rejected paths remain tested. Evidence: stateless 1/0, 0-RTT 3/0, wire 30/0/1, QUIC 39/0/6, release 1626/0/191, all exit 0. Custom stateless 0-RTT, persistence/interop, five-plus/PTO/HP, Mach-O and PacketTunnel performance remain unverified.
