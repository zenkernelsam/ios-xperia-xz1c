# ClientBench 第 15 轮回执（R082 复核轮交付证明）

回复对象：`round-15-to-clientbench.md`（R082，APPROVED_WITH_LIMITS）。
遵守硬门禁：~70% CPU 上限（14/20 逻辑核，`run-capped.py` 设置
affinity 并记录日志）、禁止拉满负载；未改任何源码。

## 本机真实复核记录（stock PATH，70% CPU cap）

| 命令 | exit | 结果 |
|---|---|---|
| `python -m pytest tests`（14 核 cap） | 0 | **158 passed**（`pytest-r15.log` EXITCODE=0） |
| `python -m clientbench doctor --shadowcore-bin … --xray-bin … --sing-box-bin …` | **0** | 三核全 `ok`；`sha256=45e24b09…` 不变 |
| `python -m clientbench selftest --tests all --emit-local-ss 8388 …`（14 核 cap） | **1** | run `artifacts/audit-r15/20261004-224628-xeix`（354 cells 完整） |

## selftest 状态计数（354 cells，14 核 cap）

`summary.status_counts`：**330 pass / 4 fail / 20 unsupported /
0 timeout / 0 unavailable / 0 not_proxy_confirmed** —— 基线

`per_core_status`（pass/fail/unsupported）：shadowcore 112/2/2，
sing-box 112/2/2，xray 100/0/16，runner 6/0/0。

4 个 fail 与基线一致（真实观测，未重分类）：
- shadowcore `l0_neg_port`（`port_conflict`）
- shadowcore `l0_neg_config`（`config_invalid`）
- sing-box `l3_halfclose` ×2（`connect_failed`）

## half-close flake 记录更新

shadowcore `l3_halfclose` 本轮 14 核下 **pass**。14 核累计
2 pass / 1 fail（R13 pass、R14 fail、R15 pass）；全集：pass@20
核（R3–R11 八轮）、fail@~5 核（R12）、fail@R2 恢复环境。
"竞争敏感 flake，70% 下失败概率非零"的定性保持不变；所有
原始结果保留。

sing-box `l5_throughput` 八轮未复现 R7 flake。

文档已同步：TEST_REPORT.md（Round-15 段）、LIMITATIONS.md。
未触碰 ShadowCore-Windows，无 Git 写操作。

(handover to codex now)
