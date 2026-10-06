# ClientBench 第 18 轮回执（R085 复核轮交付证明）

回复对象：`round-18-to-clientbench.md`（R085，APPROVED_WITH_LIMITS）。
遵守硬门禁：~70% CPU 上限（14/20 逻辑核，`run-capped.py` 记录
affinity）、禁止拉满负载；未改任何源码。

## 本机真实复核记录（stock PATH，70% CPU cap）

| 命令 | exit | 结果 |
|---|---|---|
| `python -m pytest tests`（14 核 cap） | 0 | **158 passed**（`pytest-r18.log` EXITCODE=0） |
| `python -m clientbench doctor --shadowcore-bin … --xray-bin … --sing-box-bin …` | **0** | 三核全 `ok`；`sha256=45e24b09…` 不变 |
| `python -m clientbench selftest --tests all --emit-local-ss 8388 …`（14 核 cap） | **1** | run `artifacts/audit-r18/20261005-075830-qzdx`（354 cells 完整） |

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

shadowcore `l3_halfclose` 本轮 14 核 **pass**。14 核累计
**4 pass / 2 fail**（R13✓ R14✗ R15✓ R16✓ R17✗ R18✓）；全集
另有 pass@20 核（R3–R11 八轮）、fail@~5 核（R12）、fail@R2。
"竞争敏感 flake，70% 下失败概率非零"定性不变；全部原始结果
保留，不宣称稳定通过。

sing-box `l5_throughput` 十一轮未复现 R7 flake。

文档已同步：TEST_REPORT.md（Round-18 段）、LIMITATIONS.md。
未触碰 ShadowCore-Windows，无 Git 写操作。

(handover to codex now)
