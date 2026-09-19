# HANDOVER — ShadowRocket PacketTunnel 引擎分析交接

## 研究目的（LO 原意，务必转述给接手 AI）

> 本研究是**个人学习与技术探索**项目，秉持**红客精神**（好奇心驱动、钻研到底、知识共享、尊重原创）。
> 目标：理解一款成熟 iOS 代理引擎的架构设计，探讨将其能力**以学习分析为目的**移植到其他平台（Linux/Android）的可能性。
> **严格非商业化**。不会将反编译代码搬走再发布——分析结论只服务于架构理解与从零自研的移植设计。
> 态度：分析是为了理解，不是为了抄袭。

## 环境

- IDA Pro + MCP 已加载：`/Users/ciscohe/Desktop/Patch/ShadowRocket/binaries/PacketTunnel.i64`
  （imagebase 0x100000000，30484 函数，Hex-Rays 就绪）
- 笔记文件（追加）：`/Users/ciscohe/Desktop/Patch/ShadowRocket/analysis/notes.md`
- 边界：**只碰 `ShadowRocket/` 目录**，其他目录一律不碰。明文脚本（trojan-backend.lua 等）在 unpacked 里可直接读。

## 已确认事实

- 引擎全在 PacketTunnel 二进制：2949 C 符号 + 220 个 DLW* ObjC 类
- 静态链入库：lwIP、ngtcp2、OpenSSL(ECH/REALITY 定制)、wireguard-go、Brotli/Zstd、FMDB、Lua 5.4、KCP/mKCP、tailscale 栈、GeoLite2
- 协议 25+：SS/SSR/Trojan/VMess/VLESS/Hysteria/TUIC/WG/AmneziaWG/AnyTLS/MASQUE/Mieru/Sudoku/Tailscale/KCP/UoT/SSH/Brook/GOST/Snell/Cloak/DNSCrypt/DoH/DoQ/DoT
- `wa_sudoku_*` 61 函数 = 自研 Sudoku 协议

## 已完成分析

1. **入口** `startTunnelWithOptions:` @0x1001862cc —— 仅初始化（flags/超时/接口监控），真活儿在别处
2. **包调度器** `translateAndWritePackets:withProtocols:` @0x100104c94：
   - TCP(6)→DLWTcpTunnel / UDP(17)→DLWUdpTunnel / ICMP→DLWIcmpTunnel（sharedInstance 单例模式）
   - UDP dport 53 → hijackDNSWithAddress:port: 判定 → DLWDNSTunnel
   - QUIC 封杀：dport 443 + isBlockAllQUIC → rejectPacket4:type: 发 RST
   - **Fake-IP**：IPv6 分支比对 `"Shadowro"`(0x6F72776F64616853) + 首字节 0xF0 → DLWLwipRouteManager（lwIP 接管伪地址）
   - `sub_100045F34()` 返回全局结构：+12/+16/+20 ≈ fake 网关/控制通道/黑洞地址

## 待办任务（优先级序）

1. `sub_100045F34` 结构布局（fake-IP 池参数）
2. `DLWTcpTunnel inputPacket:` → lwIP → DLWProxyStream → Backend 的完整数据路径
3. `DLWUdpTunnel inputPacket:` UDP 路径（DNS 隧道 + NAT）
4. Backend 工厂/调度表：连接如何选中 DLWSSBackend/DLWTrojanBackend 等（找 DLWConfigReader / scheme 字符串）
5. DLWBackend 基类方法族 + DLWSSBackend 的 AEAD 实现（hkdf/subkey）
6. Lua 桥：`backend` 模块的 C API 注册表（luaL_Reg）
7. DLWDNSTunnel 的 DNS 模式
8. 控制通道 DLWTunnelControlChannel/Dispatcher（主 app ↔ 扩展）
9. 输出「移植要点清单」：每个引擎能力 → Linux/Android 开源等价物

## 接手 AI 产出要求

- 追加写入 notes.md（`## 3. IDA 深度分析结果` 一节起）
- 返回中文密集型报告：完整数据路径 + Lua 桥 API 表 + Fake-IP 机制 + 移植架构决策点
- 省 token：优先 entity_query/func_query 过滤，选择性反编译，必要时用 py_eval 批量查询
