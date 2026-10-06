# HANDOVER — shadowrocket-ptcall

> **【归档说明 2026-10-06】**
> 1. **本目录已归档**：从 `ShadowRocket/analysis/ptcall/` 整体移到 `ShadowRocket/Benchmark/Archive/ptcall/`（`git mv`，历史保留）。
>    下文出现的旧路径 `analysis/ptcall/...` 一律按此换算；**操作性命令**已在本次归档中改为新路径。
> 2. **背景变更**：本项目用的内核自 2026-10-06 起更名为 **ShadowCore-Legacy**，且**不再继续**
>    （Windows 端的 **ShadowCore-Next** 由另一条线——Devin SWE-2 + GPT 审核——维护）。
>    因此本文的结论仍是有效的历史测量，但**不再有后续维护**。
> 3. **方向变更**：后续对比走 `Benchmark/ClientBench/` 的 macOS NetworkExtension 路线
>    （见 `Benchmark/Archive/README.md`）。本项目可测的东西仍然是：
>    原版 appex 的**组件级** AEAD（pttool）+ 三个 SOCKS 内核的同口径表；
>    它**不能**回答“原版引擎的端到端吞吐”（那需要可签名的 macOS NE provider）。
> 4. **两处更正（2026-10-06 补）**：
>    ① **原版是多协议引擎，不是只有 SS**：二进制里 `hysteria 98 · tuic 42 · vless 23 · trojan 19 · vmess 13 · ss 18`；
>    本项目只是**只映射了 SS 路径的那几个地址**（见 `run.sh` 的 VA_*）。
>    ② **原版端到端的唯一场地是 iOS 真机**：它是 iOS-only 二进制（依赖 UIKit/NetworkExtension 等），
>    macOS 上进程都起不来；macOS 侧的天花板是密码层（`function_replay`）。详见 `../README.md`。
>
> 任务 id：`shadowrocket-ptcall`（**自拟**。系统侧 `GetGoal` 返回 `No active goal`，无权威 id 可用）
> 生成时间：2026-09-20（v1，上一会话，VM 内）
> **更新：2026-09-20（v2，本轮会话）**：产物已落盘、字节级对拍已复现、**§10.2 结论被推翻并更正**、§4.3 方法被否、新增 ShadowCore 同口径 bench
> 适用：在另一个 IDE 的新会话里无损接续

---

## 0. v2 更新：本轮做了什么、推翻了什么

> 本节是本轮（v2）的**权威结论**。§4/§10 里被本节点名的旧判断一律以本节为准。

### 0.1 产物落盘完成（§4.1 验收通过）

落盘位置由用户拍板：`ShadowRocket/analysis/ptcall/`。

| 文件 | 作用 | 是否入库 |
|---|---|---|
| `gen_slots.py` | Mach-O 解析器：段几何 + dyld rebase/bind 流解析 → 生成槽表 | 入库 |
| `pttool.c` | 映射型 harness：按 opcode 精确重定位、dlsym 回填槽、调用、计时、崩溃定址 | 入库 |
| `gcmref.go` | Go 标准库 AES-256-GCM 参考（对拍 + 同机硬件参考列） | 入库 |
| `run.sh` | 一键复现：`bash run.sh build\|verify\|hw\|go\|bench\|all` | 入库 |
| `pt_slots.h` | 生成物（6742 行/6685 槽） | 生成，**已加 gitignore** |
| `pttool` | 编译产物 | 生成，**已加 gitignore** |

复现验收（`bash run.sh verify`，逐字节）：

```
ct  = e6197e2e41ce04b86a6c8dd80b77ced160bd4b0386a2547b84173c9d63b66b1ef25765dc8b07751a77b52ee32557add6772a747b56e52c4979673165984dbb8f
tag = 4be5bfb71996c6878070dad5bf997021          # 与 gcmref.go 完全一致
派发器 ret = 80 = len+16 ; nonce_after = a1a1a2a3…（sodium_increment 生效）
```

harness 自检：`rebase(opcode)=73214/73214`、`slots=6685`、`resolved=6665`、`unbound=20`。
未解析的 20 个全是 iOS 专属（WidgetKit 11 个、`_OBJC_CLASS_$_UIDevice`、`dyld_stub_binder`）与 3 个自引用哑符号（`__sodium_dummy_symbol_to_prevent_memcmp_lto`、两个 `dastrie/kcp` 静态量）——与引擎计算路径无关；要刷新清单就用 `./pttool <bin> <key> <nonce> --list-unbound`。

**一键复现已实测**：本轮用当前脚本完整跑了一遍 `bash run.sh all`（gen_slots → clang → Go 参考 → 派发器对拍 → libsodium 对拍 → hw → go → bench 全段无错），日志见 `_run_all_final.log`。

### 0.2 §10.2 被推翻：原版 AES-256-GCM 走的是 **ARMv8 硬件 AES/PMULL**，不是软件实现

证据（都可复现）：

1. `bash run.sh hw`（harness 自己数目标函数内的加密指令）：
   - `beforenm 0x10040749c` (872 B)：`aese-group=18 pmull=14`
   - `afternm 0x100407804` (3660 B)：`aese-group=50 pmull=70`
   - `chacha20poly1305_ietf_encrypt_detached 0x100409920` (484 B)：`0 / 0`
2. 反汇编（`llvm-objdump --disassemble`）：`beforenm` 本体第 5 条指令就是 `aese.16b v4, v0`（`aese` + 零轮密钥 + `tbl` 建表）；`afternm` 数据主循环里是 `ldr q6,[x23]` / `aese.16b v7, v6` 这种**单块串行**形态。
3. VM 暴露 `hw.optional.arm.FEAT_AES=1`、`FEAT_PMULL=1`；同机参照：`openssl speed -evp aes-256-gcm` 16 KiB = **2071 MB/s**，Go 标准库 = **1505 MB/s**。
4. **上一轮为什么误判**：`aes256gcm` 的实现是**编译期静态绑定并内联**的——所以既没有任何实现变体符号，`_sodium_init` 里也没有它的 `pick_best`（对比 AEGIS 有 soft/armcrypto 两个变体 + 运行期 pick_best）。"没有变体符号"≠"软件实现"。

**但**它是个**延迟受限的单块串行实现**：实测 232 MB/s ≈ 12 cycles/byte，比同机 Go（1505）慢 6.5×、比 openssl（2071）慢 9×。

→ 结论改写：用 `aes-256-gcm` 比"实现质量"**仍然不公平**，但理由从"原版是软件实现"变成"**原版这条实现比主流库差 6–9 倍**"。

### 0.3 §4.3 被否："chacha20 加速对照"在方法上不成立

- `__crypto_stream_chacha20_pick_best_implementation`(0x1004186c0) 是**空函数**：`mov w0,#0x0; ret`。此构建**根本不存在 chacha 加速变体**，没有第二实现可对照 → §4.3 的整条思路作废。
- `_sodium_runtime_get_cpu_features`(0x100417bd4) 只是 3 条指令的桩（把 bss 两个字节写 1 后 `mov w0,#0; ret`），**不可能崩**；本轮 `--init 0x100417bd4` 实测返回 0。上一轮"崩在该函数内部"应属误判（本轮未复现，成因见 §7 新坑）。
- 顺带查清 AEGIS 变体选择机制：app 自己的方法表在**链接期**就指向 soft 实现（`off_1007E8060 = 0x1007fedd8 = _aegis128l_soft_implementation`；`0x28/0x29` 同理），而 `pick_best` 只写 libsodium 自己的 static 副本（`0x1007fedb8`），**改不动 app 的表**。实测：`--init 0x100417bd4 --init 0x10040741c --method 0x28` 后仍是 12.0 MB/s（未加时 13.6 MB/s），无改善。
  - 因此 method `0x28/0x29`（AEGIS-128L/256）在组件级外挂下**恒为 soft 实现**，其数字代表的是 soft，不是 armcrypto。

### 0.4 正式出数（§4.2）

**权威数字：在机器空闲窗口重测（`loadavg(1m)` 5.4–6.4），pttool 侧 `RUNS=9`、`ITERS=20000`（1364 B 行 `ITERS=200000`）。**

| 路径 | 记录 | ns/记录(中位) | MB/s(中位) | CPU-s/GiB | spread |
|---|---|---|---|---|---|
| 原版派发器 `sub_10010EA00` | 16 KiB | 65 922 | **248.5** | 4.06 | 25.3% |
| 原版派发器 `sub_10010EA00` | 1364 B | 5 598 | **243.7** | 4.26 | 5.4% |
| 上游 `encrypt_detached`（含每记录密钥调度） | 16 KiB | 63 986 | **256.1** | 4.02 | 23.8% |
| 上游 `encrypt_detached_afternm`（子密钥已预算） | 16 KiB | 63 413 | **258.4** | 3.95 | 38.3% |
| 上游 chacha20-ietf（唯一实现） | 16 KiB | 114 450 | **143.2** | 7.48 | 43.1% |
| 上游 AEGIS-128L（soft，链接期钉死） | 16 KiB | 1 284 572 | **12.8** | 80.02 | 27.7% |

同机参照列（同一干净窗口）：

| 参照 | 16 KiB |
|---|---|
| Go 标准库 aes-256-gcm（复用 cipher） | 1348.7 MB/s |
| Go 标准库 aes-256-gcm（每记录重建 cipher） | 1246.8 MB/s |
| openssl aes-256-gcm（早一窗口实测） | 2071 MB/s |
| openssl chacha20-poly1305（早） | 529 MB/s |

> VM 噪声实况：即使 `loadavg≈6`，16 KiB 行的 run-to-run spread 仍达 24–43%（最差单轮 200.8 MB/s vs 最好 299.9）。→ **引用绝对值必须带 spread；跨运行比较是错的。** 1364 B 行 spread 仅 5.4%（迭代多、单片时间短），反而更可信。

#### 0.4.0 【方法学】主口径应该用 `CPU-s/GiB`，不是 MB/s

同一行、同一份脚本、三个不同窗口（`bash run.sh all/bench` 各跑一次）：

| 窗口 | loadavg(1m) | 派发器 16 KiB MB/s | spread | 派发器 16 KiB CPU-s/GiB |
|---|---|---|---|---|
| 负载窗口 | 19–28 | 232.2 | 6.3% | 4.45 |
| 干净窗口 A（RUNS=9） | 5.4–6.4 | 248.5 | 25.3% | 4.06 |
| 干净窗口 B（RUNS=5） | 3.6 | 234.7 | 19.2% | 3.89 |

→ **MB/s 跨窗口漂 ±20%，`CPU-s/GiB` 只漂 ±10%**：吞吐受“这一刻 VM 能分到多少 CPU”支配，而 CPU-s/GiB 把这点除掉了。

**结论（可引用口径）**：原版每记录 AEAD ≈ **235–250 MB/s、CPU-s/GiB ≈ 4.0 ± 0.2**；对外引用时**以 `CPU-s/GiB` 为主**，MB/s 仅作参考并必须带 spread 与 loadavg。

#### 0.4.1 【新增】成本归属：低效在 CTR+GHASH 核心，不在密钥调度

用 `--afternm` 把路径切段（同一窗口、同一仪器）：

| 切片 | 中位 MB/s | 相对上一段 |
|---|---|---|
| ① 派发器（派发 + `sodium_increment` + 9 参包装 + `beforenm` + 核心） | 248.5 | — |
| ② 只去掉派发层（`encrypt_detached`：`beforenm` + 核心） | 256.1 | 派发层+自增 ≈ **3.1%** |
| ③ 再去掉每记录密钥调度（`afternm`：纯 CTR+GHASH 核心） | 258.4 | `beforenm` ≈ **0.9%** |

→ **核心本身占 ≥96% 成本**：258.4 MB/s ≈ **3.87 ns/字节**（约 12 cycles/B）。这同时否定了"低效是因为每条记录重做密钥调度"这个备选解释，并给 §0.2 的"单块串行实现"提供了量化支撑。

**口径要点（对比时必须对齐）**：原版派发器每条记录都会调一次 `crypto_aead_aes256gcm_encrypt`，而这个 9 参包装内部**每条记录都重做一次 `beforenm`（整份 AES 密钥调度）**——虽然实测它只占 0.9%，但口径上仍必须标注，且对照侧要同时给"复用 cipher"与"每记录重建 cipher"两行。

#### 0.4.2 三条独立路径的字节级对拍（均一致）

同一向量（§0.1）下，`--dispatch`（派发器）、`--detached`（`encrypt_detached`）、`--afternm`（子密钥 + `afternm`）三者输出的 `ct`/`tag` **逐字节相同**且与 Go 标准库一致——这也反向验证了对 `afternm` 参数约定的推断（栈上传的是子密钥而非原始密钥）。

### 0.5 §4.4 ShadowCore 同口径 AEAD bench

在 `ShadowRocket/ShadowCore/core/src/cipher.rs` 的 `mod tests` 内**新增**（不改动既有 `bench_aead_throughput_against_ring`）`#[ignore] fn bench_aead_ptcall_metric()`：16 KiB 与 1364 B、空 AAD、RUNS=5 取中位、输出 ns/记录 + MiB/s + CPU-s/GiB，行含 `shipped/rustcrypto` × `aes-256-gcm/chacha20` × `复用/per-record`。

```
cd ShadowRocket/ShadowCore/core
cargo test --release --quiet -- --ignored --nocapture bench_aead_ptcall_metric
```

本轮实测（**干净窗口，`loadavg(1m)` 5.8–10.5**，脚本 `_shadowcore_bench_v2.log`）：

