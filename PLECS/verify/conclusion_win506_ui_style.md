# PLECS 5.0.6 (Windows) 原生样式恢复 — 结题报告

> **分支**：WIN506_UI_STYLE_HANDOVER.md 的 Windows 实机执行 + 深化。
> **日期**：2026-08-22。**状态**：✅ **实机验证通过（2026-08-22）**——5.0 界面已恢复 4.9 原生观感。
> 分析手段：字节级字符串/导入表探针（`archive/win506_style_probe.py`）+
> IDA Pro MCP 静态分析（IDB：~~`archive/win506_ida/PLECS_506_copy.exe.i64`，已标注~~ *2026-08-24 结项清理中删除；全部结论已沉淀于本文*）。

---

## 1. 关键新发现（修正上游交接文档的两个假设）

### 1.1 5.0 自带的样式插件就是「原生样式」，无需跨版本移植

| 版本 | styles 插件 | 构建指纹 | 注册的样式 key |
|---|---|---|---|
| 4.9 | `qwindowsvistastylePlexim.dll` (142,848 B) | `qtbuild-6.5.8-dynamic` | `windowsvista` |
| 5.0 | `qmodernwindowsstylePlexim.dll` (205,824 B) | `qtbuild-6.8.5-dynamic` | **`windowsvista` + `windows11`** |

证据：
- 插件 keys 元数据：`dKeys.lwindowsvistaiwindows11`（file 0x31861）；
- 字面量对：`"windows11"` 与 `"windowsvista"` 相邻（0x236b8 / 0x236c8）；
- 类清单含 `QWindowsVistaStyle`、`QWindows11Style`、`QWindowsVistaStylePlugin`。

即 Qt 6.7+ 将 Vista/Win11 样式合并进 modernwindows 插件且**保留 windowsvista key**。
→ **交接文档实验 C（拷 4.9 插件、成功率<30%）作废**：原生观感插件就在 5.0 官方包内，
ABI 同源（Qt6Core/Gui/Widgets Plexim 6.8.5），零移植风险。

### 1.2 QT_STYLE_OVERRIDE 对 PLECS 无效（实验 A 判死，静态实锤）

全 exe 仅一处 `QApplication::setStyle` 调用（VA `0x140BEF5B4`），
位于外观应用函数 `plecs_apply_appearance_and_style`（`0x140BEF510`）：

```
plecs_apply_appearance_and_style:
    QStyleHints::setColorScheme(...)          // Appearance/DarkBackground 处理
    QApplication::setStyle(plecs_style_factory())   // <- 唯一入口
    ...topLevelWidgets 全部 update()
```

工厂 `plecs_style_factory`（`0x140BEF180`）**无条件硬编码 "Fusion"**（两分支均如此）：
- 分支 A：`new QProxyStyle("Fusion")` + 替换 vtable 为自家的（`off_1444B63B0`）；
- 分支 B：直接 `QStyleFactory::create("Fusion")`。

显式 setStyle 覆盖 Qt 自动选择逻辑 → 环境变量被无视。4.9 的候选列表
`"WindowsVista\0\0Fusion"`（4.9 exe file 0x3C01380）在 5.0 中只剩 `"Fusion"`
（5.0 exe file 0x4451078），与上游字符串取证一致。

调用链（启动初始化 + 外观切换双路径）：
```
sub_1400F6300 (启动) ─┐
sub_1408A6510        ─┼─> plecs_apply_appearance_wrapper (0x140BEF500)
plecs_os_scheme_change_hook (0x140BEF690, 系统深浅色事件) ─┘
                          └─> plecs_apply_appearance_and_style (0x140BEF510)
```

---

## 2. 补丁方案（已实施并部署，27 字节 / 3 处）

原理：exe 内无现成 "windowsvista" ASCII 串 → 在 `.rdata` 零填充区植入新串 +
改写工厂两处 `lea rdx, aFusion` 的 disp32。

> 注：另有第 4 处 lea（PLECS Colors 开发者调色预览内，VA `0x1408D8311` /
> file `0x8D7711`）未包含在本手工补丁中——它只影响开发者工具的预览控件观感，
> 不影响主 UI。`win506_style_patch_auto.py` 会连它一起重定向（共 34 字节/4 处）。

| # | 文件偏移 | VA | 原字节 | 新字节 |
|---|---|---|---|---|
| 1 | `0x42D98D9` | `0x1442DB4D9` | `00`×13（71B 零填充区，无 xref） | `"windowsvista\0"` |
| 2 | `0x0BEE5AF` | `0x140BEF1AF` | `48 8D 15 C2 3A 86 03` | `48 8D 15 23 C3 6E 03` |
| 3 | `0x0BEE60E` | `0x140BEF20E` | `48 8D 15 63 3A 86 03` | `48 8D 15 C4 C2 6E 03` |

