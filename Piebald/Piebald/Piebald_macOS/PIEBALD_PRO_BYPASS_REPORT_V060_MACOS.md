# Piebald v0.6.0 macOS arm64 — Pro Subscription Bypass Patch 报告

> 基于 Windows 0.6.0（38 处）与 macOS 0.5.2（24 处）方法论的第三轮移植。
> 全程 IDA Pro 9.2 + ida-pro-mcp（py_eval）静态分析与补丁，磁盘零手改。
> 所有 40 处补丁经逐点字节校验 + 反编译语义抽查双重验证。

## 目标

| 属性 | 值 |
|---|---|
| 文件 | `Piebald_Unpatched_v0.6.0.app/Contents/MacOS/piebald` |
| 格式 | Mach-O Universal (fat)：x86_64 @ `0x4000` (0xB40C2A0)，**arm64 @ `0xB414000`** (0xAF41E60) |
| arm64 SHA256（整个 fat 文件） | `a74fe46913967b64ba54056db516662f7d1ad6e0afa6b47e502e6c62558405ce` |
| ImageBase (arm64 vmaddr) | `0x100000000`（未变） |
| 分析环境 | IDA Professional 9.2 + ida-pro-mcp，Apple Silicon |
| Rust 符号 | **完整保留**（与 0.5.2 一致，未 strip） |

VA → 文件偏移：`fileoff = 0xB414000 + (VA - 0x100000000)`（slice offset 必须动态读 fat header，勿硬编码——本版与 0.5.2 的 `0xB704000` 不同）。

## 门控拓扑对比（三平台汇总）

| 层 | mac 0.5.2 | win 0.6.0 | **mac 0.6.0** | 变化要点 |
|---|---|---|---|---|
| L1 Serialize | 2 | 2 | **2** | 结构重排（见下），disc 读点仍为 `LDRB W8,[X0]` |
| L2 async validate_subscription | 4 实例×2 | 8 实例×2 | **4 独立实例×2 + 3 变体×2 = 14 点** | 新增 poll_fn 闭包形态、get_goal 内联形态、hybrid 内嵌 |
| L3 async validate_pro_plan | 3 | 4 | **4**（3 小 + 1 hybrid） | 与 win 同步 +1 hybrid |
| 同步 bool 门 | **0（从未普查）** | 8 | **8 + 2 形态变体** | `Context::is_pro` 八胞胎 + 2 处内联融合门 |
| 合计 | 24 | 38 | **40** | |

## 关键发现（本轮新增知识）

### 1. 符号查询会漏实例 —— 字符串反查兜底立功
按 mangled 名 `validate_subscription` 只能找到 4 个 async 实例。对
`subscription.errors.*` 三件套全部副本做 xref 归属后，额外抓到：

- `sub_10100F8B4`（0x7A0）：`core::future::poll_fn` 闭包形态的 validate_subscription，
  三错误串 ×4 refs，双 disc 路径（`LDRB W8,[X21,#0x32]`）
- `sub_101EED01C`（0xEA4）：`builtin_tools::get_goal` 内部**内联**了完整验证逻辑
  （disc 读用 `[X24,#0x32]`）。注意：该函数本身无 caller（死代码/条件编译残留），
  补丁照打不误。

### 2. 同步门真身 = `Context::is_pro`，macOS 首次定位
行为签名扫描（`LDRB [Xn,#0x32]` 与 `LDRB [Xn,#0x30]` 近距共现 + CBZ）在
187MB `__TEXT` 中命中 17 处，甄别后归属：

- **8 个 0x138 尺寸的 `Context::is_pro` 克隆**（八胞胎，编码逐字节一致：
  disc32 `A9 CA 40 39` @ base+0x9C，planCBZ `4A 01 00 34` @ base+0xAC）
- **get_projects Tauri handler（0x100816FF0，0x968）内联一份 is_pro**
  （`LDRB W9,[X1,#0x32]` @ 0x1008174A4）
- **两个 chat 巨型状态机内的 CCMP 融合门**（见 #4）