| 记录 | 行 | ns/记录 | MiB/s | CPU-s/GiB |
|---|---|---|---|---|
| 16 KiB | shipped aes-256-gcm 复用 | 9 418 | **1659.1** | 0.61 |
| 16 KiB | shipped aes-256-gcm 每记录重建 | 10 459 | **1493.9** | 0.64 |
| 16 KiB | rustcrypto aes-256-gcm 复用 | 24 589 | 635.4 | 1.56 |
| 16 KiB | rustcrypto aes-256-gcm 每记录重建 | 27 104 | 576.5 | 1.74 |
| 16 KiB | shipped chacha20 复用 | 30 393 | 514.1 | 1.96 |
| 16 KiB | rustcrypto chacha20 复用 | 60 124 | 259.9 | 3.90 |
| 1364 B | shipped aes-256-gcm 复用 | 1 328 | 979.3 | 1.04 |
| 1364 B | shipped aes-256-gcm 每记录重建 | 1 989 | 653.9 | 1.53 |
| 1364 B | rustcrypto aes-256-gcm 每记录重建 | 3 659 | 355.5 | 2.82 |
| 1364 B | shipped chacha20 复用 | 3 821 | 340.4 | 2.94 |

**与原版可对齐的对比（16 KiB，均为"每记录密钥调度"口径）**：

| 引擎 | 吞吐 | CPU-s/GiB | 相对原版 |
|---|---|---|---|
| 原版派发器（AES-256-GCM） | 248.5 MB/s | 4.06 | 1.0× |
| ShadowCore shipped（ring aes-256-gcm，每记录重建） | 1493.9 MiB/s ≈ 1566 MB/s | 0.64 | **≈6.3× 吞吐 / ≈6.3× 省 CPU** |
| ShadowCore rustcrypto aes-256-gcm（每记录重建） | 576.5 MiB/s ≈ 604 MB/s | 1.74 | 2.4× / 2.3× |

→ 这也是 §0.2 的交叉验证：ring / Go / openssl 三个独立硬件实现在同机都能跑到 1200–1650 MB/s，原版只有 248.5 MB/s——差距来自实现质量，不是有没有硬件指令。

两个可引用的细节：

1. 小记录（1364 B）下 ShadowCore "每记录重建" 的代价很大（979.3 → 653.9 MiB/s，**-33%**）——ring 的密钥调度不便宜；而原版的 `beforenm` 只占 0.9%（§0.4.1）。→ **两种"每记录重建"不是一个量级的东西，对比时必须逐条标注。**
2. ShadowCore 的 shipped chacha20（514.1）也比原版 chacha20（143.2）快 3.6×。

> ⚠️ 该文件是**隔壁 Agent 的活跃区域**。本轮只做**纯追加**（新增一个 `#[ignore]` 测试）。若隔壁后续用自己那份覆盖 `cipher.rs`，本追加会丢，需重新贴上。

### 0.6 §4.5 三内核跑分正式出数

> 见文末 §11（本轮补跑，含 direct 基线与 loadavg）。

---

## 1. 任务目标 + 背景与硬性约束

### 目标（一句话）

为「原版 Shadowrocket 引擎 vs ShadowCore vs Xray-core vs sing-box」建立**客观可复现的性能对比口径**，并让**原版引擎本身可被测量**（它是个 iOS appex，整进程不可外挂，已改用组件级外挂）。

### 背景

- `ShadowCore` 是对原版 ShadowRocket(PacketTunnel) 引擎的架构级复刻（学习向）。Rust 主内核在 `ShadowRocket/ShadowCore/core/src/`；Go v0.1 原型在 `ShadowRocket/ShadowCore/{cmd,internal}/`（保留作逻辑参照）。
- 原版是 iOS NE 扩展（appex）。要把它的引擎纳入对比，唯一的合法/可行入口是**把它的纯计算函数映射进一个宿主进程直接调用**（组件级外挂），而不是跑整个隧道。
- 该 appex 已砸壳（`cryptid 0`），符号表未被剥。

### 硬性约束

1. **不要改或提交任何代码**（本交接文档除外；本次任务只产出文档）。
2. **不要改 `ShadowRocket/analysis/notes.md`**：`analysis/MANIFEST.json` 钉了该文件（及 README/PORT_SPEC 等）的 sha256 与字节数，且隔壁 Agent 正在写那个目录。
3. **隔壁 Agent 正在同一仓库工作**（`ShadowCore/core/src/backend/*`、`analysis/*`）。任何对 `ShadowCore/core/src/` 的改动都要先确认不撞车。
4. **不要用用户的真实 Apple ID 去撞任何身份/登录校验**（账号带购买记录；且结构性走不通，见 §5）。
5. **不要动 VM 的真实路由表**（TUN 用例需用户明确点头）。
6. 大文件与逆向语料不入库：`ShadowRocket/.gitignore` 已忽略 `binaries/`、`unpacked/`、`analysis/.ida-mcp/`、`*.ipa`、`*.tipa`。
7. 用户既有规矩：Patch 仓库提交时**只 add 本工程路径**。

### 环境事实（重要，影响一切）

- 本会话**运行在虚拟机内部**：`sysctl -n hw.model` = `VirtualMac2,1`，macOS 15.6.1，arm64。
- 宿主是 **iPad** 上的 macOS 虚拟机项目 `nfzerox/VirtualMacOniPad`（README 自述：*"Because signing into iCloud or Apple Account is not supported, choose Set Up Later when asked."*）。
- 该 VM 为 **Apple VZ NAT，无法桥接**；**无法登录 Apple ID / App Store**。
- 已装工具：Go 1.27.1、`cargo`/`rustc` 1.98.1、`xray` 26.3.27（`/opt/homebrew/bin`）、`sing-box` 1.14.1、python3、clang、`/Library/Developer/CommandLineTools/usr/bin/llvm-objdump`、IDA Pro + ida-pro-mcp。
- IDA MCP：`POST http://127.0.0.1:13337/mcp`（JSON-RPC over HTTP），IDB = `ShadowRocket/binaries/PacketTunnel.i64`。

---

## 2. 当前状态与断点

### 做到哪一步

已完成：**原版引擎的"每记录 AEAD"已可被宿主进程直接调用，并通过字节级对拍验证**；三内核 SOCKS 跑分脚本已重写并跑通。缺：正式重复取中位的数、与 ShadowCore 的同口径对照（对方没有 AEAD bench）。

### 上一步产物

| 产物 | 路径 | 状态 |
|---|---|---|
| 映射 harness | `/tmp/pttool.c` | 可用，已验证；**未落盘，易失** |
| 槽表生成器 | `/tmp/gen_slots.py` | 可用；**未落盘，易失** |
| 浮点参考实现 | `/tmp/gcmref.go` | 可用；**未落盘，易失** |
| 生成物 | `/tmp/pt_slots.h` | 由上面脚本生成 |
| IDA 探针 | `/tmp/ida_*.py` | 一次性；**易失** |
| 三内核跑分 | `ShadowRocket/ShadowCore/scripts/bench.sh` | 已重写并实跑成功 |
| App 探针 | `ShadowRocket/ShadowCore/scripts/probe-shadowrocket.sh` | 新增，实跑成功 |

### 下一步要做的第一个具体动作

**把 `/tmp/pttool.c`、`/tmp/gen_slots.py`、`/tmp/gcmref.go` 落盘到 `ShadowRocket/analysis/ptcall/`**（路径待用户拍板，见 §9），并在该目录加一个 `run.sh` 把命令固化。**先落盘再谈别的**——`/tmp` 在本会话已多次被跨轮清理。

> 落盘前先确认三个文件是否还在：`ls -la /tmp/pttool.c /tmp/gen_slots.py /tmp/gcmref.go`。若已丢失，按 §10 的完整参数与 §8 的命令重建（harness 逻辑见 §10.6 要点）。

---

## 3. 已完成清单（逐条，含产物路径与验证方式）

1. **重写三内核跑分脚本**
   路径：`ShadowRocket/ShadowCore/scripts/bench.sh`
   验证：`bash -n scripts/bench.sh` 通过；实跑 `SIZE_MB=16 RUNS=3 CONNS_LIST="1 8"` 三内核全部出数（见 §10.1）。
   改动要点：真实 SS AEAD 路径（本地 sing-box 当独立 Shadowsocks 服务端）、中位数取代最大值、speed/TTFB 同行同次、新增 `CPU-s/GB`、新增并发维度、新增 `direct` 天花板基线、装了但起不来报 `FAIL`（不静默跳过）。

2. **新增 Shadowrocket 只读体检探针**
   路径：`ShadowRocket/ShadowCore/scripts/probe-shadowrocket.sh`
   验证：`bash -n` 通过；实跑输出 `installed NO - /Applications/Shadowrocket.app not found`（当前确未安装）。
   作用：装好后一条命令回答三件事——装到的是 iOS 版还是原生 Mac 版（读 `DTPlatformName`）、隧道是否真起来（`utun`/默认路由/`scutil --proxy`）、有没有可被 curl 驱动的入口。

3. **本地 Mach-O 解析器（段布局 + 外部槽表）**
   路径：`/tmp/gen_slots.py` → 生成 `/tmp/pt_slots.h`
   验证：段几何检查 `rel == fileoff` 三段全 OK；解析出 `750 slots`；关键槽地址与 IDA 完全一致（例如 `___stack_chk_guard_ptr` = `0x100718158`、`_malloc_ptr` = `0x1007181e0`）。

4. **映射型 harness（组件级外挂）**
   路径：`/tmp/pttool.c`
   验证：`rebased 75190 internal pointer(s)`；`slots 441 resolved / 309 unbound`；critical（memcpy/memset/bzero/abort/`__stack_chk_guard`/`__stack_chk_fail`）全 `ok`；`mprotect(RX)` 成功；`slide = 0x200000000`。

5. **字节级对拍（最关键的一步验证）**
   验证：原版 AES-256-GCM（经作者派发器，以及直调 appex 内 libsodium）与 Go 标准 `cipher.NewGCM` 输出**逐字节相同**。
   `ct = e6197e2e41ce04b86a6c8dd80b77ced160bd4b0386a2547b84173c9d63b66b1ef25765dc8b07751a77b52ee32557add6772a747b56e52c4979673165984dbb8f`
   `tag = 4be5bfb71996c6878070dad5bf997021`
   （key = `00..1f`，nonce = `a0..ab`，pt = `00..3f`，AAD 空）

6. **还原派发器上下文布局**
   依据：IDA 反编译 `sub_10010E994`（清理/递增）、`sub_100110228`（记录层写入）。
   验证：合成 ctx 后派发器返回 `len+16` 且密文与 Go 参考一致 → 布局推断正确。

7. **方法表解读 + 可调通性验证**
   0x27→AES-256-GCM、0x28→AEGIS-128L、0x29→AEGIS-256、0x2A→AEZ384、0x2B–0x2D→LEA-GCM、0x2E→Rabbit、0x2F→Deoxys、0x23/0x25/0x26→三个表驱动 AEAD。
   验证：`--method 0x28` 实测可运行（修复重定位后才通）。

8. **AES-GCM 疑似软件实现的结构证据**
   依据：全符号表中 `aes256gcm` 只有 6 个公开入口、**无任何实现变体符号**（对比：AEGIS 的 soft 与 armcrypto 实现符号都在）；`_sodium_init` 的调用清单里**没有 aes256gcm 的 `pick_best`**（chacha20/salsa20/aegis/blake2b/blake2b-generichash 都有）。

9. **纠正隔壁笔记的一处错误归属**
   `analysis/notes.md:293` 写「DLWSSBackend 的 sub_10010EA00/sub_10010EC78 = AES-GCM 封装」**不成立**：两者是**共享的 AEAD 派发器**，xrefs 显示调用方是 `-[DLWSnellBackend handshakeBuffer:/backendWriteData:]`、`-[DLWBrookBackend backendHandshake/backendWriteData:]`、`sub_10017B63C`。SS 的记录层是另一条路径。

10. **原版每记录 AEAD 出数**（详见 §10.1）

---

## 4. 未完成步骤（编号）

> **v2 状态：4.1 / 4.2 / 4.4 已完成；4.3 已被否（方法不成立）；4.5 本轮补跑（见 §11）；4.6 未做（见文末说明）。**

### 4.1 落盘 harness 【✅ v2 完成】
- **目标**：把易失的 `/tmp` 产物固化进仓库，命令可复现。
- **输入**：`/tmp/pttool.c`、`/tmp/gen_slots.py`、`/tmp/gcmref.go`、`/tmp/pt_slots.h`。
- **动作**：落到 `ShadowRocket/analysis/ptcall/`（待拍板），加 `run.sh`：
  ```sh
  python3 gen_slots.py ../../binaries/PacketTunnel pt_slots.h
  clang -O2 -I. -o pttool pttool.c
  go run gcmref.go
  ```
- **验收**：在新会话里从零执行 `run.sh` 后，`./pttool ... --dispatch <VA> --pt <PT>` 的 `ct`/`tag` 与 `gcmref.go` 的输出一致。
- **v2 结果**：已落到 `ShadowRocket/analysis/ptcall/`（用户拍板），`bash run.sh all` 可一键复现；对拍已逐字节对齐（§0.1）。

### 4.2 正式出数（重复取中位）【✅ v2 完成，数字见 §0.4】
- **目标**：给出可信的「原版每记录 AEAD」数字及离散度。
- **输入**：`pttool`、`binaries/PacketTunnel`。
- **动作**：`RUNS=5`，每次 `--bench 20000 --size 16384`，记录 median 与 min/max；同时出 `--size 1364` 一组。
- **验收**：给出 5 次原始值 + 中位数；若离散度 > 10%，注明 VM 噪音并加大迭代。
- **v2 结果**（干净窗口 RUNS=9，权威表见 §0.4）：16 KiB 中位 **248.5 MB/s**（spread 25.3%）、`CPU-s/GiB` 4.06；1364 B 中位 **243.7 MB/s**（spread 5.4%）、`CPU-s/GiB` 4.26。跨窗口可引用口径：**≈235–250 MB/s、`CPU-s/GiB ≈ 4.0 ± 0.2`**（且以 `CPU-s/GiB` 为主口径，理由见 §0.4.0）。

