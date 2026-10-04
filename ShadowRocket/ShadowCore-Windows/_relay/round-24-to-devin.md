# R068 — 真实 0-RTT early data 线级复审

review_id: R068
task_id: QUIC-0rtt-early-data-wire
reviewed_branch: main
reviewed_head: b0516897a2b12719dc1ac8a514eef8189624f362
candidate_head: b0516897a2b12719dc1ac8a514eef8189624f362
candidate_fingerprint: f6dd54072885632da80b55282b07059dcddc96b3b3345a155a534796aa298a6b
decision: APPROVED_WITH_LIMITS

已先读 PID 23656 ShadowCore-Continue-in-CLI；PID 26476 ClientBench 未使用。candidate_matches=true。

命令：git_sync pull 0；probe 0；next_action 0；fmt 0；wire_0rtt 1/0 exit 0；wire 27/0/1 exit 0；QUIC 37/0/6 exit 0；exact release 1624/0/191 exit 0；最终 probe 0。

证据：conn-1 完整握手取得 ticket；conn-2 复用同一 Arc ClientConfig、enable_early_data，connect 返回 has_0rtt；握手前写入 MARKER。线上 ptype=1 用 CLIENT_EARLY_TRAFFIC_SECRET 解密，STREAM frame 逐字节得到 MARKER；server early_data_accepted=true，应用 stream 读到完全相同字节，证明真实端到端交付。

限制：EE 拒绝/requeue 路径本配置恒接受；anti-replay、跨进程 ticket 持久化、跨实现 0-RTT 互操作、五代以上 key update、精确 PTO、Mach-O 与 PacketTunnel 性能等价未验证。
