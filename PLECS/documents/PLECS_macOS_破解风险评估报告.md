# PLECS macOS 版破解风险评估报告（官方授权红客）

- **分析对象**：PLECS Standalone 4.9.10 macOS（Apple Silicon, arm64）官方安装包 `plecs-standalone-4-9-10_maca64.dmg`
- **对照样本**：PLECS Standalone 4.9.5 Windows x64 破解样本（`Crack/` 目录）
- **分析性质**：防御性安全评估——为授权机制鲁棒性评估提供证据，威胁路径以攻击者方法论视角描述，供防御方参考
- **分析方法**：官方包静态取证（Mach-O 解析、字符串锚点、arm64 指令 xref 重建、数据表结构分析），全程只读
- **结论先行**：**macOS 版被破解为免费运作的风险高于 Windows 版**（同等机制脆弱性 + 更低的移植成本 + 平台签名防线对本地攻击无效）

---

## 1. 执行摘要

1. macOS 版使用与 Windows 版**完全相同**的授权核心：FlexNet Publisher **v11.18.3.0 build 283040**（arm64_mac11 / liblmgr.a 静态链接），并附带 Sentinel HASP 加密狗可选通道；
2. 所有关键取证锚点（`SIGN= keyword required` 等错误字符串、错误消息表、checkout 日志路径）在 macOS 版中**完整存在且可直接定位**——Windows 破解方法论 100% 可迁移；
3. macOS 平台防线（AMFI 签名校验、Gatekeeper、公证）**全部针对分发与意外篡改，对本地恶意修改无效**：攻击者修改后 ad-hoc 重签名即可运行；
4. 有 Windows 破解作为参照路线图，macOS 版破解的预期成本为**熟练逆向者 1~3 天**，低于 Windows 首次破解成本（数周级）；
5. 核心脆弱性：**无完整性自检、无混淆、字符串与消息表明文**——与 Windows 版同一代码质量水平。

---

## 2. 样本与授权机制确认

### 2.1 样本信息

| 项目 | 值 |
|---|---|
| 安装包 | `plecs-standalone-4-9-10_maca64.dmg`（306,851,187 字节，官方签名 Valid） |
| 主二进制 | `PLECS 4.9.app/Contents/MacOS/PLECS`（93,753,504 字节，Mach-O arm64） |
| 架构 | arm64（cputype 0xC），`__TEXT` 66.6 MB 代码 |
| 官方签名 | LC_CODE_SIGNATURE @ off 0x58B2FD0（size 0xB60D0） |
| 符号表 | 6699 个符号，**全部为 LLVM/Clang 内部符号**；FlexNet 与应用授权符号已剥离 |
| 辅助进程 | `PLECS_server`（422KB）：纯 Qt 辅助进程，无 license 逻辑 |

### 2.2 FlexNet 横幅（决定性证据）

```
FlexNet Licensing v11.18.3.0 build 283040 (ipv6) arm64_mac11 (liblmgr.a),
Copyright (c) 1988-2021 Flexera. All Rights Reserved.
```

与 Windows 版（`x64_n6 (lmgr.lib)`）**同版本同构建**，仅平台标识不同 → 授权校验逻辑跨平台同源。

### 2.3 加密狗通道（HASP）

- `Contents/flexid/` 目录实装 `hasp_darwin.dylib`（1.59MB）+ `libwkextmac.dylib`（1.37MB）——Thales Sentinel HASP/LDK 运行时；
- 主二进制内**无 HASP API 符号、无直接调用**，仅存在 `libwkextmac.dylib` 的 dlopen 字符串引用 → 加密狗为**可选授权通道**，不构成主要防线。

### 2.4 应用层授权检查

主二进制 `__cstring` 内存在完整 Qt 层授权管理字符串（Windows 版此逻辑位于被替换的 `Qt6CorePlexim.dll`）：

- `license expires tonight at midnight.` / `license is due to expire tomorrow.` / `license is due to expire in %1 days.`
- `license (1 year, for selected universities only)`（大学授权逻辑）
- `Open license manager`、`license file has been installed. PLECS must be restarted...`
- `license_finder` / `license_finder2` / `license_finder3`（FlexNet 搜索路径逻辑）

