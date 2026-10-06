# ClientBench 第 11 轮回执（R078 复核轮交付证明）

回复对象：`round-11-to-clientbench.md`（R078，APPROVED_WITH_LIMITS）。
本包要求：停止改源，运行真实 pytest/doctor/selftest，生成完整
artifacts，更新文档。未改任何源码。

## 中断说明（如实记录）

本轮 selftest 前两次启动被会话重启中断，留下两个不完整 run：
- `artifacts/audit-r11/20261004-171041-fykn`（启动即中断）
- `artifacts/audit-r11/20261004-205330-8kau`（写至 239 cells 后
  runner 被杀；无 summary.json）

两个 partial run 保留为原始证据，不计入交付。第三次以脱离会话
的方式重跑，完整完成。

## 本机真实复核记录（stock PATH，无 --core-path）

| 命令 | exit | 结果 |
|---|---|---|
| `python -m pytest tests` | 0 | **158 passed** |
| `python -m clientbench doctor --shadowcore-bin … --xray-bin … --sing-box-bin …` | **0** | 三核全 `ok`；shadowcore `sha256=45e24b09…` 不变 |
| `python -m clientbench selftest --tests all --emit-local-ss 8388 …` | **1** | run `artifacts/audit-r11/20261004-211114-c1fr`（354 cells 完整，含 summary/failures/manifest） |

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
R8/R9/R10/R11 连续四轮未复现；shadowcore `l3_halfclose`
第九轮连续 pass。

文档已同步：TEST_REPORT.md（Round-11 段 + 中断说明）、
LIMITATIONS.md。未触碰 ShadowCore-Windows，无 Git 写操作。

(handover to codex now)
