# 已还原的格式（原本标为「未记录」的三处）

这份文档补上 `PORT_SPEC.md` 里三个**当时没挖到**的格式。挖法：IDA Pro 在线（MCP `http://127.0.0.1:13337/mcp`，工具 `py_eval` / `decompile` / `xrefs_to`）+ 反编译语料 `analysis/.ida-mcp/raw/`。

标注约定：**[确证]** = 有伪代码或字节级证据；**[推断]** = 有间接证据，置信度注明。抽验过的两处另标 **[已抽验]**。

---

## 1. `rule.trie`（dastrie：预编译的域名后缀 trie）

### 1.1 容器

| 偏移 | 长度 | 字段 | 取值 | 证据 |
|---|---|---|---|---|
| 0x00 | 4 | magic | 写入器只产出 **`XDAT`**；加载器**也接受** `SDAT` | `sub_1004C1E14`（写入器）、`sub_1004C08AC`（加载器）**[已抽验]**：`idc.get_strlit_contents(0x1006c860b) == b'XDAT'`，xrefs `0x1004c055c, 0x1004c0b1c, 0x1004c1e50` |
| 0x04 | 4 | total_size | 文件大小（mmap 长度） | `sub_1004C08AC` |
| 0x08 | 4 | header_len | **必须 == 16**，否则加载失败 | `sub_1004C08AC`: `if (!v7 \|\| a2[2] != 16) return 0` **[已抽验]** |
| 0x0C | 4 | value | 存进 ctx `+0x160`；**语义未确证** | `a1[44] = (unsigned int)a2[3]` |
| 0x10 | … | chunk 序列 | 每 chunk = `[u32 id][u32 size][body(size-8)]` | 同上 |

Chunk（写入顺序 **TBLU → SDA5 → TAIL**）：

| id | ASCII | size | body | 落到 |
|---|---|---|---|---|
| `0x554C4254` | `TBLU` | 0x108 | 256 字节的 **byte→label 置换表** | ctx `+16` |
| `doublearray5_traits::chunk_id()` | `SDA5` | 8 + 5·N | N 个 **5 字节 unit** | ctx `+0x118`(ptr) / `+0x120`(N) |
| `0x4C494154` | `TAIL` | 8 + L | 后缀串 + 值区 | ctx `+0x140`(ptr) / `+0x148`(size) |

### 1.2 unit 与走查（double-array）

unit 布局：`[0..3] = i32 offset (LE)`，`[4] = u8 label`。走查（`sub_1004C3B40`）：

```c
v6 = *(u32*)(units + 5);                  // 根 = unit[1].offset（索引 1，不是 0）
v8 = table[key_byte];  v9 = v8 + (v6 + 1);
if (count <= v9) return 0;
if (units[5*v9 + 4] != v8) return 0;      // 转移必须落在 label 对得上的 unit 上
v6 = *(u32*)(units + 5*v9);               // 下一步 offset
```

- **`offset < 0` → 叶子**：`tail = -offset`，`memcmp(TAIL+tail, 剩余 key, len+1)`，值紧跟在该后缀的 `\0` 之后。
- 取值宽度由 magic 决定：`XDAT` → **u64**（`sub_1004C3AD0`，`v7+8 <= size`）；否则 → **u32**（`sub_1004C3D08`）**[推断，中高]**（来自 `_trie_load_string` 的分派）。
- 流式读游标在 ctx `+0x158`。

### 1.3 `TBLU` 必须从文件读，不能硬编码

`table[byte] = rank`，由**key 字节频率**排序生成（`sub_1004C4AC4`：`comp_freq` 后 `for i in 0..255 { table[*keybyte++] = i }`）；恒等表来自 `sub_1004C49F8`（`0,1,2,…,255`）。

### 1.4 trie 内的元数据（以普通 key 存放）

| key | 去向 | 字符串地址 |
|---|---|---|
| `*MIN_LEN` | ctx `+3` | `0x1006c8633` |
| `*MAX_LEN` | ctx `+4` | `0x1006c863c` |
| `*SIZE` | ctx `+5` | `0x1006c8645` |
| `*RULE:IP` | `setIpRules:` | `0x100695973` |
| `*RULE:DOMAIN` | `setDomainRules:` | `0x10069597c` |
| `*FINAL` | `setFinalRule:` | `0x100695989` |

`trie_save` 在构建前先 `store("*SIZE") / store("*MAX_LEN") / store("*MIN_LEN")`。

### 1.5 ⚠️ 类型位机制：**改写 PORT_SPEC 的猜测**

`PORT_SPEC` 当初记的是「节点类型位 1=精确 / 2=后缀」。实际机制（`trie_store_if`）是 **key 前缀 + 值低 4 位掩码**：

```c
case 1: key = "@" + domain;      // 与 case 2/3 互斥
case 2: key = "$" + domain;
case 3: key = "%" + domain;
*(u64*)(node + 56) = v16 | v15 | ((1 << v13) & 0xF);   // 低 4 位 = 类型位集合
```

- 冲突规则：已存在项的低 4 位**含 2 或含 4** 时，插入失败（返回 `-3`）。
- 匹配（`trie_lookup_domain`）：`m = value & 0xF`；`m==1` 精确、`m==2` 后缀（边界 = `offset==0` 或前一字符为 `.`）、`m==3` keyword；**其它取值（4/8）再以 `$`/`@`/`%` 为前缀做二次查询，取 WORD1 作优先级**。
- **[推断，中]**：值的 bits16–31 = 规则优先级（越小越优）。

### 1.6 hosts **不走** dastrie

hosts 是纯 ObjC 的 `DLWDomainTrie`：`insertDomain:data:head:` 小写化、`*`/`.*` 设为 root、`+`/`.` 前缀转通配、含 `*`/`?` 进通配数组否则进精确字典；`searchDomain:` **先查精确 `CFDictionary`，再遍历通配数组**（>16 条通配时走 `GCDLRUCache`）。

### 1.7 仍未确证（不要当成已知）

- header `0x0C` 的语义（只知落点 `+0x160`，走查不用它）。
- `SDAT` 分支的完整语义（只确证分派与取值宽度；**没有 SDAT 样本**）。
- 值里 bits16–31 的完整打包、类型位 4/8 的语义（中置信度）。
- 没有磁盘 `rule.trie` **实物样本**可比对字节布局。

---

## 2. smux（mux）帧

### 2.1 帧头 8 字节，**小端**

