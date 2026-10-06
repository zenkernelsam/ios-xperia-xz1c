# R067 — server Handshake CRYPTO 自然多包分片复审

review_id: R067
task_id: QUIC-server-handshake-natural-fragmentation
reviewed_branch: main
reviewed_head: 60260c51eee2d6b385ad65dc8ed78fc9235e8a21
candidate_head: 60260c51eee2d6b385ad65dc8ed78fc9235e8a21
candidate_fingerprint: 73435ebf7befc734c4d6a8ae457d75e814e11db3d6c3a85d46c18e37a8ebeed6
decision: APPROVED_WITH_LIMITS

已先读 PID 23656 ShadowCore-Continue-in-CLI；PID 26476 ClientBench 未使用。candidate_matches=true。

命令：git_sync pull 0；probe 0；next_action 0；fmt 0；server-flight 1/0 exit 0；wire 26/0/1 exit 0；QUIC 36/0/6 exit 0；exact release 1623/0/191 exit 0；最终 probe 0。

证据：server 证书链改为 leaf+CA×8，使 Handshake CRYPTO 流 >1100B；真实 quinn wire 上跨多个 Handshake 包/datagram，hfrags 存在 offset>0 续片，reassemble 后 EncryptedExtensions 0x39 server TP 成功解析。server Initial 的 ServerHello 约 200B，结构上不自然分片，该限制如实保留。既有 gen0..gen4、并发、丢包、过期拒绝臂全部保留。

限制：server Initial 空间分片结构性不可达；≥5 代、同代 prev 3×PTO 精确边界、跨实现 HP、Mach-O 与 PacketTunnel 性能等价未验证。
