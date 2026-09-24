# ShadowCore v2（Rust）— 地基优先实现计划

> 目标：复刻作者「紧凑 + 快」的**方法论**（非逐行代码）：零拷贝、无 GC、TUN+lwIP、
> 位掩码流 FSM、统一 cipher 派发、每组件串行队列 + 合并定时器。
> 依据：`../analysis/PORT_SPEC.md`（尤其 §2.4/§2.8/§4.10）与 `../analysis/PORT_CHECKLIST.md`。
> 策略：**先把地基做到最好，再上上层协议**。本文只描述决策与验收，不含实现。

> **实现准则（硬性，用户写死）**：**引擎优先**。语义来源是 PacketTunnel（Shadowrocket 引擎）：
> 先用 IDA Pro MCP（`py_val`/`decompile`）与语料 `analysis/.ida-mcp/raw/` 把引擎的源码学明白，
> 再用我们认为更好的手法实现；**对端（Xray/sing-box/Go 节点）只作互通证据**。允许在实现手法上
> 改进，不允许在未取证时改语义。规则全文、固定流程与「机制/模块逐项对账」在 `ENGINE_FIRST.md`。

> **滚动账（2026-09-22）：Snell 的记录层已落地。** `src/snell.rs` 是 v4/v5 共用的同一条记录层
> （AEAD 记录 + 成帧包络 + padding 的置位密度伪装），契约由两侧逐字节对出来：引擎的
> `-DLWSnellBackend backendHandshake`/`sub_100157E34`/`sub_100157C30`，与独立实现
> `github.com/sagernet/sing-snell`；KDF 用 **Argon2id(psk, salt, 3, 8 KiB, 1)**，AEAD 用 AES-128-GCM，
> 对端选本机 **sing-box 1.14.1 的 `snell` 入站**（`sing-box check` 已验）。四个向量（key/header/body/request）
> 由独立的 `scripts/snell-peer`（Go 标准库 + 官方 `golang.org/x/crypto/argon2`，不导入 sing-snell）钉住。
> **接线已落地**：`backend/` 下的 `snell.rs`（`Stream` + `Server.proto`（`4|5`））、`backend/` 下的
> `snell_obfs.rs`（`obfs=http|tls`，传输层包裹：WebSocket 升级 / 假 ClientHello）+ 注册表那一行；
> `scripts/interop.sh` 的 Snell 段对 sing-box 1.14.1 的 snell v5 入站**按三种 obfs 模式各跑一轮**，
> 全部通过（`snell_carries_a_body_both_ways_through_a_node`）。
>
> **滚动账（2）：Snell v6。** `src/snell_v6.rs` 是 v6 记录层里**不塑形**的两种模式（`unshaped`：salt +
> 密封头 + 载荷，长度域可用满 0xffff；`unsafe-raw`：明文头 + 明文载荷、无密钥），接线用 `Server.v6_mode`
> 加 `backend/snell.rs` 里的 `Seal`/`Open` 两个枚举（流不再知道自己跑在哪一版上）。
> **引擎优先的取证已做完**（IDA：`sub_1001585CC` 的上下文布局、BLAKE2b 的 24 字节 seed、`sub_10015A1EC`/
> `sub_10015A34C` 的 splitmix64 常数、7 个命名空间、salt 洗牌与掩码、三种 mix 规则、7 字节头），
> 与 `sing-snell/snellv6` 的逐常数对照表在 `ENGINE_FIRST.md` §4。
> 仍按名拒的：`proto=1`、v6 的 **`default`（shaped）**、`mux=1`、mKCP、TLS。
>
> **滚动账（3）：v6 shaped 的 profile 半部。** `src/snell_v6_profile.rs` 按引擎口径落地：BLAKE2b(种子 ‖ psk)
> → 七个命名空间 → padMin/padMax、记录前缀、mix（mode/rounds/stride/offset/block）、写入目标（writeSeq/
> writeBuckets/jitter/pct）与 salt 块（洗牌 + 掩码），以及三种 mix 的搬运规则。**引擎没有的就不做**：
> 无 padding generator（引擎写随机字节）、无 chunk 递增、无 firstRecordPadding（见 `ENGINE_FIRST.md` §4）。
> **滚动账（4）：v6 shaped 的记录层半部已落地。** `src/snell_v6_shaped.rs` 按引擎的 `sub_1001591C4`（写）
> 与 `sub_1001597C0`（读）落地：salt 块（随机块 + 洗牌掩码藏 16 字节真 salt）、每记录的随机前缀（作
> 密封头的 AAD）、随机 padding（作载荷的 AAD）、固定 0x3FFF 分帧、写侧把 padding 与载荷密文做 mix、
> 读侧先 mix 再开；密钥仍是 v5 的 `Argon2id(psk, salt)`。`cipher::Dispatch` 为此加了 `seal_aad` /
> `open_in_place_aad`（此前 AAD 恒为空串）。
>
> **两处本次取证修正了旧结论**：① mix **没有** handshake 变体（`sub_10015A02C(ctx, seq, padding,
> padLen, payloadCipher, len)`，mode/rounds/block/stride/offsetBase 各一，来自 ctx 的 `+151..+155`）
> —— 旧实现按 handshake 另取 rounds/stride 是我自研的错；② 引擎 mode 2 里 XOR 的 `0xDAA66D2C7DDF743F`
> 正是 `3 * goldenGamma`，即一条 label 3、命名空间为 mix 的 PRF，与 `mixing.go` 完全一致；同理 salt
> 掩码的 PRF 以 `0x51A7`（mixHandshakeDomain）为 `a`、以 index 为 `b`。
>
> **一处引擎自相矛盾的裁决**：零载荷（EOF）记录，写侧只发密封头、却把头里的 padding 域留在算出的长度上，
> 而引擎自己的读侧在「无载荷却声称有 padding」时报错（`padLen != 0` → 返回 0）；对端读侧则会去丢
> `padLen` 个字节。两边只有 `padLen = 0` 且不带 padding 时才都接受，所以 end 记录按此发。读侧仍宽容
> 丢弃对端可能带来的 padding。
>
> **滚动账（5）：接线与对端证据。** `snell_v6::Mode::Shaped` 是第三种 mode；`Seal`/`Open`/`Shape`/
> `OpenKind` 各加一支，`backend/snell.rs` 的 salt 步骤改成「问读者要多长」（shaped 的 salt 是个
> **块**，长度只在 profile 里）；shaped 写侧用 psk + salt 构造，读侧只用 psk。`scripts/interop.sh`
> 现在 v5 按 obfs 跑三轮、**v6 按 mode 跑三轮**，六轮全过（sing-box 1.14.1）——`v6 default` 那一轮
> 才是「两端各自从 psk 推出同一套 shaping」的证据，因为线上不发任何 profile 数值。
>
> **滚动账（6）：三条 mix 规则都有对端了。** 一个 psk 只落到 mode 0/1/2 中的一个（从 key 推出），所以
> harness 自己那把 key 只能验一条（它推出的是 mode 0）；`scripts/interop.sh` 现在额外跑
> `shadowcore-mix-0`（mode 1）与 `shadowcore-mix-8`（mode 2），**八段 Snell 全过**（sing-box 1.14.1，
> `ALL PASS`）。mode 2 那条最有分量：它的 PRF 是从引擎里读出来的（mix 命名空间下的 label 3，编译期
> 把 `label * gamma` 折成了 `0xDAA66D2C7DDF743F`）。
> 另欠：`mkcp`/`mux` 回炉未做。取证见 `SUPER_HANDOVER.md` §8b-53。

## 0. Fidelity 口径
- 可达成：架构等价 + 线协议互通 + 性能特征对齐。
- 不追求：逐行代码一致、复刻私有常数。
- 基准必须是**真实数据路径**（TUN→lwIP→流→AEAD→出站），而非 loopback 直连。

## 1. 语言与工程决策
- 语言：**Rust**（无 GC、零拷贝友好、交叉编译强、可与 C 库 FFI）。
- 替代：C/C++（最忠实原版，性能上限最高，维护成本高）；Go（已用于 v0.1 原型，保留作逻辑参照）。
- 工作区：**`cargo workspace`，已落地**（§8b-52/§8b-53）：根在 `core/`，成员是内核库（`shadowcore-legacy`）、
  前端（`shadowcore-cli`，二进制仍叫 `shadowcore`）与平台成员（`shadowcore-platform`：`poller`+`tun`）。内核里没有 `argv`/stdout/`exit`，应用层 `src/app.rs` 把
  「配置→运行中的内核」做成公开 API（`start`/`load_rules`/`install_dns`）——第二个前端＝一个新成员。
  ✅ **多平台地基（§8b-45…§8b-54）**：bin-only → lib + 瘦 bin → 前端独立成员 → 平台成员（`shadowcore-platform`）；
  等待、句柄、设备、日志都已成缝（`poller` 与 Windows 树逐字节相同；`Stream::socket`/`tun::Handle`；`tun/` 目录化为
  `mod.rs`+`utun.rs`+`linux.rs`；§8b-53 把 `poller`+`tun` 抽成 `platform` 成员 crate，内核里不再有一行 OS；§8b-54 把
  运行时打印收进 `src/log.rs` 的进程级 sink，前端用 `app::Note` 接，内核生产路径里不再有一处 `println!`/`eprintln!`）；
  `mmap` 有诚实的退化分支。
  **仍欠**：① `mux_pool`/`relay_pool` 仍整体 `#[cfg(unix)]`（Windows 上需另写后端）；② `platform` 的 windows
  一半未在本树验证（由 Windows 树自己的构建提供）；③ 内核仍带 `#![allow(dead_code)]`，等 U2–U8 接上再摘。
