# 性能对比总地图（MASTER MAP）

> 交 Windows 侧 / ClientBench owner 的**唯一入口**。2026-10-06 撰写（Qoder，macOS 侧）。
> 关联文档：`README.md`（归档说明与去向）、`MERGE-with-ClientBench.md`（吞吐维度字段级规格）、
> `OPTION-utun-instead-of-ne.md`（NE 替代方案）、`ptcall/HANDOVER.md`（历史结论与坑）。

---

## 0. 目标一句话

在**同一台 Mac、同一窗口、同一 payload/并发/warmup**下，把「**引擎/路径 × 协议 × 入口形态**」三个轴一格一格填满，
每格带**正确的 measurement_class 与可核验的引擎身份**；填不了的要显式标 `unsupported` / `unavailable`，**不许留空、不许冒充**。

## 1. 最终交付物的形状（五张不可混的表）

| # | measurement_class | 回答什么 | 入口 | 状态 |
|---|---|---|---|---|
| ① | `socks_core` | 协议**功能**对不对 + 资源（RSS/线程/CPU 样本） | SOCKS5（+UDP ASSOCIATE） | 他们已跑 |
| ② | `socks_core_throughput` | 哪个**引擎**在给定协议上更快（MB/s、CPU-s/GiB） | SOCKS5/TCP | 我待补协议 + `--json` |
| ③ | `native_utun` | 真内核隧道**路径**的代价与行为 | utun fd | 他们已跑（9/9） |
| ④ | `native_utun_engine` | **引擎以 tun 模式**跑在真 utun 上的横比 | utun fd | 待做（本图新增） |
| ⑤ | `function_replay` | **原版 appex** 的密码层（每记录 AEAD、派发层） | 直接调函数 | 我已跑 |
| — | `native_packet_tunnel` | 真 NE provider 端到端 | NE packetFlow | **unavailable（AMFI）** |

**禁止**：跨 class 排名；探针 cell（1120 B / 3.5 ms）与吞吐 cell（64 MiB / 5 轮）并列；`native_utun` 写成 `native_packet_tunnel`。

---

## 2. 超级大表：三轴可行性地图

图例：✅ 已测到真数据 · ⚠️ 可做但未做 · ❌ 不可能（附原因）

| 引擎 / 路径 | 协议支持（证据） | ② SOCKS 吞吐 | ③④ utun/tun | ⑤ 原版组件 |
|---|---|---|---|---|
| **ShadowCore-Next (Rust, 173,865 行)** | ss/vmess/vless/trojan 有，hysteria/tuic 有引用（待证实现） | ⚠️ SS 路径现为 **1.4 MB/s（坏）**；其他协议未测 | ⚠️ 自带 `tun` 模式 + `-tun-selftest`（需 root） | — |
| **ShadowCore-Legacy (Rust, 50,828 行)** | ss/vmess/vless/trojan 有，hysteria/tuic 少量引用 | ✅ SS：541–612（1 连接）/667–693（8 连接）MB/s；其他协议未测 | ⚠️ 有 utun 抽象（项目已停） | — |
| **Xray (26.3.27)** | ss/vmess/vless/trojan ✅；**hysteria/tuic 不支持**（二进制 0 命中） | ✅ SS：589–641 / 580–665 MB/s | ❌ 无 tun 模式 | — |
| **sing-box (v1.14.1)** | ss/vmess/vless/trojan/hysteria2/tuic ✅（1298 处 hysteria） | ✅ SS：582–587 / 611–686 MB/s | ⚠️ tun 模式（需 root） | — |
| **PacketRelay（他们的终结器）** | raw IPv4 | — | ✅ `native_utun` 9/9（utun4，commit `88d82a96`） | — |
| **原版 Shadowrocket appex** | **ss/vmess/vless/trojan/hysteria/tuic 全有**（98/42/23/19/13/18） | ❌ iOS-only，macOS 进程起不来 | ❌ | ✅ 用 pttool（当前只映射 SS 路径的 VA） |

**协议 vs 引擎的可行格数**（做吞吐前先看这行）：

| 协议 | 能进 ② 的引擎 | 备注 |
|---|---|---|
| Shadowsocks | Next(spath 待修) / Legacy / Xray / sing-box | 目前唯一有实测的一条 |
| VLESS / VMess / Trojan | Next / Legacy / Xray / sing-box | 全部支持，**首选扩展方向** |
| **Hysteria2 / TUIC** | **只有 sing-box**（xray 不支持；Next 待证） | 且需先补 **UDP 通路**（见 §4 P1-5） |

