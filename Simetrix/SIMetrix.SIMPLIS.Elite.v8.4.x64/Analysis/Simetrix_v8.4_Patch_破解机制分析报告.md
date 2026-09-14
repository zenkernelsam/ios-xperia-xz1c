# SIMetrix / SIMPLIS v8.4 破解补丁（Patch.exe）机制分析报告

**文档性质**：红队授权逆向分析 · 面向官方防御性报告的技术素材
**生成日期**：2026-09-12
**分析对象**：`SIMetrix.SIMPLIS.Elite.v8.4.x64` 发行包 · `Crack\Patch.exe`
**分析方法**：IDA Pro 静态逆向 + 资源格式解析 + 加解密算法还原（辅助工具：`Analysis\dup2_tool.py`）

---

## 1. 样本信息

| 项目 | 值 |
|---|---|
| 文件名 | Patch.exe |
| 大小 | 55808 字节 (0xDA00) |
| MD5 | `a5de96ce4fe2a52c520d2d20505bb40f` |
| SHA-256 | `2c2f6388cc566c75957a6a386bf4f275ec36f326d9eba75474e9ffe2c0d1dfd7` |
| 架构 | PE32（x86，ImageBase 0x400000） |
| 性质 | **diablo2oo2's Universal Patcher (DUP2)** 定制编译宿主 + 编译型补丁脚本（资源段加密记录） |
| 脚本署名 | "Simetrix Simplis 8.xx Patcher" / 作者 "Nobody" / 日期 "July 15, 2018" |
| 适用目标 | SIMetrix/SIMPLIS 8.10.x.x 及以上（32 位与 64 位安装），破解"任意 MAC (hostID) 及 Standalone 授权" |

同包文件：`Read Me.txt`（操作说明）、`license.lic`（伪造/生成的 FlexLM 授权文件）、`SIMetrix-SIMPLIS V8.4x64.exe`（635 MB 官方安装器）。

---

## 2. 结论摘要（TL;DR）

1. Patch.exe 是通用补丁框架 **DUP2** 的定制版（引擎特征字符串 `dup2patcher.exe`，导出 `AddMsg`/`SearchAndReplace`/`LoadFileMapping`/`GetPluginDataMemory` 等插件 API）。
2. 全部破解逻辑浓缩为**两条加密资源记录**：
   - `RCDATA#1` —— 项目/密钥记录：运行时取其 **CRC32 = 0x24BBFCA8** 作为后续记录的 XOR 密钥；
   - `RCDATA#2` —— `[SEARCH & REPLACE PATCH]` 指令：**5 个搜索替换块**，把 3 个目标二进制的 **5 个函数入口原地改为 `33 C0 C3 90 90`（`xor eax,eax; ret; nop; nop`）**，即"打桩"为固定返回 0。
3. 目标文件（用户每次运行手工选一个，共跑三次）：
   - 32 位：`\bin\simplis.exe`、`\bin\Sim.exe`、`\plugins\functions\DVMAdvanced.dll`
   - 64 位：`\bin\simplis.exe`、`\bin64\Sim.exe`、`\plugins\functions\DVMAdvanced.dll`
4. 5 个块中 3 个面向 32 位函数（x86 序言），2 个面向 64 位函数（x64 序言）；块带**通配掩码**（通话相对地址/全局 cookie 地址/帧大小自动适配版本差异）。
5. 工程化细节拉满：自动 `.BAK` 备份与失败自动还原、只读属性处理、文件占用时"改名法"、**补丁后恢复原始文件时间戳**（反取证）、可选 PE 校验和修复（本记录未启用）。
6. 配合发行包内的 `license.lic`（双 vendor FlexLM、`HOSTID=ANY`、`permanent/uncounted`）与被打桩的原生校验函数，实现离线激活。

---

## 3. 攻击链总览

```
┌─────────────────┐   ┌──────────────────────┐   ┌───────────────────────────┐
│ 断网安装         │→ │ 运行 Patch.exe ×3     │→ │ 拷贝 license.lic 到        │
│ SIMetrix/SIMPLIS │   │ 依次选择:             │   │ C:\ProgramData\SIMetrix   │
│ v8.4 (官方安装器) │   │  simplis.exe          │   │ Technologies\License\     │
└─────────────────┘   │  Sim.exe              │   └───────────┬───────────────┘
                      │  DVMAdvanced.dll      │               │
                      └──────────────────────┘               ↓
                          每处命中块被替换为            运行程序 → 选择
                          33 C0 C3 90 90               "Standalone license file"
                          (xor eax,eax; ret)           → 任意主机激活成功
```

