## R085 — Shadowsocks outbound batching repair

review_id: R085
task_id: shadowcore-next-ss-outbound-regression-after-macos-r51
decision: APPROVED_WITH_LIMITS
reviewed_branch: main
reviewed_head: a5f8db975151e15636aee1d0a7a486290b35c74b
candidate_head: a5f8db975151e15636aee1d0a7a486290b35c74b
reviewed_fingerprint: 0eed41be6b4e521e310aeedc4af75fd8e5d48cab31e4cc9ddef82a79dd16fc5d
candidate_fingerprint: 0eed41be6b4e521e310aeedc4af75fd8e5d48cab31e4cc9ddef82a79dd16fc5d
reviewed_state: READY_FOR_REVIEW; fingerprint matched before and after testing

### Evidence

- PID 24372 ShadowCore screen was read first; ClientBench PID 12384 was not used.
- Mac R51 reported scnext Shadowsocks at roughly 1–3 MB/s with EOF/fail rows while VLESS/Trojan were healthy. Windows did not reproduce that Mac collapse in the production-shaped download; the candidate is a bounded batching/record-granularity repair, not proof that the Mac symptom is cured.
- Real commands: corrected gate70 fmt exit 0; focused release SS suite 22 passed / 0 failed / 9 ignored exit 0; independent real-peer 8 MiB sing-box download exit 0, byte-exact and clean EOF at 258.1 MB/s.
- Regression coverage includes whole-buffer write/read, deterministic 8 MiB pipe and poll_pipe byte/EOF counters, and finite-origin sing-box download.

### Decision and limits

The existing 16,383-byte record cap, salt/key direction, nonce order, short-write queue, and EOF ordering remain unchanged. Approve with limits. Rerun the Mac R51 harness before claiming the original Mac low-throughput/EOF symptom is fixed. PacketTunnel runtime and performance equivalence remain unverified. All future compile/test work uses the 70% affinity gate.

## R054 — QUIC Initial 线级 transport-parameter 解码闭合，批准但保留边界

review_id: R054
task_id: QUIC-wire-transport-parameter-capture
decision: APPROVED_WITH_LIMITS
reviewed_branch: main
reviewed_head: 2c5658c78fd38a8bb84428b41b983658fecc30c7
candidate_head: 2c5658c78fd38a8bb84428b41b983658fecc30c7
reviewed_fingerprint: e59f0401d58e5a9179e8974452521023462808c9c91c44b78c39577489aeabf1
candidate_fingerprint: e59f0401d58e5a9179e8974452521023462808c9c91c44b78c39577489aeabf1
reviewed_state: READY_FOR_REVIEW; fingerprint matched before and after testing

### Evidence

- DevinWatchdog PID `23656` was read first and showed the ShadowCore R054 handover. ClientBench PID `26476` was not used.
- The new `quic::tests::wire_transport_params_are_the_session_classs` captures the client Initial from a loopback UDP socket, derives RFC 9001 Initial keys, removes header protection, decrypts AES-128-GCM payload, extracts TLS CRYPTO/ClientHello and parses QUIC transport parameters with quinn's server-side parser. It asserts the four classes against IDA constants.
- Reported command: `cargo test wire_transport_params` → 1 passed, exit 0; `cargo test quic` → 32 passed, 6 ignored, exit 0. Current exact candidate full suite rerun: `cargo test --release --bin shadowcore -- --test-threads=1` → 1619 passed, 0 failed, 191 ignored, exit 0. Targeted format check from the candidate path passed before this review cycle.
- IDA/raw anchors `0x10019c038`, `0x1000958bc`, `0x10003cfe8`, `0x1001cacf4`, `0x100055468`, `0x1001c4d20` are present in the read-only corpus.

### Decision and limits

The wire-level TP claims are materially stronger than the previous Debug-only assertions: Hysteria, H3/DoQ/XHTTP3, QuicSocket, and TUIC values are decoded from an actual encrypted Initial. The test is bounded to a single Initial carrying the ClientHello/TP extension; it does not prove multi-packet CRYPTO reassembly or every server/peer behavior. Quinn residual differences (`active_connection_id_limit`, min_ack_delay extension, grease/write-order behavior) remain documented. PacketTunnel Mach-O execution and whole-project performance equivalence remain unverified.

### Next action

Keep this fidelity package approved with limits. Continue with the next measured optimization or unresolved release/protocol package under the strict READY_FOR_REVIEW handshake.


## R055 — QUIC Initial CRYPTO 重组有界审计

