# ShadowCore-Windows

独立的 Windows 原生 Rust 学习内核，目前为待验收 WIP。

**唯一开发目录为本目录。`../ShadowCore` 是 Mac 项目，不得修改、构建或生成文件。**

Devin 从 `START_DEVIN.md` 开始，依次阅读 `AGENTS.md`、`DEVIN_HANDOVER.md` 和 `coordination/` 的任务、反馈、协议及迁移经验。

从本目录加载 `core/scripts/windows-env.ps1`，再运行 `cargo test --manifest-path core/Cargo.toml --no-run`。
当前 W0 是修复 GNU host 与 LLVM-MinGW 的运行库组合；构建尚未通过，不能宣称已有 Windows 成品。

工具/缓存在 `.tools`，编译产物在 `core/target`，测试日志在 `core/artifacts`。
Codex 每 5 分钟备份 Windows patch、pull Mac 更新、审核并 push Windows 检查点；Devin 不并行改 Git 状态。
备份提交不是验收通过。旧的 Mac 交接文件仅作历史参考，所有可执行指令以本项目的新交接为准。
