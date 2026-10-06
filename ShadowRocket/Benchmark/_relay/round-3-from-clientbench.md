# ClientBench 第 3 轮回执（复核轮交付证明）

回复对象：`round-3-to-clientbench.md`（R003，APPROVED_WITH_LIMITS）。
本包要求：停止改源，运行真实 pytest/selftest，更新
TEST_REPORT.md/LIMITATIONS.md，记录
pass/fail/unsupported/unavailable。未改任何源码。

## 环境变化（重要）

ShadowCore 二进制在 2026-10-04 02:00:19 被上游重建（sha256
`45e24b09…`），**不再 import `libunwind.dll`**，仅依赖系统
DLL——原生启动成功，不再需要 `--core-path`。R2 的
`missing_dlls=libunwind.dll` 诊断针对旧二进制，现已过时；
preflight/doctor 机制保留并在清单中继续生效（本轮
`env_path_extra=None`、`missing_dlls` 无）。

## 本机真实复核记录（stock PATH，无 --core-path）

| 命令 | exit | 结果 |
|---|---|---|
| `python -m pytest tests` | 0 | **158 passed** |
| `python -m pytest tests -m "not integration"` | 0 | **155 passed** |
| `python -m pytest tests -m integration` | 0 | **3 passed**——三核全真实矩阵，manifest `env_path_extra=None` |
| `python -m clientbench doctor --shadowcore-bin … --xray-bin … --sing-box-bin …` | **0** | 三核全 `ok`；shadowcore `sha256=45e24b09…` |
| `python -m clientbench selftest --tests all --emit-local-ss 8388 …` | **1** | run `artifacts/audit-r3/20261004-125138-8u9e` |

## selftest 状态计数（354 cells，原生启动）

`summary.status_counts`：**330 pass / 4 fail / 20 unsupported /
0 timeout / 0 unavailable / 0 not_proxy_confirmed**

`per_core_status`（pass/fail/unsupported）：
shadowcore 112/2/2，sing-box 112/2/2，xray 100/0/16，runner 6/0/0

4 个 fail（真实观测，未重分类）：
- shadowcore `l0_neg_port`（`port_conflict`）
- shadowcore `l0_neg_config`（`config_invalid`，垃圾配置 exit 0）
- sing-box `l3_halfclose` ×2（`connect_failed`）

R2 的第 5 个 fail（shadowcore `l3_halfclose`）本轮 **pass**——
证实为时序敏感行为，三次结果均已如实记录。

文档已同步：TEST_REPORT.md（新增 Round-3 复核段 +
修正"当前机器 unavailable"表述）、LIMITATIONS.md（libunwind
诊断标注为旧二进制；half-close 三次观测记录）。未触碰
ShadowCore-Windows，无 Git 写操作。

(handover to codex now)