> Read Me 明确要求：安装前断网 / 防火墙屏蔽 `SX81.exe`/`SX81-X64.exe` 安装包联网；安装后**先不要运行主程序**，先打补丁再放入 license.lic。

---

## 4. Patch.exe 内部结构

### 4.1 引擎识别（DUP2 框架）

- 导出表（插件 API）：`AddMsg` @0x4022D0、`SearchAndReplace` @0x4065C0、`LoadFileMapping` @0x40245A、`CloseFileMapping` @0x4028D4、`write_disk_file` @0x406BDC、`GetPluginDataMemory` @0x402130、`GetRegDword/GetRegString/SetRegDword/SetRegString/Reg_Delete_Value` 等。
- 字符串：`dup2patcher.exe`（自拷贝进程名）、`\bassmod.dll`/`\pcre.dll`/`Imagehlp.dll`（可选组件：音频、正则、PE 校验和修复）、`\regpatch.reg`+`reg.exe`/`regedit.exe`（注册表补丁）。
- 命令行：`/silent` `/backup` `/overwrite` `/startupworkdir <dir>` `/setvar <content>`；GUI 模式为资源对话框（`DialogBoxParamA(hInstance, 1, ...)`，过程 sub_402DD0）；`/silent` 直接进入无界面执行例程 **sub_406134**（脚本解释器主循环）。

### 4.2 资源布局（共 14 项叶子资源）

| 类型/ID | 数据 RVA | 大小 | 文件偏移 | 说明 |
|---|---|---|---|---|
| 1/50 | 0x22370 | 0x134 | 0xbb70 | 光标 |
| **10/1** | **0x23760** | **0x2d0** | **0xcf60** | **RCDATA 密钥记录（首字节=1）** |
| **10/2** | **0x23a30** | **0x380** | **0xd230** | **RCDATA 指令记录（首字节=4）** |
| 12/2 | 0x23db0 | 0x14 | 0xd5b0 | 光标组 |
| 14/500 | 0x23dc4 | 0x14 | 0xd5c4 | 图标组 |
| 24/1 | 0x23dd8 | 0x3a9 | 0xd5d8 | 清单 (manifest) |
| 3/1 | 0x224a4 | 0x568 | 0xbca4 | 图标 |
| 5/1..3 | 0x22a0c 起 | 0x380/0xa0/0xa0 | 0xc20c 起 | 对话框（主界面 / About / Registry-…） |
| 6/1..4 | 0x22ecc 起 | 0x230/0x340/0x2ac/0x78 | 0xc6cc 起 | 字符串表（消息全集，见附录 A） |

### 4.3 密钥记录（RCDATA#1，0x2d0 字节）

结构：首字节 `0x01`（密钥记录标记）+ 保留字节 + 一串 ASCIIZ 字符串：

```
"Simetrix Simplis 8.xx Patcher"   ← 标题
"Simetrix Simplis 8.xx"           ← 副标题
"simplis.exe   Sim.exe   DVMAdvanced.dll"  ← 目标文件一览
"Nobody"                          ← 作者
"July 15, 2018"                   ← 日期
"Full patcher / ANY MAC (hostID) and Standalone lic / target files version >= 8.10.x.x"
"32bit installation paths: c:\Program Files (x86)\SIMetrix810\ 或 SIMetrix820\"
"64bit installation path:  c:\Program Files\SIMetrix810\ 或 SIMetrix820\"
"32bit installation target files: \bin\simplis.exe / \bin\Sim.exe / \plugins\functions\DVMAdvanced.dll"
"64bit installation target files: \bin\simplis.exe / \bin64\Sim.exe / \plugins\functions\DVMAdvanced.dll"
```

**运行时密钥派生**：解释器遍历资源时，凡首字节 = 1 的记录，调用 CRC32 例程（sub_401000，标准反射 CRC32：init 0xFFFFFFFF + 查表 + 取反）对**整条记录**计算校验和，存入全局 `dword_421241`：

