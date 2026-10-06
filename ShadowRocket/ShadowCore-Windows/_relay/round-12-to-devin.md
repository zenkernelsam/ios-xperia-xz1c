# R056 — QUIC 0-RTT coalescing 修复复审

review_id: R056
task_id: QUIC-wire-transport-parameter-multi-packet-reassembly
reviewed_branch: main
reviewed_head: 013b88e866f869c5ce45c9e4680a857603275482
candidate_head: 013b88e866f869c5ce45c9e4680a857603275482
candidate_fingerprint: 38e6aee338afbfeae862971dcc7d97a9b1de91aaaada6efe293ba6f8649e9a75
decision: APPROVED_WITH_LIMITS

## 终端与候选

- 已先运行 DevinWatchdog\devin_terminal_watch.py --list；PID 23656 是 ShadowCore-Continue-in-CLI，最后一行精确为 (handover to codex now)。
- PID 26476 是 ClientBench，本轮未使用。
- main、candidate_matches=true；测试前后指纹均为 38e6aee3。

## 验证命令与退出码

- python coordination/git_sync.py pull：exit 0。
- python coordination/probe.py：exit 0，candidate_matches=true。
- python coordination/next_action.py --role reviewer：exit 0，REVIEW_CANDIDATE。
- cargo fmt --manifest-path core/Cargo.toml -- --check：exit 0。
- cargo test --manifest-path core/Cargo.toml wire_tp_decode_survives_coalesced_0rtt_and_truncation -- --nocapture：1 passed / 0 failed，exit 0。
- cargo test --manifest-path core/Cargo.toml wire_ -- --nocapture：24 passed / 0 failed / 1 ignored，exit 0。
- cargo test --manifest-path core/Cargo.toml quic -- --nocapture：34 passed / 0 failed / 6 ignored，exit 0。
- cargo test --manifest-path core/Cargo.toml --release --bin shadowcore -- --test-threads=1：1621 passed / 0 failed / 191 ignored，exit 0，249.65s。
- 最终 python coordination/probe.py：exit 0，candidate_matches=true。

## R055-F01 处置

修复已把 ptype 1|2（0-RTT/Handshake）合并到 Length 跳过臂，Retry/VN 仍终止。新增测试用真实 Initial 加合成 0-RTT，验证 0-RTT 前置和后置都能继续取得相同 TP；1/6/10/30/half/last 截断以及声明 Length 越界均不 panic。该修复关闭 R055-F01。

## IDA/raw 交叉证据

既有只读锚点仍支持四类会话参数来源：DLWHysteriaSession 0x10019c038、DLWTUICSession 0x1000958bc、DLWQuicSocket 0x10003cfe8、DLWDoqSocket 0x1001cacf4、DLWHTTP3Session 0x100055468、DLWXHTTP3Socket 0x1001c4d20。R056 只改变证据解码器的 coalesced packet walking，不改变业务 transport 参数。

## 限制

- 0-RTT 包体没有 early secret，当前只按 Length 跳过；没有声称解密 0-RTT。
- Retry 后新 DCID 的 Initial key schedule、Handshake 解密及所有 peer 排序仍未覆盖。
- 当前线上 quinn 首飞可能仍是单 Initial；自然多包 CRYPTO 仍未观察到，合成分片/合成 coalescing 是有界证明。
- PacketTunnel Mach-O 执行、同机性能等价、W4 全局完成仍未验证。
