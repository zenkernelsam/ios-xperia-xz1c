# PLECS 取证结论 IDA 复核清单

## 5.0.6 最新版对照（2026-08-11，官方安装包解包 + IDA 交互）

### 结论：授权机制零变化，鲁棒性未提升

| 项目 | 4.9.5/4.9.10 | 5.0.6 | 状态 |
|---|---|---|---|
| FlexNet 版本 | v11.18.3.0 build 283040 | 完全相同 | ✅ |
| SIGN= 字符串区 | 双份明文 | 双份明文（0x1444BE630/0x1445B4E40） | ✅ 未加密 |
| Qt 层授权检查 | DLL RVA 0x76140 | DLL RVA 0xA143A（同款，[obj+0xE8] 标志未变，vtable 槽 0x30→0x38） | ✅ 机制延续 |
| 授权函数静态引用 | 无（运行时回调） | 无（同） | ✅ 一致 |
| QtPlexim 命名空间 | 是 | 是（decompile 确认 QString） | ✅ |
| 完整性自检 | 无 | 无 | ❌ 未修复 |
| exe 0x140614760 处 | 3 字节 stub（LLVM 回调，合法） | 完整大函数 sub_140612280（0x2B84） | ✅ 版本布局差异佐证 |

**含义**：4.9.5 的破解手法（ret 化 DLL 授权检查函数 + 绕过 FlexNet checkout）在 5.0.6 直接适用；加固建议对最新版同样紧迫。

### 工具限制记录

- 5.0.6 数据库上 `get_xrefs_to` 持续不可用（空响应，重启插件无效），`get_function_by_address`/`decompile_function`/`list_functions` 正常——插件对 xref API 的兼容限制，已用静态分析替代。

### SIGN= 引用链静态验证（替代结果）

- 5.0.6 第一份 SIGN= 字符串（RVA 0x44BC630）：**1 处活跃 RIP-relative 引用**（LEA @ RVA 0xC6E2F8 → 巨型 Qt 错误分发函数 `sub_140C6BD20`，0x4CC8 字节，含大量 "error" 字符串处理）；
- 第二份（RVA 0x45B2E40）：无直接引用（死数据/经 .textidx）；
- 与 4.9.5 对比：4.9.5 的 SIGN= 字符串无直接 xref（Windows 版通过消息机制间接引用）；5.0.6 的 Qt 层错误分发更活跃——**授权错误处理路径存在于 Qt 层（sub_140C6BD20 为 5.0.6 潜在锚点）**。

---

## IDA MCP 交互式复核补充（2026-08-10 夜间，Windows 样本）

### W-A1 最终定案：0x614760 = 合法 stub（LLVM cl::opt 默认值回调），排除破解点（置信度 ~95%）

证据链（IDA MCP 交互式，数据库重新加载后）：

1. **xref 全量**：7 处 call + 26 处数据引用（get_xrefs_to 完整返回）；
2. **LLVM 选项注册**：`sub_14005ED40` 反编译显示 `"Machine instruction scheduler to use"` / `"misched"` 选项注册，`qword_144E7E860 = sub_140614760`（默认值回调赋值）；
3. **运行时注册**：`sub_14005DD50` 把 `sub_140614760` 作为函数指针参数传入（`(*(v0 + 16))(..., sub_140614760, ...)`）；
4. **Qt 列表构建**：`sub_140FF83A0` 与 `sub_141024C20`（两处）反汇编确认调用后返回值存入 QVariantList（`mov [rax+rcx*8], rbx`）；
5. **FEATURE 验证链**：`sub_1406113E0` 中传 double* 参数、返回值未用于分支（日期范围检查独立完整）；
6. 调用签名不一致（double*/指针）为通用回调特征；
7. 无 .pdata、3 字节 stub = 编译器对空回调的产物。

结论：**0x614760 与 0x119AA0 均为合法 stub，Windows 破解样本的两个候选 stub 全部排除**。破解点仍在验证逻辑层（函数级/单字节级），需官方样本 diff 定位（`compare_plecs.py` 已备）。

### 其他补充

- IDA 数据库首次加载为批处理崩溃残留（.rdata 全 0xFF），重新加载后正常（list_strings_filter 验证 `SIGN= keyword` 双份存在）；
- MCP 插件 read_memory_bytes/get_global_variable_value_at_address 返回 0xFF 为插件实现问题（数据库内容正常，list_strings/decompile/xref 均可信）；
- `sub_141024C20` 在 MCP decompile 下返回 JUMPOUT 为插件解析差异，disassemble_function 完整反汇编确认函数正常（0x650 字节）。

