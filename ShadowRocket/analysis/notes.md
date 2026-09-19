# ShadowRocket 2.2.92 逆向笔记（工作文档）

> 目标：理解 PacketTunnel 引擎架构 → 评估跨平台移植可行性
> 范围约束：只分析 `ShadowRocket/` 目录内内容，其他项目目录不碰
> 状态：解包完成 ✅ | IDA 加载中 | MCP(py_val) 辅助分析待启动

---

## 0. 样本信息

| 项 | 值 |
|---|---|
| 版本 | 2.2.92 |
| Bundle ID | com.liguangming.Shadowrocket |
| 打包格式 | .tipa (zip 格式 IPA) |
| 主二进制 | Payload/Shadowrocket.app/Shadowrocket (8.1MB, arm64, cryptid=0) |
| 引擎二进制 | PlugIns/PacketTunnel.appex/PPacketTunnel → **PacketTunnel** (8.9MB, arm64, cryptid=0) |
| 主程序 ObjC 类数 | 220 |
| 引擎 ObjC 类数 | 220+ DLW* 类（协议实现载体） |
| 引擎全局 C 符号 | ~2949 |

## 1. 已确认的技术事实

### 1.1 架构分层（从符号分布推断）

```
┌─────────────────────────────────────────┐
│ 主程序 Shadowrocket (UI)                │
│ 220 ObjC 类, 配置管理, 220+ DLW* 类     │
└────────────────┬────────────────────────┘
                 │ App Group / XPC
┌────────────────▼────────────────────────┐
│ PacketTunnel Extension (NetworkExtension)│
│                                          │
│  ┌──────────────────────────────────┐   │
│  │ Lua VM (lua_newstate...)         │   │
│  │  - trojan-backend.lua            │   │
│  │  - http-backend.lua              │   │
│  │  - lightsword-backend.lua        │   │
│  └──────────────────────────────────┘   │
│  ┌──────────────────────────────────┐   │
│  │ JS Engine (runtime.js + JSC)     │   │
│  │  - rewrite 规则处理              │   │
│  └──────────────────────────────────┐   │
│  ┌──────────────────────────────────┐   │
│  │ wireguard-go port (C symbols)    │   │
│  │  _tunnel_new/free, _disco_*      │   │
│  └──────────────────────────────────┘   │
│  ┌──────────────────────────────────┐   │
│  │ QUIC/Tailscale/Masque 栈         │   │
│  │  ngtcp2, magicsock, derp         │   │
│  └──────────────────────────────────┘   │
└───────────────────────────────────────────┘
```

### 1.2 协议覆盖（从 DLW* 类名确认）

| 类前缀 | 协议 | 状态 |
|---|---|---|
| DLWSSBackend | Shadowsocks (含 AEAD) | 确认 |
| DLWSSRBackend/DLWSSRRelay | ShadowsocksR | 确认 |
| DLWTrojanBackend | Trojan | 确认 |
| DLWVmessBackend | V2Ray VMess | 累，待IDA |
| DLWVlessEnc... | VLESS Encryption | 待IDA |
| DLWHysteriaBackend | Hysteria(2?) | 待IDA |
| DLWTUICBackend | TUIC v5 | 待IDA |
| DLWWireGuardBackend | WireGuard | 确认 |
| DLWAmneziaWG* | AmneziaWG (混淆WG) | 确认 |
| DLWAnyTLSBackend | AnyTLS (2024新协议) | 确认 |
| DLWMasqueBackend | MASQUE (HTTP/3 CONNECT-UDP) | 确认 |
| DLWMieruCipher/Session | Mieru | 硅认 |
| DLWSudokuBackend | Sudoku (2025新协议) | 确认 |
| DLWTailscaleSocket | Tailscale | 确认 |
| DLWKcpSession/DLWMkcpConnection | KCP / mKCP | 确认 |
| DLWChainBackend | 链式代理 | 等待IDA |
| DLWUoTBackend | UDP over TCP | 确认 |
| DLWSSHBackend | SSH 隧道 | 确认 |
| DLWBrookBackend | Brook | �确認 |
| DLWGostBackend | GOST | 确认 |
| DLWSnellBackend | Snell v4? | 待IDA |
| DLWCloakObfs | Cloak 混淆 | 确认 |
| DLWDNSCrypt* | DNSCrypt | 确认 |
| DLWDoH/DoQ/DoT Sockets | DNS over HTTPS/QUIC/TLS | 确认 |
| DLWScript*Engine | JS 脚本引擎 (JSC + WebKit) | 确认 |
| DLWHTTPRewriteManager | HTTP 重写规则 | 累，待IDA |

**协议覆盖度：约 25+ 种，2024-2025 新协议跟进极快（AnyTLS 2024.11 发布，Sudoku 2025 新出，都已有实现）** 这说明开发者在持续跟进。

### 25. 具体案例:

| 组件 | 说明 |
|---| typos inevitable |
| Brotli/Zstd | 压缩 |
| FMDB | SQLite 封装 |
| lwIP | TCP/IP 用户态栈 |
| MMDB (GeoLite2) | 分流数据库 |
| ngtcp2/nghttp3 | QUIC 栈 |
| OpenSSL (custom wrapper) | TLS 栈 (支持 ECH, REALITY) |
| wireguard-go | WG 实现 |
| lua | Lua 5.4 VM |
| JavaScriptCore | JS 引擎 |
| h2o? | HTTP/2? 待确认 |
| KCP | 快速可靠传输 |
| mieru | 自定义协议 |
| tailscale | Tailscale 客户端 |
| suckup (Masque) | MASQUE |

