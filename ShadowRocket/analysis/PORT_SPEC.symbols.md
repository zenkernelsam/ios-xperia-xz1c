# PORT_SPEC.symbols.md — 函数清单索引

> 配套 `PORT_SPEC.md`。地址基于 imagebase 0x100000000。
> 档位：**C**=critical path（必刻）；**S**=secondary（次要/可选）；**X**=equivalent（可用开源替代，无需照抄）。
> 所有条目为只读分析结论，不含反编译原文。

## A. Provider / 入口层

| addr | 符号 | 档 | 职责 |
|---|---|---|---|
| 0x1001862cc | -[DLWPacketTunnelProvider startTunnelWithOptions:completionHandler:] | C | 启动入口/初始化 |
| 0x100104c94 | -[DLWPacketTunnelProvider translateAndWritePackets:withProtocols:] | C | 顶层包分发 |
| 0x10010440c | -[DLWPacketTunnelProvider translateAndWritePacketObjects:] | C | 同上(对象形态) |
| 0x10010549c | -[DLWPacketTunnelProvider writePacket:protocol:] | C | 写回 TUN |
| 0x100105390 | -[DLWPacketTunnelProvider writePacket:] | S | 写回(隐含协议) |
| 0x100105a40 | -[DLWPacketTunnelProvider rejectPacket4:type:] | C | IPv4 拒绝/黑洞 |
| 0x100105b94 | -[DLWPacketTunnelProvider rejectPacket6:type:] | C | IPv6 拒绝/黑洞 |
| 0x10010558c | -[DLWPacketTunnelProvider rejectTCPPacket4:] | C | IPv4 TCP RST |
| 0x1001057d8 | -[DLWPacketTunnelProvider rejectTCPPacket6:] | C | IPv6 TCP RST |
| 0x10018925c | -[DLWPacketTunnelProvider asyncReadAndProcessPackets] | C | 收包循环 |
| 0x100189390 | -[DLWPacketTunnelProvider makePacketObjectsHandler] | S | 包对象回调 |
| 0x100189568 | -[DLWPacketTunnelProvider makePacketsHandler] | S | 包回调 |
| 0x10018a278 | -[DLWPacketTunnelProvider handleAppMessage:completionHandler:] | S | 主 app 消息 |
| 0x10018889c | -[DLWPacketTunnelProvider parsePacketTunnelMessage:] | S | 消息解析 |
| 0x10018a8b0 | -[DLWPacketTunnelProvider setTunnelNetworkSettingsFast] | S | 隧道设置(快) |
| 0x10018aab0 | -[DLWPacketTunnelProvider setTunnelNetworkSettingsStep0] | S | 隧道设置分步 |
| 0x100186278 | -[DLWPacketTunnelProvider controlDispatcher] | S | 控制通道入口 |

## B. TCP 隧道 / 流（数据面核心）

| addr | 符号 | 档 | 职责 |
|---|---|---|---|
| 0x1000b910c | -[DLWTcpTunnel init] | C | 建 lwIP netif/streams/queue |
| 0x1000b9308 | -[DLWTcpTunnel setupNetIf] | C | netif_add + 监听 + IPv6 |
| 0x1000ba530 | -[DLWTcpTunnel acceptTcp:error:] | C | lwIP accept → 建流 |
| 0x1000ba3dc | -[DLWTcpTunnel inputPacket:] | C | TUN 包入 lwIP(netif->input) |
| 0x1000b9494 | sub_1000B9494 (netif init) | C | 设 output/output_ip6 |
| 0x1000b94c4 | sub_1000B94C4 (netif input) | C | 按版本 ip4/ip6_input |
| 0x1000bb110 | sub_1000BB110 (netif output ip4) | C | pbuf→NSData→writePacket |
| 0x1000bb17c | sub_1000BB17C (netif output ip6) | C | 同上 IPv6 |
| 0x1000b81e8 | sub_1000B81E8 (lwip.global.queue) | C | 共享串行队列 |
| 0x10017d358 | -[DLWTcpStream initWithTCP:host:maxReadLength:flags:] | C | 绑 tcp_arg/err/recv/sent |
| 0x10017d500 | sub_10017D500 (tcp_err) | C | lwIP err 回调 |
| 0x10017d510 | sub_10017D510 (tcp_recv) | C | lwIP recv 回调 |
| 0x10017d5ac | sub_10017D5AC (tcp_sent) | C | lwIP sent 回调 |
| 0x1001811e4 | -[DLWTcpStream processLocalData:] | C | 客户端→代理入口 |
| 0x100183cbc | -[DLWTcpStream sendPendingData] | C | 分片发送 pending |
| 0x100183f40 | -[DLWTcpStream writeSocketWithData:] | C | backend 加密后写 socket |
| 0x100184090 | -[DLWTcpStream enqueueSocketWriteWithData:] | C | tag=gen<<32\|len |
| 0x10018466c | -[DLWTcpStream backendReadData:] | C | 代理→客户端状态机 |
| 0x100183834 | -[DLWTcpStream sendToClientWithBytes:length:] | C | 写回 lwIP + 余量缓存 |
| 0x1001835d8 | -[DLWTcpStream tcpWriteWithBytes:length:] | C | tcp_write+tcp_output |
| 0x100181354 | -[DLWTcpStream acknowledgeTcpBytes:] | C | 分块 tcp_recved |
| 0x10018140c | -[DLWTcpStream ackTcpRecved:] | C | 延迟 ACK 合并 |
| 0x1001839a0 | -[DLWTcpStream readSocketData] | C | 定长/不定长读 |
| 0x100184814 | -[DLWTcpStream socketDidConnect] | C | 建连后握手/发 pending |
| 0x10017fbfc | -[DLWTcpStream close] | C | 关闭状态机 |
| 0x10017d9f4 | -[DLWTcpStream cleanup] | C | 释放 PCB/SSL/H2 |
| 0x100183b60 | -[DLWTcpStream takePendingData] | S | 取走 pending |
| 0x100183ac8 | -[DLWTcpStream appendRemainBytes:length:] | S | 余量缓存 |
| 0x100085fbc | -[DLWBaseStream teardown:] | C | 延迟析构 |
| 0x100085e4c | -[DLWBaseStream releaseBackendAfterCurrentQueueTurn:] | C | 防重入释放 |
| 0x100085efc | -[DLWBaseStream teardownRemoteAfterCurrentQueueTurn:] | C | 同上 remote |
| 0x1000b7ea8 | +[NSData dataWithPbuf:] | C | pbuf→NSData 零拷贝 |
| 0x1000b7f80 | -[NSData cf_pbuf_custom_ref] | C | NSData→custom pbuf |
| 0x1000b8018 | sub_1000B8018 | C | custom pbuf free 回调 |
| 0x1000b7f78 | sub_1000B7F78 | S | NSData dealloc 回调 |

