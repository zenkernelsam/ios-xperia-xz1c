# H3 请求流帧边界（WIP）

当前源码：`194e1fd9ff246e2134182f298a8f9463971f6e1c0fb3c6c5f95a86bdb8241ca8`。`h3-frame-v2-all.json` 为 57 项 H3 检查通过，`h2-receive-h3-frame-v2.json` 为 6 项边界检查通过，源码稳定。

## 依据与范围

原版 `DLWXHTTP3Socket setupHTTP3`（`0x1001c5b48`）创建 nghttp3 客户端并绑定控制/QPACK 流；`sendCloseFrame`（`0x1001c8e18`）调用 ngtcp2 的连接关闭写入 API。只读来源是 `C:\Users\Cisco He\Desktop\Git\Patch\ShadowRocket\analysis\.ida-mcp\raw`。本次错误码依据 [RFC 9114](https://www.rfc-editor.org/rfc/rfc9114.txt) §7.1、§7.2、§8.1；尚未证明原版包装层的具体数值选择与这些代码完全一致。

- 未知扩展帧应忽略，不需要先保存完整 payload。
- 正常 FIN 到来时仍有未完成的帧头、DATA 或其他帧 payload，属于连接错误 `H3_FRAME_ERROR`（0x106）。异常 reset 可以发生在帧中间，继续走 reset 路径。
- 控制流专用帧或保留的 HTTP/2 帧类型出现在请求流上，属于 `H3_FRAME_UNEXPECTED`（0x105）。未发送 MAX_PUSH_ID 时，PUSH_PROMISE 属于 `H3_ID_ERROR`（0x108）。

## 发现与修复

原请求解析器会等待完整非 DATA 帧，再复制其 payload，即使该类型最后只是被忽略。独立 quic-go 对端发送 64 MiB 未知扩展帧时，上一发布版内存增长 **190,611,456 B**，后续数据仍然正确；记录 `h3-frame-unknown-before-v1`，状态 `excess_frame_buffering`。

原实现还把截断 DATA 的 FIN 当成普通 EOF。`h3-frame-truncated-data-before-v1` 中，对端预期收到 0x106 连接关闭，实际只收到 EOF。红色单元回归 `h2-receive-h3-frame-red1.json` 为 1 通过 / 3 失败。

现在未知帧按当前可用片段消费，只保留剩余长度；非法已知类型在帧头阶段被拒绝。收到正常 FIN 时先核对剩余帧状态，再决定是否通知应用 EOF。帧错误先由 `Quic::close_application` 发出连接关闭，然后执行原有失败清理；已经交付的有效 DATA 前缀仍可被读取。

## 验证

生产实现相同、但尚未添加最后两项测试的源码 `0e9153df…` 已构建 `h3-frame-v1` 调试程序（SHA `01086443a6e6fd61e4e1399836e8885e1eeaa58bcc9363c13112f9c5a6995e0e`）。独立 quic-go 检查四项均通过：

- `h3-frame-unknown-debug-v1`：64 MiB 未知帧仅增长 **299,008 B**；后续 `FRAME-OK` 和双向结束正确。
- `h3-frame-truncated-data-debug-v1`：保留有效 `prefix`，对端观察到 0x106。
- `h3-frame-truncated-header-debug-v1`：对端观察到 0x106。
- `h3-frame-forbidden-debug-v1`：非法 SETTINGS 无需等待其声明的 1 MiB payload，对端观察到 0x105。

全部进程已退出，源码及二进制身份保持一致。证据目录为 `core/artifacts/packet-tunnel-audit-2026-10-12`。当前源码又补充了无 push 额度拒绝和空未知帧后正常 FIN 的正向测试。

## 当前发布复验

`release-h3-frame-v1.json` 已完成：构建和导入检查退出 0，281.55 秒，12,133,888 B，SHA `97d3498f76aef2ebf1cb986cb6b7a2ac8e3779d81b5e2459914fb8b705e5749b`，无 libunwind DLL。

相同独立对端的四个发布场景全部通过。64 MiB 未知帧的私有增长为 **409,600 B**；截断 DATA、截断帧头及非法 SETTINGS 分别观察到 0x106、0x106、0x105，且有效前缀保留。正常 64 MiB 下载/上传停读恢复通过，私有增长为 565,248 / 299,008 B。

三种 H3 模式 × 上下行 × 八并发的六组正向互通也通过，每组 64 MiB 预热和一次正式样本。来源、二进制及掩码核对保存在 `h3-frame-release-v1-assessment.json`。上述结果不是配对性能或全协议验收。

下一步检查头部字段资源、QPACK 解码错误/阻塞状态和完整消息帧顺序，再继续控制流、退休/长稳/丢包/256 流验证。当前 `got_headers` 状态尚未形成完整消息验证，不能由这次帧长度检查推断首部已验收。本文件不代表完整 H3 或原版运行时等价。