### 1.4 修复待确认事项
- [ ] `DLWPacketTunnelProvider` 主调度入口
- startTunnelWithOptions:runtimeConfiguration:completionHandler:
- [ ] Lua 桥接 API 全貌
- [ ] JS 引擎与 Lua 引擎分工边界
- [ ] DLT* 和 DLW* �DLT* 类的关系
- [ ] DLWBackend 类体系
- DLWBackend → DLWBackendAddress/TLSConfig
- DLWSSBackend / DLWTrojanBackend / ... 各协议会话类
- [ ] 分流规则引擎（DLWRuleManager 等）

## 1.5 移植可行性初判

- iOS 独有：NetworkExtension 框架，App Group 传递配置，JavaScriptCore(系统框架)
(JavaScriptCore 系统框架, 非三方)，JavaSavvyScript...
- 移植到 Linux: lwIP → 直接用内核 TUN/TAP
  - Lua/JSC → Lua 原生可用；JSC → QuickJS 或者 Goja (Go) 或者... 
  - rewrite 规则 → 对照 DLWHTTPRewriteManager 逆向后重新实现
- 移植到 Android: VpnService + tun2socks
  - C 层可复用（lwIP、ss-libev 静态库）
  DLW* ObjC 层需要重写
  - DLW* ObjC 层 → 需要重写为 Kotlin/Java/C++
  - JS 引擎 → QuickJS 或 V8 / Hermes
- � corruption of notes...

---

## 2. IDA 分析日志

### 2025-09-18 19:44 解包完成
- 已确认 4 个 appex + 主程序, 全部 cryptid=0
- PacketTunnel 二进制 8.9MB, ~2949 C 符号 + 220 DLW* ObjC classes
- Lua 桥 API: `backend.get_uuid/get_proxy_type/...write/free` (从 trojan-backend.lua 可见)
- 已知 wa_sudoku_* 函数 61 个（自研协议" Sudoku"的实现）

### TODO next session
- IDA 打开 PacketTunnel
- 优先看 DLWPacketTunnelProvider startTunnelWithOptions
- 顺着 DLWBackend 体系拆协议调度
- Lua 桥 C API 全貌
- 对照 shadowsocks-libev 源码验证
- 写移植清单

---

## 3. IDA 深度分析结果

> 接手分析师补充（在 IDA Pro/MCP 上完成）。imagebase 0x100000000。

### 3.1 F**ke-IP 机制（完整）**

**全局结构** `xmmword_100801428`（36 字节，可写 .data，运行期填充）
- `sub_100045F34()` 仅返回 `&xmmword_100801428`（指针）
- 填充函数 `sub_100046034`：从 `NSUserDefaults suite`（app group）读 key **`group.com.liguangming.FakeIPRange`**，交给解析器 `sub_100045FA0`；为空则默认 **`198.18.0.0/15`**（RFC2544 基准测试网段）
- 解析器 `sub_100045D50(range, out)`：`"a.b.c.d/n"` → `inet_pton` + mask；校验网段落在合法范围表 `unk_10055F09C` 内
- 结构布局（已验证）
  - `+0`  base IP（网络序，如 198.18.0.0，`bswap32`）
  - `+4`  mask（`-1 << (32-n)`）
  - `+8/+12/+16/+20` = base+{1,2,3,4}（`xmmword_10055F080=[1,2,3,4]`，vaddq 预计算 4 个连续地址：网关/DNS/保留）
  - `+16` = **fake-网关地址**（`*((_DWORD*)p+4)`，用于判定"发往网关自身"→直连）
  - `+24` = base+5；`+28` = 末地址(broadcast)；`+32` = 前缀长度(n)（字节）
- 格式化 `sub_1000461EC`：`bswap32(base)` → `"::ffff:0:%x:%x"`（构造 lwIP 用的 IPv4-mapped IPv6 伪造地址）；`sub_100046144` → `"%@/%u"`
- **判定**：`(mask & peer_addr) == base` → 命中 fake-IP；随后 `-[DLWDNSContext domainOfAddress:]` 反查域名
- **反向映射**：DNS 劫持时把 域名→伪造IP 存入 `DLWDNSContext`（`saveIp:domain:type:ttl:`），TCP accept 时用 `domainOfAddress:` 还原

### 3.2 TCP 数据路径（完整链路）

```
TUN 收包 → translateAndWritePackets: → [DLWTcpTunnel inputPacket:]
  └─ dispatch_async → sub_1000BA488 (block)
       └─ objc_msgSend(pkt,"cf_pbuf_custom_ref") → pbuf
       └─ (*(self+184))(pbuf, self+24)   // lwIP netif->input 回调，self+24 是 netif 结构
            └─ lwIP tcp_input → tcp_accept 回调 → -[DLWTcpTunnel acceptTcp:error:]
                 ├─ 提取 peer 地址；命中 fake-IP 段 → DLWDNSContext.domainOfAddress:
                 ├─ 命中 fake-网关(+16) → flags=1024(直连)
                 └─ new DLWTcpStream initWithTCP:host:maxReadLength:flags: → streams[uuid]=...
                      └─ startWithDomain:  (DLWScriptStream 继承链)
                           └─ connectToProxyHost:onPort:server:
                                ├─ [DLWRuleManager resolvePtrWithDomain:]  (域名改写)
                                ├─ [self backend] → -[DLWBackend backendConnectWithHost:onPort:isConnect:]
                                ├─ [self remote] (DLWChainSocket) setServer: + connectToHost:onPort:withTimeout:
                                └─ sink/supportsL3 分支 → lookupHost:port:
```