## C. lwIP 上下文 / 低层 socket

| addr | 符号 | 档 | 职责 |
|---|---|---|---|
| 0x1001a9ddc | -[DLWLwipContext initWithOutputDelegate:IPv4Address:IPv6Address:mtu:] | C | 可复用 lwIP |
| 0x1001ab0d0 | -[DLWLwipContext inputPacket:] | C | 入包 |
| 0x1001ab030 | -[DLWLwipContext outputPbuf:] | C | 出包 |
| 0x1001aa5b4 | -[DLWLwipContext setupNetif] | C | netif 配置 |
| 0x1001aa758 | -[DLWLwipContext teardownNetif] | S | 拆 netif |
| 0x1001aa7d8 | -[DLWLwipContext socketWithDelegate:delegateQueue:] | C | 出 lwIP socket |
| 0x1001aaa14 | -[DLWLwipContext recordOutputTCPFlowIfNeeded:] | C | TCP 流追踪 |
| 0x1001aad1c | -[DLWLwipContext containsTCPFlowForInputPacket:] | C | 流归属判定 |
| 0x1001aaf10 | -[DLWLwipContext removeTCPFlowForKey:] | S | 删流 |
| 0x100023fe4 | -[DLWLowSocket initWithServer:] | C | 每服务器 L3 栈 |
| 0x100024320 | -[DLWLowSocket setupNetwork] | C | 建栈 |
| 0x10002443c | -[DLWLowSocket setupNetworkWithAddresses:nameservers:mtu:] | C | 建栈(细节) |
| 0x100026210 | -[DLWLowSocket handleIncomingIPv4PacketWithBytes:length:] | C | 入 IPv4 |
| 0x100026560 | -[DLWLowSocket handleIncomingIPv6PacketWithBytes:length:] | C | 入 IPv6 |
| 0x1000269cc | -[DLWLowSocket writeLocalPacket:] | C | 出包 |
| 0x100025758 | -[DLWLowSocket sendUdpPacket:domain:] | C | UDP 出 |
| 0x100024cb4 | -[DLWLowSocket lwipContext:outputPacket:] | S | 回调出包 |
| 0x100024b7c | -[DLWLowSocket lwipContext] | S | 取上下文 |
| 0x100024d08 | -[DLWLowSocket sessionWithDelegate:address:] | S | 会话 |

## D. UDP 路径

| addr | 符号 | 档 | 职责 |
|---|---|---|---|
| 0x1001b70e8 | -[DLWUdpTunnel handlePacket:] | C | UDP 主分发 |
| 0x1001b68fc | -[DLWUdpTunnel inputPacket:] | C | 异步入队 |
| 0x1001b7f70 | -[DLWUdpTunnel forwardPacket:withRuleMeta:] | C | 转发 |
| 0x1001b7934 | -[DLWUdpTunnel prepareRelayPacket:host:port:sport:isDomain:] | C | 中继准备/会话复用 |
| 0x1001b939c | -[DLWUdpTunnel sendPacket:host:ip:port:sport:server:quicMatched:] | C | 直发 |
| 0x1001b768c | -[DLWUdpTunnel sendPacket:domain:port:sport:options:] | C | 域名直发 |
| 0x1001b7658 | -[DLWUdpTunnel relayKeyWithHost:port:sport:] | C | 会话键 |
| 0x1001b8c64 | -[DLWUdpTunnel fakeStunPacket:fakeIp:] | S | STUN 伪造 v4 |
| 0x1001b8e68 | -[DLWUdpTunnel fakeStunPacket6:fakeIp:] | S | STUN 伪造 v6 |
| 0x1001b90d4 | -[DLWUdpTunnel rejectPacket:type:] | C | 拒绝 |
| 0x1001ba600 | -[DLWUdpTunnel asyncMatchRuleWithMeta:block:] | C | 异步规则 |
| 0x10002aef8 | -[DLWUDPTunnelSession writePayload:] | S | 会话写 |

