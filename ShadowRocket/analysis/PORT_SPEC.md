# ShadowRocket PacketTunnel 引擎 — 重实现规格书（Port Spec）

> 目的：把 IDA 逆向结论整理成"照着就能从零实现"的工程规格。
> 本文只描述**设计契约**（模块、数据结构、状态机、算法、线格式），不搬运反编译原文。
> 每节末尾标注来源地址，便于回查 IDB（imagebase 0x100000000）。
> 配套：`PORT_SPEC.symbols.md`（函数清单索引）、`notes.md`（原始分析日志）。

## 目录

- §0 Fidelity 边界
- §一 系统地图（1.1 组件关系 / 1.2 队列模型 / 1.3 关键入口）
- §二 数据面契约（2.1 TUN / 2.2 lwIP 零拷贝 / 2.3 DLWLwipContext / 2.4 TCP 流 FSM / 2.5 UDP / 2.6 DNS+Fake-IP / 2.7 Backend 工厂 / 2.8 加密热路径 / 2.9 传输抽象）
- §三 控制面与扩展面（3.1 规则引擎 / 3.2 配置 / 3.3 控制通道 / 3.4 TLS / 3.5 Lua 桥 / 3.6 JS·MITM）
- §四 结构体/常量速查
- §五 从零实现蓝图
- §六 深水区协议（6.1 Sudoku / 6.2 VLESS-Enc / 6.3 Mieru / 6.4-6.6 QUIC·Hysteria·TUIC·MASQUE / 6.5 WG·AmneziaWG·Tailscale / 6.7 KCP·smux·HTTP2 mux / 6.8 链式·长尾·DNS 传输 / 6.9 AnyTLS·TUIC 帧 / 6.10 Hysteria2·MITM·重写 / 6.11 Trojan·VMess·VLESS / 6.12 SSR / 6.13 Brook·Snell / 6.14 KCP·mKCP / 6.15 DNS 报文 / 6.16 HTTP/2 代理 / 6.17 规则语法 / 6.18 节点配置字段字典 / 6.19 Snell / 6.20 策略分组与测速 / 6.21 线格式速查表 / 6.22 配置库 schema / 6.23 证书与身份存储 / 6.24 ICMP 隧道 / 6.25 流量统计库 / 6.26 HTTP/1 解析与重写）
- §七 剩余待补
- §八 完整语料库与无人值守分析管道
- §九 验证与可复现性

## 0. Fidelity 边界（先读）

可 100% 复刻（本文重点）：
- 模块划分、对象关系、队列模型、状态位、算法流程；
- 公开协议的线格式（Shadowsocks / Trojan / HTTP obfs / WebSocket / UoT 等）。

需等价替代（平台相关，不可照抄）：
- NetworkExtension `packetFlow` → Linux `/dev/net/tun`，Android `VpnService`；
- Network.framework `NWConnection` → 自研 socket 层；
- JavaScriptCore → QuickJS / Goja / Hermes；
- 系统网络监控 / 定时器 → 目标平台等价物。

需二次分析或按开源规范对齐：
- 自研协议密码学细节（Sudoku `wa_sudoku_*`、VLESS-Encryption `vless_enc_aead_*`、Mieru）。

---

## 一、系统地图（Tier 0）

### 1.1 组件与调用关系

```
DLWPacketTunnelProvider (NEPacketTunnelProvider 子类, 单例)
  ├─ packetFlow (NEPacketTunnelFlow)
  ├─ makePacketsHandler / asyncReadAndProcessPackets        // 收包循环
  │     └─ translateAndWritePackets:withProtocols:          // 顶层分发 @0x100104c94
  │           ├─ IP[v4/v6] 按协议号分发：
  │           │    TCP(6)  → DLWTcpTunnel.inputPacket:
  │           │    UDP(17) → DLWUdpTunnel.inputPacket:
  │           │    ICMPv4(1)/ICMPv6(58) → DLWIcmpTunnel (或 DLWUdpTunnel.icmpPacket:)
  │           │    其它 → 丢弃/回写
  │           ├─ UDP dport 53 / fake-DNS 地址 → DLWRuleManager.hijackDNSWithAddress:port: → DLWDNSTunnel
  │           ├─ UDP dport 443 + isBlockAllQUIC → rejectPacket4/6
  │           ├─ 目的地址 == fake 黑洞地址 → rejectTCPPacket4/6 / rejectPacket4/6
  │           ├─ IPv6 目的含 "Shadowrocket"+0xF0 → DLWLwipRouteManager
  │           └─ Tailscale 生效且命中路由 → DLWTailscaleTunnel
  ├─ controlDispatcher (DLWTunnelControlDispatcher)         // 控制通道
  ├─ handleAppMessage: / parsePacketTunnelMessage:          // 主 app 消息
  ├─ startAllTunnels / stopAllTunnels / closeAllTunnels
  └─ setTunnelNetworkSettingsStep0..3 / Fast               // 分步下发隧道设置

DLWTcpTunnel (单例, 主 lwIP 终结器)
  ├─ netif (内嵌于 self+24) ─ 见 2.2
  ├─ streams : {uuid -> DLWTcpStream}
  ├─ queue   : lwip.global.queue
  └─ DLWTcpMatchScheduler (合并定时器, 见 3.2)

DLWTcpStream : DLWScriptStream : DLWBaseStream
  ├─ pcb (lwIP tcp_pcb) , remote (DLWChainSocket) , backend (DLWBackend)
  └─ mitmSSLRef (OpenSSLContext) , http2Session (DLWHTTP2MitmSession)

DLWUdpTunnel (单例) ─ sockets:{relayKey->DLWUdpRuleMeta} ─ relay 到 UDP socket / DLWUDPTunnelSession
DLWDNSTunnel (单例) ─ dnsSockets[] (UDP/DoT/DoH/DoQ) + DLWDNSContext(缓存/反查)
DLWLwipRouteManager (单例) ─ 低层(fake-IP)包路由到各服务器 DLWLowSocket
DLWLowSocket (每服务器) ─ DLWLwipContext (独立 lwIP 栈) ─ DLWLwipSocket
DLWBackend (基类) ── 子类 = 各协议后端 (见 3.1 注册表)
```

### 1.2 队列模型（串行队列 = 低锁并发基础）

| 队列名 | 归属 | 职责 |
|---|---|---|
| `lwip.global.queue` | DLWTcpTunnel | 主 lwIP 收发包 + 所有 TCP 流状态机 |
| `tun.global.queue` | provider | 隧道生命周期 |
| `mux.global.queue` | mux | HTTP2 多路复用会话 |
| `DLWUdpTunnel.queue` | UDP 隧道 | UDP 会话表/规则 |
| `DLWDNSTunnel.queue` | DNS 隧道 | DNS 查询调度 |
| `DLWLowSocket.queue` | 每服务器 lwIP | 低层 IP 栈 |
| `DLWTcpSocket.socketQueue` | socket | socket I/O |
| `*.delegateQueue` | 各 socket | 回调派发 |

约定：几乎所有状态访问都在其归属队列上；用 `dispatch_queue_set_specific` + key 做"是否在本队列"判定（GCDAsyncSocket 风格）。

### 1.3 关键入口点

| 地址 | 选择子 | 说明 |
|---|---|---|
| 0x1001862cc | `startTunnelWithOptions:completionHandler:` | 启动入口 |
| 0x100104c94 | `translateAndWritePackets:withProtocols:` | 包分发核心 |
| 0x10010440c | `translateAndWritePacketObjects:` | 同上(对象形态) |
| 0x10010549c | `writePacket:protocol:` | 写回 TUN 的封装 |
| 0x100105390 | `writePacket:` | 写回(无协议号隐含) |
| 0x100105a40 | `rejectPacket4:type:` | 构造/回写 RST/黑洞 |
| 0x10010558c | `rejectTCPPacket4:` | TCP 拒绝 |

---

## 二、数据面契约（Tier 1）

### 2.1 TUN 收发包

职责：从 packetFlow 读 IP 包，按协议号分发给各隧道；反向把 lwIP 产出的包写回 packetFlow。

关键点（源：`translateAndWritePackets:` @0x100104c94）：
- 入参 1 是 `NSData[]`（包字节），入参 2 是 `NSNumber[]`（协议号，2=IPv4，30=IPv6）。
- 逐包循环，每包用 `@autoreleasepool` 包裹。
- **IPv4 分支**（读 IP 头 dst `buf+16`）：
  - 若 `Tailscale enabled` 且 `shouldRouteIPv4Address:` → DLWTailscaleTunnel。
  - `proto = buf[9]`：
    - 6(TCP)：目的 == fake[+5](黑洞) → `rejectTCPPacket4:`；否则 DLWTcpTunnel。
    - 17(UDP)：见下 UDP 逻辑。
    - 1(ICMP)：ICMP 类型 == 3 → DLWIcmpTunnel，否则 `DLWUdpTunnel.icmpPacket:`。
    - 其它 → drop + 写回原包（错误回递）。
- **IPv6 分支**（读 src/dst 于 buf+8..24 区域）：
  - Tailscale `shouldRouteIPv6Address:` → DLWTailscaleTunnel。
  - `nextHeader = buf[6]`：
    - 6(TCP)：目的 == fake[+5] → `rejectTCPPacket6:`；否则若 dst 前 12 字节 == ASCII `"Shadowrocket"` 且第 13 字节 == 0xF0 → DLWLwipRouteManager；否则 DLWTcpTunnel。
    - 17(UDP)：类似（见 fake 地址 / QUIC）。
    - 58(ICMPv6)：类型 == 1 → DLWIcmpTunnel；否则 `icmpPacket:`。
- **UDP 特判**（v4/v6 共用语义）：
  - dport == 53（网络序 0x3500）或 dst == fake[+12](DNS 地址) → `hijackDNSWithAddress:port:` 命中则 DLWDNSTunnel。
  - dport == 80（网络序 0x5000）且 dst == fake[+16](网关) → `controlDispatcher.handlePacket:`（控制通道）。
  - dst == fake[+20](黑洞) → `rejectPacket`。
  - dport == 443（QUIC）且 `isBlockAllQUIC` → reject。
  - 其余 → DLWUdpTunnel。

写回：`writePacket:protocol:` 把 `NSData` 包成单元素数组调用 `packetFlow.writePackets:withProtocols:`（源 @0x10010549c）。

### 2.2 lwIP 零拷贝桥 + netif

**netif 位置**：内嵌于 `DLWTcpTunnel` 偏移 +24（`self->tunif`）。

`setupNetIf`（@0x1000b9494 为 netif->init，@0x1000b94c4 为 netif->input，@0x1000bb110/0x1000bb17c 为 output）：
- `netif_add(&tunif, ip=0x010012C6, netmask=0xFFFFFF, gw=0, self, init=sub_1000B9494, input=sub_1000B94C4)`
- `netif_set_up / link_up / pretend_tcp(1) / set_default`
- IPv6：`inet_pton("2001:c0a8:2b01::1")` → `netif_ip6_addr_set(0)`
- 建监听：IPv4 `tcp_new_ip_type(0)`、IPv6 `tcp_new_ip_type(6)`，`tcp_listen_on_netif` + `tcp_listen_with_backlog(255)` + `tcp_accept`。

netif 回调（在 init 回调里写入结构）：
- `netif->input`  = `sub_1000B94C4`：按 IP 版本首字节高 4 位（4/6）调 `ip4_input` / `ip6_input`。
- `netif->output` = `sub_1000BB110`：IPv4 → `+[NSData dataWithPbuf:]` → `provider.writePacket:protocol:2`。
- `netif->output_ip6` = `sub_1000BB17C`：同上，protocol 30。

**入向零拷贝**（`-[NSData cf_pbuf_custom_ref]` @0x1000b7f80）：
```
payload = CFDataGetBytePtr(self); len = CFDataGetLength(self)
ctx = malloc(0x28); ctx[3]=free_cb(sub_1000B8018, 释放 NSData); ctx[4]=CFRetain(self)
pbuf = pbuf_alloced_custom(PBUF_RAW, len, 65, ctx, payload, len)   // payload 直接指向 NSData
```
即 TUN 的字节缓冲被 lwIP 直接引用，无 memcpy。

