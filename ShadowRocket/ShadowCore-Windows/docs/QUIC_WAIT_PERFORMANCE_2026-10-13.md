# QUIC 等待机制与性能验证（2026-10-13）

**高精度等待实验已撤回，未认定为提速。** 生产对照没有证明端到端收益，却增加了每条活跃QUIC连接两个句柄。保留socket在锁外等待期间的生命周期保护，以及可选诊断日志的完整行输出。

撤回后的源码 `7599ef5c008bab1a27b5c17487730046481873a3a534e9c64ba7ee8588d94543` 已通过99项定向验证，生产构建待下一批合并验证。以下 `bb3df1a8` 的105项验证、1毫秒定时结果及生产数据属于被拒绝的实验版本，不是当前默认行为。

后续接收记录回收与TUIC缓存排空修补已合并到 `7d1394f6`：生产构建及依赖检查成功，11,961,856字节，SHA-256 `0bccebd8b80db6b60d38a76b41ea090f406a6edb69e77e41aef836b608533438`，现已替换默认release程序。新批次验证与各协议复测见[协议核心修补记录](PROTOCOL_CORE_FIXES_2026-10-13.md)。

## 原版契约与本机问题

PacketTunnel 的 Hysteria `updateFlushTimer`（0x1001a1810）和 TUIC 同名函数（0x100099d44）读取实际ngtcp2到期时间；短延迟使用零leeway，到期立即驱动。Windows `poll_one` 实际调用select；原先仅测WSAPoll不足以证明这条调用路径。

本机独立select对照：请求1/2/5/10毫秒时，中位数约15.4–15.8毫秒；请求20毫秒时约30.95毫秒。此前生产诊断中TUIC存在明显RTT膨胀，而本地UDP发送阻塞计数为0。具体吞吐归因仍需关闭诊断后的同负载对照。

## 已撤回实现与实验边界

- 正的、短于50毫秒的QUIC等待使用线程内复用的高分辨率等待定时器和零字节MSG_PEEK重叠接收。接收仅观察就绪，不复制或取走有效载荷。
- 每个socket的原子标记只允许一个挂起peek；另一个等待者使用既有select路径。本机实验表明两个挂起peek不会可靠地同时被一个包唤醒。
- 每次返回、取消或异常退出都完成或取消并排空挂起操作，之后才释放栈上的OVERLAPPED。socket租约在会话锁外等待期间保持原句柄存活，端口跳转不能提前关闭并复用它。
- 粗粒度空闲/取消等待保留既有路径，不改变全局定时器分辨率，也不增加后台线程。每个曾使用精确等待的线程持有两个可复用内核句柄，在线程退出时关闭；64连接测量须计入这项成本。
- SC_QUIC_STATS默认关闭；开启时先生成完整JSON行再写出，避免原先流式输出被测试进度文字插入。

## 验证及失败记录

debug构建22.69秒、exit0；格式检查exit0。QUIC22、Hy18、TUIC9、DoQ14、XHTTP3 21、独立sing-box流14、UDP6、单独定时探针1，共105项通过。36条诊断JSON完整可解析。历史QUIC服务端取证超时用例仍排除，不能据此声称全套release测试通过。

新增端口跳转回归最初使用文本回包，失败在不跳转、不调用新等待器时也可复现。独立原生socket对照进一步确认：发送捕获的真实QUIC Initial后，文本/全零回包收不到，原样重放Initial可以收到；发送全零起始包则文本回包正常。宿主网络路径的具体原因未确定，未修改系统设置。回归因此使用捕获的数据包，继续检查完整字节、旧socket存活、不同的新端口、重传目标及最后租约释放。失败日志和原生对照全部保留。

首次并发peek回归失败已通过每socket原子门解决。一次误用`backend::xhttp3::`过滤器匹配0项，运行器返回2；正确的`xhttp3::`随后执行并通过21项。

## 生产验证与取舍

生产构建224.54秒、exit0；11,966,464字节，较诊断前版本增加2,560字节。SHA-256为 `93b1eddf212aa515773840bccf0630e6fce7c7c134edfb444358bf297f96909c`，导入检查exit0，无libunwind.dll依赖。