## E. DNS / Fake-IP

| addr | 符号 | 档 | 职责 |
|---|---|---|---|
| 0x1000da144 | -[DLWDNSTunnel init] | C | DNS 隧道 |
| 0x1000de7c8 | -[DLWDNSTunnel inputPacket:] | C | DNS 入包 |
| 0x1000e0fbc | -[DLWDNSTunnel resolve:options:callbackQueue:block:] | C | 解析核心 |
| 0x1000e06c4 | -[DLWDNSTunnel resolve:options:ech:callbackQueue:block:] | C | 解析(+ECH) |
| 0x1000e36e0 | -[DLWDNSTunnel writeDNSQuery:type:] | C | 写 DNS 查询 |
| 0x1000dce28 | -[DLWDNSTunnel dnsSocket:didReceiveData:fromServer:] | C | DNS 应答 |
| 0x1000dc888 | -[DLWDNSTunnel recordWithData:domain:ttl:queryId:] | S | 构造记录 |
| 0x1000e3ca4 | -[DLWDNSTunnel DNSQueryDidQuery:number:] | S | 查询调度 |
| 0x1001c2fc0 | +[DLWDNSContext sharedInstance] | C | 缓存单例 |
| 0x1001c3c30 | -[DLWDNSContext domainOfAddress:] | C | 伪IP→域名反查 |
| 0x1001c3704 | -[DLWDNSContext saveIp:domain:type:ttl:] | C | 域名→伪IP 存 |
| 0x1001c336c | -[DLWDNSContext resultForDomain:expired:stale:] | S | 缓存查询 |
| 0x100045f34 | sub_100045F34 | C | fake-IP 结构指针 |
| 0x100046034 | sub_100046034 | C | 读 FakeIPRange 填充 |
| 0x100045fa0 | sub_100045FA0 | C | 解析(默认 198.18.0.0/15) |
| 0x100045d50 | sub_100045D50 | C | 网段解析器 |
| 0x1000461ec | sub_1000461EC | S | 伪地址格式化 |
| 0x1000299d8 | +[DLWLwipRouteManager sharedInstance] | C | 低层路由单例 |
| 0x10002a938 | -[DLWLwipRouteManager inputPacket:] | C | 低层包路由 |
| 0x100029b70 | -[DLWLwipRouteManager handleAddress:server:completion:] | S | 路由地址 |
| 0x10002a1b0 | -[DLWLwipRouteManager handlePacket:serverHash:completion:] | S | 路由包 |
| 0x100029f90 | -[DLWLwipRouteManager lookupRouteForPacket:serverHash:] | S | 查路由 |

## F. Backend 工厂 / 契约 / 加密

| addr | 符号 | 档 | 职责 |
|---|---|---|---|
| 0x1000ac2a0 | +[DLWBackend initialize] | C | 28 类注册表 |
| 0x1000ac6ac | +[DLWBackend backendWithServer:delegate:depth:] | C | 工厂(链式) |
| 0x1000ac170 | +[DLWBackend backendWithServer:group:delegate:] | C | 工厂(分组) |
| 0x1000ac9a4 | -[DLWBackend initWithServer:delegate:] | C | 基类初始化 |
| 0x1000ad72c | -[DLWBackend writeProxyWithBytes:length:] | C | 字节写出 |
| 0x1000ad62c | -[DLWBackend writeProxyWithData:startWriting:] | C | 数据写出 |
| 0x1000d8114 | -[DLWBackend sslContextWithSettings:] | C | OpenSSL 配置(REALITY/ECH) |
| 0x1000aced4 | -[DLWBackend httpRequstWrap:host:] | C | HTTP obfs 包裹 |
| 0x1000acacc | -[DLWBackend httpRequstWrapLengthWithHost:] | C | 预估长度 |
| 0x1000ad4f8 | -[DLWBackend httpResponseParse:] | C | HTTP 应答解析 |
| 0x1001bc3b4 | -[DLWSSBackend backendConnectWithHost:onPort:isConnect:] | C | SS 连接/obfs→flags |
| 0x1001bcc9c | -[DLWSSBackend backendHandshake] | C | SS 握手分派 |
| 0x1001bc858 | -[DLWSSBackend handshakeBuffer:] | C | SS 请求线格式 |
| 0x1001bce04 | -[DLWSSBackend backendWriteData:] | C | SS 加密 |
| 0x1001bd08c | -[DLWSSBackend backendReadData:state:] | C | SS 解密 |
| 0x10010ea00 | sub_10010EA00 | C | cipher 加密派发 |
| 0x10010ec78 | sub_10010EC78 | C | cipher 解密派发 |
| 0x10010e994 | sub_10010E994 | C | nonce 递增 |
| 0x10017b274 | sub_10017B274 | C | 建 cipher(settings,isEnc) |
| 0x10017b458 | sub_10017B458 | S | 关联 enc/dec |
| 0x10017b5c0 | sub_10017B5C0 | C | 计算密文长度 |
| 0x10017b63c | sub_10017B63C | C | 原地加密 |
| 0x10017b7b0 | sub_10017B7B0 | C | 原地解密 |
| 0x10017ba68 | sub_10017BA68 | S | OTA 头 |
| 0x1000c14e4 | sub_1000C14E4 | C | 缓冲分配 |
| 0x1000c15a0 | sub_1000C15A0 | C | 缓冲 append |
| 0x1000c1614 | sub_1000C1614 | C | 缓冲扩容 |
| 0x1000c1680 | sub_1000C1680 | C | 缓冲 init-from-bytes |

