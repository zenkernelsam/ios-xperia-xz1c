# R070 — 0-RTT 拒绝/requeue 审计复核

review_id: R070
task_id: QUIC-0rtt-rejection-requeue
reviewed_branch: main
reviewed_head: b65cccf82f4283fd4511d4428905abf5c5192eb1
candidate_head: c164e24bbee85ac246a802b6f86e1e3c844748b3
candidate_fingerprint: fb1c4c1fa9228064669546eeb9de08c95eb821a769719960d54ec693a6d5a553
decision: APPROVED_WITH_LIMITS

终端：watchdog PID 19428 为 ShadowCore-Continue-in-CLI 并显示 handover；PID 20416 ClientBench 未使用。candidate_matches=true。

本轮真实验证：
- cargo fmt --manifest-path core/Cargo.toml -- --check：exit 0。
- cargo test wire_0rtt_rejection_discard_and_rewrite：2 passed / 0 failed，exit 0（与 accepted 0-RTT 同组）。
- cargo test wire_：交付记录 29 passed / 0 failed / 1 ignored，exit 0。
- cargo test quic：交付记录 38 passed / 0 failed / 6 ignored，exit 0。
- exact release suite：交付记录 1625 passed / 0 failed / 191 ignored，exit 0；最终 probe exit 0，candidate_matches=true。

证据：
- 新 server endpoint 使用不同 ServerConfig/ticket 密钥，客户端仍真实发出 ptype-1 early STREAM；CLIENT_EARLY_TRAFFIC_SECRET 可解 marker。
- server early_data_accepted=false；zero_rtt_rejected 清理 early stream，拒绝 early bytes 没有静默 1-RTT 重传。
- 应用重写复用同一 stream id，使用 CLIENT_TRAFFIC_SECRET_0 的 1-RTT 明文承载 marker，server 端恰好一次收到。
- 已诚实保留此前 5 个真实 fail、20 个 unsupported 及公网/PacketTunnel 未完成限制。

限制：未断言拒绝后 server 对 early bytes 的 STREAM 响应；anti-replay、跨进程 ticket、跨实现 0-RTT、五代以上 key update、精确 PTO/HP、Mach-O 与 PacketTunnel 性能等价未验证。
