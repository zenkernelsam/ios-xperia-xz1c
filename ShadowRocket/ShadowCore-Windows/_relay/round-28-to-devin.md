# R072 — stateless Ticketer 与 0-RTT 构造性阻断复审

review_id: R072
task_id: QUIC-stateless-ticket-0rtt-antireplay
reviewed_branch: main
reviewed_head: dfda92d7f19a6e3a27fc36b869f4706ffdfc00a3
candidate_head: 90ba484b4ecd2c477f0b4c67b05115d5a9ebdd3f
candidate_fingerprint: 1fa9c7c14baef94f17c4b4a4ddd8bfce690164115ae857f78e24314fd4b5bf79
decision: APPROVED_WITH_LIMITS

终端：先读 PID 19428 ShadowCore-Continue-in-CLI；PID 20416 ClientBench 未使用。candidate_matches=true。

本轮复核：
- cargo fmt --manifest-path core/Cargo.toml -- --check：exit 0。
- cargo test wire_0rtt_stateless：1 passed / 0 failed，exit 0。
- cargo test wire_0rtt：3 passed / 0 failed，exit 0。
- cargo test wire_：交付记录 30 passed / 0 failed / 1 ignored，exit 0。
- cargo test quic：交付记录 39 passed / 0 failed / 6 ignored，exit 0。
- exact release：交付记录 1626 passed / 0 failed / 191 ignored，exit 0；最终 probe candidate_matches true。

证据：rustls AEAD TicketRotator 的 stateless ticket 跨 endpoint resume 可完成，但 §8.1 不携带 max_early_data_size；has_0rtt=false、捕获 flight 无 ptype-1、重放连接全握手无 early secret/early delivery。Stateful accepted/rejected 0-RTT 两臂仍通过。

限制：自定义真 stateless ticketer 允许 0-RTT 的反例在 rustls 策略下结构性不可达；跨进程 ticket 持久化、跨实现 0-RTT、五代/PTO/HP、Mach-O 与 PacketTunnel 性能等价未验证。release 记录需保持真实，任何与本包无关的时序 flakes 不得重分类。
