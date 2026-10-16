# 数据报接收队列：资源边界修复

用户已确认不再要求原版实机对照或性能跑分。本轮按 PacketTunnel 反汇编、协议语义和
Windows 源码判断，运行必要的稳定性回归，不以缺少原版设备阻塞交付。
这改变了验收依据，不把未测的吞吐、CPU 或整机内存宣称为已测等价。

## 两层队列问题与修复

`Quic::pump` 原来在 `DatagramReceived` 时清空 Quinn 的有界接收队列，把 `Bytes`
移入自己的无界 `VecDeque`。上层只推进流、暂不读取数据报时，重复 pump 会不断累积。
已删除这个中转队列；`recv_datagram` 直接从 Quinn 取走所有权。现有容量配置和线协议
参数保持不变，不增加锁、线程或载荷复制。过载时按 Quinn 的既有规则丢弃旧的不可靠数据报。

真实 QUIC 回环回归使用 2 KiB 接收预算，逐次确认数据报已到达但延迟应用读取：

- 修复前按载荷长度及条目计账：32 个 512 字节包保留 17,408 字节，128 个空包保留 4,096 字节，两个断言均失败；这不是进程堆内存测量。
- 修复后均遵守预算，幸存包的内容和次序正确；清空后继续接收正常。
- 原始失败：`quic-datagram-budget-red2.json/.log`；修复后：`quic-datagram-budget-fixed1.json`。
  初次测试编译使用了不适用的 `Arc::make_mut`，编译 exit 101；修正夹具后才获得上述红绿结果，原日志保留。

继续检查消费者发现 TUIC、Hysteria1/2 和 MASQUE H2/H3 还会把解析后的包放入独立无界队列。
这些队列现共用 `backend/datagram_queue.rs`：

- 每队列最多 **64 包、1 MiB 载荷分配容量**；按 `Vec::capacity()` 计账，空包受条目数限制。
- 入队前释放最旧包直至足够，保留幸存包 FIFO；单个超限分配被丢弃，不清空健康队列。
- 出队立即退还容量；移动原有 `Vec`，不为限制容量而复制/缩容，不引入同步锁。
- 这是 Windows 同步消费者的资源策略，并非从原版推断出的精确常量。
  限额之外还有最多 64 个队列槽、当前消费包、重组状态及传输层缓冲，不能把 1 MiB 当成全进程上限。

测试覆盖空包、稀疏大容量 Vec、最旧包淘汰、所有权指针不变、清空后恢复、
TUIC 重组后的积压，以及 Hysteria1/2 乱序分片重组后的积压。

## 身份与记录

当前源码指纹：`0471f0e763a31af5b74c3ac9eca3ad0cff50a2b25da2bb3567b51c86e0d339c2`。
当前测试程序 SHA：`8bf45d306fb8db557a4d82955404c78b28dd7d7c16051e13a5246b05e40c5952`。
原始证据目录：`core/artifacts/packet-tunnel-audit-2026-10-12/`；本轮最终文件前缀 `datagram-queues-final2`。
测试按源码指纹和实际 Cargo 测试程序 SHA 绑定；构建串行、BelowNormal、affinity 0x3FFF、jobs 14，
普通定向回归用 1 或 4 个测试线程，MASQUE 夹具并发上限 14。没有执行性能初筛或 A/B 跑分；MASQUE 的 `masque_h3_perf` 明确排除。

## 验证结果

- 当前源码的八组定向回归 **274 通过、0 失败**，均 exit 0、源码稳定。
  分组为 QUIC 21、队列 3、Hysteria 19、TUIC 34、MASQUE 21、DoQ 41、XHTTP3 91、HTTP3 44。
  默认分组另有 30 项忽略；不把忽略项算作通过。未重跑此前耗时 746 秒的 QUIC flight 测试。
- 另行执行 **10 项独立对端检查，全部通过**：sing-box 的 Hysteria1/2 UDP 两项，
  TUIC 原生数据报分片/流式/冷启动三项，以及 quic-go/gVisor MASQUE TCP、UDP、DNS、错误 pin、不可达端点五项。
  MASQUE 性能测试明确跳过，对端进程和日志线程均已结束。
- 一次写错的 TUIC 测试筛选器执行了 0 项，被运行器拒绝；随后按真实用例名执行上述三项，不把空运行当通过。
- 首次 release 构建因 `is_empty` 误标为仅测试可用而 exit 101。已去掉该条件，保留方法实现，
  并在最新源码上重新执行以上验证；失败日志 `build-release-datagram-receive-bounds-v1.log` 保留。

## 发布构建与本地证据

最终 release `datagram-receive-bounds-v2` 构建及导入检查均 exit 0，耗时 225.54 秒，
程序 12,219,392 字节（11.65 MiB），无 libunwind DLL；SHA-256
`5e5f53e07cb585a755c69d75a237c8cf1bd630744f3794dace6b1dd663f5d987`。源码保持稳定，归档程序为
`core/artifacts/packet-tunnel-audit-2026-10-12/candidate-datagram-receive-bounds-v2.exe`。
这确认生产配置可编译；上述回归运行于绑定的 debug 测试程序，不冒充 release 运行测试。

[汇总证据](../core/artifacts/packet-tunnel-audit-2026-10-12/datagram-receive-bounds-v2-assessment.json)
包含源码、测试和发布程序身份、原始证据 SHA、失败记录及用户确认的验收范围。
原始日志及 exe 保留于本机忽略目录，Git 检查点只保存源码和报告。
所有本轮拥有的构建、测试及对端进程均已结束。

## 源码判断的边界

本轮减少了一层队列，并补上完整包队列的明确内存上限，资源收益有直接代码依据。
Windows 监听器仍逐连接创建处理线程，可共享的双向 relay 再增加一个线程；512 活跃流门槛不是低线程数保证。
原版 `DLWProxyStream initWithDelegate:queue:local:features:`（0x100191790）把调用方队列交给本地和远端 socket，
并非逐连接专用线程。这个架构差距保持明确，但不为追求未经测量的速度贸然启用尚有完成回调问题的 Unix relay pool。
既有偶发超时、真实环境覆盖和长尾功能不因本次队列修复自动视为已解决。