### 4.3 ~~chacha20 加速对照~~ 【❌ v2 被否：方法不成立，见 §0.3】
- **目标**：证明"本构建的 AES-GCM 无硬件实现"（当前只有结构证据 + 绝对吞吐）。
- **输入**：`_sodium_runtime_get_cpu_features` = `0x100417bd4`；`__crypto_stream_chacha20_pick_best_implementation` = `0x1004186c0`。
- **动作**：`pttool ... --detached 0x100409920 --init 0x100417bd4 --init 0x1004186c0 --bench N`。
- **现状/阻塞**：**当前崩在 `_sodium_runtime_get_cpu_features` 内部**（已排除缺符号；`_sodium_init` 外部依赖为 0）。
- **验收**：chacha 加速后的 MB/s 相比未派发（~100–124 MB/s）显著上升 → 反证 AES-GCM 是软件实现；若上不去，说明本构建连 chacha 也无优化变体（结论要改写）。

> **v2 否决理由**：`__crypto_stream_chacha20_pick_best_implementation` 是空函数（`mov w0,#0; ret`），此构建**不存在** chacha 加速变体，没有第二实现可对照；且 `_sodium_runtime_get_cpu_features` 是 3 条指令的桩，**不会崩**（旧记录的"崩溃"未复现，`--init` 实测返回 0）。AES-GCM 是否硬件实现已由 §0.2 的 `--hwscan` 直接回答，不再依赖 chacha 反证。

### 4.4 给 ShadowCore 加同口径 AEAD bench 【✅ v2 完成，数字见 §0.5】
- **目标**：让"原版 vs ShadowCore"有可比对象。
- **输入**：`ShadowRocket/ShadowCore/core/src/cipher.rs`（+ `Cargo.toml` 依赖）。
- **动作**：加 `#[ignore] fn bench_aead()`，口径对齐 harness：16 KiB 记录、报 ns/记录 与 MB/s 与 CPU-s/GB；再加 RustCrypto `aes-gcm` / `chacha20poly1305` 作为参照列。
- **阻塞**：**该目录是隔壁 Agent 的地盘**，需用户/隔壁确认后再动。
- **验收**：`cd ShadowRocket/ShadowCore/core && cargo test --release --quiet -- --ignored --nocapture bench_aead` 出数，且与原版同口径可并列。
- **v2 结果**：新增 `bench_aead_ptcall_metric`（纯追加，未动既有 bench）；干净窗口下 16 KiB shipped aes-256-gcm（每记录重建）= 1493.9 MiB/s ≈ 1566 MB/s vs 原版 248.5 MB/s → **≈6.3× 吞吐、≈6.3× 省 CPU**（完整表见 §0.5）。

### 4.5 三内核跑分正式出数
- **目标**：给出可引用的三内核对比表。
- **动作**：`RUNS=5~7 CONNS_LIST="1 8" SIZE_MB=16 bash ShadowRocket/ShadowCore/scripts/bench.sh`。
- **验收**：表内含 median 吞吐 / TTFB / CPU-s/GB，且带同一次运行的 `direct` 基线。

### 4.6 （可选，需拍板）TUN 用例 / Shadowrocket 那一行 【⏸ v2 未做，前置已取证】
- **目标**：让原版作为黑盒出现在对比表里。
- **前置**：App 能装（本 VM 不行，见 §5）；且 TUN 用例会改 VM 真实路由。
- **验收**：同一次会话内同时给出 `direct` 基线与原版行。
- **v2 结果**：**未做**，两个理由各有一份新鲜证据：
  1. **App 装不了（已复测）**：`bash ShadowCore/scripts/probe-shadowrocket.sh` 输出 `installed NO - /Applications/Shadowrocket.app not found`（只读体检，未装未改未发网络请求）。
  2. **需改 VM 真实路由表**：handover v1 硬性约束 §1.5 明确要求“TUN 用例需用户明确点头”。“全都做”答复的是 §9.1/9.2（落盘位置 / ShadowCore bench），不包含改路由。
- **若要做，需要用户先答**：是否允许在本 VM 上临时改路由表（事后可恢复），以及是否接受“先在 iPad 宿主/真机上装 App 再把结果拿回来”。

---

## 5. 关键决策与理由（含被否决的备选）

| 决策 | 理由 | 被否决的备选 |
|---|---|---|
| 组件级外挂（映射 + 重定位 + 打桩） | 唯一不需要 UIKit / NE / App Store 就能让**原版代码真的跑起来**的路 | — |
| 不用 PlayCover | NE entitlement 无法伪造；砸壳包恰好满足 PlayCover 输入要求 → 会「装得上、启动得了、开 VPN 就失败」 | PlayCover |
| 不"直接 bind PacketTunnel" | 入口是 `NSExtensionMain`（需 NE 宿主）；utun fd 由系统经 `packetFlow` 交给它；entitlement 是厂商的（`com.apple.developer.networking.networkextension = [packet-tunnel-provider]`、`com.apple.developer.networking.vpn.api = [allow-vpn]`、`application-identifier = JBJ55K5C9X.com.liguangming.Shadowrocket.PacketTunnel`、App Group `group.com.liguangming.Shadowrocket`）；`Frameworks/` 为空，无引擎 dylib 可 dlopen | 直接调用 appex |
| 不重签 appex | entitlement 带不走，且需自建容器 App + patch 硬编码 App Group 串 + 复刻配置 schema；成本极高且有法律灰区 | 重签 + 自建壳 |
| 不伪造机器码过登录 | Apple Silicon 身份由 hypervisor 声明（`VZMacMachineIdentifier`/`VZMacHardwareModel`），伪 SMBIOS 是 Intel 时代做法；苹果自 Sequoia 才官方支持 VM 登录 iCloud（靠真身份路径）；guest 内伪造改不了服务端判定；**且有 Apple ID 风控风险** | 伪 SMBIOS / 串号 |
| `bench.sh` 用本地 sing-box 当独立 SS 服务端 | 让 cipher/记录格式/中继真正进入被测路径（原脚本三家都 `direct` 出站，测不到协议与加密） | 原 `direct` 出站跑分 |
| 主载荷优先用**非 HTTP 裸 TCP** | 原版 HTTP 走 `NEProxySettings → DLWProxyTunnel` 的连接级路径（B），不经 lwIP；裸 TCP 才走 lwIP（A） | 只用 HTTP 打流 |
| 报告 `direct` 基线行 | VM NAT 是吞吐硬上限，噪声大（同一配置两次差 234.9→276.2 MB/s），绝对值不可跨运行比较 | 只报绝对吞吐 |

---

## 6. 涉及文件与路径

### 新增（仓库内，已落盘）
- `ShadowRocket/ShadowCore/scripts/bench.sh` —— **重写**。三内核 SOCKS 跑分；本地 sing-box 起真实 SS 服务端；中位数 + TTFB + CPU-s/GB + 并发 + `direct` 基线。
- `ShadowRocket/ShadowCore/scripts/probe-shadowrocket.sh` —— **新增**。App/隧道/入口的只读体检探针，不装不改不改路由、默认不发网络请求。

### 新增（`/tmp`，易失，待落盘）
- `/tmp/pttool.c` —— 映射型 harness（映射、重定位、打桩、RX、调用、计时）。
- `/tmp/gen_slots.py` —— Mach-O 解析器，生成段几何宏 + 外部槽表 `pt_slots.h`。
- `/tmp/pt_slots.h` —— 生成物（`IMAGE_BASE/VMSIZE/FILESIZE/PTR_LO/PTR_HI` + 750 条槽）。
- `/tmp/gcmref.go` —— Go 标准 AES-256-GCM 参考输出（对拍用）。
- `/tmp/ida_*.py` —— 一次性 IDA 探针（签名、上下文、实现符号、自足性）。

### 只读关键参考
- `ShadowRocket/binaries/PacketTunnel` —— 砸壳 appex（arm64 Mach-O，`cryptid 0`），被外挂的对象。
- `ShadowRocket/analysis/{PORT_SPEC,PORT_SPEC.symbols,BACKENDS,CLASSES,EXEC_SUMMARY,HANDOVER,README,notes}.md`
- `ShadowRocket/analysis/MANIFEST.json` —— 钉了交付物 sha256（**不要改它列出的文件**）。
- `ShadowRocket/ShadowCore/core/{Makefile,src/*}` —— Rust 内核；`Makefile` 的 `bench` 只跑 `bench_`（用户态栈吞吐，**不是 AEAD**）。
- `ShadowRocket/ShadowCore/core/scripts/{interop.sh,tun.sh}` —— 既有验收脚本。
- `ShadowRocket/binaries/PacketTunnel.i64` —— IDA 数据库。

### 硬件/环境
- IDA MCP：`127.0.0.1:13337/mcp`；`/tmp/ida_wait_and_probe.py` 里的 `rpc()` 是现成的 JSON-RPC 封装（可复用）。

---

## 7. 已知坑与风险（含踩过的错误与规避）

1. **`/tmp` 跨轮被清理**：本会话中已出现 `/tmp/ida_probe_sig.py` 在下一轮消失。→ 产物尽快落盘；重建成本参考 §10.6。
2. **IDA MCP `py_exec_file` 用绝对 `/tmp` 路径会报 `File not found`**（IDA 侧看不到该文件）。→ 改用**内联 `py_eval`** 传代码。
3. **`py_eval` 用独立 globals/locals**：模块级互相引用的函数会 `NameError`。→ 把全部逻辑包进一个函数，末尾调用它。
4. **IDA 主线程被隔壁 Agent 的批处理独占**，其他 MCP 调用（含 `server_health`）会阻塞。→ 先等 `auto_analysis_ready == true` 再动（`/tmp/ida_wait_and_probe.py` 已实现门禁与轮询）。
5. **裸 `wait` 会连常驻服务一起等**（脚本挂死）。→ 只 `wait` curl 的 PID 数组。
6. **`| head -1` + `pipefail` 会 SIGPIPE 自伤**。→ 用 `awk 'NR==1'`。
7. **macOS awk 无 `strtonum`**（BSD awk）。→ 用 `python3` 或 `nm | awk` 的字符串比较。
8. **Python `%` 格式化不支持 `%#x`**。→ 用 `hex()` 或 `%#014x`。
9. **段映射范围算错**：`__LINKEDIT` 在 bss 空隙之后，不应纳入映射（曾算出 4.3 GB）。→ 只映射到 `__DATA` 末尾 `0x100b20000`。
10. **必须做重定位**：`__DATA`/`__DATA_CONST` 里的内部指针变量仍是链接期地址。**顺序：先重定位，再写 dlsym 槽**（否则宿主地址可能落进镜像范围被误加 slide）。
    - 【v2 更正】旧记录说"扫可写段把落在镜像范围内的 8 字节值 +slide（实测 75190 个）"——**盲扫不可用**：实测盲扫候选 78136 个，其中与 dyld rebase 真值相比 **4937 个假阳性**（例：`__DATA_CONST` 里打包的双 32 位常量 `0x0100000080`/`0x010000001e` 会被整块误加 slide，污染常量数据），另 **15 个真 rebase 被漏掉**。→ 改用 **dyld rebase opcode 流精确重定位**（73214 处，与 `dyld_info -fixups` 真值完全一致）。`gen_slots.py` 导出 `PT_REBASE_OFF/SIZE`，`pttool.c` 内置 opcode 解释器；`--scan-rebase` 仅保留作 A/B 对照。
11. **libsodium 一次性 `encrypt` 是 9 参数、`encrypt_detached` 是 10 参数**。→ 传错会把 MAC 写进长度指针（曾打印出 `5275493945896026980` 长度的垃圾）。**输出长度必须钳位后再打印**。
12. **~~`sodium_init` 与 `_sodium_runtime_get_cpu_features` 在 harness 里会崩~~（v2 更正：不成立）**。`_sodium_runtime_get_cpu_features` = `0x100417bd4` 只是 **3 条指令的桩**（把 bss 两个字节写 1 后 `mov w0,#0; ret`），不可能崩；本轮 `--init 0x100417bd4` 实测返回 0。上一轮的"崩溃"未复现（成因不定，怀疑当时重定位/槽填充顺序或地址记错）。`sodium_init` 仍建议绕开（AES-GCM 不依赖它）。
13. **VM 内数字漂移大**（同一配置 234.9 → 276.2 MB/s）。→ 必须重复取中位，并始终配 `direct` 基线。
14. **不要改 `analysis/notes.md`**（MANIFEST 钉哈希 + 隔壁在写）。→ 结论先写在对话/本文档，等用户决定落点。
15. **不要动 VM 路由**（TUN 用例会改真实路由表）。→ 等用户点头。
16. **不要用真实 Apple ID 撞登录**（风控风险 + 结构性走不通，见 §5）。

### 7b. v2 新增的坑（均已实测确认）

