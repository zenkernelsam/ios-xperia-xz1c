# 目录分离与实施经验

最初把 Windows WIP 写进了 `ShadowCore/core`，这是目录选择错误，现已纠正。
Windows 唯一根目录是 `ShadowCore-Windows`；原 `../ShadowCore` 属于 Mac，只读，正常 Git 同步应用 Mac 作者的已有提交是唯一例外。

## 分离证据

- 原指纹 `7d943c992cafc9782eef075cbed197a7de1488637e5b3fb1d7744dc76855e83f` 与记录一致，Devin 当时为 NOT_STARTED。
- 77 个文件复制到 Windows 项目，原文件、副本、备份逐个做 SHA-256 校验。
- 只撤回本轮明确归属的 17 个 tracked 修改（含外层 ignore）并移走 11 个新增文件。
- 工具链、缓存、编译目录和日志均移入 Windows 根目录；原 `ShadowCore` 与外层 ignore 已恢复干净。
- 用户已完成 main 的 merge/push，stash 已清空，不再重复 pop 旧 stash。
- 历史 patch 和快照保留在 `.tools/migrations/windows-isolation`；历史 patch 带旧 Mac 路径，仅供审计，不能向 Mac 回放。

## 已验证与待验证的经验

1. Rust 的 host 和 target 都必须匹配 C/runtime。GNU host 即使选择 gnullvm target，build script/proc macro 仍会寻找 GCC runtime。缺 `-lgcc_eh/-lgcc` 已实测，是 W0 首个任务。
2. 迁移后 Rust/Cargo/Go 可启动，缓存和目标目录均已检查在 Windows 项目内；这不等于业务源码编译通过。
3. Mac `0a721def` 修复 pool 只 advance 一次而留下流内部第二条记录，以及默认开关极性。阅读实际 diff，再适配 Windows 的 poll_socket；不能照搬 Unix raw_fd。
4. `take()` 缓冲后对短写使用 `?`，可能在 WouldBlock 时丢尾部。R000-F02/F03/F04 为静态发现，新增回归测试尚未运行，不要编造红绿结果。
5. EOF 必须在数据与结束记录排空后传播，可重试且幂等；不能让 SS 关闭把事件循环 socket 改回阻塞。
6. leftover 有界不代表 Vec 容量有界；已消费前缀也必须回收。
7. Wintun HANDLE 与 Winsock SOCKET 不同；借用读事件不能关闭，包、会话、DLL 需按顺序释放。公开头文件已核对，真网卡未实测。
8. 测试对端也可能有缺陷：Go SS 输出块与协议上限的差异、Trojan EOF 转发均需核对，并用 Xray 做独立对照。
9. 当前没有 Windows release 体积、完整互通或真实 Wintun 的通过证据；Mac 性能数字不能当 Windows 成绩。

## 协作

Codex 每 **5 分钟**负责 Windows patch 备份、pull、审核、Git 冲突处理与 push。Devin 写 Windows 实现和交付状态，不并行改 Git 索引。
新 patch 只包含 Windows 路径。WIP 检查点可作为备份，不关闭 findings，也不代表验收通过。
Mac-only 提交可以推进 HEAD；只要候选仍为祖先且 Windows 内容指纹精确相同，就不必强迫 Devin 无限重新交付。
