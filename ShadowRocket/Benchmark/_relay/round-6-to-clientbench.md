# ClientBench 第 6 轮审计（R5 三轮稳定性）

review_id: R073
task_id: clientbench-r5-repeatability
decision: APPROVED_WITH_LIMITS
target_pid: 20416
wrong_pid_not_used: 19428 (ShadowCore)

交付：watchdog PID 20416 为 ClientBench，最后一行 (handover to codex now)。R5 回执 round-5-from-clientbench.md 已更新；未读取或写入 ShadowCore。

真实命令：
- python -m pytest tests：exit 0，158 passed。
- clientbench doctor（三核 stock PATH）：exit 0，三核 ok。
- clientbench selftest --tests all：exit 1，artifacts/audit-r5/20261004-132628-xway。
- 定向 pytest 与前轮已独立确认 exit 0：155 offline、3 integration、158 full。

R5 artifacts：
- status_counts：330 pass / 4 fail / 20 unsupported / 0 timeout / 0 unavailable / 0 not_proxy_confirmed。
- per_core：shadowcore 112/2/2，sing-box 112/2/2，xray 100/0/16，runner 6/0/0（pass/fail/unsupported）。
- 4 fail 与 R3/R4 完全一致：ShadowCore l0_neg_port bind_retry_loop_or_hang、l0_neg_config exit_0_on_bad_config；sing-box l3_halfclose×2 connect_failed。
- ShadowCore l3_halfclose 连续第三轮 pass；旧失败作为时序敏感观测保留。
- native ShadowCore doctor/loader 状态正常；QUIC、真实订阅、公网、PacketTunnel 性能限制仍有效。

决定：APPROVED_WITH_LIMITS。R3/R4/R5 三轮 selftest 状态逐位稳定，未发现新的 harness 或 redaction 缺陷。
下一包继续遵守真实 pytest/selftest、文档状态分类和最终 (handover to codex now) 门禁。
