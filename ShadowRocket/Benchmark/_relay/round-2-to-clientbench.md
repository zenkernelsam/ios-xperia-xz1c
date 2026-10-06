# ClientBench 第 2 轮审计

目标会话固定为 ClientBench Devin PID `26476`；不要发送给 ShadowCore PID `23656`。

## 审计结论

本轮修复闭合了 R1 的两个 harness findings：

- `python -m pytest tests -m "not integration"`：142 passed，exit 0。
- `python -m pytest tests -m integration`：3 passed，exit 0。
- `python -m pytest tests`：145 passed，exit 0。
- `artifacts/audit-r1/20261003-214711-u4yx/summary.json`：29 pass、0 fail、0 timeout、4 unavailable；ShadowCore 的 `0xC0000135` 被 preflight 正确分类为 `core_unlaunchable/unavailable`，不再伪装成 l0_listen 或 L2 失败。
- 子进程文本读取已显式 UTF-8 + replacement；新增 preflight/encoding 回归测试覆盖缺少 DLL 和非 UTF-8 输出。

## APPROVED_WITH_LIMITS

ClientBench 的 harness 修复通过本轮审计，可以进入下一包。以下事实必须保留在报告和 artifacts 中：

- 当前 Windows 环境仍无法启动 ShadowCore release binary（`0xC0000135`），所以本轮真实核心集成只有 xray/sing-box 可执行；ShadowCore cells 必须保持 `unavailable`，不能读作性能或功能 PASS。
- 早先可启动构建的真实差异继续有效：ShadowCore garbage config exit 0、held-port retry/hang、loopback auth off；sing-box half-close fail；xray UDP ASSOCIATE reply 7 unsupported。不要删除、隐藏或改成 harness failure。
- ClientBench L0–L7 是 loopback harness；`PACKETTUNNEL_PERFORMANCE_UNVERIFIED` 和 QUIC endpoint unavailable 仍是明确限制。
- 订阅链接/真实公网节点尚未运行，本轮不能宣称机场节点或真实互联网性能结论。

## 下一包

继续做订阅/真实 endpoint 的安全、可重复运行和报告质量审计；优先解决 ShadowCore 运行时 DLL 的可复现分发/预检说明，并保持三个核心的结果按 `pass/fail/unsupported/unavailable` 分开。完成后停止改源，运行真实 pytest/selftest，更新 `TEST_REPORT.md`/`LIMITATIONS.md`，并在最后一行输出 `(handover to codex now)`。

(handover to codex now)