- 关键依赖（候选，按需引入）：
  - 用户态 TCP/IP：**smoltcp**（纯 Rust，易零拷贝）或 **FFI lwIP**（最忠实原版）。
  - 加密：**ring** / **RustCrypto**（AES-GCM、ChaCha20-Poly1305、SHA-224）/ **libsodium-sys**（FFI）。
  - QUIC：**quinn**（Hy2/TUIC/MASQUE/DoQ）。TLS：**rustls**（可选 **boring/openssl-sys** 以支持 REALITY/ECH）。
  - 异步/IO：**tokio**（或 `io_uring`）+ 平台 TUN 抽象。
- 交叉编译目标：`aarch64-unknown-linux-*`、`aarch64-linux-android`、`aarch64-apple-ios`/`-darwin`、`x86_64-pc-windows-*`。

## 2. 地基阶段（F，先全部做到最好）
> 每个 F 项均可独立验收，且被上层复用。**F 未达标不进入 U**。

- **F1 工程骨架**：workspace、CI（fmt/clippy/test）、交叉编译脚本、错误/日志基建。验收：`cargo build --target …` 全绿。
- **F2 TUN/收发包抽象**：`trait TunDevice`（Linux `/dev/net/tun`、Android `VpnService` fd、macOS `utun`）。验收：三平台各跑通“读到一个 IP 包”。
  ✅ **macOS 真机已收（2026-09-21，root）**：`sudo target/debug/shadowcore -tun-selftest` → `tun-selftest: PASS - read 84 bytes (ipv4, proto 1)`
  （84 = 20+8+56，即宿主机 ping 的回显请求；不是杂帧）。Linux/Android 两平台仍未在真机跑过。
- **F3 用户态 TCP/IP 接入**：smoltcp(或 lwIP FFI) 建 netif；`input(pkt)`/`output(pkt)` 回调。验收：能应答 ping（ICMP）与 TCP SYN-ACK。
- **F4 零拷贝缓冲层**：池化 `Buf`；pbuf/ByteBuffer ↔ 池化缓冲**无 memcpy**交接（对应 §2.2/§4.10）。验收：基准显示零拷贝路径无额外分配。
- **F5 TCP 流 FSM**：位掩码状态 + 流控（`remainWriteData`）+ 延迟 ACK 合并 + `tag=(gen<<32|len)`（对应 §2.4）。验收：单流大文件下载正确且 ACK 数与内核栈相当或更少。
- **F6 并发模型**：每组件串行队列 + `onQueue` 判定 + **合并定时器**（对应 §1.2/§4.8）。验收：万连接压测无锁争用崩溃、CPU 平稳。
- **F7 后端契约 + 注册表 + cipher 统一派发**：`trait Backend` + `registry[type]` + 单函数 cipher 跳转表（对应 §2.7/§2.8）。验收：新增后端/加密零改动核心。
- **F8 配置与 CLI**：加载 JSON（对齐 DLWServer 子集）；`-config/-gen-config/-version`。验收：配置驱动起停。
- **F9 测试/基座**：单元 + 属性/模糊测试 + 集成（TUN 环回）+ **三内核基准**（ShadowCore/Xray/sing-box，真实 TUN 流量）。验收：一键 `make test bench` 出数。
  ✅ `make test` / `make bench` / `make bench-tunnel` 已有；**三内核的 socks 口径已出数**（§G4）。
  🚧 **真 TUN 口径在建**：`ShadowRocket/ShadowCore-Legacy/scripts/bench-tun.sh`（客户端 → fake-IP 路由 → utun → 内核 → SS 出口 → origin；
  **只加一条 fake-IP 路由，不碰默认路由**，靠点对点 tun + `adopt()` 接受任意目的地址）。已有 `DRY_RUN=1` 可先审阅计划。
  三个内核各自的 tun adapter 都在脚本里（ShadowCore 的 `tun` 段 / sing-box 的 `tun` inbound / Xray 的 `proxy/tun`），**尚未在 root 下跑过**；
  但三份配置已由各自的工具验过并**固定进门禁**：`make preflight`（= `PREFLIGHT=1 bash scripts/bench-tun.sh`，非 root 才能跑）→ shadowcore 解到权限边界、`sing-box check` exit 0、`xray -test` 解到需 root。
  ⚠️ 注意口径差异：三个内核在真 TUN 下都是“客户端 → 设备 → 用户态栈 → AEAD 出站”，但进入设备的方式不同（我们是配置的监听端口 + 任意目的地址）。

## 3. 上层阶段（U，地基达标后）

> 每一项后面的“✅/⚠️ + 证据指针”是收尾时补的**现状**（而不是计划时的愿望）。
> 验收门 G0–G4 与逐条例外在 `SUPER_HANDOVER.md` §6e；逐步证据在 §8。

- **U1 Shadowsocks 全 AEAD**：AES-GCM/ChaCha20-IETF-Poly1305/AES-CFB… 与真实节点互通。
  ✅ AES-GCM / ChaCha20-IETF-Poly1305 与 **Go 独立实现三层互通**（帧层 + 后端 + 整机）；KAT 由 Go 生成。
  ⚠️ AES-CFB 系列未做（引擎的 `method->id` 表里是 AEAD 与自研变体，CFB 不在已记录的那几条上）。
- **U2 Trojan / VMess / VLESS(+VLESS-Enc)**。
  ✅ Trojan（含 TLS，CA 钉住）、VMess、VLESS 均已与 **Xray** 双向互通；另外补了 **SOCKS5 出站**（RFC 1928/1929）。
  ✅ **VLESS-Enc 已实现**（`core/src/backend/vless_enc.rs`；§6.2 那句 “x25519+HKDF” 是错的，按 `analysis/FORMATS_RECOVERED.md` §7 确证的真构造写）：
  配置串 `mlkem768x25519plus.<native|xorpub|random>.<1rtt|0rtt>[.<padding>].<key>...`（`encryption=`）；
  KEX = X25519 + ML-KEM-768，KDF = **BLAKE3 的 derive-key 模式**（`derive_key` 要裸字节 context，Rust 那个 crate 只收 `&str`，
  所以这里把两段 BLAKE3 写出来了，并用两套证据钉住：crate 对文本 context、**Go 实现（lukechampine/blake3）对裸 context 的向量**），
  AEAD = AES-256-GCM / ChaCha20-Poly1305，nonce 先增后用，数据帧 = `17 03 03 <u16 BE>` 且**头自身即 AAD**；
  握手记录（交换/票据/padding）**不带**那个五字节头。验收：10 条单测（含 NIST SP 800-38A 的 AES-256-CTR 向量、
  Go 的四组 KAT、用自己持私钥的 X25519 NFS 密钥把客户端 hello 逐记录开出来、两向 records 一趟 20000 字节且分段读）。
  ✅ **与真实 Xray 互通（已验）**：`scripts/interop.sh` 新增 `=== vless encryption (peer: Xray) ===` 段，密钥对由 `scripts/enc-keypair.go` 现场生成
  （Xray 的 inbound 收 64 字节 ML-KEM-768 seed，客户端收 1184 字节封装公钥），测试**故意拨两次**：第一条跑完整前向保密握手并拿到票据，
  第二条复用它（读的是节点随机半而不是 padding——另一条读路径）。证据：`vless_enc_carries_a_body_both_ways_through_a_node` 一次通过，
  origin 日志两条 `GET / HTTP/1.0 200`。这条测试当场拓回两个真 bug：读侧的 peer AEAD 没交接、写侧用了对端的 ctx（两边都不是彼此的）；
  以及票据句柄取错了——引用是在**原地**解密后取前 16 字节，所以发回去的是明文而不是密文。
  ✅ **票据被拒后不再重试那张票据**（§8b-36）：引用那条“0-RTT 被拒就重拨”在这里落到了它唯一能落的位置
  ——**恢复会话的第一次读**（`resume` 只写 hello 就返回，节点的应答在第一次读才到，所以 dial 看不到拒绝），
  那一读失败就把缓存里的票据清掉（`Conn::read` → `Client::ticket`），下一次 dial 自然是完整握手。两条单测：
  恢复会话首次读失败后 `has_ticket()` 变假；过期票据不被用于恢复（握手会当场失败，而恢复不会）。
