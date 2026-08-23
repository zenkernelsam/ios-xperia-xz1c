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
>
> ⚠️ **下表为 v1 编码，已在 Windows 实机验证存在致命缺陷（启动崩溃），请直接使用 §5.5 的 v2 编码。**
> 保留 v1 表仅作复盘参考。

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
| `mov al, 0` | `B0 00` | ⚠️ **部分寄存器写入，禁止用于补丁**（见 §5.5） |
| `xor eax, eax` | `33 C0` | ✅ 32 位全宽度清零 RAX |
| `push imm8; pop rax` | `6A xx 58` | ✅ 全宽度写入 RAX（3 字节） |
| `nop` | `90` | 单字节空操作 |
| `cmp rcx, 0xFF` | `48 83 F9 FF` | 64-bit 比较 |
| `cmp dword ptr [rdx], 0xFF` | `83 3A FF` | 32-bit 比较 |

### 5.5 v1 崩溃根因与 v2 修复编码（Windows 实机验证）

**v1 现象**：patched exe 在 Windows 上无法正常启动。

**根因**：v1 使用 `mov al, imm8`（`B0 xx`）替换 `movzx eax, byte ptr [...]`。
x86 部分寄存器语义：`mov al` **只写 AL 低 8 位，不清零 EAX/RAX 高位**；而原指令是
32 位全宽度写入。函数入口处 RAX 为 volatile 寄存器，高位残留调用者的脏值：

| 补丁点 | 后果 |
|---|---|
| #1 `SubscriptionStatus::Serialize` (0x1418D0115) | **致命**。后续 `movsxd rax,[rcx+rax*4]` 用完整 RAX 做 switch 跳转表索引 → 高位脏值导致野读 + `jmp rax` 到垃圾地址 → 启动即崩 |
| #3/#4 L2 validate_subscription | `test eax,eax` 吃到脏高位 → ZF=0 → 永远走 genericSecurity 错误分支（验证失效） |
| #2 `PlanType::Serialize` (0x1418CFFC5) | `cmp eax,1` 永不成立 → 序列化成 `ultra` 而非 `pro`（语义错误） |

macOS 版未踩坑的原因：ARM64 `MOV W8,#0` 是 MOVZ **全宽度写入**，无部分寄存器问题；
x86 移植时照抄思路用了 `mov al`，属于典型的跨架构移植陷阱。

**v2 修复编码**（全宽度写入，字节长度与 v1 一致，无需调整后续指令对齐）：

| # | VA | v2 编码 | 指令 | 说明 |
|---|---|---|---|---|
| 1 | `0x1418D0115` | `33 C0 90` | `xor eax,eax; nop` | RAX 全清零 → status=active |
| 2 | `0x1418CFFC5` | `6A 01 58` | `push 1; pop rax` | RAX=1 全宽度 → plan=pro |
| 3 | `0x140D3A0CF` | `33 C0 90 90` | `xor eax,eax; nop;nop` | path1 status→active |
| 4 | `0x140D39FB9` | `33 C0 90 90` | `xor eax,eax; nop;nop` | path2 status→active |
| 5–8 | 同 v1 表 | 不变 | — | cmp 立即数 / NOP 类补丁无此问题 |

flag 安全性：三个改动点位后续指令（`lea`/`movabs`/`test`）均不读取旧 flag，
`xor` 清 flag 无副作用。

**v2 构建产物**：`piebald_patched_v2.exe`
SHA256 = `fbab0e453e9413d0c5284c9847d847ed84f263db7f511edd14a36a9dfb56e104`

**复现脚本**：`patch_piebald_windows_v2.py`（支持 `--dry-run` / `--verify`，
逐 patch 校验原始字节后再写入）。

### 5.6 v3 全实例覆盖（最终版，Windows 实测验证）

**v2 遗留问题**：实机测试仍出现前端 upsell 弹窗（"Only Available in Pro Plan"）。
经全量普查（错误字符串 xref 反查 + 字节签名扫描，IDA MCP 辅助），发现报告初版的
"Windows 仅 1 个实例" 结论**错误**——LLVM 在 x64 上同样产生了多实例克隆与内联：

