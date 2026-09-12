# Piebald Windows Patch — 复现指南与经验教训

> **目的**：让任何人（包括未来的我们）根据本文档从零复现，**不重走五轮弯路**。
> 所有结论均经 Windows 11 实机验证，含完整失败案例的法医证据。
> 配套文档：`PIEBALD_PRO_BYPASS_REPORT_WINDOWS.md`（0.5.2 技术细节 §5.5–§5.8）、
> `0.6.0/PIEBALD_060_PATCH_REPORT.md`（0.6.0 移植报告）。
>
> **版本目录约定**：每个目标版本一个子目录（如 `0.6.0/`），存放该版本的
> 补丁脚本、产物与报告；原版 exe 与 IDA 数据库留在上级共享。

---

## 0. 快速复现（TL;DR，只想拿结果看这里）

**0.5.2 版本：**
```cmd
cd Piebald_Windows
python patch_piebald_windows_v5.py --dry-run    :: 校验原版字节（必须 ALL MATCH）
python patch_piebald_windows_v5.py              :: 生成 piebald_patched_v5.exe
python patch_piebald_windows_v5.py --verify     :: 复核补丁完整性
```

**0.6.0 版本**（脚本在 `0.6.0/` 子目录，自动回溯上级找原版）：
```cmd
cd Piebald_Windows\0.6.0
python patch_piebald_060.py --dry-run && python patch_piebald_060.py && python patch_piebald_060.py --verify
```

前提哈希：
- 0.5.2 原版 = `3edc2c096d2d91c6f6391f661c4e8e30ef457ce4e5b96c0ebbed40967dfab814`
  → 产物 v5 = `e4f153048af53db909824b5defd7618cd57e7315282249bbbabe957db42f19da`
- 0.6.0 原版 = `f9cd3e04a6c15502fe74273848900faca0e5a629c808095f749108329985b731`
  → 产物 060 = `ddb383615974d9af00494fbc9db2797574243ab8d1b16e54c167f843cc1c4bea`

验证方式：登录任意账号（免费即可）→ 消息排队 / 继续回复 / 中断 / regenerate 全部可用；
订阅页显示 Pro。**不要用未登录状态判断成败**——未登录显示登录界面才是正确行为。

### 新版本移植清单（0.6.3 实战更新版，照做即可）

1. **先做磁盘普查**：`analysis/scan_census_06x.py` 改目标文件跑一遍——错误串副本数
   （=L2/L3 实例数信号）、枚举字符串池布局、旧签名命中数；
2. **⚠️ 结构体偏移指纹（0.6.3 教训）**：不要假设 SubscriptionData 布局稳定！
   0.6.3 把全部字段偏移 +0x10（status +0x32→+0x42，plan +0x30→+0x40），
   旧的 `+32h/+30h` 签名全零命中。先用**偏移扫描**（`+0x30..+0x50` 范围
   的 movzx/cmp 簇）探测实际偏移，再扫签名；
3. IDA 归属：L3 三胞胎看 `cmp byte [rdx+X], 3` 后跟 `cmp byte [rdx+Y], 0`；
   L2 看双 `movzx` 读 status（注意目标寄存器变体：eax/ecx/rbx...）；
4. Serialize 定位：状态变体字符串簇窗口 LEA 反查（0.6.3 起变体名会重构：
   active/paused/blocked/usage_limited/budget_limited/complete）；
5. **同步门全家族**：标准克隆（0x123）+ 寄存器变体（r9b 等）+ **巨型函数内联
   （6 字节 near-jz）**。用 `cmp byte [rdx+plan_off],0` 的**全部**命中做上下文
   分类：`jz/near-jz` = 门；`cmov/jnz` = 业务逻辑，勿误伤；
6. **每个点先读实测字节再写表**——寄存器（rbx/rdx/ecx/r9 变体）和 jz 位移
   （09/0C/1C/26）随版本漂移，补丁长度必须等长（near-jz 要 6 字节全 NOP）；
7. None 检查永远保留；jz NOP 永远全宽（2 或 6 字节）；写入永远全宽度；
8. 全库函数级扫描会被 60s 超时限制卡住——改成"磁盘字节扫描 + 单点 IDA 归属"
   两段式流水线。

---

## 1. 五轮迭代全记录（每一轮都是学费）