---

## 3. Windows vs macOS 攻击面对比

| 维度 | Windows 4.9.5（破解样本） | macOS 4.9.10（官方） | 风险影响 |
|---|---|---|---|
| FlexNet 版本 | 11.18.3.0 x64_n6 | 11.18.3.0 arm64_mac11 | 同源，方法可迁移 |
| 字符串区 | 双份完整字符串区 | 单份字符串 + **双份错误消息指针表** | macOS 结构更简单、更易定位 |
| 错误消息表 | 未分析（字符串直搜） | `0x1050E3180` / `0x1050EAD40`（索引=LM 错误码） | 验证逻辑入口明确 |
| Qt 层检查 | 改名 DLL（被替换绕过） | 主二进制内 | 无 DLL 替换向量，需改主程序 |
| 平台签名 | Authenticode（破解版 HashMismatch） | AMFI + 公证 + Gatekeeper | 均被 ad-hoc 重签名绕过 |
| 现有破解参照 | —（首破） | **有 Windows 破解路线图** | macOS 成本大幅下降 |
| 指令架构 | x86-64 变长指令 | arm64 定长 4 字节 | arm64 补丁更简单 |

**结论：macOS 版在任何攻击面维度上都不比 Windows 更安全，在"定位复杂度"与"移植成本"两个维度上更脆弱。**

---

## 4. macOS 平台防线评估（为什么签名救不了）

| 平台机制 | 作用 | 对本地攻击的有效性 |
|---|---|---|
| AMFI 签名校验（arm64 强制） | 要求所有代码有签名 | **无效**：接受 ad-hoc 签名（`codesign -s -`），内核不校验签名者身份 |
| 公证（Notarization） | 分发渠道信任 | **无效**：攻击者分发时剥离 quarantine 属性，或用户右键"打开"一次 |
| Gatekeeper | 拦截未认证应用启动 | **部分有效（仅分发摩擦）**：破解社区标准流程可绕过 |
| Hardened Runtime / Library Validation | 防注入与库替换 | **可绕过**：重签名时去掉签名中的 runtime 标志即可 |

**核心认知**：macOS 安全体系管"意外篡改"与"分发渠道"，不管"本地恶意修改 + 重签名"。官方签名仅能证明"官方文件未被改过"（完整性），不能阻止攻击者生成新的签名版本。

---

## 5. 威胁路径：最可能的破解攻击链（供防御参考）

以下按攻击者最可能采取的顺序描述，每步标注成本与防御对策。**本路径为威胁分析描述，用于防御设计与检测，不构成实施指导。**

### 步骤 1：获取官方安装包并解包
- 官方渠道公开下载（无需账户），7-Zip 即可解出 `.app` 与主二进制；
- **成本**：分钟级。**对策**：无法阻止（公开分发）。

### 步骤 2：确认授权机制
- 二进制内检索 `FlexNet Licensing` / `SIGN= keyword required` 等字符串，秒级确认 FlexNet 11.18.3.0 静态链接；
- 检查 `Contents/flexid/` 确认 HASP 通道存在；
- **成本**：分钟级。**对策**：字符串是明文，建议加密存储（见 §7）。

### 步骤 3：定位验证代码（关键一步）
- 已实测可行的两条路径：
  - **路径 A（消息表）**：错误消息指针表 `0x1050E3180` / `0x1050EAD40`（索引 = LM 错误码）→ xref 到引用代码 `0x100E8E6B4`、`0x100E8F0BC`、`0x10105B718`、`0x10105C0D4`、`0x10105C220`（`ldr xN, [x9, w8, uxtw #3]` 取消息模式）→ 回溯即达 checkout/验证流程；
  - **路径 B（成功日志）**：`Checkout succeeded` 字符串直接引用点 `0x100FF95EC` → 其所在函数为 checkout 成功路径 → 逆向上溯失败分支；
- 任意 arm64 反汇编器（Ghidra 免费）即可完成，无需手工技巧；
- **成本**：1~2 小时。**对策**：消息表加密 + 引用点完整性自检（锚点即上述 5 个引用点）。