| 偏移 | 长度 | 字段 | 取值 | 证据 |
|---|---|---|---|---|
| 0 | 1 | version | = `DLWKcpConfig.smuxver`，**必须 < 3** | `-[DLWKcpSession kcpVersion]`、`setupKcp:`（字符串 `invalid smux version` @ `0x100691bc2`） |
| 1 | 1 | command | **必须 < 5** | `parseMuxBuffer:length:`（`invalid smux command` @ `0x100691bdd`） |
| 2 | 2 | length | u16 LE；控制帧 0（UPD 为 8），PSH 为载荷长度 | 同上 |
| 4 | 4 | streamId | u32 LE | 同上 |

接收侧慢路径逐字节 `chunkLength |= byte<<8`、`streamId |= byte<<(8/16/24)` → **同样证明小端**。

### 2.2 五个命令

| cmd | 名称 | 帧长 | 载荷 | 函数 |
|---|---|---|---|---|
| 0 | SYN/open | 8 | — | `sendFrameWithStreamId:` |
| 1 | FIN | 8 | — | block `sub_100170AB4`（接收侧：`cmd==1 && len==0` → `didDisconnectWithStreamId:`） |
| 2 | PSH/data | 8+N | payload | `doWriteData` |
| 3 | NOP | 8 | — | `kcpNoop` |
| 4 | UPD/window | 16 | `[u32 consumed][u32 window=0x200000]` | `kcpConsume:` |

### 2.3 承载与流控

- 挂在 **KCP(ikcp)** 之上（`DLWKcpSession : DLWMuxSession`）；`nocomp == 0` 时帧**先过 snappy**，再 `kcpSend/kcpSendv`。
- 流控：`DLWKcpStream` 维护 `numWritten / peerConsumed / peerWindow`；窗口上限常量 **0x200000**。
- ⚠️ **不要混**：`-[DLWGostSession wrapPayload:streamId:number:]` 的 `"\x01\x02" + u16 len + u32 sid + payload` 是 **Gost 自己的分帧**，不是 smux。trojan 的 `generateMuxData` = open 帧载荷 `[cmd(1=TCP/3=UDP)][ATYP][host][port]`。

### 2.4 仍未确证

- cmd 0/2/3/4 的**接收侧**分支未逐条展开（接收侧只对 `cmd==1` 明确处理，其余经 delegate 转发；要继续得反编译 `DLWMuxConnection`/`DLWMuxSocket`/`DLWMuxWindowSession` 全家）。
- UPD 第二字段恒为窗口上限属常量/命名推断。

---

## 3. 规则文件：`payload:` / RULE-SET / DOMAIN-SET 是**文本**

- `-[DLWLogicalRule prepareRuleSetWithRuleManager:]`（block `sub_100172D14`）逐行：
  - 跳过 长度 < 2、或以 `;` / `#` / `//` 开头的行；
  - 尚无规则且该行 == **`payload:`** → 置 inPayload 标志；
  - **inPayload 段内**：裸值行 → 含 `/` 视为 `IP-CIDR`、以 `+.` 开头视为 `DOMAIN-SUFFIX`、否则 `DOMAIN`；
  - **不在 payload 段**：按 `,` 切分，≥2 段，段 0 = 类型、段 1 = 参数。
- `-[DLWLogicalRule prepareDomainSetWithRuleManager:]`（block `sub_1001730B0`）：跳过注释行；以 `.` 开头 → `DOMAIN-SUFFIX`，否则 `DOMAIN`，整行作参数。
- `-[DLWRuleManager loadWithFileName:]` 走 **FMDB/SQLite**（`select count(*) from rule where name=?`），不是文本解析；`parseRuleSets` 只打日志。

**所以 `payload:` 是 RULE-SET 文本文件里的段落标记；payload 是文本、不是二进制。**

> 状态：本节已在 ShadowCore 实现（`Rules::expand_sets`，含 4 条单测；见 `ShadowCore/SUPER_HANDOVER.md` 的 U4 条）。

---

## 4. 复现清单（地址与文件）

- **dastrie**：`trie_load_string` 0x1004C0528 · `sub_1004C08AC`(容器解析) · `sub_1004C0E68`(istream) · `sub_1004C1E14`(写入器) · `sub_1004C3B40`(走查) · `sub_1004C3AD0`(u64 值) · `sub_1004C3D08`(u32 值) · `sub_1004C4AC4`/`sub_1004C49F8`(TBLU) · `trie_store_if` 0x1004C1378 · `trie_lookup_domain` 0x1004C1FD4 · `trie_save` 0x1004C17F0；语料 `raw/_trie_{load_string,store_if,lookup_domain,load,save}.*.c`
- **hosts**：`insertDomain:data:head:` 0x1001D98EC · `searchDomain:` 0x1001D9B7C · `parseHosts` 0x10008D1E8 · `parseHttpHosts:` 0x10008D694
- **smux**：`parseMuxBuffer:length:` 0x10016F7C0 · `sendFrameWithStreamId:` 0x1001705C4 · `doWriteData` 0x10016DCA0 · `kcpNoop` 0x10016F54C · `kcpConsume:` 0x10016F680 · `setupKcp:` 0x10016BAA4
- **规则文本**：`prepareRuleSetWithRuleManager:` 0x100172BC0 → block 0x100172D14 · `prepareDomainSetWithRuleManager:` 0x100172FA0 → block 0x1001730B0 · `loadWithFileName:` 0x100086DA8

**抽验记录**（这份文档里被独立复核过的两处）：`0x1006c860b` 的字符串 = `b'XDAT'`；`sub_1004C08AC` 含 `a2[2] != 16` 的 header_len 判断。其余结论按其标注的确证/推断等级使用。

*来源：一次以「只读、只汇报」为约束的分析任务（IDA MCP + 语料），结论已按上表分标注记。*

---

## 5. 控制通道的信封（U7 的"未记录 层"，现已确证并在 ShadowCore 实现）

`dlw_encryptedNetworkData` @0x10000E3A4 · `dlw_decryptedNetworkData` @0x10000E4FC · `dlw_isEncryptedNetworkData` @0x10000E1FC · 密钥 `dlw_networkDataEncryptionKey` @0x10000E1CC → once-block `sub_10000E5C0` @0x10000E5C0 · `CCCrypt` 包装 `sub_10000E25C`

| 偏移 | 长度 | 字段 | 证据 |
|---|---|---|---|
| 0 | 7 | magic `"DLWENC1"`（写入端写 `0x454C5744`+`0x31434E45`） | `dlw_isEncryptedNetworkData` 用同两常量判 ≥7B |
| 7 | 16 | **每次随机**的 iv | `*(_OWORD *)(v6 + 7) = iv` |
| 23 | len−23 | AES-256-CBC/PKCS7 密文 | `CCCrypt(op, alg=0, options=1(PKCS7), key, 32, iv, in, n−23, ...)`；输出缓冲 = len+16 |

