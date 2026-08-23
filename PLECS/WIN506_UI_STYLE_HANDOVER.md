# PLECS Windows 5.0 UI 样式问题 — Windows 端处理交接文档

> **背景**：PLECS ReTeam 授权机制评估项目中的**题外话分支**——用户发现
> PLECS 5.0 (Windows) 的 UI 观感相比 4.9 "变古怪了"（灰色按钮、类 Linux 风格）。
> macOS 端已完成根因分析（本文 §1），下一步实验需在 **Windows 实机**上进行。
> 本文档供新开 AI 对话 / 换机操作时无缝接续。
>
> **✅ 结题（2026-08-22，Windows 实机）**：无需移植 4.9 插件。5.0 自带的
> `qmodernwindowsstylePlexim.dll` 同时注册 `windowsvista`+`windows11` 两个 key；
> 根因 = exe 内样式工厂硬编码 "Fusion" 且显式 `QApplication::setStyle`
> （`QT_STYLE_OVERRIDE` 无效）。终版方案 = **27 字节 exe 补丁**（字符串植入 +
> 两处 lea disp32 重定向），实机验证界面已恢复 4.9 原生观感。
> 版本更新复用：`scripts/win506_style_patch_auto.py`（免 IDA 一键定位+补丁）。
> 详见 `verify/conclusion_win506_ui_style.md`（下文实验计划仅存档）。

---

## 1. 根因分析结论（已实锤，macOS 端完成）

### 1.1 现象

| 版本 | UI 观感 |
|---|---|
| PLECS 4.9 (Windows) | 扁平化 Windows 原生设计语言（系统色、原生按钮） |
| PLECS 5.0 (Windows) | 灰色按钮、类 Linux/Fusion 观感 |

### 1.2 证据链（全部经二进制字符串/导入表实锤）

| # | 证据 | 4.9.5 | 5.0.6 |
|---|---|---|---|
| 1 | Qt 运行时版本（DLL 内嵌横幅） | **Qt 6.5.8** | **Qt 6.8.5** |
| 2 | PLECS.exe 内样式候选列表 | `["WindowsVista", "Fusion"]` | **只剩 `["Fusion"]`** |
| 3 | `QStyleFactory::create` 导入 | ❌ 无 | ✅ 新增 |
| 4 | 全文件搜 windowsvista/windows11 样式名 | 有 `WindowsVista`（ASCII） | **ASCII/UTF-16 全部 0 命中** |

### 1.3 结论

- **官方行为**：5.0 起主动放弃 Qt 原生 Windows 样式（windowsvista），显式改用跨平台 **Fusion** 风格；
- **与破解无关**：ReTeam patch 仅改 12 字节授权相关字节（checkout 入口/timer/quit 钩子），不触碰任何 UI 路径；xblue 旧 patch 同理；
- **推测动机**：三平台观感统一 + dark mode 支持（5.0 exe 中 "dark mode" 字符串紧邻 "Fusion" 出现于 Preferences 区域）+ Qt 6.7 才引入的 QWindows11Style 尚不成熟。

### 1.4 关键佐证（macOS Blockset 包）

> **⚠️ 勘误（2026-08-22，Windows 实机）**：本节对 Windows 官方包内容的推测
> 不准确——实际文件名为 `plugins\styles\qmodernwindowsstylePlexim.dll`（非
> qwindowsvistastyle.dll），且该插件**同时注册 windowsvista+windows11 双 key**
> （Qt 6.7 起 Vista/Win11 样式合并进 modernwindows 插件）。「每平台只带自家
> 原生样式插件」的分发策略结论仍然成立，且比预想更彻底：原生观感从未缺席，
> 缺的只是 exe 的点名选用。详见 `verify/conclusion_win506_ui_style.md` §1.1。

`PLECS.app/Contents/PlugIns/styles/` 下**只有** `libqmacstyle.dylib`（mac 原生样式）
→ Plexim 分发策略 = 每平台只带自家原生样式插件 → Windows 官方包**应该**带
`styles/qwindowsvistastyle.dll`（Qt 6.8 默认仍编译它），只是程序代码不再选用。

---

## 2. Windows 实机实验计划（本次接手要做的事）

### 实验 A：环境变量覆盖（零成本，先做）