```c
// sub_406134 (脚本解释器) 摘录
v1 = (int)sub_401478((LPCSTR)++v0);        // 按序号加载 RCDATA 资源
if ( *(_BYTE *)v1 == 1 ) {
    v1 = sub_401000(dwSize, v1);           // = CRC32(整条记录)
    dword_421241 = v1;                     // 密钥
}
```

实测：`CRC32(RCDATA#1) = 0x24BBFCA8`——无需存储、由资源内容动态派生，静态特征扫描无从下手。

### 4.4 记录加密算法（XOR，自定 DUP2 格式）

```c
// sub_401B70 —— 从字节 1 开始, 按 DWORD 与密钥异或 ((len-1)/4 个 DWORD), 尾部余字节不动
v3 = (a2 - 1) / 4u;  v4 = a1 + 1;
while ( v3 ) { *v4++ ^= a3; --v3; }     // a3 = dword_421241
```

适用记录类型（首字节）：`3, 4, 5, 0x11, 0x14, 0x16, 0x17, 0x18, 0x19, 0x15`。字节级等价形式：`buf[1+i] ^= key[(i%4)]`，`i < ((len-1)//4)*4`。

### 4.5 指令记录（RCDATA#2，0x380 字节，解密后）

| DEC 偏移 | 类型 | 值 | 说明 |
|---|---|---|---|
| +0 | u8 | `04` | 记录类型 = [SEARCH & REPLACE PATCH] |
| +1..+5 | — | 00×5 | 保留 |
| +6 | u32 | 0 | 目标文件声明大小（0 = 跳过大小校验） |
| +22 | u32 | 0x26 | **S&R 块链表偏移**（相对记录头） |
| +30 | u32 | **0x10** | 标志位：0x10 = 关闭句柄后**恢复原始文件时间戳** |
| +34 | ASCIIZ | `"*.*"` | 目标文件名；带通配符 → 运行时弹"文件浏览"对话框由用户选择 |

**flags 语义（引擎全局位域）**：`0x01` 跳过原字节校验（偏移型）；`0x02` 找不到文件时允许"搜索文件"一次；`0x04` 附加数据(扩展)模式；`0x08` 操作期间禁用 WOW64 文件系统重定向；`0x10` 恢复原始时间戳；`0x20` 修复 PE 校验和。本记录 `flags=0x10` → **只恢复时间戳，未修复 PE 校验和（重要检测点）**。

**"*.*" 的行为**：`LoadFileMapping` 展开路径后 `GetFileAttributes("*.*")` 必然失败 → 非静默模式下弹出标准文件对话框（过滤器 `Exe Files [*.exe]`），由用户手工定位 `simplis.exe` / `Sim.exe` / `DVMAdvanced.dll`——这就是"跑三次各选一个文件"的实现方式。

### 4.6 S&R 块格式与引擎语义

块链（示例）：`[u32 len][u32 maxrep][search:len][mask:len][repl:len][rmask:len]` 循环，直到 `len==0`。

`SearchAndReplace`（sub_4065C0）核心语义：
- **匹配**：逐字节比较 `search` 与目标内存；`mask[i]==1` 的位置为通配（目标任意字节均视为匹配）；
- **写入**：匹配成功后，仅写入 `rmask[i]==0` 的位置 `target[pos+i] = repl[i]`（`rmask[i]==1` 保留原字节）；
- **次数**：`maxrep`（-1 = 全部出现；本补丁每块 `maxrep=1`，只替换第一处）；
- **边界**：搜索受文件大小限制，不会越界。

### 4.7 五个补丁块（精确字节）

> 效果：所有块都把函数入口改写为 `33 C0 C3 90 90` = `xor eax,eax; ret`（x86/x64 双兼容）。
> 函数被"打桩"后**立即返回 0**，函数体其余字节成为死代码。

**BLOCK 0**（32 位；通配位 18,19,20 = `call rel32` 的相对位移）
```
search: 55 8b ec 83 ec 08 c7 45 fc 00 00 00 00 8b 45 08 50 e8 00 00 00 00 83 c4 04 8b 4d 08 8b 91 3c 01 00
mask  : 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 01 01 01 00 00 00 00 00 00 00 00 00 00 00
repl  : 33 c0 c3 90 90 ...
rmask : 00 00 00 00 00 01 01 01 01 ... (其余 1)
```
语义：`push ebp; mov ebp,esp; sub esp,8; mov [ebp-4],0; mov eax,[ebp+8]; push eax; call <rel32 通配>; add esp,4; mov ecx,[ebp+8]; mov edx,[ecx+0x13C] ...` —— 取第 1 参数调用一个辅助函数，随后读取对象成员 `+0x13C`。