- 密钥 = **设备本地 32B**：`NSUserDefaults dataForKey:@"group.com.liguangming.NetworkDataEncryptionKey.v1"`，长度≠32 时 `SecRandomCopyBytes(32)` 生成并回写；与服务器无关。
- **没有 MAC**（只 `kCCOptionPKCS7Padding`）：机密性层，不是认证层。
- 明文通过：`messageWithData:` 先调 `dlw_decryptedNetworkData`，非信封数据原样返回 —— 所以明文 JSON 也能进分派器。
- 消息本身是**紧凑 JSON**：请求 `{"version":1,"id":<UUID>,"action":"...","payload":{...}?}`；应答 `{"version":1,...,"ok":1,"payload":...}`；错误 `"ok":0,"error":"..."`；缺 `ok` **默认成功**。action：`stats.read` / `group.read`（无 payload） / `tsnet.read`（`{"refreshRTT":bool}`） / `dns.lookup`（`{"host":str,"preferIPv6":bool}`）；未知 action 回 `unsupported action`。**应答 payload 的字段未挖到。**
- 承载：`DLWTunnelControlChannel`（UDP） + `pendingRequests` + 超时；入口就是隧道收到 UDP:80 到网关地址。

**状态**：已在 ShadowCore 实现（`core/src/control.rs` 的 `envelope` 模块 + `load_or_create_key`，KAT 对着 openssl 的 `enc -aes-256-cbc`；接线在 `udp_entry.rs`）。

## 6. 多跳链头：**没有链专用线格式**（更正"未记录格式卡住"）

`-[DLWChainSocket writeChainConnectData]` @0x100085A48 · `writeChainAuthData` @0x1000859BC · `buildAuthWithUser:password:` @0x1001C2D54 · 状态机 `tcpSocket:didReadData:withTag:` @0x1000851F4 · 常量表 0x10055F11C..0x10055F12E

- `writeChainConnectData` = **标准 SOCKS5 CONNECT**：`05 01 00` + `ATYP` + addr + `u16 port(BE)`（常量：`0x10055F125`=`05 01 00 04`、`0x10055F12A`=`05 01 00 01`、host 回退 = `05 01 00 03` + u8 hostLen + host）；无版本/魔数/长度字段，二进制。
- `writeChainAuthData`：SOCKS5 → **RFC1929** `01 ulen user plen pass`；非 SOCKS5 → `base64("user:pass")` 文本。hello = `05 01 00`（无认证）或 `05 01 02`，tag `-2/-3/-4/-6` 状态机与 `maybeStartTLS`。
- 目标：`connectToAddress:withTimeout:error:` 把**最终目标**写进去，却去连 `ChainServer.host:port`；参数来自 app-group `ChainProxy{Enabled,Address,Port,Type,User,Password}`（`-[DLWChainServer reload]` @0x1001C2ADC）。
- **多跳 = 逐跳嵌套**（`DLWChainBackend` forward/depth≤5，每个 hop 各跑一遍上述握手）：所以"链"就是前置代理 + 嵌套，不是另一种线协议。

**含义**：Rust 侧要做的不是"推猜链头字节"，而是开一个 SOCKS5/HTTP 前置跳并嵌套；ShadowCore 里已经有 SOCKS5 出站后端（`backend/socks5.rs`，RFC1928/1929 + 测试）。

## 7. VLESS-Enc（§6.2）：**规范里那句 x25519+HKDF 是错的**

`vless_enc_parse_key` @0x1004CB750 · hello `sub_1004CA1B0` @0x1004CA1B0 · 数据面 `VLESS_ENC_write` @0x1004CB184 · KDF `vless_enc_aead_new` @0x1004C8EC0 · nonce `vless_enc_aead_increase_nonce` @0x1004CBD10

- 配置串 `mlkem768x25519plus.<native|xorpub|random>.<1rtt|0rtt>.<base64url key>...`；密钥可 32B（x25519 公钥）或 1184B（**ML-KEM-768** 公钥）。
- KDF = **BLAKE3 derive_key**（不是 HKDF）；AEAD = AES-256-GCM **或** ChaCha20-Poly1305；nonce = 12B **小端计数器递增**；`native` 走 x25519 ECDH、`xorpub` 额外做 CTR-XOR 混淆、`random` **不握手**。
- 数据帧 = TLS 形 **`17 03 03 <u16 BE len>` 5 字节头（该头自身即 AAD）**，线长 = 明文 + 21；`mode` 还会对 5B 头再做一次 CTR-XOR（`a1+848`）。
- **UUID 与 enc 解耦**：uuid 只当 VLESS 内层明文头（在密文里），enc 只由配置串派生。
- **它就 是 Xray-core 2025 的 VLESS Encryption**（`mlkem768x25519plus.` 是原字符串）：要写对齐实现，应照 Go 的 `encryption.Client`，不要按 §6.2 那句旧描述写。

**置信度**：帧头/KDF/AEAD/布局 = 确证；ML-KEM/X25519 原语的具体函数 = 推断（高，依据尺寸与帧长）。

**状态**：已在 ShadowCore 实现（`ShadowCore/core/src/backend/vless_enc.rs`，配置键 `encryption=`）：两段 BLAKE3 的 derive-key、
AES-256-GCM/ChaCha20-Poly1305、nonce 先增后用、固定 nonce 的 pfs 应答、分段带间隔的 hello、`random` 只搔 5 字节头 + 跳过计数。
KDF 另用 **Go 侧（`lukechampine.com/blake3`）生成的 KAT** 钉住，因为 Rust 的 `blake3` crate 只接受 `&str` context。
**已验**：`interop.sh` 的 `=== vless encryption (peer: Xray) ===` 段——客户端与**真实 Xray 互通**（完整握手 + 0-RTT 票据复用各一轮，origin 两条 `200`），
密钥对由 `ShadowCore/core/scripts/enc-keypair.go` 生成（服务端 64B seed / 客户端 1184B 封装公钥）。
当场拓出的两个实现细节：读/写两个方向的 AEAD **不是同一个**（写侧 ctx = 客户端自己发的公钥，读侧 ctx = 服务端那条固定 nonce 的应答），
以及**票据句柄是明文的前 16 字节而不是密文**（引用是原地解密后再取）。

*本节三处（§5/§6/§7）来自第二次以「只读、只汇报」为约束的 IDA 取证任务（同一 MCP，`py_eval`/`decompile`/`xrefs_to`）。*