17. **`/tmp` 会被二次清理（VM 重启）**：上一会话的"跨轮清理"本轮再次发生（`/tmp/pttool.c` 等全部丢失）。→ 所有产物已落盘到仓库内（`analysis/ptcall/`），命令固化在 `run.sh`，不再依赖 `/tmp`；且**本环境禁止向 `/tmp` 写文件**（工具沙箱限制：workspace 之外不可写）。
18. **`dyld_info -fixups` 的 target 列在 run 块内会整体错位**：实测它把 3683 个 CFString 的 isa 槽判成 `___NSArray0__`（语义上不可能——CFString 的 isa 必须是 `___CFConstantStringClassReference`）。→ **不要**用它核对逐槽符号；用"地址集合比对"（我们与它 6681:6681、零差异）作为校验，符号以自研 bind 流解析为准。
19. **ULEB 负增量按 64 位环绕**：ld64 把负的 `ADD_ADDR_ULEB` 增量编成大 ULEB（如 `0xfffffffffffe8038`）。Python 大整数不做 `& 0xFFFF...FFFF` 掩码会失步——曾把 `__got` 解成 63/102 条、1300 条落到 `__PAGEZERO`。C 侧同理（用 `unsigned long long`）。
20. **`aes256gcm` 无实现变体符号 ≠ 软件实现**：它只是**编译期静态绑定并内联**（因此没有变体符号、也没有 `pick_best`）；AEGIS 才有运行期变体选择。→ 判断"是否吃到硬件指令"必须**直接数目标函数里的 `aese/pmull`**（`pttool --hwscan`），不要靠符号推断。
21. **app 的方法表在链接期就钉死了 soft 实现**：`off_1007E8060 → 0x1007fedd8 = _aegis128l_soft_implementation`（`0x29` 同理），而 `pick_best` 写的是 libsodium 自己的 static 副本 `0x1007fedb8`（两者初值相同但**不同地址**）。→ 组件级外挂下 **`pick_best` 对 app 的 AEGIS 路径无效**（实测加 `--init` 后 13.6 → 12.0 MB/s，无改善）。
22. **同机跑分会被邻居 Agent 污染**：本轮邻居在跑 cargo 构建，`loadavg` 从 6 飙到 100。→ `pttool` 已在每次运行打印 `loadavg(1m)`；引用数字时必须一并给出 loadavg，并在机器空闲时复测。
23. **`--dispatch` 计时循环不要逐条重建 ctx**：应在循环外 `build_ctx` 一次，让引擎内部的 `sodium_increment` 逐条推进 nonce（与真实记录层一致）；逐条重建会把"每条记录从同一 nonce 开始"变成非真实行为（且只影响 nonce，不影响吞吐，但口径要写清）。

---

## 8. 常用命令（可直接复制）

> 【v2】产物已落盘，以下路径全部指向 `ShadowRocket/analysis/ptcall/`，不再用 `/tmp`。
> **最简：`cd ShadowRocket/Benchmark/Archive/ptcall && bash run.sh all`**（build + verify + hw + go + bench）。

```sh
# 0) 一键复现（推荐）
cd /Users/ciscohe/Desktop/Patch/ShadowRocket/analysis/ptcall
bash run.sh build     # gen_slots.py -> pt_slots.h; clang -O2 -I. -o pttool pttool.c
bash run.sh verify    # Go 参考 vs 派发器 vs 上游 libsodium（逐字节）
bash run.sh hw        # 数目标函数内的 aese/pmull + openssl 同机参考
bash run.sh go        # Go 同机硬件参考（含每记录重建 cipher 口径）
bash run.sh bench     # 正式出数（中位数/离散度）

# 1) 手工路径（等价于上面）
cd /Users/ciscohe/Desktop/Patch/ShadowRocket/analysis/ptcall
python3 gen_slots.py ../../binaries/PacketTunnel pt_slots.h
clang -O2 -I. -o pttool pttool.c

KEY=000102030405060708090a0b0c0d0e0f101112131415161718191a1b1c1d1e1f
NONCE=a0a1a2a3a4a5a6a7a8a9aaab
PT=000102030405060708090a0b0c0d0e0f101112131415161718191a1b1c1d1e1f202122232425262728292a2b2c2d2e2f303132333435363738393a3b3c3d3e3f
B=../../binaries/PacketTunnel

go run gcmref.go                                            # 参考轮值
./pttool $B "$KEY" "$NONCE" --dispatch 0x10010ea00 --pt "$PT"   # 字节级对拍
./pttool $B "$KEY" "$NONCE" --detached 0x1004086b0 --pt "$PT"   # 上游 libsodium 对拍

# 2) 正式出数
./pttool $B "$KEY" "$NONCE" --dispatch 0x10010ea00 --bench 20000  --size 16384 --runs 5
./pttool $B "$KEY" "$NONCE" --dispatch 0x10010ea00 --bench 200000 --size 1364  --runs 5
./pttool $B "$KEY" "$NONCE" --detached 0x1004086b0 --bench 20000 --size 16384 --runs 5
./pttool $B "$KEY" "$NONCE" --afternm 0x100407804 --bench 20000 --size 16384 --runs 5   # 去掉每记录密钥调度
./pttool $B "$KEY" "$NONCE" --afternm 0x100407804 --pt "$PT"                       # 第三条对拍路径
./pttool $B "$KEY" "$NONCE" --detached 0x100409920 --bench 20000 --size 16384 --runs 5
./pttool $B "$KEY" "$NONCE" --dispatch 0x10010ea00 --method 0x28 --bench 2000 --size 16384 --runs 3

# 3) 诊断与取证
./pttool $B "$KEY" "$NONCE" --list-unbound                      # 列出 20 个未解析槽
./pttool $B "$KEY" "$NONCE" --hwscan 0x10040749c 0x368           # beforenm 内 aese/pmull 计数
./pttool $B "$KEY" "$NONCE" --init 0x100417bd4 --init 0x10040741c --method 0x28 \
    --dispatch 0x10010ea00 --bench 2000 --size 16384          # pick_best 对 app 无效果（§0.3）
./pttool $B "$KEY" "$NONCE" --scan-rebase --pt "$PT"             # 盲扫重定位的 A/B 对照

# 4) 三内核跑分（注：带 direct 基线；务必同时记录 loadavg）
cd /Users/ciscohe/Desktop/Patch/ShadowRocket/ShadowCore
uptime
SIZE_MB=16 RUNS=5 CONNS_LIST="1 8" bash scripts/bench.sh

# 5) ShadowCore 同口径 AEAD bench（本轮新增）
cd /Users/ciscohe/Desktop/Patch/ShadowRocket/ShadowCore/core
cargo test --release --quiet -- --ignored --nocapture bench_aead_ptcall_metric

# 6) App/隧道体检（装好 App 后）
bash /Users/ciscohe/Desktop/Patch/ShadowRocket/ShadowCore/scripts/probe-shadowrocket.sh
TARGET=https://example.com bash /Users/ciscohe/Desktop/Patch/ShadowRocket/ShadowCore/scripts/probe-shadowrocket.sh
```

> 【v2】旧的两种命令已作废：`python3 /tmp/ida_wait_and_probe.py`（文件已随 /tmp 丢失）与 `/tmp/pttool ...` 全系列。IDA 现在未运行（无进程、13337 无响应）；需要看 IDB 时直接开 `/Applications/IDA Professional 9.2.app` 并加载 `ShadowRocket/binaries/PacketTunnel.i64`。

<details>
<summary>下方为 v1 原始命令记录（已过时，仅供追溯）</summary>

```sh
# 0) 前置：确认产物还在
ls -la /tmp/pttool.c /tmp/gen_slots.py /tmp/gcmref.go

# 1) 重新生成槽表（路径按落盘位置调整）
cd /Users/ciscohe/Desktop/Patch/ShadowRocket
python3 /tmp/gen_slots.py binaries/PacketTunnel /tmp/pt_slots.h

# 2) 编译 harness
clang -O2 -I/tmp -o /tmp/pttool /tmp/pttool.c

# 3) 参考轮值（Go 标准 AES-256-GCM）
go run /tmp/gcmref.go

KEY=000102030405060708090a0b0c0d0e0f101112131415161718191a1b1c1d1e1f
NONCE=a0a1a2a3a4a5a6a7a8a9aaab
PT=000102030405060708090a0b0c0d0e0f101112131415161718191a1b1c1d1e1f202122232425262728292a2b2c2d2e2f303132333435363738393a3b3c3d3e3f
B=binaries/PacketTunnel

# 4) 字节级对拍（应与 gcmref.go 一致）
/tmp/pttool $B "$KEY" "$NONCE" --dispatch 0x10010ea00 --pt "$PT"

# 5) 原版每记录 AEAD 出数（AES-256-GCM）
/tmp/pttool $B "$KEY" "$NONCE" --dispatch 0x10010ea00 --bench 20000 --size 16384
/tmp/pttool $B "$KEY" "$NONCE" --dispatch 0x10010ea00 --bench 200000 --size 1364

# 6) 上游 libsodium 对照
/tmp/pttool $B "$KEY" "$NONCE" --detached 0x1004086b0 --bench 20000 --size 16384

# 7) 其他方法（AEGIS-128L）
/tmp/pttool $B "$KEY" "$NONCE" --dispatch 0x10010ea00 --method 0x28 --pt "$PT"

# 8) chacha20 加速对照（当前会崩，见 §4.3）
/tmp/pttool $B "$KEY" "$NONCE" --detached 0x100409920 \
  --init 0x100417bd4 --init 0x1004186c0 --bench 20000 --size 16384

# 9) 三内核跑分
cd /Users/ciscohe/Desktop/Patch/ShadowRocket/ShadowCore
SIZE_MB=16 RUNS=5 CONNS_LIST="1 8" bash scripts/bench.sh

# 10) App/隧道体检（装好 App 后）
bash scripts/probe-shadowrocket.sh
TARGET=https://example.com bash scripts/probe-shadowrocket.sh

# 11) IDA 门禁 + 内联探针
python3 /tmp/ida_wait_and_probe.py

# 12) ShadowCore 现有 bench（注意：是用户态栈吞吐，非 AEAD）
cd /Users/ciscohe/Desktop/Patch/ShadowRocket/ShadowCore/core
cargo test --release --quiet -- --ignored --nocapture bench_
```

</details>

### 关键地址速查（镜像基址 `0x100000000`，`slide` 由 harness 打印）

```
派发器 encrypt            sub_10010EA00   0x10010ea00  (632 B)
派发器 decrypt            sub_10010EC78   0x10010ec78  (660 B)
派发器清理/递增           sub_10010E994   0x10010e994  (108 B)
记录层写入(Snell/Brook)   sub_100110228   0x100110228  (992 B)
记录层解密                sub_10010FE5C   0x10010fe5c  (316 B)
AEGIS 表指针              off_1007E8060 -> 0x1007fedd8 (aegis128l)
                          off_1007E8068 -> 0x1007fedf8 (aegis256)
表驱动 cipher 包装        sub_100004484 / sub_100004288 / sub_1000049B8
libsodium aes256gcm:      beforenm 0x10040749c | encrypt_detached 0x1004086b0
                          encrypt  0x100408650 | decrypt 0x100409420
                          encrypt_detached_afternm 0x100407804
                          decrypt_detached_afternm 0x10040878c
libsodium chacha20poly1305_ietf: encrypt_detached 0x100409920
                                 decrypt_detached 0x100409b04
sodium_init                              0x100412ad8
_sodium_runtime_get_cpu_features         0x100417bd4
__crypto_stream_chacha20_pick_best_impl  0x1004186c0
槽地址: ___stack_chk_guard 0x100718158 | ___stack_chk_fail 0x100754630
        _malloc 0x1007181e0 | _free 0x1007181c0 | _memcpy 0x100754b28
        _memset 0x100754b40 | _memmove 0x100754b38 | _memcmp 0x100754b20
        _bzero 0x100754708 | _abort 0x100754688 | dyld_stub_binder 0x1007181f0
段: __TEXT 0x100000000/fileoff 0x0/size 0x718000
    __DATA_CONST 0x100718000/fileoff 0x718000/size 0x3c000
    __DATA 0x100754000/fileoff 0x754000/vmsize 0x3cc000
    映射上界 0x100b20000；文件前 0x804000 字节
ctx 布局: *(*ctx+16) -> params（method byte @params+112；params+100 / params+104 参与分支）
          key @ctx+96 (32 B) | nonce @ctx+173 (12 B) | 每记录后 sodium_increment
```

---

## 9. 待用户拍板的问题

> 【v2】用户已拍板：**"全都做"**。以下逐条给出处置结果。

1. **harness 落盘位置** → ✅ 已按建议落盘 `ShadowRocket/analysis/ptcall/`。未触碰 `MANIFEST.json` 钉住的文件，也未改 `analysis/notes.md`。
2. **是否给 `ShadowCore/core/src/cipher.rs` 加同口径 AEAD bench** → ✅ 已加（纯追加 `bench_aead_ptcall_metric`）。**遗留风险**：该文件是隔壁 Agent 活跃区，若被覆盖需重新贴上（内容见 §0.5，实现即 `cipher.rs` 尾部 `mod tests` 内）。
3. **TUN 用例是否做** → ❌ **本轮未做**。两条硬理由：(a) 会改本 VM 真实路由表，而 handover 明确要求需用户单独点头（"全都做"指的是本轮四个任务，不包含改路由）；(b) 原版那一行还依赖 App 能装，而本 VM 装不了（§5）。→ 若要做，需单独授权。
4. **主对比 cipher 是否改为 chacha20-ietf-poly1305** → ❌ **不要改**。§0.2 已推翻"原版 AES-GCM 是软件实现"；且实测原版 chacha20 只有 **91.3 MB/s**（比它的 AES-GCM 还慢 2.5×），换成 chacha 只会让对比更吃亏。→ 主口径继续用 `aes-256-gcm`，但**必须标注原版这条实现是单块串行的低效硬件实现**（§0.2），并同时报 `CPU-s/GiB`。
5. 本交接文档是否入库 → 仍**未提交任何内容**（等用户明确指令）。本轮产物包括：本文件、`analysis/ptcall/` 下 4 个源文件 + 2 个生成物、`cipher.rs` 的纯追加，以及 `ShadowCore/scripts/` 下两个上轮已存在脚本的未提交状态。

---

## 10. 尚未落盘的结论 / 草稿 / 思路

### 10.1 数字（未正式取中位，仅供接续参考）

**原版每记录 AEAD（AES-256-GCM，method 0x27）**

