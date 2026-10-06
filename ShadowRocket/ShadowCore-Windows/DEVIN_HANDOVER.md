**HARD CODE**
**Remeber to fully "clone" PacketTunnel (Original ShadowCore), same performance, same speed, compact, as well as same stability and portability and migrability (i.e., port to Linux, macOS, android, HarmonyOS, etc), but in the advanced Rust language! Use as much IDA Pro MCP (py_val) to investigate as you can! DO SMART, PORT HARD!**
**END OF HARD CODE**

# ShadowCore-Windows — Devin 实施总交接

> 2026-09-20；交付给直接访问本机工作目录的 Devin。
> 用户最新决定：**全部在 `main` 工作；Devin 实现，Codex 计划与审核；每 5 分钟检查一次；工具链、缓存和临时文件放在项目内。**
> 本文件是实施路线，不代表功能已完成。当前 Windows 工作区是 **WIP，尚未编译通过**。

## 1. 启动指令：先读这里

你的项目根目录是：

```text
C:\Users\Cisco He\Desktop\Git\Patch\ShadowRocket\ShadowCore-Windows
```

Git 仓库根是上两层 `Patch`。唯一开发目录是 `ShadowCore-Windows`；`../ShadowCore` 是 Mac 项目，只读，不得在其中构建或生成文件。

按顺序读：

1. 本文件。
2. `coordination/DEVIN_TASK.md`：当前获准执行的工作包。
3. `coordination/REVIEW_FEEDBACK.md`：最新审核结论与稳定编号。
4. `coordination/REVIEW_PROTOCOL.md`：如何交付、等待审核和回应问题。
5. 只读参考 `../ShadowCore/SUPER_HANDOVER.md` §8、§9 和 `../ShadowCore/HANDOVER_WINDOWS.md`；`../analysis/PORT_SPEC.md` 的相关节。

不要一开始重读 2 万个反编译文件。按任务查询规格、符号索引和小范围 IDA 证据。
先完成 **W0：修复本机工具链组合并让 Windows 源码编译通过**，随后提交这一阶段的可复核结果。

## 2. 角色和文件所有权

| 角色 | 工作 | 写入位置 |
| --- | --- | --- |
| 用户 | 目标、范围、运行方式的最终决定 | 当前对话 |
| Devin | Rust 实现、回归测试、测试工具、构建、基准与修复 | `core/` 及任务明确允许的工程文件；`coordination/DEVIN_STATUS.md` |
| Codex | 分解任务、核对逆向证据、代码审核、独立复核 | 本交接、`coordination/DEVIN_TASK.md`、`REVIEW_FEEDBACK.md`、审核记录 |

Codex 已停止继续写内核实现。不要把现有 WIP 当成已经审核通过的参考答案。
Devin 不改审核结论或自行删除 findings；对不同意见附源码与实验，交由下一轮复核。

## 3. 目标怎样才算做到

目标是用 Rust 实现与 PacketTunnel 尽量接近的行为、架构和性能特征，并能在 Windows 原生运行。
“用 Rust”“函数名称相同”“测试通过”分别只是实现选择、索引和证据的一部分，不能单独证明等价。

每个模块都应形成这条证据链：

```text
原版函数/规范证据 → 行为契约与边界 → Rust 实现 → 独立对端/回归验证 → 资源与性能测量
```

具体要求：

- 记录半包、短写、背压、EOF、取消、坏认证、超时和资源释放的行为；不能只复现成功路径。
- 公开线协议要与独立实现互通。Xray、sing-box、Go 节点是测试对端，不是生产内核依赖。
- 避免稳态逐包分配、无界队列、重复加密、无条件可写监听和定时空转；任何优化都要有同口径 A/B。
- 可执行文件大小、运行时依赖、内存、CPU 和吞吐都属于交付结果。
- 当前尚不能声称“一比一”“比原版更快”“稳定性相同”。iOS arm64 二进制不能直接在 Windows 上做原生整机对照；缺少的实验必须明确标出。
- 按已有工程的学习与重实现边界工作，不把反编译文本粘贴成实现；用 Rust 表达已理解的契约。