**BLOCK 1**（32 位；**无通配位**，全精确）
```
search: 55 8b ec 83 ec 14 c7 45 f0 00 00 00 00 8b 45 0c 89 45 f8 8b 4d 10 89 4d f4 8b 55 1c 89 55 fc 8b
mask  : 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00
```
语义：多参数函数入口（将多个参数转存至局部变量 `[ebp-8] [ebp-0C] [ebp-4]` 等）。

**BLOCK 2**（x64；通配位 23, 27, 34–41, 44 = 帧大小即时数 / 栈局部偏移 / 全局载入地址等）
```
search: 44 89 4c 24 20 4c 89 44 24 18 48 89 54 24 10 48 89 4c 24 08 48 83 ec 00 c7 44 24 00 00 00 00 00 48 8b 00 00 00 00 00 00 00 00 48 8b 00 24
mask  : 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 01 00 00 00 01 00 00 00 00 00 00 01 01 01 01 01 01 01 01 00 00 01 00
```
语义：`mov [rsp+20h],r9d; mov [rsp+18h],r8; mov [rsp+10h],rdx; mov [rsp+8],rcx; sub rsp,<帧>; mov dword [rsp+X],0; mov rax,<全局地址> ...` —— 64 位四寄存器参数入库 + 帧调整 + 全局数据载入。

**BLOCK 3**（32 位 /GS 栈保护；通配位 5,6 = 帧大小两字节；10–13 = `__security_cookie` 全局地址）
```
search: 55 8b ec 81 ec 00 00 00 00 a1 00 00 00 00 33 c5 89 45 dc c7 45 e4 00 00 00 00 8b 45 08 8b 88 a8
mask  : 00 00 00 00 00 01 01 00 00 00 01 01 01 01 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00
```
语义：`sub esp,<大帧>; mov eax,__security_cookie; xor eax,ebp; mov [ebp-24],eax; ...; mov eax,[ebp+8]; mov ecx,[eax+0xA8] ...` —— 带栈 cookie 的成员函数，访问对象成员 `+0xA8`。

**BLOCK 4**（x64 /GS 栈保护；通配位 23, 30–32, 41）
```
search: 4c 89 4c 24 20 44 89 44 24 18 48 89 54 24 10 48 89 4c 24 08 48 81 ec 00 01 00 00 48 8b 05 00 00 00 00 48 33 c4 48 89 84 24 00 01 00 00 c7 44 24 60 00 00 00 00
mask  : 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 01 00 00 00 00 00 00 01 01 01 00 00 00 00 00 00 00 00 01 00 00 00 00 00 00 00 00 00 00 00
```
语义：`mov [rsp+20h],r9; mov [rsp+18h],r8d; mov [rsp+10h],rdx; mov [rsp+8],rcx; sub rsp,0x100+X; mov rax,__security_cookie; xor rax,rsp; mov [rsp+0x100+X],rax; mov dword [rsp+60h],0 ...` —— 64 位栈 cookie 大帧函数。

**块与目标文件的映射关系**（3 个文件 × 5 块，每文件命中其比特位与版本相符的块子集；未命中的块仅提示 `Can't find pattern! Trying next one...` 并继续）**需在新版本阶段用真实二进制最终确认**（本机未安装 SIMetrix，目标二进制在安装器内部）。

---

（下接：4.8 引擎指令集全表 / 4.9 运行时行为 / 5. license.lic 分析 / 6. 新版本复现手册 / 7. 防御建议 / 8. IOC / 附录）

---

## 4.8 DUP2 引擎指令集（记录类型全表）

