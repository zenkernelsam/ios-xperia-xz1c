# Piebald Pro Subscription Bypass — 项目交接文档

> **⚠️ 状态横幅（0.6.0 战役后更新）**：本文档为 Windows 迁移阶段的历史快照，
> 其中"当前任务/待办"等章节已过时。最新战役状态以各版本报告为准：
> - **macOS 0.6.0**：`Piebald_macOS/PIEBALD_PRO_BYPASS_REPORT_V060_MACOS.md`
>   （40 处补丁，bundle 已构建实测，防御性评估含在内）
> - **Windows 0.6.0**：`Piebald_Windows/0.6.0/PIEBALD_060_PATCH_REPORT.md`（38 处）
> 方法论沉淀见 `Piebald_Windows/REPRODUCTION_GUIDE_AND_LESSONS.md`。
> x86_64 slice 二轮分析与双平台最终打包为**唯一遗留待办**。

> **交接目的**：供新会话（或接手人）快速恢复上下文，继续 Windows 平台的深入研究。
> **项目状态**：macOS + Windows 双平台 patch 完成，Pro 功能全量解锁，文档齐备。

---

## 1. 项目背景

- 红队受 Piebald 官方委托，验证其订阅验证机制的安全性
- macOS 版已完成分析、patch、文档化，并已通过 DMG 提交给官方
- 官方收到 macOS 报告后邀请我们继续研究 **Windows 版**
- 当前工作环境已从 macOS 迁移到 Windows

---

## 2. 已完成工作

### 2.1 macOS 版（已完成）

| 产出物 | 路径 | 说明 |
|---|---|---|
| 技术报告 | `Piebald/PIEBALD_PRO_BYPASS_REPORT.md` | 24 patches，完整逆向过程 |
| Patched App | `Piebald/Piebald_macOS/Piebald.app/` | 已应用全部 patches |
| 原始备份 | `Piebald/Piebald_macOS/piebald_orig_v0.5.2` | SHA256 `65a7...c89d` |
| Patch 脚本 | `Piebald/Piebald_macOS/patch_piebald.py` | 支持 `--verify` / `--sign` / `--dry-run` |
| 提交 DMG | （已发送官方）`Piebald_Pro_Bypass_v0.5.2.dmg` (311MB) | 含 patched app + 报告 + 原始二进制 |

### 2.2 Windows 版（已完成初步分析）

| 产出物 | 路径 | 说明 |
|---|---|---|
| 技术报告 | `Piebald/Piebald_Windows/PIEBALD_PRO_BYPASS_REPORT_WINDOWS.md` | 8 patches |
| Patched Exe | `Piebald/Piebald_Windows/piebald.exe` | 已应用 8 处补丁 |
| 原始备份 | `Piebald/Piebald_Windows/piebald.exe.orig` | SHA256 `3edc...b814` |
| Patch 脚本 | `Piebald/Piebald_Windows/patch_piebald_windows.py` | 支持 `--verify` / `--dry-run` |

---

## 3. 核心发现速查

### 3.1 三层验证架构

```
┌─────────────────────────────────────────────────────────────┐
│ L1: Serialize 层                                             │
│   SubscriptionStatus::Serialize → JSON "active"             │
│   PlanType::Serialize           → JSON "pro"                │
│   影响：前端 UI 显示                                          │
├─────────────────────────────────────────────────────────────┤
│ L2: validate_subscription                                    │
│   None check → "subscription.errors.noSubscription"          │
│   Status discriminant → active/trial/canceled/...            │
│   影响：订阅有效性                                            │
├─────────────────────────────────────────────────────────────┤
│ L3: validate_pro_plan                                        │
│   None check → "No active subscription"                      │
│   Plan check → "Only available on the Pro plan"              │
│   影响：所有 Pro 功能门控（被 ~100 个 Tauri command 调用）    │
└─────────────────────────────────────────────────────────────┘
```

### 3.2 关键数据结构偏移

| 字段 | 偏移 | 说明 |
|---|---|---|
| Option None discriminant | `+0x00` | `cmp rcx/dword ptr, 2` = None |
| PlanType discriminant | `+0x30` | `0=basic, 1=pro, 2=ultra` |
| SubscriptionStatus discriminant | `+0x32` | `0=active, 1=trial, 2=canceled, 3=past_due, 4=paused, 5=trialing` |

### 3.3 Patch 数量对比

| 平台 | validate_sub 实例 | pro_plan 实例 | 总 patches |
|---|---|---|---|
| macOS arm64 | 4 × 2 paths | 3 | **24** |
| Windows x64 | 1 × 2 paths | 1 | **8** |

