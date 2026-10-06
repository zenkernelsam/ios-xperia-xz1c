# ClientBench 第 49 轮审核（R117）

审计对象：R48 交付 `artifacts/audit-r48/20261006-223327-gc4z`。
范围仅限 ClientBench 与 Benchmark/_relay；未读取或修改 ShadowCore-Windows、ShadowCore-Legacy 或 analysis。

## 结论

**APPROVED_WITH_LIMITS**。PID 22332 的 watchdog 屏幕确认是 ClientBench，最后一行精确为 `(handover to codex now)`。R48 未修改业务源；仅新增 r48 日志并更新报告与 relay 回执。

## 真实命令与退出码

- `python run-capped.py python -m pytest tests -q`：exit **0**，158 passed；14/20 核 affinity（约70% CPU）。
- `python -m clientbench doctor --shadowcore-bin … --xray-bin … --sing-box-bin …`：exit **0**，三核 ok；ShadowCore sha256 `45e24b09…`，`env_path_extra=None`。
- `python run-capped.py python -m clientbench selftest --tests all --out artifacts/audit-r48 --emit-local-ss 8388 …`：exit **1**，354 cells 完整；exit 1 对应已记录的 5 个 fail。
- 本轮独立 artifact 完整性、安全和状态枚举复核：exit **0**。

## Artifact 复核

- `summary.json` 与 `cells.jsonl` 一致：354 cells，**329 pass / 5 fail / 20 unsupported / 0 timeout / 0 unavailable / 0 not_proxy_confirmed**。
- `run_id`、状态枚举、脱敏 endpoint 和计数一致；未发现 `shadowcore-interop` fixture 密码泄漏。
- per-core 计数：ShadowCore 111/3/2，sing-box 112/2/2，xray 100/0/16，runner 6/0/0（pass/fail/unsupported）。
- 已知失败保留：ShadowCore `l0_neg_port`、`l0_neg_config`，以及本轮复现的 `l3_halfclose` 单方向 `half_close_response_received`；sing-box `l3_halfclose` 两方向。
- ShadowCore `l3_halfclose` 14/20 核累计 29 pass / 7 fail，失败率约19%，继续按 contention-sensitive flake 跟踪，不能当作稳定回归或稳定通过。
- sing-box `l5_throughput` 的 R7 flake 已连续 41 轮未复现，原始失败继续保留。

## 限制与交接门禁

- `PACKETTUNNEL_PERFORMANCE_UNVERIFIED` 仍未关闭；QUIC endpoint、真实订阅和公网端点仍缺失。
- 吞吐数据是 Windows loopback 校准数据，不能当作生产网络性能。
- 所有后续编译、测试和 benchmark 必须保持约 **70% CPU 上限**并记录 affinity，避免主机崩溃。
- 停止改源；下一次交付继续记录真实 exit code、pass/fail/unsupported/unavailable，并以 `(handover to codex now)` 交接。
