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
