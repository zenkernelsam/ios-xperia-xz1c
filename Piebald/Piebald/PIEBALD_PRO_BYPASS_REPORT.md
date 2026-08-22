# Piebald v0.5.2 — Pro Subscription Bypass 完整技术报告

> **文档目的**：完整记录 Piebald macOS 客户端 Pro 订阅验证的逆向分析过程、三层绕过方案、patch 复现步骤，以及对应的防御性加固建议。供红队复现、Piebald 官方修复参考。
>
> **目标**：Piebald v0.5.2 (Desktop)，macOS Universal Binary
> **技术栈**：Rust (tokio async) + Tauri 2.x (WebKit IPC) + WorkOS 认证
> **成果**：24 处二进制 patch，三层验证全部绕过，Pro 功能（消息排队、继续回复、中断发送等）全量解锁
> **姊妹篇**：[Windows 版报告](./Piebald_Windows/PIEBALD_PRO_BYPASS_REPORT_WINDOWS.md)

---

## 目录

1. [目标概况](#1-目标概况)
2. [攻击面分析](#2-攻击面分析)
3. [核心数据结构](#3-核心数据结构)
4. [三层验证逻辑拆解](#4-三层验证逻辑拆解)
5. [Patch 方案总览](#5-patch-方案总览)
6. [完整复现步骤](#6-完整复现步骤)
7. [工具与脚本](#7-工具与脚本)
8. [防御性加固建议](#8-防御性加固建议)
9. [附录](#9-附录)

---

## 1. 目标概况

| 属性 | 值 |
|---|---|
| 应用名称 | Piebald |
| 版本 | 0.5.2 (Desktop) |
| 二进制类型 | Mach-O Universal Binary (x86_64 + arm64) |
| 文件大小 | ~379 MB (fat)，arm64 slice ~187 MB |
| Bundle ID | `ai.piebald.desktop` |
| 技术栈 | Rust (tokio async runtime) + Tauri 2.x (WebKit webview) |
| 认证方式 | WorkOS OAuth device flow (`client_01K8E83MX2QC7HEMRYQMAHS90W`) |
| 订阅 API | `https://api.piebald.ai/api/subscription` |
| 功能定位 | AI 编码助手客户端（聚合 Claude / OpenAI / Copilot / Google） |

**环境信息**：
- macOS 15.6.1 (24G90)，Apple Silicon (arm64)
- IDA Professional 9.2
- SIP disabled，可以 ad-hoc 重签

---

## 2. 攻击面分析

### 2.1 二进制结构

```
Fat header (cafebabe)
├── x86_64 slice    @ offset 0x4000     size 192,008,944
└── arm64 slice     @ offset 0xB704000  size 187,186,288
```

**关键**：`__TEXT` segment 的 `vmaddr = 0x100000000`，`fileoff = 0`。因此：

```
file_offset = ARM64_SLICE_OFFSET + (virtual_address - 0x100000000)
```

### 2.2 架构识别

通过函数名（Rust mangling）快速识别技术栈：

```
__RNCNvMs0_..._7backend7context7Context21validate_subscription0...
```

- `backend::context::Context::validate_subscription`
- `backend::services::subscription::SubscriptionService`
- `backend::services::workos_auth::manager::WorkOsAuthManager`
- `backend::api::subscription::get_subscription`

这些符号表明订阅验证逻辑全部在**客户端 Rust 二进制**中实现。

### 2.3 订阅数据流

```
┌─────────────┐   HTTPS    ┌──────────────────┐
│ api.piebald │ ─────────► │ SubscriptionService │
│    .ai      │            │  .get_subscription  │
└─────────────┘            └────────┬─────────┘
                                    │ Result<SubscriptionData, SubscriptionError>
                                    ▼
                        ┌──────────────────────┐
                        │ Context::            │
                        │ store_subscription_  │
                        │ state                │
                        └──────────┬───────────┘
                                   │ 写入 RwLock 共享状态
                                   ▼
                        ┌──────────────────────┐
                        │ Context::            │
                        │ subscription_state   │  ← 读取共享状态
                        └──────────┬───────────┘
                                   │
              ┌────────────────────┼────────────────────┐
              ▼                    ▼                    ▼
    ┌─────────────────┐  ┌─────────────────┐  ┌─────────────────┐
    │ Context::       │  │ Context::       │  │ Tauri IPC:      │
    │ validate_       │  │ validate_       │  │ get_subscription│
    │ subscription    │  │ pro_plan        │  │ → 前端 JS       │
    └─────────────────┘  └─────────────────┘  └─────────────────┘
```

**三条检查路径全部在本地**——这是根本弱点。

---

## 3. 核心数据结构

### 3.1 `SubscriptionStatus` enum

通过反编译 `SubscriptionStatus::Serialize` (`0x100C00648`) 获取 variant 名称：

| Discriminant | JSON 值 | validate_subscription 行为 |
|---|---|---|
| 0 | `active` | ✅ 直接通过 |
| 1 | `trial` | ⏱ 检查试用到期时间 |
| 2 | `canceled` | ❌ genericSecurity |
| 3 | `past_due` | ✅ 直接通过 |
| 4 | `paused` | ❌ genericSecurity |
| 5+ | `trialing` | ❌ genericSecurity |

### 3.2 `PlanType` enum

通过反编译 `PlanType::Serialize` (`0x100C004E0`)：

| Discriminant | JSON 值 | 含义 |
|---|---|---|
| 0 | `basic` | 免费 |
| 1 | `pro` | **付费** |
| 2 | `ultra` | 最高级 |

### 3.3 `SubscriptionData` 结构体（6 字段）

**关键内存偏移**（通过反编译 + disasm 确认的实际读取位置）：
- **plan discriminant** = `struct + 0x30`（48）— 由 `LDRB W8, [X22, #0x30]` 读取
- **status discriminant** = `struct + 0x32`（50）— 由 `LDRB W8, [X22, #0x32]` 读取
- **Option None discriminant** = `struct + 0x00`（0）— 由 `LDR X9, [X22]; CMP X9, #2` 判定

---

## 4. 三层验证逻辑拆解

### 4.1 第一层：Serialize（前端 IPC 展示层）

`GetSubscriptionResponse::body` (`0x100CE1888`) 构建 JSON：
```json
{"subscription": {"status": "...", "plan": "...", ...}}
```

调用链：
```
GetSubscriptionResponse::body
  └─ SubscriptionData::Serialize
       ├─ PlanType::Serialize         (0x100C004E0)
       └─ SubscriptionStatus::Serialize (0x100C00648)
```

**弱点**：Serialize 函数直接读取结构体内的 discriminant byte，没有对值做合法性校验。改掉读取指令即可固定输出。

### 4.2 第二层：`validate_subscription`（订阅有效性）

函数 `0x10053074c`（另有 3 个 monomorphized 实例 `0x1006D3130`、`0x10191055C`、`0x101F43868`，每个实例有 2 条 poll 路径）。

逻辑：
```rust
async fn validate_subscription(&self) -> Result<(), SubscriptionError> {
    let state = self.subscription_state().await?;   // RwLock 读
    match state {
        None => Err(SubscriptionError::NoSubscription),  // ← None check (CMP #2)
        Some(s) => match s.status {
            Status::Active   => Ok(()),
            Status::PastDue  => Ok(()),
            Status::Trial    => if expired { Err(TrialExpired) } else { Ok(()) },
            _ => Err(GenericSecurity),                     // ← discriminant check
        }
    }
}
```

**弱点**：
1. **None check**：`LDR X9,[X22]; CMP X9,#2; B.NE` — 当订阅数据为 None 时报错。
2. **Discriminant check**：`LDRB W8,[X22,#0x32]; CBZ` — 读取 status 字节做分支。改成 `MOV W8,#0` 后永远走 active 分支。

### 4.3 第三层：`validate_pro_plan`（Pro 功能门控）

函数 `0x10052F4F8`（副本 `0x1006D2014`，大实例 `0x101684E64`）。

```rust
async fn validate_pro_plan(&self) -> Result<(), String> {
    self.validate_subscription().await?;          // 先过第二层
    let state = self.subscription_state().await?;
    match state {
        None => Err("No active subscription"),    // ← None check (B.NE)
        Some(s) => {
            if s.status == PastDue { Err("paymentFailed") }
            if s.plan == PlanType::Basic {         // ← plan check (CBZ)
                Err("Only available on the Pro plan")
            } else { Ok(()) }
        }
    }
}
```

**弱点**：
1. **None check**：`B.NE` 条件分支可改成无条件 `B`，跳过错误路径。
2. **Plan check**：`CBZ W8, error`（plan==0 basic 时报错）可直接 NOP，永远 fall-through 到成功。

**此函数被 69+ 个 Tauri command handler 调用**（`get_command_handler`），是所有 Pro 功能（消息排队、继续回复、中断、regenerate 等）的统一门控。

---

## 5. Patch 方案总览

### 5.1 分层汇总

| 层 | 目的 | Patch 数 | 效果 |
|---|---|---|---|
| L1 | Serialize 固定输出 | 2 | 前端 IPC 永远看到 active + pro |
| L2 | validate_subscription 放行 | 16 | 订阅有效性检查永远通过 |
| L3 | validate_pro_plan 放行 | 6 | Pro 功能门控全部通过 |
| **合计** | | **24** | Pro 全量解锁 |

### 5.2 完整 Patch 表（24 处）

> 所有 patch 均为 **4 字节 ARM64 指令替换**。`VA` 为 arm64 slice 内的虚拟地址；文件偏移 = `0xB704000 + (VA - 0x100000000)`。

#### L1 — Serialize（2 处）

| # | VA | 原始指令 (hex) | 补丁指令 (hex) | 说明 |
|---|---|---|---|---|
| 1 | `0x100C00654` | `08 00 40 39` (LDRB W8,[X0]) | `08 00 80 52` (MOV W8,#0) | status 永远序列化为 `active` |
| 2 | `0x100C004EC` | `08 00 40 39` (LDRB W8,[X0]) | `28 00 80 52` (MOV W8,#1) | plan 永远序列化为 `pro` |

#### L2 — validate_subscription 实例映射

| 实例 | 地址 | Poll Path 1 (Disc) | Poll Path 2 (Disc) | None Check 1 | None Check 2 |
|---|---|---|---|---|---|
| inst1 | `0x10053074C` | `0x100530A50` | `0x100530B3C` | `0x10053090C` | `0x1005309D8` |
| inst2 | `0x1006D3130` | `0x1006D3434` | `0x1006D3520` | `0x1006D32F0` | `0x1006D33BC` |
| inst3 | `0x10191055C` | `0x101910860` | `0x10191094C` | `0x10191071C` | `0x1019107E8` |
| inst4 | `0x101F43868` | `0x101F43B6C` | `0x101F43C58` | `0x101F43A28` | `0x101F43AF4` |

**Disc 补丁（8 处）**：`C8 CA 40 39` (LDRB W8,[X22,#0x32]) → `08 00 80 52` (MOV W8,#0)

**None 补丁（8 处）**：`3F 09 00 F1` (CMP X9,#2) → `3F FD 03 F1` (CMP X9,#0xFF)

> ⚠️ `CMP X9,#0xFF` 是合法编码（imm12 无符号范围 0-4095）。**不要**试图 patch CMP 本身为 `MOV`，因为后面的 `B.NE` 依赖 flag。

#### L3 — validate_pro_plan 实例映射

| 实例 | 地址 | None Check (B.NE) | Plan Check (CBZ) |
|---|---|---|---|
| inst1 | `0x10052F4F8` | `0x10052F5F8` | `0x10052F6A0` |
| inst1c | `0x1006D2014` | `0x1006D2114` | `0x1006D21BC` |
| inst2 | `0x101684E64` | `0x101685464` | `0x10168550C` |

**None 补丁（3 处）**：`81 02 00 54` (B.NE) → `14 00 00 14` (B unconditional)

**Plan 补丁（3 处）**：`68 00 00 34` (CBZ W8,target) → `1F 20 03 D5` (NOP)

### 5.3 ARM64 指令编码速查

| 指令 | 字节 (LE) | 说明 |
|---|---|---|
| `MOV W8, #0` | `08 00 80 52` | MOVZ W8, #0 |
| `MOV W8, #1` | `28 00 80 52` | MOVZ W8, #1 |
| `NOP` | `1F 20 03 D5` | 空操作 |
| `CMP X9, #0xFF` | `3F FD 03 F1` | SUBS XZR, X9, #0xFF |
| `B <target>` | `14 00 00 14` | 无条件跳转 |

---

## 6. 完整复现步骤

### 6.1 环境准备

```bash
# 需要：原始 Piebald.app，IDAPython 或可直接编辑二进制的 Python 3
cd /path/to/Piebald
cp Piebald.app/Contents/MacOS/piebald Piebald.app/Contents/MacOS/piebald.orig
```

### 6.2 方式 A：自动化脚本（推荐）

```bash
# 应用补丁 + 重签
python3 patch_piebald.py --sign

# 仅验证已有补丁
python3 patch_piebald.py --verify

# 预览不写入
python3 patch_piebald.py --dry-run
```

脚本特性：
- 自动处理 fat binary 的 arm64 slice 偏移（`0xB704000`）
- 逐 patch 校验原始字节，防止误 patch 已修改/不同版本的二进制
- 计算并对比 SHA256（原始 `65a7bc9f56c17488e255b39dfd3c82d0fb6b4f754e1602f0f542d2699090c89d`）
- `--sign` 自动执行 `xattr -cr` + `codesign --force --deep --sign - --options runtime`

### 6.3 方式 B：IDA 手动 patch

1. IDA 打开 `piebald`（arm64 slice）
2. 对 24 个地址依次 `Edit → Patch program → Change byte`
3. 或使用 IDAPython：`ida_bytes.patch_byte(va, byte)`（按小端 4 字节写入）
4. `File → Produce file → Create DIF file` 或 `idb_save`
5. 用 `patch_piebald.py` 将补丁应用到磁盘二进制

### 6.4 签名与 Gatekeeper 绕过

```bash
cd /path/to/Piebald

# 1. 清除 quarantine（Safari 下载的 app 才有此标记）
xattr -cr Piebald.app

# 2. ad-hoc 重签（需要 runtime flag 以匹配 hardened runtime）
codesign --force --deep --sign - --options runtime Piebald.app

# 3. 验证
codesign --verify --strict Piebald.app
```

**常见问题**：
- 提示 "已损坏"：是 quarantine 未清 / 签名失效，执行上述 1-2 步。
- 提示 "无法验证开发者"：正常，ad-hoc 签名无 TeamID。右键 → 打开，或 `open` 命令。
- 闪退 `SIGILL (EXC_BAD_INSTRUCTION)`：说明某处 patch 编码非法（如 `CMP` 用错 imm），对照 5.3 速查表修正。

### 6.5 单实例冲突处理

两个 Piebald 副本共享 bundle ID 时，Tauri single-instance 插件会用 Unix socket 互斥：

```
/tmp/ai_piebald_desktop_si.sock
```

**方案**：修改 patched 副本的 `Info.plist`：
```bash
/usr/libexec/PlistBuddy -c "Set :CFBundleIdentifier ai.piebald.desktop.patched" \
  Piebald.app/Contents/Info.plist
```
然后重新签名（socket 名由运行时 bundle ID 生成，改 ID 即改 socket 名）。

---

## 7. 工具与脚本

| 文件 | 用途 |
|---|---|
| `patch_piebald.py` | 一键应用 24 处补丁 + 验证 + 重签 |
| `piebald.orig` | 原始未修改二进制（SHA256 `65a7...c89d`） |
| `piebald.i64` | IDA 数据库（含全部注释与 patch 记录） |

---

## 8. 防御性加固建议

> 以下建议按优先级排列。核心原则：**不要把授权决策放在客户端**。

### 8.1 【最高优先】服务端强制执行（根本修复）

**现状**：`api.piebald.ai/api/subscription` 只是数据源。客户端拿到数据后本地判定，导致任何客户端补丁都能绕过。

**建议**：
1. **API 层鉴权**：每个 Pro 功能请求（消息排队、继续回复、中断等）由服务端校验用户 plan，返回 `403` 而非客户端拦截。
2. **能力清单下发**：服务端下发当前 plan 可用的功能列表（feature flags），客户端只做展示不做判定。
3. **签名响应**：订阅响应加服务端签名（如 Ed25519），客户端验签后缓存，防止篡改。

### 8.2 关键校验函数加完整性保护

**现状**：`validate_subscription` / `validate_pro_plan` 是纯函数式分支，直接 patch 即绕过。

**建议**：
1. **控制流完整性 (CFI)**：对关键校验函数启用 LLVM CFI，使非法跳转（如把 `B.NE` 改 `B`）在运行时崩溃。
2. **代码哈希自检**：启动时对 `validate_*` 函数所在页计算哈希，与硬编码值比对，不匹配则拒绝启动。
3. **多实例交叉验证**：当前 4 个 monomorphized 实例是重复代码。改为单一集中校验，减少 patch 面。

### 8.3 关键字符串与数据结构加固

**现状**：`"No active subscription"`、`"Only available on the Pro plan"` 等明文字符串直接暴露逻辑位置，xref 一追一个准。

**建议**：
1. **字符串加密**：对错误消息做启动时解密（XOR / AES），避免明文静态定位。
2. **混淆 discriminant 布局**：`plan`/`status` 字节加偏移混淆或运行时重排，让固定 offset 的 patch 失效。
3. **数据结构加版本/magic**：结构体头部加 magic 字段，校验失败视为损坏。

### 8.4 反调试与完整性检测

1. **Sentry 报警**：客户端已集成 Sentry，可在检测到可疑 patch（哈希不符）时上报。
2. **启动完整性校验**：参考 8.2.2，将校验扩展到整个 `__TEXT` 段。
3. **定期服务端回连验证**：`ensure_periodic_subscription_check` 已有，改为服务端主动推送吊销。

### 8.5 加固后的残余风险

即使完成上述加固，**Tauri/WebKit 架构下前端 JS 仍可被修改**（资源嵌入二进制）。建议：
- 前端资源做完整性校验（SRI / 数字签名）
- 敏感功能逻辑保留在 Rust 后端，避免纯 JS 门控
- 使用 `tauri-plugin-stronghold` 或 Keychain 存储会话，防止本地状态注入

---

## 9. 附录

### 9.1 关键函数地址速查

| 函数 | 地址 (arm64) | 大小 | 说明 |
|---|---|---|---|
| `SubscriptionStatus::Serialize` | `0x100C00648` | 0x160 | status → JSON |
| `PlanType::Serialize` | `0x100C004E0` | 0x110 | plan → JSON |
| `SubscriptionData::Serialize` | `0x100C00B8C` | 0x24C | 整个订阅结构序列化 |
| `validate_subscription` (inst1) | `0x10053074C` | 0x690 | 订阅有效性（主实例） |
| `subscription_state` | `0x10052FB7C` | 0x1BC | 读取共享订阅状态 |
| `validate_pro_plan` (inst1) | `0x10052F4F8` | 0x268 | Pro 门控（小实例） |
| `validate_pro_plan` (inst2) | `0x101684E64` | 0x8DC | Pro 门控（大实例，带缓存） |
| `store_subscription_state` | `0x1005311B8` | 0x4B4 | 持久化订阅状态 |
| `GetSubscriptionResponse::body` | `0x100CE1888` | 0x1E8 | IPC 响应序列化 |

### 9.2 关键字符串与地址

| 字符串 | 地址 | 所属 |
|---|---|---|
| `No active subscription` | `0x1037DBF58` | validate_pro_plan 错误 |
| `Only available on the Pro plan` | `0x1037DBF6E` | validate_pro_plan 错误 |
| `subscription.errors.paymentFailed` | `0x1037DBF8C` | validate_pro_plan 错误 |
| `subscription.errors.noSubscription` | `0x1037DFD59` | validate_subscription 错误 |
| `subscription.errors.trialExpired` | `0x1037DFD7B` | validate_subscription 错误 |
| `subscription.errors.genericSecurity` | `0x1037DFD9B` | validate_subscription 错误 |
| `has_active_subscription` | `0x1037F570A` | 前端字段 |
| `api.piebald.ai` | `0x106D589FF` | 订阅 API |

### 9.3 验证清单

Patch 完成后，应用内验证以下 Pro 功能：

- [ ] 聊天中"继续回复"可用
- [ ] 消息排队可用
- [ ] 生成中"中断发送"可用
- [ ] 重新生成 (regenerate) 可用
- [ ] 订阅页显示 Pro/Ultra 状态
- [ ] 重启应用后功能保持

### 9.4 免责声明

本文档仅用于安全研究与防御加固参考。请勿用于未经授权的软件破解。测试应在获得授权的环境中进行。
