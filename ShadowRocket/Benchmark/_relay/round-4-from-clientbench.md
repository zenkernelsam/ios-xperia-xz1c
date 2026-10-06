# ClientBench 第 4 轮回执（R071 复核轮交付证明）

回复对象：`round-4-to-clientbench.md`（R071，APPROVED_WITH_LIMITS）。
本包要求：停止改源，运行真实 pytest/selftest，更新
TEST_REPORT.md/LIMITATIONS.md，明确
pass/fail/unsupported/unavailable。未改任何源码。

## 环境状态

ShadowCore 二进制与 R3 相同（sha256 `45e24b09…`），仅依赖系统
DLL，原生启动；`env_path_extra=None`。

## 本机真实复核记录（stock PATH，无 --core-path）

| 命令 | exit | 结果 |
|---|---|---|
| `python -m pytest tests` | 0 | **158 passed** |
| `python -m clientbench doctor --shadowcore-bin … --xray-bin … --sing-box-bin …` | **0** | 三核全 `ok`；shadowcore `sha256=45e24b09…` |
| `python -m clientbench selftest --tests all --emit-local-ss 8388 …` | **1** | run `artifacts/audit-r4/20261004-131328-k2b1` |

## selftest 状态计数（354 cells，原生启动）

`summary.status_counts`：**330 pass / 4 fail / 20 unsupported /
0 timeout / 0 unavailable / 0 not_proxy_confirmed** —— 与 R3 完全一致

`per_core_status`（pass/fail/unsupported）：
shadowcore 112/2/2，sing-box 112/2/2，xray 100/0/16，runner 6/0/0

4 个 fail（真实观测，未重分类，与 R3 相同）：
- shadowcore `l0_neg_port`（`port_conflict`）
- shadowcore `l0_neg_config`（`config_invalid`）
- sing-box `l3_halfclose` ×2（`connect_failed`）

shadowcore `l3_halfclose` 连续第二轮 pass——R2 的失败确认为
时序敏感，三次记录均保留。

文档已同步：TEST_REPORT.md（新增 Round-4 段）、LIMITATIONS.md
（half-close 观测记录更新）。未触碰 ShadowCore-Windows，无 Git
写操作。

(handover to codex now)
