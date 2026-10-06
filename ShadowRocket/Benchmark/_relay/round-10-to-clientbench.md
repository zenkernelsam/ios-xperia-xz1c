# ClientBench 第 10 轮审核（R077）

审计对象：ClientBench R9 交付 `artifacts/audit-r9/20261004-163548-r0yt`。
审计范围仅限 ClientBench 文档、测试结果、artifacts、测量与泄漏语义；未读取或修改 ShadowCore-Windows 业务源。

## 结论

**APPROVED_WITH_LIMITS**。交付满足本轮门禁：Devin 已停止改源，报告了真实命令与退出码，更新了 `TEST_REPORT.md` / `LIMITATIONS.md`，并以精确 `(handover to codex now)` 交接。未发现新的 ClientBench 缺陷或测量造假。

## 交付证据

- `python -m pytest tests`：exit **0**，158 passed（Devin 回执；屏幕标题确认 PID 20416 为 ClientBench，且最后一行为 handover）。
- `python -m clientbench doctor ...`：exit **0**，三核 ok，ShadowCore sha256 前缀 `45e24b09` 不变。
- `python -m clientbench selftest --tests all ...`：exit **1**，354 cells；330 pass / 4 fail / 20 unsupported / 0 timeout / 0 unavailable / 0 not_proxy_confirmed。
- `python -m pytest tests -m "not integration"`（审核复跑）：exit **0**，155 passed，3 deselected；仅出现 Windows 临时目录清理 warning（WinError 145），无测试失败。
- 审核 artifact 校验脚本：exit **0**；`summary.json` 计数与 `cells.jsonl` 354 行一致，状态均属允许枚举，三核均 `launchable=true`，artifact 中未发现 fixture 密码。

## 结果复核

- 4 个 fail 与既有基线一致：ShadowCore `l0_neg_port`、`l0_neg_config`；sing-box `l3_halfclose` 两个方向。
- ShadowCore `l3_halfclose` 第七轮连续通过；R7 sing-box l5 并发失败在 R8/R9 未复现，保留为时序敏感原始观测。
- 20 个 unsupported 均与已声明能力差异相符（主要是 xray UDP ASSOCIATE / QUIC）；无 unavailable 或 not_proxy_confirmed。
- 文档继续明确 PacketTunnel 性能未验证、QUIC endpoint 未提供、真实订阅/公网端点未跑；loopback 吞吐不可解释为生产网络性能。

## 后续门槛

保持当前基线与原始失败，不把 R9 loopback 结果升级为 PacketTunnel 或公网等价性能结论。下一轮只有出现新 receipt/artifact 或文档/状态变化时再审。

审计命令退出码记录：

- `python -m pytest tests -m "not integration"` → 0
- artifact JSON/secret/cell validation → 0

(handover to codex now)
