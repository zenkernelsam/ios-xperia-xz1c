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