| 层 | 实例总数 | v2 已补 | 漏网 |
|---|---|---|---|
| L1 Serialize | 2 | 2 | 0 |
| L2 validate_subscription | **8** | 1 | 7 |
| L3 validate_pro_plan | **3** | 1 | 2 |
| 同步 bool 门（0x11D 五胞胎 + 巨函数内联） | **6** | 0 | 6 |

关键证据：
- L2 其余 7 个实例均各自引用 noSubscription/trialExpired/genericSecurity 各两次
  （双 poll 路径），与已补实例结构完全一致；
- L3 第二实例 `sub_141B47200` (0x29D) 与已补实例逐字节同构；
- L3 第三实例 `sub_142E45830` (0xC6F) 为 L2+L3 混合体（对应 macOS 的
  "大缓存版本"）；
- 同步 bool 门为 LLVM 内联产物：5 个同尺寸克隆 (0x11D) + 1 个内联在 0x4C53
  巨函数中，共 32 个调用点，全部存活；
- `sub_140F174C0` 经语义确认为 PlanType::**Deserialize**（字符串比对逻辑），
  非 Serialize，无需处理。

**v3 = v2 的 8 处 + 新增 50 处 = 58 处补丁**：
- L2 新增 7 实例 × 4 点（disc×2 + none×2）
- L3 新增 4 点（none32 + plan-jz 各两实例）
- 同步门 6 处 × 3 点（none 立即数 + disc + plan jz）

编码原则不变：全宽度写入（`33 C0` / `45 31 C0` / `6A xx 58`）、cmp 立即数失效
（02→FF）、条件跳转 NOP。注意实例 #2 (`sub_1401CDFE0`) 的 disc 读取使用
`[rbx+32h]` 而非 `[rdx+32h]`。

**v3 构建产物**：`piebald_patched_v3.exe`
SHA256 = `7e8e17584c6ed831757c4e1029c3f5d25d757213596a97fb335cee0e9b7b564a`

**复现脚本**：`patch_piebald_windows_v3.py`
辅助分析脚本：`scan_sync_gate.py`（同步门签名扫描）、`diff_patch_v1.ps1`（v1 diff）

### 5.7 v4 登录流安全版（当前最终版）

**v3 遗留问题**：实机测试卡死在启动加载页（无限转圈）。

**根因**：调用图分析证实启动链 `backend-init (sub_14057C420)` 在深度 2 直接调用
L2#2 (`sub_1401CDFE0`)，同步门 t1 亦在启动路径上。None-check 补丁使"未登录"
(None) 状态也伪装成有效订阅 → 应用跳过登录界面直接尝试进主 UI → 无账号凭据 →
后端数据永远取不到 → 前端 await 永不返回。

**结论**：None 检查承担"未登录 → 显示登录界面"的正常业务流，**必须保留**。
补丁目标应限定为"已登录但计划不足"的歧视逻辑。

**v4 = 全实例覆盖（普查成果保留）− 全部 None-check（23 处还原）= 33 处补丁**：

| 类别 | 数量 | 编码 |
|---|---|---|
| L1 Serialize | 2 | 同 v2/v3 |
| L2 disc 强制 active（8 实例 × 双路径） | 16 | `33 C0 90 90` |
| L3 plan==basic jz NOP（3 实例） | 3 | `90` / `90 90` |
| 同步门 disc + plan jz（6 处） | 12 | `45 31 C0 90 90` + `90` |

行为矩阵：
- 未登录 → 验证器照常报 NoSubscription → **正常登录界面**
- 免费账号登录 → Some(basic) → disc 强制 active + plan 检查 NOP → **Pro 全解锁**

**v4 构建产物**：`piebald_patched_v4.exe`
SHA256 = `47dd24b49225b42c2874dd9d06315cee3b5f353820a13115140eec5dc9825542`

**复现脚本**：`patch_piebald_windows_v4.py`

### 5.8 v5 jz 全宽度修复（当前最终版）

**v4 缺陷（实机崩溃）**：触发 Pro 排队功能时 Access Violation 闪退。
WER 事件日志定位崩溃点 `VA 0x141B473D6` = L3 inst2 (`sub_141B47200`) 内部。

