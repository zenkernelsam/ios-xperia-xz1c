# H2 发送限额、完成通知与资源验证

更新：2026-10-15。当前代码 `0ee26bf9`，源码指纹 `eefecba42501dfc02a67541b363dce33c0b7ee5e11bcc219a29ebb2ee2ffa129`。本轮 H2 修补已完成下述验证；全注册模式、长期稳定性和 PacketTunnel 原程序运行时等价仍未证明，整体目标保持未完成。

## 当前结果

| 项目 | 证据 |
|---|---|
| 定向检查 | 607 通过，27 次运行均 exit0、源码稳定；含71项原有H2检查及新增控制唤醒/flush屏障回归，当前H2共73项 |
| 发布构建 | 382.57秒，构建和依赖检查exit0，无libunwind.dll |
| 程序身份 | 12,016,128 B；SHA-256 `ffd2ded01d8d068a5ab126faf1d84bb3f3285b7c0f056cd7be0dec13965ed350` |
| 当前程序配置检查 | 22种配置、88单元、264次计时+88次预热；每配置64条空闲连接 |
| 完整性与资源 | 完整字节、SHA、源站确认、EOF、连接/进程清理、CPU亲和性与优先级通过复核 |

总体验证见 `h2-admission-predicate-integrity-v1.json`，构建见 `release-h2-admission-predicate-v1.json`，定向检查见 `h2-admission-validation-v10.json`。这些文件均位于 `core/artifacts/packet-tunnel-audit-2026-10-12/`。前一版294b475d的记录保持独立。

## 已实现的行为

- Windows发送记账上限为每成员256KiB、每会话2MiB；每笔最多接收32KiB，额度包含载荷、每笔128B记账开销及需要时的padding预留。未确认线数据另受256KiB窗口约束。这些是Windows策略，不是已确认的原版常量，也不是整个进程的物理内存上限。
- 额度经过发送队列、序列化、pump短写和下层缓冲后仍保留，直到carrier flush完成。取消释放未序列化数据，已经序列化的前缀即使槽位移除仍等待完成。END仅提交一次，完成前不报告关闭成功。
- 常规写入与完整帧不会被本地剩余额度额外切碎；对端的小流控窗口仍可推进。DATA/gRPC直接写入复用缓冲，短写推进偏移，pump交换缓冲；预留空间的序列化回归观察到零临时分配。
- 非阻塞写入按facade延迟建立独立通知，复制句柄之间不互相消耗通知。`poll_stream_set`传递完整描述符集合；Relay及相关内部等待使用实际集合，relay pool记录实际区间。
- 阻塞读写使用独立条件变量、共享已有状态mutex。容量等待和flush序号登记为可复用谓词列表，满足条件才通知；后续复制句柄写入不会延长已经开始的flush屏障。没有新增mutex或线程。
- 接收当前已可读数据到原有16KiB缓冲，遇WouldBlock立即处理；保留有效前缀后的EOF/错误。先处理完整接收批次再调度，已拥有输出连续推进至排空或背压。
- H2 TCP使用TCP_NODELAY。附着已有传输时先查询SO_TYPE，跳过UDP唤醒句柄，再配置TCP；借用句柄保持可用，不转移所有权。

原版对应证据：独立stream provider `submitPayload:withStreamId:`（0x1000fd9e0）；socket写出完成后通知成员的 `tcpSocket:didWriteDataWithTag:`（0x1000ff8dc）；整批 `nghttp2_session_mem_recv2` 成功后 `flushEgress` 的接收路径（0x1000ff6a4）。完成不等于对端ACK。行为来源为PacketTunnel/IDA及规范，没有使用Mac Rust作为实现规范。

## 内存与恢复

独立hyper-h2对端确认SETTINGS(0)后保持零窗口3秒，再恢复窗口。两边最终均完整验证64MiB、SHA、H2 END与应用EOF。

| 停发期间 | 修改前Windows写入基础版 | 当前版本 |
|---|---:|---:|
| 客户端已发送字节 | 67,108,864 | 2,752,512 |
| 进程私有内存峰值 | 69,070,848 B | 3,993,600 B |
| 相对该进程起点的私有内存增长 | 67,633,152 B | 258,048 B |

这证明该单成员场景的背压与恢复，不能扩展成全进程固定RAM上限。客户端发送量还包含内核与relay缓冲。原始结果：`h2-send-admission-memory-predicate-v1/result.json`。

## 性能边界

所有“基线”均指修改前的Windows写入基础版b1906afa，不是PacketTunnel原程序的同机实测。

同二进制TCP_NODELAY控制中，VLESS/gRPC单连接上传的七对中位比1.546；VMess/H2八并发上传和VLESS/gRPC八并发下载均约0.989。实际socket选项及匹配的安全监控模块都有记录，不能概括为所有负载均提速。

本次等待谓词修正的七次计时上传中，阻塞重试从33,181次降到16,704次，减少49.7%；相对前一版的吞吐中位比0.992，没有测出稳定吞吐变化。最新VMess/H2单连接上传相对Windows基础版的中位比为0.958，暂不宣称等速或无回退。

前一版的反向运行、同二进制A/A和性能核限定数据均保留；不要挑选较快样本，也不要将不同安全监控模块造成的差异直接归因于源码。机器有性能核/能效核，默认0x3FFF与额外0xFFF诊断不可混为同一口径。详见当前完整性记录、`h2-admission-production-integrity-v2.json`、`h2-cpu-topology-v1.json`。

## 保留的失败与后续工作

原始三个admission用例失败、读写共用CV的多余唤醒、剩余配额切碎帧、逐帧信用调度、控制帧误唤醒、UDP选项WSAEINVAL10022，以及一次格式化映射占用1224的日志全部保留。各候选的源/程序身份独立记录，历史报告保存在 `h2-admission-report-history-20261015.md` 及Git历史。

下一阶段继续协议稳定性、少复制/少锁及资源工作：H2接收流控/坏帧边界、TLS/WS/AnyTLS短传输停顿、长期/丢包/256流、未测注册模式及原版运行时对照。最新屏幕检查中未修改的Trojan单连接上传也出现42.69MiB/s低样本，不能由本轮H2通过掩盖。

虚拟carrier仍必须提供真实的flush/owned-output契约；未测链式组合不能因顶层H2有额度而自动视为全链路内存受限。完整release测试的历史结果仍为1697通过/1失败/194忽略，不能用当前定向通过替代。其他功能/平台范围继续交接后续AI。

构建、测试、跑分串行执行；构建BelowNormal、14 jobs、亲和性0x3FFF（20逻辑核中的14核），不超过既定七成CPU限额。仅main上的本地明确路径提交，无远端同步。
