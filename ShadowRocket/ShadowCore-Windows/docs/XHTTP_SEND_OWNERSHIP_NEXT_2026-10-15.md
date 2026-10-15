# XHTTP 发送所有权：已发现问题与下一步

本文件记录 XHTTP2 发送所有权修复及尚未完成的独立验证，不代表原版性能或整个协议集合已验收。

当前源码指纹 `40a9f9a1a34bdba39d0606dcc93635513801a2797597cf2534f3ddfc3c6cfa42` 通过 721 项定向检查、30 次运行，所有退出码为 0、源码稳定；见 `h2-receive-validation-v16.json`。其中有 63 项 XHTTP2、25 项 XHTTP3，以及既有 8 MiB XHTTP2 回环和独立 sing-box 用例。最新发布构建 `xhttp-send-ownership-v1` 属于修正会话复用默认值之前的 ac6cfa61；当前源码仍须构建 v2。

## 会话复用默认值的原版偏差

发布版的 64 MiB/c8 连续运行在前三个样本通过后发现两条驻留 H2 连接，见 `xhttp2-ownership-release-stream-one-u-c8-current-v1/result.json`。检查没有放宽连接数门禁。

直接读取 PacketTunnel（SHA `973b3142b0e859296f6f3873cbc911a88883999cf5f830cf5a0105855a67c176`）的常量：VA/file offset `0x10055f460` 的 16 字节为 `ffffffffffffffff0a00000000000000`，首个 u64 是 `UINT64_MAX`。`DLWMuxSession` 的 `0x1000bb694` 初始化该值；`DLWXHTTPSession` 的 `0x10005bd88` 直接继承，没有应用普通 HTTP 类在 `0x1001babe4` / `0x1000fceb8` 中设置的 16–31 次随机复用上限。证据与源文件哈希保存在 `xhttp-session-reuse-native-v1.json`。

Windows 原先错误地套用了普通 HTTP 的上限，导致几十条成员流后退出当前池并创建额外连接。新回归通过真实成员 open/drop 和 backend 池选择连续执行 64 次；旧代码在第 28 次后失败（`h2-receive-pool-red.json`，0 通过 / 1 失败），修正 XHTTP 默认值后通过。既有物理连接数量条件和发送字节额度继续生效。

新调试构建 `build-debug-xhttp-session-reuse-v1.json`（SHA `609111cecd3e296440b31e4717d0a1b25a12318ced3194550930562e456425df`）完成 `xhttp2-session-reuse-stream-one-u-c8-debug-v1`：每组 64 MiB、八并发，一次预热和七次正式运行。每组均为一条驻留 H2 连接、零残留客户端连接，所有掩码为 `0x3fff`；对端日志全部使用同一源端口 1062。后几组调试速率降至 27.84 / 26.48 / 24.34 MiB/s，保留原样，不能因连接回收通过而声称发布性能已验收。

独立保留旧版对照监听端口超时的失败：`xhttp2-ownership-release-stream-one-u-c8-pair-v1`。它发生在 before 进程，尚未证明与当前复用默认值具有同一根因。

## 当前实现和证据边界

- `core/src/xhttp2/send.rs` 在现有 socket mutex 内记录额度、提交序号、分片和载体完成位置。握手前写入、等待 HEADERS、DATA 与已序列化但未 flush 的部分均属于同一笔写入；取消未发送内容释放额度，取消已序列化前缀仍等待其实际完成。
- Windows 策略为每成员 256 KiB、每 socket 2 MiB、每次接受至多 32 KiB；包含保守请求元数据开销。它不是 PacketTunnel 常数，也不是整个进程的内存上限。输出还使用 256 KiB 水位暂停继续序列化；单个帧或 HEADERS 组的越界余量尚未单独建立严格上界。
- 非阻塞复制句柄各有独立写通知；阻塞读写用不同 Condvar、共享原来的状态 mutex。flush 固定提交序号，后续复制句柄写入不会延长它。最后一个 facade 才关闭成员；上传半关闭在三种 H2 模式下保留下载，重复调用不会重复提交结束标记。
- 原版 `DLWXHTTP2Socket tcpSocket:didWriteDataWithTag:`（`0x1000bef94`）在载体完成回调通知成员、flush egress 并继续读取；`closeWithStreamId:`（`0x1000c1078`）是完整成员关闭，不能直接代替 Rust 上传半关闭。本文的字节限额不冒充反编译出来的原版实现。
- 新增回归覆盖共享额度、header/cookie 完成、多 POST 完成、部分载体写入、取消后的前缀、独立通知、阻塞等待、稳定 flush 屏障、半关闭与 GOAWAY 隔离。尚须以独立对端和当前发布版证明实测内存、完整性与吞吐。