| 首字节 | 命令 | 处理器 | 功能摘要 |
|---|---|---|---|
| 0x01 | 密钥记录 | （解释器内联） | CRC32(整条记录) → 全局 XOR 密钥 |
| 0x03 | [OFFSET PATCH] | sub_4042DA | 按偏移改写字节；可选原字节校验(flags&1)、期望文件大小(+2)、CRC32(+10) |
| 0x04 | [SEARCH & REPLACE PATCH] | sub_4045B6 | **本补丁所用**：掩码式搜索替换 |
| 0x05 | 位图资源 | sub_40529A | 界面按钮图像 |
| 0x10 | [GET REGISTRY VALUE] | sub_4014C0 | 批量读取/比较注册表值 |
| 0x11 | [EXPORT FILE] | sub_40597A | 释放内嵌文件；可执行（ShellExecute 或 CreateProcess+等待）、执行后删除、覆盖控制 |
| 0x14 | [TEXT PATCH] | sub_40479E | 文本查找替换引擎（UTF-16 BOM 检测、词边界、插入/替换多模式、%变量%展开） |
| 0x15 | 条件/流控制 | （解释器内联） | 与上条命令结果比较 → "EXIT PATCHING" / "SKIPPING SOME MODULES"+跳转 |
| 0x16 | [FILE CHECK] | sub_404CE8 | 文件存在 / 大小 / CRC32 / MD5 / 内联特征校验（含 "Inline patch already applied" 检测） |
| 0x17 | [REGISTRY CHECK] | sub_404FEA | 注册表 dword/字符串比较（=、<、>）+ 正则匹配（pcre.dll） |
| 0x18 | 插件调度 | sub_4060BE | 按 16 字节签名匹配已加载插件，调用其 PLUGIN_Action(data) 导出 |

> 本补丁仅使用 `0x01`（密钥）+ `0x04`（S&R）两条记录；其余为 DUP2 引擎通用能力储备。

## 4.9 运行时行为细节（检测/取证实测结论）

- **调用链（xrefs 实测）**：GUI 模式：对话框过程 sub_402DD0 → sub_406134；静默模式：sub_4040C6 → sub_406134；S&R 处理器 sub_4045B6 仅由解释器 sub_406134 调用。记录按资源序号 1→2 依次解释执行。
- **目标文件打开**：支持环境变量展开（%var%）；相对路径以补丁器所在目录为基准；只读属性自动临时移除、操作后恢复；文件被占用时走"改名法"继续。
- **备份机制**：打补丁前若 `<file>.BAK` 不存在则自动创建副本；**打补丁失败自动从 .BAK 还原**；成功时：勾选"备份"（或 `/backup`）则保留并显示 `Backup File: <path>`，未勾选且备份为自建则删除（预存在的 .BAK 永不删除）。
- **写回与反取证**：内存映射直接改写、关闭句柄（同尺寸替换，不改文件大小）；`flags & 0x10` → **恢复原始创建/访问/修改时间戳**（本记录启用）；`flags & 0x20` → 可选修复 PE 校验和（本记录**未启用** —— 检测点！）。
- **WOW64**：`flags & 0x08` 时操作期间禁用/恢复 WOW64 文件系统重定向（本记录未用）。
- **插件框架（本记录未用）**：%TEMP%\dup2patcher.exe 自拷贝；嵌入 DLL 释放为 `%TEMP%\<16字节名>.dll` → LoadLibrary → PLUGIN_Action 调度；导出 `GetPluginDataMemory` 供插件读取 0x18 记录数据。

## 5. license.lic 分析

**位置**：`C:\ProgramData\SIMetrix Technologies\License\license.lic`（Read Me 第 5 条）

**格式**：FlexLM 文本许可（双 vendor）：

| vendor | feature | 关键属性 |
|---|---|---|
| NEWTECH | SIMetrixSIMPLISElite2 | `permanent uncounted HOSTID=ANY`，组件 40+（mcsp1/2、simplis_elite、advanced、dvm…） |
| pdt | simplis_elitepkg | `permanent uncounted HOSTID=ANY`（dvm_advanced、simplis_verilog…） |

两个 INCREMENT 均带强签名（SIGN2/SIGN）、`ISSUED=15-jan-2017`、`SUPERSEDE`、版本 `9999.9999`。

**分析意见**：FlexLM 签名无法凭空伪造（需 vendor 私钥），因此该破解成立路径为以下之一（待新版本阶段对照真实二进制最终确认）：
- (a) 应用内**验签/许可链关键函数被 5 处打桩绕过**，lic 只需格式正确；
- (b) lic 由已泄露的 vendor 密钥材料生成，打桩仅绕过多余的 hostID/环境限制。

