# SUPER HANDOVER — ShadowRocket 逆向 → 自研内核 ShadowCore

> 给接手的 AI：读完本文即可 100% 恢复上下文并继续。**只在本 workspace 内作业**；
> 仓库根 = `/Users/ciscohe/Desktop/Patch`（git，分支 main）；本工程目录 = `ShadowRocket/`。

## 0. 任务背景与目标
- 背景：对 iOS 代理引擎 **ShadowRocket PacketTunnel**（arm64 二进制）做 IDA 逆向，用于**个人学习 / 红客精神、非商业化**；只做架构理解，**不搬代码**。
- 目标链：
  1. 产出结构化《重实现规格书》→ 已完成（`analysis/PORT_SPEC.md` 等）。
  2. 自研一个**逻辑等价、线协议互通、超快**的学习向内核，取名 **ShadowCore**。
  3. 与 **Xray-core / sing-box** 做跑分对比。

## 1. 硬性约束（务必遵守）
- **不要停止对话 / 保持推进**（Qoder 不支持自动续跑；用户多次强调）。
- 边界：**只碰 `ShadowRocket/` 目录**。
- Git：英文 ASCII commit message；**绝不 force push**；**只 `git add` 本工程路径**（不要把 83MB 语料 `analysis/.ida-mcp/raw/` 提交）。参考 `../PD/GIT_GUIDE.md`。
- 删除操作：先验证完整再删；禁止 shell `rm` 删源码。

## 2. 目录与关键产物（均在 `ShadowRocket/`）
```
analysis/                         # 逆向规格（已完成，证据链）
  PORT_SPEC.md (1045行)           # ★ 重实现规格书：§2 数据面 / §3 控制面 / §4 常量 / §6.1-26 深水协议
  PORT_SPEC.symbols.md            # 函数/符号索引（A~O 组）
  PORT_CHECKLIST.md               # 移植清单 M0~M6
  BACKENDS.md                     # 28 后端类 / 483 方法（与语料零差异，已核验）
  CLASSES.md / EXEC_SUMMARY.md / README.md / HANDOVER.md / notes.md
  .ida-mcp/raw/                   # 语料库 20093 函数（83MB，勿提交）
  .ida-mcp/{idamcp_client.py,worker.py,run_inida*.py,inida_*.py,loop.log}
ShadowCore/                       # ★ 自研内核
  PLAN.md                         # v0 路线图
  KERNEL_PLAN.md                  # ★ v2(Rust) 地基优先计划（F1-F9 / U1-U8 / 验收门）
  README.md  docs/{ARCHITECTURE.md,V2RAYN.md}
  go.mod  cmd/ internal/ scripts/{smoke.sh,bench.sh}   # v0.1 (Go) 已跑通
  core/                           # ★ v2 (Rust) F1 骨架（进行中）
    Cargo.toml
    src/{main.rs,config.rs,socks.rs,io_util.rs,tun.rs,net.rs,stream.rs}
    src/backend/{mod.rs,direct.rs}
    src/inbound/{mod.rs,socks5.rs,http.rs}
```

## 3. 环境（已部署）
- 工具链：**Go 1.27.1**、**sing-box 1.14.1**、**Xray-core 26.3.27**、git 2.39、python3 3.9、node 24。
- **Rust**：✅ 已装好（`cargo 1.98.1` / `rustc 1.98.1`，Homebrew）。
  - 教训：ghcr.io 直连会**卡死**（0MB/15s）；换 **USTC 镜像**后 ~13MB/s 秒装：
    `export HOMEBREW_API_DOMAIN="https://mirrors.ustc.edu.cn/homebrew-bottles/api"; export HOMEBREW_BOTTLE_DOMAIN="https://mirrors.ustc.edu.cn/homebrew-bottles"; brew install rust`
  - `rust` 连带 `llvm@22`（~1GB）较大；若重装报锁冲突 → 旧进程还在下，等它完成，勿强删锁。
- IDA MCP（HTTP JSON-RPC）：`POST http://127.0.0.1:13337/mcp`；客户端 `.ida-mcp/idamcp_client.py`（含 `wait_ready`）。
- 后台守护进程（整夜采集）**已停止**（已稳态 done=0，语料 20093 完整）。如需再采：`python3 .ida-mcp/run_inida_loop.py`。

## 4. Git 状态（main）
- `8c0c263` feat: ShadowCore learning kernel (Go) + analysis specs（28 files/+4207）
- `9c94f2c` chore: bench 三家对比（sing-box run -c）
- `3cebb38`(近似) docs: KERNEL_PLAN.md（地基优先 Rust 计划）
- 待提交：`ShadowCore/core/`（Rust F1）——**装好 Rust 后编译通过再提交**。