**关键类层次**：`DLWBaseStream`（backend/remote/flags，setBackend:/setRemote:）→ `DLWScriptStream`（脚本/规则/MITM/HTTP 解析）→ `DLWTcpStream`（lwIP pcb，MITM，HTTP1/2 pipeline）。

**传输层**：`DLWChainSocket`（统一 socket 抽象）→ 内部 `DLWTcpSocket`(NWTCPConnection) / `DLWUdpSocket`；能力：`startTLS:`/`maybeStartTLS`/`tlsSettingsForTcpSocket:`、`switchToHTTP2`、`supportsMux`、`writeChainConnectData`/`writeChainAuthData`（链式代理隧道头）、`fastOpenEnabled`(TFO)、`forwardingTargetForSelector:` 透明转发。

**netif 初始化** `-[DLWTcpTunnel setupNetIf]`：`netif_add(self+24, ip=0x010012C6, mask=0xFFFFFF,...)` + `netif_set_pretend_tcp(1)` + IPv6 `2001:c0a8:2b01::1`；两个 listener（IPv4 `tcp_new_ip_type(0)` / IPv6 `tcp_new_ip_type(6)`，backlog 255）。

### 3.3 UDP 数据路径

```
-[DLWUdpTunnel handlePacket:] → [DLWUdpTunnel inputPacket:] (异步)
  ├─ isValidPacket 校验；提取 dst ip/port(from/to)
  ├─ STUN 探测：识别 magic 0x2112A442(1118048801)+type 7168 → fakeStunPacket:fakeIp: (回伪造响应，防 NAT 探测)
  ├─ allowPorts / [DLWRuleManager allowUdpPort:] 过滤，否则 rejectPacket:type:
  ├─ isFakeIp(dst) → domainOfAddress: 还原域名
  │    ├─ relayEnabled → prepareRelayPacket:host:port:sport:isDomain:
  │    └─ 否则 sendPacket:domain:port:sport:options:(36)
  └─ 直接IP：relayEnabled→prepareRelayPacket: 否则 sendPacket:host:ip:port:sport:server:quicMatched:
       └─ DLWUDPTunnelSession(原生 UDP socket) / relaySocket
```
**DNS**：dport 53 → `DLWDNSTunnel`（独立，见 3.6）。UDP NAT/会话表按 `relayKeyWithHost:port:sport:`，闲置超时 `activeTimeout`+`idleTimer`。

### 3.4 Backend 工厂 / 调度（关键发现）

**注册表**：`+[DLWBackend initialize]` 用 `dictionaryWithObjects:forKeys:count:(28)` 建立静态字典 `qword_100801548`：**type 字符串 → 具体 Backend 类**

| type | 类 | type | 类 |
|---|---|---|---|
| Shadowsocks | DLWSSBackend | Hysteria | DLWHysteriaBackend |
| ShadowsocksR | DLWSSRBackend | Hysteria2 | DLWHysteria2Backend |
| Vmess | DLWVmessBackend | TUIC | DLWTUICBackend |
| VLESS | DLWVmessBackend | Juicity | DLWTUICBackend |
| HTTP/HTTPS | DLWHTTPBackend | Mieru | DLWMieruBackend |
| HTTP2/HTTP3 | DLWHTTP2Backend | WireGuard | DLWWireGuardBackend |
| Socks5/SSocks5 | DLWSocksBackend | SSH | DLWSSHBackend |
| Trojan | DLWTrojanBackend | AnyTLS | DLWAnyTLSBackend |
| GFW.Press | DLWGFWPressBackend | OpenConnect | DLWOpenConnectBackend |
| Lua | DLWLuaBackend | TrustTunnel | DLWTrustTunnelBackend |
| Snell | DLWSnellBackend | MASQUE | DLWMasqueBackend |
| Relay | DLWGostBackend | Sudoku | DLWSudokuBackend |
| Brook | DLWBrookBackend | | |

**工厂** `+[DLWBackend backendWithServer:delegate:depth:]`：
1. `depth>=9` → 递归上限，返回 nil（链式深度限制）
2. 校验 `server` 是 `DLWServer`；`server.type` 在注册表查类
3. 若 `delegate` 不是 `DLWChainBackend` 且 `server.forward` 存在 → `DLWChainBackend initWithServer:forward:delegate:depth:`（前向/链式）
4. 否则 `initWithServer:delegate:`；若 `server.supportsWebsocketTLS:` → `DLWChainBackend websocketChainWithBackend:usingTLS:`（WS 套一层）
- 另入口：`+[DLWBackend backendWithServer:group:delegate:]`（分组选择）
- **注意**：引擎内**没有** `ss:// trojan://` 之类的 scheme 字符串（已全局搜索确认）——scheme 解析在**主 app**；引擎只认 `server.type` 名称。

**DLWBackend 基类方法族**（`entity_query filter "DLWBackend *"`，68 个）：生命周期/属性：`initWithServer:delegate:`、`backendConnectWithHost:onPort:isConnect:`、`backendHandshake`、`backendReadData:state:`、`backendWriteData:`、`backendNextReadLength`、`backendHasFailed`、`writeProxyWithBytes:length:`、`writeProxyWithData:startWriting:`、`httpRequstWrap:host:`/`httpResponseParse:length:processed:`、`sslContextWithSettings:`、`ALPN`、`finalHost/finalPort`、`tlsWrap`、`switchingProtocols`、`canSwitchToHTTP2`、`shouldCloseGracefully`、`policyFeedback`、`quicMatched`、`usesUDPTransport`、`flags`。子类 `DLWSSBackend`：`backendHandshake`/`backendReadData:state:`/`backendWriteData:`/`handshakeBuffer:`/`backendTlsSettings`。