review_id: R055
task_id: QUIC-wire-transport-parameter-multi-packet-reassembly
reviewed_branch: main
reviewed_head: c2a1333eecfa3d686de46368967879c42027b257
candidate_head: c2a1333eecfa3d686de46368967879c42027b257
reviewed_fingerprint: db479c80d1c59950cf8e10c560ecd7f33c50adac13a8deacf74319032332aae8
candidate_fingerprint: db479c80d1c59950cf8e10c560ecd7f33c50adac13a8deacf74319032332aae8
decision: CHANGES_REQUESTED

证据：项目工具链 fmt exit 0；重组测试 1/0 exit 0；wire TP 1/0 exit 0；QUIC 33/0/6 exit 0；exact-candidate release full suite 1620/0/191 exit 0。PID 23656 正确且先读屏，PID 26476 未使用。

R055-F01（P1）：core/src/quic.rs:1812-1819 对 Handshake 按 Length 跳过，却把 0-RTT 与 Retry 一并 _ => break。0-RTT 长包头也有 Length，0-RTT→Initial coalescing 会漏掉后续 Initial。必须按 Length 跳过 0-RTT，保留 Retry 终止，并新增合成 coalesced 回归与截断输入不 panic 测试。

当前候选不批准。R054 已批准的线级 TP/四类 IDA 常量证据保持有效，但多包包排序覆盖仍未闭合；quinn 残余 TP、Mach-O 和 PacketTunnel 性能等价限制继续保留。

## R056 — QUIC 0-RTT coalescing 修复复审

review_id: R056
task_id: QUIC-wire-transport-parameter-multi-packet-reassembly
reviewed_branch: main
reviewed_head: 013b88e866f869c5ce45c9e4680a857603275482
candidate_head: 013b88e866f869c5ce45c9e4680a857603275482
reviewed_fingerprint: 38e6aee338afbfeae862971dcc7d97a9b1de91aaaada6efe293ba6f8649e9a75
candidate_fingerprint: 38e6aee338afbfeae862971dcc7d97a9b1de91aaaada6efe293ba6f8649e9a75
decision: APPROVED_WITH_LIMITS

R055-F01 已关闭：ptype 1|2 按 Length 跳过，Retry/VN 终止；新回归覆盖 0-RTT 前置/后置 coalescing、截断和越界 Length。证据：fmt 0；wire 新测试 1/0；wire 套件 24/0/1；QUIC 34/0/6；exact release 1621/0/191，全部 exit 0。PID 23656 正确且先读屏，PID 26476 未使用。

限制保持：0-RTT 包体、Retry 新 DCID、Handshake 解密、自然多包线上证据、PacketTunnel Mach-O 与性能等价未验证。

## R057 — 加密级跨 datagram CRYPTO 重组与 post-Retry key schedule 复审

review_id: R057
task_id: QUIC-wire-transport-parameter-multi-packet-reassembly
reviewed_branch: main
reviewed_head: bd950601503f4e085db22db1bbf8aaa724b1d709
candidate_head: bd950601503f4e085db22db1bbf8aaa724b1d709
reviewed_fingerprint: e23a6e07e1c68c95fa3f4866d27272e056cf027c602a46b115c7b999d48251cb
candidate_fingerprint: e23a6e07e1c68c95fa3f4866d27272e056cf027c602a46b115c7b999d48251cb
decision: APPROVED_WITH_LIMITS

证据：fmt 0；新多包测试 1/0；wire 25/0/1；QUIC 35/0/6；exact release 1622/0/191，全部 exit 0。PID 23656 正确且先读屏，PID 26476 未使用。

新增测试覆盖独立加密 Initial 的乱序跨 datagram CRYPTO 重组和不同 DCID 的 secrets 重推导。限制：合成封装与 decoder 共享 RFC helper，不是第三方实现；真实 Retry/Handshake/peer 包序、Mach-O 和 PacketTunnel 性能等价仍未验证。

## R058 — server Initial/Handshake 线级解密复审

review_id: R058
task_id: QUIC-server-flight-wire-transport-parameters
reviewed_branch: main
reviewed_head: 0e9710b2062f4621167179be7e56c3876da95bbb
candidate_head: 0e9710b2062f4621167179be7e56c3876da95bbb
reviewed_fingerprint: 59531483db344c41fcfc03ba36b1bfdff0b8c943bbf5df0b1d6f28af751a7ddb
candidate_fingerprint: 59531483db344c41fcfc03ba36b1bfdff0b8c943bbf5df0b1d6f28af751a7ddb
decision: APPROVED_WITH_LIMITS

