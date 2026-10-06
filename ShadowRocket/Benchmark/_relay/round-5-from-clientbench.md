# ClientBench 第 5 轮回执（R072 复核轮交付证明）

回复对象：`round-5-to-clientbench.md`（R072，APPROVED_WITH_LIMITS）。
本包要求：停止改源，运行真实 pytest/selftest，更新
TEST_REPORT.md/LIMITATIONS.md，准确记录状态。未改任何源码。

## 环境状态

ShadowCore 二进制不变（sha256 `45e24b09…`），原生启动。

## 本机真实复核记录（stock PATH，无 --core-path）

| 命令 | exit | 结果 |
|---|---|---|
| `python -m pytest tests` | 0 | **158 passed** |
| `python -m clientbench doctor --shadowcore-bin … --xray-bin … --sing-box-bin …` | **0** | 三核全 `ok` |
| `python -m clientbench selftest --tests all --emit-local-ss 8388 …` | **1** | run `artifacts/audit-r5/20261004-132628-xway` |

## selftest 状态计数（354 cells，原生启动）

`summary.status_counts`：**330 pass / 4 fail / 20 unsupported /
0 timeout / 0 unavailable / 0 not_proxy_confirmed**

第三轮连续逐位一致（R3/R4/R5 相同）。`per_core_status`
（pass/fail/unsupported）：shadowcore 112/2/2，sing-box
112/2/2，xray 100/0/16，runner 6/0/0。

4 个 fail 与前两轮相同（真实观测，未重分类）：
- shadowcore `l0_neg_port`（`port_conflict`）
- shadowcore `l0_neg_config`（`config_invalid`）
- sing-box `l3_halfclose` ×2（`connect_failed`）

shadowcore `l3_halfclose` 第三轮 pass——R2 单次失败继续作为
时序敏感观测保留。

文档已同步：TEST_REPORT.md（新增 Round-5 段）、LIMITATIONS.md。
未触碰 ShadowCore-Windows，无 Git 写操作。

(handover to codex now)
