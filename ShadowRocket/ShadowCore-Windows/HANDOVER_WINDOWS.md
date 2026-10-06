# HANDOVER — 在 Windows 上重建同一套工程与门禁（ShadowCore / 逆向侧）

> 面向：在另一台 Windows 机器上把 `ShadowRocket/` 这套学习工程搭起来、编译、跑通同样的验收门禁，
> 并继续 `ShadowCore`（Rust 自研内核）与逆向侧的复现。
> 本文件与 `SUPER_HANDOVER.md`（权威滚动交接）内容不重复：**那份讲状态与坑，这份讲"在 Windows 上怎么落地"**。
> 边界：逆向对象是第三方 iOS 代理引擎的二进制，只做**个人学习 / 架构理解**，**不搬代码、不复制私有常数、不分发二进制与语料**。

---

## 0. 一分钟摘要：Windows 上能做什么、不能做什么

> 下表 `scripts/` 路径指 **`core/scripts/`**；原型时代的顶层 `scripts/smoke.sh`
> 已随 v0.1 Go 原型在 R084 删除。

| 能力 | Windows 原生 | 说明 |
|---|---|---|
| `cargo test`（当前 97 passed / 0 failed / 12 ignored） | ⚠️ 需先改四处 | 纯 Rust + ring/rustls；但**当前有四处未加 `cfg` 的 unix-only 代码**会让 Windows 构建失败，见下一节 |
| `scripts/smoke.sh`（SOCKS5 + HTTP CONNECT） | ✅ 需要 UNIX shell | 脚本要 `bash` + `python3`；用 WSL2 或 Git Bash |
| `scripts/tun.sh`（TUN 合同 + 内存 loopback） | ⚠️ 只有 loopback 段 | `tun::open()` 在非 macOS/iOS/Linux/Android 上**明确返回 `Unsupported`**，不是假装成功 |
| `scripts/interop.sh` 的 SS / 明文 Trojan 段 | ✅ 需要 UNIX shell | 走 `pipe`（见下） |
| `scripts/interop.sh` 的 **Trojan over TLS** 段 | ❌ **Windows 上会失败** | `poll_pipe` / `RelayPool` 都是 `#[cfg(unix)]`；Windows 上没有 `raw_fd`，TLS 会话又不能一线程一个方向（会死锁）→ `inbound::relay` 走"精确拒绝"分支。要修就得加 Windows 版 `WSAPoll` 中继 |
| 真 TUN 代理（透明代理） | ❌ 未实现 | 需要新增 **Wintun** 后端；`src/tun.rs` 已留好位置与 `Unsupported` 兜底 |
| 三方跑分（ShadowCore / Xray / sing-box） | ✅ | 三者在 Windows 上都能跑 SOCKS 口径；`direct` 基线同法 |

一句话：**Windows 是"能编译 + 能跑 SOCKS 侧"的宿主，不是 ShadowCore 的目标平台**（目标平台是 macOS / iOS / Linux / Android）。
想要 Windows 上的真 TUN 代理，唯一正解是补一个 Wintun 后端，第 6 节给了接口与步骤。

---

## 0b. Windows 原生构建的四处阻塞点（静态审计，**未实测**）

以下是通读源码找出来的、会让 Windows 第一次 `cargo build` 直接失败的地方。判据是：`std::os::fd::RawFd` / `AsRawFd` 只在 Unix 与 WASI 上存在，Windows 要用 `std::os::windows::io::{RawHandle, AsRawHandle}`，所以**没有 `#[cfg(unix)]` 保护的用法就是编译错误**。