八个隔离诊断格（Hy2/TUIC、上下行、1/8并发、16MiB、预热加1次计时）全部校验通过，72条批量传输QUIC记录均完整解析。TUIC八并发上传RTT仍从约434毫秒到478毫秒，没有消除膨胀，也没有本地发送阻塞。**定时精度改善不能直接写成协议提速。** 详见[诊断对照](../core/artifacts/packet-tunnel-audit-2026-10-12/quic-highres-diagnostics-comparison-v1.json)。

关闭诊断后的64MiB/7次计时对照已完成，所有纳入对照的格均验证完整字节、摘要、确认、EOF和连接清理。旧版首次TUIC八并发上传在第7个样本遇到本机TCP建连超时；独立对端也记录了连接本机源站超时。失败保留为`quic-highres-before-tuic-v1`，八并发上传采用单独完整复查；单并发上传采用原运行中完整的8个样本，未把整个失败运行计为通过。

| 协议/方向 | 单并发旧版→实验 MiB/s | 八并发旧版→实验 MiB/s |
|---|---:|---:|
| TUIC 上传 | 8.97→8.65 | 11.09→9.92 |
| TUIC 下载 | 11.94→11.48 | 10.24→9.81 |
| Hy2 上传 | 22.45→16.89 | 36.12→34.95 |
| Hy2 下载 | 27.93→26.62 | 26.72→25.51 |

各窗口直连对照也有变化。反向顺序复查Hy2单并发上传得到实验20.11、旧版21.57MiB/s，对应直连392.01、524.78MiB/s；不能把第一组下降全部归因于代码，也不能证明优化收益。每字节CPU周期、所有原始样本及对应直连值见[完整对照](../core/artifacts/packet-tunnel-audit-2026-10-12/quic-highres-performance-comparison-v1.json)。Hy1实验版另通过16MiB/3次计时的四格及64连接检查，无提速结论。

64连接期间，TUIC新增句柄从576增至704，Hy2同样增加128个；结束后句柄和线程回到原有水平。Hy2活跃私有内存40.26→39.84MiB，不能据此认定内存改善。TUIC旧版空闲测量前仅运行下载，实验版此前还运行上传，故不能混比两者清理后的堆驻留。该项成本与缺乏吞吐收益共同构成撤回理由。

原生Python/Winsock报文形状对照不经过ShadowCore：相同1208字节、完整序号/内容确认，重复QUIC Initial在窗口1/32下为2.07/5.71MiB/s；仅清除首字节QUIC标记后为9.74/28.15MiB/s。本机路径对报文形状敏感，具体原因未确定。这是合成Initial流量，不能冒充真实QUIC应用数据吞吐或原版对照。原始结果为`quic-udp-shape-throughput-v1.json`与`quic-udp-shape-throughput-opaque-v2.json`。

before为已归档 `candidate-quic-stats-v1.exe`（源码e2fc1274，SHA-256 `8966ae070828e7e0c82b4a6eeaf562d33f5f1c1ec869ad5b3352d94f914be60a`）。被拒绝的程序`candidate-quic-highres-v1.exe`、源文件快照`windows_wait-rejected-bb3df1a8.rs`、所有失败和成功日志均保留。后续若重新处理精确定时，应先解决就绪事件的共有所有权或异步I/O成本，不能直接安装独立WSAEventSelect覆盖DeviceWait的注册。

这项共用修补涉及Hy1/Hy2、TUIC/Juicity、QUIC承载及相关DNS/HTTP3路径，不能由共用代码推定所有模式已验证。全协议22配置基线和未测注册项仍以[协议核心修补记录](PROTOCOL_CORE_FIXES_2026-10-13.md)为准。

证据目录：[定向验证](../core/artifacts/packet-tunnel-audit-2026-10-12/quic-highres-validation-v7.json)、[select原生对照](../core/artifacts/packet-tunnel-audit-2026-10-12/quic-retarget-select-control-v1.json)、[回包形状对照](../core/artifacts/packet-tunnel-audit-2026-10-12/quic-initial-return-control-v2.json)。