### 3.5 Lua 桥（完整 API 表）

**VM 初始化** `sub_1000AF358(user, password, method, file)`：`luaL_newstate` → `luaL_openlibs` → 注册 4 个原生模块：
- `http`    = `sub_10005BD48`
- `crypto`  = `sub_1000D2300`
- `network` = `sub_10014D540`
- `backend` = `sub_100151084`
再注入全局 `settings = {user, password, method}`，最后 `luaL_loadfilex`+`lua_pcallk` 执行脚本。

**`backend` 模块**（`sub_100151084`，luaL_Reg 表 `off_10071C738`）：

| Lua 函数 | C 实现 | 说明 |
|---|---|---|
| set_flags / get_flags | sub_100150848 | 读写 backend.flags（SUPPORT 位）|
| set_counter / get_counter | sub_1001508C4 | 计数器 |
| get_uuid | sub_100150940 | 连接 UUID |
| get_proxy_type | sub_1001509E0 | 代理类型(HTTP/SOCKS 等) |
| get_address_type | sub_1001509FC | IPV4/INVALID/DOMAIN/IPV6 |
| get_address_host | sub_100150ADC | 目标域名/IP 字符串 |
| get_address_bytes | sub_100150B7C | 目标地址原始字节 |
| get_address_port | sub_100150CC0 | 目标端口 |
| get_method_bytes | sub_100150D0C | cipher method 字节 |
| get_password_bytes | sub_100150DE4 | 密码字节 |
| write | sub_100150EBC | 向 socket 写数据 |
| free | sub_100150F94 | 释放 buffer |
| debug | sub_100150FFC | 调试打印 |

**枚举常量**（脚本用）：`ADDRESS{IPV4=1,INVALID=2,DOMAIN=3,IPV6=4}`；`PROXY{NONE=0,HTTP_PLAIN=1,HTTP_TUNNEL=2,SOCKS_TUNNEL=3,REWRITE_LOCAL=4,REWRITE_302=5,REWRITE_REJECT=6,REWRITE_PROXY=7}`；`SUPPORT{NONE=0,TLS=1,DIRECT_WRITE=2,DIRECT_READ=4}`；`RESULT{ERROR=-1,SUCCESS=0,IGNORE=1,CLOSE=2,HANDSHAKE=3,DIRECT=4}`。
调用点：`-[DLWLuaBackend backendExecuteMethod:context:data:code:]`、`backendConnectWithHost:onPort:isConnect:`、`backendReadData:state:`、`backendWriteData:`。

**`crypto` 模块**（`sub_1000D2300`，多张元表：hash/cipher/rand/key/cert）：hash/cipher 对象族 `__tostring/__gc/final/tostring/update/reset/clone`（`sub_1000D28F4`+）；`bytes/pseudo_bytes/add/seed/status/load/write/cleanup`（随机与流，`sub_1000D3A0C`+）；`generate/read/from_pem`（key）、`__tostring/__gc/write/to_pem`、`__gc/from_pem/pubkey`、`__gc/add_pem/verify_pem`（证书）。

**`network` 模块**（`sub_10014D540`）：`htons htonl ntohs ntohl`。

**`http` 模块**（`sub_10005BD48`）：HTTP 请求/响应构造解析辅助（与 `-[DLWBackend httpRequstWrap:]` 呼应）。

### 3.6 DNS 隧道 `DLWDNSTunnel`（93 方法，核心）
- 多上游：`systemServers / directServers / assignServers / alterServers / fallbackServers`；
- 传输：`fallbackTransportForQuery:` → 支持 **UDP / TCP / DoT / DoH / DoQ(HTTP3)** + **ECH**（`resolveECH:`/`lookupECH:`/`ipv6Probe`）；
- 伪造应答：`dummyIpRecordForName:type:`（给 fake-IP）、`writePacket:ip:ttl:domain:direct:ruleManager:`；
- 缓存：`DLWDNSContext`（`resultForDomain:`、`saveDNSResult:`、`saveIp:domain:type:ttl:`、`domainOfAddress:`）；
- 探测：`testIPv6Enabled`、`preferIPv6`。

### 3.7 控制通道（主 app ↔ 扩展）
- `DLWTunnelControlChannel`：基于 **UDP socket** 与主 app 通信（`sendAction:payload:timeout:queue:completion:`、`udpSocket:didReceiveData:fromAddress:`、`ensureSocketOnQueue`、`updateAddress`）
- `DLWTunnelControlDispatcher`（provider.controlDispatcher）：`handlePacket:` 解 `DLWTunnelControlMessage`（`messageWithData:` → `dlw_decryptedNetworkData` → **JSON**，校验 `version==1` + `messageId` + `action`）
  - 支持 action：**`stats.read` / `group.read` / `tsnet.read`(Tailscale) / `dns.lookup`**，未知 → `writeResponsePayload:error:@"unsupported action"`
- 另有 `DLWMessageChannel`：基于 **app group 文件**（`Shadowrocket_%@.messages.nosync`、`com.liguangming.Shadowrocket.message.`，字段 `tunnel/channel/identifier/timestamp/payload`）