> 其它协议 Backend（Trojan/VMess/VLESS/Hy2/TUIC/WG/AnyTLS/Sudoku 等）类名见 `notes.md §1.2` 与 `PORT_SPEC.md §2.7`；实现按统一契约 `backendConnect*/backendHandshake/backendReadData:state:/backendWriteData:` 对齐，逐个下钻。

## G. 传输层

| addr | 符号 | 档 | 职责 |
|---|---|---|---|
| 0x1000819fc | -[DLWChainSocket initWithDelegate:delegateQueue:socketQueue:] | C | 选 TLS 库/建子 socket |
| 0x100083b78 | -[DLWChainSocket connectToHost:onPort:withTimeout:error:] | C | 连接池/多跳 |
| 0x100083940 | -[DLWChainSocket chainConnectToHost:onPort:withTimeout:error:] | C | 链式多跳 |
| 0x10008339c | -[DLWChainSocket connectToAddress:server:withTimeout:error:] | S | 地址连接 |
| 0x1000848a0 | -[DLWChainSocket writeData:withTimeout:tag:] | C | 写 |
| 0x100084964 | -[DLWChainSocket readDataWithTimeout:buffer:bufferOffset:maxLength:tag:] | C | 读 |
| 0x100084f50 | -[DLWChainSocket socketDidConnect] | C | 建连回调 |
| 0x1000859bc | -[DLWChainSocket writeChainAuthData] | S | 链认证头 |
| 0x100085a48 | -[DLWChainSocket writeChainConnectData] | S | 链连接头 |
| 0x100082800 | -[DLWChainSocket switchToHTTP2] | S | 切 HTTP2 |
| 0x10015a638 | -[DLWTcpSocket initWithDelegate:delegateQueue:socketQueue:] | C | 多态 socket |
| 0x10015d210 | -[DLWTcpSocket connectToHost:onPort:viaInterface:withTimeout:error:] | C | 连接 |
| 0x100160a04 | -[DLWTcpSocket nw_writeData:withTimeout:tag:] | C | NW 写(dispatch_data) |
| 0x1001604f8 | -[DLWTcpSocket nw_readDataToLength:withTimeout:buffer:bufferOffset:maxLength:tag:] | C | NW 读 |
| 0x10015f4b8 | -[DLWTcpSocket nw_connectToEndpoint:tlsSettings:withTimeout:error:] | C | NW 连接 |
| 0x10015a964 | -[DLWTcpSocket ensureLwipSocket] | C | 取 lwIP socket |
| 0x100160f50 | -[DLWTcpSocket lookupHostForLwipSocket:port:completionHandler:] | S | 低层解析 |

## H. 规则引擎 / 配置 / 控制通道 / Lua

