# R057 — 加密级跨 datagram CRYPTO 重组与 post-Retry key schedule 复审

review_id: R057
task_id: QUIC-wire-transport-parameter-multi-packet-reassembly
reviewed_branch: main
reviewed_head: bd950601503f4e085db22db1bbf8aaa724b1d709
candidate_head: bd950601503f4e085db22db1bbf8aaa724b1d709
candidate_fingerprint: e23a6e07e1c68c95fa3f4866d27272e056cf027c602a46b115c7b999d48251cb
decision: APPROVED_WITH_LIMITS

## 终端与候选

- 已先运行 DevinWatchdog\devin_terminal_watch.py --list；PID 23656 是 ShadowCore-Continue-in-CLI，最后一行精确为 (handover to codex now)。
- PID 26476 是 ClientBench，本轮未使用。
- main、candidate_matches=true；测试前后指纹均为 e23a6e07。

## 命令与真实退出码

- python coordination/git_sync.py pull：exit 0。
- python coordination/probe.py：exit 0，candidate_matches=true。
- python coordination/next_action.py --role reviewer：exit 0，REVIEW_CANDIDATE。
- cargo fmt --manifest-path core/Cargo.toml -- --check：exit 0。
- cargo test --manifest-path core/Cargo.toml wire_tp_reassembles_across_separately_encrypted_initials -- --nocapture：1 passed / 0 failed，exit 0。
- cargo test --manifest-path core/Cargo.toml wire_ -- --nocapture：25 passed / 0 failed / 1 ignored，exit 0。
- cargo test --manifest-path core/Cargo.toml quic -- --nocapture：35 passed / 0 failed / 6 ignored，exit 0。
- cargo test --manifest-path core/Cargo.toml --release --bin shadowcore -- --test-threads=1：1622 passed / 0 failed / 191 ignored，exit 0，259.36s。
- 最终 python coordination/probe.py：exit 0，candidate_matches=true。

## R057 证据

新增测试把真实捕获 ClientHello 的 CRYPTO 流切成两段，每段分别封入独立 AEAD/HP 保护的 Initial；第二段先喂入，随后重组并逐字节匹配基准 TP。第三臂使用不同 DCID 重新派生 Initial secrets，验证 post-Retry 形状仍可解码。R056 的 0-RTT coalescing 和截断保护继续通过。

既有 IDA/raw 会话锚点保持有效：Hysteria 0x10019c038、TUIC 0x1000958bc、QuicSocket 0x10003cfe8、DoQ 0x1001cacf4、HTTP3 0x100055468、XHTTP3 0x1001c4d20。

## 限制

- encrypt_initial 与 initial_secrets 是测试内的 RFC 9001 合成封装，与解码器共享 helper；因此该新增证据证明了跨包状态、乱序和 DCID 重新派生路径，但不是独立第三方加密实现或真实 Retry/peer 抓包。
- 0-RTT 包体没有 early secret，当前只按 Length 跳过；Handshake 解密和 peer 侧包序仍未覆盖。
- Retry 控制包本身、服务端 SCID 交换和真实 Retry 后的完整握手未覆盖。
- PacketTunnel Mach-O 执行、同机性能等价、W4 全局完成仍未验证。