### 3.8 密码学（后端静态库）
- **libsodium**：`crypto_aead_chacha20poly1305_ietf_encrypt/decrypt_detached`、`crypto_aead_aes256gcm_encrypt/decrypt`（SS AEAD 用）；`crypto_generichash_blake2b`、`crypto_stream_chacha20(_ietf)_xor(_ic)`、`crypto_pwhash_argon2i/id`、`crypto_scalarmult_curve25519`（Trojan/WG/AnyTLS 密钥交换）。DLWSSBackend 的 `sub_10010EA00/sub_10010EC78` = AES-GCM 封装。
- **ngtcp2+nghttp3**：QUIC（`ngtcp2_crypto_hkdf_extract/expand`、`derive_initial_secrets`、`hp_mask`），供 Hysteria2/TUIC/MASQUE/DoQ。
- **OpenSSL**：`sslContextWithSettings:`、ECH/REALITY 定制。
- 自研：`_wa_sudoku_*`（Sudoku）、`vless_enc_aead_*`（VLESS Encryption）。

### 3.9 移植要点清单（模块 → Linux/Android 开源等价物 → 难度）

| 能力模块 | 现实现 | 移植等价物 | 难度 |
|---|---|---|---|
| TUN 收包/写回 | NetworkExtension `packetFlow` | Linux: `/dev/net/tun`+raw sock；Android: `VpnService`+`tun` fd | 低 |
| 用户态 TCP/IP | lwIP（pretend TCP） | Linux: 直接内核栈（TUN 后走路由）；Android: tun2socks/**hev-socks5-tunnel** 或提 lwIP | 中 |
| Fake-IP / DNS 劫持 | DLWDNSContext+dummyIpRecord | 同思路自研（fake-ip pool + 反查表）；对照 **clash/mihomo** 的 fake-ip | 中 |
| DNS（DoH/DoT/DoQ/ECH） | DLWDNSTunnel | **dnscrypt-proxy / AdGuard dnsproxy / mihomo dns**；DoQ 用 ngtcp2/quiche | 中 |
| 分流规则 | DLWRuleManager+DLWConfigReader(FMDB) | **clash/mihomo 规则引擎**、sing-box ruleset；GeoLite2 同源 | 中 |
| 规则/脚本引擎 | JS(JSC/WebKit)+Lua5.4 | JS: **QuickJS / Goja / Hermes**；Lua: **Lua 5.4 原生**（脚本层几乎可直接复用） | 中/低 |
| 协议后端(SS/SSR/Trojan/VMess/VLESS/Hy2/TUIC/WG/AnyTLS…) | 25+ 自研 ObjC backend | **sing-box / v2ray-core / Xray / mihomo / leaf**（单一多协议内核，替代 25 个后端） | 高（重写）|
| UDP relay/NAT | DLWUdpTunnel 会话表 | 自研 session map + UDP socket；或内核 conntrack | 中 |
| 控制通道 | UDP socket + JSON message | 自研本地 IPC（Unix domain socket / Binder(UDS)） | 低 |
| 加密原语 | libsodium/OpenSSL | **libsodium / OpenSSL / mbedTLS**（直接可用） | 低 |
| 配置 DB | FMDB(SQLite) | **SQLite**（直接可用） | 低 |

**核心结论**：引擎 = `TUN 收包 → lwIP(pretend-TCP) → 流(cbpr) → 规则/DNS/fake-IP 决策 → 协议 Backend(注册表按 type 选择) → DLWChainSocket(NWTCPConnection/TLS/HTTP2/chain) 出站`。移植时 **lwIP+TUN** 与 **协议 Backend 全族** 是最大工作量和最大价值；**Lua/JS 脚本层、DNS、加密、SQLite** 可低成本复用或替换为成熟开源件。

---

*笔记由 ENI 记录 🖋️ | 深度分析由接手分析师补充（IDA Pro MCP）*

---

## 4. 引擎"紧凑 + 快"设计深挖（第二/三轮）

> 目标：解释为何该作者的实现比 sing-box / Xray 更紧凑高效。逐层拆出可学的设计要点。

### 4.1 lwIP ⇄ NSData 零拷贝桥（核心性能点）

**出方向（lwIP→TUN）** `+[NSData dataWithPbuf:]` @0x1000b7ea8：
- pbuf 为单块(next==NULL)：`pbuf_ref(pbuf)` + `initWithBytesNoCopy:length:deallocator:`（block `sub_1000B7F78` 在 NSData 释放时 `pbuf_free`）→ **零拷贝**，仅引用计数
- pbuf 为链：`malloc`+`pbuf_copy_partial` 拼接（少数情况才拷贝）
- netif->output(output_ip6)
**入方向（TUN→lwIP）** `-[NSData cf_pbuf_custom_ref]` @0x1000b7f80：
- `pbuf_alloced_custom(..., custom_free=sub_1000B8018, payload=CFDataGetBytePtr(nsdata))` → 用 TUN 的 NSData **直接做 pbuf 的 payload**，自定义 free 回调里释放 NSData
- 即 packetFlow 的字节缓冲被 lwIP 直接引用，**无 memcpy**

**结论**：入/出两向都是 pbuf↔CFData 引用计数桥接，避免 sing-box/xray 里常见的 buffer 复制。

### 4.2 DLWLwipContext —— 可复用的 lwIP 实例抽象（27 方法）
- `initWithOutputDelegate:IPv4Address:IPv6Address:mtu:` / `inputPacket:` / `outputPbuf:` / `setupNetif` / `teardownNetif`
- 内建 **TCP 流追踪**：`recordOutputTCPFlowIfNeeded:` / `containsTCPFlowForInputPacket:` / `removeTCPFlowForKey:` / `clearTCPFlows`（用于判断某个入包是否属于本 context 建立的 TCP 流，避免误送）
- `socketWithDelegate:delegateQueue:`（lwIP socket API 封装）
- **关键**：lwIP 只用一处封装；两个不同用途共用它（见 4.3）。

### 4.3 **双 lwIP 架构**（重要发现）
1. **DLWTcpTunnel**：主 lwIP（netif 内嵌 self+24，pretend-TCP），终结 TUN 的 TCP，做 MITM/脚本。netif->init=`sub_1000B9494`（设 output=sub_1000BB110 / output_ip6=sub_1000BB17C），netif->input=`sub_1000B94C4`（按 IP 版本 `ip4_input/ip6_input`）。
2. **DLWLowSocket**：**每服务器一个独立 lwIP 栈**（`local_ip = 伪IP结构+8`=虚假网关地址；`local_ip6 = fd00:1234:ffff::10`）。用于把"出站 socket"也放进用户态：WireGuard / Tailscale / UoT / L3 协议 / UDP-over-stream。
   - `GCDLRUCache route/cache`(cap64)、`smap`(会话表)、`queries`、`pendings`、`nameservers`
   - `lwipRawSocketEnabled` 按 `IPv6VIF` 或 `includeAllNetworks` 决定
   - 专属串行队列 `DLWLowSocket.queue` + `dispatch_queue_set_specific`（onQueue 判定）
- `DLWLowSocket → lwipContext → socketWithDelegate:` 被 `-[DLWTcpSocket ensureLwipSocket]` 用来给协议后端提供"隧道内 socket"。
- 联系：`DLWLwipRouteManager` 用 fake-IP 首字节路由来决定低层包走哪个 DLWLowSocket。

### 4.4 TCP 流状态机（flags 位掩码）+ 流控 / 延迟 ACK
flags 位（DLWBaseStream/DLWTcpStream）：
| bit | 含义 |
|---|---|
| 0x80 | 等待建连完成 |
| 0x100 | teardown 已发生（分离 backend/remote）|
| 0x200 | socket 已连（可读）|
| 0x1000 | request-script / MITM |
| 0x2000 | 走代理（需 backend 加解密）|
| 0x8000000 | 正在读 socket |
| 0x20000000 | 不累计延迟 ACK |

**方向 1（代理→客户端）** `backendReadData:`：`backendReadData:state:` 返回数据 + 状态位。state: 0=正常 / 1=EOF / 2=CLOSE / 4=HANDSHAKE / 18=错误；据状态切 handshake/关闭。数据经 `sendToClientWithBytes:length:` → `tcpWriteWithBytes:length:`（`tcp_write`+`tcp_output`）写入 lwIP；写不下时缓冲到 `remainWriteData`/`appendRemainBytes:`（背后压回流控）。
**方向 2（客户端→代理）** `sendPendingData`（>0x2000 则按 4096 分片）→ `writeSocketWithData:` → 若走代理先 `backendWriteData:`（加密），`proxyOutBytes` 统计，再 `enqueueSocketWriteWithData:` → `remote.writeData:withTimeout:tag:`。**tag = (writeGeneration<<32 | length)**：一次写里同时携带"代数+长度"，用代数抛弃过期写。
**延迟 ACK 优化**：`acknowledgeTcpBytes:` 累积后按 ≤0xFFFF 分块调 `tcp_recved`；`ackLength`/`deferredAckLength`/`ackTcpRecved:` 合并 ACK，减少 ACK 包。
**读侧**：`readSocketData` 先问 `backendNextReadLength`，能定长则 `readDataToLength:` 精确读（便于先读协议头），否则按 `maxReadLength`。

### 4.5 Backend 加解密热路径（cipher 统一派发 + 可增长缓冲 + 零拷贝）
- `-[DLWSSBackend backendWriteData:]` 流程：
  `sub_10017B5C0(enc, len)`=算密文长度 → `sub_1000C14E4(&buf,len)`=分配 → `sub_1000C15A0(&buf,...)`=写入明文 → `sub_10017BB74`=OTA 头(若开启) → `sub_10017B63C(enc,&buf)`=原地加密 → TLS/WS 包裹 → `NSData dataWithBytesNoCopy:length:freeWhenDone:1` **零拷贝输出**。
- **crypto 缓冲区** `sub_1000C14E4/_C15A0/_C1614/_C1680`：自研可增长结构 `{u32 type; ..; len@+16; cap@+24; ptr@+32}`，append 时 `sub_1000C1614` 自动扩容，仅末尾 memcpy。
- **cipher 派发** `sub_10010EA00`(enc)/`sub_10010EC78`(dec)：`switch(*((u8*)enc->method+112))` → 调 libsodium/自研：
  - `'\''`=AES-256-GCM(`crypto_aead_aes256gcm_encrypt`)、`'('/')'`=ChaCha20-Poly1305 IETF、`'#/%/&'`=`sub_100004484/4288/49B8`、`'*'`=AEZ-384、`'+/-/, `=LEA-GCM、`'.'`=Rabbit128-Poly1305、`'/'`=Deoxys-II、`'-.'`=`aez384_encrypt`
  - 每次后 `sub_10010E994(a1)` 递增 nonce 计数 → **一个函数覆盖全部 SS/R 加密方式**，非每协议一个文件（紧凑点）。
- `-[DLWSSBackend backendReadData:state:]`：`sub_1000C1680` 把输入 NSData 拷入缓冲 → 可选 simple-obfs TLS(`sub_10014E3F4`) → WS 解析(`websocketParse:`) → `sub_10017B7B0` 解密 → `dataWithBytesNoCopy` 零拷贝返回。

### 4.6 规则引擎（三层自适应 + 编译 trie）——最值得学的"紧凑"设计
`-[DLWRuleManager lookupAddrressWithDomain:]`：
- `hostCount <= 1023` → 内存 `DLWDomainTrie searchDomain:`
- `hostCount > 1023` → **SQLite 前缀走查**：`select value,type from host where name=? and host=? ... limit 1`，循环 `substringFromIndex:` 去首标签逐级向上（`minHostLength/maxHostLength` 控界）→ 小集内存、大集落库，内存可控
`DLWDomainTrie searchDomain:`：`CFDictionaryGetValue(domains, host)` 精确命中；未命中则遍历 `wildcards`；wildcard>17 时启用 `GCDLRUCache`(LRU) 缓存结果。
`DLWTrieRule`：**dastrie（double-array trie，darts-clone 系）** 静态 C 库——`_trie_ctx_new/_trie_load/_trie_retrieve/_trie_store_if/_trie_save/_trie_lookup_domain`，C++ `dastrie::builder<...>`。域名列带节点类型位（1=精确/2=后缀/4/8=变体）做后缀+通配联合匹配。由 `saveTrieWithPath:/loadTrieAtPath:` 加载预编译 trie 文件。
其它索引：`alwaysRealIPTrie/mitmTrie/httpHostsTrie/lowPowerSystemDomainTrie`(同 DLWDomainTrie)、`domainWildcards`、`dstPortMap`、`asns/geoips`(MMDB：`lookupAsn:/lookupGeoCode:`，`min/maxAsnValue`、`min/maxCidrValue`、`hasIPCIDRTable`)。
→ 四种数据源：内存 trie / SQLite / 编译 dastrie / MMDB，按规模切换，无 Redis/多进程。

### 4.7 传输抽象：DLWChainSocket + DLWTcpSocket（多态 socket）
- `DLWChainSocket`=统一门面：`writeData:`/`readData...` → `activeSocket`(DLWChainSocketTarget)；支持 `startTLS:`/`maybeStartTLS`/`switchToHTTP2`/`supportsMux`/`writeChainConnectData`(链式代理头)/`fastOpenEnabled`。
- `DLWTcpSocket`=底层多态 socket，内层实现可插拔：
  - `nw`(Network.framework NWConnection：`nw_connectToEndpoint`/`nw_readData...`/`nw_writeData`)
  - `lwipSocket`(DLWLwipSocket，走 4.3 的用户态栈)
  - `quic`、`mux`(HTTP2 多路复用：`switchToHTTP2`、`addHTTP2SessionWithSocket:`)
  - `innerSocket`/`deferred transport`(clearDeferredTransport/disconnectDeferredTransport——连接换传输的快速切换)
- TLS 库三选一（NSUserDefaults `group.com.liguangming.TcpTLSLibrary`）：`Network`/`SecureTransport`/OpenSSL（`preferOpenSSL`）。
- `GCDAsyncSocket/GCDAsyncUdpSocket` 静态链入（`DLWTcpSocket.socketQueue` 模式）；`GCDLRUCache/GCDLinkedListQueue` 自研小容器。

### 4.8 并发模型（线程/队列）
- 每组件一个**专属串行队列**（`dispatch_queue_create`）：`DLWTcpTunnel`(lwip.global.queue)、`tun.global.queue`、`mux.global.queue`、`DLWUdpTunnel.queue`、`DLWDNSTunnel.queue`、`DLWLowSocket.queue`、`DLWTcpSocket.socketQueue` 等。
- 用 `dispatch_queue_set_specific` + `IsOnTargetQueueKey` 做"是否在当前队列"判定（GCDAsyncSocket 同款），避免死锁与多余 hop。
- `DLWTcpSocket` 双队列：`localDelegateQueue`(应用回调) / `localSocketQueue`(socket I/O)。
- **单一合并定时器**：`DLWTcpMatchScheduler` 用一个 timer 批量处理所有待匹配流的 deadline（`entries` 字典 + `scheduleNextDeadline`），而不是每流一个 timer —— 大量连接下省 timer 开销。

### 4.9 生命周期（防重入）
`-[DLWBaseStream teardown:]`：按 flags 分支，用 `releaseBackendAfterCurrentQueueTurn:` / `teardownRemoteAfterCurrentQueueTurn:` **延迟到本队列 turn 结束再析构**，避免回调栈内释放导致崩溃/重入。

### 4.10 与 sing-box / Xray 对比：紧凑性来源
| 维度 | 本引擎 | sing-box/Xray |
|---|---|---|
| TCP 终结 | lwIP(pretend-TCP) + 零拷贝 pbuf↔NSData | 多用 gVisor/netstack 或自研，常拷贝 |
| 出站 socket | 统一 DLWChainSocket + 多态 DLWTcpSocket（nw/lwip/quic/mux 可切） | 各自独立 dialer 栈 |
| 协议后端 | 28 类注册表 + 统一 `backendReadData:state:`/`backendWriteData:` 契约 | 每协议独立实现 |
| 加密 | 单 cipher 派发 fn 覆盖全部 AEAD | 分层 cipher 抽象（更多间接） |
| 规则 | 自适应 4 源（内存 trie/SQLite/dastrie/MMDB）| 常全量载入内存 |
| 并发 | 每组件串行队列 + 合并 timer + 零锁 | 大量 mutex channel/goroutine |
| 扩展 | Lua5.4 + JS 脚本钩子（backend 模块 get_*/write/free）| 无脚本层/配置驱动 |

