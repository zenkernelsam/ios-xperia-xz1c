# 协议稳定性与资源审核：当前结果（2026-10-16）

> 2026-10-17 最新源码与证据见 [MASQUE H2 capsule 修复](MASQUE_H2_CAPSULE_2026-10-17.md)：有界增量接收、单包发送所有权及终止处理；79 项相关回归和 7 项独立互通通过。以下 2026-10-16 的各阶段结果保留其原源码边界。

> 用户已确认：无原版设备，后续不再要求性能跑分或原版实机对照，以代码/反汇编审查和必要的稳定性回归为依据。
> 最新源码改动见 [数据报接收内存修复](DATAGRAM_RECEIVE_MEMORY_2026-10-16.md)：删除 QUIC 无界中转队列，并限定 TUIC、Hysteria 和 MASQUE 完整包队列。
> 下方 2026 项测试与 22 配置结果属于修复前的 `175d0c20` 候选，不能移作新源码的测试结果。

本轮 Windows 修复和已安排的验证已完成，整体 PacketTunnel 复刻目标仍未完成。
已有证据支持协议边界、背压、资源回收和部分分配/复制开销的改进；尚不能证明与原版等速、等内存或等稳定。
本页取代旧入口中的“当前状态”，各历史报告及失败记录保留其原版本含义。

## 当前候选与验证

- 代码提交：`6d24ee1c3145d335c042ecea9f42c62733188147`，现有 `main`。
- 源码指纹：`175d0c200b5336736576cb115c00b1aaab10c09d1b9216a81d4031906dc2b35d`。
- Release：`xhttp-pool-admission-v2`，12,221,952 字节（11.66 MiB），SHA-256
  `f6afec0009bb17ec3ebcaf4374c61e4490fa1d988dd435662500a9b010409c15`。
  构建和导入检查 exit 0，无 libunwind DLL。
- 当前 debug 测试：**2026 通过、0 失败、201 忽略、1 项过滤**。
  被过滤的 QUIC flight 测试曾在旧候选串行运行 746 秒通过，不算本版执行结果。
- 当前 release 初筛：**22 个配置、88 格、264 次计时及 88 次预热全部完成**；
  每个配置另通过 64 连接空闲、PONG、EOF 与清理检查。
- XHTTP2/3 三种模式、双向、冷启动 256 并发：**12/12**，每组完整校验 64 MiB；
  不分批建立连接，池在约 10 秒后归零。
- XHTTP3 stream-one/packet-up 双向丢包及乱序：**4/4**，每组持续至少 60 秒，
  累计校验 **1600 MiB**，无 relay 错误或队列溢出，结束后资源回收。

原始证据目录：`core/artifacts/packet-tunnel-audit-2026-10-12/`。
最新汇总为 [xhttp-pool-admission-release-v2-assessment.json](../core/artifacts/packet-tunnel-audit-2026-10-12/xhttp-pool-admission-release-v2-assessment.json)，
包含输入证据 SHA、程序身份、每组结果和限制。原始日志与归档 exe 留在本机忽略目录，未随文档检查点提交。
所有本轮拥有的构建、测试和对端进程均已结束；夹具主动终止对端的退出码如实保留。
没有为文档收尾重复构建或跑分。

## 已完成的核心改进

