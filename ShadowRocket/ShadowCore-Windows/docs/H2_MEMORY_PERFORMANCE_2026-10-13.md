# HTTP/2内存与性能续修（2026-10-13）

**已验证的收益是慢客户端内存下降，不是所有协议普遍提速。** 本轮继续检查VMess-h2、VMess-gRPC、VLESS-gRPC；完整22配置初筛仍以之前的b4e78efa版本为基线。

## 慢读内存与恢复

同一64MiB下载，客户端接收缓冲65536字节，暂停应用读取2秒。引擎PID测量；随后恢复并检查完整字节、SHA-256、EOF和连接清理。

| 配置 | 暂停时私有内存 MiB | 进程峰值提交内存 MiB | 恢复后结果 |
|---|---:|---:|---|
| VLESS-gRPC 修补前 | 68.09 | 100.33 | 64MiB完整通过 |
| VLESS-gRPC 修补后 | 5.96 | 6.99 | 64MiB完整通过 |
| VMess-h2 修补后 | 9.25 | 11.14 | 64MiB完整通过 |
| 直连对照 | 3.41 | 4.65 | 64MiB完整通过 |

VLESS-gRPC暂停时私有内存由68.09降至5.96MiB，下降91.2%；清理后约3.73MiB。峰值提交内存是该进程生命周期高水位，不是整机内存。

另测了暂停期间直接关闭客户端：VLESS-gRPC、VMess-h2和直连均成功释放旧连接，并完成新连接的两次PONG。刻意中止的旧下载不记为完整传输通过；验证的是取消、预算归还和后续连接恢复。

## 与原版行为的关系

- `DLWMuxManager muxSession:didReadData:withStreamId:`（0x100520a88）对交给成员的数据增加消费预算。
- `increaseConsumed:`（0x1000bbda4）超过窗口才暂停；`ackWithConsumed:`（0x1000bbe90）归还预算，降到四分之一以下才恢复。
- 构造函数0x1000bb694的窗口分支为旧版128KiB、现代iOS 2MiB、iOS-on-Mac 10MiB；Windows选用现代2MiB预算。
- `HTTP2Session continueRead`（0x1000fe574）在readsPaused时不再提交物理读。成员下一次读取确认先前交付的字节，低水位恢复会主动唤醒驱动；丢弃成员会归还预算并释放队列。
- 该预算与HTTP/2线协议的WINDOW_UPDATE分开。保留发送及定时器活动，暂停时不监听已经可读的物理输入，避免空转。

边界：约束的是解码后的交付积压，可能超出一个当前帧/消息的大小；帧、gRPC消息组装以及出站队列的完整上限还需继续验证。不能把2MiB预算解释为整个进程的内存上限。

## 正常流量复核

同一新程序、每格64MiB、预热1次+计时7次，上/下行及1/8并发；3种H2配置和直连共16格、112个计时样本全部通过，每配置还完成64连接空闲和清理检查。

| 配置 | c1上/下 MiB/s | c8上/下 MiB/s | c8周期/字节 上/下 |
|---|---:|---:|---:|
| vmess-h2 | 68.12 / 94.54 | 130.78 / 57.90 | 29.00 / 55.48 |
| vmess-grpc | 73.01 / 100.76 | 116.80 / 54.14 | 30.44 / 57.24 |
| vless-grpc | 191.18 / 252.36 | 106.58 / 67.79 | 22.46 / 48.25 |
| direct | 490.38 / 557.15 | 1059.79 / 1062.00 | 4.85 / 4.97 |

未证明所有方向统一提速。不同轮次及会话复用分布仍有波动；慢读内存收益与吞吐结论分开。保留的frame_into消除了单帧临时Vec，预留缓冲后128帧编码为零额外分配，但不等于整条H2路径零分配或零复制。

## 被拒绝的优化与保留记录

固定发送批次/偏移量版本虽然通过功能回归，但交错复测的VMess-h2单连接下载约95.80→76.08MiB/s，同期新版直连反而更快。该组合版本被拒绝，原发送批次行为已恢复。随后帧编码单独版本的VMess-h2下载恢复到约96.62MiB/s。不得把被拒绝程序或少复制的单元结果当作实际提速。
强制poll对照在一次本机TCP建连超时后中止，不作为更改默认转发方式的依据。原失败、测试对端在取消时写回竞态及修复前后的日志均保留。

## 构建、验证与后续

当前源码 `6f79b146ec808a9f32eeaf30edbe19cae4676261c942335c53385f1b0dc75ca5`；程序SHA-256 `e357edb2289029d620224249e61a5b7d2c21a14ffcbd9b90e7470c07917f71c6`，11,953,664字节（约11.40MiB）。构建和导入检查exit0，无新增运行时DLL依赖。
定向验证163项通过，含暂停/恢复严格边界、无需新网络包的恢复唤醒、关闭慢成员归还预算与独立sing-box互通。旧22配置矩阵绑定b4e78efa，没有冒充为本版本全量复测；完整release与原版性能对照仍未通过完整验收。
下一步优先检查QUIC吞吐/CPU、更多协议的活跃/长期内存、H2出站背压与大消息组装边界。继续使用固定版本和同口径实测，避免重新铺开文档扫描。

- [慢读修补前](../core/artifacts/packet-tunnel-audit-2026-10-12/h2-slow-reader-before-v1/result.json)
- [慢读修补后](../core/artifacts/packet-tunnel-audit-2026-10-12/h2-slow-reader-after-v1/result.json)
- [取消与新连接恢复](../core/artifacts/packet-tunnel-audit-2026-10-12/h2-slow-reader-abort-after-v1/result.json)
- [正常吞吐与64连接](../core/artifacts/packet-tunnel-audit-2026-10-12/h2-read-budget-throughput-v1/result.json)
- [原版契约和验证](../core/artifacts/packet-tunnel-audit-2026-10-12/h2-read-budget-contract-v1.json)
- [被拒绝的性能实验](../core/artifacts/packet-tunnel-audit-2026-10-12/h2-egress-rejection-v1.json)
- [22配置基线](PROTOCOL_CORE_FIXES_2026-10-13.md)