**出向零拷贝**（`+[NSData dataWithPbuf:]` @0x1000b7ea8）：
```
if pbuf 为单块(next==NULL):
    pbuf_ref(pbuf)
    return NSData(initWithBytesNoCopy: pbuf->payload, length: pbuf->len, deallocator: ^{ pbuf_free(pbuf); })
else:  // 链式
    buf = malloc(total); pbuf_copy_partial(pbuf, buf, total, 0)
    return NSData(initWithBytesNoCopy: buf, length: total, freeWhenDone: YES)
```

### 2.3 DLWLwipContext —— 可复用 lwIP 实例（27 方法）

用途：把 lwIP 封装一次，供两处复用（主隧道 + 每服务器低层栈）。
- `initWithOutputDelegate:IPv4Address:IPv6Address:mtu:` / `inputPacket:` / `outputPbuf:`
- `setupNetif` / `teardownNetif` / `configureWithIPv4Address:IPv6Address:mtu:`
- TCP 流追踪：`recordOutputTCPFlowIfNeeded:` / `containsTCPFlowForInputPacket:` / `removeTCPFlowForKey:` / `clearTCPFlows`（判断某入包是否属于本 context 建的 TCP 流）
- `socketWithDelegate:delegateQueue:`（返回 DLWLwipSocket）

### 2.4 TCP 流状态机（DLWTcpStream）

**构造**（`-initWithTCP:host:maxReadLength:flags:` @0x10017d358）：
```
setIsTcpStream:1; setPcb:; setPort:(pcb->remote_port); setDestination:(host); setFlags:(flags)
setMaxReadLength:(maxReadLength); setQueue:(lwip.global.queue)
remote = DLWChainSocket(delegate=self, delegateQueue=queue, socketQueue=queue)
tcp_arg(pcb, self); tcp_err(pcb, sub_10017D500); tcp_recv(pcb, sub_10017D510); tcp_sent(pcb, sub_10017D5AC)
```
即：lwIP 的 err/recv/sent 回调实体是 `sub_10017D500/510/5AC`，它们再转成 ObjC/queue 上的 stream 方法。

**状态位（DLWBaseStream/DLWTcpStream.flags）**：

| bit | 含义 |
|---|---|
| 0x1 | 终结中/需收尾 |
| 0x2 | (backend) 头已发/待处理 |
| 0x4 | HTTP obfs 模式 |
| 0x8 | simple-obfs TLS |
| 0x10 | handshake 已完成 |
| 0x20 | WebSocket 模式 |
| 0x40 | obfs h1 |
| 0x80 | 等待建连完成 / obfs ssl |
| 0x100 | teardown 已发生 |
| 0x200 | socket 已连(可读) |
| 0x200 | backend httpupgrade |
| 0x400 | 收尾(见 close) |
| 0x1000 | request-script / MITM |
| 0x2000 | 走代理(需 backend 加解密) |
| 0x8000 | 特殊收尾(见 close) |
| 0x20000 | 收尾标志 |
| 0x100000 | 延迟关闭 |
| 0x2000000 | MITM 握手已完成 |
| 0x8000000 | 正在读 socket |
| 0x10000000/0x20000000 | 背压(pending 满) |
| 0x20000000 | 不累计延迟 ACK |

（bits 在不同类语义略有重叠，实现时按类区分。）

**客户端→代理入口**（`processLocalData:` @0x1001811e4，由 lwIP tcp_recv 触发）：
```
if flags & 0x30000000: pendingData += data; return          // 背压
if !mitmSSLRef && isRequestScriptEnabled: scriptStreamWriteRemoteWithData(data); return
if !(flags & 0x200):                                        // socket 未连
    pendingData += data
    if mitmSSLRef && !(flags & 0x2000000): mitmSSLHandshake()
    else if mitmReady && http2Session: mitmSendPendingData()
    return
if mitmSSLRef: pendingData += data; mitmSendPendingData(); return
if pendingData.length > 0: pendingData += data; sendPendingData(); return
if isRequestScriptEnabled: scriptStreamWriteRemoteWithData(data); return
if isRequestHeaderRequired: scriptRequestHeaderWithData(data)
writeSocketWithData:(data)
```

**发送**（`sendPendingData` @0x100183cbc）：
- 先 flush script/mitm pending；无 pending 且无脚本时 → `ackTcpRecved:0`。
- 若 pending > 0x2000：按 4096 分片 `subdataWithRange` 逐片 `writeSocketWithData:`；否则一次。

**客户端→代理写**（`writeSocketWithData:` @0x100183f40）：
```
setLastActive(now)
if !(flags & 0x2000): directOutBytes += n                 // 直连
else:
    if backend respondsTo backendWriteData:: data = [backend backendWriteData:data]   // 加密
    if !remote.supportsMux: proxyOutBytes += n
enqueueSocketWriteWithData:(data)
```

**入队 socket 写**（`enqueueSocketWriteWithData:` @0x100184090）：
```
if data.length==0 || !remote: return
if flags & 0x180: return                                  // busy
if data.length>>32 || (writeGeneration & 0x80000000): close(); return   // 溢出保护
tag = (writeGeneration<<32) | data.length
pendingLength += data.length; flags &= ~0x40
remote.writeData:withTimeout:tag:
```

**代理→客户端**（`backendReadData:` @0x10018466c）：
```
proxyInBytes += n
if backend respondsTo backendReadData:state::
    (data, state) = [backend backendReadData:data state:&state]
    if state & 2:                                          // EOF/close
        if !(state & 0x10) && !remote.supportsMux: [backend fallback]
        if data.length==0: close(); return nil
        backendClose(); flags |= 1
    elif state == 4: backendHandshake()                    // 需握手
    return data
else return data                                           // 直通
```

**写回 lwIP**（`sendToClientWithBytes:length:` @0x100183834）：
```
if !pcb: return
若 remainWriteData 非空: 先 tcpWriteWithBytes:remainWriteData（补发上次剩余）
写入当前 data：tcpWriteWithBytes:
    返回值 = 实际接收；未接收完的部分 → appendRemainBytes:（remainWriteData）
```
`tcpWriteWithBytes:length:`（@0x1001835d8）= `tcp_write(pcb, bytes, min(len, pcb->snd_buf), 1)` + `tcp_output(pcb)`；失败则摘除全部回调并 close。

**延迟 ACK**：
- `acknowledgeTcpBytes:`（@0x100181354）：把要 ACK 的字节按 ≤0xFFFF 分块循环 `tcp_recved(pcb, n)`；同步递减 `ackLength`/`deferredAckLength`。
- `ackTcpRecved:`（@0x10018140c）：`n = max(0,arg) (+deferredAckLength 若非 0x20000000)`，无 pending 时用 `ackLength`，最终调 `acknowledgeTcpBytes:`。

**读**（`readSocketData` @0x1001839a0）：
```
if (flags & 0x8400000)==0 && pcb && pcb->rcv_wnd(有空间):
    flags |= 0x8000000
    n = backend.backendNextReadLength
    if n>0: remote.readDataToLength:(n, timeout0, tag:-1)     // 定长读(先读协议头)
    else:   remote.readDataWithTimeout:(maxReadLength, timeout0, tag:-1)
```

**关闭**（`close` @0x10017fbfc）：
```
flags |= 0x80; cancelTimer(); cancelPendingScriptEvaluation(); discardPendingSocketWrites()
teardown:(pcb==nil)
if !pcb: dequeueStream(); return
if flags & 0x80000: sendUnavailableMessage()             // 拒绝页
else if ackLength: ackTcpRecved:0 → dequeueStream()
else if remainWriteLength==0 && remainWriteData.length==0 && !(flags&0x100000): dequeueStream()
else: flags |= 1                                          // 延迟关闭
```

**清理**（`cleanup` @0x10017d9f4）：`teardownComplete` 守卫 → detachWeakReferences → detachAndClosePCB → teardown:1 → `OpenSSLFree(mitmSSLRef)` → close `http2Session` → super.cleanup。

### 2.5 UDP 路径

**入口**（`handlePacket:` @0x1001b70e8）：
- `isValidPacket` 校验 → 取 dst ip/port、sport。
- STUN 探测：若 `proto` 字段 == 0x2112A442(1118048801) 且 type==7168 → `fakeStunPacket:fakeIp:`（回伪造响应，防 NAT 探测）。
- `allowPorts` 索引集 + `RuleManager.allowUdpPort:` 过滤 → 否则 `rejectPacket:type:`。
- `isFakeIp(dst)` → `DLWDNSContext.domainOfAddress:` 得域名 → `relayEnabled? prepareRelayPacket:(isDomain=1) : sendPacket:domain:...`。
- 否则（真实 IP）→ `relayEnabled? prepareRelayPacket:(isDomain=0) : sendPacket:host:ip:...`。

**中继准备**（`prepareRelayPacket:host:port:sport:isDomain:` @0x1001b7934）：
```
key = relayKeyWithHost:port:sport:
if sockets[key]: sockets[key].writePacket:...; return
if rejectCache.containsKey(key): reject(); return          // GCDExpiringKeySet 去重
meta = DLWUdpRuleMeta(destination:port:sport:isDomain:packet:queue:)
asyncMatchRuleWithMeta:block:  // 异步匹配规则后再发
```

**会话表**：`sockets` = {relayKey → DLWUdpRuleMeta}；闲置由 `idleTimer`+`activeTimeout` 回收；`rejectCache` 记忆被拒目标避免重复匹配。

### 2.6 DNS + Fake-IP

**Fake-IP 全局结构**（`xmmword_100801428`，36 字节；`sub_100045F34` 仅返回其指针）：
- 填充：`sub_100046034` 从 NSUserDefaults(app group) 读键 **`group.com.liguangming.FakeIPRange`**，默认 **`198.18.0.0/15`**。
- 解析：`sub_100045D50`（"a.b.c.d/n"，`inet_pton`+mask，校验在合法网段表 `unk_10055F09C` 内）。
- 布局（实测偏移）：

| 偏移 | 含义 |
|---|---|
| +0 | base IP（网络序） |
| +4 | mask |
| +8/+12/+16/+20 | base + {1,2,3,4}（xmmword_10055F080=[1,2,3,4]） |
| +12 | **DNS 地址**（dispatcher 中与 UDP dport53 联判） |
| +16 | **网关/控制通道地址**（UDP:80 → controlDispatcher） |
| +20 | **黑洞地址**（TCP/UDP → reject） |
| +24 | base+5；+28 末地址；+32 前缀长 |

- 判定命中 fake-IP：`(mask & addr) == base`。
- 格式化：`sub_1000461EC` 生成 `"::ffff:0:%x:%x"`（IPv4-mapped IPv6 伪地址）。
- IPv6 伪地址（dispatcher 特判）：dst 前 12 字节 == ASCII `"Shadowrocket"`，第 13 字节 == 0xF0 → DLWLwipRouteManager。

**反向映射**：DNS 劫持时把 域名→伪IP 存入 `DLWDNSContext.saveIp:domain:type:ttl:`；TCP accept / UDP 收包时用 `domainOfAddress:` 还原域名。

**DNS 隧道**（DLWDNSTunnel，93 方法）：
- 上游池：`systemServers/directServers/assignServers/alterServers/fallbackServers`。
- 传输：`fallbackTransportForQuery:` 支持 UDP / TCP / DoT(`DLWDotSocket`) / DoH(`DLWDohSocket`) / DoQ(`DLWDohSocket`+HTTP3) + ECH（`resolveECH:/lookupECH:/ipv6Probe`）。
- 伪造应答：`dummyIpRecordForName:type:`（给 fake-IP）、`writePacket:ip:ttl:domain:direct:ruleManager:`。
- 缓存/探测：`DLWDNSContext`（`resultForDomain:`/`saveDNSResult:`）、`testIPv6Enabled`/`preferIPv6`。
- 关键源：`resolve:options:callbackQueue:block:`、`writeDNSQuery:type:`、`dnsSocket:didReceiveData:fromServer:`。

### 2.7 Backend 契约与工厂

**注册表**（`+[DLWBackend initialize]`，静态字典 `qword_100801548`，28 项）：