---

## 8. UDP-over-TCP：三套帧（PORT_SPEC 只记到地址串，这里把线格式补齐）

`-[DLWUoTBackend …]` · `-[DLWUoTPacketParser forwardBuffer:payload:]` @0x100110ECC · `parseWithBytes:length:` @0x100111158 · `sub_1000C1CF4`(v1 地址) · `sub_1000C1C14`(v2 首帧地址) · `-[DLWSSBackend handshakeBuffer:]` @0x1001BC858 · `-[DLWAnyTLSBackend backendHandshake]` @0x1001A3C60 · `-[DLWVmessBackend backendXUDPPacketWithBuffer:data:]` @0x1000D0D50 · `parseXUDPBuffer:length:` @0x1000CE004

### 8.1 怎么要 UoT：换地址、端口写 0

`datagram` 模式下，握手里的目标地址换成魔名：`sp.udp-over-tcp.arpa`（v1）或 `sp.v2.udp-over-tcp.arpa`（v2），**端口写 0**（`sub_1000C1BA8(&addr, magic, 0)`）。版本来自节点自己的设置：`isUoTVersion2 = isDatagram && server.uot == 2`。分散点：SS 会判 `isUoTVersion2` 选串；**AnyTLS 恒选 v2**（不判）；VMess/VLESS 的 datagram 走另一套（XUDP，见 8.4）。

### 8.2 v1（每一帧都带地址）

```
[type][address][port u16 BE][length u16 BE][payload]
  type：0 = IPv4（4B）、1 = IPv6（16B）、2 = 域名（先 u8 长度）
```

⚠️ **type 的 0/1/2 不是 SOCKS5 的 1/4/3**，照 SOCKS5 写会当场错。**[确证]**

### 8.3 v2（首帧带一次地址，之后只有长度）

```
首帧：\x01 [ATYP][address][port u16 BE]   后接 [u16 BE length][payload]
之后：        [u16 BE length][payload]      — 地址不再重复
```

**收发不对称**：发侧首帧带地址（`\x01` + SOCKS5 形式），收侧从**裸长度**开始切帧（`parseWithBytes:length:` 的 state0/1 拼 `u16 BE`）。发/读不能共用同一个编解码器。**[确证：布局与分派；首帧方向为高置信推测]**

### 8.4 XUDP（VMess/VLESS 的 datagram，**与 Xray 逐字节一致**）

```
[u16 BE metaLen][u16 MuxSessID=0x0000][u8 status][u8 option=1][u8 UDP=2]
[u16 BE port][ATYP][address]                 ← 注意：端口在地址之前
[u64 BE globalId]                            ← 仅 status==1（New）帧
[u16 BE dataLen][payload]
status：1 New / 2 Keep / 3（收到）/ 4 KeepAlive；metaLen 上限 0x200
```

**对照：`github.com/XTLS/Xray-core/common/xudp/xudp.go` 逐字节一致**（`PortThenAddress()`、`{0,0}` MuxID、status 集合、仅 New 带 GlobalID、`l=Len()-2` 回填）。Xray 读端 `default: io.EOF` 只收 Keep/KeepAlive，所以本二进制的读状态机不跳那 8 字节 globalId 是对的（New 只在 C→S）。**[确证]**

### 8.5 挂载范围与边界

- UoT（v1/v2）挂在 **SS / AnyTLS / HTTP2** 的 datagram 模式（三者都继承 `DLWUoTBackend`）；XUDP 挂在 **VMess/VLESS**（`supportsXudp` = `udp==3 && type∈{VLESS,Vmess}`）。
- **每会话一条 TCP 流**，没有 streamId 多路复用（只有 XUDP 带那个固定为 0 的 16-bit Mux Session ID）。
- 当时查不到的：v1 头（0/1/2）的公开规范；`common/uot/uot.go` 已 404。引擎里另有 `isTrustTunnel` 分支（固定 36B 头、data@+37）未展开。

**状态**：帧层已在 ShadowCore 实现（`core/src/uot.rs`：v1/v2 的写与读 + `Writer` 的首帧状态机，4 条单测钉字节布局、v2 的不对称、类型与长度拒绝）；**并已接进 UDP 数据面**（`udp_relay.rs` 的 `Carrier::Uot` 载每条流，`udp_entry.rs` 的 `send_proxied` 负责开流与续帧，`uot=` 选 v1/v2），所以“规则要求走代理的 UDP”现在**可用**而不是拒绝。

*本节来自第三次以「只读、只汇报」为约束的 IDA 取证任务。*

---

## 9. Lua 脚本层：`backend` 的钩子与 `crypto`/`http` 两个模块

*本节来自第四次以「只读、只汇报」为约束的 IDA 取证任务（在线 IDA MCP + 反编译语料 `analysis/.ida-mcp/raw/`）。**核心更正**：`PORT_SPEC.md §3.5` 记的「8 个 backend 钩子（方法名未记录）」要拆开看——`backend` 模块的 `luaL_Reg` 注册表里**只有已实现的 13 个**，没有第 14 个；真正被脚本约定的是**五个全局回调**（本节原先写四个，那是只看 C 侧调用点的结果；appex 里三份脚本自身就是反例）：
`wa_lua_on_flags_cb` / `wa_lua_on_handshake_cb` / `wa_lua_on_read_cb` / `wa_lua_on_write_cb` / **`wa_lua_on_close_cb`**；
另外 4 个方法根本不调用 Lua。**[已用脚本复核]**

> 补充（把脚本本身当证据之后）：三份脚本都在 `unpacked/Payload/Shadowrocket.app/PlugIns/PacketTunnel.appex/`（`trojan-backend.lua` 57 行、`http-backend.lua` 79 行、`lightsword-backend.lua` 186 行），
> 它们比反编译更能定契约，已据此修正四处：模块必须能用 `require` 拿到（`luaL_requiref` 的 `glb=1` 既设全局也进 `package.loaded`）；
> `crypto.digest` 是**表**且 `digest.new(name)` 返回带 `update`/`final` 方法的对象；`htons`/`htonl` 返回**字节串**而不是数字（trojan 脚本把它们拼进头里）；
> `wa_lua_on_handshake_cb` 返回**布尔**而不是 `RESULT` 码。`crypto` 模块 = **LuaCrypto 0.3.1**；`http` 模块只有 **1 个函数** `is_http_request`，不是「请求/响应构造解析」。*

### 9.1 装载点（四个模块的 luaopen）

`sub_1000AF358`（Lua VM 工厂，`0x1000AF358`）逐个 `luaL_requiref(L, name, openf, 1)`（末位 1 = 同时设全局）：

