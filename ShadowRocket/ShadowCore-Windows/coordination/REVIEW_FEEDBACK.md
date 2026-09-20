# 审核反馈

review_id: R001
task_id: W0-001
decision: CHANGES_REQUESTED
reviewed_branch: main
reviewed_head: 分离基线 bb4fe204；当前 HEAD 见 probe
reviewed_fingerprint: 迁移后的新指纹见 .tools/reviewer/state.json
reviewed_state: 接手前未提交 Windows WIP；指纹也存于 .tools/reviewer/state.json

> 初审用于建立起点。**未通过 Windows 构建，未批准整项目完成。**
> 以下区分“已实测失败”与“静态代码发现”。Devin 先处理 W0；W1 及之后的 findings 保留排队。

## R001：目录隔离与最新授权

Windows 已迁至独立的 `ShadowCore-Windows`。原 `ShadowCore` 不得编辑或构建。每 5 分钟由 Codex 备份 patch、pull、审阅并 push，Git 冲突由审核官处理。W0 构建阻塞仍未修复；原 R000-F01 至 F09 作为 Windows 副本的待办保留。

隔离后已检查：Mac 工作区无本轮残留；Windows 工具与缓存根正确。Git 同步工具已在项目内独立测试仓库验证：Mac pull 保留 Windows 未提交改动、patch 包含新文件、备份不污染真实 index、checkpoint 仅涉及 Windows、普通 push 成功、冲突保存并中止而不丢本地版本、不会产生 stash。该验证不等于 Rust 内核验收。

## 本轮结论

首个阻塞是工具链 host/target 不一致，而非已定位到业务协议错误。
复跑 `cargo test --no-run -j 1`，exit 101，证据在 `core/artifacts/review-r000/build.log`。
Windows 源码尚未完成编译，所以新 Wintun、WSAPoll、互通脚本和新增回归测试均不能算验收通过。
交接期间 Git refs 外部更新，收尾已重新核对 main 与源码指纹。构建日志中的 host 链接错误与业务源码无关，仍是当前阻塞。

另：远端 `0a721def` 已提交 pool 内部缓冲排空/默认开关修复，`397fbe18` 已提交 Fake-IP 反查与 hijack；尚未适配到 Windows 独立代码树。W1 前必须先查看这些 diff，不能把 Mac 已报告修复的事项当成全新问题，也不能把其通过结果直接算到本地。

## Findings

### R000-F01 · P1 · W0 · 已实测：GNU host 缺少匹配的 GCC runtime

位置：`core/scripts/windows-env.ps1`、项目内 Rust host 选择。

当前 host 是 `x86_64-pc-windows-gnu`，target 是 gnullvm，链接器实际来自 LLVM-MinGW。
Cargo 构建 host build script 时请求 `-lgcc_eh` 与 `-lgcc`，LLVM-MinGW 无相应 GCC 库，故失败。
仅添加 gnullvm target 不解决 build script/proc macro 的 host 依赖。使用一致的完整工具链，不伪造或绕过运行库。

验收：原生 `cargo test --no-run` 和 release 构建成功；报告 host/target 与运行时依赖。

### R000-F02 · P1 · W1 · 静态发现：WouldBlock 会丢失保留的尾部

位置：`core/src/stream.rs` 的 `flush_pending`（约 232 行）、`flush_remain`（约 273 行）。

两者先 `take()` 缓冲，再对 `sink.write(...)` 使用 `?`。一旦短写之后的重试返回 WouldBlock/Interrupted，函数提前返回，尾部不再放回状态机。
这破坏了“已读取/已接受的字节仍由本层保管直到成功发出”的契约。

验收：新测试 `would_block_preserves_both_retained_tails`，以及 Interrupted、连续多次拒绝、最终恢复的字节一致性。
该测试已写入但尚未执行，不能把“预期失败”写成“已运行失败”。

### R000-F03 · P1 · W1 · 静态发现：旧 client-bound 尾部尚未排空时，新写会覆盖它

位置：`core/src/stream.rs::write_to_client`（约 263 行）。

`flush_remain` 可以仅推进部分旧数据；调用者仍立即写入新块，并可能用新块替换 `self.remain`。
新数据因此可能越过旧尾部，或旧尾部被遗失。

验收：`a_partial_client_retry_cannot_overwrite_the_previous_tail`，以及完整字节顺序断言。不要仅断言最终长度。