> **✅ 结局（2026-08-22，静态实锤+实机）**：**判死**。IDA 实锤全 exe 仅一处
> `QApplication::setStyle`（VA 0x140BEF5B4），样式由工厂硬编码显式指定，
> `QT_STYLE_OVERRIDE` 影响的 Qt 自动选择逻辑被完全绕过 → 变量无效。

```cmd
:: 临时测试（CMD 当前窗口）
set QT_STYLE_OVERRIDE=windowsvista
"C:\Program Files\Plexim\PLECS 5.0 (64 bit)\PLECS.exe"

:: 或 PowerShell
$env:QT_STYLE_OVERRIDE='windowsvista'
& 'C:\Program Files\Plexim\PLECS 5.0 (64 bit)\PLECS.exe'

:: 永久（推荐）
setx QT_STYLE_OVERRIDE windowsvista
:: 取消: setx QT_STYLE_OVERRIDE ""
```

**三种结果与含义**：

| 结果 | 含义 | 下一步 |
|---|---|---|
| a) 界面变回 4.9 观感 | 原生样式插件仍在分发 | ✅ 完成。想固化可写 qt.conf 或保留环境变量 |
| b) 无变化 / 日志提示 style not found | 官方未带原生样式插件 | → 实验 B |
| c) 启动崩溃 | 插件 ABI 不兼容（不太可能，此变量只影响样式选择） | → 实验 B |

### 实验 B：确认官方包内样式插件

> **✅ 结局（2026-08-22）**：5.0 官方包 styles 目录 = `qmodernwindowsstylePlexim.dll`
> （Qt 6.8.5 构建）。**重大修正**：该插件同时注册 `windowsvista` + `windows11`
> 两个 key（QTMETADATA + keys 元数据 + 类清单三重证据），即原生观感插件
> 一直在官方包内，只是 exe 不再点名选用。

```cmd
dir "C:\Program Files\Plexim\PLECS 5.0 (64 bit)\styles"
```

- 若存在 `qwindowsvistastyle.dll` → 回实验 A 应当生效（排查拼写/路径）；
- 若不存在或只有其他文件 → 官方确实没带，进入移植路线 C。

### 实验 C：从 4.9 移植样式插件（路线 B）

> **✅ 结局（2026-08-22）**：**作废，且无需替代移植**。5.0 自带插件已含
> `windowsvista` key（见实验 B），跨版本拷贝既不必要也有害（6.5.8 插件
> 配 6.8.5 运行时会被 Qt 版本校验静默拒载）。

1. 在 4.9 安装目录定位：
   ```cmd
   dir "<4.9安装目录>\styles\qwindowsvistastyle.dll"
   ```
2. 拷贝到 5.0 目录：
   ```cmd
   copy "<4.9目录>\styles\qwindowsvistastyle.dll" "C:\Program Files\Plexim\PLECS 5.0 (64 bit)\styles\"
   ```
3. 重启 PLECS 5.0 观察。

**风险评估（提前知情）**：该插件针对 Qt 6.5.8 编译，链接 Qt6Widgets/Gui/Core
**6.5** 的导出符号；Qt 6.5→6.8 跨三个 minor 版本，C++ ABI 兼容性无保证。
失败形态通常是"插件加载被静默忽略"（Qt 对不兼容插件安全跳过），最坏情况是启动崩溃——
删掉拷入的 dll 即可回滚，不会损坏 PLECS 本体。成功率主观估计 <30%。

### 实验 D（若 C 失败且用户仍有需求）：Fusion + QSS 调色伪装

