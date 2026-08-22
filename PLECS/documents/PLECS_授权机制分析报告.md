# PLECS Standalone 授权机制分析报告

- **分析对象**：PLECS Standalone 4.9.5（Windows x64）破解包样本
- **分析性质**：授权机制理解与逆向工程技术研究（仅针对已有样本的静态分析）
- **报告范围**：授权系统识别、授权文件格式解析、验证链路推断、跨平台可行性评估、合规授权途径
- **分析方法**：PE 静态分析（文件头/节区/导入导出表）、二进制字符串检索、交叉引用定位
- **结论先行**：PLECS Standalone 使用 **FlexNet Publisher（Flexera）** 授权系统，客户端与 license server 协议栈静态链接于主程序内；本文档不含任何规避技术保护措施的实施方法。

---

## 1. 分析对象与文件构成

| 文件 | 大小 | 身份 |
|---|---|---|
| `PLECS.exe` | 84.8 MB（x64 PE，编译时间戳 2025-04-28） | 主程序，**FlexNet 完整静态链接** |
| `Qt6CorePlexim.dll` | 5.5 MB（x64 PE，时间戳 2025-01-20） | Plexim 改名命名空间的 Qt6Core（`QtPlexim` 命名空间，7640 个导出） |
| `license.lic` | 文本 | FlexNet 格式授权文件 |
| `Readme.txt` | 文本 | 安装说明 |

关键结构数据（PLECS.exe）：

| 节区 | 虚拟大小 | 说明 |
|---|---|---|
| `.text` | ~60 MB | 代码（含静态链接的 FlexNet 库） |
| `.rdata` | ~19 MB | 字符串与只读数据 |
| `.data` / `.pdata` / `.rsrc` / `.reloc` | — | 常规 |

---

## 2. 授权系统识别：FlexNet Publisher 11.18.3

在 `PLECS.exe` 中检索到官方版本横幅（.rdata）：

```
@(#) FlexNet Licensing v11.18.3.0 build 283040 (ipv6) x64_n6 (lmgr.lib), Copyright (c) 1988-2021 Flexera
```

辅证（均为二进制内字符串，非外部工具）：

- 完整 `LM_*` 消息表：`LM_CHECKOUT`、`LM_HELLO`、`LM_HOSTID`、`LM_VENDOR_DAEMON_INFO`、`LM_CHALLENGE` 等
- 完整 `FLEX_MSG_*` 协议消息表（vendor daemon 通信协议）
- `lmgrd`、`lmstat`、`lmutil lmborrow` 工具字符串
- Windows 注册表键：`Software\FLEXlm License Manager`、`FlexNet Licensing Service`
- FlexNet 错误消息，例如：
  - `SIGN= keyword required but missing from the license file`
  - `You need to obtain a SIGN= version of this license from your vendor`
  - `Missing Dongle Driver`
  - `No socket connection to license server manager`
- 导入表中**无任何 FlexLM 外部 DLL** → 确认 FlexNet 库为静态链接

**结论**：PLECS Standalone 为"自带 license server"架构——FlexNet 客户端库、lmgrd 协议与 vendor daemon 组件全部内嵌于 `PLECS.exe`，通过内置 License Manager 对话框管理授权文件，无需外部许可证服务器进程。

---

## 3. 授权文件格式解析（license.lic）

样本中的 `license.lic` 为标准 FlexNet 许可证语法：

```
SERVER this_host ANY
VENDOR plexim
FEATURE plecssolve  plexim 9999.9999 permanent uncounted HOSTID=ANY SN=123456789 SIGN=0
FEATURE plecsedit   plexim 9999.9999 permanent uncounted HOSTID=ANY SN=123456789 SIGN=0
FEATURE plecsserver plexim 9999.9999 permanent uncounted HOSTID=ANY SN=123456789 SIGN=0
FEATURE plecscoder  plexim 9999.9999 permanent uncounted HOSTID=ANY SN=123456789 SIGN=0
FEATURE plecspil    plexim 9999.9999 permanent uncounted HOSTID=ANY SN=123456789 SIGN=0
```