## 4. 接手时的真实状态

### 4.1 独立代码树与 Git 状态

- 唯一开发目录是当前 `ShadowCore-Windows`；原 `../ShadowCore` 由 Mac 端维护。
- Windows 分离自 `bb4fe204f1f5feb60403683b9c8472cffe9b0cc5` 的源码及本轮 Windows WIP；77 个文件经过逐个 SHA-256 校验。
- 原 Mac 目录中属于本轮的改动已定向撤回；其构建目录、Windows 工具链和日志已迁入 Windows 项目。
- 用户已完成 main 的 push/merge，stash 已清空。当前 HEAD 以 probe 和 Git 为准，不再应用旧 stash。
- 分离前的补丁、文件快照和清单保留于 `.tools/migrations/windows-isolation/`；它们是审计资料，不能向 Mac 目录回放。
- Codex 每 5 分钟：备份 Windows patch → 拉取 Mac 更新 → 处理冲突 → 审核 → 提交 Windows 检查点并 push。
- Git 同步允许应用 Mac 端已提交的修改；禁止在 Mac 目录手工开发 Windows 功能或运行 Windows 构建。
- PacketTunnel、IDA 数据库和 `../analysis` 保持在共享证据目录，Windows 只读引用。

已知 Mac 补丁：`0a721def` 修复 pool 缓冲未排空及默认开关极性；`397fbe18` 推进 Fake-IP 反查和 hijack。
这些提交同步到同一 Git 仓库，不代表自动进入 Windows 独立代码树。Devin 应只读查看并在 Windows 目录内适配、测试。
详见 `coordination/MIGRATION_NOTES.md`。

### 4.2 继承的 Rust 功能

已有：SOCKS5/HTTP CONNECT、direct、SS AEAD、Trojan/TLS、VMess/VLESS；smoltcp、缓冲池、流状态机、队列；DNS/Fake-IP 和部分直连 UDP。

这些是“已有实现”，不表示本轮在 Windows 已验证。旧文档里 84、97 等测试数量都是旧快照；以新日志为准。
旧 Go 原型（根 `go.mod`/`cmd`/`internal`）已于 R084 退役删除；Rust 主实现始终是 `core/`。

尚缺或有明确限制：完整透明 TUN 的任意端口/真实 backlog、完善的非阻塞建连、DNS 加密传输与 TCP 回退、TCP 的 Fake-IP 反查、完整规则引擎、代理 UDP/UoT、多种传输与长尾协议、控制通道和 Lua。
这里描述的是当前本地实现；上面列出的远端补丁已推进其中一部分，正式立项前核对最新状态。

### 4.3 此轮已经写入、但未验收的 WIP

| 文件 | 改动意图 | 验证状态 |
| --- | --- | --- |
| `core/src/poller.rs` | Unix poll / Windows WSAPoll；指针宽度 SOCKET；Wintun 与 socket 共同等待 | 未编译/未运行 |
| `core/src/io_util.rs`、各 backend、`tls.rs` | `Stream::poll_socket()`；让 Windows 共用单线程双向 relay | 未编译/未运行 |
| `core/src/tun/wintun.rs` | 动态加载 DLL；适配器/会话/包所有权；队列满映射背压 | 对过官方头文件，未编译/未上真网卡 |
| `tun.rs`、`net.rs`、`tunnel.rs` | Unix fd 与 Windows HANDLE 分开；接入 socket/UDP 等待 | 未编译/未运行 |
| `core/src/stream.rs` | 新增两条背压回归测试；**原缺陷还没有修复** | 未运行；预期会暴露问题 |
| `cipher.rs` | Windows CPU 时间改用 GetProcessTimes | 未编译/未运行 |
| `core/scripts/windows-env.ps1` | 项目内工具和缓存配置 | 环境变量路径已检查，host/target 组合有下述问题 |
| `core/scripts/native_gates.py`、`test-windows.ps1` | 原生测试、互通、并发请求和大载荷验证入口 | 脚本草案，未完成验收 |
| `Cargo.toml`、`Cargo.lock` | Windows API bindings | 已下载，未完成构建 |

