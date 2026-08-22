# PLECS Windows 5.0 UI 样式问题 — Windows 端处理交接文档

> **背景**：PLECS ReTeam 授权机制评估项目中的**题外话分支**——用户发现
> PLECS 5.0 (Windows) 的 UI 观感相比 4.9 "变古怪了"（灰色按钮、类 Linux 风格）。
> macOS 端已完成根因分析（本文 §1），下一步实验需在 **Windows 实机**上进行。
> 本文档供新开 AI 对话 / 换机操作时无缝接续。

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

`PLECS.app/Contents/PlugIns/styles/` 下**只有** `libqmacstyle.dylib`（mac 原生样式）
→ Plexim 分发策略 = 每平台只带自家原生样式插件 → Windows 官方包**应该**带
`styles/qwindowsvistastyle.dll`（Qt 6.8 默认仍编译它），只是程序代码不再选用。

---

## 2. Windows 实机实验计划（本次接手要做的事）

### 实验 A：环境变量覆盖（零成本，先做）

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

```cmd
dir "C:\Program Files\Plexim\PLECS 5.0 (64 bit)\styles"
```

- 若存在 `qwindowsvistastyle.dll` → 回实验 A 应当生效（排查拼写/路径）；
- 若不存在或只有其他文件 → 官方确实没带，进入移植路线 C。

### 实验 C：从 4.9 移植样式插件（路线 B）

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

1. 这是**授权评估项目的题外话分支**，不涉及 patch 方法论本身；主项目状态看
   `Desktop/PLECS_macOS/HANDOVER.md`；
2. 分析手段已验证有效：直接对 exe/dll 做 ASCII/UTF-16 字符串检索 + 导入表比对
   （无需 IDA，python 脚本即可，参考 §1.2 的四条证据复现方式）;
3. 用户机器上的 PLECS 5.0 是 **patched 版**（已通过实机验证），UI 实验不影响
   授权状态，放心折腾；
4. 若实验 A 成功，可选收尾：写一个 `plecs-native-style.bat`（设置环境变量后启动）
   放进 PLECS 目录作为日常启动器；
5. 全部实验完成后，把结论补进 `Desktop/PLECS_macOS/documents/`（新建
   `win506_ui_style_note.md`）并在 HANDOVER §9 索引一行。

---

*交接日期：2026-08-22。上游分析：macOS 端字符串/导入表取证（本文件 §1）。*