### 步骤 4：修改验证逻辑
- 攻击者在此步将验证结果强制为"成功"形态：典型手法为将关键校验函数替换为恒返回成功值的短函数，或翻转关键条件分支（arm64 定长 4 字节指令，改写比 x86 更简单）；
- **成本**：小时级。**对策**：验证逻辑多层化 + 自检链（见 §7）。

### 步骤 5：重签名与分发
- `codesign -s -` ad-hoc 重签名（一条命令，AMFI 接受）；
- 重新打包 .app → 分发（剥离 quarantine / 附安装说明，破解社区标准流程）；
- 配合 `SIGN=0`、`HOSTID=ANY`、`permanent` 的 license 文件即可免费运行；
- **成本**：分钟级。**对策**：分发环节无法技术性阻止；建议检测侧（指纹遥测）+ 法律侧（下架/投诉）。

### 攻击链总成本评估

| 环节 | 成本（有 Windows 参照） | 评级 |
|---|---|---|
| 获取与解包 | 分钟 | 极低 |
| 机制确认 | 分钟 | 极低 |
| 定位验证代码 | 1~2 小时 | 低 |
| 修改逻辑 | 小时级 | 低 |
| 重签名与分发 | 分钟 | 极低 |
| **总计** | **1~3 天（熟练者）** | **低** |

---

## 6. 风险评级结论

**macOS 版是否比 Windows 版更容易被破解为免费运作？——是，风险更高。** 理由按权重排序：

1. **参照路线图效应（最主要）**：Windows 破解已存在且成功，攻击者无需从零探索——macOS 版同版本 FlexNet、同构建体系，等于拿到一份"已知可行的攻击地图"；
2. **定位复杂度更低**：macOS 版错误消息表结构（双份、索引化）比 Windows 版字符串区更规整，xref 重建全自动；
3. **arm64 补丁更简单**：定长指令、无 x86 变长编码问题；
4. **平台签名防线等价于零**：AMFI 接受 ad-hoc 重签名，Authenticode 与 Gatekeeper 同样可绕过；
5. **Rosetta 兜底**：即使原生 arm64 补丁受阻，破解 Intel 构建（maci64）后经 Rosetta 2 亦可在 Apple Silicon 上运行——攻击者永远有保底路径。

唯一对攻击者不利的因素：应用层授权检查在 macOS 版位于主二进制内（需一并处理），且符号已剥离——两者都只是轻微增加工作量，不构成实质障碍。

---

## 7. 加固建议（按优先级）

### P0（消除免费地图）
1. **加密 FlexNet 错误消息表与关键字符串**（`SIGN= keyword required` 等）——运行时解密，将定位成本从小时级提升至天级；
2. **双份消息表收敛为单份**或加校验（两份完全相同的表 = 两个攻击入口）。

### P1（提高修改成本）
3. **完整性自检链**：锚点设在 §5 步骤 3 的 5 个消息表引用点 + checkout 包装函数；多锚点、随机化时机、延迟触发、跨线程散布；
4. **验证结果交叉校验**：FlexNet 层与应用层（Qt 层）授权状态互相校验，单点 patch 无法同时满足两层；
5. **构建间变异**：每次发布改变函数布局/常量扰动，打破"Windows 破解 → 一键移植"流水线。

### P2（检测与分发）
6. 遥测：授权路径内嵌篡改指纹（代码哈希比对），联网回传，支持取证与支持分流；
7. 分发监控与 DMCA 下架（威慑而非技术对抗）；
8. 正视需求侧：30 天试用 + 学生/教学免费授权已覆盖大量潜在盗版群体，定价与授权分层策略（订阅化、云仿真增值）边际收益更高。

**诚实边界**：非 App Store 分发的 macOS 软件不存在阻止本地攻击者运行修改后代码的机制。鲁棒性目标应是"破解成本 > 授权价格"与"每次版本更新迫使攻击者重新工作"。

---

## 8. 附录

### 8.1 关键地址表（官方 4.9.10 maca64 主二进制，均为 VA）