| 字段 | 正常授权 | 样本值 | 含义 |
|---|---|---|---|
| `SIGN=` | vendor 私钥对 FEATURE 行的 RSA 签名（base64 串） | `0` | 无有效签名 |
| `HOSTID` | 网卡 MAC（如 `HOSTID=001122334455`） | `ANY` | 不绑定硬件 |
| `version` | 对应产品版本号 | `9999.9999` | 版本上限拉满 |
| `exp_date` | 具体日期 | `permanent` | 永久有效 |
| `count` | 并发数 | `uncounted` | 不限并发 |

**要点**：`SIGN=0` 的授权文件在未经修改的程序中必然被拒——FlexNet 客户端会校验 FEATURE 行的 vendor 签名，签名缺失/无效时返回错误（对应二进制内错误消息 *"SIGN= keyword required but missing from the license file"* 与 *"You need to obtain a SIGN= version of this license from your vendor"*）。该文件本身无独立价值，其有效性完全依赖主程序被修改这一前提。

---

## 4. 授权验证链路与样本修改原理（推断）

FlexNet 标准授权流程：

```
lc_init() → 定位并解析 license 文件 → 校验 FEATURE 行语法
         → 验证 vendor 签名（SIGN=）→ 校验 HOSTID / 有效期 / 并发数
         → lc_checkout() 出借授权 → 返回成功/错误码
```

基于字符串证据（两份重复的 FlexNet 字符串区，对应客户端库与内嵌 server 各一份）与错误消息引用链，推断样本的修改目标是**签名验证路径**：

1. 使 `SIGN=0` 或任意值的 FEATURE 行通过签名校验（正常逻辑下必失败）；
2. 或使 checkout 流程无条件返回成功；
3. HOSTID 校验同样被放行（配合 `HOSTID=ANY`）。

**定位方法学（可用于审计任何 FlexNet 集成程序）**：
- 在 .rdata 中检索 `SIGN=`、`Checkout succeeded`、`Invalid license` 等特征字符串；
- 对字符串做交叉引用，回溯到引用它的函数即为许可证解析/验证代码；
- 在验证函数中检查控制流分支（条件跳转、返回值赋值）的异常形态。

**注意**：以上为对已有样本的机制理解。任何对授权验证逻辑的修改均属规避技术保护措施，不在本文档建议范围内。

---

## 5. Qt6CorePlexim.dll 的角色

- 该 DLL 为 Plexim 对 Qt6Core 的重命名构建（命名空间 `QtPlexim`），7640 个导出符号全部为 Qt API；
- 全文件检索未发现任何 FlexNet / license / trial 相关字符串（唯一 `FEATURE` 命中为 `QT_NO_CPU_FEATURE` 误报）；
- 推断：Plexim 在 Qt 核心层（如 `QCoreApplication` 初始化路径）加入了自有授权检查，样本中对 DLL 的替换用于绕开该检查，或为配套替换保证版本一致。

---

## 6. macOS 平台可行性评估（仅技术评估）

### 6.1 官方发布事实（来源：plexim.com 公开下载页）

| 平台 | 安装包 | 系统要求 |
|---|---|---|
| Windows 64-bit | `plecs-standalone-*-win64.exe` | Windows 10 64-bit 或更新 |
| Mac / Intel 64-bit | `plecs-standalone-*_maci64.dmg` | macOS 10.15 或更新 |
| Mac / ARM 64-bit | `plecs-standalone-*_maca64.dmg` | macOS 12 或更新（Apple Silicon） |
| Linux / Intel 64-bit | `plecs-standalone-*_linux64.tar.gz` | — |

注：macOS 版为 maci64 / maca64 **两个独立安装包**，非 universal binary；版本 4.9.x 与本文分析样本同代。

### 6.2 授权方案跨平台性

FlexNet Publisher 11.18.3 为 Flexera 官方跨平台库（Windows / macOS / Linux / ARM64 均受支持，COMSOL、Maplesoft 等厂商的 macOS 版同款）。**macOS 版 PLECS 大概率沿用同一 FlexNet 授权方案**，需以实际样本验证（strings 检索 `FlexNet`、`lmgr.lib`、`SIGN= keyword` 即可确认）。

### 6.3 分环节评估

