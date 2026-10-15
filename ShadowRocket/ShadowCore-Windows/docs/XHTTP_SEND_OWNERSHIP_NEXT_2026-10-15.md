# XHTTP 发送所有权：已发现问题与下一步

本文件是未完成工作的交接，不代表已经实现。

当前源码 `4325142fe1a93e494d1be6a2ae760db00f27a15db867503e7083e1d917b4acba` 通过 701 项检查、30 次运行；见 `h2-receive-validation-v10.json`。开发构建 `build-debug-xhttp-open-order-v1.json` 的 SHA 为 `fc33a2b19430e878cde83dc9992136dd06007a75aea0ef20f15b5fa05d5e3d66`。最新已构建的发布版仍是较早的 `h2-receive-v3`，不能当作当前源码。

## 已证实的积压问题

实验 `core/artifacts/packet-tunnel-audit-2026-10-12/xhttp2-send-backlog-debug-v1/result.json` 使用独立 hyper-h2 对端。先在已建立的 VLESS/XHTTP2 stream-one 流上完成 PONG，再将上传窗口设为零，收到 SETTINGS ACK 后保持三秒。

- 对端在停发阶段收到的应用数据为 0。
- 客户端仍发送完全部 67,108,864 字节，说明应用层没有得到有效背压。
- 进程私有内存峰值 71,704,576 字节，相对已建立连接的起点增长 67,502,080 字节。
- 恢复窗口后全部 64 MiB、SHA、响应 EOF、请求 END 和清理完成。该实验的状态是 `missing_backpressure`，不能因为完整性正确而写成低内存通过。

运行工具是 `.tools/probe_xhttp_send_backlog.py --output <fresh> --identity <identified-build.json>`。它把完整性与背压分别记录；可以先用 debug 构建定位，最终仍须使用发布版复验。

## 建议的实施边界

1. 在复制或排队之前，为每次接受的应用写入保留字节额度，覆盖握手前 `pending`、待开放请求、DATA 队列和已序列化但未完成的输出。可沿用已验证 H2 mux 的 Windows 策略作为起点：每成员 256 KiB、每物理会话 2 MiB、每次至多 32 KiB，并核对 XHTTP 头部及分片开销。不得用请求数量限制冒充字节上限。
2. 一次应用写入可能对应多个 packet-up POST，也可能把数据放入头部/cookie。完成标记必须覆盖所有片段；所有相关字节经载体真实 flush 后才解除额度。取消未发送内容与保留已序列化前缀要区分，不能漏记后者。
3. 阻塞写等待容量，非阻塞写正确返回 WouldBlock 并提供真实的可写唤醒。读取通知与写入通知分开；复制写句柄不能互相消耗唤醒。优先复用现有状态 mutex，注意 member、session、socket、entry 锁的顺序。
4. flush 等待调用开始时的提交序号，后续复制句柄写入不能延长先前屏障。检查 `shutdown_write` 与整个 member 的销毁语义；不能用原版完整关闭 API 直接冒充所有模式的 TCP 半关闭能力。
5. 保持本轮已经验证的请求并发限制、双方 END 计数、分离连接的 stream ID 作用域、零起始序号、就绪发送 FIFO、握手前缓冲重放顺序和 H3 确认队列门槛。

上述设计需按当前源码进一步细化。它没有授权提高内存限额、删减协议模式、丢弃尚未完成的数据或降低测试负载来获得通过。

## 接手时的事实

- 所有本轮拥有的构建和实验均已终止，无任务需要恢复。
- 独立 Xray 的 XHTTP2 packet-up 已通过 debug 上下行及八并发；HTTP/3 packet-up 已通过 debug 单连接上下行和修复后的八并发上行。debug 吞吐不作为发布性能结论。
- H3 原先因随机发送顺序使 Xray 报 `packet queue is too large`；现已按流创建顺序交付发送缓冲，pump 尊重 65 项确认门槛，阻塞重试保留原缓冲。随后修复了先公布 opened 再重放旧数据的竞态，HTTP/2 和 HTTP/3 均适用。
- 部分早期生产比较的 CPU 掩码不同，另有同为 0xFFF 的性能核诊断；详见 `h2-receive-observation-limits-v1.json`。默认新测量明确固定自有进程为 0x3FFF，并记录引擎采样前后及客户端掩码。
- 原版运行时等价、完整协议状态、全部注册模式、长时间/丢包/重排/256 流和历史 TLS/WS/AnyTLS 短流问题、TUIC 异常仍未验收。历史完整 release 结果仍为 1697 通过 / 1 失败 / 194 忽略。
- 仅 Windows 根目录、现有 main、本地明确路径 WIP 提交；无远端同步。PacketTunnel、analysis、Mac/Legacy 只读。编译维持 BelowNormal、亲和性不超过 0x3FFF、至多 14 jobs，构建/测试/跑分串行。
