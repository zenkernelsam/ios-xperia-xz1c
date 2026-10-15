# H2 接收流控与分段解析

当前为 WIP。源码 `4325142fe1a93e494d1be6a2ae760db00f27a15db867503e7083e1d917b4acba` 通过 701 项检查、30 次运行（v10）。XHTTP2/H3 的独立大流量互通已有开发构建证据，但停发实验确认应用发送积压仍无有效字节上限。下一步见 [发送所有权交接](XHTTP_SEND_OWNERSHIP_NEXT_2026-10-15.md)。整体复刻与性能目标未完成。

## HTTP/3 发送顺序与握手切换

Xray HTTP/3 日志 `xhttp3-packet-up-peer-diagnostic-v1/peer.log` 报出 `packet queue is too large`。原版 `0x1001c8d70` 使用单个 currentWrite，`0x1001c8b24` 在确认队列达到 65 项时暂停写源。Windows pump 原先仍继续处理已排队写入，且 send_bufs 的 HashMap 遍历打乱了提交顺序。现改为按流创建顺序提交，尊重 pump 确认门槛，重试流限制时保留原缓冲而不复制；配置读取也避免每次写入整份克隆。`h2-receive-sendq-red.json` 为 0/2/exit101，修复后回归通过。

八并发又暴露出握手切换竞态：opened 在旧 pending 重放前公布，新数据可越过请求前缀，源站因此解析出异常长度。HTTP/2 与 HTTP/3 现在持续重放待发送批次，只有在同一 member 锁下确认队列为空后才公布 opened。重放期间不持有 member 锁跨越序列化或 socket 回调。`h2-receive-open-red.json` 为 0/2/exit101，v10 中的可控交错用例与独立 HTTP/3 八并发均通过。

开发构建实验保留于 `xhttp2-request-slots-debug-v1`、`xhttp2-request-slots-debug-D-v1`、`xhttp2-request-slots-debug-U-c8-v1`、`xhttp3-send-order-debug-U-c1-v1`、`xhttp3-send-order-debug-D-c1-v1`、`xhttp3-open-order-debug-U-c8-v1`。所有结果均包含完整性及 EOF，开发构建时序不冒充发布版性能。

停发窗口的新实验 `xhttp2-send-backlog-debug-v1` 虽完整交付 64 MiB/SHA/EOF，却仍接受全部 64 MiB，私有内存增长约 64.4 MiB。因此发送字节额度、真实完成和非阻塞写就绪仍是当前未完成的首要事项。最新发布程序仍对应较早的 e897d269，不包含随后全部修补。

## 请求并发、关闭与发送队列

`release-h2-receive-v3.json`（e897d269，SHA `47535f4a697931cfdcc4dcba8fa1339471fa269396e631ae7d826158497b078e`，12,042,240 字节，424.74 秒构建/依赖检查 exit0）打通了 Xray packet-up 的 PONG/EOF 预检，但 16 MiB 上传仍超时。

诊断 `xhttp2-packet-up-bulk-diagnostic-v1/peer.log` 显示 Xray 宣告 MAX_CONCURRENT_STREAMS=250，帧日志重建的未关闭请求峰值达到 253，并出现 PROTOCOL_ERROR 流复位；复位任务留在发送队列还会阻塞后续数据。`concurrent-streams.json` 保留统计及日志时序的限制。

现在 HEADERS 先排队，只有对端并发额度允许才发送。跟踪每个请求的本地/远端 END，半关闭请求继续占名额；新 HEADERS 的发送顺序位于完成本地 END 之后。发送器选择最早可写的任务，避免待开放请求或单个关窗流挡住已开放流，并保留每个流的 FIFO。关闭/复位释放相关任务；非零复位向读取/写入方报告错误。GOAWAY 拒绝未处理请求，取消尚未上线的请求不发送非法 RST，31 位 stream ID 耗尽后不重用旧编号。

`h2-receive-slots-red.json` 为 0 通过 / 7 失败。v7 两项旧夹具分别把“已序列化”误当作“丢弃”、以及漏设已完成上传的本地 END；修正夹具并增加 GOAWAY、RST、取消及同流 FIFO 回归后，v8 为 697 通过（XHTTP2 42 项）。下一步先用可识别的 debug 构建重跑同一 Xray 16 MiB 负载，再做发布版性能验证。排队应用字节的总上界、完整 flush/半关闭等更广泛接口契约仍需验证；本节不宣称全链路内存已受限。

