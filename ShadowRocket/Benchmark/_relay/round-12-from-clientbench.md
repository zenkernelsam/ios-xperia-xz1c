# ClientBench 第 12 轮回执（R079 复核轮交付证明）

回复对象：`round-12-to-clientbench.md`（R079，APPROVED_WITH_LIMITS）。
本包要求：停止改源，运行真实 pytest/doctor/selftest，生成完整
artifacts，更新文档。未改任何源码。

## 中断与 CPU 约束（如实记录）

本轮主机两次重启（疑似负载相关），留下两个不完整 run：
- `artifacts/audit-r12/20261004-213041-ehv9`（125 cells）
- `artifacts/audit-r12/20261004-215912-iuxj`（125 cells）
均保留为原始证据、不计入交付。

按要求此后所有测试以 ~70% CPU 上限运行；本轮交付 run 实际在
继承的 ~5 核亲和掩码下执行（严于 70% 上限）。结果仍为诚实测量。

## 本机真实复核记录（stock PATH，CPU 受限环境）

| 命令 | exit | 结果 |
|---|---|---|
| `python -m pytest tests`（脱离会话） | 0 | **158 passed**（`pytest-r12.log` EXITCODE=0） |
| `python -m clientbench doctor --shadowcore-bin … --xray-bin … --sing-box-bin …` | **0** | 三核全 `ok`；shadowcore `sha256=45e24b09…` 不变 |
| `python -m clientbench selftest --tests all --emit-local-ss 8388 …` | **1** | run `artifacts/audit-r12/20261004-221414-rso6`（354 cells 完整） |

## selftest 状态计数（354 cells，CPU 受限）

`summary.status_counts`：**329 pass / 5 fail / 20 unsupported /
0 timeout / 0 unavailable / 0 not_proxy_confirmed**

`per_core_status`（pass/fail/unsupported）：shadowcore 111/3/2，
sing-box 112/2/2，xray 100/0/16，runner 6/0/0。

5 个 fail（真实观测，未重分类）：
- shadowcore `l0_neg_port`（`port_conflict`）
- shadowcore `l0_neg_config`（`config_invalid`）
- sing-box `l3_halfclose` ×2（`connect_failed`）
- **shadowcore `l3_halfclose`**（`detail=half_close_response_
  received`，SS 节点）——R2 之后第二次失败；在 CPU 受限环境
  下复现，与其"时序敏感"定性一致（R3–R11 八轮连续 pass）。
  已按 fail 原文记录。

sing-box `l5_throughput` 在受限环境下仍全过（48 cells）。

文档已同步：TEST_REPORT.md（Round-12 段 + 中断/CPU 说明）、
LIMITATIONS.md（half-close 更新 + 主机不稳定条目）。
未触碰 ShadowCore-Windows，无 Git 写操作。

(handover to codex now)