| addr | 符号 | 档 | 职责 |
|---|---|---|---|
| 0x100086b3c | +[DLWRuleManager sharedInstance] | C | 规则单例 |
| 0x100086da8 | -[DLWRuleManager loadWithFileName:] | C | 载规则 |
| 0x10008708c | -[DLWRuleManager loadWithFileName:routingType:] | C | 载规则(路由类型) |
| 0x100091da4 | -[DLWRuleManager lookupAddrressWithDomain:] | C | 域名四源查找 |
| 0x100091cd8 | -[DLWRuleManager httpMatchWithHost:port:] | C | HTTP 宿主匹配 |
| 0x100091bb4 | -[DLWRuleManager hijackDNSWithAddress:port:] | C | DNS 劫持判定 |
| 0x10009216c | -[DLWRuleManager lookupMatchedPolicy:group:] | S | 策略解析 |
| 0x100092cc0 | -[DLWRuleManager lookupAsn:] | S | ASN(MMDB) |
| 0x100092c28 | -[DLWRuleManager lookupGeoCode:] | S | GeoIP(MMDB) |
| 0x10008f9e0 | -[DLWRuleManager isBlockAllQUIC] | S | QUIC 封杀开关 |
| 0x100091c34 | -[DLWRuleManager allowUdpPort:] | S | UDP 端口白名单 |
| 0x1001d9b7c | -[DLWDomainTrie searchDomain:] | C | 内存域名 trie |
| 0x1001d98ec | -[DLWDomainTrie insertDomain:data:head:] | C | 插入 |
| 0x1004c1fd4 | _trie_lookup_domain (dastrie) | C | 编译 trie 查 |
| 0x1004c040c | _trie_ctx_new (dastrie) | S | trie 上下文 |
| 0x1004c1314 | _trie_retrieve (dastrie) | S | trie 取值 |
| 0x100105d3c | -[DLWConfigReader initWithPath:] | S | 配置 reader |
| 0x100106a6c | -[DLWConfigReader queryProxies] | S | 查代理 |
| 0x1001077a0 | -[DLWConfigReader allPolicies] | S | 查策略 |
| 0x100107b94 | +[DLWConfigReader parseProxyOptions] | S | 代理选项解析 |
| 0x100108614 | +[DLWConfigReader parseProxyWithName:value:] | C | 键值解析器 |
| 0x1001dcee0 | -[DLWTunnelControlChannel sendAction:payload:timeout:queue:completion:] | C | 控制发送 |
| 0x1001dd6b0 | -[DLWTunnelControlChannel udpSocket:didReceiveData:fromAddress:withFilterContext:] | C | 控制接收 |
| 0x1001dd9f8 | -[DLWTunnelControlDispatcher handlePacket:] | C | 控制分发 |
| 0x1001de208 | -[DLWTunnelControlDispatcher handleDNSLookupRequest:packet:] | S | dns.lookup |
| 0x1001de068 | -[DLWTunnelControlDispatcher handleGroupRequest:packet:] | S | group.read |
| 0x1001dde44 | -[DLWTunnelControlDispatcher handleStatsRequest:packet:] | S | stats.read |
| 0x1001de110 | -[DLWTunnelControlDispatcher handleTailscaleRequest:packet:] | S | tsnet.read |
| 0x1001dc6bc | +[DLWTunnelControlMessage messageWithData:] | C | 消息解 JSON |
| 0x1000af358 | sub_1000AF358 | C | Lua VM 初始化 |
| 0x100151084 | sub_100151084 (luaopen_backend) | C | backend 模块 |
| 0x10005bd48 | sub_10005BD48 (luaopen_http) | S | http 模块 |
| 0x1000d2300 | sub_1000D2300 (luaopen_crypto) | S | crypto 模块 |
| 0x10014d540 | sub_10014D540 (luaopen_network) | S | network 模块 |
| 0x100150848 | sub_100150848 (set/get_flags) | C | backend API |
| 0x1001508c4 | sub_1001508C4 (set/get_counter) | S | backend API |
| 0x100150940 | sub_100150940 (get_uuid) | C | backend API |
| 0x1001509e0 | sub_1001509E0 (get_proxy_type) | C | backend API |
| 0x1001509fc | sub_1001509FC (get_address_type) | C | backend API |
| 0x100150adc | sub_100150ADC (get_address_host) | C | backend API |
| 0x100150b7c | sub_100150B7C (get_address_bytes) | C | backend API |
| 0x100150cc0 | sub_100150CC0 (get_address_port) | C | backend API |
| 0x100150d0c | sub_100150D0C (get_method_bytes) | C | backend API |
| 0x100150de4 | sub_100150DE4 (get_password_bytes) | C | backend API |
| 0x100150ebc | sub_100150EBC (write) | C | backend API |
| 0x100150f94 | sub_100150F94 (free) | C | backend API |
| 0x100150ffc | sub_100150FFC (debug) | S | backend API |
| 0x10014403c | -[DLWLuaBackend backendExecuteMethod:context:data:code:] | C | Lua 调用 ABI |

## I. 调度 / 辅助

| addr | 符号 | 档 | 职责 |
|---|---|---|---|
| 0x1000b829c | -[DLWTcpMatchScheduler initWithQueue:] | C | 合并定时器 |
| 0x1000b8858 | -[DLWTcpMatchScheduler scheduleUUID:delay:] | C | 排定匹配 |
| 0x1000b8a70 | -[DLWTcpMatchScheduler timerDidFire] | C | 批量触发 |
| 0x1000b8634 | -[DLWTcpMatchScheduler scheduleNextDeadline] | S | 下次截止 |
| 0x1000b89e0 | -[DLWTcpMatchScheduler cancelUUID:] | S | 取消 |
| 0x1000299d8 | +[DLWLwipRouteManager sharedInstance] | C | 见 E |

## J. 自研与高级协议（增补）