证据：fmt 0；server-flight 1/0；wire 26/0/1；QUIC 36/0/6；release 1623/0/191，全部 exit 0。真实 in-process quinn server-flight 已解码 ServerHello 与 EncryptedExtensions TP。限制保留：AES-128-only、单片 server Initial、Retry/1-RTT/peer order、Mach-O 和 PacketTunnel 性能等价。

## R059 — Handshake 三套件通用包保护复审

review_id: R059
task_id: QUIC-handshake-packet-suite-generalization
reviewed_branch: main
reviewed_head: b86070aa4697ec864de67ba84d39e29ba85fc55b
candidate_head: b86070aa4697ec864de67ba84d39e29ba85fc55b
reviewed_fingerprint: 60bcf50d0111613e6822b3466cc1079bd46f1ec0476a36c653c62b850508a89c
candidate_fingerprint: 60bcf50d0111613e6822b3466cc1079bd46f1ec0476a36c653c62b850508a89c
decision: APPROVED_WITH_LIMITS

定向 fmt/server-flight/wire/QUIC 全部 exit 0。release 首跑 1622/1/191 exit 101 为负载时序 flake，同码重跑 1623/0/191 exit 0。三套件均实际协商并解码；限制保留 1-RTT/Retry/key update、server 多片、Mach-O/性能等价。

## R060 — 真实 Retry 与 post-Retry Initial key schedule 复审

review_id: R060
task_id: QUIC-real-retry-post-retry-key-schedule
reviewed_branch: main
reviewed_head: 7c3858d1febfd3a4d9b5fda910f74d68790d3ec3
candidate_head: 7c3858d1febfd3a4d9b5fda910f74d68790d3ec3
reviewed_fingerprint: 8af1b295296132de2c7da2161e3445fc248e79a8c95e7516d26e6694910f441f
candidate_fingerprint: 8af1b295296132de2c7da2161e3445fc248e79a8c95e7516d26e6694910f441f
decision: APPROVED_WITH_LIMITS

证据：真实 Retry/server-flight 1/0；wire 26/0/1；QUIC 36/0/6；release 1623/0/191；全部 exit 0。Retry SCID→client Initial DCID 与新密钥解码均有断言。限制保留 1-RTT/key update/natural server fragmentation/interop/Mach-O/performance。


## R061 — server 1-RTT short-header 解密复审

review_id: R061
task_id: QUIC-server-1rtt-short-header
reviewed_branch: main
reviewed_head: 6b9c7af08b724f8882e92a9b6f827d2f3cd2e301
candidate_head: 6b9c7af08b724f8882e92a9b6f827d2f3cd2e301
reviewed_fingerprint: 029740b91f497d44fb5218a9f4d825ec11e10b7ec5c87ac814bb0aab482ba131
candidate_fingerprint: 029740b91f497d44fb5218a9f4d825ec11e10b7ec5c87ac814bb0aab482ba131
decision: APPROVED_WITH_LIMITS

证据：fmt 0；server 1/0；wire 26/0/1；QUIC 36/0/6；release 1623/0/191；全部 exit 0。真实 server→client 1-RTT HANDSHAKE_DONE 已解码，三套件均覆盖。限制保留 key update、client 1-RTT、自然 server 分片、interop、Mach-O/性能等价。

## R062 — 双向 1-RTT 与单次 key update 线级复审

review_id: R062
task_id: QUIC-1rtt-key-update-bidirectional
reviewed_branch: main
reviewed_head: f0c1beeadafcf95255612a5f5745fb02930a8cba
candidate_head: f0c1beeadafcf95255612a5f5745fb02930a8cba
reviewed_fingerprint: 7a0b174321db32a1f5e1264ad8950d2862fb596f09d89aa0897a11c5ac6bee4c
candidate_fingerprint: 7a0b174321db32a1f5e1264ad8950d2862fb596f09d89aa0897a11c5ac6bee4c
decision: APPROVED_WITH_LIMITS

证据：fmt 0；server 1/0；wire 26/0/1；QUIC 36/0/6；release 1623/0/191；全部 exit 0。双向 gen0/gen1、连续 PN 和 HANDSHAKE_DONE 均有断言。限制：单次 update、HP 不换代仅属 quinn-proto 实证、跨实现/自然分片/Mach-O/性能等价仍未验证。

## R063 — 双向两代 key update 链复审

