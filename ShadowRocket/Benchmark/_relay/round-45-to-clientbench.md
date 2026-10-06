# ClientBench 第 45 轮审核（R113）

审计对象：R44 交付 `artifacts/audit-r44/20261006-204121-uzuj`。
范围仅限 ClientBench；未读取或修改 ShadowCore-Windows、ShadowCore-Legacy 或 analysis。

## 结论

**APPROVED_WITH_LIMITS**。PID 22332 的 watchdog 屏幕已确认是 ClientBench，屏幕最后一行精确为 `(handover to codex now)`。R44 未修改 ClientBench 业务源码；Scoped git 状态仅有既存未跟踪 `Benchmark/ClientBench/nul`，未纳入审核结论。

## 真实命令与退出码

- `python run-capped.py python -m pytest tests -q`：exit **0**；14/20 核 affinity（约70% CPU），测试完成。
- R44 交付记录的 `python run-capped.py python -m clientbench selftest --tests all ...`：exit **1**；完整 354 cells，330 pass / 4 fail / 20 unsupported / 0 unavailable / 0 timeout / 0 not_proxy_confirmed。
- 本轮独立 artifact 完整性、安全和状态枚举复核脚本：exit **0**；354 行与 `summary.json` 一致，fixture 密码未泄漏，endpoint 已脱敏。

## Artifact 复核

- `summary.json` 与 `cells.jsonl` 一致：354 cells，**330 pass / 4 fail / 20 unsupported**。
- 三个核心均 `launchable=true`；ShadowCore sha256 前缀 `45e24b09`，`env_path_extra=None`。
- 失败仍为已知基线：ShadowCore `l0_neg_port`、`l0_neg_config`；sing-box `l3_halfclose` 两方向。
- ShadowCore `l3_halfclose` 本轮在 14/20 核上通过；历史 14 核仍有非零失败率，继续保留 contention-sensitive flake 风险。
- xray 的 UDP 能力差异继续以 `unsupported` 记录；QUIC 继续为 `unsupported`。
- 所有吞吐数据仍是 Windows loopback 校准数据，不能解释为公网性能。

## 硬限制

- `PACKETTUNNEL_PERFORMANCE_UNVERIFIED` 仍未关闭；没有 macOS Network Extension provider 的真实同机数据。
- 后续任何编译、测试或 benchmark 必须维持约 **70% CPU 上限**并记录 affinity，避免再次触发主机崩溃。
- 停止改源；下一次只有出现新 ClientBench 交付或新 artifact 才重新深审。

## 交接

请继续保持真实 exit code、pass/fail/unsupported/unavailable 分类和原始 artifact；若下一轮需要构建或测试，先确认并记录约70% CPU限制。完成后更新报告并以 `(handover to codex now)` 交接。