| type 字符串 | 类 | type 字符串 | 类 |
|---|---|---|---|
| Shadowsocks | DLWSSBackend | Hysteria | DLWHysteriaBackend |
| ShadowsocksR | DLWSSRBackend | Hysteria2 | DLWHysteria2Backend |
| Vmess | DLWVmessBackend | TUIC | DLWTUICBackend |
| VLESS | DLWVmessBackend | Juicity | DLWTUICBackend |
| HTTP / HTTPS | DLWHTTPBackend | Mieru | DLWMieruBackend |
| HTTP2 / HTTP3 | DLWHTTP2Backend | WireGuard | DLWWireGuardBackend |
| Socks5 / SSocks5 | DLWSocksBackend | SSH | DLWSSHBackend |
| Trojan | DLWTrojanBackend | AnyTLS | DLWAnyTLSBackend |
| GFW.Press | DLWGFWPressBackend | OpenConnect | DLWOpenConnectBackend |
| Lua | DLWLuaBackend | TrustTunnel | DLWTrustTunnelBackend |
| Snell | DLWSnellBackend | MASQUE | DLWMasqueBackend |
| Relay | DLWGostBackend | Sudoku | DLWSudokuBackend |
| Brook | DLWBrookBackend | | |

**工厂**（`+[DLWBackend backendWithServer:delegate:depth:]` @0x1000ac6ac）：
```
if depth >= 9: return nil                                  // 链式递归上限
if !isKindOfClass(server, DLWServer): return nil
cls = registry[server.type]; if !cls: log "not support"; return nil
if delegate isKindOfClass(DLWChainBackend) or !server.forward:
    obj = [[cls alloc] initWithServer:server delegate:delegate]
    if server.supportsWebsocketTLS: obj = [DLWChainBackend websocketChainWithBackend:obj usingTLS:]
    return obj
else:
    return [DLWChainBackend initWithServer:server forward:server.forward delegate:delegate depth:depth]
```
另入口：`+[DLWBackend backendWithServer:group:delegate:]`。

**基类方法族**（DLWBackend，68 个）：`initWithServer:delegate:`、`backendConnectWithHost:onPort:isConnect:`、`backendHandshake`、`backendReadData:state:`、`backendWriteData:`、`backendNextReadLength`、`backendHasFailed`、`writeProxyWithBytes:length:`、`writeProxyWithData:startWriting:`、`httpRequstWrap:`/`httpRequstWrap:host:`/`httpRequstWrapLengthWithHost:`、`httpResponseParse:`/`httpResponseParse:length:processed:`、`sslContextWithSettings:`、`ALPN`、`finalHost`/`finalPort`、`tlsWrap`、`switchingProtocols`、`canSwitchToHTTP2`、`shouldCloseGracefully`、`policyFeedback`、`quicMatched`、`usesUDPTransport`、`flags`。
子类契约：实现 `backendConnect*`/`backendHandshake`/`backendReadData:state:`/`backendWriteData:`/`backendNextReadLength`；通过 `delegate`（=stream）回调 `writeProxyWithData:startWriting:` 写出，通过返回 NSData 交回读入。

### 2.8 加密热路径（以 DLWSSBackend 为例）

**连接建立**（`backendConnectWithHost:onPort:isConnect:` @0x1001bc3b4）：
```
setHost/setPort/setIsConnect; flags = 0
if !encryptor:
    s = server.settings
    encryptor = sub_10017B274(s, isEnc=1); decryptor = sub_10017B274(s, isEnc=0)
    sub_10017B458(encryptor, decryptor)                    // 关联(IV/子密钥共享?)
// obfs 关键词 → flags：
"http"|"cdn"      -> flags |= 4
"httpupgrade"     -> flags |= 4 | 0x200
"h1"              -> flags |= 4 | 0x40
"tls"             -> flags |= 8 ; tls = sub_10014E5D8(...) // simple-obfs TLS
"websocket"|"ws"  -> flags |= 0x20
"wss"             -> flags |= 0x20 | 0x80
"ssl"             -> flags |= 0x80
```

**握手**（`backendHandshake` @0x1001bcc9c）：按 flags 分派——
`0x20`(WS) 且 header 未发 → `websocketWriteHandshake`；`0x200`(httpupgrade) 且未发头 → `httpRequstWrap:`；已握手(0x10) → done；否则置 0x10、`handshakeBuffer:` 构造 SS 请求、`writeProxyWithData:startWriting:1`。

**SS 请求线格式**（`handshakeBuffer:` @0x1001bc858，`wa_buf_s`）：
```
buf = alloc(预估长度)
write address (sub_1000C1C14(buf, address))       // [ATYP][host][port]
if settings.var9: append random padding len(2) + padding
if server.ota && method 支持: sub_10017BA68(enc, buf)   // OTA 头
append pendingProxyData (dataSource.takeProxyDataWithBytes:)   // 首包负载
encrypt in place (sub_10017B63C(enc, buf))
if flags & 4: httpRequstWrap (host 随机)
elif flags & 8: simple-obfs TLS wrap (sub_10014E168)
elif flags & 0x20: websocketBinaryFrame
```
UoT 变体：datagram 模式下 address 用 `sp.udp-over-tcp.arpa`（v1）或 `sp.v2.udp-over-tcp.arpa`（v2）。

**发**（`backendWriteData:` @0x1001bce04）：
```
len = 明文长度 (+datagram 的地址长度)
outLen = sub_10017B5C0(encryptor, len)                 // 计算密文长度
buf = sub_1000C14E4(outLen); 写明文; [OTA]
sub_10017B63C(encryptor, &buf)                          // 原地加密
[flags&8: TLS wrap | flags&0x20: websocketBinaryFrame]
return NSData(dataWithBytesNoCopy: buf.ptr, buf.len, freeWhenDone:1)  // 零拷贝
```

**收**（`backendReadData:state:` @0x1001bd08c）：
```
sub_1000C1680(&buf, data.bytes, data.length)            // 拷入缓冲
flags |= 0x100
[flags&0x20: websocketParse → 头]
[flags&4: httpResponseParse → 是否连通]
[flags&8: simple-obfs TLS 解包 sub_10014E3F4]
if decryptor && buf.len: if !sub_10017B7B0(dec): state=1(错)
state: 0 正常 / 1 EOF / 2 CLOSE / 4 HANDSHAKE / 18 错误
return NSData(dataWithBytesNoCopy:...)   // 零拷贝
```

**cipher 统一派发**（`sub_10010EA00` enc / `sub_10010EC78` dec，`wa_shadowsocks_crypto_s`）：
按 `method->id`（字节 @ `method+112`）switch → 调 libsodium/自研；每次后 `sub_10010E994` 递增 nonce。实测 id 表：
`0x23/0x25/0x26`(`#%&`)=内部变体(`sub_100004484/4288/49B8`)、`0x27`=AES-256-GCM(`crypto_aead_aes256gcm_encrypt`)、`0x28/0x29`=ChaCha20-Poly1305-IETF(经 vtable `off_1007E8060/68`，16B tag)、`0x2A`=AEZ-384、`0x2B..0x2D`=LEA-GCM、`0x2E`=Rabbit128-Poly1305、`0x2F`=Deoxys-II。参数：密钥 @ `enc+173`，nonce/iv 基 @ `enc+96`。

**可增长缓冲**（`wa_buf_s`，`sub_1000C14E4` alloc / `sub_1000C15A0` append / `sub_1000C1614` grow / `sub_1000C1680` init-from-bytes）：
结构 `{ u32 type@+0; ...; size_t len@+16; size_t cap@+24; void* ptr@+32 }`；append 时自动扩容，仅 memcpy 新增段。

### 2.9 传输抽象

**DLWChainSocket**（统一门面）：
- 组成：`socket`(DLWTcpSocket)、`sockets`{host:port → socket}、`chainTransport`、`delegate`、`releaseQueue`。
- 类型/偏好：`type`（TLS 库切换）、`preferOpenSSL`、`fastOpenEnabled`、`isDatagram`、`underlying`。
- `connectToHost:onPort:withTimeout:error:`（@0x100083b78）：
  ```
  if type<=1 && ChainServer.enabled: return chainConnectToHost(...)   // 多跳链
  key = "host:port"
  if sockets[key]: underlying=1; socket=sockets[key]; delegate.tcpSocket:didConnectToHost:port:; return true
  if socket.isDisconnected: sockets[key] = socket
  else: new DLWTcpSocket(delegate, delegateQueue, releaseQueue); sockets[key]=new; socket=new
  socket.preferOpenSSL/fastOpen/userData=key/server/type/isDatagram
  return socket.connectToHost:onPort:withTimeout:error:
  ```
- 能力：`startTLS:`/`maybeStartTLS`/`tlsSettingsForTcpSocket:`、`switchToHTTP2`、`supportsMux`、`writeChainConnectData`/`writeChainAuthData`（链式隧道头）、fastOpen。

**DLWTcpSocket**（多态 socket，内层可插拔）：
- 内层：`nw`(Network.framework)、`lwipSocket`(DLWLwipSocket)、`quic`、`mux`(HTTP2)、`innerSocket`+deferred transport。
- `ensureLwipSocket`：`server.lowSocket.lwipContext.socketWithDelegate:self delegateQueue:localDelegateQueue`。
- `nw_writeData:`：`nw_connection_send(nw, dispatch_data_create(bytes,len,queue,^{release NSData}), default_msg, 1, completion)`（引用计数式零拷贝）。
- `nw_readDataToLength:`：`nw_connection_receive(nw, min=len, max=len?:4096, completion)`。
- TLS：`sslContextWithSettings:`（见 3.4）。

**TLS 库选择**（`DLWChainSocket.init`）：NSUserDefaults `group.com.liguangming.TcpTLSLibrary`：`Network`→type=1；`SecureTransport`→type=0；其它→preferOpenSSL=1。

---

## 三、控制面与扩展面（Tier 2 / 3）

### 3.1 规则引擎（DLWRuleManager，四源自适应）

`lookupAddrressWithDomain:`（@0x100091da4）：
```
if hostCount == 0: return nil
if hostCount <= 1023:                       // 小集：内存
    return hostTrie.searchDomain(host)
else:                                        // 大集：落库 + 后缀走查
    while host 长度在 [minHostLength, maxHostLength]:
        row = db.query("select value,type from host where name=? and host=? ORDER BY name,host DESC limit 1", hash(fileName), host)
        if row: return DLWHostRecord(row)
        if wildcardCount == 0: return nil
        host = host.substringFromIndex(第一个 '.' 之后)   // 逐级去首标签
    return nil
```
- `DLWDomainTrie.searchDomain:`（@0x1001d9b7c）：`CFDictionaryGetValue(domains, host)` 精确命中；未命中遍历 `wildcards`；`wildcardCount>17` 时用 `GCDLRUCache`（LRU）缓存结果。
- `DLWTrieRule`：**dastrie（double-array trie，darts-clone 系）** 静态 C 库——`_trie_ctx_new/_trie_load/_trie_load_string/_trie_retrieve/_trie_store_if/_trie_save/_trie_lookup_domain`，C++ `dastrie::builder<...>`。域名节点带类型位（1=精确/2=后缀/4/8=变体）做后缀+通配联合匹配；由 `saveTrieWithPath:/loadTrieAtPath:` 加载预编译文件。
- 其它索引：`alwaysRealIPTrie/mitmTrie/httpHostsTrie/lowPowerSystemDomainTrie`（同 DLWDomainTrie）、`domainWildcards`、`dstPortMap`、`asns/geoips`（MMDB：`lookupAsn:/lookupGeoCode:`，`min/maxAsnValue`、`min/maxCidrValue`、`hasIPCIDRTable`）。
- 相关：`hijackDNSWithAddress:port:`、`httpMatchWithHost:port:`（@0x100091cd8：`httpHostsTrie` 查值，低16位==1 且端口匹配）、`lookupMatchedPolicy:group:`、`allowUdpPort:`、`isBlockAllQUIC`。

数据源选择策略（可照搬）：内存哈希/trie（小集）→ SQLite 后缀走查（大集）→ 预编译 dastrie（规则集）→ MMDB（GeoIP/ASN）。

### 3.2 配置（DLWConfigReader / DLWServer / DLWBackendAddress）

- `DLWConfigReader`（FMDB/SQLite 封装）：`initWithName:/saveObject:/queryProxies/queryPolicies/removeObjectAtId:/allPolicies` 等；`+parseProxyOptions`、`+parseProxyWithName:value:`（超大键值解析器，含 scheme/type/参数解析）。
- `DLWServer`：`type/forward/uuid/obfs/settings/ota/randomHost/supportsWebsocketTLS:/supportsL3`。
- `DLWBackendAddress`：`parse/address/host/port/cleanup`（地址解析 ATYP:host:port）。
- 引擎内**没有** `ss://`/`trojan://` 等 scheme 串（scheme 解析在主 app）；引擎只认 `server.type` 名。

