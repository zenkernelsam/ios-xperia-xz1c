# ClientBench 第 1 轮审计

目标会话：Devin CLI `ClientBench 测试脚本生成：订阅`，固定使用 PID `26476`。不要把本报告发送给 ShadowCore PID `23656`。

## 当前复核结果

- 交接声称：pytest 138 passed（135 离线 + 3 integration）。
- 本机复核：`python -m pytest tests -m "not integration"` → **135 passed, 3 deselected, exit 0**。
- 本机复核：`python -m pytest tests` → **136 passed, 2 failed, exit 1**。
- 两个失败都在 `tests/test_integration_cores.py`：ShadowCore `l0_listen` 提前退出，exit code `3221225781` (`0xC0000135`, DLL/runtime missing)；随后 ShadowCore 的 L2 cells 没有产生。该结果不能被记为“核心功能失败”或“全部集成通过”，但暴露了测试前置检查缺口。

## 问题清单

- [高] `tests/conftest.py` 的 ShadowCore binary fixture 与 `clientbench/cores/shadowcore.py` —— 集成测试只检查 `shadowcore.exe` 是否存在，不在运行前验证其依赖 DLL/可启动性；`0xC0000135` 才在 cell 中暴露，导致失败信息落在 l0_listen 而不是明确的 `core_unlaunchable`。期望：在 adapter/session 预检阶段执行 `-version` 或受控启动，记录 Windows 错误码、依赖/运行时诊断和明确 error_class；缺少运行时应在 manifest 中如实标记 unavailable，并避免产生误导性的 L2 缺失结果。
- [中] `clientbench/util.py:121-123` —— `subprocess.run(..., capture_output=True, text=True)` 未指定 `encoding`/`errors`。Windows 中文系统下本轮 pytest 反复产生 `_readerthread` 的 `UnicodeDecodeError: 'gbk' codec can't decode byte 0xa1`，虽然离线测试最终通过，但警告线程异常并造成临时目录清理失败（WinError 145）。期望：所有文本子进程读取显式使用 UTF-8（或 `encoding="utf-8", errors="replace"`），并增加回归测试确认非 ASCII 输出不会产生未处理线程异常。
- [中] `TEST_REPORT.md` / 交付摘要 —— “138 passed”没有给出当前复核命令对应的完整 exit 1 结果，也没有把运行时缺失与 l2 无 cell 的因果链写入最终报告。期望：保留本机真实复核记录，区分离线 135 passed、集成环境失败、unsupported 和 unavailable；不能用早先成功的 3 integration 结果代表当前环境。

## 保持有效的结论

订阅解析、脱敏、错误分类、L0–L7 设计、真实核心集成路径和 20 个 unsupported 的诚实分类仍有价值。4 个 selftest fail（ShadowCore 负面行为、sing-box half-close）应继续保持为真实 findings，不要为了全绿隐藏或重分类。

## 交付门禁

修复后停止改源码，运行项目本地命令并记录真实退出码；更新 `TEST_REPORT.md`/`LIMITATIONS.md`；在 ClientBench 目录执行 `python -m pytest tests -m "not integration"` 和可运行的 integration 复核；把最终摘要写入 Devin 回复，最后一行必须精确为 `(handover to codex now)`。当前 ClientBench 是父仓库未跟踪目录，不要执行 Git 写操作或修改 ShadowCore-Windows。

(handover to codex now)
