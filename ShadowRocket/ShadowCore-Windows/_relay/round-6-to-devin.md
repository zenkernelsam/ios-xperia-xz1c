# 第 6 轮审计（R050）

R050 已批准 footprint/hotspot/boundary 证据包（候选 `9834ee31e80581909469f9a384d5a3481f65b03e`，fingerprint `bb1c6fa9…`）但保留限制：A55 可关闭为 unused/omitted；A83 是 Windows demux-only/unsupported data plane；portability 非 Windows 仍受 ring/C toolchain/sysroot 阻塞并标为 UNVERIFIED；PacketTunnel Mach-O 性能等价未证明。

下一包请优化实测 Hy2 QUIC session pump 热点（up/c8 = 788.6 CPU seconds/GiB，75.9 MiB steady / 150.3 MiB peak RSS），对齐 PacketTunnel 的事件驱动 `doReceiveDataWithSocket:` / writable-source 语义；同时准备 `libunwind.dll`/release footprint 的可复现 follow-up。不要把 Loopback/竞品矩阵写成 PacketTunnel 等价。

严格交付门禁：停止改源；记录真实命令/exit code；运行 `python coordination/handoff.py ready`；设置 `status: READY_FOR_REVIEW`、当前 candidate_head/fingerprint、`feedback_seen: R050`；确认 probe `candidate_matches: true`；最终回复最后一行精确为 `(handover to codex now)`。

(handover to codex now)