| 位置 | 问题 | 修法 |
|---|---|---|
| `src/tun.rs:13` | `use std::os::fd::RawFd;` **无条件导入** | 改为在 `#[cfg(unix)]` 下导入；或改用 `cfg_if` 分平台别名 |
| `src/tun.rs:41`、`src/tun.rs:430` | `TunDevice::raw_fd(&self) -> Option<RawFd>` 与 `set_nonblocking(fd: RawFd, on: bool)` 无条件 | 该 trait 方法本身就需要分平台：Windows 应返回一个**可进等待集的句柄**（Wintun 读等待事件），而不是 fd |
| `src/tunnel.rs:120` | `Tunnel::raw_fd()` 返回 `Option<std::os::fd::RawFd>`，未 gated | 同样分平台；`poll_set`/`wait` 也要跟着分 |
| `src/net.rs:73`、`src/net.rs:304` | `Net`/`TunLink` 的 `raw_fd()` 未 gated | 同上 |

另外一处是**测试专用**、但会让 `cargo test` 在 Windows 上编译不过：`src/cipher.rs` 里新增的 AEAD CPU 基准用了 `libc::getrusage` / `libc::rusage`（Unix 专有）。
它不在数据路径上，加个 `#[cfg(unix)]` 或换成 Windows 的计时 API 即可。

两点声明：
1. 这四处是**读代码得出的**，没有在 Windows 上编译验证过 —— 因为 `ring` 会为目标平台编译 C/汇编，本机（macOS）没有 Windows C 工具链，无法交叉验证。请以你在 Windows 上的第一次 `cargo build` 输出为准。
2. 这些修完也不等于 Windows 就完整可用：见第 0 节的表格（TUN 本来就要补后端，TLS 入站中继在 Windows 上仍会被精确拒绝）。

---

## 1. 环境准备（按顺序）

1. **Rust**（必须带 C 工具链，因为 `ring` 会编译 C/汇编）
   - 装 `rustup-init` → 工具链选 `stable-x86_64-pc-windows-msvc`
   - 装 **Visual Studio Build Tools**，勾选「使用 C++ 的桌面开发」（提供 MSVC 链接器与 `cl.exe`）
   - 验证：`rustc -V` / `cargo -V`
   - 参考版本（本仓库实测过的）：`cargo 1.98.1` / `rustc 1.98.1`
2. **Go 1.27.1** —— `scripts/interop/` 与 `scripts/kat/` 是独立实现，用来做**跨实现互证**（这是本工程正确性的主要证据来源）
   - 验证：`go version`
3. **Python 3** —— 多个脚本用它取空闲端口、算中位数、起 origin
   - Windows 上 `python3` 可能不存在（只有 Microsoft Store 别名）→ 要么在 WSL 里跑，要么保证 `python3` 能直接调用
4. **UNIX shell + make**（二选一）
   - 推荐 **WSL2**（Ubuntu）：`make` 与 `bash` 都齐，脚本零改动
   - 或者 **Git for Windows**（自带 Git Bash）+ `make`（`choco install make` 或 mingw32-make）
   - 不想装也行：第 4 节给了四条不依赖 `make` 的等价命令
5. **git** —— 提交纪律见第 7 节
6. **可选**：`xray` 与 `sing-box`（跑分用），`IDA Pro 9.x`（逆向侧用）

---

## 2. 拿到工程：仓库里有什么、什么必须自己重建

`ShadowRocket/` 是唯一允许改动的目录。其中**故意不入库**（见 `.gitignore`，别删这条规则）：

| 路径 | 体积 | 为什么不在库里 |
|---|---|---|
| `binaries/` | ~153 MB | 逆向对象二进制 |
| `analysis/.ida-mcp/` | ~86 MB | IDA 语料（20093 个函数） |
| `unpacked/` | ~49 MB | 解包出的 app |
| `*.tipa` / `*.ipa` | ~23 MB each | 安装包 |

所以在新机器上：

- **代码、规格、脚本、测试**：`git clone` 就有，直接可用。
- **语料（`.ida-mcp/`）**：需要**自己重采**（第 5 节），或者把已有的语料目录手工拷过去（不要进 git）。
- **二进制（`binaries/`）与解包产物**：需要自己合法获取并只用于本人学习；**不要**提交、不要分发。
- **`analysis/PORT_SPEC.md`（1045 行）等规格文档在库里**：这是整个复刻工作的依据，先读它。

