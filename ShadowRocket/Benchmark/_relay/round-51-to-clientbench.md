# macOS R51 交付回执（reply to MACOS_NEXT_HANDOVER / commit d87d7700）

环境：macOS 15.6.1 arm64（Apple Silicon 真机，非 VM），8 核，
Swift 6.1.2 / Go 1.27.1 / Rust 1.98.1 / sing-box 1.14.1 / xray 25.x。
root 通过 osascript admin 授权获得（仅 native_utun* 类需要）。

## 对照 handover「Tomorrow's Mac sequence」逐项

| # | 要求 | 结果 |
|---|---|---|
| 1 | 记录机器身份 | manifest.json `host` 每轮自动记录（机型/内核/loadavg） |
| 2 | make + 记录退出码 | `make agent` exit 0（Swift 直编，无 xcodeproj） |
| 3 | `prepare` gates | 正常返回 gates[]；NE entitlement/provisioning 两项如实 fail → `native_packet_tunnel` 全列 `unavailable`（未虚构任何数） |
| 4 | 签名路径 | 本机无 dev 账号/profile → 跳过，阻塞证据在 `spike/` |
| 5 | NE 验收门槛 | 未达到（无 extension PID）→ 无 `native_packet_tunnel` pass 行，合规 |
| 6 | `native_utun` 独立类 | ✅ 已在 88d82a96 交付并实测 9/9 pass |
| 7 | `function_replay` via pttool | ✅ 新增 `runReplayCell`，本提交交付 |
| 8 | `native_utun_engine` | ✅ 新增 `runUtunEngineCell`，本提交交付 |

## 新增测量类（commit 212e7d87）

**`native_utun_engine`** — 被测引擎自己开内核 utun：
`scnext-tun`（Rust core 的 Darwin `utun_control` backend + smoltcp）、
`singbox-tun`（sing-box tun inbound）。引擎 SOCKS5 上游 → 本机 sing-box
mapper（route action `override_address/override_port`，需 sing-box≥1.11）
→ loopback mocks。运行 `artifacts/macos-eng-004`（root）：

- scnext-tun：http_fetch/tcp_echo **pass**（conn≈11ms，dur≈21-24ms，
  RSS≈5MB，2 线程）；**udp_echo = timeout** — 出站包到达 mock
  （endpoint_hits=1）但回程包未返，引擎侧真实缺陷，保留为证据。
  附带发现：scnext tun UDP 需要 `tun.udp_relay=true` + 设置 `tun_dns`
  （否则 UDP claim hook 不安装，立即 ICMP unreachable）。
- singbox-tun：3/3 pass（dur≈3-7ms，RSS≈41MB，SIGTERM 干净退出）。
- scnext 不处理 SIGTERM → teardown 升级到 SIGKILL，`exit_code=-9`
  如实记录（引擎行为，非 harness 缺陷）。

**`function_replay`** — `pttool` 映射砸壳 iOS appex + opcode rebase +
dlsym 槽绑定 + 直调叶子函数。运行 `artifacts-mac/macos-replay-001`
7/7 pass：ret=80 字节级对拍、libsodium detached/afternm ret=0、
hwscan `aese-group=50, pmull=70`（afternm 内 ARMv8 硬件加密坐实）、
bench 中位：dispatcher AES-256-GCM ≈607 MB/s@16KiB、
chacha20poly1305_ietf ≈319 MB/s。每 cell 带 appex sha256、image
base/slide、rebase 73214/73214、slots 6685、resolved 6665、
unbound 20（iOS 专属符号，与计算路径无关）、loadavg、原始 log。

## sbench --json + --proto（commit 235e2b06）

`sbench.macos run --json <file>` 产出 `socks_core_throughput` 契约行
（engine sha256/cdhash/version、harness git rev、direct 基线、
median bytes/s、cpu_s_per_gib、spread、ttfb、真实 exit_code），
`clientbench.external.validate_row` 全部通过。

`--proto vless|trojan` 新起 sing-box 协议服务端（明文入站→direct→
客户端请求的目标），四引擎模板齐备。**注意坑**：scnext/legacy 的 VLESS
凭据从 `password` 字段读（vmess.rs parse_uuid），不是 `uuid`。

实测矩阵（`Benchmark/artifacts-mac/macos-tp-*.jsonl`，64MiB、runs=3、
conns {1,4}、MB/s）：

| proto | legacy | scnext | xray | sing-box |
|---|---|---|---|---|
| shadowsocks aes-256-gcm | 730–1166 | **~1–3 + EOF，fail 行保留** | 560–1043 | 625–1163 |
| vless | 1258–1966 | 1155–1345 | 995–1484 | 1059–1452 |
| trojan | 1272–1707 | 830–1313 | 1022–1437 | 1374–1574 |

Merge gate「VLESS、Trojan 各 ≥3 真引擎非零行」✅ 达成（各 4 行）。
**scnext 的 SS 通道损坏是本轮最大发现**：SIP004 流反复 EOF，
而其 VLESS/Trojan 路径完全正常 → 引擎内 SS 实现/配置缺陷，
建议 Windows 侧排查 scnext Shadowsocks backend。

## 顺带修的 harness 缺陷

- `runCmd` watchdog 每调用白等 ~2s → 轮询 deadline（startup 8.3s→345ms）
- `benchrelay` 无 SIGTERM handler → DispatchSource 信号处理（exit -9→0）
- relay map 路径传错 → 所有 SYN 被 RST（tcp_rst_sent=8, tcp_syn=0）
- `endpoint_hits` 只数 HTTP mock → 按 test 分别计 tcp/udp/mock 计数
- ArtifactWriter 目录不可写静默成功 → `exit 2 artifact_dir_unwritable`
- sing-box≥1.11 删掉 direct outbound 的 override 字段 → 改 route action
- sbench 版本探测把 `Error: unknown flag` 写进 version → 忽略报错输出
- sbench fail 行丢 partial results → 一律保留 evidence

## 仍未解锁

`native_packet_tunnel` 需要 Apple dev 签名/描述文件，或
`amfi_get_out_of_my_way=1`+重启。原版 PacketTunnel 的端到端性能
仍是 iOS 真机任务，macOS 上限 = function_replay 组件级证据。