## 下载 EOF 与 entry 清理

序号修复后的 ea5d1513 发布版（`release-h2-receive-v2.json`，SHA `bcdfc9312621b88a6e4e3c01e2b5672a6a50f88906cf713d08e621b9bdbc554f`，12,041,728 字节，443.21 秒构建/依赖检查 exit0）已经收到 Xray 的 PONG，但读取方仍等不到 EOF。诊断日志 `xhttp2-packet-up-eof-diagnostic-v1/peer.log` 显示对端在约一秒时发出了下载流的空 DATA/END_STREAM。

问题是 Rust 读取端沿用了 entry 的完整双向关闭条件。原版 `0x100032e8c` 的 AND 条件用于完整关闭/清理；读取方应在下载方向结束、已收字节排空后得到 EOF。现在独立通知读取结束，同时保留仍在进行的上传队列和 entry；并修正 H2 分离上传/下载连接时不能用另一连接的相同数字 stream ID 更新关闭状态。H3 保持其原有按连接角色区分的清理，并补上读取结束通知。没有把读取 EOF 改成上传队列的提前丢弃。

`h2-receive-eof-red.json` 为 0 通过 / 3 失败。修复后 v5 的真实回环测试遇到 DATA 通知与 close 回调之间合法的暂时 WouldBlock；测试改为在实际描述符上有界等待，原失败保留。v6 共 686 通过，包括 31 项 XHTTP2、22 项 XHTTP3；真实回环还验证读取 EOF 后可以继续上传，待上传完成再清理。

下一步是 `release-h2-receive-v3` 的独立 Xray packet-up/H3 检查与统一 CPU 掩码的生产验证。完整上传半关闭、头部/应用积压上界、所有模式与长期稳定性仍未证明。Xray 同版本源码还确认其默认单向关闭宽限为一秒；这部分时延将在原始 EOF 指标中保留。

## Packet-up 后续发现与测量限制

独立 Xray 26.3.27 的 packet-up 首个 PONG 在旧版超时。直接反编译证据确认：H2 `0x1000c04b4` 和 H3 `0x1001c8088` 都先把旧 sequence 格式化到请求，再存储其 unsigned32 后继；`0x100032dd8` 的新建 entry 从零开始。Windows 两条路径却先递增，首包变成 1。Xray 的同版本 `upload_queue.go` 明确从 0 等待，因而无法消费最初的代理头。

HTTP/1、HTTP/2、HTTP/3 现在共用取旧值再回绕递增的实现；HTTP/1 起始值原本正确，只显式统一回绕。修正原有 HTTP/3 测试中首包 1 的错误预期，新增/扩展了线上请求路径的 0、1、u32 最大值及回绕检查。`h2-receive-seq-red2.json` 为 0 通过 / 2 失败 / exit101；修复后的 v4 为 682 通过，含 21 项 XHTTP3 检查。新发布版仍需重新对接 Xray。

首版 a140347e 的发布 SHA 为 `1d7dcca0f7f23c0566eac848c63beb3e4a3526ef7e7ff35aa10b057eae547b8e`，12,041,216 字节，336.16 秒构建和依赖检查均 exit0。大帧实验完成 32 MiB/SHA/双向 END/EOF；新版本能在整帧完成前交付前缀。首次内存增长约 6.5→2.5 MiB，但两边实际亲和性不同，不能作为最终定量对照。

VMess/H2 D/c8 的首次七对中位比 1.312，两边都实际使用 0xFFF；它只属于性能核诊断。VLESS/gRPC D/c1 比值 1.054、VMess/H2 U/c1 比值 1.024 均有明显波动，尚无稳定吞吐结论。Xray stream-one U/D、stream-up U 的数据与 EOF 通过，但部分比较同样存在掩码差异。所有原始结果保留，详见 `h2-receive-observation-limits-v1.json`。

测试工具此前只检查“不超过 0x3FFF”，现在显式设置自有子进程的相同掩码，并记录、核对采样前后值。新结果须在一致的 0x3FFF 条件下重测。Xray 样本还显示约一秒 EOF 等待，载荷与关闭时延分开保留，不删除 EOF 来美化吞吐。