review_id: R063
task_id: QUIC-two-generation-key-update-chain
reviewed_branch: main
reviewed_head: baa22527d20edb221c6acb4f2a3e27068ebcd9c2
candidate_head: baa22527d20edb221c6acb4f2a3e27068ebcd9c2
reviewed_fingerprint: ee796f93d3c01b8ce59421c2e8994dd698b627fe92a8213f4715995b12cf745f
candidate_fingerprint: ee796f93d3c01b8ce59421c2e8994dd698b627fe92a8213f4715995b12cf745f
decision: APPROVED_WITH_LIMITS

证据：fmt 0；server 1/0；wire 26/0/1；QUIC 36/0/6；release 1623/0/191，全部 exit 0。双向 gen0/gen1/gen2、连续 PN、三套件和 Retry on/off 均覆盖。限制保留三代/并发/丢包 prev_crypto/old-secret reject、跨实现 HP、自然分片、Mach-O/性能等价。

## R064 — 三代 key update 与 prev_crypto 延迟投递复审

review_id: R064
task_id: QUIC-three-generation-key-update-prev-crypto
reviewed_branch: main
reviewed_head: 55ee8b5f47cc4f4737d966e55665146bb1412e81
candidate_head: 55ee8b5f47cc4f4737d966e55665146bb1412e81
reviewed_fingerprint: fc18f19d7bcb056fb2d030080ffa3dd916c81825b8d095853e03332a5c29afd8
candidate_fingerprint: fc18f19d7bcb056fb2d030080ffa3dd916c81825b8d095853e03332a5c29afd8
decision: APPROVED_WITH_LIMITS

证据：fmt 0；server 1/0；wire 26/0/1；QUIC 36/0/6；release 1623/0/191，全部 exit 0。三代双向与 prev_crypto 延迟窗口均覆盖。限制保留四代/并发/过期旧密钥拒绝/严格丢包/跨实现 HP/自然分片/Mach-O/性能等价。

## R065 — 并发更新、严格丢包与 prev_crypto ACK 覆盖复审

review_id: R065
task_id: QUIC-concurrent-update-loss-prev-crypto
reviewed_branch: main
reviewed_head: a7f1931c733afc65242a25ba4b4d96927e43c49e
candidate_head: a7f1931c733afc65242a25ba4b4d96927e43c49e
reviewed_fingerprint: 9899ba642783ac05e35f7614afeda4560140770f8777b0dd393cc7531247168b
candidate_fingerprint: 9899ba642783ac05e35f7614afeda4560140770f8777b0dd393cc7531247168b
decision: APPROVED_WITH_LIMITS

证据：fmt 0；server 1/0；wire 26/0/1；QUIC 36/0/6；release 1623/0/191，全部 exit 0。并发更新、ACK gap 丢包和 prev_crypto 延迟包 ACK 覆盖均有断言。限制保留过期旧密钥拒绝、四代以上、跨实现 HP、自然分片、Mach-O/性能等价。

## R066 — 四代 key update 与 key-discard 过期拒绝复审

review_id: R066
task_id: QUIC-four-generation-key-discard
reviewed_branch: main
reviewed_head: d497094b8adfd1d560791014b23d561045915274
candidate_head: d497094b8adfd1d560791014b23d561045915274
reviewed_fingerprint: c8cd4d2e626f770f3c27c5a1a1adaea392ebf4030aeb9c4e49da0e6a1df5ce07
candidate_fingerprint: c8cd4d2e626f770f3c27c5a1a1adaea392ebf4030aeb9c4e49da0e6a1df5ce07
decision: APPROVED_WITH_LIMITS

证据：fmt 0；server 1/0；wire 26/0/1；QUIC 36/0/6；release 1623/0/191，全部 exit 0。gen0..gen4 双向，过期 gen2 补投静默不 ACK。限制保留五代/精确 PTO 边界/跨实现 HP/自然分片/Mach-O/性能等价。

## R067 — server Handshake CRYPTO 自然多包分片复审

review_id: R067
task_id: QUIC-server-handshake-natural-fragmentation
reviewed_branch: main
reviewed_head: 60260c51eee2d6b385ad65dc8ed78fc9235e8a21
candidate_head: 60260c51eee2d6b385ad65dc8ed78fc9235e8a21
reviewed_fingerprint: 73435ebf7befc734c4d6a8ae457d75e814e11db3d6c3a85d46c18e37a8ebeed6
candidate_fingerprint: 73435ebf7befc734c4d6a8ae457d75e814e11db3d6c3a85d46c18e37a8ebeed6
decision: APPROVED_WITH_LIMITS

证据：fmt 0；server 1/0；wire 26/0/1；QUIC 36/0/6；release 1623/0/191，全部 exit 0。真实大证书链使 Handshake CRYPTO 自然跨多包，offset>0 续片与 TP 重组解析均通过。Initial 分片结构性不可达。限制保留。

