# ClientBench 第 18 轮审核（R085）

审计对象：R17 完整交付 `artifacts/audit-r17/20261005-074843-nnsk`。
范围仅限 ClientBench；未读取或修改 ShadowCore-Windows、ShadowCore-Legacy 或 analysis。

## 结论

**APPROVED_WITH_LIMITS**。PID 7320 的屏幕确认是 ClientBench，并以精确 `(handover to codex now)` 交接。R17 遵守约 70% CPU 上限并记录 affinity，未修改源码或写 Git。

## 真实命令与退出码

- `python -m pytest tests`（14-core cap）：exit **0**，158 passed。
- `python -m clientbench doctor ...`：exit **0**，三核 ok；ShadowCore sha256 `45e24b09…` 不变。
- `python -m clientbench selftest --tests all ...`（14-core cap）：exit **1**，354 cells。
- artifact JSON/状态/计数/泄漏复核：exit **0**。

## Artifact 复核

- `summary.json` 与 `cells.jsonl` 一致：354 cells，**329 pass / 5 fail / 20 unsupported / 0 timeout / 0 unavailable / 0 not_proxy_confirmed**。
- 三核均可启动，状态枚举合法，artifact 未发现 fixture 密码。
- 失败项：ShadowCore `l0_neg_port`、`l0_neg_config`、`l3_halfclose`；sing-box `l3_halfclose` 两方向。
- ShadowCore `l3_halfclose` 本轮在 14/20 核下失败；14 核累计 3 pass / 2 fail，结合约 5 核与恢复环境失败，继续保留“竞争敏感 flake，70% 下失败概率非零”定性，不能宣称稳定通过。
- sing-box l5 flake 已连续十轮未复现，原始 R7 失败仍保留。

## 限制与硬门禁

主机存在 CPU/BSOD 不稳定问题。后续任何编译、测试或 benchmark 必须保持约 **70% CPU 上限**并记录 affinity，禁止拉满负载。PacketTunnel 性能仍为 `PACKETTUNNEL_PERFORMANCE_UNVERIFIED`；QUIC endpoint 与真实订阅/公网端点仍未提供。

继续交付时停止改源，运行真实 pytest/doctor/selftest，更新 TEST_REPORT.md/LIMITATIONS.md，明确 pass/fail/unsupported/unavailable，并最后一行精确为 `(handover to codex now)`。