### 4.4 已实测的构建阻塞：先处理它

已安装的 Rust **host 是 `x86_64-pc-windows-gnu`**，而环境脚本把 target 指向 `x86_64-pc-windows-gnullvm`，C 工具链是 LLVM-MinGW。
Cargo 的 build scripts / proc macros 仍按 **host** 构建；因此只装 gnullvm target 并不能解决 GNU host 需要 GCC runtime 的问题。

实际命令：

```powershell
# 从 ShadowCore-Windows 根目录运行
. .\core\scripts\windows-env.ps1
cargo test --manifest-path .\core\Cargo.toml --no-run -j 1
```

实际结果：exit 101，依赖的 build script 链接时报：

```text
lld: error: unable to find library -lgcc_eh
lld: error: unable to find library -lgcc
error: could not compile `getrandom` (build script)
```

原始日志：`core/artifacts/review-r000/build.log`。
此时尚未走到 ShadowCore 源码检查，**不代表源码没有其他编译错误**。

优先方案：在项目内安装完整的 `1.98.1-x86_64-pc-windows-gnullvm` host 工具链，令 host、target、C 编译器、链接器和 unwind runtime 一致，并修正环境脚本。
也可选择完整 GNU + 实际 GCC，但不能把缺少的库伪造为空库，不能靠复制不匹配的运行库掩盖 ABI 问题。
完整 MSVC 方案需要真实 C++/SDK 环境；当前 VS 没有这些组件，不能假定它能用。

## 5. 工具链与缓存：全部留在项目内

已准备：

| 工具 | 项目内位置 | 已确认 |
| --- | --- | --- |
| rustup/cargo | `.tools/cargo/bin` | cargo 1.98.1 |
| Rust | `.tools/rustup` | rustc 1.98.1；GNU host；已安装 gnullvm target、rustfmt、clippy |
| LLVM-MinGW | `.tools/llvm-mingw-20260908-ucrt-x86_64` | clang 23.1.1 |
| Go | `.tools/go` | go1.27.1 windows/amd64 |
| Xray oracle | `.tools/peers/xray/xray.exe` | 26.3.27 |
| sing-box oracle | `.tools/peers/sing-box-1.14.1-windows-amd64/sing-box.exe` | 1.14.1 |
| Wintun ABI 参考 | `.tools/wintun.h` | 来自官方 wintun 仓库的公开头文件；DLL 尚未准备 |
| 下载器和缓存 | `.tools/fetch.py`、`.tools/downloads` | 下载器是本次临时辅助，不是完整 bootstrap 交付 |

Rustup 安装用了 `--no-modify-path`；没有全局安装 Rust，也没有更改机器/用户 PATH。
已核对的环境根：

```text
CARGO_HOME       = <项目>\.tools\cargo
RUSTUP_HOME      = <项目>\.tools\rustup
GOPATH           = <项目>\.tools\gopath
GOCACHE          = <项目>\.tools\go-cache
GOENV            = <项目>\.tools\goenv
TEST_TELEMETRY_DIR= <项目>\.tools\go-telemetry
TEMP / TMP       = <项目>\.tools\tmp
```

`GOTELEMETRYDIR` 是 Go 的只读输出变量，设置同名环境变量无效；脚本已改用 Go 自身测试使用的 `TEST_TELEMETRY_DIR` 并核对实际路径。
不要改 `$HOME`、`$CODEX_HOME` 或系统设置来安装工具。已有系统 Python/Git 可以调用，新增包或工具仍放项目内。

已验证下载 SHA-256（用于重新取工具时核对）：