- **U3 DNS + Fake-IP**：UDP/TCP/DoT/DoH/DoQ + ECH；fake-ip 池与反查（对应 §2.6/§6.15）。
  ✅ 伪 IP 池 + 反查；UDP/TCP（含 RFC 1035 §4.2.2 截断重试）/DoT/DoH(H1 + H2)/**DoQ（RFC 9250）** 均完成，
  五个传输在 `interop.sh` 里**各自有独立对端**（Go 节点 / Xray / quic-go），DoQ 的客户端保留一条连接并按查询加流（§5.5.1）。
  ✅ **ECH 握手半边也做了**（本轮）：`Server.ech`（base64）+ `ech=` + `tls::connect_ech`；两个 provider 同构、按配置选
  （`tls::ring_provider()` 把 ring 钉成默认，只有 ECH 那条走 aws-lc-rs 的 HPKE）；代价实测 **+2.03 MiB**（现 7.46 MiB）。
  证据：从 ClientHello 字节里断言扩展 `0xfe0d` 在、且**外层 SNI = 配置里的 public_name**（对照组两者都无）。
- **U4 规则引擎**：四源自适应（内存 Trie / SQLite 后缀走查 / dastrie / MMDB）（对应 §3.1/§6.17）。
  ✅ **四源里的第三个已做完：MMDB**（§8b-42）—— `GEOIP`/`IP-ASN` 不再被硬拒。
  ⏭ **逻辑规则 `AND`/`OR`/`NOT` 已做完**（§8b-47：语法 `OP,(child,child)`、嵌套、
  短路求值，以及 `NOT` 只问第一个子项 + `resolved`/`no-resolve` 的真语义）。
  ✅ **mKCP 可靠层（§8b-48）+ 接线（§8b-49）都已做完**：发送窗口/接收窗口/RTT-RTO/快重传/ack 列表全在 `mkcp_conn.rs`，
  `backend/mkcp.rs` 的 `MkcpStream`（UDP socket + 定时 `flush` + `next_timeout` 做中继 poll 上限）把它变成可中继的流，
  `config` 的 `kcp` 键 + `vmess::open_socket` 接上配置，`interop.sh` 有 `=== mkcp (peer: Xray) ===`。
  ⏭ **仍欠（功能）**：mKCP 剩余几层——obfs 头 / AES / FEC / `seed` / kcptun 块密码。
  ✅ 匹配半边 + 接线；**四源实现了两源**：小集内存（索引）/ 大集 SQLite（`hostCount <= 1023` 是规范阈值，
  后缀走查逐标签去首），并有**阈值两侧的差分测试**（40×300×40，两源必须答案一致）。
  ✅ **`RULE-SET`/`DOMAIN-SET` 文本加载已实现**（按 `analysis/FORMATS_RECOVERED.md` §3 的还原读法，**原地展开**以保住“第一条命中”的顺序）。
  ✅ **dastrie 已实现到“能读、能写、能枚举”；接成规则源停在“待确证”上**：`core/src/dastrie.rs` 里有容器解析（`XDAT`/`SDAT`、
  header_len==16、`TBLU`/`SDA5`/`TAIL`）、五字节 unit 的走查（负 offset = 叶子，尾部比对 + 值宽由 magic 定）、
  `entries()` 的 DFS 枚举（把一个编译文件变成可加载的键值集），以及一个构建器（`Builder::save`，与
  引擎的 `trie_save` 同形），6 条单测：容器往返、**TBLU 必须来自文件**（把表换掉就该读不出来）、
  压缩叶子（尾部是 key 的剩余部分）、`SDAT` 的 32 位值、坏文件报因、枚举与走查不得矛盾。
  构建器三处刻意的选择：表用恒等表（引擎按字节频率排序）、**每个节点的 base 唯一**（双数组允许两个
  节点共用 base，但那样一次走查会落到别的节点的同标签槽上）、尾部 0 号字节不可寻址（`-offset` 的负号）。
  ⏭ **为什么没接成源**：trie 不带策略文本，而本内核的语义是“**第一条命中**”——顺序在 trie 里只能靠
  **优先级打包**表达，而还原里那一段（值 bits16-31 = 优先级）只有**中等置信度**（`FORMATS_RECOVERED.md` §1.5/§1.7）。
  编一个能解析却无意义的编码，不如把这条留在“待确证”。**MMDB 这一条已做完**（§8b-42）：
  `core/src/mmdb.rs` 自己读格式（按 `MMDB_open` 的方式 mmap），键路径就是引擎仅有的两条
  （`country.iso_code` 与 `autonomous_system_number`，未命中是 `--`/`0`，**没有**回退）；
  `GEOIP`/`IP-ASN` 由 `rules.rs` 匹配（`geoip=`/`asn=` 给路径，不给就在配置旁找那两个名字），
  没装数据库时那两行仍由 `unsupported()` 报告。
  验收：与 **MaxMind 官方读取器**（`scripts/mmdb-peer`，模块缓存里离线可建）对引擎自己的两份库
  逐条差分 517 个地址（`=== mmdb (peer: MaxMind's own reader) ===`），外加规则层“哪一行命中”的断言。
  这一格当场拓回一个真 bug（指针的结束宽度），并补了手搓单测钉住它。
  注：那项分析还**改写了**本项目当时对类型位的猜测（不是节点存 1/2 位，而是 key 前缀 + 值低 4 位掩码）。
- **U5 传输抽象**：Chain/Socket（TLS/mux/HTTP2/连接池/多跳）（对应 §2.9/§6.16）。
  ✅ TLS 包装、HTTP/2 层（帧 + HPACK）、**WebSocket obfs**（RFC 6455，作为 SS 的内层传输）。
  ✅ **多跳已实现**（ID 挖清后，不再是“未记录格式卡住”）：`core/src/backend/front.rs` 是**前置跳**——对代理做标准
  **SOCKS5 CONNECT**（RFC 1928：`05 01 00` + ATYP + addr + u16 port(BE)）/ **RFC 1929** 口令，或 **HTTP CONNECT**
  （口令是 `Basic base64(user:pass)`，base64 编码器也就是为此而加）——**逐跳嵌套就是多跳**（引擎的 `DLWChainBackend`）。
  配置：`proxy=<host>:<port>` / `proxy_type=socks5|http` / `proxy_user=<名>` / `proxy_pass=<密码>`（JSON 名 `front`），
  随节点描述（`Server.front`）传到每个后端，所有“拨节点”都过 `connect_to_node`（`direct` 故意不过：直连没有节点可达）。
  验收：7 条单测（两套握手的字节级断言 + 拒绝路径 + base64 已知值 + **两跳端到端**：echo 源 + 两层转发跳，节点设在第二跳）。
  ✅ mux：**帧层已实现**（`core/src/mux.rs`：8 字节小端头 + 五个命令 + `UPD` 的 `[u32 consumed][u32 window=0x200000]`，6 条单测含字节级布局、部分帧等待、版本/命令/长度不合法就拒、以及“Gost 的 `wrapPayload` 不是 smux”那条陷阱）；**承载层已做一半**：`core/src/kcp.rs`（KCP 传输：模式表就是引擎的 fast/normal/fast2/fast3、MTU 与窗口、消息边界；5 条单测含两会话互通与丢包重传）与 `core/src/mux_session.rs`（帧跑在 KCP 上：开流/载荷/FIN/窗口，按流分发；4 条单测含多流并发与丢帧重传）；**snappy 已实现**（`core/src/snappy.rs`，7 条单测）：IDA 取证的 `-[DLWSnappyStreamReader input:length:]` 状态机证明它是 snappy 的 **framed stream**（`[chunkid][u24 LE len][masked crc32c][body]`，`0xff` 标识符无校验和），引擎的 `wroteStreamHeader` 说明标识符一 条流只写一次；所以帧是**包在 snappy 字节流里的**（`mux_session` 的 `inbox` 就是为此而设），`nocomp` 是开关且默认开启（v2ray 的字段含义） —— 不把它当成可用的 mux 会话。
  ⚠️ **KCP 那个形状仍没有可靠层，但它的段编解码已实现并对过对端**（§8b-38）：`kcp.rs` 用的是
  ikcp 的线格式（u32 conv、小端），而 Xray/v2ray 的 mKCP 是**另一套** —— 所以新加了
  `core/src/mkcp.rs`（三 种段的编解码，5 条单测）与 `core/scripts/mkcp-peer`（一个导入
  `transport/internet/kcp` 的 Go 程序）：interop 段 `=== mkcp segments (peer: Xray's own code) ===`
  把我们的字节交给 Xray 自己的 `Serialize`/`ReadSegment`，双向都过。**缺的是它下面的可靠层**
  （发送队列/接收窗口/重传/输出循环/拥塞，即 Xray 的 `kcp.go`/`sending.go`/`receiving.go`）、
  混淆头（`DLWMkcpObfs`）与 kcptun 的块密码（`DLWKcpBlockCrypt`）。
  ikcp 的线格式（u32 conv、小端），而 Xray/v2ray 的 mKCP 是**另一套**：`[conv u16 BE][cmd][opt]
  [ts u32 BE][number u32 BE][sendingNext u32 BE][len u16 BE][载荷]`（18 字节开销，引擎的
  `DLWMkcpDataSegment` 逐字段相同）。要接 Xray 的 `network=kcp` 得先把 v2ray 那套 KCP 实现出来，
  那是新写一个可靠传输，不是接线；而接 kcptun（ikcp + 块密码 + FEC + smux，即本内核 `kcp.rs` +
  `snappy.rs` + `mux_session.rs` 的组合）缺的是 kcptun 的块密码（`DLWKcpBlockCrypt`），这台机器上
  也没有 kcptun 可以对。两条都写清了，选哪条是下一轮的事。
  要接它得先有 kcptun 的块密码（`crypt`/`key` 与 FEC），那是故意不做的一半。
  ✅ **连接池已做**（`core/src/mux_pool.rs`，§8b-29）：`Pool`（`server.uuid` 为键的组 + 一个 u16
  的流 id 计数器）、`Session`（smux 帧跑在**节点自己的连接**上，一条连接一个驱动线程）、`MuxStream`
  （每个流一对 `UnixStream::pair()`，让 relay 能按描述符驱动它，等价于引擎的 `DLWMuxSocket`）。
  已实现：`SYN` + 地址块（地址是流的**头几个字节**，不是 `SYN` 载荷：帧层拒收带载荷的 `SYN`，
  而 `-[DLWTrojanBackend backendHandshake]` 把 `generateMuxData` 当**协议自己的目标头**发出去）、
  `PSH`/`FIN`/`UPD` 与按窗口的发送配额、`maxReuseTimes` 与 30 s 空闲回收、4 个单测（两条会话跨流
  双向收发 + 半关闭、池复用/到限新建、地址块各种形状往返）。
  ✅ **已接进配置**（`core/src/backend/mux.rs`，§8b-30）：`mux=1` 在节点上就把后端包起来——外层用
  `v1.mux.cool:666` 拨（`Vmess`/`VLESS` 自己的 `dial` 把这个名字变成 `command=Mux`），每条流拿到
  会话上的一个流；池按**节点身份**（type/host/port/凭据/method/tls/obfs）归档，同一条节点共享一个
  池（引擎的 `server.uuid` 这里没有这个字段）。不给能接的节点（`Shadowsocks`、`Trojan`）就**按名字拒**，
  不静默降级。4 个单测（第二条流不重拨、配置开关与拒绝词、池按节点键、magic 地址一致）。
  ✅ **与真实 Xray 互通（已验）**（§8b-33/§8b-35）：`scripts/interop.sh` 新增 `=== mux (peer: Xray) ===` 段，
  **VLESS 与 Trojan 两种**各跑一次，两条流走同一个 mux 会话（第二次只花了一个新 session id，没有再拨），
  origin 的 body 回来。
  **这一段当场拓回三个真 bug**：帧层用错了（拿 KCP 那套 smux 去跑 VLESS mux，而引擎与 Xray 的
  mux 帧是 `DLWV2rayFrame`/`common/mux` 那套：`[metaLen][sessionId][status][option][net][port][addr]`）、
  **mux 请求头不带地址**（写了地址就是让节点把端口的两个字节当成第一帧的元数据长度，Xray 回
  `invalid metalen 666`）、以及**空载荷的帧不带长度字段**（option 字节才是“后面有载荷”的根据）。
  ✅ **Trojan 的 mux 也通了**（§8b-35）：不需要另一个头——“要一条 mux 连接”就是**拨那个 magic 名字**，
  而 Trojan 本来就是用 `CONNECT` + 目标地址拨的，所以 `mux=1` 的 Trojan 节点自然走通（Xray 的同一个
  interop 段对 Trojan 也 PASS）。
  ✅ `isSingleMode`/`isPoolMode` 已落地为 `mux_pool::Mode`（2026-09-22，引擎取证：
  `-[DLWMuxSessionGroup addSession:]` 里的 `setObject:forKey:tail:_isPoolMode`、`bringSessionToHead:`、
  以及 `isSingleMode` 下只看 `_session` 不入 map）：`Single` = 一条会话；`Group{pool}` 决定新会话装尾
  （池：先挑最旧）还是装头（否则：先挑最新），用完 `prefer()` 提到队首。**空闲清理也已落地**：
  `IdleOptions` + `set_idle_option`（引擎的 `"检查间隔,超时,保底"` 串与其自身归一化）+ `observe()`
  打空闲戳 + `perform_idle_cleanup(now)` / `remove_idle_before(cutoff)`（判据即引擎的
  `total == 0 && 0 < idleSince <= cutoff`）。**仍未做**：`DLWDispatchTimer` 那个定时线程（现在靠调用方
  按 `check` 间隔调 `perform_idle_cleanup`，故比引擎最多晚一个间隔）、与 HTTP/2 版管理器。
  `minIdleSession`（选项串第三个数字）已查清：二进制里它只被 `setIdleOptionWithString:` 写、被
  `-minIdleSession` 读，而该 getter 的 xrefs **只有一条 data 引用（0x1007564a0），没有代码引用**；语料里
  `performIdleCleanup` 与 `removeIdleSessionsBefore:` 也都不读。所以本实现「解析并保留、不应用」与现有证据
  一致——唯一不能排除的是 ObjC 选择器那条动态路径（语料未导出调用者）。
  ✅ 那两个开关已成为节点字段：`single_mux`（引擎的 `isSingleMux`，选 `Mode::Single`）与 `keepalive`
  （引擎的 `keepalive`，即 `"检查间隔,超时,保底"` 串，空串=引擎默认），按 JSON 读（同 `mux` 的写法），
  且两者都进了 `pool_key`（一节点一池，差异不共享）。
  ✅ **KCP 的 FEC 已落地（`core/src/mkcp_fec.rs`）**：线格式 `[seqid u32][type u16][SIZE u16][payload]`，
  `typeData=0xF1` / `typeParity=0xF2`；一组 = `dataShards` 个数据包 + `parityShards` 个奇偶包、seqid 连号、
  码字 = 偏移 6 到最长包（零填充）；GF(2^8)（多项式 `0x1d`）+ 系统式 Vandermonde（与
  `klauspost/reedsolomon` 的 `buildMatrix` 同构），重建照抄对端的 `ReconstructData`（取最先到达的
  `dataShards` 个分片求逆，逆矩阵第 i 行就是重建第 i 个缺失分片的系数）。
  **证据**：KAT 与 `core/scripts/mkcp-fec-peer`（用 kcp-go 自己的 RS 库打印的向量）**逐字节相同**，含丢包
  重建结果；另 4 条单测：不连续集不发奇偶但 seqid 仍进、分片不足不重建、类型与槽位不符被拒、重复包不算数。
  一处**未定**并已写进模块头：引擎读侧按 `SIZE-2` 取段，这里按 kcp-go（跳过 8 字节、用包长）；引擎写侧不在
  语料里，所以它往 SIZE 写什么没有取证。**已接线**：`Tune.datashard`/`Tune.parityshard`（引擎
  `DLWKcpConfig` 的两个键名，节点上按 JSON 读 `datashard=` / `parityshard=`，`vmess.rs` 在拨号前用它建 Tune
  并校验这两个数）→ `Conn::flush` 把每个段封成一个 FEC 包、`Conn::recv` 拆回来并把重建出的段喂回 KCP。
  默认 `0/0` = 关，所以与 Xray 的互通不受影响——Xray 这一版的 mKCP 根本没有 FEC（v2ray v5 也移除了），
  对端只有 kcptun/kcp-go 这一支。**端到端单测**：丢一个数据报由奇偶包恢复、**不需要重传**；连续性门限用
  kcp-go/ikcp 的默认 RTO（`IKCP_RTO_DEF` = 200ms），否则未测量前 `rto = 0` 会让奇偶永不发出。
  ✅ **节点侧的 mKCP 旋钮也接上了**：`Server.kcp_tune`（JSON `kcp_tune`），键名就是引擎
  `-[DLWMkcpConfig initWithJSON:]` 读的那五个——`mtu`(1350) / `tti`(50) / `uplinkCapacity`(5) /
  `downlinkCapacity`(20) / `congestion`(false) ——`vmess.rs` 用它建 Tune。同一方法还读 `header` 与 `seed`，
  而内核没有 obfs/AES 这两层，所以用 `deny_unknown_fields` **按名报错**而不是静默丢弃。`write_buffer` 不是
  `kcpSettings` 的键（引擎也不从那里读），所以保持内核默认。in-flight 公式已核实为引擎口径：
  `capacity/mtu/(1000/tti)`、下限 8。
  ✅ **`header`（obfs）也接上了（`core/src/mkcp_obfs.rs`）**：五种定长形状——srtp(4B) / utp(4B) /
  wechat-video(13B) / dtls(13B) / wireguard(4B)——逐字节取自引擎的 `DLWMkcpObfsSRTP/UTP/Wechat/DTLS/
  Wireguard` 的 `serializeBytes:`，并与对端 `finalmask/header/<name>/conn.go` **互为 byte-for-byte 对照**
  （引擎的常数写成 native-LE 字面量，线上字节一致）。`Tune.header` 就是 `kcpSettings` 的那个键；头在
  **最外层**（`flush` 最后加、`recv` 最先去），FEC 在它里面。读侧与两侧实现一样只跳过定长；计数器
  srtp/utp/wechat/dtls 与对端一样从随机起步。**按名拒绝**：`dns`（一整个 DNS 应答）与 `custom`（调用方
  提供的 mask）；✅ **该层已落地**：`mkcp_conn::Tune` 新增 `seed`（serde 键与引擎同名），`Conn` 在 **obfs 之内**加
  `crate::kcp_crypt::Aead`。顺序**取证而来**：`-[DLWMkcpConnection writeSegment:]` 先 `[config security]` 的
  `seal:` 再 `[config obfs]` 的 `serialize:`，`doReadSegments` 先按 `[DLWMkcpObfs size]` 去头再 `[crypt open:]`；
  这条 Xray 路上**没有 FEC**（与“Xray/v2ray v5 无 FEC”一致）。测试 `the_seed_seals_inside_the_header_and_only_the_pair_reads_it`
  证明：头在最外、明文不在线上、同 seed 能读并回 ack、**错 seed 连 ack 都发不出**。以下为取证记录：
  `seed`（安全层）仍未实现，是**报错而不是静默**——但契约已取证（2026-09-23）：
  `-[DLWMkcpConfig initWithJSON:]` 读到 `seed` 就 `[[DLWMkcpCrypt alloc] initWithSeed:seed]` 并 `setSecurity:`；
  而 `-[DLWMkcpCrypt initWithSeed:]` 是 **AEAD**：`sub_1002EA1FC(seed, len, out32)` 先派生 **32 字节**，再
  `EVP_EncryptInit_ex(ctx, cipher, NULL, key, NULL)`，随后 `EVP_CIPHER_CTX_ctrl(ctx, 9, 12, 0)`——ctrl 9 +
  12 即 **12 字节 nonce** ⇒ 与 kcp-go 的 `aeadCrypt`（`Seal/Open/NonceSize/Overhead`，`DLWMkcpCrypt` 同名同形）
  是同一个东西，即 **AES-GCM**，与 `crate::kcp_crypt` 现在只做的 CFB 形态是**兄弟分支**（也就是 `DLWKcpBlockCrypt`
  里那个 `aeadMode`/`noceSize` 分支）。**已查清（2026-09-23，用 IDA MCP `decompile` 直接读——语料里没有这个函数）**：`sub_1002EA1FC` 就是 **SHA-256**：
  `sub_100270394` 写下的八个常量正是 SHA-256 的 IV（`0x6a09e667/0xbb67ae85/0x3c6ef372/0xa54ff53a/0x510e527f/0x9b05688c/0x1f83d9ab/0x5be0cd19`），
  末尾 `a1[27] = 32`（摘要长度），另有 update / final 两支。⇒ **`seed` 的完整契约：`key = SHA-256(seed)[0..16]`**
  （调用方的 `v16[16] = 0` 正是“取前 16 字节 + NUL”）→ **AES-128-GCM**（12 字节 nonce）⇒ 与 kcp-go 的 `aeadCrypt` 一致。
  ✅ **已落地（`5536006c`，门禁全绿）**。走过的坑：头一次 `make test` 卡在 **fmt**（跑 `cargo fmt` 即过），
  第二次卡在 **clippy** —— `Nonce::next` 与 `Iterator::next` 撞名（`clippy::should_implement_trait`），
  改名 `advance()` 后过；最后一次门禁全绿：`cargo test kcp_crypt` **7 绿**（含对端三条 KAT）。
  若要重放/复核：`python3 ../../analysis/install_kcp_aead.py && cargo fmt`。
  内容：在 `crate::kcp_crypt` 加 AEAD 兄弟（`Aead`）（AES-128-GCM + 12 字节 nonce，nonce 随报走、两端从线上读它），
  向量由 `core/scripts/kcp-crypt-peer` 用 `kcp.NewAESGCMCrypt` 产出（**已产出**：三条 KAT 逐字节相同，含整块/纯尾块/多块；顺带记下对端行为——`kcp-go` 的 `aeadCrypt.Seal` 要求 `dst` 非 nil 且 `cap-len ≥ 明文+Overhead`，这是它自己的帧约定）。
  ✅ **它的活对端验证做成了（2026-09-23）**：Xray 这一版把 header 换成了 `streamSettings.udpmasks`（类型名
  `header-srtp`/`header-utp`/`header-wechat`/`header-dtls`/`header-wireguard`，另有 `header-dns`/`header-custom`，
  均已取证）——但**这次没有把它固化成 interop 段**：我按此把 mKCP 段改成六种 header 各跑一轮，第一次（19:07）
  **六轮全过**，可随后用**同一份代码、同一份配置、同一个可用的 origin**（curl 先证明它服务）重跑，
  `none` 稳定通过而**五种 header 稳定失败**（30s deadline 到期，节点侧 Xray 反复 `kcp: Connection closed`、
  从未 `accepted tcp` 到 origin）。即：**一次通过不能当证据**，所以整段回滚，interop 仍只跑 `none` 基线。
  **待查**：同一配置时而通时不通。**已排除两个猜测**：① 不是“启动竞争”——把 Xray 就绪等待从 1s 提到 4s，
  两次重跑仍双双失败；② 不是测试调用方式（`--lib` 与否都失败）。**目前最有指向的观察**：失败时 Xray 日志里
  **KCP 会话是建起来了的**（`connection ends > vless/inbound: unable to set read deadline`），说明我们的头
  **被正确读到了**（opening 那层没问题），死在会话内部：节点约 10s 后关闭、从未 `accepted tcp` 到 origin。
  结合当时宿主**网络不稳**、而 `none` 仍稳定通过，先怀疑“首个请求数据报/握手包丢失后会话超时”——下次带
  `tcpdump -i lo0 udp` 抓一次失败的 `srtp` 会话，看两个方向的包是否都到了。
  ⚠️ 顺带修了一个真 bug（**已保留**）：忽略型用例 `mkcp_carries_a_body_both_ways_through_a_node` 的等待循环
  原本**没有截止时间**（只在 would-block 上 sleep 5ms 重试），节点不应答时会无限自旋——上一轮那次它空转了 19 分钟
  才被人工终止；现在加了 30 秒 deadline，上面这些失败都是靠它才“可观测”的。另：测试现在会读
  `SHADOWCORE_MKCP_HEADER`（缺省为空 = 无头），为下次重试留好了钩子。
  另有一条教训：中途把 14 分钟的**编译时间**、以及 `python3 -m http.server` 静默未监听（改用 `--bind 127.0.0.1`
  并用 curl 先证明它服务）都曾误当成“混淆层失败”，排查时先把环境变量钉死。
- **kcptun 路的块密码（`core/src/kcp_crypt.rs`）**：引擎的 `DLWKcpBlockCrypt`。✅ 密钥派生、密码器与成帧已落地，
  并与**对端的库逐字节对齐**：`-[DLWKcpBlockCrypt initWithPassword:keySize:]` 调
  `CCKeyDerivationPBKDF(kCCPBKDF2, kCCPRFHmacAlgSHA1, "kcp-go", 4096, 32)` —— 即 kcptun 的
  `pbkdf2(key, "kcp-go", 4096, 32, sha1)`；密码器取这 32 字节里的 `keySize` 字节（aes-128 取 16）；
  密文是 kcp-go 的 CFB（固定 `initialVector`、**每次调用重播** ⇒ 逐包无状态；不足一块的尾巴只异或 keystream
  前半段、不动状态）；成帧是 `crc32(明文) BE(4B) ‖ 密文`，正是 `decrypt:length:` 读回并**先校验**的形状。
  KAT 由 `core/scripts/kcp-crypt-peer`（导入 kcp-go 自己的 `NewAESBlockCrypt` + kcptun 的派生）产出，覆盖
  整块/纯尾块/多块三种长度；4 条测试：密钥、三组密文与帧、错校验被拒、0..80 全长往返。
  ✅ **已接进 `kcp.rs` 那条路（`fc0dcf88`，门禁全绿：`kcp::` 13 过、`mux_session` 5 过）**。以下保留取证与两次试错的记录：取证与控制流：
  `-[DLWKcpSession update:length:]` 里 `if (!block) goto`，decrypt 在最前，随后校验 crc32（不过就只记一条
  `invalid checksum` 并**不接收**），FEC 分支读的是 `&a3[self->overheadSize]`（跳过帧头）⇒ **crypt 最外、FEC 在内**，
  与 kcp-go 自己的管线（`KCP output -> [FEC] -> [Encrypt]`）一致。写法：`Tune` 加 `crypt`/`key`（默认 `aes` +
  kcptun 的 `"it's a secrect"`）与 `datashard`/`parityshard`；发在 `Wire::write`（KCP 每段调一次）里 FEC→crypt；
  收在 `Session::feed` 里 crypt→FEC→KCP；新增 `drain_datagrams()`（因为分段边界不能丢）。
  **`cargo test kcp::` 12 条全绿（KCP=0），但全库有 1 条红**：`mux_session::tests::a_stream_crosses_with_compression_on`
  —— 它的测试把 `drain()` 的**拼接缓冲当一个数据报**喂回去；没密码器时 KCP 自己按段解析所以一直没暴露，
  上了密码器就解不了帧了。**下次只需两步**：① 把 `mux_session` 测试改用 `drain_datagrams()` 逐报喂（这是真 bug，
  不是权宜）；② 重新落 `kcp.rs` 接线 + 两条新测试（`recv` 需要推进时钟，同仓库其它会话测试的 pump 写法），
  然后门禁+提交。
  **已实测（2026-09-23 晚，第二次尝试）：**① mux 侧那一步是对的——把 5 处循环 + 1 处丢包循环改成**逐报**、并补 6 处 `Tune` 克隆后，
  `cargo test mux_session` **5 条全绿**（含原先那条红），所以那确实是这层暴露出来的**测试 bug**，不是权宜；
  ② `kcp::` 里**密文那条新测试通过了**，两个关键点：`pump` 的时钟必须由调用方持有（自带从 0 起跳会触发“时钟非单调”的坑），
  且 `send` 后要 tick 到**超过 flush interval** 才会写数据；③ 仍红的是 **FEC 那条**：拿到 0 个数据报——奇偶包要等
  `rto`(200ms) 才发，而拥塞控制开着（`fast` 的 `nc=false`）时第二段要等 ack，测试里没有对端应答 ⇒ 分组**永远不齐**。
  **更正**：`nc: true` 这一半是有效的——加上它之后失败点从“0 个数据报”移到了 `src/kcp.rs:469`，
  即 `datagrams.len() >= 3` 已经过了（分片发得出去 ✓），剩下的红在 **FEC 解码/恢复那一段**（喂入“丢了第一个分片的
  两组分片 + 奇偶”时没能还原）。所以下次的两步是：① 保留 `nc: true`；② 查解码侧为何没恢复（先看 `mkcp_fec::Decoder::input`
  在“首个分片缺席”时的分组建立条件，必要时改成两个会话互相 pump 给真实 ack）。把这两步与接线合起来落地约需 2 轮。
  **收尾（`fc0dcf88`）**：真因不是解码器，而是我在 `Session::feed` 里漏了 `mkcp_conn::recv_fec` 早已写明的两条约定——
  ① **数据分片当场就要送 KCP**（不管奇偶有没有重建出东西），② 重建出的码字是 `[SIZE][segment]`，要**跳过 2 字节**。
  补上后 `kcp::` 13 条与 `mux_session` 5 条全绿，全库门禁通过。下一步：给这条路接一个**调用者**，以及补其余
  密码名（blowfish/3des/xor/salsa20）与 AEAD 分支。
- **kcptun 路（`core/src/kcp.rs` + `core/src/mux_session.rs`）的调用者：选定规则已取证（2026-09-23）**。
  引擎的选择器是 `-[DLWServer sessionClass]`：先看 `supportsHTTP2` ⇒ **`DLWHTTP2Session`**；再看会话名，
  **`"kcptun"` ⇒ `DLWKcpSession`**（其后依次 `"cloak"`⇒`DLWCloakSession`、`"gost"`⇒`DLWGostSession`…）。
  另一条证据：引擎的 mKCP（`DLWMkcpConnection`）是挂在 **V2ray session 之下**的传输 ——
  `-[DLWV2raySession writeData:withTimeout:streamId:]` 里走 `[self kcp]`，所以"Xray 路"就是 `DLWMkcpConfig` 那条，
  与 `DLWKcpConfig`/`DLWKcpSession` 的 **kcptun 路是两条不同的路**。
  `DLWKcpConfig` 的属性与默认（`configWithDictionary:` 的 CFSTR 直接读出）：`mode`(默认 `fast`)、`crypt`(默认 `aes`)、
  `key`、`keepalive`、`smuxver`（另按前几次取证还有 `nocomp`/`acknodelay`/`rcvwnd`/`dscp`/`datashard`/`parityshard`）。
  ⇒ **接线规格**：节点给一个会话名，`kcptun` 时选这条路，并把上面这些键（`crate::kcp::Tune` 已有 `crypt`/`key`/
  `datashard`/`parityshard` 与 `by_mode` 的四种 mode）——✅ **已补 `keepalive`/`smuxver`**（含引擎的归一化：
  `keepalive <= 4 → 5`、`smuxver != 2 → 1`，均有测试），**kcptun 路的键集已定死（取自 `DLWKcpConfig` 各 getter 的 dump，正好 12 个）**：
  `crypt`/`key`/`mode`/`mtu`/`datashard`/`rcvwnd`/`parityshard`/`dscp`/`nocomp`/`acknodelay`/`keepalive`/`smuxver`
  —— **没有** `tti`/`uplinkCapacity`/`downlinkCapacity`/`congestion`（那四个是 `DLWMkcpConfig` 那条 Xray 路的）。
  其中 `kcp::Tune` 已有 9 个（`mode` 走 `by_mode`、`nocomp` 即 `compress` 取反），✅ **12/12 已齐**（最后补的 `dscp: u32` 与 `acknodelay: bool`；类型取自各自 getter 的 dump，
  这两者 `configWithDictionary:` **没有归一化** ⇒ 默认就是零值 0/false，与 kcptun 自身默认一致，均有测试）。
  ⇒ 这条路的**配置面**至此完整。剩下的是**行为接线**（`dscp` 落到 UDP socket 的 TOS、`acknodelay` 落到 KCP 的 ack 处理；
  目前两者只是被携带）与**调用者**（会话名 `kcptun` ⇒ 选这条路）。**选择规则已实现**（`kcp::SessionKind::parse`）：空串或 `kcptun`
  ⇒ `SessionKind::Kcp`，其余**按名拒绝**并把引擎见过的名字写进错误里；测试覆盖大小写与两侧空格。
  **节点上的键名已取证：`plugin`** —— `-[DLWServer sessionClass]` 里 `supportsHTTP2` 先判，随后取
  `v4 = [DLWServer plugin]` 再 `isEqualToString:@"kcptun"`（其后 `cloak`/`gost`/…）。
  ⇒ 接线只剩：给 `Server` 加 `plugin`（缺省空串 ⇒ 不走这条路 ✓ 与 `SessionKind::parse("")` 一致），
  非空时交给 `kcp::SessionKind::parse`，`Kcp` 就构造这条 KCP 路（配置面 12/12 已就绪）。
- **kcptun 路的调用者已落地（本提交）：`core/src/backend/kcptun.rs`**。`KcptunStream` 照 `MkcpStream` 的形状写
  （连接好的非阻塞 UDP socket + `pump` + `Read/Write/Stream`，**定时器归流所有**），下层是 `mux_session`；
  并按引擎取证：**自开 socket**（`createSocket` = `socket(family, SOCK_DGRAM, 0)` + 非阻塞 + `connect`）、
  **conv 用随机**（`setupKcp` 首行 `arc4random`）、**乐观建流**（发 SYN 不等对端回包）。测试
  `a_stream_crosses_a_kcptun_session_over_loopback` 用环路 UDP 的对端会话跑通了往返（crypt/FEC 关掉，专注接线）。
  ⏳ 还差**从节点配置选中它**：`Server` 的 `plugin` 字段 + `open_socket` 里的分支（`vmess.rs` 的 `srv.kcp`
  那一处就是样板，注意加字段会牵动所有结构体字面量，必须按编译器逐处改）。
- **同时修掉一个真 bug（引擎优先的收获）**：`kcp::Tune::by_mode` 把 `nc`（关拥塞窗口）**写反了**。
  `-[DLWKcpSession setupKcp]` 的表是：`fast` 0/30/2/**1**、`fast2` 1/20/2/**1**、`fast3` 1/10/2/**1**、
  其余 0/40/2/**1**（另有 `custom` 取节点自己的四个数）——**四个 mode 全是 `nocongestion = 1`**，
  而本内核给 `normal`/`fast` 写了 `false`。后果：会话**把自己排队的每个数据报都扣住不发**
  （`cwnd` 从未放开，而它只在收到自己数据的 ack 时才长），是环路测试把它逼出来的；`custom` 仍未支持（按名拒绝）。
- **`keepalive`/`smuxver`/`dscp` 的运行时用法（本轮取证，接线待做）**：`setupKcp` 把 `keepalive` 变成
  `1000*keepalive` ms（<1 时 10000）；`kcpUpdate` 里空闲超过它就发 cmd3 NOP 且 `noops++`，`noops` 超限即
  "kcp auto expire error"，`lastActive+5000` 报 "kcp connection timeout"；`smuxver` 只作帧头 ver 字节与
  `parseMuxBuffer` 的校验（`== 2` 时额外做流级窗口记账）；`dscp` 落在 `createSocket` 的 socket 选项里。
- **U6 UDP 路径**：会话表 + 中继/直发 + UoT + STUN（对应 §2.5）。
  ✅ 会话表 / rejectCache / 端口过滤 / 伪造 STUN / 每流 connected 非阻塞 socket / 报文编解码 / 执行层，已接进 `Tunnel::poll`。
  ✅ **中继形态的 UDP 已接进数据面**：`core/src/uot.rs`（UoT v1/v2 的写/读与首帧状态机，4 条单测；布局与分派来自第三次 IDA 取证，见
  `analysis/FORMATS_RECOVERED.md` §8——顺带挖到 **XUDP 与 Xray 的 `common/xudp` 逐字节一致**），
  ✅ **XUDP 已实现并接进数据面（本轮）**：`core/src/xudp.rs`（session id/status/option/network/**端口在地址之前**/New 才带的 globalId/长度，8 条单测）；
  载体与 UoT 共用（`Carrier::Framed` + `Framer{Uot,Xudp}`），选择在 `udp_entry::datagram_framing`；节点用 `v1.mux.cool:666` + `Mux` 命令被要求，
  配置 `udp=3` 并在读配置时拉上引擎的谓词（`supportsXudp = udp==3 && type∈{VLESS,Vmess}`）。
  ✅ **与真实 Xray 互通（已验）**（§8b-34）：`interop.sh` 新增 `=== xudp (peer: Xray) ===` 段——一个
  UDP echo 做源，规则把它的地址指给 PROXY，一条数据报上去、echo 回来被还原成数据报。这一格与上一格的
  mux 段共享**同一个帧层**（§8b-33 修过的那个），所以它同时也是那个修正的第二个证据。
  载体是 `udp_relay.rs` 的 `Carrier::{Socket,Uot}`（每流一条流，写队列 + 收侧切帧 + 多数据报排队），
  规则要求走代理的 UDP 因此从“明确拒绝”变成**可用**：`udp_entry.rs` 的 `UdpPolicy::Proxy` → `send_proxied`
  先查已开流再 `backend.dial("sp[.v2].udp-over-tcp.arpa:0")`，握手换名 + `uot=` 决定 v1/v2（两种帧法不兼容）。
  验收：整条回路测试（帧出、回帧→客户端数据报）+ “没有节点”与“有节点但 uot=off”两条拒绝路径。
