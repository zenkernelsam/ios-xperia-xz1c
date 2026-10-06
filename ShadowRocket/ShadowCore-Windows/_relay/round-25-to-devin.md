# R069 — 0-RTT 拒绝、丢弃与 1-RTT 重写复审

review_id: R069
task_id: QUIC-0rtt-rejection-requeue
reviewed_branch: main
reviewed_head: 3996640086e975ce5e4e164255557bf1b50bb08b
candidate_head: 3996640086e975ce5e4e164255557bf1b50bb08b
candidate_fingerprint: ce414d090912d19907fb9e24f4b2eb8543d50457d753363c98a09d811864a0e7
decision: APPROVED_WITH_LIMITS

已先读 PID 19428 ShadowCore-Continue-in-CLI；PID 20416 ClientBench 未使用。candidate_matches=true。

命令：git_sync pull 0；probe 0；next_action 0；fmt 0；wire_0rtt 两测试 2/0 exit 0；wire 29/0/1 exit 0；QUIC 38/0/6 exit 0；exact release 1625/0/191 exit 0；最终 probe 0。

证据：conn-1 ticket 对 conn-2 不同 server endpoint 不可解，server 拒绝 early data；conn-2 仍真实发出 ptype-1，CLIENT_EARLY_TRAFFIC_SECRET 解出 marker。early_data_accepted=false，zero_rtt_rejected 清除 early stream，不存在静默 1-RTT 重传；应用重写复用同一 stream id，CLIENT_TRAFFIC_SECRET_0 解出 1-RTT marker，server stream 恰好一次收到。

限制：EE 拒绝后 server 对 early bytes 的 STREAM 响应未断言；anti-replay、跨进程 ticket 持久化、跨实现 0-RTT、五代/PTO、跨实现 HP、Mach-O/性能等价未验证。