| 内容 | VA / 位置 |
|---|---|
| FlexNet 横幅 `v11.18.3.0 ... arm64_mac11` | 0x104620C02 |
| `SIGN= keyword required but missing from the license certificate` | 0x104609C20 |
| `Missing Dongle Driver` | 0x104609C09 |
| `You need to obtain a SIGN= version of this license` | 0x10462038B |
| `Checkout succeeded` | 0x10461E6CB |
| 错误消息表 A（索引=LM 错误码） | 0x1050E3180 |
| 错误消息表 B（同内容第二份） | 0x1050EAD40 |
| 消息表 A 引用点 | 0x100E8E6B4 / 0x100E8F0BC |
| 消息表 B 引用点 | 0x10105B718 / 0x10105C0D4 / 0x10105C220 |
| `Checkout succeeded` 引用点 | 0x100FF95EC |

### 8.2 对既有《PLECS_授权机制分析报告.md》的勘误

1. `SIGN= keyword required but missing from the license **file**` → 实际为 `...license **certificate**.`（FlexNet 11.x 标准消息），Windows 版地址 `0x3C5B820` / `0x3CCCA90` 正确；
2. Windows 版 FlexNet 横幅实际位于 RVA `0x3CCDEC5`，报告所写 `0x3AB3ED8` 处为函数指针表；
3. `obtain a SIGN=` 报告地址 `0x3CCB24A` 是字符串内部 `SIGN=` 的偏移，字符串起点为 `0x3CCB235`；
4. 破解样本 `PLECS.exe` 的 Authenticode 状态为 **HashMismatch**（签名块保留但内容失配）——文件被修改的官方级证据；
5. 破解样本两个文件（exe + dll）的 PE 时间戳均为 1970 年——第三方改写痕迹。

### 8.3 取证工具清单（工作区）

| 工具 | 用途 |
|---|---|
| `macho_forensics.py` | Mach-O 解析 / 字符串锚点 / 符号表 |
| `macho_scan2.py` | 横幅全文 / 字符串区结构 / PLECS_server 检查 |
| `arm64_xref.py` | ADRP+ADD xref 重建 / 指针表间接引用 |
| `msgtable_analysis.py` | 错误消息表结构 dump 与引用定位 |
| `analyze_plecs_crack.py` | Windows 破解样本 patch 痕迹扫描 |
| `compare_plecs.py` | 官方 vs 破解字节级 diff（待官方 4.9.5 样本） |
| `forensic_plecs2.py` / `disasm_callers.py` / `pdata_check.py` / `neighbor_funcs.py` / `dll_forensics.py` | Windows 样本取证辅助 |

---

# 附录 B：IDA Professional 9.0 复核结果（2026-08-10）

复核方法：`idat.exe` 批处理 + IDAPython（IDA 9.0，内置 Python 3.12.10），对官方 macOS 主二进制与 Windows 破解样本独立复核，结果存档于 `verify/` 目录（JSON + checklist）。

## B.1 复核结论汇总

| 断言 | 初版结论 | IDA 复核 | 状态 |
|---|---|---|---|
| M-A1 字符串区单份 | `SIGN= keyword required...` 仅 0x104609C20 一处 | 全镜像扫描确认 1 处，内容完整 `...license certificate.` | ✅ 一致 |
| M-A1 横幅 | v11.18.3.0 arm64_mac11 | 0x104620C02 确认 | ✅ 一致 |
| M-A2 错误消息表双份 | 0x1050E3180 / 0x1050EAD40 | xref 全部确认（表 A：0x100E8E6B4/0x100E8F0BC；表 B：0x10105B718/0x10105C0D4/0x10105C220） | ✅ 一致 |
| M-A2 消息表语义 | 推断为 LM 错误码消息表 | **反编译实锤**：`sub_10105B668` 以 `*(_QWORD *)(a1+208) = *((_QWORD *)&off_1050EAD40 + v7)` 按错误码索引取消息并经 `sub_10105BDC8` 输出 | ✅ 升级为实锤 |
| M-A2 checkout 路径 | 0x100FF95EC 为 checkout 日志 | 反编译确认 `sub_100FF9510`：`FLEXLM_DIAGNOSTICS` 环境变量门控的 fprintf 诊断输出，随后调用 `sub_100FF9E64`（核心 checkout 逻辑） | ✅ 一致+细化 |
| M-A3 符号表 | 全 LLVM/Clang | 另有 libc++（`std::exception`）与 `QtPlexim::QCoreApplication::quit` 少量符号；**macOS 版确认使用 QtPlexim 改名命名空间**；无任何 FlexNet 符号 | ⚠️ 细节修正 |
| M-A3 官方签名 | LC_CODE_SIGNATURE 结构存在 | CodeDirectory v0xB17BC 逐页 SHA256 验证：**22707 页 mismatch=0**，ident `com.plexim.plecs`，team `65S8P623ZX` | ✅ 官方文件完整 |

