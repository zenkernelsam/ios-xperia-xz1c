# R066 — 四代 key update 与 key-discard 过期拒绝复审

review_id: R066
task_id: QUIC-four-generation-key-discard
reviewed_branch: main
reviewed_head: d497094b8adfd1d560791014b23d561045915274
candidate_head: d497094b8adfd1d560791014b23d561045915274
candidate_fingerprint: c8cd4d2e626f770f3c27c5a1a1adaea392ebf4030aeb9c4e49da0e6a1df5ce07
decision: APPROVED_WITH_LIMITS

已先读 PID 23656 ShadowCore-Continue-in-CLI；PID 26476 ClientBench 未使用。candidate_matches=true。

命令：git_sync pull 0；probe 0；next_action 0；fmt 0；server-flight 1/0 exit 0；wire 26/0/1 exit 0；QUIC 36/0/6 exit 0；exact release 1623/0/191 exit 0；最终 probe 0。

证据：gen0→gen4 双向连续 PN 全解；扣留 gen2 client 包，gen4 上线后真实补投，server 已淘汰 gen2 密钥，包静默丢弃且 PN 不在任何 ACK range。并发更新、held gen1 prev_crypto ACK、dropped gen1 ACK gap 旧臂均保留。三套件×Retry 六例全过。

限制：五代以上、同代 3×PTO 精确 key-discard 边界、跨实现 HP、自然多片 server Initial、Mach-O 与 PacketTunnel 性能等价未验证。