### R000-F04 · P1 · W1 · 静态发现：rx_holds 时仍提前从客户端取数据

位置：`core/src/tunnel.rs::service`，`let read = ... drain_client...`（约 422 行）。

是否 `!f.rx_holds` 的判断发生在 `drain_client*` 调用之后。这个调用已把新数据写进 `f.rx.window()`，可覆盖本来要重试的块；随后结果又可能因 rx_holds 被忽略。

验收：让后端主动背压，再持续输入不同字节块，恢复后每个字节按顺序到达；期间不提前消耗被保留块。
同时复核后端内部的密文队列确实会被 `flush` 驱动，不能只有 POLLOUT 兴趣而无实际排空动作。

### R000-F05 · P1 · W1 · 静态发现：半关闭早于数据排空，且 SS 会切回阻塞

位置：`io_util.rs::step`、`backend/ss.rs::shutdown_write`（约 359 行）、`tls.rs::shutdown_write`（约 172 行）、VMess 关闭路径。

当前 relay 忽略 flush/shutdown 结果便标记 ended；SS/TLS 的发送队列在非阻塞写失败后仍可能有尾部，却继续执行 FIN。
SS 关闭还把 socket 改回阻塞，这会让依赖非阻塞契约的共享 Tunnel 之后停在 read 上。

验收：队列满时结束写入，等可写后重试；结束记录只排队一次；FIN 之前字节完整；对端仍可回传；空转和阻塞均不发生。
此项尚不能被宣称为旧 SOCKS 初始挂死的根因，需单独复现其触发条件。

### R000-F06 · P2 · W1 · 静态发现：部分写持续发生时，relay Vec 的已消费前缀不会回收

位置：`core/src/io_util.rs::step`、`Half.pending` / `off`。

若每轮都有残留而从不完全排空，后续读取继续 extend 到 Vec 末尾；逻辑 leftover 可以有界，但存储着已消费前缀的 Vec 长度仍持续增长。

验收：持续部分写和流量输入下监控队列长度/容量，稳定在声明上限；完整顺序不变。

### R000-F07 · P1 · W3 · 静态发现：Windows TUN 自测仍运行 Unix 命令

位置：`core/src/main.rs::tun_selftest`（约 207 行）。

仍使用 `ifconfig` 与 Unix ping 参数。因此即使 Wintun 后端编译通过，`-tun-selftest` 也不是 Windows 验收工具。
新后端还需要验证 DLL/适配器/会话/借用包/等待事件的释放和错误路径。

验收：Windows 专用、可恢复的测试步骤；免权限测试和真实网卡实测分别记录；未运行的真网卡项不得填 PASS。

### R000-F08 · P2 · W2 · 静态发现：测试对端与解码器可能共享错误边界

位置：`core/scripts/interop/main.go::relayTo/writeRecord`；`cipher.rs::ss::Opener::payload_len`。

Go relay 使用 16*1024 的读块，并直接写出该长度；Rust 的发送端声明上限 0x3fff，接收端却没有对相同上限做检查。
因此两端互通可能掩盖超上限帧的问题。先明确协议版本的公开边界，再同时修量具与解析验证，并用 Xray 等独立实现核对。
另需检查 Go Trojan relay 的 EOF：两次 io.Copy 结束后没有明确转发对应 CloseWrite，某些等待 EOF 的 origin 会卡住。

验收：边界长度、非法长度和等待 EOF 才回复的 origin；测工具修复有独立证据，不通过放宽内核断言凑绿。

### R000-F09 · P2 · W1/W2 · 静态发现：入站成功回复早于实际 dial

位置：`core/src/inbound/socks5.rs::handshake`、`http.rs::handshake`、`inbound/mod.rs::handle`。

解析握手时已经回复 SOCKS success/HTTP 200，而真实后端建连发生在之后。连接失败时客户端会得到不真实的成功状态。
SOCKS 方法列表也未验证是否包含 no-auth。需要把解析、建连结果和回复语义对齐，并给握手长度/时间设置边界。

验收：对端拒绝连接、无共同认证方法、分段/流水线握手、无终止符头部；成功路径仍保留预读数据。

## 下一步

Devin 仅执行当前 `DEVIN_TASK.md` 的 W0。交付后按 W0 的验收范围复核，再安排 W1。
Codex 不继续代写内核；发现的实现问题通过本文件返回。

## 审核历史

- R000：初审；构建失败已实测；其余为可定位的静态发现；Windows 整体尚未验收。