---

## 3. 工程结构（改代码前先认路）

```
ShadowRocket/
  .gitignore                     # 忽略上面那些大文件（勿删）
  analysis/                      # ★ 逆向规格（证据链）
    PORT_SPEC.md                 # ★ §2 数据面 / §3 控制面 / §4 常量 / §6 深水协议
    PORT_CHECKLIST.md  BACKENDS.md  CLASSES.md  EXEC_SUMMARY.md
    .ida-mcp/                    # 语料（不入库）
  ShadowCore/
    SUPER_HANDOVER.md            # ★ 权威滚动交接（§4 commit 清单 / §6 阶段状态 / §8 下一步 / §9 坑）
    KERNEL_PLAN.md               # ★ F1–F9（地基）+ U1–U8（上层）+ 验收门 G0–G4
    HANDOVER_WINDOWS.md          # ← 本文件
    scripts/bench.sh             # 三内核跑分（ShadowCore / Xray / sing-box）
    core/                        # ★ Rust crate（bin: shadowcore）
      Makefile                   # make test = check + smoke + tun + interop
      src/
        main.rs      CLI：-version / -gen-config / -config / -tun-selftest / -tun-loopback
        config.rs    JSON + key=value；TunConfig；sni= / cert=
        cipher.rs    AEAD trait、ring 引擎、SS 记录封装、派发表、KAT
        backend/     mod.rs（28 类型注册表 + build_chain 深度 9）、direct.rs、ss.rs、trojan.rs
        io_util.rs   Stream/Conn/pipe/poll_pipe + Relay（中继状态机）
        relay_pool.rs  RelayPool（多连接共用事件循环，**默认关闭**）
        tls.rs       rustls 封装（钉 CA、同步握手）
        net.rs       smoltcp 用户态 TCP/IP
        stream.rs    F5 流 FSM（位掩码、gen-tag、延迟 ACK）
        buf.rs       F4 池化引用计数缓冲
        queue.rs     F6 串行队列 + 合并定时器
        tun.rs       F2 TUN 抽象（macOS utun / Linux tun / 其他平台 → Unsupported）
        tunnel.rs    TUN→smoltcp→F5→backend 装配 + 等待集
        inbound/     mod.rs / socks5.rs / http.rs
      scripts/       smoke.sh  tun.sh  interop.sh  interop/main.go  kat/main.go
```

---

## 4. 构建与验收（Windows 上等价跑四道门禁）

有 `make` 时：

```bash
cd ShadowRocket/ShadowCore/core
make test          # = cargo test + scripts/smoke.sh + scripts/tun.sh + scripts/interop.sh
cargo build --release   # 应为 0 warning
```

没有 `make` 时，四条等价命令（**这就是 `make test` 的全部内容**）：

```bash
cd ShadowRocket/ShadowCore/core
cargo test                  # 期望：97 passed / 0 failed / 12 ignored（数字随测试增减而变）
bash scripts/smoke.sh       # 期望：[smoke] ALL PASS
bash scripts/tun.sh         # 期望：[tun] ALL PASS（非 root 只跑免权限段）
bash scripts/interop.sh     # 期望：[interop] ALL PASS（Windows 上 TLS 段会 FAIL，见第 0 节）
```

跑分（不需要 root）：

```bash
cd ShadowRocket/ShadowCore
SIZE_MB=64 RUNS=3 bash scripts/bench.sh
# 单格：SIZE_MB=64 RUNS=3 CONNS_LIST="16" CIPHER=aes-256-gcm bash scripts/bench.sh
```

需要 root / 管理员权限、**必须你自己手动跑**的两项（AI 会话跑不了）：

```bash
# macOS/Linux 上：真机读包验收
sudo target/debug/shadowcore -tun-selftest
sudo target/debug/shadowcore -config /path/to/config-with-tun-section
```

