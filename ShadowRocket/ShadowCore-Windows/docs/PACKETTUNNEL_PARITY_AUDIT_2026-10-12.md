# ShadowCore-Windows 与 PacketTunnel 对齐审计

> 2026-10-16 当前结果请读 [协议稳定性与资源审核](FOCUSED_AUDIT_STATUS_2026-10-16.md)：2026 项当前 debug 测试通过、22/22 release 配置完成、12 组冷启动 256 并发及 4 组持续丢包/乱序检查通过。原版实机性能对照和已记录的偶发异常归因仍未完成。
> 以下均保留为历史记录；其中“当前”“下一步”和测试数字只对各自旧版本有效，不是尚待重复执行的任务清单。


**用户最新范围已收窄为协议稳定性、性能、低内存、少锁和少复制。收尾结果与后续任务请先读 [聚焦交接](FOCUSED_AUDIT_HANDOFF_2026-10-12.md)，不再自动扩展全量审核。** 当前重点回归374/0/22通过；最新完整release尝试60964550为1697/1/194，失败夹具已修正并通过定向测试，但没有据此冒充完整release全绿。最终产物与提交以 [收尾索引](../core/artifacts/packet-tunnel-audit-2026-10-12/closeout.json) 为准。以下保留历史阶段及其版本边界。

**公平覆盖补充：** 已新增 [全协议性能覆盖矩阵](PROTOCOL_PERFORMANCE_MATRIX_2026-10-12.md)，同一exe对Hysteria 2、VLESS、VMess、TUIC、Trojan、Snell、SS等完成11配置/44格/132个计时样本。AnyTLS默认与强制poll保活均失败；所有未测注册类型逐项列出。SS数据不能代替其他协议，所有协议与PacketTunnel的性能等价仍为未验证。

日期：2026-10-12。当前完整回归源码 `7523c1c2`；**完整复刻与原版性能等价仍未达成**。

当前完整 release 回归：1692 通过、0 失败、194 忽略。`7523c1c2` 已接入普通 DNS 的有效代理策略，生产构建、七种代理策略场景、原生发送/重试时序、缓存复测和五目标 dev 交叉构建均已通过。非 Windows 实机运行、独立多查询调度、混合/加密传输等仍未完成，不把单个阶段的通过当成全项目验收。

## 判断

ShadowCore-Windows 已是有真实转发能力、主要协议覆盖较广的 Windows Rust 实现，但目前不能认定已经基本完整克隆 PacketTunnel。TLS 指纹/REALITY/ECH 握手、Tailscale 数据面、完整 MITM/JavaScript 等仍有实质缺口；Windows 调度与内存/复制路径也没有达到已证明与原版等价的程度。

本次读完审计起始清单中的 **79 份 Markdown 文档**，覆盖根目录、`docs`、`coordination`、`_relay` 与既有审计产物，排除下载依赖、工具缓存和编译目录中的第三方文档。[逐文件清单及哈希](../core/artifacts/packet-tunnel-audit-2026-10-12/document-inventory.json)、[阅读覆盖记录](../core/artifacts/packet-tunnel-audit-2026-10-12/document-read-status.json)。旧交接记录的阶段完成、测试数和平台结论须结合其候选版本及范围理解。

行为参照是 PacketTunnel Mach-O、只读 IDA/反编译语料和协议规范；反编译文本不是原作者源代码。本次未把 Mac Rust 实现当作规范，也未修改原版、IDA 数据库或 `analysis`。

## 功能与架构边界

| 范围 | 当前判断 | 依据与限制 |
|---|---|---|
| SOCKS5/HTTP、直连、规则与代理链 | 有实际转发、鉴权、规则和代理链 | `inbound`、`rules`、`chain_proxy`；当前完整可运行回归通过，仍不代表所有原版组合均覆盖 |
| SS、Snell、VMess/VLESS、Trojan、AnyTLS 等 | 主要数据路径存在，有多项历史独立互通证据 | 见 `backend` 与 interop 日志；协议名称不能代替每个配置/插件组合的验证 |
| QUIC/Hysteria/TUIC、DNS/DoH/DoQ | 有实现及大量报文回归 | 当前完整回归通过；194 个忽略项及原版运行对比不在该通过结论内 |
| TLS 验证、pin、会话缓存、分片 | 有实际实现与回归 | `tls.rs`、`fragment.rs`；不等于 ClientHello 已仿真 |
| TLS 指纹、REALITY、ECH | 相应完整握手数据路径仍缺失 | `resolved_tls_profile` 调用仍在测试；配置字段/ECH 解析、`raw_public_key` 参与 XHTTP ALPN 选择均不能算实际握手支持 |
| Tailscale | 实际控制面与数据面缺失 | tailnet 地址识别、无 socket 时丢弃只是分发分支；`udp_entry.rs` 明确报告未实现 |
| 改写与脚本 | 明文声明式 header/body/jq 改写已有；完整 HTTPS MITM 与每流 JavaScript 缺失 | Lua 代理后端确实存在，使用 Lua 5.3，但不能替代全部脚本功能 |
| OpenConnect | CSTP 存在，DTLS 数据通道缺失 | `backend/openconnect.rs` 明确记录；TCP 内承载会影响丢包场景表现 |
| Provider 控制 | 多项 app-message 操作、运行中后端重载等仍未实现 | A107 动作表是调查记录，不是实现完成证明 |
| Windows TUN/调度 | Wintun 存在且有历史管理员验证；事件调度尚不等价 | Windows 入站仍使用每连接 pipe/poll 线程，`RelayPool` 仅在 Unix 编译；本轮 SOCKS/SS 数字不代表 TUN 高并发 |
| DNS/测速调度 | 原生 UDP/TCP 计划可并发，缓存、后台刷新、重入和普通 DNS 代理已修复 | 不同查询仍争用核心锁，混合/加密 DNS 及动态连接重建仍需对齐，刷新取消尚未覆盖所有传输 |

## 本次修复和减少的开销