| 文件 | SHA-256 |
| --- | --- |
| rustup-init.exe | `6f4bef66261261fcb43131be8720bab817d403a09edec7455c371974b90bdb7e` |
| LLVM-MinGW zip | `1bcf74d06b724aeecaa6412ca85f5b26fb1da770e7cdcefa9263c9c5c3ad34b6` |
| Go windows-amd64 zip | `a3911b5e0e1b1053f25ed0675f4c1c6aad1e2bfcf253df2b9be4caabd2edd95d` |
| Xray Windows zip | `d004c39288ce9ada487c6f398c7c545f7d749e44bdfdd59dbc9f865afba4e1ad` |
| sing-box Windows zip | `5197f16d492d93202dc623622149a6ed040f8eca263128f91d603f2b901baa89` |

## 6. IDA / MCP 证据入口

当前 PacketTunnel 已在 IDA 打开：`http://127.0.0.1:13337/mcp`；工具名是 **`py_eval`**。
连接检查已成功：`auto_analysis_ready=true`、`hexrays_ready=true`。
IDA 报告 imagebase `0x100000000`，输入 SHA-256：

```text
973b3142b0e859296f6f3873cbc911a88883999cf5f830cf5a0105855a67c176
```

当前 IDB 有 48,901 个函数，已有语料索引写的是 20,093 个函数；统计口径不同，不能仅据数量判定“语料全部覆盖”。

已通过 `py_eval` 核对地址和名称：

| 地址 | 入口 | 本轮证据 |
| --- | --- | --- |
| `0x100104c94` | `-[DLWPacketTunnelProvider translateAndWritePackets:withProtocols:]` | 符号匹配 |
| `0x10017d358` | `-[DLWTcpStream initWithTCP:host:maxReadLength:flags:]` | 符号匹配 |
| `0x1001811e4` | `-[DLWTcpStream processLocalData:]` | 已反编译；旧 pending 在新数据之前处理，背压时保留数据 |
| `0x1001bce04` | `-[DLWSSBackend backendWriteData:]` | 已反编译；按输出容量准备缓冲、转换、移交所有权 |
| `0x10010ea00` / `0x10010ec78` | AEAD 相关 helper | 地址、名称与旧交接对应 |

最小复核方式：

```python
import ida_hexrays, ida_name
ea = 0x1001811e4
print(hex(ea), ida_name.get_ea_name(ea))
print(str(ida_hexrays.decompile(ea)))
```

方法：先写清要核对的行为，再查相关入口/调用者/被调函数和结构体。反编译器的类型、变量名和伪代码是线索；关键分支必要时对汇编和调用关系复核。
没有实际对照过的点写“推断”或“待验证”。不批量改 IDB，不重跑整夜采集，不把“能反编译”当成“已恢复实现”。

## 7. 分阶段实施与验收

### W0 — Windows 原生构建可复现（现在执行）

处理 host/target 工具链错误，接着修复新 Windows 代码实际出现的编译错误。
增加/整理可重复的项目内 bootstrap；校验路径带空格、版本和缓存根；环境脚本重复加载应可控。
Wintun 的外部函数签名、句柄宽度、动态库错误路径必须过源码审查。

验收：`cargo test --no-run` 与 `cargo build --release` 成功；`-version` 可运行；明确运行时 DLL 依赖。
此阶段不声称所有测试通过，已知背压测试可能仍为红；逐条记录实际结果。

### W1 — 数据完整性、背压和关闭契约

先逐条处理初审 `R000` 的 P1 项：

1. `flush_pending` / `flush_remain` 在 WouldBlock、Interrupted 时保留原缓冲与游标；新数据不得超车。
2. `Tunnel::service` 在 `rx_holds` 时不得提前读新数据覆盖保留块；后端内部密文必须被 flush 驱动。
3. 半关闭必须等待全部已接受的数据和协议结束记录发出；可重试、幂等；不能把事件循环中的 socket 改回阻塞。
4. relay 的已消费前缀要被合理回收，防止长时间部分写造成 Vec 容量持续增长。
5. 只监听有意义的可写事件；失效 socket、错误事件和等待失败不能造成无限空转。
6. SOCKS/CONNECT 错误与成功回复应反映真实建连结果；无认证方法不可错误接受；握手缓冲和等待需要边界。

