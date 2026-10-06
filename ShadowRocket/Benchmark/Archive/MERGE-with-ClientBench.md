# 跑分方案与合并规格：Archive/ptcall + sbench → ClientBench

> 面向两条线：**Windows 侧**（补齐协议覆盖）与 **ClientBench/macos-agent owner**（接收吞吐 cell）。
> 撰写：2026-10-06。目标：把"引擎吞吐"这一维并进 ClientBench，并且**只在协议覆盖补齐之后**合并。
>
> **总览先看 `MASTER-MAP.md`**（三轴大表与四阶段路线）；本文只保留**吞吐维度的字段级规格**。

---

## 1. 分工（谁做什么）

| 谁 | 做什么 | 完成标志 |
|---|---|---|
| Windows 侧 | 在每个协议上都能"跑得起来并且拉得动数据"：VMess / VLESS / Trojan / SS-2022 /（可选 QUIC 系） | 每个协议至少有一个引擎能进 `socks_core_throughput` 并给出非零吞吐 |
| 我（Archive 侧） | 给 `sbench` 加 `--json`（行级 JSON，字段见 §4）；不改判据、只加输出 | `sbench run --json` 每行一条 JSON，可直接被 append 进 `cells.jsonl` |
| ClientBench owner | 接受新 class `socks_core_throughput`；把吞吐行与现有功能行**同表不同 class** 存放 | `summary.csv` 能按 `measurement_class` 过滤出吞吐子表 |

**先补齐协议，再合并**——这一点用户的判断是对的：只有一个协议的吞吐表并进去是负资产。

---

## 2. 两个仪器各是什么

**Archive/ptcall + sbench（我）**
- 单个自足进程：内存 origin + **自实现 Shadowsocks 服务端** + SOCKS5 客户端 + rusage 计量。
- 被测对象 = 「**socks/http 入站 → 指定协议出站**」的可执行体；`--row "name|bin|args|cfg"` 一行一引擎。
- 指标：`MB/s`、`TTFB`、`CPU-s/GiB`（每 GiB 吞吐耗多少 CPU 秒，主口径）、`median of N`、`spread`。
- 覆盖：**隧道协议仅 Shadowsocks**（aes-256-gcm / chacha20-ietf-poly1305）；客户端边缘仅 SOCKS5/TCP；**无 UDP**；无 TUN。
- 另有 pttool：**按地址**调原版 appex 的叶子函数（`measurement_class=function_replay`），与协议无关。

**ClientBench/macos-agent（他们）**
- Swift agent：`prepare|start|health|run|stop|stats|artifact|relaytest`，JSON stdout 契约，真实 exit code。
- 三类实际产出：`socks_core`（**功能**：http/tcp/udp + 资源采样）、`relay_loopback`（raw IP 经 PacketRelay）、`native_packet_tunnel`（当前一律 unavailable，AMFI 阻挡）。
- cell 字段（现有）：`platform / measurement_class / comparison_class / core / test / status / concurrency / bytes / duration_ms / ttfb / endpoint_hits / {idle,steady,peak}_rss_bytes / thread_count / total_cpu_ms / cleanup.* / exit_code`。
- **没有吞吐字段**（一条 cell 只有 1120 B 探针、3.5 ms）——这就是合并要补的洞。

---

## 3. 对照表

| 维度 | 我（Archive/ptcall） | 他们（ClientBench） | 合并后 |
|---|---|---|---|
| 问题 | 哪个**引擎**在数据面上更快 | 能不能跑、跑得**对不对**、**资源**多少 | 两个维度并列，分 class |
| 单位 | `socks_core_throughput`（吞吐） | `socks_core`（功能）、`native_packet_tunnel`（阻塞） | 至少 4 个 class（§5） |
| 驱动 | 自足 Go harness | Swift agent + 真 NE appex | agent 调 harness 当子进程 |
| 隧道协议 | **仅 SS** | 不区分（功能为主） | 见 §6：逐协议补齐 |
| 客户端边缘 | SOCKS5/TCP | SOCKS5 + UDP ASSOCIATE | 保留他们更全的边缘能力 |
| UDP | ✗ 无 | ✓ 有（且发现 Legacy 回 code 7、Next 支持） | 他们的能力并入能力矩阵 |
| 资源归因 | 只算引擎子进程 rusage 增量 | extension/core PID 的 RSS/线程/CPU 原始样本 | 各用各的，字段区分 |
| 产物 | 文本表（+待加 JSON） | `manifest.json / cells.jsonl / summary.{json,csv} / failures.json / processes/` | 我的行 append 进 `cells.jsonl` |
| 门禁 | 无（自足） | platform/bundle/entitlement/签名/描述文件/extension-point | 保留他们的门禁 |
| 身份溯源 | BUILD-INFO：版本+CDHash+sha256+kernel rev | 记录 core 名与 PID | 我的溯源字段并入 engine 对象（§4） |
| 明显短板 | 单协议、无 UDP、无 NE | 无吞吐 | 互补 |

