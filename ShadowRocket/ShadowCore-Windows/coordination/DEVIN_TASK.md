# 当前工作包：W0 — Windows 构建打通

task_id: W0-001
owner: Devin
branch: main
status: ASSIGNED_NOT_STARTED
review_reference: R001

## 路径硬约束

唯一可写目录：`C:\Users\Cisco He\Desktop\Git\Patch\ShadowRocket\ShadowCore-Windows`。
`../ShadowCore` 是 Mac 项目；不得编辑、构建、格式化或安装依赖。所有工具/缓存放当前 `.tools`，产物放当前 `core/target` 与 `core/artifacts`。

## 目标

在当前项目内修好原生 Windows 工具链，并使现有 Rust 源码和测试程序完成编译。
先读 `../DEVIN_HANDOVER.md`，不要从头另写一套内核，也不要把 WIP 当作正确实现。

## 必做

1. 把 `DEVIN_STATUS.md` 改为 WORKING，写入 `iteration: W0-001` 和 `feedback_seen: R001`。
2. 复核 `core/artifacts/review-r000/build.log` 的 `-lgcc_eh/-lgcc` 错误。
3. 修正 GNU host / gnullvm target / LLVM-MinGW 的组合。推荐在 `.tools/rustup` 安装完整 gnullvm host；更新 `windows-env.ps1`，不写系统 PATH。
4. 核对 Cargo 的 build scripts 和 proc macros 也使用匹配的 host 运行库，不能只验证最终 target。
5. 编译当前 WIP，修复真实出现的 Windows 类型、FFI、平台 gating、链接错误。不得通过删功能或忽略整个测试模块绕过错误。
6. 记录 Rust/Cargo/Clang/Go 版本、host/target、所有缓存根、运行时 DLL 依赖。
7. 编译成功后运行 `-version`、`-tun-loopback` 和新 `poller` 模块的免权限测试。
8. 执行已加入的两条 `stream.rs` 背压回归测试，记录结果。这两条目前还没有对应修复，失败应交给下一阶段，不得删除或改成 ignored。

可用的起始命令（在 ShadowCore-Windows 根目录）是：

```powershell
. .\core\scripts\windows-env.ps1
rustc -Vv
cargo -V
cargo test --manifest-path .\core\Cargo.toml --no-run
cargo build --manifest-path .\core\Cargo.toml --release
```

这些是待修复后通过的验收命令，当前会失败。完整安装 gnullvm host 时仍须先加载项目内环境。
可用 `cargo +1.98.1-x86_64-pc-windows-gnullvm ...` 验证显式工具链，再把选择固化到项目内启动方式。

## 范围

允许改动：`core/Cargo.toml`、`Cargo.lock`、`core/scripts/` 的构建/验收配置和解决实际编译错误必需的 Windows 适配代码。
例行编译修复直接执行，不反复询问用户。涉及架构替换、全局网络设置、扩展工作包的事项先写依据给审核者。

不在本轮做：新协议、规则引擎、性能宣传、真网卡默认路由改动、整仓库格式化或新分支；Git 同步由 Codex 统一执行。
W1 的缺陷先记录，避免把环境问题与大规模状态机修改揉成一个不可审核的改动。

## W0 验收条件

- 原生构建越过 build script 链接失败，并真正编译本项目源码。
- `cargo test --no-run`、release 构建成功；不能把 WSL 构建作为证据。
- `-version` 和免权限 loopback 可以运行；新 poller 测试有真实输出。
- 新增/修改的代码告警已处理；既有告警逐项记录，不能加全局 allow 掩盖。
- 全部新工具、依赖、缓存、临时文件都在项目内；没有要求用户额外安装系统 Rust。
- 已知背压测试与其他残余失败如实列出，W0 通过不等于 W1 或整项目通过。

## 交付

将日志放 `core/artifacts/W0-001/`，在 `DEVIN_STATUS.md` 写摘要、命令、退出码和相对日志路径。
运行 `python .\coordination\probe.py` 取得 `source_fingerprint`、HEAD 和分支；填入状态文件，最后写 `status: READY_FOR_REVIEW`。
保持该候选源码稳定，等 `REVIEW_FEEDBACK.md` 的新 review_id；审核官会备份 patch、同步 main 并提交/推送 Windows 检查点；备份提交不代表验收通过。

下一工作包预计是 W1（数据完整性和关闭契约），由审核者根据 W0 实际结果更新本文件。
W1 前会核对远端 `0a721def` 和 `397fbe18` 的相关补丁；审核官定时拉取 Mac 提交；不要把 Mac 文件覆盖到 Windows 目录。