保留的失败记录：`h2-receive-bytes-red2.json` 为 8 通过 / 2 失败，复现缺失 entry 的额度泄漏和未开启填充混淆时 header/cookie 计费不足；两处已修复。`ownership-v1` 的两项失败来自测试仅推进第一个 16 KiB 帧，`ownership-v2` 增加完整泵推进及部分 flush 仍不得唤醒的断言后通过 62 项。`v14` 还揭示旧 H3 测试用随机路径包含字符 `1` 代替首包序号检查；现已精确匹配 GET 会话路径加 `/0`，没有修改 H3 生产逻辑。

## 独立调试验证

发送额度修复阶段（源码 ac6cfa61）的调试构建 `build-debug-xhttp-send-ownership-v1.json` 的 SHA 为 `c1556b8a07b5277ed4f4f49c6ee72422e5764d741bbe1bb529c8856ee1913439`，构建退出码 0、耗时 34.13 秒、源码指纹稳定。

`xhttp2-send-backlog-ownership-debug-v1/result.json` 在同样的 64 MiB 负载下通过。窗口停发三秒时，对端收到 0 字节；客户端在提交 2,686,976 字节后受到背压，进程私有内存增长 184,320 字节、峰值 4,411,392 字节。客户端提交量还包括 TCP/中继缓冲，不能当作成员内部额度。恢复窗口后完整 64 MiB、SHA、请求 END、响应 END 和 EOF 均通过。修复前的内存增长是 67,502,080 字节；两次实验的起点、终点和所有采样的引擎亲和性均为 `0x3fff`。

独立 Xray 的 H2 stream-one、stream-up、packet-up 三种模式，分别完成 U/D 和 c1/c8，共 12 个组合；每个组合包含 16 MiB 预热和一次 16 MiB 正式样本，均验证数据与关闭行为。它们的目录为 `xhttp2-ownership-{mode}-{u|d}-c{1|8}-debug-v1`。构建身份及客户端/引擎亲和性已复核，汇总为 `xhttp-send-ownership-debug-v1.json`。这些单次调试样本不能作为发布版性能或原版等价结论。

同一旧指纹 ac6cfa61 的发布构建 `release-xhttp-send-ownership-v1.json` 为 12,100,608 字节，SHA `4531b32ef80d4ab34206c13bbf93691a7c574d1560017db95d203660f1f1575d`，构建/导入检查退出码 0，没有 libunwind DLL。其三项发布版内存探针通过：XHTTP2 停发增长 327,680 B，共享 H2 发送增长 262,144 B，共享 H2 接收可在大帧完成前交付 32 字节并完整恢复 32 MiB。四组共享 H2 配对中位比为 1.196、1.399、0.955、1.464；所有配对的新进程均额外加载 ESET `ebehmoni.dll`，不能将速度和常驻内存差异全归因于源码。完整旧版本评估及两个 XHTTP c8 失败保存在 `xhttp-send-ownership-release-v1-assessment.json`。

## 修复前的积压证据

实验 `core/artifacts/packet-tunnel-audit-2026-10-12/xhttp2-send-backlog-debug-v1/result.json` 使用独立 hyper-h2 对端。先在已建立的 VLESS/XHTTP2 stream-one 流上完成 PONG，再将上传窗口设为零，收到 SETTINGS ACK 后保持三秒。

- 对端在停发阶段收到的应用数据为 0。
- 客户端仍发送完全部 67,108,864 字节，说明应用层没有得到有效背压。
- 进程私有内存峰值 71,704,576 字节，相对已建立连接的起点增长 67,502,080 字节。
- 恢复窗口后全部 64 MiB、SHA、响应 EOF、请求 END 和清理完成。该实验的状态是 `missing_backpressure`，不能因为完整性正确而写成低内存通过。