验收要覆盖：短写→WouldBlock→恢复、双向半关闭、发送队列满时 EOF、对端复位、分段握手、持续背压下内存有界。
先证明回归测试在旧逻辑失败，再证明修复后成功；保留失败和成功的日志。
不要把这些静态发现直接说成旧 SOCKS 挂死的根因，那个问题要单独复现和归因。

### W2 — 独立互通与测试工具可信

完善 `native_gates.py`，让它在 Windows 原生执行；不能把 WSL 的结果写成 Windows 原生结果。
验证 direct、SS 两个 AEAD 家族、Trojan 明文/TLS、VMess/VLESS、DNS 与内存 TUN。
覆盖常规、流水线、碎片化握手，至少 16 并发与 2 MiB 双向载荷，响应体完整验证。

Go peer 本身也有待审问题：SS 输出块可能到 16,384 字节，而当前公开帧上限契约是 16,383；Trojan relay 的 EOF 转发也需复核。
原 Rust 解码器允许大于该上限的长度，故“自己两端都通过”不能证明边界正确。先核对协议，再用 Xray 等独立实现互证，不能同时放宽两端来凑绿。

验收：所有适用测试实际执行；测试过滤匹配数量正确；错误 CA/SNI 必须拒绝；缺失 peer 明确 SKIP，不能计为 PASS。
任一请求超时须保留配置、对端日志、内核日志、阶段和复现条件；不按机器负载直接归类为 flake。

### W3 — Windows TUN 真实收发和系统集成

完成 Wintun 可选 DLL 的准备、版本/架构检查和加载失败诊断。
当前 `main.rs` 的 `tun_selftest()` 仍调用 `ifconfig` 和 Unix ping 参数，必须新增 Windows 路径；不能因新建了一个后端文件就宣布 TUN 完成。

要证明：借用包在下次接收/退出时恰好释放一次；会话早于 DLL 释放；借用的读事件不被 CloseHandle；发送队列满时保留包并重试。
对 Windows 共同等待的注册、重置、解除、丢失唤醒、FD_CLOSE/FD_WRITE 情况做真实 socket + event 测试。

网卡/IP/路由实验只针对明确测试接口和测试前缀，提供可复核的配置、退出与恢复步骤。
出站节点不能被路由回隧道。没有管理员执行条件时，把真实网卡项标为未验证，其他免权限测试继续推进。
不要擅自改变用户的全局代理、默认路由、防火墙或证书存储。

### W4 — 可靠基准与体积收口

先固定量具，再优化。每次构建被测二进制，记录版本、commit、源码指纹、SHA-256、完整配置和真实 exe 路径。
在同一机器、同一次运行内测 direct / ShadowCore / Xray / sing-box；各家使用相同 cipher、目的端、流量和代理层级。

最小矩阵：1 与 16 并发；AES-256-GCM 与 ChaCha20-Poly1305；上传和下载；裸 TCP 与 HTTP 分组；每格预热后至少 3 次，报告原始值与中位数。
指标：吞吐、TTFB 分布、CPU 秒/GiB、Windows Working Set/Private Bytes/峰值、线程/句柄数、exe 与必需运行时依赖总大小。
不让多份 benchmark 并行，不用仅 64 KiB 的短传输推断持续吞吐，不把压缩包大小与可执行文件大小比较。

先形成 Windows 首个正确版本的基线 B0，再做 A/B：缓冲/记录批量、加密热路径、拷贝、syscall、线程形态、LTO/strip、依赖 feature。
优先目标是接近同场景最佳吞吐和延迟，同时保持低资源使用；没有实测前不许把 Mac 的数值变成 Windows 验收阈值。
超过测量噪声的回退必须解释和修正；不要通过删除目标功能、禁用认证、忽略错误或缩小负载换得漂亮数字。

