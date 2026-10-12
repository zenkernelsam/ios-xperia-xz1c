# ShadowCore-Windows 与 PacketTunnel 对齐审计

日期：2026-10-12。状态：审计与改进进行中；**未通过完整复刻或原版性能等价验收**。

当前候选 `b7c2584f` 进一步区分原版 ECH-only 的缓存条件，并按完整查询选项去重刷新任务。7项定向测试与完整 release 回归1668/0/194、exit0已通过；生产进程复测待完成。旧的全套失败和主动中止编译记录均保留，尚不据此宣称完整复刻或性能等价。

当前刷新候选 `a2a7843d` 修正零时钟下未设置唤醒标记的边界，并修复一个固定300ms关闭的 HTTP 测试源站生命周期。前一候选完整回归有1项失败，原始日志保留；定向调试回归通过，新的完整 release 验证仍在进行。

当前候选 `e57e0fa8` 正在验证缓存先完成、刷新在后台执行的行为，并接入 UDP 域名解析和控制查询。实际缓存过期基线显示，旧版等待刷新约531ms后才返回新答案；原版应先交付可用旧缓存。类型检查通过，运行回归尚未完成。下方已验证结果仍按各自源码身份记录。

前一已验证源码 `49d0fff8`：完整回归 **1663/0/194，exit 0**；DNS 缓存访问与传输锁分离，且补齐过代理查询的重入作用域。两个实际进程对照均通过，五个跨平台 dev 目标也已构建并检查格式；这些结果不构成原版功能或性能等价验收。

已验证 DNS 缓存检查点 `3d0c713b`：把短缓存访问与持锁网络 I/O 分离。修复前实际本机探针显示，另一条 DNS 查询等待期间，原本约 31 ms 的缓存命中超过 500 ms 超时；类型检查和完整回归 1660/0/194、exit 0 已通过，生产版与实际进程复测均通过：慢 DNS 被扣住时，缓存请求约 4.46 ms 完成，快域名没有重复查询。下方 SS 内存与性能数据仍属于 `25feb49e`。

前一已验证源码 `25feb49e` 延后 Windows 原生 SS 首次 wire 缓冲分配：先用不消费数据的就绪检查等待输入，再预留大块接收空间；已分配后的稳态仍直接 recv。初始 WouldBlock、超时、EOF 与首字节保留回归通过，完整回归 1657/0/194、exit 0；生产版构建通过；64 / 256 条初始空闲 SS 连接的私有内存分别降低约 20% / 23%，但相较最初 Windows 基线的并发下载仍有回退。

前一已验证检查点 `4d1f14d2`：Windows 改为零字节 OVERLAPPED 就绪通知，再直接 recv，避免空闲时预先提交大块载荷缓冲，并让已有数据的快路径只调用 recv。完整回归 1656/0/194、exit 0；生产构建 exit 0，64 条空闲 SS 连接相较前一 OVERLAPPED 版驻留内存降低约 19%。最初 Windows 基线下的并发下载回退仍未解决；下方按版本和基线分别记录。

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
| DNS/测速调度 | 新鲜缓存已绕开传输锁；未命中查询与刷新仍需改进 | 已修复慢查询阻塞缓存命中和 DNS 过代理重入；上游并发、后台刷新、超时探针主动取消及测速中间结果时序仍未完整对齐 |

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

最新 source `b7c2584f`：**1668 通过、0 失败、194 忽略，exit 0**，14 线程、70.38 秒、BelowNormal、0x3FFF 上限，前后源码指纹一致。包括缓存先完成、ECH-only 缓存条件、路由选项去重、低电量窗口和停止队列回归。[完整日志](../core/artifacts/packet-tunnel-audit-2026-10-12/full-native-dns-refresh-v3-14.log)、[身份与结果](../core/artifacts/packet-tunnel-audit-2026-10-12/full-native-dns-refresh-v3-14.json)。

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

## DNS 实际进程验证

所有端点均为本机假服务，使用真实生产 exe 和 SOCKS 请求：

- **慢查询与缓存命中**：`25feb49e` 的缓存请求在另一条 DNS 响应被扣住时超过 500 ms 超时；`49d0fff8` 在同场景约 **4.37 ms** 完成。快域名始终只有最初一次 DNS 查询，慢请求释放后也正常完成，连接全部清理，after exit 0。[修复前](../core/artifacts/packet-tunnel-audit-2026-10-12/dns-cache-block-before/result.json)、[当前修复后](../core/artifacts/packet-tunnel-audit-2026-10-12/dns-cache-block-after-scope/result.json)。
- **DNS 过代理重入**：使用明确命名 hop，DNS 通过本机 SOCKS 节点，最终数据连接走独立直连源站，以隔离 DNS 引导路径。`3d0c713b` 的 IP 节点对照成功，但 localhost 节点在 1 秒超时且没有连接代理；`49d0fff8` 两种节点均成功，localhost 约 **39 ms**，after exit 0。[同一隔离场景的 before](../core/artifacts/packet-tunnel-audit-2026-10-12/dns-proxy-scope-isolated-before/result.json)、[after](../core/artifacts/packet-tunnel-audit-2026-10-12/dns-proxy-scope-isolated-after/result.json)。