## R068 — 真实 0-RTT early data 线级复审

review_id: R068
task_id: QUIC-0rtt-early-data-wire
reviewed_branch: main
reviewed_head: b0516897a2b12719dc1ac8a514eef8189624f362
candidate_head: b0516897a2b12719dc1ac8a514eef8189624f362
reviewed_fingerprint: f6dd54072885632da80b55282b07059dcddc96b3b3345a155a534796aa298a6b
candidate_fingerprint: f6dd54072885632da80b55282b07059dcddc96b3b3345a155a534796aa298a6b
decision: APPROVED_WITH_LIMITS

证据：fmt 0；0-RTT 1/0；wire 27/0/1；QUIC 37/0/6；release 1624/0/191，全部 exit 0。线上 0-RTT STREAM 解密并在 server 应用 stream 交付。限制保留拒绝/requeue、anti-replay、跨进程 ticket、interop、五代/PTO、Mach-O/性能等价。

## R069 — 0-RTT 拒绝、丢弃与 1-RTT 重写复审

review_id: R069
task_id: QUIC-0rtt-rejection-requeue
reviewed_branch: main
reviewed_head: 3996640086e975ce5e4e164255557bf1b50bb08b
candidate_head: 3996640086e975ce5e4e164255557bf1b50bb08b
reviewed_fingerprint: ce414d090912d19907fb9e24f4b2eb8543d50457d753363c98a09d811864a0e7
candidate_fingerprint: ce414d090912d19907fb9e24f4b2eb8543d50457d753363c98a09d811864a0e7
decision: APPROVED_WITH_LIMITS

证据：fmt 0；0-RTT 两测试 2/0；wire 29/0/1；QUIC 38/0/6；release 1625/0/191，全部 exit 0。拒绝早数据真实在线、被丢弃而非静默重传，应用重写后 1-RTT 恰好一次送达。限制保留拒绝后 server STREAM 响应、anti-replay、跨进程 ticket/interop、五代/PTO、HP、Mach-O/性能等价。

## R070 — 0-RTT 拒绝/requeue 审计复核

review_id: R070
task_id: QUIC-0rtt-rejection-requeue
reviewed_branch: main
reviewed_head: b65cccf82f4283fd4511d4428905abf5c5192eb1
candidate_head: c164e24bbee85ac246a802b6f86e1e3c844748b3
reviewed_fingerprint: fb1c4c1fa9228064669546eeb9de08c95eb821a769719960d54ec693a6d5a553
candidate_fingerprint: fb1c4c1fa9228064669546eeb9de08c95eb821a769719960d54ec693a6d5a553
decision: APPROVED_WITH_LIMITS

证据：fmt 0；0-RTT rejection/accepted 2/0；wire 29/0/1；QUIC 38/0/6；release 1625/0/191，全部 exit 0。拒绝 early bytes 在线可解、被丢弃而非静默重传，应用重写后 1-RTT 恰好一次送达。限制保留 server 响应、anti-replay、ticket persistence/interop、五代/PTO/HP、Mach-O/性能等价。

## R071 — stateless ticketer 0-RTT anti-replay 审计

review_id: R071
task_id: QUIC-stateless-ticket-0rtt-anti-replay
reviewed_branch: main
reviewed_head: dfda92d7f19a6e3a27fc36b869f4706ffdfc00a3
candidate_head: 90ba484b4ecd2c477f0b4c67b05115d5a9ebdd3f
reviewed_fingerprint: 1fa9c7c14baef94f17c4b4a4ddd8bfce690164115ae857f78e24314fd4b5bf79
candidate_fingerprint: 1fa9c7c14baef94f17c4b4a4ddd8bfce690164115ae857f78e24314fd4b5bf79
decision: APPROVED_WITH_LIMITS

证据：stateless 1/0；0-RTT 3/0；wire 29/0/1；QUIC 38/0/6；release 首跑 1624/2/191 exit 101，两个无关并发 flakes 隔离复跑 1/0，各 exit 0。PID 19428 正确先读屏，PID 20416 未使用。

rustls Ticketer 跨 endpoint resume 可建立但不发 max_early_data_size，has_0rtt=false，ptype-1 为 0，重放 flight 全握手无 early delivery；因此本 stack 的 stateless ticket 路径构造上禁用 0-RTT。限制保留。

## R072 — stateless Ticketer 与 0-RTT 构造性阻断复审

