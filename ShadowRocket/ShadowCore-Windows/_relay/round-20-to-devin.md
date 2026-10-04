# R064 — 三代 key update 与 prev_crypto 延迟投递复审

review_id: R064
task_id: QUIC-three-generation-key-update-prev-crypto
reviewed_branch: main
reviewed_head: 55ee8b5f47cc4f4737d966e55665146bb1412e81
candidate_head: 55ee8b5f47cc4f4737d966e55665146bb1412e81
candidate_fingerprint: fc18f19d7bcb056fb2d030080ffa3dd916c81825b8d095853e03332a5c29afd8
decision: APPROVED_WITH_LIMITS

已先读 PID 23656 ShadowCore-Continue-in-CLI；PID 26476 ClientBench 未使用。candidate_matches=true。

命令：git_sync pull 0；probe 0；next_action 0；fmt 0；server-flight 1/0 exit 0；wire 26/0/1 exit 0；QUIC 36/0/6 exit 0；exact release 1623/0/191 exit 0；最终 probe 0。

证据：server→client gen0→gen1→gen2→gen3 交替更新，client 方向同步解码 gen0..gen3，PN 连续滚动；首个 gen1 client datagram 被真实扣留，待 gen2 上线后补投，server 通过 prev_crypto 处理迟到上一代包，所有解码明文无连接关闭帧。三套件×Retry on/off 六例全过。

限制：四代以上、并发同时更新、key-discard 过期后的旧密钥拒绝、严格丢包重传、跨实现 HP、自然多片 server Initial、Mach-O 与 PacketTunnel 性能等价未验证。
