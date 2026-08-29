# Linux 5.0.6 样式可行性 — 阶段性探针记录（2026-08-22）

> 分支：Windows UI 样式恢复成功后的自然延伸——「Linux 用户不想低人一等」。
> 素材：`archive/linux_patched_v2/PLECS_5.0.6_linux64_patched_v2.tar.gz`
> 解包于 `archive/linux_extract/plecs/`（注意：这是 ReTeam patched 版，
> 授权 12 字节补丁与 UI 路径零重叠，不影响样式分析）。

## 已确认事实（字节探针）

### 1. Linux 包无任何样式插件
`plugins/` 下只有 platforms/imageformats/sqldrivers/tls/wayland-*/xcbglintegrations，
**没有 styles 目录** —— 与 macOS 包策略一致（每平台只带自家原生样式插件，
Linux 没有原生样式插件可带）。

### 2. libQt6Widgets.so.6（Qt 6.8.5, QtPlexim 命名空间）
- **内置静态样式插件存在**：iid `org.qt-project.Qt.QStyleFactoryInterface`
  @ file 0x64C3C8；
- `QFusionStyle` x44、`QWindowsStyle` x44（完整实现，含构造/析构导出符号：
  `_ZN8QtPlexim13QWindowsStyleC1Ev @ 0x2CA890`）；
- `QWindowsVistaStyle`/`QWindows11Style` 仅 x1（属性解析引用名，无实现）；
- 符号表实锤：`QStyleFactory::create @ 0x2589D0 (598B)`、
  `QStyleFactory::keys @ 0x258C30 (750B)`。
- ⚠️ 待解：静态插件的 keys 数组在 .data.rel.ro（PIE 重定位填指针），
  文件态无法直接读出 key 列表；但 Windows 版同源 DLL 注册的是
  fusion+Windows 两 key，Linux 版为同一份 Qt 源码构建，**高度可信同为两项**。

### 3. PLECS.bin（134MB, ELF）
- **ASCII "Fusion" 仅 9 处且全部是 LLVM 编译器内部符号**（Loop Fusion /
  MacroFusion / FusionDependenceAnalysisChoice），**无样式字符串**；
- UTF-16 "Fusion" x0；
- 对照 4.9 Linux bin：有 `"WindowsVista"` 候选串 + `20AppearanceProxyStyle`
  类名（4.9 的样式候选列表机制）；5.0 bin 中 `WindowsVista` 串已删除，
  但 `20AppearanceProxyStyle` 类名仍在（@0x64D8072，紧邻 PlecsComboBox/
  ClickableLabel 等 Qt 元对象串）。

## 初步推断

5.0 的 PLECS.bin 里样式名不是明文 ASCII —— 可能性：
a) 字符串被编译器合并/加密（不太像，Windows exe 是明文）；
b) **"Fusion" 以别的形式存在**：如 QString 字面量池、或经
   `QCoreApplication::translate` 包装；
c) 5.0 Linux 构建的样式工厂代码路径与 Windows 不同（如直接用
   QProxyStyle 子类 AppearanceProxyStyle 包装，不传 key 字符串）。

## IDA 终审结果（✅ 2026-08-22 完成，反转！）

**谜底揭晓：5.0 Linux bin 的 "Fusion" 根本不是独立字符串，而是 LLVM 符号区的复用串。**

IDA（IDB: ~~`archive/linux_extract/plecs/PLECS.bin.i64`，已标注~~ *2026-08-24 结项清理中删除；定位过程完整记录于本节文字*）定位过程：
1. `QStyleFactory::create` 是 extern 导入（PLT 槽 `0x5A4D60`），全 bin 仅 **2 个调用点**
   （`0x1989274` / `0x1BB2C22`）——比 Windows exe 还干净；
2. 调用点 #1 = `plecs_colors_dev_tool`（`0x1988DE0`，PLECS Colors 开发者调色工具，
   与 Windows exe 同构）；调用点 #2 = **`plecs_style_factory`（`0x1BB2BA0`，0xCF 字节，
   与 Windows exe 工厂逐分支同构**：byte 开关 → QProxyStyle("Fusion")+vtable 替换 /
   QStyleFactory::create("Fusion") 直返）；
3. 上游确认：工厂唯一消费者 = `plecs_apply_appearance_and_style`（`0x1BB2C70`：
   setColorScheme + QApplication::setStyle + setPalette + 全窗口 update，
   与 Windows exe 同名函数完全同构）；