---

## 4. 合并接口（字段级）

`sbench --json` 每行输出一条对象，建议形如（snake_case，与其 schema 同风格）：

```json
{
  "cell_id": "tp-0001",
  "platform": "macos",
  "measurement_class": "socks_core_throughput",
  "comparison_class": "macos-socks-core-throughput",
  "harness": {"name": "sbench", "rev": "<git short>"},
  "engine": {
    "name": "Xray", "version": "26.3.27",
    "sha256": "…", "cdhash": "…", "source_rev": "…"
  },
  "path": {
    "client_edge": "socks5", "tunnel": "shadowsocks",
    "cipher": "aes-256-gcm", "outbound_directness": "tunnel"
  },
  "params": {"payload_bytes": 67108864, "runs": 5, "warmup": 1, "concurrency": [1, 8]},
  "results": [
    {"concurrency": 1, "median_bytes_per_s": 640600000, "cpu_s_per_gib": 11.54, "spread_pct": 6.2},
    {"concurrency": 8, "median_bytes_per_s": 580000000, "cpu_s_per_gib": 16.97, "spread_pct": 9.1}
  ],
  "window": {"loadavg_1m": 11.3, "direct_baseline_bytes_per_s": 1815700000},
  "exit_code": 0
}
```

要点：
- `window.direct_baseline_bytes_per_s` **必填**——它是"这一轮能不能用"的健康度标尺（见 §7）。
- `engine` 里必须带**可核验身份**（版本/sha256/CDHash/source_rev），否则"哪个二进制跑出来的数"说不清。
- 一行 = 一个 (engine, protocol, cipher, concurrency) 组合；多条 results 允许。

---

## 5. measurement_class 定义（不可混表）

| class | 含义 | 允许的横比 |
|---|---|---|
| `socks_core` | 协议**功能**正确性 + 资源（他们现状） | 同 class 内 |
| `socks_core_throughput` | **吞吐**（本规格新增） | 同 class、同协议、同 cipher、同并发 |
| `function_replay` | 原版 appex 的叶子函数（pttool） | 同 class 内 |
| `native_utun` | root + 内核 utun + 用户态终结（**已实测通过**：commit `88d82a96`、artifacts `macos-utun-003`、`utun4`、9/9 cell、teardown `route_restored=true`） | 同 class 内 |
| **`native_utun_engine`** | **引擎自己以 TUN 模式跑在同一条真 utun 上**（新机会，见 §5.1） | 同 class、同协议、同 test 路由内 |
| `native_packet_tunnel` | 真 NE provider | 同 class 内（**仍 unavailable：AMFI 卡死，与 utun 无关**） |

**禁止**：跨 class 排名；把探针 cell 的 `duration_ms/ttfb` 与吞吐 cell 的 MB/s 并列；把 `native_utun` 写成 `native_packet_tunnel`。

### 5.1 必须分清的三件事（否则会得出错的结论）

1. **`native_utun` ≠ NE**：它是**内核 utun + 你们的 root 用户态终结器**，没有 NetworkExtension 参与；
   NE 依然被 AMFI/provisioning 卡死——`native_utun` 跑通**不代表** NE 能跑，两者必须分开标。
2. **utun 救不了原版**：Shadowrocket 的引擎在 **iOS-only appex** 里（45 个依赖含 UIKit/NetworkExtension），
   macOS 上进程都起不来；utun 替换的是"终结器的传输层"，不能把 iOS appex 变成可跑的 macOS 程序。
   → **原版端到端仍然只有 iOS 真机一条路**；macOS 侧它只能出现在 `function_replay` 里。
3. **新机会：TUN 模式引擎对比**（本 class）：既然 utun + root 已通，就可以把**支持 tun 模式的引擎**自己跑在 utun 上——
   同一个 utun、同一条 test /24 路由、同一窗口内横比：`Next-Rust(tun)` vs `sing-box(tun)`（xray 无 tun）
   ＋ 你们的 `PacketRelay` 作参照。这条与前两项的区别：**它是普通的引擎间对比，只是入口从 SOCKS 换成 utun**，所以有
   `native_utun_engine` 这个单独 class（不能与 `socks_core_throughput` 并表，因为入口形态不同）。

---

## 6. 协议扩展规格（给 Windows 侧）

每加一个协议，需要**四件事**，缺一件就别进表：

1. **对端（服务端）**：最快是借现成实现——让 **sing-box / xray 当服务端**（本机已有 macOS 二进制），
   而不是自己写一个协议服务端。自写约 200–400 行，且要自己承担实现正确性风险。