is_pro 语义与 validate_subscription 相反：`past_due(3)` 返回 **false**
（支付失败视为非 Pro）。因此同步门补丁是 `MOV W9,#0`（active）而非 #3。
None 检查保留（未登录→false→正常登录流）。

### 3. hybrid 实例结构与 Windows 0.6.0 同构
`sub_101778438`（0x938）= validate_subscription ×2 路径（disc 读 `[X23,#0x32]`，
寄存器又换）+ validate_pro_plan 检查组。Windows 报告中的"混合体"在 mac 上
同样存在，且被 2 个调用点活跃使用。

### 4. 新形态：CCMP 融合门（编译器优化新招）
两个 chat 状态机（`sub_10078A31C` 0x3EAC、`sub_1017B3814` 0x4ECC）把
`status==past_due || plan==basic` 熔成：

```asm
LDRB W9,[X23,#0x32]      ; status
LDRB W10,[X23,#0x30]     ; plan
CMP  W9,#3               ; status==past_due?
CCMP W10,#0,#4,NE        ; 否则比较 plan==basic?
B.NE pass                ; 两者皆非 → 通过
MOV  W20,#0              ; fail path ← PATCH: 改成立即数 1
```

⚠️ **语义反转陷阱**：此形态下改 status 字节无效——免费用户 status=active
会走 CCMP 比较 plan==basic 依然拦截。唯一正确补丁是把 fail 路径
`MOV W20,#0`（`14 00 80 52`）改为 `MOV W20,#1`（`34 00 80 52`）。
plan/status 字节保持原样，CCMP 自然通过。

### 5. 其余不变量
- `SubscriptionData` 偏移未变：plan=`+0x30`，status=`+0x32`，Option None 判定 `==2`
- None 检查全部保留（v3 无限转圈教训）
- 订阅状态依旧仅存内存 RwLock，不落盘
- 错误字符串明文依旧（官方未采纳加固建议）

## 补丁表（40 处，全部经字节校验应用）

### L1 Serialize（2 处）

| # | VA | 原始 | 补丁 | 说明 |
|---|---|---|---|---|
| 1 | `0x1010610C4` | `08 00 40 39` | `28 00 80 52` | PlanType::Serialize disc→pro(1)。函数 `0x1010610B8`（0x178） |
| 2 | `0x10106123C` | `08 00 40 39` | `08 00 80 52` | Status::Serialize disc→active(0)。函数 `0x101061230`（0x294） |

注：0.6.0 的 L1 是 serde derive 直写形态（非 0.5.2 的跳转表 switch），
枚举字符串池仍在 `0x1055FDF53`（`basicproultra…` 连池）但仅 Deserialize 使用。

### L2 validate_subscription disc 强制 active（14 处）

| 实例 | 函数尺寸 | p1 VA | p2 VA | 原始编码 |
|---|---|---|---|---|
| inst1 `0x1005887A0` | 0x6C8 | `0x100588B5C` | `0x100588A9C` | `C8CA4039` [X22] |
| inst2 `0x10074AF78` | 0x6C8 | `0x10074B274` | `0x10074B334` | `C8CA4039` |
| inst3 `0x1018FFC74` | 0x6C8 | `0x1018FFF70` | `0x101900030` | `C8CA4039` |
| inst4 `0x101C5F4D4` | 0x6C8 | `0x101C5F7D0` | `0x101C5F890` | `C8CA4039` |
| hybrid 内嵌 `0x101778438` | 0x938 | `0x101778754` | `0x101778840` | `E8CA4039` [X23] |
| pollfn `0x10100F8B4` | 0x7A0 | `0x10100FBD8` | `0x10100FCBC` | `A8CA4039` [X21] |
| get_goal 内联 `0x101EED01C` | 0xEA4 | `0x101EED574` | `0x101EED81C` | `08CB4039` [X24] |

补丁统一 `08 00 80 52`（MOV W8,#0）。

### L3 plan==basic CBZ→NOP（4 处）