- **DNS 缓存与重入**：共享同一结果表，缓存只持短读锁，网络传输状态保留独立互斥；不复制整张缓存或配置。取得传输执行权后重读时钟与默认偏好。作用域标记覆盖入站解析，嵌套和异常退出恢复原状态，嵌套节点优先使用已有缓存。详见下方实际进程证据。
- **SS 短响应阻塞**：R085 会在已有明文后继续等未来报文填满窗口。原版 `backendReadData:state:`（`0x1001bd08c`）和解码器 `sub_100110978` 处理当前收到的数据后返回。修复前两个回归均失败，实际旧 Windows exe 的 AES/ChaCha 保活均在 2 秒超时；当前可在同一连接持续交换。
- **记录正确性**：零长度 SIP022 首响应继续解析同批记录；空 FIN 仍消费/认证 payload tag；EOF 保持终态；截断的已认证记录报错；已验证数据先返回，之后遇到的错误在下次读取报告；认证失败后的缓冲不会在重试时变成可读数据。
- **少分配、少搬移**：长度字段认证使用栈缓冲，密文按游标消费、需要补充时再压缩；RecordStream 只在补充时取得载体锁。32 条记录/128 KiB 的稳态测试保持零堆分配、零密文尾部压缩。该结论不是整条路径零复制。
- **原生 TCP 少一次暂存复制**：数据直接进入 `wire` 的空闲容量；系统只初始化返回的 n 字节，验证 n 不超过供给范围后才增加有效长度。去掉约 64 KiB 临时数组和其到 `wire` 的复制；WouldBlock/EOF 不增加有效输入。通用 TLS/任意 Read 载体仍有暂存路径。
- **读取粒度**：字节流可跨记录填满调用者窗口，数据不足时仍及时返回；增加 512 B 密文余量，避免把 64 KiB 明文预算误当密文预算。结构回归验证一个完整可用的 64 KiB 批次只需一次载体读取、两次 32 KiB 调用者读取；datagram/member 接口继续保留记录边界。
- **关闭与测速**：SS 使用可取消的非阻塞等待，关闭能释放被复制读端；测速的过期/重复回调只消费一次活动 slot，按最近期限等待，配置通过 Arc 共享而非每探针深复制。`closeWithReason:`（`0x10005352c`）的 flag 0x80 与 `_doNextTesting`（`0x100166648`）是对应证据。
- **Windows 读取等待**：source `7ffbe102` 已接入 WSARecv OVERLAPPED 和 CancelIoEx；副本共享同一 socket，每个读 facade 懒创建自己的接收事件，空闲读不再每 40 ms 轮询。超时、取消、错误和 unwind 返回前会取消并收齐未完成 I/O，防止系统继续写入已释放的缓冲。配额驱逐也使用同一取消句柄；raw/available-only 读取仍走非阻塞 recv。Unix 保留既有等待路径，Windows 写侧尚未改为完成事件。
- **测试服务生命周期**：DoQ 伪服务不再空转至 testscale(90s)，改为 readiness/期限等待并随接收器停止、join；Brook 伪服务发送 FIN 后排空请求再关闭，避免未读队列触发 RST。断言未放宽。

## 测试结果

新候选 `8552d054` 的首轮完整release是 **1696通过、2失败、194忽略，exit101**，14线程、158.06s、源码稳定。[原始结果](../core/artifacts/packet-tunnel-audit-2026-10-12/full-udp-control-v2-14.json)。失败是DoT测试的200ms握手夹具窗口，以及CONNECT测试在10ms默认嗅探窗口内没来得及送入请求；后者日志实际拨号目标为拦截IP，尚未解析CONNECT。二者同一exe隔离均通过，不能据此删除原失败。`60964550` 只修正夹具初始化/等待及明确HTTP场景配置，503与目标断言保留，还特意延迟30ms再送入CONNECT；两个定向测试通过。生产代码前缀均与855相同：[变动范围及证据](../core/artifacts/packet-tunnel-audit-2026-10-12/udp-control-fixture-scope.json)。当前正在重新构建并运行完整release，以下绿灯仍属于前一完整检查点。

最新 `7523c1c2`：**1692 通过、0 失败、194 忽略，exit0**，14线程、87.99秒，前后源码不变。[完整日志](../core/artifacts/packet-tunnel-audit-2026-10-12/full-udp-proxy-v1-14.log)、[身份与结果](../core/artifacts/packet-tunnel-audit-2026-10-12/full-udp-proxy-v1-14.json)。新增普通DNS的代理路径、关联复用、失败/TC不直连、无额外UDP重试、策略解析、SOCKS缓冲和SS UoT发送推进回归。当前生产 exe 的独立本地复测及五目标交叉构建均通过。

上一 `48c68f53`：**1685 通过、0 失败、194 忽略，exit0**，14线程、99.39秒，前后源码不变。[完整日志](../core/artifacts/packet-tunnel-audit-2026-10-12/full-query-clock-v1-14.log)、[身份与结果](../core/artifacts/packet-tunnel-audit-2026-10-12/full-query-clock-v1-14.json)。新增查询时钟、部分结果、主/备用池交叠和未转换 TLS 备用池的主路并发回归。首轮 DNS debug160/2/7（exit101）保留；两项唤醒窗口测试改为实际扣住 DNS 回复，核对窗口内不查询、窗口外确实查询以及等待中的两秒宽限，随后 DNS162/0/7 与额外桥接测试1/0通过。

上一 source `8b187d4b`：**1677 通过、0 失败、194 忽略，exit0**，14 线程、75.55 秒，BelowNormal、affinity 上限0x3FFF，前后源码一致。[完整日志](../core/artifacts/packet-tunnel-audit-2026-10-12/full-native-dns-fanout-v2-14.log)、[身份与结果](../core/artifacts/packet-tunnel-audit-2026-10-12/full-native-dns-fanout-v2-14.json)。九个新增原生 DNS 用例覆盖并发、取消、半包、回应归属、默认能力和 mDNS 边界。

上一检查点 `b7c2584f`：**1668 通过、0 失败、194 忽略，exit 0**，14 线程、70.38 秒、BelowNormal、0x3FFF 上限，前后源码指纹一致。包括缓存先完成、ECH-only 缓存条件、路由选项去重、低电量窗口和停止队列回归。[完整日志](../core/artifacts/packet-tunnel-audit-2026-10-12/full-native-dns-refresh-v3-14.log)、[身份与结果](../core/artifacts/packet-tunnel-audit-2026-10-12/full-native-dns-refresh-v3-14.json)。

前一 source `49d0fff8`：**1663 通过、0 失败、194 忽略，exit 0**，14 线程、59.33 秒，前后源码指纹一致。作用域嵌套/异常恢复、传输拥有者标记、嵌套节点缓存读取回归均通过。[完整日志](../core/artifacts/packet-tunnel-audit-2026-10-12/full-native-dns-scope-14.log)、[身份与结果](../core/artifacts/packet-tunnel-audit-2026-10-12/full-native-dns-scope-14.json)。

前一 source `3d0c713b`：**1660 通过、0 失败、194 忽略，exit 0**，14 线程、62.56 秒、BelowNormal、affinity 不超过 `0x3FFF`，前后指纹一致。三个共享缓存回归覆盖独立读取、原有缓存规则以及排队后的时钟和默认偏好。[完整日志](../core/artifacts/packet-tunnel-audit-2026-10-12/full-native-dns-cache-14.log)、[身份与结果](../core/artifacts/packet-tunnel-audit-2026-10-12/full-native-dns-cache-14.json)。

前一 source `25feb49e`：**1657 通过、0 失败、194 忽略，exit 0**，14 测试线程、62.19 秒，BelowNormal、affinity 不超过 `0x3FFF`，运行前后指纹一致。新增初始缓冲分配回归与原生补充数据回归 2/0、exit 0。[完整日志](../core/artifacts/packet-tunnel-audit-2026-10-12/full-native-lazy-wire-14.log)、[身份与结果](../core/artifacts/packet-tunnel-audit-2026-10-12/full-native-lazy-wire-14.json)。

