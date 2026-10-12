# ShadowCore-Windows

独立的 Windows 原生 Rust 代理/隧道内核，以 PacketTunnel 的二进制行为和协议规范为参照。目前能构建 Windows release，并有实际转发与独立协议互通证据；整体复刻和性能等价仍待验收。

**唯一开发目录为本目录。`../ShadowCore` 是 Mac 项目，不得修改、构建或生成文件。**

Devin 从 `START_DEVIN.md` 开始，依次阅读 `AGENTS.md`、`DEVIN_HANDOVER.md` 和 `coordination/` 的任务、反馈、协议及迁移经验。

当前功能缺口、测试失败、SS 修复和测量限制见 [2026-10-12 对齐审计](docs/PACKETTUNNEL_PARITY_AUDIT_2026-10-12.md)。TLS 指纹/REALITY/ECH、Tailscale 数据面、完整 MITM/JavaScript 等尚有实质缺口；历史阶段通过不代表原版所有功能或性能均已对齐。

在本目录使用项目内工具链与 70% CPU gate：

```powershell
& './core/scripts/gate70.ps1' build --release --bin shadowcore
```

产物：`core/target/x86_64-pc-windows-gnullvm/release/shadowcore.exe`。检查日志的真实 `GATE_EXIT`。2026-10-12 14 线程完整回归为 1657 通过、0 失败、194 忽略（source `25feb49e`，exit 0）；新增延迟分配初始 SS 缓冲。前一已测版本 `4d1f14d2` 的 64 条空闲 SS 连接相较 OVERLAPPED 版驻留内存减少约 19%；新缓冲优化的资源测量待完成，最初 Windows 基线下的下载回退仍未解决。原始日志、历史失败及前一版的性能回退仍见审计报告。测试通过不等于 PacketTunnel 功能或性能等价。

工具/缓存在 `.tools`，编译产物在 `core/target`，测试日志在 `core/artifacts`。
当前会话每 5 分钟保存 Windows 本地检查点，并检查本项目范围的工作目录；其他项目已有改动保留。此定时任务只执行本地 commit，Devin 不并行改 Git 状态。
备份提交不是验收通过。旧的 Mac 交接文件仅作历史参考，所有可执行指令以本项目的新交接为准。
