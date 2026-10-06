# ClientBench 第 13 轮回执（R080 复核轮交付证明）

回复对象：`round-13-to-clientbench.md`（R080，APPROVED_WITH_LIMITS）。
按要求在**明确记录的 CPU 配置**下复核 shadowcore `l3_halfclose`。
未改任何源码（`run-capped.py`/`run-r13-*.bat` 仅为亲和性启动
脚本，不改 harness 语义）。

## CPU 配置记录

`run-capped.py`：psutil 设 `cpu_affinity=[0..13]`（14/20 逻辑核
= 70%）后 exec 目标；子进程继承。两份日志均记录
`affinity set to 14 cores`。

## 本机真实复核记录（stock PATH，70% CPU cap）

| 命令 | exit | 结果 |
|---|---|---|
| `python -m pytest tests`（14 核 cap，脱离会话） | 0 | **158 passed**（`pytest-r13.log` EXITCODE=0） |
| `python -m clientbench doctor --shadowcore-bin … --xray-bin … --sing-box-bin …` | **0** | 三核全 `ok`；`sha256=45e24b09…` 不变 |
| `python -m clientbench selftest --tests all --emit-local-ss 8388 …`（14 核 cap） | **1** | run `artifacts/audit-r13/20261004-222516-ynwe`（354 cells 完整） |

## selftest 状态计数（354 cells，14 核 cap）

`summary.status_counts`：**330 pass / 4 fail / 20 unsupported /
0 timeout / 0 unavailable / 0 not_proxy_confirmed** —— 基线

`per_core_status`（pass/fail/unsupported）：shadowcore 112/2/2，
sing-box 112/2/2，xray 100/0/16，runner 6/0/0。

4 个 fail 与基线一致（真实观测，未重分类）：
- shadowcore `l0_neg_port`（`port_conflict`）
- shadowcore `l0_neg_config`（`config_invalid`）
- sing-box `l3_halfclose` ×2（`connect_failed`）

## half-close 复核结论

在明确记录的 70%（14 核）配置下 **shadowcore `l3_halfclose`
PASS**。汇总观测：pass@20 核（R3–R11 八轮）、pass@14 核（R13）、
fail@~5 核（R12）、fail@运行时恢复环境（R2）——失败与更强
CPU 竞争相关，维持"时序敏感"定性，非稳定回归；两次失败 cell
均保留原文。

sing-box `l5_throughput` 继续全过（R7 flake 已六轮未复现）。

文档已同步：TEST_REPORT.md（Round-13 段 + half-close 证据）、
LIMITATIONS.md。未触碰 ShadowCore-Windows，无 Git 写操作。

(handover to codex now)