前一 source `4d1f14d2`：**1656 通过、0 失败、194 忽略，exit 0**，14 测试线程、62.52 秒、BelowNormal、affinity 不超过 `0x3FFF`；运行前后源码指纹一致。[完整日志](../core/artifacts/packet-tunnel-audit-2026-10-12/full-native-readiness-14.log)、[身份与结果](../core/artifacts/packet-tunnel-audit-2026-10-12/full-native-readiness-14.json)。定向 I/O 15/0、exit 0，包括新增的就绪通知不吞载荷且不隐藏 FIN；既有超时后继续读、取消竞态和配额驱逐回归保留。

已验证 source `7ffbe102` 的完整 release 并发回归：**1655 通过、0 失败、194 忽略，exit 0**，14 测试线程、63.17 秒，affinity 上限 `0x3FFF`、BelowNormal、test scale 4。[原始日志](../core/artifacts/packet-tunnel-audit-2026-10-12/full-native-overlapped-14.log)、[执行身份与结果](../core/artifacts/packet-tunnel-audit-2026-10-12/full-native-overlapped-14.json)。定向 I/O 14/0、SS 36/0/10、配额驱逐 2/0，均 exit 0。新增回归覆盖超时后不偷走下次数据、共享超时与取消、提交前取消竞态、首请求等待中的配额驱逐。生产 release 构建 exit 0，耗时 4 分 18 秒；该版的下载与空闲资源测量见下方。

前一检查点 source `207175ce` 的完整回归为 1651/0/194、exit 0；[日志保留](../core/artifacts/packet-tunnel-audit-2026-10-12/full-native-direct-recv-14.log)。该版性能数据保留在 `process-native-final/summary.json`；下方主表已更新到 `4d1f14d2`。

历史失败均保留：早期完整串行 1634/7/194、exit 101；14 线程旧运行有挂起；中途 source `077c8cab` 在 SIP022 测试挂起后终止，属于未完成（exit -1）。那次是新封装引入显式读模式、两个测试仍只设置底层 socket；已修正设置位置并增加等待上限。后续 source `4e8b61c2` 串行完整 1649/0/194、exit 0，随后才取得当前并发全绿结果。新结果不改写旧日志，忽略项不算通过。

## 修正了基准计量错误

旧 B0 把预热加七轮的 CPU 累计值除以一轮 128 MiB，分母少算八倍；下载没有严格验证完整长度/内容，上传没有等源站确认，取消登记还跨轮保留 socket。现在按实际完成字节归一化，核对下载内容/长度，等待上传验收，逐轮释放登记。三个错误检测/计量回归及修正后的 direct + SOCKS5 八单元/56 计时样本通过。

这属于**修正测量，不是内核快了八倍**。旧成绩不能简单除以八后继续用于验收，因为完成条件也不充分。B0 的 PID 包含测试器的客户端/源站，外部竞争内核不在其中；输出已经标明作用域。下面另建的进程 A/B 只采集被测 engine PID。

## 多上游发送的实际差距

`b7c2584f` 的本地进程基线已复现串行等待：先扣住第一个 UDP 上游的回复，再仅放开第二个上游；第二个上游没有收到目标查询，客户端直到放开第一个回复才完成，约 1029 / 1042 ms，返回第一个地址。两个配置均先发 A。测试只使用本机 DNS/SOCKS 假服务，TCP 流清理通过，整体 exit 1。[原始结果](../core/artifacts/packet-tunnel-audit-2026-10-12/dns-fanout-before-v2/result.json)。第一次 v1 的双栈观察混入了启动 IPv6 探测，不能单独作为目标查询的证据；v2 对探测立即返回本地 NODATA，并只用目标域名判断发送屏障，v1 原记录保留。

原版 `writeDNSQuery:type:`（`0x1000e36e0`）不等待上一个上游；`writeTo:type:`（`0x1000d9be4`）在支持双栈时先发送 AAAA、再发送 A。并发传输、响应归属、取消和最早期限调度仍在实现中；上述失败不是 PacketTunnel 与 Windows 的吞吐对照。

当前 `8b187d4b` 已为**全部采用原生、字面量地址 UDP/TCP 的查询计划**实现并发发送，包括原始 DNS 报文路径。TCP 建连、半包、发送队列和 UDP→TCP 回退共享就绪事件与最近期限等待；问题报文按类型共享，接收缓冲延迟分配后复用。普通查询的默认双栈能力来自实时委托状态（`initWithDelegate:host:`，`0x1000a3410`），避免把结构体默认值当成启用 IPv6。已取得执行权的原生刷新可通过停止事件唤醒；完成/取消后迟到回复不能改写缓存。

DNS debug **155/0/7，exit0**；控制通道 **12/0，exit0**。新回归包括 UDP/TCP 的发送屏障、AAAA 顺序、迟到/重复/错误域名回复、TCP 回退竞争、超时后半包接续、原生取消、缺省能力以及无 question 的 mDNS 回复。首轮全 DNS **119/34/7，exit101** 保留；旧假服务把新增 AAAA 消耗为唯一的 A 回复，现对 AAAA 回 NODATA，明确测试 A-only 的连接计数场景仍保留原来的连接/重连次数断言。双栈合并测试控制 A 回复先到，同时检查 AAAA 先发，旧“AAAA 不必发送”断言按原版证据纠正。[当前 debug 日志](../core/artifacts/packet-tunnel-audit-2026-10-12/native-dns-debug-v4.log)、[旧失败](../core/artifacts/packet-tunnel-audit-2026-10-12/native-dns-family-v1.json)。

新增 [v3 进程基线](../core/artifacts/packet-tunnel-audit-2026-10-12/dns-fanout-before-v3/result.json) 使用自己绑定的 `::1:443` 假服务和 `probe.localhost`，先真正建立成功的本地 IPv6 探测，再观察目标查询，仍复现串行等待。当前 `8b187d4b` 已通过完整 release 回归；生产 exe、实际进程 after 和五目标 dev 交叉构建均已验证；非 Windows 实机运行未验证。混合/加密/代理 DNS、主机名引导、连接探测仍使用旧传输驱动；不同未缓存查询仍争用核心执行锁。这些限制尚未解除。

`a2093513` 首轮完整 release **1671/6/194，exit101，78.32s**。[失败记录](../core/artifacts/packet-tunnel-audit-2026-10-12/full-native-dns-fanout-v1-14.json)。五项入站/UDP 用例的独立固定 IPv4 假服务也只收一次，另一控制通道用例假定 A 先回复、总共只发三问。后续 `8b187d4b` 仅修正这些测试：IPv4 假服务对 AAAA 回 NODATA；控制用例明确检查四问顺序与对应的双栈/IPv6 提前完成内容。代理选择、目的地址、封装和流创建断言保留，六项 debug 独立复测均 exit0；随后完整 release 重跑1677/0/194、exit0，前次失败保留。

实际生产进程复测覆盖六种原生上游场景，全部通过，after exit0。两个上游在任何目标回复释放前均收到应发的问题；双栈顺序均为 AAAA、A。仅放开第二个上游即可完成，首个上游的迟到回复不改写结果，后续缓存仍返回胜出地址。以下计时包含 SOCKS 建连、解析和本地往返，测试控制器故意扣住首上游；比较对象是两个 Windows 版本，不代表 PacketTunnel 实机吞吐。