| 版本 | 现象 | 根因 | 修复 |
|---|---|---|---|
| v1 | 启动即崩 | `mov al,imm8`(B0 xx) 只写 AL 低 8 位；Status::Serialize 后续 `movsxd rax,[rcx+rax*4]` 用完整 RAX 做跳转表索引，高位脏值→野读→jmp 垃圾地址 | 全宽度写入 `33 C0`(xor eax,eax) / `6A xx 58`(push+pop) |
| v2 | 能启动，但前端弹 upsell | 初版普查结论"Windows 仅 1 实例"是错的；实际 L2×8、L3×3、同步门×6，只补了每层第一个 | 字符串 xref 反推全部实例（见 §3） |
| v3 | 卡死启动加载页（无限转圈） | None-check 补丁把"未登录"也伪装成有效订阅→启动链(backend-init→L2#2)跳过登录界面→无凭据→await 永不返回 | **还原全部 23 处 None-check**（见 §4） |
| v4 | 触发 Pro 排队功能时闪退 (0xC0000005 @ VA 0x141B473D6) | 8 处 `jz short` 是 **2 字节指令**(74 xx)，只 NOP 了操作码 1 字节，残留位移字节成孤儿指令→解码错位 | 补齐为 `90 90` |
| **v5** | ✅ 全量解锁，零崩溃 | — | 33 处：L1×2 + L2 disc×16 + L3 jz×3 + 同步门×12 |

**崩溃取证实例**：WER 日志给出偏移 `0x1B473D6`，加 ImageBase 得 VA `0x141B473D6`，
正好落在 L3 inst2 (`sub_141B47200`) 内、v4 单字节 NOP 点后 10 字节——孤儿字节的
解码错位现场。法医链完整闭环。

---

## 2. x86_64 二进制补丁铁律（血泪结晶）

1. **禁止部分寄存器写入**。`mov al/mov cl` 不清零高位；原指令若是 32 位全写
   （movzx 等），替换必须全宽度：`xor eax,eax` / `push imm8; pop rax`。
   ARM64 的 `MOV W8,#imm` 是 MOVZ 全宽——**跨架构移植时这是头号陷阱**。
2. **保持指令边界完整**。NOP 必须覆盖整条指令：先确认长度（`jz short`=2 字节，
   `lea`带 REX=7 字节），再决定填几个 `90`。半条指令=孤儿字节=解码雪崩。
3. **改立即数优于改指令**。`cmp rcx,2`→`cmp rcx,FF` 只动 1 字节且保持长度，
   是失效化比较的首选。
4. **检查 flag 依赖**。`xor` 清 flag——确认后续指令不读旧 flag 再用。
5. **每个补丁点先读后写**。脚本必须校验原始字节匹配才动手（v5 脚本已内置，
   dry-run 发现过 `[rbx+32h]` vs `[rdx+32h]` 的寄存器变体）。

---

## 3. 实例普查方法论（为什么初版漏了 17 处）

**教训**：macOS 报告写"Windows 因 LLVM ICF 只有 1 个实例"——这个结论被当成
免检事实继承，直接导致 v2 的 upsell 漏洞。**任何"平台差异"结论都必须重新实证。**

正确流程（本次实战验证）：

1. **错误字符串反推**：在 .rdata 找全部错误串副本（同一串会有多份！如
   noSubscription 出现 8 次），对每个副本收集 DataRefsTo 并归属宿主函数。
   引用 `subscription.errors.*` 三件套的 = L2 实例全集；
   引用 `"Only available on the Pro plan"` 的 = L3 实例全集。
2. **字节签名扫描兜底**：内联副本不引用字符串（错误路径被外提），要用行为
   签名抓。同步门的可靠签名（30 字节窗口四重共现，误报≈0）：
   ```
   48 83 F9 02 74 ?? 44 0F B6 42 32 41 80 F8 03 74 ?? 80 7A 30 00 74 ??
   ```
   注意寄存器有变体（r8/rbx 等），用通配符。
3. **IDA 归属验证**：每个命中点用 `idaapi.get_func()` 归属宿主，同尺寸克隆
   （本例 5×0x11D）是 LLVM 克隆的典型特征。
4. **活性确认**：对克隆数 CodeRefsTo 调用点，非零才算活代码。

最终普查结果（v5 覆盖）：L2 异步 ×8、L3 异步 ×3（其一为 L2+L3 混合体）、
同步 bool 门 ×6（5 克隆 + 1 内联于 0x4C53 巨函数）。另注意：
`sub_140F174C0` 是 PlanType::**Deserialize**（字符串比对逻辑），不是 Serialize，
勿误伤。

---

## 4. 业务语义陷阱：None 检查 ≠ 计划歧视

三层验证里混着两类语义完全不同的检查：

- **None check**（`cmp rcx/dword[r], 2`）：判断"有没有订阅对象"。
  它同时承担**未登录→显示登录界面**的正常业务流。补掉它 = 未登录也被伪装成
  已订阅 = 启动链跳过登录 → 无凭据 → 无限转圈（v3 事故）。
- **Discriminant/plan check**（`movzx [r+32h]`、`cmp [r+30h],0`）：判断
  "订阅是什么等级"。这才是要堵的歧视逻辑。

**铁律：先画数据流再下刀。伪装"你是谁"必死，伪装"你配不配"才安全。**
v5 行为矩阵：未登录→正常登录界面；免费账号登录→disc 强制 active + plan 检查
NOP→Pro 全解锁。

---

## 5. Windows 崩溃取证工具链（对应 macOS Console.app）

| 工具 | 用途 | 本次使用 |
|---|---|---|
| WER 事件日志 | 免配置，崩溃即留档：异常代码+模块偏移 | ✅ 定位 v4 崩溃 |
| `Get-WinEvent` | `LogName='Application'; Id=1000` 过滤进程名，**偏移+ImageBase=VA** | ✅ `get_crash.ps1` |
| WER LocalDumps | 注册表开启自动落 dmp，WinDbg `!analyze -v` 出调用栈 | 建议 preemptively 开启 |
| x64dbg / WinDbg | 动态断点、内存现场 | 备用 |

```cmd
:: 一劳永逸开启本地 dump
reg add "HKLM\SOFTWARE\Microsoft\Windows\Windows Error Reporting\LocalDumps\Piebald.exe" /v DumpFolder /t REG_EXPAND_SZ /d "C:\crashdumps" /f
reg add "HKLM\SOFTWARE\Microsoft\Windows\Windows Error Reporting\LocalDumps\Piebald.exe" /v DumpType /t REG_DWORD /d 2 /f
```

---

## 6. 本机环境备忘（工具链坑位图）

- **Shell**：终端包装器会吃掉引号和管道符——复杂 PowerShell 一律写成 `.ps1`
  用 `-File` 执行；带空格路径用 8.3 短路径（`C:\Users\CISCOH~1\...`）。
- **IDA MCP `py_eval` 作用域**：exec 环境下嵌套函数捕获不到顶层 import 和变量
  ——循环变量、常量表一律用默认参数绑定传入（`def cb(ea, name, _tbl=TBL)`），
  队列用列表+索引代替 deque。
- **IDA 9 API 名**：`ida_ua.print_insn_mnem`（不是 print_insn_mnemonic）、
  `idc.set_cmt`、书签无 ida_bookmark 模块（GUI 层功能，MCP 下放弃）。
- **MCP 工具集**：`disassemble_function` 有序列化 bug 返回空，反汇编需求用
  `read_memory_bytes` 自行解码或 `py_eval` 里 `idc.GetDisasm`。
- **CWD 幽灵**：会话初始目录可能失效导致所有相对路径工具报错；用绝对路径或在
  目标目录创建占位文件复活。
- **分析入口**：加载原版 `piebald_unpatched.exe`，ImageBase `0x140000000`，
  .text VA↔文件偏移换算 `off = VA - 0x140000000 - 0x1000 + 0x400`。

---

## 7. 最终产物清单

| 文件 | 说明 |
|---|---|
| `piebald_unpatched.exe` | 原版基准（SHA256 见 §0），**永不修改** |
| `patch_piebald_windows_v5.py` | 唯一有效补丁脚本（33 处，dry-run/verify 双模式） |
| `piebald_patched_v5.exe` | 最终产物（SHA256 见 §0） |
| `scan_sync_gate.py` | 同步门签名扫描器（普查方法论的可执行样本） |
| `diff_patch_v1.ps1` | 全文件逐字节 diff（取证工具范本） |
| `get_crash.ps1` | WER 崩溃日志提取器 |
| `find_storage.ps1` / `ls_storage.ps1` | 本地存储定位与目录枚举 |
| `inspect_db.py` | app.db 结构审计（92 表 + workos_sessions 明文凭据发现） |
| `inspect_settings_log.py` | settings 表导出 + 日志订阅行为扫描 |
| `piebald_tls_probe.cpp` | Schannel 明文探针（IAT hook DecryptMessage 参考实现） |
| `cleanup_old_versions.ps1` | 旧版本清理脚本（留档备查） |
| ~~v1–v4 脚本与产物~~ | 已删除——它们是已知缺陷版本，留着只会诱导误用 |

历史版本的技术细节保留在上层报告 §5.5–§5.8 中作为教学案例。
深挖成果见 Windows 报告 §10（门控地图/IPC 架构/防御对比）、§11（存储/网络栈/PoC）。
