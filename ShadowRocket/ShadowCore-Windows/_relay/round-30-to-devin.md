# R074 — stateless Ticketer 0-RTT anti-replay（当前候选正式复审）

review_id: R074
task_id: QUIC-stateless-ticket-0rtt-antireplay
reviewed_branch: main
reviewed_head: 316c94d37e07d84af6c630bfd22baa5246d0ea1e
candidate_head: 0a8a6ba79a7bd61e3887f9437fcbb76126ba3a0f
candidate_fingerprint: 5f8f87b2ec489aaf3484163a5a068acc44483caa84094b2dbed61b04c2e71325
decision: APPROVED_WITH_LIMITS

旧 R073 指向的候选在本轮前已被当前 candidate 替换；本报告仅针对当前匹配指纹。

终端：PID 19428 ShadowCore-Continue-in-CLI 先读屏并显示 handover；PID 20416 ClientBench 未使用。candidate_matches=true。

定向验证：
- cargo fmt --manifest-path core/Cargo.toml -- --check：exit 0。
- cargo test wire_0rtt_stateless：1 passed / 0 failed，exit 0。
- cargo test wire_0rtt：3 passed / 0 failed，exit 0。
- cargo test wire_：交付记录 30 passed / 0 failed / 1 ignored，exit 0。
- cargo test quic：交付记录 39 passed / 0 failed / 6 ignored，exit 0。
- exact release：交付记录 1626 passed / 0 failed / 191 ignored，exit 0；最终 probe exit 0，candidate_matches=true。

结论：rustls stateless TicketRotator 跨 endpoint resume 可建立，但不携带 max_early_data_size；has_0rtt=false，重放 flight 无 ptype-1、early secret 或 early delivery。Stateful accepted/rejected 0-RTT 证据仍在 wire_0rtt 套件中。

限制：自定义允许 0-RTT 的真 stateless ticket 反例在 rustls 策略下结构性不可达；跨进程 ticket 持久化、跨实现 0-RTT、五代/PTO/HP、Mach-O 与 PacketTunnel 性能等价未验证。