| Lua 模块名 | luaopen | luaopen 地址 |
|---|---|---|
| `http` | `sub_10005BD48` | `0x10005BD48` |
| `crypto` | `sub_1000D2300` | `0x1000D2300` |
| `network` | `sub_10014D540` | `0x10014D540` |
| `backend` | `sub_100151084` | `0x100151084` |

模块名字串直读：`"crypto"`@`0x100685109`、`"backend"`@`0x100685110`。工厂还建全局 `settings = {user, password, method}`（`lua_setglobal`），并在给出脚本路径时 `luaL_loadfilex`+`lua_pcallk` 执行之。**[确证]**

### 9.2 `backend` 模块的注册表（`off_10071C738`）

`sub_100151084` = `lua_createtable; luaL_setfuncs(&off_10071C738, 0)`，随后挂 4 个枚举表（ADDRESS / PROXY / SUPPORT / RESULT，取值与 `PORT_SPEC §3.5` **逐项一致**）**[确证]**。

内存直读 `off_10071C738`（15 项，`{0,0}` 终止于 `0x10071C828`）：

| Lua 名 | C 函数 | 地址 |
|---|---|---|
| `set_flags` | `sub_100150848` | `0x100150848` |
| `get_flags` | `sub_100150848` | `0x100150848` |
| `set_counter` | `sub_1001508C4` | `0x1001508C4` |
| `get_counter` | `sub_1001508C4` | `0x1001508C4` |
| `get_uuid` | `sub_100150940` | `0x100150940` |
| `get_proxy_type` | `sub_1001509E0` | `0x1001509E0` |
| `get_address_type` | `sub_1001509FC` | `0x1001509FC` |
| `get_address_host` | `sub_100150ADC` | `0x100150ADC` |
| `get_address_bytes` | `sub_100150B7C` | `0x100150B7C` |
| `get_address_port` | `sub_100150CC0` | `0x100150CC0` |
| `get_method_bytes` | `sub_100150D0C` | `0x100150D0C` |
| `get_password_bytes` | `sub_100150DE4` | `0x100150DE4` |
| `write` | `sub_100150EBC` | `0x100150EBC` |
| `free` | `sub_100150F94` | `0x100150F94` |
| `debug` | `sub_100150FFC` | `0x100150FFC` |

**结论：这张表里不存在任何「第 8/14 个钩子」。** 15 个名字只对应 **13 个不同 C 函数**（`set_flags`/`get_flags` 共用 `sub_100150848`；`set_counter`/`get_counter` 共用 `sub_1001508C4`），与项目已实现的 13 个**逐一对得上**。⇒ 待补的「8 个钩子」**不是** `backend` 模块少注册的函数。**[确证]**

顺带确证的实现细节（便于补做/校核）：

- ABI：`set_flags`/`get_flags` = `f(self[, value]) -> int`——`v2 = lua_touserdata(L,1)`（self 是 lightuserdata）；`lua_gettop(L)==2` 时 `[self setFlags:lua_tointegerx(L,2)]`，再 `lua_pushinteger([self flags])`；`set_counter`/`get_counter` 同形（`setCounter:`/`counter`）。**[确证]**
- `get_uuid` = `[[self uid] UTF8String]` + length → `lua_pushlstring`。**[确证]**
- `get_proxy_type` = **常量 `3`**（即 `PROXY.SOCKS_TUNNEL`），**不接受参数、不看 self**。**[确证，注意是硬编码]**
- `get_address_type` = `inet_pton(AF_INET)`→1、`inet_pton(AF_INET6)`→4、否则 3（对应 `ADDRESS.IPV4/IPV6/DOMAIN`）。**[确证]**
- `get_address_host` = `[[self host] UTF8String]`。**[确证]**

### 9.3 真正的钩子：`DLWLuaBackend` 的 4 个全局回调 `wa_lua_on_*_cb`

引擎**不在任何表里**注册这些名字，而是在 ObjC 方法体内**硬编码 `lua_getglobal`** 去脚本全局空间取函数。4 个字符串（`idautils.Strings` 直读）：

| Lua 全局名 | 字符串地址 | 由哪个方法调用 | 方法地址 | 参数/返回 |
|---|---|---|---|---|
| `wa_lua_on_flags_cb` | `0x10068E1BF` | `-[DLWLuaBackend backendSupportsWithContext:]` | `0x10014437C` | `f(self) -> int`（位掩码） |
| `wa_lua_on_handshake_cb` | `0x10068E213` | `-[DLWLuaBackend backendHandshake]` | `0x100144630` | `f(self) -> bool` |
| `wa_lua_on_read_cb` | `0x10068E256` | `-[DLWLuaBackend backendReadData:state:]` | `0x100144848` | `f(self, data) -> (code, data)` |
| `wa_lua_on_write_cb` | `0x10068E268` | `-[DLWLuaBackend backendWriteData:]` | `0x1001449C4` | `f(self, data) -> (code, data)` |

配套的错误串（同一区段）：`"backend lua <%@> error: function wa_lua_on_flags_cb is not found"`@`0x10068E1D2`、`"backend lua <%@> function %s"`@`0x10068E151`、`"backend lua <%@> error: function %s is not found"`@`0x10068E16E`、`"backend lua <%@> error code: %s"`@`0x10068E19F`、`"backend lua <%@> error code: lua_isfunction"`@`0x10068E22A`。**[确证]**

派发器 `-[DLWLuaBackend backendExecuteMethod:context:data:code:]`@`0x10014403C`（通用主调用 ABI）：

```c
lua_getglobal(vm, hook);
if (lua_type(vm,-1) != 6 /*LUA_TFUNCTION*/) { log "function %s is not found"; return; }
lua_pushlightuserdata(vm, self);
lua_pushlstring(vm, data.bytes, data.length);
lua_pcallk(vm, 2, 2, 0, 0, 0);
*code = lua_tointegerx(vm, -2, 0);
(str, len) = lua_tolstring(vm, -1, &len);
lua_settop(vm, -3);
// len==data.length && memcmp==0 → 复用原 NSData，否则 NSData(str,len)
lua_gc(vm, 5, 0);   // LUA_GCSTEP
```

⇒ 与项目约定的 **`f(self, data) -> (code, data)` 完全一致**。**[确证]**

`wa_lua_on_read_cb` 返回的 `code` → `backendReadData:state:` 的 `*state` 映射（用 `RESULT` 枚举）：

