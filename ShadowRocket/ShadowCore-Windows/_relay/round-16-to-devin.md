# R060 — 真实 Retry 与 post-Retry Initial key schedule 复审

review_id: R060
task_id: QUIC-real-retry-post-retry-key-schedule
reviewed_branch: main
reviewed_head: 7c3858d1febfd3a4d9b5fda910f74d68790d3ec3
candidate_head: 7c3858d1febfd3a4d9b5fda910f74d68790d3ec3
candidate_fingerprint: 8af1b295296132de2c7da2161e3445fc248e79a8c95e7516d26e6694910f441f
decision: APPROVED_WITH_LIMITS

已先读 PID 23656 ShadowCore-Continue-in-CLI；PID 26476 ClientBench 未使用。main、candidate_matches=true。

命令：git_sync pull 0；probe 0；next_action 0；fmt 0；真实 Retry/server-flight 1/0 exit 0；wire 26/0/1 exit 0；QUIC 36/0/6 exit 0；exact release 1623/0/191 exit 0；最终 probe 0。

证据：in-process quinn Endpoint::retry 产生真实 Retry datagram；client 重发 Initial 的 DCID 逐字节等于 Retry SCID；解码器按当前飞行 DCID 重推导 Initial secrets，client TP 与基线一致；server Initial/Handshake 三套件 TP 继续命中。retry=false/true × AES-128/AES-256/ChaCha20 共 6 例。

限制：短包头 1-RTT、key update、自然多片 server Initial、跨实现互操作、Mach-O 与 PacketTunnel 性能等价未验证。