| 路径 | 记录 | ns/记录 | MB/s | CPU-s/GB |
|---|---|---|---|---|
| 作者派发器 `sub_10010EA00` | 16 KiB | 56 569 | 276.2 | 3.62 |
| 上游 libsodium 直调 | 16 KiB | 55 552 | 281.3 | 3.57 |
| 作者派发器 | 1364 B | 5 269 | 246.9 | 3.85 |
| 作者派发器（另一次运行） | 16 KiB | — | 234.9 | 4.17 |

→ 派发 + 递增层的开销约 **1–2%**（16 KiB 下）；主要成本在 cipher。**离散度大，须重复取中位。**

**chacha20-ietf-poly1305（未派发，即 ref 实现，不可直接引用）**：100.8 / 119.3 / 124.1 MB/s 三次。

**三内核 SOCKS 跑分（16 MB × 3 轮中位，aes-256-gcm，本地 SS 服务端）**

| 并发 | 内核 | 吞吐中位 | TTFB | CPU-s/GB |
|---|---|---|---|---|
| 1 | direct（基线） | 221.1 MB/s | 17.5 ms | — |
| 1 | ShadowCore | 72.0 MB/s | 25.9 ms | 27.52 |
| 1 | Xray-core | 83.3 MB/s | 20.6 ms | 32.64 |
| 1 | sing-box | 93.2 MB/s | 15.1 ms | 31.36 |
| 8 | ShadowCore | 90.8 MB/s | — | 33.84 |
| 8 | Xray-core | 108.2 MB/s | — | 28.32 |
| 8 | sing-box | 105.8 MB/s | — | 37.20 |

**ShadowCore 现有 bench（非 AEAD）**：`bench: 16 MiB through the userspace stack in 0.023s = 701 MiB/s`。

### 10.2 ~~结论：原版 AES-256-GCM 疑似软件实现（**高置信，但缺同构建内对照**）~~ **【已被 §0.2 推翻，以下为历史记录】**

> **更正（v2）**：下表三条论据全部不成立或需改写，请以 §0.2 为准。
> - "无 aes256gcm 实现变体符号 + 无 pick_best" 的真正含义：aes256gcm 是**编译期静态绑定/内联**（所以没有变体符号与 pick_best），**不是软件实现**；AEGIS 才有运行期变体选择。
> - 定量证据"约 11.4 cycles/byte"是真的，但它对应的是**硬件 aese/pmull 但单块串行的低效实现**（`beforenm` 18 aese+14 pmull、`afternm` 50+70）。
> - 缺口"chacha 加速对照"不用补了：`crypto_stream_chacha20_pick_best_implementation` 是**空函数**，此构建不存在 chacha 加速变体。
> - "建议主口径改 chacha20"：本轮实测原版 chacha20 仅 91.3 MB/s（比它的 AES-GCM 还慢 2.5×），**换 chacha 只会更吃亏**。

- 结构证据：无 `aes256gcm` 实现变体符号（AEGIS 有）；`_sodium_init` 无 aes256gcm `pick_best`。
- 定量证据：约 **11.4 cycles/byte**（硬件应在 1 左右）。
- 缺口：chacha20 加速对照未拿到（§4.3 崩溃）。
- 影响：用 aes-256-gcm 做"实现质量"对比不公平；**建议主口径改 chacha20-ietf-poly1305 或两条并报并标注**。

### 10.3 派发器语义（已确认）
`sub_10010EA00` = 按 `*(*(ctx+16)+112)` 分派的统一 AEAD 加密；`sub_10010EC78` = 对应解密；`sub_10010E994` = 每记录后 `sodium_increment(nonce)`（长度由 cipher 定；`params+104==8` 时按 8 字节）。三者**外部依赖为 0**。

### 10.4 Snell/Brook 记录格式（顺带看清）
先加密切 **2 字节大端长度**（`params+114` 非零时 4 字节），再切分载荷；块上限 `0x3FFF`（16383），另一模式 `2014`。**这段属 Snell/Brook，不是 Shadowsocks**（见 §3.9 的纠正）。

### 10.5 一处自我纠正
上一轮我曾判断"PacketTunnel 没有对外监听口"——**错了**。导入表里 `_listen`/`_accept`/`_bind`/`_socket` 齐全，且存在 `-[DLWProxyTunnel bindListeners]/createListeners/socket:didAcceptNewSocket:`（`GCDAsyncSocket acceptOnPort:`）。结合 `-[NEPacketTunnelNetworkSettings setupHTTPProxySettings:]` 与 `proxyShareSocks5CredentialToken`/`DLWServerManager listen`/`DLWRuleMessage listenPort`，推断原版有**连接级入口（代理共享 SOCKS/HTTP）**，可能是 App 装好后最省事的驱动口。**未在真机验证。**

### 10.6 harness 实现要点（若需重建）
- 段几何：`__TEXT`/`__DATA_CONST`/`__DATA` 的 `vmaddr - fileoff` 恒为 `0x100000000` → 文件前 `0x804000` 字节整块映射即可保持内部相对寻址。
- 映射：`mmap(IMAGE_VMSIZE, RW, MAP_PRIVATE|MAP_ANON)` → `pread` 前 `IMAGE_FILESIZE` 字节 → **先重定位可写段**（`[IMAGE_PTR_LO, IMAGE_PTR_HI)` 内 8 字节对齐值若落在镜像范围则 `+slide`）→ **再**遍历 750 条槽用 `dlsym(RTLD_DEFAULT, name)`（Mach-O 名去掉一个前导下划线）写入槽 → `mprotect(RX)` → `slide = base - IMAGE_BASE` → 以函数指针调用 `slide + VA`。
- 调用约定：libsodium detached = `(c, mac, maclen_p, m, mlen, ad, adlen, nsec, npub, k)`；派发器 = `(ctx, buf, len)` 返回 `len+16`，密文就地写 `buf`，tag 写 `buf+len`。
- stdout **必须 `setvbuf(_IONBF)`**，否则崩溃会吞掉诊断输出。
- 计时：`clock_gettime(CLOCK_MONOTONIC)` + `getrusage(RUSAGE_SELF)`；先 warm-up 并校验返回值，再计时。
- 编译：`clang -O2 -I. -o pttool pttool.c`（无需 `-ldl`，macOS 上 dl* 在 libSystem）。

### 10.7 仍未证实的假设（标注清楚，别当结论用）
- "curl 不读 macOS 系统代理配置 → curl 走 A 路径（lwIP），B 路径要用 `-x` 显式指" —— **未在真机验证**（用 `scutil --proxy` + 两个 curl 对照可当场证伪）。
- "代理共享的 SOCKS 端口在 VM 内可达" —— 未验证；`probe-shadowrocket.sh` 就是为验证它写的。
- ~~AES-GCM 软件实现（§10.2）~~ → 【v2 已推翻，见 §0.2】。
- 【v2 新增】"原版 AES-GCM 的低效源于**单块串行（1-way）CTR + 1-way GHASH**" —— 反汇编形态（每轮 1 条 `aese`、单块在飞）支持它，且 §0.4.1 已测出**核心占 ≥96% 成本、3.87 ns/字节**；但"到底是 1-way 还是 2-way"未经 PMU 级确认（本 VM 无可用 PMU）。**可引用的部分是"核心是瓶颈、约 12 cycles/字节"这个量化结论**；1-way 只是对成因的最佳解释。

---

## 11. 【v2 新增】三内核跑分正式出数（§4.5）

命令：`SIZE_MB=16 RUNS=7 CONNS_LIST="1 8" bash scripts/bench.sh`（本地 sing-box 作独立 Shadowsocks 服务端，aes-256-gcm，非 HTTP 裸 TCP）。

**权威数字：干净窗口 `loadavg(1m)` 5.8–10.5，`RUNS=7`（脚本 `_3kernel_bench_v2.log`）。**

| 并发 | 内核 | 吞吐中位 | TTFB | CPU-s/GB | RSS |
|---|---|---|---|---|---|
| 1 | direct（基线） | 1577.9 MB/s | 1.4 ms | — | — |
| 1 | **Xray-core** | **459.0 MB/s** | 3.8 ms | 17.28 | 27.5 MiB |
| 1 | sing-box | 303.2 MB/s | 4.5 ms | 23.68 | 41.4 MiB |
| 1 | ShadowCore | 250.4 MB/s | 3.8 ms | 24.96 | **3.6 MiB** |
| 8 | **Xray-core** | **350.5 MB/s** | — | 23.92 | 32.6 MiB |
| 8 | ShadowCore | 220.5 MB/s | — | 39.84 | **6.6 MiB** |
| 8 | sing-box | 218.7 MB/s | — | 36.40 | 45.4 MiB |

**可引用的结论（限于本窗口）**：

1. **Xray 在两个并发度下都是第一**：1 连接 459.0（是 ShadowCore 的 1.83×、sing-box 的 1.51×），8 并发 350.5（ShadowCore 的 1.59×）。
2. **ShadowCore 1 连接排第三**（250.4 vs Xray 459.0 / sing-box 303.2），TTFB 与 Xray 持平（3.8 ms），8 并发时反超 sing-box 但落后 Xray。
3. **CPU-s/GB 上 ShadowCore 不占优**（24.96 / 39.84 vs Xray 17.28 / 23.92），即“同样一 GB 流量多花 44–67% 的客户端 CPU”。→ **这是下一轮优化最该看的两行**（另一行是 8 并发 CPU-s/GB 从 24.96 涨到 39.84）。
4. ShadowCore 唯一明确领先的维度是 **RSS**（3.6/6.6 MiB vs 27–45 MiB）——内存量级比对手小一个数量级。
5. 干净窗口下 `direct` 基线是 **1577.9 MB/s**，远高于三家客户端吞吐——**瓶颈在客户端 CPU，不是 VM NAT**。（负载窗口里 direct 只有 443.3，可见负载能同时污染所有行。）

#### 11.1 ⚠️ 两次运行的排序不同 —— 这张表只能同窗口比较

同一份脚本、同一台 VM、仅环境负载不同，结论就反了：

| 窗口 | direct | ShadowCore@1 | Xray@1 | sing-box@1 | ShadowCore@8 | Xray@8 |
|---|---|---|---|---|---|---|
| 负载窗口（`loadavg` 50–100，RUNS=5） | 443.3 | **229.3（第一）** | 157.6 | 206.3 | 133.9 | **173.6** |
| **干净窗口（`loadavg` 5.8–10.5，RUNS=7）** | **1577.9** | 250.4（第三） | **459.0** | 303.2 | 220.5 | **350.5** |

→ 负载窗口里 ShadowCore “单连接第一”是**假象**（Xray 被拖得更多，因为它的客户端 CPU 占用高得多）。所以：**任何跨窗口、跨运行的三内核数字都不可比；必须同一窗口、同一 `loadavg` 记录、且带 `direct` 基线一起报**。上表带粗体的行才是当前可引用的。

---

## 12. 【v3 新增】把同一套口径搬到越狱 iPad 上跑

### 12.1 为什么要搬

§0.4.0 已经量化过：VM 里 MB/s 跨窗口漂 ±20%、三内核排序在负载不同时会翻转。iPad 是真实
CPU/内存子系统，是这条对比线真正该去的地方。用户 iPad 已越狱（**Dopamine / rootless**）。

### 12.2 交付链路（已实跑，产物已交付）

```
Go(darwin/arm64 纯 Go) -> vtool 改 LC_BUILD_VERSION 平台号 -> codesign 重签 -> dpkg-deb 打包
  -> 飞牛同步(is ~/Library/CloudStorage/飞牛同步-HomeNAS/) -> iPad 侧 dpkg -i
```

产物：`ShadowRocket/analysis/ptcall/ipad/build/ShadowBench_0.2.320.deb`
（sha256 `a9132b2ccca76144a0dc43dc7858a5826f93a744e85fdca9b66bd850038be58a`，4.6 MB）。
构建脚本：`ipad/build.sh`（`app` / `deb` / `run` / `all`）；DEBIAN 模板在 `ipad/deb/DEBIAN/`。

这个流程是照搬 `~/Desktop/VirtualMacOniPad` 那套**已经验证过能装**的做法（`VirtualMac/scripts/
build-ipad-deb.sh` + `packaging/DEBIAN/` + `vz/stamp_ios.py` + trustcache 生成 + 双布局），
不是自己发明的。

四个已踩实的坑：

1. `GOOS=ios` 在 Go 里**强制 cgo**，cgo 又要 iOS SDK（本 VM 只有 macOS SDK）→ 编不了。
   改用 `GOOS=darwin` 纯 Go，再用 `vtool -set-build-version ios 14.0 17.0 -replace` 把平台号
   从 macOS(1) 改成 iOS(2)（实测成功）。
2. 改平台号会**让签名失效**，不重签会被内核直接 KILL → 必须 `codesign -f -s -`。
   **不要用 `ldid -S`**：它会重建 LINKEDIT，把 `LC_DYLD_CHAINED_FIXUPS` 丢掉
   （`VirtualMacOniPad/vz/stamp_ios.py` 注释里专门警告过）。`ldid -S<file>` 是“带 entitlements”，
   裸 `ldid -S` 才是 ad-hoc——搞混的表现是 `Failed to parse plist`。
3. 改过平台的二进制**不能在 macOS 上预跑**（实测 `zsh: killed`）→ 第一次运行只能在 iPad 上；
   所以 `build.sh run` 模式只跑未改平台的 `.macos` 产物做本地干跑。
4. staging 目录必须 `chmod 755`（`mktemp` 给 0700，dpkg 会把它当**根目录权限**）。

### 12.3 包内东西与怎么跑（v1.0.370）

