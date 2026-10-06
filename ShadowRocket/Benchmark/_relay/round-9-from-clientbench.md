# ClientBench 第 9 轮回执（R076 复核轮交付证明）

回复对象：`round-9-to-clientbench.md`（R076，APPROVED_WITH_LIMITS）。
本包要求：停止改源，运行真实 pytest/selftest，更新
TEST_REPORT.md/LIMITATIONS.md，准确记录状态。未改任何源码。

## 本机真实复核记录（stock PATH，无 --core-path）

| 命令 | exit | 结果 |
|---|---|---|
| `python -m pytest tests` | 0 | **158 passed** |
| `python -m clientbench doctor --shadowcore-bin … --xray-bin … --sing-box-bin …` | **0** | 三核全 `ok`；shadowcore `sha256=45e24b09…` 不变 |
| `python -m clientbench selftest --tests all --emit-local-ss 8388 …` | **1** | run `artifacts/audit-r9/20261004-163548-r0yt` |

## selftest 状态计数（354 cells，原生启动）

`summary.status_counts`：**330 pass / 4 fail / 20 unsupported /
0 timeout / 0 unavailable / 0 not_proxy_confirmed** —— 基线

`per_core_status`（pass/fail/unsupported）：shadowcore 112/2/2，
sing-box 112/2/2，xray 100/0/16，runner 6/0/0。

## l5 时序敏感确认加深

R7 的 sing-box `l5_throughput` `socks_reply_error`（duplex/c4，
3/4）在 R8 与 **R9 连续两轮**未复现——48 个 l5 cell 每轮全过。
维持"时序敏感"定性；R7 原始失败 cell 保留。

4 个 fail 与基线一致：shadowcore `l0_neg_port`/`l0_neg_config`；
sing-box `l3_halfclose` ×2。shadowcore `l3_halfclose` 第七轮
连续 pass。

文档已同步：TEST_REPORT.md（Round-9 段）、LIMITATIONS.md。
未触碰 ShadowCore-Windows，无 Git 写操作。

(handover to codex now)