**跑分前先确认机器是空的**：`uptime`。本工程的教训是——同机并行跑两份 benchmark 时，load 会从 7 冲到 65，
一个在受控 A/B 里能跑 ~900 MB/s 的内核在三方跑分里只剩 21 MB/s，看上去完全像"代码引入了 20 倍回归"。
而且 `bench.sh` 是**逐行顺序**跑各家，负载尖峰永远砸在**第一行**（也就是 `direct` / `ShadowCore`）上。
**只可在同一次运行内横向比较；跨运行的绝对值没有意义。**

---

## 5. 逆向侧的复现（语料怎么来）

规格不是猜出来的，是从二进制里挖出来并交叉核对的。复现路径：

1. 从 IDA MCP 开始：端点 `POST http://127.0.0.1:13337/mcp`（HTTP JSON-RPC）。
   安装与排错见仓库外的 `MCP/IDA_Pro_MCP_安装指南.md`。
2. 采集脚本与客户端都在 `analysis/.ida-mcp/`：
   `idamcp_client.py`（含 `wait_ready`）、`worker.py`、`run_inida_loop.py`、`inida_*.py`。
   整夜无人值守采集：`python3 .ida-mcp/run_inida_loop.py`，直到 `done=0`（稳态即采完，本工程为 20093 个函数）。
3. **坑（已踩过）**：`entity_query` 默认只回 100 条，要分页；`auto_analysis_ready` 未就绪时采集会**固化半成品**，
   所以必须先等就绪；`sample <name> 1` 前要杀掉同名僵尸进程，否则采样到旧进程（栈里会出现已删除的函数）。
4. 产出与核对：语料 → `PORT_SPEC.md`（§2 数据面 / §3 控制面 / §4 常量 / §6 深水协议）→ `PORT_CHECKLIST.md`。
   `BACKENDS.md`（28 后端类 / 483 方法）已与语料逐项核对零差异。
5. Fidelity 口径（`KERNEL_PLAN.md §0`）：**架构等价 + 线协议互通 + 性能特征对齐**；
   **不追求**逐行一致、**不复制**私有常数（例如作者 `#`/`%`/`&` 三个内部 cipher 变体就刻意留作 pending）。

---

## 6. 若要在 Windows 上做真 TUN 代理：补一个 Wintun 后端

`src/tun.rs` 已经按平台分好了位置，新增一个 `cfg(windows)` 模块即可，不要改现有三个平台的分支：

- 现有 gating：`cfg(any(macos, ios))` → utun；`cfg(any(linux, android))` → `/dev/net/tun`；
  `cfg(not(any(macos, ios, linux, android)))` → `open()` 返回 `Unsupported`（把 Windows 从这个兜底里移出去）。
- 需要实现 `trait TunDevice`：`name` / `recv` / `recv_into` / `send` / `raw_fd` / `set_nonblocking`。
- 依赖 `wintun.dll`（与架构匹配）与 `WintunCreateAdapter` / `WintunStartSession` /
  `WintunReceivePacket` / `WintunSendPacket` / `WintunAllocateSendPacket` / `WintunReleaseReceivePacket`。
- `raw_fd` 要返回一个能进等待集的句柄（Wintun 会话的 `WintunGetReadWaitEvent`），否则 `tunnel.rs` 的等待集
  就只剩超时可用——这正是 macOS 那一侧花了一整个提交（`e6a0da2`）才去掉的"每响应 10ms 延迟地板"。
- 路由：必须保证**出站服务器地址不进隧道**，否则会自环。macOS/Linux 侧同样的问题，本工程尚未做真机验收。
- Windows 上 `send` 同样会因为队列满而失败：**绝不能吞掉 `send` 的错误**（`TxToken` 一旦给出，
  smoltcp 就认为包已发出，吞错＝静默丢包，只能等 RTO 重传）。正确做法是暂存 + 下次先冲 + 冲不掉返回背压。

