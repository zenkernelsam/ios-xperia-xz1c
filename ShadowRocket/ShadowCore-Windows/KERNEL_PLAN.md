# ShadowCore v2（Rust）— 地基优先实现计划

> 目标：复刻作者「紧凑 + 快」的**方法论**（非逐行代码）：零拷贝、无 GC、TUN+lwIP、
> 位掩码流 FSM、统一 cipher 派发、每组件串行队列 + 合并定时器。
> 依据：`../analysis/PORT_SPEC.md`（尤其 §2.4/§2.8/§4.10）与 `../analysis/PORT_CHECKLIST.md`。
> 策略：**先把地基做到最好，再上上层协议**。本文只描述决策与验收，不含实现。

## 0. Fidelity 口径
- 可达成：架构等价 + 线协议互通 + 性能特征对齐。
- 不追求：逐行代码一致、复刻私有常数。
- 基准必须是**真实数据路径**（TUN→lwIP→流→AEAD→出站），而非 loopback 直连。

## 1. 语言与工程决策
- 语言：**Rust**（无 GC、零拷贝友好、交叉编译强、可与 C 库 FFI）。
- 替代：C/C++（最忠实原版，性能上限最高，维护成本高）；Go（曾用于 v0.1 原型，R084 已退役——同源副本仍在 `ShadowCore-Legacy` 作逻辑参照）。
- 工作区：`cargo workspace`，核心 crate 与协议 crate 分离，便于单独基准与复用。
- 关键依赖（候选，按需引入）：
  - 用户态 TCP/IP：**smoltcp**（纯 Rust，易零拷贝）或 **FFI lwIP**（最忠实原版）。
  - 加密：**ring** / **RustCrypto**（AES-GCM、ChaCha20-Poly1305、SHA-224）/ **libsodium-sys**（FFI）。
  - QUIC：**quinn**（Hy2/TUIC/MASQUE/DoQ）。TLS：**rustls**（可选 **boring/openssl-sys** 以支持 REALITY/ECH）。
  - 异步/IO：**tokio**（或 `io_uring`）+ 平台 TUN 抽象。
- 交叉编译目标：`aarch64-unknown-linux-*`、`aarch64-linux-android`、`aarch64-apple-ios`/`-darwin`、`x86_64-pc-windows-*`。

## 2. 地基阶段（F，先全部做到最好）
> 每个 F 项均可独立验收，且被上层复用。**F 未达标不进入 U**。

- **F1 工程骨架**：workspace、CI（fmt/clippy/test）、交叉编译脚本、错误/日志基建。验收：`cargo build --target …` 全绿。
- **F2 TUN/收发包抽象**：`trait TunDevice`（Linux `/dev/net/tun`、Android `VpnService` fd、macOS `utun`）。验收：三平台各跑通"读到一个 IP 包"。
- **F3 用户态 TCP/IP 接入**：smoltcp(或 lwIP FFI) 建 netif；`input(pkt)`/`output(pkt)` 回调。验收：能应答 ping（ICMP）与 TCP SYN-ACK。
- **F4 零拷贝缓冲层**：池化 `Buf`；pbuf/ByteBuffer ↔ 池化缓冲**无 memcpy**交接（对应 §2.2/§4.10）。验收：基准显示零拷贝路径无额外分配。
- **F5 TCP 流 FSM**：位掩码状态 + 流控（`remainWriteData`）+ 延迟 ACK 合并 + `tag=(gen<<32|len)`（对应 §2.4）。验收：单流大文件下载正确且 ACK 数与内核栈相当或更少。
- **F6 并发模型**：每组件串行队列 + `onQueue` 判定 + **合并定时器**（对应 §1.2/§4.8）。验收：万连接压测无锁争用崩溃、CPU 平稳。
- **F7 后端契约 + 注册表 + cipher 统一派发**：`trait Backend` + `registry[type]` + 单函数 cipher 跳转表（对应 §2.7/§2.8）。验收：新增后端/加密零改动核心。
- **F8 配置与 CLI**：加载 JSON（对齐 DLWServer 子集）；`-config/-gen-config/-version`。验收：配置驱动起停。
- **F9 测试/基座**：单元 + 属性/模糊测试 + 集成（TUN 环回）+ **三内核基准**（ShadowCore/Xray/sing-box，真实 TUN 流量）。验收：一键 `make test bench` 出数。

## 3. 上层阶段（U，地基达标后）
- **U1 Shadowsocks 全 AEAD**：AES-GCM/ChaCha20-IETF-Poly1305/AES-CFB… 与真实节点互通。
- **U2 Trojan / VMess / VLESS(+VLESS-Enc)**。
- **U3 DNS + Fake-IP**：UDP/TCP/DoT/DoH/DoQ + ECH；fake-ip 池与反查（对应 §2.6/§6.15）。
- **U4 规则引擎**：四源自适应（内存 Trie / SQLite 后缀走查 / dastrie / MMDB）（对应 §3.1/§6.17）。
- **U5 传输抽象**：Chain/Socket（TLS/mux/HTTP2/连接池/多跳）（对应 §2.9/§6.16）。
- **U6 UDP 路径**：会话表 + 中继/直发 + UoT + STUN（对应 §2.5）。
- **U7 控制通道**：UDP + JSON message（对应 §3.3）。
- **U8 Lua 5.4 脚本层**：backend 模块 15 API，ABI `f(self,data)->(code,data)`（对应 §3.5）。

## 4. 性能方法论清单（地基必须内建，来自 §4.10）
- [ ] pbuf/ByteBuffer ↔ 内核缓冲 **零拷贝**（引用计数或所有权移交）。
- [ ] 用户态 TCP（pretend-TCP）承担终结，避免内核栈往返。
- [ ] 位掩码 FSM + 延迟 ACK + gen-tag 写保护。
- [ ] cipher 统一派发（一张表覆盖全 AEAD）。
- [ ] 每组件串行队列 + 合并定时器 + 延迟析构。
- [ ] 自适应数据结构（小集内存/大集落库/编译 trie/MMDB）。

## 5. 基准方法（能证伪"更快"）
- 场景：本机 TUN 全栈（Linux）/ 环回；本地 origin 大文件。
- 指标：吞吐、TTFB、CPU%、RSS、**并发连接数扩展曲线**、ACK/包数量。
- 对比：ShadowCore vs Xray-core vs sing-box，**相同用例**（SOCKS/透明 TUN 两种），
  每项 3+ 次取中位；脚本化（复用 `scripts/bench.sh` 思路，扩展为 TUN 模式）。

## 6. 里程碑与验收门
- G0：F1–F9 全绿（地基完成）。
- G1：U1（SS 全 AEAD）与真实节点互通。
- G2：U3（DNS/Fake-IP）可用。
- G3：U4（规则）命中正确。
- G4：三内核基准出数，ShadowCore 在"高并发/低内存"维度不劣于 Xray/sing-box。

## 7. 风险与替代
- smoltcp 功能/性能不足 → 切 FFI lwIP（最忠实原版）。
- rustls 缺 REALITY/ECH → 切 boring/openssl-sys。
- 时间成本：地基 F 为重（建议优先 F2–F7）。

## 8. 与现有产物关系
- v0.1（Go）原型已于 R084 退役（与 `ShadowCore-Legacy` 逐字节同源后删除）；Legacy 副本保留为**逻辑参照**。
- 本计划产物：`shadowcore-core`(Rust) 新内核；文档回溯 `../analysis/PORT_SPEC.md`。