### 3.3 控制通道（主 app ↔ 扩展）

- `DLWTunnelControlChannel`：基于 **UDP socket** 与主 app 通信；`sendAction:payload:timeout:queue:completion:`、`udpSocket:didReceiveData:fromAddress:`、`ensureSocketOnQueue`、`updateAddress`。
- `DLWTunnelControlDispatcher.handlePacket:`（@0x1001dd9f8）：解 `DLWTunnelControlMessage.messageWithData:`（`dlw_decryptedNetworkData` → **JSON**，校验 `version==1` + `messageId` + `action`），action 分派：
  - `stats.read` → handleStatsRequest
  - `group.read` → handleGroupRequest
  - `tsnet.read`（Tailscale）→ handleTailscaleRequest
  - `dns.lookup` → handleDNSLookupRequest
  - 其余 → `writeResponsePayload:error:@"unsupported action"`
- `DLWTunnelControlMessage` 线格式（JSON，经 `dlw_decryptedNetworkData` 加密）：字段 `version/action/messageId/payload(/error)`；构造 `requestDataWithAction:payload:messageId:` / `responseDataWithAction:messageId:payload:` / `errorDataWithAction:messageId:error:`；读取 `actionFromMessage:`/`messageIdFromMessage:`/`payloadFromMessage:`/`isSuccessMessage:`；`newMessageId:` 生成 ID。
- `DLWMessageChannel`：基于 app group 文件（`Shadowrocket_%@.messages.nosync`、`com.liguangming.Shadowrocket.message.`）；字段 `tunnel/channel/identifier/timestamp/payload`。

### 3.4 TLS（自定义 OpenSSL 封装能力）

`sslContextWithSettings:`（@0x1000d8114）读取 settings 字典键：
`kCFStreamSSLPeerName`(SNI) / `GCDAsyncSocketSSLAllowInsecure`(校验模式) / `GCDAsyncSocketUseOCSPStapling` / `GCDAsyncSocketUseSessionReused`(+`GCDSSLSessionCache`) / `kCFStreamSSLCertificates`(客户端证书) / `GCDAsyncSocketSSLALPNProtocols` / `GCDAsyncSocketSSLProtocolVersionMin` / **`GCDAsyncSocketRealityPublicKey`+`RealityShortID`+`RealityVersionID`**(REALITY) / **`GCDAsyncSocketSSLECHConfig`**(ECH) / `GCDAsyncSocketSSLPinSHA256`(pin)。
对应能力函数：`SSL_set_tlsext_idna_sni`、`OpenSSLSetVerifyMode`、`OpenSSLSetALPNProtocols`、`OpenSSLEnableReality`、`OpenSSLEnableECH`、`OpenSSLSetPinSHA256`、`OpenSSLSetProtocolVersionMin`。

### 3.5 Lua 桥（完整 ABI 与 API）

**VM 初始化**（`sub_1000AF358(user,password,method,file)`）：`luaL_newstate` → `luaL_openlibs` → 注册模块 `http`(sub_10005BD48) / `crypto`(sub_1000D2300) / `network`(sub_10014D540) / `backend`(sub_100151084) → 注入全局 `settings={user,password,method}` → `luaL_loadfilex`+`lua_pcallk` 执行脚本。

**调用 ABI**（`-[DLWLuaBackend backendExecuteMethod:context:data:code:]` @0x10014403c）：
```
lua_getglobal(vm, method)
若为 function:
    lua_pushlightuserdata(vm, self_ptr)
    lua_pushlstring(vm, data.bytes, data.length)
    err = lua_pcall(vm, 2, 2)              // 2 参 2 返回
    *code = lua_tointeger(vm, -2)
    (str,len) = lua_tostring(vm, -1)
    lua_settop(vm, -3)
    if len == data.length && memcmp(str,data)==0: ret = data       // 复用原 NSData
    else: ret = NSData(str,len)
    lua_gc(vm, LUA_GCSTEP, 0)              // 每次调用推进一次增量 GC
else: 报错
```
即脚本函数签名：**`function(self, data) -> (code:int, data:string)`**；`self` 是 lightuserdata（供 backend 模块 API 使用）。

**`backend` 模块 API**（luaL_Reg `off_10071C738`）：

| Lua 函数 | C 实现 | 说明 |
|---|---|---|
| set_flags/get_flags | sub_100150848 | 读写支持位 |
| set_counter/get_counter | sub_1001508C4 | 计数器 |
| get_uuid | sub_100150940 | 连接 UUID |
| get_proxy_type | sub_1001509E0 | 代理类型 |
| get_address_type | sub_1001509FC | IPV4/INVALID/DOMAIN/IPV6 |
| get_address_host | sub_100150ADC | 目标域名/IP |
| get_address_bytes | sub_100150B7C | 原始地址字节 |
| get_address_port | sub_100150CC0 | 目标端口 |
| get_method_bytes | sub_100150D0C | cipher method |
| get_password_bytes | sub_100150DE4 | 密码 |
| write | sub_100150EBC | 写 socket |
| free | sub_100150F94 | 释放 buffer |
| debug | sub_100150FFC | 调试 |

枚举：`ADDRESS{IPV4=1,INVALID=2,DOMAIN=3,IPV6=4}`；`PROXY{NONE=0,HTTP_PLAIN=1,HTTP_TUNNEL=2,SOCKS_TUNNEL=3,REWRITE_LOCAL=4,REWRITE_302=5,REWRITE_REJECT=6,REWRITE_PROXY=7}`；`SUPPORT{NONE=0,TLS=1,DIRECT_WRITE=2,DIRECT_READ=4}`；`RESULT{ERROR=-1,SUCCESS=0,IGNORE=1,CLOSE=2,HANDSHAKE=3,DIRECT=4}`。

**其它模块**：`crypto`（hash/cipher 元表 `update/reset/clone`；`bytes/pseudo_bytes/add/seed/load/write`；key `generate/from_pem/to_pem/pubkey`；cert `add_pem/verify_pem`）；`network`（`htons/htonl/ntohs/ntohl`）；`http`（请求/响应构造解析）。

**`DLWLuaBackend` 钩子**（后端如何调脚本）：`backendSupportsWithContext:`（脚本是否接管）/`backendConnectWithHost:onPort:isConnect:`/`backendHandshake`/`backendReadData:state:`/`backendWriteData:`/`backendNextReadLength`/`backendTlsSettings`/`backendHasFailed`；状态 `data`/`counter`/`uid`。即：Lua 后端把每个协议生命周期点转成对脚本函数的调用。

### 3.6 JS / MITM / 脚本钩子（概述）
- JS 引擎：`DLWScriptJSCEngine` / `DLWScriptWebKitEngine` / `DLWWebKitRuntime(Pool)`（系统 JSC/WebKit 驱动 rewrite 规则）。
- MITM：`DLWTcpStream.mitmSSLHandshake`/`mitmParseRequest`/`mitmSendPendingData` + `DLWHTTP2MitmSession`；证书由 `DLWRuleManager generateLeafCertWithHostname:` 生成（`DLWCertManager`）。
- 脚本钩子：`isRequestScriptEnabled`/`isResponseScriptEnabled`/`scriptStreamWriteRemoteWithData:`/`scriptStreamWriteLocalWithData:`。

---

## 四、结构体 / 常量速查表

### 4.1 结构体偏移
- **Fake-IP** `xmmword_100801428`（36B）：见 2.6 表。
- **wa_buf_s**（可增长缓冲）：`{type@+0, ...; len@+16; cap@+24; ptr@+32}`。
- **wa_shadowsocks_crypto_s**：`method` 指针 @+16，method->id(byte) @+112。
- **DLWTcpTunnel**：`netif@+24`，`streams`，`queue`(lwip.global.queue)，`listener`/`listener6`。
- **DLWBackend**：`encryptor`/`decryptor`/`tls` 字段、`flags`、`delegate`(=stream)。

### 4.2 常量表
- **provider flags**：见 2.4。
- **SS obfs → flags**：`http/cdn`→4；`httpupgrade`→4|0x200；`h1`→4|0x40；`tls`→8；`ws`→0x20；`wss`→0x20|0x80；`ssl`→0x80。
- **cipher 方法 id → 算法**：见 2.8。
- **backend read state**：0 正常 / 1 EOF / 2 CLOSE / 4 HANDSHAKE / 18 错误。
- **控制 action**：`stats.read`/`group.read`/`tsnet.read`/`dns.lookup`；消息 `version==1`。
- **NSUserDefaults 键**：`group.com.liguangming.FakeIPRange`、`.TcpMaxReadLength.v2`、`.TcpTLSLibrary`、`.TcpFingerprint`、`.ProxyLoggingEnabled`、`.ChainProxy*`、`.UDPSocket*` 等。
- **特殊地址串**：`2001:c0a8:2b01::1`（主 lwIP IPv6）、`fd00:1234:ffff::10`（低层 lwIP IPv6）、`Shadowrocket`+0xF0（fake-IP IPv6）、`sp.udp-over-tcp.arpa`/`sp.v2.udp-over-tcp.arpa`（UoT）。

---

## 五、从零实现蓝图（Tier 4）

### 5.1 分层与开源等价物

| 层 | 原实现 | Linux/Android 等价物 | 难度 |
|---|---|---|---|
| 收包 | NetworkExtension packetFlow | /dev/net/tun + raw sock；VpnService+tun fd | 低 |
| 用户态 TCP | lwIP(pretend-TCP) + pbuf↔buffer 零拷贝 | 内核栈 + TUN 路由；或 lwIP/hev-socks5-tunnel | 中/高 |
| 每服务器 L3 栈 | DLWLowSocket + DLWLwipContext | 同 lwIP 库（多实例） | 高 |
| 出站 socket | DLWChainSocket + 多态 DLWTcpSocket | 自研 socket 抽象（trait/interface） | 中 |
| 协议后端 | 28 类 Backend 注册表 + 统一读写契约 | 单内核(sing-box/Xray 等价) 或自研 | 高 |
| 加密 | cipher 统一派发 | libsodium（同名算法） | 低 |
| TLS | 定制 OpenSSL(REALITY/ECH) | OpenSSL/BoringSSL + REALITY 实现 | 中/高 |
| 规则 | 四源自适应(内存/SQLite/dastrie/MMDB) | 同款库（SQLite、darts/trie、maxminddb） | 中 |
| 脚本 | Lua5.4 + JSC | Lua5.4 原生 + QuickJS/Goja | 中/低 |
| 控制通道 | UDP+JSON / 文件消息 | Unix domain socket / Binder | 低 |

### 5.2 里程碑与验收（建议顺序）
- M1 单条 TCP 直连：TUN 收 TCP → lwIP 终结 → 直连回写。验收：`curl http://<ip>` 通。
- M2 SS/Trojan 端到端：Backend 注册表 + SS/Trojan 握手与 AEAD。验收：抓包比对 SS 请求头 `[ATYP][host][port][payload]` 与加密帧。
- M3 UDP + DNS + Fake-IP：UDP 会话表、DNS 劫持、fake-IP 反查。验收：`nslookup` 返回伪 IP 且域名反查正确。
- M4 规则 + 配置：四源规则匹配 + 配置解析。验收：按规则直连/代理/拒绝命中。
- M5 脚本层：Lua backend 模块 + `f(self,data)->(code,data)` ABI。验收：trojan-backend.lua 等价脚本可运行。
- M6 多协议：逐个对齐 VMess/VLESS/Hy2/TUIC/WG/AnyTLS 等。

### 5.3 实现建议
- 先做“零依赖数据面骨架”（TUN↔lwIP↔流FSM↔Backend 接口），再逐协议填充。
- 并发用“每组件一条串行队列 + onQueue 判定”，避免全局锁。
- 缓冲层统一为“可增长 buffer + 零拷贝交接 NSData/ByteBuffer”，对齐原实现的性能特征。
- 规则引擎先实现内存 trie + SQLite 两源，后补 dastrie/MMDB。

---

## 六、自研与高级协议（Tier 2 深水区）

