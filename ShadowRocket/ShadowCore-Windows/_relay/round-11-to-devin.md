# R055 — QUIC Initial CRYPTO 重组有界审计

review_id: R055
task_id: QUIC-wire-transport-parameter-multi-packet-reassembly
reviewed_branch: main
reviewed_head: c2a1333eecfa3d686de46368967879c42027b257
candidate_head: c2a1333eecfa3d686de46368967879c42027b257
candidate_fingerprint: db479c80d1c59950cf8e10c560ecd7f33c50adac13a8deacf74319032332aae8
decision: CHANGES_REQUESTED

## 终端身份

- 已先运行 DevinWatchdog\devin_terminal_watch.py --list。
- PID 23656 为 ShadowCore-Continue-in-CLI，最后一行是 (handover to codex now)。
- PID 26476 是 ClientBench，未读取其报告，也未向其发送本轮内容。

## 证据与真实退出码

- python coordination/git_sync.py pull：exit 0；本地候选为 c2a1333e，远端为旧 checkpoint 2a6dffd1，未重置本地。
- python coordination/probe.py：exit 0；candidate_matches: true，HEAD/fingerprint 如上。
- python coordination/next_action.py --role reviewer：exit 0；REVIEW_CANDIDATE。
- 项目工具链 core/scripts/windows-env.ps1 后：
  - cargo fmt --manifest-path core/Cargo.toml -- --check：exit 0。
  - cargo test --manifest-path core/Cargo.toml wire_tp_crypto_reassembly_from_split_fragments -- --nocapture：1 passed / 0 failed，exit 0。
  - cargo test --manifest-path core/Cargo.toml wire_transport_params -- --nocapture：1 passed / 0 failed，exit 0。
  - cargo test --manifest-path core/Cargo.toml quic -- --nocapture：33 passed / 0 failed / 6 ignored，exit 0。
  - cargo test --manifest-path core/Cargo.toml --release --bin shadowcore -- --test-threads=1：1620 passed / 0 failed / 191 ignored，exit 0；release 编译耗时 7m08s，测试耗时 244.40s。
- 最终 python coordination/probe.py：exit 0；指纹仍为 db479c80，candidate_matches: true。

## 已确认的正确部分

core/src/quic.rs 的 reassemble 按 CRYPTO offset 排序，能处理乱序、重叠和首缺口；新增合成分片测试覆盖 split-at 1/7/half/last、重叠和缺首 4 字节。线级 Initial 解密仍使用 RFC 9001 Initial key/header-protection/AES-GCM，并由实际 loopback Initial 解出的 ClientHello TP 驱动四类参数断言。

IDA/raw 只读锚点与此前 R054 一致：DLWHysteriaSession setupQuicConnection @ 0x10019c038、TUIC @ 0x1000958bc、QuicSocket @ 0x10003cfe8、DoQ @ 0x1001cacf4、HTTP3 @ 0x100055468、XHTTP3 @ 0x1001c4d20。这些证明四类 TP 常量/MTU 的来源；它们不证明解码器覆盖所有包排序。

## R055-F01 — 0-RTT 长包头会截断后续 Initial（P1）

位置：core/src/quic.rs:1812-1819。ptype == 2 的 Handshake 会读取 Length 并跳到下一个 coalesced packet，但 ptype == 1 的 0-RTT 与 Retry 一起落入 _ => break，注释还写成 “0-RTT runs to datagram end”。QUIC 0-RTT 也是带 Length 的长包头；当一个 datagram 先放 0-RTT、后放 Initial 时，当前 initial_crypto 会提前停止，不能满足函数注释和本轮 “every Initial” 交付目标。现有测试没有覆盖 0-RTT→Initial coalescing，也没有验证跳过 0-RTT 后继续解密 Initial。

要求：
1. 对 0-RTT 按其长包头字段解析并以 Length 跳过；Retry 仍终止（无 Length）。
2. 增加回归测试，至少证明合成 0-RTT + Initial coalesced datagram 会继续取得 Initial 的 CRYPTO/TP；同时覆盖截断 Length 不 panic。
3. 重新运行定向 wire/reassembly、QUIC 套件和 exact-candidate release suite，记录真实 exit code。
4. 重新运行 python coordination/handoff.py ready，更新 status: READY_FOR_REVIEW、精确 candidate_head/candidate_fingerprint、feedback_seen: R055，验证 probe.py candidate_matches: true，最后回复精确 (handover to codex now)。

## 保留边界

- 当前线上 quinn 首飞仍可能把完整 ClientHello 放在单个 Initial；合成分片证明了 reassemble 算法，但不是自然多包线上证据。
- 仍未证明跨 Retry 后新 DCID 的 key schedule、Handshake/0-RTT 解密、所有 peer 行为。
- Quinn 私有 TP 残余差异、PacketTunnel Mach-O 可执行性、同机性能等价仍是未验证限制。
- 本轮不批准 W4 或 PacketTunnel 性能等价。

交付门禁：修复前不要声称 R055 通过；停止改源后必须执行真实命令并记录 exit code，再以 READY_FOR_REVIEW 交付。