- **U7 控制通道**：UDP + JSON message（对应 §3.3）。
  ✅ JSON 信封 + 三项校验 + 四个 action（`stats.read` 等）+ §6.25 的四个字节计数器。
  ✅ **信道加密已实现**（IDA 挖清后）：`DLWENC1` + 16B 随机 iv + AES-256-CBC/PKCS7 + 设备 32B 密钥
  （配置旁边 `control.key`，`tun_control_key=<路径>` 可改），未加密的报文仍需 `tun_control=plain`。
  ⚠️ `group.read`/`tsnet.read`/`dns.lookup` 的**应答 payload 已挖到并实现**：三处分派都在 `-[DLWTunnelControlDispatcher handlePacket:]`（`stats.read`/`group.read`/`tsnet.read`/`dns.lookup` 四个分支）——
  `group.read` 回 `-[DLWRuleManager allPolicyGroupResults]` = **`{组名大写: 该组解出的 policy}`**（没解出的组**不出现在字典里**，`-[DLWPolicyGroup policy]` 是 tester 的 pick 或 selectedItem）；
  `dns.lookup` 请求 `{host,preferIPv6}`、回 **`{host,ips,preferIPv6,state}`**，失败词是引擎自己的 `missing host` / `dns lookup failed`；
  `tsnet.read` 回的是 **Tailscale 状态快照**（`tailscaleStatusSnapshotRefreshingRTT:`）——本内核没有 Tailscale，所以如实拒并**点名缺的是那一半**（不再说“未知 action”）。
  ✅ **`dns.lookup` 已接上设备自己的解析器**（§8b-31）：`Entry::answer_control` 把 `self.resolver`
  （就是 `resolve_address` 用的那个）包成 `World::resolve`，所以控制通道回的地址就是这台设备会发
  数据报去的地址；`Resolver` 是 `FnMut`（它**会写缓存**，这正是它的作用），A/AAAA 都问，顺序就是
  `preferIPv6` 表达的意思。端到端单测：控制报文 → 设备 → 本地 stub 上游 → 回包带真地址（IPv6 在前）。
  ✅ **`group.read` 也已接上**（§8b-32）：`tunnel.rs` 的 `groups` 改成 `Arc<Mutex<Vec<Group>>>`，设备
  拿到的是**同一个句柄**（`Entry::set_group_source`），所以消息到达时才做那次归约（`Group::current()`
  → `{组名大写: 该组成员}`），而不是在 build 时拍快照；端到端单测把两句都证了：先回 `PROXY=node-a`，
  把共享 vec 换成另一个组之后**不重建设备**再问一次，回的是 `OTHER=node-c` 且 `PROXY` 不见了。
  `state` 是引擎应答里的一个无符号整数，它的编号不在已还原的证据里（只知道键与类型），所以成功时报 0。
