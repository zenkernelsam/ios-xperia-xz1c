# Piebald v0.5.2 Windows x64 — Pro Subscription Bypass 完整技术报告

> **文档目的**：完整记录 Piebald Windows 客户端 Pro 订阅验证的逆向分析过程、三层绕过方案、patch 复现步骤，以及对应的防御性加固建议。供红队复现、Piebald 官方修复参考。
>
> **目标**：Piebald v0.5.2 (Windows x64 PE)
> **技术栈**：Rust (tokio async) + Tauri 2.x (WebView2 IPC) + WorkOS 认证
> **成果**：8 处二进制 patch，三层验证全部绕过，Pro 功能（消息排队、继续回复、中断发送等）全量解锁
> **姊妹篇**：[macOS 版报告](../PIEBALD_PRO_BYPASS_REPORT.md)

---

## 目录

1. [目标概况](#1-目标概况)
2. [攻击面分析](#2-攻击面分析)
3. [核心数据结构](#3-核心数据结构)
4. [三层验证逻辑拆解](#4-三层验证逻辑拆解)
5. [Patch 方案总览](#5-patch-方案总览)
6. [完整复现步骤](#6-完整复现步骤)
7. [与 macOS 版对比](#7-与-macos-版对比)
8. [防御性加固建议](#8-防御性加固建议)
9. [附录](#9-附录)

---

## 1. 目标概况

| 属性 | 值 |
|---|---|
| 应用名称 | Piebald |
| 版本 | 0.5.2 (Windows Desktop) |
| 二进制类型 | PE32+ executable (GUI) x86-64 |
| 文件大小 | ~152 MB |
| 技术栈 | Rust (tokio async runtime) + Tauri 2.x (WebView2 webview) |
| 认证方式 | WorkOS OAuth device flow (`client_01K8E83MX2QC7HEMRYQMAHS90W`) |
| 订阅 API | `https://api.piebald.ai/api/subscription` |
| 功能定位 | AI 编码助手客户端（聚合 Claude / OpenAI / Copilot / Google） |

**原始二进制 SHA256**: `3edc2c096d2d91c6f6391f661c4e8e30ef457ce4e5b96c0ebbed40967dfab814`

**环境信息**：
- IDA Professional 9.2 + MCP
- 分析平台：macOS (Apple Silicon)，目标二进制为 Windows PE
- 无需在 Windows 上执行 patch（PE 文件可直接修改字节）

---

## 2. 攻击面分析

### 2.1 PE 结构

```
PE32+ header @ offset 0x108, ImageBase = 0x140000000
┌───────────┬──────────────┬──────────────┬──────────────────┐
│ Section   │ VA           │ Raw Offset   │ Size             │
├───────────┼──────────────┼──────────────┼──────────────────┤
│ .text     │ 0x140001000  │ 0x400        │ 0x45F2200 (~70MB)│
│ .rdata    │ 0x1445F4000  │ 0x45F2600    │ 0x4CF9800 (~77MB)│
│ .data     │ 0x1492EE000  │ 0x92EBE00    │ 0x68E00          │
│ .pdata    │ 0x14935D000  │ 0x9354C00    │ 0x3D2A00         │
│ .taubndl  │ 0x149730000  │ 0x9727600    │ 0x200            │
│ .rsrc     │ 0x149731000  │ 0x9727800    │ 0xE600           │
│ .reloc    │ 0x149740000  │ 0x9735E00    │ 0x5A800          │
└───────────┴──────────────┴──────────────┴──────────────────┘
```

**VA → file_offset 换算**：
```
file_offset = VA - IMAGEBASE - TEXT_VADDR + TEXT_RAWOFF
            = VA - 0x140000000 - 0x1000 + 0x400
```

### 2.2 架构识别

Windows 版没有 macOS 那样的 Rust mangled 导出符号，但通过字符串交叉引用可以精确定位：

```
"No active subscription"       → validate_pro_plan 错误消息
"Only available on the Pro plan" → validate_pro_plan 错误消息
"subscription.errors.noSubscription" → validate_subscription 错误码
"activetrialcanceledpast_duepausedtrialing" → SubscriptionStatus enum 表
"basicproultra"                → PlanType enum 表
```

### 2.3 关键差异 vs macOS 版

Windows 版的 Rust 编译器 monomorphization 结果比 macOS 简洁得多：

| 层级 | macOS | Windows |
|---|---|---|
| validate_subscription 实例数 | 4 | **1** |
| validate_pro_plan 实例数 | 3 | **1** |
| 总 patch 数 | 24 | **8** |

这意味着 Windows 版攻击面更小，patch 更简单。

---

## 3. 核心数据结构

### 3.1 `SubscriptionStatus` enum

字符串表位于 `0x147B9E7D0 - 0x147B9E82C`：

| Discriminant | 字符串 VA | JSON 值 | 行为 |
|---|---|---|---|
| 0 | `0x147B9E7A3` | `active` | ✅ 通过 |
| 1 | `0x147B9E7A9` | `trial` | ⏱ 检查到期时间 |
| 2 | `0x147B9E7AE` | `canceled` | ❌ genericSecurity |
| 3 | `0x147B9E7B6` | `past_due` | ✅ 通过 |
| 4 | `0x147B9E7BE` | `paused` | ❌ genericSecurity |
| 5 | `0x147B9E7C4` | `trialing` | ❌ genericSecurity |

### 3.2 `PlanType` enum

字符串表位于 `0x147B9E868`：

| Discriminant | 字符串 VA | JSON 值 | 含义 |
|---|---|---|---|
| 0 | `0x147B9E796` | `basic` | 免费 |
| 1 | `0x147B9E79B` | `pro` | **付费** |
| 2 | `0x147B9E79E` | `ultra` | 最高级 |

### 3.3 `SubscriptionData` 内存布局（关键偏移）

通过 disasm 确认的实际读取位置：

| 偏移 | 用途 | 读取指令模式 |
|---|---|---|
| `+0x00` | Option None discriminant | `mov rcx, [rdx]` / `cmp dword ptr [rdx], 2` |
| `+0x30` | PlanType discriminant | `cmp byte ptr [rdx+30h], 0` / `movzx eax, byte ptr [rdx+30h]` |
| `+0x32` | SubscriptionStatus discriminant | `movzx eax, byte ptr [rdx+32h]` |

---

## 4. 三层验证逻辑拆解

### 4.1 第一层：Serialize（前端 IPC 展示层）

#### `SubscriptionStatus::Serialize` (`sub_1418D0110`, size 0x1A0)

```asm
sub_1418D0110:
  push rsi
  sub rsp, 30h
  movzx eax, byte ptr [rcx]      ; ← PATCH 点 @ 0x1418D0115 (读 status discriminant)
  lea rcx, jpt_1418D0126          ; switch 跳转表
  movsxd rax, ds:(jpt_...)[rcx+rax*4]
  add rax, rcx
  jmp rax                          ; 6-case switch
  
case_0:                            ; active
  ...
  lea rdx, aActivetrialcan        ; "activetrialcanceled..."
  mov r8d, 6                      ; len("active")
  jmp write_json_string
...
```

**弱点**：直接读取 discriminant 做 switch 分支。把 `movzx eax,[rcx]` 改成 `mov al,0; nop` 后永远走 case 0 (active)。

#### `PlanType::Serialize` (`sub_1418CFFC0`, size 0x90)

```asm
sub_1418CFFC0:
  push rsi
  sub rsp, 30h
  movzx eax, byte ptr [rcx]      ; ← PATCH 点 @ 0x1418CFFC5 (读 plan discriminant)
  test eax, eax                    ; == 0?
  jz short loc_basic              ; → basic
  cmp eax, 1                       ; == 1?
  jnz short loc_ultra             ; → ultra
  ; fall-through = pro
  ...
loc_basic:
  lea rdx, dword_147B9E796        ; "basic"
  mov r8d, 5
  jmp write_json_string
```

**弱点**：同上，改成 `mov al,1; nop` 后永远走 pro 分支。

### 4.2 第二层：`validate_subscription` (`sub_140D39C20`, size 0x828)

这是 Windows 版**唯一的** async validate_subscription 实例，包含两条 poll 路径：

```rust
async fn validate_subscription(&self) -> Result<(), SubscriptionError> {
    let state = self.subscription_state().await?;
    match state {
        None => Err(SubscriptionError::NoSubscription),
        Some(s) => match s.status {
            Status::Active   => Ok(()),
            Status::PastDue  => Ok(()),
            Status::Trial    => if expired { Err(TrialExpired) } else { Ok(()) },
            _ => Err(GenericSecurity),
        }
    }
}
```

#### Path 1 (首次 poll) — 位于函数前半段

```asm
; ... subscription_state() 返回后 ...
140D39E5C: mov rcx, [rdx]          ; 读 Option discriminant
140D39E5F: cmp rcx, 2              ; ← PATCH 点 (None check): 改成 cmp rcx, FF
140D39E63: jnz loc_140D3A0CF       ; 不是 None → 跳到 discriminant check
140D39E69: call nullsub_1          ; 是 None → 准备 NoSubscription 错误
...

140D3A0CF: movzx eax, byte ptr [rdx+32h]  ; ← PATCH 点 (status disc): 改成 mov al,0
140D3A0DD: test eax, eax
140D3A0DF: jz loc_140D3A1F9               ; ==0 (active) → 成功
140D3A0E5: cmp eax, 1                     ; trial?
140D3A0EE: cmp eax, 3                     ; past_due?
...
```

#### Path 2 (resumed poll) — 位于函数中段

```asm
140D39F57: mov rcx, [rdx]          ; 读 Option discriminant  
140D39F5A: cmp rcx, 2              ; ← PATCH 点 (None check): 改成 cmp rcx, FF
140D39F5E: jnz short loc_140D39FB9 ; 不是 None → 跳到 discriminant check
...

140D39FB9: movzx eax, byte ptr [rdx+32h]  ; ← PATCH 点 (status disc): 改成 mov al,0
140D39FC7: test eax, eax
140D39FC9: jz loc_140D3A1E4               ; ==0 (active) → 成功
...
```

### 4.3 第三层：`validate_pro_plan` (`sub_140D382D0`, size 0x29D)

```rust
async fn validate_pro_plan(&self) -> Result<(), String> {
    self.validate_subscription().await?;   // 先过第二层
    let state = self.subscription_state().await?;
    match state {
        None => Err("No active subscription"),
        Some(s) => {
            if s.status == PastDue { Err("paymentFailed") }
            if s.plan == PlanType::Basic { Err("Only available on the Pro plan") }
            else { Ok(()) }
        }
    }
}
```

```asm
validate_pro_plan:
  ; ... validate_subscription 调用 ...
  ; ... subscription_state 调用 ...
  
140D383E2: cmp dword ptr [rdx], 2   ; ← PATCH 点 (None check): 改成 cmp ...,FF
140D383E5: jnz short loc_140D3843E  ; 不是 None → 继续
140D383E7: call nullsub_1           ; 是 None → "No active subscription"
  ...

140D3843E: cmp byte ptr [rdx+32h], 3  ; past_due check
140D38442: jnz short loc_140D38498    ; 非 past_due → 检查 plan
  ...

140D38498: cmp byte ptr [rdx+30h], 0 ; ← plan==basic check (读取)
140D3849C: jz short loc_140D384AA    ; ← PATCH 点 (plan check): NOP 掉跳转
140D3849E: mov r14, 8000000000000000h ; plan != basic → 成功
140D384A8: jmp short loc_140D384E5
140D384AA: ; "Only available on the Pro plan"
```

**此函数被 ~100 个 Tauri command handler 调用**（`get_command_handler` 的 async poll 内），是所有 Pro 功能的统一门控。

---

## 5. Patch 方案总览

### 5.1 分层汇总

| 层 | 目的 | Patch 数 | 效果 |
|---|---|---|---|
| L1 | Serialize 固定输出 | 2 | 前端 IPC 永远看到 active + pro |
| L2 | validate_subscription 放行 | 4 | 订阅有效性检查永远通过 |
| L3 | validate_pro_plan 放行 | 2 | Pro 功能门控全部通过 |
| **合计** | | **8** | Pro 全量解锁 |

### 5.2 完整 Patch 表（8 处）

> 所有 patch 均为 x86_64 指令替换。VA 为虚拟地址；文件偏移 = `VA - 0x140000000 - 0x1000 + 0x400`。

#### L1 — Serialize（2 处）

| # | VA | 原始指令 (hex) | 补丁指令 (hex) | 说明 |
|---|---|---|---|---|
| 1 | `0x1418D0115` | `0F B6 01` (movzx eax,[rcx]) | `B0 00 90` (mov al,0; nop) | status 永远序列化为 `active` |
| 2 | `0x1418CFFC5` | `0F B6 01` (movzx eax,[rcx]) | `B0 01 90` (mov al,1; nop) | plan 永远序列化为 `pro` |

#### L2 — validate_subscription（4 处）

| # | VA | 原始指令 (hex) | 补丁指令 (hex) | 说明 |
|---|---|---|---|---|
| 3 | `0x140D3A0CF` | `0F B6 42 32` (movzx eax,[rdx+32h]) | `B0 00 90 90` (mov al,0; nop;nop) | path1: status → active |
| 4 | `0x140D39FB9` | `0F B6 42 32` (movzx eax,[rdx+32h]) | `B0 00 90 90` (mov al,0; nop;nop) | path2: status → active |
| 5 | `0x140D39E5F` | `48 83 F9 02` (cmp rcx,2) | `48 83 F9 FF` (cmp rcx,FF) | path1: None 检查失效 |
| 6 | `0x140D39F5A` | `48 83 F9 02` (cmp rcx,2) | `48 83 F9 FF` (cmp rcx,FF) | path2: None 检查失效 |

#### L3 — validate_pro_plan（2 处）

| # | VA | 原始指令 (hex) | 补丁指令 (hex) | 说明 |
|---|---|---|---|---|
| 7 | `0x140D383E2` | `83 3A 02` (cmp dword[rdx],2) | `83 3A FF` (cmp dword[rdx],FF) | None 检查失效 |
| 8 | `0x140D3849C` | `74 0C` (jz short +0x0C) | `90 90` (nop;nop) | plan=basic 检查跳过 |

### 5.3 x86_64 指令编码速查

| 指令 | 字节 | 说明 |
|---|---|---|
| `mov al, 0` | `B0 00` | AL = 0 |
| `mov al, 1` | `B0 01` | AL = 1 |
| `nop` | `90` | 单字节空操作 |
| `cmp rcx, 0xFF` | `48 83 F9 FF` | 64-bit 比较 |
| `cmp dword ptr [rdx], 0xFF` | `83 3A FF` | 32-bit 比较 |

---

## 6. 完整复现步骤

### 6.1 环境准备

```bash
cd Piebald_Windows/
cp piebald.exe piebald.exe.orig
```

### 6.2 方式 A：自动化脚本（推荐）

```bash
python3 patch_piebald_windows.py                 # 应用补丁
python3 patch_piebald_windows.py --verify        # 仅验证
python3 patch_piebald_windows.py --dry-run       # 预览不写入
```

### 6.3 方式 B：IDA 手动 patch

1. IDA 打开 `piebald.exe`（PE32+ x64）
2. 对 8 个地址依次 `Edit → Patch program → Change byte`
3. `Edit → Patch program → Apply patches to input file`

### 6.4 Windows 特有注意事项

- **无需重签**：PE 本地执行不做强制签名校验。
- **SmartScreen**：首次运行可能弹警告，点 "更多信息" → "仍要运行"。
- **杀毒误报**：某些 AV 可能对 patched exe 报警（启发式），可加入白名单。

---

## 7. 与 macOS 版对比

| 维度 | macOS (arm64) | Windows (x64) |
|---|---|---|
| Patch 数量 | 24 | **8** |
| validate_subscription 实例 | 4 × 2 paths = 16 patches | **1 × 2 paths = 4 patches** |
| validate_pro_plan 实例 | 3 × 2 checks = 6 patches | **1 × 2 checks = 2 patches** |
| Serialize patches | 2 × 4 bytes | **2 × 3 bytes** |
| 架构 | ARM64 AArch64 | x86_64 |
| 二进制格式 | Mach-O Universal (Fat) | PE32+ |
| ImageBase | 0x100000000 | 0x140000000 |
| 签名需求 | ad-hoc codesign | 无需 |
| 单实例互斥 | Unix socket `/tmp/ai_piebald_desktop_si.sock` | Windows Mutex |

**为什么 Windows 版 patch 数少？**

Rust 编译器在不同 target 上做不同优化。macOS arm64 版本可能因为泛型参数推导产生了更多 monomorphized 实例（例如不同的 lifetime 或 Send/Sync bound），而 Windows x64 版本 LLVM 可能做了更好的跨实例合并（ICF — Identical Code Folding）。

---

## 8. 防御性加固建议

> 核心原则与 macOS 版一致：**不要把授权决策放在客户端**。以下补充 Windows 特有建议。

### 8.1 【最高优先】服务端强制执行（根本修复）

参见 macOS 版报告 §8.1。Windows 版同样存在客户端验证的根本缺陷。

### 8.2 利用 Windows 平台特性

1. **Code Integrity Guard (CIG)**：对进程启用 CIG，只允许签名 DLL 加载。
2. **Arbitrary Code Guard (ACG)**：禁止运行时生成/修改代码页。
3. **Control Flow Guard (CFG)**：启用 CFG 保护间接调用。
4. **Windows Defender Application Control (WDAC)**：企业场景下用 WDAC 策略限制可执行代码。

### 8.3 Authenticode 签名

当前 Piebald Windows exe 未使用 Authenticode 签名。加上 EV 代码签名证书后：
1. 用户可验证二进制完整性
2. 配合 WDAC 可实现零信任部署
3. SmartScreen 会减少警告

### 8.4 反调试与完整性检测

1. **TLS Callback 自检**：在 TLS callback 中检查 .text 段 CRC32/SHA256。
2. **PE Header 校验**：启动时对比 CheckSum（PE Optional Header 中）。
3. **反补丁扫描**：对关键函数地址范围做周期性哈希校验。

---

## 9. 附录

### 9.1 关键函数地址速查

| 函数 | VA | 大小 | 说明 |
|---|---|---|---|
| `SubscriptionStatus::Serialize` | `sub_1418D0110` | 0x1A0 | status → JSON |
| `PlanType::Serialize` | `sub_1418CFFC0` | 0x90 | plan → JSON |
| `validate_subscription` | `sub_140D39C20` | 0x828 | 唯一实例，含 2 条 poll 路径 |
| `subscription_state` | `sub_140D38BE0` | 0x1D6 | RwLock 读共享状态 |
| `validate_pro_plan` | `sub_140D382D0` | 0x29D | Pro 门控（唯一实例） |
| `store_subscription_state` | `sub_140D3AB40` | 0x5F4 | 写入共享状态 |
| 同步简化版 validate | `sub_140D3B7A0` | 0x11D | 用于非 async 场景 |

### 9.2 关键字符串与地址

| 字符串 | 地址 | 所属 |
|---|---|---|
| `No active subscription` | `0x145D04328` | validate_pro_plan 错误 |
| `Only available on the Pro plan` | `0x145D0433E` | validate_pro_plan 错误 |
| `subscription.errors.paymentFailed` | `0x145D0435C` | validate_pro_plan 错误 |
| `subscription.errors.noSubscription` | `0x145CBB698` | validate_subscription 错误 |
| `subscription.errors.trialExpired` | `0x145CBB6BA` | validate_subscription 错误 |
| `subscription.errors.genericSecurity` | `0x145CBB70B` | validate_subscription 错误 |
| `has_active_subscription` | `0x145D38684` | 前端字段 |
| SubscriptionStatus 字符串表 | `0x147B9E7D0` | 6 个 variant |
| PlanType 字符串表 | `0x147B9E868` | 3 个 variant |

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
