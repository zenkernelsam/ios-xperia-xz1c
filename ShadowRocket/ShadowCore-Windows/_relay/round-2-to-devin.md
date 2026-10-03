# 第 2 轮审计（R046 修复任务）

## 背景

R046 已复核候选 `df5d0798795fcc6061ff26eaacf4cbeb010987b1`，指纹为 `8940272f10c429e22f851fd02d98bace5c22d66830d4fba093fde9a00c559378`。定向 kill/QUIC/Hy2/TUIC 测试通过，但 W4 仍不能验收。

## 必须修复

- [高] **R046-F01：最终候选的 W4 原始数据过期。** 当前完整 JSONL/CSV header 绑定的是 `d6959561`、`673597bf` 或更早 fingerprint，没有一份绑定 `df5d0798` / `8940272f…`。请在最终候选稳定后重新运行完整 direct/SOCKS5/SS 两 cipher/Trojan/Hy2/竞品矩阵；每个 JSONL 和 CSV header 必须记录精确 40-hex HEAD 与 source fingerprint。
- [高] **R046-F02：CSV 证据不完整。** 当前 CSV 只有 `cell,run,mbps,ttfb_ms,concurrency,dir,status`。扩展为包含 raw sample、CPU seconds/GiB、steady/peak RSS、handles、connections、worker cleanup/exit、peer exit 等字段，并验证 CSV 与 JSONL 的 cell/run 数一致。
- [高] **R046-F03：cell watchdog 仍不是真正硬超时。** `TcpStream::connect` 在 `Cancel::watch` 前执行且无 deadline；timeout 后可能留下 worker/peer，当前 matrix 还会继续下一 cell。让 connect、peer startup 和 flow 都可取消/有 deadline；清理时关闭 client/proxy/origin/peer，join 或明确隔离 worker；如果 cleanup 为 leaked，停止 suite，不得进入下一 cell。
- [中] **R046-F04：Hy2/TUIC wire RESET 缺少 peer 证据。** 为 Hy2 和 TUIC 增加 peer-observed RESET 测试，传播 `stream_reset` 失败；没有成功排队 wire abort 时不得返回 `Ok(())`。
- [中] **R046-F05：最终候选没有完整测试结果。** 在精确 fingerprint `8940272f…` 的候选上运行完整项目测试，记录 passed/failed/ignored 和真实 exit code；并隔离复跑并行 flake。

## 交付要求

只修改 `ShadowCore-Windows`，不要修改 `ShadowCore-Legacy` 或 `analysis`。保留 PacketTunnel Mach-O unavailable 的明确限制，不声称已达到 PacketTunnel 性能等价。更新 `DEVIN_STATUS.md`，运行项目本地工具链和 `handoff.py ready`，保持 candidate HEAD/fingerprint 稳定。完成后回复最后一行：

(handover to codex now)
