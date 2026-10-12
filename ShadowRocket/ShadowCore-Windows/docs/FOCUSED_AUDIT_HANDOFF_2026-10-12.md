# 聚焦审核与后续交接

本轮按用户最新要求收口：优先检查协议稳定性、性能、低内存、少锁、少复制；其他功能和平台工作交给后续 AI。此文是交接入口，不需要重新阅读全部历史状态或遍历两万份反编译文件。

**结论：已有较广的协议覆盖和可运行的 Windows 内核，但尚不能称为 PacketTunnel 的完整克隆，更没有证明与原版性能持平。** 初始79份项目文档已读完。原版行为来源是 PacketTunnel/IDA 与规范，不是 Mac Rust 项目。

最终源码、产物哈希、验证结果与未通过项统一记录在 [本轮收尾索引](../core/artifacts/packet-tunnel-audit-2026-10-12/closeout.json)。历史测量及详细证据见 [完整审计报告](PACKETTUNNEL_PARITY_AUDIT_2026-10-12.md)。

## 本轮有证据支持的改进

| 范围 | 改动与实测 | 结论边界 |
|---|---|---|
| SS 转发 | 修复短响应等待填满缓冲、记录与 EOF 顺序；长度认证用栈缓冲，延后密文搬移，原生接收直接填充空闲容量。32记录/128KiB稳定回归为零分配、零密文尾部压缩 | 不等于整条路径零复制；c8吞吐问题仍见后续项 |
| Windows 等待 | 已使用可取消的 OVERLAPPED 接收，取消后收齐 I/O；本轮补充 Wintun/socket 合并等待后的事件回填 | 普通 SOCKS/SS 空闲数据不能替代真实 TUN 高并发测量 |
| DNS | 缓存短锁读取、后台刷新；UDP/TCP 同批并发发送，AAAA先发，统一查询时钟与备用池；普通DNS按有效代理策略走后端datagram通道 | 不同未缓存查询仍争用核心锁，首次代理握手仍同步 |
| SOCKS UDP 生命周期 | 复用收发缓冲，数据事件不额外读取控制流；控制EOF传播到DNS、入站与TUN入口，后续查询重建关联 | DNS池空闲时仍主要在下次复用前检查；完整共享调度未完成 |
| 复制与内存 | 入站UDP借用原载荷，复用回复与等待数组；代理路径用Arc共享 | 已验证的稳定大小收发/事件注册为零分配，不能推成高并发整体性能等价 |

生产行为版 `8552d054` / exe SHA `8799df4f…` 已独立验证：DNS代理七种策略场景通过；控制关闭后不重放旧查询，后续约8ms使用新关联；入站UDP下一包约4ms返回。相关3秒空闲窗口CPU时间与周期增量均0，私有内存约3.4MiB。均为本机受控场景，短样本不作吞吐排名。

## 必须保留的验证事实

- 最近一次完整 release（`60964550`）：**1697通过、1失败、194忽略，exit101**。失败是测试在对端完成第三个查询记录前读取计数。现在改为先等待对端完成，仍断言恰好3个查询；完整release是否重跑以收尾索引为准，不能用定向通过改写原失败。
- 前一完整 release（`8552d054`）是1696/2/194：DoT夹具的200ms握手窗口、CONNECT夹具错过10ms嗅探窗口。已只修正夹具设置；原日志和同exe隔离结果保留。
- 新增等待器回归覆盖初次探测后的数据、FIN，以及设备和socket同时就绪。初版“同时就绪”夹具把send返回误当成对端可读，已改为真实就绪屏障；相应失败和一次测试类型错误日志保留。
- 中间 `6a222c6e` 自动重放代理DNS的做法已撤回。原版 `upgradeRelay` 只准备一个等待中的替代关联，下一次新写入才连接。旧版失效关联复用与中间版多发旧请求，都被独立反例识别。
- 194个忽略项、非Windows实机运行和原版Apple性能对比不在“通过”范围。当前CPU/内存数据均有版本和进程口径，不把构建成功当实机通过。

## 后续优先处理的核心项

1. **SS c8吞吐回退。** 这是相对最初Windows exe的回退，不是PacketTunnel对照。复用 `.tools/bench_packet_tunnel_audit.py`，同对端、同driver、上传/下载、c1/c8、预热及7轮，记录engine PID的CPU/GiB、周期、内存、完整字节与EOF。新脚本校验生产exe哈希和源码身份，默认读取 `release-current.json`；禁止套用陈旧身份文件。
2. **冷DNS并发与代理握手。** `SharedResolver` 的未缓存查询仍经核心Mutex；把查询状态、socket所有权、超时和取消统一到事件调度。保持缓存共享，不复制完整配置/结果表，不按请求增加线程。保留现有发送顺序、无代理重放和备用池时钟契约。
3. **Windows共享转发线程。** 当前仍随连接数增线程。启用现有 `RelayPool` 前，必须修复 `MarkDone` 提前完成和异步错误反馈的所有权；还要处理Unix专用唤醒、退出与join。不要仅去掉cfg就启用。见 [调度器具体证据和前置条件](../core/artifacts/packet-tunnel-audit-2026-10-12/windows-relay-next-contract.json)。
4. **转发暂存复制。** `io_util::step` 当前每次读取先复制进 `Half.pending`。可尝试目的端能直接接收时直接写，仅保留背压尾部；共享worker可共用scratch。必须保留短写、顺序、半关闭、认证失败和取消回归，并用相同driver做A/B。
5. **代理与DNS池动态生命周期。** 原版UUID按地址生成；主、direct、fallback集合会复用已存在的socket。不要凭直觉增加“每路由一份池”。健康组切换、配置generation/sentinel、TLS/QUIC/DNSCrypt混合计划的异步化仍待处理。

## 移交的其他范围

TLS指纹与REALITY/ECH完整握手、Tailscale控制/数据面、HTTPS MITM与每流JavaScript、OpenConnect DTLS、provider控制操作，以及Linux/Android/HarmonyOS/macOS实机集成。只保留准确缺口，不在本轮继续展开。

## 下一位 AI 的最短入口

先读此文与收尾索引，再按用户指定的一项工作查局部代码和契约。关键证据在 `core/artifacts/packet-tunnel-audit-2026-10-12/`：

- `dns-udp-control-contract.json`、`udp-control-lazy-replacement-ida.json`：关闭、惰性重建、禁止旧查询重放。
- `dns-udp-proxy-contract.json`、`dns-retry-clock-contract.json`、`dns-async-contract.json`：代理策略、池身份、查询时钟及并发。
- `tcp-shared-queue-ida.json`、`windows-relay-next-contract.json`：原版共享队列及当前调度/复制问题。
- `full-udp-control-v2-14.json`、`full-udp-control-v3-14.json`、`final-focus-*.json`：真实失败与定向验证，禁止合并成虚构的全绿结果。

仅写 `ShadowCore-Windows`；`main` 本地小提交，不push，不动其他项目、PacketTunnel或IDA数据库。构建/测试保持BelowNormal、affinity不超过0x3FFF、Cargo jobs不超过14，跑分期间不并行构建。批量完成一个有界改动后再做一次相应验证，避免每个文档或测试夹具改动都触发多轮全量重编译。定时任务现仅保存本地Git检查点，不再自动续审。
