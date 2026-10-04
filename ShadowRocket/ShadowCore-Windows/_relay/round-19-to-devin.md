# R063 — 双向两代 key update 链复审

review_id: R063
task_id: QUIC-two-generation-key-update-chain
reviewed_branch: main
reviewed_head: baa22527d20edb221c6acb4f2a3e27068ebcd9c2
candidate_head: baa22527d20edb221c6acb4f2a3e27068ebcd9c2
candidate_fingerprint: ee796f93d3c01b8ce59421c2e8994dd698b627fe92a8213f4715995b12cf745f
decision: APPROVED_WITH_LIMITS

已先读 PID 23656 ShadowCore-Continue-in-CLI；PID 26476 ClientBench 未使用。candidate_matches=true。

命令：git_sync pull 0；probe 0；next_action 0；fmt 0；wire_server_flight 1/0 exit 0；wire 26/0/1 exit 0；QUIC 36/0/6 exit 0；exact release 1623/0/191 exit 0；最终 probe 0。

证据：quinn-proto server 先发 key update，client incoming_key_update 进入 gen1；client 再 force_key_update 进入 gen2。双方 decode_1rtt 各尝试 gen0/gen1/gen2，AEAD tag 仲裁代际，单一 PN expected 连续；三套件×Retry on/off 六例均 gen0/gen1/gen2 命中。PacketKeys 保持 quinn-proto 实证的 gen0 HP，仅 AEAD key/iv 按 quic ku 滚动。

限制：仅两代链；未覆盖第三代、并发更新、丢包下 prev_crypto 竞态、key-discard 后旧密钥拒绝、跨实现 HP 语义、自然多片 server Initial、Mach-O 与 PacketTunnel 性能等价。
