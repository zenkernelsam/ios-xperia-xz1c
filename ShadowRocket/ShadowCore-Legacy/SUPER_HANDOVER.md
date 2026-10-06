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
ShadowCore-Legacy/                # ★ 自研内核（2026-09-22 从 ShadowCore 改名，见 §8b-45）
  PLAN.md                         # v0 路线图
  KERNEL_PLAN.md                  # ★ v2(Rust) 地基优先计划（F1-F9 / U1-U8 / 验收门）
  README.md  docs/{ARCHITECTURE.md,V2RAYN.md}
  go.mod  cmd/ internal/ scripts/{smoke.sh,bench.sh}   # v0.1 (Go) 已跑通
  core/                           # ★ v2 (Rust) **workspace 根**：内核 lib + 前端成员（§8b-52）
    Cargo.toml                    # 依赖表 + [workspace]（members = cli；default-members 保 target/ 不搬家）
    Makefile                      # make test = lint + check + smoke + tun + interop + docs
    src/app.rs                    # ★ 应用层：配置→运行中的内核（start/load_rules/install_dns；不打印、不循环）
    cli/src/main.rs               # 前端成员（bin 仍叫 shadowcore）：参数解析 / 退出码 / serve
    cli/src/run.rs                # TUN 模式：开设备 + 驱动循环
    cli/src/selftest.rs           # 两个设备自检（-tun-selftest / -tun-loopback）
    src/config.rs                 # JSON + key=value；Config/TunConfig/GroupSpec；obfs= / sni= / cert= / user=
    src/cipher.rs                 # AEAD trait、ring 引擎、SS 记录封装、派发表、KAT
    src/io_util.rs                # Stream/Conn/pipe/poll_pipe + Relay（中继状态机）
    src/log.rs                    # F1：平台无关日志缝：Level/Note + 进程级 sink（§8b-54）
    src/relay_pool.rs             # 多连接共用事件循环（**默认关**；SHADOWCORE_RELAY_POOL=1 开）
    src/tls.rs                    # rustls 封装（钉 CA、ALPN、同步握手）
    src/net.rs buf.rs stream.rs queue.rs tunnel.rs   # 地基 F2–F6 + 装配 TUN→smoltcp→F5→backend
    platform/src/{lib.rs,poller.rs}  platform/src/tun/{mod.rs,utun.rs,linux.rs}   # 平台成员（§8b-53）：等待 poller + 设备（macOS/iOS、Linux/Android）
    src/inbound/{mod.rs,socks5.rs,http.rs}  src/socks.rs    # 入站握手 + ATYP 编码
    src/backend/{mod.rs,direct.rs,ss.rs,trojan.rs,vmess.rs,socks5.rs}  # 28 类型注册表（已实现 5 类 / 8 行）
    src/vmess.rs vless.rs         # U2：VMess AEAD 帧 / VLESS 帧
    src/ws.rs                     # U5：WebSocket obfs（RFC 6455；SS 的**内层**传输）
    src/fakeip.rs dns.rs dns_tunnel.rs h2.rs  # U3：伪 IP / DNS 线格式 / 上游(UDP·TCP·DoT·DoH·DoQ) / HTTP/2
    src/quic.rs                   # U3：DNS over QUIC（RFC 9250；依赖 quinn+tokio，见 §8）
    src/udp.rs udp_packet.rs udp_relay.rs udp_entry.rs  # U6：决策 / 报文 / 每流 socket / 执行层
    src/rules.rs group.rs         # U4：规则（内存 + SQLite 两源）/ 分组与测速
    src/usage.rs control.rs       # U7：流量计数 / 控制通道信封
    src/lua.rs                    # U8：Lua 桥（ABI + backend/network 模块）
    scripts/{smoke.sh,tun.sh,interop.sh,check_docs.py,gen_hpack_tables.py}
    scripts/interop/main.go  scripts/kat/{main.go,vectors.tsv}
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
- `2b8b1d6` fix: F1 compiles on Rust 1.98（Rust 已装，镜像 tip）
- `455f438` feat(core): finish F1 — buffered inbound conn, half-close relay, tests, smoke script
- `00aec74` feat(core): F2 TUN abstraction（utun / /dev/net/tun / VpnService fd）
- `0d451f5` feat(core): F3 userspace TCP/IP on smoltcp（ICMP + TCP termination）
- `59e90b0` feat(core): F4 pooled refcounted buffers, proven allocation-free path
- `cfd38ad` feat(core): F5 stream FSM（bitmask, gen-tag writes, remain, delayed ACK）
- `faf0e29` feat(core): F6 serial queues and the coalescing timer
- `f702656` feat(core): F7 backend registry and the unified cipher dispatch
- `5e5334e` feat(core): F8 JSON config alongside the terse format
- `475924d` feat(core): F9 property test, throughput bench, one-command gates
- `18997ed` feat(core): U1 real AEADs and the Shadowsocks record framing
- `e5b77a9` feat(core): U1 interop with an independent Shadowsocks server
- `d05a2a1` feat(core): U1 Shadowsocks backend, reachable through the registry
- `2743449` test(core): U1 full-path interop through a relay-mode Go node
- `b399a28` test(core): U1 interop over two cipher families
- `a8efbfc` feat(core): assemble the data path — TUN, stack, stream FSM and backend in one flow
- `75cdd01` feat(core): the encrypted data path, end to end against an independent node
- `af329ce` test(core): F9 benchmark through the assembled path, and one less copy
- `2647b28` perf(core): decrypt records in place, as the author's cipher call does
- `43eeb86` perf(core): seal records in place too, into the caller's queue
- `790d795` fix(core): stop the TUN link losing packets when the device is full
- `bda46cb` feat(core): U2 Trojan request framing, verified against a Go node
- `a382886` test(core): stress the shape that flaked once, and retire the uncertainty（含 300 响应压力门禁）
- `c6d35ba` / `b181bb9` docs: U2 handover；把"偶发丢包"结案为**量具问题**（§9）
- `0849a42` feat(core): Trojan over TLS, and the contract that keeps it honest
- `34204d6` feat(core): drive a TLS session on the inbound relay with a poll loop
- `bf187c8` chore(bench): measure the SOCKS case honestly, and say why it is that case
- `f662ddf` perf(core): move AEAD to ring, and measure why that was the right call（§6d，AES **2.4×**）
- `d00cc5f` perf(core): one poll loop per connection instead of three threads（16 连接 +25%）
- `5747b38` chore(bench): report peak RSS, where the compactness actually shows（1 连接 **2.7 MiB**）
- `a33a3a3` docs(core): say why aes-192-gcm is missing instead of calling it a stub
- `ea479c4` style(core): rustfmt the crate, kept apart from the changes it followed
- `e6a0da2` perf(core): wait on the flows as well as the device（去掉"每响应 10ms 延迟地板"）
- `4e32152` refactor(core): lift the poll relay out of poll_pipe into a Relay（共用事件循环**第一步**，纯重构）
- `8740402` feat(core): a shared event loop for relays, off by default and said so（worker pool；A/B 实测比 `poll_pipe` 慢 19%/29%，故**不做默认**）
- `8c44e62` docs: the Windows handover as a deliverable, blocker list included（含四处 Windows 原生构建阻塞点的静态审计）
- `7cdc923` feat(core): the VMess and VLESS wire codecs, with the KDF pinned to Go（协议层：KDF/authID/密封头/chunk/响应头）
- `bac5846` feat(core): VMess and VLESS behind the registry, settled by interop（**U2 完成**：两行已可用）
- `53a53f0` docs: handover through U2, with the three things only interop could find
- `f7955e2` feat(core): the fake-IP pool, from the offsets the spec recorded（**U3 起步**）
- `702252a` feat(core): the DNS wire codec, written the way the engine writes it
- `16af378` feat(core): the DNS tunnel's policy half - pools, cache and the fake-IP answer
- `30d45c0` feat(core): a real DNS resolution through the Go node, and the gate for it
- `173b27d` feat(core): the UDP path's bookkeeping - sessions, rejects and the STUN answer（**U6 起步**）
- `503ca072` feat(core): one connected, non-blocking UDP socket per flow
- `bdf3a430` feat(core): the IPv4 and UDP headers, read and written by hand
- `f426bcfa` feat(core): the UDP entry, in the order the engine runs its checks
- `37c52d0c` feat(core): a hook that sees each packet before the stack does
- `cb314059` feat(core): the entry that acts on the UDP decision
- `351796bc` feat(core): the UDP entry on the tunnel's poll loop（**U6 接进数据面**：每趟 `entry.service()` + `net.flush_claim()`）
- `56eda4fc` docs: correct the interop flake to a real defect, with the numbers（把“偶发”量化成真缺陷：pool 2/25 vs pipe 0/8）
- `0a721def` fix(core): drain a relay until it stops, so a buffered end cannot strand it（**修掉那个挂死**：一次就绪要排空；同时纠正 `relay_pool::enabled()` 的极性——它此前其实一直是默认开启）
- `397fbe18` feat(core): answer a fake address with the name it stands for, and install the hijack（TCP 侧 fake-IP 反查（`isDomain=1`）+ `tun_dns` 让出货二进制真的装 DNS 劫持）
- `c546485d` perf(core): thin LTO in release, and an A/B harness that can resolve a change（**体积 2.8M→2.4M**；新增 `scripts/bench-ab.sh`）
- `e939033a` feat(core): ask a truncated DNS answer again over TCP, and add the TCP transport（**U3 传输：UDP + TCP**，截断重试）
- `40b42293` feat(core): the rule engine's matching half, wired into the accept path（**U4 起步**：`src/rules.rs` + `rule=` 配置）
- `d0464759` feat(core): let a rule decide that a name resolves for real, and remember the address（规则驱动 DNS + 地址→名字记忆）
- `0e583b91` feat(core): let an address rule look the name up, unless it says no-resolve（`no-resolve` 语义 + **体积实测**（Xray 真身 28.4 MiB））
- `40e5a001` feat(core): resolve over DNS-over-TLS, with the CA pinned（**U3 传输：DoT**）
- `87258afc` lint(core): clear the clippy backlog, and go to zero warnings（F1 的 fmt/clippy 补齐）
- `style(core)` + `test:`（紧随其后）：`cargo fmt` 全 crate 一次（单独 style 提交，按 §9 的规矩）；`make lint`（`fmt --check` + `clippy -D warnings`）接进门禁，`make test` 现在包含它
- `2354e285` test(interop): read the load before believing a failure（curl 超时 10s→30s + 打印负载）
- 未入库（**故意**，见 `.gitignore`）：`binaries/`(153M) · `analysis/.ida-mcp/`(86M) · `unpacked/`(49M) · `*.tipa`(23M) · `*.ipa`(23M)。
- 提交纪律：只 `git add ShadowRocket/...` 明确路径；commit message 英文 ASCII；**绝不 force push**。

## 5. ShadowCore v0.1（Go）— 已验证 ✅
- 能力：SOCKS5/HTTP CONNECT(mixed) 入站；后端注册表；`direct/Shadowsocks(AES-GCM AEAD)/Trojan(SHA224+TLS)`。
- 验证命令（全绿）：
  ```bash
  cd ShadowRocket/ShadowCore-Legacy
  go build ./... && go test ./...            # SS AEAD 往返通过
  bash scripts/smoke.sh                       # SOCKS5 + HTTP CONNECT + go test 全 PASS
  SIZE_MB=32 RUNS=3 bash scripts/bench.sh     # 三家对比
  ```
- 最近基准（loopback 直连，非 TUN）：ShadowCore ~960MB/s · Xray ~1079 · sing-box ~1302（同量级）。
- ⚠️ **口径纠正（IDA 复核，2026-09-19）**：原版 PacketTunnel 有**两个入口**——包级（`inputPacket:` → lwIP，即 F2–F5 那条路）与连接级（`NEProxySettings` + `DLWProxyTunnel` 的 SOCKS/HTTP 监听口）。**HTTP 流量走连接级，不走 lwIP**。因此：
  - 主载荷要用**非 HTTP 裸 TCP（iperf3）**，HTTP 单独成组并标注走的是连接级路径；
  - 优先找"代理共享"暴露的 SOCKS5 口（`proxyShareSocks5CredentialToken`），用 `curl/iperf3 --socks5` 直接驱动原版，才是同口径；
  - 同 cipher 比三家是公平的（libsodium 在 M 系列走 armcrypto 汇编，我们走 RustCrypto，须记录差异）；
  - 外挂只能做**归因微基准**（作者自己的 SS AEAD 封装 `sub_10010EA00/EC78` 零外部依赖，可单独调用），整进程外挂不可行（NSExtensionMain + 系统给 utun fd + 厂商 entitlement）。

## 6. ShadowCore v2（Rust）— F1–F9 已交，U1/U2/U3/U4/U6 已落地；性能与体积都有实测数（§6d / §8）
- 设计：**地基优先**（KERNEL_PLAN.md）。语言选 **Rust**（无 GC/零拷贝友好/交叉编译强/可 FFI lwIP·libsodium）。
- 依赖：`libc`（TUN 系统调用）、`smoltcp 0.14`（用户态 TCP/IP）、`serde`/`serde_json`（配置）。`cargo build` 秒级增量。
- 一条命令跑门禁 / 出数：`make test`（cargo test + smoke.sh + tun.sh）· `make bench`（16 MiB 过用户态栈：**约 670~830 MiB/s**，随机器状态波动；池 0 增长）。
- **最后一次全门禁（写这一节时现场跑的）**：`cargo test` **298 passed / 0 failed / 26 ignored**；`make test` = `lint` + `check` + `smoke` + `tun` + **`preflight`** + `interop`（**13 段全 ALL PASS**：`aes-256-gcm` / `chacha20-ietf-poly1305` / `trojan` / `trojan over TLS` / `vmess·vless（对端 Xray）` / `socks5（对端 Xray）` / `shadowsocks over websocket（对端 Xray）` / `doq（对端 quic-go）` / **`origin override（负向检查）`** / `dns` / `dot` / `doh` / `doh-h2`）+ **`docs`**（`scripts/check_docs.py`：两份交接与计划互相核对）；`cargo fmt --check` 与 `clippy -D warnings` 均 0；`cargo build --release` **0 warning**；release 二进制 **7.46 MiB**（Lua ~137 KiB + bundled SQLite **+1.74** + quinn/tokio **+0.93** + **aws-lc-rs +2.03**，三个代价见 §8）。
- **真机 TUN 已验收（2026-09-21，root，用户手动跑）**：这是 F2 一直悬着的那一项，现在有数了：
  ```
  $ sudo ./target/debug/shadowcore -tun-selftest
  tun-selftest: utun4 is up
  tun-selftest: utun4 = 10.9.0.1 -> 10.9.0.2, generating traffic
  tun-selftest: PASS - read 84 bytes (ipv4, proto 1)
  ```
  为什么 84 这个数值得看：`20(IPv4 头) + 8(ICMP 头) + 56(ping 默认载荷) = 84`，而 `proto 1` 就是 ICMP —— 也就是说**宿主机 ping 的回显请求确实通过 utun 落到了我们手里**，不是读到了别的佯帧。它闭合的是：macOS utun 的建接口路径（`tun::open`）、以太头剥离后的裸 IP 包读取、以及“有了权限就真能收到包”这三件事。
  仍然分开看待的是 **F9 的三内核真 TUN 对比**：那是跑分口径的事，不是 F2 的“能不能收包”（见 §6e 的 G0 行）。
- **F9 的真 TUN 口径在建（本轮）**：`ShadowCore/scripts/bench-tun.sh`，与 `bench.sh` 同口径（同一个 SS AEAD、同一个 blob、多轮取中位 + CPU-s）。三个硬点都是为了**不动默认路由**：① tun 是点对点（`ifconfig utunN inet 10.9.0.1 10.9.0.2`，peer 路由自带）；② 只加**一条** fake-IP 段路由（`198.18.0.0/15`），`trap` 里按加过的 CIDR 逐条删；③ 客户端先向内核 `dig` 拿 fake 地址，再 `curl --resolve <name>:<port>:<fake>` —— 这是引擎自己的路径（`isFakeIp` → `domainOfAddress:` → `isDomain=1`），不是 harness 的取巧。
  出口用 interop 的 Go 节点而不是 sing-box，因为它新加了 `-origin`：隧道里的客户端到出口时带的是**名字**（我们）或 fake 地址（Xray/sing-box），两者在外面都不可解析，所以出口必须被告知 origin 在哪。
  **证据（非 root 就能拿）**：`interop.sh` 新增 `=== origin override ===` 段，判据是**负向的** —— 被请求的 origin 命中数 **2 → 2 没动**、被指定的 origin 命中 **1**、body 仍为 `SHADOWCORE_SS_OK`、节点日志 `asked for …, dialling … instead`。
  **未验边界**：三个 adapter（ShadowCore 的 `tun` 段 / sing-box 的 `tun` inbound / Xray 的 `proxy/tun`）**都还没在 root 下真跑过**；`DRY_RUN=1` 可先把计划打出来审。
  但它们的**配置已经被工具自己验过**，而且这件事已固定进门禁（`make preflight`，即 `PREFLIGHT=1 bash scripts/bench-tun.sh`，非 root 才能跑）：`shadowcore -config` 解到权限边界就停（`Operation not permitted`）、`sing-box check` exit 0、`xray -test` 解到“建接口需 root”。
  这个 preflight 当场抓到一个真错：Xray 的 tun 名字**必须是 `utunN`（带数字）**，`utun-xray-bench` 会被拒（`interface name must be utunN, where N is a number`）——改完才从“配置错”变成“权限错”。
    另有一个**非 root 可跑的上限基线** `KERNELS=direct`（不建 tun、不走代理，本机取同一个 blob）：实测 **19787 MiB/s / TTFB 1.5 ms**。它既是跑分要对照的天花板，也让**整套测量与报告路径**在 root 之前就跑通过一遍（否则第一次 sudo 就要同时怀疑三件东西）。
  真跑前还有一道 `plan_check`：**动手之前先看现场**（fake 网段是否已被真实路由占着、`10.9.0.x` 是否还挂在某个接口上、`utun21` 是否已被占用），命中就拒绝运行并给出清理命令——为的是不掩掉别人的路由。写这个检查时我自己先错了一次：用 `route -n get` 判“是否已路由”在 macOS 上对**任何**地址都返回默认路由的 `en0`，等于让每台机器都拒绝跑；改成看匹配条目的 `destination` 是不是 `default` 才对（已用本机 LAN 路由做过正向、反向两个方向）。
- **并且“提交的那棵树”单独验证过**（更早那轮）：`git archive HEAD ShadowRocket/ShadowCore-Legacy | tar -x -C core/target/verify` 后在**隔离副本里从零构建**跑同一条 `make test` → exit 0（当时的数是 295 passed / 0 failed / 25 ignored、interop 11 段；本节第一行已是 12 段，因为之后又添了 `doq`）。为什么多这一步：并行会话一直把工作区弄脏（`.gitignore`、`internal/backend/ss.go`、`ptcall/`），而**工作区绿不等于提交绿**；这个方法保留在手上。
- 已完成并**逐项验收**（每项都有可复现脚本/测试，勿靠记忆）：
  - **F1 骨架** `src/{main,config,io_util,socks,backend,inbound/*}.rs`
    - `Conn` = 套接字 + 预读队列：握手只消费自己该消费的字节，早到字节保留并回放。
    - `pipe()` 双向 pump，EOF 转 SHUT_WR 半关闭（否则先结束的一方等不到 FIN 而死等）。
    - `encode_addr` 支持 `[::1]:port`；单测覆盖 config/socks/io_util。
    - 验收：`bash scripts/smoke.sh`（SOCKS5 + **流水线 CONNECT** + cargo test）ALL PASS。
  - **F2 TUN 抽象** `platform/src/tun/{mod.rs,utun.rs,linux.rs}`
    - `trait TunDevice { recv, recv_into, send, raw_fd, set_nonblocking }`。
    - macOS/iOS：`PF_SYSTEM` 控制套接字 → `com.apple.net.utun_control`；`recv_into` 用 **readv** 把 4 字节家族头与载荷分开读，`send` 用 **writev** 拼头，均无中转拷贝。
    - Linux/Android：`/dev/net/tun` + `IFF_TUN|IFF_NO_PI`；`from_fd()` 收 Android `VpnService` 交来的 fd。ifreq 按字节布局（16 字节名字 + offset 16 的标志）以免受字长影响。
    - `loopback`：内存 TUN 对（Condvar 队列），**无需 root** 即可跑通全数据面测试。
    - 验收：`bash scripts/tun.sh`。真机 `sudo target/debug/shadowcore -tun-selftest`（建接口→ifconfig→ping→读到包）**已于 2026-09-21 在 root 下跑通**（`PASS - read 84 bytes (ipv4, proto 1)`，见 §6 末条）；非 root 时 EPERM 与 C 参考实现一致，证明只差权限。
  - **F3 用户态 TCP/IP** `src/net.rs`
    - `TunLink` 把 `TunDevice` 接成 smoltcp 的 link；`Net` 封装 `Interface`+地址+`SocketSet`，提供 `listen/connect/poll/tcp`。固定 random_seed 保证 ISN/端口可复现。
    - 验收：ICMP echo 有应答；两个栈完成真实三次握手并双向传数据（均免 root，走内存 TUN 对）。
  - **F4 零拷贝缓冲** `src/buf.rs`
    - `Pool`+`Buf`：字节常驻池块，交接只搬引用。`share()`=`pbuf_ref`，最后一个引用 drop=`pbuf_free`（块回池），共享缓冲拒绝原地写（pbuf 写保护），池有上限=背压而非无限增长。
    - `recv_into` 让内核字节直接落进池块；`TunLink` 收发全程走池块。
    - 验收：**逐线程**分配计数器（进程级会被并发测试污染），稳态 256 次 poll **零分配**、池零增长。
  - **F5 流 FSM** `src/stream.rs`
    - 位掩码状态；写 tag `(gen<<32)|len` 且长度/代数越界即拆流；`pendingLength` 用 `share()` 保留未写尾巴并**先补发后新发**；`remainWriteData` 同法用于回客户端方向；延迟 ACK：读客户端 socket 的时机被阈值卡住（读才触发 ACK），覆盖字节按 **u16 分块**记账（lwIP `tcp_recved` 上限），`close()` 先结清再决定 Release/Defer。
    - 验收：256 KiB 单流端到端字节完全一致，ACK 数 6 vs 180 个数据段（远低于逐段 ACK）。
    - ⚠️ 诚实边界：smoltcp 自己的 delayed-ACK 与 poll 节奏主导线上 ACK 数，且它不暴露"给哪些事件发 ACK"，所以**读策略无法在线上分出高下**；合并决策与分块记账用单测直接验证，等 F5 的 FSM 换掉 smoltcp socket 后才在线上可见。
  - **F6 串行队列 + 合并定时器** `src/queue.rs`
    - `SerialQueue`：单属主线程、提交序执行；`on_queue()` 对应作者的 `dispatch_queue_set_specific` 判定（线程本地标记，指针比较即得）。`CoalescingTimer`：待触发期间再 schedule 只推移截止时间，所以一次突发事件只回调一次。`StackActor`：`Net` 生于且只活在该 actor 线程（状态无需锁），10k 次 kick 合并成几次 poll。
    - 验收：10k 任务严格串行在**同一线程**、顺序=提交序、线程数不随连接数增长；10k kick → ≤20 次 poll。
    - ⚠️ 诚实边界："CPU 平稳"由"单 worker + 无共享状态"佐证，未实测 CPU。
  - **F7 后端注册表 + cipher 统一派发** `src/backend/mod.rs` · `src/cipher.rs`
    - 注册表列出二进制字典的**全部 28 个 type**，并记录实现类，于是别名是事实而非注释：Vmess/VLESS、HTTP/HTTPS、HTTP2/HTTP3、Socks5/SSocks5、TUIC/Juicity 共类共 builder。未知类型报"not supported"，已知未实现报"not implemented"。`register()` 是扩展点（测试从模块外注册并构建，核心零改动）。链式：`depth >= 9` 拒绝，`forward` 包一层 chain。
    - cipher：按 method id 单表派发（0x23/0x25/0x26 内部变体、0x27 aes-256-gcm、0x28/0x29 chacha20-ietf-poly1305、0x2a aez-384、0x2b..0x2d lea-gcm、0x2e rabbit128-poly1305、0x2f deoxys-ii-256）；`Dispatch` 持有 nonce 并在每次操作后递增（对应作者的 post-call 步骤），nonce = IV base ‖ LE64 计数器。`none` 用恒等变换，**真正的 AEAD 属 U1**，各占一行表。
  - **F8 配置/CLI** `src/config.rs`
    - JSON（对齐 DLWServer 子集，字段名与配置一致，除 `type` 外全部可省）+ 极简 `key=value`，`parse` 按首字符自动识别；`-gen-config` 产出的 JSON 能被自己读回（有单测）。`-config` 驱动起停已验证。
  - **F9 测试与基准** — 部分完成
    - ✅ 属性测试：200 个确定性随机种子 × 随机分片/随机 sink 接受量，验证 `pendingLength`/`remainWriteData` 两条保留路径**不重排、不丢字节**（该测试抓出并修掉了真实的乱序缺陷：尾巴没排空就写新数据）。
    - ✅ 一键 `make test` / `make bench`，bench 出数见上。
    - ❌ **未做**：三内核（ShadowCore/Xray/sing-box）**真 TUN 流量**对比——需要 root 建接口 + 两个内核二进制。目前只有 Go 原型 loopback 三方数据（§5）。
- 下一步：见 §8。**F2 的真机读包已收（2026-09-21）**；剩下的 root 项只有 **F9 的三内核真 TUN 对比**，它需要的是一个**跑分脚本**（不是内核能力）：内核侧 `-config` 带 tun 段 → `run_tun()` 打开真 utun 并跑 Tunnel 循环**已经存在**，缺的是把三个内核都放进同一个 TUN 口径的 harness（见 §6e G0 行）。
- ⚠️ 仍未做：`inbound/http.rs` 只支持 CONNECT（明文代理不在范围）；**F9 的 tun 口径在 `scripts/bench.sh` 里是 `not implemented`**（脚本头部自己写着），而它的注释里“Rust 内核还没有 TUN relay 模式”那条已陈旧（`-config` 已能跑真 utun）。

## 6a. 数据面装配（Tunnel）— 两半已接通 ✅
- `src/tunnel.rs`：**一次 poll 驱动**——TUN 收包 → smoltcp 终结 TCP → 每条流经 F5 流 FSM 转到后端（`Backend`），交接走 F4 池块。
- 关键实现点（都是装配时被逼出来的，不是设计先验）：
  - **透明代理必须接任意目的地址**：`Net` 开 `set_any_ip(true)`，目标取**被接受连接的目的端**（`local_endpoint()`），不是客户端地址；对端栈还需一条默认路由（真实客户端本来就有）。
  - **F5 的 ACK 阈值必须配定时器**：只按阈值合并会把小请求（如一个 GET）无限期扣住——作者引擎里那个 flush 定时器就是干这个的；Tunnel 在"最早未读字节已等 2ms"时强制读一次。
  - **一个 smoltcp socket 只服务一条连接**：接受后立刻换新 listener。**同端口的 listener 池不行**（实测：socket 停在 `SynReceived`，握手永不完成），因此同一批 ingress 里的第二个连接会被拒。lwIP 是 clone listen PCB（有真 backlog），smoltcp 表达不了 → 已写在模块注释里。
  - **非阻塞 + 分帧必须缓冲**：SS 流只在**整条记录到齐**时才解密（记住"长度已解出"的中间态），否则短读会串帧；发送侧把塞不下的密文排队，写完才封下一条。
- **装配路径吞吐**（`make bench-tunnel` / `cargo test --release -- --ignored --nocapture bench_tunnel`，16 MiB，内存 TUN 对；下载与上传两条都测、都逐字节校验）：
  | 路径 | 下载（origin→client） | 上传（client→origin） |
  |---|---|---|
  | direct（无加密） | 149~250 MiB/s | 199~311 MiB/s |
  | aes-256-gcm（SS） | 124~131 MiB/s | 73~181 MiB/s |
  | chacha20-ietf-poly1305 | 75~94 MiB/s | 同量级 |
  数字随机器负载波动明显（±40%），只可作为"同量级"证据。
  ⚠️ 口径诚实说明：该数含**测试替身**（内存 TUN 每包一次 `Vec` 分配 + 两个 smoltcp 栈），所以远低于裸栈的 670~830 MiB/s；它是"装配可用 + cipher 边际成本"的证据，不是内核热路径上限。要拿真实上限必须走真 TUN（需 root）。
- **修掉一个真 bug（由上面这个 bench 暴露）**：`Device::receive` 同时发 RxToken 和 TxToken，而 TxToken 正是 smoltcp 用来发 ACK 的；若此时已有"被设备拒绝而暂存"的包，ACK 会**覆盖**暂存包 → **静默丢包**，只能靠 TCP RTO 重传（表现为上传 bench 时快时慢地卡住）。现在：暂存包先冲，冲不掉就不取新包、也不发 token，双向都不丢；`TunLink` 还计数 refused 以便区分背压与丢失。修复后上传 bench 8/8 通过（此前 4/6）。
  ⚠️ 这不是测试替身问题：真 utun 的 write 同样会 EAGAIN，封装层必须报"现在不能发"而不是吞掉错误。
- **已做的热路径优化**：AEAD 增加 `open_detached`/`seal_detached`（原地加解密），记录不再为"载荷 + 解密输出/密文输出"分配 Vec，长度记录改用栈数组，SS 流的两端都就地操作。⚠️ 写方向（seal）**无实测**：`bench_tunnel` 是下载方向，seal 只承载那个小请求；要测上传得再加一个 origin 收数据的 bench。
- **TUN 等待集不再是"只看设备 + 靠超时"**（`Tunnel::poll_set()` / `wait()`）：原先 `run_tun` 只 poll TUN 设备的 fd，流上的事件只能等 10ms 超时被发现 —— 那等于给**每个响应**压了一层 10ms 延迟地板（作者的做法是每组件一个 poll 集）。现在等待集 = 设备 fd + **每条流的远端 fd**（`POLLIN` 到远端 EOF 为止；只在**确实欠它字节**或 `wants_write()` 时才加 `POLLOUT`，否则几乎总是可写的 socket 会空转），超时退回为"定时器的上界"而非机制。测试断言等待集里含该流的 fd（`a_flow_crosses_the_stack_to_a_real_origin`）。⚠️ 诚实边界：**真机 utun 上的延迟改善未实测**（需 root），单测验证的是"等待集确实包含流 fd"这一机制。
- 验收（**免 root、免外部服务**）：
  - `tunnel::a_flow_crosses_the_stack_to_a_real_origin`：对端栈请求真实 origin 地址 → Tunnel 接受并拨号 → HTTP 响应头+体原样穿回。
  - `tunnel::two_flows_do_not_share_state`：两条流并发（顺序握手，见上限制），共用缓冲/句柄错乱会失败而不是侥幸通过。
  - **加密全链路**（需 Go 节点，见 §6b）：`TUN → 栈 → F5 → SS AEAD → Go 节点 → origin`，两个 cipher 都绿。

## 6b. U1（Shadowsocks AEAD）— 已完成并**与独立实现互通** ✅
- 代码：`src/cipher.rs`（AEAD 实现 + method id 派发表 + SS 记录封装）、`src/backend/ss.rs`（registry 里的 `Shadowsocks` 后端）。
- 已实现：`aes-128-gcm` / `aes-256-gcm` / `chacha20-ietf-poly1305`；主密钥 `EVP_BytesToKey(MD5)`；每连接 `HKDF-SHA1(master, salt, "ss-subkey")`；记录格式 `[salt][enc(len)+tag][enc(payload)+tag]`；nonce = IV **原地递增**（对应作者的 post-call 步进）；`[ATYP][host][port]` 作为首记录。
- 互通证据（**不需要真实付费节点**）：`bash scripts/interop.sh`（已并入 `make test`）用 **Go 写的独立 SS 节点**（不共享任何代码）跑三层、两个 cipher × 三层 = 6 组全绿：
  1. 帧层（`cipher::tests::interops_with_the_go_shadowsocks_server`）；
  2. 后端层（`backend::ss::tests::ss_backend_reaches_the_go_server`，覆盖 salt 生成/HKDF/ATYP）；
  3. **全链路 A**：`curl --socks5 → shadowcore 入站 → SS AEAD → Go 节点(relay 模式) → python http.server`，断言响应体。
  3'. **全链路 B（组合了 6a 的装配）**：`tunnel::the_tunnel_reaches_an_origin_through_the_go_node` —— `TUN → smoltcp → F5 → SS AEAD → Go 节点 → origin`，在进程内断言 body。
  另有 KAT：`aes-128/256-gcm` 的密钥/随机数/密文/标签由 **Go 标准库**生成（`scripts/kat/main.go`，可重跑），Rust 侧逐字节一致。
- ⚠️ 诚实边界：`chacha20-ietf-poly1305` 的互通靠 Go `x/crypto`（已下载到本机 module cache），**没有**用 RFC 8439 官方向量单独核对；`aez-384`、`lea-*-gcm`、`rabbit128-poly1305`、`deoxys-ii-256`、作者三个内部变体仍是 `pending()`（报"not implemented"）。
  **`aes-192-gcm` 是另一类**：它是真实 SS 方法、`key_len_for` 也认（24 字节），但**换到 ring 之后发现 ring 根本没有 AES-192-GCM**（曾试图补上并加了 Go 生成的 KAT 向量，编译即报无此常量）。纯 Rust 那个引擎又不导出可用的 192 位别名，为单一方法再挂第二个引擎不划算，于是**保持未实现，但把原因写进错误信息**（"the AES engine in use (ring) has no 192-bit GCM"），并有断言钉住这句话——不是含糊的 stub。

## 6c. U2（Trojan 请求帧 + TLS）— 帧与 TLS 均与独立实现互通 ✅
- `src/backend/trojan.rs`：请求为 `hex(SHA-224(password)) CRLF cmd(0x01) ATYP addr CRLF payload`，ATYP 直接复用 F1 的 `encode_addr`。
- 证据：密码哈希钉在 `openssl dgst -sha224` 产出的值上；头部布局有逐字节测试（含 port 的 0xbb —— 用 `from_utf8_lossy` 会把它换成 U+FFFD 并让所有偏移错位，这个坑已写进 §9）。Go 侧新增 **Trojan 节点**（校验凭证与命令，可 echo 或 relay），`scripts/interop.sh` 两层全绿：帧格式 + **整机** `curl → SOCKS5 → Trojan → Go 节点 → origin`（配置里写 `server=Trojan,...`，注册表据此构建）。
- **TLS（`src/tls.rs`）**：rustls 0.23 + ring，`Server` 新增 `tls`/`sni`/`cert`（配置里是第 7 个 CSV 字段 + `sni=`/`cert=` 行）。证书策略是**钉住 CA**（首版刻意不接公共根库：基准/互通场景下更可复现），握手在 `connect` 内**同步完成**（`complete_io`），失败即报错而不是留个半开的会话。
- **TLS 证据**：Go 节点现在**自己签 CA+叶子**（`IsCA=true` 的 CA 签 `IsCA=false` 的叶子，并把 CA DER 落盘供钉住）；`scripts/interop.sh` 两段全绿：帧层 TLS 互通（Trojan over TLS + 钉住证书），以及**整机** `curl → SOCKS5 → Trojan over TLS → Go 节点(relay) → origin`（入站中继现在能承载 TLS，见下）。
- ⚠️ **诚实边界 1**：证书**钉 CA**，不是系统根库校验（`Other(OtherError(CaUsedAsEndEntity))` 那个坑：rustls 要求签名用的 CA 与叶子分开，Go 侧因此改成双证书）。
- **入站中继已改为"两形态"**（原先的 TLS 死锁已解决）：`pipe()` 仍是快形态（每方向一线程、阻塞拷贝），但**只能给可拆分**的流用；TLS 是"一个对象同时持两个方向 + 一把锁"，一线程阻塞读会持锁让另一线程写不进去 → 死锁。故新增 `io_util::poll_pipe()`：**单线程交错驱动**，能搬的立刻搬，搬不动才 `poll()` 等；`Stream` 新增 `raw_fd()`/`wants_write()`，`TlsStream::wants_write()` 报"会话里还有没推出去的记录"，`Half` 结构保存"已读但还没被对端收下"的残留 —— 没有这个残留就只能无条件等 `POLLOUT`，而 socket 几乎总是可写 → 空转。`inbound::handle` 据此分流：可拆分走 `pipe`，否则走 `poll_pipe`；`poll_pipe` 在流没有 fd 时报 `Unsupported`（精确拒绝，而不是装成功）。两形态各自有测试（`poll_pipe_carries_both_directions_and_half_closes`、`poll_pipe_refuses_a_stream_without_a_descriptor`）。

## 6d. AEAD 引擎换成 ring + 三内核实测（有数、有差距定位）✅/⚠️
- **决策**：`cipher.rs` 的 `aes-128/256-gcm`、`chacha20-ietf-poly1305` 由 RustCrypto 换成 **`ring`**（`mod ring_aead`）。理由不是口味而是**口径**：作者引擎链的是 libsodium 的 armcrypto 路径，同 cipher 对比只有我方也走硬件指令才公平。RustCrypto 的 `aes` 确会走 aarch64 硬件后端、`polyval` 也有 armv8 分支，但实测就是慢（见下）。
- **实测（`cargo test --release bench_aead_throughput_against_ring -- --ignored --nocapture`，同一台机、同 16KiB 记录、同一 `Aead::seal_aad` 调用）**：
  | 引擎 | aes-256-gcm | chacha20 |
  |---|---|---|
  | 出货（ring） | **2051 MiB/s** | **561 MiB/s** |
  | RustCrypto（现降级为 oracle） | 843 MiB/s | 257 MiB/s |
  → AES **2.4×**、ChaCha **2.2×**。这个 bench 是"为什么换"的证据，也是以后复查的方法。
- **正确性门禁没放水**：RustCrypto 实现**保留为独立 oracle**（`#[cfg(test)]`），新增 `the_two_engines_interoperate` 对三个算法 × 9 种长度（含 0/1/15/16/17/255/4096/16383）× 4 个 nonce 做**双向交叉验证**（一方封、另一方开，且都拒绝翻位后的记录）。加上原有的 **Go 生成的 KAT** 与 `scripts/interop.sh` 的**两个 cipher × 三层**互通（改用 ring 后仍全绿），换引擎这件事有四重独立证据。
- **三内核实测（`SIZE_MB=64 RUNS=3`，SOCKS+SS-AEAD 口径，同一次运行内可比）**：
  | | 1 连接 | 16 连接 |
  |---|---|---|
  | ShadowCore | 450 MB/s · **5.92 CPU-s/GB** | 301 MB/s · 10.65 CPU-s/GB |
  | Xray | 482 MB/s · 7.68 | 491 MB/s · **10.10** |
  | sing-box | 417 MB/s · 10.72 | 384 MB/s · 11.53 |
  | direct（无客户端，天花板） | 1641 MB/s | — |
  → **单连接：吞吐与 Xray 同档（450 vs 482），CPU/GB 反而最低（比 Xray 少 ~23%）**；这正是换引擎的直接收益（换之前是 440 MB/s / 7.20 CPU-s/GB，Xray 6.08）。
- ⚠️ **诚实边界（也是下一步的方向）**：**16 连接时仍落后 Xray（301 vs 491）**，而 CPU/GB 已接近（10.65 vs 10.10）——说明剩下的差距**不在数据面、也不在 cipher，而在并发扩展**：当前是"每个连接两个线程（`pipe`）+ 每连接一个 accept 线程"，连接一多就全是线程与上下文切换成本。
- **已做过的一刀（并把权衡如实记下）**：让入站中继改用单线程 `poll_pipe`（默认），即**每连接 1 线程**而非 3；为此给 `SsStream` 补了 `raw_fd()`（帧是我们加的，fd 就是节点 socket）与 `wants_write()`（半条记录排队时 true）。三种形态实测（各自同一次运行内可比）：
  | 入站中继形态 | 1 连接 | 16 连接 |
  |---|---|---|
  | `pipe`（每方向一线程，3 线程/连接） | 450 MB/s · 5.92 CPU-s/GB | 301 MB/s · 10.65 CPU-s/GB |
  | `poll_pipe` 16KiB 缓冲 | 466 · 6.24 | 375 · 13.76 |
  | `poll_pipe` **32KiB 缓冲（出货）** | 449 · 6.40 | **378 · 12.09** |
  | Xray（同三次运行） | 465~488 · 7.68~8.16 | 446~491 · 10.00~10.44 |
  → **吞吐与扩展性赢了（16 连接 301→378，+25%），但 CPU/GB 在高并发下不如 `pipe`（12.09 vs 10.65）**：poll 每趟多一次 `poll` + 一次 would-block 读。仍选 poll 出货，因为它是**唯一能承载 TLS** 的形态，且吞吐/扩展是 KERNEL_PLAN §5 的口径。
- **compact 有了硬数字（bench 新增 peak RSS 列）**：`SIZE_MB=64 RUNS=3` 同一次运行里——
  | | 1 连接 | 16 连接 |
  |---|---|---|
  | ShadowCore | 478 MB/s · 6.08 CPU-s/GB · **2.7 MiB RSS** | 386 MB/s · 7.4 MiB RSS |
  | Xray | 471 · 8.96 · 27.8 MiB | 432 · 39.7 MiB |
  | sing-box | 389 · 10.56 · 41.6 MiB | 402 · 50.0 MiB |
  → **内存是压倒性优势：1 连接比 Xray 小 ~10×、比 sing-box 小 ~15×；16 连接仍小 5~7×**。这正是"compact"这条要求目前最硬的证据（无 GC + 每连接仅一个 32KiB 栈缓冲，见 §6a/§F4）。
  → 吞吐：**1 连接已是三家第一**；16 连接仍次于 Xray（386 vs 432）。CPU/GB 在 16 连接这一格三次运行读数波动大（10.65 / 12.09 / 17.12），**只能同运行内比较，且该格尚未定论**。
- ⚠️ **下一步（已定位）**：真正的解法不是"每连接一个 poll 线程"，而是**所有连接共用的事件循环**（一个线程轮询全部连接）——即作者"每组件串行队列"的做法，也是 KERNEL_PLAN §4.8 的"合并定时器"该用上的地方。当前 `poll_pipe` 仍是"一连接一循环"，所以线程数虽降仍随连接数增长。
  - ✅ **第一步已完成**（`4e32152`）：中继状态机抽成 `io_util::Relay`（`new`/`advance`/`poll_set`/`done`，非阻塞态回收放进 `Drop`），`poll_pipe` 变成"Relay + 循环"的薄包装。**纯重构、行为不变**（当时的数）：cargo 84 passed / 0 failed / 10 ignored，smoke·tun·interop 全 ALL PASS，release 零 warning。
  - ✅ **第二步已做，并给出了结论**（`8740402`）：worker pool 落成 `core/src/relay_pool.rs`——`RelayPool::{new,global,submit}`，每 worker 一对 UnixStream 做唤醒管道，投递 = 轮询选 worker + 压队列 + 写一字节；worker 只 advance `poll` 报就绪的 relay，**另加"被领养时先无条件走一趟"**（这不是优化：握手把请求留在客户端预读队列里，那个 fd 在客户端再次发言前永远不会可读，等事件就是死等）。
  - ❌ **结论：pool 不做默认路径。** 新增受控 A/B（`bench_relay_shapes`，同一进程内交替两臂、报告跨度）：**pool/poll_pipe = 0.81（1 连接）、0.71（16 连接）**，即慢 19% / 29%。亏在**每个 relay 每趟的固定成本**：多一次唤醒管道 read、取一次队列锁、以及每趟都要 poll（而 `poll_pipe` 用 `moved → continue` 直接跳过 poll）。单连接也慢 19% 恰恰说明这不是并发争用问题。故 `inbound::relay` 默认仍走 `poll_pipe`，pool 用 `SHADOWCORE_RELAY_POOL=1` 打开（开关存在就是为了下次能拿**出货二进制**重跑对比，而不是改代码）。
  - ⏭ **因此"16 连接落后"的收口点不在线程数**（至少不在这两个形态之差）：同一次 A/B 里，16 连接下 16 条 `poll_pipe` 线程比 4 个 pool worker 快 41%。下一步该查别处，候选见 §8。
- ⚠️ 数字受机器负载影响明显（同一配置两次跑，Xray 单连接出现过 482 与 669 两个值），**只可在同一次运行内横向比较**，不可跨运行比绝对值。

## 6e. 验收门对照（KERNEL_PLAN §6 的 G0–G4）— 逐条对证据

| 门 | 判定 | 证据 / 例外 |
|---|---|---|
| **G0** F1–F9 全绿 | ✅ 除一项 | `make test` = `lint` + `cargo test`（**全绿；具体条数随轮次变，看 `make test` 自己的输出，别引用写死的数**）+ smoke + tun + interop + `docs` 全 ALL PASS。F1 里写的"CI（fmt/clippy/test）"本轮补齐：`cargo fmt --check` 与 `cargo clippy --all-targets -- -D warnings` **均为 0**，而且已接进门禁（`make lint`，`test` 依赖它）。**例外**：**F9 的“三内核真 TUN 对比”未做**，而它缺的是 harness 而非能力：内核侧 `-config` + tun 段已能打开真 utun 并跑 Tunnel 循环，但 `scripts/bench.sh` 只实现了 **socks 口径**（它自己的头部就把 tun 口径标成 `not implemented`）。**而 F2 的真机读包已于 2026-09-21 在 root 下跑通**（`PASS - read 84 bytes (ipv4, proto 1)`，见 §6 末条）——之前那句“另有手跑脚本就位”是错的，已改掉。 |
| **G1** U1（SS 全 AEAD）与真实节点互通 | ✅ | `interop.sh` 的 `aes-256-gcm` / `chacha20-ietf-poly1305` 两段，对端是 Go 独立实现；帧层与整机层都断言到 body。 |
| **G2** U3（DNS/Fake-IP）可用 | ✅（含已列明未做项） | fake-IP 池 + DNS 编解码 + 五池策略 + **真 UDP/TCP/DoT/DoH(H1+H2)/DoQ 解析**（`dns`、`dot`、`doh`、`doh-h2`、`doq` 五段，各自有独立对端）+ TCP accept 侧反查 + 规则驱动的 fake-IP + **ECH 的握手半边**（`ech=` + `tls::connect_ech`，线上证据见 §8）。 |
| **G3** U4（规则）命中正确 | ✅（含已列明未做项） | 规则单测 + 三个端到端（直连/代理/拒绝命中；真地址仍能按名匹配；`no-resolve` 成对且带查询计数）+ **四源里的两源**（小集内存 / 大集 SQLite，阈值左右各一遍差分测试）+ 分组与测速 + **`RULE-SET`/`DOMAIN-SET` 文本加载（原地展开，4 条单测）**。**`dastrie` 已实现（读+写+5 条单测，`core/src/dastrie.rs`）**，其**源接入（`rule_trie=`）仍是下一步**；MMDB（不随内核发数据库）、`SCRIPT` 规则、UDP 侧规则仍未做。 |
| **G4** 三内核基准出数，且"高并发/低内存"不劣于 | **一半**：“低内存”达成✓（4~10×），“高并发”未达成✗ | **当前同轮配对口径（§8b-11/8b-13，轮转+配对+IQR）**：**1 连接打平**（我们/Xray = **0.993 ±0.076**，且**每字节 CPU 少 10%**：0.900 ±0.108）；**16 连接慢 13%**（0.870 ±0.068）且**每字节 CPU 多花 42%**（1.424 ±0.131）✓ 两者都已判定（§8b-17/§8b-19/§8b-21 三条读侧改动之后重跑同口径、同轮配对：吞吐 **0.969 ±0.116**、**每字节 CPU 1.030 ±0.136**，行内绝对值 **ShadowCore 3.39 对 Xray 3.40（差 0.3%）** —— 也就是说**每字节工作已经与 Xray 相同**（会话开始时是 1.424，多花 42%），吞吐两条都是 CANNOT TELL（带子触到 1.0）；同一轮里我们比 sing-box 快 15.3%（RESOLVED）且每字节 CPU 少 25.5%。三条改动本身在同运行内可判：§8b-17 **−5~13% CPU**、§8b-19 **+12.8%/−15.7%**、§8b-21 **+16.9%/−20.6%**（8 轮全胜）。**内存**：RSS **2.7~7.0 MiB** vs Xray 29~42 / sing-box 40~47 ✓✓；release 二进制 **7.46 MiB** vs 28.4 / 79.9 ✓。所以这一门是**“内存达成、高并发未达成”**：16 连接的差距是结构性的（每连接一线程 vs 共享 netpoller），而**共享 poll 集的 worker 池曾是**否决项（§8b-13：1 连接慢 19%、16 连接慢 29%），本轮把它的两处每趟固定成本打掉后已**打平**（`pool/pipe` 1.01 / 1.00），但它该服务的更高并发点还量不了（量具在 64 连接崩），详见 §8b-20。探因已做（计数器 + `sample`：并发下仍 80% 在等，忙的部分里 syscall 是 AEAD 的 2.5 倍）。两条实际得到验证的提速就在这条线上：**+15.9%（只读 poll 报过的方向）与 +6.9%（读进的缓冲直接写）**，详见 §8b-7/8b-10。**上传方向（§8b-15）比 Xray 快 25%（CPU/字节相同）**，但对 sing-box 慢 26%——所以“不劣于”是分引擎、分方向的。 |

一句话：**G0/G1/G2/G3 达成**（每个都附了已列明的未做项），**G4 现在是“内存与体积达成、高并发打平但未判定”**：1 连接与 Xray 打平（每字节 CPU 少 10%），16 连接吞吐 0.969、每字节 CPU 1.030（行内 3.39 对 3.40）—— 而在本会话的两条改动之前它是“**慢 13% / 每字节多花 42%**”；内存与体积在任何并发下都小 4~10× / 3.8×。这不是“待办清单”，而是可以在逐条追问下站住的现状声明。

## 7. 关键设计决策
- 语言：Rust（≈C 性能、更强移植性；FFI 复用作者同款 C 库）。
- 策略：**先把地基(F1-F9)做到最好，再上上层(U1-U8)**。
- fidelity 口径：架构/行为/线格式等价；**不逐行一致**、不复制私有常数。
- 基准必须走**真实数据路径**（TUN→lwIP→流→AEAD→出站）才有意义；当前 loopback 直连仅供参考。

## 8. 下一步（严格按 KERNEL_PLAN.md）
1. ~~**F1 收尾**~~：✅ `455f438`，`scripts/smoke.sh` ALL PASS。
2. **F2** TUN 抽象 ✅ `00aec74`，`scripts/tun.sh`；**真机读包 2026-09-21 已收**（`sudo -tun-selftest` → `PASS - read 84 bytes (ipv4, proto 1)`）。
3. ~~**F3** 用户态 TCP/IP（smoltcp）~~：✅ `0d451f5`，ICMP + 三次握手 + 双向数据。
4. ~~**F4** 零拷贝缓冲~~：✅ `59e90b0`，稳态零分配已测量。
5. ~~**F5** TCP 流 FSM~~：✅ `cfd38ad`，位掩码/tag/remain/延迟 ACK + 单流 256KiB 正确。
6. ~~**F6** 串行队列 + 合并定时器~~：✅ `faf0e29`，10k 任务单线程串行 + 10k kick 合并。
7. ~~**F7** 后端注册表 + cipher 统一派发~~：✅ `f702656`，28 类型全表 + method id 派发表。
8. ~~**F8** 配置/CLI（JSON）~~：✅ `5e5334e`，JSON 与 key=value 双格式 + `-gen-config` 往返。
9. **F9**（部分）：✅ 属性测试 + `make test`/`make bench`（裸栈 670~830 MiB/s）**+ 装配路径**（含 cipher，见 §6a 表）。
   剩余：① 上传方向 bench（才能给 seal 路径出数）；② 真 TUN 三内核对比（见下，需 root）。
   ❌ **待补**：三内核真 TUN 流量对比。需要：`sudo` 建 TUN 接口 + 装好 Xray/sing-box 二进制；
   脚本骨架可复用 `../scripts/bench.sh`（Go 原型是 loopback 口径），TUN 模式要新增
   "TUN→ShadowCore→出站" 与 "TUN→Xray/sing-box" 的同用例对比、3+ 次取中位。
10. 上层（U 层）：~~U1 SS 全 AEAD~~：✅ 见 §6b（两个 cipher 与 Go 独立实现三层互通；KAT 由 Go 生成）。
    数据面装配（§6a）已通：TUN→栈→F5→后端、且加密链路已验证。
    U2：Trojan 帧 + **TLS**（§6c）+ **VMess/VLESS 已完成并与独立实现互通**（`bac5846`）——注册表两行已可用；`scripts/interop.sh` 新增 vmess/vless 段，对端是 **Xray（只作 peer，内核不链接不导入）**，双向都断言到 body。三个**只有真互通才能发现**的协议细节见 §9（cmdKey 不是 uuid / 地址端口在前 / chunk 长度前缀计的是密封长度）。
    余下 U 层：~~VMess/VLESS~~ → ~~U3 DNS/Fake-IP~~ → **U4 规则（匹配半边已完成并接线，见下）** → U5 链式传输 → ~~U6 UDP~~ → U7 控制通道 → U8 Lua。
    **U2 余（本轮）：SOCKS5 出站后端** `src/backend/socks5.rs` —— 注册表里 `Socks5`/`SSocks5` 两行的 `build: None` 变成可用（这是 F7 "加一个后端只是加一行 + 一个文件" 的真正兑现）。
      - 协议是公开标准（RFC 1928 + RFC 1929），地址部分**复用** `socks::encode_addr`：SOCKS5 的 ATYP 就是 SS/Trojan 头里那一套，没有理由写两遍。
      - 为此给 `Server` 补了 **`user`** 字段。这不是发明：规范里引擎的 server 对象本来就有它（§3.5 注入 `settings={user,password,method}`、§6.5 TUIC 的 `uuid = uuid_parse(server.user)`），而 RFC 1929 的凭据是 user/password **一对**。键值格式新增 `user=`（与 `sni=`/`cert=` 同类，作用于刚落地的 `server=` 行），JSON 是 `"user"`。
      - 两条明确边界：`tls=true` **直接拒绝**（把"要 TLS 的节点"悄悄降级成明文，是换了一个安全承诺）；`SSocks5` 与 `Socks5` **共用一个实现**（规范只把两者列到同一个 `DLWSocksBackend`、没记差异），所以两者建同一个后端——这是**对规范的读法**，写在文件头而不是当事实。另外 `BIND`/`UDP ASSOCIATE` 不做（本内核里一个 flow 就是一条 TCP 连接，只有 CONNECT 这一道门）。
      - 验收：8 条单测（问候/凭据/CONNECT 三条**逐字节**、账号路径的完整交换、`rep != 0` **带码命名**、非 SOCKS5 版本拒绝、沉默节点**时间窗口**断言 ≥250ms 且 <3s）+ `interop.sh` 新增 `=== socks5 (peer: Xray) ===`（Xray 的 `socks` inbound **配了密码**，所以跳过 RFC 1929 的客户端会被拒而不是被放过；断言 origin 的 body 回来 = CONNECT 里的地址真的被拨了）+ 注册表接线由 `both_socks5_type_strings_build_it` 钉住（两个 type 字符串各自保留自己的名字）。
      - **被测到的是回包而不是回执**：回复里的 `BND.ADDR/BND.PORT` 必须读掉（长度随 ATYP 变），不读就等于把它当成 payload 的前几字节交给中继；`the_bound_address_in_the_reply_is_not_payload` 用一个 ATYP=3 的 13 字节绑定地址证明了这一点。
    **U5 传输抽象（本轮）：WebSocket obfs** `src/ws.rs` —— 规范把它记成 `obfs=ws`（flag `0x20`）并在 §2.8 给出了**层序**：`encrypt in place` 之后才 `websocketBinaryFrame`，读回去是先 `websocketParse` 再解密。所以它属于**密文外面、socket 里面**的那一层，本实现因此把 SS 的传输改成 `Box<dyn Stream>`（`SsStream.transport`），而不是把它套在 SS 上面——套错了就在线上多一层顺序差异。
      - `wss`（`0x20|0x80`）是同一个帧层下面垫一条 TLS（§3.2 的 `websocketChainWithBackend:usingTLS:`），所以构成顺序是 socket → TLS → 帧，TLS 也要钉 CA（没 `cert=` 直接拒）。协议本事是公开标准 RFC 6455：升级请求、`Sec-WebSocket-Accept` 校验、客户端**必须**掩码、二进制帧/续帧/控制帧。
      - `Server` 又多了三个字段：**`obfs` / `obfs_host` / `path`**（规范 server 字典里的 `obfs` / `obfsHost` / `path`，JSON 接受 `obfsHost` 别名），配置项 `obfs=` / `obfs_host=` / `path=` 作用于刚落地的 `server=` 行。关键字表里 `http`/`cdn`/`h1`/`httpupgrade`/`tls`/`ssl` 全部**拒绝并说明未实现**，`tls=` 单独出现也拒绝（否则一个“要 TLS”的配置会静默明文上线）。
      - 验收：14 条单元测试（base64 与 accept key 用 RFC 6455 §1.3 **自带向量**；帧头 125/16 位/64 位三种形态与掩码用 §5.7 的向量；升级请求逐行；正文/续帧/掩码/文本帧/保留位/未知 opcode 各自命名拒绝；ping 回 pong 且不进字节流；close 当 EOF；与 `obfs_of` 关键字表 7 条拒绝）。
      - 真机证据（对端 Xray）：`interop.sh` 新增 `=== shadowsocks over websocket（peer: Xray）===`——AES-GCM 记录装在 WS 帧里上去，Xray **自己校验 upgrade 与掩码**、解帧、解密、再拨 `CONNECT` 里的地址，body 回来才算过。**反向验证**：把 `path` 写成 `/nope`，Xray 回 `HTTP/1.1 404 Not Found`、客户端报 `the node did not switch protocols`——说明这一段真的对请求形状敏感，不是空跑。
    **U4 余（本轮）：四源里的两源** —— `Index`（小集内存）+ `Store`（大集 SQLite），由**规范自己的阈值** `hostCount <= 1023` 选源（§3.1）。
      - 查的就是规范那条查询：`select ordinal from host where host = ?1 [and kind = ?2] order by ordinal limit 1`，沿名字**逐级去首标签**走（`a.b.example` → `b.example` → `example`）。三点与规范不同、都写进代码：① **不存 `name` 列**（引擎的 `name=hash(fileName)` 是每文件分库，本内核的规则已合成一个有序列表，没有东西会按它过滤）；② **行里存 ordinal 并按它排序**（引擎的答案是它那一行 `value,type`，而这里的答案必须是那一行本身，且一个 host 可以有多条规则，顺序就是文件的语义）；③ **行里存 kind**（`1`=精确/`2`=后缀，就是 dastrie 的节点类型位）——不存就会把 `DOMAIN,other.test` 拿去回答 `host.other.test`，因为一张表把 map 的两个桶合成了一层（**这条是本轮被差分测试当场拓出来的 bug**）。
      - 验收：**阈值两侧的差分测试**（`both_sources_answer_what_the_scan_answers`：40 轮 × 300 随机规则 × 40 请求，一遍 map、一遍 table，每遍断言 `uses_store()` 与它声称的源一致——否则“跑到了另一个源”会被当成覆盖）；阈值边界（1023 → map 且无文件，1024 → table 且**文件真的存在**，最后一行也要答得出）；文件生命周期（clone 共享同一个库，最后一个持有者 Drop 后文件消失）；**走查步数**（`a.b.host1.example` = 4 步，与 1024 行无关；`localhost` = 1 步）；**store 坏掉时答案不变且失败被计数**（`drop table host` 后仍等于 `scan`，`errors > 0`）；两文件合并跨阈值且按写入序作答；**出货路径可达**（`main.rs` 的 `rules_wiring` 用两个 `rule_file=` 越过阈值，断言二进制自己会落库）。
      - **代价与口径（同一次 release 跑，`bench_rule_lookup` 的 domain-heavy 列，ns/次决策）**：1k 行 map **≈350**；10k 行 table **≈45,000（每决策约 2 次查询）**；100k 行 table **≈110,000（仍约 2 次）**；同样规模的线性扫描 10k **85,691** / 100k **824,469**。读法：表比扫描快 **1.9×（10k）/ 7.5×（100k）**，而集合长 10×、它的代价只长 **2.4×**——这就是“按标签数而不按集合大小”的证明；但**每查一次比 map 慢两个数量级**，所以 **1023 不是性能交叉点，它是引擎不再把集合放在堆里的那个大小**（原文 `hostCount <= 1023` 是分支条件，不是实测拐点）。启动代价也真：`parse+build` 10k 行 **30.6 ms**、100k 行 **211.9 ms**（map 路径 1k 行 0.9 ms）。
      - **体积代价诚实记录**：bundled SQLite 使 release 从 **2.76 → 4.50 MiB（+1.74 MiB / +63%）**。试过 `SQLITE_OMIT_*` 等 8 个编译开关，只到 **4.41 MiB（−2%）**，且要依赖构建环境变量（不可复现），所以没采用。bundled 而不是链系统 libsqlite3 的理由与 Cargo.toml 里写的一样：iOS 上 SQLite 是系统动态库（引擎代价≈0），而独立二进制的“和原作者一样 compact”不能让规则查询取决于宿主碰巧装了哪个 SQLite。
    **r7 收尾（本轮）：两份交接与代码的互相核对，做成门禁** —— `scripts/check_docs.py` + `make docs`（已接进 `make test`）。
      - 为什么是脚本而不是“再读一遍”：交接文档的失效是**静默的**——一份过期的文件表读起来和最新的一模一样。四个检查都尽量**双向**：① 盘上每个模块（`src/**/*.rs`、`scripts/*`）必须在某份交接里被点名；② 交接里写的每条路径必须存在（花括号列表要先展开，例如 `src/{a.rs,b.rs}`；路径允许相对 crate 或相对 ShadowCore/，因为文档两种都写）；③ `interop.sh` 的每个 `=== 段 ===` 必须被文档列出；④ 解析器接受的每个配置名（key=value 的 key + `Config`/`TunConfig`/`Server` 的 JSON 名与 serde 别名）必须被文档提到。
      - **反向验证（不是空跑）**：造一个没人记录的模块（例如 `src/zz_probe.rs`）→ 红（"no handover names it"）；往文档里加一句提到一个不存在的路径（例如 `src/nowhere.rs`）→ 红（"which is not here"）；删掉 / 改回 → 绿。
      - **它一上来就拓出 5 处真漂移**（都是之前几轮里漂掉的，人不看就不存在）：`scripts/check_docs.py` 与 `scripts/kat/vectors.tsv` 两份文档都没提；`control_plain` / `prefix` / `tun_unit` 三个解析器接受的配置名从来没被写过。另修了手工核出的几处：本文件 §2 的 `core/` 清单**还停在 F1 时代**（只列 10 个文件、写着“F1 骨架（进行中）”）；Windows §3 少了 9 个模块（`socks.rs`、`backend/socks5.rs`、`ws.rs`、`rules.rs`、`group.rs`、`h2.rs`、`usage.rs`、`control.rs`、`lua.rs`）；Windows §4 的“四条等价命令”实际是六条（少了 lint 两半与 docs）且计数停在 201/17；两份文档共 4 处测试计数停在 84/201（现 288/25）；Windows §0b 的 5+2 个 Windows 阻塞点**数目仍对但行号又漂了**（`Tunnel::raw_fd` 370→613、`main.rs` 的 `wait(10)` 238→290）→ 已改成**以符号名为判据**、行号只作定位。
      - 留档口径：门禁现在是 `make test` = `lint` + `check` + `smoke` + `tun` + `interop`（11 段）+ `docs`；每次收尾把整套输出落到 `core/target/make-test.log`（`target/` 不入库，所以**入库的留档就是本节这一行与 §6 那行**，要复现就跑同一条命令）。
   **U3 余（本轮）：DoQ（RFC 9250）+ ECH 的边界结论** —— 最后一个可动的具名项。
     - **DoQ 已通，且出货可达**：`src/quic.rs`（quinn 作为 QUIC 栈）+ `Transport::Doq` + `push_doq`/`intercept_doq` + `tun_dns_transport=doq`（与 DoT/DoH 一样必须有 `tun_dns_sni` 与 `tun_dns_cert`，缺一拒绝启动）。**先读标准才写**：ALPN 是 `doq`（§4.1.1）、**每个查询一条客户端发起的双向流**（§4.2）、消息一律 **2 字节长度前缀**（与 TCP 同构，所以“一条流的内容 = 一条只跑一个查询的 TCP 连接”）、客户端写完发 **FIN**、**Message ID 必须为 0**（§4.2.1，比 DoH 的“建议”更硬）。
     - **两条具名边界**：① **不复用连接**（每查询一条 QUIC 连接，RFC §5.5.1 期待的是保持连接、加流）——正确但每次多一个握手，位置留给缓存（DoH 那条有 `Kept`，这里没有）；② **不用 0-RTT**（§4.5 写的是 MAY）。
       ⛔ **第①条已在本轮改成引擎/§5.5.1 的形状**：`Doq` 保留一条连接（`kept`）+ `handshakes` 计数，`Resolver.doq` 按上游缓存（DoH 的 `Kept` 同一个写法），每查询只加一条流；一条查询失败就丢掉该连接，下次重拨。证据分两半：单测里 quinn 的**服务端**收两条流、客户端断言 `handshakes() == 1`；互通段里 **quic-go 节点自己的日志**是 `connection 1 opened (alpn doq)` + `stream 1` + `stream 2`，脚本还把“连接数只许是 1”写成断言（每查询一拨的客户端会过测试、栽在这一条）。副作用：那条端到端测试从 **30s 降到 0.5s**（原来在等 QUIC 的 idle 计时器）。
     - **验收**：7 条单测。分帧/取帧/错误码/ALPN 用 RFC 自己的形状钉死；**端到端**跑在 **quinn 的服务端**（第三方 QUIC 实现）上：它自己验 ALPN、收**两条流**、解 2 字节前缀、回分帧答案；另加“**钉的不是这张证书就拒**”与“沉默解析器在允许时间内放弃”。接线本身也是证据：第一版忘了给服务端配 ALPN，握手直接死到 `peer doesn't support any known protocol`—— 说明这个 token 真的是判据。
     - **外部对端（本轮补上）**：`interop.sh` 新增 `=== doq ===`，节点是 **quic-go**（Go 侧新依赖）的 QUIC 服务端，用与 `dns` 段同一个 `dnsAnswer` 作答；断言“两个名字、**一条连接**”，并对端日志里 `connection 1 opened (alpn doq)` / `stream 1` / `stream 2` 可直接看到。读就绪不能靠 `wait_port`（QUIC 是 UDP），所以脚本等节点自己打印的 `doq listening` 行。
     - **代价**：release **4.50 → 5.43 MiB（+0.93 MiB）**，依赖是 `quinn 0.11`（`rustls-ring`，不拖 aws-lc）+ `tokio`（只开 `rt`/`net`/`time`）；代价是核里多了一个异步 runtime，但它被约束在一处（一个 endpoint、每连接 `block_on` 跑完），与 DoT/DoH 那条“开 socket 然后阻塞等”是同一类等待。Go 侧多了一个 `quic-go` 依赖（只归 interop 节点用）。
     - **ECH 的结论（不是“没做”，是“不可达且有证据”）**：ECH 的握手半边需要 HPKE，而 **rustls 里 `Hpke` 只有 `crypto/aws_lc_rs/` 实现了**（`grep -rn "Hpke for" rustls-0.23.45/src/crypto/` 只在 aws_lc_rs 命中；ring provider 下没有 `hpke.rs`）。所以 `EchConfig::new(bytes, &[])` 拿不到任何可用套件，要上 ECH 就得**把整个 TLS provider 换成 aws-lc-rs**——那会推翻 §6d 里同口径测出并记录的 ring 选择。DNS 半边（从 HTTPS/SVCB 记录里取出 ECHConfigList）已完成（`resolve_ech`）。
     - ✅ **ECH 握手半边（本轮做完，代价已实测）**：rustls 里 `Hpke` **只有 `aws_lc_rs` provider 实现**，所以做法是 **两个 provider 都在构建里、按配置选**：`tls::ring_provider()` 把 **ring 装成进程默认**（普通握手逐字节同源，§6d 的结论不受影响），只有带 ECH 的节点走 `builder_with_provider(aws_lc_rs)` + `with_ech(EchMode::Enable(..))`。接入：`Server.ech`（base64，如 DNS 记录携带）+ `ech=` 配置项 + Trojan TLS 路径用 `tls::connect_ech`；**构建时就解析并校验**（非法 base64 / 非 ECHConfigList / 写了 `ech=` 却没有 `tls=` 都拒绝启动，而不是静默降级成普通握手）。
     - **线上证据（不是“调用了 API”）**：`an_ech_config_list_from_a_record_parses` 用 DNS 记录那道 base64 喂 rustls 的解析器（配 `ALL_SUPPORTED_SUITES`）而且要真过；`ech_reaches_the_client_hello_and_hides_the_node_name_behind_the_public_name` 把一个**自建 ECHConfigList**（`public_name=front.example`）拨给一个只负责记录的本地 witness，然后**从 ClientHello 字节里**断言：① 扩展 `0xfe0d` 在；② **外层 SNI = `front.example`**（配置里的 public_name，即中间盒子看到的名字），而对照组（不带 ECH）两者都没有、SNI 是节点名。
     - **代价（实测，已写入 Cargo.toml 的理由）**：release **5.43 → 7.46 MiB（+2.03 MiB）**（aws-lc-rs 是 BoringSSL 分支）。它是本核第二个密码库——**但只在 ECH 路径**：数据面 AEAD 与所有普通握手仍走 ring。另：两个 feature 同时开会让 rustls 的 `ClientConfig::builder()` **直接 panic**（“exactly one of the 'aws-lc-rs' and 'ring' features”），所以 `ring_provider()` 那句安装是必须的，已写进 §9。
    **U3 进度（`f7955e2` → `30d45c0`）**：
      - ✅ ① fake-IP 池 `src/fakeip.rs`：默认 `198.18.0.0/15`（RFC 2544 保留段，不与真实互联网冲突）、`base+{1,2,3,4}` 四个派生地址**保留不可分配**、命中判定 `(mask & addr) == base`、可分配池从 **base+5** 起、域名↔伪地址双向映射 + TTL + 机会式回收、`::ffff:0:%x:%x` 格式化、IPv6 伪地址前缀 = ASCII `"Shadowrocket"` + `0xF0`。
      - ✅ ② DNS 线格式编解码 `src/dns.rs`：作者自研的 12B 头（随机 id、flags 只置 `0x0100`、QDCOUNT=1）、QNAME/QTYPE、压缩指针（带环路保护 → 拒绝而不是空转）、以及 `dummyIpRecordForName:type:` 等价的自答记录。
      - ✅ ③ 策略层 `src/dns_tunnel.rs`：五个上游池的引擎顺序、真实 UDP 交换（先 connect 再收，只接受本查询的 id）、按**最短 TTL** 的缓存、伪造应答 + 反查（`name_for`）。
      - ✅ ④ 互通段：`interop.sh` 的 `=== dns ===` 用 Go 节点的**手写 DNS 应答**做真 UDP 解析，且节点日志只有**一条**应答 → 证明第二次询问来自缓存。
      - ✅ **【已被后续工作取代，仅留作历史】** 这里当时记的 “U3 尚未做：DoT/DoH/DoQ、ECH” 在后来已全部落地：`make test` 的 `interop` 里有 `dns`/`dot`/`doh`/`doh-h2`/`doq` 五段各自独立对端，ECH 的客户端半边也已接（见 G2 行与 §8）。保留这一行是为了让“当时认为缺什么”可追溯，**不要当成现状**。
    **U6 进度（`173b27d` + `503ca072`）**：
      - ✅ 会话表 `src/udp.rs`：键 = `host:port:sport`（与作者的 `relayKeyWithHost:port:sport:` 一致：**含客户端源端口，不含客户端地址**，因为隧道后面只有一个客户端）+ 空闲超时回收；`rejectCache`（带 TTL 的记忆，避免客户端重试时每包重复匹配规则）；端口白名单（`allowPorts` 那一半，规则管理器那半属 U4）。
      - ✅ **伪造 STUN 应答**：`proto == 0x2112A442` 且 `type == 7168` → 回一个 Binding Success，mapped address 给**伪地址**（XOR 后上线），让探测者拿不到真实地址——这是作者防 NAT 探测的做法。
      - ✅ 每流一个 **connected + 非阻塞** 的 UDP socket `src/udp_relay.rs`：connected 让内核替我们丢掉其他来源的数据报（UDP 没有握手，这是它唯一能白拿的过滤）；非阻塞 + 暴露 `raw_fd` 让**同一个 poll 循环**既能驱动 UDP 也能驱动 TCP；由会话表按空闲超时关闭（UDP 没有 FIN，没人会替我们关）。
      - ✅ **IPv4/UDP 报文编解码** `src/udp_packet.rs`：解析（含 **IHL>5 的选项头**、头部校验和验证）与**回包构造**；两个校验和都钉在用 Python 算出的向量上（本地永不会发现写错的校验和——包发得出去，但一路上每个接收方都默默丢掉）。**分片被明确拒绝**（枚举变体命名，而不是把第一片当整包转发）。
      - ✅ **入口决策** `udp::decide`：按 `handlePacket:` 的**顺序**——STUN 先于一切 → 端口过滤先于目的查询 → 拒绝缓存先于二次查询 → 引擎自己的地址（DNS/网关/黑洞）先于池里的名字 → 真实地址直连 / 伪地址还原成名字。纯函数，顺序由测试钉住。
      - ✅ **认领钩子** `net::Claim` + `TunLink`：钩子在包交 smoltcp **之前**看到它，被认领的包永不到栈，钩子自答的包从同一设备发出；被 **拒绝** 的包仍归栈（测试用一个 ICMP echo 证明：只认领 UDP:53 的钩子不会吞掉其他协议）。`Net::flush_claim()` 让 poll 循环把"上游回复到达时"才产生的包也能发出去（回复不是随着收包一起来的）。
      - ✅ **执行层** `src/udp_entry.rs`：一次收包 → 自答（fake-IP 池）/ 开流（名字先解析，或直接地址）/ 拒绝（原因保留）。**回复形态与 flow key 分开存**：key 是引擎的（host + 目的端口 + 客户端源端口），而回复最需要的客户端**地址**恰恰不在里面。
      - ✅ **已接进 Tunnel**（`351796bc`）：`Tunnel::poll` 每趟 `entry.service()` + `net.flush_claim()`，pool/filter/resolver 由 `Tunnel::new`/`intercept_udp` 传入；端到端测试 `a_dns_query_is_answered_without_the_stack_seeing_it` 钉住"DNS 查询被自答、栈看不到这个包"。
      - ✅ **🌟 TCP 侧也做 fake-IP 反查**（本轮）：accept 时先按引擎顺序处理保留地址（黑洞→拒绝：作者就是 `rejectTCPPacket4:`；控制通道→拒绝（U7 未做）；DNS 地址→拒绝，因为 DoT 未做），否则 `domain_of(dst, entry.now())` 得域名 → 出站 target 用 **`name:port`**——即作者的 `isFakeIp(dst)` → `DLWDNSContext.domainOfAddress:` → `isDomain=1`（PORT_SPEC §2.6 第 314/349 行）。这是 fake-IP 模式的意义所在：由出口节点去解析，答案与名字保持一致，本地不再泄漏 DNS。
        - 验收：`a_connection_to_a_fake_address_is_dialled_by_name`（用一个记录 target 的 backend 钉住"出站拿到的是**域名**而不是伪地址"，并且请求真的穿回到 origin；**删掉反查该测试即失败**，已反向验证）；`a_connection_to_the_black_hole_is_refused_without_dialling`（保留地址不拨号、原因保留在 `Tunnel::refusals()`）。
        - 口径：域名型 target 本来就已被各后端支持（SS 的 ATYP=3 域名字段就是 interop 在用的那条路），`direct` 则靠 `TcpStream::connect` 自己解析——所以这里不需要新的传输层能力。
      - ✅ **🌟 出货二进制真的会装它**（本轮修的一个接线缺口）：`intercept_udp` 此前**除 tunnel 自己的测试外没有任何调用者**——U3/U6 整条 fake-IP 数据面只在测试里可达，而每个门禁都是绿的。（教训：**门禁绿 ≠ 功能可达**；要专门查"这个入口有没有 caller"。）现在 `-config` 的 tun 段可写 `tun_dns=<host:port>`（JSON 用 `"dns":"1.1.1.1:53"`），启动时 `install_dns()` 装上并打印 `dns hijack on: upstream …, fake-IP 198.18.0.0/15`；不开就打印 `off` + 怎么开，而不是静默。
        - 验收（免 root）：`main.rs` 的 `dns_wiring::the_hijack_is_installed_only_when_a_resolver_is_configured`——内存设备对上建 Tunnel，断言装了/没装 UDP entry，并断言那行字。
      - ✅ **🌟 DNS 传输：UDP + TCP，外加截断重试**（本轮）：`dns_tunnel::Transport{Udp,Tcp}` + `Upstreams::push_over`，**传输跟着服务器走池序**（不会被悄悄改回 UDP，有测试钉住）。**截断应答现在按 RFC 1035 §4.2.2 / 引擎的 `fallbackTransportForQuery:` 用同一个服务器的 TCP 再问一次**——以前这里直接报"TCP 重试未实现"，后果是大应答（恰恰是重要的那些）拿不到答案；而 TCP 上再截断才算错（没有下一层可退）。
        - 验收：`a_truncated_answer_is_asked_for_again_over_tcp`（UDP 回 TC=1、同端口 TCP 回全量，断言拿到**完整**应答）；`a_tcp_upstream_is_asked_over_tcp`（stub 只绑 TCP，走 UDP 就不可能成功）；`interop.sh` 的 dns 段现在**故意用一个过滤器同时跑 UDP 与 TCP 两个测试**（Go 节点本来就同端口同时提供 UDP/TCP），并断言日志里是 `2 passed`——过滤器少命中一个也会红。
        - 出货可达：`tun_dns_transport=udp|tcp`（JSON `"dns_transport"`，默认 udp），`Tunnel::intercept_udp_over` 接上，启动行会打印 `over Udp/Tcp`。
      - ✅ **🌟 DNS over TLS（DoT，`DLWDotSocket`，本轮）**：`Transport::Tls` + 每个上游带上 **SNI 与要钉的 CA**（`Upstream {at, transport, sni, ca}`，`Upstreams::push_dot`）——因为一个 TLS 解析器是由**它证书上的名字**识别的，而本项目在哪都钉 CA 而不是读公共信任库，两样都必须来自配置。分帧与 TCP **共用**同一个 `framed()`（两字节长度），所以两种传输只有握手不同。
        - 验收（真线）：`interop.sh` 新增 `=== dot ===` 段——节点自己签一份证书、把 DER 写出来供钉住，Rust 侧用 `push_dot` 在内里跑一次解析。节点日志一条应答 + `1 passed`（该段独立断言计数，不搭 UDP/TCP 段的“2 passed”便车）。
        - 出货可达：`tun_dns_transport=dot` + **`tun_dns_sni`** + **`tun_dns_cert`**（缺失或只写一半就**拒绝启动**并说明缺哪个，而不是把查询明文发出去）；`Tunnel::intercept_dot`。单元测试还钉住了“没 SNI 没 CA 就在开 socket 之前就报错”。
      - ⏭ **U3 仍未做（这一条经复核只省一件事）**：SVCB/HTTPS 记录里除 ECH 以外的参数仍按 `RData::Other` 原样保留（没有解析 service-mode/port/ipv4hint 等）；DoH/DoQ/ECH 本体已做（见上一行与 G2）。
      - ✅ **🌟 VLESS-Enc 已实现（本轮，U2 的最后一块）**：§6.2 那句“x25519 + HKDF”经 IDA 确证是**错的**（`analysis/FORMATS_RECOVERED.md` §7）：真构造是 `mlkem768x25519plus.<native|xorpub|random>.<1rtt|0rtt>[.<padding>].<key>...`，KEX = X25519 + **ML-KEM-768**，KDF = **BLAKE3 的 derive-key 模式**，AEAD = AES-256-GCM / ChaCha20-Poly1305，nonce **先增后用**，数据帧 = `17 03 03 <u16 BE>` 且**头自身即 AAD**（线长 = 明文 + 21），uuid 与 enc 解耦。落在 `core/src/backend/vless_enc.rs`，配置键 `encryption=`（JSON 名 `encryption`），在 `Vless::dial` 里**先跑加密握手再写 VLESS 头**。
        - 手写了两段 BLAKE3：`derive_key` 的 context 是**裸字节**（iv、1216 字节公钥、整条记录），而 Rust 的 `blake3` crate 的 derive-key 入口只收 `&str`、也没有裸字节变体 —— 所以压缩函数/分块/树都在模块里，用**两套反向证据**钉住：crate 的 `derive_key` 对文本 context、**Go 侧 `lukechampine.com/blake3`（即 Xray 用的那个）对裸 context 的四组 KAT**、以及 `hash_at_once(input, IV, 0) == blake3::hash(input)` 对 0/1/63/64/65/1024/1025/3072/20000 字节（把分块与树对到 crate 上）。
        - 另九条验收：AES-256-CTR 对 **NIST SP 800-38A F.5.5**、记录 = 明文 + 21 且改一个头字节就打不开、nonce 先增后用、三种模式与两种 rtt 的解析与拒绝、padding 计划的默认值、以及**用测试自己持私钥的 X25519 NFS 密钥把客户端 hello 逐记录开出来**（48 字节头部 + 1250 字节交换 + 40 字节 padding，且首 1184 字节真是 ML-KEM-768 公钥）。
        - ✅ **与真实 Xray 互通（已验）**：`interop.sh` 新增 `=== vless encryption (peer: Xray) ===` 段，密钥对由 `scripts/enc-keypair.go` 现场生成，测试**故意拨两次**（完整握手 → 票据复用），一次通过；origin 日志两条 `GET / HTTP/1.0 200`。这条测试当场拓回三个真 bug：读侧的 peer AEAD 没交接、**写侧用了对端的 ctx**（两个方向本来就不是同一个 AEAD）、以及**票据句柄是明文的前 16 字节而非密文**（引用是原地解密后再取）。
        - ⚠️ 仍未做：引用实现里“0-RTT 票据被拒则在底层重拨”那条（本层在 dial 之下，改成清缓存 + 报错）。
      - ✅ **中继形态的 UDP / UoT 已接进数据面（本轮）**：不再是“仍未做”。`core/src/uot.rs` 是帧层（v1/v2 的写与读 + `Writer` 首帧状态机），`udp_relay.rs` 的 `Carrier::{Socket,Uot}` 把“一条流载若干数据报”做成载体（写队列 + 收侧切帧 + 多数据报排队），`udp_entry.rs` 的 `UdpPolicy::Proxy` → `send_proxied` 负责开流（`backend.dial("sp[.v2].udp-over-tcp.arpa:0")`，端口 0 由帧里的地址说话）与续帧，`uot=` 选 v1/v2（两种帧法不兼容，`off` 就是不走）。验收：整条回路测试（帧出、回帧→客户端数据报）+ 两条拒绝路径（无节点 / 有节点但 uot=off）。**仍未做**：XUDP（给 VMess/VLESS 用，与 Xray `common/xudp` 逐字节一致，等 VLESS-Enc 落地再接）。
    **U4 进度（本轮）**：规则引擎的**匹配半边** `src/rules.rs`（§3.1 + §6.17），并已**接进 accept 路径**（M4 的验收口径：按规则直连/代理/拒绝命中）。
      - ✅ 行语法按规范：`TYPE,ARG[,policy][,no-resolve][,extended-matching]`，policy = `DIRECT`/`PROXY`/`REJECT` 或**分组名**（`Policy::Named` 保留原名，不折叠成 PROXY——不把"我不知道的组"伪装成"走代理"）；别名按规范给的来（`IP-CIDR6`=`IP6-CIDR`、`DEST-IP`=`DST-IP`、`DEST-PORT`=`DST-PORT`、`HOST-SUFFIX`/`HOST-KEYWORD`）；`PROTOCOL` 与 `NETWORK` 是同一件事（TCP/UDP）。
      - ✅ 匹配语义：**第一条命中即答案**（顺序就是语义）；`DOMAIN-SUFFIX` **按标签边界**匹配（`example.com` 命中 `a.example.com`、**不**命中 `notexample.com`——裸 `ends_with` 正好会错在这里）；`DOMAIN-WILDCARD` 的 glob 覆盖整名（规范只记了关键字没记语义，所以把读法写进注释/文档/测试，而不是留给人猜）；CIDR 双栈（缺 `/len` 按 /32 或 /128）。
      - ✅ 四源索引**当时刻意未做**：§3.1 里那两源需要本项目不携带的产物（预编译 dastrie、MMDB）——**其中 dastrie 的格式已被还原**（`analysis/FORMATS_RECOVERED.md`：`rule.trie` 容器/unit/走查/TBLU/元数据键），所以它现在是**待实现**而不是“不能做”；MMDB 仍需数据库产物。这句“用内存表实现同一语义”仍是可检查的那一半（差分测试就是它）。
      - ✅ **规范记了但没定义的东西一律"记录 + 上报"，不猜**：`GEOIP`/`IP-ASN`（要 MMDB）、`USER-AGENT`/`URL-REGEX`（要 HTTP 层）、`SCRIPT`（未实现）；`extended-matching`（规范只说是个标志、没说改什么 → 保留在规则上但**不应用**）；另加两个"值写不出来"的情况（端口区间、非 TCP/UDP 的协议名）。`Rules::unsupported()` 给出行+原因，CLI 启动时逐条打印。**这是刻意的**：一个永不匹配的规则与一个"没命中"的规则长得一模一样，静默就等于撒谎。
      - ✅ **`RULE-SET` / `DOMAIN-SET` 已实现（本轮）**：不再是"未记录" —— `Rules::expand_sets` 按还原出来的引擎读法把 set 文件**原地展开**（`payload:` 段落、`/`→`IP-CIDR`、`+.`→`DOMAIN-SUFFIX`、其余→`DOMAIN`；`DOMAIN-SET` 的前导 `.` 即 `DOMAIN-SUFFIX`），**顺序就是语义**所以插在原位置、set 行自带的 policy 附给每条；文件读不到就报出**行号 + 路径**并停启动。4 条单测覆盖两种转换、顺序与错误。
      - ✅ 出货可达：tun 段 `rule=<行>`（可重复、按序；JSON `"rules":[...]`），启动打印 `rules: N loaded` 与不能执行的行；**行本身写错则拒绝启动**（不让设备"无规则地"跑起来）。
      - 验收：`rules.rs` 12 个单测（顺序/标签边界/通配/双栈/端口与网络/组名不折叠/不支持上报/坏行报行号）+ `tunnel::tests::rules_decide_direct_proxy_and_reject_before_anything_is_dialled`——**一个 IP 规则把流直连出去**（记录型 backend 发现自己完全没被用）、**一个域名规则走代理**（记录到的 target 是**域名**而不是伪地址）、**一个规则拒绝**（不拨号、原因里带规则行）。
        - 那个测试里"重试到确实是规则拒的"是刻意的：smoltcp 没有 backlog，listener 换绑期间的连接会被**栈**先拒掉（模块注释早就记了这条）；第一版测试就因此偶发失败——断言运气等于没断言。
      - ✅ **🌟 `no-resolve` 的语义（本轮）**：规范把这个标志定义为"**不触发 DNS**"（§6.17），而定义本身就是它不在时的含义——**不带它，地址规则就会去查一次名字**。所以现在：名字先跑一道规则；没命中且规则里存在**不带 `no-resolve` 的地址规则**时，用**同一个 resolver** 查一次地址再跑第二道（`Rules::needs_resolve()` 决定要不要查，`Tunnel::resolve_for_rules` 执行并记住地址）。
        - 验收是**成对**的，且带上游查询计数：`an_address_rule_that_may_resolve_matches_a_name_by_its_address`（同一份名字、`IP-CIDR,203.0.113.0/24,REJECT` → stub 被问过、拒绝原因里就是那行规则、代理一次都没拨）；`an_address_rule_that_says_no_resolve_does_not_look_the_name_up`（加 `,no-resolve` → **stub 计数为 0**、流量按默认路由以**域名**出站）。一个标志改两个结果，靠计数断言，而不是靠推断。
      - ✅ **ECH 的 DNS 半边（本轮）**：规范点了三处 —— `resolveECH:` / `lookupECH:` / `ipv6Probe`（§2.6 第 353 行）、`+[DLWDNSHTTPSRecord responseWithRData:length:]`（第 879 行）、节点字段 `ech` / `rawECH` / `serverECH` 与能力谓词 `ECH` / `RemoteECH`（第 910 / 915 行）。本轮做的是**"把配置从 DNS 里取出来"**这一步：`dns` 按 RFC 9460 §2.2 把 HTTPS/SVCB 读成结构（优先级、**未压缩**的 target、`key/length/value` 参数），`Https::ech()` 交出 `ech`（key 5）的原始字节（正是 rustls 的 `EchConfig::new` 要的那种），`Https::alpn()` 交出 ALPN 列表，**其余参数原样保留**（不认识的留着，而不是丢掉；“记录就是证据”的同一个道理）；`Resolver::resolve_ech(name, now)` 就是 `resolveECH:`，走同一套上游池/缓存/截断重试，`None` 同时覆盖"这名字没发布"与"问不到"——没配置就连，那是常规路径。读不动的记录**退回原始字节**，不让整条应答失败。
        - 验收：`dns::tests::an_https_record_carries_its_ech_config_out`（钉死 RFC 布局的字节 → 解出 `ech` 与 `alpn`）+ `an_https_record_that_cannot_be_walked_is_kept_as_it_arrived`（截断参数 / 压缩 target / 跑出边界 → 全退回 `Other`，整条应答仍能解）+ `dns_tunnel::tests::the_ech_config_comes_from_the_names_https_record`（真 UDP stub：第一次问到、TTL 内走缓存、超 TTL 不许再用）+ **Go 节点手写记录的独立互证**：`make interop` 新增 `PASS: the HTTPS record's ECH config and ALPN crossed intact`，两边的 16 字节 ECHConfigList 是**各自手写**且逐字节相等的。
      - ✅ **DoH 接到 HTTP/2 上（本轮）**：上一轮把帧与 HPACK 做出来了却没接线，因为它**必须配长连接**才有意义 —— RFC 8484 §5.2 的论据是并行与头压缩，一次查询开一次连接反而比 HTTP/1.1 多一个 RTT。所以本轮：`Resolver` 每条上游保留一条 `h2::Conn`（`doh: HashMap<SocketAddr, Kept>`，连带把 sni/ca 也存进去，换了信任决定就换连接），`ask` 与 `forward` 两条路都走它；空闲被对端关掉的连接失败后**只重试一次**（换成新连接），而不是当成问题失败。握手带 **ALPN `h2`**，服务器不支持则**退回 HTTP/1.1**（同一套 `exchange_doh`），这正是 §5.2 说的“更早版本也能承载语义要求”。
        - **验收（两张都是对端给的）**：Go 标准库本身就是独立的 HTTP/2 实现，所以给节点加了一个 `-h2` 模式（`net/http` + `NextProtos=["h2"]`，并按 RFC 8484 校验方法/路径/两个媒体类型/`:authority`/DNS ID 为 0）：
          - `=== doh-h2 ===`：三条不同名字的查询 → 节点侧日志证明**三条请求来自同一个客户端地址**且 `proto HTTP/2.0`（比“数连接”强：探活连接会自己占一条），`interop.sh` 断言 3 条请求 + 1 个地址 ✓（另断言 `doh_connections()==1`）。
          - 回退：拿那个**不声明任何协议的 DoT/DoH 单端口节点**当对端 → 同一套代码退成 HTTP/1.1 并把名字解出来 ✓。
        - 坑（已写进 §9）：第一版的回退**从未发生** —— 因为 **rustls 不把 ALPN 协商成功当作握手成功的条件**（服务器不回 ALPN 时握手照样通过），于是我把 h2 前言发给了一个 HTTP/1.1 服务器，对端的反应是 `refused a request line "PRI * HTTP/2.0"`。修法是**把 `alpn_protocol()` 读回来校验**（`TlsStream::alpn()` 就是为此加的）。
      - ✅ **dial 的超时（本轮）**：“黑洞节点”那个坑真正解决了 —— 而且**不是我发明的**：规范 §2.9 记的就是 `connectToHost:onPort:withTimeout:error:` ✓（带着一个超时）。`Backend::dial(target, timeout)` 现在收一个超时，各实现把它用在“连接 + 握手”上：`connect_within` 走 `TcpStream::connect_timeout`，**TLS 封装（trojan / vmess / vless）在握手前把 read/write 超时都设上**（`complete_io` 会读，所以读超时才是真正卡住它的东西），SS 设写超时。
        - **值是谁的**：引擎传什么没记录 ✗ → 隧道用 10s（可 `set_dial_timeout` 改，注释里写明来源），而**组成员探测用组自己的 `timeout`** ✓✓（这个规范记了 ✓）。`inbound`（监听式代理）没有可传的来源，用同一个默认值并注明。
        - **证据必需带时间窗口**：一张沉默的节点（接受连接、一个字不说）配上真钉的 CA，测出组内该成员**不可达** —— 但是**仅仅断言“不可达”不算证据**：一个瞬间失败的 dial 也会给出同样的结论。所以断言同时要求 **> 700ms（真等完了 1s 的配额）且 < 6s（不是 OS 的耐心）** ✓✓。这个测试需要一份可钉的 DER（interop 为它自己的节点生成的），因此放在 `=== dot ===` 段里跑：`make interop` 新增 `PASS: a node that says nothing is given up on within the group's timeout` ✓。
        - ⏳ **仍未做**：超时只约束“连接 + 握手”，**不约束域名解析**（系统解析器的阻塞依旧，引擎的 dial 也是这个形状，注释里写明了）；另：给 `Backend::dial` 加超时是接口改动，所以所有 9 个 `dial` 实现与 7 个调用点都改了（含测试替身）。
      - ✅ **U4 的策略分组：接线完成（上一轮）**：上一轮做了模型，这一轮把它接上——
        - **配置面**（两种形态都支持；节点命名与组定义是本实现自己的键，因为引擎的组存在它自己的库里、成员是 `serverId`）：键值式 `node_name=<名>`（给上一个 `server=` 起名）、`group=<名>,<类型>[,url=…][,interval=…][,timeout=…][,tolerance=…][,select=<成员>]`、`member=<组>,<节点名>`（可重复，顺序有意义）；JSON 式 `servers[].name` 与 `groups[]`（字段名照 §6.20 的 `name`/`type`/`url`/`interval`/`timeout`/`tolerance`/`members`/`selected`）。
        - **校验是两步且都是硬错**：读取阶段管“未知设置/不是四种策略之一/缺名与类型”，`Config::groups()` 阶段管“成员无此节点/选了不是成员的成员/没有成员”—— 后一步必须独立，因为 `member=` 可以引用后面的行。启动时卡住而不是“带着少一个成员的组”跑。
        - **规则路径**：`Tunnel::set_groups(groups, nodes)` 为每个成员节点**建一次**后端（组成员是按流发放的，节点的手续属于节点而不是每条连接），accept 路径上规则策略为组名时走 `member_for()` → `group.pick()`；名字不是组时就还是“等于配置的代理” ✓（这是有组之前它就有的含义）。
        - **端到端验收（这条最有力）**：一条 `IP-CIDR,127.0.0.1/32,lb` 规则 + `lb` 组（`load-balance`，两成员：一个 Shadowsocks 指向无人监听的端口、一个 direct）→ **第一跳走死成员**：客户端被拒且理由里是 `could not be reached` ✓；**第二跳走活成员**：origin 的 body 到达 ✓；并且**两条都没走隧道自己的后端**（后端是个记录器，`targets()` 为空）✓✓ —— 一次性证明了“按流轮转”“成员确实不同”“组名确实接管了默认路由”三件事。另有 **9 种不成立的组各被拒绝**（成员无节点/策略名错/无成员/选了非成员/未知设置/非数字/`member=` 先于 `group=`/`node_name=` 先于 `server=`/缺名与类型）+ 两种形态的读取测试。
        - ✅ **真实探测（本轮）**：探测不再只是闭包参数，而是真做了 —— “过成员拨一次并计时”（`Backend::dial` 是本内核后端唯一的调用，所以探的就是“开一条流要多久”），跑在**自己的线程**上：`poll` 只在轮次的结果到达时读它。这不是风格选择：同步探测会把一个节点的 `timeout` 摆在每条流前面。
          - **一处判据只有一份**：`group::measured(ms, timeout)` 同时被“线程里量到的数”和“内联的 `round`”使用，所以两者含义不会分叉；超时的探测算“不应答”，这正是“慢但在”的节点不能靠慢赢下一轮的原因。
          - **URL 在配置期就要求可拨**：`url-test` 没给 URL（或给了不可拨的）→ **拒绝启动**，否则会得到一个“永远不测、永远选同一个成员”的组，看起来像正常工作。URL→`host:port` 是纯函数 `group::target`（取值号默认端口、丢掉 userinfo、`?`/`#` 不算 authority），带 11 条用例。
          - 验收：`a_url_test_group_picks_the_member_that_answers` —— 能应答的成员列在**最后**（按顺序取就会取到死成员，所以这条测的是“按测量”），零请求方要求轮次（隧道自己因 due 而启动），断言活成员有 `Took(_)`、死成员是 `Unreachable`、`current()` 是活的那个，然后再一条流确实到达了它 ✓✓。
          - ✅ **探测并发（本轮）**：规范点名的 `_parallelCountForServerCount` 也做了 —— `group::parallel_for(n)` = “一个成员一个探测、封顶 4”（**规范只给了函数名、没给取值**，“封顶 4”是本实现的读法，写明了而不是装成事实；理由：五十个成员的组否则会在同一瞬间开五十个连接）。`measure_all` 用 `thread::scope` 跑工作面队列，**结果按组内顺序回收** —— 顺序是策略要读的（`fallback` 取“第一个应答的”必须是**配置列出的第一个**，而不是哪个线程先完）。
            - **一份实现两处用**：模型里的 `round` 与隧道线程里的轮次都走 `measure_all`，所以“测试量到的并发”就是“设备跑的那份”。
            - 验收：`members_are_measured_in_parallel` —— 四个成员各 `sleep(150ms)`：**断言 < 400ms**（串行是 600ms，所以它不可能靠“一个个来”通过，而 400ms 又足够宽松以抵抗忙机器），且回收顺序是 `m0..m3`、四条的读数都是 `Took(150)` ✓✓；`parallel_for(50)==4`、`parallel_for(0)==1` 等边界也钉住。
            - ⏳ 剩下的是：`dial` 无自身超时（黑洞节点可把一轮拖到 OS 放弃；轮次不在数据路径上，超 `timeout` 的数会被丢弃，代码注释里写明了位置）—— 这一条要真正解决得给 `Backend::dial` 加超时，属接口改动。
      - ✅ **U4 的策略分组：模型（上一轮）**：§6.20 把这一块记得足够深（四种策略、`DLWGroup` 的字段、测速器的分工、**切换判据** `_needsUpdatePolicyWithWinner:currentKey:` 配 `currentMinTime`/`tolerance`），所以先做了 `group.rs`：
        - **四种策略**按名字实现：`select`（钉在 `selected`，它不应答时按**组内顺序**顺延 —— 不是选最快的）/ `url-test`（最小耗时者胜，但**只有当赢家比在用的快超过 `tolerance` 才切** —— 这正是 `tolerance` 字段的意义）/ `fallback`（按顺序取**第一个应答的**，不看快慢）/ `load-balance`（在存活成员间轮流）。
        - **判据可被数字检验**：探测是一个**参数**（闭包）—— 真实实现是“过该成员拨一次并计时”，而测试传自己选的毫秒数；「超 `timeout` 视为不应答」、「未测过的组先给第一个成员」（否则组会在 `interval` 内完全不可用）、「从未应答的成员不会被交给新流」都是断言。
        - **一处真设计问题的当场修正**：第一版把 `load-balance` 的轮转按**测试轮**推进 ✗ —— 那样两轮之间的**所有流**都会打到同一节点，与均衡相反；规范里 `_lookupNextServerId` 是**按流查询** ✓。改成 `pick()`（新流取下一个存活成员并推进轮次），并把它写进文档。
        - **两处明确未做（已写明）**：（1）**探测不并发** —— 规范记了 `_parallelCountForServerCount`，这里一轮一个接一个；这是**时间选择而不是不同决策**（胜者一样），而并发只会让测试比它注入的数字更不确定；（2）**`load-balance` 的分配规则未记录** —— 规范只给了策略名与 `_lookupNextServerId`，所以“一次一个存活成员”是**本实现的读法**，写明白而不是装成事实。
        - **当时的未做项现已完成**：配置面与规则路径接线、以及 `load-balance` 按流轮转（见上面那条）；**真实探测仍未做**，探测的并发也未做。
      - ✅ **U8 Lua 桥（本轮）**：规范 §3.5 把这一块记得**最细**（连“调用 ABI”里每条 `lua_*` 调用、返回值的字节复用、每次调用推进一次 `LUA_GCSTEP` 都写了），所以它是剩余项里**唯一能在有强证据的前提下落地**的一项。本轮实现 `lua.rs`：
        - **初始化序列照录**：`luaL_newstate`+`luaL_openlibs`（mlua 的 `Vm::new`）→ 注册模块 → 注入全局 `settings={user,password,method}` → 载入并执行脚本文件 ✓；
        - **调用 ABI 照录**：`f(self, data) -> (code:int, data:string)`；`self` 是 **lightuserdata**（`backend` 模块的函数就是把它转回上下文用的 —— 引擎就是这么设计的），数据作为字符串传入，取整型 code 与字符串 data 两个返回；**返回值与传入字节逐字节相同时复用原缓冲**（`Returned::Same`，这正是引擎避免多一次拷贝的原因）；每次调用后 `gc_step()` 一次（对应 `lua_gc(LUA_GCSTEP,0)`）✓；
        - **`backend` 模块 13 个函数**（set/get_flags、set/get_counter、get_uuid、get_proxy_type、get_address_{type,host,bytes,port}、get_method_bytes、get_password_bytes、write、free、debug）+ **四个枚举的精确取值**（ADDRESS/PROXY/SUPPORT/RESULT）+ **`network`**（htons/htonl/ntohs/ntohl）✓。
        - **当时未做的两件，现已逐条取证（不再是“名字没抓到”），但仍未落代码**（`analysis/FORMATS_RECOVERED.md` §9）：（1）**`crypto`/`http` 两个模块** —— 取证结果是：`crypto` 根本不是什么自研模块，而是 **LuaCrypto 0.3.1 的绑定**（`_VERSION` 指纹 + digest/encrypt/decrypt/sign/verify/hmac/pkey/x509/rand 九组函数与各自 OpenSSL 原语的完整对照表），`http` **只有一个函数** `is_http_request`（只校验 HTTP/1.x 请求行，不是一个请求构造器）；所以“名字在、含义不确定”这条**主因半已消失**：`crypto` 可直接照 LuaCrypto 语义移植（但会引入一套 OpenSSL 对齐义务，仍应在有对端可验时再做），`http` 那一个函数小到可以随时做。（2）**backend 钩子不是八个，是四个** —— 另四个方法（`backendConnectWithHost:`、`backendHasFailed`、`backendTlsSettings`、`backendNextReadLength`）经确证**完全不碰 Lua**；真钩子是脚本侧定义的四个全局 `wa_lua_on_flags_cb`（`backendSupportsWithContext:`，`f(self)->int`）、`wa_lua_on_handshake_cb`（`backendHandshake`，`f(self)->bool`）、`wa_lua_on_read_cb`（`backendReadData:state:`）、`wa_lua_on_write_cb`（`backendWriteData:`），后两个就是本文件已用的 `f(self,data)->(code,data)`。因此现在**名字、触发位置与 ABI 都齐了**，缺的只是移植本身。
        - 验收：11 条测试用**真脚本**跑通 ABI 两侧（两参两返回、code 原样、复用与不复用、`settings` 注入、`backend` 读上下文/写 bytes/记 debug/写 flags 与 counter 被读回、枚举值断言、`network` 字节序、缺方法报错、非函数报错、语法错在建 VM 时带文件名拒绝、脚本抛错、未注册模块报 nil）✓。
        - 代价：`mlua`（vendored Lua 5.4）使 release 二进制 **2.49 → 2.62 MiB（+137 KiB）** —— 作者引擎本身带 Lua 后端，所以这是对等比较而不是额外开销。
      - ✅ **U5 链式：本轮的结论是“它不是一种线格式”（已实现）**：交接里“`build_chain`（深度 9）”容易被读成“多跳可用”，实测 `Chain` 只是**透传**；而 IDA 把链头挖清楚后，真相是：`-[DLWChainSocket writeChainConnectData]` 写的是**标准 SOCKS5 CONNECT**（`05 01 00` + ATYP + addr + u16 port(BE)），`writeChainAuthData` 是 **RFC 1929**（非 SOCKS5 的代理则写 `base64("user:pass")`），**多跳 = 前置跳逐层嵌套**（`DLWChainBackend`，depth≤5）。所以没有“推猜字节布局”这回事 —— 见 `analysis/FORMATS_RECOVERED.md` §6。本轮据此实现 `core/src/backend/front.rs`：`Front{kind,host,port,user,password}` 的 `dial(host,port)`，SOCKS5 半**复用 `socks5.rs` 的编解码与读取**（不是第二份），HTTP 半是新写的 `CONNECT` + `Proxy-Authorization: Basic`（base64 编码器也是这轮加的）。配置 `proxy=`/`proxy_type=`/`proxy_user=`/`proxy_pass=`（JSON `front`）→ `Server.front` → 每个后端拨节点都过 `connect_to_node`（`direct` 故意不过）。验收 7 条：两套握手的**字节级**断言（含 RFC 1929 的 `01 03 bob 02 pw`）、`407` 与“没人提供的方法”两条拒绝、base64 已知值、以及**两跳端到端**（echo 源 + 两层转发跳，节点设在第二跳）——一跳会放过“前置被忽略”的实现，两跳不会。
      - ⏭ **U5 仍未做**：mux（smux 帧格式已还原，见 `analysis/FORMATS_RECOVERED.md` §2）与**连接池**。（多跳已在本轮实现，见上一节；`Chain` 那层保留为深度上限与 `forward` 检查。）
      - ✅ **HTTP/2 的帧与 HPACK（上一轮）**：这是上一轮推迟过的“重东西”，规范里对应 `DLWHTTP2UpstreamConnection` / `DLWHTTP2H1ConnectionWrapper` / `DLWMuxSession`（§6.7/§6.16），它同时服务两件事 —— DoH 的推荐形态（RFC 8484 §5.2 的论据就是并行与头压缩）与 U5 的 mux 底座。本轮先把**层本身**做出来：`h2.rs` = 连接前言 + SETTINGS 交换（含 ACK）+ 单流请求/响应（HEADERS/DATA/CONTINUATION/WINDOW_UPDATE/PING/GOAWAY/RST_STREAM，补白与优先级字段都处理）+ HPACK（RFC 7541）。
        - **两张表不是手抄的**：61 条静态表与 257 条 Huffman 码由 `scripts/gen_hpack_tables.py` 从 RFC 7541 正文（附录 A/B）**生成后注入 `h2.rs` 的标记区**，脚本留在仓库里、可对下载来的 RFC 重跑；脚本的自检用的就是 RFC 正文里用文字给过的两条（`/` = 0x18/6 位、EOS = 0x3fffffff/30 位）。
        - **证据是 RFC 自己的向量**：C.1.1–C.1.3（整数编码，含前缀跨界）、C.2.1–C.2.4（indexed / with indexing / without indexing / never indexed）、**C.3.1 与 C.3.2**（第二条用 `0xbe` 指向第一条填进去的动态表项 —— 所以它证明动态表在两条之间真的活着）、**C.4.1**（Huffman 请求）与 **C.6.1**（Huffman 响应，动态表长到 4 条）。9 条测试里 8 条是这些外部向量；唯一自己写的编码往返测试一上来就拓出一个真 bug（名字用索引时多写了一个占位字节），已修。
        - **接线情况**：这一层在上一轮单独落地时没有调用方（带 `#[allow(dead_code)]` 与说明），**本轮已经接上**（见上面那条 DoH/HTTP2）。仍属这一层自身没做的：服务端 push（拒绝，理由引 RFC 8484 §5.3）、优先级树、超过对端窗口的请求体（报错而不是半发）。
      - ✅ **U7 控制通道的信封与分派 + §6.25 流量统计（本轮）**：先把边界弄清楚 —— 规范 §3.3 记全了：`DLWTunnelControlChannel`（与主 app 通信的 UDP socket）、`DLWTunnelControlDispatcher.handlePacket:` 的**校验**（`version==1` + `messageId` + `action`）与**四个 action**（`stats.read`→`handleStatsRequest`、`group.read`、`tsnet.read`、`dns.lookup`，其余回 `unsupported action`）、消息 JSON 字段 `version/action/messageId/payload(/error)` 与三组构造/读取方法（`requestDataWithAction:…` / `responseDataWithAction:` / `errorDataWithAction:`、`isSuccessMessage:`、`newMessageId:`）；而它的**入口我们早就有了** —— §2.6/§3.2 记的“网关地址（`base+3`）+ UDP:80 → `controlDispatcher`”，UDP 路径里本来就有一条分支，只是回的是“not implemented”。
        - 本轮做的是：`control.rs`（信封 + 三项校验 + 分派 + `new_message_id()`）与 `usage.rs`（§6.25 的五个运行期计数器 `directInBytes/directOutBytes/proxyInBytes/proxyOutBytes/reject`，原子量、**在字节真正流过的地方累加** —— `Tunnel::service` 里远端读/写与 `flush_pending` 的返回字节数，`refuse()` 记一次拒绝），并把网关地址 :80 的分支从“未实现”改成真正的 `Action::Control`。`:80` 是记下来的常量（§3.2 第 132 行、§3.3），其它端口到这个地址仍然拒绝，理由改成“这个地址只在那个端口上是控制通道”。
        - **信封（本轮补齐 —— 它原先正是“默认关门”的原因）**：当初规范只给了 `dlw_decryptedNetworkData` 这个名字（没有密钥、没有格式），所以那时把门关着并说明理由。现在这层已被 IDA 挖清并实现：**`"DLWENC1"`（7B 魔数）+ 16B 每次随机的 iv + AES-256-CBC/PKCS7**（引擎的调用是 `CCCrypt(..., kCCOptionPKCS7Padding, ...)`，**没有 MAC**），密钥是设备自 己生成的 32 字节（引擎存在 app-group 的 `NetworkDataEncryptionKey.v1`；本实现落在配置旁边的 `control.key`，创建即 `0600`，`tun_control_key=<路径>` 可改位置）。默认行为因此变成：**信封里的报文用钥匙打开后回答；没钥匙就拒绝，理由点名缺的是钥匙**；未加密的报文仍要 `tun_control=plain`（本实现自己的开关）才受理。要强调的是这是**机密性而不是认证**：没有 MAC，所以错钥匙靠 PKCS7 校 验挡（256 次里挡 255 次），被改过的报文不挡 —— 这是引擎自己的性质，改了就不能互通。已知答案测试对着 **openssl 的 `enc -aes-256-cbc`**（与 `CCCrypt` 同构造、无 salt）比字节。
        - 验收：`control::tests`（信封字段名与“不携带就是不作声”、id 不重复、`stats.read` 带 payload 回计数器、四个其它 action 回 `unsupported action`、三项校验各自拒绝、缺 `messageId` 是解析失败而不是 0）+ `usage::tests`（五个计数器互不串台、reset 覆盖全部、payload 用引擎字段名往返）+ `udp::tests::the_gateway_carries_the_control_channel_and_the_black_hole_is_refused`（:80 → `Control` 且带着来文的客户端；其它端口 → 拒绝）+ **端到端** `udp_entry::tests::a_control_message_reads_the_counters`（关时：报文被拒且理由点名 `dlw_decryptedNetworkData`；开后：回一个来自网关地址 :80 的数据报，payload 里的 `proxyOutBytes` 正是预先加进去的 4096）+ **计数器精确性**：`rules_decide_direct_proxy_and_reject_before_anything_is_dialled` 末尾断言 `direct_out_bytes` **恰好等于**客户端那句请求的长度、且 `direct_in_bytes == proxy_in_bytes`（同一个 origin 回的同一条应答）。
      - ⏭ **U7 仍未做**：`group.read`/`tsnet.read`/`dns.lookup` 的**应答 payload** 未落实——三个 action 的**请求**字段已确证（`group.read` 无 payload、`tsnet.read`=`{"refreshRTT":bool}`、`dns.lookup`=`{"host":str,"preferIPv6":bool}`，见 `analysis/FORMATS_RECOVERED.md` §5），但应答里字段长什么样没挖到，所以仍回**引擎自己的** `unsupported action` 而不是编一个能解析却无意义的 payload；§6.25 的 SQLite 落库与 wifi/cellular 拆列（前者要数据库引擎、后者要 OS 的接口信息，两者规范都没记怎么拿）。
      - ✅ **DoH（RFC 8484，本轮）**：规范的传输列表里写着 `DLWDohSocket`，但**用哪个 HTTP 版本规范没说** —— 这条只能去读标准，读完发现它比预想宽松：RFC 8484 §5.2 写“HTTP/2 是最低*推荐*版本”，同时明确“**更早版本的 HTTP 能承载 DoH 的语义要求**”，只是并行度与头部压缩差。所以本轮做的是 **HTTP/1.1 的 DoH**：合规客户端，不是近似实现，代价恰好是 §5.2 自己说的那两样（一条连接一次查询用不到）。**H2 未做**，如实标注。
        - 线上照 RFC 写：`POST /dns-query`（RFC 自己的 URI 模板 `https://server/dns-query{?dns}`，所以路径是标准而不是本实现发明的）、`content-type` 与 `accept` 都是 `application/dns-message`、`Host` 用证书上的名字（本设备本来就这么校验）；**§4.1.1 的“DNS ID SHOULD 为 0”也做了** —— 出去的报文 id 置 0、回来再把调用方的 id 装上，**且校验仍是对着线上那个值做的**（`ask` 与 `forward` 两条路一致），所以“应答必须带着本问题的 id”这道防线没有因为改写而失效。
        - 读取侧只接受 HTTP/1.1 三种合法形状里的两种（`content-length`、无长度读到连接结束），**chunked 按名字明确拒绝**（合规但本实现不做，绝不当成 DNS 去读）；非 2xx 一律不是答案，**重定向不跟随**（§5.3 要求客户端确认自己选定的 URI，跟随重定向等于接受另一个服务器的说法）。
        - 验收：`dns_tunnel::tests::an_http_response_is_read_only_when_it_is_one`（在字节上测：头名大小写不敏感、无长度 body、301/坏长度/短 body/chunked/头永不结束六种拒绝都带**具体**报错）+ **Go 节点侧的合规校验**（`make interop` 新增 `=== doh ===` 段）：节点只在“POST 到 `/dns-query` + 两个媒体类型 + DNS ID 为 0”时才回答，日志 `doh: answered a 33-byte POST to /dns-query with id 0` 被 sh 断言 —— **证据来自对端的读取，不是我方自证发对了字节**；测试里另发一次**转发**查询（id `0xBEEF`）断言**客户端 id 原样回来**。
      - ✅ **【已被后续工作取代，仅留作历史】** 这里当时记的 “ECH 的 TLS 半边未接”，后来已接上：`Server.ech` + `tls::connect_ech` + 线上证据（ClientHello 的 `0xfe0d` 扩展、外层 SNI = config 里的 `public_name`）都在 §8。**仍未做**的是 `ipv6Probe`。
      - ✅ **规则文件加载（本轮）**：规范记了入口 `-[DLWRuleManager loadWithFileName:]` / `loadWithFileName:routingType:`，所以这是"记录过的行为"：tun 段可写 **`rule_file=<路径>`**（可重复、按序；JSON `rule_file`；路径**相对配置文件目录**解析）。**合并次序由本实现定义并写明**（规范只记了加载入口、没记与内联规则的先后）：内联 `rule=` 先，再按列出的顺序逐文件追加，**先到者先赢**。文件读不到、或行不合法 → **带上文件名拒绝启动**：否则设备会带着"比配置少的规则"跑起来，而那正是看起来像成功的那种失败。
        - 验收：`rules::tests::a_later_document_is_appended_after_the_first`（后追加的文档不抢前者的命中）+ `main.rs::rules_wiring::the_configs_rules_and_its_files_are_both_loaded`（真写临时配置文件与规则文件，断言两边规则都在；缺文件时错误里带文件名）。
      - ✅ **规则索引（本轮）**：规范记录作者那边是“四个索引一个查询”（内存表 / SQLite 后缀走查 / dastrie / MMDB，§3.1），其中“内存表 + 后缀走查”这一条**不需要外部产物**，本轮把它建了：`Index` 把**能被键命中的规则**归档（精确域名→行、后缀→行、地址按 `(哪一侧, 前缀长度)` 分桶，网络在建索引时就掩码好），**只能线性走的**（关键词/通配/端口/协议/无法执行的行）保持在前面一段、按写下的顺序走。**语义一个字节未改**：`decide` 取“索引能到的最早行”与“走出来的最早行”两者按**原始行号（`ordinal`）**比大小 —— 数组被重排过，“第一条命中”只能是行号问题、不能是存储位置问题。`scan()` 作为**独立参照**保留（按 ordinal 取最小），既是回退也是测试 oracle。
        - **决定性证据**：随机规则 + 随机请求的**差分测试**（40 轮 × 300 条随机规则 × 40 个随机请求 = **48,000 次**）把 `decide` 与 `scan` 逐条比 —— 索引改任何一个答案就是 bug；并断言 `is_indexed()`，免得“扫描 vs 扫描”悄悄通过。另有 207 条既有测试**零改动全过**。
        - **同一次运行内的对比**（每格 `索引|扫描`，ns/决策 = ns/连接）：

          | 语料 | 规则数 | 首行命中 | 末行命中 | 不命中 |
          |---|---|---|---|---|
          | domain-heavy（真实配比） | 10,000 | 289 \| 98,478 | 252 \| 80,122 | **199 \| 68,370** |
          | domain-heavy | 100,000 | 2,033 \| 761,602 | 10,512 \| 1,854,657 | **2,834 \| 1,510,080** |
          | mixed（1/3 关键词） | 100,000 | 3,742 \| 3,419,587 | 2,182,744 \| 2,908,449 | 2,110,248 \| 3,000,058 |
          | 全关键词 | 100,000 | 3,471 \| 5,973,897 | 6,531,155 \| 5,973,897 | 6,210,629 \| 5,973,897 |

        - 读数：（a）**能被键命中的规则成本被拍平**——列表从 1k 到 100k 长 100 倍，索引侧几乎不动（~200 ns → ~2.8 µs），扫描侧从 ~7 µs 长到 ~1.9 ms，**差 300–750 倍**；（b）**只能走的规则一步都没变快**，但只走自己那段（对抗语料 100k 里走 33,332 条而非 100,000 条）→ 比扫描**快 1.4 倍**；全关键词语料两者持平（**不会更差**）。作者为何要有四个索引：这就是答案。
        - ⚠ **量具前提**：这组数是在机器 load **20.4**（并行会话在压）下跑的——空语料的“地板”从 9 ns 变 60 ns，同一语料的解析耗时在几次运行间从 52.5 ms 摆到 174 ms。**所以跳运行的旧/新对比全部作废**（第一版看似“100k 慢 27%”，纯属负载），量具因此改成**同一次运行内交替测 `decide` 与 `scan`**（`bench_rule_lookup` 每格打印 `索引\|扫描`）。引用时要说明：**比值可信，绝对值是在负载下取的**。
      - ✅ **规则匹配的代价：量出来了，并修掉了重复解析（上一轮）**。原来每条规则在**每次比较**里都在做本可以只做一次的事：`DestIp`/`SrcIp` 每比较一次 `net.parse::<IpAddr>()`（`cidr_matches` 拿的是字符串）、关键词每规则两次 `to_ascii_lowercase()` 分配、端口每规则 `port.to_string()`、协议名每规则 `to_ascii_uppercase()`。修法是把参数**在解析时准备一次**（`Rule.matcher: Matcher::{None,Lower,Cidr,Port,Network}`），比较本身一个字节未改 —— **206 条测试一条都没改就全过**，这就是"纯优化"的证据。两处语义**刻意原样保留**：通配模式仍按**原样大小写**比较（大写通配对全小写名字永不命中，是该实现一直存在的怪癖，修它属于改配置含义）；`DEST-PORT` 仍只认十进制规范写法（`0443` 仍不匹配）——**这一条在 §8b-43 被引擎自己的代码推翻了**（`-prepareDestPort` 走 `parseIndexSet:`），它现在按 index set 解析，`0443` 匹配 443。
        - 量化（`cargo test --release -- --ignored --nocapture bench_rule_lookup`；同一次运行内，ns/决策 = ns/连接，每格 ≥5 万次取均值；三列是三种走法：首行命中 / 末行命中 / 完全不命中）：

          | 规则数 | 首行命中 | 末行命中 | 不命中 |
          |---|---|---|---|
          | 100 | 51 → 39 | 10,130 → **4,011** | 10,942 → **4,473** |
          | 1,000 | 48 → 70 | 102,811 → **35,811** | 111,344 → **33,102** |
          | 10,000 | 55 → 59 | 1,537,343 → **331,469** | 1,302,904 → **317,853** |
          | 100,000 | 129 → 129 | 13,876,060 → **2,713,031** | 10,119,893 → **2,828,912** |

        - 读数：每条被走过的规则从 ~110 ns 降到 **~28 ns（4–5 倍）**，解析也快了近一倍（100k 行 114.8 → 52.5 ms）；首行命中几乎不受列表长度影响（那条路上本来就不分配）。**但仍是线性扫描**：10k 规则 = 每次连接 **~0.32 ms**、100k = **~2.8 ms**，而这是**每条连接的固定成本**。作者为此备了四个索引（内存表 / SQLite 后缀走查 / dastrie / MMDB，§3.1），所以"要不要做索引"现在有数字可依：**要**；但它是结构改动（关键在于保持"第一条命中"次序 —— 得先取候选集再取最小行号），不是顺手活。
      - ✅ **UDP 流也有了规则的发言权（本轮；附一处旧断言更正）**。先更正：上一轮我写“非 DNS 的 UDP 流根本还没被接管”是**错的** —— 核实后发现 `udp.rs`（簿记：STUN 探测与伪造应答、端口过滤、`rejectCache`、会话表与空闲回收、派发次序）+ `udp_entry.rs`（socket 那边：`send` 会解析名字、开真 socket、把回包写回客户端）**已经端到端跑通**；我还被 `udp.rs` 模块注释里一句“socket 半边还没做…下一步”误导了，那句注释也过时了。**真正的缺口是**：规则只在“这条 DNS 查询要不要本地作答”时被问过一次 —— 于是 `REJECT` 拦得住 TCP、拦不住同一个名字的 QUIC 数据报，而 `PROXY` 规则下的数据报会**直连出去**（绕过代理，而客户端看起来一切正常）。
        - 修法：`Action::Send` 先问规则（名字来自 fake-IP 反查、地址来自报文）：规则 `DIRECT` 或**无规则** → 直发（无规则时直发也是引擎的行为：`relayEnabled ? prepareRelayPacket: : sendPacket:`，而这里的 relay 是关的，因为没有后端承载 UDP）；规则拒绝 → 丢包 + 进 `rejectCache` + 上报（引用规则行）；规则要求走代理 → **明确拒绝并上报**“no backend carries UDP”，**绝不退化成直连**。
        - 验收：`udp_entry::tests::a_udp_flow_a_rule_refuses_is_not_sent`（原因里带规则行、`flows()==0`、重复发送由缓存回答+`a_udp_flow_a_rule_wants_proxied_is_refused_rather_than_sent_direct`（原因里同时有规则行与“no backend carries”、`flows()==0`）。
      - ⏭ **U4 仍未做（经复核）**：只剩 MMDB（不随内核发数据库产物）与 `SCRIPT` 规则。SQLite 源、`payload:`/RULE-SET/DOMAIN-SET、分组与测速都已做；dastrie 已能读/写/枚举（见 KERNEL_PLAN）。
      - ✅ **🌟 规则驱动的 DNS 决策 + 地址→名字记忆**（本轮）：规范里三个东西合起来指明了这一块 —— 应答写入器带 `direct:` 与 `ruleManager:`（`writePacket:ip:ttl:domain:direct:ruleManager:`）、`alwaysRealIPTrie`（“永远真 IP”的索引）、`DLWDNSContext` 的 DNS 结果缓存。做法：**`DIRECT` 路由的名字不进池，而是把客户端的查询原样转发上游并把真应答交回去**（`Resolver::forward`，带 id 校验）；**并把真应答里的地址→名字记下来**（`Resolver::name_of`，TTL 跟随应答）。
        - 后半句是前半句能安全存在的原因：名字一旦真解析，连接就带着**真实地址**到达，若不记得它叫什么都，写在名字上的规则会**默默失效**（流量静默走默认路由——看起来没报错那种错）。现在 accept 路径同时查池（伪地址）与 resolver 记忆（真地址），两者都还原成名字再交给规则。
        - 验收：`a_forwarded_answer_is_remembered_by_address`（TTL 到期后不再记得）+ `a_forwarded_reply_with_the_wrong_id_is_not_accepted`（带别人 id 的应答不会成为答案，也不会被记住——注意 `exchange_udp` 本来就按 id 过滤，`forward` 的校验是第二道锁）+ `a_name_a_rule_sends_direct_is_answered_for_real`（DIRECT 名字得到上游真应答且池子 `live()==0`；PROXY/无规则名字仍由池子回答）+ **`a_connection_to_a_real_address_is_still_matched_by_its_name`**（端到端：DIRECT 名字得到真应答 → 连到那个真地址 → 拒绝原因里是**域名**，且记录型 backend 证明代理没被用）。
        - 未做且**刻意不发明**：被 REJECT 的名字的查询应该变成什么，规范没记 —— 它仍拿伪地址，在连接处被拒（与之前一致）。
    **体积（本轮终于量准）**：release 二进制——**ShadowCore 2.48 MiB**（2,596,304 B，LTO）、**Xray 26.3.27 实身 28.4 MiB**（29,820,546 B，位于 `/opt/homebrew/Cellar/xray/26.3.27/libexec/xray`；`bin/xray` 只是 163B 的 bash 包装）、**sing-box 1.14.1 79.9 MiB**（83,818,354 B）。⇒ **我们分别是它们的 1/11.5 与 1/32**。另有两点口径必须写清：① Xray 还额外带 `geoip.dat` 19M + `geosite.dat` 10M 的数据文件，而**我们零数据文件**（因为 GeoIP/ASN 规则就没做）；② 内存上 16 连接时 RSS **5.2 MiB vs 34.6 / 45.6 MiB**。（旧笔记里"Xray 真身未找到"一条就此关掉。）
    **性能（§6d + 本轮复测）**：单连接已达/略优于 Xray 且 CPU/GB 更低。**16 连接、同一次运行内、同 cipher（aes-256-gcm）**：
      - `scripts/bench.sh` RUNS=1：direct 1591 / **ShadowCore 453.6（3.07 CPU-s/GB）** / Xray 518.9（2.80）/ sing-box 405.1（3.75）。
      - 同配置 RUNS=3：direct 1238 / ShadowCore 276.9（**11.66**）/ Xray 304.9（8.85）/ sing-box 282.1（11.36）。
      - ⇒ **两次运行唯一一致的是排名**（Xray > ShadowCore ≳ sing-box）。连 `direct` 基线都在 1238↔1591 之间摆动，某行 CPU-s/GB 甚至 11.66↔3.07（3.8×）。所以"只可同运行内横比"这一条在 16 连接格上尤其致命——**别引用单次绝对值**（包括我上一轮报的那组 RUNS=3，它是被污染的）。
      - 干净一跑的真实差距：**吞吐 ≈ Xray 的 87%，CPU/GB 高约 10%**（3.07 vs 2.80），**RSS 5.2 MiB vs 34.6 MiB**（体积/内存这一维已经赢了）。验收门"CPU-s/GB ≤ 11"早已达标（3.07）。
    ⚠️ **这个量具的分辨率不够，新写了 `scripts/bench-ab.sh`**：同一运行内交替两臂（与 `bench_relay_shapes` 同法），带逐轮打印。实测**逐轮吞吐离散度 ±40%**（A 臂各轮 178–336 MB/s），8 轮中位数也压不到 ±10% ⇒ 在这台 VM 上"再抠 10% 吞吐"**测不出结论**；能判 A/B 的是 **CPU-s/GB 与 RSS**（离散小得多）。要改吞吐类判断，先换量具（比如把 python origin 换成能打满的 origin），再谈优化。
    **构建形状（本轮，已用 A/B 验证）**：`[profile.release] lto = "thin"` + `codegen-units = 1`。
      - 二进制 **2.8M → 2.4M（−13%）**；吞吐与基线在噪声内不可分（两次 A/B：0.991 / 0.848——后者就是噪声的样本），**CPU-s/GB 两次都更低：0.930 / 0.893**。⇒ 保留（更省 CPU + 更小）。
      - 故意**不设**：`strip`（性能归因靠 `sample` 读符号，剥了就不可查）、`panic = "abort"`（会改变行为：现在 pool 的锁中毒是被处理的，且测试框架靠 unwinding 报失败）。
    **下一步优先：共用事件循环 —— 已做完并测出"此路不通"**（`4e32152` + `8740402`）。
      - ✅ 第一步（纯重构，`4e32152`）：`io_util::Relay` 从 `poll_pipe` 里抽出状态机（`new`/`advance`/`poll_set`/`done`），`poll_pipe` 成为薄包装。
      - ✅ 第二步（worker pool，`8740402`）：`core/src/relay_pool.rs`，含 3 个单测与受控 A/B `bench_relay_shapes`。
      - ❌ **验收不达标，且原因已定位**：要求是 16 连接行 **≥ 430 MB/s 且 CPU-s/GB ≤ 11**；实际 A/B 里 pool 比 `poll_pipe` **慢 29%（16 连接）/ 19%（1 连接）**——不仅不更快，还更慢。所以 pool **理应是** opt-in；但这里当时写错了：`enabled()` 的**极性写反**（不设变量即开启），于是从那以后出货二进制跑的一直是这条更慢的形状，而注释与本文档都写着"默认关闭"。已修：抽成 `enabled_from` 纯函数 + 测试钉住四种取值。
      - ⏭ **要翻案，先打掉这三个每趟固定成本**（每个都是可数的）：① 唤醒管道的 `read` 每趟都做 → 改成只在 `poll` 报唤醒 slot 就绪时才排空；② 每趟都要抢一把 `Mutex` 取队列 → 换成 `AtomicUsize` 计数先探（只在非零时加锁）；③ 每趟都要 `poll` → 恢复"上一趟动过就跳过 poll"的快路，但加一个趟数上限以免热 relay 饿死同 worker 的其它连接。打完再用 `bench_relay_shapes` 判：**pool/pipe ≥ 1.0 才把它接回默认**。
      - ⏭ **若不再攻 pool，则 16 连接的真收口点要换方向**：A/B 已否掉"线程数是瓶颈"这个前提，值得查的是 ① `SsStream::read` 每趟只返回一条记录（≤16383B），所以每趟至多挪 16KiB——瓶颈可能是**每趟的字节数**而不是线程；② 单连接 TTFB（作者引擎里对应的是握手路径，目前仍是每连接一个短命线程）；③ 三方跑分本身的量具（见 §9 新增条）。
    可立刻做的收尾：把 `cipher.rs` 里 `pending()` 的算法补齐（aez/lea/rabbit/deoxys/内部变体；aes-192 见 §6b，卡在 ring 没有 192 位 GCM）。
    ⚠️ 修正一条旧说法：**Tunnel 早已接进 CLI**（`-config` 带 tun 段 → `run_tun()` 建真 utun 并跑 Tunnel 循环），不需要再"接"。**root 下的一次真机验收已于 2026-09-21 完成**（`-tun-selftest` 的 `PASS - read 84 bytes`）；剩下的是**三内核真 TUN 对比**，它的前置是 harness（`bench.sh` 的 tun 口径未实现），不是内核模式。
    ✅ **已定性并修复（pool：2/25；poll_pipe：0/8）**：`interop.sh` 的 SOCKS 整机路径偶发挂死，根因在 **`relay_pool` 的事件循环"每个就绪只推进一趟"**，不是 cipher、不是握手、也不是负载。
      - 现象：`curl: (28) ... with 0 out of 17 bytes received`（**注意：这句话意味着响应头已到达**，与"什么都没收到"的 `with 0 bytes received` 不同——已用本地阴性对照确认）；Go 节点日志里那句 `client salt: EOF` 是 curl 超时的**后果**。
      - 定位：`sample` 显示 4 个 `relay_pool::worker` 全停在 `poll`；新加的 `SHADOWCORE_RELAY_TRACE` 探针显示等待集正确（两个 fd 都注册了 POLLIN）、两方向都活着且自身无残留 → 排除了"等错 fd / 方向已结束 / 半关闭未传播"。
      - 根因：流可能**先读走整段、再每次只交出一条**（`SsStream` 就是这样），于是第一条记录投递完 socket 已空，剩下的记录藏在流里，**再没有任何 fd 会通知它**。`poll_pipe` 的"动了就再来一趟"天然排空，pool 的一趟就只走一条。
      - 修复：`drain()` 排空到无进展为止（就绪后 + 认领时都排空）；回归测试 `a_buffering_end_is_drained_not_left_holding` **在无修复时必失败**（只收到第一个字节，第二个 `WouldBlock`）。
      - 验证：修复后同一量具（pool 开启、N=25）**0 次挂死**（修复前 2/25），`make test` 全绿。
- 每步收尾动作：`make test` 全绿（= lint + cargo test + smoke + tun + interop + docs）→ 英文 commit（只 `git add ShadowRocket/` 路径）→ 更新本文件 §4/§6/§8。

## 8b. 量具升级：从“只报中位数”到“报离散 + 两两判决”（本轮）

背景：G4 之前只能说“≈ Xray 的 87%，但量具分辨不够”——因为 `scripts/bench.sh` 只报中位数，而同一个数在逐轮之间会漂 ~±40%。漂移不报出来，一行数字就会被当成事实。

改法（`bench.sh`）：① 每行同时报 **min / max / ±散布**（散布 = (max−min)/2 / 中位数）；② 每行写一条机器可读记录，跑完做 **两两判决**：|中位数差| > 两行各自半散布之和 → `RESOLVED`，否则 `NOT RESOLVED at this sample size`。只比“与最快那行”是不够的，中间两行的对比往往才是想问的。

**两次同口径运行**（32 MiB 载荷、RUNS=3、`CONNS_LIST="1 16"`，同一台机器、同一次内互相对比）：

| 轮 | 1 连接 | 16 连接 |
|---|---|---|
| A | direct 2157.8(±7.9) / ShadowCore 381.2(±34.2) / Xray **233.6(±79.1)** / sing-box 402.1(±6.6) | ShadowCore 414.2(±20.8) / Xray 456.2(±19.2) / sing-box 383.8(±8.8) |
| B | direct 1484.0(±36.9) / ShadowCore 394.9(±4.1) / Xray 457.6(±5.8) / sing-box 390.7(±5.6) | ShadowCore 298.5(±8.9) / Xray 271.4(±26.8) / sing-box 246.0(±14.3) |

三条结论（都是判决行直接给出的）：
1. **1 连接：Xray 比 ShadowCore 快 13.7%（RESOLVED）**，而 **ShadowCore 与 sing-box 打平（1.1%，不可判）**。
2. **16 连接：两两差值 9~18%，但行的散布 ±9~27% 更大 → 全不可判**。所以“16 连接下谁快”在这个环境下不是“没测”，而是“测了但分辨不出来”。
3. **同一行的绝对值跨轮不可比**：`direct` 天花板 2158 → 1484 MB/s（±36.9%），ShadowCore 16 连接 414 → 298。**环境（含 VM NAT）的漂移比要判定的差值还大** —— 因此脚本自己的旧提醒（只比同一次运行内的行）现在有了数字依据。

### 8b-2. 修正与升级：半 IQR 判据 + 判出真实的 9.3%（本轮稍后）

上面第 3 条与“**±散布**”本身有毛病：用 (max−min)/2 当散布，**样本越多极差越宽**，于是“多跑几轮”反而会让结论更难成立。改成**半四分位距**（IQR/2，n≥4 时）后重测：

- **`direct` 天花板稳定在 2962~3017 MB/s（±2%）** → 之前那句“跳轮 2158→1484、漂移 ±36.9%”**是 n=3 用极差的采样假象**，特此更正。
- 其他同口径运行（n∈{3,4,8,9}）的 median：Xray 518.9 / 457.6 / 566.8 / **560.9**，ShadowCore 453.6 / 394.9 / 523.4 / **508.5**，sing-box 405.1 / 390.7 / 455.9 / **493.0**。

**判出真差（n=9、64 MiB、1 连接、半 IQR）：**
```
 1 conns: Xray 560.9 vs ShadowCore 508.5  ( 9.3% apart, reach +-43.4) -> RESOLVED
 1 conns: Xray 560.9 vs sing-box   493.0  (12.1% apart, reach +-41.8) -> RESOLVED
 1 conns: ShadowCore 508.5 vs sing-box 493.0 ( 3.0% apart, reach +-57.6) -> NOT RESOLVED
CPU-s/GB: ShadowCore 1.92 vs Xray 1.92     ( 0.0% apart)             -> NOT RESOLVED
CPU-s/GB: ShadowCore 1.92 vs sing-box 2.56 ( 25% apart，我们更省)  -> RESOLVED
```
**这个组合本身就是诊断**：我们与 Xray 的**每字节工作量完全相同（1.92 CPU-s/GB）**，却少 9.3% 吞吐 → 差距在**每趟搬多少 / 串行化**，不在拷贝次数也不在密码（原版的数据面已核实为**原地 AEAD + 按 method id 的跳转表**，见 §8b-3）。下一步就是沿这个假设改：让一趟多排空几条记录，再用同一口径重测（能不能把 9.3% 拿回来，或者证明它不在这里）。

### 8b-3. 原版数据面（IDA 语料核实，不是推测）

语料位置 `analysis/.ida-mcp/raw/`（20,093 个函数级的 `.c`）。这次为找“为什么快”而看的：
- **数据面不用 OpenSSL**：整个语料里 `EVP_*` 零命中；SS 的 AEAD 是 **libsodium**（`crypto_aead_aes256gcm_*` / `crypto_stream_chacha20` / `crypto_onetimeauth_poly1305`）。
- **两处真正的 SS-GCM 调用点**（`sub_10010EC78` / `sub_10010EA00`，其余命中都是 libsodium 内部）：形式都是
  `crypto_aead_aes256gcm_encrypt(dst, &len, src, len, 0, 0)` 且 **`dst == src`** —— **原地加解密、tag 接在密文后、零额外拷贝**；其它算法（lea/aez/deoxys/rabbit等）走一张函数指针表，调用形状同样 `fn(dst, dst+len, 16, src, len, …)`。
- **密码派发是一张按 method id 的跳转表**（`switch (*(a1+16)+112)`）—— 与我们 `cipher.rs` 的派发同构。
- lwIP 的窗口/缓冲宏（`TCP_WND` / `TCP_SND_BUF` / `PBUF_POOL_SIZE`）在语料里**查不到**（它们是编译期常量，不会成为符号），所以“原版 lwIP 调了什么值”这个问题**当前无法回答**，需要 IDA 在线（MCP 13337）或语料之外的产物。
- 结论：**密码层不是那 9.3% 的来源**（形式同构），所以调查方向转向每趟字节数/等待结构。

### 8b-4. 原版的“一趟多少”：用 IDA MCP 查到的机制（不是推测）

IDA MCP 现在可用（`http://127.0.0.1:13337/mcp`，server `ida-pro-mcp v1.0.0`；工具名是 **`py_eval`** 而不是 `py_val`；另有 `xrefs_to` / `decompile` / `analyze_function`）。两条路径：

1. **符号层面：IDB 里 lwIP 符号数为 0**（`py_eval` 扫 `tcp_/pbuf_/memp_/netif_/udp_/lwip` 前缀 → 0 命中）。所以“原版把 `TCP_WND`/`TCP_SND_BUF` 设成了多少”**无法从符号/语料读出** —— 它们是编译期常量。这条只能留给后续（找用到它们的函数体里的比较常量，或另一个构建产物）。
2. **机制层面（关键）**：`xrefs_to` 把两个 SS AEAD 包装的调用者定住了 —— 读/写两个方向各一个：`sub_10010FE5C`（调用密封包装 `sub_10010EC78`）与 `sub_100110228`（4 处调用），后者反编译出来的结构就是答案：

> ⚠️ **更正（见 §8b-17）**：这里的“读侧 = `sub_10010FE5C`”是错的。更深一层（`py_eval` 查 `+0x19` 两个分支）显示 `sub_10010FE5C` 是 `+0x19 != 0` 的**服务端/会话**分支，DLWSSBackend 走的读侧是 **`sub_100110978`**（它内部同样是一个“解完缓冲区里所有完整记录”的循环）。写侧的结论不受影响。

```c
v7 = (method == 8) ? 2014 : 0x3FFF;              // 16383：一条记录的明文上限
v9 = ceil(len / v7);                             // ← 一次调用处理 *全部* 待处理字节
v12 = (v11 + 2LL * v4) * v9;                     // 一次把 v9 条记录的开销全预留（header+2*tag）
sub_1000C1614(a2, v12 + v8);                     // 单次 reserve
...
do { if (v20 + v7 <= v13) v22 = v7; ... } while (...)   // 循环把 v9 条记录封完
```

也就是说：**原版的调用单位是“所有待处理数据”，内部再切成 ≤16383 的记录；而不是“一次一条记录”。** 这正好解释了我们量到的那组数：**每字节工作量与 Xray 完全相同（1.92 CPU-s/GB），却少 9.3% 吞吐** —— 不是拷贝多、也不是密码慢，而是**每次唤醒搬的字节数**。

对应改动（已提交、单测全绿，**效果尚待判定**）：`service()` 的远端→客户端方向从“一趟只 `read` 一次”改成**带上限的多读**（`READS_PER_PASS = 4`，终止靠 `WouldBlock`；**不能用“短读”当终止条件** —— 一条记录≤16383 < CHUNK=16384，短读就是正常情形）。

⚠️ **本轮那次验证跑被污染了，所以不能用来判定**：同一台上同时跑着 IDA（大 IDB + 反编译很吃 CPU），`direct` 天花板从干净的 **3016** 掉到 **1274 MB/s**、我们某一轮只有 **95 MB/s**。按本量具自己的规矩（只比同一运行内的行），这次跨运行对比**无效**。判定要用 `scripts/bench-ab.sh`：**同一运行内交替两个臂（baseline = `READS_PER_PASS=1`，candidate = 4）、只报比值**，这才是不受漂移影响的形式。

#### A/B 的结论：中性，但这**不能**判那个假设（更正）

同一台上交替两个臂、各 6 轮、64 MiB、1 连接（`bench-ab.sh`）：

```
  A(1 读/趟)  675  689  722  671  709  724   → 699.0 MB/s, 1.44 CPU-s/GB
  B(4 读/趟)  676  709  696  701  679  512   → 687.5 MB/s, 1.44 CPU-s/GB
  B/A: throughput 0.984   CPU-s/GB 1.000
```

本轮逐轮散布约 ±4%，比值 0.984。

⚠️ **更正（同日、用 `sample` 抓栈后才发现）**：`bench.sh`/`bench-ab.sh` 走的是 **SOCKS 入站**——`inbound::serve → io_util::step`（`sample` 的栈里就是这样），而 `io_util::step` **本来就**写了 `while h.leftover() > 0 { dst.write(..) }` 排空到 `WouldBlock`，且调用方是“还有进展就再来一趟、否则才 poll”。而我那次改的是 **`tunnel.rs::service()`（TUN 路径）**，**bench.sh 根本不经过它**。所以 **B/A≈1 是“没碰到被测路径”，既不能否证也不能证实那个改动**——“假设被证伪”这个措辞是错的。
改动保持撤回（它本来就没被测过），但**能测它的器具是 `make bench-tunnel`（内存 TUN 对，真走 `service()`）或 F9 的真机 TUN 跑**。

#### `sample` 抓到的等待结构（本轮的真正收获）

一条 268 MiB 下载中，连接线程 2039 个样本：

```
  1763 (86%)  poll                              ← 在等
   255 (13%)  io_util::step
              ├ 166  SsStream::read → 68 ring AES-GCM 解密 + 43 recvfrom
              └  ...
```

**我们不是 CPU 瓶颈**（真正花在解密上的 ≈ 13% × 27% ≈ 3.5%）：时间是在**等对端**。这与“每字节 CPU 与 Xray 相同、吞吐少 9.3%”一致，也**排除**了继续在拷贝/密码上找空间（那部分已经不是瓶颈）。下一个问题就变得很具体：**等的时候，对端是不是已经有数据而我们没去取**——这要有能真跑 `service()` 的器具才能回答。

#### 那 9.3% 还会从哪里来（下一步）

已排除：拷贝次数（原地 AEAD，形式同构）、密码选择、SOCKS 路径的读写排空形态（`step` 本就排空）、每次唤醒的读次数在 TUN 路径上——**最后这条还没测**（需要 `make bench-tunnel`）。优先项：先用 `make bench-tunnel` 做一次真正的 A/B，再谈其他。

已知的事实组合是：**每字节 CPU 相同、吞吐少 9.3%、而我们 86% 的时间在等**。先把事实语料补上再做假设：
1. 用 `make bench-tunnel`（内存 TUN 对）量一下 **TUN 路径下 `service()` 一趟一读 vs 多读**——这才是能碰到那段代码的器具（`bench-ab.sh` 碰不到）；
2. 同时在**同一形状**下用 `sample` 抓一次 Xray 的栈（它也是普通进程）—— 如果它也 80%+ 在等，那 9.3% 就不是“等得多/少”，而要去比较两者**每趟实际搬运的字节数**（可从双方日志/TTFB 侧推）。

### 8b-5. 量具再修：三内核对比改成逐轮轮转；结论也变了

`bench.sh` 原来是**固定行序**（direct → ShadowCore → Xray → sing-box，每行自己的 RUNS 轮跑完再换行）。行序固定时，运行内的漂移（预热、页缓存、温控）会**沉在同一行**头上——`bench-ab.sh` 之所以只信比值，就是因为它交替两个臂。现在三内核对比也改成**逐轮轮转**（`bench_round` + `report_arm` + `rotate_order`：每轮三个内核各跑一次，顺序每轮旋转）✓ 代码里写清了理由。

轮转后的同口径跑（64 MiB、6 轮、1 连接，同一次运行内）：

```
   conns  direct             ShadowCore           Xray                sing-box
       1   4389.2 +- 2.9%    746.9 +- 1.6%       820.4 +- 6.2%       747.3 +- 5.6%

CPU-s/GB  Xray 1.28  vs ShadowCore 1.44   (11.1% apart, reach +-0.12) -> RESOLVED
CPU-s/GB  ShadowCore 1.44 vs sing-box 1.60 (10.0% apart, reach +-0.12) -> RESOLVED
CPU-s/GB  Xray 1.28  vs sing-box 1.60      (20.0% apart, reach +-0.20) -> RESOLVED
```

**三条结论（都已判为 RESOLVED）**：
1. **Xray 比我们快 ≈9.8%**（820.4 vs 746.9，带宽 ±6.2%/±1.6%）—— 行序轮转后**仍然存在**，所以它不是顺序效应。
2. **但 Xray 每字节也比我们少干活 11.1%**（1.28 vs 1.44 CPU-s/GB）– 这把诊断改了：不是“同工作量少吞吐”，而是**我们每字节多做了活**。之前那组“1.92 vs 1.92 相同”来自另一次运行（口径/轮数不同），**不应再作为结论使用**。
3. 我们比 **sing-box 省 10%**（1.44 vs 1.60），吞吐与 sing-box 打平（747 vs 746）。

**下一步（具体）**：找那多出来的 11%。`io_util::step` 的安排是 `read → buf → extend_from_slice → pending → write`，即**每字节多一次 `memcpy`**；直接读进 `pending` 的尾部就能去掉它。这是 SOCKS 入站路径，而 `bench-ab.sh` **正好能测它**（两臂 = 改前/改后），所以下一个改动就用 A/B 判。

### 8b-6. 下一个假设也试了：“去掉每字节多出的那次拷贝”——A/B 判为**退步**，已撤回

假设（从 §8b-5 推的）：`io_util::step` 的 `read → buf → extend_from_slice → pending → write` 里那次 `memcpy` 就是那 11%。做法：直接读进 `pending` 尾部，并顺手删掉 `Relay` 里那个 32 KiB 的 scratch 字段（它只当长度用了）。单测全绿 ✓。

A/B（64 MiB、6 轮、1 连接，同运行内交替）：

```
  A(原样)  654.5 MB/s  1.52 CPU-s/GB  2.7 MiB
  B(直读)  624.5 MB/s  1.60 CPU-s/GB  2.8 MiB
  B/A: throughput 0.954   CPU-s/GB 1.053   RSS 1.017
```

**结论：慢 4.6%、每字节多花 5.3% → 退步，已撤回**（回到 HEAD，298 测全绿）。
**原因是可解释的、而且反直觉**：`h.pending.resize(start + RELAY_BUF, 0)` 每趟把 32 KiB **清零**一次；而旧写法里的 `buf` 是**复用、只清零一次**的，只拷贝 `n` 字节。所以在 macOS 上，“每次 memset 32 KiB”比“每字节拷一次”更贵。
（要真去掉这次拷贝，得用 `set_len` + 读进未初始化内存那类 unsafe 手法——但那要么引入 unsafe，要么换个不同的缓冲管理；本轮的证据不支持为它冒这个险。）

**这一步关闭了“拷贝”这条分支（且带理由）**：那 11%（CPU-s/GB：我们 1.44 vs Xray 1.28）仍然未解释。下一步得做**每字节 CPU 归因**：给中继加上轻量计数器（每条方向搬迁的字节数、`read`/`write` 调用次数、解出的记录数、`advance`/`poll` 趟数）在退出时打印—— 这是无 root 就能拿到“我们到底多做在哪”的唯一可靠办法（`dtrace` 要 root）。

### 8b-7. 归因计数器拓到一个真瓶颈：**空闲方向每 pass 白跑一次 read**

手段：中继加了轻量计数器（每方向的字节/读调用/写调用 + `advance` 趟数与 `poll` 次数），用 `SHADOWCORE_RELAY_STATS=1` 在退出时打印。**选计数器而不是 wall-clock profile 的理由**：这台机器上吞吐逐轮能差几十个百分点，而“每 MiB 多少次 syscall”不会——后者才能拿来和另一个内核比。

一次 128 MiB 下载（原样）：

```
[relay] a->b 0 KiB, 10257 reads (avg 0 B), 1 writes | b->a 131072 KiB, 10255 reads (avg 13088 B), 10250 writes => 160.2 syscalls/MiB | 10257 passes, 4 polls
```

读法：`a->b` 是**下载根本不用**的方向，却拿到了 **10257 次读、总共 0 字节**——即**每个 pass 都在空闲方向白跑一次 `EAGAIN`**，约等于把系统调用总数翻倍。原因很结构：这个循环是“每趟两个方向都试一下”；而 Go/原版的模型是**每方向自己的回调/goroutine**，不在对端就根本不发这个调用。

改法：给 `Half` 加 `readable` 标志（`EAGAIN` 清位、读到字节保持、`poll` 报 `POLLIN` 重新置位），`step` 只在可读时才 `read`。**两处 poll 循环都要接**：`poll_pipe` 与 `relay_pool::worker` 各调一次 `Relay::note_poll(&fds[..])`——后一处漏了会被 3 个 worker 池测试当场抓住（它们确实红了，接上后 298 全绿）。

计数器验证：`a->b` 的读 **10257 → 3**（每段空闲只白跑一次），总 syscall 约减半。

**A/B（64 MiB、6 轮、1 连接，同运行内交替）**：

```
  A(原样)  420.3 MB/s  2.16 CPU-s/GB  2.8 MiB
  B(改后)  487.3 MB/s  2.00 CPU-s/GB  2.8 MiB
  B/A: throughput 1.159   CPU-s/GB 0.926   RSS 0.967
```

**+15.9% 吞吐、−7.4% 每字节 CPU、逐轮 5/6 胜**——而 §8b-5 量到的对 Xray 差距是 −9.8%，这一改动足以把它翻过去（翻没翻过去要用同一台轮的 `bench.sh` 再量一次才算数）。

**方法上的教训（下次直接用）**：当“另一个内核更快”且两边都不吃 CPU 时，不要猜算法——**数 syscall**。这轮就是靠“多少次调用/每 MiB”这张表找到的，而 wall-clock 的 `sample` 只会告诉你“大家都在等”。

### 8b-8. 量具第三次修正：**配对比值**（漂移在比值里相消）

背景：修完 §8b-7 后用轮转过的 `bench.sh` 再量，碰到一个无法判定的局面——两行中位数差 **16%**，但带宽 ±12.6%/±14.8% → `NOT RESOLVED` ✗。而绝对值又漂了（我们 746.9→521.8、Xray 820.4→621.2），所以**跨运行的“对位”也不能读** ✗。

修法：在 `bench.sh` 里加**配对比值**报告（`pairs()`）：每行写一条逐轮记录，再算每轮内“本行/参照行”的比值，报**中位数 ± 半 IQR**；参照默认是“最快的参赛者”（`direct` 被排除，因为它是天花板而不是参赛者），也可用 `PAIR_WITH=<名字>` 指定。同一轮内两行共享机器状态，漂移主要在比值里相消——这正是 `bench-ab.sh` 交替两个臂的原理，现在三内核对比也有了。

同一口径（64 MiB、9 轮、1 连接，`: `PAIR_WITH=Xray`）：

```
   conns  direct             ShadowCore           Xray                sing-box
       1   2617.9 +-16.3%    504.5 +- 7.5%       577.4 +- 6.4%       494.7 +- 4.9%

paired  ShadowCore / Xray  throughput 0.860 +-0.046   CPU/byte 1.083 +-0.045  -> RESOLVED
paired  sing-box   / Xray  throughput 0.841 +-0.109   CPU/byte 1.500 +-0.170  -> RESOLVED
paired  direct     / Xray  throughput 4.651 +-0.870                          -> RESOLVED
```

**当前真实位置（只能用这一行的数说）**：我们比 Xray 慢 **14%（0.860）且每字节多花 8.3%（1.083）**；与 sing-box 吞吐打平（0.860 vs 0.841，带宽重叠）但**效率高得多**（1.083 vs 1.500）。
⚠️ **更正**：§8b-5 里那句“落后 9.8%（RESOLVED）”与这一跑不可比（绝对值 746.9 vs 504.5）——**跨运行的对位结论作废**，只认同一轮内的配对比值。

**下一个杠杆（有计数器可量）**：同样的 128 MiB 下载里，平均每次读只有 **13088 B**（而缓冲区是 32 KiB）→ **160 syscalls/MiB**（读 80 + 写 80），即每 12.8 KiB 一次调用对。若能把每次读的真实大小推上去（典型手段：**扩大 `SO_RCVBUF`/`SO_SNDBUF`**，让内核积累更多再唤醒我们），syscall 数会成比例下降。可先看 `SHADOWCORE_RELAY_STATS` 里“avg B per read”是否上升，再用 `bench-ab.sh` 判吞吐/CPU。

### 8b-9. 又关掉两条杠杆（都带理由），并定下下一个

**① “让 `SsStream::read` 填满调用方缓冲”（一次多解几条记录）——A/B 中性，已撤回。**
理由随后也想清楚了：`wire` 缓冲本来就在摊薄 `recv`——`fill` 只在已缓存的记录解完时才调用，所以一次 `recv` 落地 2+ 条记录时，后续记录**不再产生系统调用**。计数器里那个 “avg 13088 B/read”是**对端的写入颗粒**（SS 服务端按记录写）决定的，不是我们循环的限制。

**② “扩大有效读单位”（`SO_RCVBUF` 这类）——没做，因为①已经说明读大小不由我们定。**

**进程内基座给的参照（`make bench`）**：中继 `Pipe` **1023.6 MB/s**、`Pool` **985.2 MB/s**、出货路径 AEAD **1636.5 MiB/s**。也就是说：我们自己的循环与密码远高于当前整链的 ~500~600 MB/s——**瓶颈不在它们**，而在与对端的交互颗粒度上。

**下一个具体候选（未试）**：`step` 在成功路径上多做一次 `memcpy`——`read → buf → pending → write`。正确做法是**先直接写 `buf`，只把写不完的残尾追加进 `pending`**（无 `resize`/memset，不会重复 §8b-6 的错误）。这正是 Go `io.Copy` 的形状（读进缓冲→从缓冲写）✓，且可用 `bench-ab.sh` 判。

### 8b-10. 去掉成功路径上那次 `memcpy`（正确版本）——A/B 正向，已保留

上次（§8b-6）失败是因为把“去拷贝”和“每趟 memset 32 KiB”混在一起了。这次的形状是 Go `io.Copy` 的：**读进 scratch 就直接写，只把写不完的残尾入队**（保留顺序约束：队列非空时仍走入队路径），所以既没有 memset，也没有多余的缓冲管理。

A/B（64 MiB、6 轮、1 连接）：

```
  A(原样)  440.8 MB/s  2.24 CPU-s/GB
  B(直写)  471.1 MB/s  2.08 CPU-s/GB
  B/A: throughput 1.069   CPU-s/GB 0.929   RSS 0.994    逐轮 4/6 胜
```

**+6.9% 吞吐、每字节 CPU −7.1%。** 与 §8b-7 的 +15.9% 相乘约 **+24%**（两次都是同运行 A/B，但百分数不能跨运行直接相乘——这只是量级估计，“现在对 Xray 是快还是慢”必须用一次新的**配对**跑来说）。

### 8b-11. 两次改动之后的配对跑：**1 连接上已与 Xray 打平，每字节 CPU 少 10%**

同口径（64 MiB、9 轮、`PAIR_WITH=Xray`，轮转 + 配对 + 半 IQR）：

```
   conns  direct             ShadowCore           Xray                sing-box
       1   3188.4 +- 6.4%    574.1 +- 6.7%       631.4 +- 7.6%       475.7 +- 9.1%
      16   -                  413.9 +- 6.8%       468.7 +-11.1%       424.8 +- 7.0%

paired 1 conns  ShadowCore / Xray  throughput 0.993 +-0.076   CPU/byte 0.900 +-0.108  -> CANNOT TELL
paired 16 conns ShadowCore / Xray  throughput 0.867 +-0.146   CPU/byte 1.876 +-0.457  -> CANNOT TELL
paired 16 conns sing-box   / Xray  throughput 0.934 +-0.158   CPU/byte 1.086 +-0.177  -> CANNOT TELL
```

**读法（严格版）**：
- **1 连接：本轮无法把我们与 Xray 区分开**（0.993 ±0.076，带宽碰 1.0），而**每字节 CPU 是 0.900 ±0.108**（我们更省，且已判定）；
- **16 连接：什么都判不了**（带宽 ±0.146 / ±0.457）——不是“差不多快”，而是本轮的机器噪声不允许下结论，要么加轮数要么等机器静下来；
- 与上一轮配对跑（0.860 / 1.083）对照：**方向一致**（从落后 14%/多花 8% → 打平/少花 10%），但两轮的比值仍是不同运行的数，**强证据是那两次同运行 A/B（+15.9%、+6.9%），这里只是“现在的位置”**。

### 8b-12. 把同一纪律搬到 TUN 路径：**失败，已撤回**（而且失败得很有信息）

想法：`tunnel.rs::service()` 也是每趟无条件去读远端，与 §8b-7 修掉的那个 SOCKS 同类。做法：给`Flow`加`remote_readable`，`wait()`把`poll`报过的`POLLIN`记到对应 flow（顺便抽出`wait_set()`把 fd→flow 的映射做在一处），`service`据此门控；测试与 bench 的驱动补上`wait(0)`（非阻塞可读性查询）以保持与真循环一致。单测 298 全绿 ✓。

**量法**：两份测试二进制交替跑`bench_tunnel_throughput`（内存 TUN 对，无需 root），各 3 次：

```
base  269 / 303 / 293 MiB/s     cand 258 / 260 / 251 MiB/s   → 中位数 293 → 258（-12%）
```

**一律更慢，已撤回。** 机制（这是本轮最值钱的一句）：**隧道的循环是“`poll()` 到无活可干才 `wait()`”** —— 只要设备侧一直有活，`wait`就**不会**被调到，于是`readable`被`EAGAIN`清掉后**再也没人置回**，远端读被**饿死** ✗。
对比：SOCKS 中继的同一套能成功，是因为`poll_pipe`是“**每趟都 poll**”（`advance → !moved → poll → note_poll`）——**可读性信号每趟都刷新** ✓✓。两种循环结构下，同一优化一个 +15.9%、一个 -12%。

剩下的可能（未做，有待计数）：把可读性查询改成**每趟一次非阻塞`poll(0)`** —— 它会用 1 个 syscall 换掉 N 个流的白读，因此在 **N 大**时可能为正、N=1 时为负。而 F9 的 bench 正是 1 连接，所以没追。

### 8b-13. 16 连接这点：**判出来了，我们慢 13%、每字节多花 42%**（并存下证据）

同口径（`SIZE_MB=16 RUNS=15 CONNS_LIST=16 PAIR_WITH=Xray`，轮转 + 配对）：

```
   conns  direct             ShadowCore           Xray                sing-box
      16   1972.9 +-25.5%    502.1 +-11.6%       543.6 +- 7.9%       461.9 +- 6.9%

paired  ShadowCore / Xray  throughput 0.870 +-0.068  -> RESOLVED   （慢 13%）
paired  ShadowCore / Xray  CPU/byte   1.424 +-0.131  -> RESOLVED   （每字节多花 42%）
paired  sing-box   / Xray  throughput 0.863 +-0.086 / CPU 1.253 +-0.151  -> RESOLVED
```

注：同一轮里我们 1 连接的 CPU/byte 是 0.900（比 Xray 省），16 连接是 1.424（多花 42%）——**每字节 CPU 随并发变差**，而 Xray 相反（1.11 → 0.70）。

**用计数器 + `sample` 找原因（两步都做了，都不支持最初的猜想）**：
1. `SHADOWCORE_RELAY_STATS` 聚合对比（N=1 vs N=16）：`passes/MiB` 77.9 → 84.4（+8%），而 **`polls/MiB` 1.6 → 12.7（+8×）**——但并不大（~6k 次/s，相比几十万次 read/write 可忽略）；真正变化的是**每连接的常驻开销**（线程 + 私有 8 MiB 栈 + 每流 poll 集）。
2. 16 连接下 `sample`（2926 样本）：**仍然 80% 在 `poll` 等**（不是 CPU 瓶颈），忙的部分里 **写 socket ~9% + 读 ~3.5% ≈ 2.5 倍于 AEAD 解密（~5%）**——并发下我们的 CPU 主要花在**系统调用**上。
3. ❗ **“线程数是瓶颈”这个猜想已被否过**：`relay_pool`（共享 poll 集的 worker 池）文档里就有实测——**1 连接慢 19%、16 连接慢 29%**（worker 每趟固定开销：排空唤醒 socket、取提交队列、明知已就绪还要 poll）。所以改池不是答案，这条差点重走。

**当前完整位置（同轮配对口径）**：1 连接 **打平**（0.993，每字节省 10%）；16 连接 **慢 13%、每字节多花 42%**；内存 **4~10× 更小**（2.7~7 MiB vs 29~42）。
**剩下的是结构性差异**（每连接一线程 vs 共享 netpoller），不是某个可以抹掉的常数；而 **§8b-7/8b-10 两次优化只作用于 SOCKS 入站中继，不碰 TUN 路径**（`tunnel.rs::service()` 早已是“读进目标缓冲、不做二次排队”的形状）——F9 的真机 TUN 数不会因为这两次而变。

### 8b-14. 口径发现：内存 TUN 基座**不适合**用来量内核吞吐（大载荷时）

意图：给 TUN 路径做“自己有没有白跑 syscall”的画像。所以先给基座加了一个旋钮 `SHADOWCORE_BENCH_MIB`（默认仍 16 MiB）✓，然后用它跑大载荷：

```
SHADOWCORE_BENCH_MIB=16  → 314 MiB/s
SHADOWCORE_BENCH_MIB=768 → 136 MiB/s      ← 载荷越大数越低
```

原因不在内核，而在**测试自己**：这个基座逐字节校验 ramp（`for b in &buf[..n] { if *b != body[received] … }`），O(n) 带边界检查的逐字节循环在载荷变大后占主导 ✓；`sample` 抓到的热帧也多是测试自己的循环与 smoltcp 的包发射（`emit_payload` → `tcp Repr::emit` → `memmove`）。

**所以**：① 这个基座适合当**正确性**回归（它就在 `make test` 里 ✓），**不要**拿它的“MiB/s”当内核速率（它在大载荷下量的是校验开销）；② 想量 TUN 路径的速率，可信口径只有 **F9 的真机 utun**（需 root）——这也是它一直在等用户跑的原因；③ `SHADOWCORE_BENCH_MIB` 旋钮保留（它让 profiling 有东西可采样 ✓），但用它下结论前先回想这一段。

### 8b-15. 补上一个从未测过的维度：**上传**（结果与下载完全不同）

做法：给 `bench.sh` 加 `UPLOAD=1`（同一个轮转/配对/计数器机构，只把流量方向换成“客户端把 blob PUT 给一个 sink”），sink 是个 20 行的 python（`http.server` 对 PUT 回 501 ✓）。同口径（`SIZE_MB=32 RUNS=9 CONNS_LIST=1 PAIR_WITH=Xray`）：

```
   conns  direct             ShadowCore           Xray                sing-box
       1   1164.9 +- 5.2%    381.1 +- 3.4%       302.4 +- 2.4%       479.5 +- 5.4%

paired  ShadowCore / Xray  throughput 1.247 +-0.063  -> RESOLVED  （**我们快 25%**）
paired  ShadowCore / Xray  CPU/byte   1.000 +-0.000  -> RESOLVED  （每字节相同）
paired  sing-box   / Xray  throughput 1.555 +-0.156 / CPU 0.857 +-0.144 -> RESOLVED
```

**四个方向的完整现状（全部同轮配对口径）**：
| 方向 | 我们 / Xray | 我们 / sing-box |
|---|---|---|
| 下载 1 连接 | 0.993（打平，CPU 省 10%） | 打平（§8b-11） |
| 下载 16 连接 | 0.870（慢 13%，CPU 多 42%） | 打平 |
| **上传 1 连接** | **1.247（快 25%，CPU 相同）** | **0.795（慢 26%，CPU 多 17%）** |
| 内存（任何并发） | 4~10× 更小 ✓ | 6~15× 更小 ✓ |

所以“不劣于”是**分引擎、分方向**的命题：对 Xray——下载打平/高并发略输、**上传胜**、内存胜；对 sing-box——下载打平、**上传输**、内存胜。把一句话写完，比一个“87%”有用得多。

⚠️ **一个基准陷阱（已写进 §9）**：`curl -T` 对大于 1 KiB 的 PUT 会发 `Expect: 100-continue` 并等 1 秒；python 的 `BaseHTTPRequestHandler` 默认说 HTTP/1.0、从不应答 100，于是初始版本量出 **TTFB 1012 ms / 7.9 MB/s** 的假数✗。sink 改成 `protocol_version = "HTTP/1.1"` + `Content-Length: 0` 后 TTFB 回到 1.4~4.0 ms ✓。

### 8b-16. 写侧的镜像门控：**syscall 少了 2.8×，却慢 8.9%**（已撤回）

线索：上传方向的计数器给出一个异常比值——**每 32 KiB 读 → 8.4 次写**（64 MiB 上传 = 2052 次读 / **17326 次写**，平均每次只进去 3.9 KiB）。读代码后原因清楚：`SsStream::write` 一条记录一次调用，而队列里有残余时每趟都会再试一次排空（socket 不可写时即 `EAGAIN`）。

改法：给 `Half` 加与 `readable` 对称的 **`writable`**（`EAGAIN`/`Ok(0)` 清位，`poll` 报 `POLLOUT` 或写进了字节则保持），写侧两条循环（直写与排空）都据此门控。

⚠️ **自己先踩了一个方向映射的坑**：`POLLOUT` 的归属是反的——**fd a 可写 = 能往 a 写 = `back` 方向**。第一版写成 `fwd.writable`，结果上传直接**完全卡死**（计数器里一条 relay 记录都没有，`relays=0`）。修完才跑出数。

计数器验证（N=1 上传）：写调用 **17326 → 6146**（2.8× 更少）✓。

**A/B（`UPLOAD=1`，32 MiB、6 轮、1 连接；`bench-ab.sh` 本轮为它加了上传模式）**：

```
  A(原样)    142.8 MB/s  4.00 CPU-s/GB
  B(写门控)  130.1 MB/s  3.84 CPU-s/GB
  B/A: throughput 0.911   CPU-s/GB 0.960   逐轮 3 胜 3 负
```

**慢 8.9%，已撤回**（回到 HEAD，298 测试绿）。

**教训（比结果重要）**：**syscall 少了不等于快了。** 读侧那次是**纯浪费**（10257 次读、0 字节 ✓），而写侧的“重试”**是在喂管道** —— 不等 poll 再写才能把对端的接受窗口填满。计数器只能告诉你“调用了多少次”，**分不清“白跑”与“有进展的重试”**；要分清楚只能靠 A/B。这条与 §8b-12（同一优化在两种循环结构下一个 +15.9%、一个 −12%）合起来就是本轮的方法论：**计数找热区，A/B 定好坏**。

### 8b-17. 读侧按原版的单位改：一趟解完缓冲区里的记录，并原地解到返回值上（**已保留**）

§8b-4 只把**写侧**的调用单位查清了。本轮把**读侧**也定住，结论与写侧同构 —— `py_eval`/`xrefs_to` 加语料，由一个 subagent 并行取证、我再抽验关键地址：

- **读侧解密函数是 `sub_100110978`**（DLWSSBackend，`+0x19 == 0` 分支），不是 `sub_10010FE5C`（那是 `+0x19 != 0` 的服务端/会话分支，经 `sub_10017B458` 的 kx 路径）。§8b-4 那条已就地打上更正。
- **它内部是一个排空循环**：`while (ctx->+0xA8 /*本条记录剩余*/) { … decrypt … }`，循环头 `0x100110B74`、回边 `0x100110CB8`（`CBZ W8, loc_100110B74`）；解不完整条就把残尾 `append` 到 `ctx+0xD0` 暂存，下次调用前**前插**回来（`sub_1000C1988`）。⇒ **一次调用解掉缓冲区里所有的完整记录**，不是一条。
- 外层读长度由**状态机**驱动（`sub_10017B9A8` / `-[DLWTcpStream readSocketData]`@`0x1001839A0`）：按“下一条记录还缺多少”去读（新记录首读 ≈ 盐+tag+长度域+2 ≈ 34/36 B；记录中途 = tag+payload−已暂存，上界 ≈ 16.4 KiB），而不是“尽可能多读”。
- **接收窗口是 64 KiB**：lwIP 的 `rcv_wnd` 在 `_tcp_alloc` 里置 `0xFFFF`、`tcp_recved` 把它封在 `0xFFFF` ⇒ 一个唤醒里**可能已经有 2~4 条记录排队**。
- 写侧不再合并、只往下切：`-[DLWTcpStream sendPendingData]`@`0x100183CBC` 在 `pendingData > 0x2000` 时切成 **4096** 片；记录粒度仍是 16383。

**改动**（`core/src/backend/ss.rs` + `core/src/cipher.rs`）：
1. `READ_CHUNK` 16 KiB → **64 KiB**（一个接收窗口）；`fill` 读进连接自己的 `scratch`，不在每次调用里在栈上零化 64 KiB。
2. `try_decode` → **`decode_into`**（返回 `Decoded{Bytes,Spilled,Eof,NeedMore}`），并**把记录直接解到调用方的缓冲区里**（新 `Opener::payload_in_place_slice`，底层 `Dispatch::open_in_place(&mut [u8])`）：密文只在“被交回的地址”上写一次 ⇒ **每字节少一次 memcpy**（原版就是 `dst == src` 的原地调用）。
3. `read` 一条解完**继续解**（`Bytes → continue`），只有 `NeedMore` 才去碰 socket；`Eof` 记在 `eof_seen` 上，不再靠空缓冲区重新推导。
4. 保留“调用方缓冲区小于一条记录”的路径（`read_exact` 读响应头就是它）：那条记录解进 `plain` 再分片交回（`Decoded::Spilled`）。

**A/B（`bench-ab.sh`：A = HEAD、B = 本轮，同一运行内逐轮交替）**：

```
16 conns, 32 MiB, 6 轮
  A   371(5.48) 347(6.28) 355(5.68) 390(4.68) 362(6.08) 343(4.28)  -> 358.5 MB/s, 5.58 CPU-s/GB, 5.6 MiB
  B   411(5.78) 389(5.28) 305(5.64) 371(5.28) 339(5.20) 401(4.24)  -> 379.8 MB/s, 5.28 CPU-s/GB, 7.1 MiB
  B/A: throughput 1.059   CPU-s/GB 0.946   RSS 1.281
  重跑同一形状: A 358.1 MB/s / 5.53 / 5.4 MiB  B 363.2 MB/s / 4.82 / 6.9 MiB  -> 1.014 / 0.872 / 1.279

1 conn, 32 MiB, 6 轮
  A 387.6 MB/s 2.56 CPU-s/GB 2.8 MiB      B 392.2 MB/s 2.24 CPU-s/GB 2.9 MiB   -> 1.012 / 0.875 / 1.051
```

**判决（按本量具自己的标准，逐轮数值都已列出）**：**每字节 CPU 是明确的赢**（16 连接两次 0.946 / 0.872，1 连接 0.875，方向一致，量级 5~13%）；**吞吐是“不劣、略优”**（1.012 / 1.059 / 1.014，两次 16 连接里逐轮 3 胜 3 负、比值中位 ~1.03，按半 IQR 判据**判不出 RESOLVED**）；**代价是 RSS**（1 连接 +5%，16 连接 +28%：5.4→6.9 MiB，来自 `scratch` 64 KiB 加 `wire` 容量；绝对值仍比 Xray 的 29 MiB 小 4 倍以上）。

**为什么保留**：CPU/字节在三个形状上一致下降，吞吐在三个形状上都不变差 —— 正是“每趟搬多少”这条假设预测的方向（原来那条“读一条记录就回一次 socket”的形状被解掉了）。**但不把它写成吞吐的胜利**：本量具在负载 7.6 的机器上分辨不了 1~6%。

**本轮的两条自伤（都是新测试当场抓的）**：
- 第一版 `read` 在 `Bytes` 之后落到守卫 `if pos > 0 { return Ok(pos) }` 上 ⇒ **一次 read 只交一条记录**（`a_read_hands_back_every_record_that_has_already_arrived` 断言 8004、实得 8000）。
- 修掉之后又反了：`Bytes` 之后直接落到 `fill` ⇒ 缓冲区里还有记录却去问 socket，`EAGAIN` 把**刚解好的整批丢掉**（同一个测试于是报 `WouldBlock`）。正解是 `Bytes → continue`，只有 `NeedMore` 落 `fill`。⇒ **批量循环必须把“再解一条”与“去问 socket”分开。**
- 那条测试能站住，是因为它**等 `FIONREAD` 计数到齐**（`delivered()`）而不是睡一个猜的毫秒数：TCP 是流，“两条都到了”得由内核计数来证。

#### 原版的并发形状（下一轮的输入，同一轮取证）

- **不是每流一线程**：所有流挂在同一个**串行 GCD 队列**上（`sub_1000B8218` `dispatch_queue_create("lwip.global.queue", 0)`，单例 `qword_100801578`；`-[DLWTcpSocket initWithDelegate:delegateQueue:socketQueue:]` 传的就是它），lwIP 在同一线程里直调，没有 `pthread_create`/`tcpip_thread`，也没有 worker 上限。
- **没有真实 socket 的 `TCP_NODELAY`**：全库 `setsockopt(TCP_NODELAY)` 0 命中；Nagle 是在 pretend-TCP 的 pcb 上关的（`acceptTcp:`/`connectPcb:` 都做 `pcb->var13 |= 0x40`，同表 0x80 = `TF_NAGLEMEMERR`）。真实 socket 只设 `SO_REUSEADDR`/`SO_NOSIGPIPE`/`SO_LINGER`，**没有** `SO_SNDBUF`/`SO_RCVBUF`。
- 含义：我们是**每连接一线程**（`poll_pipe`），16 连接下的结构性差距在这里；而原版用串行队列 + lwIP 回调，**每趟没有 poll 系统调用**。§8b-13 已实测过“共享 poll 集的 worker 池”不是答案（每趟固定开销），所以下一轮要问的是**“能不能不 poll”**（回调/超时驱动），而不是“换谁 poll”。

### 8b-18. 第三个方向（**Nagle**）：没赢，已撤回

线索是“与参考实现的不对称”：**Go 的 `net` 给每条连接都设 `TCP_NODELAY`**（Xray/sing-box 因此默认关 Nagle），而 Rust 的 `std::net` 不设，我们的中继也**从未设过**（`grep -rn set_nodelay core/src/` 0 命中）；原版引擎则在其 pretend-TCP 的 pcb 上带 `TF_NODELAY`（§8b-17）。代理的一趟可能以“半段写”结束，而 Nagle 会把那段尾巴压到对端 ACK 之后 —— 按这个理由，在 `Relay::new` 里给两端各设一次（设在与 TLS/WS 层同一张 TCP socket 的 raw fd 上）。

A/B（16 连接、32 MiB、6 轮；A = 上一版 HEAD、B = 加 Nagle）：

```
  A   366(4.48) 335(5.34) 383(5.22) 376(5.42) 363(5.00) 345(3.40)  -> 364.2 MB/s, 5.11 CPU-s/GB, 6.7 MiB
  B   367(4.80) 355(5.66) 351(5.58) 326(5.48) 351(5.46) 395(4.82)  -> 353.3 MB/s, 5.47 CPU-s/GB, 6.7 MiB
  B/A: throughput 0.970   CPU-s/GB 1.070   逐轮 3 胜 3 负（比值中位 ~0.985）
```

**没赢（略负、按门限未判定），已撤回**（`io_util.rs` 回到 HEAD）。这与本量具的分辨率一致：我们一次写大多是整段（32 KiB 级），尾巴很快被下一趟写推走，Nagle 在这条链上几乎没有机会咬人；而它确实能给**小写**场景省一个 RTT —— 所以这不是“Nagle 无用”，而是“在这条链上量不出来”。

**顺带记一个环境坑（省下下一轮的半小时）**：这台机器上 `getsockopt(IPPROTO_TCP, TCP_NODELAY)` **读回来是 4**（刚设成 1 的 socket 也一样；连 python 的 `socket` 模块都给同样的答案 ⇒ 是平台/VM 的回答，不是调用写错）。所以“设了再读回来断言”的测试在这里测的是 VM 而不是代码 —— 这条改动只能靠 A/B 判，探针留在过程里、**没有留成一个假绿测试**。

### 8b-19. 计数器把“每趟一次读配一次写”照出来：一趟填满缓冲、一次写交出去（**已保留：16 连接 +12.8%**）

这一轮先取证再动手。`scripts/bench.sh` 加了两个旋钮（`TMP=<dir>` 指定工作目录、`KEEP_TMP=1` 跑完不删），于是内核自己的计数器可以留在 `$TMP/sc_<conns>.log` 里读。16 连接、32 MiB、`SHADOWCORE_RELAY_STATS=1` 下，**每一条连接**的形状是：

```
[relay] a->b 0 KiB, 4 reads (avg 21 B), 1 writes => 60963.7 syscalls/MiB
      | b->a 32768 KiB, 2209 reads (avg 15189 B), 2109 writes => 134.9 syscalls/MiB
      | 2213 passes, 104 polls
```

三条读数：
1. **一趟 = 一条记录**：2209 次读 / 2213 趟、平均 15189 B —— `io_util::step` 每趟只读一次，于是**每条记录付一次读 + 一次写**（134.9 syscalls/MiB，约一半是写）。
2. **poll 不是问题**：2213 趟里只有 104 次 poll（0.8 次/MiB）——“并发下 poll 太多”这个猜想在 socks 口径上被计数否掉了。
3. **每趟的 CPU 随线程数变贵**：32 MiB / 2213 趟、配 5.5 CPU-s/GB ⇒ 约 **83 µs/趟**；同形状 1 连接时约 37 µs/趟（2.4 CPU-s/GB）。每字节工作量没变，**每趟成本翻倍**，所以杠杆在“每趟付几次系统调用”。

**改动**（`core/src/io_util.rs` 的 `step`，一处）：读改成“**读到缓冲区满或第一次 would-block 为止**”，再把这批字节用**一次写**交给 sink；would-block 同时清 `readable`（保留 §8b-7 的门控语义）。这不是“等更多数据”（终止条件就是 would-block），而是“已经到手的两条记录不要分两次写”。

**A/B（`bench-ab.sh`，A = 上一版 HEAD、B = 本轮）**：

```
16 连接, 32 MiB, 6 轮
  A   393(4.48) 366(5.04) 351(5.52) 395(4.78) 283(5.38) 380(4.64)  -> 373.0 MB/s, 4.91 CPU-s/GB, 6.8 MiB
  B   432(4.36) 410(4.08) 374(3.72) 435(3.78) 380(4.26) 448(4.20)  -> 420.7 MB/s, 4.14 CPU-s/GB, 6.8 MiB
  B/A: throughput 1.128   CPU-s/GB 0.843   RSS 0.991     （逐轮 6 胜 0 负，比值中位 ~1.11）

1 连接, 32 MiB, 6 轮
  A   358(1.92) 496(1.92) 411(2.24) 490(1.92) 460(1.92) 476(1.92)
  B   473(1.92) 487(1.92) 471(1.92) 440(1.92) 386(1.92) 370(2.24)
  B/A: throughput 0.973   CPU-s/GB 1.000   RSS 0.957     （逐轮 3 胜 3 负，比值中位 ~0.94）
```

**判决**：16 连接**六轮全胜、吞吐 +12.8%、每字节 CPU −15.7%** —— 这是本轮唯一被判定的赢。1 连接**每字节 CPU 完全相同**（两边都是 1.92）、吞吐中位 −3% 且逐轮 3 胜 3 负（本量具判不出）。代价的来源也清楚：低并发时第二次读常常打到 `EAGAIN`，于是每条记录多付一次读系统调用 —— **同一个改动在一个形状上赚、在另一个形状上略亏**，与 §8b-12 那次（同一优化在两种循环结构下一个 +15.9%、一个 −12%）是同一类事实。

**下一轮的首选**（把它变成两全）：让“要不要再读一次”**自适应** —— 给方向加一个“第二次读命中率”的小计数，老打空就退回一趟一读，命中就继续填：16 连接拿批、1 连接不付空读。

**同口径三方复测（新代码：16 连接、32 MiB×4 轮、配对比值）**：

```
  paired  ShadowCore / Xray   throughput 0.984 +-0.390   CPU/byte 1.122 +-0.158   -> CANNOT TELL（两边带子都触到 1.0）
  paired  sing-box   / Xray   throughput 0.934 +-0.372   CPU/byte 1.324 +-0.111
  行：direct 1189.4 +-25.0%   ShadowCore 385.5 +- 8.1%   Xray 393.1 +-19.7%   sing-box 364.8 +- 7.9%
```

也就是说：**16 连接的吞吐从 0.870 / 0.877 走到 0.984，每字节 CPU 从 1.424 走到 1.122**（这一格 Xray 自己的散布就有 ±19.7%，所以准确说法是“打平但未判定”，不是“赢了”）。

#### 改动后的计数器：机制确认（同口径，16 条连接聚合）

```
before  down 2209 reads (avg 15189 B) / 2109 writes (avg 15550 B)  各一次/趟
        per MiB: 135 syscalls, 69 passes, 0.8 polls

after   down 53993 reads (avg  9943 B) / 31699 writes (avg 16936 B)   512 MiB / 16 连接
        per MiB: 167 syscalls, 64 passes, 31 polls
```

- **写变大了**（15550 → 16936 B）且**写次数下来了**（每 MiB 66 → 62）——批处理确实在起作用；每 MiB 读到 1.7 次读才凑一次写。
- **趟数几乎没变**（69 → 64/MiB），但**轮询从 0.8 涨到 31/MiB**：以前把 socket 抽干后还会再试一次读，现在**抽干就直接清门控去等**——等待不是浪费。
- **系统调用总数反而多了**（135 → 167/MiB，读次数多了 52%、平均块小了），但吞吐/CPU 都更好 —— 又是“计数不等于快慢”（与 §8b-16 同一课）：这里真正变的是“每次写给对面多少字节”。

#### 并发扫描与上传方向（同一对臂，A = 上一版）

| 形状（32 MiB） | 吞吐 B/A | CPU-s/GB B/A | 备注 |
|---|---|---|---|
| 1 连接 | 0.973 / 0.935（两次） | **1.000 / 1.000** | 逐轮 3胜3负；两次跑的吞吐互相矛盾、CPU 完全一致 ⇒ **判不出** |
| 8 连接 | 1.007 | **0.952** | 收益随并发长出来 |
| 16 连接 | **1.128 / 1.044**（两次） | **0.843 / 0.938** | 六轮那次 6 胜 0 负 |
| 16 连接、上传 | 1.024 | 1.054 | 中性偏好，未判定 |

**为什么不加“自适应回退”**：本来的计划是给方向加一个“第二次读命中率”计数，老打空就退回一趟一读（治 1 连接那一次空读）。扫描之后**没做**，因为：1 连接**两次跑的每字节 CPU 都是 1.000**（完全相同）——那个空读的代价在量具下根本不可见，而在这条每字节都要跑的路径上加状态、加分支，收益不可测、风险可测。若以后它真的显出来（比如真 TUN 口径里），修法已经写在上面这句里。

### 8b-20. 把 worker 池的两处每趟固定成本打掉：**从慢 19%/29% 变成打平（1.01 / 1.00）**

背景（§8b-13 的 ⏭）：池测出 1 连接慢 19%、16 连接慢 29%，当时的结论是“要翻案先打掉三处每趟固定成本，打完用 `bench_relay_shapes` 判：**pool/pipe ≥ 1.0 才接回默认**”。本轮做了两处，第三处经查不成立：

- ① **唤醒管道每趟都排空 → 只在 `poll` 报该 slot 有事件时才排空**：提交方“**先加计数、再写字节**”，所以不会漏唤醒（最坏情况是多跑一趟），池被 drop 时该 fd 会报事件，worker 仍能在同一条路径上 `Ok(0)` 退出。
- ② **每趟抢队列锁 → 先读 `AtomicUsize` 计数、非零才加锁**：计数只是提示（拿的那一趟仍在锁内重查队列），所以漏看一次提交只多花一趟；每趟因此少一次 `read` 与一次 `lock`。
- ③ “上一趟动过就跳过 `poll`”：**不需要** —— `drain()` 已经“排空到无进展”（§8b-13 那个挂死的修法），所以一趟之后本就没有东西可动。这条是文档里的旧假设，按代码现状**不成立**，记在这里以免下次又去实现一个无用的快路。

同一天两次 `bench_relay_shapes`（各 5 轮、两臂逐轮交替，括号是该档的最小-最大）：

```
run A:  1 conn  pool/pipe 1.01   (pipe 991-1590 / pool 1205-1308)
       16 conn  pool/pipe 1.00   (pipe 630-1173 / pool  889- 986)
run B:  1 conn  pool/pipe 1.07   (pipe 606-1307 / pool  877-1244)
       16 conn  pool/pipe 0.85   (pipe 512- 919 / pool  402- 806)   ← 这一轮机器本身在抖
```

⇒ **打平（不再是落后），而且逐轮散布明显更小**。当时留下的问题是“池的主张在十六以上，而那个点量不了”，并把原因记成“量具在 64 连接崩”。

**本轮把 64 连接量出来的过程（三次假设，前两次都错）**：

1. 先猜“夹具的 fd 耗尽” → 实测本机 soft/hard 上限是 `1048575 / unlimited`，**不是**。同时给夹具加了两处改动（保留）：`raise_fd_limit()`（无害且应在，量具本来就该自己拿够描述符）、以及**不再吞错**——`poll_pipe` 的 `Err` 之前被 `let _ =` 丢掉，现在打印；写端 `write_all` 失败会带上 errno 与已写入字节数。
2. 再猜“继电器在 64 连接下提前关连接” → 打印出来是 **`writer: No buffer space available (os error 55)` = `ENOBUFS`**，在写入 7471104 / 8388608 字节时。也就是 **64 × 8 MiB 同时在线把这台 VM 的 socket 缓冲/mbuf 池打满**，跟继电器、跟池都无关。
3. 改法：**最高那档改用更小的每连接载荷**（1 MiB / 条，总装载 64 MiB），同一个形状、八分之一的缓冲需求。

**64 连接的结果（同轮交替、5 轮）**：

```
 1 conns: pipe  994.0 MB/s (667-1111)   pool  911.2 MB/s (611-1227)   pool/pipe 0.92
16 conns: pipe  818.0 MB/s (666-1112)   pool  795.3 MB/s (532- 897)   pool/pipe 0.97
64 conns: pipe  570.2 MB/s (485- 620)   pool  585.6 MB/s (550- 702)   pool/pipe 1.03
```

⇒ **池的主张没有被证实**：在它该赢的那一档只有 **1.03**（打平，但散布确实更紧：pool 550-702 vs pipe 485-620）；把五次运行放一起看，pool/pipe 在 **0.85~1.16** 之间摆。所以默认**不动**：当初判池不接受的标准是“≥ 1.0 才接回默认”，而“刚刚碰到 1.0 就打平”与当初那个极性 bug 一样是把判据当结论。这条线到此收口：池不再是退步（0.81 → ~1.0），它的价值是**更稳**，不是更快；要真赢，得从“不 poll”的形状去动（§8b-17 末）。

### 8b-21. 中继缓冲对齐原版的 64 KiB 窗口：**16 连接 +16.9%（8 轮全胜）/−20.6% 每字节 CPU**

依据（IDA，§8b-17）：原版给每条流的接收窗口就是 **64 KiB**（`_tcp_alloc` 把 `rcv_wnd` 置 `0xFFFF`、`tcp_recved` 封顶），而 `io_util::RELAY_BUF` 一直是**按 `pump` 的 32 KiB** 定的。批读（§8b-19）之后这个缓冲变成了**一趟能搬多少的上限**：32 KiB 一趟至多两条记录，64 KiB 可到四条 —— 所以把它对齐到原版那个数（`RELAY_BUF = 64 * 1024`）。

A/B（`bench-ab.sh`，A = HEAD、B = 本轮；同一运行内交替）：

```
16 连接、6 轮： A 473.9 MB/s / 3.67 CPU-s/GB / 7.0 MiB   B 490.2 / 3.56 / 8.5 MiB   -> 1.035 / 0.970 / 1.213
16 连接、8 轮： A 468.3 MB/s / 4.08 CPU-s/GB / 7.5 MiB   B 547.3 / 3.24 / 8.2 MiB   -> 1.169 / 0.794 / 1.100
                （逐轮 8 胜 0 负，比值中位 ~1.12）
 1 连接、6 轮： A 512.6 / 1.60 / 2.9 MiB                  B 500.1 / 1.60 / 3.0 MiB   -> 0.976 / 1.000 / 1.054
```

**保留**：16 连接两次都是正的（+3.5% 与 +16.9%），8 轮那次**全胜**且每字节 CPU **−20.6%**；1 连接每字节 CPU **完全相同**（1.60 vs 1.60）、吞吐在噪声里（−2.4%）。代价是 **RSS +10~21%**（16 连接 7.0 → 8.2~8.5 MiB）——这是我们把守的维度，但绝对值仍比 Xray 的 29 MiB 小 3.4 倍以上，而这一格换到的是每字节 CPU −20%。

### 8b-22. 第四个方向（socket 缓冲）：**明确退步，已撤回**（而它顺带解释了原版为什么不设）

线索与 §8b-21 同族：那条是把**我们的中继缓冲**对齐到原版那 64 KiB（+16.9%），于是问“两端 **socket 缓冲** 要不要也放大”。原版在真实 socket 上**不设** `SO_SNDBUF`/`SO_RCVBUF`（IDA 全库无命中），我们此前也不设；这次试着在 `Relay::new` 里对两端显式设成 256 KiB。

A/B（A = HEAD、B = 显式 256 KiB；同轮交替）：

```
16 连接、6 轮： A 549.1 MB/s / 3.68 CPU-s/GB /  7.4 MiB   B 509.8 / 7.16 / 13.4 MiB   -> 0.928 / 1.946 / 1.824
 1 连接、6 轮： A 593.3 / 1.28 / 2.9 MiB                  B 643.7 / 1.28 /  3.1 MiB   -> 1.085 / 1.000 / 1.065
```

**16 连接下三个维度全输**：每字节 CPU 几乎**翻倍**（1.946）、RSS **+82%**、吞吐 −7%，已撤回（`io_util.rs` 回到 HEAD）。原因也说得通：在 Darwin 上**显式设置这两个选项会关掉内核的自动调优**（把缓冲钉死在我们给的数上），而自动调优本来就比一个固定值聪明；另外为了让缓冲真的拿得到，内核把 32 个 socket × 256 KiB 的缓冲内存记到了我们进程头上（RSS 7.4 → 13.4 MiB，约 190 KiB/socket）。

**这也回答了原版为什么两处调用都查不到**：lwIP 的窗口是它自己实现的接收窗口，真实 socket 交给系统——它不是“漏了”，而是**不设更好**。这条与 §8b-18（Nagle）同类：**参考实现没做的事，先当成“可能有理由”，不要当成“它会更好”。**

### 8b-23. 剩下的头部空间在哪（以及不在了）——给下一轮的定位

这一节是把本会话的账算到能接着干的程度，包括一条**自我纠正**：

1. **“不 poll 的形状”降级：我们的计数器不支持它是杠杆。** §8b-17 末把它列为下一轴（依据：原版是单串行队列 + lwIP 回调、每趟零 poll 系统调用）。但 16 连接下的实测是 **polls 0.8~31 次/MiB，而系统调用共 167 次/MiB**（§8b-19）—— 把 poll 全部免掉也只动得了一小角；而 worker 池（共享 poll 集）已经把每趟固定成本打到**打平**（§8b-20）。所以这条要么改“原版不需要 poll 是因为它的事件来自 lwIP/GCD，不是因为它省了系统调用”，要么就放下：**先看计数器，再谈形状**。
2. **头部空间在三处，而不是在 socks 形状的循环里**：
   - **F9 真 TUN**：仍未跑（需 root）。它是唯一能让原版引擎进表的量具，也是唯一能量到 `tunnel.rs::service()` 那条路径的器具（那个路径没有 SOCKS 口径的替代品）。
   - **上传方向**：§8b-15 里对 Xray **+25%**，但对 sing-box **−26%**（同样的 AB 机制，`UPLOAD=1`）。这是唯一一个“对手比我们快”的方向。
   - **超过 64 连接**：本机量不了（`ENOBUFS`，§8b-20），不是我们或池的问题。
3. **如果还要从数据面找，证据指向的是“每字节的系统调用数”而不是并发现象**：16 连接下 167 syscalls/MiB ≈ 105 读（平均 9943 B，受**对端帧大小**限制，不归我们管）+ 62 写（平均 16936 B，**归我们**）+ 握手的零头。所以下一个可动的地方是 **发送粒度**与 **`fill` 那一趟 `scratch` → `wire` 的拷贝**（每一次读都多拷一遍；要真去掉得把 `wire` 当读目标，需自己管理窗口/剩余量，是一处有窗口不变量的改动，不要顺手改）。
4. **量具自己也有账**：跨运行的绝对值一概不可比（今天 `direct` 在 1065~4389 MB/s 之间摆，负载 7.6~11.9）；只有同运行内的比值与逐轮序列能当证据。这一条已经用一次被污染的 1 连接三方跑验证过（那次没写进文档）。

### 8b-24. 上传方向：唯一“对手比我们快”的一格，以及第一次尝试为什么分裂

先把位置量到当前代码上（`UPLOAD=1`、16 连接、32 MiB×6 轮、轮转+配对）：

```
   conns  direct             sing-box           Xray                ShadowCore
      16   2380.1            546.8              508.7               450.5   MB/s
  CPU-s/GB                  3.47               2.77                5.36
  paired  ShadowCore / sing-box   throughput 0.807 +-0.071   CPU/byte 1.499 +-0.153   -> 两条都 RESOLVED
```

⇒ 上传是**唯一一条被判定的“我们更慢”**（对 sing-box 慢 19%、每字节 CPU 多 50%），也是剩下的最大单项差距。

**计数器先说清了形状**（同样的 16 连接、512 MiB，`SHADOWCORE_RELAY_STATS`）：

```
  a->b  reads= 8420  avg 63761 B   writes= 99081  avg 5418 B      <- 上传方向
  b->a  reads=   96  avg     0 B   writes=    32  avg    0 B      <- 只有请求与 ACK
  syscalls/MiB 210   passes/MiB 130   polls/MiB 113
```

**一次读拿走 64 KiB（正好是我们的中继缓冲），但平均每次写只进去 5418 B、写了 99081 次**：因为 `SsStream::write` 一次只封**一条**记录（`min(buf.len(), 0x3FFF)`）便立即推 socket，于是一个 64 KiB 的缓冲区要付 4 次封、4 次 socket 写、以及调用方排空循环的 4 趟。原版的单位是“所有待处理字节”（`v9 = ceil(len/0x3FFF)`，§8b-4）。

**尝试：一次封完（+ 一条测试钉住“40 KiB 出来是三条记录、且能完整解回”）**：

```
UPLOAD=1, 16 连接、6 轮： A 335.9 MB/s / 6.09 CPU-s/GB / 7.6 MiB   B 365.9 / 5.14 / 6.5 MiB  -> 1.089 / 0.844 / 0.850
UPLOAD=1,  1 连接、6 轮： A 261.4 MB/s / 2.88 CPU-s/GB / 2.8 MiB   B 217.2 / 3.84 / 2.8 MiB  -> 0.831 / 1.333 / 0.978
```

**分裂：16 连接赢（+8.9%、每字节 CPU −15.6%），1 连接输（−17%、每字节 CPU +33%，六轮里 CPU 每一轮都更差）⇒ 已撤回**。

**机制，以及为什么这正好印证 IDA 那条**：原版封完所有待处理字节后，**写出是切片的**——`-[DLWTcpStream sendPendingData]` 在 `pendingData > 0x2000` 时按 **4096** 字节逐片写（§8b-4），也就是说它**不把一大块密文交给传输层**。我那版“封完整块推”丢掉了这个约束：1 连接下 socket 是瓶颈，队列会涨到百 KiB 级，每次 `flush` 都把一个大队列拷向一个吞不下的 socket ⇒ 每字节 CPU 从 2.88 涨到 3.84。16 连接下瓶颈在继电器侧，少几次系统调用就赢——两个形状的瓶颈不同，所以同一个改动一赢一输。

**下一轮怎么做（已经写清）**：把“封多少”与“往外写多少”分开限住——封的批不超过 N 条（N=2 起步），并且**用“队列不超过一条写入的预期量”来限住积压**（1 连接下输就是因为队列涨到百 KiB 级、每次 flush 都白拷一遍）；验收要用**两个形状同时成立**（16 连接与 1 连接都要 ≥ 1.0），因为上传这条线上已经连续两次出现“单形状赢”。

⚠️ **一个不要跟着照抄的地方（先写下来）**：原版把写出切成 4096 字节，**不能**直接搬到真实 socket 上当处方——它的“传输层”是它自己的用户态栈（lwIP），在那里“写”是拷进 pbuf，切片是**它的缓冲池策略**，不是系统调用策略；在我们这里按 4096 切反而把系统调用数乘上去。它的可借鉴之处是“调用单位 = 所有待处理字节 + 有界写出”，而不是那个具体数字。

### 8b-25. 上传线的两次后续尝试都输了 —— 写清“差距不在哪儿”

§8b-24 把 N=2 写成了“下一轮怎么做”，本轮先把它跑完，再试了另一个假设：

**① 封的批限到 2 条（`BATCH = 2`）**：16 连接 **1.032 / 1.056**（吞吐微正、每字节 CPU +5.6%），1 连接 **0.977 / 0.909**（吞吐微负、每字节 CPU −9%）。逐轮都是 3 胜 3 负。⇒ **它把 1 连接那格修好了，同时也把 16 连接那格的收益丢掉了，变成两格都持平** —— 没有可判定的收益，按纪律**不保留**。结论：合并写出的收益与代价全在“**一次 socket 写多大**”这个二值选择上（N=1 ↦ 16 连接输、N=全部 ↦ 1 连接输），**中间没有地板**。

**② 明文侧聚合（凑满一条记录才封，`flush` 时封尾）**：假设是“计数器说我们平均每次只封 5418 B，而 sing-box 不会”，于是把不足一条记录的写入攒起来。结果**两个形状都输**：16 连接 **0.941 / 1.081 / RSS 1.076**（逐轮 1 胜 5 负），1 连接 **0.860 / 1.150 / RSS 1.147**。

**为什么输**：攒着不发就是**把数据压在本地**，而 `flush` 只在一趟结束时发生（`advance` 末尾），于是一趟里攒下的那半条记录要等到下一趟（含一次 `poll`）才出去 —— 上传方向因此**每 16 KiB 停一次**。这与①合起来说明：**“记录太小”不是上传差距的原因**（否则攒大应该更快），而延迟是实打实的代价。

**上传线已被排除的（全部有 A/B 数据）**：写侧门控（§8b-16，−8.9%）、封批=全部（§8b-24，一赢一输）、封批=2（本轮，两格持平）、明文聚合（本轮，两格全输）。剩下的 可疑处是**密码/CPU**本身（上传每字节 5.04 CPU-s/GB 对 sing-box 3.47）与我们在这 条路上的**每趟结构**；但四次尝试都没打到它，**再动之前先拿 `sample` 把上传路径的栈抓一次**（§8b-24 的教训：先取证再动手）。

### 8b-26. 16 连接那一格重新出数，并把“worker 数”这条候选**用量具打死**

本轮先把 G4 那格重新称一遍（`SIZE_MB=32 RUNS=3 CONNS_LIST="1 16"`，同一次运行内三方）：

| | ShadowCore | Xray | sing-box |
|---|---|---|---|
| 1 连接 吞吐 | **861.8 MB/s** | 717.9 | 716.7 |
| 1 连接 每字节 CPU | **0.96** | 1.92 | 1.60 |
| 16 连接 吞吐 | 570.6 MB/s | **630.9** | 575.6 |
| 16 连接 每字节 CPU | 3.02 | 3.04 | 4.22 |

**同轮配对**（只信配对，不信绝对值）：1 连接 `Xray/我们 = 0.806 ±0.172`（RESOLVED，我们快 ~19%，**每字节 CPU 只有对方一半**）、
`Xray/我们 吞吐` 在 16 连接是 `我们/Xray = 0.904 ±0.069`（**RESOLVED：我们慢 9.6%**），而**每字节 CPU 是 `0.993 ±0.151`（持平，不可判）**。
对 sing-box：16 连接吞吐 0.9%（不可判）、每字节 CPU 我们少 28.4%（RESOLVED）。

**结论（口径收紧）**：16 连接那格不是“多花了工作”——**每字节 CPU 已经与 Xray 相同**（会话开始时是 1.424，多花 42%），差的 9.6% 是**吞吐**，
即同样的工作下我们让管道空着的比例更高。这把嫌疑从“密码/拷贝”收窄到**调度/等待**。

**被否定的候选：把 worker 数从 4 提到 8（本机 8 核）**。`relay_pool.rs` 的注释里写着“`SHADOWCORE_RELAY_WORKERS` 就是量具”，
但翻遍 §8b 找不到“更多 worker 会不会更好”这条数据 —— 而它恰好能解释“同样的 CPU、更低的吞吐”。于是把 `default_workers()` 改成
`min(核数, MAX_WORKERS)`，用 `bench-ab.sh` 在**同一次运行内** 16 连接交替两臂（`SIZE_MB=64 RUNS=6`）：
**吞吐 B/A = 1.005、每字节 CPU 1.000**（逐轮 3 胜 3 负）。⇒ **一条水平的线**，按纪律**不改**（`WORKERS` 留在 4，并把这条否定结果写回源文件注释里，免得下次再试）。
旁证：同一次自比自的对照（A=B=baseline）读出 1.016 / 1.383 —— 这台机器上**每字节 CPU 的噪声比要测的效应还大**，所以这一格的结论只能来自同轮配对。

**因此剩下的是**：`sample` 在本环境里跑不起来（权限/`dtrace` 被挡），下一次取证只能走**进程内计数器**（`SHADOWCORE_RELAY_STATS`：每趟的 syscall/读/写/等待计数），
用它回答“并发下每字节到底多做了几次 `poll`”；在那之前不建议再改热路径（§8b-24 的教训）。

### 8b-27. `SHADOWCORE_RELAY_STATS` 下的 16 连接：**每 MiB 叫了 213 次系统调用**

把 §8b-26 说的那件事做了：用与 `bench-ab` 同形的下载场景（16 连接 × 64 MiB，sing-box 做 SS 服务端），
开着 `SHADOWCORE_RELAY_STATS` 跑完，再从 16 条 relay 的 `Drop` 行里汇总（脚本临时，跑完即删）：

| | 值 |
|---|---|
| 过完的字节 | 548.3 MiB（两个方向求和；本次 harness 的记账） |
| 读 + 写 | 36929 + 43823 = **80752 次** |
| poll | 35944 次（65.6 次/MiB），`passes/poll` 1.27 |
| **合计** | **约 213 次系统调用/MiB** |

**对照地板**：一次 64 KiB 读 + 一次 64 KiB 写就是 32 次/MiB —— 我们在**地板的 6.6 倍**上。
两个具体形状：（1）**读回得短**——下载方向的读没有一次真的拿到 64 KiB（`RELAY_BUF` 是 64 KiB，但一趟能读到的就是来了多少）；
（2）**poll 很多**：65.6 次/MiB，即每 ~16 KiB 就要问一次内核。

**但要说清楚它为什么不是“已找到的病因”**：§8b-26 已经量到**每字节 CPU 与 Xray 持平**。若这 6.6 倍是白花的，CPU/字节应该明显高于对方。
所以更可信的读法是：**两边都在做差不多次数的短读短写**（Xray 也是 `read`/`write` 到 `net.Conn`），213/MiB 是这类中继的常态而不是我们的缺陷；
真正的差异仍在“同样的工作让管道空着的比例更高”（§8b-26）。

**这一格此后的边界（写给下一个动手的人）**：`sample` 在本机不可用，计数器说“次数”但不说“时间”；
若要把这一格推到可判定，得先把量具补齐（能采到栈，或把计数器加进“每趟花在 syscall / AEAD / 拷贝”三档），
**否则任何改动都只是换一个形状去赌**——这正是 §8b-18/22/24 三次否决的成因。

### 8b-28. 上传那格的差距**拿下来了**：三处每趟固定成本，两个形状同时成立

§8b-27 的“量具不够”结论有一个例外：计数器虽然不说时间，但它能判定**一趟里做了多少次 syscall**，
而 §8b-24 已经量到上传方向每 MiB 要叫 **210 次**系统调用（读 8420 次拿走 64 KiB、写 99081 次每次只进去 5418 B）。
于是这一轮不再猜假设，而是把三条“每趟都付一次”的成本逐条拿掉：

1. **`interest()` 在一趟装不进时仍要 `POLLIN`。** 那条方向读不动（`leftover() >= RELAY_BUF`），但描述符
   还有数据，`poll` 于是**每次都立刻返回**——一趟什么都没动，下一趟再问。`step` 的读条件
   （`leftover() < buf.len()`）和内核对读就绪的定义在这里被拆开了。改成与 `step` **同一个条件**后，
   把循环叫醒的变成**下游变可写**，而这正是它该等的那个事件。
2. **每趟都拿一次写系统调用去重新发现 socket 还是满的。** 现在每个方向自记 `writable`（初始化乐观、
   被 `Ok(0)`/`EAGAIN` 清掉、由 `POLLOUT` 置回），`advance` 里的 `flush` 也一并门控——
   而 `poll` 在“还有字节要发”时本来就请求 `POLLOUT`，所以等待是免费的，不是丢事件。
3. **`SsStream::write` 一次只封一条记录就推 socket**（§8b-24 实测：每次写平均只进去 5418 B）。
   改成**把调用方交来的字节全部封完再推一次**——而队列天然有界，因为队列非空时下一次调用是**拒绝**
   （`Ok(0)`）而不是继续封，所以积压最多是“一条写入的量”，正是 §8b-24 末要求的那条不变量。

**第 3 条单独上过并被打回（§8b-24：16 连接赢、1 连接输）**，原因当时也写清了：`flush` 不受门控时，
1 连接那边每一趟都把涨到百 KiB 级的队列拷向一个吞不下的 socket。**第 1、2 条正是它的前提**；
这也是为什么这次的验收必须是两个形状同时成立。

同一轮把 §8b-22 判定过的那条（显式设 socket 缓冲）又顺手看了一眼，**没有保留**——下面的数
据里不含它。

**A/B 的对手是量具本身**（同一运行、1 与 16 连接、`UPLOAD=1`、64 MiB×5 轮）：

```
                    吞吐 MB/s              CPU-s/GB                         
  1 连接  ShadowCore   456.0   Xray   383.9   sing-box 519.1   |  1.12  2.08  2.08
 16 连接  ShadowCore   576.7   Xray   557.2   sing-box 575.9   |  1.68  2.25  2.56

  CPU/byte 16 连接：ShadowCore vs Xray  25.3% apart, reach +-0.49 -> RESOLVED
                    ShadowCore vs sing-box 34.4% apart, reach +-0.31 -> RESOLVED
  吞吐 1 连接：ShadowCore vs Xray 15.8% apart -> RESOLVED（快）
  吞吐 16 连接：与两个对手都在噪声里（0.1% / 3.4%，本样本量判不出）
```

**本轮开始前的同一场景**（同一个 harness，同一天，`RUNS=5`）：
`1 连接 458.3 MB/s / **1.92** CPU-s/GB`、`16 连接 538.5 MB/s / **4.58** CPU-s/GB`，
`我们/Xray` 配对 **0.691 吞吐 / 0.696 每字节 CPU，两条都 RESOLVED**——也就是两格都输。
所以这轮的账是：**1 连接每字节 CPU −42%、16 连接 −63%**，吞吐从“输 31%”走到“与两个对手持平”。

**每 MiB 的系统调用同时落到地板上**（`SHADOWCORE_RELAY_STATS=1`，每连接 64 MiB）：

```
         reads          writes        syscalls/MiB     passes     polls
  1 连接  1029..1044     1064..1127    33.4..34.6       1198       92
 16 连接 1084..1091     1098..1133    34.1..34.7       1213..1283 108..146
```

对照 §8b-24 的 16 连接：**写 14314 → 1110（−92%）、poll 9149 → 146（−98%）、passes 10215 → 1283（−87%）**。
地板是 32 次/MiB（一次 64 KiB 读 + 一次写），我们现在是 **34**——读 16 + 写 17，`写/读` = 1.05，
也就是**一次读配一次写**，中间那 8 次没了的全在“一趟的固定成本”里。

**同一个构建顺带把下载方向也量了**（同一轮、无 `UPLOAD`）：`1 连接 773.4 MB/s / 1.12`、
`16 连接 576.8 MB/s / 2.38`（Xray 364.0 / 2.41、sing-box 540.0 / 3.22）——
16 连接吞吐对 Xray **RESOLVED 快 36.9%**，每字节 CPU 与 Xray 持平、比 sing-box 低 26%。
§8b-27 把“每趟问一次内核”定为常态，这一节说明它不是：**它是我们那个循环的行为，不是 TCP 的行为。**

### 8b-29. mux 连接池：管理器、组、会话、每个流一个 socket

U5 里最后一个未做的大件。结构是 IDA 拆出来的（`DLWMuxManager` 及其邻居）：

| 引擎 | 职责 | 本内核 |
|---|---|---|
| `DLWMuxManager`（单例）| `nextStreamId`（`u16`，从 1 起，**按连接**递增，不是按会话）、`connections` 字典 | `mux_pool::Pool` 的 `next` |
| `DLWMuxSessionGroup` | 以 `server.uuid` 为键的会话表 + `reuseTimes`/`maxReuseTimes` + 空闲回收 | `Pool::sessions`、`with_reuse`、`IDLE` |
| `DLWMuxSession` | 一条节点连接 + smux；`-[DLWMuxSessionGroup sessionWithServer:]` 选一个 | `mux_pool::Session` |
| `DLWMuxSocket` | 每个流一个**长成 socket 形状**的对象，`connectWithAddress:` 只分配一个流 id | `MuxStream`（`UnixStream::pair()` 给 relay 一个真 fd）|

**两处用 IDA 纠正过来的细节，都不是猜的：**

1. **地址在流的头几个字节上，不在 `SYN` 里。** `-[DLWTrojanBackend generateMuxData]` 造的是
   `[0x01|0x03] + wa_address`（`sub_1000C1C14` 写 `wa_address`，datagram 时首字节是 `"\x03"`，
   否则 `"\x01"`）；而它唯一的调用者是 `-[DLWTrojanBackend backendHandshake]`，那里
   `server.supportsMux` 且 `server.mux` 时它**替代** `generateAuthData`——也就是成为**流的首批数据**。
   帧层正好也这么认为：`mux::parse` 对带载荷的 `SYN` 直接报错。
2. **`-[DLWMuxConnection connectWithServer:address:]` 只把会话 id 设成 `server.uuid`**，然后回调
   `muxConnection:didReadAddress:server:` 让管理器去组里挑会话——所以 “挑哪条会话” 是**组**的事，
   与流本身无关，这也是本内核把 `Pool` 和 `Session` 分开的理由。

**验收**（`core/src/mux_pool.rs`，3 个单测）：两条会话在一条真 TCP 连接上，一条流按地址开出去、
双向收发、半关闭接到 EOF；池对两条流只拨一次、到 `maxReuseTimes` 才拨第二次（用**拨号计数**证，
不是计时）；地址块的 IPv4/域名/IPv6/datagram 四种形状往返。

### 8b-30. mux 接进配置：`mux=1` 一个池，不能接的按名字拒

`core/src/backend/mux.rs` 把 §8b-29 的机制接到配置文件上，三层东西：

1. **一个节点一个池，而且是全局的。** 引擎的 `+[DLWMuxManager sharedInstance]` 是单例，`groups` 按
   `server.uuid` 归档；本内核的节点没有 uuid 字段，所以键由“能区分是哪个节点”的字段拼成
   （`type|host|port|凭据|method|tls|obfs`），`pool_for` 就是那个字典。两个配置项写上同一个节点 ⇒ 共用一个池。
2. **magic 地址是“要一条 mux 连接”的说法。** 包装层只是用 `v1.mux.cool:666` 去调下层后端——
   `backend/vmess.rs` 的 `xudp_target` 把这个名字变成 `command=Mux`（`Vmess` 与 `VLESS` 共用它，
   所以把它改成 `pub` 并加了注释），协议怎么拼由后端自己决定，不是这个文件。
3. **哪些节点能被包装**取自 `-[DLWServer supportsMux]`，但只回答本内核能兼现的那个窄问题：
   这个类型的后端会不会把 magic 变成 `command=Mux`。引擎的谓词里还有 `xtls`/`proto` 两个字段
   （那个 `Snell`+`proto==2` 的例外）本内核的节点描述没有，而其它类型（Trojan/SS/AnyTLS…）
   在这里也没有 mux **头**，所以一律 `not_here` **按名字拒**（静默降级会看起来像成功了）。

**验收**（`backend/mux.rs`，4 个单测）：包装层下第二条流不再拨后端（拨次计数）；`Registry::build`
在 `mux=1` 的 VLESS 上给出 `Mux` 后端、在 `Shadowsocks` 上给出含类型名的拒绝、并不给被拒的节点建池；
池键看“是不是同一个节点”（名字不算、端口算，`pool_for` 两次是同一个 `Arc`）；magic 地址与后端读的那个一致。

⚠️ **仍未做**：Trojan 自己的 mux 头（`backendHandshake` 用 `generateMuxData` 替掉 `generateAuthData`
的那个头还没还原）、`isSingleMode`/`isPoolMode`（AnyTLS/Snell）、HTTP/2 版同一管理器。


### 8b-31. `dns.lookup` 接上设备自己的解析器（而 `group.read` 的输入为什么还是空的）

U7 剩下那两个 ⚠️ 里的一个。`Entry` 本来就有一个 `Resolver`（`resolve_address` 用它把名字变成数据报的
目的地），所以接起来只要把它包成 `World::resolve`：

- **`World::resolve` 改成了 `FnMut`。** 原来写的是 `Fn + Send + Sync`，但那个解析器**会写缓存**——
  解析一次就为设备自己的客户端填一条答案（`dns_tunnel::Resolver::resolve` 最后是 `cache.insert`），
  所以“问一个名字”本来就是一次变更。用 `Fn` 只能让调用方去藏一把锁，是同一件事更差的接法。
  为此 `handle_with`/`dispatch_with` 收 `&mut World`。
- **A 与 AAAA 都问，顺序就是 `preferIPv6` 的意思。** 引擎是把 ip4 与 ip6 “找到就追加”并把用了哪种
  顺序写在回包里，所以这里也用排序而不是过滤回答偏好。（曾经想过两个闭包 A/AAAA，那就把“偏好”
  丢给了调用方。）
- **验收是端到端的**：`udp_entry::tests::a_control_lookup_is_answered_by_the_devices_own_resolver`
  ——一条真的 `dns.lookup` 控制报文走 `Entry::claim`，设备用自己的解析器问一个**本地 stub 上游**，
  回包里带真地址且 IPv6 在前。为什么必须真答一次：拒绝与答对在回包形状上完全一样（都是 answer
  消息），只有地址能把两者分开。控制层另有一条单测证 `FnMut` 的状态确实跟到了第二次查询。

写这个测试时踩到的：stub 回包的头部多写了两个字节（`nscount`+`arcount` 是 4 字节），解析器于是在
偏移 16 而不是 12 读问题，报“the label length 0x61 at 17 is not a length”——一个字节数错了会把
“答案不对”伪装成“名字不合法”。

⚠️ **仍未接**：`group.read` 的输入。引擎在消息到达时读 `allPolicyGroupResults`，而组是**隧道**的，
`Entry` 没有句柄；build 时拍个快照会在第一轮测速后就变旧。所以现在宁可回空字典。要接就是把
`Group::current()` 从隧道带到设备（`self.groups` 在 `tunnel.rs` 只有 5 处），而“活句柄”才是引擎的形状。


### 8b-32. `group.read` 接上活的分组（而不是快照）

U7 最后一个空着的输入。引擎那边没有选择：`-[DLWRuleManager allPolicyGroupResults]` 是在**消息到达时**
读那些组对象的，所以“build 时拍个快照”从一开始就不是同一个东西——第一轮测速之后它就是旧闻。

改法是把所有权换成句柄：`Tunnel.groups` 从 `Vec<Group>` 变成 `Arc<Mutex<Vec<Group>>>`（它就是
`tunnel.rs` 里那 5 处），设备通过 `Entry::set_group_source` 拿到同一个 `Arc`，归约（`Group::current()`
→ `{组名大写: 成员}`，没解出的组不写）发生在 `answer_control` 里，也就是消息到达那一刻。

两个借用上的坑，都写进了注释：

- `Tunnel` 里那些需要 `&mut self` 的方法（`probe_once`/`start_round`/`member_for`/`due`）先
  `Arc::clone` 再 `lock`，否则守卫借的是 `self`，后面那句 `&mut self` 就不成立。
- `Entry::answer_control` 里先读组再 `&mut self.resolver`，`&self` 与字段可变借用不能同时活着。

**验收**（`udp_entry::tests::a_group_read_answers_with_the_groups_as_they_are_now`）：一条真的
`group.read` 走 `Entry::claim`，先回 `PROXY=node-a`；把共享的 vec 换成另一个组之后**不重建设备**
再问一次，回 `OTHER=node-c` 且 `PROXY` 不再出现；没有组的设备回空字典而不是报错。第三条正是快照
实现会漏掉的那一条。

至此 U7 的四个 action 都在数据面上有真输入（`stats.read` 计数器、`group.read` 活分组、`dns.lookup`
设备自己的解析器、`tsnet.read` 如实点名缺 Tailscale）。


### 8b-33. mux 对真实 Xray：一个会话两条流，以及对出来的三个真 bug

§8b-29/§8b-30 把池和配置做完了，但它一直是**自己和自己对**——同一个仓库的两半在同一个帧布局上达成
一致，正是“共同误解”看起来的样子。这一段把它对到真对端上：`scripts/interop.sh` 新增
`=== mux (peer: Xray) ===`（复用 `vless` inbound + freedom outbound），测试拨**两次**：第二次只应是
同一个会话上的新 session id。

**第一次跑就抓到三个真 bug，三个都是“自己和自己跑会过”的那种：**

1. **帧层用错了。** 池用的是 `crate::mux`（smux：`[ver][cmd][len][sid]` + `UPD` 窗口），而那是引擎
   **KCP 那一路**的帧（`DLWKcpConfig.smuxver`）。VLESS/VMess 的 mux 帧是 `DLWV2rayFrame`：
   `-[DLWV2rayFrame marshal]` 逐字段写的是 `[u16 metaLen][u16 sessionId][u8 status][u8 option]`，
   `status == New` 时再 `[u8 network][port 2B][ATYP][addr]`，`xudp` 时再 8 字节 globalID，然后
   `[u16 载荷长][载荷]`；`-[DLWV2rayFrame appendTodata:offset:length:]` 把载荷按 **0x2000** 分片，
   每片自带一个 4 字节元数据的头。与 Xray 的 `common/mux/frame.go` 逐字段相同。所以池改成了这个帧层
   （`crate::xudp` 就是它，`Frame` 现在带 `session_id`/`network`）。
2. **mux 请求头不带地址。** Xray 的 `EncodeRequestHeader` 对 `RequestCommandMux` **不写地址**，而
   `DecodeRequestHeader` 看到这个命令就自己把目标设成 `v1.mux.cool`。我们原来把 magic 名字写在头里，
   于是节点把端口那两个字节（666）当成第一帧的元数据长度，日志回 `common/mux: invalid metalen 666`
   并关连接。VLESS 与 VMess 两处头部都改了，并用一条单测钉住“mux 头就是 19 字节、后面什么都没有”。
3. **空载荷的帧不带长度字段。** Xray 只在 option 位说“有数据”时才去读那段载荷（`meta.Option.Has(
   OptionData)`），所以一个没有载荷的帧（比如 `New`）**到此为止**；我们多写的那个 `0x0000` 被读成
   下一帧的元数据长度（0）——同样是关连接。编解码两侧都按 option 位对称改了。

还有一个只能在对端上看到的现象：对一个 **TCP** mux 流，Xray 会在连接**建立时**先发两个字节的
响应头，而我们的 `VlessStream` 本来就等着那两个字节，所以它们被驱动线程吞掉、恰好对了。反之，
分片、半关闭与驱动循环的细节也修了两处：`End` 帧不能一到就 `shutdown` 应用端（它常常与最后一批
载荷在同一次读里到，先关就把那几个字节剪掉了）；`New` 帧的地址在**元数据**里而不再是流上的头几个
字节，所以 `next_opened` 现在返回帧上的 target。

**验收**：`interop.sh` 的这一段——两轮 HTTP 请求都拿到 body（第二轮用的是同一个会话上的 id=2），
Xray 的日志只有 `accepted tcp:127.0.0.1:<origin>`，没有 `metalen` 错误。单测层面：`mux_pool` 的
3 条（两会话一跳一收 + 半关闭、池复用/到限新建、地址块四种形状）、`backend/mux.rs` 的 4 条、
`xudp` 的 9 条（含新钉住的“空载荷无长度字段”）。


### 8b-34. XUDP 对真实 Xray：一次就过，因为上一格已经把帧层碰对了

U6 里最后一个“未验”项。它的形状与 §8b-33 的 mux 段完全一样（Xray 当对端），但意义不同：mux 段是
**新代码**，而 XUDP 是**早期写好、单测自己对自己过**的那一路——所以它到底是“对的”还是“两半共享同一个
误解”，只有真对端能说。

`interop.sh` 新增 `=== xudp (peer: Xray) ===`：一个 python UDP echo 做源，规则
`IP-CIDR,127.0.0.1/32,PROXY` 把它的**地址**（不是名字，免得把 DNS 混进来）指给 PROXY，节点用
`udp=3` 配成 XUDP，测试发一条 `ping`、等 `pong` 回来。

**结果一次就过**——不是运气，而是因为 U6 与 U5 共用**同一个帧层**（`crate::xudp` 就是 `DLWV2rayFrame`
的普通形式），而那个帧层在 §8b-33 里已经被 Xray 碰对了三处（头部不带地址、空载荷无长度字段、
`[metaLen][sessionId][status][option][net][port][addr]` 的字段顺序）。XUDP 只是同一个帧在
`session_id = 0` + 8 字节 globalID 下的特例，`New` 帧带地址的那一条也早就写对了。

这也是一个值得记下的方法学结果：**一个格式只实现一次、两个调用方共用它，一次对端验证就交了两次学费**。
如果当初把“数据报帧”和“mux 帧”写成两份，这里会又踩一遍那三个坑。

**验收**：`interop.sh` 的 `=== xudp (peer: Xray) ===` 段（PASS）；单测层面 `udp_entry` 的
`xudp_carries_a_datagram_both_ways_through_a_node`（`#[ignore]`，由这一段驱动）与 `xudp.rs` 的 9 条。


### 8b-35. Trojan 的 mux：不需要另一个头，因为“要 mux”就是拨那个名字

上一次把 Trojan 列在“仍未做”里，理由是 IDA 那边只看到 `-[DLWTrojanBackend backendHandshake]`
在 `server.mux` 时拿 `generateMuxData` 替掉 `generateAuthData`，而那个头的外层认证部分不在语料里——
**不想猜**。这一轮把它当假设去验，结果假设不成立：根本不需要那个头。

理由是 Xray 自己给出来的：mux 服务是在**目的地地址**上分支的
（`common/mux/server.go` 的 `Dispatch`：`if dest.Address != muxCoolAddress { 给普通 dispatcher }`），
而与协议无关。所以“要一条 mux 连接”就是**拨 `v1.mux.cool`**：VLESS 用 `command=Mux` 说，Trojan 用
一个普通的 `CONNECT` 说。本内核的 `Mux::dial` 本来就是拿 magic 名字去调下层后端的，Trojan 的 `dial`
又本来就是 `CONNECT + 目标`——两者一遇就对了，一行代码没改。

改动只有两处声明：`supports_mux` 把 Trojan 加进去（并重写了那句注释：不是“列表里有谁”，而是
“这个后端会不会把 magic 名字变成开一条 mux 流”）；interop 段改成对 **VLESS 与 Trojan 各跑一遍**
同一个测试（凭据从环境变量来，因为一个是 uuid、一个是 password）。

**验收**（对真实 Xray，两种都 PASS）：
`PASS: two VLESS flows were streams on one mux session, and the body came back`、
`PASS: two Trojan flows were streams on one mux session, and the body came back`。

教训写下来：上一轮把“语料里没看到外层认证”当成了“这条路可能不对劲”，但那条路的判据在**对端的代码**里
（一行 `dest.Address != muxCoolAddress`），不在我们那份反编译里。**“没看到证据”与“有反面证据”是两回事**，
前者应该拿去用真对端验一验，而不是直接标成未做。


### 8b-36. VLESS-Enc：被拒的票据不再被重试——而这件事只能在第一次读做

计划里最后一条 VLESS-Enc 的缺口是引用实现的“0-RTT 票据被拒就重拨”。先把假设写清楚：票据被拒会表现在
`handshake()` 上，于是“在 dial 里重试一次”就行。**去量了一下，假设不成立**：

`resume()` 把 hello（iv + relay 段 + 两张封好的票据记录）写出去就返回 `Conn`，什么也不读——节点的
应答——那 16 字节的事件——是**第一次读**才到的（`Reader::owed(..., Owe::Random(16), ...)`，即
`Stage::Key`）。所以 dial 时刻**根本看不到拒绝**，也没有东西可重拨。

所以那件事落到了它唯一能落的地方：第一次读失败且当时还在 `Stage::Key` 时，把共享的票据格清空
（`Client.ticket` 现在是 `Arc<Mutex<Option<Ticket>>>`，恢复出来的 `Conn` 拿着它的一个克隆）。
效果与引用一致：**下一次 dial 是完整握手**，而不是拿一张节点已经不认的票据反复失败。为此没有
在 dial 里加重试循环（那只能重试“写 hello 失败”，与票据无关），“被拒”的错误标记也一并删了——
**写不出触发条件的代码就是死代码**。

**验收**（`backend/vless_enc.rs` 的 11 条单测里的两条新例）：

- `a_resumption_that_fails_its_first_read_drops_the_ticket`：种一张票据 → 对一个从不应答的 sink 做
  `handshake`（**成功**——那只是写）→ `has_ticket()` 仍为真 → 第一次读失败 → `has_ticket()` 变假。
  这条同时把“handshake 看不到拒绝”这个岔路口钉住了。
- `an_expired_ticket_is_not_resumed_from`：过期票据当场丢弃，随后的握手在 **handshake 里就失败**
  （完整握手要读 padding 长度）——而恢复的握手永远不会在那时失败，所以“有没有在这里出错”就是
  “用没用票据”的判据。


### 8b-37. KCP：两套不能互通的线格式，而本内核写的是 kcptun 那一套

上一轮把 kcptun 记为“缺块密码所以故意不做”。这一轮先问了一个更靠前的问题：`kcp.rs` 到底能不能对
Xray 的 mKCP（`streamSettings.network=kcp`）？答案是**不能**，而且原因比缺一个密码严重得多：

| | ikcp（`kcp` crate，本内核 `kcp.rs`） | v2ray / Xray mKCP（Xray `transport/internet/kcp/segment.go`）|
|---|---|---|
| conv | u32，**小端** | **u16，大端** |
| 字段 | `conv cmd frg wnd ts sn una len`，全部小端 | `conv cmd opt ts number sendingNext len`，除 cmd/opt 外全部**大端** |
| 开销 | 24 字节 | **18 字节**（`DataSegmentOverhead`）|
| 命令 | cmd 字节直接进格式 | cmd 字节在**偏移 2**，0=ACK / 1=DATA / 其他=CmdOnly |

最后一行是引擎自己的证据：`+[DLWMkcpSegment segmentWithData:]` 就是取 `getBytes:range:,&v10,2,1`
（偏移 2 一个字节）再决定 `DLWMkcpDataSegment`/`DLWMkcpAckSegment`/`DLWMkcpCmdOnlySegment` 的
——**与 Xray 的 `[conv u16 BE][cmd][opt]` 逐字段一致**。也就是说引擎的 mKCP 是 v2ray 那套，而本内核
的 `kcp.rs`（`kcp` crate = ikcp）写的是**另一套**；两者之间没有接线可做，说话得新写一个 v2ray 式的 KCP
（接收窗口/拥塞/重传/输出全都自己来，Xray 的 `kcp.go`/`sending.go`/`receiving.go` 就是它的大小）。

所以“KCP 那条路”实际上是两条，都不是小活：

1. **对 Xray**：实现 v2ray 式 KCP（上面的 18 字节段 + 它自己的可靠层）。好处是有真对端可验
   （`network: kcp` + 可选的 obfs 头 none/srtp/utp/wechat/dtls），但 `kcp.rs` 现有的东西几乎用不上。
2. **对 kcptun**：本内核的 `kcp.rs` + `snappy.rs`（nocomp）+ `mux_session.rs`（smux，引擎的
   `DLWKcpConfig.smuxver` 就是 kcptun 的 `--smuxver`）正是 kcptun 的形状，缺的只是它的块密码
   （`+[DLWKcpBlockCrypt blockWithCryptor:password:]`）与 FEC；但这台机器上没装 kcptun，验不了。

两条都写进计划里了，选哪条是下一轮的事（要取证就先从 `DLWKcpBlockCrypt` 的 cryptor 表开始）。

**这一轮顺带补的一项验证**：mux 的 interop 段现在对 **VLESS / Vmess / Trojan 三种**各跑一遍，
三种都 `PASS: two <KIND> flows were streams on one mux session, and the body came back`——
即“要 mux 就是拨 magic 名字”这个判据对 v2ray 家族两种问法与 Trojan 的 CONNECT 都成立。


### 8b-38. mKCP：先把它段编解码写出来，并拿 Xray 自己的代码对一遍

§8b-37 把 KCP 那两条路摸清了（本内核的 `kcp.rs` 是 ikcp，Xray/v2ray 的 mKCP 是另一套）。这一轮做那条路
的第一步，也是其中唯一能独立验收的一步：**段编解码**。

新模块 `core/src/mkcp.rs`：Data / Ack / CmdOnly 三种段的 encode 与 parse，常量就是 Xray 的
（数据 18 字节开销、cmd-only 16、ack 至少 13+4n、一个 ack 最多 128 个编号）。5 条单测里有一条当场
拓回一个真错：cmd-only 我一开始写成 18（照数据段抄的），而 Xray 的 `CmdOnlySegment.ByteSize` 是
2+1+1+4+4+4=16——**手写字节的测试就是为这个存在的**。

但“手写期望字节”与“去读 Xray 的源码”是同一个作者做两遍。所以新增 `core/scripts/mkcp-peer`：一个
导入 `transport/internet/kcp` 的 Go 程序，能 `encode data/ack/cmd ...`（走 Xray 的 `Serialize`）与
`decode <hex>`（走 Xray 的 `ReadSegment`）；interop 段 `=== mkcp segments (peer: Xray's own code) ===`
把它编出来并驱动 `mkcp::tests::the_peers_own_code_agrees_with_our_segments`：

- 我们的字节 → Xray 读：“`data 2989 20`”（conv 与总长都对）；
- Xray 的字节 → 我们读：三种段的字节**完全相同**（不只是能解读），否则“两半各自自洽”也会过。

**这一格能说明什么、不能说明什么**：能说明段层没有歧义了；不能说明 mKCP 可用——它下面还缺可靠层
（发送队列/接收窗口/重传/输出循环/拥塞，Xray 的 `kcp.go`/`sending.go`/`receiving.go` 就是它的大小），
以及混淆头 `DLWMkcpObfs`（none/srtp/utp/wechat/dtls）。这些都是下一轮的，计划里写明了。


### 8b-39. mux 的背压：一个对端跑得比读者快，会把内存吃掉

这是给上一轮那套池子做的一次对抗性测试，而它拓回的东西比预期严重：

**先测，再改。** 新加的 `mux_pool::tests::a_peer_that_outruns_the_application_cannot_grow_an_unbounded_queue`
做了一件事：让对端往一条流里写 **8 MiB**，而应用侧**先不读**，同时盯着 `Session::queued_bytes()`
（新加的仪表，就是各流 `to_app` 的欠账加 `inbox`）。改之前它当场失败：

```
the session queued 1433600 bytes while the application was not reading, and the bound is 1048576
```

—— 而且它与 8 MiB 无关，只被对端自己的 socket 缓冲限制：**这边读节点连接从来没有条件，对端能推多少
就堆多少**。socket 免费得到的东西（拥塞的读者会让发送方的窗口关上），这层必须自己给。

**改法**：`QUEUE_LIMIT = 256 KiB`，超过它就不再在节点连接上要 `POLLIN`（`poll_set` 每趟重建
描述符，所以队列一降下来读就回来）。数据于是等在传输层自己的缓冲里，与任何慢读者一样。

**验收**（同一条测试的两半）：队列在传输期间始终 ≤ 1 MiB（实际贴着 256 KiB 上限），**且**那 8 MiB
一个字节不少、内容全对地到达——后半句同样重要，因为“不丢”与“不限”很容易各拿一半。这条顺便把
大流量路径也过了一遍：0x2000 分帧、部分写、跨帧的余量。


### 8b-40. 四条流同时跑：每流一个队列这件事，要有测试钉住

上一格把"对端比读者快"修好了。这一格问的是另一个问题：**四条流同时在跑时，字节会不会串**。
单流的测试看不见这个：把四条流塞进一个队列的实现会让第一个来读的拿到别人的字节，而 id 差一的实现
会把数据交给错的那条流——**这两种都能通过所有单流测试**。

`mux_pool::tests::several_streams_carry_their_own_bytes_at_the_same_time`：四条流、各有自己的
目标名字（所以"帧上的 id"与"它被开了什么地址"必须对得上）、每流 256 KiB、四个写线程同时以小片写、
读侧逐流校验**每个字节都是本流那条的 const**。结果一次就过（共 1 MiB），且会话始终在它给对端开的那
个窗口内。

这条与上一格合起来是那种最值得写的测试：**它们不是去确认代码做了什么，而是去确认一个假实现在哪里会
露馅**。


### 8b-41. 停手前的审计：还差什么，以及两条改变“下一步有多贵”的新证据

这一格没有改代码：用户要求收拢到一个干净的停点（工作区已干净、HEAD 已推送）。所以这里记的是
**现状的账**——量到哪、查到哪、下一步贵在哪——而不是一次改动。

**64 连接那一格（第一次量）**：`SIZE_MB=16 RUNS=3 CONNS_LIST="64"`。同一趟里 direct 934.5 MB/s；
ShadowCore 256.7（2.35 CPU-s/GB、15.3 MiB RSS）、Xray 200.5（2.17、40.9）、sing-box 187.8（3.00、48.9）。
配对判定：sing-box/ShadowCore 吞吐 **0.779 ±0.121 = RESOLVED（我们更快）**，而 Xray/ShadowCore
**1.122 ±0.530 → CANNOT TELL**（带宽碰到 1.0）。但逐轮散布是 178.7..492.2，**±61.1%** —— 也就是说
这一趟**没有能力**判定 64 连接上的差异，行级中位数不能当结论用；能判的是 `bench-ab.sh`（同一运行内
交替两臂、只信比值）。所以“高并发那一格”的现状是：**吞吐在两个对手之前，每字节 CPU 与 Xray 未判定**，
不是“已知的退步”，也不是“已证的好”。（同一台机器上 direct 只有 934 MB/s，本身也说明这是 VM NAT 口径。）

**覆盖面的账（IDA 取证）**：引擎的 backend 类有 **27** 个（`DLWAnyTLS/ Brook/ Chain/ GFWPress/ Gost/ HTTP2/
HTTP/ Hysteria2/ Hysteria/ Lua/ Masque/ Mieru/ OpenConnect/ Snell/ Socks/ SS/ SSH/ SSR/ Sudoku/ TLS/ Trojan/
TrustTunnel/ TUIC/ UoT/ Vmess/ WireGuard/ WS Backend`），本内核有 **9** 个（`direct/front(chain)/lua/mux/ss/
socks5/trojan/vless(+enc)/vmess`，另有 TLS/WS/H2 作为内层传输）。这不是“遗漏”，而是**范围**：多数
缺的那些要么需要本机没有的对端（Snell/Mieru/Sudoku/GFWPress/TrustTunnel/Gost/Brook 的私有或半私有线格式）、
要么需要一整条新栈（SSH/WireGuard/QUIC 三件套 Hysteria2/TUIC/Masque/OpenConnect）。要接哪一条，
判据应当是“本机有没有权威对端”，而不是“引擎有没有这个类”。

**两条新证据，改变了“下一步多贵”**：

1. **MMDB 的产物就在 bundle 里**：`PacketTunnel.appex/GeoLite2-Country.mmdb`（9.7 MiB）与
   `GeoLite2-ASN.mmdb`（10.9 MiB）。所以 U4 那条“需数据库产物”**不再成立**——产物是现成的，而且是
   引擎自己用的那一份。引擎的契约（取证）：`+[MMDB country]` / `+[MMDB asn]` 各自 `mmdbWithName:`，
   `-[MMDB loadAtPath:]` 之后用 `-[MMDB success]` 判成功（失败就去 `mainBundle`/`packetTunnelPath` 再试一次），
   装载在 `-[DLWRuleManager setupMmdb]`（另有 `updateMmdb`），查询是 `-[DLWRuleManager lookupGeoCode:]`，
   从 `-[DLWRuleManager ruleOfHost:resolved:]` 进。本内核现在对这两类规则是**硬拒**：
   `rules.rs` 的 `"GEOIP"`/`"IP-ASN"` 都回 `Kind::Unsupported("...needs an MMDB, which this kernel does not ship")`。
2. **独立对端也在本机**：`~/go/pkg/mod/github.com/oschwald/maxminddb-golang@v1.13.1` 已在 Go 模块缓存里，
   所以“我们的读取器 vs 人家的读取器”这种差分测试是**离线可做**的——与 `scripts/mkcp-peer` 同一个形状，
   也正是本项目一贯的验收口径（自己写两份、对同一批字节）。

合起来：**MMDB 是本轮之后最划算的一格**——产物有、oracle 有、契约已取到，而现在的结局是一个硬编码的拒绝。
余下两格的代价也已量清：mKCP 的可靠层是“新写一个可靠传输 + 混淆头（`DLWMkcpObfs`/`DNS`/`DTLS`/`SRTP`）
+ kcptun 块密码（20 个 `DLWKcp*BlockCrypt`）”，`isSingleMode`/`isPoolMode` 则**卡在它服务的后端上**
（AnyTLS/Snell 本内核没有，所以那一格现在无处落地）。


### 8b-42. `GEOIP` 与 `IP-ASN`：一个不再成立的“缺产物”，和真实库拓回的指针宽度 bug

§8b-41 把这一格定位成“最划算的下一格”：产物在、oracle 在、契约已取到，而现在的结局是一个硬编码的拒绝
（`rules.rs` 的 `Kind::Unsupported("…needs an MMDB…")`）。这一格把它做完了。

**引擎的契约（取证，不是猜）**：`+[MMDB country]`/`+[MMDB asn]` → `+[MMDB mmdbWithName:]`（找不到就去 `mainBundle`、
再退到 `packetTunnelPath`）→ `MMDB_open`（`open`/`fstat`/`mmap(PROT_READ,MAP_SHARED)`/`close`）；
两个键路径是**仅有的**两条：`-[MMDB lookupWithSocketAddress:]` 取 `country.iso_code`（字符串，**没有**
`registered_country`/`represented_country` 回退——那两个字符串在二进制里根本不存在），
`-[MMDB lookupWithSocketAddress:asn:aso:]` 取 `autonomous_system_number`（u32）。未命中不是空串：
国家是 `"--"`（空串只出现在“没有装数据库”时），ASN 是 `0`。规则侧：`GEOIP`=operator 12，用
`isEqualToString:` 比（参数在 `-prepareGeoip` 里大写一次）；`IP-ASN`=13，用 **`NSIndexSet containsIndex:`** 比，
参数由 `-parseIndexSet:` 解析——**同一个函数也是 `DEST-PORT` 的**（见本节末的发现）。

**读器（`core/src/mmdb.rs`）**：自己解格式，按 `MMDB_open` 的方式 mmap（`libc::open`/`fstat`/`mmap`/`close`，
`munmap` 在 `Drop`），所以一条查询的答案是从映射里**借**出来的。三种记录宽度（24/28/32，28 位的两个记录
共享中间那个字节的上下半字节）、指针（五位是“宽度选择 + 前缀”而不是长度）、控制字节的大小扩展（29/30/31）、
map/array/bool/pointer 各自的步过方式、元数据在**最后**一个 `\xab\xcd\xefMaxMind.com` 之后。
启动行用 `describe()` 报出数据库（类型、大小、节点数、构建日期——日期是十行民用历算法，不为一个日志拉依赖）。

**真实数据拓回的那个 bug（这是本节最值得记的一条）**：手搓的单测 8 条全过，真实库却全返回 `None`。
先把“树走到哪”单独对出来——我们的 `record(8.8.8.8)` 与 Go 的 `LookupOffset` **都是 1975**，两个库都对——
所以问题在数据段解码。根因：**指针的“结束位置”**。`head()` 返回的 `next` 是指针**自己字节的起点**，
而键后面跟的是值（Go 的 `decodePointer` 返回 `offset + pointerSize`），我把键的结束写成了 `next`，
少了一个指针宽度。**为什么手搓测试看不见**：GeoLite2 里**每个键都是指针**（共享字符串），而我手搓的记录里
键都是写死的字符串，`skip`/`string_at` 从来没跨过一个指针。修完加了一条手搓单测
（`a_key_behind_a_pointer_is_stepped_over_as_wide_as_the_pointer`：指针把键放到 map 之后，
跨不过去就找不到第二个键），**回退修复它就失败**。口径：这是“真实库拓回、然后用手搓数据钉住”的标准姿势，
单测不可能自己拓回它。

**差分验收（`scripts/mmdb-peer` + `=== mmdb (peer: MaxMind's own reader) ===`）**：一个 Go 程序
（`github.com/oschwald/maxminddb-golang`，**已在模块缓存里，离线可建**）读**引擎自己那两份**
（`PacketTunnel.appex/GeoLite2-Country.mmdb` 9.7 MiB、`GeoLite2-ASN.mmdb` 10.9 MiB），
按引擎的两个键路径回答成 `--`/`0`；Rust 侧拿**同一批 517 个地址**（17 个固定的 + 400 个 v4 伪随机 + 100 个 v6）
逐条比对，两个库都比。另有一条规则层的：`GEOIP,CN,DIRECT` / `GEOIP,US,PROXY` 对
`114.114.114.114`（CN）、`8.8.8.8`（US）、`192.168.1.1`（`--`）各命中哪一行，以及
`IP-ASN,13335` / `15169` / `45000-46000` / `>=300000` 的命中与不命中。两条都在 `interop.sh` 里 PASS。

**接线**：`TunConfig` 的子键 `geoip=<path>` / `asn=<path>`（相对配置文件；不给就在配置文件旁找那两个名字，
同引擎按名字找资源）；只在 `Rules::needs_geo()` 为真时才装载（十兆两个，没人问就不该映射）；
`Rules::set_geo(Geo{countery,asn})` 与 `mmdb`/`asnMmdb` 同形；`Geo` 放在 `Arc` 里，因为 `Rules` 会按设备 clone
（`tunnel.rs` 的 `set_rules(rules.clone())`），再映射一次十兆不是一次 clone 该付的代价；
**没装数据库时那两行仍然走 `unsupported()` 报告**（“the kernel can honour it, and saying which key it needs is
what stops a config from looking applied”）；`needs_resolve()` 现在把二者算进来（它们匹配的就是目的地址，
和 `IP-CIDR` 同一件事，`no-resolve` 仍是否定它）。

**故意的不一致（只有一条）**：`[NSString intValue]` 把“没有数字的参数”读成 **0**，而 0 也是未命中的答案——
所以引擎里 `IP-ASN,abc` 会匹配**每一个它不认识的地址**。这一条没有照搬：参数解析不出就是 `None`，
那一行按 `Unsupported` **报告**（不静默匹配）。其余三处是引擎的算术，都照搬了：开放比较是
**65535 宽**（`addIndexesInRange:` 的长度是 `0xFFFF`）、`<=1` 与 `<1` **什么都不加**（两个分支都有 `n >= 2` 的闸）、
`-` 比 `/` **先判**（所以同时含两者的 `80/8000-9000` 在那里什么都不加，这里也什么都不加）。

**给下一格的发现（未做，有证据）**：`-parseIndexSet:` **同时是 `prepareDestPort` 调用的**
（`-_DLWLogicalRule_prepareDestPort__.100173820.c`），也就是说引擎的 `DEST-PORT` 本来就支持
`8000-9000` / `80/443` / `>=1024`，而本内核把它当成“规范只写了单个端口”而不匹配。
这是同一套文法、已经有函数在手（`parse_index_set`），但改它会让**已经落地的行为**变（例如 `0443`
在 `intValue` 下是 443），所以它自己是一格，不和 MMDB 混在一个提交里。


### 8b-43. `DEST-PORT` 的参数本来就是 index set：推翻一条“当时按规范写、现在按引擎写”的决定

§8b-42 末尾那个发现（`-parseIndexSet:` 也是 `prepareDestPort` 调的）在这一格做完了。

**证据（三处连起来就是完整链路）**：`-[DLWLogicalRule prepareDestPort]` @`0x100173820` 就是
`[[self first] → parseIndexSet:]`（`prepareIpAsn` 同形，只是换成 `parseResolved`）；运算符表里
`0x524F502D54534544`（LE 读出来就是 `"DEST-POR"`）+ 尾字节 `'T'` = **6 = DEST-PORT**，
`0x2D50535444000000` 那一路读出来是 **7 = DST-PORT**（两个别名各一个号，所以 `matchMeta` 里是 `case 6: case 7:`）；
匹配就是 `-[NSIndexSet containsIndex:](indexSet, (unsigned int)[meta port])`——**和 `IP-ASN` 同一套**。

**因此这一格改的是一个“已经落地的行为”**：本内核原先只认**一个十进制端口**，非十进制就按 `Unsupported` 报告，
理由写在注释里（“规范只写了一个端口，不去猜一个范围”），还有一条测试把它钉住。现在改为：
`DEST-PORT`/`DST-PORT` 的参数走**同一个 `parse_index_set`**（`8000-8100`、`80/443`、`>=1024`、`<=1`……）。
**唯一真的行为变的是 `0443`**：`[NSString intValue]` 读它是 443，所以它现在匹配 443（以前不匹配）。
这是“规范散文 vs 引擎自己的代码”相矛盾时选了后者——规则的含义是引擎定义的，散文只是抄本；
旧的注释与结论在代码里被**显式写入注释保留在历史里**（说明为何被推翻），不是为了安静地改掉。

**验收**：新增 `a_port_argument_is_an_index_set_too`——单值/范围/列表/别名/开放比较/前导零各一条，
加上 `<=1` 对端口 0 和 1 都**不**匹配（引擎那个 `n >= 2` 的闸）；
原来那条“写不出的参数要报告”的测试改用真正解不出的 `DEST-PORT,http`（并断言报告按行点名）；
规则测试 27 条全过。

**仍然故意保留的差异（与 8b-42 一致）**：`intValue` 把无数字的参数读成 0，而 `containsIndex:0` 对端口 0
几乎等同于“不匹配任何真实连接”，但本内核仍选**报告而不是沉默匹配**，与 `IP-ASN` 同一口径。

**顺手取到的旁证（未做）**：运算符 8 = `SRC-IP`（`0x49524353`+`'R'`… 即 `"SRC-I"`+`'P'`），
而 `matchMeta` 里 `case 8` 取的是 `meta.srcIP`——本内核已有 `SRC-IP`；
运算符 6/7 共用端口比较，说明引擎**没有单独的 `SRC-PORT`**，所以“源端口”这一格不存在，不必去补。


### 8b-44. 规则算子的全表，与逻辑规则（`AND`/`OR`/`NOT`）的语法与语义（**取证完，实现未做**）

这一格没有改行为：它是下一格的**规格**。理由是 `AND`/`OR`/`NOT` 在本内核里现在是一个**硬错误**
（`kind_of` 不认 → `unknown rule type` → 整个配置停跑），而真实配置里这三类很常见。

**算子全表（`-[DLWLogicalRule initWithOperator:arguments:]` @`0x100172118`，已成表）**：字符串先
`uppercaseString`，再按 `length` switch，用整型常量比前 4/8 字节 + 尾字节。共 **0–25 有效，26 = 无效**
（`-[DLWLogicalRule description]` 的字符串表 `off_10071CF20[operator]`，`> 0x19` 即 `"ERROR"`，旁证这个上限）：

| 编号 | 规则 | 编号 | 规则 | 编号 | 规则 |
|---|---|---|---|---|---|
| 0 | `DOMAIN` | 9 | `DEST-IP` | 18 | `URL-REGEX` |
| 1 | `DOMAIN-KEYWORD` | 10 | `DST-IP` | 19 | `NETWORK` |
| 2 | `DOMAIN-SUFFIX` | 11 | `PROTOCOL` | **20** | **`AND`** |
| 3 | `HOST` | 12 | `GEOIP` | **21** | **`OR`** |
| 4 | `HOST-KEYWORD` | 13 | `IP-ASN` | **22** | **`NOT`** |
| 5 | `HOST-SUFFIX` | 14 | `IP-CIDR` | 23 | `RULE-SET` |
| 6 | `DEST-PORT` | 15 | `IP-CIDR6` | 24 | `DOMAIN-SET` |
| 7 | `DST-PORT` | 16 | `IP6-CIDR` | 25 | `DOMAIN-WILDCARD` |
| 8 | `SRC-IP` | 17 | `USER-AGENT` | 26 | （无效） |

两个推论直接改掉了本项目的旧假设：① **`DEST-IP` 与 `DST-IP` 是两个不同编号**（不是别名），
`DEST-PORT`/`DST-PORT` 同理——但行为上等价，所以本内核把两者归并仍然是安全的；
② IP 类有**三个**编号（`IP-CIDR`=14、`IP-CIDR6`=15、`IP6-CIDR`=16），其中 15 的字符串是 `IP-CIDR6` 而
不是 `IP6-CIDR`（名字容易拄），本内核 `kind_of` 把三个都映到同一类是对的。另外：**没有 `SRC-PORT`、
`SCRIPT` 不是算子**（它是 `DLWLogicalRule` 上的一个 `script` 属性，由 `logical-rules` 的 `script-rules`
构造成 `objc_opt_new` + `setScript:`，`description` 打印 `SCRIPT,%@`）。

**语法（权威证据是 `-description` 的三个格式串，它们就是语法定义）**：叶子 = `(OP,value)`；
非叶子 = `OP,(子1,子2,…)`；脚本 = `SCRIPT,name`。即配置文本形如
`AND,((DOMAIN,a.com),(DOMAIN,b.com)),PROXY`。切分函数是
`+[DLWLogicalRule scanArgumentsWithString:location:ruleset:]` @`0x1001751e4`：按字符维护括号深度，
**只对外层那一层的 `)` 产出一个 token**，并特判引号 `'`/`"` 与反斜杠（所以值里可以含逗号）；
token 名是 `AND`/`OR`/`NOT` 时**递归**（`ruleWithString:` @`0x1001757d4`，它先找第一个 `/`… 准确说是
第一个逗号切出算子，再把后面交给扫描器）。两处与实现有关的细节：`AND` 是 **n 元**（`arguments` 是数组，
`description` 用 `componentsJoinedByString:`）；外层括号由扫描器**剥掉**；空组 → 不建对象（
`ruleWithString:` 里 `count == 0` 返回 `nil`，`isAvailable` 对 `count == 0` 也返回 0）。

**求值（`-[DLWLogicalRule matchWithMeta:resolved:]` @`0x1001747f8`，逐行读过）**：遍历子项 + 短路。

- `AND`（20）：任一子为假 → 假（`goto LABEL_28`）；全部为真 → 真（逆尽后 `0x5FFFFF >> 20 & 1`）。空 → 真。
- `OR`（21）与 `RULE-SET`（23）/`DOMAIN-SET`（24）：任一为真 → 真；逆尽 → 假。空 → 假。
- `NOT`（22）：子项**命中** → 假；子项**未命中** → 返回 `!resolved`，其中 `resolved` 是**那个子项**的
  `resolved` 标志（`matchMeta:argument:resolved:` 的 `LABEL_36` 写出的）。而 `resolved` 的来源是
  `-parseResolved` @`0x100172844`：先置 **1**，参数里带 `no-resolve` 才置 0；**只有** `IP-CIDR`/`IP-CIDR6`/
  `IP6-CIDR`/`IP-ASN`/`GEOIP` 会调它（`prepareDestPort` 只取 `first`）。其余类（如 `DOMAIN-SUFFIX`、
  `DEST-PORT`）从未调 `parseResolved`，ivar 就是零值 **0**。

  所以可实现的、机械的语义是：**`NOT(a) = “a 不命中，且这个结论不依赖于一个还没解析的名字”**；
  `NOT(IP-CIDR,x)` 当地址不在 x 里、而规则没写 `no-resolve` 时是**假**（名字解析后可能变），
  `NOT(DOMAIN-SUFFIX,x)` 或 `NOT(IP-CIDR,x,no-resolve)` 才是真。空 → 真。

- `RULE-SET`/`DOMAIN-SET` 的 `arguments` 在 `-[DLWLogicalRule prepareRuleSetWithRuleManager:]` @`0x100172bc0`
  里被**换成逐行解析出的子规则**（`setOriginArguments:` 备份原件），此后按 OR 求值——也就是本内核
  “原地展开”的那一套，只是引擎展开进对象树而本内核展开进文本（已实现，§U4）。

**为什么这是下一格**：它能解开一个**硬错误**（现在 `AND` 让整份配置停跑），且语法/语义已被逐字取下，
不需要再猜；验收可以是“同一条逻辑规则对三组地址给出引擎会给出的那一个策略”。


### 8b-45. 改名 ShadowCore-Legacy，并把内核从“一个程序”拆成一个库

**触发**：用户要求把项目改名为 **ShadowCore-Legacy**，并把核**解耦到能多平台工作**（同 v2ray-core /
Xray-core / sing-box / mihomo 那样），明确允许“如果发现耦合或只考虑了 macOS/iOS，现在就改地基”。

**先说现场（取证，不是感觉）**：

- 这个 crate 原本是 **bin-only**（没有 `lib.rs`，`main.rs` 822 行）。这一条比任何 `#[cfg]` 都重：
  库不存在时，**别的前端、别的平台、甚至一个想直接调内核的基准都没东西可以依赖**，只能拷贝或走命令行。
- 平台耦合的清单（`grep -rc "libc::|std::os::unix" src/*.rs`）：`tun.rs` 46 处、`mux_pool.rs` 16、
  `io_util.rs` 14、`mmdb.rs` 12、`tunnel.rs` 9、`relay_pool.rs` 7、`cipher.rs` 2；`#[cfg(unix)]` 门已经存在于 8 个文件（`io_util` 11 处最多）。
- **同一仓里已经有一个并行会话的 Windows 树**（`../ShadowCore-Windows`）：它是这份代码的**拷贝式分叉**
  （它的 `coordination/MIGRATION_NOTES.md` 写了 77 个文件逐个 SHA-256 校验过），带自己的 Go 前端
  （`cmd/shadowcore/main.go`），而且它**已经把两条平台缝抽出来了**：`poller.rs`（`Socket` 类型别名 +
  `PollFd` + `poll/WSAPoll` + 事件常量，逐行都是 `#[cfg(unix)]`/`#[cfg(windows)]`）与 `tun/wintun.rs`
  （两个文件都在它自己的 crate 里，本树还没有）。
  换句话说：多平台能力存在，但是以**两份会不断漂移的树**存在的。

**这一格做了什么**：

1. **改名**：目录 → `ShadowCore-Legacy`；Cargo 包 → `shadowcore-legacy`；
   **二进制仍叫 `shadowcore`**（故意：所有脚本、基准行名、另一个会话的笔记都写 `target/{debug,release}/shadowcore`，
   改它只会产生噪音而不会改变改名真正关心的事——内核是库，不是某个平台的一个程序）。
   本树里写死了旧路径的 4 份文档已更新（SUPER_HANDOVER / KERNEL_PLAN / HANDOVER_WINDOWS / docs/archive），
   `README.md` 写了改了什么与为何；相对路径（`make`、`scripts/`、`check_docs`）都不用改——它们从自己所在位置解析，
   这正是“改名而不是搞坏”的原因。
2. **lib + 瘦 bin**：`lib.rs` 是内核的模块表（`pub mod`，`mux_pool`/`relay_pool` 仍带 `#[cfg(unix)]`），
   `cli.rs` 是从前的整个程序（现为一个前端：参数、配置、退出码），`main.rs` 只剩六行——
   调 `shadowcore_legacy::cli::main()`。前端对内核的依赖被写成一行**可读的 import**
   （`use crate::{backend, config, control, dns_tunnel, inbound, mmdb, rules, tun, tunnel};`），而不是隐式同名。
3. **把一个依赖方向拨正**：`alloc_count`（F4“稳态零分配”那个计数器）原来住在 `cli.rs`，而 `net.rs` 的测试用它——
   也就是**内核的测试依赖前端**。现在它跟着用它那个测试搬到 `net.rs`。
4. **修了一个只有 lib 才会碰到的错**：bin crate 不跑 doctest，lib 跑，而 `config.rs` 的 `key=value` 示例围栏没标语言
   → 被当成 Rust 编译报错。标成 ```` ```text ````。

**验收**：`cargo test` **416 passed / 0 failed / 32 ignored**（**与拆分前总数相同**：拆的是位置，不是测试）；
`cargo test --doc` 0 failed；`./target/debug/shadowcore -version` → `shadowcore-legacy 0.2.0 (Rust, foundation)`；
二进制路径未变，所以 smoke/tun/interop/bench 与另一会话的笔记全部继续有效（下面的门禁数字为证）。

**还剩下的耦合（按“下一步该做什么”排序，都有落点）**：

- **`poller` 缝**：把 `libc::poll`/`pollfd`/`POLL*` 收进一个模块，与 Windows 树已经抽出的 `poller.rs` 同形
  （它是这次合并的实际入口：两边形状一样，合就不是重写）。现观：`io_util.rs`/`relay_pool.rs`/`tunnel.rs` 共 28 处直接用它。
- **句柄类型**：`Stream::raw_fd() -> Option<RawFd>` 在 Windows 上是个谎（`SOCKET` 是指针宽），50 处站点；
  收敛到 `poller::Socket` + `socket()` 才是可移植的。
- **`tun/` 目录化**：Windows 树已经是 `tun.rs` + `tun/wintun.rs` 的形状，本树还是单文件里塞两种平台。
- **`mmap`（`mmdb.rs`）与 `UnixStream::pair`（`mux_pool.rs`）**：各一个函数，前者可退化为 `read`，后者在
  Windows 上要 `socketpair` 的等价物。
- **workspace 拆分**（KERNEL_PLAN §1 本来就写了）：现在只有一个 crate；下一步是 workspace 成员——内核库、
  前端、平台适配——这样“新平台=新成员”而不是“新拷贝”。

**给另一个会话的协调事项（不替它改文件）**：它的自动化**不依赖**本目录名（`coordination/git_sync.py` 从自身位置
resolve，脚本里也没有名字），所以改名不会打断它；但它自己的文档里 `../ShadowCore` 的只读引用现在是**陈旧**的
（README/AGENTS/DEVIN_HANDOVER/HANDOVER_WINDOWS），那是它的作者要改的文件。真正使它受益的是上面那个 lib：
有了库，它的前端才可能不靠拷贝而是靠依赖。


### 8b-46. `poller` 缝：等待这件事从此只在一个文件里

§8b-45 把“下一步”的第一条列成了这个，它做完了。

**做了什么**：新增 `poller.rs`，把“等一组句柄就绪”变成一条缝：`Socket` 类型别名、`PollFd`、
事件位（`POLLIN`/`POLLOUT`/`POLLNVAL`）、`socket(&impl AsRawFd)`、`poll(fds, timeout_ms)`。
四个等待者全部改走它：`io_util::poll_pipe`（每连接的中继）、`relay_pool`（共享池的 worker）、
`tunnel::poll_set`/`wait`（设备 + 每条流的远端）、`mux_pool::serve`（会话驱动）。
**证据**：`grep -rn "libc::poll\b\|libc::pollfd" src/ | grep -v poller.rs` → **空**。

**为什么这比“看上去的整理”重要**：Windows 的 `SOCKET` 是**指针宽**的，把它当 `i32` 就是真实的
移植 bug（把句柄截断）；而更重要的是 **ABI**：`PollFd` 必须与原生 `pollfd`/`WSAPOLLFD` 布局一致，
否则传给系统调用的不是它以为的结构。这条不止写进注释——**有测试钉住**（`poller::tests::poll_layout_matches_the_native_abi`，
逐个断言 size/align/两个字段的 offset；随文件一起来的，在本树跑的是 unix 那一支）。

**这份文件与 Windows 树的副本逐字节相同**（那棵树放在它自己的 `core/src/` 下；本树现在放在 `platform/src/poller.rs`，见 §8b-53；已 `diff` 确认），
只改了头部注释写清来源。这不是偷懒：两边同一份文件才是“一个内核、两个平台”从**重写**变成**合并**的前提。
代价是 `Cargo.toml` 多一个 `[target.'cfg(windows)'.dependencies] windows-sys = 0.61`（版本与 feature 列表
与那棵树完全一致）——非 windows 目标不构建它，本机的 unix 门禁不受影响（已验证）。

**一处真心变好的行为**：新的 `poll` 在**内部重试 EINTR**并对齐原 deadline（原实现是每个调用点各自收到
`-1` 再当作“什么都没就绪”绕一圈）。另两处边界也是它定义的：空集合 + 无限超时是**错误**而不是默默
sleep 到天亮；`events == 0` 的槽位被换成 `INVALID_SOCKET`（Windows 上 `WSAPoll` 会把它报成 `POLLNVAL`，
而 unix 的 `poll` 会直接跳过负 fd——两个平台“静默”的含义不同，这一点被那个文件写下来了）。

**验收**：`cargo test` **418 / 0 / 32**（**+2** 正是随文件来的两条 `poller` 测试：可读性/无效槽位、ABI 布局）；
0 warning；`make test` 全绿（下方数字为证）。

**只剩一件事要坦白**：本树**只验了 unix 那一半**——这台机器没有 Windows target 的 std（`rustup target` 不可用），
无法 `cargo check --target x86_64-pc-windows-msvc`。windows 那一半（包括 `DeviceWait`：把 Winsock 套接字集与
Wintun 事件放进同一次 wait）是那棵树的成果，它的可验证性应由它自己的构建提供。

**这一缝还没收的下一件**：句柄类型本身——`Stream::raw_fd() -> Option<RawFd>`（50 处站点）应改成
`poller::socket()` / `poller::Socket`，因为名字和类型在 Windows 上都是谎；随后是 `tun/` 目录化、
`mmap` 与 `UnixStream::pair`，最后是 workspace 拆分。


### 8b-47. 逻辑规则 `AND`/`OR`/`NOT`：从“整份配置停跑”到能跑

在这之前，这三个名字对 `kind_of` 是未知类型 → `Rules::parse` 报 `unknown rule type "AND"` →
`load_rules` 返回错误 → **进程退出**。而真实配置里这三类很常见，所以这不是“少个功能”，是“跑不起来”。
规格在 §8b-44（算子全表 + 语法 + 求值），这一格把它实现了。

**语法**（定义本身是引擎的 `-description` 的三个格式串）：叶子 `(TYPE,value)`，非叶子 `OP,(child,child)`，
即 `AND,((DOMAIN-SUFFIX,example.com),(DEST-PORT,443)),PROXY`。两处实现细节：

- 行切分必须**认出括号**（`split_fields`）：一个天真的 `split(',')` 会把 `((DOMAIN,a),(DEST-PORT,443))`
  拆成六个“字段”。括号不成对是**错误**，不是去猜——两类的测试都写了（`DOMAIN,a(test` 与 `AND,(DOMAIN,a.test))`）。
- 子项可以**嵌套**（`AND,((OR,((DOMAIN,a),(DOMAIN,b))),(DEST-PORT,443))`），因为引擎的扫描器对
  `AND/OR/NOT` 名字的 token 会递归回 `ruleWithString:`。实现上就是 `parse_rule` 递归调用。

**求值**（逐行读过 `matchWithMeta:resolved:`）：`AND` 遇假即假（空 → 真），`OR` 遇真即真（空 → 假），
而 `NOT` **不是它那组的反**，这是本轮最值得记的一条：

- `NOT` 只从**第一个**子项得答案（那个循环无论哪一支都在第一圈就 return）；
- 子项**命中** → 假；子项**未命中** → `!resolved(child)`；空组 → 真。
- `resolved` 就是 `-parseResolved`：只有地址类（`IP-CIDR`/`IP-CIDR6`/`IP6-CIDR`/`IP-ASN`/`GEOIP`）会被调用，
  先置 1，带 `no-resolve` 才置 0；其余类从没被调用 → 零值 0。所以
  `NOT,((IP-CIDR,10.0.0.0/8))` 对一个 **10/8 之外**的地址也是**假**（名字解析后可能变），
  写 `no-resolve` 才是真；而 `NOT,((DOMAIN-SUFFIX,x))` 就是“名字不在 x 下”。
  实现上这恰好是本内核早就有的那个谓词（`resolved(rule)`，`needs_resolve` 也用同一个），所以两处不会讲两种故事。

**两处故意的不一致（两者都比照搬好，代码里写了理由）**：

1. **子项里写 policy 会被拒**（`AND,((DOMAIN,a.test,PROXY))` 报错并停）。引擎会把 `PROXY` **默默归入值**：
   `-prepareDomainRule` 从第一个逗号后面取到的不是 `extended-matching` 就丢掉两者、取前面那段——也就是那个子规则变成
   `a.com` 而后面的 `PROXY` 无声无息。一个说了格式没定义的东西的行，值得被听见。
2. **空组被报告**（`Kind::Unsupported`）而不是被悄悄扔掉：引擎对空组**不建对象**（`ruleWithString:` 在扫描结果为空时返 nil），
   所以它在那里等于“这行不存在”；而它的形状（`NOT,()`）在本内核里会是**恒真**——那就必须说出来。

**子项拿的是外层那行的 policy**：子项从不单独决定，但既然它按规则构造，就带上承载它的那行的 policy，
这样就不用发明一个（`Rule::children` 的 doc 写了这条）。`unsupported()` 与 `needs_resolve()` 现在是**递归**的：
一个组与它的子项一样可用/一样需要解析。

**验收**：`cargo test` **423 / 0 / 32**（**+5**：`a_logical_group_combines_its_children`、
`not_is_the_engines_not`（含“只问第一个子项”与 `no-resolve` 两侧）、
`a_groups_children_nest_and_may_not_carry_policies`、`an_empty_logical_group_is_reported`、
`a_group_needs_resolving_when_a_child_does`）；clippy 0；规则模块 32 条全过。

**一个已知差异（写在 `split_fields` 的 doc 里）**：引擎的扫描器还认得引号 `'`/`"`（值里可以带逗号），
本实现只认括号；本项目的配置从没携带过带逗号的值，所以没为它加一条路径。


### 8b-48. mKCP 的可靠层：段之下的那层（发送窗口/接收窗口/RTT/重传），单元测试先拓回两个真差异

§8b-38 把段编解码做完并对过 Xray 自己的代码（`scripts/mkcp-peer`），缺的是它下面的可靠层。
这一格就是那层，写在 `core/src/mkcp_conn.rs` 里，逐文件读 Xray 的 `transport/internet/kcp` 的
`sending.go`/`receiving.go`/`connection.go` 照搬：

- **发送窗口**：未确认段按编号排队，`Flush` 的“到期”判断用回绕算术（`now - timeout` 在半数时钟之外就是未到期），
  一次 flush 最多走 `min(in_flight, 对端窗口, 拥塞窗口) * 20` 段——那个 **×20 是 Xray 自己的常数**；
  首次发送与重传用 `transmit` 区分（也是丢包率的分子）。
- **快重传（fast ack）**：一个更大的编号被确认时，前面“已发过”的段截止时间**提前 rto/3**，
  所以缺口比等超时更早补上。
- **ack 列表**：每个已收编号各自带一个重发截止时间（`max(rto/2, 20)`），所以丢掉的 ack 会被重报，
  而不是被当成没收到；段里携带的是“最后确认的那个编号的时间戳”，对端用它算 RTT。
- **RTT/RTO**：RFC 6298 再加上 Xray 的两样——`rto = (srtt + 4*variation) * 5/4`、上限 10 s。
  它那个 `minRtt` 字段**从未被写入**（只有读），所以两个分支永远走 `minRtt == 0` 那一侧，
  这里就没有这个字段（注释里写了原因）。
- **拥塞**：`rate >= 15%` 降四分之一、`<= 5%` 涨四分之一、夹在 `[16, 2*in_flight]`——实现了但**默认关**，
  因为 Xray 自己的 proto3 默认就是 false。

**两个被单元测试拓回的差异（这是这一格最值钱的部分）**：

1. **接收窗口必须是“应用读”驱动，不是“收到”驱动**。Xray 的 `-ReadMultiBuffer` 才推进 `nextNumber`，
   所以 ack 里那个 `ReceivingNext` 是**读的边界**，不是**收的边界**。我第一版在收到时就把编号往前推
   （并存在一个有界的 in_order 队列里），结果是：ack 提前放行、应用不读时窗口不会变小 → **对端不受限，
   内存可以涨**。改成“段按编号存在 map 里、只有 `read()` 推进”后，
   测试直接断言：收到编号 1 而应用未读时，ack 的 `receiving_next` 仍是 0、但 `numbers` 里已有 1。
2. **编号 0 的 ack 不产生 RTT 测量**。Xray 的 `maxack` 初值就是 0，只有“更大的编号”才移动它，
   所以 `0 < 0` 不成立——一个新连接在它的第二个段被确认之前**没有 RTT 估计**。这是它的形状，照搬，
   并在测试里写清楚（第一段跑完 `rto == 0`，第二段才量到）。

**默认参数（同样是 Xray 的 `Config`）**：MTU 1350、TTI 50 ms、上行 5 MiB/s、下行 20 MiB/s、写缓冲 2 MiB
→ **mss = 1332**、发送 in-flight **194**、接收 in-flight **776**、发送缓冲 **1553** 段；
对端窗口未知时初值 **32**。

**形状**：时间是一个**参数**（每个需要它的调用都收 `now` 毫秒），所以这个模块没有锁、没有线程、测试里
不睡眠；一条连接由一个线程驱动（中继的那个）。另外提供了 `next_timeout(now)`，
它是“下件到期的事还有多久”，正是中继把重传当成固定 1 s 轮询之外的依据（接线在下一格）。

**故意不在这里的（点名而非含糊）**：混淆头（`DLWMkcpObfs` 的 DNS/DTLS/SRTP 形状）与 Xray 的 `header`/`security`
（AES）、FEC、把字符串变成 conv 的 seed、kcptun 的块密码，以及骑在 KCP 上的 smux（`crate::mux_session` 走的是
`crate::kcp` 那条 kcptun 路，与 mKCP 不能互通）。

**验收**：`cargo test` **433 / 0 / 32**（**+10**）：一条消息跨过去、大于一段的消息按序到达、丢一个数据报后重发且顺序不乱、
重复段只交一次、乱序等待缺口（并断言 ack 的窗口是“读”边界）、空闲连接不发一个字节、RTT 测量与超时公式、
超出接收窗口的段被丢弃、另一个会话的报文被忽略、对端的 terminate 在数据取完后结束流。clippy 0。

**下一格（功能）**：把它接成一个 `Stream`（UDP socket + 定时 flush，并用 `next_timeout` 让中继按重传截止时间
而非固定 1 s 唤起）+ `kcp=` 配置键 + **对 Xray 的 `network=kcp` 入站做 interop**——那一步才是“段/定时器/窗口
真的与 Xray 一致”的端到端证据，也是目前唯一能证伪它的东西。


### 8b-49. mKCP 接线并对 Xray 的 `network=kcp` 入站：一次就过，并因此给 `Stream` 加了两条契约

§8b-48 写完可靠层时把话说满了：它**没有对端**，所以对“与 Xray 一致”的声明只有段编解码被证过。
这一格把它接成传输并对上真实节点，**一次就过**：

- **接线**（`core/src/backend/mkcp.rs` + `vmess.rs` 的 `open_socket`）：`Server.kcp`（JSON 名 `kcp`，
  短格式的第七个位置段也是它）→ `open_socket` 直接返回 `MkcpStream`（连 UDP + 非阻塞 + `mkcp_conn::Conn`），
  VLESS 与 Vmess 因此同时得到它（两者共用这个拨号口）。
- **conv**：Xray 自己的客户端用 `atomic.AddUint32(&globalConv, 1)`（它的监听器读第一个段的 conv 来分路），
  这里就是同一个形状：一个计数器取低 16 位。
- **TLS over mKCP 按名字拒**：`tls::connect` 收的是一个 socket，所以层次必须是 mKCP 在 TLS 之下，
  而本内核还没有一条可组装的传输链——拒绝并把原因说出来，而不是默默丢掉两者之一。

**这一格逼出 `Stream` 的两条新契约（都是这个传输的真问题，不是抽象洁癖）**：

1. **`writable()`**：发送窗口满的时候，它的描述符（UDP）**依旧永远可写**，而 `poll` 对 `POLLOUT` 的回答就是“立刻可写”
   → 中继会变成每趟一次系统调用的空转。所以“能不能收字节”由流自己回答，
   `interest()` 把它算进去：窗口满时不要 `POLLOUT`，等对端的 ack（它也从同一个 fd 来）。
2. **`next_timer()`**：重传没有描述符可以宣告，而中继自己的超时是 **1 秒**——那意味着每一个丢包都要等那么久。
   流把“下件到期的事还有多久”交出来（`mkcp_conn::next_timeout`），中继用它做 poll 的上限：
   `poll_pipe` 与共享池都取了 `min(1000, …)`。

**验收（就是那个能把上一格的声明证伪的东西）**：`scripts/interop.sh` 新增
`=== mkcp (peer: Xray) ===`——一个 Xray 的 VLESS 入站带 `"streamSettings":{"network":"kcp","kcpSettings":{…}}`，
本机跑两次（第二轮跑在一个已经过完整轮次的窗口上），两次都拿到 origin 的 body，
Xray 日志里两条 `accepted tcp:…`。**这是本内核第一次让一个真实的 mKCP 对端回答自己。**
段编解码（§8b-38，对 Xray 自己的代码）、可靠层（§8b-48，对它的源码）与这一段（对它的运行实例）
合起来才是完整的证据链。

**仍然不在的（点名）**：混淆头（`DLWMkcpObfs` 的 DNS/DTLS/SRTP）、Xray 的 `header`/`security`（AES）、FEC、
把字符串变成 conv 的 `seed`、kcptun 的块密码，以及上面那个 mKCP+TLS 的层次。


### 8b-50. 句柄类型：`raw_fd` 这个名字与这个类型，在 Windows 上都是谎

§8b-45/46 把这一条列为“下一格”，它做完了：全树 **50 处、16 个文件**。

**问题是什么**：`Stream::raw_fd() -> Option<RawFd>` 有两个毛病，而 `poller` 缝的存在就是为了它们：
① **类型**：Windows 的 `SOCKET` 是**指针宽**，当成 `i32` 就是真实的截断；
② **声明的形状**：它带着 `#[cfg(unix)]`，也就是说“能不能被 poll 驱动”这件事在 Windows 上的答案是“没这个方法”，
而不是“它给你们平台的句柄”。

**现在是什么**：

- `Stream::socket() -> Option<poller::Socket>`，**不带 `#[cfg]`**：类型由平台选（`poller` 的两个分支），
  声明本身平台无关——这才是可移植的形状；`#[cfg]` 下移到**每个实现**（每个实现造自己平台的句柄：
  unix 的 `as_raw_fd`，Windows 的 `as_raw_socket`），不会用的平台就吃默认的 `None`。
- **设备句柄从 socket 里分出来了**：`TunDevice::raw_fd` → `handle()`，类型是新的 `tun::Handle`
  （unix 是 fd、Windows 是 `HANDLE`）。这不是洁癖：Windows 上**设备句柄根本不是 socket**，
  而 `poller` 的 Windows 那一半（`DeviceWait`）要的就是把两种内核对象放进同一次等待。
  `Net::handle` / `Tunnel::handle` 跟着改。
- `Relay` 里那两个字段也从 `fd_a/fd_b` 改成 `socket_a/socket_b`（诊断行一起改），
  因为它们的类型已经是一个平台句柄而不是一个 fd。

**一个与另一棵树的收敛点**：它的 `coordination/MIGRATION_NOTES.md` 自己写过“不能照搬 Unix raw_fd”，
也就是这个改名正是它当时被迫要做的事——所以这一步不是两边分叉，而是把两边各自不得不做的事合成一次。

**验收**：`cargo test` **434 passed / 0 failed / 33 ignored**——**与改名前完全一样**：
这是一次纯改名与类型收敛，不是行为改动；clippy 0；fmt 干净。下一格（地基）是 `tun/` 目录化
（Windows 树已经是 `tun.rs` + `tun/wintun.rs` 的形状）、`mmap`、`UnixStream::pair`、workspace 成员化。


### 8b-51. 平台缝的两处收尾，以及一条“已不再需要做”的更正

§8b-45 列的剩下四项里，这一格做了两项、核对掉一项。

**（a）`tun.rs` → `tun/mod.rs` + `tun/utun.rs` + `tun/linux.rs`**：它内部本来就已经按平台分成两个
内联的 `#[cfg]` 模块（`mod utun` / `mod linux`），这一格只是把它们抽成文件——也就是 Windows 树已经是的那个形状
（`tun.rs` + `tun/wintun.rs`）。所以一个端口的工作是“新增一个平台文件 + 一行 cfg”，而不是在一个 600 行文件里
找自己的目标块；对**没有后端**的平台，`mod.rs` 里本来就有一个诚实的 `open` 返回
`"no TUN backend for this platform"`，这个形状保留。

**（b）`mmdb.rs` 的映射**：原来是直接 `libc::open`/`fstat`/`mmap`，现在是一个枚举：unix 走 `Mapped`
（与 `MMDB_open` 同一形状），其它平台走 `Read`（`std::fs::read`）。写清它为什么是一个**分支**而不是一个**桩**：
两者字节相同、答案相同，只有**驻留方式**不同——它是退化，不是缺失的能力，所以“拒绝加载数据库”会是错的形状。
（同一个道理在 `poller` 里反过来：那里 windows 分支是**实现**，不是退化。）

**（c）一条更正（不做）**：§8b-45/46 把“`UnixStream::pair` 在 Windows 上没有等价物”列为待做项——
核对发现它**本来就已经在门外**：`mux_pool` 整个模块在 `lib.rs` 里就是 `#[cfg(unix)]`，所以它在 Windows 上
根本不存在，不是“需要适配”而是“需要时另写一个后端”。记下来是因为“列在待做清单上的东西”也应该可以被删掉。

**验收**：`cargo test` **434 / 0 / 33**（与上一格相同：两个都是没有行为改动的形状调整）、clippy 0、fmt 干净。
**剩下的一项地基是 workspace 成员化**——§8b-52 做了它。


### 8b-52. workspace 成员化：「配置→内核」的接线从 CLI 里搬出来，前端成为独立成员

§8b-51 把这条留成「最后一项地基」，并说它「比前三项都大，因为它动的是构建布局」。做完发现：**真正的耦合不在
目录，而在 API**——先修 API 再动布局，改动反而变小。

**先量的是耦合，不是形状。** `grep -rn "crate::cli\|shadowcore_legacy::cli" src/` 只有一个调用者（瘦 bin 的
那一行），所以「前端在内核里」这件事看起来很轻。但真问题是**谁拥有那段可复用的逻辑**：`load_rules`（配置里的
规则行 + `rule_file=` + `RULE-SET`/`DOMAIN-SET` 展开 + `GEOIP`/`IP-ASN` 按名加载数据库）与 `install_dns`
（五种 DNS 传输 → `tunnel.intercept_*`）都是 `cli.rs` 里的**私有 `fn`**。于是第二个前端（iOS 的
`NEPacketTunnelProvider`、Windows 服务、GUI）**拿不到**这两步——只能抄一份，或者去驱动二进制的命令行再读回
输出。那才是耦合；它同时解释了 §9 那条旧账（「门禁绿 ≠ 功能可达」：`intercept_udp` 曾经没有 caller）。

**（a）`src/app.rs`：应用层。** 接线搬进内核库，并把「谁负责打印」拆开：

- `pub fn load_rules(tun_cfg, cfg_path, log) -> Result<Rules, String>`；
- `pub fn install_dns(tunnel, dns, transport, sni, cert, log) -> Result<(), String>`；
- `pub struct Run<'a>`：一次运行所需的全部输入（`tun` 配置段、配置文件路径、分组、节点表、`uot`/`udp`）；
- `pub fn start(dev, run, log) -> Result<Tunnel<D>, Failed>`：按依赖顺序装 DNS → 分组 → 控制密钥 →
  `uot`/`udp` → 规则，返回一个装好的 `Tunnel`，并且**在循环之前停下**（循环是前端的）；
- `enum Level { Info, Warning }` + `struct Note { level, text }` + `struct Failed { what, why }`：**内核不打印**，
  每一行在产生的**当下**交给调用方的 sink（`&mut dyn FnMut(Note)`），所以一个中途失败的启动仍然带着解释它的
  那些行；`Failed` 让内核说**哪一步**失败、前端决定怎么写（CLI 的 `Display` 就是 `dns: <why>`，与老输出逐字相同）。
- `Run` 是结构体而不是九个位置参数，理由不是风格：`uot` 与 `udp` **都是 `u8`**，在调用点写反不会编译失败，
  只会把数据报封错——具名字段把这个坑关掉。

**（b）`cli/`：前端成为成员。** 原来的 `cli.rs` 一分为三，都在 `cli/src/` 下：`main.rs`（入口：参数、退出码、
`-gen-config`、`serve`）、`run.rs`（TUN 模式：开设备 + 循环）、`selftest.rs`（两个需要终端的设备自检）。参数解析
抽成**纯函数** `parse(&[String]) -> Result<Command, String>`，于是命令行的契约第一次可以被测试钉住（4 条：所有
接受的拼写；`-config` 后面没路径＝默认配置；后出现的 `-config` 赢、且「立即返回」的命令在任何位置赢；未知参数
报错）。**一条故意不改的行为**：未知参数仍是「打印到 stderr + 退出码 0」——这是它一直以来的行为，
`scripts/tun.sh` 与 `scripts/smoke.sh` 是对着它写的，改退出码是一个没有证据支持的行为改动（已写进测试注释）。

**（c）构建布局：workspace 根放在 `core/`**（不是仓库根）。这是**被既有路径钉住的**决定，不是偏好：
`core/scripts/` 里写的是 `target/debug/shadowcore`，仓库根 `scripts/bench.sh`/`bench-tun.sh` 里写的是
`core/target/release/shadowcore`，文档里的手工命令是 `sudo target/debug/shadowcore -tun-selftest`——根放到仓库根
会让 `target/` 搬家，上面每一处都要改。所以 `core/Cargo.toml` 同时是根包与 workspace 清单，`cli/` 是成员，两条
**承重**设置：`default-members = [".", "cli"]`（`cd core && cargo build --release` 必须仍产出
`target/release/shadowcore`，每个脚本都这么跑——这一条实测过：删前后的 mtime 与新二进制）与 `resolver = "2"`。
门禁相应改成 `cargo test --workspace`、`cargo clippy --workspace --all-targets`、`cargo fmt --all --check`：
**只判根包的旧门禁会让新成员悄悄漂走**。`scripts/check_docs.py` 也扩到 `cli/src`——它的整份价值就是让清单与树
互相对账，一个不被 walk 的成员就是下一个「没人写下来的模块」。

**验收**：内核与前端 `cargo test --workspace` = **434 / 0 / 33**（与上一格**完全相同**：接线测试跟着代码搬进
`app.rs`，没有少一条）+ **4 / 0 / 0**（新前端 crate 的参数契约）、clippy 0、`fmt --all --check` 干净、
`check_docs.py` PASS；`cd core && cargo build --release` 仍产出刚生成的 `target/release/shadowcore`
（`-version` → `shadowcore-legacy 0.2.0 (Rust, foundation)`、`-tun-loopback` → PASS）。
整道门禁实测：**`make test` exit 0**（lint + check + smoke ALL PASS + tun ALL PASS + preflight + **19 段 interop
全绿** + docs PASS）——即“workspace 根放在 `core/`”这个决定在真实脚本上验过了，不只是“理论上没改路径”。

**为什么这不是一次搬家**：第二个前端要做的现在只有「拿到一个设备 + 一份 `Config` → 调 `app::start` → 自己的
循环 + 自己的日志」，而这条路上的每一步都是**库的公开 API**，不是某份 `main.rs` 里的私有函数。

**仍然不在这里（点名）**：① 内核里还有**直接打印**的地方（`inbound/mod.rs` 的拒答日志、`relay_pool.rs` 的
`poll_pipe stopped early`、`lua.rs` 的 `print` 钩子）——都不是启动路径，但一个真正平台无关的日志缝（F1 的
「日志基建」）应该把它们也收进来，这一格没做。② 平台适配**还不是**成员：`tun/` 与 `poller` 仍是内核里的
`#[cfg]` 模块（这正是 sing-box 的 `sing-tun` 那个位置），抽成成员的价值是「新平台＝新成员」，代价是
`tun::loopback` 这个测试设备要被内核自己的测试用到——留给下一格。


### 8b-53. 平台适配成为成员：内核里不再有一行 OS

§8b-52 把「平台适配还不是成员」留成最后一件地基，并点了名（「`tun`/`poller` 从 `#[cfg]` 模块变成 crate，即 sing-box 的 `sing-tun` 位置」）。这一格把它做完：`poller`（等待）与 `tun`（设备）从内核里的 `#[cfg]` 模块变成 **workspace 成员 crate** `shadowcore-platform`（`platform/`）。

**先量的是耦合，不是形状。** `poller` 与 `tun/` 对内核是**零反向依赖**：`grep -rn "crate::" platform/src` → **空**，两者只用 `std` / `libc` / `windows-sys`。所以它们不是「被内核粘住」，而是**被内核包含**——一个可以整块搬走的干净边界。反过来看，内核里 `crate::poller`/`crate::tun` 的引用有 40 余处（`io_util`/`tunnel`/`udp_relay`/`tls`/`relay_pool`/`net`/`stream`/`queue`/`app` 等），所以搬的代价在**名字**，不在依赖。

**（a）新成员 `platform/`。** `platform/Cargo.toml`（包名 `shadowcore-platform`）加 `platform/src/{lib.rs,poller.rs}` 与 `platform/src/tun/{mod.rs,utun.rs,linux.rs}`，`lib.rs` 只有两个 `pub mod`。依赖被精确到目标：`libc` 只在 `cfg(unix)`，`windows-sys` 只在 `cfg(windows)`——后者从内核的 `Cargo.toml` **搬**到它真正被使用的那个 crate（内核不再有 `[target.'cfg(windows)'.dependencies]`）。
**（b）内核按名字 re-export，所以这是一次搬动而不是 40 处重写。** `src/lib.rs`：删掉 `pub mod poller;`/`pub mod tun;`，加一行 `pub use shadowcore_platform::{poller, tun};`。于是 `crate::poller::poll`、`crate::tun::TunDevice`、以及前端写的 `shadowcore_legacy::tun::open` / `tun::loopback::pair`（`cli/src/run.rs`、`cli/src/selftest.rs`）**全部不变**：名字留在内核（它是一个稳定的公开面），代码在成员里。
**（c）门禁跟着长。** `scripts/check_docs.py` 的模块遍历从 `("src","scripts","cli/src")` 加到 `platform/src`，路径 token 正则也认 `platform/src/...`——否则「新成员没人写下来」正是这个脚本要抓的漂移；本文件与 `HANDOVER_WINDOWS.md` 里 4 处指向旧位置的路径已改。

**验收**：`cargo test --workspace` = 内核 **428** + 平台 **6** = **434 / 0 / 33**（与上一格**逐位相同**：抽走的是位置，不是测试）+ 前端 **4 / 0 / 0**；`cargo clippy --workspace --all-targets -D warnings` 0；`cargo fmt --all --check` 干净；`check_docs.py` PASS；`cargo check --workspace --all-targets` 干净。

**为什么这是「多平台地基」的收口，而不是又一次搬家**：现在这台内核里**没有一行代码知道它跑在哪个 OS 上**——`poller`/`tun` 由成员提供，其余按构造与平台无关。接一个新平台 ＝ 在 `platform/src/tun/` 里加一个 backend 文件 + 一行 `cfg`，内核与前端**一个字都不用改**（`HANDOVER_WINDOWS.md` §6 的 Wintun 后端现在就落在这里，而不是内核里）。这与 v2ray-core / Xray-core / sing-box / mihomo 的形状一致：内核与平台适配分属不同 crate/crate 组，新平台是新增而不是改动。

**仍然不在这里（点名）**：① 内核里还有**直接打印**的地方（`inbound/mod.rs` 的拒答日志、`relay_pool.rs` 的 `poll_pipe stopped early`、`lua.rs` 的 `print` 钩子）——平台无关的日志缝（F1「日志基建」）还没做，这一格没做；② `mux_pool`/`relay_pool` 整体 `#[cfg(unix)]`，Windows 上它们不存在（不是耦合，是「需要时另写一个后端」，见 §8b-51(c)）；③ 本机没有 Windows target 的 std，`platform` 的 windows 一半（`poller::DeviceWait`）仍未在本树验证，那半的可验证性由 Windows 树自己的构建提供。


### 8b-54. 日志缝：内核不再打印，「一行去哪」由前端决定

§8b-53 点名留了它的第 ① 项：内核里还有**直接打印**（`inbound/mod.rs` 的拒答、`relay_pool.rs` 的 `[relay-trace]`、`lua.rs` 的 `print` 钩子、`io_util.rs` 的 `[relay]` 统计）。难点不在「换个函数名字」，而在**生命周期**：这些行发生在**工作线程**上，而 `app::start` 的 log 参数是**启动时**借给调用者的闭包，二者不能共用一条路。所以需要的是一条**进程级**的缝，而不是把 `eprintln!` 换成 `log(...)`。这一格把它做完（F1「日志基建」）。

**（a）新模块 `src/log.rs`。** `Level{Info,Warning}` 与 `Note{level,text}` 从 `app.rs` **搬**到这里（`app.rs` 那 30 行定义只剩一行 `pub use crate::log::{Level, Note};`，于是调用者写的 `app::Note`/`app::Level` 与前端全都一字不变）；再加一条进程级 sink：`static SINK: OnceLock<Box<dyn Fn(Note) + Send + Sync>>` 配 `install` / `emit` / `info` / `warn`。`install` 是**首个生效、之后的被忽略**（不是 last-wins）：同一进程里没人能悄悄替掉别人装的 sink，第二次 install 是一个**该被看见的形状**，不是一件该被顺从的事。**没装 sink 就丢弃**——这是库唯一诚实的默认值，想要行的进程自己装一个（命令行就在 `main` 开头装）。`emit` 只读一次 `OnceLock`，因此它能在 relay 的每遍热路径上跑。

**（b）两个载体，一个类型。** 启动行仍走 `app::start` 的**参数**（同步、调用者自己的线程，测试因此能把它们收在本地）；运行时的行走**全局 sink**（在工作线程上定，晚于那次对闭包的借用）。两边的类型是同一个 `Note`，只是「谁接」不同；把载体分开，是为了让测试仍能同步收集启动行，而不是把同一件事写两遍。

**（c）7 处运行时打印全收进缝**（保留各自的 `[tag]` 前缀，字面量不变；分布在 5 个文件）：`inbound/mod.rs:62,65`（拒答 / 拨号失败 → `warn`）、`relay_pool.rs` 的 `[relay-trace]` 两行（→ `warn`：poll 反复 ready 却不动，正是「值得打印」的可疑态）、`lua.rs` 的 `backend.debug`（→ `info`）、`backend/lua_backend.rs` 的 close 钩子异码（→ `warn`）、`io_util.rs` 的 `[relay]` 统计（→ `info`）。前端 `cli/src/main.rs` 在 `main` 首装 sink，并给出唯一落点 `print_note`（Info→stdout / Warning→stderr）；`cli/src/run.rs` 的启动行改为 `&mut print_note` 复用同一函数，删掉自带的 `fn log`——「行去哪」现在只写在**一处**。

**验收**：`cargo test --workspace` = 内核 **430**（§8b-53 的 428 + `log.rs` 的 2）+ 平台 **6** = **436 / 0 / 33** + 前端 **4 / 0 / 0**；`cargo clippy --workspace --all-targets -- -D warnings` 0；`cargo fmt --all --check` 干净；`check_docs.py` PASS。摘完这一格，内核**生产路径里已没有一处 `println!`/`eprintln!`**：`grep -rn "println!|eprintln!" src` 剩下的命中全部落在各自的 `mod tests` 之内（`tunnel`/`net`/`stream`/`rules`/`cipher`/`relay_pool` 的基准与诊断输出）。

**仍然不在这里**：② `mux_pool`/`relay_pool` 整体 `#[cfg(unix)]`（同 §8b-53）；③ `platform` 的 windows 一半仍未在本树验证（同 §8b-53）；④ 内核整体仍带 `#![allow(dead_code)]`，等 U2–U8 的调用层接上再摘。


### 8b-53. Snell 的记录层：v4/v5 是同一层，两个实现对着字节，接线在下一格

§8b-41 的账说「接哪一条新协议，判据是本机有没有权威对端」。这一格把那条判据用上了：对端是 **sing-box
1.14.1 的 `snell` 入站**（已用 `sing-box check` 验过一份 `version: 5` + `obfs_mode: none` 的配置），线格式的
第二个来源是 `github.com/sagernet/sing-snell`（Go 模块缓存里就有，`snellv4`/`snellv5`/`snellv6` 三份实现）。

**取证（两侧逐字节对得上）**：引擎的 `-DLWSnellBackend backendHandshake`/`handshakeBuffer:` 与 `sing-snell` 的
`request.go` 都是 `01 | cmd | clientIdLen | hostlen | host | port_be16`；记录头是 7 字节明文
`04 00 00 | pad_be16 | len_be16` 封成 23 字节（**头部一个 nonce、载荷下一个 nonce**，逐记录 +2）；16 字节 salt
在首记录前；KDF 是 **Argon2id(psk, salt, 3 passes, 8 KiB, 1 lane, 32B)[:16]**（引擎 `sub_100157C30` 的
`crypto_pwhash(...,3,0x2000,2)` 与 `crypto.go` 的 `DeriveKey` 同参）；AEAD 是 AES-128-GCM。
**v4 与 v5 的记录层是同一份**：常数只是进制写法不同（1460/55/39 对 0x5b4/0x37/0x27），所以一个模块同时服务两个
版本；而对端只有 v5（`snellv4` 只有 client、没有 server），这就是本格**只有 v5 算有对端证据**的原因。

**（a）`src/snell.rs`：记录层本身。** `Sealer`/`Opener` 是纯状态机（不碰 socket，时间 `now` 作参数）：首记录
padding（256..511 字节）、**padding 的置位密度伪装**（`fillPadding` 的移植：按载荷密文的置位比例反向生成 padding，
再偶位互换——接收端先换回来再解密）、以及**成帧包络**（每帧额度从 `frameSize-overhead` 起、逐帧 +1421、31 秒
空闲后重置；每 3×64 KiB 一个 batch）。对外只有 `derive_key`/`increase_nonce`/`request`/`draw_initial_padding`
与 `Record`/`Sealer`/`Opener`。

**（b）`scripts/snell-peer`：独立 oracle。** 只用 Go 标准库 + 官方 `golang.org/x/crypto/argon2`（**不**导入
sing-snell），打印 key/header/body/request 四个向量；`snell.rs` 的
`the_key_the_header_and_the_request_are_the_ones_an_independent_implementation_computes` 把四个都钉住——即
「KDF、AEAD、头部布局、请求编码」各由两份实现同意的字节。9 条测试（含：padding 改了线上字节但读回来不变、
半条记录要**等**而不是错误解析、被改动的记录必须报错、nonce 计数器进位）。

**尚未接线（下一格）**：`backend/` 下的 `snell.rs`（`Stream` 包装 + `Server.proto`（`4|5`）+ 把注册表里 `Snell`
那一行从 `build: None` 变成实现）与 `scripts/interop.sh` 的 `=== snell (peer: sing-box) ===` 段。本格只到「层」，
与 §8b-48 的 mKCP 可靠层同形：先写层并钉住，接线在下一格。

**验证**：`cargo test --workspace` = 内核 **439 passed / 0 failed / 33 ignored**（434 + snell 的 9）+ 前端 4 passed；
clippy 0（`--workspace --all-targets`）、`fmt --all --check` 干净。


## 9. 已踩过的坑（避免重犯）
- **`git add` 的 pathspec 里只要混进一个已不存在的路径，整条 add 就原子失败**，而 `2>/dev/null` 会把这个失败吞得干干净净：本轮两次——一次是改名后仍写 `ShadowCore/` 旧路径，一次是 `git mv tun.rs tun/mod.rs` 之后又写 `tun.rs`。两次的现象完全一样：`git commit` 成功、信息描述了一大堆工作，但**那些文件仍在工作区**，提交里只有前一步已经暂存的东西。规矩：① `git add` **不要**接 `2>/dev/null`，要看它的退出码；② 需要删过的路径时用 `git add -A <dir>` 或只写现有目录；③ **提交后用 `git archive <commit> | tar -x` 把“提交的那棵树”单独构建一遍**——工作区绿不代表提交绿，这一步本轮又抓到一个真问题。④ 而“archive 能构建”还不够：它可能构建的是**另一份内容**（本轮就是这样：`git mv` 暂存了抽取前的 `tun/mod.rs`，而工作区是抽取后的；两个新文件进了提交却没被 `mod` 声明，于是它们只是死文件）。**更强的验证是比内容**：`git archive HEAD | tar -x` 之后 `diff -r` 与工作区的 `src/`，一行不差才算验证了那次提交。
- **过头的结论也是错的结论（同两次的第二个教训）**：“那棵树构建不起来”写了一笔才发现是**假的**——`git mv` 暂存的仍是抽取前的自洽版本，所以 `0123ffad` 能过 `cargo test --no-run`；它真正过不去的是**门禁的 docs 一步**（`check_docs.py` 抓到 3 处指向旧 `tun.rs` 的陈旧引用）。**量法**：对两个提交各做一次 `git archive` + 构建 + `check_docs.py`，事实才准。写下“看起来更严重的那种错”比写下真实的那种更糟：它会把下一个接手者送到错误的地方。
- **`make test | tail` 的退出码是 `tail` 的**：本轮就这样把一次**红门禁**（clippy `identity_op`/`unnecessary_cast`/doc 缩进）当成通过并提交推送了 —— `cmd | tail -5 && git commit` 里 `$?` 属于 `tail`，所以整条链照常往下走。规矩：门禁要么直接跑（看 `make` 自己的退出码），要么 `cmd > log 2>&1; echo $?`，**不要**把 `make test` 放在管道左侧还依赖它的状态。提交推送之后才发现门禁红，只能再补一个修复提交，历史里就留下一个“带红门禁的提交”。\n- **写一个带 doc 列表的模块时，续行必须缩进**（clippy 的 `doc_lazy_continuation`/`doc_list_item_without_indentation`）：`- **要点**：…` 之后的继承行前要留 2~3 个空格，否则门禁会红；这类错误只有 `make test`（含 clippy）才会抓到，`cargo test` 抓不到。\n- **量上传时 curl 的 `Expect: 100-continue` 会吞掉整整一秒**：`curl -T <大于 1 KiB 的文件>` 先发 `Expect: 100-continue` 等服务端应答，超时（1s）后才开始发 body。python 的 `BaseHTTPRequestHandler` 默认 `protocol_version = 'HTTP/1.0'`，**不会**发 100——于是量出 TTFB 1012 ms、8 MB/s 这样的假数，看起来像“上传就是慢”。服务端改成 HTTP/1.1（并回 `Content-Length: 0`），或客户端加 `-H 'Expect:'`，两种都行；改完 TTFB 立刻回到毫秒级。
- **改完后只跑 `cargo test`、没跑含 clippy 的 `make test` 就提交** → 新写的 `if h.reads > 0 { h.bytes / h.reads } else { 0 }` 被 `clippy::manual_checked_ops` 拦下（应写 `checked_div(..).unwrap_or(0)`），于是**已推送的提交带着一个红门禁**，下一次 `make test` 才暴露。规矩：**提交前一律 `make test`**（它包含 `lint` = fmt --check + clippy -D warnings），单项测试只能当作快反馈。
- SS `AEAD.Seal` 的 dst 与 plaintext **重叠用法不规范** → 用 `Seal(nil/独立buf,...)`。
- SS 假服务器**响应方向漏写 salt**。
- 冒烟脚本固定端口撞**残留旧服务**（404）→ 用动态端口。
- 测试里 `t.Logf` 在测试结束后调用 → panic；改 stderr。
- `brew install` 易被前台超时杀掉 → **后台跑 + 轮询**。
- IDA：`entity_query` 默认只回 100 条需分页；`auto_analysis_ready` 未就绪时采集会固化半成品。
- **brew 直连 ghcr.io 会静默卡死**（0MB/15s）→ 换 USTC 镜像（见 §3）。
- 网络检查前**必须等对端真的在监听**（否则 dial 失败、客户端收到 RST 而不是"拒绝连接"，现象像 bug）。
- `pipe()` 不传播半关闭（SHUT_WR）→ 先发完数据的一方等不到 FIN 而**死等**；EOF 必须转 FIN。
- **`io::Error::new(kind, "msg")` 会堆分配**（约 3 次/次），放在 per-poll 热路径上就是稳态分配；无消息的 `ErrorKind::into()` 不分配。
- 进程级分配计数器在并发测试里会把别的线程算进来 → 计量要**逐线程**。
- smoltcp 的 `Device` 实现：`type RxToken<'a> = ... where Self: 'a`，且 `FnOnce(&mut [u8])` 这类省略生命周期的 bound 在 impl 里会被绑到 impl 生命周期上 → 用**具名生命周期 + where 子句**；`RxToken::consume` 的闭包参数是 `&[u8]`（不是 `&mut`）。
- 让 smoltcp 的 `Device` 永远"有包"会让 `Interface::poll` 的 ingress 循环**永不退出** → 测试设备必须能报"空了"。
- macOS 上验证 TUN 系统调用：**ctypes 传 ioctl request 可能 EFAULT**，别据此怀疑常量；用 clang 写 10 行 C 对照最快（本机结论：`CTLIOCGINFO=0xc0644e03`、`ctl_id=5`、`connect` 非 root 报 EPERM）。注意 XNU 的 `struct ctl_info` 是 **ctl_id 在前**、`ctl_name` 在后。
- 真机 `sudo` 需密码 → 需要 root 的验收项拆成"免 root 合同测试 + 有 root 一键脚本"，别假装跑过。
- **认证失败的 AEAD 记录不能消耗 nonce**：否则注入一条坏记录就能让接收方此后每条记录都错位（远端可触发的失步）。已修 + 回归测试。
- **收发方向必须各自持有 nonce 计数器**：一个 `Dispatch` 既 seal 又 open 会在第一次 seal 后失步；SS 的加密/解密是独立对象。
- **"每个就绪事件只推进一趟"的事件循环会把流内部缓冲的数据永久饿死**（`relay_pool.rs`，已修 `drain`）：被中继的流可能**先把整个 TCP 段读进自己的缓冲**，然后每次 `read` 只交出一条记录（`SsStream`：`wire` 收段、`plain` 交记录）。第一条记录投递完后 socket 已空，剩余记录藏在流里，**没有任何 fd 会再通知它**。`poll_pipe` 不受影响，因为它的循环是"动了就再来一趟"（`if moved { continue }`）；换成"每个就绪只 advance 一趟"就必然偶发挂死（实测 pool 2/25、poll_pipe 0/8，且与 cipher 无关）。修法：`fn drain(relay) -> bool { while relay.advance() {} }`，**认领时与就绪后都排空到不再有进展**；不会空转，因为动的是流内已缓冲的字节，动完即停。
- **偶发挂死的定位顺序（这套流程值得复用）**：① `sample <pid> 1` 先确定**哪条路径**在跑（这里直接看到 4 个 `relay_pool::worker` 全停在 `poll`）；② 给事件循环加 opt-in 探针（`SHADOWCORE_RELAY_TRACE`）打印等待集/`revents`/每个 relay 的 eof 与 leftover——它一次性否掉了"等错 fd"这个方向（两个 fd 都注册了 POLLIN、两方向都活着、自身无残留）；③ **把 curl 的响应头与响应体分开存**，因为 `(28) ... with 0 out of 17 bytes received` 与 `with 0 bytes received` **含义不同**（前者=响应头已到达、curl 已知 Content-Length，我用一个"只发头不发体"的本地服务做了阴性对照）；④ 结论于是变成"第一条记录到了、第二条没到"，直接指向"流内部还攥着数据"。
- **开关的"极性"必须有测试钉住**：`relay_pool::enabled()` 原本的实现读起来是"除非显式写 0，否则开启"，而它上面三处注释（模块顶部、函数自身、`inbound::relay`）都写着"不设 = 关闭"。**不设变量正是出货情形**，于是"默认关闭"实际是"默认开启"：被实测慢 19%/29% 的那条形状一直默认在跑，而且**没有任何一条测试会失败**。修法：把策略抽成 `enabled_from(Option<&str>) -> bool` 纯函数，把 `None`/`""`/`"0"`/`"1"` 四种取值钉住。
- **局部变量名会遮住函数名**：worker 里本来有个 `let mut drain = [0u8; 256]`（唤醒缓冲），新加的 `fn drain(relay)` 在它下面就成了 "call expression requires function"——改名成 `wake_bytes` 即可。
- **门禁绿 ≠ 功能可达**：`Tunnel::intercept_udp` 曾经**除了 tunnel 自己的测试外没有任何调用者**（`grep -rn intercept_udp src/` 只有定义与测试），于是 DNS 劫持 + fake-IP + TCP 反查整条数据面只在测试里活着，而四个门禁全绿。**接手一个"已经实现"的模块时，先查它的入口有没有 caller**；现在这条由 `main.rs` 的 `install_dns()` 接上，并有免 root 的验收测试。
- **"同一配置重复跑"在 16 连接那一格可以差 3.8 倍**：一次 RUNS=3 跑出 ShadowCore 276.9 MB/s 且 **11.66 CPU-s/GB**，紧接着 RUNS=1 跑出 453.6 MB/s 且 **3.07**；连 `direct` 基线都在 1238↔1591 之间摆。⇒ ① **只引用同运行内的排名**，跨运行的绝对值（含 CPU/GB）一概不可用；② 看到"某行比上次差一倍"先怀疑机器（`uptime` + 对方会话的负载），别先怀疑代码；③ 想把这种噪声写进报告时，直接说明"本轮量具分辨率不足"比给一个漂亮数字更可信。
- **写 A/B 之前先证明量具自己有分辨率**：新量具 `scripts/bench-ab.sh`（同一运行内交替两臂 + 逐轮打印）一跑就看出**逐轮吞吐离散 ±40%**，于是“对比两个构建形状的吞吐”这件事在这台 VM 上根本不成立；能落地的结论只能来自离散小的指标（CPU-s/GB、RSS）。**先看逐轮序列，再谈中位数**——只看中位数会把噪声当成结论（也正好解释了为什么 `bench_relay_shapes` 当初要交替两臂）。
- **批量循环里“再取一条”与“去问源”必须分开写**（`SsStream::read`，§8b-17）：把“解下一条”和“`fill`”放在同一个 fall-through 上，只有两种结果 —— 要么每趟只交一条（守卫在 `Bytes` 后面 `return`），要么把刚解好的整批**丢掉**（`Bytes` 后直接 `fill`，`EAGAIN` 把批连同 `out` 一起丢）。正解是解完继续 `continue`，只有 `NeedMore` 才落到 `fill`。
- **“数据都到了”要用内核计数证，不能用 `sleep` 猜**：断言“一次 `read` 交回两条记录”的测试如果睡几毫秒就开跑，量到的是调度器而不是读取器。用 `ioctl(FIONREAD)` 等字节数到齐（`delivered()`），断言才落在被测代码上。
- **测试过滤器"撞名"可以故意利用，但必须把数量断言上**：`cargo test <substr>` 会同时命中 `..._go_dns_node` 与 `..._go_dns_node_over_tcp`，于是一次环境变量、一个节点就驱动了两种传输；代价是"只命中一个"也会显示绿——所以 `interop.sh` 里配了 `grep -q '2 passed'`，命中数不对就红。（这条与 §9 里"过滤串会互相撞名"是同一个机制，这里是把撞名变成目的。）
- **一个永不匹配的规则与一个"没命中"的规则长得一模一样**：规则里最危险的默认不是"匹配错"，而是"静默永不匹配"（GeoIP 没有 MMDB、`extended-matching` 语义未知、端口区间等等）。做法：能实现的按规范实现，语义不明的**解析出来、挂在规则上、由 `unsupported()` 上报**，并在启动时打印——宁可可见地"做不到"，不要不可见地"看起来做到了"。
- **依赖"谁先拒"的测试等于没断言**：`rules_decide_...` 第一次写完偶发失败，因为 smoltcp 没有 backlog，listener 换绑期间新连接会被**栈**先 RST，测试于是把"栈拒"当成了"规则拒"。修法：把断言收窄到**原因**（`refusals()` 里那条规则行），栈拒掉就重试，直到确实是规则在拒——**竞态要么被隔离，要么被测的是运气**。
- **把 `fmt` 收进闸门时，"格式提交"必须排在"闸门提交"之前**：本轮图快，把 `test(core): put fmt and clippy in the gate` 提交成了**父**提交，而它新引入的 `cargo fmt --check` 在**它自己的树**上是不通过的（格式提交紧接着才到）—— HEAD 是干净的，但这笔历史自身不自洽。规矩：**先 `style:`、再收闸门**；否则新闸门会先判自己违规。（教训的普适形式：**加一道类闸门的那笔提交，自己必须先通过它**。）
- **写断言前先读那一层已经做了什么**：我写过一条"带错误 id 的应答会被拒"的转发测试，但 `exchange_udp` 本来就按 id 过滤（不是它要的 id 就继续等），于是测试实际等到了超时——**断言了一条永远走不到的路径**。改成断言真实结论（"它没成为答案，也没被记住"），并把"`forward` 的校验是第二道锁"写进注释；**测到一个失败信息里写着 os error 而不是断言本身时，先怀疑断言的前提**。
- 用 `read_line` 读没有换行的握手横幅会**永久阻塞**（bufio/BufReader 都一样）→ 定长 `read_exact`。
- `cargo test` 的过滤参数**只接受一个**；多个过滤串要么用不带空格的单一子串，要么改写测试名。
- RustCrypto 新版 API：`aead::Aead` 是 alloc 版（自带 `Payload{msg,aad}`，tag 后置）、`Nonce/Tag/Key` 都是 `Array` 别名，构造要用 `<&Nonce<C>>::try_from(slice)`（**turbofish 指定引用**，否则推断成按值复制）；`encrypt_in_place_detached` 已 deprecated。
- **smoltcp 不能用"同端口多 listener"当 backlog**：实测握手停在 `SynReceived` 永不完成；只能"接受即换 listener"，代价是同批 ingress 的第二个连接被拒（lwIP 有真 backlog，smoltcp 没有）。
- **非阻塞 socket 上做分帧必须自己缓冲**：`read_exact` 读到一半遇 `WouldBlock` 会丢半条记录并串帧；同理发送侧要塞不下的密文排队，否则半条记录被重封或丢失。
- **`sample <name> 1` 前先杀掉同名的僵尸进程**：被杀掉的 `cargo test` 会留下同名的测试二进制，采样到的是**旧进程**（栈里出现已删除的函数），据此推断会南辕北辙。本会话为此浪费了数轮。
- **TUN 封装层绝不能吞掉 `send` 的错误**：smoltcp 的 `TxToken` 一旦给出就认为包已发出，出错吞掉＝静默丢包（TCP 只能等 RTO）。正确做法：暂存并在下次 `transmit` 先冲；冲不掉就返回 `None`（背压），且 `receive` 在暂存非空时也不能取新包——否则给出去的那个 TxToken 会覆盖暂存包。
- 排查"看起来卡死"时，先打印**各层队列深度**（两端 socket 的 txq/rxq、隧道自身持有量、EOF 标志）。本例四个队列全为 0 + 数据缺失 ⇒ 结论只能是"发出去但丢了"，而不是"卡住了"。
- **对二进制帧做断言时别用 `from_utf8_lossy`**：非 UTF-8 字节（如端口 0xbb）会被替换成 3 字节 U+FFFD，后续所有偏移错位（Trojan 头测试因此空转一轮）。断言直接看 `&[u8]`。
- **`cargo test` 的过滤串会互相撞名**：新增 `trojan_backend_reaches_the_go_server` 后被 SS 那段的 `reaches_the_go_server` 命中，于是拿 SS 节点跑 Trojan 测试（报"env 未设置"）。过滤器要写足前缀。
- **曾经的一次"偶发丢包"已定性为量具问题，不是内核 bug**：某次运行只收到 HTTP 头、23 字节 body 缺失。真因是当时的隧道测试用 `received.len() >= BODY.len()` 当退出条件，而 **98 字节的响应头本身就比 body 长**，于是循环在 body 到达前就收工，报出一个不存在的丢失。两个测试现已改为**以响应标记为退出条件**（`tunnel.rs` 内有注释说明为何不能用字节数）。教训：**先怀疑量具，再怀疑被测** —— 与上面 lossy 字符串那条同源。
  同形状的回归护栏：`stress_small_responses_through_the_go_node`（已并入 interop 门禁，单轮 60 请求 × 5 轮 = **300 个响应全部完整、且所有流都正常回收（finished == rounds）**）。staged-packet 修复后该形状未再出现，但真正的收口是上面那条退出条件。
- RustCrypto 0.6 系 API 仍在变：`decrypt_in_place_detached` 属于 **`AeadInPlace` trait**，不 `use` 进作用域会报"no method named ..."；`encrypt_in_place_detached` 已 deprecated（用 `#[allow(deprecated)]` + 注释说明为何仍用它）。改这类代码时用**精确 Edit**，别用脆弱的字符串批量替换（本会话为此空转数轮）。
- 用 `cargo test <filter>` 跑**需要特定测试装置**的用例时，filter 必须只命中该装置能服务的用例：用 echo 节点跑"relay 才有意义"的用例，失败原因是正确的（但浪费时间）。
- **"缓存命中"的断言要用记录自己的 TTL 算**：给 stub 的 TTL 是 60 秒，却在 `now + 100` 断言命中 —— 失败信息指向缓存，真因是**断言写的是期望而不是记录的话**（`shortest_ttl` 本来就取所有记录的最小值，代码是对的）。超 TTL 的正确断言是**不再命中**（本轮顺手补上：过期后 stub 已关，答案就该没有）。**自己刚写的断言失败时，先问"是我期望得不对吗"。**
- **没量之前不要谈优化，且要把“长度”当自变量**：规则匹配看着只是一个 `for` 循环，实际每条被走过的规则要花 ~110 ns —— 根因是**每条规则都在重新 `parse::<IpAddr>()` / `to_ascii_lowercase()` / `to_string()`**（把常量工作放进了内循环）。拆成“首行命中 / 末行命中 / 不命中”三种走法分开报，才能把“固定开销”与“随长度增长的开销”分开；只报一个总数会把两件事混成一个数。`bench_rule_lookup` 就是按这个形状写的，它同时也是修改后的守门员。
- **“协商”不是“成功”的前提**：rustls 提供 `alpn_protocols` 后，服务器**不回 ALPN 也不会让握手失败**（只有回了客户端没提供的协议才报 `no application protocol`）。所以“按 ALPN 决定上层协议”必须**读回** `alpn_protocol()` 再判断 —— 否则会把 HTTP/2 前言发给 HTTP/1.1 服务器，而现象（对端拒绝 `PRI * HTTP/2.0`）看起来像对端的问题。
- **“失败”与“在超时后失败”是两个结论**：一个瞬间失败的路径与一个真的等完超时才失败的路径，**返回值完全可以一样**（都不可达）；所以断言里必须带**时间窗口**（> ~timeout 且 < OS 的耐心），否则在“超时没真正生效”的代码上测试也会绿。本轮那个沉默节点的测试就是这么写的：只断言 `Unreachable` 会放过一切。
- **`> 0` 几乎不算断言，能算出来就写确切数字**：统计类改动尤其如此 —— 本轮把“直连流发过字节”改成“直连流发出的字节**恰好等于**客户端那句请求的长度、且两条路的入向字节**相等**（同一个 origin 回同一条应答）”。前者在“多算了一倍”时也会通过。
- **“规范没说”的地方去读标准，往往比预想宽松**：DoH 用哪个 HTTP 版本规范没记，我原本准备自写 H2；读 RFC 8484 §5.2 后发现它写明“更早版本的 HTTP 能承载 DoH 的语义要求”，于是 HTTP/1.1 就是合规定实现，代价只有并行度与头压缩。**先读标准再决定要不要写那套重东西**（HPACK + 帧 + 流状态机）。
- **让对端校验你的报文，比自己断言发出去的字节更有力**：`=== doh ===` 段里 Go 节点只在满足 RFC 形状时才回答，并把它的读取写进日志、由脚本断言 —— 一个“按测试要求拼字节”的客户端过不了这一关。
- **说“某功能没做”之前要沿调用链核实，注释都不算证据**：本轮我断言“非 DNS 的 UDP 流根本还没被接管”并写进了两份交接——实际上 `udp.rs` 的调度器就是被 `udp_entry.rs` 消费的，而后者干的就是“取包/发出去/写回包”那半边；连 `udp.rs` 模块注释里都还留着“socket 半边还没做…下一步”的过时说法。教训：**断言缺口要以“找不到调用方/调用者”为据，而不是“没读到”**；模块注释描述的是它写下的那天。
- **索引类改动最容易被“间接层”反咬**：把要走的规则留在原数组、只存一个“下标列表”去走，每条都要吃一次 cache miss（实测 100k 混合语料比原来的顺序扫描**慢 2.7 倍**）。修法是把要走的规则**排成连续段**（`partition`），而不是把索引当作“过滤后的下标表”。
- **数组一旦重排，“第一条命中”就必须改成行号问题**：为了性能把“只能线性走”的规则挑到前段（预取友好），存储位置就不再是语义顺序；`decide` 因此比较 `ordinal` 而不是下标，`scan()` 也改成 `min_by_key(ordinal)`。（副作用：`unsupported()` 的上报顺序也得显式按 ordinal 排，否则报出来的顺序会随存储布局变。）
- **跳过一次运行比较两个版本，等于跳过一次负载比较**：“索引后 100k 慢 27%”的红旗，最后查明是机器 load 20（并行会话在压）——铁证是**空语料的地板**从 9 ns 变 60 ns，以及同一语料的解析耗时 52.5→174 ms 的漂移。判据：**先看基线行**（0 规则的代价），它变了这组数就不能跳运行用；改成同运行内交替两臂后，真相是“快 1.4 倍”。
- **纯优化的证据是“测试一条不改就全过”**：本轮把规则参数的准备工作从“每次比较”挪到“解析一次”（`Rule.matcher`），206 条测试**没有一条需要改动或新增** —— 这比“我看了下觉得是一样的”强得多。反过来说：若一个“纯优化”必须改测试，那它就不是纯优化，先把这件事说清楚。
- **手写 wire 字节的测试要交给工具对齐**：Go 侧手写分段后 `gofmt -l` 立刻报文件不干净（插入的注释列与一格缩进错了）。先用 `git show HEAD:文件 > /tmp/x && gofmt -l /tmp/x` 确认"原本就是干净的"，再 `gofmt -w` 让工具自己修 —— 这样能区分"我弄脏的"与"本来就脏的"，否则容易归错因。
- **同机并行跑两份 benchmark，两份都作废**：本工程跑 `bench.sh` 时有另一个会话在同一台机器跑 `run.sh bench`，load 从 7 冲到 65，于是 A/B 里能跑 ~900 MB/s 的内核在三方跑分里只有 **21 MB/s** —— 看上去像"改动引入了 20 倍回归"。而且 `bench.sh` 是**逐行顺序**跑各家，尖峰永远砸在**第一行**上，恰好 `direct`/`ShadowCore` 总排最前，看起来永远最差。判据：先看 `uptime` 前后负载再决定这组数能不能用；要么改用**同进程内交替两臂**的 A/B（`bench_relay_shapes`），要么等机器静下来。
- **跑分前先确认没有另一份跑分在跑**：`pgrep -fl 'bench|sing-box|xray|shadowcore'` + `uptime`。这比事后解释便宜得多。
- **共享工作区被他人改到编译不过时，用 `git archive` 做隔离验证**：`git archive HEAD <crate> | tar -x -C core/target/verify`，再把**自己的文件**覆盖进去（`cp` 三份），在副本里 `make test`。好处有三：不碰对方在飞的改动、不动工作区、且**提交后的树本身就是验证过的那棵树**（HEAD + 我的文件）。本次 `cipher.rs` 被并行会话改成编译不过，`8740402` 就是这样验出来的。
- **两个会话共用一个 shell 会互相抢终端**：`is_background` 起的命令会被另一个会话的命令整条替换，回显看到的不是自己的输出；`/tmp` 里的日志会随重启或对方清理而消失。结论：长任务的日志写进工程内 `core/target/`（已 gitignore），并且**用文件校验结果，不要靠终端回显**。
- **`#[cfg(unix)]` 下的 `pub fn` 分两类，调用路径不同**：关联函数是 `relay_pool::RelayPool::global()`，模块级函数是 `relay_pool::enabled()`。把后者写进 `impl` 里，调用点会报 `cannot find function`（本次为此白编译两轮）。写之前先想它属于"某个 pool 实例"还是"要不要用 pool"。
- **互通是线格式的唯一判据，自洽测试永远发现不了这三类错**（U2 VMess/VLESS 实测，`bac5846`）：
  - **命令密钥不是 uuid**。作者的 `NewID` 是 `MD5(uuid ‖ "c48619fe-8f02-49e0-b9e9-edf763e17e21")`，所有头 KDF 都拿它的结果当种子。直接用 uuid 当种子 → 节点报 `user do not exist`（看起来像鉴权失败，实际是密钥错）。
  - **地址是“端口在前”**。VMess 与 VLESS 都是 `[cmd][port(2)][atyp][addr]`，与 SOCKS5 的 `[atyp][addr][port]` **不同**。写成端口在后时，节点把前两字节当端口、把随后的字节当未知地址类型，于是**校验和窗口偏移两字节**，报的是 `invalid auth`（而不是“地址非法”）——症状会把人指向错误的方向。
  - **长度前缀两处语义不同**。body chunk 的长度前缀计的是**密封长度**（含 16B tag），而响应头的长度记录计的是**明文长度**；两者帧形一样但含义不同。写错后者会让节点在第一个 body chunk 到达时就关连接，客户端只看到“零字节 EOF”。
  - 配套证据手段（可复用）：能被外部向量钉住的就钉住（AES 单块用 FIPS-197、cmdKey 用 Python hashlib、FNV-1a 用 Python 按公开定义算、KDF 用 Go 标准库 HMAC）；**钉不住的（地址序、长度前缀）只能靠独立对端**。
- **fake-IP 的四个派生地址不能当普通地址分配**（§2.6）：作者把 `base+{1,2,3,4}` 分别留给（未命名）/ DNS / 网关(控制通道) / 黑洞，所以可分配池从 **base+5** 开始。把 base+1 当第一个可分配地址会直接撞上引擎自己的特殊用途地址。另两条同源细节：命中判定是 `(mask & addr) == base`，**range 的 base 若带主机位必须先用掩码截断**（否则永不命中）；最小可用前缀是 **/29**（8 个地址 = base + 四个派生 + 三个可分配），再小就没有池了。
- **`interop.sh` 的 SOCKS 整机路径有真实的偶发挂死（已定量 —— 别再归因于负载）**：它用 curl 加超时驱动整条链路，失败时报的是 `curl: (28) ... with 0 out of 17 bytes received`；而 Go 节点日志会显示 `client salt: EOF`——那是 curl 超时的**后果**，不是原因，极容易被读成内核 bug。**量化**：负载 ~7 时连跑 3 次 → 1 通过 2 挂死；超时提到 30s 后**仍挂满 30s**（既不是负载窗口，也不是超时太短）；两次分别落在 chacha20-ietf-poly1305 与 aes-256-gcm 段（**与 cipher 无关**）；同一次运行里帧层/后端层/装配内核（同一条 Go relay）与 `smoke.sh`（SOCKS + direct）都通过 → 怀疑点收窄到 **SOCKS 入站那一段**（`inbound::serve` 握手 / `poll_pipe` / SS 后端首次写）。为定位而加的"超时 30s + 开头打印负载"值得留着，但**结论要从"负载"改掉**。
- 教训（与上条同源）：**"偶发失败"在解释成 flake 之前必须先量化**。我曾两次把它归因为机器负载（当时负载确实高），但负载降到 7 后仍 2/3 复现 —— 错误归因会让真正的缺陷被"复跑一下就好"掩盖掉。
- **`net::Claim` 钩子认领过多会静默打断 TCP**（`37c52d0c`）：钩子在每包入栈前跑，返回 true 就等于"这条包我的"，**栈再也看不到它**。所以"只认领 UDP"这种判断必须真的精确（用 `udp_packet::parse` 成功 + 目的端口），而且必须有"拒绝就留给栈"的回归测试（现用一个 ICMP echo 钉住）。钩子自己发不了包（设备正在被它所在的读操作借用），所以回复只能向上交回给 `TunLink` 从同一处发出。
- 小工具：本机无 `timeout`（macOS），用 `python3 -c 'subprocess.run(..., timeout=...)'` 兜底；`cargo test` 的过滤参数只接受一个位置参数，多过滤串要写成不带空格的多参数形式。
- Go 侧拉 `golang.org/x/crypto` **可以联网**（proxy.golang.org 通），因此 ChaCha20-Poly1305 也能找到独立 oracle；Go 的 `%q` 打印 `[]byte` **不是**合法 Rust 字面量（`\a`/`\v`/裸 UTF-8），KAT 生成器要输出 hex。
- **别把"每方向一线程"当成通用中继**：`pipe()` 需要 `dup()` 出两个可独立阻塞的流，而 TLS 会话是**一个对象 + 一把锁**，一线程阻塞读会持锁让另一线程写不进去 → 死锁（现象是握手后 0 字节、不报错）。判据是"能不能被两个线程各持一半"，不是"是不是 socket"。
- **单线程 poll 中继的三个要点**（`poll_pipe`）：① 必须留"已读但还没被对端收下"的**残留缓冲**，否则只能无条件等 `POLLOUT`，而 socket 几乎总是可写 → 空转；② 只有**真的还有残留**时才把 `POLLOUT` 加进 `poll` 事件（TLS 还要看 `wants_write()`，即会话里压着没推出去的记录）；③ `TlsStream::write` 在会话自己的缓冲满时返回 `Ok(0)`（不是 `WouldBlock`），用 `write_all` 会把它当 `WriteZero` 报错，所以中继必须用 `write` 并按"0 = 退让"处理。另：poll 用**超时**而不是无限等，对端不关闭就死掉时才不会把线程钉死。
- **rustls 的两条**：① 握手中的 `complete_io` 必须在切非阻塞**之前**做完（半完成握手会把每条半截记录都推给 poll 循环）；② CA 证书**不能同时当叶子**（`CaUsedAsEndEntity`），自签节点必须"CA 签叶子"两张证书。
- **"纯 Rust 实现"不等于"该默认选它"**：AES-GCM 换 ring 后 **2.4×**、ChaCha20 后 **2.2×**（§6d）。判据只能是**同口径实测**，不能是"文档说有硬件后端"——RustCrypto 的 aarch64 后端确实存在、`polyval` 也确有 armv8 分支，但实测就是慢一倍以上。更要注意：`sample` 里看到 `aes::backends::aarch64_aes::*` 这类符号只能说明"硬件后端被选中了"，**不能**推出"所以够快"。
- **bench 必须每次重建被测二进制**：`bench.sh` 原先是"存在就复用 `target/release/shadowcore`"，改代码后跑 bench 会**静默测旧二进制**（本节两次数字不一致曾差点据此得出错误结论）。现在无条件 `cargo build --release`（增量编译很便宜）。
- **`cargo fmt` 不是"只格式化我改的文件"**：它会重排整 crate（本次顺手一跑就把 11 个文件、+303/-112 变成未提交改动，`git diff -w` 也看不出来，因为 rustfmt 是**拆行**而不是改空白）。要么跑完单独提一个 `style:` commit，要么别在中途跑——否则下次接手会看到一堆与自己无关的 diff 而不知来源。
- **把两张表合成一张，丢的不是性能而是语义**（U4 本轮）：map 把 host 规则存在两个桶里——**精确**桶只在探针**自身名字**上问一次，**后缀**桶沿标签路径逐级问。我第一版把两者塞进一张 `host` 表、每个祖先一条 `where host = ?`，于是 `DOMAIN,other.test` 在探针 `host.other.test` 走到祖辈时被命中，而 `matches()` 当场说它不匹配。两个教训：① **差分测试（新源 vs 旧扫描）是拓这种 bug 的唯一工具** —— 自证的单元测试永远只看“能命中的”，不会看“不该命中的被命中了”；② 规范里那行本来就带 `type`（dastrie 的节点类型位 `1`=精确/`2`=后缀），所以修法不是发明而**把没读的列读回来**。
- **阈值不一定是性能交叉点，别把规范里的常数当成调优结论**（同一条）：`hostCount <= 1023` 是**分支条件**，实测同口径下 map 每查一次仍比表快两个数量级（≈350 ns vs ≈45,000 ns），表胜在**代价不随集合长**（集合 10×，代价 2.4×）且比线性扫描快 1.9×–7.5×。报告里把两件事分开写：源选择是**规范的**，代价是**实测的**。
- **字节流上的协议层不能拆成两个线程，而且“写不进去”必须用队列而不是 `Ok(0)`**（WebSocket 上一轮）：① 帧是按“一次一帧、整帧掩码”组装的对象，一线程读一线程写会在读到一半时持锁等对方写——与 TLS 同一个死锁，所以 `shareable_across_threads()` 返回 `false`、仍由 `poll_pipe` 驱动；SS 的同一个方法现在**转问它下面的传输**，因为能不能拆是底层的事不是密码层的事。② 帧已经建好放进输出队列之后，写不完**不能**返回 `Ok(0)`（那是“我没收你的数据”），否则调用方重发时会变成**两个同样的帧**；正确的是像 SS/TLS 那样把残留留在队列里、返回已收长度、由 `wants_write()` 告诉 poll 循环还有输出欠着。③ 读侧不能顺手写（回 pong）：那一刻 socket 可能不可写，会卡住整条 flow——pong 拼成帧追加到同一个输出队列，顺序天然正确（部分帧的残尾在前）。④ 升级响应**逐字节读到空行**，否则一次带缓冲的读会把帧流的第一个字节吞掉。
- **新加的并行 UDP 绑定会让一个既有测试的端口舞蹈偶发出错**（DoQ 本轮观察到**一次**，已收掉两个**结构性**原因，但**未定性是哪一个**）：`make test` 的一次运行里 `dns_tunnel::tests::a_truncated_answer_is_asked_for_again_over_tcp` 报了 FAILED（294 passed / 1 failed），而**同一个 `tun.sh` 里紧接的第二遍判定跑是绿的**（所以 `make test` 退出码 0 是真结论，不是门禁吞了错——它确实跑了两遍，第一遍只是打印）。**没拿到现场**：修前 25 次只跑 `dns_tunnel::` + 6 次全量（并行 16）都**没复现**，所以“到底是哪一个”仍未知。收掉的是两个“不管哪一个是它都得修”的结构原因：① `truncating_stub` 要“先绑 TCP 拿端口，再用**同一个号**绑 UDP”，而 TCP 刚拿到的号**不会**为本进程的下一次 UDP 绑定保留——中间被任何人/任何测试抢走就是 `expect("bind udp beside it")` 失败（现在改成**成对重试**）；② 这条测试是**成功路径**（一个数据报 + 一条连接都要成），却用了 `resolver()` 那个 **200ms**——而那个短超时的注释写着它是为“**证明没有发生查询**”的测试而短的，在负载机器上 200ms 不是一条成功路径该被卡的界（现在 5s，按 interop.sh 的同一个原则：瞬时窗口应当代价是多等一会，而不是一次假失败）。**修后：全量 4/4 绿。**口径：这是**把窗口收掉**，不是“已定位”——若要真定位，得先能复现，而上面 31 次都没复现。
- **接一个异步栈进同步内核，坑集中在“谁在 runtime 里”**（DoQ 本轮，四处都是真金白银）：① tokio 只开 `rt` 忘了 `net` → 没有 I/O reactor，quinn 第一次 `connect` 就 `there is no reactor running`（**功能要的 feature 得连 driver 一起算**）；② 同一个错的第二个实例：`incoming.accept()` 与 `tokio::time::timeout(...)` 被当成 `block_on` 的**实参**求值 → 都在 runtime 上下文之外 → 同一个 panic。**规则：任何碰 runtime 的调用都要写在 `async { }` 里，不能站在 `block_on` 的实参位置**；③ quinn 的 `Endpoint` 必须在它的 `Runtime` **之前**被析构（字段声明顺序 / 显式 `drop`），否则析构里 panic → 非展开 panic → **直接 abort**（连测试结果都看不到）；④ 在 current-thread runtime 里用 `std::thread::sleep` 会**饿死自己的 driver**：测试服务端就是因此没把答案真发出去就 `close` 了（客户端只看到 `connection lost`）；正解是 `await` 一个真实事件（等对端关闭）而不是睡一觉。
- **改成“复用连接”后，“谁负责结束它”就换人了**（同一条，第二个坑）：每查询一拨时，服务端可以在答完就关；改成保留连接后，服务端**不能**在 `send.finish()` 之后立即关 endpoint —— 那会把还在路上的第二条答案剪断（现象是**恰好第二条**查询报 `connection lost`）。正确形状：服务端答完 N 条流后 `await conn.closed()`（等客户端关），客户端则在断言后 **显式 `drop(doq)`** 再 `join` 服务端线程。两个副作用都是好的：连接语义更接近 RFC，且那条测试从 **30s 降到 0.5s**（不再等 QUIC 的 idle 计时器）。
- **同一个 rustls 里两个 provider，默认不会自己挑**（ECH 本轮）：`features = ["ring", "aws_lc_rs"]` 同时开时，rustls 的 `ClientConfig::builder()` / `ServerConfig::builder()` 会 **panic**：“Could not automatically determine the process-level CryptoProvider from Rustls crate features … make sure exactly one of the 'aws-lc-rs' and 'ring' features is enabled”。这不是警告而是运行时 panic，而且只在**第一条非 ECH 握手**上炸（我的 ECH 测试里那句对照组就是现场）。修法：一句 `rustls::crypto::ring::default_provider().install_default()`（用 `OnceLock` 只跑一次）把默认**显式**钉在 ring；反而比之前更好——provider 从“哪个 feature 碰巧开着”变成了被写下来的决定。
- **“按配置换 provider”比“换构建 feature”小得多**：同一件事也可以用“整个构建只用 aws-lc”做到，但那会把每条 TLS 路径（DoT/DoH/DoQ/Trojan/wss）都换成另一个密码库，而它们的行为此前是量过并验过的；`builder_with_provider` 让**只有 ECH 那条**换，其余一行不改——12 段 interop 因此仍然是原来那套行为的证据。
- **对比两行数字前先确认它们在比同一件事**：`ring` 原生 API 那一行比出货路径**慢**（1493 vs 2157 MiB/s），因为它每轮多一次 `copy_from_slice` 做 16KiB 拷贝，而出货路径把明文 `to_vec()` 后直接原地封。这种行看似"更有料"，实则是**不同工作量**，已从 bench 里删掉，只留两行同 `Aead::seal_aad` 的口径。

## 10. 关键证据（PORT_SPEC 索引）
- 零拷贝/双 lwIP：§2.2；DLWLwipContext：§2.3；TCP 流 FSM：§2.4；UDP：§2.5；DNS+Fake-IP：§2.6；
  Backend 工厂：§2.7；cipher 热路径：§2.8；传输抽象：§2.9；Lua 桥：§3.5；性能方法论：§4.10。

---
**接手第一步**：`cd ShadowRocket/ShadowCore-Legacy/core && make test`（应 `cargo test --workspace` = 内核 **436 passed / 0 failed / 33 ignored** + 前端 **4 passed**，fmt/clippy 0 + smoke + tun + preflight + **19 段 interop 全绿（含 `PASS` 的行 31 条）** + docs 全部 PASS；§8b-52 那一轮整体 `make test` **exit 0**）
→ `make bench`（应出 MiB/s 与池计数）→ 然后按 §8 从 **F9 待补项** 或 **U1** 继续。
**停手前实测（§8b-54，2026-09-22 晚）**：内核+前端 `cargo test --workspace` = **436 / 0 / 33** + **4 / 0 / 0**、clippy 0、`fmt --all --check` 干净、`check_docs.py` PASS、release build + `-version` + `-tun-loopback` + `scripts/smoke.sh` 均 PASS。（需 root 的全量 `make test`——interop/preflight——本轮未重跑，那个数字仍以 §8b-52 那次整体 exit 0 为凭。）
**已做完的最近十一格**：改名 + lib/瘦 bin（§8b-45）、**`poller` 缝**（§8b-46）、
**逻辑规则 `AND`/`OR`/`NOT`**（§8b-47）、**mKCP 可靠层**（§8b-48）、**mKCP 接线 + 对 Xray interop**（§8b-49）、
**句柄类型**（§8b-50）、**`tun/` 目录化与 `mmap` 分支**（§8b-51）、**workspace 成员化 + 应用层**（§8b-52）、
**平台适配成为成员**（§8b-53）、**日志缝**（§8b-54）。
**下一格（功能）**：mKCP 剩余那几层（obfs 头 / AES / FEC / `seed` / kcptun 块密码）；
引擎还有 22 个后端类型是按名拒的（§8b-41 有全表，逐个需要本机有对端才算真做完）。
**地基**：§8b-45…§8b-54 已把这块收口（平台适配成为成员、日志缝都做完）；剩下未做的只有：① `mux_pool`/`relay_pool` 整体 `#[cfg(unix)]`（Windows 上需另写后端）；② `platform` 的 windows 一半未在本树验证（由 Windows 树自己的构建提供）；③ 内核整体仍带 `#![allow(dead_code)]`，等 U2–U8 的调用层接上再摘。
一个尚未定位的偶发：门禁里 `tun.sh` 的**第二次**整套测试曾挂过一次（不占 CPU、>9 分钟），
单线程 416/0/32 全过（11.69s）、并行再跑两次也全过、重跑整个门禁 exit=0——没有现场，**不写成结论**。
需要 root 的 TUN 真机验收：`sudo target/debug/shadowcore -tun-selftest` —— ✅ **2026-09-21 已跑**（用户手动跑，root），输出 `tun-selftest: PASS - read 84 bytes (ipv4, proto 1)`。下一次需要 root 的是 F9 的 TUN 三内核对比（先要有 harness）。
