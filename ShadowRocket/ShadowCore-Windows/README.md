# ShadowCore-Windows

独立的 Windows 原生 Rust 代理/隧道内核，以 PacketTunnel 的二进制行为和协议规范为参照。目前能构建 Windows release，并有实际转发与独立协议互通证据；整体复刻和性能等价仍待验收。

**唯一开发目录为本目录。`../ShadowCore` 是 Mac 项目，不得修改、构建或生成文件。**

Devin 从 `START_DEVIN.md` 开始，依次阅读 `AGENTS.md`、`DEVIN_HANDOVER.md` 和 `coordination/` 的任务、反馈、协议及迁移经验。

当前功能缺口、测试失败、SS 修复和测量限制见 [2026-10-12 对齐审计](docs/PACKETTUNNEL_PARITY_AUDIT_2026-10-12.md)。TLS 指纹/REALITY/ECH、Tailscale 数据面、完整 MITM/JavaScript 等尚有实质缺口；历史阶段通过不代表原版所有功能或性能均已对齐。

在本目录使用项目内工具链与 70% CPU gate：

```powershell
& './core/scripts/gate70.ps1' build --release --bin shadowcore
```

产物：`core/target/x86_64-pc-windows-gnullvm/release/shadowcore.exe`。2026-10-12 最新完整回归 1668 通过、0 失败、194 忽略（source `b7c2584f`，exit 0）；DNS 缓存复测中，慢查询不再阻塞另一条缓存命中；过代理 DNS 的重入隔离对照也通过；普通缓存后台刷新已通过实际过期复测：先返回旧答案，再更新缓存；ECH-only 条件独立保留。未命中查询并发和传输即时取消仍需改进。已测 SS 检查点为 `25feb49e`：64 / 256 条初始空闲 SS 连接的私有内存相较前一正确版本减少约 20% / 23%；8 并发下载相较最初 Windows 基线仍回退约 8%–9%。五个跨平台 dev 目标也构建通过，但未做跨平台实机运行或原版 PacketTunnel 性能等价验收。详细范围、日志和限制见审计报告。

工具/缓存在 `.tools`，编译产物在 `core/target`，测试日志在 `core/artifacts`。
当前会话每 5 分钟保存 Windows 本地检查点，并检查本项目范围的工作目录；其他项目已有改动保留。此定时任务只执行本地 commit，Devin 不并行改 Git 状态。
备份提交不是验收通过。旧的 Mac 交接文件仅作历史参考，所有可执行指令以本项目的新交接为准。