| addr | 符号 | 档 | 职责 |
|---|---|---|---|
| 0x1004b7eac | wa_sudoku_client_new | C | Sudoku 客户端构造 |
| 0x1004ba08c | wa_sudoku_record_encrypt | C | Sudoku record 加密 |
| 0x1004ba71c | wa_sudoku_record_decrypt | C | Sudoku record 解密 |
| 0x1004bf138 | wa_sudoku_obfs_encode | C | Sudoku obfs 编码 |
| 0x1004bf68c | wa_sudoku_obfs_decode | C | Sudoku obfs 解码 |
| 0x1004bd344 | wa_sudoku_mux_write_frame | C | Sudoku mux 帧写 |
| 0x1004bd628 | wa_sudoku_mux_read_frame | C | Sudoku mux 帧读 |
| 0x1004bfc28 | wa_sudoku_read_address | C | 地址解析 |
| 0x1004c8ec0 | vless_enc_aead_new | C | VLESS-Enc BLAKE3 KDF |
| 0x1004c9010 | vless_enc_aead_seal | C | VLESS-Enc 加密 |
| 0x1004c90c0 | vless_enc_aead_open | C | VLESS-Enc 解密 |
| 0x1004cbd10 | vless_enc_aead_increase_nonce | S | 12B nonce 进位 |
| 0x1000c5d60 | +[DLWMieruCipher clientCipherWithUser:password:stateless:trafficPattern:userHintIsMandatory:] | C | Mieru 客户端 cipher |
| 0x1000c58dc | +[DLWMieruCipher hashedPasswordWithUser:password:] | C | Mieru 口令哈希 |
| 0x1000c5c5c | +[DLWMieruCipher deriveKeyWithHashedPassword:salt:] | C | Mieru 密钥派生 |
| 0x1000c6f90 | -[DLWMieruCipher encrypt:nonce:] | C | Mieru 加密 |
| 0x1000c7180 | -[DLWMieruCipher decrypt:nonce:error:] | C | Mieru 解密 |
| 0x1000c6414 | -[DLWMieruCipher applyTrafficPatternToNonce:] | S | 流量特征伪装 |
| 0x1000c661c | -[DLWMieruCipher increaseImplicitNonce] | S | 隐式 nonce |
| 0x1000c38b8 | -[DLWMieruBackend wrapDatagram:] | C | UDP 分帧 |
| 0x1000c3e64 | -[DLWMieruBackend backendReadData:state:] | C | Mieru 读 |
| 0x1000c3ae4 | -[DLWMieruBackend backendHandshake] | C | Mieru 握手 |
| 0x10019c038 | -[DLWHysteriaSession setupQuicConnection] | C | Hysteria QUIC 建连 |
| 0x10019d4ec | -[DLWHysteriaSession setupHTTP3] | C | Hysteria HTTP3 |
| 0x1001a2164 | -[DLWHysteriaSession sendHyteriaClientHello] | C | Hysteria 握手 |
| 0x1001a1a7c | -[DLWHysteriaSession sendHyteria2AuthRequest] | C | Hysteria2 认证 |
| 0x1001a2488 | -[DLWHysteriaSession obfsBytes:length:encoded:] | C | salamander obfs |
| 0x1001a08ec | -[DLWHysteriaSession sendBytes:length:streamId:flags:timestamp:] | C | 多流发送 |
| 0x10019f108 | -[DLWHysteriaSession hopSocket] | S | 端口跳变 |
| 0x100055468 | -[DLWHTTP3Session setupQuic] | C | 通用 QUIC 载体 |
| 0x100056190 | -[DLWHTTP3Session setupHTTP3] | C | 通用 HTTP3 |
| 0x100057958 | -[DLWHTTP3Session submitProxyPayload:withStreamId:] | C | 代理负载提交 |
| 0x10005736c | -[DLWHTTP3Session closeStreamWithId:isDatagram:] | S | 关流 |

## K. WireGuard / AmneziaWG / Tailscale（增补）

| addr | 符号 | 档 | 职责 |
|---|---|---|---|
| 0x1003ab11c | _wireguard_device_init | C | WG 设备初始化 |
| 0x1003aaa10 | _wireguard_create_handshake_initiation | C | 握手发起 |
| 0x1003aad8c | _wireguard_create_handshake_response | C | 握手响应 |
| 0x1003aa29c | _wireguard_process_initiation_message | C | 处理发起 |
| 0x1003aa678 | _wireguard_process_handshake_response | C | 处理响应 |
| 0x1003a9f7c | _wireguard_start_session | C | 会话密钥 |
| 0x1003ac368 | _wireguard_tick | C | 定时器 |
| 0x100522038 | _wireguard_read | C | 读/解包 |
| 0x1003aba1c | _wireguard_write | C | 写/封包 |
| 0x1003a9cb0 | _wireguard_check_mac1 | C | mac1 校验 |
| 0x1003a9d38 | _wireguard_check_mac2 | C | mac2 校验 |
| 0x1003a9bd4 | _wireguard_check_replay | C | 重放防护 |
| 0x1003a2958 | _wireguard_sys_now | C | 时钟 |
| 0x1002d1f8 | -[DLWWireguardSocket parseObfsParam] | C | obfs 参数 |
| 0x10002d480 | -[DLWWireguardSocket parseReserved] | C | reserved 字节 |
| 0x10002e1a0 | -[DLWWireguardSocket connect] | C | WG 连接 |
| 0x10002eca4 | -[DLWWireguardSocket doReadData:] | C | WG 读 |
| 0x10002f504 | -[DLWWireguardSocket sendSocketBuffer:length:] | C | WG 发 |
| 0x10002fc88 | -[DLWWireguardSocket sendHandshakePacket] | C | 握手包 |
| 0x10002fb74 | -[DLWWireguardSocket sendTickPacket] | C | tick 包 |
| 0x1000c2154 | +[DLWAmneziaWGSettings settingsWithString:] | C | AWG 参数解析 |
| 0x100152034 | -[DLWAmneziaWGObfuscator initWithString:] | C | AWG 混淆器 |
| 0x100152e24 | -[DLWAmneziaWGObfuscator obfsBuffer:length:capacity:] | C | 混淆出 |
| 0x100152f7c | -[DLWAmneziaWGObfuscator deobfsBuffer:src:length:] | C | 混淆入 |
| 0x1001531b4 | -[DLWAmneziaWGObfuscator deobfsHeaderProtectedBuffer:src:length:] | C | 头保护解 |
| 0x100153a2c | -[DLWAmneziaWGJunkGenerator generatePacket] | S | junk 包生成 |
| 0x100154440 | +[DLWAmneziaWGJunkManager parsePacketGeneratorWithName:input:error:] | S | junk 参数解析 |
| 0x10013c4b4 | +[DLWTailscaleTunnel sharedInstance] | C | Tailscale 门面 |
| 0x10013cc18 | -[DLWTailscaleTunnel configureOnQueueStartIfNeeded:] | C | 初始化 |
| 0x10013d7bc | -[DLWTailscaleTunnel routingServerForHost:] | C | 路由选择 |
| 0x10013d5b4 | -[DLWTailscaleTunnel shouldRouteIPv4Address:] | C | IPv4 路由判定 |
| 0x10013d688 | -[DLWTailscaleTunnel shouldRouteIPv6Address:] | C | IPv6 路由判定 |
| 0x10013da9c | -[DLWTailscaleTunnel magicDNSResultForHost:] | S | MagicDNS |