**结论**：紧凑来自"单一抽象 + 零拷贝 + 自适应数据结构 + 每组件串行队列"四件事；这三者正是从零自研移植时最应借鉴的地方。

---

*§4 由接手分析师补充（IDA Pro MCP 第二轮深挖）*

---

## 5. 重实现规格书（Port Spec）交叉引用

已产出两份结构化文档，与本笔记同目录：

- **`PORT_SPEC.md`** — 《ShadowRocket 引擎重实现规格书》：模块契约 / 数据结构与偏移 / 状态机 / 伪代码级算法 / 线格式，按 Tier0 地图 → Tier1 数据面 → Tier2/3 控制面与扩展面 → Tier4 从零蓝图组织。
- **`PORT_SPEC.symbols.md`** — 函数清单索引：约 140 条（C=必刻约 95、S=次要约 45），含地址 / 职责 / 分档。

### 关键结论速查（供快速跳转）
- 数据面骨架：`TUN → lwIP(pretend-TCP)零拷贝 → DLWTcpStream 状态机 → DLWBackend(注册表) → DLWChainSocket → 出站`。
- Fake-IP 偏移：结构 36B，`+12`=DNS、`+16`=网关/控制、`+20`=黑洞；IPv6 伪地址=`"Shadowrocket"`+0xF0；默认网段 `198.18.0.0/15`。
- Backend 注册表 28 类 + 工厂深度上限 9（`PORT_SPEC §2.7`）。
- SS 请求线格式 `[ATYP][host][port][pad][payload]` + OTA + obfs 包裹（`PORT_SPEC §2.8`）。
- Lua ABI `f(self,data)->(code,data)` + backend 模块 15 个 API（`PORT_SPEC §3.5`）。
- 规则引擎四源自适应：内存 Trie / SQLite 后缀走查 / dastrie 编译 trie / MMDB（`PORT_SPEC §3.1`）。
- 自研协议线格式：Sudoku record(14B 头+ChaCha20P1305)、VLESS-Enc(BLAKE3+12B nonce)、Mieru(段/窗口)（`PORT_SPEC §6`）。
### 后续可增量下钻
- 自研协议密码学：`wa_sudoku_*`（61 函数）、`vless_enc_aead_*`、Mieru 会话。
- QUIC 会话：`DLWHTTP3Session` + ngtcp2（Hysteria2/TUIC/MASQUE/DoQ）。
- Tailscale / WireGuard-Go / AmneziaWG 参数解析。

