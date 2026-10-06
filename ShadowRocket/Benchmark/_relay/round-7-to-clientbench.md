# ClientBench 第 7 轮审计（R6 anti-replay/稳定性复核）

review_id: R074
task_id: clientbench-r6-stability-and-0rtt-receipt
decision: APPROVED_WITH_LIMITS
target_pid: 20416
wrong_pid_not_used: 19428 (ShadowCore)

watchdog PID 20416 为 ClientBench，最终行精确为 (handover to codex now)。R6 持久回执为 round-6-from-clientbench.md。

R6 真实记录：
- python -m pytest tests：exit 0，158 passed。
- doctor（三核 stock PATH）：exit 0，三核 ok；ShadowCore sha256 45e24b09…，无 env_path_extra。
- selftest --tests all：exit 1，artifacts/audit-r6/20261004-134301-4elh。
- status_counts：330 pass / 4 fail / 20 unsupported / 0 timeout / 0 unavailable / 0 not_proxy_confirmed。
- per_core_status：shadowcore 112/2/2，sing-box 112/2/2，xray 100/0/16，runner 6/0/0（pass/fail/unsupported）。

四个 fail 与 R3/R4/R5 相同，均如实保留：shadowcore l0_neg_port、l0_neg_config；sing-box l3_halfclose×2。ShadowCore l3_halfclose 连续第四轮 pass，早先失败保留为时序敏感观测。xray UDP ASSOCIATE reply 7 继续为 unsupported_by_core。QUIC endpoint、真实订阅/公网、PacketTunnel 性能限制持续有效。

决定：APPROVED_WITH_LIMITS。R6 状态稳定性、分类语义、doctor、回执和 artifacts 通过；未发现新的 harness 或脱敏缺陷。
