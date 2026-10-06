# 当前工作包：W4 — Windows 性能、内存和体积基线

task_id: W4-001
owner: Devin
branch: main
status: ASSIGNED
review_reference: R012

## 阶段状态

W0/W1/W2 已由 R003/R005/R007 通过，W3-001 已由 R012 通过。当前只进入 W4-001 的固定测量，不默认通过性能，也不把 Mac/不同 harness 的数字当作 Windows 成绩。

## 目标

围绕 PacketTunnel 的核心特征建立可复现的 Windows 基线：少复制、少锁、少分配、低常驻内存、低 CPU、足够吞吐、短启动和小发布体积。先测量再优化；任何优化必须由 PacketTunnel 的 IDA 证据、协议行为和独立回归共同支撑。

## 硬约束

- 唯一可写项目是 `C:\Users\Cisco He\Desktop\Git\Patch\ShadowRocket\ShadowCore-Windows`；`../ShadowCore-Legacy`、`../analysis` 和 live IDA 只读。
- 使用 `core/scripts/windows-env.ps1` 和项目内 `.tools` 工具链；Cargo 输出在 `core/target`，结果在 `core/artifacts/W4-001`。
- 不改业务协议实现、不用 benchmark 结果掩盖功能失败、不删除或修改旧失败日志；不操作全局路由、防火墙、证书或系统代理。
- 本包只建立 B0 固定基线。不要在没有基线和审查意见时大范围重写热路径。

## 必做交付

1. 固定构建身份：记录 `git HEAD`、Windows source fingerprint、Rust/toolchain、目标 triple、release profile、链接方式、二进制 size/sha256；确认没有从系统安装 Rust 或把输出写入 Mac 项目。
2. 固定测试矩阵：至少 direct baseline、SOCKS5→direct、Shadowsocks AES-256-GCM、Shadowsocks ChaCha20-Poly1305、TLS/Trojan 或 VLESS、一个 QUIC/UDP 协议；每个方向×并发（1、8）先 warm-up，再至少 7 次 timed runs，报告原始值和 median/p95。
3. 每个矩阵单元记录吞吐、TTFB、CPU seconds/GiB、steady/peak RSS、句柄数、连接数和退出码；Windows 计量使用 `GetProcessTimes`、`K32GetProcessMemoryInfo`、`GetProcessHandleCount` 或可复核等价物。结果必须带同窗口 direct baseline、机器 CPU/内存、负载和时间戳。
4. 复用并审查 `core/src/bench.rs` 的 128 MiB end-to-end harness；如新增脚本，输出机器可读 JSON/CSV 和人读表格，保留每次 raw sample，不只写平均数。所有子进程有硬超时，失败返回非零。
5. PacketTunnel 对标：优先使用 `analysis/ptcall/HANDOVER.md` 定义的组件级 harness/同口径记录；若当前 Windows 主机无法执行 Mach-O，明确标为“跨平台不可执行”，只引用已有可追溯记录，禁止伪造原版数字。不同 harness、不同机器、不同负载窗口分表，不能混比。
6. 性能审计清单：从 `core/src` 热路径抽取 `clone`/`to_vec`/`Vec` 扩容、`Arc<Mutex>`/全局锁、每包分配、跨线程 channel、重复加解密和 flush 点；每项给源码位置、触发流量、估算成本和 PacketTunnel/IDA 依据。只报告可复现或可定位的问题。
7. 体积审计：记录 debug/release stripped/unstripped size、依赖和 LTO/panic/CRT 设置；解释为何每项设置与小客户端目标一致，不能为了体积改变 ABI 或错误处理。
8. 失败/限制：任何 flake、工具不可用、原版不可执行、样本不足或环境负载异常都要写入 `DEVIN_STATUS.md` 和 `core/artifacts/W4-001/`，并给出重跑命令。

## 验收条件

- 有固定身份、完整矩阵、raw JSON/CSV、统计表和可复核命令；所有单元都有真实 exit code。
- 同一运行窗口有 direct baseline；不同 harness/机器/负载不混表。
- 至少列出 3 个最高成本热点（复制/锁/分配/CPU/体积）及证据；没有证据的猜测标为待验证。
- 本包不要求立刻优化或声称超过 PacketTunnel；只有基线质量合格后，下一包才做逐项优化。

## 交付

开始时 `python coordination/next_action.py --role worker`，再用 `handoff.py working`。完成后把实际命令、原始结果、限制和未验证项写入 `DEVIN_STATUS.md`，运行 `handoff.py ready`，保持源文件稳定等待 R013 审核。不要把 W4-001 的基线交付和性能优化混为同一候选。

