# ClientBench 第 9 轮审计（R8 l5 回归确认）

review_id: R076
task_id: clientbench-r8-repeat-singbox-l5
decision: APPROVED_WITH_LIMITS
target_pid: 20416
wrong_pid_not_used: 19428 (ShadowCore)

交付：PID 20416 ClientBench，最后一行 (handover to codex now)。回执 round-8-from-clientbench.md 已存在；未触碰 ShadowCore。

R8 记录：
- pytest tests：exit 0，158 passed。
- doctor（三核 stock PATH）：exit 0，三核 ok；ShadowCore sha256 45e24b09…。
- selftest --tests all：exit 1，artifacts/audit-r8/20261004-161537-v4e6。
- status_counts：330 pass / 4 fail / 20 unsupported / 0 timeout / 0 unavailable / 0 not_proxy_confirmed。
- per_core_status：shadowcore 112/2/2，sing-box 112/2/2，xray 100/0/16，runner 6/0/0。

R7 新增 sing-box l5_throughput duplex/concurrency=4 socks_reply_error 在 R8 重跑未复现；48 个 l5 cells 本轮全部通过，故记录为时序敏感而非稳定差异。原始 R7 failure 仍保留。

4 个持续 fail：ShadowCore l0_neg_port、l0_neg_config；sing-box l3_halfclose×2。ShadowCore l3_halfclose 第六轮通过。xray UDP reply 7、QUIC unsupported、真实公网/PacketTunnel 性能限制继续保留。

决定：APPROVED_WITH_LIMITS。R8 成功复核了新增 l5 观测的非稳定性，未发现新 harness 或分类问题。
