# H2 接收流控与分段解析

当前为 WIP。源码指纹 `a140347e4446394cec19daf6b9d826fba82e2a8e8454aa3ef59db5a3a6581555` 已通过 660 项检查、29 次运行；发布版、吞吐和进程内存测量尚待完成。整体 PacketTunnel 复刻目标仍未完成，前一版发送谓词候选的生产测量不能算到本版。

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