### W5 — 补齐架构差异与上层功能

基础验收通过后，沿 `KERNEL_PLAN.md` 推进，每次只交付一个可验证工作包：

- TCP：真正的任意目标端口与 backlog；同步 dial 不阻塞全局 poll；明确 smoltcp 与原版 lwIP 的行为差异。
- DNS/Fake-IP：UDP 截断→TCP、缓存/TTL、TCP 反查；再做 DoT/DoH/DoQ、HTTPS/SVCB/ECH。
- 规则：先定义优先级与匹配语义，再实现内存结构/数据库/trie/MMDB 路径。
- UDP：直连会话、错误/超时、IPv6/分片边界；后端 UDP 封装与 UoT。
- 传输/扩展：TLS、WebSocket、HTTP/2、链式、多路复用、QUIC 系协议、控制通道和 Lua，逐个核对原版契约与独立对端。

注册了 28 个后端名字不等于实现了 28 个协议。建立“已实现/已互通/已压测/缺失”四列矩阵，未支持配置要明确拒绝。
不为缩小差距而一次重写整个内核或导入完整第三方 core；确需替换 TCP 栈或引入大运行时时，先交设计说明和测量依据供审核。

## 8. 每轮交付内容

在 `coordination/DEVIN_STATUS.md` 按协议交付：工作包、改动摘要、源码指纹、HEAD、对应 finding、运行命令、退出码、日志路径、未验证项和下一步。
READY 后保持代码稳定，或明确撤回为 WORKING。审核只对精确的代码状态有效。

当前没有原版 Windows 性能、真实 Wintun 收发或 Windows 全套测试的通过证据。
代码、门禁和报告都须能独立复现；“应该可以”“从原版学到了”不是验收结果。

## 9. 工程纪律

Git 同步、patch 备份与推送按最新 `coordination/REVIEW_PROTOCOL.md` 执行；Devin 不与审核官并行改 Git 状态。

- **只在当前 `main` 和当前目录工作**。不要创建 worktree/分支，Devin 不并行执行 Git 写操作；审核官按用户授权同步和推送，禁止 rebase/force push。
- 有需要同步的上游变化时记录提交与冲突范围，不覆盖用户或 Mac 端的新工作。
- 只添加明确文件；不 `git add -A`；测试、构建、工具下载、IDA 原始文件不入提交。
- 源码变更应围绕当前工作包；不要顺手全仓库格式化或动历史遗留代码。
- 不禁用失败测试、不扩大容差掩盖缺陷、不用常量返回制造通过；测试工具的修正要独立说明。
- 配置/密码/流量都使用本地测试值；基准不依赖真实代理账号。
- 删除/移动先验证绝对路径在项目内；不删除仍被 IDA 打开的数据库工作文件。
- 不启动额外 AI、长期任务或反复全量分析。遇到方向性问题先把证据写给审核者。

## 10. 给 Devin 的简短启动提示

```text
你负责直接在 C:\Users\Cisco He\Desktop\Git\Patch\ShadowRocket\ShadowCore-Windows 的 main 上实现和修复 ShadowCore Windows 原生 Rust 版。
先读 DEVIN_HANDOVER.md、coordination/DEVIN_TASK.md、REVIEW_FEEDBACK.md 和 REVIEW_PROTOCOL.md。
当前代码是未验收 WIP；先做 W0，修复 GNU host + LLVM-MinGW 的链接错误，完成 Windows 原生源码编译。
所有工具链、缓存和临时文件都留在项目内，不改系统 PATH，不创建分支，不覆盖现有改动。
你写实现，Codex 每 5 分钟通过 Markdown 审核。完成当前工作包后按 DEVIN_STATUS.md 交付源码指纹、命令、退出码、日志和未验证项，标记 READY_FOR_REVIEW。
收到 CHANGES_REQUESTED 后按 finding ID 修复并再次交付；未通过的阶段不要说完成。先按当前工作包开工，无需为常规实现选择反复向用户确认。
```