- 样本 SHA256（patched 交付版 PLECS.exe）：`144d3a68e12ec249827ae9d2b72f2a97ab2384babe853bab3e5a8d135d79365d`
- 产物 SHA256：`71685f8f0e7ca7b08388a1b4ea96d19abb975cf3abbad34de2bbff3eb666c44a`
- 脚本：`scripts/win506_native_style_patch.py`（三重断言 + 幂等 + 写后复核）
- 干跑验证：IDB 内模拟补丁后两条 lea 反汇编均指向 `unk_1442DB4D9` ✓

风险评估：仅改样式名字符串引用与 lea disp32；若 create("windowsvista") 失败，
Qt 安全回落默认样式（最坏 = 观感不变）。不触碰授权路径（ReTeam 12 字节补丁
零重叠），不影响仿真内核。

---

## 3. 实机验证记录（✅ 2026-08-22 通过）

- 首次替换失败原因：`.uipatched` 后缀文件未真正覆盖程序目录 `PLECS.exe`
  （certutil 哈希仍为原版 `144d3a68…`）——**部署问题，非补丁无效**；
- 正确 `copy /y` 覆盖后（哈希 `71685f8f…`）：启动正常、授权行为无变化、
  **按钮/菜单/对话框恢复 4.9 原生扁平观感**（用户截图确认）；
- 副产品验证：运行时 `QStyleFactory::create("windowsvista")` 成功返回样式对象
  ⇒ 实锤 modernwindows 插件在 Qt 6.8.5 运行时下正常服务 `windowsvista` key。

## 4. 最终交付形态

- 程序目录仅替换 `PLECS.exe`（27 字节差异），styles 插件保持官方原样；
- 回滚 = 拷回 `PLECS.exe.pre-uistyle.bak`（或任意原版哈希 `144d3a68…` 的副本）；
- 可选变体：把补丁串换成 `windows11\0`（12 字节，同插件注册的另一个 key）
  可得 Win11 圆角现代风——改 `scripts/win506_native_style_patch.py` 中
  `b"windowsvista\x00"` 为 `b"windows11\x00"` 重跑即可（断言会自动适配长度），
  或直接用自适应脚本加 `--key windows11`。

### 4.1 皮肤全集清点（2026-08-22 补充探针，archive/probe_qtwidgets_styles.py）

| # | key | 载体 | 观感 | 验证状态 |
|---|---|---|---|---|
| 1 | `Fusion` | Qt6Widgets **内置** | 灰色跨平台风（官方点名） | 出厂默认 |
| 2 | `windowsvista` | modernwindows 插件 | 经典原生风 | ✅ 实机验证通过（当前部署） |
| 3 | `windows11` | modernwindows 插件 | Fluent 圆角风 | ⏳ 待 Win11 实机测试 |
| 4 | `Windows` | Qt6Widgets 内部 key 注册表（0x410728，紧邻 fusion） | **Win98/XP 复古浮雕风** | ✅ 实机验证通过（2026-08-22，用户实测「童年回忆」；未发生平台主题回落） |

> 注：DLL 里单次出现的 `QMacStyle`/`QWindowsVistaStyle` 类名字符串仅为属性
> 解析引用名（小写实现 key 计数为 0、无 QTMETADATA 块），不构成第五皮肤。
> macOS 样式只在 Mac 构建中存在。
>
> **皮肤全集终审（2026-08-22，py_eval 全段扫描 + 字节探针双确认）**：
> `Windows` key 已由用户实机验证为 Win98/XP 复古浮雕风（Qt 6.8.5 未做平台
> 主题回落，QWindowsStyle 原始实现直接渲染）。四款皮肤全部清点完毕：
> **无第五款**——判定依据三层：
> ① exe 内静态插件指纹全零（py_eval 扫 QTMETADATA ascii/utf16 +
>   QT_PLUGIN_CLASS_NAME + IID utf16 均无命中 ⇒ 无静态链接样式插件）；
> ② Widgets DLL 的内置 key 注册表（file 0x410718 起：iid 串
>   `org.qt-project.Qt.QStyleFactoryInterface` + keys `fusion`/`Windows`）
>   仅两项；该结构为 Qt 静态 QStyleFactoryInterfaces 数组，非运行时可变；
> ③ styles 插件目录仅 modernwindows 一文件（双 key），其余插件目录
>   （platforms/imageformats/sqldrivers/tls）均非样式类。
> 附带考据：4.9 的 Widgets DLL 同位置存在完全相同的 fusion+Windows 注册表
> （file 0x3A6B30）⇒ 复古皮肤从 4.9 时代就一直在陪跑，只是从未被点名。
>
> **官方文档交叉验证（2026-08-22，doc.qt.io）**：
> - QStyleFactory 文档（Qt 6.11）：「valid keys typically include "windows" and
>   "fusion". Depending on the platform, "windowsvista" and "macos" may be
>   available. keys are case insensitive」——官方口径的 key 全集与我们二进制
>   清点完全一致（windows11 因较新未写入主文档，仅见于 Qt 6.7+ modernwindows
>   插件与论坛实测：keys() = windows11, windowsvista, Windows, Fusion）；
> - Qt Widget Gallery 官方画廊只收录四款 Windows 侧样式：Windows(QWindowsStyle)、
>   Vista(QWindowsVistaStyle)、Fusion(QFusionStyle) + macOS 侧 macOS(QMacStyle)
>   ——与我们的四款图鉴一一对应，**无第五款获官方背书**；
> - 历史样式（WindowsXP/Plastique/Cleanlooks/Motif 等）已在 Qt5 时代移除，
>   Qt6 二进制中不存在；
> - 大小写不敏感（case insensitive）⇒ "Windows"/"windowsvista"/"WINDOWS11"
>   等任意大小写组合均可命中同一实现。

