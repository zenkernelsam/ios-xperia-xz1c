# PORT_CHECKLIST.md — 移植实施检查清单

> 面向「从零自研、跨平台移植」的落地清单。每项：目标平台替代物 / 关键原实现 / 验收方式。
> 依据 `PORT_SPEC.md`；原实现地址见 IDB（imagebase 0x100000000）。

## M0 骨架（先跑通一条 TCP）
- [ ] 收包层：`packetFlow` → Linux `/dev/net/tun` / Android `VpnService`+tun fd。
- [ ] 用户态 TCP：lwIP（pretend-TCP）或直接内核栈 + TUN 路由。
- [ ] 零拷贝桥：pbuf↔buffer 引用计数（对齐 §2.2）。
- [ ] TCP 流 FSM：照搬标志位表与 `processLocalData/sendPendingData/backendReadData`（§2.4）。
- [ ] 直连回写：`tcp_write`+`tcp_output` + netif output → 回写 TUN。
- 验收：`curl http://<ip>` 经隧道成功。

## M1 协议后端框架（可插拔）
- [ ] 后端接口：`connect/handshake/read(state)/write/nextReadLength`（§2.7）。
- [ ] 工厂 + 注册表（type→类），链式深度上限、WebSocket 包裹。
- [ ] 传输抽象：socket 门面（TLS/HTTP2/连接池/多跳）（§2.9）。
- 验收：新增一个后端不改核心即可接入。

## M2 SS / Trojan（明文协议先行）
- [ ] SS：cipher 派发表（§2.8 的 id→算法）+ 请求线格式 `[ATYP][host][port][pad][payload]`。
- [ ] SS：obfs→flags 表（http/cdn/h1/tls/ws/wss/ssl）。
- [ ] Trojan：`hex(SHA224(pwd))+CRLF+cmd+addr+CRLF+data`（§6.11）。
- [ ] 加密库：libsodium 同名算法。
- 验收：抓包比对请求头与加密帧；与官方客户端互通。

## M3 UDP + DNS + Fake-IP
- [ ] UDP 会话表（relayKey）+ 中继/直发 + STUN 伪造（§2.5）。
- [ ] Fake-IP：36B 池 + 默认 198.18.0.0/15 + 域名↔伪IP 反查（§2.6）。
- [ ] DNS 隧道：UDP/TCP/DoT/DoH/DoQ + ECH；DNS 报文编码（§6.15）。
- 验收：`nslookup` 得伪 IP 且域名反查正确；UDP 应用可通。

## M4 规则 + 配置
- [ ] 四源自适应：内存 Trie / SQLite 后缀走查 / dastrie 编译 trie / MMDB（§3.1）。
- [ ] 配置读取：等价的键值/SQLite 存储。
- 验收：按规则命中直连/代理/拒绝；大规则集下内存可控。

## M5 脚本层
- [ ] Lua 5.4 + 模块：`backend`(15 API)/`http`/`crypto`/`network`（§3.5）。
- [ ] 调用 ABI：`f(self,data)->(code,data)`；`self` 为 lightuserdata。
- [ ] JS（可选）：QuickJS/Goja 替代 JSC。
- 验收：等价的 trojan-backend.lua 可跑通。

## M6 多协议扩展
- [ ] SSR：SS crypto + protocol/obfs 插件（§6.12）。
- [ ] VMess/VLESS：报文编解码 + VLESS-Enc（BLAKE3+nonce）（§6.11/§6.2）。
- [ ] QUIC 系：Hysteria2/TUIC/MASQUE（§6.4/6.6/6.10），ngtcp2/nghttp3 等价物。
- [ ] WireGuard/AmneziaWG/Tailscale（§6.5）。
- [ ] 长尾：Brook/Snell/GOST/AnyTLS/OpenConnect/KCP（§6.7/6.8/6.13/6.14）。
- 验收：逐协议与官方客户端互通。

## 横切：并发 / 性能 / 生命周期
- [ ] 每组件一条串行队列 + onQueue 判定（§1.2）。
- [ ] 合并定时器（匹配/空闲）替代每流 timer。
- [ ] 延迟析构防重入（§4.9）。
- [ ] 缓冲层统一：可增长 buffer + 零拷贝交接（§2.8）。
- 验收：大并发下无锁竞争崩溃、内存平稳。

## 移植难度速判
| 模块 | 难度 | 说明 |
|---|---|---|
| TUN/lwIP 骨架 | 中 | Linux 直接用内核栈可简化 |
| Backend 框架 | 中 | 接口化后协议可并行开发 |
| SS/Trojan | 低 | 公开规范 + libsodium |
| QUIC 系 | 高 | ngtcp2/quiche 集成 |
| 规则引擎 | 中 | 可用现成 trie/SQLite/MMDB |
| 脚本层 | 低 | Lua 原生 + QuickJS |
| 自研协议(Sudoku/Mieru) | 高 | 需按本文线格式重写 |