| 本机受控场景 | 修改前 b7c2584f（ms） | 当前 8b187d4b（ms） |
|---|---:|---:|
| UDP IPv4 | 1065.6 | 31.7 |
| UDP 双栈 | 1026.5 | 34.4 |
| TCP IPv4 | 1015.9 | 9.3 |
| TCP 双栈 | 1023.0 | 20.1 |
| TCP+UDP IPv4 | 1053.3 | 30.7 |
| TCP+UDP 双栈 | 1041.8 | 32.0 |

[六场景 before](../core/artifacts/packet-tunnel-audit-2026-10-12/dns-fanout-before-final-v1/result.json)、[六场景 after](../core/artifacts/packet-tunnel-audit-2026-10-12/dns-fanout-after-v1/result.json)。六个 after 的三秒空闲窗口内，CPU 时间/周期增量均为0，均为2线程；私有内存3.35–3.46MiB，working set6.76–6.90MiB。业务 TCP 清理完成，DNS/TCP 连接按设计留在池中：TCP场景2条、TCP+UDP场景1条。这是有限场景的资源观测，不能推广到高并发转发。

缓存回归也通过：[慢查询期间的缓存命中](../core/artifacts/packet-tunnel-audit-2026-10-12/dns-cache-after-native-fanout/result.json) 5.28ms；[代理 DNS 的字面量/localhost 引导](../core/artifacts/packet-tunnel-audit-2026-10-12/dns-proxy-after-native-fanout/result.json) 两项成功，localhost约37.12ms；[真正等待62秒的过期刷新](../core/artifacts/packet-tunnel-audit-2026-10-12/dns-refresh-after-native-fanout/result.json) 31.15ms先返回旧IP，释放刷新后返回新IP，总共两次DNS请求，均exit0。刷新后空闲3秒 CPU时间/周期0，私有内存3.51MiB、线程5；代码创建一个刷新worker，其余线程来源未归因。

只读 live IDA 还确认了待办的具体边界：`fireTimeoutAtTime:`（`0x1000a4304`）按整个查询的 number 推进、在定时点优先完成已有部分答案，原生完整计划已经按该查询时钟运行，包含尚不可挂起传输的计划仍保留旧驱动；普通 DNS 的有效代理策略会进入 `setupRelay`（`0x1001c1788`），现已按下节接入。静默 UDP 不再转 TCP；TC 的 RFC 恢复单独保留，不能以基类 `canFallbackTransport`（返回0）作其原版证据。[后续行为契约与原始证据](../core/artifacts/packet-tunnel-audit-2026-10-12/dns-retry-clock-contract.json)。

## 普通 DNS 的代理策略

原版 `hasNewProxy`（0x100078a10）和 `DLWDNSPlainSocket connectWithServer:`（0x1001c1788）会把有效 `proxy=` 策略交给 relay；后端决定 UDP/UoT/L3 承载，DNS发送裸payload。`supportsRetryForQueryId:otherId:` 在relay存在时返回false。旧 `48c68f53` 的 [本地基线](../core/artifacts/packet-tunnel-audit-2026-10-12/dns-udp-proxy-before-v1/result.json) 虽能完成请求，却让IP/localhost两种节点都收到零连接，DNS直接发出，probe exit1。

`7523c1c2` 使用选中节点的 datagram 后端，保留关联并共享代理路径的Arc；普通、组、节点别名与当前节点回退都经过策略解析。DNS片段值会小写化，规则组名按原样查找，节点名再按大写索引查找；`DIRECT`/`REJECT`保持原版的nil代理语义，未知名称在有当前节点时回退到该节点。已声明但无法连接的代理不再降级成直连UDP/TCP，TC回复也不绕过代理。[逐项逆向契约](../core/artifacts/packet-tunnel-audit-2026-10-12/dns-udp-proxy-contract.json)。

定向 DNS168/0/7、SOCKS5 10/0/3、SS38/0/10均exit0，随后完整release1692/0/194通过。SOCKS UDP的稳定大小收发及WouldBlock回归测得零分配；SS UoT已接受的部分发送可在后续接收服务中排空，无需再发一个数据报。旧DNS166/2/7、167/1/7失败均保留，涉及缺失路径的错误直连假设和组名测试夹具。

生产 exe SHA `76ed049c…` 的 [七场景实测](../core/artifacts/packet-tunnel-audit-2026-10-12/dns-udp-proxy-after-v1/result.json) 与 [含空闲观测的复测](../core/artifacts/packet-tunnel-audit-2026-10-12/dns-udp-proxy-after-idle-v1/result.json) 都是7/7、exit0。每个进程解析两个不同名称；五种有效代理策略均为直接 DNS 0次、代理 DNS 2次、保留同一 UDP 关联1条，没有改发TCP-DNS。DIRECT/REJECT两项为直接DNS各2次、无代理请求。七个3秒空闲窗口CPU时间/周期增量均0、线程2；代理场景私有内存约3.39–3.54MiB。仅证明这些本地场景，无高并发或原版性能等价结论。

同一 exe 的 [原生六场景](../core/artifacts/packet-tunnel-audit-2026-10-12/dns-fanout-after-udp-proxy/result.json) 6/6通过，保留全上游先发、AAAA先发及迟到回复丢弃。[静默UDP](../core/artifacts/packet-tunnel-audit-2026-10-12/dns-retry-after-udp-proxy/result.json) 在0/2.012/5.025s发送，6.536s关闭，ID稳定且无TCP；[备用池](../core/artifacts/packet-tunnel-audit-2026-10-12/dns-fallback-after-udp-proxy/result.json) 3.520s并入，主路在备用回复释放前完成，均exit0。

[缓存命中](../core/artifacts/packet-tunnel-audit-2026-10-12/dns-cache-after-udp-proxy/result.json) 在慢查询期间约10.11ms完成；[TCP代理DNS引导](../core/artifacts/packet-tunnel-audit-2026-10-12/dns-proxy-after-udp-proxy/result.json) 的IP/localhost节点均通过；[实际62秒过期](../core/artifacts/packet-tunnel-audit-2026-10-12/dns-refresh-after-udp-proxy/result.json) 约32.11ms先返回旧地址，再更新为新地址，恰好两次DNS请求、TCP流均清理。三个probe均exit0；刷新后3秒CPU时间/周期增量0，进程线程2→5，未把系统线程变化归因成解析器worker数。

首次代理连接/握手仍沿用后端构造路径；多个未缓存查询共享调度、其他传输的异步转换，以及地址UUID/sentinel对应的重建生命周期仍需继续对齐。

## UDP 控制连接生命周期（当前候选验证中）

`7523c1c2` 的 SOCKS UDP 关联只保留控制流，没有等待它的关闭事件。[修正预期后的 DNS 基线](../core/artifacts/packet-tunnel-audit-2026-10-12/dns-udp-control-before-v2/result.json) 显示后续查询仍发到控制已关闭的旧 UDP 端点；[入站 SOCKS UDP 基线](../core/artifacts/packet-tunnel-audit-2026-10-12/socks-udp-control-before-v1/result.json) 的32/512/1400/1字节正常往返通过，控制FIN后却复用旧关联，下一包超时。两项probe均exit1，没有直接DNS/UDP旁路或假服务错误。

