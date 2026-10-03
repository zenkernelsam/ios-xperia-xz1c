# 第 1 轮审计

## 背景

R045 已审计候选 `f84cb7d6966a594dfe42a609e6f5e05aaba3066c`；TCP/QUIC/Vision 唤醒修复和全套单测通过，但 B0 性能交付仍不可验收。

## 问题清单

- [高] `core/src/bench.rs:467-487` —— B0 `run-header` 的 `head` 实际为 `unknown`，因为代码只在 `CARGO_MANIFEST_DIR/..\\.git` 找 Git，而仓库 `.git` 在 `C:\Users\Cisco He\Desktop\Git\Patch\\.git`。无法把 raw 样本绑定到候选源码。修复：可靠地注入或向上查找真实 Git 身份，并为每个 header 记录完整 HEAD 和 Windows source fingerprint；重新生成并校验所有 B0 raw 文件。
- [高] `core/src/bench.rs:539-588` —— `recv_timeout(240s)` 超时后只返回，未取消/join `cell_body`，也未关闭 sockets、终止 peer 或隔离后续 cell。当前 Hy2 上传已出现 timeout，这会污染后续吞吐、CPU、RSS、handles 数据。修复：采用可取消且可确认退出的 worker/子进程；超时必须清理并记录 worker/peer 退出码和清理结果，下一 cell 必须从干净状态开始。
- [高] `core/src/bench.rs:713-856` 与 `core/artifacts/w4-b0/` —— 当前 raw 交付没有 SS AES-256-GCM、SS ChaCha20-Poly1305、Xray/Sing-box 对照或 CSV；交接说 Hy2 上传是 `cell-error`，实际 JSONL 是 `hy2-quic/up/c1` 和 `up/c8` 均 `timeout`。修复后需在同一候选运行 direct、SOCKS5、两种 SS、TLS/Trojan、QUIC/UDP，上下行、c1/c8，每 cell warmup + 7 timed；输出 JSONL+CSV、TTFB、CPU seconds/GiB、steady/peak RSS、handles、connections、worker/peer exit code，并提供 peer 日志解释 Hy2 失败。PacketTunnel Mach-O 继续明确记录 unavailable。
- [中] `core/artifacts/late_commit_scope_map.md:113` —— `34771ed1` 的 subject 含未转义 `||`，该 Markdown 行列数错位，机器不能稳定解析 changed files。修复：转义管道或改用安全格式，并验证 156/156 行可解析、Git 对象存在、changed files 一致、无未映射。

## 要求

只修改 `ShadowCore-Windows` 内实现/测试/协调产物，不修改 `ShadowCore-Legacy` 或 `analysis`。修复后用项目本地工具链验证，记录真实命令、退出码、限制和未验证项到 `DEVIN_STATUS.md`；运行 `handoff.py ready`，保持候选稳定，等待 Codex 复审。不要把完整单测通过写成 PacketTunnel 性能等价。

(handover to codex now)