> 本节为增补：自研协议（Sudoku / VLESS-Encryption / Mieru）与 QUIC 系（Hysteria / TUIC / MASQUE / HTTP3）的内部结构。
> 函数量：mieru 273 / hysteria 96 / tuic 100 / masque 92 / amnezia 50 / tailscale 337 / wireguard 93 / quic 258 / ngtcp2 544。

### 6.1 Sudoku（自研，`wa_sudoku_*` 61 函数）

**客户端结构**（`wa_sudoku_client_new` @0x1004B7EAC）：`calloc(1,0x140)`；字段：`[0]`=user、`[1]`=key、`[17]/[18]`=两个 obfs 表（`wa_sudoku_obfs_new_with_table(serverHint, key, min,max)`）、`+2..`=`record` 子结构（`wa_sudoku_record_init` 由 `derive_psk_directional_bases` 的 32B 双向基生成）、`+108/109`=mode/cipher 选择、`+308`=method、`+310`=标志。method 默认 23(0x17)。

**AEAD record 层**（`wa_sudoku_record_encrypt` @0x1004BA08C / `_decrypt` @0x1004BA71C）：
- 明/密文按记录切分，单记录 payload ≤ 65507；总输出预估 `len + 30*ceil(len/0x7FFB) + 30`。
- **记录帧头 14B**：`[u16 长度(BE,=payload+28)][u32 counter(BE)][u64 nonce(BE)]`，随后 `[payload]` + 16B tag。
- 三种模式（`a1+109`）：`0`=初始化、`1`=直通（`sudoku_buf_cat`）、`2`=自研 AEAD（`sub_1004B9FDC/sub_1004BAA94`）；否则用 **ChaCha20-Poly1305-IETF**（`crypto_aead_chacha20poly1305_ietf_encrypt/decrypt`）。
- 计数器/随机 nonce：counter 从 `a1+64`（BE）递增；已发字节 `a1+96` 超过 `counter<<25 + 0x2000000` 时 counter++ 并重掷 64 位 nonce（`arc4random_buf`）。
- 解密侧维护 `a1+80`(counter)、`a1+88`(nonce+1)、`a1+108`(已开始标志) 做单调性校验。

**Obfs 层**（`wa_sudoku_obfs_encode` @0x1004BF138 / `_decode` @0x1004BF68C）：
- 表驱动字节置换：每输入字节经 16 字节表 `*(a1)+16*byte` 选 4 字节（`sub_1004BF5C0` 随机插入噪声字节 20539 表），输出长度 ≈ `5*len+1`；用 SPLITMIX64 常数 `0xBF58476D1CE4E5B9`/`0x94D049BB133111EB` 做确定性 PRNG 选表。
- decode 反向：筛标记字节 → 每 4 个一组取 min/mid/max 重排 → `sub_1004BF898` 查回原字节。

**Mux 层**（`wa_sudoku_mux_write_frame` @0x1004BD344 / `_read_frame` @0x1004BD628）：
- **帧头 9B**：`[u8 type(1..4)][u32 streamId(BE)][u8 ?][u24 length(BE)]`+`[payload]`；type∈{1,2,3,4}，length ≤ 0x40000。

**地址格式**（`wa_sudoku_read_address` @0x1004BFC28）：与 SS/V2Ray 一致：`ATYP(1=IPv4→4B,3=domain→1B len+str,4=IPv6→16B)`+`[u16 port(BE)]`。

### 6.2 VLESS-Encryption（`vless_enc_aead_*`）

`vless_enc_aead_new(alg, algLen, key, keyLen, aesGcm)` @0x1004C8EC0：
```
blake3_hasher_init_derive_key_raw(ctx, alg, algLen)
blake3_hasher_update(ctx, key, keyLen)
blake3_hasher_finalize(ctx, out32, 32)          // 32B 派生密钥
aead = aesGcm ? AES-256-GCM : ChaCha20-Poly1305(子进程 sub_1002AC688)
sub_10026538C(ctxt); sub_10026544C(ctxt, aead, out32, 32, 0, 0)
```
- `seal`/`open` @0x1004C9010/0x1004C90C0：nonce 缓存在 `+576`(12B)，未显式提供时 `increase_nonce` 后调 `sub_100265674`(seal)/`sub_100265AC8`(open)。
- `increase_nonce` @0x1004CBD10：对 12 字节小端计数器逐字节进位。
- 结论：**BLAKE3 KDF → 32B key → ChaCha20-Poly1305/AES-256-GCM + 12B 递增 nonce**（对应 2025 VLESS Encryption 规范）。

### 6.3 Mieru（DLWMieruCipher / DLWMieruSession / DLWMieruSegment）

**密钥派生**：`+[DLWMieruCipher hashedPasswordWithUser:password:]` → `timeSaltsAtDate:` → `deriveKeyWithHashedPassword:salt:`（PBKDF 族 + 时间盐）。
**非话加扰**：`applyCommon64PrefixToNonce:` / `applyPrintablePrefixToNonce:` / `applyTrafficPatternToNonce:` / `applyUserHintToNonceIfNeeded:` / `trafficPatternNoncePrefixLength` —— nonce 前缀携带可打印流量特征（伪装）。
**加解密**：`encrypt:nonce:` / `decryptBytes:length:intoBuffer:bufferLength:advanceState:` + `increaseImplicitNonce` / `randomNonce`（隐式 nonce 递增）。
**会话/分段**：`DLWMieruSegment` 字段 = `sessionId/seq/unAckSeq/windowSize/fragment/prefixLen/suffixLen/statusCode/protocolType`；`DLWMieruSession` 做可靠流：`ackSentPacketsForStream:upToSeq:` / `bufferReceivedMeta:payload:stream:` / `closeStreamWithId:isDatagram:`（类 TCP 分段+ACK+窗口）。
**Backend**：`DLWMieruBackend` = `atyp` + `backendReadNextDatagram` + `wrapDatagram:`（UDP 分帧）。

### 6.4 QUIC 系：DLWHTTP3Session（通用）/ DLWHysteriaSession

**DLWHTTP3Session**（通用 QUIC/HTTP3 载体，供 DoQ/MASQUE/部分协议复用）：`setupQuic`(@0x100055468) + `setupHTTP3`(@0x100056190)；`submitRequestHeadersWithStreamId:` / `submitPayload:withStreamId:` / `submitProxyPayload:withStreamId:`；`writeVecs:length:ecn:` + `flushEgress`（定时 flush）；`notifyDidHandshake/notifyDidReadData/notifyAckWriteWithLength:`；`quicVersion`、重连 `reconnect`。底层 ngtcp2/nghttp3。

**DLWHysteriaSession**：QUIC 之上跑自定义协议：
- `setup`/`setupQuicConnection`(@0x10019C038)/`setupHTTP3`(@0x10019D4EC)；
- 认证：`sendHyteriaClientHello`(@0x1001A2164) / `sendHyteria2AuthRequest`(@0x1001A1A7C) / `resendHyteria2AuthRequest`；
- 混淆：`obfsBytes:length:encoded:`(salamander obfs)；
- **端口跳变**：`hopSocket` / `hopTimer`（hop 定时换端口）；
- 速率：`upmbps`/`downmbps` + `adjustTimer`（Brutal 拥塞控制风格）；`flushTimer`；
- 多流：`sendBytes:length:streamId:flags:timestamp:` / `writePayload:streamId:number:isDatagram:` / `notifyDidReceiveDatagram:`。

其它（TUIC 100 / MASQUE 92 / AmneziaWG 50 / Tailscale 337 / WireGuard 93 函数）：结构同构，均以 `DLWHTTP3Session`/`DLWTcpSocket`/`DLWUdpSocket` 为底座，各自实现握手与分帧；AmneziaWG 含 header protection/junk packet 参数解析（见 notes 字符串）。这部分按需后续逐协议下钻。

---

### 6.5 WireGuard / AmneziaWG / Tailscale

**WireGuard（Go 版移植为 C，`_wireguard_*`）**：
- 握手与状态机：`_wireguard_device_init` / `_wireguard_create_handshake_initiation` / `_wireguard_create_handshake_response` / `_wireguard_process_initiation_message` / `_wireguard_process_handshake_response` / `_wireguard_process_cookie_message` / `_wireguard_create_cookie_reply` / `_wireguard_start_session` / `_wireguard_force_handshake`。
- 数据面：`_wireguard_tick` / `_wireguard_read` / `_wireguard_write` / `_wireguard_next_tick_time_ns`。
- 校验与密码：`_wireguard_check_mac1/mac2` / `_wireguard_check_replay` / `_wireguard_xsalsa20poly1305_encrypt/decrypt` / `_wireguard_tai64n_now` / `_wireguard_nacl_box_precompute`（X25519+NaCl box）/ `_wireguard_base64_encode/decode`。
- ObjC 包装 `DLWWireguardSocket`：`initWithServer:` / `parseObfsParam` / `parseReserved` / `sendHandshakePacket` / `sendTickPacket` / `sendRawPacket` / `sendSocketBuffer:length:` / `doReadData:` / `scheduleNextTickPacket` / `relaySocket:...`。
- `DLWWireGuardBackend` 轻量：仅 `backendConnectWithHost:onPort:isConnect:` + `backendHandshake`（底层走 `DLWWireguardSocket`）。

**AmneziaWG（WG 混淆）**：
- 参数：`+[DLWAmneziaWGSettings settingsWithString:]` @0x1000C2154——接受 **JSON 字典** 或 **9 字段串** `jc,jmin,jmax,s1,s2,h1,h2,h3,h4`。
- 混淆器 `DLWAmneziaWGObfuscator`：`initWithString:`（解析） / `obfsBuffer:length:capacity:` / `deobfsBuffer:src:length:` / `deobfsHeaderProtectedBuffer:src:length:`（**header protection**） / `magicHeaders` / `randomJunkPacket` / `junkPacketCount` / `randomTrailerSizeForPacketSize:udpWindow:` / `updateUDPWindowWithPacketSize:` / `getV3Config:` → 下发 `_wireguard_set_amneziawg_v3_config` / `_tunnel_set_amneziawg_v3_config`。
- Junk 生成器：`DLWAmneziaWGJunkManager`（`parseTag:` / `parsePacketGeneratorWithName:input:error:` / `generatePackets`）+ `DLWAmneziaWGJunkGenerator`（tag 语法类似 `<b 0x..><c>..`）。校验：tag 必须唯一、名字 2 字符、size<1000、junk 序号连续。

**Tailscale**：
- 隧道门面 `DLWTailscaleTunnel`：`enabled` / `configureOnQueueStartIfNeeded:` / `configuredServerFromDefaults` / `routingServerForHost:` / `shouldRouteIPv4/6Address:` / `routeState`(`CanRoute:`/`IsReady:`) / `magicDNSResultForHost:` / `exitNodeRoutingServer` / `normalizedControlURL:` / `identifierForServer:`。
- 底层 tailscale Go 栈（magicsock/derp/disco/netmap 等，匹配 185 个函数）+ `DLWTailscaleSocket` 桥接 WireGuard tick：`nextWireGuardTickTime` / `wireGuardSessionReady(ForDestination:isV6:)` / `scheduleNextWireGuardTickIfNeededWithNext:` / `wireGuardTickDueForNext:`。
- 配置键（NSUserDefaults）：`DLWTailscaleEnable/AuthKey/ControlURL/ExitNode/AlwaysUseDerp/UseSubnets/LowPowerMode/ResetIdentity`（见 §4.2）。

---

### 6.6 QUIC 系协议线格式（MASQUE / TUIC / Hysteria2）

共同底座：**ngtcp2**（544 函数）+ **nghttp3**；`DLWHTTP3Session`/`DLWHysteriaSession`/`DLWTUICSession` 均继承同一 QUIC 会话框架（`setupQuic(Connection)` / `flushEgress` / `notifyDidHandshake` / `reconnect` / `tries`）。

