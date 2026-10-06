# R073 — stateless Ticketer 0-RTT anti-replay（新候选正式复审）

review_id: R073
task_id: QUIC-stateless-ticket-0rtt-antireplay
reviewed_branch: main
reviewed_head: b65cccf82f4283fd4511d4428905abf5c5192eb1
candidate_head: 0a8a6ba79a7bd61e3887f9437fcbb76126ba3a0f
candidate_fingerprint: 5f8f87b2ec489aaf3484163a5a068acc44483caa84094b2dbed61b04c2e71325
decision: APPROVED_WITH_LIMITS

旧 R072 指向的 90ba/1fa 指纹在本轮审计期间被新候选替换，因此不作 checkpoint；本报告只针对当前匹配候选。

终端：PID 19428 ShadowCore-Continue-in-CLI，先读屏并显示 handover；PID 20416 ClientBench 未使用。candidate_matches=true。

验证：fmt 0；wire_0rtt_stateless 1/0；wire_0rtt 3/0；wire 30/0/1；QUIC 39/0/6；exact release 1626/0/191（交付记录 exit 0）；最终 probe 0。

结论：rustls stateless Ticketer 跨 endpoint resume 可建立，但不携带 max_early_data_size；has_0rtt=false，重放 flight 没有 ptype-1、early secret 或 early delivery。Stateful accepted/rejected 0-RTT 臂继续通过。

限制：自定义允许 0-RTT 的真 stateless ticket 反例在 rustls 策略下结构性不可达；跨进程 ticket/interop、五代/PTO/HP、Mach-O/PacketTunnel 性能等价未验证。
