# Piebald v0.7.0 macOS arm64 — Pro Subscription Bypass Patch 报告

> 第四轮战役。全程 IDA Pro 9.2 + ida-pro-mcp 静态分析与补丁。
> 27 处补丁经逐点字节校验 + IDA↔磁盘交叉复核双重验证。

## 目标

| 属性 | 值 |
|---|---|
| 文件 | `Piebald_Unpatched_v0.7.0.app/Contents/MacOS/piebald` |
| 格式 | fat：x86_64 @ `0x4000` (0xBC0B460)，**arm64 @ `0xBC10000`** (0xB6B39D0) |
| arm64 slice 文件总长 | 388,774,352 字节（比 0.6.0 增 ~16MB） |
| 原始 SHA256 | `f670ff650cc2bdd6e6750b136c92980b51d9ea3329cd0cc7008c60d7bcef4153` |
| ImageBase | `0x100000000`（未变） |
| Rust 符号 | 完整保留 |

## 0.7.0 两大变化（官方动作解读）

### 1. 结构体偏移首次移动（温和版偏移加固）

`SubscriptionData` 布局整体平移：

| 字段 | 0.5.x–0.6.0 | 0.7.0 |
|---|---|---|
| plan disc | `+0x30` | **`+0x40`** |
| status disc | `+0x32` | **`+0x42`** |
| trial 过期时间戳 | `+0x28` | **`+0x38`** |

LDRB 编码随之变化：`C8 CA 40 39` → **`C8 0A 41 39`**（imm12 = 0x42）。
⚠️ 教训：全段结构扫描的正则 `..(\x40\x39)` 只匹配 imm≤0x3F，且 Python 字节正则
`.` 不匹配 `0x0A`（`[X21,#0x42]` 的第二字节恰为 0x0A，整类指令被吞）。已修复为
2 字节 needle 搜索 + 全编码验证；此坑已记入方法论。

### 2. 门控拓扑收敛 + 域门重构

| 层 | 0.6.0 mac | 0.7.0 mac |
|---|---|---|
| L2 async | 4 实例 + 3 变体形态（pollfn/get_goal/hybrid）= 14 disc 点 | **3 实例 = 6 disc 点** |
| L3 async | 3 小 + 1 hybrid | **2 小**（hybrid 消失） |
| L1 Serialize | 2 函数 | **5 形态**（vec_u8 + value::Serializer + RawValueEmitter ×2 枚举） |
| 同步门 | is_pro 八胞胎 + 2 内联 + 2 融合 | **is_pro 三胞胎 + 2 域门 + 2 内联**（融合门消失） |
| **L4 事件布尔** | 无 | **store_subscription_state ×3 预计算 has_active_subscription** |
| 合计 | 40 | **33**（27 + 6） |

新架构要点：
- **域专属门**：`http_logging::SubscriptionGate::is_pro`（0x134）、
  `projects::SubscriptionGate::is_pro`（0x140）各自直接读 disc；
  `ChatEffects::is_pro` / `ToolApplication::is_pro` 的 poll 是
  `Context::is_pro` 的薄包装（补 Context 三胞胎即覆盖）。
- 两域门静态 caller=0（trait-object 间接调用），按既定原则照补。
- `builtin_tools::get_goal` 整体删除；pollfn 闭包形态消失；
  `piebald_service::SubscriptionError::to_error_code` 为错误码映射工具，非门，未动。
- None 检查语义不变（`==2`），全部保留。

错误字符串副本数从 8/9/4 降至 3/4/2——与实例收敛一致，非加密。

## 补丁表（27 处）

### L1 Serialize（5）

| # | VA | 原始 | 补丁 | 说明 |
|---|---|---|---|---|
| 1 | `0x1007FB0D0` | `08 00 40 39` | `28 00 80 52` | Plan vec_u8 → pro |
| 2 | `0x1007FB008` | `14 00 40 39` | `34 00 80 52` | Plan value_ser → MOV W20,#1 |
| 3 | `0x1007FB460` | `08 00 40 39` | `08 00 80 52` | Status vec_u8 → active |
| 4 | `0x1007FB23C` | `14 00 40 39` | `34 00 80 52` | Status value_ser → MOV W20,#0 |
| 5 | `0x1007FB394` | `09 00 40 39` | `09 00 80 52` | Status RawValueEmitter → MOV W9,#0 |