4. **"Fusion" 串真身**：VA `0x66216A0` = `.rodata` 里 `"Loop Fusion"`（LLVM 优化
   选项串）的 +5 偏移切片——编译器把样式 key 和 LLVM 字符串合并了（tail-merging）。
   这就是字节探针找不到独立 "Fusion" 的原因。

### 补丁点位（3 处 / 22 字节，Windows key 变体）

| # | 文件偏移 | VA | 内容 |
|---|---|---|---|
| 1 | `0x63DB481` | `0x67DB481` | .rodata 零填充区植入 key（≥64B 全零已验证，无 xref） |
| 2 | `0x17B2BC3` | `0x1BB2BC3` | `lea rdx, "Fusion"` disp32 重定向（proxy 分支） |
| 3 | `0x17B2C10` | `0x1BB2C10` | `lea rdx, "Fusion"` disp32 重定向（direct 分支） |

样本 SHA256（patched v2 包内 PLECS.bin）：`6c84a0b3144ef79b…`
产物 SHA256（Windows key）：`da37ff8bdcdc0ac7…`

脚本：`scripts/linux506_style_patch_auto.py`（指纹断言 + 幂等 + vista/win11 可用性警告）
IDA 干跑验证：两处 lea 反汇编均指向新串 ✓；标注 4 函数 + 3 注释已存盘。

## 4.9 Linux 对照分析（✅ 2026-08-22 完成，机制演化史补全）

IDB: ~~`archive/linux_extract_49/plecs/PLECS.bin.i64`~~（*2026-08-24 结项清理中删除*；曾标注 4 函数 + 3 注释，过程记录见前文）。

### 4.9 的样式机制（候选列表 + 双分支）

```
plecs49_apply_appearance_wrapper (0x11CFA30)   ← Appearance 设置入口
├─ Light/System 分支 → plecs49_apply_light_style (0x11CF680)
│     QApplication::setStyle("WindowsVista")    ← 候选 #1（QString 重载！）
│     if 失败: setStyle("Fusion")               ← 候选 #2 回落
└─ Dark 分支 → plecs49_apply_dark_style (0x11CF810)
      new QProxyStyle("Fusion") + vtable=off_71C8338   ← AppearanceProxyStyle
      QApplication::setStyle(QStyle*) + setPalette(暗色调色板)
```

关键差异 vs 5.0：
| | 4.9 | 5.0 |
|---|---|---|
| API 重载 | `setStyle(QString)`（key 由 Qt 内部 create） | `setStyle(QStyle*)`（自建工厂） |
| 候选列表 | `"WindowsVista"` 失败回落 `"Fusion"` | 无候选，硬编码 `"Fusion"` |
| dark mode | QProxyStyle 包装 Fusion + 调色板 | 同思路但工厂统一 |
| "Fusion" 串 | 独立存在 + LLVM 复用串并存 | 仅 LLVM 复用串 |

### 意外收获：4.9 Linux 的原生观感真相

4.9 Linux 上 `setStyle("WindowsVista")` 必然失败（无 vista 插件）→ **每次启动都静默回落 Fusion**。
即：4.9 Linux 用户看到的其实也是 Fusion，只是代码里保留了「尝试原生」的礼貌。
这解释了为什么 4.9→5.0 Linux 用户几乎无感、而 Windows 用户哀声一片（Windows 有真原生可掉）。

### 附带考证

- 4.9 bin 中 `QStyleFactory::create` **未被导入**（extern/GOT 全扫无命中）——
  setStyle(QString) 重载在 Widgets 内部完成 key→style 转换，应用层不接触工厂；
- `20AppearanceProxyStyle` 类型名 @ `.rodata 0x5A64F40`，其引用者 = .data.rel.ro
  0x71C8318 处的 vtable 区（off_71C8338 即 dark 分支替换的代理 vtable）；
- 字节级 e8 直连穷举法在 4.9 上同样适用（本次用于确认 create 无导入）。

## 外部 AI 报告交叉审核（2026-08-23 凌晨）

另一 AI 的「三锤证据」报告送达后逐条验证，结论：**三锤全对，因果链错了一半**。

### 验证通过的部分（与我 v2 分析互相印证）

