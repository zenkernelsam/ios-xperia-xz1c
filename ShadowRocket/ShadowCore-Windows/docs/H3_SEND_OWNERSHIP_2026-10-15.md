# H3 发送额度与缓冲所有权（WIP）

当前源码指纹：`5785e0a47252d73ec5f127eae0cb6643bff338ac2efde6bfd0bdb0dc2e6cf1af`。
`h2-receive-validation-v18.json` 记录 739 项定向检查、30 次运行，全部退出 0，源码稳定；其中 H3 为 39 项。这不替代历史完整 release 的 1697 通过 / 1 失败 / 194 忽略，也不证明原版性能等价。

## 原版契约与本次实现

只读原版依据位于 `../analysis/.ida-mcp/raw`：

- `DLWXHTTP3Socket doWriteData`（`0x1001c8088`）复用已有上传流，或按原序号建立 packet-up POST；流额度不足时保留当前写入。
- `maybeDequeueWrite`（`0x1001c8d70`）逐个处理 currentWrite。
- `notifyDidWriteData`（`0x1001c8b24`）将 currentWrite 移入 ackQueue 并通知成员；65 项起暂停接受字节。
- `notifyAckWriteWithLength:`（`0x1001c8c80`）按已确认长度释放保留缓冲；降至 63 项恢复处理。写完成通知与缓冲释放是不同事件。
- `flushEgress`（`0x1001c6448`）把 H3 数据交给 QUIC 后仍跟踪确认状态。

Windows 使用 quinn-proto 0.11.18 的公开 `SendStream::write_chunks`。其 `BytesArray` 移动或切分共享 Bytes，`SendBuffer` 保留这些切片，直到确认前缀可释放或流被 reset。没有改动缓存依赖。H3 保留同一分配的 Bytes 句柄：发送层接受完整分片时通知 flush 完成；该句柄重新成为唯一所有者时，才释放内存额度与确认队列项。部分 ACK 不能提前免除仍被整块分配占用的内存。

H2 与 H3 共用 `core/src/xhttp/send.rs` 中的额度、提交序号和等待谓词。H2 的完成条件仍是实际载体 flush。H3 在复制输入前，按每成员 256 KiB、每 socket 2 MiB、每次最多 32 KiB 预留额度，包含分包及 header/cookie 元数据。上述数字是 Windows 策略，不冒充 PacketTunnel 常数或整个进程的内存上限。

握手前数据进入同一 socket 状态锁保护的接受队列；就绪发布不会让后来的写入越过旧前缀。移除原来的独立写等待 mutex；复制句柄各自拥有写通知，最后一个 facade 才关闭成员。flush 使用固定提交序号。上传半关闭发送 FIN 并保留下载；响应提前 FIN 不再清除仍待发送的上传缓冲。取消同时覆盖已清除 stream_user_data 的 packet-up POST，先 reset QUIC 再解除其内存额度。

## 证据

所有下列文件位于 `core/artifacts/packet-tunnel-audit-2026-10-12`：

- `h2-receive-h3-bytes-red1.json`：旧实现 0 通过 / 5 失败，复现无界握手前积压、超大单次接受、空 flush、复制句柄误关闭和非阻塞写等待。
- `h2-receive-h3-bytes-v1.json`：首批 5 项通过。
- `h2-receive-h3-bytes-v2.json`：9 通过 / 1 失败；失败测试填满大块额度后改用仍可容纳的小块，错误地期待阻塞。保留原记录，改为相同大小的写入后重新核对取消唤醒。
- `h2-receive-h3-bytes-v3.json`：14 项通过，包含实际 QUIC 接受/ACK、reset 释放、共享额度、独立写通知、半关闭、响应提前结束、孤立 POST 取消及阻塞取消。
- `h2-receive-validation-v18.json`：739 项定向回归通过，含独立 sing-box 用例。全部构建和测试串行，BelowNormal，掩码 `0x3fff`，最多 14 jobs。

## 独立调试资源验证

`build-debug-h3-send-ownership-v1.json`：构建退出 0，39.31 秒，源码稳定；调试可执行文件 SHA 为 `59a2e8c0cc0acd7956dc1a14891fb7bbce2180b560f28e928ca131c7140fc83f`。

