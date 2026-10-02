# ShadowCore-Windows Ultimate Audit Ledger

Updated: 2026-10-02
Scope: `ShadowCore-Windows` only; `ShadowCore-Legacy` and `analysis` remain read-only evidence.

## Evidence policy

- `APPROVED`: formal Codex review with fingerprint, commands, and bounded acceptance criteria.
- `CLAIMED`: implementation/status evidence exists, but no separate Codex acceptance for that package.
- `PENDING`: current task or required evidence has not been delivered.

## Formal stage decisions

| Stage | Review | Current evidence | Status |
| --- | --- | --- | --- |
| W0 build/toolchain | R003 | Windows build and gate evidence | APPROVED |
| W1 data integrity/close contract | R005 | targeted regressions and gate | APPROVED |
| W2 independent interop | R007 | 39 named legs, 2 MiB, timeout self-test | APPROVED |
| W3 Wintun/system integration | R012 | two consecutive elevated PASS logs plus no-admin tests | APPROVED |
| W4 performance/footprint | — | task W4-001 assigned; no candidate delivered | PENDING |

## Protocol/package inventory

| Package/status heading | Codex status | Evidence source |
| --- | --- | --- |
|    A67 自主包 — `icmp-auto-reply` 默认回包 + `use-local-host-item-for-proxy` + parseGeneral 全审计收尾 | CLAIMED / audit pending | coordination/DEVIN_STATUS.md |
|    A44 自主包 — `DLWHTTP3Session` 全克隆（`type=="HTTP3"` 的 QUIC+nghttp3 CONNECT 会话 + `DLWTrustTunnel3Session` h3-ALPN 分支 + 注册表路由纠正） | CLAIMED / audit pending | coordination/DEVIN_STATUS.md |
|    A37+ 自主包 — 命名错误串全量复审（跨后端 `closeWithReason`/`failWithReason` 词汇表 vs 语料逐站点核对） | CLAIMED / audit pending | coordination/DEVIN_STATUS.md |
|    A43e 自主包 — XHTTP 三方言性能测量腿 + 量具暴露的四项真传输缺陷修复 | CLAIMED / audit pending | coordination/DEVIN_STATUS.md |
|    A43d 自主包 — XHTTP 命名错误串全量对齐（`closeWithReason` 词汇表逐站点克隆 + `<%@>`=server.uuid 插值 + sendmsg/cert/read_pkt 错误阶梯） | CLAIMED / audit pending | coordination/DEVIN_STATUS.md |
|    A43c 自主包 — XHTTP h3 方言（`DLWXHTTP3Socket` 全克隆 + 四条真 QUIC/H3 loopback 互通腿） | CLAIMED / audit pending | coordination/DEVIN_STATUS.md |
|    A43b 自主包 — XHTTP h2 方言（`DLWXHTTP2Socket` 全克隆 + 三模式真 TLS+h2 loopback 实证） | CLAIMED / audit pending | coordination/DEVIN_STATUS.md |
|    A43 自主包 — XHTTP h1 方言（`DLWXHTTPSession` + `DLWXHTTP1Socket` 全克隆 + VMess/VLESS `obfs=xhttp` 路由接通） | CLAIMED / audit pending | coordination/DEVIN_STATUS.md |
|    A42 自主包 — VMess/VLESS `obfs=h2|grpc`（`DLWHTTP2Session` 多流会话引擎克隆 + Go 独立 peer 五腿实证） | CLAIMED / audit pending | coordination/DEVIN_STATUS.md |
|    A41 自主包 — 命名错误串全量对齐（`closeWithReason`/`failWithReason` 词汇表逐后端克隆） | CLAIMED / audit pending | coordination/DEVIN_STATUS.md |
|    A40 自主包 — VMess `obfs=quic`（isSingleQuic socket type 4：QUIC 传输 + 强制 none 安全 + SHAKE 掩码关闭，quic-go 独立 peer 腿绿） | CLAIMED / audit pending | coordination/DEVIN_STATUS.md |
|    A39 自主包 — Snell `DLWSnellSession` 全克隆 + 记录帧会话 peer（独立互通六腿全绿） | CLAIMED / audit pending | coordination/DEVIN_STATUS.md |
|    A39b 收尾 — Snell 会话生命周期边界回归（`tcpSocketDidDisconnect` 语义定案） | CLAIMED / audit pending | coordination/DEVIN_STATUS.md |
|    A38 自主包 — mux 路由谓词全克隆 + mux.cool 保真修订（`setServer:`/`sessionClass`/`supportsMux` 逐位移植） | CLAIMED / audit pending | coordination/DEVIN_STATUS.md |
|    A37 自主包 — 通用 mux 层之 VMess/VLESS mux.cool 方言克隆（`supportsMux`→`DLWMuxSocket`→`DLWV2raySession`） | CLAIMED / audit pending | coordination/DEVIN_STATUS.md |
|    A36 自主包 — Snell `obfs=quic` 真 QUIC 传输克隆（`isSingleQuic`→`DLWQuicSocket` 单流通道） | CLAIMED / audit pending | coordination/DEVIN_STATUS.md |
|    A35 自主包 — Snell `usesQUICProxy` UDP 通道克隆（udp=2 QUIC 代理：首包密封绑定 + 后续裸 UDP 直通） | CLAIMED / audit pending | coordination/DEVIN_STATUS.md |
|    A34 自主包 — VMess 安全矩阵全克隆（aes-128-gcm / chacha20-poly1305 / none / zero + SHAKE128 长度掩码 + 尾随随机垫） | CLAIMED / audit pending | coordination/DEVIN_STATUS.md |
|    P1 可移植性审计与实证（Linux/macOS/Android/HarmonyOS 迁移面） | CLAIMED / audit pending | coordination/DEVIN_STATUS.md |
|    A33 自主包 — Lua（DLWLuaBackend 全克隆：vendored Lua 5.3 VM + http/crypto/network/backend 四 vendored 模块 + settings 全局 + wa_lua_on_* 回调契约 + SUPPORT/RESULT 状态机） | CLAIMED / audit pending | coordination/DEVIN_STATUS.md |
|    A32 自主包 — Sudoku（DLWSudokuBackend 全克隆：KIP 控制层 + record AEAD + 数独混淆 + HTTP mask，官方 SUDOKU-ASCII/sudoku Go peer 十配置矩阵实证） | CLAIMED / audit pending | coordination/DEVIN_STATUS.md |
|    A18 自主包 — AnyTLS（DLWAnyTLSBackend 全克隆：mux 帧 + padding scheme + UoT v2，sing-box 双腿实证） | CLAIMED / audit pending | coordination/DEVIN_STATUS.md |
|    A19 自主包 — ShadowsocksR（DLWSSRBackend + DLWSSRRelay 全克隆：48 方法表 / obfs×5 / proto 全家族 / auth_chain a–f，Python 独立实现对拍 19 腿全绿） | CLAIMED / audit pending | coordination/DEVIN_STATUS.md |
|    A20 自主包 — GFW.Press（DLWGFWPressBackend 全克隆：AES-192-CFB 帧式隧道 + CONNECT 握手 + http:// 首写改写，Go 独立 peer 实证） | CLAIMED / audit pending | coordination/DEVIN_STATUS.md |
|    A21 自主包 — Relay/Gost（DLWGostBackend 全克隆：TLV 握手 + 4 字节响应 + `[len][payload]` 数据报帧，Go 独立 peer 双腿实证） | CLAIMED / audit pending | coordination/DEVIN_STATUS.md |
|    A23 自主包 — TrustTunnel（DLWTrustTunnelBackend：HTTP2 子类 isTrustTunnel=1，`_udp2` authority + `TrustTunnel/1.0` UA + `[len:4BE][hdr][payload]` 数据报方言，Go peer 在线实证） | CLAIMED / audit pending | coordination/DEVIN_STATUS.md |
|    A22 自主包 — HTTP2/HTTP3（DLWHTTP2Backend 全克隆：真 HTTP/2 CONNECT 隧道 + UoT 数据报，x/net/http2 独立栈三腿实证） | CLAIMED / audit pending | coordination/DEVIN_STATUS.md |
|    A24 自主包 — TUIC/Juicity（DLWTUICBackend+DLWTUICSession 全克隆：QUIC 会话 + TLS-exporter 认证 + v4/v5/v0 命令层，sing-box 1.14.1 独立栈三腿实证） | CLAIMED / audit pending | coordination/DEVIN_STATUS.md |
|    A25 自主包 — Hysteria + Hysteria2（DLWHysteriaBackend/DLWHysteria2Backend 全克隆：HTTP/3+QPACK 认证 + v1 二进制握手 + UDP 分片重组 + salamander/xplus/wechat-video 混淆，sing-box 1.14.1 六腿实证） | CLAIMED / audit pending | coordination/DEVIN_STATUS.md |
|    A26 自主包 — WireGuard（DLWWireguardSocket/DLWWireGuardBackend 克隆：boringtun 同源引擎 + smoltcp 用户态栈 + reserved 字节戳 + xt_wgobfs 混淆，wireguard-go/gVisor 三腿实证 / **AmneziaWG**：jc/i1–i5 垃圾 + s1–s4 前缀 + h1–h4 别名（mac1 重算）+ ChaCha20 头部保护 + 随机尾，amneziawg-go/gVisor 独立栈三腿实证） | CLAIMED / audit pending | coordination/DEVIN_STATUS.md |
|    A27 自主包 — AmneziaWG（DLWAmneziaWGObfuscator/DLWJunkManager 全克隆：jc 随机垃圾 + i1–i5 标签生成器 + s1–s4 垃圾前缀 + h1–h4 类型别名含 mac1 重算 + ChaCha20-IETF 头部保护 + 随机尾 + v3 配置，amneziawg-go/gVisor 独立栈三腿实证） | CLAIMED / audit pending | coordination/DEVIN_STATUS.md |
|    A28 自主包 — Mieru（DLWMieruBackend/DLWMieruSession/DLWMieruCipher/DLWMieruTrafficPattern 全克隆：分段可靠传输 + XChaCha20-Poly1305 + PBKDF2 时间盐 + 隐式/无状态 nonce + ARQ + 流量整形，mita v3.37.0 四腿实证） | CLAIMED / audit pending | coordination/DEVIN_STATUS.md |
|    A29 自主包 — SSH（ssh_session 全克隆：SSH-2.0 banner `ssh_session_1.0` + 完整 KEX/密码套件 + password/PEM/OpenSSH 双认证 + direct-tcpip 信道 + BadVPN-udpgw 双方言 + hpkp 钉扎，golang.org/x/crypto/ssh 独立栈六腿实证） | CLAIMED / audit pending | coordination/DEVIN_STATUS.md |
|    A30 自主包 — OpenConnect/AnyConnect（DLWOpenConnectBackend/DLWOpenConnectSocket/DLWOpenConnectXMLParser 全克隆：TLS → aggregate-auth XML → CONNECT → CSTP 帧 + smoltcp IP 栈，ocserv 1.1.3 真服务端六腿实证） | CLAIMED / audit pending | coordination/DEVIN_STATUS.md |
|    A31 自主包 — MASQUE（DLWMasqueBackend 全克隆：Cloudflare 式 cf-connect-ip —— H3 extended CONNECT + QUIC DATAGRAM 承载 IP 包 + ROUTE_ADVERTISEMENT capsule + H2 fallback，quic-go http3 / Go http2 独立栈九腿实证） | CLAIMED / audit pending | coordination/DEVIN_STATUS.md |
|    A17 自主包 — Shadowsocks UDP-over-TCP（UoT v1/v2，替换原生 UDP，sing-box 双腿实证） | CLAIMED / audit pending | coordination/DEVIN_STATUS.md |
|    A16 自主包 — Snell v1–v5 `obfs=http`/`tls` + selfTLS 传输层接通（11 腿实证） | CLAIMED / audit pending | coordination/DEVIN_STATUS.md |
|    A15 自主包 — Shadowsocks obfs 全矩阵接通（http/h1/cdn/httpupgrade/tls/websocket/wss/ssl 八腿实证） | CLAIMED / audit pending | coordination/DEVIN_STATUS.md |
|    A14 自主包 — VMess·VLESS `obfs=http`（flag 0x10）接通（vs Xray 两腿全过，修复死锁） | CLAIMED / audit pending | coordination/DEVIN_STATUS.md |
|    A13 自主包 — VMess·VLESS `websocket`/`httpupgrade`/`?ed=` 接通（vs Xray 五腿全过） | CLAIMED / audit pending | coordination/DEVIN_STATUS.md |
|    A12 自主包 — `DLWWSBackend` 真 WebSocket 帧层（RFC 6455 客户端）+ Trojan `websocket`/`httpupgrade` 接通 | CLAIMED / audit pending | coordination/DEVIN_STATUS.md |
|    A11 自主包 — 共用 HTTP 请求 obfs 层（`httpRequstWrap`/`httpResponseParse` 克隆）+ Brook ws/websocket/wss 接通 | CLAIMED / audit pending | coordination/DEVIN_STATUS.md |
|    A10 自主包 — Brook（`DLWBrookBackend` 克隆：mode-8 SS chunk + HKDF-brook + 时间戳奇偶头） | CLAIMED / audit pending | coordination/DEVIN_STATUS.md |
|    A9 自主包 — Snell session 流（cmd 5，`usesSessionCrypto` 全克隆；修正 v2 语义） | CLAIMED / audit pending | coordination/DEVIN_STATUS.md |
|    A8 自主包 — Socks5/SSocks5 + HTTP/HTTPS 出站代理（`DLWSocksBackend`/`DLWHTTPBackend` 克隆） | CLAIMED / audit pending | coordination/DEVIN_STATUS.md |
|    A7 自主包 — Snell v6 `v6Mode` 0（shaped，`sub_1001585CC` mode-0 全克隆） | CLAIMED / audit pending | coordination/DEVIN_STATUS.md |
|    A6 续自主包 — Snell v6 `v6Mode` 1/2（`sub_1001585CC` 克隆） | CLAIMED / audit pending | coordination/DEVIN_STATUS.md |
|    A6 自主包 — Snell v1–v5（DLWSnellBackend 克隆） | CLAIMED / audit pending | coordination/DEVIN_STATUS.md |
|    A5 自主包 — DoH（DLWDohSocket 克隆：HTTP/1.1 + HTTP/2） | CLAIMED / audit pending | coordination/DEVIN_STATUS.md |
|    A4 自主包 — VLESS UDP（UoT 帧式） | CLAIMED / audit pending | coordination/DEVIN_STATUS.md |
|    A3 自主包 — Trojan UDP（`cmd 0x03` UDP ASSOCIATE） | CLAIMED / audit pending | coordination/DEVIN_STATUS.md |
|    A2 自主包 — VMess UDP（`CMD_UDP` 数据报通道） | CLAIMED / audit pending | coordination/DEVIN_STATUS.md |
|    A1 自主包 — `gw:80` 控制信道（DLWTunnelControlDispatcher 克隆） | CLAIMED / audit pending | coordination/DEVIN_STATUS.md |
|    W3-001 交付（Windows TUN/Wintun — 免权限项全部完成，真网卡腿待用户一次管理员运行） | CLAIMED / audit pending | coordination/DEVIN_STATUS.md |
|    W2-001 交付（独立互通量具固定 + 量具可信验证） | CLAIMED / audit pending | coordination/DEVIN_STATUS.md |
|    W1-001 交付（R003-F01 + W1 findings 定向复核） | CLAIMED / audit pending | coordination/DEVIN_STATUS.md |
|    W1 findings 定向回归对照（均有定向用例，非仅依赖全量计数） | CLAIMED / audit pending | coordination/DEVIN_STATUS.md |
|    W1 验证证据（2026-09-22） | CLAIMED / audit pending | coordination/DEVIN_STATUS.md |
|    W1 改动摘要（均含回归测试） | CLAIMED / audit pending | coordination/DEVIN_STATUS.md |
|    A45 — `DLWDoqSocket` clone (DoQ + DoH3) — WORKING checkpoint | CLAIMED / audit pending | coordination/DEVIN_STATUS.md |
|    A46 — `DLWDNSCryptSocket` clone (DNSCrypt) — WORKING checkpoint | CLAIMED / audit pending | coordination/DEVIN_STATUS.md |
|    A47 — DLWDNSQuery/DLWDNSResult/DLWDNSContext resolver machine (decoded) | CLAIMED / audit pending | coordination/DEVIN_STATUS.md |
|    A47 tail — perf leg + portability (this turn) | CLAIMED / audit pending | coordination/DEVIN_STATUS.md |
|    A48 — `DLWDNSIPv6Probe` + `updateIPv6Preference` (IPv6 probe machine) | CLAIMED / audit pending | coordination/DEVIN_STATUS.md |
|    A49 — dnsSockets pool (committed) | CLAIMED / audit pending | coordination/DEVIN_STATUS.md |
|    A49 perf leg | CLAIMED / audit pending | coordination/DEVIN_STATUS.md |
|    A50 — systemDNSServers + mergeDNSServers (committed) | CLAIMED / audit pending | coordination/DEVIN_STATUS.md |
|    A51 — queryWithHost dispatch: named servers, mDNS, proxy arm, fallback re-dispatch (committed) | CLAIMED / audit pending | coordination/DEVIN_STATUS.md |
|    A52 — resolve: options bit-map + cacheKey + resolve_auto tail (committed) | CLAIMED / audit pending | coordination/DEVIN_STATUS.md |
|    A53 — clone isProxyOverHost / hasNewProxy / isDirect + the type-0 assignServers skip | CLAIMED / audit pending | coordination/DEVIN_STATUS.md |
|    A54 - fake-IP `_dummyMap`: persistent bidirectional map + wrap-evict + ttl-1 wire answer | CLAIMED / audit pending | coordination/DEVIN_STATUS.md |
|    A56 — clone `sub_1000DE874` (the packet-path dispatcher) + `[Host]`/`always-real-ip`/rule-aware writer — DONE | CLAIMED / audit pending | coordination/DEVIN_STATUS.md |
|    A57 — clone `dnsSocket:didConnectToServer:` (the `allowDNSProbe` connect probe) — DONE | CLAIMED / audit pending | coordination/DEVIN_STATUS.md |
|    A58 — clone `DLWInterfaceManager` network-path state → `IfaceState` + probe rekey — DONE | CLAIMED / audit pending | coordination/DEVIN_STATUS.md |
|    A59 — clone `resolve:options:` — `[Host]` consult, option bits `0x02`/`0x08`, cache reprieve — DONE (`0f72b917`) | CLAIMED / audit pending | coordination/DEVIN_STATUS.md |
|    A60 — clone `DLWDNSQueryScheduler` retry engine — 1.5s ticks, UDP resend, no-retry fallback — DONE | CLAIMED / audit pending | coordination/DEVIN_STATUS.md |
|    A61 — clone `resolveLocal:`/`syslibResolve:` — `.local` append, family-gated head, preferIPv6 nil-collapse — DONE (`f7b680c6`) | CLAIMED / audit pending | coordination/DEVIN_STATUS.md |
|    W3-001 免权限验证清单（本轮复核） | CLAIMED / audit pending | coordination/DEVIN_STATUS.md |
|    Perf leg — resolver throughput (evidence-chain tail) | CLAIMED / audit pending | coordination/DEVIN_STATUS.md |
|    A66 — `DLWDohSocket` version negotiation + `alt-svc` h3 upgrade machine | CLAIMED / audit pending | coordination/DEVIN_STATUS.md |
|    A65 — `DLWEDNSClientSubnet` — EDNS client-subnet on every socket write | CLAIMED / audit pending | coordination/DEVIN_STATUS.md |
|    A64 — h3→h2 transport fallback (`h3-fallback`) | CLAIMED / audit pending | coordination/DEVIN_STATUS.md |
|    A63/A63b — reserved-answer two-side split + packet-timeout cache serve | CLAIMED / audit pending | coordination/DEVIN_STATUS.md |
|    A62 — 2025-* — low-power DNS stale cache | CLAIMED / audit pending | coordination/DEVIN_STATUS.md |
|    A68 — 2025-* — [Proxy Group]/[Proxy] conf parse + named-chain registry | CLAIMED / audit pending | coordination/DEVIN_STATUS.md |
|    A68b — DLWChainBackend transport (`dial_over` rides the forward hop) | CLAIMED / audit pending | coordination/DEVIN_STATUS.md |
|    A68c — TLS-wrap arm corrections (`tlsPeer`/preTLS/`supportsPluginMux`) | CLAIMED / audit pending | coordination/DEVIN_STATUS.md |
|    A68d — `DLWDobSocket` DNS-over-proxy (chain + preTLS + DoT frame) | CLAIMED / audit pending | coordination/DEVIN_STATUS.md |
|    A68d-r/A69 — hasNewProxy gate + uppercase group items + group accessors | CLAIMED / audit pending | coordination/DEVIN_STATUS.md |
|    A69 — `DLWGroupTester` — probe engine + live group selection | CLAIMED / audit pending | coordination/DEVIN_STATUS.md |
|    A70 — `serverWithName:` bound-server dispatch — per-flow backend pick | CLAIMED / audit pending | coordination/DEVIN_STATUS.md |
|    A70b — group-as-default chase (4695b91a) | CLAIMED / audit pending | coordination/DEVIN_STATUS.md |
|    A71b — mux-over-mKCP interop fix + Xray verification (e9906348) | CLAIMED / audit pending | coordination/DEVIN_STATUS.md |
|    A71c — mKCP partial-write semantics + perf loopback green (694364d3) | CLAIMED / audit pending | coordination/DEVIN_STATUS.md |
|    A72 — kcptun dialect (DLWKcpSession) — committed f6e871a3 | CLAIMED / audit pending | coordination/DEVIN_STATUS.md |
|    A73a — TCP deferred-consult sniff layer, pure slice (commit 3b371e04) | CLAIMED / audit pending | coordination/DEVIN_STATUS.md |
|    A73b — deferred-consult pending flows (commit 9623b0ca) | CLAIMED / audit pending | coordination/DEVIN_STATUS.md |
|    A73c — rejectWithResult: typed responses + 0x4000 swallow (commit f21c13b3) | CLAIMED / audit pending | coordination/DEVIN_STATUS.md |
|    A73c-tail — `redirect:` canned 302/307 (commit 217e4645) | CLAIMED / audit pending | coordination/DEVIN_STATUS.md |
|    A73d — `rewriteRequestWithUrl:` + `replaceRequestWithHost:path:hop:` (commit 09d93777) | CLAIMED / audit pending | coordination/DEVIN_STATUS.md |
|    A74 — HTTP pipeline re-consult (`processPipelineLocalData:`) | CLAIMED / audit pending | coordination/DEVIN_STATUS.md |
|    A75 — proxy-intercept address (fake-IP base+3): HTTP proxy emulation on TUN | CLAIMED / audit pending | coordination/DEVIN_STATUS.md |
|    A75b — mapped-v6 accept arm + graceful invalid-pool close — committed c55565b9 | CLAIMED / audit pending | coordination/DEVIN_STATUS.md |
|    A76 — pretend_tcp clone: SYN hold-and-bind for any port — committed d419d360 | CLAIMED / audit pending | coordination/DEVIN_STATUS.md |
|    A77 — dispatch-layer TCP reset + echo-back arms — committed e1420b83 | CLAIMED / audit pending | coordination/DEVIN_STATUS.md |
|    A78 — UDP flow close answers: `rejectPacket:type:1` on timeout and remote end — working tree | CLAIMED / audit pending | coordination/DEVIN_STATUS.md |
|    A80 — IPv6 UDP demux + handlePacket: clone (commit 848735da) | CLAIMED / audit pending | coordination/DEVIN_STATUS.md |
|    A81 — LwipRouteManager unrouted arm (commit f26a75e8) | CLAIMED / audit pending | coordination/DEVIN_STATUS.md |
|    A82 — SideStore compatibility bounce (commit 2dcdff58) | CLAIMED / audit pending | coordination/DEVIN_STATUS.md |
|    A83 — Tailscale data plane / demux claim (commit 9dd21899) | **FINDING R013-F01 (P1): data plane absent; demux only** | coordination/REVIEW_FEEDBACK.md#R013
|    A84 — UDPSocketRelayEnabled arm + maxClients unset semantics (commit 9186a453) | CLAIMED / audit pending | coordination/DEVIN_STATUS.md |
|    A85 — `packetWithHeader:` reply-path header inheritance + STUN packet patch (commit d7b9019d) | CLAIMED / audit pending | coordination/DEVIN_STATUS.md |
|    A86 — `DLWUdpSocket` death semantics + `pendingPackets` (commit 8314dab5) | CLAIMED / audit pending | coordination/DEVIN_STATUS.md |
|    A87 — L3 connect-timeout clamp (DLWChainSocket.connectToAddress:server:withTimeout:) | CLAIMED / audit pending | coordination/DEVIN_STATUS.md |
|    A88 — DLWChainServer global chain proxy (HTTP CONNECT + SOCKS5) | CLAIMED / audit pending | coordination/DEVIN_STATUS.md |
|    A90 — VLESS XTLS Vision (`xtls` int + `flow` + `GCDXTLSParser`/`VLESS_VISION` port) | CLAIMED / audit pending | coordination/DEVIN_STATUS.md |
|    A91 — `sni=off|nosni` → `SSLPeerNameOff` arm (generic TCP TLS) | CLAIMED / audit pending | coordination/DEVIN_STATUS.md |
|    A92 — TLS record fragmentation (`fragment=` → `GCDSSLFragment` type 2) | CLAIMED / audit pending | coordination/DEVIN_STATUS.md |
|    A93 — TLS session resumption (GCDSSLSessionCache / UseSessionReused) | CLAIMED / audit pending | coordination/DEVIN_STATUS.md |
|    A94 — TLS certificate pin (GCDAsyncSocketSSLPinSHA256 / hpkp) | CLAIMED / audit pending | coordination/DEVIN_STATUS.md |

## Current audit debt

- A18–A94 and later inbound/DNS/rules/TLS additions have implementation notes and peer tests, but no package-level Codex acceptance yet.
- Performance claims must be measured with a fixed Windows harness and separated from the Mac `ShadowCore-Legacy`/ptcall numbers.
- The final report is not complete until every inventory row is either accepted with evidence or marked with a stable finding and next action.

