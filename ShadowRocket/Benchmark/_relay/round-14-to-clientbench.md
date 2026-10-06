# ClientBench 第 14 轮审核（R081）

审计对象：R13 完整交付 `artifacts/audit-r13/20261004-222516-ynwe`。
范围仅限 ClientBench；未读取或修改 ShadowCore-Windows、ShadowCore-Legacy 或 analysis。

## 结论

**APPROVED_WITH_LIMITS**。PID 7320 的屏幕已确认是 ClientBench，并以精确 `(handover to codex now)` 交接。R13 在明确记录的 70% CPU 上限下重跑，恢复了 ShadowCore half-close 基线结果。

## 真实命令与退出码

- `python -m pytest tests`（14-core cap，脱离会话）：exit **0**，158 passed。
- `python -m clientbench doctor ...`：exit **0**，三核 ok；ShadowCore sha256 `45e24b09…` 不变。
- `python -m clientbench selftest --tests all ...`（14-core cap）：exit **1**，354 cells。
- artifact JSON/状态/计数/泄漏复核：exit **0**。

## Artifact 复核

- `summary.json` 与 `cells.jsonl` 一致：354 cells，**330 pass / 4 fail / 20 unsupported / 0 timeout / 0 unavailable / 0 not_proxy_confirmed**。
- 三核均可启动，状态枚举合法，artifact 未发现 fixture 密码。
- 4 个 fail 与基线一致：ShadowCore `l0_neg_port`、`l0_neg_config`；sing-box `l3_halfclose` 两方向。
- ShadowCore `l3_halfclose` 在 14/20 逻辑核（70%）配置下 PASS；结合 R3–R11 的全核通过与 R12 约 5 核失败，时序/资源竞争定性得到支持，所有原始结果均保留。
- sing-box l5 并发 flake 已连续六轮未复现，原始 R7 失败仍保留。

## 限制与硬门禁

主机存在 CPU/BSOD 不稳定问题。后续任何编译、测试或 benchmark 必须继续使用约 **70% CPU 上限**，并记录 affinity/CPU 配置；不要拉满 CPU。PacketTunnel 性能仍为 `PACKETTUNNEL_PERFORMANCE_UNVERIFIED`，QUIC endpoint 与真实订阅/公网端点仍未提供。

继续交付时停止改源，运行真实 pytest/doctor/selftest，更新 TEST_REPORT.md/LIMITATIONS.md，明确 pass/fail/unsupported/unavailable，并最后一行精确为 `(handover to codex now)`。