### L2 validate_subscription disc→active（6）

| 实例 | p1 | p2 | 原始编码 |
|---|---|---|---|
| #1 `0x1000D3CAC`（156 callers） | `0x1000D3FA8` | `0x1000D4068` | `C8 0A 41 39` |
| #2 `0x10055C5A0` | `0x10055C89C` | `0x10055C95C` | 同 |
| #3 `0x101639920` | `0x101639C1C` | `0x101639CDC` | 同 |

### L3 planCBZ→NOP（2）

| 实例 | CBZ VA | 原始 |
|---|---|---|
| #1 `0x1000D1F58`（80 callers） | `0x1000D20FC` | `68 00 00 34` |
| #2 `0x101638E9C` | `0x101639040` | `68 00 00 34` |

### 同步门（12）

Context::is_pro 三胞胎（0x138）：

| 克隆 | disc42 | CBZ |
|---|---|---|
| `0x1000D64E8` | `0x1000D6584` | `0x1000D6594` |
| `0x100569474` | `0x100569510` | `0x100569520` |
| `0x10163A2A8` | `0x10163A344` | `0x10163A354` |

disc: `A9 0A 41 39` → `09 00 80 52`；CBZ: `4A 01 00 34` → NOP。
（is_pro 的 past_due 返回 false，与 L2 相反，必须补成 active。）

域门 + 内联（8）：

| 宿主 | disc42 | CBZ | 原始 disc |
|---|---|---|---|
| http SubscriptionGate `0x101658970` | `0x101658A08` | `0x101658A18` | `A9 0A 41 39` |
| projects SubscriptionGate `0x101663B84` | `0x101663C58` | `0x101663C68` | `A9 0A 41 39` |
| 大 Context 函数 `0x1014B1360` 内嵌 | `0x1014B1790` | `0x1014B17A0` | `09 0B 41 39` |
| get_projects handler `0x100175D4C` 内嵌 | `0x100175FD8` | `0x100175FE8` | `E9 0A 41 39` |

（内联 disc 读寄存器各异，补丁统一 `09 00 80 52`；proj CBZ 为负位移 `CA FD FF 34`。）

## 防御性评估：0.7.0 vs 0.6.0

**首次出现实质性（但温和）的防御动作**：

| 维度 | 0.6.0 | 0.7.0 |
|---|---|---|
| 字符串加密 | ❌ | ❌ 依旧明文 |
| 偏移混淆 | ❌ | ⚠️ **+0x10 整体平移**（预警清单第 2 项落地） |
| 代码自检 | ❌ | ❌ 无指标串 |
| 符号剥离 | ❌ | ❌ 保留 |
| 门控架构 | 克隆扩张 | **收敛 + 域门重构**（采纳了报告 §8.2.3 减 patch 面的建议方向） |
| 服务端强制 | ❌ | ❌ 纯客户端 27 补丁即全解锁 |

解读：官方开始**响应报告建议**——先做最便宜的偏移平移 + 架构收敛，但字符串、
自检、服务端仍未动。门从 ~40 降到 27 处是双刃剑：攻击面变小，但我们的方法论
反而更快闭环（本轮普查用时显著低于 0.6.0）。

## 产物

| 文件 | 说明 |
|---|---|
| `Piebald_Patched_v0.7.0.app/` | patched bundle |
| `.../MacOS/piebald` | SHA256 `8b610a822e9c76206d78061c8715ce3a74a314352377c15f6ee5fa41dba26e8c` |
| `patch_piebald_070_macos.py` | 三模式 patcher（动态 fat 解析；x86 表位预留） |

构建链：ditto 复制 → patcher 27/27 零失配 → IDA↔磁盘交叉复核 27/27 →
bundle id → `ai.piebald.desktop.patched` → ad-hoc 重签（**显式路径，无 glob**）→ VALID。

## 待办

- [ ] 实机测试：登录 → 排队 / 继续回复 / 中断 / regenerate / Save&Regenerate / 订阅页
- [ ] x86_64 slice 二轮分析

## Round-2 修正（实机反馈驱动的关键发现）：第四层门 = 前端布尔预计算