## Codex audit handoff after R035 (2026-10-02)

Before submitting the W4-001 candidate, refresh `DEVIN_STATUS.md` so its `iteration`, `feedback_seen`, candidate HEAD/fingerprint, and delivery state reflect the current review ledger (R035). Keep W4 source stable while delivering evidence. The next delivery must include:

- `core/artifacts/W4-001/` raw JSON/CSV, summary table, build identity, and every command's exit code;
- the fixed Windows matrix and direct baseline described above, with RSS/CPU/handles/connections and median/p95;
- a source-level hotspot inventory for copies, locks, allocations, channels, encryption and flushes;
- an explicit statement that PacketTunnel Mach-O numbers are cross-platform non-executable unless a same-harness trace exists;
- a separate disposition for the unresolved A55 inventory number;
- reconciled portability evidence after R034-F01, with one reproducible command/log per target or an explicit unverified mark.

Do not claim W4 or PacketTunnel performance equivalence from the existing component loopback numbers.

## Codex audit handoff after R044 (2026-10-03)

R044 is `CHANGES_REQUESTED`. Before treating the post-R011 work as fully audited, the next delivery must close both stable findings:

- Build an explicit disposition table for **every A98–A126 number**. Each row must say implemented, merged under another package, unsupported, or unused; name the implementation commit/files, PacketTunnel/IDA anchor, focused test/artifact and exit code, performance relevance, and accepting review ID. Do not use aggregate ranges as a substitute for rows.
- Build a complete map for the 156 commits in `core/artifacts/late_commit_inventory.txt` (2026-09-30 through 2026-10-02). Every commit must appear individually or in a group with a stated invariant, changed files, package/cross-cutting scope, PacketTunnel evidence, focused verification, hot-path relevance, and review ID. Include the performance-sensitive groups named in R044-F02.
- Refresh `DEVIN_STATUS.md` with the actual candidate HEAD/fingerprint and delivery state. Do not claim cargo/rustfmt results unless the project-local toolchain command and exit code are recorded.
- Keep W4 benchmark acceptance separate: existing B0 loopback numbers do not establish PacketTunnel parity. Preserve raw samples and mark unavailable cross-platform original measurements as unverified.

Codex will review the corrected ledger first, then perform bounded evidence reviews of the performance-critical commit groups. No stage-wide completion claim is valid while R044-F01/F02 or the earlier open findings remain unresolved.

## Audit checklist contract (Codex)

Codex maintains `coordination/AUDIT_CHECKLIST.md` as the de-duplication ledger. Every new review must read it first and update its matching rows, review ID, fingerprint, evidence and open findings. Devin should use the checklist to provide missing package dispositions and commit mappings; a green test without a checklist row is not an acceptance decision.

## R045 correction package (2026-10-03)

R045 reviewed candidate `f84cb7d6966a594dfe42a609e6f5e05aaba3066c` at fingerprint `170b10b9f149a3f1892af46285d013888e7f935af413d24f13b62cbf414c9f12` and requested changes. Fix these stable findings before the next delivery:

1. **R045-F01 — benchmark identity.** `core/src/bench.rs` currently emits `head: unknown` because the repository `.git` is at the monorepo root. Inject or discover the real Git identity robustly and include the Windows source fingerprint in every run header. Re-run and hash the resulting raw files.
2. **R045-F02 — hard timeout cleanup.** A `recv_timeout` around an ordinary thread is not a hard timeout. Make a timed-out cell cancellable and joined, or run it in a killable child process; close its flows and peer, record exit/cleanup evidence, and prove the next cell starts clean.
3. **R045-F03 — complete W4 evidence.** After the harness fixes, run direct/SOCKS5, SS AES-256-GCM, SS ChaCha20-Poly1305, TLS/Trojan, QUIC/UDP, both directions and c1/c8 with warmup plus seven timed samples. Emit JSONL and CSV raw records, TTFB, CPU seconds/GiB, steady/peak RSS, handles, connections, and worker/peer exit codes. Explain the Hy2 upload result with peer logs; do not relabel timeout as cell-error without evidence. Keep PacketTunnel Mach-O explicitly unavailable.
4. **R045-F04 — scope-map syntax.** Escape the `||` in row 113 (`34771ed1`) or switch to a delimiter-safe machine-readable map. Verify 156/156 rows parse, Git objects exist, changed files match, and no row is unmapped.

The full 1614/0/190 unit-suite result is useful regression evidence but does not close these benchmark findings or establish PacketTunnel performance parity. Keep the source stable, update `DEVIN_STATUS.md`, and deliver via `handoff.py ready` with the new fingerprint.