| 范围 | 实际改进与证据入口 |
|---|---|
| H2 发送与接收 | 发送额度随实际写出释放，隔离通知、背压及增量接收；见 [发送](H2_SEND_ADMISSION_2026-10-14.md) 与后续各阶段记录 |
| H3 发送与接收 | 限制积压、转移完整 DATA 缓冲所有权、保留真实容量计账；QUIC 接收 arena 减少持有 datagram 时的重复分配；见 [接收](H3_RECEIVE_FLOW_2026-10-16.md) |
| H3 解析与生命周期 | HEADERS、QPACK 阻塞、DATA/FIN 顺序、控制流和错误边界；直接 HTTP3 发送完成及空闲到期；见 [发送](HTTP3_CONNECT_SEND_2026-10-16.md)、[空闲池](HTTP3_IDLE_POOL_2026-10-16.md) |
| DNS H3/DoQ | 增量头部与控制流，QPACK 反馈和阻塞顺序；超时查询取消及复用；见 [消息](DOH3_HEADERS_MESSAGE_2026-10-16.md)、[控制流](DOH3_CONTROL_2026-10-16.md)、[DoQ](DOQ_TIMEOUT_2026-10-16.md) |
| Hysteria2/MASQUE | 共用有界 H3 驱动；保留 Hy2 状态 233，恢复 MASQUE 原版 SETTINGS/2xx 规则及 1400 字节工作 MTU；见 [Hy2](HYSTERIA_H3_2026-10-16.md)、[MASQUE](MASQUE_H3_2026-10-16.md) |
| XHTTP2/3 与 Windows 监听 | 排队成员计入并发额度，选择及预留在既有锁内完成，启动在锁外，失败按 socket 隔离；第一次 listen 即设置 backlog 1024；见 [池准入](XHTTP_POOL_ADMISSION_2026-10-16.md) |

受控 header 工作负载的额外私有内存：DNS H3 从 296,501,248 降至 270,336 字节，
Hysteria2 从 298,962,944 降至 385,024 字节，MASQUE 从 403,795,968 降至 434,176 字节。
这些是各自报告绑定的阶段 release 测量，不能改称最新候选重测，也不是整个进程的内存上限。
吞吐和 CPU 的 A/B 结果存在混合变化；少复制、少锁不能直接推导为所有协议都更快。

## 尚未完成的证据与工作

1. **验收依据已调整。** 用户确认暂无原版设备，也不再要求性能检测；取消等待设备或追加跑分的前置条件。
   依据二进制/IDA、规格和 Windows 源码判断资源边界与行为，必要时做稳定性回归。
   原版运行性能等价仍属未测事实，但不再是用户要求的本轮验收项。
2. **既有偶发异常归因。** VMess/TLS 本地 connect 超时、VLESS/WS、Hysteria1 超时及 stream-up 慢样本仍开放。
   后续通过只证明未再次出现，不证明原因已解决；原失败与后续通过均保留。
   不再无依据地重复全矩阵，应围绕原症状增加定向诊断。
3. **真实环境与更广覆盖。** 60 秒受控丢包不是长时间 WAN 稳定性证明；当前初筛是 loopback TCP 配置，
   不能替代真实 TUN 高并发、完整 UDP/长尾变体或非 Windows 平台运行。
   Windows 活跃连接线程开销和共享转发调度器仍未达到可证明的原版架构/资源等价。
4. **具体语义边界。** DoQ 超时取消是 Windows 同步接口的生命周期策略，原版基类 finishQueryId 为 no-op；
   MASQUE 动态 QPACK 容量/阻塞额度为 0，不再把早期 4096/100 夹具当作原版规范。
   公共 Windows QUIC 接收窗口/datagram 缓冲策略也未声称逐项与原版相同。
5. **范围外功能交接。** TLS 指纹、REALITY/ECH 完整握手、Tailscale、HTTPS MITM/JavaScript、
   OpenConnect DTLS、provider 操作及其他平台集成沿用既有交接，本轮不继续展开。

22 配置中 Snell3 使用项目 Go 夹具，其余代理使用独立 sing-box；直接转发是对照项。
XHTTP 压测使用 Xray，MASQUE gVisor 互通另有独立阶段证据。
不得把“22 配置通过”改写成“所有协议与所有实现已互通”。

## 后续接手

初始 79 篇文档已读完，不重新开始全量文档巡检。先读本页，再选一个尚未完成项及其局部证据。
原始失败、旧版阶段结果和当前候选分开记录，不把旧测试数字移到新源码。
原版依据只用 PacketTunnel 二进制/IDA 和规格，Mac Rust 不作为实现规范。
只写 Windows 项目；沿用 main、明确路径、本地 WIP 检查点；不 push/pull/reset/stash/清理/切分支。
后续构建仍串行、BelowNormal、affinity ≤ 0x3FFF、Cargo jobs ≤ 14；这些是进程约束，不能视为整机所有后台负载的保证。
五分钟定时任务只保存已有改动，不启动后续审核、功能开发、构建或测试。
