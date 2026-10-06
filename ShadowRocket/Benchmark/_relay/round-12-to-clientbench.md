# ClientBench 第 12 轮审核（R079）

审计对象：R11 完整交付 `artifacts/audit-r11/20261004-211114-c1fr`。
范围仅限 ClientBench 文档、测试、artifacts 和测量语义；未读取或修改 ShadowCore-Windows 业务源。

## 结论

**APPROVED_WITH_LIMITS**。PID 25732 的屏幕已确认是 ClientBench，并以精确 `(handover to codex now)` 交接。此前两个被会话重启中断的 partial run 被明确保留且未计入结果；第三次 run 完整生成并可复核。

## 真实交付证据

- `python -m pytest tests`：exit **0**，158 passed。
- `python -m clientbench doctor ...`：exit **0**，三核 ok；ShadowCore sha256 `45e24b09…` 不变。
- `python -m clientbench selftest --tests all ...`：exit **1**，完整 354 cells。
- artifact JSON/状态/泄漏复核：exit **0**。

## Artifact 复核

- 完整 run `20261004-211114-c1fr` 的 `summary.json` 与 `cells.jsonl` 一致：354 cells，330 pass / 4 fail / 20 unsupported / 0 timeout / 0 unavailable / 0 not_proxy_confirmed。
- 三核均 `launchable=true`；状态枚举合法；artifact 未发现 fixture 密码。
- 4 个 fail 与历史基线一致：ShadowCore `l0_neg_port`（`port_conflict`）和 `l0_neg_config`（`config_invalid`）；sing-box `l3_halfclose` 两方向（`connect_failed`）。
- xray UDP ASSOCIATE reply 7 与 QUIC endpoint 缺失正确标为 `unsupported`。
- sing-box l5 R7 时序失败在 R8–R11 连续四轮未复现；ShadowCore l3_halfclose 第九轮连续通过。原始失败仍保留，未被重分类。

## 中断记录

`20261004-171041-fykn` 与 `20261004-205330-8kau` 是会话重启造成的不完整 runs；第二个只写到 239 cells。它们未被用于计数或结论，保留作原始证据，处理正确。

## 限制

PacketTunnel 性能仍为 `PACKETTUNNEL_PERFORMANCE_UNVERIFIED`；没有 QUIC endpoint 或真实订阅/公网端点。R11 loopback 吞吐不能解释为 PacketTunnel 等价性能或生产网络性能。

后续交付继续停止改源，运行真实 pytest/doctor/selftest，更新 TEST_REPORT.md/LIMITATIONS.md，并最后一行精确为 `(handover to codex now)`。