新增独立 quic-go 0.63.0 HTTP/3 对端，把流接收窗口固定为 32 KiB，先完成 VLESS 头部及 PONG，再暂停应用读取并恢复。对端不是 Windows 内核的测试替身，恢复校验为完整 64 MiB、SHA、请求 FIN 和客户端实际观察到的响应 EOF。引擎与对端均显式固定 `0x3fff` / BelowNormal；进程已回收，前后源码及二进制身份一致。

| 记录 | 构建类型 | 停读 | 私有内存增长 | 背压及恢复 |
| --- | --- | --- | --- | --- |
| `h3-send-backlog-debug-v1` | 当前 debug | 3 秒 | 262,144 B | 背压、64 MiB/SHA/双向结束通过 |
| `h3-active-window-idle-debug-v1` | 当前 debug | 13 秒 | 258,048 B | 活跃连接未被空闲计时器误关，完整恢复通过 |
| `h3-send-backlog-before-v1` | 旧 release，源码 b7d66578 | 3 秒 | 2,228,224 B | 也有背压，64 MiB/SHA 正确，但用 RESET 代替请求 FIN，失败保留 |

旧版在这个已建立连接的场景已经存在背压，不能套用 H2 的历史 64 MiB 无背压结论。握手前无界接受仍由红色回归证明。上述旧 release 与新 debug 的差异是资源诊断，不能当成同构建类型的发布性能对照。客户端停读时已提交的字节还包含本地 TCP/中继缓冲，不等于 H3 内部额度。

独立 Xray 的 stream-one、stream-up、packet-up 三种 H3 模式 × 上下行 × 单/八并发，共 12 个调试组合全部通过。每组为 16 MiB 预热和一次正式样本；汇总为 `h3-send-ownership-debug-v1-summary.json`，保留全部 24 个样本。这些数据用于互通与正确性，不代替发布性能验收。

## 尚未完成

`release-h3-send-ownership-v1.json` 已完成：构建和导入检查退出 0，317.08 秒，12,123,648 B，SHA `392f2bc86caac99666230053233ddd113cb49450439e3eec8618746a61b44c3c`，无 libunwind DLL。发布版 H3 停读 3/13 秒的私有增长均为 258,048 B，完整 64 MiB/SHA/双向结束通过；H3/H2 空闲回收分别约 10.234/10.204 秒；共享 H2 发送恢复也通过。五项身份和掩码核对见 `h3-release-resource-integrity-v1.json`。

发布版 12 个 H3 组合全部通过，每组 64 MiB 预热及三次正式样本。四组交替上传配对中位比为 1.017377 / 1.011339 / 1.000616 / 1.021821；stream-up/c8 最后一组新旧比 0.607232 的慢样本保留，原因未定。汇总为 `h3-send-ownership-release-v1-summary.json`，不能声称全面加速或原版运行时等价。

新发现的接收侧缺口优先处理：`h3-receive-backlog-before-v1/result.json` 在客户端暂停读取 3 秒时，私有内存增长 **68,608,000 B**，独立对端已提交 60,489,728 B；恢复后完整 64 MiB/SHA/双向 FIN 正确，但状态为 `missing_receive_backpressure`。`Xh3Member::deliver` 仍无界追加字节队列，QUIC 读取时已经返还流控额度。发送侧通过不能覆盖接收侧内存。下一步将接收额度与应用消费及缓冲释放关联，保持控制流和其他可读流继续推进。

校正依赖参数范围：`transport_config_h3` 给 `config_with` 的连接窗口是 128 KiB，因此当前 H3 的本地 QUIC `send_window` 也是 128 KiB；通用传输的 64 MiB 不是 H3 的实际值。该本地发送限额不是已证明的原版发送上限，带延迟链路的吞吐仍待检验。依赖包与 Cargo.lock 及关键源码一致性的记录为 `h3-quic-ownership-contract-v1.json`。

初始化控制流和请求头的严格序列化上界、全部退休路径、长稳/丢包/重排/256 流以及原版运行时对照仍开放。此前 VLESS/WS 的间歇建连超时也未定位。保留这些边界，目标继续 WORKING。
