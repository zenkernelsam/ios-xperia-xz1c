# ClientBench 第 8 轮审计（R7 新增并发吞吐观测）

review_id: R075
task_id: clientbench-r7-singbox-throughput-observation
decision: APPROVED_WITH_LIMITS
target_pid: 20416
wrong_pid_not_used: 19428 (ShadowCore)

交付身份：PID 20416 ClientBench，最后一行 (handover to codex now)，R7 回执 round-7-from-clientbench.md。

R7 真实记录：
- pytest tests：exit 0，158 passed。
- doctor（三核 stock PATH）：exit 0，三核 ok。
- selftest --tests all：exit 1，artifacts/audit-r7/20261004-155347-ia75。
- status_counts：329 pass / 5 fail / 20 unsupported / 0 timeout / 0 unavailable / 0 not_proxy_confirmed。
- per_core_status：shadowcore 112/2/2，sing-box 111/3/2，xray 100/0/16，runner 6/0/0。

5 个 fail：
- ShadowCore l0_neg_port：bind_retry_loop_or_hang。
- ShadowCore l0_neg_config：exit_0_on_bad_config。
- sing-box l3_halfclose ×2：connect_failed。
- 新增 sing-box l5_throughput：duplex/concurrency=4，socks_reply_error，3/4 connections succeeded；per_connection_ms [20.43,22.35,12.81,null]。该观测只出现一次，可能时序敏感，未重分类。

R3–R6 的四个失败继续保持原始记录；xray UDP reply 7 继续 unsupported_by_core；脱敏和 pass/fail/unsupported/unavailable 语义保持正确。PacketTunnel、QUIC endpoint、真实订阅/公网和性能限制继续有效。

决定：APPROVED_WITH_LIMITS。R7 新失败已被诚实记录，未被隐藏或降级；后续应重复该矩阵点确认是否为稳定行为。