---

## 3. 已证明的事实（别重做）

**他们的（`Benchmark/ClientBench/macos-agent`）**
- `socks_core`：Next **9/9 pass（含 UDP ASSOCIATE）**；Legacy **6 pass + 3 unsupported**（对 UDP ASSOCIATE 回 **code 7**，真实行为差异）。
- `relay_loopback` 9/9；`native_packet_tunnel` **9 unavailable**（preflight：AMFI `-413 No matching profile found`）。
- `native_utun` **9/9**（`utun4` 经 `com.apple.net.utun_control`、真内核路由、UDP echo、teardown `route_restored=true`、
  非 root 时 `unavailable/privilege_required`；只加 `203.0.113.0/24`，默认路由不动）。
- 三条真 bug 已修：空 `relayMapPath`→空 map→SYN 被 RST；watchdog 每次白等 2s（startup 8.3s→345ms）；`benchrelay` 缺 SIGTERM 处理（-9→0）。

**我的（`Archive/ptcall`）**
- SS 吞吐（64 MiB/5 轮中位，窗口 A loadavg 2.96）：direct 2130.8；Xray 640.6/580.0；**Legacy-Rust 612.1/692.6**；
  sing-box 586.7/685.7；Legacy-Go 464.9/576.0；Next-Go 423.8/547.7（1/8 连接 MB/s）。
- Next-Rust 的 SS 路径 **1.4 MB/s / 0.6 MB/s**（两次独立复现，CPU-s/GiB≈0.8/0.1 → 未在干活）；
  而它的 **direct 转发** 3 轮交错为 964/1250/1137 MB/s（Legacy 同配置 1161/1709/1696）→ **问题在它的 SS 出站，不在监听层**。
- 密码层（16 KiB 每记录中位）：Go **1899.1 MB/s**（0.58）／aws-lc 1830 MiB/s（0.56）／RustCrypto 1478（0.69）／
  **原版 libsodium 352.6 MB/s（3.03）**；原版梯子：派发 339.7（3.11）、去派发 332.9、去调度 375.6、chacha(ref) 173.2。
- 结论级：跨 harness 差 16–40% 且排序会翻转；同口径≠可比（同机差 3.8×）；单轮 A/B 无效（我犯过 200× 的错）。

**未做**：VLESS/Trojan/VMess 吞吐、任何 UDP 吞吐、协议 vs 协议、`native_utun_engine`、原版端到端。

---

## 4. 执行路线（Owner / 产出 / 验收）

### P0 — 零依赖，立刻可做
| 任务 | Owner | 产出 | 验收 |
|---|---|---|---|
| `sbench --json`（字段冻结在 `MERGE-with-ClientBench.md §4`） | 我 | 行级 JSON | 每行可 append 进 `cells.jsonl` |
| 接受 `socks_core_throughput` class（同表不同 class） | 他们 | `summary.csv` 可按 class 过滤 | 跨 class 不共表 |
| 把已完成的两条线打成一次正式 run | 他们 | 一个 run-id 的完整 artifacts | 中断可复现 |

### P1 — 协议覆盖（Windows 侧主战场）
每个新协议**必须凑齐五件事**：
1. **对端（服务端）**：优先借 sing-box/xray 当服务端（本机已有二进制），别自写协议实现。
2. **引擎模板**：`socks 入站 → <协议> 出站`；注意现有四种 schema（`sc`/`go`/`sb`/`xr`）**不能混用**。
3. **证明真走了该协议**：对端侧按协议命中 / 握手指纹 / **反向检查**（停掉对端该行必须 FAIL，否则是静默回落）。
4. **UDP 通路**（QUIC 系必需）：客户端边缘加 **UDP ASSOCIATE** + UDP echo/datagram 计数（TCP 不能代替）。
5. **标签**：`path.tunnel / path.cipher / path.client_edge` 三项齐全。

验收：SS 之外至少 **VLESS、Trojan** 各有 ≥3 引擎的非零吞吐行；先出**能力矩阵**再挑格子做吞吐。

### P2 — 隧道轴
| 任务 | Owner | 验收 |
|---|---|---|
| `native_utun_engine`：`Next-Rust(tun)` vs `sing-box(tun)`（xray 无 tun）＋ PacketRelay 参照，同一个 utun + 同一条 test /24 | 他们 | 同窗口 ≥3 轮中位；路由快照 diff 为空 |
| 若坚持要 `native_packet_tunnel`：付费账号＋描述文件，或 `amfi_get_out_of_my_way=1`（**追加** boot-args，勿覆盖）＋重启 | 用户决定 | NE cell 从 unavailable 变有数 |