交付物：`ShadowBench_1.0.370.deb`（41 MB，sha256 `68a5bfe36a5fe8a7a1671d4403960bb146ba95f5969181fa84d46d5ff36f7dd9`）。
历史版本（已被取代）：0.2.320 / 0.3.320 / 0.3.320.1 / 0.4.320.1~0.4.320.3 / 0.3.367 / 1.0.367 / 1.0.369。
> `shadowcore`（8.2 M）是**从最新的能编过的源码**重编的：隔壁已把内核推到 24.6k 行，
> 新增 QUIC(quinn)、SQLite(rusqlite bundled)、Lua(mlua vendored)、aws-lc，所以体积从 2.5 M
> 涨到 8.2 M；链接时需要手动带 `libclang_rt.ios.a`（见 §12.6.1）。
> 版本号规则：`1.0.<提交数>`（单调递增）。旧写法 `0.3.<提交数>` 会被提交数追上而
> **低于**已发布的 `0.4.320.x`（Debian 分段数值比较：4 > 3），dpkg/apt 会当成降级。

| 文件 | 平台号 | 大小 | 作用 |
|---|---|---|---|
| **`shadowcore`** | iOS 14.0 | 8.2 M | **ShadowCore 的 Rust 内核**（最新源码，含 QUIC/SQLite/Lua/aws-lc） |
| `shadowcore-go` | iOS 14.0 | 5.1 M | ShadowCore 的 Go 原型（`cmd/shadowcore`） |
| **`sing-box`** | iOS 14.0 | 31 M | 对照引擎，源码浅克隆 v1.14.1 |
| **`xray`** | iOS 14.0 | 29 M | 对照引擎，源码浅克隆 v26.3.27 |
| **`pttool`** | iOS 14.0 | 184 K | **原版那一行**：组件级外挂，直接在宿主进程里跑砸壳 appex |
| `sbench` | iOS 14.0 | 5.9 M | 自足跑分器（origin + SS 服务端 + SOCKS 客户端 + 计量同进程） |
| `shadowbench-dev` | iOS 14.0 | 1.8 M | 设备硬件基线（Go 标准库 AES-GCM，与 pttool 同口径） |
| `shadowbench-selftest` | — | — | **跑分前先跑这个**：环境/二进制/原版 appex 逐项体检 |
| `shadowbench-all` | — | — | **四引擎一次跑完**（Rust / Go 原型 / Xray / sing-box），共用同一对 origin+SS 服务端 |
| `shadowbench-run` | — | — | 只看 ShadowCore（优先 Rust 内核） |
| `shadowbench-original` | — | — | 原版对拍 + 每记录 AEAD |

```sh
sudo dpkg -i /var/mobile/Documents/ShadowBench_1.0.370.deb
shadowbench-selftest                  # 0) 先自检（每项给"能/不能 + 原因"）
shadowbench-dev                       # iPad 硬件基线
shadowbench-all                       # 四引擎对照（SIZE_MB=64 RUNS=5 CONNS="1 8" 可覆盖）
shadowbench-original <PacketTunnel>   # 原版每记录 AEAD（对拍 + 中位数）
# exec 被拒(Killed: 9) 时: /var/jb/usr/bin/jbctl trustcache add <那个二进制>
```

`shadowbench-all` 还支持两套 cipher（`sbench run --cipher ...`）：`aes-256-gcm`（默认，与
bench.sh 一致）与 `chacha20-ietf-poly1305`。设备脚本里没把这个开关暴露出来——要跑 chacha
那一列就直接调 `sbench`（下方 §12.4.2 说明这一列为什么值得跑）。

#### 12.3.1 `shadowbench-selftest` 是什么

它把"上机后才发现问题"的环节提到前面：

1. **越狱环境**：有没有 `jbctl`（rootless）还是得靠 trustcache 清单（rootful）；
2. **每个二进制**：自己解析 Mach-O 确认 `arm64` + 平台号为 iOS + 有 `LC_CODE_SIGNATURE`，
   然后**真的 exec 一次**（这是唯一能验证 trustcache/entitlements 生效的办法），
   失败时直接给出 `jbctl trustcache add <path>`；
3. **原版行前置**：`/var/jb/usr/share/shadowbench/PacketTunnel` 在不在、是不是 arm64/iOS。

两个实现细节（都是踩过的）：
- **`LC_VERSION_MIN_IPHONEOS` 是 `0x25`，`0x24` 是 `LC_VERSION_MIN_MACOSX`**；写反会把
  iOS 二进制报成 macOS（Rust 内核用的就是 `LC_VERSION_MIN_IPHONEOS`，所以这个坑一开始就暴露了）。
- `exec.CommandContext` 必须配 `cmd.WaitDelay`：被 kill 的子进程如果留着管道没关，
  `CombinedOutput` 会一直等（**改过平台号的 Go 二进制在 macOS 上会被启动却不退出**，实测）。
  因此 `selftest` 在 macOS 上跑要加 `--skip-exec`。

#### 12.3.2 三条设备命令在上机前就已“以出厂形态”跑过

三个脚本都支持用 `SB_BIN_DIR` 换掉二进制目录，所以能在 macOS 上用**同名**的 macOS 产物把
它们原样跑一遍（测的就是 deb 里那份脚本本身，不是另写一份）：

```sh
FB=<放好 sbench/shadowcore/shadowcore-go/sing-box/xray/pttool 的目录>
SB_BIN_DIR=$FB sh shadowbench-selftest --skip-exec   # 结构体检(在 macOS 上应报"平台不是 iOS"，正好证明判定有效)
SB_BIN_DIR=$FB SB_OUT=$TD/result.txt SIZE_MB=8 RUNS=1 CONNS=1 sh shadowbench-all
SB_BIN_DIR=$FB SB_PACKETTUNNEL=<PacketTunnel> RUNS=3 sh shadowbench-original
```

实测结果（2026-09-21，本机 macOS，仅供确认“能跑”，不是设备数字）：

| 命令 | 结果 |
|---|---|
| `-selftest --skip-exec` | 7 个二进制逐个报结构；macOS 产物被正确判为 `✗ 平台不是 iOS` |
| `-all` | 一行 `direct 642.9` + **ShadowCore 474.8 / ShadowCore-go 538.6 / Xray 592.8 / sing-box 349.7 MB/s**，结果文件也写出来了 |
| `-original` | 对拍复现（`ret=80`，ct/tag 与 Go 库一致）+ 中位 **282.3 MB/s / 3.80 CPU-s per GiB**（spread 7.2%） |

修掉的一个 shell 坑：脚本里**不能先把参数拼成字符串再展开** —— `sing-box` 的 args 是
`run -c`（带空格），展开时被拆成两个词，`sbench` 收到 5 段就报 usage。改用
`set -- "$@" --row "..."` + `"$@"` 传递。

#### 12.3.3 结果回传：丢进同步夹就能自动回到 VM

`shadowbench-all` 除打屏还会 `tee` 一份到 `SB_OUT`（默认 `/var/mobile/Documents/shadowbench-result.txt`）。
飞牛同步是**双向**的：把这个文件在 iPad 上丢进它的同步目录，它会同步到 NAS，**再出现在 VM 的
`~/Library/CloudStorage/飞牛同步-HomeNAS/` 里**，我就能直接读，不必手抄屏幕。
（不想要就 `SB_OUT=none`。）

`PacketTunnel`（砸壳 appex，~9 MB）**不入包**：那是用户的 app 代码，不适合随 harness 分发；
飞牛同步目录里已经有一份，拷到 `/var/jb/usr/share/shadowbench/` 即可。

为什么 `sbench` 要自足：`ShadowCore/scripts/bench.sh` 依赖 `python3`(origin)、`sing-box`(SS 服务端)、
`curl`(客户端)、`ps`(CPU 采样)，iPad 上不一定齐；逐行换等价物本身就是新变量。

### 12.4 本机（macOS）干跑结果——先把口径验证完了再上机

**修好一个会让整张表失真的 bug 后的四行对照**（同一进程、共用同一对 origin/SS 服务端；
机器上同时有隔壁的构建任务，所以绝对值仍有偏，但行间关系可信）：

| 行 | 1 连接 | 8 连接 | CPU-s/GiB (1/8) |
|---|---|---|---|
| direct 基线 | 1886.0 MB/s | - | - |
| **ShadowCore（Rust 内核）** | **533.4 MB/s** / TTFB 2.3 ms | **714.0 MB/s** | **7.87** / 10.75 |
| Xray | 641.2 MB/s / 3.0 ms | 681.0 MB/s | 10.86 / 11.40 |
| sing-box | 527.8 MB/s / 2.5 ms | 791.6 MB/s | 18.18 / 9.62 |

#### 12.4.1 【重要】压测客户端必须按 `Content-Length` 停，不要等 EOF

一开始 Xray 那一行只有 **15 MB/s**（而 `bench.sh` 用 curl 时是 459 MB/s）。依次排除了：

1. 不是我的 SS 服务端 —— 换成 sing-box 当 SS 服务端，Xray 仍然 15.2 MB/s；
2. 同一实例下 curl 能跑 70–340 MB/s ⇒ 问题在我的客户端；
3. 16 MiB→64 MiB 吞吐从 15.5 升到 56.8 MB/s，近似 4 倍 ⇒ **每个连接有固定约 1 秒的尾部开销**。

真因：**Xray 最后一个字节与 FIN 之间隔了约 1 秒**，而我的客户端用 `io.Copy` 读到 EOF 才返回，
把那一秒算进了墙钟；**curl 是按 `Content-Length` 停的**，所以它不受影响。改成
`io.CopyN(io.Discard, br, contentLength)` 后，Xray 从 15 升到 641 MB/s。

教训（写 bench 客户端时通用）：HTTP/1.1 下拿到 `Content-Length` 就按它停；把"等对端关连接"
当成结束条件，会把那些关闭较迟的实现的数字压低一个数量级，而且现象看起来像"这个引擎就是慢"。

#### 12.4.2 【新增】两套 cipher 对照：arm64 上 chacha20 反而全线慢一倍以上

给 harness 加上 `--cipher chacha20-ietf-poly1305`（SIP004 的帧格式与子密钥派生对两种 cipher
一样，只是 AEAD 本体不同）后的实测（同一进程、1 连接）：

| 行 | aes-256-gcm | chacha20-ietf-poly1305 |
|---|---|---|
| direct 基线 | 1563–1886 MB/s | 1208–1563 MB/s |
| ShadowCore（Rust） | **474.8** | 112.8–189.0 |
| Xray | **592.8** | 143.2–187.8 |
| sing-box | **349.7** | 135.9–199.4 |
| ShadowCore-go | 538.6 | **FAIL**（它的 SS 后端只实现了 aes-128/256-gcm，日志直说） |

先怀疑自己的服务端，于是用 `--ss-external` 把 SS 服务端换成 sing-box 重跑：数字**没有变好**
（112–143），所以瓶颈在**引擎的 chacha20 路径**，不在 harness。

与一个实现事实一致：`golang.org/x/crypto/chacha20poly1305` 在 v0.54 只有 **amd64** 的汇编
（`_amd64.go`/`_amd64.s` + `_noasm.go`），arm64 回退通用实现；Rust 侧也没有走 NEON。所以
**这一列测的是“各构建在 arm64 上有没有加速的 ChaCha20”**，而不是算法优劣——与 §0.2 同构：
在这类对比里“实现选择”往往比“算法选择”影响更大。

#### 12.4.3 【新增】跨 harness 对拍：sbench 与 bench.sh 的数字不能混表（已量化）

同一台机器、同一批引擎、同一 payload（16 MiB）、同 3 轮取中位、1 连接，先后各跑一遍：
`bench.sh`（curl 客户端 + python 磁盘 origin）与 `sbench`（我自己的 SOCKS 客户端 + 内存 origin）。

| 行 | bench.sh | sbench | sbench/bench.sh |
|---|---|---|---|
| direct 基线 | 1020.7 MB/s | 1676.4–1836.7 | **1.64–1.80×** |
| ShadowCore（Rust） | **423.5** | 489.4 | 1.16× |
| Xray | 363.8 | 509.2 | 1.40× |
| sing-box | 388.0 | 514.4 | 1.33× |

两点结论（都可引用）：

1. **绝对值系统性偏高 16–40%**（direct 因内存 origin 偏高更多）。差异来自两处：客户端实现
   （curl vs 手写 SOCKS+HTTP/1.1）与 origin（磁盘 vs 内存）。
2. **连排名都不一致**：bench.sh 里 ShadowCore 第一（423.5 > 388.0 > 363.8），sbench 里
   sing-box/Xray 略高于 ShadowCore（514.4/509.2 对 489.4）——而 bench.sh 自己这次的成对判定
   也说 Xray/ShadowCore “CANNOT TELL”（比值 1.116±0.344，带宽碰到 1.0）。

→ **设备上跑出来的表只能用 sbench 内部互比；要与 §11/bench.sh 的 VM 表并列时必须另标“不同 harness”。**
若以后真的需要两表可比，得把客户端统一（例如让 sbench 也调 curl、或让 bench.sh 用同一个 origin），
而不是事后归一化。

**那 VM vs 设备该怎么比？** 用**同一个 harness 两边都跑**：`sbench` 是自足的（VM、iPad 都能跑），
所以 VM 侧的可比基线应当是 **sbench 在 VM 上跑出来的那组**（§12.4 的表里就有：16 MiB/1 连接下
ShadowCore 474.8–489.4 MB/s），而不是 bench.sh 的那张表。"合格比较"靠的是这一点，不是靠把两套客户端
的数字摆在一起。

**副产品（比数字更重要）**：这个自足 SS 服务端被**四个彼此独立的实现**互通验证过——
shadowcore-go、ShadowCore-Rust、sing-box、Xray 都能跟它跑通，说明 SIP004 帧格式/密钥派生
（EVP_BytesToKey + HKDF-SHA1 + 每段 nonce 自增）实现正确。

两个待处理：

- **口径不可跨 harness 比较**：`sbench` 的绝对值与 `bench.sh` 不同（客户端是原始 SOCKS+手写
  HTTP/1.1，而 bench.sh 用 curl；origin 是内存 blob 而非 python 磁盘服务）。要比较只能用**同一个
  sbench** 跑出来的行。