## 原版依据

PacketTunnel 的 H2 mux（`0x1000fe850`）与 XHTTP2（`0x1000bdee0`）都使用 `nghttp2_session_client_new` 默认接收策略。`0x100457218` 在累计接收量达到窗口一半时才要求更新；`0x10045c8b0`、`0x10045c9e8` 检查流与连接窗口；`0x10045c2cc` 拒绝零增量、溢出及空闲流的 WINDOW_UPDATE。

独立 nghttp2 1.68.1 对照中，513 个 16 KiB DATA 只产生 7 条窗口更新；包含 padding 的 2 MiB DATA 产生正确的 2 MiB 流额度。默认允许 8 条 CONTINUATION，第 9 条返回 -905。该库来自本机 Git，是独立对照，不是 PacketTunnel 原程序实测。IDA MCP 的 13337 端口本轮拒绝连接，使用了现存只读语料。

证据在 `core/artifacts/packet-tunnel-audit-2026-10-12/`：`h2-receive-native-contract-v1.json`、`nghttp2-receive-reference-v1.json`、`nghttp2-receive-reference-v3.json`。V2 的空尾部 HEADERS 缺少 END_STREAM，保留该实验，使用 V3 区分有效 8 条与超限 9 条续帧。

## 改动

- H2 mux、CONNECT/MASQUE、XHTTP2 与 DoH 共用入站分帧器。DATA 借用当前读缓冲，直接交给已有解析器或队列；不再等待完整 DATA 帧或按帧复制、移动输入缓存。固定长度、流编号、padding、连续 HEADERS/CONTINUATION 在相应边界校验。
- 流控计入 Pad Length 和 padding，累计到半窗口后返还。Windows 将已排队的额度绑定到载体 flush 完成，未发送的 WINDOW_UPDATE 不扩大实际接收窗口。原有 H2 mux 应用读取预算和发送额度保持有效。
- 零增量、溢出及空闲流 WINDOW_UPDATE 被拒绝，关闭流的延迟更新被忽略。协议、流控、帧长度和压缩错误保留不同 GOAWAY 编码。共享载体上的异常关闭先完成已开始发送的帧，再限时尝试发送 GOAWAY；有效接收前缀先交给读取方，截断帧不会冒充正常 EOF。
- XHTTP2 用一张流上下文表承载成员及双向窗口；输出交换缓冲区、推进短写偏移，实际 flush 后确认。整批入站额度应用后再调度 DATA，输出背压期间仍服务输入。
- DoH 保持原有空 SETTINGS 和 GET/POST 选择，遵守默认 16 KiB 帧大小。请求分帧，响应及查询受 DNS 的 65,535 字节边界约束；空 DATA 不再发送零增量更新，控制帧的未知 flags 不再被当成 padding。

正常 DATA 分帧测试在预留队列容量后观察到零临时分配；这不是整个协议栈的零分配或全进程内存上限证明。没有新增生产线程或 mutex。

## 验证与未完成项

`h2-receive-red2.json`：旧实现 0 通过、18 失败，exit 101。最初 red 测试的持锁断言导致析构 panic，修正测试后复现完整失败；另保留一次旧测试字段编译错误和两项回环夹具阻塞模式配置错误。

`h2-receive-validation-v3.json`：660 通过、29 次运行均 exit 0 且源码稳定，包括 H2 mux 84 项、共享 H2 40 项、DoH 12 项、XHTTP2 27 项、XHTTP2 8 MiB 上传/回显，以及既有 TLS、协议、独立 sing-box 互通回归。它们不能替代历史完整 release 的 1697 通过 / 1 失败 / 194 忽略。

下一步构建 `release-h2-receive-v1`，进行独立 hyper-h2 大帧/停读恢复、H2/gRPC 配对吞吐及同二进制协议筛查。完整流状态、头部资源上界、XHTTP2 应用积压上界、全部注册模式、长期/丢包/重排/256 流和原版运行时比较仍待验证。既有 TLS/WS/AnyTLS 短流停顿及 TUIC 旧异常未因本轮通过而消失。

构建、测试、跑分串行；BelowNormal、14 jobs、亲和性 0x3FFF（20 个逻辑 CPU 中的 14 个）。只在 main 保存明确 Windows 路径的本地 WIP 提交，不进行远端同步或修改只读目录。
