# 当前协议稳定性与资源覆盖（2026-10-13）

**当前生产源码17219dcf完成22/22配置初筛。仍不能认定全功能或全协议性能已复刻PacketTunnel；常规吞吐有开放项。**

代码99aab20b，程序11,970,560字节（11.42MiB），SHA-256 `c4936baee666643e4b9b64caacdd0e3af0083b867927aa27d9eeabc38efdae0a`；生产构建及依赖检查exit0，无libunwind.dll。112项定向验证通过。见[本批UDP背压/gRPC修补](STREAMING_CORE_STABILITY_2026-10-13.md)。

新增修补：可靠UDP保留部分写入的流号/偏移并限制后续接收，关闭时重置；gRPC逐段交付、重复字段与空消息、长度溢出及错误前有效数据的预算处理。单条64MiB消息慢读私有内存194.37→8.82MiB。常规VLESS/gRPC下载仍有下降，不能宣称统一提速。

先前的[共享转发少复制](RELAY_COPY_PERFORMANCE_2026-10-13.md)、[TUIC接收分片](TUIC_FRAGMENT_STABILITY_2026-10-13.md)、[TUIC发送](TUIC_SEND_PERFORMANCE_2026-10-13.md)、[H2交付预算](H2_MEMORY_PERFORMANCE_2026-10-13.md)保留各自原始身份；DoQ500查询历史标记回收、TUIC60KB缓存排空和QUIC句柄租约修补仍在代码中。高精度QUIC等待/固定H2发送批次实验已拒绝，不作为现版优势。

## 当前程序的22配置结果

每格16MiB总载荷，上/下行、1/8并发，预热1次后计时3次；共88格、264计时和88预热样本。每配置另建立64条连接，空闲4秒前后校验PONG、EOF和清理。下表为八并发中位数；内存为64条空闲活跃连接期间的引擎私有内存，不是流量峰值。跨时段数据不直接计算提速百分比。

| 配置 | c8上传 MiB/s | c8下载 MiB/s | 64连接私有内存 MiB | 线程 |
|---|---:|---:|---:|---:|
| vless | 567.35 | 469.70 | 17.76 | 130 |
| vmess | 196.38 | 46.94 | 20.47 | 130 |
| hysteria2 | 23.22 | 17.07 | 39.11 | 129 |
| tuic | 9.42 | 9.87 | 32.91 | 131 |
| trojan | 329.17 | 302.60 | 12.76 | 66 |
| ss-aes | 351.98 | 336.41 | 20.80 | 130 |
| ss-chacha | 332.28 | 309.67 | 21.60 | 130 |
| socks5 | 477.87 | 438.15 | 16.19 | 130 |
| http | 390.56 | 414.83 | 16.18 | 130 |
| direct | 520.50 | 582.63 | 16.14 | 130 |
| snell3 | 294.80 | 166.11 | 20.71 | 130 |
| anytls | 293.34 | 240.45 | 13.66 | 66 |
| vless-tls | 215.56 | 305.18 | 14.96 | 66 |
| vless-ws | 368.90 | 277.72 | 11.24 | 66 |
| vless-grpc | 89.05 | 63.58 | 21.56 | 138 |
| vmess-tls | 148.21 | 238.61 | 15.62 | 66 |
| vmess-ws | 190.30 | 278.73 | 13.58 | 66 |
| vmess-h2 | 106.27 | 49.61 | 23.72 | 137 |
| vmess-grpc | 102.71 | 51.64 | 22.77 | 138 |
| vmess-chacha | 196.74 | 283.82 | 20.87 | 130 |
| hysteria1 | 9.68 | 9.89 | 40.65 | 131 |
| ss-2022 | 342.86 | 598.58 | 20.83 | 130 |

资源检查：BelowNormal、亲和性≤0x3FFF；仅H2允许一个已确认的空闲池连接。Snell3使用项目Go对端，不冒充官方验证。CPU时间有量化误差，0值不表示无开销。VMess等短批量测试的波动仍可见，完整原始样本保留。

仍未完成：原版同条件吞吐/CPU/内存；全注册表及长尾模式；长期、丢包/重排、256活跃连接；H2发送背压与常规吞吐开放项；TUIC packet-ID隔离及异常短回复。历史完整release的1697通过/1失败/194忽略没有被定向通过替代。

[当前原始结果](../core/artifacts/packet-tunnel-audit-2026-10-12/protocol-streaming-core-screen-v1/result.json) · [完整性复核](../core/artifacts/packet-tunnel-audit-2026-10-12/protocol-streaming-core-integrity-v1.json) · [全注册表覆盖](../core/artifacts/packet-tunnel-audit-2026-10-12/protocol-performance-coverage.json) · [后续交接](FOCUSED_AUDIT_HANDOFF_2026-10-12.md)