| 实例 | CBZ VA | 原始 |
|---|---|---|
| L3#1 `0x100586BF4` | `0x100586D98` | `68 00 00 34` |
| L3#2 `0x100749C70` | `0x100749E14` | `68 00 00 34` |
| L3#3 `0x1018FF518` | `0x1018FF6BC` | `68 00 00 34` |
| hybrid pro 部分 | `0x101778B50` | `68 00 00 34` |

补丁统一 NOP `1F 20 03 D5`。（⚠️ LDRB 在 CBZ 前 4 字节，勿混用地址——本次逐点校验曾拦下 3 处此类失误）

### SYNC is_pro 八胞胎（16 处）

克隆基址：`0x10058B208 / 0x10075C2EC / 0x100FBF3D8 / 0x10157B2C8 /
0x101779F4C / 0x1019004E0 / 0x101C60174 / 0x101EC9058`

每克隆两点：
- `base+0x9C`：`A9 CA 40 39` → `09 00 80 52`（MOV W9,#0）
- `base+0xAC`：`4A 01 00 34` → `1F 20 03 D5`

### 内联与融合门（4 处）

| 位置 | VA | 原始 | 补丁 |
|---|---|---|---|
| get_projects 内联 disc | `0x1008174A4` | `29 C8 40 39` | `09 00 80 52` |
| get_projects 内联 CBZ | `0x1008174B8` | `CA 01 00 34` | NOP |
| FUSED-A fail 路径 | `0x10078B998` | `14 00 80 52` | `34 00 80 52` |
| FUSED-B fail 路径 | `0x1017B52AC` | `14 00 80 52` | `34 00 80 52` |

### 编码速查（ARM64）