---

生成时间: IDA Professional 9.0 批处理复核

状态图例: ✅ 一致 / ⚠️ 需注意 / ❌ 被纠正 / ⏳ 待定


## Windows 样本复核

### W-A5: 双份字符串区

- `SIGN= keyword required...`: IDA 检出 **2** 处 ✅
  - 地址: 0x143c5b820, 0x143ccca90
  - 内容: `SIGN= keyword required but missing from the license certificate.`
- `Missing Dongle Driver`: IDA 检出 **2** 处 ✅
  - 地址: 0x143c5b800, 0x143ccca70
  - 结论: 双份字符串区结论 ✅ 一致

### W-A3: 报告附录勘误复核

- FlexNet 横幅: IDA 检出 1 处 ['0x143ccdec5'] -> FlexNet Licensing v11.18.3.0 build 283040 (ipv6) x64_n6 (lmgr.lib), Copyright (c) 1988-2021 Flexera. All Rights Reserved.
  - 原报告 `0x3AB3ED8` 应为指针表: ✅ 一致(横幅在 0x3CCDEC5)
- `obtain a SIGN=`: IDA 检出 1 处 ['0x143ccb235']
  - 原报告 `0x3CCB24A` 为 SIGN= 内部偏移, 字符串起点待确认: ⚠️ 对比
- `SIGN= keyword` 内容为 `license certificate.` 而非 `file`: ✅ 一致

### W-A2: `Checkout succeeded` xref 谜团

- 字符串地址: 0x143cc6d00
- 起始地址 xref 数: **1** ✅ 有 xref (我的 LEA 扫描有盲区)
  - from 0x0x1439fb8cf (func sub_1439FB840 @ 0x1439fb840)
- 字符串命中地址 xref 数: 1

### W-A1: 0x614760 定案

- IDA 函数识别: True, 范围 ['0x140614760', '0x140614763']
- 字节: `33 c0 c3 cc cc cc cc cc cc cc cc cc cc cc cc cc`
- pdata 记录: 无
- xref 数: 30
  - from 0x0x14061176e (func sub_1406113E0 @ 0x1406113e0, type=17)
  - from 0x0x140ff8624 (func sub_140FF83A0 @ 0x140ff83a0, type=17)
  - from 0x0x141024f9d (func sub_141024C20 @ 0x141024c20, type=17)
  - from 0x0x141025173 (func sub_141024C20 @ 0x141024c20, type=17)
  - from 0x0x14197a293 (func None @ None, type=19)
  - from 0x0x14197a298 (func None @ None, type=19)
  - from 0x0x1421a5271 (func sub_1421A5200 @ 0x1421a5200, type=19)
  - from 0x0x142f58809 (func sub_142F58720 @ 0x142f58720, type=17)
  - from 0x0x142f58894 (func sub_142F58720 @ 0x142f58720, type=17)
  - from 0x0x142f58a09 (func sub_142F58920 @ 0x142f58920, type=17)
- 调用者 0x0x14061176e 反编译摘要(前 300 字符):
```
__int64 __fastcall sub_1406113E0( ⏎         __int64 a1, ⏎         __int64 a2, ⏎         int *a3, ⏎         int *a4, ⏎         unsigned int *a5, ⏎         int *a6, ⏎         double *a7, ⏎         int *a8, ⏎         __int64 a9, ⏎         __int64 a10, ⏎         int *a11, ⏎         _DWORD *a12) ⏎ { ⏎   int v15; // r12d ⏎   int v17; 
```
- 调用者 0x0x140ff8624 反编译摘要(前 300 字符):
```
// Hidden C++ exception states: #wind=2 ⏎ __int64 __fastcall sub_140FF83A0(HBITMAP *a1, __int64 a2) ⏎ { ⏎   __int64 v3; // r14 ⏎   __int64 v4; // rdi ⏎   int v5; // ecx ⏎   unsigned __int16 v6; // bx ⏎   __int64 v7; // rcx ⏎   __int64 v8; // r8 ⏎   __int64 v9; // rax ⏎   HBITMAP v10; // rax ⏎   __int64 v11; // rax ⏎   HBIT
```
- 调用者 0x0x141024f9d 反编译摘要(前 300 字符):
```
// Hidden C++ exception states: #wind=4 ⏎ __int64 __fastcall sub_141024C20(HBITMAP *a1, __int64 a2, __int64 a3) ⏎ { ⏎   unsigned __int64 v7; // r12 ⏎   __int64 v8; // rcx ⏎   __int64 v9; // rsi ⏎   int v10; // eax ⏎   __int64 v11; // r13 ⏎   __int64 v12; // rbx ⏎   __int64 v13; // r14 ⏎   __int64 v14; // rax ⏎   __int64 
```

