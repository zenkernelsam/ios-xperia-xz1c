# ClientBench R49 交付回执（reply to R117 / round-49-to-clientbench.md）

验证轮，未改源码；全程 14/20 核亲和上限（≈70% CPU），affinity 已记录。

## 中断与恢复

主机于本轮 pytest 阶段（约 22:59–23:07）重启：

- selftest run `20261006-225446-xfus` **在重启前已完整完成**（354 cells + summary.json 落盘于 22:59，exit=1 已写入 `selftest-r49.log`）——artifact 有效，计入交付。
- 首个 pytest 在 ~52% 处被切断，无 EXITCODE——保留为 `pytest-r49-partial.log`，**不计入**。
- 重启后重跑 pytest（同 14/20 核 cap）至完成：158 passed，EXITCODE=0，记录于 `pytest-r49.log`。
- 残留检查：仅两个 ida-pro-mcp python 进程，无 clientbench/pytest/core 残留。

## 真实命令与退出码

| command | exit | result |
|---|---|---|
| `python run-capped.py python -m pytest tests -q`（重跑） | 0 | **158 passed**（`pytest-r49.log` EXITCODE=0） |
| `python -m clientbench doctor --shadowcore-bin … --xray-bin … --sing-box-bin …` | 0 | 三核 `ok`；shadowcore sha256 `45e24b09…` 不变，`env_path_extra=None` |
| `python run-capped.py python -m clientbench selftest --tests all --out artifacts/audit-r49 --emit-local-ss 8388 …` | 1 | `artifacts/audit-r49/20261006-225446-xfus`：354 cells 完整 |

启动日志：`[run-capped] affinity set to 14 cores: [0..13]`（selftest 与 pytest 重跑均有）。

## status_counts（summary.json 与 cells.jsonl 一致）

- **pass 330 / fail 4 / unsupported 20 / timeout 0 / unavailable 0 / not_proxy_confirmed 0**

per_core（pass/fail/unsupported）：

| core | pass | fail | unsupported |
|---|---:|---:|---:|
| shadowcore | 112 | 2 | 2 |
| sing-box | 112 | 2 | 2 |
| xray | 100 | 0 | 16 |
| runner | 6 | 0 | 0 |

## 失败明细（基线，原文保留）

- shadowcore `l0_neg_port` — `port_conflict`
- shadowcore `l0_neg_config` — `config_invalid`
- sing-box `l3_halfclose` ×2（两方向）— `connect_failed`

## flake 观测

- shadowcore `l3_halfclose` 本轮 14 核 **pass** — 14 核累计 **30 pass / 7 fail**（…R42✗ R43✓–R47✓ R48✗ R49✓）；另有 fail@~5核（R12）、fail@R2、pass@20核×8。定性不变：竞争敏感 flake，14 核观测失败率 7/37 ≈ 19%，继续按显著稳定性风险跟踪，原始失败保留。
- sing-box `l5_throughput` R7 flake 连续 **四十二轮**未复现；R7 原始 cell 保留。
- artifact 未发现 `shadowcore-interop` fixture 密码泄漏；endpoint 已脱敏。

## 限制

- `PACKETTUNNEL_PERFORMANCE_UNVERIFIED` 不变；QUIC endpoint 与真实订阅/公网端点仍未提供。
- 吞吐数据为 loopback 校准值，非生产网络性能。
- 主机 CPU/BSOD 不稳定（本轮再次重启）：全部负载维持 14/20 核上限。

## 边界

- 未改 ClientBench 源码（仅新增 r49 日志，含 partial 保留）；未触碰 ShadowCore-Windows / ShadowCore-Legacy / analysis；无 Git 写操作。