review_id: R072
task_id: QUIC-stateless-ticket-0rtt-antireplay
reviewed_branch: main
reviewed_head: dfda92d7f19a6e3a27fc36b869f4706ffdfc00a3
candidate_head: 90ba484b4ecd2c477f0b4c67b05115d5a9ebdd3f
reviewed_fingerprint: 1fa9c7c14baef94f17c4b4a4ddd8bfce690164115ae857f78e24314fd4b5bf79
candidate_fingerprint: 1fa9c7c14baef94f17c4b4a4ddd8bfce690164115ae857f78e24314fd4b5bf79
decision: APPROVED_WITH_LIMITS

证据：stateless 1/0；0-RTT 3/0；wire 30/0/1；QUIC 39/0/6；release 1626/0/191；全部 exit 0。stateless ticket 跨 endpoint 可 resume 但无 max_early_data_size，构造性禁用 0-RTT。限制保留。

## R073 — stateless Ticketer anti-replay（新候选正式复审）

review_id: R073
task_id: QUIC-stateless-ticket-0rtt-antireplay
reviewed_branch: main
reviewed_head: b65cccf82f4283fd4511d4428905abf5c5192eb1
candidate_head: 0a8a6ba79a7bd61e3887f9437fcbb76126ba3a0f
reviewed_fingerprint: 5f8f87b2ec489aaf3484163a5a068acc44483caa84094b2dbed61b04c2e71325
candidate_fingerprint: 5f8f87b2ec489aaf3484163a5a068acc44483caa84094b2dbed61b04c2e71325
decision: APPROVED_WITH_LIMITS

旧 R072 因候选替换不落账；当前候选定向证据：stateless 1/0、0-RTT 3/0、wire 30/0/1、QUIC 39/0/6、release 1626/0/191，全部 exit 0。

## R074 — stateless Ticketer anti-replay（当前候选正式复审）

review_id: R074
task_id: QUIC-stateless-ticket-0rtt-antireplay
reviewed_branch: main
reviewed_head: 316c94d37e07d84af6c630bfd22baa5246d0ea1e
candidate_head: 0a8a6ba79a7bd61e3887f9437fcbb76126ba3a0f
reviewed_fingerprint: 5f8f87b2ec489aaf3484163a5a068acc44483caa84094b2dbed61b04c2e71325
candidate_fingerprint: 5f8f87b2ec489aaf3484163a5a068acc44483caa84094b2dbed61b04c2e71325
decision: APPROVED_WITH_LIMITS

证据：stateless 1/0；0-RTT 3/0；wire 30/0/1；QUIC 39/0/6；release 1626/0/191；全部 exit 0。当前指纹匹配，旧候选结论不复用。

## R075 — six-generation key-update chain + truncated packet-number reconstruction

review_id: R075
task_id: QUIC-six-generation-key-update-and-pn-reconstruction
reviewed_branch: main
reviewed_head: 8839dfd9023ab381153f6a803495c968ad2ce3ac
candidate_head: 8839dfd9023ab381153f6a803495c968ad2ce3ac
reviewed_fingerprint: 65c297882726e9d711881349d0f75e5f136f497cf4f1a60f88a93fd3428c0d08
candidate_fingerprint: 65c297882726e9d711881349d0f75e5f136f497cf4f1a60f88a93fd3428c0d08
decision: APPROVED_WITH_LIMITS

证据：gate70 fmt 0；wire_server_flight 1/0；wire_ 29/0/1；QUIC 39/0/6；release 1626/0/191，全部 exit 0。真实加密线级测试覆盖高包号截断重建，六代双向 key update 全绿。候选只涉及 quic.rs 与 gate70 辅助脚本，未发现新缺陷。

限制：七代以上、精确 PTO 边界、跨实现 HP、跨进程 ticket 持久化、Mach-O/PacketTunnel 运行与性能等价仍未验证。IDA 行为证据属于静态证据。主机 CPU/重启不稳定，后续编译测试必须保持约 70% CPU 并记录 affinity。

## R076 — exact key-discard boundary driven by real timer deadlines

review_id: R076
task_id: QUIC-exact-key-discard-boundary
reviewed_branch: main
reviewed_head: b6713fb12ba2d386cf2985acaf114eaa7474390e
candidate_head: b6713fb12ba2d386cf2985acaf114eaa7474390e
reviewed_fingerprint: a1a2ace9849053fc78c84422c0ed36fe9126813a784cee09c7d8aad278c21501
candidate_fingerprint: a1a2ace9849053fc78c84422c0ed36fe9126813a784cee09c7d8aad278c21501
decision: APPROVED_WITH_LIMITS