| code | 名字 | 写回的 state | 副作用 |
|---|---|---|---|
| `-1` | ERROR | `2` | — |
| `0` | SUCCESS | `0` | — |
| `1` | IGNORE | `1` | — |
| `2` | CLOSE | `2` | — |
| `3` | HANDSHAKE | `4` | — |
| `4` | DIRECT | `0` | `flags \|= 4`（此后读侧直通，不再回脚本） |
| 其它 | — | 不改 | — |

`backendWriteData:` 里 `code == 4`（DIRECT）→ `flags |= 2`（写侧直通）。**[确证]**

`-[DLWBackend flags]` 的位（由各方法读出）：`0x1` = 本会话已进入读路径（`backendHasFailed` 的判据）、`0x2` = 写侧直通、`0x4` = 读侧直通、`0x10` = 支持 TLS（由 `backendConnectWithHost:onPort:isConnect:` 依据 `wa_lua_on_flags_cb & 1` 置位）。据此 `wa_lua_on_flags_cb` 返回位掩码的**用量**是：`&1`→置 `flags|=0x10`、`&2`→写侧免回调、`&4`→读侧免回调。**[确证：调用点与位运算；位的「名字」为语义解读]**

**完整性证明（无第 5 个钩子）**：全二进制 `lua_getglobal` 的调用者只有 3 个（`backendExecuteMethod:context:data:code:`、`backendSupportsWithContext:`、`backendHandshake`）加 Lua 自身的 `sub_100422820`；`backendExecuteMethod:context:data:code:` 的调用者只有 2 个（`backendReadData:state:`@`0x1001448F0`、`backendWriteData:`@`0x100144A50`），故 `wa_lua_on_read_cb`/`wa_lua_on_write_cb` 就是全部被派发的名字；`lua_setglobal` 的调用者只有 VM 工厂（`settings`）与 `luaL_requiref`。**[确证]**

### 9.4 `DLWLuaBackend` 里另外 4 个生命周期方法：根本不碰 Lua

`PORT_SPEC §3.5` 列的 8 个方法里，下面 4 个**没有任何 `lua_getglobal`/`lua_pcall` 调用**，因此不产生 Lua 钩子：

| 方法 | 地址 | 实体 |
|---|---|---|
| `-[DLWLuaBackend backendConnectWithHost:onPort:isConnect:]` | `0x100144534` | 仅设 host/port/isConnect、`setFlags:0`、生成新 `NSUUID` 存 `uid`，再 `if (backendSupportsWithContext: & 1) flags \|= 0x10` |
| `-[DLWLuaBackend backendHasFailed]` | `0x100144518` | `return (flags & 1) == 0;` |
| `-[DLWLuaBackend backendTlsSettings]` | `0x100144AC8` | `if ((flags&0x10) \|\| [server supportsBackendTLS]) return [server backendTlsSettings]; return 0;` |
| `-[DLWBackend backendNextReadLength]` | `0x1000AD850` | 基类实现就是 `return 0;`，且 `DLWLuaBackend` **未重写**（只有 Vmess/TLS/Snell/Chain/Brook/SS 后端重写） |

⇒ 「8 个 backend 钩子」的准确读法是 **4 个真回调 + 4 个不碰 Lua 的方法**。另：`DLWScriptStream`/`DLWScriptItem`/`DLWSSBackend` 与这套 Lua 桥无关（属 JS/MITM 重写引擎），未发现任何 `lua_*` 调用。**[确证]**

### 9.5 `crypto` 模块 = LuaCrypto 0.3.1（Keith Howe 的 OpenSSL wrapper）

模块指纹（`sub_1000D2268` 写模块元表、`sub_1000D2198` 写 `__metatable`）：

| 键 | 值 | 字符串地址 |
|---|---|---|
| `_COPYRIGHT` | `Copyright (C) 2005-2006 Keith Howe` | `0x100686B0E` |
| `_DESCRIPTION` | `LuaCrypto is a Lua wrapper for OpenSSL` | `0x100686B3E` |
| `_VERSION` | `LuaCrypto 0.3.1` | `0x100686B6E` |
| `__metatable` | `LuaCrypto: you're not allowed to get this metatable` | `0x100686ACF` |

⇒ **可整体按上游 LuaCrypto 0.3.1 语义对照移植**，不必逐个猜。**[确证]**

主表 `off_10071AF48`（两项，`0x10071AF68` 终止）：`list`@`0x1000D2788`、`hex`@`0x1000D2834`。

- `crypto.list(kind)`：`luaL_checkoption(1, 0, {"ciphers"@0x100686D0A, "digests"@0x100686D12})`，用 `OBJ_NAME_do_all_sorted`（`sub_10038DC60`，断言串 `"OBJ_NAME_do_all_sorted","obj_decrepit.cc",68`）+ 回调 `sub_1000D5568`（逐个 `pushstring(*(entry+8))` + `rawseti`）返回 **OpenSSL 对象名数组**。**[确证]**
- `crypto.hex(s)`：逐字节 `sprintf("%02x")` ⇒ **hex 编码**（只编、不解）。**[确证]**

顶层可调用（构造器 `sub_1000D451C(name, .new, __call)` 生成的表）：