- **U8 Lua 5.4 脚本层**：backend 模块 15 API，ABI `f(self,data)->(code,data)`（对应 §3.5）。
  ✅ VM 初始化序列 + 调用 ABI（含“返回值字节相同则复用原缓冲”）+ `backend` 13 函数 + 四枚举 + `network`。
  ✅ **两个“未记录”项已逐条取证（`analysis/FORMATS_RECOVERED.md` §9）**，不再是“名字没抓到”：
  - **`backend` 的钩子其实只有 4 个，不是 8 个**（另 4 个方法经确证完全不碰 Lua）：`wa_lua_on_flags_cb`（`backendSupportsWithContext:`，`f(self)->int`）、
    `wa_lua_on_handshake_cb`（`backendHandshake`，`f(self)->bool`）、`wa_lua_on_read_cb`（`backendReadData:state:`）、`wa_lua_on_write_cb`（`backendWriteData:`），
    后两个是项目已用的 `f(self,data)->(code,data)`；它们是**脚本侧定义的全局**，由 C 侧 `lua_getglobal` 调用。
  - **`crypto` 不是什么自研模块，就是 LuaCrypto 0.3.1 的绑定**（
    `_VERSION` 指纹 + 完整的 digest/encrypt/decrypt/sign/verify/hmac/pkey/x509/rand 函数表与 OpenSSL 原语对照）；
    **`http` 只有一个函数 `is_http_request`**（只校验 HTTP/1.x 请求行）——这**推翻了**规范里“请求/响应构造解析”那句。
  ✅ **脚本层现在真的能加载脚本了（本轮）**：`unpacked/.../PacketTunnel.appex/` 里三份**作者自己的**脚本（`trojan-backend.lua` / `http-backend.lua` / `lightsword-backend.lua`）
  比反编译更能定契约，已经用它们把 U8 的契约跑通，并据此改正五处（详见 `analysis/FORMATS_RECOVERED.md` §9）：
  ① 模块必须能用 `require` 拿到（`luaL_requiref(...,glb=1)` 同时进 `package.loaded`），否则每份脚本第一行就死；
  ② 钩子是**五个**（`wa_lua_on_close_cb` 是第五个，§9 原先写四个）；③ `http` 模块必须注册（两份脚本都 `require` 它）；
  ④ `crypto.digest` 是表、`digest.new(name)` 返回带 `update`/`final` 方法的对象；
  ⑤ `htons`/`htonl` 返回**字节串**而不是数字（trojan 脚本把它们拼进头里）——这一点用**作者脚本**才拓得出来。
  验收（五条测试，其中三条直接加载作者脚本）：trojan 的头逐字节对上（SHA-224("abc") 用 FIPS 180-4 的向量），
  http 脚本的 CONNECT、握手转换与透传都逐条断言。
  ✅ **驱动钩子的 Lua 节点类型已实现（本轮）**：`core/src/backend/lua_backend.rs`（`type=Lua` + `script=<file>`，JSON 名 `script`）——
  一条连接 = 一个 Context + 五个钩子的循环：`on_flags_cb` 先问（**在连 socket 之前**：脚本要 TLS 而节点没配 TLS 就拒绝，而不是先连再报“connection refused”），
  然后 `on_handshake_cb` 循环（脚本用 `backend.write` 写的头直接上 socket，回来的字节过 `on_read_cb`），数据期每个方向的字节都过 `on_read_cb`/`on_write_cb`，
  流销毁时调 `on_close_cb`。**脚本没定义的钩子 = 恒等**（这是 `trojan-backend.lua` 没有读写钩子仍然能用的原因，不是特例）。验收 5 条：
  其中一条把**作者的 `http-backend.lua`**当节点跑通（写 CONNECT → 服务端 200 → 双向 echo，并断言头逐字节），另四条覆盖：缺钩子=恒等（写钩子真的被调）、
  缺 `script=` 拒绝、脚本不合法在启动时就拒、脚本要 TLS 而节点没有时拒绝。
  ⚠️ 仍**未做**：LuaCrypto 的 OpenSSL 半边（encrypt/decrypt/sign/verify/hmac/pkey/x509）**故意不做**（要一整套 x509/pkey 栈，与 REALITY/ECH 同一笔交易）；
  另与引擎的一个差异已写明：**每流一个 VM**（引擎的 VM 生命周期语料没给，脚本都按 uuid 记状态，而 `Backend` 要 `Send + Sync`）。