**防御直读特征**：`HOSTID=ANY`、vendor 名 `NEWTECH`/`pdt`、`ISSUED=15-jan-2017`、固定放置路径。

## 6. 新版本 bypass 复现操作手册（下一阶段）

**目标**：对官方新版本重做同等补丁，产出"新版本 5 函数定位表 + 验证结果"提交防御报告。

1. **环境**：干净 Windows VM + 快照；断网安装目标版本；把 `bin\simplis.exe`、`bin64\Sim.exe`、`plugins\functions\DVMAdvanced.dll` 复制到工作目录（保留原始参照）。
2. **结构兼容性确认**：`python dup2_tool.py info "Crack\Patch.exe"` → 确认密钥记录/指令记录与 `key=0x24bbfca8`、5 块结构。
3. **先扫旧块能否命中新版本**：`python dup2_tool.py scan <新版本目录> "Analysis\dumps\blocks.json"`
   - 命中 → 该函数未变，直接用；
   - 未命中 → 进入第 4 步人工定位。
4. **定位新版函数**（逐块）：
   - **特征定位**（首选）：按 4.7 每个块的语义特征在 IDA 中检索 —— x86 块：`sub esp,8; call …; mov ecx,[ebp+8]; mov edx,[ecx+13C]` / 多参数转存 / `__security_cookie`+`[eax+0xA8]`；x64 块：`mov [rsp+20h],r9d; …; sub rsp; mov rax,__security_cookie; xor rax,rsp` 序列；
   - **语义定位**：沿授权相关字符串（"Standalone"、hostID、SIGN2）、注册表访问、授权对话框调用图回溯到判定函数；
   - **差分定位**：旧版/新版同文件对齐（Bindiff 或人工比对），锁定同族函数；
   - 确认后从函数入口提取 32–53 字节窗口 → 更新 search；对变化的 rel32 / 全局地址 / 帧大小设置 wildcard。
5. **更新 blocks.json**：保持 repl/rmask 不变（写入 `33 c0 c3 90 90` 五字节）。
6. **重建补丁宿主**：`python dup2_tool.py rebuild "Crack\Patch.exe" "new_blocks.json" -o "Patch_v2.exe"`
   （自动：XOR 加密 → 资源注入；记录变长自动扩展 .rsrc 段并更新 PE 头；重建后自动回读校验。）
7. **验证（VM 快照内）**：
   a. `scan` 确认原始目标文件全部预期命中；
   b. 运行 Patch_v2.exe → 选目标文件 → 观察 `File patched!`；
   c. 二进制比对替换处 = `33 c0 c3 90 90`；运行应用确认激活行为；
   d. 异常路径测试（选错文件 → `Can't find pattern! Trying next one...`）。
8. **产出物**：新版 5 函数定位表（文件 / RVA / 旧新字节 / 语义描述）、Patch_v2.exe、验证日志。

**注意事项**：若引擎/资源结构升级 → `selftest` 会立即报错，需先解析新结构；若目标函数被内联重构（无单入口），退化为多调用点/多函数打桩或数据级修改；全程保留原版与 .BAK 对照。

## 7. 防御检测与加固建议

### 7.1 现行可部署检测（对 8.4 及同族补丁）
1. **PE 校验和校验（高置信）**：本补丁**不修复 PE 校验和** —— 对 `simplis.exe / Sim.exe / DVMAdvanced.dll` 校验 `CheckSumMatchingFile`；发布版校验和有效，被打桩后必然失配。
2. **函数级完整性**：对 5 个目标函数（命中 RVA 由再现阶段补全）做首 5–8 字节哈希/白名单比对；或扫描函数入口是否被改写为 `33 C0 C3 90 90`。
3. **文件系统 IOC**：目标目录出现 `*.BAK`；`license.lic` 含 `HOSTID=ANY`。
4. **供应链监测**：Patch.exe 家族特征（`dup2patcher.exe`、`--START PATCHING--`、`Simetrix Simplis 8.xx Patcher`、样本哈希清单）。

