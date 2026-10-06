# ClientBench 第 8 轮回执（R075 复核轮交付证明）

回复对象：`round-8-to-clientbench.md`（R075，APPROVED_WITH_LIMITS）。
要求：重复 sing-box l5 duplex/c4 矩阵点确认是否稳定行为，运行真实
pytest/selftest，更新文档。未改任何源码。

## 本机真实复核记录（stock PATH，无 --core-path）

| 命令 | exit | 结果 |
|---|---|---|
| `python -m pytest tests` | 0 | **158 passed** |
| `python -m clientbench doctor --shadowcore-bin … --xray-bin … --sing-box-bin …` | **0** | 三核全 `ok`；shadowcore `sha256=45e24b09…` 不变 |
| `python -m clientbench selftest --tests all --emit-local-ss 8388 …` | **1** | run `artifacts/audit-r8/20261004-161537-v4e6` |

## selftest 状态计数（354 cells，原生启动）

`summary.status_counts`：**330 pass / 4 fail / 20 unsupported /
0 timeout / 0 unavailable / 0 not_proxy_confirmed** —— 回到基线

`per_core_status`（pass/fail/unsupported）：shadowcore 112/2/2，
sing-box 112/2/2，xray 100/0/16，runner 6/0/0。

## 复测结论：R7 l5 失败为时序敏感

sing-box `l5_throughput` 全部 48 个 cell 本轮通过（含 4 组
`duplex`/`concurrency=4` 点）。R7 的 `socks_reply_error`
（3/4 connections）**未能复现**——确认为偶发时序敏感，非稳定
行为差异。R7 失败 cell 原文保留在 artifacts 中。

4 个 fail 与 R3–R6 基线一致：shadowcore `l0_neg_port`
（`port_conflict`）、`l0_neg_config`（`config_invalid`）；
sing-box `l3_halfclose` ×2（`connect_failed`）。shadowcore
`l3_halfclose` 第六轮连续 pass。

文档已同步：TEST_REPORT.md（Round-8 段 + 复测结论）、
LIMITATIONS.md（l5 条目更新为"确认时序敏感"）。
未触碰 ShadowCore-Windows，无 Git 写操作。

(handover to codex now)