### 已完成的增量下钻（PORT_SPEC §6）
- Sudoku：record(14B帧头+ChaCha20P1305)、表驱动 obfs、9B mux 帧、SS 式地址。
- VLESS-Enc：BLAKE3 KDF + ChaCha20/AES-GCM + 12B 递增 nonce。
- Mieru：口令哈希/时间盐/流量特征 nonce + 段+ACK+窗口。
- MASQUE：HTTP/3 CONNECT（RFC9298 capsule）+ padding；TUIC v5：鉴权流+双向/单向流+数据报。
- WireGuard：`_wireguard_*` C 实现（握手/tick/mac/replay）；AmneziaWG：`jc,jmin,jmax,s1,s2,h1..h4` + header protection/junk。
- Tailscale：`DLWTailscaleTunnel` 路由门面 + WireGuard tick 桥接。
- 链式代理：`DLWChainBackend`→`DLWChainTransport`(每跳)→`DLWChainSocket`。
- 长尾：AnyTLS(密码帧+open/close/ping/data 帧)、GOST(chunk)、Brook、Snell(mux)、OpenConnect(XML auth+CSTP+DTLS)。
- DNS 传输：DNSCrypt v2(X25519+XSalsa20)、DoH(H2/H3)、DoQ(QUIC+H3)。
- 字节级帧：AnyTLS 密码帧 `[SHA256(pwd)32][u16 padlen][pad]`；TUIC v5 认证 `[u16 ver][16B uuid][32B token]`(uni 流)。
- Hysteria2：bidi 请求 `[type=3][u64 up][u64 down][u16 len][auth]`；obfs=salamander。
- MITM：DLWMitmItem(CA/PKCS12)+叶证书签发；重写：DLWHTTPRewriteManager(header/body/map-local)。