同时若想让 **Trojan over TLS 在 Windows 上也能用**，需要补一个基于 `WSAPoll` 的"共享/单线程中继"：
`io_util.rs` 里的 `poll_pipe` / `Relay` / `relay_pool.rs` 目前整体是 `#[cfg(unix)]`，Windows 上没有
`Stream::raw_fd`，`inbound::relay` 会走"精确拒绝"那条分支（宁可明确报错也不装作成功）。

---

## 7. 硬性约束与提交纪律（违反即返工）

1. **只允许修改 `ShadowRocket/` 目录**；仓库里其他工程（`PD/`、`PLECS/`、`NeetAndAngel_iOS/`、`iPadVM/` …）一律不碰。
2. Git：**只 `git add ShadowRocket/...` 明确路径**，绝不 `git add -A`；commit message **英文 ASCII**；
   **绝不 force push**；定时提交备份。
3. **不入库大文件**：`binaries/`、`unpacked/`、`analysis/.ida-mcp/`、`*.tipa`、`*.ipa`（`.gitignore` 已忽略，勿删规则）。
4. **禁止用 shell `rm` 删源码**；删除前先验证完整。
5. **不要停止对话 / 保持推进**。
6. **性能与体积是验收维度本身**：要"和原作者一样的性能 + 一样的 compact"。
   任何"能跑通但慢一倍 / 多吃 10 倍内存"的实现**不算达标**。
7. **性能对比口径**：同 cipher、**同一次运行内**横向比较；报告必须写清口径与**未实测边界**。
8. 每步收尾：`make test` 全绿 → 英文 commit（只 add 明确路径）→ 更新 `SUPER_HANDOVER.md` 的 §4/§6/§8。

---

## 8. 当前进度与断点（截至本文件写入时）

- **已完成并逐项验收**：F1 骨架 → F2 TUN 抽象 → F3 smoltcp 用户态 TCP/IP → F4 池化零拷贝缓冲 →
  F5 流 FSM → F6 串行队列 + 合并定时器 → F7 后端注册表 + cipher 统一派发 → F8 配置/CLI →
  F9 属性测试与一键门禁（三内核**真 TUN** 对比仍待 root）。
  上层：**U1**（SS 全 AEAD，与 Go 独立实现三层互通 + Go 生成 KAT）、**U2**（Trojan 帧 + Trojan over TLS）。
- **最近两个提交（性能收口的前两步）**：
  - `4e32152` refactor：把 `poll_pipe` 的中继状态机抽成 `io_util::Relay`（纯重构，行为不变）。
  - `8740402` feat：worker pool `relay_pool.rs`，**并测出它更慢**——受控 A/B `bench_relay_shapes`
    （同一进程内交替两臂）给出 **pool/poll_pipe = 0.81（1 连接）/ 0.71（16 连接）**。
    → 因此 **`poll_pipe` 仍是默认**，pool 收在 `SHADOWCORE_RELAY_POOL=1` 后面。
- **因此"16 连接落后 Xray"的收口点不在线程数**（16 连接下 16 条 `poll_pipe` 线程比 4 个 pool worker 快 41%）。
  下一步候选见 `SUPER_HANDOVER.md §8`：① `SsStream::read` 每趟只返回一条记录（≤16383B），瓶颈可能是
  **每趟的字节数**而不是线程；② 单连接 TTFB / 握手路径；③ 跑分量具本身。
- **仍未做**：U2 的 VMess/VLESS；U3 DNS + Fake-IP；U4 规则四源；U5 链式传输；U6 UDP；U7 控制通道；U8 Lua。
- **需要 root、必须你手动跑**：`sudo target/debug/shadowcore -tun-selftest`；以及真 utun 下的三内核对比。

---

## 9. 先读这几条坑，能省一天

- **先怀疑量具，再怀疑被测。** 本工程一次"偶发丢包"最终定性为**量具问题**：测试用 `received.len() >= BODY.len()`
  当退出条件，而 98 字节的响应头本身就比 23 字节 body 长 → 循环在 body 到达前就收工，报出一个不存在的丢失。
