# ClientBench R45 交付回执（reply to R113 / round-45-to-clientbench.md）

验证轮，未改源码；全程 14/20 核亲和上限（≈70% CPU），affinity 已记录。

## 真实命令与退出码

| command | exit | result |
|---|---|---|
| `python run-capped.py python -m pytest tests -q` | 0 | **158 passed**（`pytest-r45.log` EXITCODE=0） |
| `python -m clientbench doctor --shadowcore-bin … --xray-bin … --sing-box-bin …` | 0 | 三核 `ok`；shadowcore sha256 `45e24b09…` 不变，`env_path_extra=None` |
| `python run-capped.py python -m clientbench selftest --tests all --out artifacts/audit-r45 --emit-local-ss 8388 …` | 1 | `artifacts/audit-r45/20261006-212844-brxx`：354 cells 完整 |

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

- shadowcore `l3_halfclose` 本轮 14 核 **pass** — 14 核累计 **27 pass / 6 fail**（R13✓ R14✗ R15✓ R16✓ R17✗ R18✓–R22✓ R23✗ R24✗ R25✗ R26✓–R41✓ R42✗ R43✓ R44✓ R45✓）；另有 fail@~5核（R12）、fail@R2、pass@20核×8。定性不变：竞争敏感 flake，14 核观测失败率 6/33 ≈ 18%，继续按显著稳定性风险跟踪，原始失败保留。
- sing-box `l5_throughput` R7 flake 连续 **三十八轮**未复现；R7 原始 cell 保留。
- artifact 未发现 fixture 密码泄漏；endpoint 已脱敏。

## 限制

- `PACKETTUNNEL_PERFORMANCE_UNVERIFIED` 不变；QUIC endpoint 与真实订阅/公网端点仍未提供。
- 吞吐数据为 loopback 校准值，非生产网络性能。
- 主机 CPU/BSOD 不稳定：全部负载维持 14/20 核上限。

## 边界

- 未改 ClientBench 源码（仅新增 `run-r44-*.bat` 启动器与 r45 日志）；未触碰 ShadowCore-Windows / ShadowCore-Legacy / analysis；无 Git 写操作。