**MASQUE（HTTP/3 CONNECT，RFC 9298）**：
- `submitProxyPayload:withStreamId:` @0x100057958：先解 SOCKS5 风格头 `[u16 hostLen(BE)][host:port][auth(可选)]`，再 `ngtcp2_conn_open_bidi_stream` + `nghttp3_conn_submit_request`，请求头：`:method=CONNECT`、`:authority=<host:port>`、`accept-encoding=identity`、`user-agent=<浏览器UA 或 TrustTunnel/1.0>`，可选 `proxy-authorization`、可选 `padding`。
- **padding**：随机 16~31 字节，前 16 字节为 `arc4random` 的十六进制字符（表 `asc_100680DB9`），余下填 `~`(0x7E)。
- `DLWMasqueSocket`：`setupSessionOnQueue` / `startMasqueSessionWithLocalAddress:remoteAddress:` / `localAddressForMasquePath...` / `remoteAddressForMasquePath...`（RFC 9298 capsule 地址）/ `fakeIPv4AddressWithHost:port:` / `clampMasqueMTU` / `handleIncomingIPPacket:length:` / `sendOutboundPacketOnQueue:` / `scheduleTickTimerWithDelay:`。→ 完整 IP-over-HTTP3 客户端。

**TUIC v5**：
- `setupQuicConnection`(@0x1000958BC)；认证：`sendAuthenticate`(@0x10009A090)（uuid+token 写入鉴权流，`authenticateStreamId`）/ `retryAuthenticate`；
- 传输：`doWriteBidiDataWithSocket:`(双向流) / `doWriteUniDataWithSocket:`(单向流) / `doWriteQuicDataWithItem:datagram:socket:`；
- 数据报：`datagramId` / `notifyDidReceiveDatagram:native:`；
- 其他：`sendDissociate:` / `sendHeartbeat` / `sendCloseFrame` / `version`（v5）/ `hopSocket`+`hopTimer`（端口跳变）。
- 命令字（实测观察，待逐函数确认）：`sendDissociate:` 取 `772`/`773`（≈`0x0304`/`0x0305`）；`sendHeartbeat` 为 `[0x00][0x04]` 类短帧；`sendCloseFrame` 为 `[0x01][0x00]`。

**Hysteria2**（见 §6.4）：QUIC + HTTP/3（`setupHTTP3`）上跑认证（`sendHyteria2AuthRequest`）、salamander obfs（`obfsBytes`）、Brutal 速率（`upmbps/downmbps`+`adjustTimer`）、多流（`sendBytes:length:streamId:flags:timestamp:`）。

### 6.7 KCP / mKCP / smux 与 HTTP/2 mux
- **KCP/mKCP**：`DLWKcpSession`/`DLWMkcpConnection`/`DLWKcpConfig`（`smuxver` 字段）——KCP 上跑 **smux** 复用，帧含 version/cmd/length/sid（字符串：`invalid smux version/command`、`open/close/fin stream id`）。
- **HTTP/2 mux**：`DLWHTTP2UpstreamConnection`/`DLWHTTP2H1ConnectionWrapper`/`DLWMuxSession`（`switchToHTTP2`、`addHTTP2SessionWithSocket:queue:completion:`）；作为 `supportsMux` 协议（VMess/Trojan-gRPC 类）的多路复用底座。

---

### 6.8 链式代理 / 长尾协议 / DNS 传输

**链式代理（多跳）**：`DLWChainBackend`（工厂层）→ **`DLWChainTransport`**（每跳一层）→ `DLWChainSocket`。
- `DLWChainTransport initWithAddress:server:forward:chainSocket:` @0x10002B464：封装单跳；持有 `backend`、`currentRead`/`readQueue`（读排队）、`tlsStarted`/`transportHandshaked`。
- 关键：`startTLS:`/`startTLSIfNeeded`、`switchToHTTP2IfPossible`、`wrapData:`、`takeProxyDataWithBytes:length:`、`isPreTLSBackendRequired`/`backendPreTlsSettings`（下层协议需先跑在自己之上再 TLS）、`writeProxyWithData:startWriting:`。→ 每跳可独立 TLS/HTTP2，嵌套成多跳。
- 链头的写入有专门函数：`-[DLWChainSocket writeChainConnectData]` / `writeChainAuthData`（见 §2.9）。

**AnyTLS（DLWAnyTLSSession，帧协议）**：
extension 会话 = 帧多路复用：`sendPasswordFrame`（初始鉴权）→ `openFrameWithStreamId:` / `writeFrame:tag:` / `parseFrameWithBuffer:length:` / `handleMessageWithBuffer:length:` / `handleFrameWithZero:`（FIN）/ `sendHeartRequest`/`sendHeartResponse`（PING/PONG）/ `closeStreamWithId:isDatagram:`；`padding` 字段。

**GOST（DLWGostBackend / DLWGostSession）**：`chunkLength` + `backendParseData:`/`backendReadNextDatagram`（分块数据 + datagram）；WS 握手模板（`DLWGostSession tcpSocket:didConnectToHost:`）：`GET %@ HTTP/1.1\r\nHost: %@\r\nUser-Agent: Mozilla/5.0\r\nSec-WebSocket-Key: %@\r\nSec-WebSocket-Version: 13\r\nConnection: Upgrade\r\nUpgrade: websocket\r\n\r\n`（另含 `usingTrojan`/`sendTrojanUserHash` → 可当 Trojan 转发）。
**Brook（DLWBrookBackend）**：`backendNextReadLength` + 简单握手（`backendHandshake`/`backendReadData:state:`）。
**Snell（DLWSnellSession）**：`isMux`（v4 多路复用），与 §6.7 mux 同底座。

**OpenConnect（DLWOpenConnectSocket，127 函数，完整实现）**：
- 认证（XML over HTTP）：`generateInitXML` → `generateReplyXMLForAuthFields:includeGroupSelect:` → `handleAuthInitData:`/`handleAuthReplyData:` → `applyTunnelConfigurationFromResponse` → `sessionTokenFromAuthReplyDictionary:`/`cookieHeaderValueIncludingSessionToken:`。
- 数据面 **CSTP**（TLS 内的 TUN）：`generateConnectRequest`/`sendRequestWithXML:` → `sendCSTPFrameWithType:payload:`/`processCSTPBuffer`，参数 `cstpMTU/cstpDPD/cstpKeepalive/cstpRekeyTime/cstpRekeyMethodNewTunnel`。
- 可选 **DTLS** 通道：`doDTLSHandshake`/`sendDTLSFrameWithType:payload:`/`flushDTLSWriteBIO`/`dtlsMasterSecret`/`dtlsSessionID`/`dtlsDPD`/`dtlsKeepalive`/`dtlsRekeyTime`。

**DNS 传输层（三种）**：
- **DNSCrypt v2**：`DLWDNSCryptSession`（`initWithProviderPublicKey:`/`encryptQuery:tcp:clientNonce:`/`decryptResponse:clientNonce:`/`updateCertificateFromDNSResponse:`/`parseCertificate:`，X25519+XSalsa20）+ `DLWDNSCryptSocket`（UDP+TCP 双传输、证书获取/刷新定时、`queuedQueries`/`pendingQueries` 调度、`supportsRetryForQueryId:`）。stamp 由 `+[DLWDNSCryptStamp stampWithString:error:]` 解析：`sdns://` + base64url(`-`/`_`，补 `=`)，去 `#fragment` 后解出 `[protocol=DNSCrypt(0x01)][addr][32B provider key][provider name]`（标准 DNSCrypt stamp，含 IPv4/IPv6/端口校验）。
- **DoH**：`DLWDohSocket`（`submitGetRequest:`/`submitPostRequest:`/`submitRequest:`；`upgrade` 从 H2 升到 H3；`shouldUseHTTP3`；`quic`/`h2Query`/`h3Query`；`startPingTimer`；`writeFallbackDNSData:type:`）。升 H3 条件：`(flags & 0x1188)==0x88` 且 `quic` 连接非空。
- **DoQ**：`DLWDoqSocket`（`setupQuic`/`setupHTTP3`；`sendQuicQuery`/`sendHTTP3Query`/`sendHTTP3GetQuery`/`sendHTTP3PostQuery`；`generateFakeAddress`；`relay`/`upgrade`/`maybeUpgrade`；基于裸 UDP socket + kqueue 事件）。

---

### 6.9 逐字节帧格式（AnyTLS / TUIC）

**AnyTLS（`DLWAnyTLSSession`）**：
- **密码帧**（`sendPasswordFrame` @0x1000490A4，连接后首发）：`[SHA-256(password) 32B][u16 padLen(BE)][padding padLen]`（总长 34+pad，pad 由 `DLWAnyTLSPadding generateRecordPayloadSizesForPacket:` 产生，用于流量整形）。
- **帧层**（`writeFrame:tag:`）：open frame 的 payload（`openFrameWithStreamId:` @0x100049458）为 `[u8 cmd=1][u32 streamId(BE)][u16 0]`（7 字节）；读侧由 `parseFrameWithBuffer:length:` 解 cmd/sid/len。
- 控制：`handleFrameWithZero:`（len=0 的 FIN）、`sendHeartRequest`/`sendHeartResponse`（PING/PONG）、`closeStreamWithId:`；`flags &= 0xFFFFFE7F` 复位流状态。

**TUIC v5（`sendAuthenticate` @0x10009A090）**：
- 认现在 **uni 流**上（`ngtcp2_conn_open_uni_stream`），`authenticateStreamId` 记忆。
- v5（或 version==0）：构造 **50 字节** `[u16 version][16B uuid][32B token]`，其中 `uuid = uuid_parse(server.user)`，`token = sub_10036A9E0(...)`（以 password 为密钥、uuid 为输入的 32B 派发/HMAC）；`sendData:streamId:flags:` 的 flags = `2*(version==5)`。
- v4（兼容）：`[u16 4][32B blake3(password)]`（34B）用 `sendFinWithData:` 发出。
- 后续数据用双向/单向流与 datagram（见 §6.6）。

---

### 6.10 Hysteria2 帧 / MITM 证书链 / HTTP 重写

**Hysteria2 握手（`sendHyteriaClientHello` @0x1001A2164）**：
- `ngtcp2_conn_open_bidi_stream` 开双向流，构造 bidi 流请求：`[u8 type=3][u64 upBps(BE)][u64 downBps(BE)][u16 authLen(BE)][auth(password)]`（共 19+len）；速率 = `125000 * upmbps`，缺省 `12500000`（12.5Mbps）。用 `sendBytes:length:streamId:flags:` 以 **flags=2** 发出。
- UDP/其他类型请求见 `sendHyteria2AuthRequest`（同构，type 不同）。

**Hysteria2 认证（`sendHyteria2AuthRequest` @0x1001A1A7C）**：QUIC/HTTP-3 上的 **HTTP POST /auth** 请求（经 nghttp3 提交）：头 `:method=POST`、`:scheme=https`、`:authority=hysteria`、`:path=/auth`、`content-length=0`、`user-agent=<UA>`、**`hysteria-auth=<密码>`**、**`hysteria-cc-rx=<downmbps>`**、**`hysteria-padding=<随机 256..2815>`**；流由 `ngtcp2_conn_open_bidi_stream` + `nghttp3_conn_*writev_stream` 发出（`writeVecs:`）。

**Hysteria2 obfs = salamander（`obfsBytes:length:encoded:` @0x1001A2488）**：
- 前缀长度 = `8`（flags&0x400）或 `16`；编码时前缀 `arc4random_buf` 随机。
- 对前缀之后的字节：`out[i] ^= hash[i & 0x1F]`，其中 `hash = HASH(obfsParam || prefix)`（flags&0x400 用 BLAKE2/3 变体 `sub_1002A4BCC/4C24/524C`，否则 `CC_SHA256`）。

**MITM 证书链**：
- `DLWMitmItem`：持有 CA cert/key（`CACert`/`CAKey`/`CAHash`）、`certNID`/`keyNID`/`iterations`/`macIterations`、`http2`；`initWithPKCS12Data:passphrase:` / `parseWithPKCS12Data:passphrase:`（导入 PKCS#12）/ `parseNidWithString:` / `trustEvaluate`。
- 叶证书生成：`-[DLWRuleManager generateLeafCertWithHostname:]` / `generateLeafCertWithHostname:subjectName:mitm:`（OpenSSL 签发）；容器 `DLWHTTP2MitmSession`（MITM 的 HTTP/2 会话）。

**HTTP 重写（`DLWHTTPRewriteManager`）**：
- `init`/`addAction:`/`lookupWithUrlString:`（按 URL 查规则）/`count`/`cleanup`；
- 规则构建：`parseHeaderRewriteWithString:`（头重写）/`parseBodyRewriteWithString:`（体重写）/`parseMapLocalWithString:`（本地映射）。
- 与 `DLWScriptStream` 的 `rewriteRequestWithUrl:block:` / `sendHTTPRewrite*` 联动。

