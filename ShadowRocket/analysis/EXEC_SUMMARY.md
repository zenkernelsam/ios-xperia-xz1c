# EXEC_SUMMARY — ShadowRocket PacketTunnel 引擎一页纸

## 是什么
一个 iOS NetworkExtension（NEExtensionProvider）代理引擎（arm64），承载 **25+ 代理协议**（SS/SSR/Trojan/VMess/VLESS/Hysteria2/TUIC/WireGuard/AnyTLS/MASQUE/Sudoku/Mieru…）+ 完整 DNS（DoH/DoT/DoQ/DoH3/ECH）+ 规则分流 + MITM + 脚本（Lua/JS）。全部实现集中在单个二进制，静态链入 lwIP/ngtcp2/OpenSSL/libsodium/Lua/KCP/GeoIP。

## 数据流（一条 TCP）
```
TUN 收包 → translateAndWritePackets → DLWTcpTunnel
  → lwIP(tcp_input 零拷贝 pbuf)
    → accept → DLWTcpStream（状态机）
      → 规则/DNS/fake-IP 决策
        → DLWBackend（按 server.type 从 28 类注册表选类；加解密）
          → DLWChainSocket（TLS/HTTP2/mux/连接池/多跳）
            → 出站
反向：backend 读 → 解密 → tcp_write → netif output → 回写 TUN
```

## 七个设计支柱（"紧凑 + 快"的来源）
1. **零拷贝**：lwIP pbuf ↔ NSData 双向引用计数桥（`cf_pbuf_custom_ref` / `dataWithPbuf:`）。
2. **双 lwIP**：主终结器 + 每服务器用户态栈（`DLWLwipContext`）。
3. **位掩码流状态机**：一个整数承载全部状态位 + 延迟 ACK 合并 + tag=(gen<<32|len)。
4. **单一后端契约**：`connect/handshake/read(state)/write/nextReadLength` + 28 类注册表 + 链式(depth≤9)/WS 包裹。
5. **cipher 统一派发**：一个函数覆盖全部 AEAD（AES-GCM/ChaCha20-Poly1305/AEZ/LEA/Deoxys/Rabbit）。
6. **规则四源自适应**：内存 Trie / SQLite 后缀走查 / dastrie 编译 trie / MMDB，按规模切换。
7. **并发模型**：每组件一条串行队列 + onQueue 判定 + 合并定时器 + 延迟析构。

## Fake-IP
36B 池（默认 198.18.0.0/15）；`+12`=DNS、`+16`=网关/控制、`+20`=黑洞；IPv6 伪地址内嵌 `"Shadowrocket"`+0xF0；域名↔伪IP 由 `DLWDNSContext` 反查。

## 扩展面
- Lua 5.4：`backend(15 API)/http/crypto/network`，调用 ABI `f(self,data)->(code,data)`。
- JS：JSC/WebKit（rewrite）。
- MITM：`DLWMitmItem`(CA/PKCS12) + 叶证书签发 + HTTP2 MITM 会话；重写 `DLWHTTPRewriteManager`。

## 移植要点（详见 PORT_CHECKLIST.md）
- **可复用**：加密(libsodium/OpenSSL)、SQLite、Lua、trie/MMDB。
- **需替代**：NetworkExtension→TUN/VpnService、Network.framework→自研 socket、JSC→QuickJS。
- **需重写**：25+ 协议后端（建议单内核 sing-box/Xray 替代）、自研协议(Sudoku/Mieru)按线格式重写。

## 交付物索引
`README.md`（总目录）· `PORT_SPEC.md`（规格书，48 小节）· `PORT_SPEC.symbols.md`（函数索引）· `PORT_CHECKLIST.md`（移植清单）· `notes.md`（日志）· `BACKENDS.md`/`CLASSES.md`（类/方法矩阵）· `.ida-mcp/raw/`（20093 函数语料）。