根因：`jz short` 是 **2 字节指令**（`74 xx`），v4 在 8 处新点位只 NOP 了操作码
1 字节，残留的位移字节成为孤儿指令 → 后续指令流解码整体错位 → 执行垃圾序列
直至崩溃。inst1 的 `74 0C -> 90 90` 当年是完整 2 字节所以没事——建 v4 表时
新点位误写成了单字节补丁。与 v1 的部分寄存器陷阱同类：**补丁必须保持指令
边界完整性**。

v5 修复：全部 8 处改为完整 `90 90`：
- L3#2 inst2 `0x141B473CC`、L3#3 hybrid `0x142E46201`：`74 0C -> 90 90`
- SYNC×6 `base+21`：`74 1C -> 90 90`

其余 25 处与 v4 完全一致（全实例覆盖 + None 检查保留）。

**v5 构建产物**：`piebald_patched_v5.exe`
SHA256 = `e4f153048af53db909824b5defd7618cd57e7315282249bbbabe957db42f19da`

**复现脚本**：`patch_piebald_windows_v5.py`
崩溃取证：Windows 事件查看器 `Get-WinEvent -FilterHashtable @{LogName='Application'; Id=1000}`
→ "错误偏移量" + ImageBase = 崩溃 VA（脚本 `get_crash.ps1`）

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

- [x] 聊天中"继续回复"可用
- [x] 消息排队可用（v5 实测：IDA 工具调用期间发送"测试"，排队后准时送达）
- [x] 生成中"中断发送"可用
- [x] 重新生成 (regenerate) 可用
- [x] 订阅页显示 Pro/Ultra 状态
- [x] 重启应用后功能保持

### 9.4 免责声明

本文档仅用于安全研究与防御加固参考。请勿用于未经授权的软件破解。测试应在获得授权的环境中进行。

---

## 10. 深挖成果：门控功能地图与 IPC 架构（v5 后续研究）

### 10.1 门控调用面统计（静态分析实测）

| 验证门 | 直接调用者 | 功能身份抽样 |
|---|---|---|
| L3#1 `validate_pro_plan_inst1` | **69** | ctx_edt_message_set_role、delete_*、find_files、finish_terminal_replay 等 command handler |
| L3#2 `validate_pro_plan_inst2` | 16 | title generation、draft message parts、terminal scope、database ops |
| L3#3 hybrid 大实例 | 2 | WeakContext::upgrade 守卫、数据库/标签加载 |
| 同步门 proto | 10 | git status fetch、system profile、python env test、**菜单构建** |
| 同步门 t1–t4 | 3+4+11+2 | Sentry 上报路径、PTY 初始化、Profile/Message 查找、worktree 操作 |
| 内联门（巨函数内） | — | HttpRequestLogged 事件、ChatMessage 插入 |

关键印证：`queue_message` 的宿主 `sub_140A3F440` 在 L3#1 调用者名单中，
与 v5 实测排队成功互相印证。

### 10.2 Tauri IPC 架构发现

- 命令分发器 `sub_1405368A0`（0xC613 字节）持有全部命令名字符串引用；
- 每个 command 有一个统一尺寸的 async wrapper（0x1D0），内部是 tokio 状态机
  样板 + panic 传播，真 handler 藏在泛型 vtable 中，静态 xref 无法穿透；
- 因此"未门控功能清单"无法通过静态调用图可靠枚举——这是 Tauri/tokio 泛型
  架构对逆向的天然防御，值得写进官方报告的"残余攻击面"章节。

### 10.3 防御姿态对比结论（macOS vs Windows）

导入表审计（36 个模块）：**零反调试 API、零完整性校验 API**。Windows 版
防御并不比 macOS 强，难度差全部来自侦察环境：

| 维度 | macOS | Windows |
|---|---|---|
| 符号 | Rust mangled 全量保留 | 全 strip |
| 崩溃取证 | Console.app 实时日志 | WER 日志偏移需手工映射 VA |
| 验证实例数 | 4+3 | 8+3+6（LLVM 决策不同） |

