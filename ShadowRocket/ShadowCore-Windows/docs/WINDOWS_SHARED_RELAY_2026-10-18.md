# Windows 共享转发工作线程：WIP 验证记录

本轮把已建立、支持非阻塞操作的转发连接移交固定工作线程，解决持续连接数与转发线程数同步增长的问题。
当前仍在验证关闭结果的分类，尚未把本轮标记为发布完成。用户已取消性能跑分；这里只做代码审查和正确性验证。

## 关闭分类进展（源码 e9b5ef79）

最新源码指纹 `e9b5ef79ed237362070ea5dc3c85a9a88719683ae925b33ebd49419f9cb38c20`；测试程序 SHA
`691ba4fac381d02f8bd11cc10828d2fee84733c55cd770a326af49cfb0a2bf48`；debug 程序 SHA
`ce993f8eda69c40bc3dc8975ecbd14f4170070c5c6977419d833ec814c09ddb5`。

- 原版 `closeRemoteSocket:withError:`（0x10011e92c）先确认关闭对象属于远端链，再决定策略反馈。
  现在保留错误端点和操作类别，本地客户端取消及驱动错误不再冒充远端节点故障。
- QUIC 接收终止记录区分 clean FIN 与 RESET，不另建第二张历史表。STOP_SENDING(0) 只终止发送方向，
  继续消费对端响应/FIN，后续 RESET 仍报错；非零停止保持错误。完整回复后的无错误关闭可幂等完成。
- 原始真实 QUIC 回归失败；修复后覆盖提前停止、完整回复、RESET 和非零错误，且验证发送方向关闭不会丢弃后续响应。
- 当前 QUIC 22、IO 22、共享池 10、入站 86，共 **140 项通过**。下方 2056 项全套结果属于先前 c1557ac3，不能移算到本版。
- `relay-windows-debug-correctness-v3` 的 22 配置收发/EOF/清理全部通过，QUIC 的正常停止误报已消除。
  仍如实记录少量远端 Winsock abort，以及 H2 的取消/关闭信息，不直接忽略这些错误。
- 下一项是 H2 半关闭：当前 `receive_data(END_STREAM)` 走 `close_stream` 并取消本地待发送内容，
  需要核对“远端发送结束”和“整个 stream context 关闭”的区别。H2 修复与最终发布验证仍未完成。

新证据包括 `native-relay-close-policy-v1.json`、`relay-quic-finish-red1`、`relay-quic-finish-fixed2`、
`relay-close-fixed2-*` 和 `relay-windows-debug-correctness-v3/result.json`。以下保留前一阶段记录。

## 原版依据与结构变化

PacketTunnel SHA `973b3142b0e859296f6f3873cbc911a88883999cf5f830cf5a0105855a67c176` 仍与保存的证据一致。
`DLWProxyStream initWithDelegate:queue:local:features:`（0x100191790）把同一调用方队列交给本地及远端链 socket；
`DLWTcpStream` 使用 `lwip.global.queue`。见已有 `tcp-shared-queue-ida.json`、`windows-relay-next-contract.json`。
该证据支持共享调度的方向，不代表 Windows 的四线程 WSAPoll 与 libdispatch/lwIP 实现逐项相同。

- Windows 现在可使用默认最多四个共享工作线程；队列加活跃连接合计最多 512 个。
- 每工作线程只有一个可复用 32 KiB scratch。原 Relay 内联大小为 32,896 字节；新状态通过小于 512 字节的结构断言，暂存只在背压时按需保留。
- 提交队列锁不覆盖网络 IO 或完成回调。工作标记先于唤醒发布；已发布批次合并唤醒，修复先唤醒后标记可能丢失任务通知的竞态。
- 使用可关闭的 TCP 唤醒对，关闭池时先通知所有工作线程，再回收线程；队列内和正在运行的任务都会完成或取消一次。
- 读前缀等内存中已有的数据继续调度，不依赖下一次 socket 事件；旧 Stream 内部维护保留最多一秒的服务间隔，与原专用 poll loop 的上限一致。
- 致命读写/flush 错误保留为真实结果并取消两端。连接表的 MarkDone 和策略反馈随实际完成回调执行，而非提交成功后立即执行。
- Stream 必须明确支持非阻塞；模式切换失败时返回两端所有权并恢复旧转发路径。SSH 会话本来就始终非阻塞，现显式声明该能力。

握手仍使用临时连接线程，带规则重写的 HTTP forward 流水线及不能非阻塞的流仍保留既有路径。
这不是全内核无逐连接线程的声明。`SHADOWCORE_RELAY_POOL=0` 可保留旧选择，`SC_RELAY_POLL` 显式选择专用 poll loop。

## 已有结果

原始错误传播和内联缓冲两项回归均失败，修复后通过；增加了完成时刻、双向 FIN、64 活跃连接取消/join、
回调再次提交、预读数据、维护服务、512 额度、先发布再唤醒及模式失败保留所有权等验证。

当前源码 `c1557ac3944fb9bc854319ca6ab78e7155a8d8ec97568b5ae948895ec8e77a95`：

- 测试程序 SHA `61a719502256ffb6352c66b60d246afa52a412c269163cdeb4368e65ae30b179`。
- `relay-windows-fixed5-suite.json`：4 个测试线程下 **2056 通过、0 失败、202 忽略、1 项过滤**。
  被过滤的 QUIC flight 测试是之前的慢诊断，不算本版执行结果。
- debug 程序 SHA `9718584dbe393b11bdd6e047a3f56b5b3eafc3b43abb6afbc8934e3c0145a418`；build exit 0。
- `relay-windows-debug-correctness-v1/result.json`：22/22 配置完成。每配置 8 条保持连接验证两轮 PONG，
  8 条上传和 8 条下载各校验 128 KiB、摘要及 EOF，随后确认应用 TCP 清理和四对工作线程唤醒 socket。
  没有采集吞吐、CPU 或内存跑分。Snell3 使用项目 Go 夹具，其余代理使用独立 sing-box，direct 为对照。

## 必须保留的失败与未决项

- fixed3 的 14 线程全套：2044/10/202，包含入站超时；定位到先发唤醒后发布工作标记的确定竞态并修复。
- fixed4 的 14 线程全套：2047/9/202。七项模拟流需要按新契约显式声明非阻塞能力，原读写及断言保留。
  其余两项 XHTTP3 超时在同程序单独复测时通过，原因仍未定。后来的 4 线程通过不改写这些原始失败。
- debug 22 配置虽然载荷/EOF/清理通过，关闭诊断仍有 QUIC `STOP_SENDING(0)`、少量本地关闭错误及 H2 取消信息。
  **下一步核对正常关闭与真实故障的分类，不能把正常完成误报为代理故障或直接忽略所有关闭错误。**
- 尚未构建/验证本轮 release。原版运行时性能等价、真实 WAN/TUN 以及未展开的平台/功能范围不因此宣称完成。

所有原始证据在 `core/artifacts/packet-tunnel-audit-2026-10-12/`；忽略目录中的日志/程序仅保存在本机。
构建串行，BelowNormal、affinity 0x3FFF、Cargo jobs ≤14。没有恢复性能基准或原版设备等待。
