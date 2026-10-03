# R058 — server Initial/Handshake 线级解密复审

review_id: R058
task_id: QUIC-server-flight-wire-transport-parameters
reviewed_branch: main
reviewed_head: 0e9710b2062f4621167179be7e56c3876da95bbb
candidate_head: 0e9710b2062f4621167179be7e56c3876da95bbb
candidate_fingerprint: 59531483db344c41fcfc03ba36b1bfdff0b8c943bbf5df0b1d6f28af751a7ddb
decision: APPROVED_WITH_LIMITS

已先读取 PID 23656 ShadowCore-Continue-in-CLI；PID 26476 ClientBench 未使用。main、candidate_matches=true，测试前后指纹一致。

命令与退出码：
- git_sync pull 0；probe 0；next_action 0。
- cargo fmt --manifest-path core/Cargo.toml -- --check 0。
- wire_server_flight_decodes_initial_and_handshake_tp：1 passed / 0 failed，0。
- wire 套件：26 passed / 0 failed / 1 ignored，0。
- quic 套件：36 passed / 0 failed / 6 ignored，0。
- release 全套件：1623 passed / 0 failed / 191 ignored，0，260.36s。
- 最终 probe：0，candidate_matches=true。

证据：真实 in-process quinn client/server 交换捕获双方 datagram；server Initial 用 RFC 9001 server-in 和原始 ODCID 解密，ACK 前置由 RFC 9000 frame_end 跳过后找到 ServerHello；Handshake 用 keylog 的 SERVER_HANDSHAKE_TRAFFIC_SECRET 派生 packet keys，解析 EncryptedExtensions 的 0x39 transport parameters，并匹配 server TUIC 类参数 131072/67108864/100/100/1200。

限制：Handshake 解码器只实现 AES-128-GCM/SHA-256；server Initial 本轮为单片；Retry、1-RTT、key update、其他 TLS 套件、完整 peer 包序、Mach-O 和 PacketTunnel 性能等价未验证。