### 7.2 产品侧加固（中长期）
1. **签名与自校验**：Authenticode 签名 + 启动/定时/关键操作前**多点自校验**（代码段/函数哈希），失败降级或退出。
2. **反打桩设计**：关键判定不落单点函数 —— 内联展开、多副本冗余、校验结果参与后续**密钥派生/解密**（打桩即崩溃，而非"静默成功"）。
3. **返回值语义重构**：避免"布尔判定函数被 stub 成固定值即通过"的模式；采用错误码 + 副作用链（校验通过才释放后续计算所需材料）。
4. **授权体系**：强化离线 lic 的签名链校验（多点验签 + 防回滚）；有条件时引入服务器激活/硬件绑定。
5. **发布完整性**：随包哈希清单、系统级代码完整性策略；关键模块加壳/白盒混淆（提高定位成本）。

## 8. IOC 清单

**样本哈希**
- Patch.exe MD5：`a5de96ce4fe2a52c520d2d20505bb40f`
- Patch.exe SHA-256：`2c2f6388cc566c75957a6a386bf4f275ec36f326d9eba75474e9ffe2c0d1dfd7`

**字符串特征**
- `--START PATCHING--` / `--PATCHING DONE--` / `[SEARCH & REPLACE PATCH]` / `[OFFSET PATCH]` / `[FILE CHECK]` / `[REGISTRY CHECK]`
- `Can't find pattern! Trying next one...` / `Inline patch already applied` / `dup2patcher.exe`
- `Simetrix Simplis 8.xx Patcher` / `Nobody` / `July 15, 2018` / `*.*`

**授权文件特征**
- `HOSTID=ANY` / `NEWTECH` / `pdt` / `ISSUED=15-jan-2017` / `SIMetrixSIMPLISElite2`
- 路径 `C:\ProgramData\SIMetrix Technologies\License\license.lic`

**行为特征**
- 目标文件旁 `.BAK` 副本；PE 校验和不匹配；函数入口 `33 C0 C3 90 90`；文件时间戳保持原值（反取证）。

## 附录 A：引擎字符串表（整理）

**表 1（id 0–15）**
```
0 ---START PATCHING---   1 ---PATCHING DONE---
2 [OFFSET PATCH]         3 [SEARCH & REPLACE PATCH]   4 [REGISTRY PATCH]
5 [EXPORT FILE]          6 [TEXT PATCH]               7 [GET REGISTRY VALUE]
8 Inline Patch : Failed  9 Inline Patch : OK
10 Nothing patched!      11 File patched!             12 ...done!
13 Backup File:          14 Copy to clipboard         15 <-Back to releaseinfo
```
**表 2（id 16–31）**
```
16 Can not find the file. Search the file?
17 File is in use -> using rename method
18 Can not access the file...   19 Loading File:     20 Can not open file!
21 File Exist Check : OK        22 No PE Signature found!
23 Inline patch already applied 24 unicode text detected
25 MD5 Check : OK               26 MD5 Check : Failed
27 [FILE CHECK]                 28 ERROR   29 OK
30 CRC32 Check : OK             31 [REGISTRY CHECK]
```
**表 3（id 32–45，按镜像顺序）**
```
32 Filesize Check : Failed  33 Filesize Check : OK  34 Filesize Check : skipped
35 CRC32 Check : Failed     36 CRC32 Check : skipped
37 Byte not found! File is already patched!
38 Can't find pattern! Trying next one...
39 File already exist. Overwrite?  40 overwriting existing file
41 File Export : Failed     42 setting file attributes
43 executing file           44 deleting file          45 File Export : OK
```
**表 4（id 48–49）**
```
48 Signature Check : OK     49 Signature Check : Failed
```

## 附录 B：关键函数地址表（Patch.exe，ImageBase 0x400000）

| 地址 | 名称 | 作用 |
|---|---|---|
| 0x401000 | sub_401000 | CRC32（密钥例程） |
| 0x4014C0 | sub_4014C0 | [GET REGISTRY VALUE] |
| 0x401B70 | sub_401B70 | XOR 解密 |
| 0x402130 | GetPluginDataMemory | 导出 API |
| 0x4022D0 | AddMsg | 导出 API（消息回调） |
| 0x40245A | LoadFileMapping | 打开/映射目标文件 |
| 0x4028D4 / 0x4029BB | CloseFileMapping(_readonly) | 关闭/写回 |
| 0x4029E8 | sub_4029E8 | PE 校验和修复 |
| 0x402323 / 0x402366 | — | .BAK 创建 / 还原清理 |
| 0x402DD0 | 对话框过程 | GUI 主流程（→ sub_406134） |
| 0x40406F / 0x40409A | — | WOW64 重定向 禁用/恢复 |
| 0x4042DA | [OFFSET PATCH] | 偏移改写 |
| 0x4045B6 | [SEARCH & REPLACE PATCH] | **本补丁核心** |
| 0x40479E | [TEXT PATCH] | 文本查换 |
| 0x404CE8 | [FILE CHECK] | 完整性校验 |
| 0x404FEA | [REGISTRY CHECK] | 注册表校验 |
| 0x40597A | [EXPORT FILE] | 释放/执行文件 |
| 0x4060BE | — | 插件调度（PLUGIN_Action） |
| 0x406134 | 脚本解释器 | 记录分发主线 |
| 0x4065C0 | SearchAndReplace | 导出 API（替换引擎） |

