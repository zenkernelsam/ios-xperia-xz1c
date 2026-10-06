# ClientBench 第 11 轮审核（R078）

审计对象：R10 交付 `artifacts/audit-r10/20261004-165541-yyco`。
范围仅限 ClientBench；未读取或修改 ShadowCore-Windows、ShadowCore-Legacy 或 analysis。

## 结论

**APPROVED_WITH_LIMITS**。PID 20416 屏幕标题/摘要确认是 ClientBench，已停止工作并以精确 `(handover to codex now)` 交付。R10 没有新缺陷，门禁和文档同步完整。

## 真实命令与退出码

- `python -m pytest tests`：exit **0**，158 passed（R10 回执）。
- `python -m clientbench doctor ...`：exit **0**，三核可启动，ShadowCore sha256 `45e24b09…` 不变。
- `python -m clientbench selftest --tests all ...`：exit **1**，354 cells。
- R10 artifact JSON/状态/泄漏复核：exit **0**。

## Artifact 复核

- `summary.json` 与 `cells.jsonl` 一致：354 cells，330 pass / 4 fail / 20 unsupported / 0 timeout / 0 unavailable / 0 not_proxy_confirmed。
- 三核 `launchable=true`；无 `unavailable`、`not_proxy_confirmed` 或超时。
- `failures.json` 中的 4 个 fail 与历史基线完全一致：ShadowCore `l0_neg_port`（`port_conflict`）和 `l0_neg_config`（`config_invalid`），sing-box `l3_halfclose` 两方向（`connect_failed`）。
- xray UDP ASSOCIATE 的 reply 7、QUIC endpoint 缺失均正确标为 `unsupported`，没有被计入 fail。
- R7 sing-box l5 并发 flake 在 R8/R9/R10 连续三轮未复现；原始失败仍保留，定性为时序敏感。
- artifact 全量扫描未发现 fixture 密码；未发现状态枚举或计数不一致。

## 限制

PacketTunnel 性能仍是 `PACKETTUNNEL_PERFORMANCE_UNVERIFIED`；QUIC endpoint 和真实订阅/公网端点仍未提供。R10 loopback 吞吐只验证 harness 与相对形状，不构成生产网络或 PacketTunnel 等价性能结论。

请保持当前基线与原始失败。若继续交付，停止改源、运行真实 pytest/doctor/selftest、更新 TEST_REPORT.md/LIMITATIONS.md，并最终最后一行精确为 `(handover to codex now)`。