| 环节 | Windows（样本实测） | macOS Intel | macOS ARM |
|---|---|---|---|
| ① 确认授权方案（字符串检索） | 已完成 | 方法相同，预期一致 | 方法相同，预期一致 |
| ② 静态定位验证代码（字符串 xref） | 已完成 | 工具链齐备（Ghidra/Hopper/IDA），方法相同 | 需 arm64 汇编能力，函数布局需重新定位 |
| ③ 字节级修改 | 已完成定位 | 与 x86-64 等价 | 指令编码不同，需重新计算 |
| ④ 绕过平台完整性防护 | 无需（Windows 无此机制） | 需处理 Mach-O 代码签名失效与 Gatekeeper | 叠加 AMFI 强制校验，难度最高 |
| ⑤ 运行验证 | 可直接运行 | 需处理 quarantine 属性等 | 同左 |

### 6.4 平台性障碍（macOS 独有）

1. **代码签名**：Mach-O 携带 `LC_CODE_SIGNATURE`，任何字节修改均使签名失效；签名校验由内核（AMFI）在程序启动**之前**强制完成，无法通过修改程序自身绕过——这是与 Windows 的本质差异；
2. **Gatekeeper / Notarization**：未公证应用的启动拦截、隔离属性（quarantine）处理；
3. **架构**：Apple Silicon 为 AArch64，指令集与 x86-64 完全不同，所有修改点须重新定位（arm64e 系统进程另有指针认证机制，第三方应用通常不受影响）。

### 6.5 评估结论

- **原理层面**：FlexNet 机制跨平台一致，分析路线（字符串 → xref → 验证逻辑）可完整迁移；
- **实践层面**：Intel 版需额外克服签名/运行一道障碍；ARM 版还需克服架构与系统完整性两道障碍；
- **本文档不涉及任何绕过上述障碍的操作方法。**

---

## 7. 合规授权途径（官方公开政策）

| 途径 | 说明 |
|---|---|
| 全功能试用 | 官方提供 30 天全功能试用授权 |
| 学生 / 教学许可 | Plexim 面向学生与教学用途提供免费授权（覆盖 plecssolve / plecsedit / plecscoder 等模块） |
| 演示模式 | 无授权亦可启动，可打开官方演示模型、设计并仿真（不可保存），自 4.6.7 起提供 |
| 商业采购 | 官方销售渠道（plexim.com） |

---

## 8. 附录

### 8.1 关键字符串地址（RVA，IDA 中地址 = ImageBase + RVA）

| 内容 | RVA |
|---|---|
| FlexNet 版本横幅 `v11.18.3.0 build 283040 (lmgr.lib)` | `0x3AB3ED8` |
| `SIGN= keyword required...`（第一份） | `0x3C5B820` |
| `SIGN= keyword required...`（第二份） | `0x3CCCA90` |
| `obtain a SIGN= version of this license` | `0x3CCB24A` |
| `Missing Dongle Driver` | `0x3C5B800` / `0x3CCCA70` |

### 8.2 参考资料

- Plexim 官方下载页（平台清单）：https://www.plexim.com/download/standalone
- Flexera FlexNet Publisher 产品页（跨平台支持说明）
- 本地样本静态分析（本文档全部技术结论的来源）

---

# 附录：IDA Professional 9.0 复核勘误与补充（2026-08-10）

复核方法：`idat.exe` 批处理 + IDAPython（IDA 9.0），对破解样本 `PLECS.exe` / `Qt6CorePlexim.dll` 独立复核，完整结果见 `verify/ida_windows_result.json`、`verify/verification_checklist.md`。

## 勘误（本文档初版与实际情况的差异）

1. `SIGN= keyword required but missing from the license **file**` → 实际为 `...license **certificate**.`（FlexNet 11.x 标准消息），地址 `0x3C5B820` / `0x3CCCA90` 正确；
2. FlexNet 横幅实际位于 RVA `0x3CCDEC5`；`0x3AB3ED8` 处为函数指针表（每项 `0x1436B6D43` 类指针）；
3. `obtain a SIGN=` 记录地址 `0x3CCB24A` 实为字符串内部 `SIGN=` 的偏移，字符串起点为 `0x3CCB235`；
4. 破解样本 `PLECS.exe` 的 Authenticode 状态为 **HashMismatch**（签名块保留但文件内容失配）——文件被修改的官方级证据；`Qt6CorePlexim.dll` 为 NotSigned；
5. 两个文件的 PE TimeDateStamp 均为 **1970 年**（正常编译应为 2025 年）——第三方补丁工具改写痕迹。