### W-A1: 0x119AA0 定案

- IDA 函数识别: True, 范围 ['0x140119aa0', '0x140119aa3']
- 字节: `33 c0 c3 cc cc cc cc cc cc cc cc cc cc cc cc cc`
- pdata 记录: 无
- xref 数: 30
  - from 0x0x1436db2e8 (func ?pre_c_initialization@@YAHXZ @ 0x1436db2cc, type=17)
  - from 0x0x1436db349 (func ?pre_c_initialization@@YAHXZ @ 0x1436db2cc, type=17)
  - from 0x0x1436db363 (func ?pre_c_initialization@@YAHXZ @ 0x1436db2cc, type=17)
  - from 0x0x1436db39d (func ?pre_cpp_initialization@@YAXXZ @ 0x1436db394, type=17)
  - from 0x0x1436dc0ec (func j_UserMathErrorFunction @ 0x1436dc0ec, type=19)
  - from 0x0x1403b6375 (func sub_1403B6300 @ 0x1403b6300, type=1)
  - from 0x0x1403b63af (func sub_1403B6300 @ 0x1403b6300, type=1)
  - from 0x0x1403b63ea (func sub_1403B6300 @ 0x1403b6300, type=1)
  - from 0x0x1403b6418 (func sub_1403B6300 @ 0x1403b6300, type=1)
  - from 0x0x1403bc51c (func sub_1403BC470 @ 0x1403bc470, type=1)
- 调用者 0x0x1436db2e8 反编译摘要(前 300 字符):
```
int pre_c_initialization(void) ⏎ { ⏎   int startup_file_mode; // eax ⏎   struct _exception *v1; // rcx ⏎   int v2; // ebx ⏎   charNode *v3; // rcx ⏎   _crt_argv_mode v4; // eax ⏎   struct _exception *v5; // rcx ⏎   int v6; // eax ⏎   struct _exception *v7; // rcx ⏎   struct _exception *v8; // rcx ⏎   int result; // eax ⏎  ⏎ 
```
- 调用者 0x0x1436db349 反编译摘要(前 300 字符):
```
int pre_c_initialization(void) ⏎ { ⏎   int startup_file_mode; // eax ⏎   struct _exception *v1; // rcx ⏎   int v2; // ebx ⏎   charNode *v3; // rcx ⏎   _crt_argv_mode v4; // eax ⏎   struct _exception *v5; // rcx ⏎   int v6; // eax ⏎   struct _exception *v7; // rcx ⏎   struct _exception *v8; // rcx ⏎   int result; // eax ⏎  ⏎ 
```
- 调用者 0x0x1436db363 反编译摘要(前 300 字符):
```
int pre_c_initialization(void) ⏎ { ⏎   int startup_file_mode; // eax ⏎   struct _exception *v1; // rcx ⏎   int v2; // ebx ⏎   charNode *v3; // rcx ⏎   _crt_argv_mode v4; // eax ⏎   struct _exception *v5; // rcx ⏎   int v6; // eax ⏎   struct _exception *v7; // rcx ⏎   struct _exception *v8; // rcx ⏎   int result; // eax ⏎  ⏎ 
```

### W-A1: 指针表 0x3CEC390 (5 连击)

- RTTI: 未识别到 RTTI
- 槽位(前12): 0x143cec370->0x140ca38b0(sz=15), 0x143cec378->0x140ca3910(sz=5), 0x143cec380->0x144696d90(sz=None), 0x143cec388->0x140ca8500(sz=52), 0x143cec390->0x140614760(sz=3), 0x143cec398->0x140d269e0(sz=11), 0x143cec3a0->0x140614760(sz=3), 0x143cec3a8->0x140614760(sz=3), 0x143cec3b0->0x140614760(sz=3), 0x143cec3b8->0x140614760(sz=3), 0x143cec3c0->0x140bee250(sz=3), 0x143cec3c8->0x140cac1c0(sz=3), 0x143cec3d0->0x140bee250(sz=3), 0x143cec3d8->0x140614760(sz=3), 0x143cec3e0->0x141c137f0(sz=11), 0x143cec3e8->0x140d18400(sz=6)