1. ✅ `keys()` @0x258C30 无条件追加 "Windows"/"Fusion"——反编译属实；
   且其引用的 "Windows" 字面量确为 tail-merge 切片：
   `aQmdiareaClosea+0x15`（VA 0x647106）字节实读 `57 69 6E 64 6F 77 73 00`，
   唯一引用者 = `QStyleFactory_keys_impl` @0x258CEE——与我的 v2 结论一致；
2. ✅ `create()` 内置 `new QWindowsStyle` 直连分支存活——即我 v2 修复的依据；
3. ✅ "Windows" 字面量 tail-merge 藏匿导致字节探针失明——方法论教训双向适用
   （"Fusion" 藏在 "Loop Fusion"+5，"Windows" 藏在 "QMdiArea::closeAllSubWindows"+0x15）。

### 验证失败的部分（其因果链猜测错误）

该 AI 猜测真因是「PLECS 传小写 windows 导致大小写敏感匹配失败」——**方向错了**：

- `create()` 第一行就是 `toLower_helper(key)`（@0x258A14），然后与小写常量
  `"windows"`/`"fusion"` 做 `equalStrings`——**大小写免疫**，传 "Windows" 或
  "windows" 都会命中；
- **实锤真因**（字节级证据）：PLECS.bin 工厂两处 `mov esi, 6`（@VA 0x1BB2BBE /
  0x1BB2C0B，字节 `BE 06 00 00 00`）把 fromUtf8 长度硬编码为 6：
  植入 `"Windows\0"` 后只读前 6 字节 = `"Window"` → toLower = `"window"`(6字符)
  → 长度≠7 不进 windows 分支；len==6 进 fusion 分支但 `"window"!="fusion"`
  → indexOf("window") 无匹配 → nullptr → 回落 Fusion。
- 该 AI 自己也承认「PLECS 侧具体行为我没有实测细节，是唯一待核对点」——
  这个缺口正是我们已有的 `mov esi,6` 字节证据填上的。

### 教训沉淀

- 两边 AI 各自持有半张拼图：外部 AI 有 keys()/create() 的 Widgets 侧视角，
  我们有 PLECS.bin 工厂的 mov esi,6 应用侧视角；单独任何一边都会得出错误因果。
  **跨二进制（应用+库）分析必须两边对拍**；
- 字节探针、hex dump、运行时日志三种手段对 tail-merge/静态插件全部失明，
  反编译才是这类问题的终审手段（本分支已三次验证此规律）。

用户实测「没变化」的根因**不是** Linux 裁剪了 Windows key——是我 v1 补丁漏了一个点位。

## 🔄 重大反转（2026-08-23 凌晨）：v1 补丁 bug 实锤，Windows key 其实可用！

### 真正的机制（IDA 分析 libQt6Widgets.so.6 IDB 实锤）

`QStyleFactory::create` 内部有**内置直连分支**（不走任何插件表）：

```c
toLower(key);
if (key == "windows")  → new QWindowsStyle;   // ← Linux 上活得好好的！
if (key == "fusion")   → new QFusionStyle;
// 都不匹配才查 QFactoryLoader（静态表+动态插件）
```

而 PLECS.bin 工厂构造 key 的方式是 `QString::fromUtf8(buf, **6**, ptr)` ——
**长度立即数 6 是为 "Fusion" 硬编码的**。v1 补丁只改了 lea 指针植入
`"Windows\0"`，但 fromUtf8 仍只读前 6 字节 = `"Window"`：
- `"window"`(6字符) ≠ `"windows"`(7字符) → 内置分支不命中；
- QFactoryLoader 表里也没有 → 返回 nullptr → 回落 Fusion。
完美解释 Ubuntu 实测「无变化」。

（顺带澄清：`QT_DEBUG_PLUGINS=1` 无输出与此无关——它只报动态插件加载，
静态内置分支根本不产生日志。之前「Linux 裁剪了 Windows key」的推断是错的，
真正的证据是 create 的反编译而非 key 注册表 hex dump——注册表里没有
"Windows" 只说明它不需要注册，因为它是硬编码直连分支。）

### v2 修复：5 处 / 27 字节