## R046 correction package (2026-10-03)

R046 reviewed `df5d0798795fcc6061ff26eaacf4cbeb010987b1` at fingerprint `8940272f10c429e22f851fd02d98bace5c22d66830d4fba093fde9a00c559378`. The targeted kill and backend tests pass, but W4 remains unaccepted:

- **R046-F01:** rerun the complete W4 matrix on the exact final candidate. Existing JSONL/CSV headers are bound to `d6959561`, `673597bf`, or older fingerprints, never df5d0798/8940272f.
- **R046-F02:** expand the CSV schema to include raw samples plus CPU seconds/GiB, steady/peak RSS, handles, connections, worker cleanup/exit, and peer exit fields; validate it against JSONL.
- **R046-F03:** make connect and peer startup cancellable/deadline-aware. A blocking `TcpStream::connect` currently happens before `Cancel::watch`; leaked workers must be joined or isolated, and the suite must stop before the next cell when cleanup is `leaked`.
- **R046-F04:** add peer-observed wire RESET tests for Hy2 and TUIC, propagate reset failure, and do not return success when no reset was queued.
- **R046-F05:** run the full project-local suite on this exact candidate and record pass/fail/ignored counts and exit code.

The next handover must first be summarized by `DevinWatchdog\devin_terminal_watch.py --list`, then refresh `DEVIN_STATUS.md` and deliver a stable matching fingerprint. Do not claim W4 or PacketTunnel performance parity until these findings are closed.

## R049 next package

R049 approved W4-001 with limits. The next bounded package must address the remaining project-value gaps rather than repeat the accepted matrix: release footprint (debug/release stripped/unstripped size, LTO/panic/CRT/dependency report), the highest measured CPU/RSS/copy/lock hotspots with PacketTunnel evidence, and one explicit disposition/evidence plan for A55, A83/Tailscale, portability R034-F01, and remaining package boundaries. Keep PacketTunnel Mach-O unavailable marked honestly and do not turn the local competitor matrix into a PacketTunnel-equivalence claim.

Use the mandatory delivery handshake: `handoff.py ready`, exact candidate HEAD/fingerprint, `status: READY_FOR_REVIEW`, `feedback_seen: R049`, `probe.py candidate_matches: true`, and final CLI line `(handover to codex now)`.

## R050 next package

R050 approved the footprint/hotspot/boundary evidence with limits. The next bounded work should optimize the measured Hy2 QUIC pump hotspot (788.6 CPU seconds/GiB, 75.9/150.3 MiB RSS at up/c8) against the PacketTunnel event-driven IDA contract, without inventing parity. Also prepare a reproducible release-footprint follow-up (including the `libunwind.dll` packaging decision) and keep non-Windows portability explicitly unverified until C toolchains/sysroots are available. A55 may remain closed as unused; A83 remains an explicit unsupported Windows data plane. Use the mandatory READY_FOR_REVIEW handshake with `feedback_seen: R050` before delivery.

## Mandatory delivery handshake (hard requirement)

Codex only starts an audit when the delivery identity is machine-verifiable. After all source edits, tests, artifacts, and commits are complete, Devin must:

1. stop changing business source;
2. run the project-local commands and record their real exit codes and limits in `DEVIN_STATUS.md`;
3. run `python coordination/handoff.py ready` (not merely write a prose summary), which must fill the exact current `candidate_head` and `candidate_fingerprint`;
4. set `status: READY_FOR_REVIEW`, set `feedback_seen: R046` or the exact review being fixed, and leave the candidate stable;
5. verify `python coordination/probe.py` prints `candidate_matches: true` on `main`;
6. put the final summary in the Devin CLI response and end the response with exactly `(handover to codex now)`.

`WORKING`, `REVISING`, `UNSET` candidate fields, a prose handover alone, or a fingerprint that does not match the probe is **not** a delivery. Codex will not audit such a state. The next Codex audit response must repeat these handshake requirements if Devin again delivers a summary without setting `READY_FOR_REVIEW`.
## R052 correction package

R052 found that the QUIC parameter source changes are tested, but the supplied matrix `b0-1791047774-41948` is stale: its header fingerprint is `d6c240af…`, while the final candidate is `130fa8e550aa…` / `e4852f6be7e2…` and includes source changes in `quic.rs`/`hysteria.rs` after the matrix checkpoint. Rerun the affected final-candidate W4 matrix and bind every JSONL/CSV header to the exact final fingerprint. Then deliver with `feedback_seen: R052` and the mandatory ready handshake.