## macOS 样本复核

### M-A1: 字符串区单份

- `SIGN= keyword required...`: IDA 检出 **1** 处 -> ✅ 单份(排除漏检)
  - 地址: 0x104609c20
  - 内容: `SIGN= keyword required but missing from the license certificate.`
- `Missing Dongle Driver`: 1 处

### M_A2_msgtable_A

- 表地址: 0x1050e3180
- xref 数: 2
  - from 0x0x100e8e6b4 (func sub_100E8E500)
  - from 0x0x100e8f0bc (func sub_100E8F008)

### M_A2_msgtable_B

- 表地址: 0x1050ead40
- xref 数: 3
  - from 0x0x10105b718 (func sub_10105B668)
  - from 0x0x10105c0d4 (func sub_10105C058)
  - from 0x0x10105c220 (func sub_10105C1D4)

### M-A2: checkout 日志路径反编译

```
__int64 __fastcall sub_100FF9510( ⏎         __int64 a1, ⏎         __int64 a2, ⏎         __int64 a3, ⏎         int a4, ⏎         __int64 a5, ⏎         __int64 a6, ⏎         __int16 a7, ⏎         int a8, ⏎         int a9, ⏎         __int64 a10) ⏎ { ⏎   bool v11; // [xsp+1Ch] [xbp-94h] ⏎   __int64 v12; // [xsp+40h] [xbp-70h] ⏎   _QWORD *i; // [xsp+48h] [xbp-68h] ⏎   _QWORD *v14; // [xsp+48h] [xbp-68h] ⏎   int v15; // [xsp+50h] [xbp-60h] ⏎   int v16; // [xsp+54h] [xbp-5Ch] ⏎   __int64 v17; // [xsp+58h] [xbp-58h] ⏎  ⏎   v16 = 0; ⏎   if ( qwo
```

### M_A2_ref_100E8E6B4 (消息表引用点语义)

- 所在函数: 0x100e8e500
```
__int64 __fastcall sub_100E8E500(__int64 a1, __int64 a2, QtPlexim::QString *a3) ⏎ { ⏎   __int64 v6; // x21 ⏎   __int64 v7; // x22 ⏎   const QtPlexim::QString *v8; // x1 ⏎   int v9; // w21 ⏎   const char *v10; // x0 ⏎   const char *v11; // x22 ⏎   size_t v12; // x0 ⏎   __int64 v13; // x19 ⏎   atomic_uint *v14; // x8 ⏎   __int64 v15; // x9 ⏎   unsigned int v16; // w8 ⏎   const char *v17; // x21 ⏎   size_t v18; // x0 ⏎   atomic_u
```

### M_A2_ref_10105B718 (消息表引用点语义)

- 所在函数: 0x10105b668
```
__int64 __fastcall sub_10105B668(__int64 a1) ⏎ { ⏎   __int64 v1; // x0 ⏎   const char *v3; // [xsp+B0h] [xbp-18D0h] ⏎   unsigned __int64 v4; // [xsp+C0h] [xbp-18C0h] ⏎   __int64 v5; // [xsp+C8h] [xbp-18B8h] ⏎   _QWORD *i; // [xsp+D8h] [xbp-18A8h] ⏎   int v7; // [xsp+E0h] [xbp-18A0h] ⏎   _BOOL4 v8; // [xsp+E4h] [xbp-189Ch] ⏎   int v9; // [xsp+E8h] [xbp-1898h] ⏎   int v10; // [xsp+ECh] [xbp-1894h] ⏎   __int64 v11; // [xs
```

### M-A3: 符号表

- Names 总数: 60
- 非 LLVM/Clang 符号样本: __mh_execute_header, aUsrLibDyld, aRpathBreakpadF, aRpathQtremoteo, aRpathQtsvgFram, aRpathQtprintsu, aSystemLibraryF, aUsrLibLibcups2, aRpathQtconcurr, aSystemLibraryF_0

## macOS 官方签名自验 (M-A3)

- CodeDirectory version: 0xb17bc
- ident: `com.plexim.plecs`, team: `65S8P623ZX`
- 逐页验证: 22707 页, mismatch=0 -> ✅ 官方文件完整
