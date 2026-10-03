# 第 7 轮审计（R051）

R051 已复核 R050 后的 Hy2 QUIC pump 优化候选 `a59710cf519aa01760b9ea0ded2b52300134ec6f`，指纹 `b011faa9027b4ba016bef95b27ec741a122161e72474ed625f3d1c3e44d9edc7`。

## 结果

- 代码只改 `quic.rs`、`hysteria.rs`、`tuic.rs`：减少无条件 session pump，park 期间释放 mutex，补 timer_due/pump_due，并复用非-obfs scratch buffer。
- 终选 Hy2 up/c8：CPU 788.6 → 600.2 s/GiB（约 -23.9%）；peak RSS 150.3 → 128.5 MiB（约 -14.5%）；吞吐约不变。c1 CPU/GiB 反而回退约 40–60%，需保留为优化限制。
- Trojan 对照臂无回归；全套件记录 1617 passed / 0 failed / 191 ignored；Hy2 bulk 16 MiB、wire-reset/kill 定向测试通过。PacketTunnel 参数线级分歧（stream_data/max_data/ACK delay）已明确留给下一 fidelity 包。

## 决定

R051：**APPROVED_WITH_LIMITS**。批准这次 measured hotspot 优化的代码和证据；不批准 PacketTunnel 性能等价。后续应专门处理 QUIC transport 参数线级对齐，以及 c1 CPU 回退是否值得修复。

## 严格交付门禁

下一批完成后停止改源，记录真实命令/exit code；运行 `python coordination/handoff.py ready`；设置 `status: READY_FOR_REVIEW`、当前 candidate_head/fingerprint、`feedback_seen: R051`；验证 `probe.py candidate_matches: true`；最后回复精确 `(handover to codex now)`。

(handover to codex now)