证据：gate70 fmt 0；wire_server_flight 1/0；wire_ 29/0/1；QUIC 39/0/6，全部 exit 0。release 首跑 1624/2/191、exit 101；两个已知无关 timing failures 隔离复跑各 1/0、exit 0。新增 8 个 gen-1 探针按真实 poll_timeout deadline 投递，sentinel 经 prev_crypto ACK，首个未 ACK 探针括号化 3×PTO discard 边界，后续探针单调不 ACK。未发现新缺陷。

限制：七代以上、跨实现 HP、跨进程 ticket、跨实现 0-RTT、Mach-O/PacketTunnel 运行与性能等价仍未验证。主机 CPU/重启不稳定，后续编译测试必须保持约 70% CPU 并记录 affinity。

## R077 — GCDSSLSessionCache faithful 64-peer process-lifetime LRU

review_id: R077
task_id: TLS-gcdssl-session-cache-64-peer-lru
reviewed_branch: main
reviewed_head: 64b50b6644ef72365e6dffba385a075a75d85313
candidate_head: 64b50b6644ef72365e6dffba385a075a75d85313
reviewed_fingerprint: 2d1f0fe15aa77de70249c3bdebc5e27acdd941b7fc2291a08cd80f1c54a3b04c
candidate_fingerprint: 2d1f0fe15aa77de70249c3bdebc5e27acdd941b7fc2291a08cd80f1c54a3b04c
decision: APPROVED_WITH_LIMITS

证据：gate70 fmt 0；debug TLS 定向 38/1/4 exit 101，其中 shutdown_write close_notify timing failure；release 定向复跑 1/0 exit 0；release 全套 1627/0/191 exit 0。新增 64-peer MRU LRU 测试通过：第 65 个 peer 驱逐最冷节点，读取后再插入会驱逐新尾节点。IDA 证据确认原 PacketTunnel cache 为进程生命周期，无文件/defaults/keychain/跨进程持久化。

限制：七代以上、跨实现 HP、跨实现 0-RTT、Mach-O/PacketTunnel 运行与性能等价仍未验证。主机 CPU/重启不稳定，后续编译测试必须保持约 70% CPU 并记录 affinity。

## R078 — seven-generation QUIC key-update chain and enforced 70% CPU gate

review_id: R078
task_id: QUIC-seven-generation-chain-and-cpu-affinity-gate
reviewed_branch: main
reviewed_head: cd0ad7cafb69b35d91a8257f120c7cdd93db0818
candidate_head: cd0ad7cafb69b35d91a8257f120c7cdd93db0818
reviewed_fingerprint: 30ba6a6a7202c4d0d7bfdcb264cb9f08b16864dfb098169a0eca876b67a38a96
candidate_fingerprint: 30ba6a6a7202c4d0d7bfdcb264cb9f08b16864dfb098169a0eca876b67a38a96
decision: APPROVED_WITH_LIMITS

证据：gate70 fmt 0；wire_server_flight 1/0；wire_ 29/0/1；QUIC 39/0/6；独立 release 1627/0/191，全部 exit 0。gate70 输出并强制 `GATE_AFFINITY=0x3FFF cores=14/20`、BelowNormal、jobs/threads=14；cargo/rustc/测试子进程继承掩码。七代双向 wire arm 全绿，未发现新缺陷。

限制：跨实现 HP、跨实现 0-RTT、Mach-O/PacketTunnel 运行与性能等价仍未验证。后续编译测试必须继续使用 affinity gate，禁止拉满 CPU。


## R079 — RFC 9001 Appendix A packet-protection vectors

review_id: R079
task_id: QUIC-rfc9001-appendix-a-cross-implementation-hp-vectors
reviewed_branch: main
reviewed_head: 1fda41a535a53d7ed892d4e61c190dcde0be8ce7
candidate_head: 1fda41a535a53d7ed892d4e61c190dcde0be8ce7
reviewed_fingerprint: e4a5498d8ee8dc15219a3e181fcde0f5a401834db658ec8d013c1c419956ccbc
candidate_fingerprint: e4a5498d8ee8dc15219a3e181fcde0f5a401834db658ec8d013c1c419956ccbc
decision: APPROVED_WITH_LIMITS

证据：gate70 fmt 0；RFC9001 向量 2/0；QUIC 40/0/6，全部 exit 0。AES-128 Initial 与 ChaCha20 short-header 向量逐字节断言通过，并覆盖生产 decode_1rtt 路径。release 首跑 1627/1/191、exit 101；唯一无关规则 timing failure 隔离复跑 1/0、exit 0。未发现新缺陷。