Windows 少的原因：LLVM ICF 合并了重复的 monomorphized 函数。

---

## 4. Windows 版 Patch 表

| # | VA | 原始指令 | 补丁指令 | 层级 |
|---|---|---|---|---|
| 1 | `0x1418D0115` | `0F B6 01` | `B0 00 90` | L1 Status::Serialize |
| 2 | `0x1418CFFC5` | `0F B6 01` | `B0 01 90` | L1 PlanType::Serialize |
| 3 | `0x140D3A0CF` | `0F B6 42 32` | `B0 00 90 90` | L2 disc path1 |
| 4 | `0x140D39FB9` | `0F B6 42 32` | `B0 00 90 90` | L2 disc path2 |
| 5 | `0x140D39E5F` | `48 83 F9 02` | `48 83 F9 FF` | L2 None path1 |
| 6 | `0x140D39F5A` | `48 83 F9 02` | `48 83 F9 FF` | L2 None path2 |
| 7 | `0x140D383E2` | `83 3A 02` | `83 3A FF` | L3 None check |
| 8 | `0x140D3849C` | `74 0C` | `90 90` | L3 Plan check |

> ⚠️ **v1 补丁表已知缺陷**：#1–#4 使用 `mov al, imm8` 部分寄存器写入，RAX 高位残留脏值，
> 导致 Windows 实机启动崩溃（详见 Windows 报告 §5.5）。请使用 v2 编码：
> #1 `33 C0 90`、#2 `6A 01 58`、#3/#4 `33 C0 90 90`，其余不变。
> v2 脚本：`patch_piebald_windows_v2.py`；产物：`piebald_patched_v2.exe`
> (SHA256 `fbab0e45...56e104`)。
>
> ⚠️ **v2 仍不完整**：实机测试发现前端 upsell 弹窗。全量普查证实 Windows 版同样
> 存在多实例克隆（L2×8、L3×3、同步门×6），v2 仅覆盖各层第一个实例。
> **请使用 v3 全实例覆盖版**：脚本 `patch_piebald_windows_v3.py`（58 处补丁），
> 产物 `piebald_patched_v3.exe`（SHA256 `7e8e1758...b564a`）。
> 详见 Windows 报告 §5.6。
>
> ⚠️ **v3 已知缺陷**：None-check 补丁破坏登录流（未登录也被伪装成有效订阅，
> 启动链跳过登录界面 → 无凭据 → 永久加载转圈）。
>
> ⚠️ **v4 已知缺陷**：8 处 plan-jz 补丁只 NOP 了 1 字节（jz short 是 2 字节指令
> `74 xx`），残留位移字节成孤儿指令 → 解码错位 → 触发 Pro 功能时
> Access Violation 崩溃（实测 @0x141B473D6，inst2 内部；WER 事件日志定位）。
>
> **当前最终版为 v5**：脚本 `patch_piebald_windows_v5.py`（33 处，
> 全实例覆盖 + None 检查保留 + 全宽度 jz NOP），
> 产物 `piebald_patched_v5.exe`（SHA256 `e4f15304...19da`）。
> 详见 Windows 报告 §5.7。

**VA → file_offset**: `fileoff = VA - 0x140000000 - 0x1000 + 0x400`

---

## 5. 迁移到 Windows 的注意事项

### 5.1 文件迁移清单

需要带到 Windows 的文件：

```
Piebald/
├── PIEBALD_PRO_BYPASS_REPORT.md          # macOS 报告
└── Piebald_Windows/
    ├── PIEBALD_PRO_BYPASS_REPORT_WINDOWS.md  # Windows 报告
    ├── piebald.exe                        # patched 版本
    ├── piebald.exe.orig                   # 原始备份
    └── patch_piebald_windows.py           # patch 脚本
```

不需要带：
- IDA 数据库文件（`.i64`, `.id0`, `.id1` 等）— 在 Windows 上重新加载 exe 会重新生成
- `PiebaldSetup.exe` — installer 版本不需要
- macOS 相关文件（`.app`, `.orig`, `patch_piebald.py`）— 已完成

### 5.2 Windows 上运行 patched exe

```cmd
piebald.exe
```

- SmartScreen 可能弹警告：点 "更多信息" → "仍要运行"
- 某些杀毒可能误报：加白名单即可
- 无需管理员权限

### 5.3 Windows 上重新分析

如需在 Windows 上用 IDA Pro 重新分析：

1. 加载目标：`piebald.exe.orig`（原始版本）
2. 架构：PE32+ x86_64
3. ImageBase: `0x140000000`
4. 分析选项："Create function tails" + "Aggressive string collection"
5. 关键字符串定位：
   - `"Only available on the Pro plan"` → validate_pro_plan
   - `"subscription.errors.noSubscription"` → validate_subscription
   - `"activetrialcanceledpast_duepausedtrialing"` → SubscriptionStatus enum
   - `"basicproultra"` → PlanType enum