## 4. 性能方法论清单（地基必须内建，来自 §4.10）

> 收尾时逐条对应到实现（原本 6 个未勾的框，现在 5 个 ✅ + 1 个部分）。

- [x] pbuf/ByteBuffer ↔ 内核缓冲 **零拷贝**（引用计数或所有权移交）。
      → `buf.rs`：池化 + `share()`/`exclusive()` 引用计数，逐线程计数分配器测得**稳态零分配**。
- [x] 用户态 TCP（pretend-TCP）承担终结，避免内核栈往返。
      → `net.rs`：smoltcp netif + `Medium::Ip` + `set_any_ip(true)`；F3 的 ICMP/握手/双向数据测试。
- [x] 位掩码 FSM + 延迟 ACK + gen-tag 写保护。
      → `stream.rs`（F5）；gen-tag 让旧一代的写被丢弃而不是串行。
- [x] cipher 统一派发（一张表覆盖全 AEAD）。
      → `cipher.rs`（F7）：`Dispatch::by_name` 一张表；aes-192-gcm 未实现但**错误信息与断言钉住原因**。
- [x] 每组件串行队列 + 合并定时器 + 延迟析构。
      → `queue.rs`（F6）：10k 任务单线程串行 + 10k kick 合并；“延迟析构”落在池化缓冲的 `Drop` 回收（`buf.rs` 的 `recycle`），
        没有单独的延后销毁队列（引擎的 `releaseQueue` 形状未在规范里给出）。
