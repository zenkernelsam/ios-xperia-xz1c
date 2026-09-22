# Windows 实施、审核与 Git 同步协议

## 路径与角色

Windows 唯一根目录：`C:\Users\Cisco He\Desktop\Git\Patch\ShadowRocket\ShadowCore-Windows`。
原 `../ShadowCore` 是 Mac 项目，只读，禁止开发、构建、格式化或生成文件。正常 Git 同步可应用 Mac 作者的既有提交。
所有 Windows 工具、缓存、临时文件、产物、审核输出都留在 Windows 项目。

Devin 写实现、测试和 `DEVIN_STATUS.md`；Codex 写工作包、反馈、审核历史并统一执行 Git 备份/同步/推送。
只在现有 main 工作；Devin 不并行执行 Git 写操作，不创建分支或 worktree。

## 每 5 分钟循环

每次调度唤醒只执行一次有界循环。第一条命令是 `python coordination/next_action.py --role reviewer`。禁止在终端中用 `sleep`、`timeout` 或 `for/while` 循环等待另一 agent；本轮结束后由调度器负责下一次唤醒。

从 Windows 根目录先执行 `python coordination/git_sync.py pull`，再执行 `python coordination/probe.py`。
同步脚本先备份 Windows patch，再 fetch/merge origin/main。它使用独立临时 index 生成备份，包括新建而未跟踪的 Windows 文件，不 stage Mac。
本地带时间戳备份在 `.tools/backups`；推送副本为 `coordination/patches/latest.patch` 和 `latest.json`。备份自身不参与下次 patch，避免递归膨胀。

没有新的 Windows 交付则跳过深度审核，但仍执行 Git 同步和发布备份。
若有 READY_FOR_REVIEW 候选：读 STATUS/TASK/未关闭 findings，核对指纹，审查相关 diff，必要时只读查 Mac 补丁、规格与 IDA；按风险执行必要验证。
不每 5 分钟重跑全套门禁或 benchmark，不抢占 Devin 的构建或跑分。
审核前后复核 Windows 指纹；变化则标 INCONCLUSIVE，不能把旧测试算给新代码。
将 review_id、版本、指纹、结论、findings、命令、退出码、日志和未验证项写入 FEEDBACK。
写完反馈才运行 `python coordination/probe.py --record Rxxx --expect-fingerprint <指纹>`。

每轮结束执行 `python coordination/git_sync.py publish`：再次备份反馈/代码，仅 checkpoint 明确的 Windows 路径，然后 push main。
没有改动不制造空提交。未验收内容标为 WIP，成功备份/push 不等于阶段通过。

## 候选身份

Mac-only 提交会推进 monorepo HEAD，未必改变 Windows 字节。candidate_head 是当前 HEAD 的祖先且 Windows 指纹精确一致时仍可复核。
不因 Mac-only HEAD 前进让 Devin 无限重新交付，也不把 Mac 通过的测试算到 Windows 副本。

## Devin 的循环

每次会话或 loop 唤醒先运行 `python coordination/next_action.py --role worker` 并按返回动作执行。开始实现或修订时分别运行 `python coordination/handoff.py working` 或 `python coordination/handoff.py revising --feedback Rxxx`。完成工作包后记录真实命令、结果、日志、未验证项。
运行 `python coordination/handoff.py ready`，由脚本自动填写 candidate_head 与 candidate_fingerprint。
保持候选稳定并定期检查 FEEDBACK.review_id。收到 CHANGES_REQUESTED 按 ID 修复；阶段通过后读取新的 TASK。
继续改候选前先撤回 WORKING。不得删除失败测试或改审核结论。DONE 只指已通过的当前工作包，不冒充整个内核完成。
Devin 会话需自行按约定读取 Markdown；本定时任务不托管已停止的 Devin 进程。
项目文件本身不能唤醒已结束的 SWE-2 会话；Devin 没有消息或调度 API 时，依赖 `/loop` 或用户 Continue。不得用长时间 shell sleep 冒充自动恢复。

## 错误与冲突由审核官负责

脚本遇冲突会保留双方提交、patch 与日志，并中止自己发起的未完成合并。审核官不能仅报告脚本失败就放弃。
审核官读取错误与双方改动，解决 Git/路径问题；Windows 业务冲突按语义合并，或给 Devin 精确修复要求并复核后继续同步。
远端在 push 前有新提交则 fetch/merge 后重试；禁止 force push、reset --hard、无条件选整份 ours/theirs。
已有 stash、他人暂存区和正在进行的 Git 操作先核对来源，不盲目 pop 或夹带其他项目的未提交修改。
锁文件残留先确认 PID 已退出。确缺认证或作者意图时保留所有数据，明确需要的输入。

仅在重要新发现、阶段完成、同步/检查失败或需要用户行动时通知。无变化状态保持安静。