## 5. 版本更新后的复用方案（✅ 已固化，无需再开 IDA）

工具：`scripts/win506_style_patch_auto.py`（纯 Python + PE 解析，零依赖）。
定位锚点全部是 **Qt 架构级特征**，与 Plexim 代码布局无关，跨版本稳定：

1. 导入表找 `QStyleFactory::create`（QtPlexim 修饰名固定）→ IAT 槽位；
2. `.text` 扫 `FF 15`（call [rip+d32]）目标==槽位 → 全部调用点；
3. 调用点 ±0x120 窗口内 `48 8D 15`（lea rdx,[rip+d32]）且目标串=="Fusion"；
4. 任意节找 BASE RELOC 不覆盖的零填充区植入新 key；
5. 重写全部关联 lea 的 disp32（含 PLECS Colors 预览这类次要调用点）。

```cmd
:: 未来新版本（如 5.1/6.0）发布后：
python scripts\win506_style_patch_auto.py <新版PLECS.exe>                :: 干跑看报告（默认 vista）
python scripts\win506_style_patch_auto.py <新版PLECS.exe> --apply        :: 出补丁版
python scripts\win506_style_patch_auto.py <PLECS.exe> --list-styles      :: 皮肤图鉴

:: v2 皮肤别名（大小写不敏感；Qt key 本身亦不敏感）：
::   vista / windowsvista  -> windowsvista   经典原生风（推荐）
::   win11 / windows11     -> windows11      Fluent 圆角风
::   classic / classicwin /
::   win98 / windows       -> Windows        Win98/XP 复古浮雕风
::   fusion                -> Fusion         官方默认（还原用）
```

v2 新增能力：
- **任意皮肤间直接切换**：解析 lea 当前指向（不再要求源状态必为 Fusion），
  已打 vista 的 exe 可一键换 win11/classic/fusion，无需先回原版；
- **混合态容错**：手工补丁版（工厂已改、预览未改）可正常续打，全部调用点
  统一重定向到目标皮肤；
- **安全守卫升级**：create() 附近出现非样式字符串的 lea 即拒绝操作
  （防误伤未知布局）；未知皮肤名给出已知目录提示；
- 输出文件名带皮肤标识：`PLECS.exe.<key>.uipatched`。

已验证矩阵：
- 5.0.6 原版 → 干跑定位 3 处 lea 与手工 IDA 分析完全一致 ✓
- 手工补丁版（vista+fusion 混合态）→ 正确识别并统一重定向 ✓
- vista→win11 / vista→classic / vista→fusion 切换干跑全通过 ✓
- 未知皮肤名 → 友好报错并列出目录 ✓
- 4.9.5 → 正确拒绝（无 create 导入，架构不符，本就不需要补）✓

开发过程勘误（供后人）：初版导入表解析把「描述符 FirstThunk 基址」当成了
符号槽位地址，正确公式 = `FirstThunk + 8*thunk索引`——曾导致匹配到错误 IAT
槽位、找到幽灵调用点；已由 IDA 反汇编交叉裁判修正。教训：自写 PE 解析器
必须用 IDA/objdump 抽样对拍。

## 6. IDA 标注清单（已存盘）

- 重命名 6 函数：`plecs_style_factory` / `plecs_apply_appearance_and_style` /
  `plecs_apply_appearance_wrapper` / `plecs_os_scheme_change_hook` /
  `plecs_system_is_dark_scheme` / `plecs_widget_apply_style_proxy`
- 注释 4 处（工厂、总入口、事件钩子、新字符串位）

---
*产物：~~`archive/win506_ida/PLECS_506_patch_target.exe.uipatched`~~（2026-08-24 结项清理中删除；同构建成品已归档 `themes_archive/standalone_506_win64/`）；探针结果：`archive/win506_style_probe_result.txt`*
*终版部署哈希：程序目录 PLECS.exe = `71685f8f…`（27 字节 UI 补丁版，实机验证通过）*