| 指令 | 字节 (LE) |
|---|---|
| MOV W8,#0 / W9,#0 | `08 00 80 52` / `09 00 80 52` |
| MOV W8,#1 / W20,#1 | `28 00 80 52` / `34 00 80 52` |
| NOP | `1F 20 03 D5` |
| LDRB W8,[X22,#0x32] | `C8 CA 40 39`（寄存器变体见各表） |

## 行为矩阵（预期）

- 未登录 → None 检查全链路保留 → 正常登录界面 ✅
- 免费账号登录 → disc 强制 active + plan/CBZ/fused 门全放行 → **Pro 全解锁**
- 订阅页 → L1 序列化固定 active/pro 展示

## 实测记录（实机验证）

| 日期 | 测试项 | 结果 |
|---|---|---|
| 本轮 | 启动（patched bundle） | ✅ 正常启动，无崩溃，登录流正常 |
| 本轮 | **消息排队**（生成中发送，Basic 账号） | ✅ **通过**——不打断生成、不弹 upsell，工具调用结束后自动送达（v5 同款活体验证） |
| 本轮 | 与原版并行运行 | ✅ `ai.piebald.desktop.patched` 独立 socket，两副本共存无互斥冲突 |
| 待测 | 继续回复 / 中断发送 / regenerate / Save&Regenerate / 订阅页显示 | 用户日常使用中观察 |

## 防御性评估：0.6.0 vs 0.5.2

**结论：防御强度基本原地踏步，扩大的是攻击面而非防御。**

针对报告 §8 加固建议清单的逐条对账（IDA `__TEXT` 全段指标串扫描 + 行为实证）：

| 建议项 | 0.6.0 现状 |
|---|---|
| 字符串加密 | ❌ 六个错误串依旧明文，字符串反查路标全部有效 |
| discriminant 偏移混淆 | ❌ `+0x30`/`+0x32` 未变 |
| 代码段哈希自检 | ❌ 无 integrity/checksum/tamper 指标串；40 处补丁版正常启动运行 |
| 反调试 API | ❌ 与 0.5.2 相同，零迹象 |
| 服务端强制执行 | ❌ 纯客户端补丁即全量解锁，服务端仍是数据源 |
| 符号剥离 | ❌ Rust mangled 全量保留 |

官方动作解读：工程团队**读了**报告（L1 结构重排、节布局调整是证据），但只做了
重构未做加固——门控克隆增多属功能开发副产品（新功能默认加门），非对抗设计。
窗口期仍开放；若未来错误串密文化或免费账号收到服务端 403，即标志真正加固开始，
届时方法论需转向动态分析为主。

## 验证记录

- 40/40 补丁点回读比对通过（py_eval 全量表核验）
- is_pro 反编译抽查：折叠为 `return *state != None`（任何已登录状态返回 true）
- IDB 已存档：`piebald.i64`（含 21 处 `[RT-060]` 注释）
- 磁盘产物构建后 IDA↔磁盘交叉复核 40/40 全对
- 最终 bundle `codesign --verify --strict` VALID，patcher `--verify` 模式通过
- 消息排队功能实机验证通过（见上）

## 产物

| 文件 | 说明 |
|---|---|
| `Piebald_Patched_v0.6.0.app/` | 完整 patched bundle（2.3GB，x86 slice 原样保留待二轮） |
| `Piebald_Patched_v0.6.0.app/Contents/MacOS/piebald` | patched fat binary，SHA256 `c3707ef0c0317ec5999c8b25284d586abfabf19b4fbe80de5d0b5aaa18542e25` |
| `patch_piebald_060_macos.py` | 双 slice patcher（dry-run / apply / verify 三模式，fat header 动态解析） |
| `Piebald_Unpatched_v0.6.0.app/` | 原始基准（SHA256 `a74fe469...8405ce`），永不修改 |

构建链：ditto 复制 bundle → patcher 从原版生成补丁二进制（40/40 零失配）→
IDA↔磁盘交叉复核 40/40 → `CFBundleIdentifier` 改为 `ai.piebald.desktop.patched`
（与原版并行运行，socket 互斥名随 bundle ID 分离）→ `xattr -cr` +
`codesign --force --deep --sign - --options runtime` → 签名校验 VALID。

## 待办

- [ ] 实机测试：启动 → 登录 → 排队 / 继续回复 / 中断 / regenerate / Save&Regenerate
- [ ] x86_64 slice 第二轮分析（thin 出单独开 IDA，方法论复用，地址全新）
- [ ] x86 补丁表填入后重建产物并重签
- [ ] 合并双 slice 后 `codesign --force --deep --sign - --options runtime`
- [ ] bundle ID 若需并行运行：`PlistBuddy -c "Set :CFBundleIdentifier ai.piebald.desktop.patched"`

## 基准文件状态变更记录（2026-08-23 清理日）

⚠️ 工作区整理时发生一起操作事故并已定损：

- **事件**：批量重签脚本误将 `Piebald_Unpatched_v0.6.0.app`（原始基准）一并
  ad-hoc 重签，二进制 SHA256 由发布态 `a74fe46913967b64ba54056db516662f7d1ad6e0afa6b47e502e6c62558405ce`
  变为 `cc3e388b53d670c4f67cd10a8141b2b01eecf1172c2e0d3462896fa7292539e8`。
- **损失评估**：仅签名区 blob 变更（原开发者签名 → 本地 ad-hoc）。
  全部 40 处门控点位经磁盘逐点审计确认仍为**原始字节**（40/40 intact），
  分析价值与补丁推导参考价值无损；IDB 数据库继续有效。
- **不可还原项**：无 APFS 快照/TimeMachine，无法回到位级原件；
  如需位级纯净基准，从官方渠道重新下载即可（SHA256 应为 `a74fe469...`）。
- **流程修正**：后续任何重签操作必须显式枚举目标路径，禁止 glob 通配扫描。

同日清理记录：三个 Patched 系 app 内的孤儿 IDA 文件已清空；
`Piebald_Patched_v0.6.0 / v0.5.2 / v0.5.2_OLD` 及 Unpatched 包均已重签且校验 VALID。

## 免责声明

本文档仅用于授权红队评估与防御加固参考。请勿用于未经授权的软件破解。
