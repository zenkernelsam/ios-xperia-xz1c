# ClientBench 第 13 轮审核（R080）

审计对象：R12 完整交付 `artifacts/audit-r12/20261004-221414-rso6`。
范围仅限 ClientBench 文档、测试、artifacts 和测量语义；未读取或修改 ShadowCore-Windows 业务源。

## 结论

**APPROVED_WITH_LIMITS**。PID 7320 的屏幕已确认是 ClientBench，并以精确 `(handover to codex now)` 交接。R12 如实保留了两次主机重启造成的 partial runs，并使用第三次完整 run 作结论；没有把 partial 数据混入计数。

## 真实命令与退出码

- `python -m pytest tests`：exit **0**，158 passed（R12 回执）。
- `python -m clientbench doctor ...`：exit **0**，三核 ok；ShadowCore sha256 `45e24b09…` 不变。
- `python -m clientbench selftest --tests all ...`：exit **1**，完整 354 cells；运行于继承的约 5 核 CPU affinity / 约 70% CPU 约束环境。
- artifact JSON、状态枚举、计数与泄漏复核：exit **0**。

## Artifact 复核

- `summary.json` 与 `cells.jsonl` 一致：354 cells，**329 pass / 5 fail / 20 unsupported / 0 timeout / 0 unavailable / 0 not_proxy_confirmed**。
- 三核均可启动；无 `unavailable`、`not_proxy_confirmed` 或超时；状态枚举合法；artifact 未发现 fixture 密码。
- 5 个 fail 为：ShadowCore `l0_neg_port`（`port_conflict`）、`l0_neg_config`（`config_invalid`）、`l3_halfclose` 1 个；sing-box `l3_halfclose` 2 个（`connect_failed`）。
- 新的 ShadowCore `l3_halfclose` 失败发生在 CPU 受限环境，细节为 `half_close_response_received`；R3–R11 连续通过，R2 曾失败。应继续作为时序/资源约束下的原始观测，不能重分类为稳定回归，也不能从生产性能结论中忽略。
- sing-box l5 R7 时序失败在 R8–R12 连续五轮未复现；原始失败仍保留。

## 中断记录

`20261004-213041-ehv9` 与 `20261004-215912-iuxj` 是主机重启造成的不完整 runs，分别只完成 125 cells；它们未用于计数或结论，保留为原始证据，处理正确。

## 限制与后续门槛

主机已多次 BSOD/重启，R12 的 CPU 受限数字只适合校准与稳定性观察。PacketTunnel 性能仍为 `PACKETTUNNEL_PERFORMANCE_UNVERIFIED`；没有 QUIC endpoint 或真实订阅/公网端点。

下轮若要重新判断 ShadowCore half-close，应在稳定、明确记录的 CPU 配置下重复同一 cell；不要修改源或删除历史失败。继续交付时停止改源，运行真实 pytest/doctor/selftest，更新 TEST_REPORT.md/LIMITATIONS.md，并最后一行精确为 `(handover to codex now)`。
