# ENGINE_FIRST — 本项目的实现准则（硬性）

> 这条准则是**用户明确要求**并写死的，优先于本仓库其它任何文档里的工程口味：
>
> **避免自研。语义来源是 PacketTunnel（Shadowrocket 引擎）。先用 IDA Pro MCP（`py_val` /
> `decompile` / `func_query` / `xrefs_to`）与已反编译语料 `analysis/.ida-mcp/raw/` 把引擎的源码
> 学明白，再用我们认为更好的手法实现。目标是「实现手法尽量和原版引擎一样」。**

## 1. 规则（四条，不可绕过）

1. **取证在前**：任何协议/机制动第一个字节之前，先把引擎对应类与函数的**契约**取出来——配置键、
   状态机、线格式（逐字段）、分层顺序、常数。取不到就写明「语料看不出」，不得默认自研。
2. **语义以引擎为准**：实现以引擎的语义与不变量为准。**对端实现（Xray / sing-box / Go 节点 /
   MaxMind 读取器）只作「互通证据」**，不作语义来源。
3. **允许更好的手法，不允许改语义**：语言结构、并行方式、分配策略、封装形态都可以改进（例如
   把时间作为参数、把 sink 交给前端）；但状态机、线格式、顺序、常数不得在未取证的情况下改动。
4. **冲突要写下来**：引擎与对端不一致时，以引擎为准，并把差异、证据（地址/函数/行号）与选择理由
   写进 `SUPER_HANDOVER.md` 的 §8b/§9 对应段落。已有先例：`DEST-PORT` 那一格按引擎推翻了按规范写的旧结论。

## 2. 每个新工作的固定流程

```
① IDA 取证引擎契约（py_val/decompile；语料 raw/ 先查）
② 把契约写进 §8b 的取证段（地址 + 字段 + 常数，标「直接读出 / 推断」）
③ 读对端实现，只用于对照（标「一致 / 不一致 / 看不出」）
④ 实现（以引擎语义为准；手法可更优）
⑤ 验收：单元测试 + 对端 interop（对端是唯一能证「线协议互通」的东西）
```

## 3. 现状对账：哪些模块是「引擎优先」，哪些是「对端优先」

审计日期 2026-09-22。判据是**语义来源**（不是「有没有引用引擎」）。

**引擎优先 ✅**（契约取自引擎的 `DLW*` 类/函数，对端只作对照）：
`rules.rs`（`-[DLWRuleManager ruleOfHost:resolved:]` 等）、`fakeip.rs`（四个派生地址）、`dns*`（引擎的
DNS 设备与传输）、`group.rs`、`control.rs`、`usage.rs`、`lua.rs`（引擎的 Lua ABI）、`ss.rs`/`cipher.rs`
（`sub_100110978`/`sub_100110228`/`sub_100110228`）、`trojan.rs`、`vmess.rs`/`vless.rs`（cmdKey/地址序/
分块长度）、`vless_enc.rs`、`uot.rs`/`xudp.rs`/`udp_*`、`snell.rs`、`snell_v6.rs`、`snell_obfs.rs`、
`tun*`/`poller.rs`/`net.rs`/`stream.rs`（F2–F6 的引擎形状）。

**已回炉 ✅（2026-09-22）**：
- `mkcp.rs` + `mkcp_conn.rs`（逐文件取自 **Xray**）：引擎的 mKCP 就是 **stock ikcp + kcp-go 的 FEC +
  kcptun 的 BlockCrypt + v2ray 的 obfs**，所以取自 Xray 的语义**不必重写**（准则第 3 条：手法不同不动）。
  证据（`analysis/.ida-mcp/raw/`）：`ikcp_create/input/flush/recv/send/nodelay/wndsize/setmtu/check/
  peeksize/parse_data/release/waitsnd` 原样在二进制里；`_ikcp_input` 里是 `>= 24`（IKCP_OVERHEAD）
  与 cmd `81/82/83/84`（push/ack/wask/win），连日志串 `"input psh: sn=%lu ts=%lu"` 都是 stock；
  旁边是 `ReedSolomon::New/Encode/Reconstruct`、`FEC::New(int,int,int)` / `Input(fecPacket&)` /
  `MarkFEC` / `MarkData` / `Decode`、`DLWKcpBlockCrypt_blockWithCryptor:password:`、
  `DLWMkcpObfs_obfsWithName:config:`、`DLWMkcpSegment_segmentWithData:`。
  **真正的缺口不是语义而是能力**：FEC、obfs（`DLWMkcpObfs` 的 DNS/DTLS/SRTP 形状）、`security`/AES、
  以及 seed→convId——四者在协议里都是配置打开的可选项，默认关闭，所以默认路径与引擎一致。
- 纯 RFC 传输（`tls.rs`/`ws.rs`/`h2.rs`/`quic.rs`）：语义来自 RFC，引擎只贡献配置形状 ✅ 不需回炉。

**已回炉 ✅（2026-09-22，第二批）——结论：语义不必改，缺的是能力与接线**：
- `mux_session.rs` / `kcp.rs`：算法语义**本来就是引擎那一个**（`kcp.rs` 顶部自己写着引擎链的是 `ikcp`，
  这里是同一算法的移植），所以没有「语义对不上」要改。真正的事有两件：
  ① **可达性**：`kcp::`/`mux_session::` 在 `src/` 里**除自身没有任何调用者**（grep 到的 `mkcp::` 是另一个
  模块），即这条 smux-over-KCP 路目前只有测试能走 —— 与 `mux_pool` 的空闲清理同属「门禁绿 ≠ 功能可达」；
  ② **缺的层**：`kcp.rs` 自己声明缺块密码（引擎的 `crypt`/`key`，默认 aes）与 FEC，而引擎确实有
  （`ReedSolomon` + `FEC::New/Input(fecPacket&)/MarkData/MarkFEC`），Xray 也有 —— 这两层落地前，
  这条路不与引擎/native mux 互通。
- 引擎侧的 mux 契约已按 `-[DLWMuxSessionGroup initWithServer:manager:]` 取完并落地：
  `isSingleMode = [server isSingleMux]`、`isPoolMode` 仅 `AnyTLS`/`Snell`、空闲选项串取
  `[server keepalive]`、`startIdleCleanupWithQueue:` 是重复定时器 + 对 group 弱引用。

**回炉的门槛**：只有当引擎的语义与现实现对不上（线格式、顺序、判定、常数）才改代码；仅仅是「手法
不同」的不动——那正是准则第 3 条允许的。

## 4. 当前一处典型裁决（v6 shaped）

引擎的 v6 `default`（shaped）与 sing-box 6.7.0 的差异经取证已经清楚（见 §8b-57 区段）：
引擎 = **随机字节填充 + 固定 0x3FFF 分帧 + 无 firstRecordPadding**；sing-box = generator 塑形 +
chunk 递增 + 空闲重置。按本准则：**跟随引擎**（随机填充、固定分帧），对端只用来验互通——
两者在接收端只读「填充长度」与「载荷长度」，所以互通不受影响。
