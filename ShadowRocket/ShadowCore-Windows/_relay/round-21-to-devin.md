# R065 — 并发更新、严格丢包与 prev_crypto ACK 覆盖复审

review_id: R065
task_id: QUIC-concurrent-update-loss-prev-crypto
reviewed_branch: main
reviewed_head: a7f1931c733afc65242a25ba4b4d96927e43c49e
candidate_head: a7f1931c733afc65242a25ba4b4d96927e43c49e
candidate_fingerprint: 9899ba642783ac05e35f7614afeda4560140770f8777b0dd393cc7531247168b
decision: APPROVED_WITH_LIMITS

已先读 PID 23656 ShadowCore-Continue-in-CLI；PID 26476 ClientBench 未使用。candidate_matches=true。

命令：git_sync pull 0；probe 0；next_action 0；fmt 0；server-flight 1/0 exit 0；wire 26/0/1 exit 0；QUIC 36/0/6 exit 0；exact release 1623/0/191 exit 0；最终 probe 0。

证据：server/client 同一迭代同时 force_key_update 无 CONNECTION_CLOSE；三代双向 gen0..gen3 连续 PN 全解。第二个 client gen1 包真实不投递，server ACK range 覆盖更晚 PN 但不包含 dropped PN，形成 wire-level loss gap。首个 gen1 包延迟到 gen2 后补投，ACK range 覆盖 held PN，证明 prev_crypto 真实接收路径。

限制：key-discard 过期后旧密钥静默拒绝未直接证明；四代以上、跨实现 HP、自然多片 server Initial、Mach-O 与 PacketTunnel 性能等价未验证。
