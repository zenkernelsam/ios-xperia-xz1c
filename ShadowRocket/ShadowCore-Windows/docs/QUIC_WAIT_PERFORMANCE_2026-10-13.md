# QUIC 等待机制与性能验证（2026-10-13）

当前源码 `bb3df1a8bd338a169bc5e5f62af116af0ecac9f83d4c1763677e2690e187b5fa` 已通过105项定向验证。1毫秒等待的实测中位数由15.43毫秒降到1.20毫秒。**生产吞吐、资源回退和原版性能等效性尚待验证。**

## 原版契约与本机问题

PacketTunnel 的 Hysteria `updateFlushTimer`（0x1001a1810）和 TUIC 同名函数（0x100099d44）读取实际ngtcp2到期时间；短延迟使用零leeway，到期立即驱动。Windows `poll_one` 实际调用select；原先仅测WSAPoll不足以证明这条调用路径。

本机独立select对照：请求1/2/5/10毫秒时，中位数约15.4–15.8毫秒；请求20毫秒时约30.95毫秒。此前生产诊断中TUIC存在明显RTT膨胀，而本地UDP发送阻塞计数为0。具体吞吐归因仍需关闭诊断后的同负载对照。

## 实现与边界

- 正的、短于50毫秒的QUIC等待使用线程内复用的高分辨率等待定时器和零字节MSG_PEEK重叠接收。接收仅观察就绪，不复制或取走有效载荷。
- 每个socket的原子标记只允许一个挂起peek；另一个等待者使用既有select路径。本机实验表明两个挂起peek不会可靠地同时被一个包唤醒。
- 每次返回、取消或异常退出都完成或取消并排空挂起操作，之后才释放栈上的OVERLAPPED。socket租约在会话锁外等待期间保持原句柄存活，端口跳转不能提前关闭并复用它。
- 粗粒度空闲/取消等待保留既有路径，不改变全局定时器分辨率，也不增加后台线程。每个曾使用精确等待的线程持有两个可复用内核句柄，在线程退出时关闭；64连接测量须计入这项成本。
- SC_QUIC_STATS默认关闭；开启时先生成完整JSON行再写出，避免原先流式输出被测试进度文字插入。

## 验证及失败记录

debug构建22.69秒、exit0；格式检查exit0。QUIC22、Hy18、TUIC9、DoQ14、XHTTP3 21、独立sing-box流14、UDP6、单独定时探针1，共105项通过。36条诊断JSON完整可解析。历史QUIC服务端取证超时用例仍排除，不能据此声称全套release测试通过。

新增端口跳转回归最初使用文本回包，失败在不跳转、不调用新等待器时也可复现。独立原生socket对照进一步确认：发送捕获的真实QUIC Initial后，文本/全零回包收不到，原样重放Initial可以收到；发送全零起始包则文本回包正常。宿主网络路径的具体原因未确定，未修改系统设置。回归因此使用捕获的数据包，继续检查完整字节、旧socket存活、不同的新端口、重传目标及最后租约释放。失败日志和原生对照全部保留。

首次并发peek回归失败已通过每socket原子门解决。一次误用`backend::xhttp3::`过滤器匹配0项，运行器返回2；正确的`xhttp3::`随后执行并通过21项。

## 生产验证进度

生产构建224.54秒、exit0；11,966,464字节，较诊断前版本增加2,560字节。SHA-256为 `93b1eddf212aa515773840bccf0630e6fce7c7c134edfb444358bf297f96909c`，导入检查exit0，无libunwind.dll依赖。

八个隔离诊断格（Hy2/TUIC、上下行、1/8并发、16MiB、预热加1次计时）全部校验通过，72条批量传输QUIC记录均完整解析。TUIC八并发上传RTT仍从约434毫秒到478毫秒，没有消除膨胀，也没有本地发送阻塞。**定时精度改善不能直接写成协议提速。** 详见[诊断对照](../core/artifacts/packet-tunnel-audit-2026-10-12/quic-highres-diagnostics-comparison-v1.json)。

关闭诊断后的64MiB/7次计时对照正在执行。旧版基线的首次TUIC八并发上传在第7个样本遇到本机TCP建连超时；独立对端也记录了连接本机源站超时。失败保留为`quic-highres-before-tuic-v1`，不算作新候选回退。单独复查旧版失败格及下载、64连接空闲已完成，候选结果待汇总。

以已归档的 `candidate-quic-stats-v1.exe`（源码e2fc1274，SHA-256 `8966ae070828e7e0c82b4a6eeaf562d33f5f1c1ec869ad5b3352d94f914be60a`）为before。先对Hy2/TUIC上下载、1/8并发分别检查RTT、丢包与流控统计，再关闭诊断执行吞吐、CPU、内存和64连接清理对照。只保留有稳定性及资源证据支持的优化。

这项共用修补涉及Hy1/Hy2、TUIC/Juicity、QUIC承载及相关DNS/HTTP3路径，不能由共用代码推定所有模式已验证。全协议22配置基线和未测注册项仍以[协议核心修补记录](PROTOCOL_CORE_FIXES_2026-10-13.md)为准。

证据目录：[定向验证](../core/artifacts/packet-tunnel-audit-2026-10-12/quic-highres-validation-v7.json)、[select原生对照](../core/artifacts/packet-tunnel-audit-2026-10-12/quic-retarget-select-control-v1.json)、[回包形状对照](../core/artifacts/packet-tunnel-audit-2026-10-12/quic-initial-return-control-v2.json)。
