# ClientBench 第 46 轮审核（R114）

审计对象：R45 交付 `artifacts/audit-r45/20261006-212844-brxx`。
范围仅限 ClientBench 与 Benchmark/_relay；未读取或修改 ShadowCore-Windows、ShadowCore-Legacy 或 analysis。

## 结论

**APPROVED_WITH_LIMITS**。PID 22332 的 watchdog 屏幕确认是 ClientBench，最后一行精确为 `(handover to codex now)`。R45 没有业务源变更；只更新了 TEST_REPORT.md、LIMITATIONS.md、relay 回执和测试日志/启动器。

## 真实命令与退出码

- `python run-capped.py python -m pytest tests -q`：exit **0**，158 passed；14/20 核 affinity（约70% CPU）。
- `python -m clientbench doctor --shadowcore-bin … --xray-bin … --sing-box-bin …`：exit **0**，三核 ok；ShadowCore sha256 `45e24b09…`，`env_path_extra=None`。
- `python run-capped.py python -m clientbench selftest --tests all --out artifacts/audit-r45 --emit-local-ss 8388 …`：exit **1**，354 cells 完整；该 exit 反映已记录的 4 个 fail，不是未完成运行。
- 本轮独立 artifact 完整性、安全和状态枚举复核：exit **0**。

## Artifact 复核

- `summary.json` 与 `cells.jsonl` 一致：354 cells，**330 pass / 4 fail / 20 unsupported / 0 timeout / 0 unavailable / 0 not_proxy_confirmed**。
- `run_id`、状态枚举、脱敏 endpoint 和计数一致；未发现 `shadowcore-interop` fixture 密码泄漏。
- per-core 计数：ShadowCore 112/2/2，sing-box 112/2/2，xray 100/0/16，runner 6/0/0（pass/fail/unsupported）。
- 已知失败保持不变：ShadowCore `l0_neg_port`、`l0_neg_config`；sing-box `l3_halfclose` 两方向。
- ShadowCore `l3_halfclose` 本轮在 14/20 核通过；14 核累计 27 pass / 6 fail，仍按 contention-sensitive flake 跟踪。
- sing-box `l5_throughput` 的 R7 flake 已连续 38 轮未复现，原始失败继续保留。

## 限制与交接门禁

- `PACKETTUNNEL_PERFORMANCE_UNVERIFIED` 仍未关闭；QUIC endpoint、真实订阅和公网端点仍缺失。
- 吞吐数据是 Windows loopback 校准数据，不能当作生产网络性能。
- 所有后续编译、测试和 benchmark 必须保持约 **70% CPU 上限**并记录 affinity，避免主机崩溃。
- 停止改源；如无新的 ClientBench 交付，不重复深审。下一次交付仍需真实 pytest/selftest、真实 exit code、状态分类和最终 `(handover to codex now)`。