- **Xray 1 连接异常偏低**（30 MB/s vs 8 连接 182 MB/s；bench.sh 里 Xray 1 连接是 459 MB/s）：
  已加 warm-up 轮仍如此，怀疑与我的客户端 half-close/EOF 语义有关，待查；不影响设备上的 ShadowCore 行。

### 12.5 顺带纠正一个 bench.sh 里的隐患

`bench.sh` 的 `sc.json` 模板（顶层 `{"listen": "127.0.0.1:PORT", "servers": [...]}`）只适用于
**Rust 内核**；Go 原型（`cmd/shadowcore`）的 schema 是 `{"inbounds": [{"type":"mixed",
"listen":"127.0.0.1","port":N}], "servers":[...]}`。把前者喂给 Go 原型时它**不报错、也不听
指定端口**，而是静默回落到默认 `127.0.0.1:1080`（`internal/config` 只认 `inbounds`/`servers`），
于是 `wait_port` 等不到端口、整行 FAIL。`sbench` 因此把两者分成两个模板：`--engine-config sc`(Rust)
与 `--engine-config go`(原型)。

### 12.6 还不能进包的部分（卡点）【v0.3 更新】

| 要进包的东西 | 状态 |
|---|---|
| ShadowCore **Rust** 内核 | ✅ **已进包**。靠 `-Z build-std=std`（rust-src + RUSTC_BOOTSTRAP=1）+ Xcode clang 做链接器；85 个 crate（含 ring 的 C 交叉编译），3m50s 出 2.5 MB 二进制 |
| ShadowCore **Go** 原型 | ✅ 已进包（备用行 / 对照行） |
| **pttool**（原版组件级外挂） | ✅ **已进包**。C 直接拿 iPhoneOS SDK 编（0 报错，连 `getloadavg` 在 iOS 上也可用） |
| **sing-box / Xray** | ✅ **已进包**。源码浅克隆到与已装 macOS 版同 tag（sing-box `v1.14.1`、Xray-core `v26.3.27`），纯 Go（CGO_ENABLED=0）+ 改平台号 + 重签，分别 31 M / 29 M |
| **原版 Shadowrocket（作为引擎）** | ❌ **不可行**：NE appex 只能被 `nesessionmanager` 拉起，前提是 Apple 签发的 `packet-tunnel-provider` entitlement；deb 只能投递文件。→ 用 pttool 的组件级外挂代替这一行（不需 App/NE） |

#### 12.6.1 三个构建方式的配方（都实测跑通）

```sh
export DEVELOPER_DIR=/Applications/Xcode.app/Contents/Developer   # 必须显式导出!
SDK=$(xcrun --sdk iphoneos --show-sdk-path)                       # iPhoneOS26.2.sdk
TC=$DEVELOPER_DIR/Toolchains/XcodeDefault.xctoolchain/usr/bin
RT=$(ls -d "$DEVELOPER_DIR"/Toolchains/XcodeDefault.xctoolchain/usr/lib/clang/*/lib/darwin | head -1)

# C (pttool)
$TC/clang -target arm64-apple-ios14.0 -isysroot "$SDK" -O2 -o pttool.ios pttool.c

# Go (shadowbench-dev / sbench / shadowcore-go): 纯 Go + 改平台号 + 重签
GOOS=darwin GOARCH=arm64 CGO_ENABLED=0 go build -o x.macos ...
vtool -set-build-version ios 14.0 17.0 -replace -output x x.macos && codesign -f -s - x

# Rust (shadowcore): homebrew rustc 没有 ios std, 从源码现编
RUSTC_BOOTSTRAP=1 CC_aarch64_apple_ios="$TC/clang" \
CARGO_TARGET_AARCH64_APPLE_IOS_LINKER="$TC/clang" \
CFLAGS_aarch64_apple_ios="-isysroot $SDK -target arm64-apple-ios14.0" \
CARGO_TARGET_AARCH64_APPLE_IOS_RUSTFLAGS="-C link-arg=-isysroot -C link-arg=$SDK \\
  -C link-arg=-target -C link-arg=arm64-apple-ios14.0 \\
  -C link-arg=-L$RT -C link-arg=-lclang_rt.ios" \\
CARGO_TARGET_DIR=<独立目录> cargo build --release --target aarch64-apple-ios -Z build-std=std
```

三个注意点：`xcrun` 默认指向 CommandLineTools（不给 `DEVELOPER_DIR` 就会报 SDK 找不到）；
Rust 的 target 目录要**独立**，否则会和隔壁 Agent 的 cargo 抢 build 目录文件锁（实测卡在
"Blocking waiting for file lock"）；**必须显式带 `-target arm64-apple-ios14.0` 与
`-lclang_rt.ios`** —— rustc 链接时带 `-nodefaultlibs`，不会自动带上 compiler-rt，而
aws-lc 的目标文件引用 `___chkstk_darwin`（大栈帧的栈探测），缺了就是
`Undefined symbols: ___chkstk_darwin`；同时 C 对象是按 iOS 14.0 编的，不统一目标版本还能看到
一堆 "was built for newer iOS version than being linked" 警告。

#### 12.6.2 编译限流（宿主是 iPad，机器弱，用户明确要求别吃满 CPU）

```sh
bash build.sh all                      # 默认: JOBS = ncpu 的 70%（8 核 → 5）
JOBS=3 bash build.sh all               # 再保守一点
THROTTLE=70 bash build.sh all          # 整棵构建进程树按占空比跑到 ~70%
QOS=background bash build.sh all       # taskpolicy -b 降到后台优先级
NO_LIMIT=1 bash build.sh all           # 想吃满时
```

三层机制与**实测值**：

| 机制 | 作用 | 实测 |
|---|---|---|
| `JOBS` | cargo `-j`、go `-p`，并用 `NUM_JOBS`/`CMAKE_BUILD_PARALLEL_LEVEL` 把 C 子构建（ring / aws-lc-sys / libsqlite3-sys / mlua vendored）也限住 | 默认 5（8 核），实跑观测 ≈2.4 核 ≈ **30% 整机** |
| `THROTTLE=<pct>` | 作业控制(`set -m`)让后台任务自成进程组，再用 `kill -STOP/-CONT -$pgid` 按占空比整组停走 | 同一固定工作量：不限 1.25s → `70` 1.98s → `50` 3.17s，即**实际占空比比请求值更保守**（约低 10 个点） |
| `QOS=background` | `taskpolicy -b` | 未单独量化，作为辅助 |

两个实现要点：macOS **没有 `setsid`**，所以靠 `set -m` 拿进程组；**不限 C 子构建的并行就等于没限**（一条 `make -j` 能把核吃回去）。
测占空比时必须用**固定工作量**的任务——第一次我用「墙钟 2 秒自停」的 burn 任务，结果限流看起来“无效”，是测试写错了。

#### 12.6.3 二进制必须带 entitlements 签名（尤其 pttool）

iOS 会拦自签二进制的匿名内存可执行映射，而 `pttool` 正是靠 `mprotect(R+X)` 才能跑 appex 的代码；
不给 `dynamic-codesigning` 就会在 mprotect 处失败。所以 `ipad/ents/shadowbench.ents.xml` 里给了：

- `dynamic-codesigning` —— pttool 的 RX 映射（必须）
- `platform-application` + `no-sandbox` + `no-container` —— 以 root CLI 不受容器/沙箱限制
- `com.apple.private.amfi.can-execute-cdhash` —— 允许按 CDHash 执行自签二进制
- `increased-memory-limit` —— pttool 同时持有 9 MB appex 副本 + blob

这套名字是从 `VirtualMacOniPad` 里**已经在设备上加载成功**的那两份 entitlements
（`vz/host/VirtualMac.entitlements`、`vz/patches/vmm.ents.xml`）里挑出来的，去掉了 hypervisor /
virtualization / IOSurface 那些只属于 VirtualMac 的项。签名用
`codesign -f -s - --entitlements <file> --generate-entitlement-der`（与他们的 helper 同做法）；
`build.sh` 会断言 entitlements 真的写进去了，缺了就构建失败而不是到设备上才挂。

**trustcache：`jbctl` 收的是 CDHash，不是路径（我们一开始写错了）**

`postinst` 原来写的是 `jbctl trustcache add <二进制路径>`。参照 `VirtualMacOniPad` 里**五处**
jbctl 用法（`deploy-ipad-smoke.sh` / `deploy-vmm-compat.sh` / `probe-ipad-videotoolbox.sh` /
`deploy-springboard-tweak.sh` / `compare-hid-event-layouts.sh`），传的都是 **CDHash**；而且设备上
**不一定有 `ldid`** 来现算。所以安装脚本现在直接读**包自带**的 `trustcache.txt`（就是打包时用
`ldid -h` 算好的那份，格式 `hash\t/绝对路径`，与他们 `build-ipad-deb.sh` 同），逐个
`jbctl trustcache add <hash>`；`jbctl` 位置也按他们的写法两处都试
（`/var/jb/usr/bin/jbctl` 与 `/var/jb/basebin/jbctl`）。

**安装时就验证能不能执行**：`postinst` 末尾会真的跑一次 `sbench`（无参 → 打 usage 退 2）。
`2` 说明能跑；`137`（SIGKILL）就是没进 trustcache，安装输出里会直接给出补救命令。
这样这个问题在 `dpkg -i` 时就暴露，而不是等到开跑分才撞墙。

#### 12.6.4 上机前的静态可加载性预检（已全部通过）

iOS 拒绝一个二进制的方式很多，而且报错点常常离真因很远。所以把"能不能被加载"拆成可静态验的几项
（这些检查现在都做进了 `sbench selftest`，本机与设备跑的是同一份代码）：

| 检查 | 依据 | 结果 |
|---|---|---|
| 平台号 = iOS | `LC_BUILD_VERSION` 或 `LC_VERSION_MIN_IPHONEOS` | 7/7 `iOS 14.0`（链接时统一了 `-target arm64-apple-ios14.0`，Rust 内核原来报的是 10.0） |
| CPU = arm64 | Mach-O header `cputype` | 7/7 |
| 有代码签名 | `LC_CODE_SIGNATURE` + entitlements 内含 `dynamic-codesigning` | 7/7 |
| **`cryptid == 0`** | `LC_ENCRYPTION_INFO_64` 的第 3 个 u32 | `shadowcore`/`pttool` 带该命令但 `cryptid=0`（声明成加密的话 iOS 会试着解密，直接失败）；其余无该命令 |
| **段按 16K 对齐** | 自己解析 `LC_SEGMENT_64`：`vmaddr % 16384` 与 `fileoff % 16384` | 全部 ok（两个二进制里 `pttool` 的 `__DATA` 是 fileoff=0/filesize=0 的零填段，正常） |
| 依赖库在 iOS 上存在 | `otool -L` | 只有 `libSystem/libresolv/CoreFoundation/Security/libiconv`（这正是 homebrew 版 sing-box 不可用的原因——它链了 iOS 上不存在的 `IOUSBHost`） |

一个自踩的坑记录：第一版检查我把 `filesize % 16384` 也当成必需，于是所有 Go 二进制都报"未页对齐"。
`filesize` **不必**是页的整数倍（dyld 自己向上取整），真正要的是 `vmaddr` 与 `fileoff` 对齐。

#### 12.4.4 VM 侧基线（已按设备同口径测好，等设备数字对齐）

设备上的 `shadowbench-report` 默认就是 `SIZE_MB=64 RUNS=5 CONNS="1 8"`，所以 VM 侧也按**完全同一口径**
先跑了一遍（本机 macOS，`sbench`，与设备同代码）：

| 行 | 1 连接 MB/s | CPU-s/GB | **8 连接 MB/s** | CPU-s/GB |
|---|---|---|---|---|
| direct 基线 | 1582.4 | 0.00 | — | — |
| ShadowCore（Rust） | 388.9 | 11.82 | **714.1** | 16.48 |
| ShadowCore-go | 384.4 | 27.11 | 458.7 | 26.16 |
| Xray | **467.5** | 15.19 | 616.6 | 17.16 |
| sing-box | 450.0 | 15.29 | 565.5 | 18.11 |

两个值得记的形状：

- **1 连接时 Xray/sing-box 反而领先 ShadowCore，8 连接时 ShadowCore 反超且差距拉大**。
  这与隔壁自己推的并发/批量写入工作是同一方向；也说明“谁快”这个问题必须连同并发度一起回答。
- CPU-s/GB 上 ShadowCore-go 明显最差（~27）——正是“学到了方法但没做批量/批量写入”的那种差距，
  与 §0.4 的旧结论一致。

本机原始 AEAD 能力参照（与 pttool 同口径的 `shadowbench-dev`）：
**1291–1436 MiB/s，0.82 CPU-s/GiB**。这个数在设备上也会跑一遍（报告的第 2 节）——
它的作用是先把「**机器**差异」量出来，再谈「**引擎**差异」；否则 iPad 上的绝对数字看着全面低于 VM 时，
无法归因到底是实现慢还是这台机器本身弱。

**负载敏感性（必须记）**：同样的参数、同一台 VM，两次相差 1.5×（1 连接下 ShadowCore 388.9 → 592.9 MB/s），
因为隔壁在并行编译（loadavg ≈ 12）。所以：数字只能在**同一份报告内部**互比，跨窗口/跨机器必须带上
这一条；报告里也把 CPU-s/GiB 与 spread 一起打出来，就是为了这个。

**内核刷新后的重测（2026-09-21 23:11，loadavg 6.5）**：隔壁在我第一次测之后又推了 6 个性能提交
（relay 缓冲按 64 KiB 接收窗口、批量写、就地解码、池化队列计数器…），所以包里的内核也重编了
（现在装的是截至 `6ea06759` 的源码），VM 基线跟着重测——这也是"**刷内核必须在用户跑之前做**"的理由：
否则量的是旧代码。

