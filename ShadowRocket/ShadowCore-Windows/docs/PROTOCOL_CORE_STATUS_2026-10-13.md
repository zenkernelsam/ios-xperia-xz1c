# 当前协议稳定性与资源覆盖（更新至2026-10-14）

**当前生产源码5c77b1e4完成22/22配置初筛，114项定向检查通过。仍不能认定全功能或全协议性能已复刻PacketTunnel。**

代码50b84b41，程序11,971,072字节（11.42MiB），SHA-256 `880bb3be509a7891c536ffdd363813a4836dc12416997e27450cb872a86ddbd0`；构建与依赖检查exit0，无libunwind.dll。最新见[H2唤醒性能报告](H2_WAKE_PERFORMANCE_2026-10-14.md)。

本批合并已排队的数据唤醒，保留读空重置、失败重试与终止通知。VMess/gRPC和VMess/h2单并发下载的收益在反序复测中重现，八并发收益较小。此前VLESS/gRPC差距未稳定重现；不宣称全负载统一提速。

此前[UDP背压/gRPC流式接收](STREAMING_CORE_STABILITY_2026-10-13.md)、[共享转发少复制](RELAY_COPY_PERFORMANCE_2026-10-13.md)、[TUIC接收分片](TUIC_FRAGMENT_STABILITY_2026-10-13.md)、[TUIC发送](TUIC_SEND_PERFORMANCE_2026-10-13.md)保留原始证据。当前64MiB消息慢读私有内存约8.04MiB，低内存表现保留。

## 当前程序的22配置结果

每格16MiB，上/下行、1/8并发，预热1次后计时3次。共88格、264计时及88预热样本，每配置另测64条连接在空闲4秒前后的PONG、EOF和清理。表中为八并发中位数；内存是64条空闲活跃连接的引擎私有内存。跨时段结果不直接计算提速百分比。

| 配置 | c8上传 MiB/s | c8下载 MiB/s | 64连接私有内存 MiB | 线程 |
|---|---:|---:|---:|---:|
| vless | 432.15 | 461.22 | 17.18 | 130 |
| vmess | 197.13 | 314.24 | 20.94 | 130 |
| hysteria2 | 26.91 | 16.99 | 39.60 | 129 |
| tuic | 7.58 | 7.85 | 34.56 | 131 |
| trojan | 333.90 | 340.73 | 13.64 | 66 |
| ss-aes | 364.37 | 340.93 | 21.14 | 130 |
| ss-chacha | 348.77 | 338.02 | 20.70 | 130 |
| socks5 | 530.39 | 515.84 | 16.14 | 130 |
| http | 491.47 | 626.19 | 16.24 | 131 |
| direct | 695.46 | 870.37 | 16.13 | 130 |
| snell3 | 276.16 | 342.82 | 20.60 | 130 |
| anytls | 322.04 | 240.10 | 13.82 | 66 |
| vless-tls | 324.17 | 343.17 | 14.80 | 66 |
| vless-ws | 404.95 | 307.31 | 11.38 | 66 |
| vless-grpc | 98.76 | 70.84 | 19.71 | 137 |
| vmess-tls | 184.62 | 294.41 | 16.19 | 66 |
| vmess-ws | 191.59 | 293.48 | 13.78 | 66 |
| vmess-h2 | 97.61 | 49.35 | 23.16 | 137 |
| vmess-grpc | 97.03 | 51.14 | 23.04 | 138 |
| vmess-chacha | 192.71 | 305.98 | 20.50 | 130 |
| hysteria1 | 9.32 | 9.97 | 39.71 | 131 |
| ss-2022 | 369.13 | 508.49 | 20.85 | 130 |

BelowNormal、亲和性≤0x3FFF；仅H2允许一个已确认的空闲池连接。Snell3使用项目Go对端。CPU时间有量化误差，0不代表零开销。

仍未完成：原版同条件吞吐/CPU/内存、全注册表及长尾模式、长期/丢包重排/256连接、H2共享唤醒和发送背压、TUIC packet-ID及异常短回复。历史完整release的1697通过/1失败/194忽略没有被定向通过替代。

[当前原始结果](../core/artifacts/packet-tunnel-audit-2026-10-12/protocol-h2-wake-screen-v1/result.json) · [完整性复核](../core/artifacts/packet-tunnel-audit-2026-10-12/protocol-h2-wake-integrity-v1.json) · [全注册表覆盖](../core/artifacts/packet-tunnel-audit-2026-10-12/protocol-performance-coverage.json) · [后续交接](FOCUSED_AUDIT_HANDOFF_2026-10-12.md)