## 5. ShadowCore v0.1（Go）— 已验证 ✅
- 能力：SOCKS5/HTTP CONNECT(mixed) 入站；后端注册表；`direct/Shadowsocks(AES-GCM AEAD)/Trojan(SHA224+TLS)`。
- 验证命令（全绿）：
  ```bash
  cd ShadowRocket/ShadowCore
  go build ./... && go test ./...            # SS AEAD 往返通过
  bash scripts/smoke.sh                       # SOCKS5 + HTTP CONNECT + go test 全 PASS
  SIZE_MB=32 RUNS=3 bash scripts/bench.sh     # 三家对比
  ```
- 最近基准（loopback 直连，非 TUN）：ShadowCore ~960MB/s · Xray ~1079 · sing-box ~1302（同量级）。

## 6. ShadowCore v2（Rust）— F1 骨架（进行中）
- 设计：**地基优先**（KERNEL_PLAN.md）。语言选 **Rust**（无 GC/零拷贝友好/交叉编译强/可 FFI lwIP·libsodium）。
- F1 已写：workspace 单 crate、`io_util`（`Stream/dup`、`pipe`、`Duplex`、`Prefixed` 嗅探）、`config`（简易 key=value）、`socks::encode_addr`、`backend`（trait+registry+direct）、`inbound`（socks5/http/mixed）、`tun/net/stream` 占位、`main`（-config/-gen-config/-version）。
- 编译/验证：✅ `cd ShadowRocket/ShadowCore/core && cargo build` **已通过**（仅 dead-code 警告=占位模块 `tun/net/stream/socks`，正常）。
- 剩余 F1 收尾：写 Rust 冒烟脚本（mixed 监听→curl SOCKS5/CONNECT）→ 提交。
- ⚠️ 待检查点：`inbound/http.rs` 的 `BufReader::new(&mut *c)` 逐行读可能**吞掉请求后的早到字节**（F1 暂接受，后续修）。

## 7. 关键设计决策
- 语言：Rust（≈C 性能、更强移植性；FFI 复用作者同款 C 库）。
- 策略：**先把地基(F1-F9)做到最好，再上上层(U1-U8)**。
- fidelity 口径：架构/行为/线格式等价；**不逐行一致**、不复制私有常数。
- 基准必须走**真实数据路径**（TUN→lwIP→流→AEAD→出站）才有意义；当前 loopback 直连仅供参考。

## 8. 下一步（严格按 KERNEL_PLAN.md）
1. **F1 收尾**：✅ Rust 装好、✅ `cargo build` 通过；剩：冒烟脚本 → 提交。
2. **F2** TUN 抽象（macOS `utun`/Linux `/dev/net/tun`/Android fd）→ 读到 IP 包。
3. **F3** 用户态 TCP/IP（**smoltcp** 优先，必要时 FFI lwIP）→ 能应答 ICMP/TCP。
4. **F4** 零拷贝缓冲（池化 Buf，无 memcpy 交接）。
5. **F5** TCP 流 FSM（位掩码 + 延迟 ACK + gen-tag）。
6. **F6** 每组件串行队列 + 合并定时器。 **F7** 后端注册表 + cipher 统一派发。 **F8** 配置/CLI。 **F9** 测试与三内核基准。
- 上层：U1 SS 全 AEAD → U2 Trojan/VMess/VLESS → U3 DNS/Fake-IP → U4 规则四源 → U5 链式传输 → U6 UDP → U7 控制通道 → U8 Lua。

## 9. 已踩过的坑（避免重犯）
- SS `AEAD.Seal` 的 dst 与 plaintext **重叠用法不规范** → 用 `Seal(nil/独立buf,...)`。
- SS 假服务器**响应方向漏写 salt**。
- 冒烟脚本固定端口撞**残留旧服务**（404）→ 用动态端口。
- 测试里 `t.Logf` 在测试结束后调用 → panic；改 stderr。
- `brew install` 易被前台超时杀掉 → **后台跑 + 轮询**。
- IDA：`entity_query` 默认只回 100 条需分页；`auto_analysis_ready` 未就绪时采集会固化半成品。
- **brew 直连 ghcr.io 会静默卡死**（0MB/15s）→ 换 USTC 镜像（见 §3）。

## 10. 关键证据（PORT_SPEC 索引）
- 零拷贝/双 lwIP：§2.2；DLWLwipContext：§2.3；TCP 流 FSM：§2.4；UDP：§2.5；DNS+Fake-IP：§2.6；
  Backend 工厂：§2.7；cipher 热路径：§2.8；传输抽象：§2.9；Lua 桥：§3.5；性能方法论：§4.10。

---
**接手第一步**：确认 `cargo --version` 可用 → `cd ShadowRocket/ShadowCore/core && cargo build` → 修完编译错误 → 提交 → 按 §8 推进 F2。