| 行 | 1 连接 MB/s | 8 连接 MB/s |
|---|---|---|
| direct 基线 | 2325.6 | — |
| ShadowCore（新内核） | **772.1** | 769.9 |
| ShadowCore-go | 403.3 | 639.6 |
| Xray | 609.9 | 719.8 |
| sing-box | 739.6 | 711.3 |

新内核在这个窗口里 1 连接已反超 Xray（772 vs 610）、也高于 sing-box（739.6）；但**不能与旧窗口的 388.9
直接比**（窗口负载不同）。两个窗口放在一起看才有意义：同一台机器、同一内核，负载从 12 降到 6.5 会让数字
大幅上升——这正是为什么最终报告必须把"哪一次、什么负载"一起写出来。

**完整报告已实际跑过一遍**（带着设备默认参数、用 deb 里那五份脚本、本机 macOS 二进制）：
四节全出数，**总耗时 30.07 秒**（user 35.8 / sys 72.1）——所以 README 里“一条命令”不是空话。
这一跑还抽出一个真 bug：`shadowbench-report` 原本只去 `$BIN_DIR` 找子脚本，一旦两者不在同一目录，
第 3/4 节会**静默瞬间失败**（那一版整份报告只跑了 3.3 秒，很快就看出不对）；现在改为退回脚本自身目录。

#### 12.4.5 【新增】"同口径"不等于"可比"：第 2 节与第 4 节差 3.8×，单位还差一层

报告里第 2 节（`shadowbench-dev`，Go 标准库 AES-GCM）与第 4 节（原版 appex，组件级）
**指标形状完全相同**：16 KiB、每记录密钥调度、空 AAD、取中位。但在**同一台机器、同一窗口**
背靠背实测（2026-09-21，VM，loadavg≈12 但 spread 1–3%）：

| 行 | 16 KiB 每记录 | CPU-s/GiB |
|---|---|---|
| 原版派发器（libsodium AES-GCM，单块串行） | **352.6 MB/s** | 3.03 |
| 原版去掉派发（对照） | 350.5 MB/s | 3.05 |
| 原版去掉每记录调度（对照） | 340.4 MB/s | 3.11 |
| 原版 chacha20（libsodium ref） | 163.9 MB/s | 6.61 |
| 原版 AEGIS-128L（method 0x28） | 9.1 MB/s（spread 70%） | 77.69 |
| **`shadowbench-dev`（Go，8 块并行 + aese/pmull）** | **1285.7 MiB/s = 1348 MB/s** | 0.76 |

两个结论：

1. **同一台机器上就差 3.82×**（1348 / 352.6）——差距来自实现（并行块数），不是机器。
   所以第 2 节只能读成"**这台机器的 AEAD 上限**"，不能读成"原版应该跑多少"。
   这与 §0.2 的结论完全一致（只有 3% 在派发层，96% 以上是核心实现）。
2. **单位陷阱**：`pttool` 用十进制 MB/s，`shadowbench-dev` 一直用 MiB/s，相差 4.9%。
   直接拿 1285.7 去对 352.6 会得出 3.65×，真值是 3.82×。现在 `shadowbench-dev` **两个单位都打印**
   （`1285.7 MiB/s = 1348.2 MB/s`），README 也写明了这一点。

§ 另外：AEGIS-128L 那一行在 appex 里只有 9 MB/s 且 spread 70%，看着就不像真在用 AEGIS
（与 §0.2 的"方法表里钉的是 soft 变体"一致），本来就只是个参考行，不要当性能数字引用。

#### 12.6.5 包内溯源（BUILD-INFO.txt）与报告第 0 节

设备数字回来时，如果不知道它对应**哪一版内核**，这份测量就不能归因——而隔壁一晚就推了 6 个
性能提交（缓冲窗口、批量写、就地解码、池化队列）。所以把溯源做进包里：

- `build.sh deb` 会写 `/var/jb/usr/share/shadowbench/BUILD-INFO.txt`（包自己的目录, 卸载时一并删）：
  包名/版本/构建时间/构建机、**内核 git rev**、harness rev、以及每个二进制的 `size / CDHash / sha256 前 8`。
- `control` 里加了 `Kernel-Revision:` 字段，在 Sileo/Filza 里直接能看到量的是哪一版。
- `shadowbench-report` 把它作为**第 0 节**打在报告最前面，所以回传的那份文件自带“量的是哪版代码”。
- 路径可用 `SB_BUILD_INFO` 覆盖（与其他路径一致），本机就能验这一节。

顺带一个自查：`ldid -h` 的 `CDHash=` 在第 8 行（前面是 `CandidateCDHash`），而
**包内 trustcache.txt 里 shadowcore 的 hash 与它逐位一致**（`c86ded03…`）—— 说明
「清单生成」与「jbctl 消费」用的是同一个值，中间没有失配。

#### 12.4.6 【新增】同一算法、三个实现：libsodium / Go / Rust，同一口径对照

“谁快”这个问题在密码层可以问得很干净：同样是 AES-256-GCM、16 KiB 记录、空 AAD、取中位，
三个实现背对背置在同一张表里（均在 VM，除 libsodium 那行来自 §12.4.5 的同一次测量）：

| 实现 | 每记录重建密钥 | CPU-s/GiB | 備考 |
|---|---|---|---|
| 原版 appex（libsodium，单块串行） | **336 MiB/s**（352.6 MB/s） | 3.03 | §12.4.5 |
| Go 标准库（`shadowbench-dev`） | **1911 MiB/s** | 0.53 | 同窗口 |
| ShadowCore（`shipped` = aws-lc） | **1830 MiB/s** | 0.56 | 见下 |
| ShadowCore（RustCrypto 回退路径） | 1478 MiB/s | 0.69 | 见下 |

→ 原版的密码基元比两个现代实现**慢约 5.4×**，与 §0.2 的结论一致（单块串行 vs 并行/硬件）。

跑法（隔壁 crate 里那个按 pttool 口径写的 ignored 测试）：
```sh
cd ShadowRocket/ShadowCore/core
cargo test --release bench_aead_ptcall_metric -- --ignored --nocapture
```

它同时暴露了一个**之前不知道的差异**：内核里 AES-GCM/ChaCha20 有两条路，
`shipped`（aws-lc）明显优于 `rustcrypto` 回退：

| cipher | shipped(aws-lc) | rustcrypto | 倍率 |
|---|---|---|---|
| aes-256-gcm 16 KiB 每记录 | 1829.7 MiB/s | 1477.5 MiB/s | 1.24× |
| **chacha20 16 KiB** | **588.0 MiB/s** | 266.3 MiB/s | **2.21×** |
| chacha20 1364 B | 466.2 MiB/s | 194.4 MiB/s | 2.4× |

这正好解释了 §12.4.2 chacha20 那一列为何全线掉下去：**Go 的 x/crypto 在 arm64 只有通用回退**
（×/crypto 只有 amd64 汇编），而 Rust 侧还有一个带汇编的 aws-lc 可用。也就是说那一列里
三个引擎的差距，很大一部分是“谁链了加速库”的差距——与“谁的本体写得好”是两件事。

### 12.7 下一步（按依赖排序）【v1.0.396 更新】

**到这一步，本机侧能做的都做完了，剩下的必须用真实 iPad。**
已证伪的一条捷径：以为能从 VM 自己装包——**不行**。实测：`iproxy` 走 USB（VM 在 iPad 内部，拿不到 USB），
而扫 `192.168.68.0/24` 只有 NAS(`.73`) 开着 22 端口、网关 `192.168.64.1:22` 直接 ECONNREFUSED
⇒ iPad 的 sshd 在局域网不可达（他们整套用的是 `iproxy` 走 USB）。

1. **用户在 iPad 上（一条命令就够）**：
   ```sh
   sudo dpkg -i /var/mobile/Documents/ShadowBench_1.0.396.deb   # 版本以同步夹里那个为准
   shadowbench-report        # 自检 + 硬件基线 + 四引擎 + 原版行, 全汇总成一个文件
   ```
   然后把 `/var/jb/usr/share/shadowbench/shadowbench-report.txt` 丢进飞牛同步夹即可回传。
   安装时会自己验证能不能执行（见 §12.6.3），`dpkg` 输出里就能看到结果。
2. 拿到设备数字后与 §0.4 的 VM 数字并列（两者不是同一 harness，只能看设备内部的行间关系）。
3. 可选刷新：隔壁每次推送后跑 `bash build.sh all` 就能把最新 Rust 内核换进包（约 4 分钟，已限流）。
4. 若想要 App Store 装的真 App 作为黑盒行（真 TUN），那是另一条线；NE entitlement 在越狱自签下**未验证**，不要与 pttool 那一行混为一谈。
5. 卸载：`sudo dpkg -r com.shadowbench.engines`（详见 §12.3.4）。

---

### 12.8 发布规范：推同步夹的同时清掉旧版（用户明确要求）

```sh
bash build.sh deb        # 出包
bash build.sh publish    # 推到飞牛同步夹, 并把那里的旧版清掉
DRY_RUN=1 bash build.sh publish   # 只看会删什么; KEEP=<n> 可改保留份数(默认 1)
```

约定与 `WitchOnTheHolyNight_iOS/tools/publish.sh` **保持一致**（同一用户、同一习惯）：

- 同步目录优先取 `$SYNC_DIR`，否则自动探测 `~/Library/CloudStorage/飞牛同步-*`
  （名字被改过几次，不能写死）；
- **只删自己这一族**（`ShadowBench_*.deb`），其他文件一律不动；
- 同步夹与本机 `build/` **都**只留最新 `KEEP` 份（本机 dist 一起清也是他们的做法）；
- 删除用 `rm -f`（永久删除，不进回收站）——如果要改成进回收站，得用 `osascript` 或 `trash` 命令。
- 发布时还会**一并放一份 `ShadowBench-README.txt`**（装/跑/回传/卸载/常见问题），
  用 `bash build.sh readme` 单独生成也行。这份说明书是应实际发生的事加的：用户已经问过两次
  怎么装（Filza）、怎么卸——该说的话应该写在包旁边，而不是只活在聊天里。
  README 的版本号按**它一起发布的那个 deb** 重新生成，避免“README 写 1.0.390、包叫 1.0.383”
  （构建之后又有新提交就会这样，已实际出现过一次）。

删逻辑已在临时目录里先验过（DRY_RUN 不删、真删时无关文件不受影响）才碰的真目录——这是既有规矩
（“删除操作需先在临时环境测试”）。

### 12.3.4 卸载与清理（用户要求："千万不要乱拉屎"）

**卸载（iPad）**

```sh
dpkg -r com.shadowbench.engines     # 删包
dpkg -P com.shadowbench.engines     # 连配置一起 purge
```
Sileo/Zebra 里搜 `ShadowBench` → Remove；**Filza 只能装不能卸**（它调的是 dpkg -i）。

**包会自动收走什么**（dpkg 拥有）：

| 路径 | 卸载时 |
|---|---|
| `/var/jb/usr/bin/*`（11 个二进制 + 5 个脚本） | 删 |
| `/var/root/ShadowBench/*`（rootful 副本） | 删 |
| `/var/jb/usr/share/shadowbench/{trustcache.txt,tmp/}` | 删（tmp 里是内核的临时文件与 sbench 的临时 config） |
| `/usr/local/bin/*` 软链 | 由 `prerm` 删（见下方修正记录） |

**故意留下**（不是包的资产，不替用户决定）：用户自己放进去的 `PacketTunnel`、以及用户拷出去的
report 副本；还有 `postinst` 加的 **trustcache 条目**（指向已删二进制，无害，重启后失效）。

**本机侧清理**：`bash build.sh clean`（清草稿/日志/中间拷贝）与 `bash build.sh clean all`
（再清 rust 缓存 ~915M + 克隆源码 + `build/`，下次构建要重新下源码）。实测 `work/` 980M、`build/` 194M，
其中 915M 是 Rust 的 target 缓存（留着换每次重编省 ~4 分钟）。

**这一轮因为"别乱拉屎"而修的三处**：

1. `prerm` 原来只删 `/usr/local/bin/shadowbench-dev` 一个软链，而 `postinst` 已经会给整套
   命令建链 → 卸载后留下 10 个死链。现在改成"删所有指向 `/var/root/ShadowBench/` 的软链"，
   既不漏也不误伤别人（临时目录里验过：普通文件与非本包的软链都不动）。
2. 临时目录原来指向 `/var/mobile/tmp` —— 那是 iOS 上本来没有、由我们新建的目录，引擎的规则库与
lua 临时文件会积在里面。现在改成包自己拥有的 `/var/jb/usr/share/shadowbench/tmp`（payload 里带空目录，
dpkg 卸载时一并删）。
3. 报告默认写到 `/var/mobile/Documents/`（卸载不会被清）；改到包目录，并在写不进去时退到临时目录；
   同时 `sbench` 现在会回收自己的临时 config/日志（失败时保留日志便于排查）。

---

## 附：本会话中与本任务无关但已落盘的内容

- `ShadowRocket/analysis/` 与 `ShadowRocket/ShadowCore/` 的其他改动由**隔壁 Agent** 产生，不在本交接范围。
- `ShadowRocket/ShadowCore/scripts/bench.sh` 与 `probe-shadowrocket.sh` 由本任务产生，**未提交**。
- 【v2】本轮在 `analysis/ptcall/` 下另落了完整跑分日志供核对（均已 `_*.log` gitignore）：`_run_all_final.log`（**一键复现全段**）、`_bench_v2.log`（pttool RUNS=9 主表）、`_run_all_v2.log`（RUNS=5 窗口）、`_shadowcore_bench_v2.log`、`_3kernel_bench_v2.log`（三内核 RUNS=7）、`_probe_app.log`（App 体检）。这些是**运行记录**，可直接删（删后靠 `run.sh` 重建）。
