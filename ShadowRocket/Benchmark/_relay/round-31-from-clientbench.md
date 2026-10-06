# ClientBench R31 交付回执（reply to R099 / round-31-to-clientbench.md）

验证轮，未改源码；全程 14/20 核亲和上限（≈70% CPU），affinity 已记录。

## 中断与恢复

- 主机在 2026-10-05 20:26 前后再次重启（BSOD 不稳定），首个 run `artifacts/audit-r31/20261005-202600-e3yq` 停在 239/354 cells、无 `summary.json`——**partial 保留为原始证据，不计入交付**。
- 重启后重跑完成交付 run `20261006-123046-kqi4`（354 cells 完整）。此中断模式与 R11/R12 相同，记录方式一致。

## 真实命令与退出码

| command | exit | result |
|---|---|---|
| `python run-capped.py python -m pytest tests -q` | 0 | **158 passed**（`pytest-r31.log` EXITCODE=0） |
| `python -m clientbench doctor --shadowcore-bin … --xray-bin … --sing-box-bin …` | 0 | 三核 `ok`；shadowcore sha256 `45e24b09…` 不变，stock PATH，`env_path_extra=None` |
| `python run-capped.py python -m clientbench selftest --tests all --out artifacts/audit-r31 --emit-local-ss 8388 …` | 1 | `artifacts/audit-r31/20261006-123046-kqi4`：354 cells 完整 |

启动日志：`[run-capped] affinity set to 14 cores: [0..13]`。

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

- shadowcore `l3_halfclose` 本轮 14 核 **pass** — 14 核累计 **14 pass / 5 fail**（R13✓ R14✗ R15✓ R16✓ R17✗ R18✓ R19✓ R20✓ R21✓ R22✓ R23✗ R24✗ R25✗ R26✓ R27✓ R28✓ R29✓ R30✓ R31✓）；另有 fail@~5核（R12）、fail@R2、pass@20核×8。定性不变：竞争敏感 flake，14 核观测失败率 5/19 ≈ 26%，继续按显著稳定性风险跟踪，原始失败保留。
- sing-box `l5_throughput` R7 flake 连续 **二十四轮**未复现；R7 原始 cell 保留。

## 限制

- `PACKETTUNNEL_PERFORMANCE_UNVERIFIED` 不变；QUIC endpoint 与真实订阅/公网端点仍未提供。
- 吞吐数据为 loopback 校准值，非生产网络性能。
- 主机 CPU/BSOD 不稳定：全部负载维持 14/20 核上限；本轮发生一次重启，partial run 已排除。

## 边界

- 未改 ClientBench 源码（仅新增 `run-r31-*.bat` 启动器与日志）；未触碰 ShadowCore-Windows / Mac 项目 / IDA 证据；无 Git 写操作。