## B.2 关键反编译证据

**错误消息函数（表 B 引用者 sub_10105B668）核心逻辑：**

```c
if ( *(int *)(a1 + 144) >= -277 && *(int *)(a1 + 144) <= 0 )
{
  *(_QWORD *)(a1 + 208) = *((_QWORD *)&off_1050EAD40 + v7);  // LM 错误码 -> 消息指针
  *(_QWORD *)(a1 + 216) = off_1050EB5F0[v7];
}
...
v1 = sub_10105BDC8(a1, *(_QWORD *)(a1 + 208));  // 输出消息
```

**checkout 诊断日志函数（sub_100FF9510）核心逻辑：**

```c
if ( qword_1054BF4E8 && *(char *)qword_1054BF4E8 >= 51
  && (*(_QWORD *)(*(_QWORD *)(a1 + 256) + 4424LL) & 4LL) != 0 )
{
  fprintf(__stderrp, "Checkout succeeded: %s/%s\n", ...);
  fprintf(__stderrp, "\tLicense file: %s\n", ...);
  fprintf(__stderrp, "\tLicense Server: %d@%s\n", ...);
}
v17 = sub_100FF9E64(a1, a2, 0LL, 1LL);  // 核心 checkout 统计逻辑
```

## B.3 附带复核：Windows 破解样本（IDA 权威）

| 项目 | IDA 复核结果 |
|---|---|
| 0x119AA0 | **合法代码**：调用者为 MSVC CRT `pre_c_initialization`（`set_app_type(_crt_gui_app)` 等），排除破解点 |
| 0x614760 | **IDA MCP 交互式复核定案：合法 stub（LLVM cl::opt 默认值回调）**——反编译证实 `sub_14005ED40`（LLVM 选项注册：`"misched"`）与 `sub_14005DD50` 将其作为回调注册，7 call + 26 数据引用全解释；**排除破解点**（残余 <5%，官方 diff 可 100% 验证） |
| `Checkout succeeded: %s/%s` | 完整串确认；**唯一 xref 在 .textidx 段 0x1439FB8CF**（函数 sub_1439FB840）——初版 LEA 扫描仅覆盖 .text 故未命中（盲区确认） |
| 字符串勘误 | 横幅 @0x3CCDEC5（0x3AB3ED8 为指针表）、obtain a SIGN= 起点 0x3CCB235、`certificate` 内容——全部确认 |
| Qt6CorePlexim.dll | license/FlexNet/Checkout 关键词 0 命中；13753 函数仅 1 个被引用 stub；7643 导出 |
| Authenticode | HashMismatch（签名块保留、内容失配）——文件被修改实锤 |

## B.4 遗留事项

- 官方 4.9.5 Windows 样本缺失：0x614760 的最终定案依赖字节级 diff（`verify/compare_plecs.py` 已备）；
- IDA MCP（`ida-pro-mcp`）已在本机配置（`.qoder-cn/mcp.json`）且 IDA 9.0 内置 MCP 插件（idalib mode），但当前会话未激活该服务器——激活后可做交互式深挖。

## C.1 交互式深挖概览

本次通过 IDA MCP 对官方 macOS 主二进制（已加载于 IDA Professional 9.0）完成 checkout 调用链的全链路反编译验证：从入口 `sub_100FFA910` 逐层下钻至解析、验证、错误消息与应用层 UI 层，全部函数语义经 Hex-Rays 反编译实锤。以下为函数语义表与攻击路径结论。

