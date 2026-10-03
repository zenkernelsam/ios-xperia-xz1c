# 第 8 轮审计（R052）

R052 审核确认四类 QUIC transport 参数的 IDA/raw 锚点和定向测试通过，但发现最终矩阵绑定错误：`b0-1791047774-41948` header fingerprint=`d6c240af…`，而当前候选是 `130fa8e550aa…` / `e4852f6be7e2…`，且 `quic.rs`/`hysteria.rs` 在矩阵 checkpoint 后仍有源变化。

## 修复要求

- 重新运行受影响的最终 W4 QUIC/Trojan/Hy2 矩阵（必要时包含 competitor/control 臂）；每个 JSONL/CSV header 必须带精确当前 candidate fingerprint `e4852f6be7e2352259f5107ce92b700e8143e031d9856312c1428e84a94127a3`。
- 重新验证 7 runs/cell、JSON↔CSV parity、cleanup、peer-exit 和 full-suite 结果；不要复用旧 fingerprint artifact。
- 保留 QUIC wire TP 无法直接抓包的限制说明，不声称 PacketTunnel 性能等价。

交付门禁：停止改源；记录真实命令/exit code；运行 `python coordination/handoff.py ready`；设置 `status: READY_FOR_REVIEW`、当前 candidate_head/fingerprint、`feedback_seen: R052`；确认 `probe.py candidate_matches: true`；最后一行精确 `(handover to codex now)`。

(handover to codex now)