原版证据：`lookup:options:queue:block:` `0x1000dfce4` 异步派发；`resolve:options:callbackQueue:block:` `0x1000e0fbc` 先调用缓存完成，再决定是否刷新。当前仅新鲜缓存可以绕开传输互斥；未命中查询、多个上游和初始过期缓存刷新仍同步执行。重入时保留既有系统引导回退，未实现完整异步解析器。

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

`25feb49e` 的五目标结果保留在 [缓冲优化检查点](../core/artifacts/packet-tunnel-audit-2026-10-12/cross-lazy-wire-matrix.json)。当前 `49d0fff8` 也重新完成五个 dev 目标的构建和格式检查，全部 exit 0：[当前五目标身份](../core/artifacts/packet-tunnel-audit-2026-10-12/cross-dns-scope-matrix.json)。这证明当前条件下能编译这些目标，不代表系统集成、实机可运行或性能等价。各目标日志均在审计目录，命令是 Git Bash 的 `core/scripts/cross.sh <target>`，外层统一 BelowNormal、0x3FFF、14 jobs。

Bash Windows release 也构建通过（4m34s，exit 0），导入检查无 libunwind.dll；其独立产物 SHA `49ed8af5...` 已保存，8/8 小规模传输样本和全部保活通过（exit 0），只作功能 smoke，不作性能验收。[产物身份](../core/artifacts/packet-tunnel-audit-2026-10-12/release-bash-static-crt.json)、[smoke](../core/artifacts/packet-tunnel-audit-2026-10-12/bash-native-smoke/summary.json)。随后通过 PowerShell 正常构建，Cargo 命中缓存（0.46s、exit 0），常用输出重新确认为已完整测量的 `3f32b184...`，没有手工替换 Cargo 产物。`.gitattributes` 固定本项目 Shell 脚本 LF；Git checkout filter 验证无 CRLF。

## 性能诊断与下一步

诊断显示 8 并发下平均一次读约 14–15 KiB，大量几字节返回增加读写调用。修正整记录限制/帧预算能消除完整可用批次的强制拆分，但真实载体的碎片仍存在。Python 和 Go 客户端都观察到了回退；两版都改用已有 poll 转发时，大部分 CPU 差距缩小，说明读取/调度方式需要继续分析。

前一检查点以非阻塞 recv + select 模拟阻塞，并每 40 ms 轮询以保证取消。已验证本机普通阻塞 recv 和已挂起的 OVERLAPPED 读取都不能单靠 shutdown 及时唤醒，必须显式取消。OVERLAPPED WSARecv + CancelIoEx 已通过完整回归；独立探针取消约 0.23 ms（错误 995）。同版驱动对比已经完成，下一步仍需减少读取/转发碎片和调度开销；移除轮询本身不等于已经取得整体加速。

原始失败、部分矩阵、v2–v8、两种客户端、trace 和中间 exe 均保留。禁止把“少了一次复制”直接写成整体加速。

## 体积、身份与复现

当前 release（`49d0fff8`）：**11,793,920 B（11.25 MiB）**；SHA-256 `ff38d69c4dd9bf07edd88455cfef5bbd700a4790591205b07c88307989d62dee`。生产构建 exit 0，3 分 40 秒。[构建日志](../core/artifacts/packet-tunnel-audit-2026-10-12/build-dns-scope.log)。[导入检查](../core/artifacts/packet-tunnel-audit-2026-10-12/imports-dns-scope.log) exit 0、未见 libunwind.dll。Wintun 模式仍需要其驱动/DLL。PacketTunnel Mach-O 约 8.57 MiB，架构与系统框架依赖不同，文件大小不能作等价结论。release 保留 unwind，使用 LTO、单 codegen unit 与 strip。

- 起始 HEAD：`34c812719f9e3673e9477179dd2d62af4aeeca40`，保持 `main`；从本检查点开始按用户要求每 5 分钟保存本地 commit，提交不代表验收。
- 当前已通过回归的源指纹：`49d0fff8ae44858503753f9c5ea92feeb97afe6e349cf5a511308bb38527e551`；SS 内存与吞吐数据主要对应 `25feb49ed156382e2ccc3f937c45b47f43f1623b66875d4dd54c102d3fc0e8c4`，所有旧 exe / 原始记录保留。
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
