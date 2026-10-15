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

## 尚未完成

当前改动尚无独立大负载内存探针、当前发布构建或性能数据。下一步先生成带身份的调试构建，使用独立 HTTP/3 对端暂停读取，观察 64 MiB 上传背压、内存及恢复后 SHA/结束信号；再做相应发布与互通验证。

初始化控制流和请求头的严格序列化上界、全部退休路径、长稳/丢包/重排/256 流以及原版运行时对照仍开放。此前 VLESS/WS 的间歇建连超时也未定位。保留这些边界，目标继续 WORKING。