限制：跨实现 0-RTT 互操作、Mach-O/PacketTunnel 运行与性能等价仍未验证。后续编译测试必须继续使用 70% CPU affinity gate。

## R083 — release-gate reproducibility after quic-go and test harness fixes

review_id: R083
task_id: QUIC-quicgo-release-reproducibility-after-r081
reviewed_branch: main
reviewed_head: 2a868f48c15a12d8bdb352ef1c9e176fd33a7f04
candidate_head: 2a868f48c15a12d8bdb352ef1c9e176fd33a7f04
reviewed_fingerprint: 3b8c8591c730efdeb8a6356ea435ce18a73093c8227337c6373989056fe2813a
candidate_fingerprint: 3b8c8591c730efdeb8a6356ea435ce18a73093c8227337c6373989056fe2813a
decision: APPROVED_WITH_LIMITS

gate70 fmt 0；quicgo_interop 1/0；同树顺序 release 1629/0/192 exit 0。R082 两个 inbound 失败各自隔离复跑 1/0。之前的全套失败已由测试调度/超时预算修复，未发现生产协议缺陷。Mach-O/PacketTunnel 运行与性能等价仍未验证。

## R082 — release-gate reproducibility re-audit

review_id: R082
task_id: QUIC-quicgo-interop-release-reproducibility-followup
reviewed_branch: main
reviewed_head: 2a868f48c15a12d8bdb352ef1c9e176fd33a7f04
candidate_head: 2a868f48c15a12d8bdb352ef1c9e176fd33a7f04
reviewed_fingerprint: 9f8f002d2cb6ca9fcd34069b783abf7785578ba280eb63f44d7f12c16a3df720
candidate_fingerprint: 9f8f002d2cb6ca9fcd34069b783abf7785578ba280eb63f44d7f12c16a3df720
decision: CHANGES_REQUESTED

gate70 fmt 0、quicgo_interop 1/0；独立 release 为 1627/2/192 exit 101，失败为两个 inbound pipeline tests。两项隔离复跑各 1/0 exit 0，但完整 release 仍非零，未能复现交付声称的连续 1629/0/192。需同树、同 affinity 再取得完整 exit 0 后复审。

## R081 — quic-go interop follow-up and event/UDP performance fixes

review_id: R081
task_id: QUIC-quicgo-interop-followup-and-event-queue-bounds
reviewed_branch: main
reviewed_head: 074be2049cb65a3d8db5c1ab8746fbb7ca4e152e
candidate_head: 074be2049cb65a3d8db5c1ab8746fbb7ca4e152e
reviewed_fingerprint: 1c015097ef7dc0da5c0d65bb24ff0861ff20dd83c19a5e82c0499639a80d7166
candidate_fingerprint: 1c015097ef7dc0da5c0d65bb24ff0861ff20dd83c19a5e82c0499639a80d7166
decision: CHANGES_REQUESTED

定向 quicgo_interop 两次 1/0、fmt 0；但独立 release 三次分别为 1622/7/191、1618/11/192、1623/6/192，均 exit 101，失败集合在 inbound/tunnel/udp_relay 间漂移。目标 arm 通过但 full release 不可复现为 exit 0，必须在同一 70% affinity 环境逐项隔离并取得绿门后再审。

## R080 — quic-go eight-arm interoperability and Windows UDP reset handling

review_id: R080
task_id: QUIC-quicgo-eight-arm-interop-and-udp-connreset
reviewed_branch: main
reviewed_head: 7ac4325542add24f236883bce9e659bb79464c39
candidate_head: 7ac4325542add24f236883bce9e659bb79464c39
reviewed_fingerprint: 96122b8febf24d1cba6813c005ca3cf63c6a0ce96eff5ce47e8e619b9d29b0f0
candidate_fingerprint: 96122b8febf24d1cba6813c005ca3cf63c6a0ce96eff5ce47e8e619b9d29b0f0
decision: CHANGES_REQUESTED

定向 quicgo_interop 1/0、fmt 0，但 release 首跑 1622/7/191 exit 101，第二次 1618/11/192 exit 101；两次失败集合以 inbound pipeline/rule timing 和 udp_relay 为主，首跑还包含 quicgo arm-D timeout。定向 quicgo 复跑 1/0，说明部分失败可能是时序/主机问题，但 full release gate 仍未复现为 exit 0。

保留所有原始失败；在稳定主机、同一 70% affinity gate 下隔离每个失败并取得完整 release exit 0 后再复审。后续不要拉满 CPU。