> **✅ 结局（2026-08-22）**：**未启用**——出现了优于所有原计划的 **实验 E**：
>
> ### 实验 E（终版方案，✅ 实机验证通过）：exe 27 字节补丁
>
> 根因链（IDA Pro MCP 静态实锤）：5.0 exe 的样式工厂 `plecs_style_factory`
> （VA 0x140BEF180）硬编码 "Fusion"，经全 exe 唯一的 `QApplication::setStyle`
> 调用点生效 → 只需让工厂改口要 "windowsvista"。
>
> | # | 文件偏移 | 内容 |
> |---|---|---|
> | 1 | `0x42D98D9` | .rdata 零填充区植入 `"windowsvista\0"`（13B，RELOC-free 已验证） |
> | 2 | `0x0BEE5AF` | `lea rdx, aFusion` disp32 重定向（proxy 分支） |
> | 3 | `0x0BEE60E` | `lea rdx, aFusion` disp32 重定向（direct 分支） |
>
> - 补丁版 SHA256 `71685f8f…`，实机验证：启动正常、授权无变化、
>   **界面完整恢复 4.9 原生观感**（丑小鸭→白天鹅 ✓）
> - 脚本：`scripts/win506_native_style_patch.py`（固定地址版）
> - **版本自适应版**：`scripts/win506_style_patch_auto.py` —— 以后 PLECS
>   更新无需再开 IDA，一条命令自动定位+补丁（Qt 架构级锚点；会连 PLECS
>   Colors 预览的第 4 处 lea 一并重定向，共 34 字节/4 处），详见结题报告 §5
> - 教训存档：首次部署时 `.uipatched` 后缀文件未真正覆盖程序目录 exe，
>   导致一轮「假失败」——**替换后务必 certutil 比对哈希再测试**
>
> 完整证据链与勘误：`verify/conclusion_win506_ui_style.md`

### 实验 D（存档）：Fusion + QSS 调色伪装

用 Qt 样式表把 Fusion 调成 4.9 式扁平观感。PLECS 无 QSS 加载入口，
需要 DLL 注入或 wrapper（难度高，仅在用户坚持时评估）。

---

## 3. 相关材料位置

| 材料 | 位置 |
|---|---|
| 5.0.6 patched 交付包（含 METHODOLOGY/PATCHES/INSTALL 说明） | `~/Downloads/PLECS/Patched_v2/PLECS_5.0.6_win64_patched_v2.zip` |
| 4.9.5 第三方 patched 参照（exe+dll，含 Qt 6.5.8 运行时） | `~/Downloads/PLECS/Patched_v2/PLECS_4.9_win64_patched_from_others.zip` |
| 5.0.6 官方原版 Windows 安装器 | 已删除；Blockset win64 安装器在 `~/Downloads/PLECS/Unpatched/Blockset/plecs-blockset-5-0-6_win64.exe`（同代构建，可对照） |
| 主项目工作区（报告/脚本/证据链） | `~/Desktop/PLECS_macOS/`（入口 `HANDOVER.md`） |
| 本次分析的证据细节 | `verify/conclusion_windows_506_patcher_analysis.md`（patcher 逆向）、实施报告 |

> 注意：4.9.5 参照 zip 里的两个文件哈希：
> `PLECS.exe a45906ee…` / `Qt6CorePlexim.dll 902ed9ca…`
> —— 与已结案的 "4.9.5 Patched Reference" 为同一套东西（见
> `verify/conclusion_495_reference_autopsy.md`）。

---

## 4. 给接手 AI 的提示

> **⚠️ 本文档已结题（2026-08-22）**，以下提示仅存档。终版结论见文首标注与
> `verify/conclusion_win506_ui_style.md`；版本更新复用直接跑
> `scripts/win506_style_patch_auto.py`，无需接手分析。

1. 这是**授权评估项目的题外话分支**，不涉及 patch 方法论本身；主项目状态看
   `Desktop/PLECS_macOS/HANDOVER.md`；
2. 分析手段已验证有效：直接对 exe/dll 做 ASCII/UTF-16 字符串检索 + 导入表比对
   （无需 IDA，python 脚本即可，参考 §1.2 的四条证据复现方式）;
3. 用户机器上的 PLECS 5.0 是 **patched 版**（已通过实机验证），UI 实验不影响
   授权状态，放心折腾；
4. ~~若实验 A 成功，可选收尾：写一个 `plecs-native-style.bat`~~（已无必要——
   终版方案直接改 exe，无需环境变量启动器）；
5. ~~全部实验完成后，把结论补进 `Desktop/PLECS_macOS/documents/`~~
   ✅ 已完成：结题报告落位 `verify/conclusion_win506_ui_style.md`，
   主 HANDOVER §3/§9 + 附录 C 已索引。

---

*交接日期：2026-08-22。上游分析：macOS 端字符串/导入表取证（本文件 §1）。*
*结题：2026-08-22（Windows 实机，实验 E 终版方案落地，见文首标注）。*