| Lua 调用 | 入口 | 地址 | 实际计算 / 底层原语 | 置信 |
|---|---|---|---|---|
| `crypto.digest(name)` / `crypto.digest(name, data[, raw])` | `sub_1000D45C8` / `sub_1000D4658` | `0x1000D45C8` / `0x1000D4658` | `EVP_get_digestbyname`(`sub_1002C4010`) + `EVP_DigestInit_ex`(`sub_1002683F8`)/`Update`(`sub_100268528`)/`Final`(`sub_10026856C`)；**默认输出 hex，第 4 参数为真时输出原始字节** | [确证] |
| `crypto.encrypt(name, key, iv[, padding])` | `sub_1000D480C` / `sub_1000D49B8` | `0x1000D480C` / `0x1000D49B8` | `EVP_get_cipherbyname`(`sub_100385894`) + `EVP_CIPHER_CTX_new`(`sub_100265F9C`)/`EncryptInit_ex`(`sub_1002666DC`)/`EncryptUpdate`(`sub_10026676C`)+`EncryptFinal_ex`(`sub_100266C4C`)；`malloc(len+block_size)`；`padding` **默认 true**，为假时 `EVP_CIPHER_CTX_set_padding(ctx,0)` | [确证] |
| `crypto.decrypt(...)` | `sub_1000D4BE0` / `sub_1000D4D8C` | `0x1000D4BE0` / `0x1000D4D8C` | 同上，`DecryptInit_ex`(`sub_100266724`)/`DecryptUpdate`(`sub_100266E70`)+`DecryptFinal_ex`(`sub_10026714C`) | [确证] |
| `crypto.sign(name)` → 签名上下文 | `sub_1000D51A0` / `sub_1000D5264` | `0x1000D51A0` / `0x1000D5264` | ctx 由 `EVP_get_digestbyname` + `sub_1002D3C88` 初始化；`:update(d)`=`sub_1002D3CBC`、`:final(pkey)`=`EVP_DigestSignFinal`(`sub_1002D3CF0`，容量取 `EVP_PKEY_size`=`sub_1002CA584`)，**返回签名字节** | [确证] |
| `crypto.verify(name)` → 验签上下文 | `sub_1000D4F9C` / `sub_1000D5060` | `0x1000D4F9C` / `0x1000D5060` | ctx 同上；`:update(d)`=`sub_1002D3CBC`、`:final(sig, pkey)`=`EVP_DigestVerifyFinal`(`sub_1002D3EAC`) → **boolean** | [确证] |
| `crypto.x509_cert()` → 空 x509 句柄 | `sub_1000D5394` / `sub_1000D53E4` | `0x1000D5394` / `0x1000D53E4` | 8 字节 userdata=`0`，metatable `crypto.x509`；`__call` 仅转发 `.new`（**忽略参数**） | [确证] |
| `crypto.x509_ca()` → CA store | `sub_1000D53FC` / `sub_1000D545C` | `0x1000D53FC` / `0x1000D545C` | userdata{`X509_STORE_new`(`sub_1002FFD18`), `X509_STORE_CTX_new`(`sub_1002EBC50`)}；`__call` 仅转发 `.new`（**忽略参数**） | [确证] |

子表（`sub_1000D5474` 注入）：

| Lua 调用 | 入口地址 | 实际计算 / 底层原语 | 置信 |
|---|---|---|---|
| `crypto.hmac.digest(alg, key, data[, raw])` | `0x1000D34B8` | `HMAC_CTX_new`(`sub_100271AE4`)+`HMAC_Init_ex`(`sub_1002715EC`)+`HMAC_Update`(`sub_10027194C`)+`HMAC_Final`(`sub_100271984`)；默认 hex | [确证] |
| `crypto.hmac.new(alg, key)` → hmac 上下文 | `0x1000D3660` | 同上；metatable 带 `update`/`final`/`reset`/`clone` | [确证] |
| `crypto.rand.bytes(n)` | `0x1000D3A0C` | `RAND_bytes`(`sub_1002E7330`)；n≤256 用 256B 栈缓冲否则 malloc；返回 n 字节串 | [确证] |
| `crypto.rand.pseudo_bytes(n)` | `0x1000D3A18` | `RAND_pseudo_bytes`(`sub_1002E7360`) | [确证] |
| `crypto.rand.add(data[, entropy])` / `seed` | `0x1000D3A24` | `RAND_add`(`sub_1002E7400`)；entropy 默认 = 数据长度 | [确证] |
| `crypto.rand.load([file])` | `0x1000D3AAC` | `RAND_file_name(buf,256)`(`sub_1002E73E8`) + `RAND_load_file(name,1024)`(`sub_1002E738C`) → 返回读入字节数 | [确证] |
| `crypto.rand.status()` | `0x1000D3A7C` | 返回 boolean；反编译体调用了一个被 IDA **误命名**为 `-[DLWNetworkUsageMonitor isRunning]_0()` 的桩，语义应为 `RAND_status`（名字不可信） | [中，见 9.7] |
| `crypto.rand.write([file])` | `0x1000D3B4C` | 结构为 `RAND_file_name` + 写文件，但反编译体只落到错误分支（疑被优化） | [低，见 9.7] |
| `crypto.rand.cleanup()` | `0x1000D3BC8` | 调一个桩后 `return 0`，应为 `RAND_cleanup` | [中，见 9.7] |
| `crypto.pkey.generate(kind, bits)` | `0x1000D3BE0` | `luaL_checkoption(1,{"rsa"@0x100686D47,"dsa"@0x100686D4B})`；rsa→`RSA_generate_key_ex`(`sub_10038562C`)+…；dsa→`DSA_generate_parameters_ex(bits, 65537)`(`sub_1003921D4`) | [高] |
| `crypto.pkey.read(filename, private?)` | `0x1000D3D00` | `fopen("r")` + PEM 读私钥(`sub_1002E0EC8`)/公钥(`sub_1002DDF50`)；失败 `luaL_error("File not found: %s")` | [高] |
| `crypto.pkey.from_pem(pem, private?)` | `0x1000D3DF4` | BIO(mem)+`BIO_puts`；私钥 `PEM_read_bio_PrivateKey`(`sub_1002E0AF4`)/公钥 `PEM_read_bio_PUBKEY`(`sub_1002DDED0`) | [高] |
| `crypto.pkey:write(privpath?, pubpath?)` | `0x1000D3FCC` | `fopen("w")` + PEM 写出（公钥 `sub_1002DE050` / 私钥 `sub_1002E0F60`） | [高] |
| `crypto.pkey:to_pem(private?)` | `0x1000D40F4` | 建 BIO，按 `EVP_PKEY_base_id`(`sub_1002CA430`) 的 key 类型分派 PEM 写出，再 `BIO_get_mem_data`(`sub_1002A3C94`) 取串返回 | [高] |
| `crypto.x509:from_pem(pem)` | `0x1000D4298` | `X509_free`(`sub_10030A26C`) 释放旧的，`PEM_read_bio_X509`(`sub_1000D5868`) 载入 | [确证] |
| `crypto.x509:pubkey()` | `0x1000D4314` | `X509_get_pubkey`(`sub_1002FF91C`) → 包成 `crypto.pkey` userdata | [确证] |
| `crypto.x509_ca:add_pem(pem)` | `0x1000D43C0` | `PEM_read_bio_X509` + `X509_STORE_add_cert`(`sub_1002EC778`) → 压 `true` | [确证] |
| `crypto.x509_ca:verify_pem(pem)` | `0x1000D4438` | `X509_STORE_CTX_new`(`sub_100303878`)+`X509_STORE_CTX_init`(`sub_100303930`)+`X509_verify_cert`(`sub_100301ED0`) → boolean | [确证] |