**实机现象**：33 处前，所有后端门（L2/L3/is_pro/域门/内联）均已放行，但 UI 依然
锁定 Pro。根因：0.7.0 新增 `SubscriptionStateChangedEvent` 事件推送，其
`has_active_subscription` 布尔由 **`store_subscription_state`（3 个实例）在
事件构造时预计算**——从内部副本 `+0x98(plan)/+0x9A(status)` 读取（**不是**
`[Xn,#0x40/0x42]` 直接读），因此所有基于 disc 读取地址的扫描全部漏过。

布尔链语义（每实例同构）：
```
None → false（未登录，保留）
status==3 → false   ← NOP（past_due 不再否决）
plan==0  → false    ← NOP（basic 不再否决，免费账号死点）
trial → 过期比较（保留真实语义）
其他 → true @ …4CD4/…D294 (MOV W9,#1)
→ STRB [X8,#0x719] = has_active_subscription
```

**+6 处补丁**（B.EQ `80 01 00 54`→NOP、CBZ `4B 01 00 34`→NOP）：

| 实例 | status3 B.EQ | plan CBZ |
|---|---|---|
| store#1 `0x1000D4518` (0x181C) | `0x1000D46DC` | `0x1000D46E4` |
| store#2 `0x10055CE0C` (0x514) | `0x10055CF98` | `0x10055CFA0` |
| store#3 `0x1014B1360` (0x2520，兼有内联 is_pro) | `0x1014B1558` | `0x1014B1560` |

None 检查保留（未登录必须仍为 false——登录流铁律）。trial 过期语义保留。

**方法论新增**：0.7.0 起，普查必须增加"**预计算布尔链**"维度——事件推送架构下，
前端信任的是事件构造时的快照布尔，而非后端门的实时判定。检测特征：
`LDRB [Xn,#0x9A] + CMP #3 + B.EQ + LDRB [Xn,#0x98] + CBZ` 近距共现。
这解释了"防御性增强"的真实来源：不是门变硬，是**门的输出被缓存进事件**。

**最终补丁数：33 处**（27 + 6）。

## 与 Windows 侧交叉验证（0.6.2 / 0.6.3 报告对读）

时间线闭环——两个平台走的是同一条演化路径，错相位：

| 事件 | Windows | macOS |
|---|---|---|
| Status 枚举重构（新变体簇出现） | **0.6.2**（active/paused/blocked/usage_limited/budget_limited/…） | 0.7.0（新簇在 `0x10375A3E9` 相邻排列，但 JSON 序列化仍用旧名） |
| SubscriptionData 偏移 +0x10 | **0.6.3**（status +0x32→+0x42, plan +0x30→+0x40） | **0.7.0**（同款平移） |
| L1 序列化器形态 | 0.6.3 Status×2 | 0.7.0 五形态（vec_u8/value/RawValueEmitter） |
| 门控收敛 | 0.6.2（L2 8→6） | 0.7.0（L2 7形态→3实例） |

数值语义跨版本稳定（本版已验证）：
- L2 validate：disc==0 → Ok；==1 → trial 过期检查；==3 → Ok；其余 → genericSecurity
- is_pro：disc==3 → **false**（支付失败=非Pro，与 L2 相反）
- L1 Status case 0 → `"active"`（6 字符，指向 `0x103775063` 旧池；case 1 → `"trial"` 5 字符）
- None 判定 `==2` 不变

**方法论同步升级**（源自 Windows 0.6.3 教训，已在本次 mac 轮应用）：
新版本先做偏移指纹扫描再假设布局；旧偏移签名零命中时首先怀疑结构体漂移。

## 实测预警：上游 Send-now bug（与补丁无关）

Windows 0.6.2/0.6.3 三版本 100% 复现的上游 bug（mac 大概率同源）：
在生成（尤其工具调用）进行中排队消息后，点击 **"Send this queued message
now"** 可能报 `Failed to resolve parent: [bug] cannot walk forward from stale
hint`，该条排队消息永久卡死（只能删除重排）。根因是入队时持久化的 parent
hint 在树前进后失效——0.5.2 原版即存在，与 patch 无关（门在失败点之前且已通过）。

实测注意事项：
- **排队功能本身**（工具调用期间发送、自动送达）✅ 正常路径，请优先验证
- **Send now** 请在生成完全结束后再点（hint 新鲜、树稳定）
- 如遇 stale-hint 报错，属上游 bug，勿归因补丁；顺手可提交给官方复现步骤

## 免责声明

本文档仅用于授权红队评估与防御加固参考。请勿用于未经授权的软件破解。
