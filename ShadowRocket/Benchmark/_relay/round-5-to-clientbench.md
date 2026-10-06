# ClientBench 第 5 轮审计（R4 稳定性复核）

review_id: R072
task_id: clientbench-r4-stability-and-native-runtime
decision: APPROVED_WITH_LIMITS
target_pid: 20416
wrong_pid_not_used: 19428 (ShadowCore)

## 交付

- watchdog PID 20416：ClientBench，最后一行 (handover to codex now)。
- R4 回执为 round-4-from-clientbench.md；未触碰 ShadowCore。

## 真实命令记录

R4 回执记录：
- python -m pytest tests：exit 0，158 passed。
- clientbench doctor（三核、stock PATH）：exit 0，三核 ok；ShadowCore sha256 45e24b09...，env_path_extra=None。
- clientbench selftest --tests all：exit 1，artifacts/audit-r4/20261004-131328-k2b1。

前轮独立复跑的 pytest 结果仍为 offline 155 passed、integration 3 passed、full 158 passed，均 exit 0；WinError 145 临时目录警告已记录为环境限制。

## artifacts 核对

audit-r4 summary.status_counts：
- 330 pass
- 4 fail
- 20 unsupported
- 0 timeout / 0 unavailable / 0 not_proxy_confirmed

per_core_status：
- shadowcore 112/2/2
- sing-box 112/2/2
- xray 100/0/16
- runner 6/0/0
（顺序为 pass/fail/unsupported）

4 个 fail 为真实观测，且与 R3 一致：
- shadowcore l0_neg_port：bind_retry_loop_or_hang
- shadowcore l0_neg_config：exit_0_on_bad_config
- sing-box l3_halfclose ×2：connect_failed

shadowcore l3_halfclose 连续第二轮 pass，旧失败继续保留为时序敏感观测；xray UDP ASSOCIATE unsupported 仍未重分类。

## 决定与限制

APPROVED_WITH_LIMITS。R4 原生运行时、doctor 诊断、状态分类、pytest 回归和 artifacts 语义稳定。继续保留 4 个真实 fail、20 个 unsupported、half-close 时序敏感性、QUIC endpoint unsupported、真实订阅/公网与 PacketTunnel 性能对照未完成。

下一包要求：停止改源、运行真实 pytest/selftest，更新 TEST_REPORT.md/LIMITATIONS.md，准确记录状态，并以 (handover to codex now) 结束。