- [~] 自适应数据结构（小集内存/大集落库/编译 trie/MMDB）。
      → 内存 + SQLite 两源已实现并由**规范阈值**选源，**MMDB 也已实现**（U4 条与 §8b-42：三种记录宽度、
        指针、元数据，用引擎自己的两份库对 MaxMind 官方读取器差分）；只剩编译 trie（dastrie）未接成源。


## 5. 基准方法（能证伪"更快"）
- 场景：本机 TUN 全栈（Linux）/ 环回；本地 origin 大文件。
- 指标：吞吐、TTFB、CPU%、RSS、**并发连接数扩展曲线**、ACK/包数量。
- 对比：ShadowCore vs Xray-core vs sing-box，**相同用例**（SOCKS/透明 TUN 两种），
  每项 3+ 次取中位；脚本化：socks 口径见 `scripts/bench.sh`，**真 TUN 口径见 `scripts/bench-tun.sh`**
  （未 root 实跑前先看它的 `DRY_RUN=1` 计划）。
- 单变量改动一律用 **`scripts/bench-ab.sh`**（同一运行内交替两臂、只信比值与逐轮序列）。
  两个已判定的方向：**每字节 CPU 下降**（读侧只读 poll 报过的方向 +15.9%、读进直写 +6.9%、
  读侧一趟解完缓冲区记录并原地解到返回值 −5~13% CPU-s/GB）与**每趟搬得更多**（单位取原版的
  “一次处理所有待处理字节”，见 `SUPER_HANDOVER.md` §8b-4/§8b-17/§8b-19）。**16 连接的吞吐已从
  “慢 13%”走到“打平但未判定”**（0.984 ±0.390，每字节 CPU 1.424 → 1.122）。**本轮重新出数（§8b-26）**：1 连接我们快 ~19%
  且每字节 CPU 只有 Xray 的一半；16 连接 `我们/Xray = 0.904 ±0.069`（**RESOLVED：慢 9.6%**）而**每字节 CPU 0.993 ±0.151（持平）**
  —— 也就是说差的不是“多花的工作”而是**吞吐**（同样的工作让管道空着的比例更高），嫌疑在调度/等待。
  同轮把“更多 worker”这条候选**量死了**（4 → 8 worker：吞吐 1.005、CPU 1.000，一条水平线，故不改）；
  没拿下的只剩结构性的那一层（每连接一线程/小池 vs 共享 netpoller，见 §8b-17 末与 §8b-20）。已试并**否决**的第三条线：
  `TCP_NODELAY`（参考实现都有、我们没有）在 16 连接上 **0.970**，见 §8b-18。已判定并保留的第四条：
  `step` 一趟填满缓冲再一次写交出（16 连接 **+12.8% / 每字节 CPU −15.7%**，1 连接每字节持平），
  见 §8b-19。并发扫描：1 连接每字节持平（两次都 1.000）、8 连接 −4.8%、16 连接两次 **+12.8%/−15.7%**
  与 **+4.4%/−6.2%**、上传方向中性。**自适应回退没做** —— 1 连接的“空读”代价量不出来，
  不为不可测的收益给热路径加状态。已判定并保留的第五条：**中继缓冲对齐原版的 64 KiB 窗口**
  （16 连接 **+16.9% / 每字节 CPU −20.6%**，8 轮全胜；代价 RSS +10%，仍比 Xray 小 3.4 倍），见 §8b-21。
  已试并**否决**的第六条：显式设 `SO_SNDBUF`/`SO_RCVBUF` = 256 KiB（16 连接 **0.928 / 每字节 CPU 1.946 /
  RSS 1.824**，三个维度全输）—— Darwin 上显式设定会关掉自动调优，见 §8b-22。第七条曾**分裂后撤回**：
  上传路径“一次封完所有记录再推 socket”（16 连接 **1.089 / 0.844**，但 1 连接 **0.831 / 1.333**）——
  原版封完后是**按 4096 字节切片写出**的，整块推反而输；下一步是“封的批 + 写的片”都限住，
  且验收必须**两个形状同时成立**，见 §8b-24/§8b-25。
  ✅ **这一格已拿下来（§8b-28）**：把三处“每趟都付一次”的成本逐条拿掉——`interest()` 在一趟装不进
  时不再要 `POLLIN`（那是 `poll` 每次立刻返回、一趟空转的成因）、`writable`+`flush` 按 `POLLOUT` 门控、
  `SsStream::write` 封完调用方那批再推一次（队列非空时下一次调用是拒绝，所以积压仍有界）。
  上传：1 连接每字节 CPU **1.92 → 1.12**、16 连接 **4.58 → 1.68**（对 Xray 2.25 / sing-box 2.56，
  两条都 RESOLVED），吞吐从 16 连接“输 31%”到与两个对手持平；每 MiB 系统调用 **230 → 34**
  （地板 32，写/读 = 1.05）。同一构建下下载 16 连接吞吐对 Xray **RESOLVED 快 36.9%**、
  每字节 CPU 2.80 → 2.38。两个形状同时成立是验收条件，见 §8b-28。
  第一次把并发推高到 **64 连接**（§8b-41）：吞吐我们 256.7 MB/s 在 Xray 200.5 与 sing-box 187.8 之前，
  配对判定 sing-box 那一对 RESOLVED（0.779 ±0.121），而对 Xray **CANNOT TELL**（1.122 ±0.530，带宽碰到 1.0）；
  逐轮散布 ±61%，所以这一趟**没能力**判定 64 连接的差异——要判定得上 `bench-ab.sh` 的同运行交替口径。

