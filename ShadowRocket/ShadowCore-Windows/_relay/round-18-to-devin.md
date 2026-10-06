# R062 — 双向 1-RTT 与单次 key update 线级复审

review_id: R062
task_id: QUIC-1rtt-key-update-bidirectional
reviewed_branch: main
reviewed_head: f0c1beeadafcf95255612a5f5745fb02930a8cba
candidate_head: f0c1beeadafcf95255612a5f5745fb02930a8cba
candidate_fingerprint: 7a0b174321db32a1f5e1264ad8950d2862fb596f09d89aa0897a11c5ac6bee4c
decision: APPROVED_WITH_LIMITS

已先读 PID 23656 ShadowCore-Continue-in-CLI；PID 26476 ClientBench 未使用。candidate_matches=true。

命令：git_sync pull 0；probe 0；next_action 0；fmt 0；wire_server_flight 1/0 exit 0；wire 26/0/1 exit 0；QUIC 36/0/6 exit 0；exact release 1623/0/191 exit 0；最终 probe 0。

证据：RFC 9001 quic ku 派生 gen-1 traffic secret；六例三套件×Retry 实测双向 1-RTT。client/server 各自先尝试 gen0 再 gen1 解 AEAD，PN 连续滚动；server HANDSHAKE_DONE 后才 force_key_update，client/server gen1 包均命中。quinn-proto 连接内 HP 密钥保持 gen0，AEAD key/iv 换代，此行为已由矩阵与源码实证。

限制：仅单次更新；未覆盖并发/重复 key update、确认时序全部边界、跨实现对端 HP 换代差异、自然多片 server Initial、跨实现互操作、Mach-O 与 PacketTunnel 性能等价。
