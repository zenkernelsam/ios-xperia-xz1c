 # macOS PacketTunnel Benchmark Agent Handover

 ## 结论

 这个方案可行，但只能在 macOS 实机或具备 NetworkExtension 支持的 macOS 环境完成。Windows 上无法启动 Mach-O PacketTunnel，也无法代替 macOS 的 NE 签名、entitlement、用户批准和 utun 路径。

 IDA Pro 在 Windows 上加载 PacketTunnel 可以继续提供静态/反编译证据，但不能证明 NE runtime、真实包路径或性能。IDA 目录保持只读。

 公平对比应采用：

 \`\`\`
 同一台 Mac
 同一端点
 同一 payload
 同一并发
 同一时间窗口
 PacketTunnel / ShadowCore / sing-box / xray-core
 \`\`\`

 ClientBench 的 Windows 结果不能和 Mac 结果直接混表。正确做法是让 ClientBench 负责测试编排和 artifact schema，让每个核心在所属平台生成原始测量。

 ## 推荐拓扑

 \`\`\`
 Windows ClientBench controller
         │ SSH 或 HTTPS/Unix-socket bridge
         ▼
 macOS benchmark-agent
         │
         ├─ NETunnelProviderManager 启动/停止 PacketTunnel
         ├─ 配置 NEPacketTunnelNetworkSettings
         ├─ 运行统一 origin / echo / DNS mock
         ├─ 采集 PacketTunnel extension 的 CPU/RSS/启动时间
         └─ 输出 ClientBench JSON/JSONL/CSV artifacts
 \`\`\`

 macOS agent 应提供最小控制接口：

 - \`prepare\`: 接收节点、端点、测试参数、脱敏后的配置。
 - \`start\`: 通过 \`NETunnelProviderManager\` 启动 PacketTunnel。
 - \`health\`: 返回 utun/路由/握手状态、extension PID、启动耗时。
 - \`run\`: 执行一个隔离 cell，返回原始样本和真实 peer exit code。
 - \`stop\`: 停止 tunnel、清除路由、确认进程和端口清理。
 - \`stats\`: 返回 CPU、RSS、线程、句柄等系统可见指标。
 - \`artifact\`: 返回 JSON/JSONL/CSV 和脱敏日志。

 推荐先用 Unix domain socket 或 localhost HTTPS；SSH 只负责启动 agent、传输命令和拉取 artifact。

 ## PacketTunnel 的两种接入方式

 ### A. PacketTunnel 有本地 SOCKS/HTTP ingress

 这是最容易接入 ClientBench 的形式。macOS adapter 可以直接复用 ClientBench 的 L0–L7 TCP/SOCKS probe，只需要：

 1. 启动 NE tunnel。
 2. 等待本地 ingress ready。
 3. 使用统一的 origin、DNS、UDP echo 和 speedtest mock。
 4. 把 extension 进程树和 ingress sidecar 纳入资源采样。

 ### B. PacketTunnel 只有 TUN/packetFlow

 这更符合标准 \`NEPacketTunnelProvider\`。此时不能把它假装成普通 SOCKS core。需要新增 \`packet_tunnel_macos\` adapter：

 1. 使用 \`NETunnelProviderManager\` 启动 extension。
 2. 由 provider 配置专用的 tunnel IPv4/IPv6 地址和路由。
 3. 让测试流量明确命中 utun，而不是依赖系统默认路由。
 4. 通过 \`packetFlow\` 读写或由 provider 的真实转发路径处理 IP 包。
 5. 为 L0/L1/L2 建立 raw-IP probe；SOCKS-only cell 标记为 \`unsupported_by_adapter\`。
 6. L5/L7 必须确认 endpoint hit counter，避免 loopback 直连绕过 tunnel。

 如果 PacketTunnel 代码只能作为 iOS extension 使用，而 macOS 没有可签名的 PacketTunnel provider bundle，则无法进行真实 NE benchmark。需要先提供 macOS target、entitlement 和签名配置。

 ## macOS 启停要求

 agent 需要使用：

 - \`NETunnelProviderManager.loadFromPreferences\`
 - \`NETunnelProviderProtocol.providerBundleIdentifier\`
 - \`NETunnelProviderManager.saveToPreferences\`
 - \`startVPNTunnel\`
 - \`stopVPNTunnel\`
 - \`NEPacketTunnelNetworkSettings\`

 启动记录必须包含：

 - macOS 版本、CPU、内存；
 - agent 版本；
 - provider bundle identifier；
 - PacketTunnel 配置 hash；
 - tunnel interface/utun 名称；
 - extension PID；
 - 启动到 ready 的时间；
 - 路由和 DNS 设置摘要；
 - 每个命令真实 exit code。

 不要把 route 全局改动留在系统中。每个 cell 必须记录启动前后路由差异，并在 teardown 后确认恢复。

 ## 资源测量

 PacketTunnel 的资源通常属于 NetworkExtension extension 进程，不能只测控制 agent。agent 必须：

 - 发现并记录 provider extension PID；
 - 采集 extension 及其子进程 CPU/RSS/线程；
 - 记录采样权限不足字段；
 - 将 agent 开销单独归入 \`runner\`；
 - 保留每次 raw sample，不只记录平均值。

 推荐使用 macOS 的 \`proc_pidinfo\`、\`proc_pid_rusage\`、\`psutil\` 或等价 API。指标至少包括：

 - startup ms；
 - CPU seconds/GiB；
 - steady RSS；
 - peak RSS；
 - throughput；
 - TTFB；
 - packet loss/dup/reorder；
 - extension exit/cleanup；
 - endpoint hit count。

 ## 公平性规则

 PacketTunnel、ShadowCore、sing-box、xray-core 必须使用相同：

 - payload 大小；
 - 连接数和并发数；
 - warmup 次数；
 - timed runs，建议每个矩阵点至少 7 次；
 - origin/DNS/UDP endpoint；
 - 测试窗口和机器负载；
 - cleanup 和超时规则。

 结果分为：

 - \`macos-ne-packet-tunnel\`
 - \`macos-socks-core\`
 - \`macos-competitor\`
 - \`windows-shadowcore\`

 不同平台、不同 harness、不同 endpoint 不得放在同一张性能表中。

 ## 第一阶段最小验收

 先不要跑完整 L0–L7。先完成这 8 项：

 1. macOS agent 能启动并停止 PacketTunnel。
 2. provider bundle、entitlement、用户批准均有效。
 3. 能确认真实 extension PID。
 4. 能确认测试流量经过 utun/PacketTunnel。
 5. 能运行一个固定 HTTP origin，endpoint hit count 正确。
 6. 能运行一个固定 TCP/UDP echo。
 7. teardown 后路由、utun、进程和端口全部清理。
 8. 输出一份包含真实 exit code 和 raw samples 的 machine-readable artifact。

 只有这 8 项通过后，才加入 ClientBench 的 macOS matrix。

 ## 第二阶段矩阵

 建议先做：

 - direct baseline；
 - PacketTunnel TCP；
 - PacketTunnel UDP；
 - ShadowCore TCP；
 - ShadowCore UDP；
 - sing-box；
 - xray-core。

 每个单元记录同一 origin、payload、并发 1/8、warmup 加至少 7 次 timed run。QUIC、真实订阅和公网节点另列为 unavailable/unsupported，不能先填成 pass。

 ## 不能声称的结果

 在 macOS agent 完成前，不能声称：

 - PacketTunnel 与 ShadowCore 性能等价；
 - PacketTunnel 的 CPU/RSS 低于 ShadowCore；
 - Windows ClientBench 已完成 PacketTunnel 对照；
 - iOS NE 行为等于 macOS NE 行为；
 - 静态 IDA 证据等于运行时性能证据。

 ## 建议交付文件

 macOS 侧建议新增：

 - \`macos-agent/PacketTunnelBenchAgent.swift\`
 - \`macos-agent/PacketTunnelAdapter.swift\`
 - \`macos-agent/NEController.swift\`
 - \`macos-agent/ResourceSampler.swift\`
 - \`macos-agent/ArtifactWriter.swift\`
 - \`macos-agent/README.md\`
 - \`artifacts/macos-packet-tunnel/<run-id>/manifest.json\`
 - \`artifacts/macos-packet-tunnel/<run-id>/cells.jsonl\`
 - \`artifacts/macos-packet-tunnel/<run-id>/summary.json\`

 Windows ClientBench 只负责读取这些 artifact，并在报告中保留 \`platform=macos\` 和 \`measurement_class= native_packet_tunnel\`。

 ## Go/No-Go

 Go：拥有可签名的 macOS PacketTunnel provider、NetworkExtension entitlement、可启动的 host/agent，并能确认真实 utun 流量。

 No-Go：只有孤立 Mach-O 二进制，没有 macOS provider bundle/签名/entitlement，或无法确认测试流量经过 PacketTunnel。此时只能做 IDA 静态分析，不能生成公平性能结论。