## C.2 关键函数语义表（IDA 反编译实锤）

| 函数 | 语义 | 错误码 |
|---|---|---|
| `sub_100FFA910` | **checkout 入口**（返回 0=成功 / -5=失败） | -5 = `No such feature exists` |
| `sub_100FF9E64` | 遍历 job 链表查找 license 记录（`a1+424` 链表头） | — |
| `sub_1010194F4` | feature 名匹配（长度+strcmp，大小写由标志决定） | — |
| `sub_100FFC2CC` | **核心执行**：解析 FEATURE 行、分配记录、调用校验链 | -76/-40 |
| `sub_100FE9604` | FEATURE 行解析（FEATURE/INCREMENT/UPGRADE/PACKAGE、版本/日期/COUNT/`permanent→1-jan-0`） | -2/-77/-121 |
| `sub_10101EF28` | 行尾选项解析（**`SIGN=` 在此读入**） | — |
| `sub_1010345A8` | **最终验证执行**：vendor 回调(-73)/借用(-8)/版本(-21)/签名候选(-31)/平台(-9)/日期(-88) | 多种 |
| `sub_1010061EC` | 版本上限检查（`372*y+31*m+d` 编码比较） | -31 |
| `sub_101005388` | 日期过期检查（解析+比较） | -10 = `Feature has expired` |
| `sub_101064708` | 选项标志查询（`a1+672` 上下文） | — |
| `sub_10105B668` | **错误消息函数**（`off_1050EAD40[错误码]` 取消息 + `off_1050EB5F0` 补充表） | — |
| `sub_100548124` | 应用层到期提醒弹窗（**非强制**，90 天内才提醒） | — |

## C.3 攻击路径最终结论（防御视角）

完整 checkout 调用链（IDA 交互式验证）：

```
sub_100FFA910 (checkout 入口, 返回 0=成功)
 └─ sub_100FF9E64 (查找记录)
     └─ sub_1010194F4 (名称匹配)
 └─ sub_100FFC2CC (核心执行)
     ├─ sub_100FE9604 (FEATURE 解析, SIGN= 读入)
     │    └─ sub_10101EF28 (选项解析)
     ├─ sub_1010345A8 (最终验证: 版本/日期/平台/借用/vendor回调)
     │    ├─ sub_1010061EC (版本上限)
     │    ├─ sub_101005388 (日期过期)
     │    └─ sub_101014678 (平台检查)
     └─ sub_10105B668 (错误消息输出)
```

**关键结论**：攻击者无需定位 SIGN= RSA 校验本身（其位于 vendor 回调/更深层）——**patch checkout 入口 `sub_100FFA910` 恒返回 0 即可绕过整条验证链**（含签名、日期、版本、平台、借用全部检查）。这使加固策略明确：完整性自检锚点应部署在 `sub_100FFA910`（入口）与 `sub_1010345A8`（最终验证）两处，且需多层交叉校验（防止单点 patch）。

## C.4 跨版本与跨平台一致性（2026-08-11 补充）

官方 **Windows 5.0.6**（最新版）对照结论：

| 项目 | macOS 4.9.10 | Windows 5.0.6 | 一致性 |
|---|---|---|---|
| FlexNet 版本 | v11.18.3.0 arm64_mac11 | v11.18.3.0 x64_n6（与 4.9.x 完全相同） | 同源同版本 |
| 字符串区 | 单份 + 双份消息表 | 双份字符串区（`SIGN= keyword` 等 x2） | 同构 |
| Qt 层授权检查 | 主二进制内（sub_100548124 提醒 UI + 内嵌检查） | Qt6CorePlexim.dll RVA 0xA143A（与 4.9.x 的 0x76140 同款，标志 [obj+0xE8] 未变） | 机制延续 |
| 完整性自检 | 无 | 无 | **均未修复** |

**含义**：4.9.5 的破解手法（ret 化 Qt 层检查函数 + 绕过 FlexNet checkout）在 5.0.6 上依然有效；本报告全部加固建议（消息表加密、`sub_100FFA910`/`sub_1010345A8` 锚点、exe↔DLL 交叉校验）对最新版同样适用且紧迫。

---

*报告完*