*§5 由接手分析师补充（第三轮）*

---

## 6. 最终状态（第四轮收尾）

- **语料库**：`.ida-mcp/raw/` 共 **20093** 个函数（全部命名函数 20045 + 关键 `sub_*`），约 **83MB**；校验 `total=11607 ok=11607 missing=0 short=0 err=0`（族过滤集）。
- **规格书**：`PORT_SPEC.md` 约 48 小节，§6 深水区已扩展至 **6.1~6.25**（Sudoku/VLESS-Enc/Mieru/QUIC 系/WG 系/KCP/链式/长尾/字节级帧/HTTP2/规则/节点配置/证书/ICMP/统计/线格式总表）。
- **无人值守管道**：`.ida-mcp/`（`idamcp_client.py` 含 `wait_ready` 门禁；`inida_decompile.py` 进程内批处理 ~32/秒；`inida_named.py` 全命名；`inida_verify.py` 校验；`inida_subset.py`+`KEYSUBS.txt` 关键子函数；`run_inida_loop.py` 持续循环 + `loop.log`）。
- **索引**：`README.md`/`PORT_CHECKLIST.md`/`BACKENDS.md`(28)/`CLASSES.md`(357 类)/`INDEX.md`。
- **可回查审计**：PORT_SPEC 引用的 72 个地址（去 imagebase）在 `raw/` 中均有对应文件，缺失=0。

*§6 由接手分析师补充（第四轮）*
