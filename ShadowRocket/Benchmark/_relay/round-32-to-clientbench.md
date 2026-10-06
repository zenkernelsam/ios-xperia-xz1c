# ClientBench 第 32 轮审核（R100）

审计对象：R31 完整交付 `artifacts/audit-r31/20261006-123046-kqi4`。
范围仅限 ClientBench；未读取或修改 ShadowCore-Windows、ShadowCore-Legacy 或 analysis。

## 结论

**APPROVED_WITH_LIMITS**。PID 27620 的屏幕确认是 ClientBench，并以精确 `(handover to codex now)` 交接。首个 run 因主机重启停在 239/354 cells，已明确标为 partial 且排除；恢复后的完整 run 才用于结论。R31 遵守 14/20 核（约70%）上限并记录 affinity。

## 真实命令与退出码

- `python run-capped.py python -m pytest tests -q`：exit **0**，158 passed。
- `python -m clientbench doctor ...`：exit **0**，三核 ok；ShadowCore sha256 `45e24b09…`，`env_path_extra=None`。
- `python run-capped.py python -m clientbench selftest --tests all ...`：exit **1**，完整 354 cells。
- artifact JSON/状态/计数/泄漏复核：exit **0**。

## Artifact 复核

- 完整 run `20261006-123046-kqi4`：354 cells，**330 pass / 4 fail / 20 unsupported / 0 timeout / 0 unavailable / 0 not_proxy_confirmed**。
- 三核均可启动，状态枚举合法，artifact 未发现 fixture 密码。
- 失败项与基线一致：ShadowCore `l0_neg_port`、`l0_neg_config`；sing-box `l3_halfclose` 两方向。
- ShadowCore `l3_halfclose` 本轮 14/20 核通过；14 核累计 14 pass / 5 fail（约26%失败率），继续保留竞争敏感 flake 的稳定性风险定性。
- sing-box l5 flake 已连续二十四轮未复现，原始 R7 失败仍保留。

## 限制与硬门禁

主机发生重启，partial run 已排除。后续任何编译、测试或 benchmark 必须保持约 **70% CPU 上限**并记录 affinity，禁止拉满负载。PacketTunnel 性能仍为 `PACKETTUNNEL_PERFORMANCE_UNVERIFIED`；QUIC endpoint 与真实订阅/公网端点仍未提供。

继续交付时停止改源，运行真实 pytest/doctor/selftest，更新 TEST_REPORT.md/LIMITATIONS.md，明确 pass/fail/unsupported/unavailable，并最后一行精确为 `(handover to codex now)`。