| # | 文件偏移 | 内容 |
|---|---|---|
| 1 | `0x63DB481` | 植入 `"Windows\0"`（不变） |
| 2 | `0x17B2BC6` | lea disp32 → 新串（不变） |
| 3 | `0x17B2C13` | lea disp32 → 新串（不变） |
| 4 | `0x17B2BBE` | **`mov esi, 6 → 7`**（proxy fromUtf8 长度）|
| 5 | `0x17B2C0B` | **`mov esi, 6 → 7`**（direct fromUtf8 长度）|

新产物 SHA256：`4e5c4c4da4f21fd76d04fc00696823f98157bb8c8c30b24d30f09cfd093c0fb2`
脚本已升级 `scripts/linux506_style_patch_auto.py` v2（自动处理长度立即数，
key 长度恰为 6 时自动跳过长度位）。

语义链验证：`fromUtf8(v3,7,"Windows")` → `create: toLower="windows"(7)` →
`equalStrings(7,"windows") HIT` → `new QWindowsStyle` → Win98 复古风激活。

### 待办更新

- ⏳ 用 v2 产物重新部署 Ubuntu 实测（旧 v1 产物作废）；
- Widgets IDB 已标注（create/keys 重命名 + 2 注释）并存盘。

---

## 历史记录：实机验证第一轮（已被上方反转修正）

- ✅ **可行性终审通过**：Linux 版与 Windows 版是同一套跨平台样式代码，
  补丁方法论完全同构；`Windows`（Win98 复古风）为 Linux 推荐皮肤；
- ✅ **分析完成度审计（2026-08-22 补）**：IDA auto_analysis 完成前已做独立验证——
  字节级 e8 直连穷举 .text 全段 = 恰好 2 个 create() 调用点，与 xref 一致；
  三个关键函数均已定义且反编译成功；.text 随机采样 193/200 已归属函数。
  结论不依赖全量分析完成度。5.0 IDB 后续已完成全部自动分析（auto_is_ok=true）复核通过。
- ⏳ 实机验证待做：Ubuntu 22.04+ 部署 `PLECS.bin.Windows.uipatched`
  （先装 `libxcb-cursor0 libxkbcommon-x11-0`，见主 HANDOVER §4），
  确认 Win98 复古观感 + 仿真正常；
- ❌ windowsvista/windows11 在 Linux 原理性不可用（Win32 专属插件未编译），
  脚本会警告但允许强行尝试（回落系统默认）。

## 可行性预判（待 IDA 终审修正）

| 皮肤 | Linux 可行性 |
|---|---|
| windowsvista / windows11 | ❌ 原理性不可能（Win32 专属插件，Linux 不编译） |
| Fusion | ✅ 现状默认 |
| **Windows（Win98 复古）** | ✅ **Widgets 内置实现已实锤**（QWindowsStyle 完整符号），只差让 PLECS.bin 点名它 |

若 IDA 终审通过，产出 `scripts/linux506_style_patch_auto.py`
（ELF 版锚点：PLT/GOT 替代 IAT、`lea rdi` 替代 `lea rdx`、
R_X86_64_RELATIVE 重定位表替代 BASE RELOC）。

---

## 用户三点实测观察考证（2026-08-23，Ubuntu 实机，四发探针补验）

用户在 Ubuntu（Lenovo XiaoXinPro-13ARE-2020，默认 Wayland 会话）对照实测两版后提出
三条观察，逐条考证。**第 2 条推翻了此前口头结论与外部 AI 报告的归因——以字节证据为准。**

### 观察 1：4.9 启动打印 wayland 警告 / 5.0 安静 → ✅ 属实，插件装备差

```
4.9 plugins/platforms/: libqxcb.so 等 7 个基础插件，无 libqwayland*.so（实机 dir 实锤）
5.0 plugins/platforms/: 同上 + libqwayland-egl.so + libqwayland-generic.so
```

- 4.9 包连 `libQt6WaylandClient.so.6` 运行库都没有（glob 全包 ABSENT）——wayland 支持零装备；
- 「点名 wayland」的不是 PLECS：PLECS.bin 里的 `QT_QPA_PLATFORM` 只是标准环境变量名表
  （紧邻 `-platform`/`offscreen`，v5 探针实锤），qt.conf 干净；
- 真凶是 Qt Gui 自带的默认平台探测：两代 `libQt6Gui.so.6` 均含
  `XDG_SESSION_TYPE` / `WAYLAND_DISPLAY` 探测串（4.9 @0x782d30 区 / 5.0 @0x89f320 区），
  Wayland 会话下默认平台解析为 wayland；