### P3 — 原版端到端（唯一场地）
mDNS→ **iOS 真机（越狱 + 真 App）**：装真 Shadowrocket，让它作为 NE 跑起来，用同一 payload/并发/轮数测。
在 macOS 上它**永远只能是 `function_replay`**（密码层）——这不是选择，是平台限制。

---

## 5. 接口契约（双方都要遵守）

**我的 `sbench --json` 每行**：`cell_id / platform / measurement_class / comparison_class / harness{name,rev} /
engine{name,version,sha256,cdhash,source_rev} / path{client_edge,tunnel,cipher} / params{payload_bytes,runs,warmup,concurrency[]} /
results[{concurrency,median_bytes_per_s,cpu_s_per_gib,spread_pct}] / window{loadavg_1m,direct_baseline_bytes_per_s} / exit_code`

**他们的 cell**（现有）：`platform / measurement_class / comparison_class / core / test / status / concurrency / bytes /
duration_ms / ttfb / endpoint_hits / {idle,steady,peak}_rss_bytes / thread_count / total_cpu_ms / cleanup.* / exit_code`

**合并一致性要求**：同一 (engine, protocol) 的功能行与吞吐行 **`engine.sha256` 必须相同**（证明同一二进制）。

---

## 6. 方法学硬规则（违反过，付过代价）

1. **单轮 A/B 无效**：warmup + 丢首轮 + 多轮取中位；每轮带一条 `direct` 基线当窗口健康度（我曾因此得出"慢 200×"的错结论，真值 65–75%）。
2. **同窗口才可比**：同机同参数，负载不同差 1.5×；必须记 `window.loadavg_1m`。
3. **跨 harness 不可比**：客户端/origin 不同 → 差 16–40% 且**排序会翻转**。
4. **同口径 ≠ 可比**：Go 与 libsodium 指标形状相同，同机差 3.8×（实现并行块数，不是机器）。
5. **arm64 上 chacha 差异 = 链了哪个加速库**（x/crypto 只有 amd64 asm；aws-lc 快 2.21×）——别读成算法优劣。
6. **静默回落**：喂错 schema 时引擎会静静回落默认端口/直连 → 每格必须做"停掉对端必须 FAIL"的反向检查。
7. **失败要分三态**：起不来 / 起了但零吞吐（协议没通或回落）/ 跑通但慢 —— 三者在结论里含义完全不同。

---

## 7. 风险与未知（先知道，别踩）

- **Next 的 SS 出站坏**（1.4 MB/s）：修好之前，ShadowCore 家族在 ② 表里的代表只有 Legacy；
  若 Legacy 弃用 → **② 表里 ShadowCore 家族无行**。修它之前也别指望它在 VLESS 上正常。
- **xray 无 hysteria2/tuic**：那两格只能出能力矩阵（sing-box 单方）。
- **UDP origin 要新写**（我这边）；他们已有 UDP ASSOCIATE 的一半。
- **NE 与 utun 是两条路**：utun 成功不代表 NE 可用；utun 也不能让 iOS-only 的原版跑起来。
- **路由**：任何隧道测试都只动测试网段，禁止动默认路由；每 cell 前后快照且 teardown diff 为空。
- **产物位置**：别放 `/tmp`（若走"重启解锁 NE"路线会被清空）。

---

## 8. 一句话结论：能不能"一次性搞定"？

- **② SOCKS 吞吐（SS/VLESS/Trojan/VMess × Next/Legacy/Xray/sing-box）**：✅ 可以一次性搞定——补协议 + `--json` + 归集。
- **① 功能/资源**：✅ 已有，扩展协议时同步跑即可。
- **③④ 隧道轴**：⚠️ 路径已通；`native_utun_engine` 可做；**真 NE 要额外解锁**（账号或重启+AMFI）。
- **⑤ 原版**：⚠️ macOS 只能密码层；**端到端必须 iOS 真机**。
- **Hysteria2/TUIC**：⚠️ 只能是能力矩阵 + sing-box 单方（且要先补 UDP）。

→ 所以"一次性"能做到的是 **① + ②**（协议补齐并归集），**③④⑤ 各有前置条件**——把这张图当 checklist，比"一次性全上"更省返工。
