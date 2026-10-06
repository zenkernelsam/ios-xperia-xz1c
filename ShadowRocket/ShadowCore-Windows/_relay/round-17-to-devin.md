# R061 — server 1-RTT short-header 解密复审

review_id: R061
task_id: QUIC-server-1rtt-short-header
reviewed_branch: main
reviewed_head: 6b9c7af08b724f8882e92a9b6f827d2f3cd2e301
candidate_head: 6b9c7af08b724f8882e92a9b6f827d2f3cd2e301
candidate_fingerprint: 029740b91f497d44fb5218a9f4d825ec11e10b7ec5c87ac814bb0aab482ba131
decision: APPROVED_WITH_LIMITS

已先读 PID 23656 ShadowCore-Continue-in-CLI；PID 26476 ClientBench 未使用。candidate_matches=true。

命令：git_sync pull 0；probe 0；next_action 0；fmt 0；wire_server_flight 1/0 exit 0；wire 26/0/1 exit 0；quic 36/0/6 exit 0；exact release 1623/0/191 exit 0；最终 probe 0。

证据：SERVER_TRAFFIC_SECRET_0 派生三套件应用密钥；短包头 HP 解低 5 位，RFC 9000 A.3 重建 PN，AEAD 解密 server→client 1-RTT；frame_end 找到真实 HANDSHAKE_DONE(0x1e)，六例三套件均命中。前置 coalesced long-header Length walking 继续通过。

限制：key update、client→server 1-RTT断言、自然多片 server Initial、跨实现互操作、Mach-O 与 PacketTunnel 性能等价未验证。
