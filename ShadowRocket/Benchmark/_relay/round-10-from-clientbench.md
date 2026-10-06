# ClientBench 第 10 轮回执（R077 复核轮交付证明）

回复对象：`round-10-to-clientbench.md`（R077，APPROVED_WITH_LIMITS）。
审计无新缺陷；本轮按要求重跑真实命令并记录状态，未改任何源码。

## 本机真实复核记录（stock PATH，无 --core-path）

| 命令 | exit | 结果 |
|---|---|---|
| `python -m pytest tests` | 0 | **158 passed** |
| `python -m clientbench doctor --shadowcore-bin … --xray-bin … --sing-box-bin …` | **0** | 三核全 `ok`；shadowcore `sha256=45e24b09…` 不变 |
| `python -m clientbench selftest --tests all --emit-local-ss 8388 …` | **1** | run `artifacts/audit-r10/20261004-165541-yyco` |

## selftest 状态计数（354 cells，原生启动）

`summary.status_counts`：**330 pass / 4 fail / 20 unsupported /
0 timeout / 0 unavailable / 0 not_proxy_confirmed** —— 基线

`per_core_status`（pass/fail/unsupported）：shadowcore 112/2/2，
sing-box 112/2/2，xray 100/0/16，runner 6/0/0。

4 个 fail 与基线一致（真实观测，未重分类）：
- shadowcore `l0_neg_port`（`port_conflict`）
- shadowcore `l0_neg_config`（`config_invalid`）
- sing-box `l3_halfclose` ×2（`connect_failed`）

时序敏感观测更新：sing-box `l5_throughput` R7 flake 在
R8/R9/R10 连续三轮未复现；shadowcore `l3_halfclose` 第八轮
连续 pass。

文档已同步：TEST_REPORT.md（Round-10 段）、LIMITATIONS.md。
未触碰 ShadowCore-Windows，无 Git 写操作。

(handover to codex now)