运行工具是 `.tools/probe_xhttp_send_backlog.py --output <fresh> --identity <identified-build.json>`。它把完整性与背压分别记录；可以先用 debug 构建定位，最终仍须使用发布版复验。

## 已实施的边界与继续验证要求

1. 在复制或排队之前，为每次接受的应用写入保留字节额度，覆盖握手前等待、待开放请求、DATA 队列和已序列化但未完成的输出。当前采用每成员 256 KiB、每物理 socket 2 MiB、每次至多 32 KiB，并计入 XHTTP 头部及分片开销。继续核对序列化水位的单帧/HEADERS 组余量；不得用请求数量限制冒充字节上限。
2. 一次应用写入可能对应多个 packet-up POST，也可能把数据放入头部/cookie。完成标记必须覆盖所有片段；所有相关字节经载体真实 flush 后才解除额度。取消未发送内容与保留已序列化前缀要区分，不能漏记后者。
3. 阻塞写等待容量，非阻塞写正确返回 WouldBlock 并提供真实的可写唤醒。读取通知与写入通知分开；复制写句柄不能互相消耗唤醒。优先复用现有状态 mutex，注意 member、session、socket、entry 锁的顺序。
4. flush 等待调用开始时的提交序号，后续复制句柄写入不能延长先前屏障。检查 `shutdown_write` 与整个 member 的销毁语义；不能用原版完整关闭 API 直接冒充所有模式的 TCP 半关闭能力。
5. 保持本轮已经验证的请求并发限制、双方 END 计数、分离连接的 stream ID 作用域、零起始序号、就绪发送 FIFO、握手前缓冲重放顺序和 H3 确认队列门槛。

上述边界已进入 XHTTP2 实现和定向回归；继续验证不得提高内存限额、删减协议模式、丢弃尚未完成的数据或降低测试负载来获得通过。H3 的字节所有权界限仍需单独核对，不能由 H2 结果推断。

## 接手时的事实

- 所有本轮拥有的构建和实验均已终止，无任务需要恢复。
- 下一步构建发布版 `xhttp-send-ownership-v2`，重跑失败的连续 c8 负载，补齐当前源码的发布版读写内存恢复、XHTTP 模式与吞吐、22 配置/64 空闲连接筛查。40a9f9a1 的 721 项检查及连续 64 次复用调试验证已完成；旧指纹的测量保留各自身份。
- 满额/空闲会话退出池后的所有权与 Arc 保留需要独立验证；此次默认值修正不证明所有退休路径都无泄漏。输出水位单帧/HEADERS 余量和 H3 字节额度也仍未验收。
- 独立 Xray 的 XHTTP2 packet-up 已通过 debug 上下行及八并发；HTTP/3 packet-up 已通过 debug 单连接上下行和修复后的八并发上行。debug 吞吐不作为发布性能结论。
- H3 原先因随机发送顺序使 Xray 报 `packet queue is too large`；现已按流创建顺序交付发送缓冲，pump 尊重 65 项确认门槛，阻塞重试保留原缓冲。随后修复了先公布 opened 再重放旧数据的竞态，HTTP/2 和 HTTP/3 均适用。
- 部分早期生产比较的 CPU 掩码不同，另有同为 0xFFF 的性能核诊断；详见 `h2-receive-observation-limits-v1.json`。默认新测量明确固定自有进程为 0x3FFF，并记录引擎采样前后及客户端掩码。
- 原版运行时等价、完整协议状态、全部注册模式、长时间/丢包/重排/256 流和历史 TLS/WS/AnyTLS 短流问题、TUIC 异常仍未验收。历史完整 release 结果仍为 1697 通过 / 1 失败 / 194 忽略。
- 仅 Windows 根目录、现有 main、本地明确路径 WIP 提交；无远端同步。PacketTunnel、analysis、Mac/Legacy 只读。编译维持 BelowNormal、亲和性不超过 0x3FFF、至多 14 jobs，构建/测试/跑分串行。