原版 `tcpSocketDidDisconnect:withError:`（0x1000b7060）通知关闭并释放UDP及嵌套relay。继续追查 `upgradeRelay` 的block、`writeData:` 与 `supportsRetryForQueryId:otherId:` 还确认：替代relay保持waiting，下一次新写入才连接，已经发出的查询不会在关闭回调里自动重放。[完整补充IDA证据](../core/artifacts/packet-tunnel-audit-2026-10-12/udp-control-lazy-replacement-ida.json)、[行为契约](../core/artifacts/packet-tunnel-audit-2026-10-12/dns-udp-control-contract.json)。

中间 `6a222c6e` 曾让定向测试通过，却额外自动重发了旧查询，已纠正。其 [反例](../core/artifacts/packet-tunnel-audit-2026-10-12/dns-udp-control-replay-negative-v2/result.json) 因186ms内重放旧请求而exit1；中间exe与初始测试均保留，不作为原版行为验收。当前 `8552d054` 注册全部关联的就绪来源、传播控制EOF，在复用前检查已到达的关闭事件，并把重新连接留到后续查询。原生待答查询保留查询时钟；兼容/加密驱动的完整时序仍待转换。

SOCKS UDP入站与TUN都接收这些事件，终止的关联会移除；入站复用等待数组和回复缓冲，按范围映射事件，无需每次克隆全部目的地址，也不再复制每个入站UDP载荷。稳定大小的缓冲与事件注册回归保持零分配，数据事件不读取控制流。当前定向SOCKS13/0/3、DNS170/0/7均exit0，前后源码稳定；生产构建exit0，7分13秒，11.39MiB、SHA `8799df4f…`，导入检查exit0且无libunwind.dll。

[生产DNS复测](../core/artifacts/packet-tunnel-audit-2026-10-12/dns-udp-control-after-v2/result.json) 2/2、exit0：被丢弃的请求6.541s结束，无自动重放；下一次新查询另建关联，约8.04ms完成。空闲池复用场景约7.94ms完成，没有数据发到失效端点。[生产入站UDP复测](../core/artifacts/packet-tunnel-audit-2026-10-12/socks-udp-control-after-v1/result.json) exit0：空闲时即观察到控制FIN，新请求约4.08ms经第二条关联返回，5个载荷均逐字节相符。3秒空闲CPU时间/周期增量0，进程线程3、私有内存约3.43MiB。完整release和交叉构建仍在后续验证，当前完整检查点仍是 `7523c1c2`；不把这些本地样本当成原版吞吐比较。

同版 [七项既有生产回归](../core/artifacts/packet-tunnel-audit-2026-10-12/udp-control-runtime-remaining.json) 均exit0、源码未变：代理策略7/7、原生扇出6/6（7.63–32.01ms），静默UDP保持0/2.010/5.025s发送及6.545s结束，没有TCP；备用池3.507s并入后主路仍能获胜。缓存命中8.18ms，TCP代理引导IP/localhost均通过，实际62秒过期后5.97ms先返回旧地址，再更新，恰好2次DNS请求、TCP流均清理。完整release测试程序正在构建。

## 查询级重试时钟

历史基线 [8b187d4b 的静默 UDP](../core/artifacts/packet-tunnel-audit-2026-10-12/dns-retry-clock-before-v1/result.json) 在没有TC回复、没有备用DNS池时，于0/1.51s发送、2.00s转TCP、4.04s关闭，baseline exit1。当前 `48c68f53` 的同类 [实际进程复测](../core/artifacts/packet-tunnel-audit-2026-10-12/dns-retry-clock-after-v1/result.json) 在0/2.015/5.032s发送，6.559s结束，ID保持一致，没有TCP请求，exit0，与原版的正常定时点相符。

备用池通过 `[Host]` 显式选择 `server:system`，确保它只在后续定时点加入。[修改前](../core/artifacts/packet-tunnel-audit-2026-10-12/dns-query-fallback-before-v1/result.json) 约4.03s才加入，原主上游已不能完成，客户端超时；[修改后](../core/artifacts/packet-tunnel-audit-2026-10-12/dns-query-fallback-after-v1/result.json) 约3.525s加入，原主上游随后胜出，备用回复仍扣住时客户端已完成，exit0。单元回归另覆盖原始报文路径和部分地址在定时点完成。

每个查询有统一的时钟与待回复计数，各上游仍保留自己的连接、发送队列和半包状态；重试共享问题字节，UDP写入按每个套接字的FIFO保序。TC回复的TCP恢复保留为独立RFC路径，静默/无效UDP不再因此转TCP。`native_compat.rs` 是尚未转换的混合/加密计划的过渡驱动；全解析器的多查询调度和这些传输仍未完成，不能把原生计划的验证推广过去。

正常快路径的 [当前六场景](../core/artifacts/packet-tunnel-audit-2026-10-12/dns-fanout-after-query-clock/result.json) 全部通过，约6.84–33.30ms完成（包含本地SOCKS往返），双栈AAAA先发，迟到回复不改缓存。三秒空闲窗口 CPU时间/周期增量均0、线程2，私有内存3.35–3.43MiB。[缓存命中](../core/artifacts/packet-tunnel-audit-2026-10-12/dns-cache-after-query-clock/result.json) 在慢请求期间约17.98ms完成；[代理引导](../core/artifacts/packet-tunnel-audit-2026-10-12/dns-proxy-after-query-clock/result.json) 两项通过；[实际62秒过期刷新](../core/artifacts/packet-tunnel-audit-2026-10-12/dns-refresh-after-query-clock/result.json) 约16.22ms先返回旧地址，再更新为新地址，全部exit0。这些仍是Windows受控场景，并非PacketTunnel实机吞吐比较。

## 普通缓存先完成，后台刷新

原版 `resolve:options:callbackQueue:block:`（`0x1000e0fbc`）先完成可用缓存回调，再决定刷新。`resolveECH:options:callbackQueue:block:`（`0x1000e0334`）则只接受新鲜且非空的 ECH 缓存，允许该缓存没有 IP；不能把普通地址缓存的提前完成套用到 ECH-only。网络响应的 IP/ECH 完成矩阵保持原版 `0x1000a46d0` 行为。

实际进程使用本机 DNS/SOCKS 假服务，DNS TTL=1 被内核按规则钳为60，真正等待62秒使缓存过期，再扣住刷新回复：

- 修复前首次过期查询等待约531ms，释放网络回复后才返回新地址。
- 当前两次复测均在网络回复释放前返回旧地址，分别约19ms /28ms；随后缓存更新，后续查询返回新地址。
- 每次只有一次初始 DNS 查询和一次刷新，TCP 流清理正常，after exit0。

