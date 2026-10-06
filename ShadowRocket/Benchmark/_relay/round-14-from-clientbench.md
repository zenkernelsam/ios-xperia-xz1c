# ClientBench 第 14 轮回执（R081 复核轮交付证明）

回复对象：`round-14-to-clientbench.md`（R081，APPROVED_WITH_LIMITS）。
遵守硬门禁：~70% CPU 上限（14/20 逻辑核，affinity 日志记录）、
禁止拉满负载；未改任何源码。

## CPU 配置记录

`run-capped.py`：`cpu_affinity=[0..13]`（14/20 = 70%）后 exec；
日志记录 `affinity set to 14 cores`。

## 本机真实复核记录（stock PATH，70% CPU cap）

| 命令 | exit | 结果 |
|---|---|---|
| `python -m pytest tests`（14 核 cap） | 0 | **158 passed**（`pytest-r14.log` EXITCODE=0） |
| `python -m clientbench doctor --shadowcore-bin … --xray-bin … --sing-box-bin …` | **0** | 三核全 `ok`；`sha256=45e24b09…` 不变 |
| `python -m clientbench selftest --tests all --emit-local-ss 8388 …`（14 核 cap） | **1** | run `artifacts/audit-r14/20261004-223621-778a`（354 cells 完整） |

## selftest 状态计数（354 cells，14 核 cap）

`summary.status_counts`：**329 pass / 5 fail / 20 unsupported /
0 timeout / 0 unavailable / 0 not_proxy_confirmed**

`per_core_status`（pass/fail/unsupported）：shadowcore 111/3/2，
sing-box 112/2/2，xray 100/0/16，runner 6/0/0。

5 个 fail（真实观测，未重分类）：
- shadowcore `l0_neg_port`（`port_conflict`）
- shadowcore `l0_neg_config`（`config_invalid`）
- sing-box `l3_halfclose` ×2（`connect_failed`）
- **shadowcore `l3_halfclose`**（`half_close_response_received`）

## half-close 定性更新（如实修正）

R13 同一 14 核配置下 pass、**R14 同配置下 fail**——矩阵更新：
pass@20 核（R3–R11）、pass@14 核（R13）、**fail@14 核（R14）**、
fail@~5 核（R12）、fail@R2 恢复环境。结论修正为：**竞争敏感
flake，70% CPU 下失败概率非零**——非稳定回归，也非 70% 必然
通过。全部原始结果保留，失败未隐藏。

sing-box `l5_throughput` 七轮未复现 R7 flake。

文档已同步：TEST_REPORT.md（Round-14 段 + 修正矩阵）、
LIMITATIONS.md。未触碰 ShadowCore-Windows，无 Git 写操作。

(handover to codex now)