metatable 方法（内存直读，`{0,0}` 后结束）：`crypto.digest` → `tostring`/`__tostring`(`0x1000D28F4`)、`__gc`(`0x1000D2988`)、`final`(`0x1000D29B4`)、`update`(`0x1000D2B44`)、`reset`(`0x1000D2BC4`)、`clone`(`0x1000D2C44`)；`crypto.encrypt` → `final`/`update`（`0x1000D2D70`/`0x1000D2E0C`）；`crypto.decrypt` → `final`/`update`（`0x1000D2F90`/`0x1000D302C`）；`crypto.sign` → `final`(`0x1000D31B0`)/`update`(`0x1000D326C`)；`crypto.verify` → `final`(`0x1000D338C`)/`update`(`0x1000D3440`)；`crypto.hmac` → `tostring`/`__gc`/`clone`/`final`/`reset`/`update`；`crypto.pkey` → `__tostring`/`__gc`/`write`/`to_pem`；`crypto.x509` → `__gc`/`from_pem`/`pubkey`；`crypto.x509_ca` → `__gc`/`add_pem`/`verify_pem`。**[确证]**

### 9.6 `http` 模块：只有 1 个函数

`sub_10005BD48`：`lua_createtable; luaL_setfuncs(&off_100719BF8, 0); return 1;`。内存直读 `off_100719BF8`（`{0,0}` 终止于 `0x100719C08`）**只有一项**：

| Lua 名 | C 函数 | 地址 |
|---|---|---|
| `is_http_request` | `sub_10005BD00` | `0x10005BD00` |

`sub_10005BD00` = `is_http_request(s) -> int`：`lua_tolstring(1,&len)` → `sub_10005BBC0(s)` → `lua_pushinteger`（长度形参被忽略，走 NUL 结尾比较）。

`sub_10005BBC0`：先在一张 **7 项 `{len, str}` 表**（`0x100719B78` 起，`v2 = &off_100719B80`，`*(v2-1)=len`）里对首部 `strncmp` 匹配方法名；命中后跳过请求目标、要求空白分隔并跳过，末尾再判：

```c
return !strncmp(v6, "HTTP/1.0\r\n", 0xAu) || strncmp(v6, "HTTP/1.1\r\n", 0xAu) == 0;
```

7 个方法串（直读）：`"GET "`@`0x100681186`、`"POST "`@`0x10068118B`、`"HEAD "`@`0x100681191`、`"OPTIONS "`@`0x100681197`、`"TRACE "`@`0x1006811A0`、`"PUT "`@`0x1006811A7`、`"DELETE "`@`0x1006811AC`。**[确证]**

⇒ 它只是**判定「是不是一条 HTTP/1.x 请求行」**（方法 ∈ 上述 7 个 + 请求目标 + 空白 + `HTTP/1.0`/`HTTP/1.1` + CRLF），返回 1/0；**不做任何解析、不碰请求体、也不识别响应**。这更正了 `PORT_SPEC` 里「http（请求/响应构造解析）」的描述。**[确证]**

（`network` 模块仅供对照：`htons`@`0x10014D430`、`htonl`@`0x10014D47C`、`ntohs`@`0x10014D4C4`、`ntohl`@`0x10014D504` 四项，无新发现。）

### 9.7 未能确定的部分

- **`crypto.rand.status` 的底层函数名**：`sub_1000D3A7C` 的伪代码把被调者标成 `-[DLWNetworkUsageMonitor isRunning]_0()`，明显是桩/误命名；语义几乎肯定是 `RAND_status`，但**该符号名不可信**，未进一步证实。
- **`crypto.rand.write` / `crypto.rand.cleanup`**：`write` 的反编译体只显示到错误分支，未看到成功的写文件调用；`cleanup` 只 `nullsub` + `return 0`。二者**未逐行确证**（按 LuaCrypto 0.3.1 应为 `RAND_write_file` / `RAND_cleanup`）。
- **`crypto.rand.bytes`/`pseudo_bytes` 的失败分支对 `RAND_pseudo_bytes` 返回 0 的处理**，以及 `sub_1002E7330`/`sub_1002E7360` 的确切符号，按 OpenSSL API 形状推断（[高]），未与 OpenSSL 源码逐字比对。
- **所有内部 OpenSSL 包装**（`sub_1002666DC`、`sub_1002715EC`、`sub_100301ED0` 等）是按**调用形状与参数量**映射到 EVP_/HMAC_/X509_/RAND_ 符号的（[高]），未逐个直连 OpenSSL 源码；若需 100% 对齐，请在补做时对单个原语做差分测试。
- **`crypto.sign`/`verify` 构造器里的 `sub_1002D3C88`**：sign 与 verify 的 `.new`/`__call` 都调用它（调用点 `0x1000D5018/0x1000D50F0/0x1000D521C/0x1000D52E0`），故无法仅凭它区分是 `EVP_DigestSignInit` 还是 `EVP_DigestVerifyInit`（或共用包装）；已确证的是两者 `final`/`update` 走**不同**路径（`EVP_DigestSign*` vs `EVP_DigestVerify*`）。
- **`crypto.encrypt`/`decrypt` 的 `name` 允许值**：取决于静态链接进包的 OpenSSL 密码表，`crypto.list("ciphers")` 可枚举；**本报告未枚举实际字符串集合**。
- **`wa_lua_on_flags_cb` 位名语义**：位的**用量**（`&1`/`&2`/`&4`）已确证，但「bit0=连接/握手就绪、bit1=写由脚本接管、bit2=读由脚本接管」是基于调用点的解读，未见脚本侧定义。
- **脚本侧是否真的定义了这 4 个全局**：本二进制内**只有名字串与 `lua_getglobal`，没有 `wa_lua_on_*_cb` 的定义**（`grep wa_lua` 在 `ShadowCore` 的 Rust 侧 0 命中）；它们应由用户/随包 Lua 脚本提供。**未能确定随包发行的默认脚本是否定义它们**，也未能确定这些脚本在本二进制中的存放位置。
- **是否有其它路径二次注入 Lua 全局**：已确证 `crypto`/`backend`/`network`/`http` 四张注册表之外不再有模块函数；但若引擎在别处以 `lua_setfield`/`lua_setglobal` 往全局或模块表二次注入（本次未在其它 `lua_setglobal` 调用点发现），不在本报告覆盖内。

**状态**：`crypto` 模块可按 **LuaCrypto 0.3.1 整体对照移植**（`list`/`hex` + digest/encrypt/decrypt/sign/verify/hmac/pkey/x509/rand 九组）；`http` 只需实现 **`is_http_request` 一个函数**；`backend` 侧**无需新增任何模块函数**，改为在 Lua 桥里按名调用 4 个全局 `wa_lua_on_*_cb`。本节的结论可直接用于把 `PORT_SPEC §3.5` 的「8 个钩子」与「crypto/http 未做」两条标注收敛为可实现的清单。