- **bench 必须每次重建被测二进制**，否则会静默测到旧二进制。
- **别在跑分进行中跑另一份跑分**（第 4 节）；跑分前看 `uptime` 与 `pgrep -fl 'bench|sing-box|xray|shadowcore'`。
- **对比两行数字前先确认它们在比同一件事**：曾有一行"ring 原生 API"比出货路径慢，只因它每轮多一次 16KiB 拷贝。
- **`pipe()` 不传播半关闭会死等**；**TLS 会话是一对象一锁**，一线程一方向会死锁 → 判据是"能否被两线程各持一半"。
- **非阻塞 socket 上分帧必须自己缓冲**；`read_exact` 半路遇 `WouldBlock` 会丢半条记录并串帧。
- **TUN 封装层绝不能吞 `send` 错误**（见第 6 节）。
- **对二进制帧别用 `from_utf8_lossy` 做断言**（端口 `0xbb` 会变 3 字节 U+FFFD，偏移全错）。
- **`cargo fmt` 会重排整个 crate**（不是只格式化你改的文件）：要么单独提一个 `style:` commit，要么别在中途跑。
- **`cargo test` 的过滤串会互相撞名**，且过滤参数只接受一个位置参数。
- 完整清单（约 40 条）见 `SUPER_HANDOVER.md §9` —— **接手前请通读那一节**。

---

## 10. 接手第一步

```bash
cd ShadowRocket/ShadowCore/core
make test          # 期望：cargo 97 passed / 0 failed + smoke / tun / interop 全 ALL PASS
cargo build --release   # 期望 0 warning
```

然后按 `SUPER_HANDOVER.md §8` 继续。需要 root 的两项见第 4 节，那两项不做，`F2` 与 `F9` 的真机项会一直是"未实测"——
**请如实标注，不要假装跑过**。

---

## 11. 交付清单（交作业时对着走）

**必须说明清楚的边界（这几条写进报告里，比数字更能说明你在做什么）：**

1. **复刻的是方法论与逻辑，不是抄源码**：不搬运二进制代码、不复制私有常数；线格式严格一致（互通是硬验收），代码结构按作者形态组织（buffer + `transformBytes:length:operation:`、显式解析 state），语言与写法用我们自己的（Rust 所有权、原地变换、零拷贝）。
2. **对端只用独立实现做 oracle**：Xray / sing-box / Go 节点只出现在测量与验证里，**不是实现来源**。这条要在报告里写清楚，否则会被误读成"套壳"。
3. **性能与体积是验收维度本身**：同 cipher、**同一次运行内**横向比较；报告必须写清口径与**未实测边界**（真 TUN 对比需要 root，目前标为未实测）。
4. **诚实边界要主动写**：`poll_pipe` 与 `relay_pool` 的实测比值、AEAD 引擎换 ring 的 2.2–2.4×、`aes-192-gcm` 为何不做（`ring` 无 192 位 GCM）——这些都是加分项，不是扣分项。
5. **Windows 部分要写"能到什么程度"**：第 0 节的表格 + 第 0b 节的四处阻塞点 + 第 6 节的 Wintun 方案，直接可以作为"下一步工作"章节。

**交付前跑这三条并附上原始输出：**

```bash
cd ShadowRocket/ShadowCore/core
make test                  # 四道门禁
cargo build --release      # 0 warning
cd .. && SIZE_MB=64 RUNS=3 bash scripts/bench.sh   # 三家对比（先看 uptime 确认机器是空的）
```

**体积这一栏要对等比较**：`shadowcore` release 约 2.6 MiB；Homebrew 的 `xray` 是 163 字节的 shell 包装脚本（真身需看 `/opt/homebrew/Cellar/xray/*/libexec/`），sing-box 约 79.9 MiB。**别直接拿 2.6 MiB 去比 163 字节**，先把三者的真实 payload 路径测准再说（见 `SUPER_HANDOVER.md §8` 里"二进制体积未测准"那条）。