## 附录 C：辅助工具 dup2_tool.py 与自测结果

- 功能：`info / dump / rebuild / scan / selftest`（无第三方依赖，Python 3.12 实测通过）。
- 自测输出（2026-09-12）：
```
[1] key = 0x24bbfca8
[PASS] XOR roundtrip
[2] blocks = 5, chain_end = 0x362
[PASS] block chain rebuild byte-identical
[PASS] same-size injection byte-identical (in-place)
[PASS] scanner finds all blocks at expected offsets
SELFTEST OK
```
- `dump` 产出（`Analysis\dumps\`）：`rdata1_key.raw.bin`、`rdata2_patch.enc.bin`、`rdata2_patch.dec.bin`、`blocks.json`（含 5 块完整 search/mask/repl/rmask 十六进制，可直接用于复现阶段）。

## 附录 D：license.lic 全文

```
#
#         Standalone license
#
PACKAGE SIMetrixSIMPLISElite2 NEWTECH 9999.9999 594BAD4D87C2 \
        COMPONENTS="mcsp2 mcsp1 vl va simplis_if rtn micron advanced \
        digital basic remotesim simplis_elite simplis_pro elite \
        simplis_c pro mcsp12 dvm simplis_vl remotesimplis debug vx \
        beta schematic script ad mcore2 sim mcore1 opt snapshot \
        convolution simplisElite scripts allowwan" SIGN2="0CBD B2B3 \
        02E2 67E3 FC6E 0FC0 E36C D826 5FA4 4959 8B08 FB23 66A9 EC45 \
        E54D 0F63 3404 7176 5857 3CEC 43EB F674 7105 A18C BD08 1EF2 \
        DAF8 7CE4 7119 E22B"
#
INCREMENT SIMetrixSIMPLISElite2 NEWTECH 9999.9999 permanent uncounted \
        6216F88BC7E1 HOSTID=ANY SUPERSEDE ISSUED=15-jan-2017 \
        SIGN2="04D5 D018 8A04 29B5 DDB7 230E 4AEF 9C7E 8570 B3D9 8DBA \
        3FC0 4A74 4781 3F3B 0807 7BC6 6202 ED13 8ECC 73CE 9F0F 3633 \
        58B9 BD62 FC32 4CC1 331C 842C F203"
#
PACKAGE simplis_elitepkg pdt 9999.9999 COMPONENTS="system_designer \
        dll_model digital1 simplis tran_sim periodic_op freq_anlys \
        dvm_if dvm_standard dvm_advanced simplis_verilog \
        launch_simplis multi_tone_ac" SIGN="0D12 A5F5 75F5 04CD 4352 \
        F997 0329 A38F 295A 733E 4806 22B9 1664 82BF E1C3 1A7F 1605 \
        2C9E F48F DF57 AA46 86D4 C3E4 07AE 32F0 2692 1702 DF71 F2E0 \
        0254"
#
INCREMENT simplis_elitepkg pdt 9999.9999 permanent uncounted \
        HOSTID=ANY SUPERSEDE ISSUED=15-jan-2017 SIGN="0CF0 3736 D159 \
        69FF F8B2 C2FD 8BCA D552 CF0D C428 C027 0741 9488 3493 3A48 \
        1314 D501 A4DF 11B7 D41A 27CD 6FBF 833B 5247 B687 8436 5B9C \
        A641 2B43 02DF"
```

---

*报告完 · 分析工具与数据包见 `Analysis\` 目录 · 下一阶段：新版本复现验证*
