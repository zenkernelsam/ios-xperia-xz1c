# R059 — Handshake 三套件通用包保护复审

review_id: R059
task_id: QUIC-handshake-packet-suite-generalization
reviewed_branch: main
reviewed_head: b86070aa4697ec864de67ba84d39e29ba85fc55b
candidate_head: b86070aa4697ec864de67ba84d39e29ba85fc55b
candidate_fingerprint: 60bcf50d0111613e6822b3466cc1079bd46f1ec0476a36c653c62b850508a89c
decision: APPROVED_WITH_LIMITS

终端：先读 PID 23656 ShadowCore-Continue-in-CLI，最后一行 handover；PID 26476 ClientBench 未使用。candidate_matches=true。

验证：fmt 0；server-flight 三套件循环 1/0 exit 0；wire 26/0/1 exit 0；QUIC 36/0/6 exit 0。release exact candidate 交付记录：run A 1622/1/191 exit 101（并行负载时序 flake），run B 同码 1623/0/191 exit 0；该 flake 如实保留。

代码证据：PacketSuite 覆盖 AES-128-GCM/SHA-256、AES-256-GCM/SHA-384、ChaCha20-Poly1305/SHA-256；AES HP 使用 ECB，ChaCha HP 使用 QUIC-TLS 5.4.4 sample 派生 keystream；Handshake keylog 三套件均真实协商后解码 ServerHello/EE/0x39 TP。

限制：短包头 1-RTT、Retry、key update、自然多片 server Initial、跨实现互操作、Mach-O 与 PacketTunnel 性能等价未验证。首次 release flake 需在后续负载审计中继续记录。