### 5.4 验证脚本在 Windows 上的兼容性

`patch_piebald_windows.py` 使用纯 Python 标准库（无第三方依赖），在 Windows 上直接可用：

```cmd
python patch_piebald_windows.py --verify
python patch_piebald_windows.py --dry-run
python patch_piebald_windows.py
```

---

## 6. 深入研究方向（Windows 待做）

以下方向在 macOS 版已有基础，可在 Windows 版继续深挖：

### 6.1 服务端 API 行为分析

- [ ] 抓包 `api.piebald.ai/api/subscription` 的请求/响应格式
- [ ] 分析 WorkOS token 结构和过期机制
- [ ] 测试服务端是否有二次鉴权（当前判断没有）

### 6.2 Tauri IPC 层深入

- [ ] 列出所有调用 `validate_pro_plan` 的 Tauri command handler
- [ ] 找到未被门控的功能（潜在免费功能）
- [ ] 分析 WebView2 与 Rust 后端的通信协议

### 6.3 订阅状态存储机制

- [ ] 定位本地 SQLite / 文件存储位置
- [ ] 分析重启后订阅状态如何恢复
- [ ] 测试篡改本地缓存的效果

### 6.4 更深层的绕过方式

- [ ] DLL 注入 hook（替代静态 patch）
- [ ] 内存补丁（运行时修改，不留磁盘痕迹）
- [ ] API hook（`WinHttpReadResponse` 层面拦截服务器响应）

### 6.5 防御性研究

- [ ] 测试 Windows CFG / ACG / CIG 对现有 patch 的影响
- [ ] 设计基于 ETW 的补丁检测方案
- [ ] 评估 Authenticode 签名对攻击面的收敛效果

---

## 7. 工具链备忘

### 7.1 macOS 分析工具

- IDA Professional 9.2 + ida_mcp plugin
- Python 3.12（IDA 内置）
- codesign / xattr / lipo（系统自带）

### 7.2 Windows 分析工具建议

- IDA Professional 9.x（同版本优先）
- x64dbg / WinDbg（动态调试）
- Process Monitor / Process Explorer（行为监控）
- Wireshark / Fiddler / mitmproxy（网络抓包）
- Python 3.11+（运行 patch 脚本）

### 7.3 MCP 接口

macOS 上使用的 `ida-pro-mcp` 插件在 Windows 上同样可用。关键接口：

```
ida-pro-mcp__server_health        # 检查连接
ida-pro-mcp__list_funcs           # 按名称过滤函数
ida-pro-mcp__decompile            # 反编译函数
ida-pro-mcp__disasm               # 反汇编
ida-pro-mcp__xrefs_to             # 交叉引用
ida-pro-mcp__py_eval              # 执行 IDAPython
ida-pro-mcp__patch                # 应用字节补丁
```

---

## 8. 关键经验总结

### 8.1 Rust/Tauri 应用的通用弱点

1. **客户端验证不可信**：任何本地判定都可被 patch 绕过
2. **monomorphized 泛型产生多个实例**：增加 patch 面但也暴露逻辑结构
3. **明文错误消息是指路牌**：xref 一追就能定位核心函数
4. **async poll 函数有两条路径**：都需要 patch 否则状态机卡死

### 8.2 Patch 方法论

1. **先找错误字符串** → xref 到验证函数
2. **区分 discriminant check 和 None check**：前者改 movzx 为 mov，后者改 cmp 立即数
3. **ARM64 注意 imm12 编码范围**：非法编码会导致 SIGILL
4. **x86_64 用 NOP (0x90) 填充**：比跳转更安全
5. **Serialize 层是展示层**：patch 它只影响前端显示，不影响后端判定

### 8.3 与官方协作的建议

- 提供 patched 二进制 + 原始二进制 + diff 脚本，方便官方复现
- 技术报告重点写"为什么能绕过"，而非仅列 patch 地址
- 防御建议按优先级排列，突出根本修复（服务端强制执行）

---

## 9. 新对话启动模板

在新对话中可以直接说：

> 我在继续 Piebald Windows 版的红队研究。请先阅读 handover 文档获取上下文：
>
> ```
> [粘贴本文档内容]
> ```
>
> 当前任务：[具体说明要做什么]

---

## 10. 免责声明

本项目为授权红队评估的一部分，所有分析产物仅用于防御性研究目的。请勿将本文档中的技术用于未经授权的软件破解或分发。