## 6. 里程碑与验收门
- G0：F1–F9 全绿（地基完成）。
- G1：U1（SS 全 AEAD）与真实节点互通。
- G2：U3（DNS/Fake-IP）可用。
- G3：U4（规则）命中正确。
- G4：三内核基准出数，ShadowCore 在"高并发/低内存"维度不劣于 Xray/sing-box。
  ✅ **socks 口径已满足（§8b-28）**：16 连接、两个方向——下载吞吐对 Xray 快 36.9%（RESOLVED）、
  与 sing-box 在噪声里；上传吞吐与两个对手持平而每字节 CPU 低 25.3%/34.4%（两条都 RESOLVED）；
  16 连接 RSS 8.8~10.0 MiB 对 Xray 32.9~33.5、sing-box 43.9~46.4。
  🚧 **真 TUN 口径仍未跑**（需 root）：那是唯一能让原版引擎进表的量具，也是 G4 剩下的那一半。

## 7. 风险与替代
- smoltcp 功能/性能不足 → 切 FFI lwIP（最忠实原版）。
- rustls 缺 REALITY/ECH → 切 boring/openssl-sys。
- 时间成本：地基 F 为重（建议优先 F2–F7）。

## 8. 与现有产物关系
- v0.1（Go）保留为**逻辑参照与线格式验证**。
- 本计划产物：`shadowcore-core`(Rust) 新内核；文档回溯 `../analysis/PORT_SPEC.md`。
