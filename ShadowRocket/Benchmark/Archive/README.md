# Benchmark/Archive

归档目录：**已停止推进、但结论仍有效的测量工具**。放在这里是为了让
`Benchmark/ClientBench/`（当前主线）保持干净，同时不丢失方法与证据。

## 本目录的去向（重要）

**唯一去向：合并进 `Benchmark/ClientBench`。合并完成后，本目录应当整体删除** ——
这是预期结局，不是"先放着"。接口与字段级规格见 `MERGE-with-ClientBench.md`：
吞吐维度以新 class `socks_core_throughput` 并入（`sbench --json` 的行直接 append 进 `cells.jsonl`）。

**删除前置条件（全部满足才删）：**

- [ ] ClientBench 能接收并产出 `socks_core_throughput`（`sbench --json` 的输出被其 ArtifactWriter 写入 `cells.jsonl`）
- [ ] 协议覆盖已补齐（SS 之外至少 VLESS / Trojan 各有 ≥3 个引擎的非零吞吐行）——否则本目录的价值已被 ClientBench 自身的矩阵覆盖
- [ ] `function_replay`（pttool / 原版 appex 组件级）这一类的**结论与证据**已搬进 ClientBench 的 docs，而不只是把代码删了
- [ ] `native_utun` 方案（`OPTION-utun-instead-of-ne.md`）已被采纳或明确否决，结论落在 ClientBench docs
- [ ] 本目录 HANDOVER.md 里的方法学结论已搬走：跨 harness 不可比、同口径≠可比、单轮 A/B 无效、
      arm64 上 chacha 差异源于"链了哪个加速库"

**删除时要做的事：**

```sh
cd ShadowRocket && git rm -r Benchmark/Archive
# 同时删掉 .gitignore 里这几条（否则会留下悬空规则）
#   Benchmark/Archive/ptcall/pttool
#   Benchmark/Archive/ptcall/pt_slots.h
#   Benchmark/Archive/ptcall/ipad/build/
#   Benchmark/Archive/ptcall/ipad/work/
#   Benchmark/Archive/ptcall/_iosprobe/
```

注意：`ipad/work/`、`ipad/build/`、`pttool`、`pt_slots.h` 都是 gitignored 的可再生产物，删目录时自然消失；
`ShadowRocket/PacketTunnel`（砸壳 appex）与本目录**无关**，不要连带处理。

## pttool / ShadowBench（`Archive/ptcall/`）

原 `ShadowRocket/analysis/ptcall/`，2026-10-06 用 `git mv` 整体移到这里。

**它是什么**

- `pttool.c` + `gen_slots.py` + `gcmref.go`：**组件级外挂**——把砸壳的 iOS appex 映射进进程、
  按 dyld rebase opcode 精确重定位、dlsym 回填，然后**直接调用它的纯计算函数**。
  不需要 App、不需要 NE、不需要 App Store，所以能测到原版引擎的每记录 AEAD 与派发层成本。
- `run.sh`：把对拍与跑分命令固化（`bash run.sh all`）。
- `ipad/`：把「引擎 + 自足 harness」做成可装的越狱 deb 的那套东西——三种 iOS 构建配方
  （Go+`vtool` / clang+iOS SDK / cargo `-Z build-std`）、entitlements、trustcache、
  双布局 staging、`sbench`（一个进程内含 origin + Shadowsocks 服务端 + SOCKS 客户端 + 计量）
  与四份设备脚本。
- `HANDOVER.md`：全部结论与踩过的坑（含被推翻的旧结论、口径陷阱、跨 harness 不可比、
  三个实现密码对照等）。**先读它**。

**为什么归档**

1. 本项目用的内核更名为 **ShadowCore-Legacy**，且不再继续（`ShadowCore-Next` 由 Windows 侧另一条线维护）。
2. 后续对比走 `Benchmark/ClientBench/` 的 macOS NetworkExtension 路线。

**它能回答什么、不能回答什么**

| 能 | 不能 |
|---|---|
| 原版 appex 的**组件级**每记录 AEAD、派发层占比（pttool） | 原版引擎的**端到端吞吐**（需要可签名的 macOS NE provider） |
| 三个 SOCKS 内核（ShadowCore-Legacy / Xray / sing-box）在**同一 harness、同一窗口**内的相对关系 | 把不同 harness（bench.sh ↔ sbench）的数字直接并列 |
| 同一算法在三个实现上的对照（libsodium / Go / RustCrypto） | iOS appex 与 macOS NE 的等价性 |

**重建**

```sh
cd ShadowRocket/Benchmark/Archive/ptcall
bash run.sh all                    # 重建 pttool 并对拍（需要本机 clang）
cd ipad && bash build.sh all       # 重建 iOS 产物与 deb（需要 Xcode 的 iPhoneOS SDK）
bash build.sh clean all            # 清掉可再生的重型产物（rust target / 克隆的源码 / build）
```

已知前提：

| 前提 | 说明 |
|---|---|
| `ShadowCore-Legacy/` 内核源码 | `build.sh` 里的 `KERNEL_DIR_NAME` 可覆盖目录名；rebuild shadowcore 需要它 |
| **砸壳 appex（`PacketTunnel`，~9 MB）** | **原版那一行/对拍离不开它，但仓库里没有（故意的，见下）**。已知在：`飞牛同步-HomeNAS/ShadowCore_Original/PacketTunnel`、`ShadowRocket/PacketTunnel`（后者**已被 git 跟踪**，见警示）。把它放到 `/var/jb/usr/share/shadowbench/PacketTunnel` 或传给 `run.sh` |
| Xcode + iPhoneOS SDK | `ipad/build.sh` 的 iOS 三条构建路径都需要（本机在 `/Applications/Xcode.app`） |
| sing-box / xray 源码 | 构建时浅克隆到 `ipad/work/src`（需网络） |
| 本机插桩的结论**不可**直接套用到目标平台 | 见 HANDOVER §12.4.3 |
| `ipad/work/`、`ipad/build/` | 可再生产物，已被 `.gitignore` 覆盖 |

> ⚠️ **醒示**：`ShadowRocket/PacketTunnel` 这个砸壳 app 二进制**被提交进了仓库**（`ecc95e17 "Create PacketTunnel"`），
> 而本仓推到 GitHub。本 harness 当初就故意**不把它打进 deb**——那是用户的 app 代码，不适合随工具分发。
> 要停止继续跟踪：`git rm --cached ShadowRocket/PacketTunnel` 并在 `ShadowRocket/.gitignore` 加一条规则；
> 要从历史里抹掉则需要 rewrite（filter-repo/BFG）+ force push，属破坏性操作，需用户决定。
> 另：`.gitignore` 里已有 "large binaries, never commit" 的意图，但只盖了 `binaries/`，没盖仓库根。

## 与 ClientBench 的关系

`Benchmark/ClientBench/`（Windows/主线）负责编排与 artifact schema，`macOS agent` 负责真机测量。
两边**不得混表**：`platform` 与 `measurement_class` 必须随行携带（见
`Benchmark/ClientBench/MACOS_PACKETTUNNEL_AGENT_HANDOVER.md`）。

归档里可直接复用的部分：`sbench` 的 SOCKS 客户端与计量口径（CPU-s/GiB、raw samples、
每命令真实 exit code 的做法）。若先用已签名的 NE 应用（如 WARP 的 proxy 模式）做参照行，
这套客户端能立刻测出「真实 NE 路径」的吞吐，而无需开发者账号。