---

## 七、剩余待补（后续增量）
- 各协议 UDP/datagram 子帧与重传策略的逐协议细化（Hysteria2/TUIC/KCP 已部分覆盖）。
- mDNS / DNSCrypt 证书链 / DoH→H3 升级 的会话细节。
- 内存/性能调优细节（pbuf 零拷贝边界、GCDLRUCache 调参）；主 app 侧 Generic 配置/节点导入与测速分组。

> 本轮已覆盖：§6.1 Sudoku、§6.2 VLESS-Enc、§6.3 Mieru、§6.4/6.6 QUIC 系、§6.5 WG/AmneziaWG/Tailscale、§6.7 KCP/smux/HTTP2 mux、§6.8 链式与长尾、§6.9 AnyTLS/TUIC、§6.10 Hysteria2/MITM/重写、§6.11 Trojan/VMess/VLESS、§6.12 SSR、§6.13 Brook/Snell、§6.14 KCP/mKCP。

---

### 6.11 Trojan / VMess / VLESS 线格式

**Trojan（`generateAuthData` @0x10013F2F0）**：请求 = `hex(SHA224(password))`（长度 = `settings[3]`）`+ CRLF + cmd + [ATYP][host][port] + CRLF + payload`。
- cmd：`01`=CONNECT、`03`=UDP ASSOCIATE(isDatagram)、`F0 01`=其他(flags&8)；可选加密(flags&4) `sub_10017B63C`；MUX 帧由 `generateMuxData` 生成；`remainLength` 控读取长度。

**VMess（`backendEncodePacketWithBuffer:data:` @0x1000D0C50）**：缓冲区 = `[32B 头/认证] + addr + 数据`（长度 = dataLen + addrLen + 32）；`backendWriteVmessData` 写入；解码由 `backendParseData` + `packetParser`。

**VLESS（与 VMess 共用 DLWVmessBackend）**：内部为 C 对象 `vless_stream`：
- `vlessStreamInit`：取 `server.uuid`；可选绑定加密上下文 `VLESS_STREAM_set_enc_ctx`（即 VLESS-Encryption，flag 0x800000）/ 借用 TLS `VLESS_STREAM_set_borrowed_ssl`。
- `vlessStreamHandshake` / `vlessStreamTransformBytes:length:operation:` / `vlessStreamFree`；写入 `backendWriteVlessData`，读 `backendReadData:state:`。

**注意**：VMess/VLESS 的 AEAD 细节（VMess 的 KDF、VLESS-Enc 的 BLAKE3+nonce 见 §6.2）与中继 `backendXUDPPacket` 为下一层。

---

### 6.12 ShadowsocksR（DLWSSRBackend）

- 上下文：`sub_10017AAB8` 建 `wa_shadowsocksr_ctx_s`（SSR 专用，含 protocol/obfs 插件状态）；加解密器与 SS 共用 `sub_10017B274(settings, isEnc)`（见 §2.8）。
- obfs/protocol 插件：`sub_1000EB3B0`（取值）/`sub_1000EB310`（释放）。
- 握手（`backendHandshake` @0x100162730）：`sub_1000C14E4` 分配（预估 `addrLen+258`）→ `sub_1000C1C14` 写地址 → [OTA，可选 `sub_10017BA68`] → `sub_100162B68()` 生成随机 IV（两次 = 32B）→ 加密写出。
- `encryptBuffer:`/`backendWriteData:`/`backendReadData:state:` 与 SS 同构（复用 §2.8 的 cipher 派发与缓冲）。

---

### 6.13 Brook / Snell

**Brook（DLWBrookBackend）**：
- 握手（`backendHandshake` @0x1001AB554）：缓冲区 `[u32 salt/seq(BE)][cmd][...][addr][port(2)]`，cmd 视模式为 `0x01/0x03/0x04`（预估长 57/69/`addrLen+54`）；然后用 Brook 自带密码 `sub_100110228(encryptor,&buf)`（非 libsodium 通用派发），最后 `dataWithBytesNoCopy` 零拷贝输出。
- 读长提示：`backendNextReadLength` 用 `sub_10017B9A8(decryptor)` 取剩余明文长度（flags 无关时）。

**Snell（DLWSnellBackend / DLWSnellSession）**：
- 与 Brook 同构：后端委派到 `DLWSnellSession`（`sessionWithServer:delegate:`）；方法 `appendUDPAddressToBuffer:`（UDP 地址追加）、`backendWriteFinal`（未帧）、`backendReadNextDatagram`（UDP 分帧）；`isMux` 支持 v4 多路复用。
- 具体版本（v4/v5）差异在 `DLWSnellSession` 内部，待逐方法下钻。

---

### 6.14 KCP / mKCP（kcptun 风格）

**配置** `DLWKcpConfig`：`chunkLength`、`smuxver`、`command`、`dscp`、`dataShards`(FEC)、`nocomp`、`keepalive`、`maxNoops`、`noops`、`kcpVersion`（对应 kcptun 参数：模式/窗口/FEC/无延迟/重传等）。

**会话** `DLWKcpSession`：KCP over UDP：`kcpInput:length:` / `kcpReceive:` / `kcpSend:length:` / `kcpSendv:iovcnt:` / `kcpUpdate:` / `kcpFlush:` / `kcpNoop:` / `kcpConsume` / `kcpBytesAvailable`（即 ikcp API 封装）；`createSocket`/`hopSocket`+`hopTimer`（端口跳变）；`flushTimer`；流：`addStream:`/`closeStreamWithId:isDatagram:`/`handshakeQueueStreams`。

**分组密码** `DLWKcpBlockCrypt` 家族：`AES(128/192/256)-GCM`、`AES-CFB`、`3DES`、`Blowfish`、`Cast5`、`Salsa20`、`XTEA`、`Twofish` 等；字段 `aeadMode`/`blockSize`/`keySize`/`derivedKey`；`initWithPassword:keySize:`/`initContextWithAEAD:`/`encryptBuffer:`/`decryptBuffer:`。

**smux**：`DLWKcpConfig.smuxver`；分帧含 version/cmd/length/sid（字符串：`invalid smux version/command`、`open/close/fin stream id`）；`DLWSudokuBackend usesMuxAdapter` 表明 Sudoku 也走同一 mux 适配层。

---

### 6.15 DNS 报文与结果模型

**请求编码**（`+[DLWDNSRecord DNSRequest:IPv6:]` @0x1000A7078）：**标准 DNS 线格式**（自研，非库）：
- 12B 头：ID=随机(`bswap32(arc4random())>>16`)、flags=`0x0100`(RD)、QDCOUNT=1、其余 0。
- QNAME：逐标签 `[len][label]`，末尾 `0x00`。
- QTYPE：A=1 / AAAA=28(即 0x1C) 等；`+[DLWDNSRecord AAAADNSRequest:]`/`ADNSRequest:` 为便捷封装。
- `parseDNSResponse:length:` 解析应答记录。

**HTTPS/SVCB**：`+[DLWDNSHTTPSRecord responseWithRData:length:]`（ECH/HTTPS 记录）。

**结果模型** `DLWDNSMessage`：`ID`/`domain`/`address`/`addresses`/`result`/`server`——DNS 解析结果对象（供 `DLWDNSContext` 缓存与 fake-IP 反查）。

---

### 6.16 HTTP/2 代理与 MITM 请求模型

- `DLWHTTP2ProxyRequest requestWithFrame:`：从 HTTP/2 HEADERS 帧解析伪首部 `:method`/`:scheme`/`:path`/`:authority` + 普通头（`user-agent`），组装请求模型；字段 `clientStreamId`/`body`/`endStream`(=hasFlag:1)/`allowScripting`/`policy`（由 `getPolicy:skipScripting:fromValue:` 得出）；缺省 `method=GET, scheme=https, path=/`。
- 配套类：`DLWHTTP2ProxyMessage`（消息体）、`DLWHTTP2ProxyCoordinator`（协调）、`DLWHTTP2RuleMatcher`（规则匹配）、`DLWHTTP2H1Simulator`（H2→H1 模拟，供重写/脚本）、`DLWHTTP2FrameCodec`（帧编解码）、`DLWHTTP2Header`（头构造）。
- 与 MITM（§3.6）联动：在 MITM 下对 HTTP/2 流量做头/体重写与脚本注入。

---

### 6.17 规则文件语法（DLWRuleManager）

规则行格式：`TYPE,ARG[,策略][,no-resolve][,extended-matching]`（策略可为 DIRECT/PROXY/REJECT 或分组名）。支持的关键字：
- 域名：`DOMAIN` / `DOMAIN-SUFFIX` / `DOMAIN-KEYWORD` / `DOMAIN-WILDCARD` / `HOST-SUFFIX` / `HOST-KEYWORD`。
- IP：`IP-CIDR` / `IP-CIDR6`(=`IP6-CIDR`) / `SRC-IP` / `DEST-IP`(=`DST-IP`) / `GEOIP` / `IP-ASN`。
- 其他：`PROTOCOL` / `DEST-PORT`(=`DST-PORT`) / `NETWORK` / `USER-AGENT` / `URL-REGEX`。
- 引用与脚本：`RULE-SET` / `DOMAIN-SET` / `SCRIPT,%@`；段落：`payload:`（RULE-SET 内容段落）。
- 标志：`no-resolve`（不触发 DNS）、`extended-matching`（扩展匹配）。
加载入口：`-[DLWRuleManager loadWithFileName:]` / `loadWithFileName:routingType:`；编译为 §3.1 的四级索引。

---

### 6.18 节点配置模型（DLWServer 字段字典）

`DLWServer` = 单个节点的完整档案（`initWithDictionary:`/`toDictionaryWithFilter:`/`JSONDictionary`/`initWithCoder:`）。主要字段：
- 基本：`type`(协议类名) / `host` / `port` / `ip` / `title`(`localizedDescription`) / `user` / `uuid` / `password` / `method` / `encryption` / `weight` / `flag` / `filter` / `dns`。
- 混淆/插件：`obfs` / `obfsHost` / `obfsParam` / `obfsParams` / `ota` / `padding` / `plugin` / `pluginParam` / `proto` / `protoParam` / `mode` / `alterId` / `reserved` / `xtls` / `h2` / `path`。
- TLS：`tls` / `tlsProfile` / `allowInsecure` / `pinSHA256` / `hpkp` / `alpn`(`alpns`) / `cert`(`certs`) / `ech` / `rawECH` / `serverECH` / `rawPublicKey`(`publicKey`) / `rawShortId`(`shortId`) / `privateKey` / `peer` / `fragment`。
- HTTP2：`HTTP2Path` / `HTTP2Authority` / `ws_earlyData` / `ws_pluginEarlyData`（`parseEarlyDataPath:`）。
- 传输/链路：`mux`(`muxType`/`muxForward`) / `udp` / `uot` / `mtu` / `tfo` / `keepalive` / `upmbps` / `downmbps` / `chain` / `forward`(`rawForward`) / `lowSocket` / `sudoku_config`（`createSudokuSettings:`）/ `luaFile`。
- 订阅/分组：`subscribeServers` / `isSubscribe(-Child/Hidden)` / `popSubscribeServers` / `isLocal(-Child/Group)` / `isVirtual` / `link`(`linkURL`) / `created`/`updated`/`fails`。

**能力谓词**（决定入站流如何走）：`supportsMux/TLS/HTTP2/UDP/Datagram/L3/Proxy/Relay/FinalRelay/OverUdp/IPOnly/UdpOnly/ECH/RemoteECH/Trojan/Plugin/PluginTLS/PluginMux/PluginForward/Cloud/Fallback/SelfTLS/Cert/TFO/Xudp`，及 `needsTLSWrapBackend` / `shouldCloseOnChainMissing` / `maybeSupportsHTTP2` / `maybeSupportTLS`。

> 关键：入站流根据这些谓词决定是否需要 TLS 包裹、mux、UDP 旁路、链式等（对应 §2.7 工厂的 `server.forward` / `supportsWebsocketTLS:` 分支）。

**会话类选择** `-[DLWServer sessionClass]`：`supportsHTTP2`→`DLWHTTP2Session`；`plugin==kcptun`→`DLWKcpSession`；其余按 mux/协议子类返回对应的 `*Session`（如 AnyTLS/TUIC/Hysteria/Snell/Gost…）。后端在构造时据此创建会话（与 §6.6~6.14 的各 Session 对应）。