- 4.9 试探失败 → 打警告 → 回落 xcb 继续跑。**纯噪音，零危害**；
  静音：`QT_QPA_PLATFORM=xcb`；
- 反向推论：警告出现本身即证明会话是 Wayland（X11 会话 Qt 不会去试 wayland，
  也就不会有这条警告）。

### 观察 2：4.9 黑光标 / 5.0 进窗变白 → ✅ 属实，根因是平台后端分歧（wayland vs xcb）

❌ **旧归因否决**（此前口头结论、外部 AI 报告第 2 条、probe_user3points.py 注释同错）：
「Qt 6.8 XCB 层新增光标主题感知，6.5 硬编码黑光标」——三发探针字节证据不支持：

- v2：两代 `libqxcb.so`（~19KB 薄壳）均链接 `libxcb-cursor.so`；
- v3：两代 `libQt6XcbQpa.so.6` 均含 `xcb_cursor_context_new` + `QXcbCursor`；
- v4 终审（ELF .dynsym 全解析）：两代 XcbQpa 光标相关导入**逐项一致**
  （xcb_cursor_load_cursor / xcb_create_cursor / xcb_render_create_cursor /
  xcb_xfixes_set_cursor_name / QPlatformCursor 全套）——
  不存在「6.5 硬编码、6.8 主题感知」的代差。

✅ **新归因（假说 B）：平台后端分歧**——

- 仅 5.0 带完整 wayland 光标管线：`libQt6WaylandClient.so.6` 含
  `QWaylandCursor` / `wl_cursor_theme_load` / `wl_cursor_theme_get_cursor` /
  `cursor_shape`（wp_cursor_shape_v1 痕迹）；
- Wayland 会话下：4.9 无插件 → 回落 xcb → 光标经 xcb-cursor 走会话主题
  （Yaru 黑，与桌面一致）；5.0 → 原生 wayland → QWaylandCursor 经 wl_cursor
  加载 default 主题链（Ubuntu 上指向 DMZ-White 白箭头）→ 进窗变白；
- 用户两条观察互证：4.9 警告 + 5.0 无警告 = wayland 探测一败一成 = 会话是 Wayland。

**10 秒终审实验（可选，未做）**：`QT_QPA_PLATFORM=xcb ./PLECS\ 5.0.6/PLECS` ——
光标变回黑色则假说 B 实锤；若仍白则本归因存疑（备选：Qt 6.8 xcb 渲染差异）。
按现有证据强度暂记假说 B 为最优解释。

### 观察 3：4.9 WinClassic 暗色回落 Fusion / 5.0 保持暗色浮雕 → ✅ 属实，官方设计分歧（IDA 实锤）

```
4.9 plecs49_apply_dark_style (@0x11CF810):
    new QProxyStyle("Fusion") + 暗色调色板  ← dark 整个换样式对象 → WinClassic 掉回 Fusion（蓝滑条）
5.0 plecs_apply_appearance_and_style (@0x1BB2C70):
    setStyle(同一对象) + setPalette(暗色)   ← 只换调色板 → WinClassic 保持暗色浮雕
```

4.9 = 「亮暗两套样式」设计（dark 分支写死 Fusion）；5.0 重构为「一个样式 + 两套调色板」。
均为官方原意，非补丁副作用。理论上可改 4.9 dark 分支的 QProxyStyle key 为 Windows，
但复古浮雕控件 × 4.9 暗色调色板观感不可控，**不建议折腾**。

### 方法论沉淀（本分支第四次验证同一规律）

- 「版本代差」类归因必须做 dynsym/字节对照，不能凭 Qt 更新日志或直觉脑补——
  本次旧归因（含外部 AI 报告与我方口头结论）就是栽在没对拍两代二进制；
- 平台后端类行为差异的排查顺序：先查「插件装备差」（谁带了什么 .so），
  再查运行库符号（QWaylandCursor vs QXcbCursor），最后才怀疑代码逻辑。

探针存档：`archive/probe_cursor_layer.py`（v2-v3）、`archive/probe_cursor_dynsym.py`（v4 终审）、
`archive/probe_wayland_origin.py`（v5 请求源定位）、`archive/probe_user3points.py`（v1 初版，
其第 2 点注释归因已作废，保留作方法论反面教材）。