[修复前](../core/artifacts/packet-tunnel-audit-2026-10-12/dns-refresh-before/result.json)、[修复后](../core/artifacts/packet-tunnel-audit-2026-10-12/dns-refresh-after/result.json)、[含空闲观测的重复验证](../core/artifacts/packet-tunnel-audit-2026-10-12/dns-refresh-after-idle/result.json)。最后一次刷新后3秒窗口内，engine CPU时间和周期增量均为0，私有内存约3.45MiB、working set约6.80MiB；进程线程数2→5，包含运行时/系统线程，未进一步归因。源码只懒创建一个刷新worker，不按查询创建线程。

刷新队列按域名和完整 ResolveOptions 去重，避免合并不同路由意图；共用原缓存和传输状态，不复制整张表或配置。停止会丢弃排队工作并等待当前传输结束，**尚未实现所有传输的即时取消**。未命中查询的上游派发仍串行。原版要求的 AAAA先于A、全上游先派发、共享最早期限定时器等证据已整理在 [并发 DNS 契约](../core/artifacts/packet-tunnel-audit-2026-10-12/dns-async-contract.json)，不能用后台线程替代这些最终要求。

历史验证保留：e57e0fa8全套1665/1/194，HTTP测试源站300ms关闭与后续请求竞争；隔离10/10通过不改写原失败。只将该假源站改为随连接结束，并加400ms暂停验证，原有响应和重连断言保留。未设置唤醒标记0也不再误当时钟0的活跃窗口。a2a7843d编译因补入ECH-only契约修正而主动中止，exit -1；当前候选随后完整回归1668/0/194，exit0。

## DNS 实际进程验证

所有端点均为本机假服务，使用真实生产 exe 和 SOCKS 请求：

- **慢查询与缓存命中**：`25feb49e` 的缓存请求在另一条 DNS 响应被扣住时超过 500 ms 超时；`49d0fff8` 在同场景约 **4.37 ms** 完成。快域名始终只有最初一次 DNS 查询，慢请求释放后也正常完成，连接全部清理，after exit 0。[修复前](../core/artifacts/packet-tunnel-audit-2026-10-12/dns-cache-block-before/result.json)、[当前修复后](../core/artifacts/packet-tunnel-audit-2026-10-12/dns-cache-block-after-scope/result.json)。
- **DNS 过代理重入**：使用明确命名 hop，DNS 通过本机 SOCKS 节点，最终数据连接走独立直连源站，以隔离 DNS 引导路径。`3d0c713b` 的 IP 节点对照成功，但 localhost 节点在 1 秒超时且没有连接代理；`49d0fff8` 两种节点均成功，localhost 约 **39 ms**，after exit 0。[同一隔离场景的 before](../core/artifacts/packet-tunnel-audit-2026-10-12/dns-proxy-scope-isolated-before/result.json)、[after](../core/artifacts/packet-tunnel-audit-2026-10-12/dns-proxy-scope-isolated-after/result.json)。

原版证据：`lookup:options:queue:block:` `0x1000dfce4` 异步派发；`resolve:options:callbackQueue:block:` `0x1000e0fbc` 先调用缓存完成，再决定是否刷新。当前普通缓存先完成且后台刷新；ECH-only 缓存使用独立条件。未命中查询和多个上游仍同步执行，尚未实现完整异步解析器；重入时保留既有系统引导回退。

测试边界保留：最初 builtin-PROXY 场景的 IP 对照也失败，不能用于隔离 hostname 重入。未隔离的 after 场景已完成 DNS 代理查询，但随后第二次普通 localhost 连接走了现有 localhost.local 规范化路径并超时；该行为没有混入重入修复的成功结论，仍待审。

## 最新缓冲优化的内存与同版对照

`25feb49e` 对照已正确转发的 `4d1f14d2`，新建且尚无应用响应的 SS 连接、三轮各 5 秒，engine PID 资源如下：

| SS 连接数 | 私有内存前 → 后 | 变化 | 驻留内存前 → 后 | 线程 / 句柄（两版相同） |
|---|---:|---:|---:|---:|
| 64 | 20.15 → 16.05 MiB | -20.3% | 15.39 → 14.97 MiB | 130 / 725 |
| 256 | 71.29 → 54.94 MiB | -22.9% | 45.28 → 43.30 MiB | 514 / 2645 |

两版所有空闲窗口的 CPU 时间和周期增量均为 0；128 / 512 条 engine TCP 在窗口中保持，关闭后清理，全部 exit 0。[64 连接原始数据](../core/artifacts/packet-tunnel-audit-2026-10-12/idle-lazy-wire-v1/result.json)、[256 连接原始数据](../core/artifacts/packet-tunnel-audit-2026-10-12/idle-lazy-wire-256/result.json)。这是此场景的进程资源观测；传输数据后缓冲会保留复用，不能推广成所有连接总内存均减少这个比例。线程数量仍随连接数增长。

同两版的 AES/ChaCha、上传/下载、c1/c8 矩阵（256 MiB/轮、预热加七轮）112/112 计时样本及全部保活通过，runner exit 0；配对吞吐变化约 -3.5% 至 +2.3%，没有全面加速的结论。[完整统计](../core/artifacts/packet-tunnel-audit-2026-10-12/process-lazy-wire-v1/summary.json)。

## 当前性能结果：仍有下载回退

以下是审计最初 Windows exe 对照最近完整测量的 SS 检查点 `25feb49e`，**不是 PacketTunnel 实机对比**。同一本机 sing-box SS 节点和源站、Go bulk 客户端；每单元一次预热加交替七轮，每轮总计 256 MiB，验证完整长度、SHA-256、源站确认和 EOF。

**112/112 计时 bulk 样本完整**；仅旧版 AES/ChaCha 两项 2 秒保活超时，runner exit 1。最新保活中位数分别 1.20 / 0.72 ms。Go 客户端复用缓冲，吞吐窗口排除进程启动及摘要准备；engine CPU 窗口包含启动/清理，客户端 CPU 不计入 engine。CPU 时间有量化，因此同时保留 cycles；I/O counters 不等于精确网络 syscall 数或传输字节数。

| 单元 | 审计前 MiB/s 中位数 | 当前 MiB/s 中位数 | 配对吞吐变化中位数 | cycles/byte 前 → 后 |
|---|---:|---:|---:|---:|
| AES-256-GCM，下载，c1 | 300.0 | 287.0 | -5.2% | 3.21 → 3.94 |
| AES-256-GCM，下载，c8 | 721.6 | 661.7 | -8.3% | 6.31 → 9.13 |
| AES-256-GCM，上传，c1 | 230.8 | 191.0 | -2.9% | 2.61 → 2.75 |
| AES-256-GCM，上传，c8 | 652.5 | 663.3 | +1.0% | 4.85 → 4.90 |
| ChaCha20-Poly1305，下载，c1 | 266.2 | 265.8 | -1.5% | 3.67 → 4.27 |
| ChaCha20-Poly1305，下载，c8 | 619.8 | 578.0 | -8.8% | 6.90 → 9.32 |
| ChaCha20-Poly1305，上传，c1 | 213.2 | 211.7 | +1.7% | 2.78 → 2.80 |
| ChaCha20-Poly1305，上传，c8 | 531.8 | 535.6 | +1.8% | 5.55 → 5.57 |

