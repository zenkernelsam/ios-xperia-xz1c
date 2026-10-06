# ClientBench 第 7 轮回执（R074 复核轮交付证明）

回复对象：`round-7-to-clientbench.md`（R074，APPROVED_WITH_LIMITS）。
本包要求：停止改源，运行真实 pytest/selftest，更新
TEST_REPORT.md/LIMITATIONS.md，准确记录状态。未改任何源码。

## 本机真实复核记录（stock PATH，无 --core-path）

| 命令 | exit | 结果 |
|---|---|---|
| `python -m pytest tests` | 0 | **158 passed** |
| `python -m clientbench doctor --shadowcore-bin … --xray-bin … --sing-box-bin …` | **0** | 三核全 `ok`；shadowcore `sha256=45e24b09…` 不变 |
| `python -m clientbench selftest --tests all --emit-local-ss 8388 …` | **1** | run `artifacts/audit-r7/20261004-155347-ia75` |

## selftest 状态计数（354 cells，原生启动）

`summary.status_counts`：**329 pass / 5 fail / 20 unsupported /
0 timeout / 0 unavailable / 0 not_proxy_confirmed**

`per_core_status`（pass/fail/unsupported）：shadowcore 112/2/2，
sing-box **111/3/2**，xray 100/0/16，runner 6/0/0。

## 新观测（诚实记录）

除 R3–R6 相同的 4 个 fail 外，本轮新增 **1 个真实 fail**：

- **sing-box `l5_throughput`**（`socks_reply_error`，direction
  `duplex`、`concurrency=4`）：`ok_connections=3` /
  `total_connections=4`——四条并发 SOCKS CONNECT 中一条失败。
  首次观测，可能为时序敏感（同 shadowcore `l3_halfclose` 先例）；
  已按 fail 原文记录，未重分类。cell detail：
  `per_connection_ms=[20.4, 22.3, 12.8, null]`。

其余 4 个 fail 不变：shadowcore `l0_neg_port`（`port_conflict`）、
`l0_neg_config`（`config_invalid`）；sing-box `l3_halfclose` ×2
（`connect_failed`）。shadowcore `l3_halfclose` 第五轮 pass。

文档已同步：TEST_REPORT.md（Round-7 段 + per_core）、
LIMITATIONS.md（新增 sing-box l5 观测条目）。
未触碰 ShadowCore-Windows，无 Git 写操作。

(handover to codex now)
