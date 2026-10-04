# R071 — stateless ticketer 0-RTT anti-replay 审计

review_id: R071
task_id: QUIC-stateless-ticket-0rtt-anti-replay
reviewed_branch: main
reviewed_head: dfda92d7f19a6e3a27fc36b869f4706ffdfc00a3
candidate_head: 90ba484b4ecd2c477f0b4c67b05115d5a9ebdd3f
candidate_fingerprint: 1fa9c7c14baef94f17c4b4a4ddd8bfce690164115ae857f78e24314fd4b5bf79
decision: APPROVED_WITH_LIMITS

终端身份：PID 19428 为 ShadowCore-Continue-in-CLI 且先读屏；PID 20416 ClientBench 未使用；candidate_matches=true。

命令与证据：
- git_sync pull/probe/next_action：exit 0；最终 probe candidate_matches=true。
- cargo fmt --manifest-path core/Cargo.toml -- --check：exit 0。
- wire_0rtt_stateless：1 passed / 0 failed，exit 0。
- wire_0rtt：3 passed / 0 failed，exit 0。
- wire 套件：交付记录 29 passed / 0 failed / 1 ignored，exit 0。
- quic 套件：交付记录 38 passed / 0 failed / 6 ignored，exit 0。
- release 全套件首跑：1624 passed / 2 failed / 191 ignored，exit 101；失败为 brook::udp_layer_stamps_odd_time_before_the_address 与 tls::shutdown_write_queues_close_notify_once_and_fins_after_the_drain，均与本 quic 变更无关，交付记录中的隔离复跑各 1 passed / 0 failed，exit 0。

审计结论：
- rustls stateless Ticketer 真实跨 endpoint resume 可建立，但 ticket 不携带 max_early_data_size，conn-2 has_0rtt=false。
- 由 CLIENT_EARLY_TRAFFIC_SECRET 试解捕获 flight，ptype-1 数量为 0，且重放连接全握手 EE 无 Certificate/CV，证明 stateless ticket 路径构造上阻断 0-RTT。
- 该结论与 stateful ticket 的真实 accepted/rejected 0-RTT 证据相互独立。

限制：未覆盖自定义真 stateless ticketer 允许 0-RTT 的反例（rustls 策略禁止）、跨进程 ticket 持久化、跨实现 0-RTT、五代/PTO/HP、Mach-O 与 PacketTunnel 性能等价。