配对百分比按同轮前后比值计算，不能直接由两列各自中位数相除；样本有明显波动。[原始数据](../core/artifacts/packet-tunnel-audit-2026-10-12/process-native-lazy-wire-final/raw.jsonl)、[CSV](../core/artifacts/packet-tunnel-audit-2026-10-12/process-native-lazy-wire-final/raw.csv)、[完整统计](../core/artifacts/packet-tunnel-audit-2026-10-12/process-native-lazy-wire-final/summary.json)。c8 下载 AES / ChaCha 配对变化为 -8.3% / -8.8%，cycles/byte 增加约 44.8% / 35.1%；不能声称性能回退已解决。此矩阵不代替包含 direct、TLS、QUIC 与真实 TUN 高并发的 W4 验收。历史版本和中途失败保留，不拼接不同运行的百分比。

## 零字节就绪等待的内存与同版对照

`4d1f14d2` 对照 `7ffbe102`，同样 64 条空闲 SS 连接 / 128 条 engine TCP，三轮各 5 秒：working set 中位数 **18.99 → 15.38 MiB，约降低 19.0%**；私有内存约 20.14 → 20.15 MiB，句柄同为 725。两版全部空闲窗口 CPU 时间与周期增量均为 0，测量期间连接保持、之后清理，exit 0。[结果](../core/artifacts/packet-tunnel-audit-2026-10-12/idle-readiness-v1/result.json)。这是本机此场景的观测，不能推广为所有场景的零 CPU 或总内存降低 19%。

相同两版的上传/下载矩阵 112/112 计时样本及保活全部通过，runner exit 0。c8 下载 AES 配对 +4.6%、cycles/byte -8.2%；ChaCha 配对 -1.9%、cycles/byte -0.7%。[完整统计](../core/artifacts/packet-tunnel-audit-2026-10-12/process-readiness-v1/summary.json)。该基线已包含上一轮修复，与上方最初 Windows 基线不同。

## OVERLAPPED 检查点的实测

source `7ffbe102` 对照已通过完整回归的 `207175ce`，Go 客户端下载矩阵 **56/56 计时样本完整，保活全部通过，runner exit 0**。同单元交替七轮、每轮总计 128 MiB。此处基线与上表不同，不拼接两次百分比作为原始基线结论。

| 算法 / 并发 | 配对吞吐变化中位数 | engine cycles/byte 变化 |
|---|---:|---:|
| AES / c1 | +0.5% | +0.7% |
| AES / c8 | -1.5% | -1.2% |
| ChaCha / c1 | -4.5% | +1.1% |
| ChaCha / c8 | -0.2% | -0.6% |

[完整数据与统计](../core/artifacts/packet-tunnel-audit-2026-10-12/process-overlapped-v1/summary.json)。样本有波动，尚无明确的 bulk 加速结论。

64 条 SS 空闲连接（engine 128 条 established TCP）、交替三轮、每轮 5 秒：`7ffbe102` 三轮 CPU 时间与周期增量均为 0，前一版每秒周期中位数约 7400 万；这是测量窗口内未观测到活动，不是所有场景的零 CPU 保证。新版本 working set 中位数由 15.52 增至 18.98 MiB，私有内存约 20.25 → 20.12 MiB，句柄 726 → 725。连接数量在测量期间保持，结束后均清理，exit 0。[原始结果](../core/artifacts/packet-tunnel-audit-2026-10-12/idle-overlapped-v1/result.json)。

完整接收缓冲在 OVERLAPPED 请求未完成时可能保持驻留。候选 `4d1f14d2` 采用零字节请求只等待就绪，收到通知后直接 recv；取消仍 cancel + drain，多个读端竞争就绪时沿用同一截止时间重试。独立 WinSock 探针验证无数据时等待、数据不被通知消费、FIN 和取消后的下一次数据均正确：[四场景结果](../core/artifacts/packet-tunnel-audit-2026-10-12/zero-byte-overlapped-probe.json)。内核完整回归已通过，驻留内存实测结果见上方。

PacketTunnel 对应证据：`setupReadAndWriteSourcesForNewlyConnectedSocket:` `0x10021b31c` 建立读/写 dispatch source；`doReadData` `0x10021c1cc` 在无当前可读字节时恢复读源后返回，有数据才调用 read。此证据支持按就绪驱动的行为方向，不证明 Windows 完成接口与原版调度实现等价。

## 同一个可执行文件的转发方式对比

`4d1f14d2` 同一 SHA 的 exe，仅分别设置 pipe / poll 两种驱动，256 MiB/轮、七轮：112/112 计时样本及全部保活通过，exit 0；吞吐变化大多约 ±3%，没有解决最初基线下的回退。[矩阵](../core/artifacts/packet-tunnel-audit-2026-10-12/process-driver-v1/summary.json)。

64 条空闲 SS 连接的三轮对照：pipe / poll 分别为 130 / 66 线程、725 / 405 句柄，working set 约 15.39 / 10.25 MiB，私有内存约 20.17 / 13.18 MiB；poll 的空闲周期约 595 万/秒，pipe 为 0。CPU 时间字段因量化均显示 0，不能据此抹掉周期差异。两者连接和清理检查通过。[原始数据](../core/artifacts/packet-tunnel-audit-2026-10-12/idle-driver-v1/result.json)。poll 仍每秒唤醒，线程数仍随连接数增长；本轮保留既有默认方式，没有完成原版的共享事件调度架构。

## 跨平台构建脚本修复

`cross.sh` 原先把 `core` 当项目根，随后进入不存在的 `core/core`；现已正确定位独立 Windows 项目，并将 Cargo 输出、临时文件与 Zig 缓存固定在项目内。清除继承的 Windows 专用 encoded Rust flags，避免它们覆盖非 Windows 配方。Bash 环境补齐 `+crt-static`；实际比较的项目路径、toolchain、target 和 Rust flags 与 PowerShell 一致。[修复前](../core/artifacts/packet-tunnel-audit-2026-10-12/build-env-bash-before.json)、[修复后](../core/artifacts/packet-tunnel-audit-2026-10-12/build-env-bash-after.json)、[PowerShell](../core/artifacts/packet-tunnel-audit-2026-10-12/build-env-powershell.json)。

工程指纹 `088f0680` 的以下 dev 交叉构建及产物格式检查全部 exit 0；Rust 业务源码与已测 `4d1f14d2` 相同，仅两个构建脚本变化。[五目标完整身份](../core/artifacts/packet-tunnel-audit-2026-10-12/cross-matrix.json)。

| 目标 | 产物格式 | 构建耗时 | 运行验证 |
|---|---|---:|---|
| Linux GNU x86-64 | ELF64 x86-64 | 1m35s | 未运行 |
| Linux musl ARM64 | ELF64 AArch64 | 1m37s | 未运行 |
| Android ARM64 | ELF64 AArch64 | 1m08s | 未运行 |
| HarmonyOS ARM64 | ELF64 AArch64 | 1m08s | 未运行 |
| macOS ARM64 | Mach-O arm64 | 1m13s | 未运行；Zig 系统库桩链接，保留 xcrun / 原生 SDK 缺失警告 |