加固建议优先级不变：服务端强制执行 > 启动自校验 > 字符串加密 > CFG/ACG。

---

## 11. 本地存储与网络栈分析

### 11.1 存储布局（Windows 实测）

| 路径 | 内容 |
|---|---|
| `%APPDATA%\piebald\app.db` | **主数据库** SQLite WAL 模式，92 张表（chats/messages/parts/FTS5 全文索引/http_requests 流量记录等），51.7MB |
| `%APPDATA%\piebald\logs\YYYY-MM-DD.log` | 后端日志（tracing 格式，含耗时增量） |
| `%APPDATA%\piebald\shell_integration\` | 终端集成脚本（bash/zsh/PowerShell） |
| `%APPDATA%\ai.piebald.desktop\` | 仅窗口状态 JSON |
| `%LOCALAPPDATA%\ai.piebald.desktop\EBWebView\` | WebView2 用户数据（缓存、Local Storage、Crashpad） |

### 11.2 关键安全发现：订阅状态不落盘

92 张表中**没有任何订阅表**。身份与订阅的持久化边界：

```
workos_sessions 表 (1 行):
  id, user_id('user_01KZQY…'), access_token(RS256 JWT),
  refresh_token, access_token_expires_at,
  user_email, organization_id, authentication_method('GoogleOAuth'),
  status('active')

启动流程:
  读 workos_sessions → token 刷新任务 → GET api.piebald.ai/api/subscription
  → 写入内存 RwLock (store_subscription_state) → 验证器全部读内存
```

**推论**：
1. 篡改本地缓存无法伪造订阅（无缓存可篡改）——客户端验证完全依赖 API 响应，
   这使 §8.1 的"签名响应"加固建议更加关键；
2. `workos_sessions` 是高价值目标：access_token + refresh_token 明文落盘
   （无 DPAPI 加密），任何本地恶意软件可直接窃取账号会话；
3. 日志确认了 v3 卡死机理：未登录时打印
   `No active session, skipping token refresh task`。

settings 表无订阅相关键（仅 UI 偏好 + `installation_id` 遥测标识 +
`default_queue_type='yield'`）。

### 11.3 网络栈：WinHttp Hook 方案不适用

导入表审计：**无 winhttp.dll / wininet.dll**。实际栈：

```
ws2_32 (socket) + secur32 (Schannel TLS) + crypt32/bcrypt (证书与哈希)
→ Rust reqwest/hyper + native-tls(schannel) 架构
```

动态拦截的正确路径（替代交接文档 §6.4 的 WinHttp 设想）：

| 拦截点 | 可见性 | 难度 |
|---|---|---|
| `secur32!DecryptMessage` hook | TLS 解密后明文（请求+响应双向） | 中，需处理缓冲区链 |
| 系统 CA + mitmproxy | 全量 HTTPS 明文 | 低；除非应用做证书固定（未观察到） |
| `ws2_32!send/recv` hook | 仅密文，无价值 | — |

防御启示：订阅响应若加 Ed25519 签名（§8.1），上述所有中间人路径同时失效，
是性价比最高的单项加固。

### 11.4 动态拦截 PoC 与实施路径

已交付 `piebald_tls_probe.cpp`：注入式 IAT hook，改写主模块导入表中
`secur32!DecryptMessage` 指针，对每个 SECBUFFER_DATA 块扫描 "subscription"
关键字，命中即落盘 `%TEMP%\piebald_tls.log`（含上下文 512 字节）。
构建命令见文件头注释（本机暂无编译器，源码为参考实现）。

**零编译器替代路径（推荐下一步）**：
```powershell
pip install mitmproxy                        # Python 3.12 已就绪
mitmproxy --listen-port 8888                 # 启动后:
# 1. 双击信任 %USERPROFILE%\.mitmproxy\mitmproxy-ca-cert.cer → 当前用户 Root 库
# 2. 为 piebald 进程设置代理环境变量后启动 (或 Proxifier 按进程转发)
```
Schannel 自动读取 Windows 证书库 → 应用流量可被透明解密；
若握手失败则证明存在证书固定（本身即为重要防御发现）。