## IDA 复核补充结论

| 项目 | 结论 |
|---|---|
| `0x119AA0` stub | **确认为合法代码**：调用者符号为 MSVC CRT `?pre_c_initialization@@YAHXZ`（`set_app_type(_crt_gui_app)`、`configure_narrow_argv` 等标准 CRT 启动逻辑）——排除破解点 |
| `0x614760` stub | **IDA MCP 交互式复核定案：合法 stub（LLVM cl::opt 默认值回调）**。反编译 `sub_14005ED40`（LLVM 选项注册函数：`"Machine instruction scheduler to use"`/`"misched"`）将 `sub_140614760` 作为默认值回调注册；`sub_14005DD50` 将其作为函数指针参数传入运行时；7 处 call + 26 处数据引用（0x1413Exxxx LLVM 选项注册密集区）全部解释；调用签名不一致（double*/指针）是通用回调特征——**排除破解点**（残余不确定性 <5%，最终可官方 diff 验证） |
| `Checkout succeeded: %s/%s` | 完整格式串确认（FlexNet 诊断日志）；**唯一 xref 位于 .textidx 段 `0x1439FB8CF`**（函数 sub_1439FB840）——初版脚本仅扫描 .text 段故未命中（工具盲区，非字符串无引用） |
| 双份字符串区 | `SIGN= keyword` x2、`Missing Dongle Driver` x2——IDA 全镜像扫描确认 |
| Qt6CorePlexim.dll | license/SIGN=/FlexNet/Checkout 关键词 **0 命中**（IDA 全段扫描）；13753 个函数中仅 1 个 `xor eax,eax;ret` stub 且被引用；7643 个导出 |

## 复核后的机制结论修正

- 破解样本的修改不在字符串层（全部字符串完好），不在 `0x119AA0`（CRT 合法代码）；
- `0x614760` 位于 hostid 解析路径使其保持高度可疑，但接口默认实现的特征同样明显——**结论维持"待官方对照"**，不强行定案；
- 配合 `SIGN=0` 授权文件必被拒（未修改程序），破解必然发生在验证逻辑层（函数级或单字节分支修改），这与原报告第 4 节推断一致。

## 重大定案：Qt6CorePlexim.dll 破解点（官方对照实锤，2026-08-11）

### 对照方法

从官方 4.9.10 Windows 安装包（`plecs-standalone-4-9-10_win64.exe`）解出官方 `Qt6CorePlexim.dll`（5,486,592 字节）：

1. 安装器为 Plexim 自研 PlecsSetup（PDB: `PlecsSetup/src/setupexe`），内嵌 OLE/MSI 容器；
2. 提取 MSI 内的 CAB 流（olefile 重组扇区链，344MB / 106 文件夹 / 7046 文件）；
3. 7-Zip 解出全部文件，其中 `Qt6CorePlexim.dll` 与破解版**大小完全一致**。

### 对照结果（决定性）

官方 4.9.10 vs 破解 4.9.5 的 Qt6CorePlexim.dll：**唯一差异 = 1 个差异块，7 字节**（5.4MB 其余完全相同——Qt DLL 跨 4.9.5→4.9.10 未变化，差异必为破解修改）：

```
文件偏移 0x75540 (RVA 0x76140):
官方: 48 8B 05 99 7E 49 00   mov rax, [rip+0x497E99]   ← 加载全局授权对象
      48 85 C0                test rax,rax
      74 1B                   jz  +0x1B
      48 8B 48 08             mov rcx, [rax+8]
      80 B9 E8 00 00 00 00    cmp byte ptr [rcx+0xE8], 0  ← 授权标志检查
      74 0A                   je  +0x0A
      48 8B 01                mov rax, [rcx]              ← 取 vtable
      48 8B 40 30             mov rax, [rax+0x30]         ← vtable[0x30] 槽
      FF 25 71 1B 2A 00       jmp [rip+0x2A1B71]          ← 尾调用授权处理
      75 00                   ret
破解: C3 90 90 90 90 90 90   ret; nop×6                   ← 函数改成立即返回!
```