---

### 6.19 Snell（v1~v4）

- 版本：`backendConnectWithHost:` 从 `server.proto` intValue 取 `version`（缺省 1）；建 `wa_crypto_settings` 加密器（Snell 自带 AES-GCM/ChaCha 风格密码）。
- 握手：`backendHandshake` 置 flag `0x10` → `handshakeBuffer:` 构造请求头 → `writeProxyWithData:startWriting:1`。
- 传输：`DLWSnellSession`（`sessionWithServer:delegate:`）为 **mux 会话 over TCP+TLS**：`addStream:`/`writePayload:streamId:number:isDatagram:`/`closeStreamWithId:isDatagram:`/`requestSessionClose`/`waitingForFIN`——即 v4 多路复用（`isMux`）。
- UDP：`appendUDPAddressToBuffer:` + `backendReadNextDatagram`；`backendWriteFinal` 为收尾帧。

---

### 6.20 策略分组与测速（DLWGroup / DLWGroupTester）

**分组模型 `DLWGroup`**：`name`/`sid`/`type`/`regex`(`regexp`)/`URL` + 成员 `items`(serverId 列表,`addItem:`/`addItems:`) + `selected`/`selectedServerId`/`serverId`/`next`/`nextServerId` + `speedTest`/`interval`/`timeout`/`tolerance`/`time` + `fallback`(`isFallback`) + `subscribe`。对应策略：select / url-test / fallback / load-balance。

**测速与选择 `DLWGroupTester`**：异步延迟探测 + 选优：
- 探测：`_startTestStream` / `_doNextTesting` / `_finishTesting` / `_disconnectStreams:`；并发 `_parallelCountForServerCount`。
- 策略查找：`_lookupNextPolicy` / `_lookupPolicyWithHost:` / `_lookupNextServerId` / `_lookupServerId` / `_resetPolicyGroup`。
- 选优/切换：`_applyInterimResultIfNeeded:notifyProxy:` / `_needsUpdatePolicyWithWinner:currentKey:` / `currentMinTime` / `_sortUrlTestResultItems` / `_serversByPrioritizingKey:servers:` / `fallbackTestContext`。
- 由 `DLWGroupManager` 管理多组；与 `DLWRuleManager` 的 `lookupMatchedPolicy:group:` 联动（规则命中分组名时走本组选优）。

---

### 6.21 协议线格式速查表（聚合）

| 协议 | 握手/鉴权 | 地址编码 | 加密/分帧 |
|---|---|---|---|
| Shadowsocks | 首包即请求 | ATYP+host+port | `[addr][port][pad][payload]` + AEAD(§2.8) |
| ShadowsocksR | 同 SS + protocol/obfs | 同 SS | +随机 IV(32B) |
| Trojan | `hex(SHA224(pwd))+CRLF` | ATYP+host+port | cmd(01/03/F0 01)+CRLF+payload |
| VMess | 32B 认证头 | ATYP | AEAD |
| VLESS | uuid(16B) | ATYP | 可选 VLESS-Enc(BLAKE3+12B nonce) |
| Snell | handshakeBuffer(`proto`=version) | addr | 自带 AEAD + v4 mux |
| Brook | `[u32 salt][cmd 01/03/04]` | addr+port(2) | Brook cipher |
| Sudoku | user/key+PSK bases | ATYP | record(ChaCha20-P1305 14B 头) + obfs + 9B mux |
| AnyTLS | `SHA-256(pwd)32 + u16 pad` | - | 帧 `[cmd][sid][len]` + padding |
| TUIC v5 | `[u16 ver][16B uuid][32B token]`(uni 流) | - | QUIC 双向/单向流 + datagram |
| Hysteria2 | HTTP/3 `POST /auth`(hysteria-auth/cc-rx/padding) | - | salamander obfs + Brutal |
| MASQUE | HTTP/3 CONNECT | SOCKS5 风格 | RFC 9298 capsule |
| Mieru | hashedPassword+时间盐 | 会话内 | AEAD + 段(seq/window/frag) |
| WireGuard | handshake initiation/response | - | Noise(X25519+XSalsa20) |
| KCP/mKCP | kcptun crypt | - | block crypt(AES-GCM/CFB/3DES/…) + FEC + smux |
| OpenConnect | XML auth(init/reply) | - | CSTP 帧 + 可选 DTLS |

> 地址编码统一与 SS/V2Ray 一致：`ATYP(1=IPv4/3=domain(len+str)/4=IPv6)+[host]+[u16 port(BE)]`。

---

### 6.22 配置库 schema（DLWConfigReader / FMDB）

引擎配置存于 **SQLite（FMDB）**，核心表 `config(docid, section, value, option, created)`，并用 **FTS5** 做全文检索：
- 查询例：`SELECT value FROM config WHERE config MATCH ('section:mitm AND name:hostname')`、`MATCH('section:rule OR section:urlrewrite')`、`DELETE ... MATCH('section:mitm AND (name:ca-p12 OR name:ca-passphrase)')`。
- 写：`INSERT INTO config(section,...)` / `UPDATE config SET option=? WHERE option MATCH(?)` / `DELETE FROM config WHERE docid IN (%@)`。
- 段（section）：`general`/`rule`/`urlrewrite`/`mitm`/...；`updateRuleData`/`updateURL` 负责刷新。
- 域名规则另存 `host` 表（`select value,type from host where name=? and host=?`，供 §3.1 大集后缀走查）。
- 节点/策略解析：`+[DLWConfigReader parseProxyWithName:value:]` / `parseProxyOptions`。

---

### 6.23 证书与身份存储（DLWCert / DLWIdentityFile）

- **`DLWCert`**（证书库，目录式 `all:`/`file`/`haveCerts`/`remove`）：`initWithName:`/`initWithPkcs12:password:`/`initWithContent:`；导入 `parseFromString:`/`parseCertsWithString:`/`parseOpenSSLData:password:`/`parseSecData:password:`；字段 `subject`/`issuerName`/`creationDate`/`expiryDate`（`getSubjectNameForCertificate:`/`getExpiryDateFromCertificate:`/`getStringFromX509Name:`/`stringFromSubject:`）；`sanitizeFileNameString:`。用于 MITM/节点 cert/身份（§3.4/§3.6）。
- **`DLWIdentityFile`**（SSH 私钥库）：`initWithName:identity:password:`/`parseIdentity:password:`/`parseOpenSSHIdentity:password:`（OpenSSH 私钥）；字段 `typeName`/`pkeyBits`/`isAvailable`。供 SSH 后端（§6.8）登录用。

---

### 6.24 ICMP 隧道（DLWIcmpTunnel）

单例，双栈（v4 `socketFD` / v6 `socketFD6` raw socket）：
- 入口 `inputPacket:` → 若允许直发：`sendPacket4:host:` / `sendPacket6:` 经 raw socket 发往真实目的；否则伪造：`mangleIcmpPacket:`/`mangleIcmp6Packet:`（重写回显应答）或 `unreachableIcmpPacket:`（不可达）。
- 异步 I/O：`createSocket:`/`setup`/`setup6`/`source`(`source6`) dispatch source / `resumeSource:`/`suspendSource:`；`headers` 缓存包头。
- 由 `DLWRuleManager.icmpAutoReply` 决定行为；调度层：dispatcher 将 ICMP 类型 1/58 包路由至此（§2.1）。

---

### 6.25 流量统计库（DLWNetworkUsage）

单例 + `DLWNetworkUsageMonitor`：SQLite 表 `statistics(wifi_bytes, ...)`（含 cellular 及代理/直连上下行、reject 等计数）；`createDatabaseIfNeeded`/`createDatabase:`（`CREATE TABLE IF NOT EXISTS statistics ...`）/`INSERT INTO statistics (wifi_bytes ...)`/`reset`。运行期计数器在 `DLWTcpStream` 写入时累加（`directInBytes/directOutBytes/proxyInBytes/proxyOutBytes/reject`，见 §2.4）。

---

## 九、验证与可复现性

- **语料完整性**（`inida_verify.py`）：族过滤集 `total=11607 ok=11607 missing=0 short=0 err=0`；全命名集 20045 全覆盖。
- **可回查审计**：本文引用的 **72** 个地址（去 imagebase）在 `raw/` 中均有对应文件（缺失=0），即每条结论均可定位到伪代码。
- **已知唯一例外**：`_blake3_hash_many_neon` 为纯 NEON 汇编，无可反编译的 C 体（不影响结论）。
- **复现**：
  ```
  cd ShadowRocket/analysis/.ida-mcp
  python3 idamcp_client.py health   # 确认 IDA/MCP 与 auto_analysis_ready
  python3 run_inida_loop.py         # 持续增量采集（含就绪门禁，写 loop.log）
  python3 -c "import idamcp_client as C; C.wait_ready(); print(C.call_tool('py_exec_file',{'file_path':'inida_verify.py'}))"
  ```
- **前置条件**：IDB 分析完成（`auto_analysis_ready=true`）后方可采集，否则会固化半成品结果（见 §8 与长期记忆）。

---

### 6.26 HTTP/1 解析与重写上下文

- **`DLWHTTPMessage`**（自研 HTTP/1 解析器，请求+应答）：`initWithData:isRequest:error:` / `setupHTTPParser_` / `appendBytes:length:`（增量解析）/ `isHeaderComplete`/`isComplete`/`unzipBody`；模型 `method`/`URL`/`version`/`statusCode`/`statusLine`/`headerFields`/`body`；构造 `requestWithMethod:URL:version:` / `responseWithStatusCode:`；头操作 `addHeaderField:value:`/`valueForHeaderField:`/`removeHeaderFields`。
- **`DLWHTTPParserContext`**（重写用）：`parseForRewrite`/`parseAndCopy`/`parseAndModify` + `modifications`/`originalData`/`url`/`host`/`token`/`currentHeaderRange`/`skip`——在解析时应用头/体重写。
- 用途：HTTP 代理请求解析（`DLWTcpStream` MITM/`DLWScriptStream`）、HTTP obfs（`DLWBackend httpRequstWrap:host:`）、重写（`DLWHTTPRewriteManager`）。

---

## 八、完整语料库与无人值守分析管道

为避免遗漏并支持持续下钻，建立了“后台无人值守”分析通道（见 `.ida-mcp/`）：

- `.ida-mcp/idamcp_client.py`：直连本机 ida-pro-mcp 的 HTTP JSON-RPC（`POST http://127.0.0.1:13337/mcp`，自动 initialize+session）；`wait_ready()` = 就绪门禁（等 `auto_analysis_ready==true`）。
- `.ida-mcp/inida_decompile.py`：**在 IDA 进程内**批量反编译（`py_exec_file` 单次调用，~32 个/秒，比逐条 HTTP 快约 10 倍）。
- `.ida-mcp/worker.py`（逐条慢速/可循环）、`.ida-mcp/run_inida.py`（快批量一次性）、`.ida-mcp/run_inida_loop.py`（快批量 + 持续循环）。
- `.ida-mcp/raw/`：**已落盘 20093 个函数的完整 Hex-Rays 伪代码**（约 83MB），覆盖全部命名函数（20045）与关键 `sub_*`：
  - 全部 `*Backend *`（各协议读写/握手/连接契约）
  - `*Session*`/`*Socket*`/`*Tunnel*`/`*Stream*`/`*Mux*`/`*Mitm*`/`*Manager*`/`*Context*`/`*Dispatcher*`/`*Resolver*`/`*Scheduler*`
  - 自研 C：`wa_sudoku_*`、`_wireguard_*`、`_trie_*`（dastrie）、`vless_enc_*`
  - 全 DLW ObjC 面（`-[DLW*` / `+[DLW*`）
- `.ida-mcp/INDEX.md`：语料索引。
- `BACKENDS.md`：28 个协议后端类的方法矩阵。
- `CLASSES.md`：全部 357 个 DLW 类及方法清单（导航地图）。

用法：`cd .ida-mcp && python3 worker.py --loop`（后台循环）；轮询 `worker.log` 即得进度。即使对话暂停，采集仍在磁盘上继续。

> 规格书中每条结论都可回查该语料库对应文件（文件名 = `<方法名>.<地址>.c`）。

