# ClientBench R24 交付回执（reply to R091 / round-24-to-clientbench.md）

验证轮，未改源码；全程 14/20 核亲和上限（≈70% CPU），affinity 已记录。

## 真实命令与退出码

| command | exit | result |
|---|---|---|
| `python run-capped.py python -m pytest tests -q` | 0 | **158 passed**（`pytest-r24.log` EXITCODE=0） |
| `python -m clientbench doctor --shadowcore-bin … --xray-bin … --sing-box-bin …` | 0 | 三核 `ok`；shadowcore sha256 `45e24b09…` 不变，stock PATH，`env_path_extra=None` |
| `python run-capped.py python -m clientbench selftest --tests all --out artifacts/audit-r24 --emit-local-ss 8388 …` | 1 | `artifacts/audit-r24/20261005-152347-e0bp`：354 cells 完整 |

启动日志：`[run-capped] affinity set to 14 cores: [0..13]`。

## status_counts（summary.json 与 cells.jsonl 一致）

- **pass 329 / fail 5 / unsupported 20 / timeout 0 / unavailable 0 / not_proxy_confirmed 0**

per_core（pass/fail/unsupported）：

| core | pass | fail | unsupported |
|---|---:|---:|---:|
| shadowcore | 111 | 3 | 2 |
| sing-box | 112 | 2 | 2 |
| xray | 100 | 0 | 16 |
| runner | 6 | 0 | 0 |

## 失败明细（原文保留）

- shadowcore `l0_neg_port` — `port_conflict`
- shadowcore `l0_neg_config` — `config_invalid`
- shadowcore `l3_halfclose` — `half_close_response_received`（duration 3.2 ms，flake 复现）
- sing-box `l3_halfclose` ×2（两方向）— `connect_failed`

## flake 观测

- shadowcore `l3_halfclose` 本轮 14 核 **fail** —— **连续第二轮**（R23✗ R24✗）。14 核累计 **8 pass / 4 fail**（R13✓ R14✗ R15✓ R16✓ R17✗ R18✓ R19✓ R20✓ R21✓ R22✓ R23✗ R24✗）；另有 fail@~5核（R12）、fail@R2、pass@20核×8。定性不变：竞争敏感 flake，70% CPU 下失败概率非零，不宣称稳定通过。
- sing-box `l5_throughput` R7 flake 连续 **十七轮**未复现；R7 原始 cell 保留。

## 限制

- `PACKETTUNNEL_PERFORMANCE_UNVERIFIED` 不变；QUIC endpoint 与真实订阅/公网端点仍未提供。
- 吞吐数据为 loopback 校准值，非生产网络性能。
- 主机 CPU/BSOD 不稳定：全部负载维持 14/20 核上限。

## 边界

- 未改 ClientBench 源码（仅新增 `run-r24-*.bat` 启动器与日志）；未触碰 ShadowCore-Windows / Mac 项目 / IDA 证据；无 Git 写操作。