2. **引擎模板**：把被测引擎配成 `socks 入站 → <该协议> 出站`，指向步骤 1 的对端。参考现有模板
   `sc`（`listen`+`servers`）/`go`（`inbounds`+`servers`）/`sb`/`xr` 四种 schema（**schema 不能混用**）。
3. **逐引擎验证"真的走了该协议"**：这一步最容易翻车。必须至少有一项：
   - 对端侧的**按协议统计**命中（不是只看端口开没开）；
   - 协议指纹/握手指纹（例如 TLS 层的 ALPN、VMess 的 UUID 命中计数）；
   - 反向检查：把对端停掉，该行必须立刻 FAIL——**如果还能跑，说明静默回落了**（我在本机踩过：
     喂错 schema 时引擎会静静回落到默认端口/直连）。
4. **标签**：`path.tunnel = <协议名>`、`path.cipher`、`path.client_edge`；三者构成"这一行到底测了什么"。

**每个协议至少两条对照行**：`direct` 基线（不经隧道）与该协议行，同一窗口。

### 6.1 第 5 件事（2026-10-06 补）：UDP 通路

**QUIC 系协议（Hysteria2 / TUIC）必须先补齐 UDP 通路**，否则连不上表：

| 环 | 现状 | 要做 |
|---|---|---|
| 客户端边缘 | 我这边只有 SOCKS5 **CONNECT（TCP）** | 加 **UDP ASSOCIATE**（ClientBench 那边已有 UDP 部分，可对齐） |
| 测试载荷 | 我这边只有内存 HTTP blob（TCP） | 加 **UDP echo / datagram 计数**（不能用 TCP 代替） |
| 引擎能力 | xray **不支持** HS2/TUIC（装机二进制 `hysteria` 0 命中）；sing-box 支持（1298 处） | 那一格只能出「能力矩阵」，不是排名 |
| 原版 | **支持 HS2/TUIC**，但是 iOS-only → macOS 驱动不了 | 端到端只能回 iOS 真机 |

→ 所以 HS2/TUIC 在 macOS 上的正确产物是：**能力矩阵（谁支持/版本/实测是否真跑通）＋（补 UDP 后）单方可比吞吐**，
而不是"四内核排名"——那个在这个协议上凑不齐四方。

### 6.2 先出能力矩阵，再决定做不做吞吐格

对每个新协议，**先跑一轮"谁能跑"**（引擎×协议的支持矩阵，含版本与实测是否真通），再对能跑的格子做吞吐。
这样得到的是少量真实数据 + 大量诚实的 `unsupported`，而不是一大片空单元格。

---

## 7. 必须继承的方法学纪律（含我踩过的坑）

1. **单轮 A/B 无效**：必须 warmup、丢弃首轮、多轮取中位，且每轮都放一条 `direct` 基线当窗口健康度标尺。
   （我在本机用单轮 + 冷启动得出过"Next 慢 200×"的错结论，实际是 65–75%。）
2. **同窗口才有意义**：同一台机器同参数，负载不同会差 1.5×；跨窗口/跨机器一律带上 `window.loadavg_1m`。
3. **跨 harness 不可比**：两套客户端/两个 origin 之间差 16–40% 且**排序会翻转**；要横比就用同一 harness。
4. **"同口径 ≠ 可比"**：Go 的 AES-GCM 与 libsodium 指标形状相同，同机差 3.8×（那是实现并行块数，不是机器）。
5. **arm64 上的 chacha20 差异是"链了哪个加速库"**：`x/crypto` 只有 amd64 汇编（arm64 回退通用），
   Rust 侧还有带汇编的 aws-lc（快 2.21×）。别把这种差异读成"算法优劣"。

---

## 8. 合并完成的验收

1. `cells.jsonl` 中同一个 (engine, protocol) 同时有 `socks_core`（功能）与 `socks_core_throughput`（吞吐）两条，
   且两行的 `engine.sha256` **一致**（证明是同一个二进制）。
2. `summary.csv` 能按 `measurement_class` 过滤；跨 class 行不出现在同一张排名里。
3. 每条吞吐行都带 `window.direct_baseline_bytes_per_s` 与 `engine.sha256`。
4. 至少 SS + 两种新协议（例如 VLESS、Trojan）各有 ≥3 个引擎的非零吞吐行。
5. `failures.json` 里能区分三种失败：**起不来** / **起了但零吞吐**（协议没通或路径回落）/ **跑通但慢**。

---

## 9. 不在范围内

- 不声称"NE 跑通了"：本规格不触碰 NE；`native_packet_tunnel` 仍受 AMFI 限制。
- 不用本规格的数字回答"原版 Shadowrocket 的端到端吞吐"——那唯一可测的面是 `function_replay`（pttool），
  它测的是叶子函数，不是隧道路径。