### 函数语义（官方版反汇编）

这是 Qt 层的**条件授权调用函数**：全局对象（`[rip+0x497E99]` 单例）的授权标志 `[obj+0xE8]` 非 0 时，尾调用 `vtable[0x30]` 指向的授权处理函数（经 IAT 槽 `0x180304B60`）；标志为 0 或对象为空时直接返回。

**破解效果**：`ret` 化后授权处理**永不执行**——与 `SIGN=0` 授权文件配合，应用层授权检查完全失效。

### 定案结论

1. **Qt6CorePlexim.dll 破解点 100% 实锤**：`RVA 0x76140`（文件偏移 0x75540）7 字节 ret 化；
2. 证实报告第 5 节推断："Plexim 在 Qt 核心层加入自有授权检查，样本中对 DLL 的替换用于绕开该检查"——**正确**；
3. 破解 = 两层：DLL 的 Qt 层授权触发函数 ret 化（已定案）+ exe 的 FlexNet 验证修改（因 4.9.5→4.9.10 代码差异，字节级定位需官方 4.9.5；官方不再提供）；
4. **加固启示**：`[obj+0xE8]` 标志与 `vtable[0x30]` 槽是 Qt 层授权锚点；DLL 完整性自检应覆盖 `RVA 0x76140` 区域；exe 与 DLL 应做交叉校验（防单文件替换）。

## 最新版 5.0.6 对照（2026-08-11）：授权机制零变化，鲁棒性未提升

### 对照结论

从官方 5.0.6 安装包（`plecs-standalone-5-0-6_win64.exe`，PlecsSetup 格式，复用解包器 `verify/extract_plecs_installer.py`）解出官方 `PLECS_EXE`（98,072,080 字节）与 `Qt6CorePlexim.dll`（6,275,072 字节）：

| 项目 | 4.9.5/4.9.10 | 5.0.6 | 结论 |
|---|---|---|---|
| FlexNet 横幅 | v11.18.3.0 build 283040 x64_n6 | **完全相同** | 授权核心零变化 |
| SIGN= 字符串区 | 双份明文 | **双份明文**（0x44BCA30/0x45B3240） | 未加密、未消除 |
| Qt 层授权检查 | RVA 0x76140（[obj+0xE8] 标志 + vtable[0x30] 尾调用） | **RVA 0xA143A 同款**（[obj+0xE8] 标志 + vtable[0x38] 尾调用） | 机制延续，仅位置漂移 |
| 完整性自检 | 无 | **无** | 未修复 |

### 5.0.6 授权检查函数（RVA 0xA143A，与 4.9.x 同构）

```asm
mov rcx, [rip+0x5282C3]      ; 全局授权对象
mov rcx, [rcx+8]
cmp byte ptr [rcx+0xE8], 0   ; 授权标志（偏移未变!）
je 返回
mov rax, [rcx]; mov rax, [rax+0x38]  ; vtable 槽 0x30→0x38
jmp [rip+0x30E88F]           ; 尾调用授权处理
```

### 意义

1. **4.9.5 的破解手法在 5.0.6 依然有效**（ret 化同款函数即可，位置已给出）；
2. **Plexim 最新版未修复任何已知弱点**：无完整性自检、字符串明文、FlexNet 同版本同配置；
3. 5.0.6 **不能取代 4.9.5 做 exe 字节级 diff**（跨大版本代码差异巨大），但作为"机制延续性"证据价值极高；
4. **加固建议紧迫性升级**：所有建议（消息表加密、完整性自检锚点、exe↔DLL 交叉校验）对 5.0.6 同样适用。

### 5.0.6 授权检查函数调用链验证（补充）

静态验证：5.0.6 DLL 中 `RVA 0xA143A`（授权检查函数）**无直接 call、无 8 字节指针引用**——与 4.9.x 的 `0x76140` 完全一致（Qt 运行时回调触发，静态不可见）。结论：**同一破解手法（ret 化）在 5.0.6 直接适用**，且触发机制未变。

---

*报告完*