## L. QUIC 系 / KCP / HTTP2 mux（增补）

| addr | 符号 | 档 | 职责 |
|---|---|---|---|
| 0x1000575b0 | -[DLWHTTP3Session submitRequestHeadersWithStreamId:] | C | H3 CONNECT 开流 |
| 0x100057958 | -[DLWHTTP3Session submitProxyPayload:withStreamId:] | C | H3 CONNECT 请求头 |
| 0x1000570ec | -[DLWHTTP3Session writePayload:streamId:number:isDatagram:] | C | H3 负载写 |
| 0x1000306c0 | -[DLWMasqueSocket setupSessionOnQueue] | C | MASQUE 会话 |
| 0x1000313c0 | -[DLWMasqueSocket startMasqueSessionWithLocalAddress:remoteAddress:] | C | capsule 地址 |
| 0x100031620 | -[DLWMasqueSocket localAddressForMasquePathWithRelaySocket:address:] | S | 本地 capsule |
| 0x1000316e8 | -[DLWMasqueSocket remoteAddressForMasquePathWithRelaySocket:address:] | S | 远端 capsule |
| 0x1000958bc | -[DLWTUICSession setupQuicConnection] | C | TUIC QUIC |
| 0x10009a090 | -[DLWTUICSession sendAuthenticate] | C | TUIC 认证 |
| 0x10009a748 | -[DLWTUICSession sendDissociate:] | S | TUIC 断连 |
| 0x10009742c | -[DLWTUICSession doWriteBidiDataWithSocket:] | C | TUIC 双向流 |
| 0x100097120 | -[DLWTUICSession doWriteUniDataWithSocket:] | C | TUIC 单向流 |
| 0x10009a630 | -[DLWTUICSession sendHeartbeat] | S | TUIC 心跳 |
| 0x1001a1a7c | -[DLWHysteriaSession sendHyteria2AuthRequest] | C | Hy2 认证（见 §6.4） |
| 0x1001a08ec | -[DLWHysteriaSession sendBytes:length:streamId:flags:timestamp:] | C | Hy2 多流 |

## M. 长尾协议入口（待逐函数下钻）

| 符号族 | 说明 |
|---|---|
| DLWChainTransport | 链式代理底座（activate/socketDidConnectOrSecure） |
| DLWGostBackend / DLWBrookBackend / DLWSnellBackend | GOST/Brook/Snell |
| DLWAnyTLSSession / DLWSnellSession / DLWOpenConnectSocket | AnyTLS/Snell/OpenConnect |
| DLWKcpSession / DLWMkcpConnection / DLWKcpConfig(smuxver) | KCP/mKCP + smux |
| DLWHTTP2UpstreamConnection / DLWMuxSession | HTTP/2 mux |

## N. 链式代理 / 长尾协议 / DNS 传输（增补）