当前 `7523c1c2` 的五个 dev 构建及架构/格式检查全部exit0，前后源码稳定：[普通DNS代理五目标记录](../core/artifacts/packet-tunnel-audit-2026-10-12/cross-udp-proxy-v1/result.json)。依次为Linux GNU x86-64 27.09s、Linux musl ARM64 27.78s、Android ARM64 26.39s、HarmonyOS ARM64 27.66s、macOS ARM64 29.36s；均不是目标平台运行验证，macOS仍有Zig系统库桩与native SDK缺失限制。

上一 `48c68f53` 的五个 dev 构建及架构/格式检查全部exit0，前后源码稳定：[查询时钟五目标记录](../core/artifacts/packet-tunnel-audit-2026-10-12/cross-query-clock-v1/result.json)。

上一检查点 `8b187d4b` 的五个 dev 构建、ELF/Mach-O 架构/格式检查均 exit0，前后源码不变：[原生 DNS 五目标记录](../core/artifacts/packet-tunnel-audit-2026-10-12/cross-native-dns-v1/result.json)。Windows 新增的非阻塞 TCP 建连对应 Unix 实现也参加了这些构建。macOS 仍使用 Zig 系统库桩，native SDK/xcrun 缺失边界保留；这些结果不代表已在目标平台运行。

`25feb49e` 的五目标结果保留在 [缓冲优化检查点](../core/artifacts/packet-tunnel-audit-2026-10-12/cross-lazy-wire-matrix.json)。`49d0fff8` 的五目标记录保留在 [DNS重入检查点](../core/artifacts/packet-tunnel-audit-2026-10-12/cross-dns-scope-matrix.json)。上一检查点 `b7c2584f` 也重新完成五个 dev 目标的构建和格式检查，全部 exit 0：[后台刷新五目标身份](../core/artifacts/packet-tunnel-audit-2026-10-12/cross-dns-refresh-matrix.json)。这证明当前条件下能编译这些目标，不代表系统集成、实机可运行或性能等价。各目标日志均在审计目录，命令是 Git Bash 的 `core/scripts/cross.sh <target>`，外层统一 BelowNormal、0x3FFF、14 jobs。

Bash Windows release 也构建通过（4m34s，exit 0），导入检查无 libunwind.dll；其独立产物 SHA `49ed8af5...` 已保存，8/8 小规模传输样本和全部保活通过（exit 0），只作功能 smoke，不作性能验收。[产物身份](../core/artifacts/packet-tunnel-audit-2026-10-12/release-bash-static-crt.json)、[smoke](../core/artifacts/packet-tunnel-audit-2026-10-12/bash-native-smoke/summary.json)。随后通过 PowerShell 正常构建，Cargo 命中缓存（0.46s、exit 0），常用输出重新确认为已完整测量的 `3f32b184...`，没有手工替换 Cargo 产物。`.gitattributes` 固定本项目 Shell 脚本 LF；Git checkout filter 验证无 CRLF。

## 性能诊断与下一步

诊断显示 8 并发下平均一次读约 14–15 KiB，大量几字节返回增加读写调用。修正整记录限制/帧预算能消除完整可用批次的强制拆分，但真实载体的碎片仍存在。Python 和 Go 客户端都观察到了回退；两版都改用已有 poll 转发时，大部分 CPU 差距缩小，说明读取/调度方式需要继续分析。

前一检查点以非阻塞 recv + select 模拟阻塞，并每 40 ms 轮询以保证取消。已验证本机普通阻塞 recv 和已挂起的 OVERLAPPED 读取都不能单靠 shutdown 及时唤醒，必须显式取消。OVERLAPPED WSARecv + CancelIoEx 已通过完整回归；独立探针取消约 0.23 ms（错误 995）。同版驱动对比已经完成，下一步仍需减少读取/转发碎片和调度开销；移除轮询本身不等于已经取得整体加速。

原始失败、部分矩阵、v2–v8、两种客户端、trace 和中间 exe 均保留。禁止把“少了一次复制”直接写成整体加速。

## 体积、身份与复现

当前 release（`7523c1c2`）：**11,932,672 B（11.38 MiB）**；SHA-256 `76ed049c1dda821ab759fef8cc6095078fbc02c216f14b85faa4a46eab92e63c`。生产构建 exit0，3分43秒，比上一生产exe增加11.5KiB，未新增第三方依赖。[构建日志](../core/artifacts/packet-tunnel-audit-2026-10-12/build-udp-proxy-production-v1.log)。[导入检查](../core/artifacts/packet-tunnel-audit-2026-10-12/imports-udp-proxy-v1.log) exit0、未见 libunwind.dll。23项既有生产warning保留，测试专用dns导入warning已修复。Wintun 模式仍需要其驱动/DLL。PacketTunnel Mach-O 约 8.57 MiB，架构与系统框架依赖不同，文件大小不能作等价结论。release 保留 unwind，使用 LTO、单 codegen unit 与 strip。

- 起始 HEAD：`34c812719f9e3673e9477179dd2d62af4aeeca40`，保持 `main`；从本检查点开始按用户要求每 5 分钟保存本地 commit，提交不代表验收。
- 当前已通过回归的源指纹：`7523c1c28abe192ac3949d3aaf1c42bf12e73789a6e7e4c32e961a1fcc94741b`；SS 内存与吞吐数据主要对应 `25feb49ed156382e2ccc3f937c45b47f43f1623b66875d4dd54c102d3fc0e8c4`，所有旧 exe / 原始记录保留。
- 审计前 296 文件快照：`0eed41be6b4e521e310aeedc4af75fd8e5d48cab31e4cc9ddef82a79dd16fc5d`。
- 审计前 exe SHA-256：`81ebf2260d4a2b7bcf74b7bac34acb86a4fd85b1cc89595b9168915eafa2c86e`。
- PacketTunnel SHA-256：`973b3142b0e859296f6f3873cbc911a88883999cf5f830cf5a0105855a67c176`，image base `0x100000000`。
- 仅修改 ShadowCore-Windows，保留其他工作区修改；工具/缓存在 `.tools`，产物在 `core/target`，日志在 `core/artifacts`。未操作系统路由、代理、防火墙或证书。
- Zig、NDK clang、OHOS clang 的默认路径均存在；脚本路径与 Bash CRT 已修复，五个 dev 交叉目标已构建并检查格式；跨平台实际运行仍待确认。

从项目根复测，输出目录须为新目录，不能同时编译或跑其他测试：

```powershell
. './core/scripts/windows-env.ps1'
$auditProcess = [System.Diagnostics.Process]::GetCurrentProcess()
$auditProcess.PriorityClass = 'BelowNormal'
$auditProcess.ProcessorAffinity = [IntPtr]0x3FFF
python .tools/bench_packet_tunnel_audit.py --client go --mib 128 --runs 7 --directions U D --concurrencies 1 8 --output process-native-new
python .tools/summarize_packet_tunnel_audit.py process-native-new
```

真正的原版性能对齐仍需要可执行 PacketTunnel 的 Apple 环境、相同流量/连接数/网络条件和一致资源口径。本机无法直接执行该 Mach-O，因此不提供完成百分比或“已经与原版一样快”的结论。