| addr | 符号 | 档 | 职责 |
|---|---|---|---|
| 0x10002b464 | -[DLWChainTransport initWithAddress:server:forward:chainSocket:] | C | 单跳封装 |
| 0x10002b9c8 | -[DLWChainTransport startTLS:] | C | 跳内 TLS |
| 0x10002be04 | -[DLWChainTransport switchToHTTP2IfPossible] | S | 跳内 HTTP2 |
| 0x10002bf94 | -[DLWChainTransport wrapData:] | C | 包装 |
| 0x10002cf7c | -[DLWChainTransport takeProxyDataWithBytes:length:] | C | 取代理数据 |
| 0x10002ccb0 | -[DLWChainTransport socketDidConnectOrSecure] | C | 跳建连 |
| 0x100048c68 | -[DLWAnyTLSSession initWithDelegate:address:server:queue:sessionId:] | C | AnyTLS 会话 |
| 0x1000490a4 | -[DLWAnyTLSSession sendPasswordFrame] | C | AnyTLS 鉴权帧 |
| 0x100049458 | -[DLWAnyTLSSession openFrameWithStreamId:] | C | AnyTLS 开流 |
| 0x10004a6e0 | -[DLWAnyTLSSession parseFrameWithBuffer:length:] | C | AnyTLS 解帧 |
| 0x100049870 | -[DLWAnyTLSSession writeFrame:tag:] | C | AnyTLS 写帧 |
| 0x100049290 | -[DLWAnyTLSSession sendHeartRequest] | S | AnyTLS PING |
| 0x10007ed28 | -[DLWGostBackend backendHandshake] | C | GOST 握手 |
| 0x10007f128 | -[DLWGostBackend backendParseData:] | C | GOST 分块 |
| 0x1001ab554 | -[DLWBrookBackend backendHandshake] | C | Brook 握手 |
| 0x10011f9d8 | -[DLWOpenConnectSocket connect] | C | OpenConnect 连接 |
| 0x1001204c0 | -[DLWOpenConnectSocket generateInitXML] | C | OC XML init |
| 0x100120568 | -[DLWOpenConnectSocket generateReplyXMLForAuthFields:includeGroupSelect:] | C | OC XML reply |
| 0x1001227f0 | -[DLWOpenConnectSocket handleAuthInitData:] | C | OC auth-init |
| 0x100122980 | -[DLWOpenConnectSocket handleAuthReplyData:] | C | OC auth-reply |
| 0x100120c8c | -[DLWOpenConnectSocket sendCSTPFrameWithType:payload:] | C | CSTP 帧 |
| 0x100123260 | -[DLWOpenConnectSocket processCSTPBuffer] | C | CSTP 解 |
| 0x100123c74 | -[DLWOpenConnectSocket doDTLSHandshake] | S | DTLS 握手 |
| 0x10007985c | -[DLWDNSCryptSession initWithProviderPublicKey:] | C | DNSCrypt 会话 |
| 0x100079e10 | -[DLWDNSCryptSession encryptQuery:tcp:clientNonce:error:] | C | DNSCrypt 编码 |
| 0x10007a160 | -[DLWDNSCryptSession decryptResponse:clientNonce:error:] | C | DNSCrypt 解码 |
| 0x10007a918 | -[DLWDNSCryptSocket initWithDelegate:queue:] | C | DNSCrypt socket |
| 0x10006b74 | -[DLWDohSocket setup] | C | DoH 初始化 |
| 0x1001a690c | -[DLWDohSocket submitRequest:] | C | DoH 请求 |
| 0x1001a7a5c | -[DLWDohSocket upgrade] | S | DoH→H3 升 |
| 0x1001cacf4 | -[DLWDoqSocket setupQuic] | C | DoQ QUIC |
| 0x1001ceeb4 | -[DLWDoqSocket sendQuicQuery] | C | DoQ 查询 |
| 0x1001ceaa4 | -[DLWDoqSocket sendHTTP3Query] | S | DoQ H3 查询 |

## O. Hysteria2 帧 / MITM / HTTP 重写（增补）

| addr | 符号 | 档 | 职责 |
|---|---|---|---|
| 0x1001a2164 | -[DLWHysteriaSession sendHyteriaClientHello] | C | Hy2 bidi 请求帧 |
| 0x1001a1a7c | -[DLWHysteriaSession sendHyteria2AuthRequest] | C | Hy2 UDP/auth 帧 |
| 0x1001a2488 | -[DLWHysteriaSession obfsBytes:length:encoded:] | C | salamander obfs |
| 0x1001a08ec | -[DLWHysteriaSession sendBytes:length:streamId:flags:timestamp:] | C | Hy2 流帧 |
| 0x1000d5aec | -[DLWMitmItem initWithPKCS12Data:passphrase:] | C | MITM CA 导入 |
| 0x1000d5c4c | -[DLWMitmItem parseWithConfig:] | S | MITM 配置 |
| 0x1000d60e0 | -[DLWMitmItem trustEvaluate] | S | 证书信任 |
| 0x10016a078 | -[DLWRuleManager generateLeafCertWithHostname:subjectName:mitm:] | C | 叶证书签发 |
| 0x1001d8544 | -[DLWHTTPRewriteManager init] | C | 重写管理器 |
| 0x1001d8640 | -[DLWHTTPRewriteManager lookupWithUrlString:] | C | 按 URL 查规则 |
| 0x1001d8bcc | -[DLWHTTPRewriteManager parseHeaderRewriteWithString:] | C | 头重写 |
| 0x1001d8904 | -[DLWHTTPRewriteManager parseBodyRewriteWithString:] | C | 体重写 |
| 0x1001d8a68 | -[DLWHTTPRewriteManager parseMapLocalWithString:] | C | 本地映射 |

## 统计
- 本索引 C 档约 185 条、S 档约 90 条，合计约 283 条（含 A~O 十五组）。
- 全库函数 48901，命名 20045（ObjC 10639 + stub 5742），未命名 28856（中位数 4B=thunk）。
