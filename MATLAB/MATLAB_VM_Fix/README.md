# MATLAB 在 Apple 虚拟机 (VM) 上的安装与修复指南

> 实战记录：在 **Apple 虚拟化框架 VM**（`Apple Virtual Machine 1` / `VirtualMac2,1`，
> macOS 15.6.1，Apple Silicon）上安装并修复 MATLAB R2024a 桌面版。
>
> 症状（三类）：
> 1. 安装器 / MATLAB 桌面 / 登录窗口报 **`TS_PROCESS_CRASHED`** 崩溃
> 2. Live Editor **打字空白、右键菜单不显示、内容要鼠标移过才刷新**
> 3. Control System Designer 等 Swing 应用**左侧面板/控件渲染不出来**
>
> 结论：根因都是 **Chromium (CEF) 在这台 VM 上无法正常工作**，
> 一是 JIT 检查函数返回 0 触发断言崩溃，二是 GPU 硬件加速合成不完整。
> 与 Java 版本、GPU 型号、MATLAB 版本号都无关。
>
> ⚠️ 这个根因是 **VM 级**的，不限于 MATLAB：任何 Chromium 内核的应用
> （Electron / CEF / Qt WebEngine）都会以不同症状中招。
> 逐应用关闭硬件加速即可解决；Electron 系还有**零侵入通道**——见 §十。

---

## TL;DR

```bash
# 崩溃根因（TS_PROCESS_CRASHED）：
#   虚拟机里 pthread_jit_write_protect_supported_np 返回 0，
#   Chromium 的 CHECK 失败 -> brk #0 -> SIGTRAP -> TS_PROCESS_CRASHED

# 编辑器空白/右键菜单不显示根因：
#   CEF WebUI 在 VM 里走 GPU 硬件加速合成，合成不完整导致局部不刷新

# Swing 面板渲染不全根因：
#   Java Swing 用 Metal/OpenGL 加速，VM GPU 不完整

# 本目录的一键脚本（幂等，可重复跑，三种问题一起修）：
bash ~/Desktop/Patch/MATLAB/MATLAB_VM_Fix/matlab_vm_fix.sh
```

---

## 一、根因分析（证据链）

1. **崩溃报告**（`~/Library/Logs/DiagnosticReports/matlabwindowhelper-*.ips`）
   - 异常：`EXC_BREAKPOINT` / `SIGTRAP`，线程 `CrRendererMain`
   - 崩溃点：`Chromium Embedded Framework` 内 `imageOffset = 0x688c08`

2. **反汇编崩溃点**（AArch64）：

   ```asm
   0x688bf0:  bl   #0x81f471c          ; 调用 pthread_jit_write_protect_supported_np
   0x688bf4:  cbz  w0, #0x688c08       ; 返回 0 则跳去崩溃
   0x688bf8:  mov  x0, x19
   ...
   0x688c08:  brk  #0                  ; 崩溃点（CHECK 失败）
   ```

3. **符号解析**（Mach-O 间接符号表 → PLT stub → 导入名）：
   `bl` 的目标 `0x81f471c` 最终绑定到导入函数
   **`_pthread_jit_write_protect_supported_np`**。

4. **结论**：V8 JavaScript 引擎初始化时查询 JIT 写保护能力；
   Apple 虚拟化框架 VM 中该系统调用返回 `0`（不支持），
   Chromium 的 `CHECK(...)` 断言失败 → 主动 `brk` 崩溃。

5. **为什么真机正常 / 网上 R2023 无此案例**：
   真机返回 `1`；旧版 Chromium 可能没有这个 CHECK 路径。
   R2024a 的 CEF 构建时间是 2023 年 9 月，但代码里已带此检查
   （所以"换旧版 MATLAB 就能好"是错误推论——R2023 用户曾反馈同样闪退）。

---

## 二、修复内容

> 前 3 项为必需修复（缺一不可），第 4 项为可选辅助增强。

### 1. CEF 二进制补丁（解决 TS_PROCESS_CRASHED）

- 对每个含 `_pthread_jit_write_protect_supported_np` 导入的
  `Chromium Embedded Framework` 二进制：
  - 找到 2 处 `bl <跳板>; cbz w0,..` 模式
  - 把 `bl` 替换为 `mov w0, #1`（字节 `20 00 80 52`）
  - `codesign --force --sign -` 重新 ad-hoc 签名
- 幂等：已补丁过的文件再次运行会提示"未找到可补丁的模式"，零副作用。

**需要补丁的所有 CEF 副本位置：**

| 位置 | 作用 |
|---|---|
| `/Applications/MATLAB_R20XXx.app/bin/maca64/Frameworks/Chromium Embedded Framework.framework/Chromium Embedded Framework` | MATLAB 桌面 |
| `~/Library/Application Support/MathWorks/ServiceHost/*/MathWorksServiceHost.app/.../Frameworks/Chromium Embedded Framework.framework/Versions/A/Chromium Embedded Framework` | 登录/许可弹窗 |
| 安装器解包目录 `bin/maca64/Frameworks/...`（临时） | 安装界面 |

### 2. GPU 参数补丁（解决 Live Editor 打字空白/右键菜单不显示）

- 对含 `disable-gpu-shader-disk-cache` 字符串的 dylib：
  - 把该字符串（29 字符）替换为 `disable-gpu`（11 字符）
  - 把对应的长度参数 `mov w1, #29` 改成 `mov w1, #11`
  - 重新 ad-hoc 签名
- 效果：MATLABWebUI / Live Editor 的渲染进程收到 `--disable-gpu`，
  改用软件渲染，不再依赖 VM 的 GPU 硬件加速合成。
- 涉及库（R2024a）：
  - `libmwcef_common.dylib`（MATLABWebUI 参数构建）
  - `libmwmatlabwindowlib.dylib`（MATLABWindow 参数构建）
- 幂等：已补丁过的文件再次运行无副作用。

### 3. Java 软件渲染（解决 Swing 界面面板渲染不全）

Control System Designer、Sisotool 等 **Java Swing** 应用在虚拟机里
左侧面板/控件会渲染不出来（Metal/OpenGL 加速不完整）。

```bash
launchctl setenv JAVA_TOOL_OPTIONS "-Dsun.java2d.metal=false -Dsun.java2d.opengl=false"
```

> 注意：不要加 `-Dapple.awt.graphics.UseQuartz=false`
> （Java 11 已废弃该属性，会导致桌面初始化异常）。

### 4. USE_SWIFTSHADER 注入（辅助：让 CEF WebUI 走 SwiftShader 软件渲染）

> ⚠️ **作用域警告**：`USE_SWIFTSHADER=1` **绝不能**通过 `launchctl setenv` 全局设置！
> 该变量会被**所有** Chromium 内核的应用继承（如 PLECS 的 Qt WebEngine），
> 强制它们也走 SwiftShader 软件渲染，导致 UI 拖拽/连线/组件交互失灵。
>
> **最终实际方案**：用**启动器 wrapper** 替换 MATLAB 主程序，
> 由 wrapper 在 exec 前 `setenv("USE_SWIFTSHADER","1")`，只对 MATLAB 进程注入：
> - `Contents/MacOS/MATLAB` → wrapper（约 52KB，adhoc 签名）
> - `Contents/MacOS/MATLAB_real` → 原真正的 MATLAB 二进制（141KB）
> - wrapper 逻辑（v2，2026-08-24）：检查标记文件 `~/Desktop/Patch/MATLAB/MATLAB_VM_Fix/NO_SWIFTSHADER`
>   - 无标记 → `setenv("USE_SWIFTSHADER","1")` 后 `execv MATLAB_real`（当前默认）
>   - 有标记 → 直接 `execv MATLAB_real`（VM 1.2 OpenGL 试验用，现已不用）
> - 源码：`~/Desktop/Patch/MATLAB/MATLAB_VM_Fix/matlab_launcher_v2.c`
>
> ⚠️ 注意：注入源的**唯一**正确位置是 wrapper。历史上还曾有：
> - Info.plist `LSEnvironment`（已删除——bundle 签名损坏，LaunchServices 不读取）
> - `launchctl setenv` 全局（已清除——会污染 PLECS 等应用）
>
> 诊断技巧：验证进程环境时不要用 `ps eww | grep 变量名`（命令字符串自污染），
> 应在 MATLAB 内执行 `getenv('USE_SWIFTSHADER')` 确认。

---

## 三、持久化（重启后自动生效）

### 已安装 LaunchAgent

- plist：`~/Library/LaunchAgents/com.user.matlab-vm-fix.plist`
- 脚本：`~/Desktop/Patch/MATLAB/MATLAB_VM_Fix/matlab_vm_fix.sh`
- 行为：**每次登录时自动运行**（RunAtLoad），完成：
  1. 设置 `JAVA_TOOL_OPTIONS` 环境变量（仅 JVM 读取，不影响 C/C++/Qt 应用）
  2. 扫描并补丁所有含 JIT 检查的 CEF 副本（幂等）
  3. 扫描并补丁所有含 GPU 参数字符串的 dylib（幂等）
  4. 若 MATLAB 正在运行则跳过二进制补丁（保护运行中的二进制）

### 验证命令

```bash
launchctl list | grep matlab-vm-fix           # 确认已加载
launchctl getenv JAVA_TOOL_OPTIONS            # 确认环境变量
cat ~/Desktop/Patch/MATLAB/MATLAB_VM_Fix/Log/matlab_vm_fix.log   # 查看日志
```

### 手动重跑

```bash
bash ~/Desktop/Patch/MATLAB/MATLAB_VM_Fix/matlab_vm_fix.sh
```

---

## 四、安装其他 MATLAB 版本的完整流程

> 无论 R2024a / R2024b / 未来版本，只要是在这台 VM 上安装，都用这套流程。

1. **获取安装包**（完整离线 DMG 最省流量；只有登录账号那一步需要联网）

2. **解包并补丁安装器**（若 DMG 只读）：
   ```bash
   # 复制可执行部分到 /tmp，archives 用符号链接（避免复制 6GB+）
   ditto /Volumes/XXX/InstallForMacOSAppleSilicon.app /tmp/inst/InstallForMacOSAppleSilicon.app
   ditto /Volumes/XXX/bin /tmp/inst/bin
   ditto /Volumes/XXX/resources /tmp/inst/resources
   ditto /Volumes/XXX/sys /tmp/inst/sys
   ditto /Volumes/XXX/ui /tmp/inst/ui
   ditto /Volumes/XXX/install /tmp/inst/install
   ditto /Volumes/XXX/installer_input.txt /tmp/inst/installer_input.txt
   ln -s /Volumes/XXX/archives /tmp/inst/archives

   # 对安装器 CEF 打补丁
   python3 ~/Desktop/Patch/MATLAB/MATLAB_VM_Fix/patch_cef_jit.py \
     /tmp/inst/bin/maca64/Frameworks/Chromium\ Embedded\ Framework.framework/Chromium\ Embedded\ Framework
   ```

3. **用 launchd 启动安装器**（脱离终端，避免终端关闭被杀）：
   ```bash
   launchctl submit -l com.local.mwinst -o /tmp/inst.log -e /tmp/inst.log -- /tmp/inst/install
   ```

4. **在安装界面登录 MathWorks 账号**
   - LNU 许可：首次启动 MATLAB 时才真正登录；
   - 若开了两步验证，安装/登录时输入验证码；
   - 产品文件来自本地 archives，不耗流量。

5. **安装完成后打补丁**：
   ```bash
   # 退出 MATLAB 后执行（自动补丁桌面 CEF + ServiceHost CEF + GPU 渲染 dylib + 设 JAVA_TOOL_OPTIONS）
   bash ~/Desktop/Patch/MATLAB/MATLAB_VM_Fix/matlab_vm_fix.sh
   ```

6. **设置 `USE_SWIFTSHADER` 注入（辅助项，可选；见 §2.4 说明）**：
   用启动器 wrapper 替换主程序（只对 MATLAB 注入，绕开 bundle 签名问题）：
   ```bash
   # 编译 wrapper 并替换（详细源码见 §2.4）
   # 核心：Contents/MacOS/MATLAB → wrapper（setenv USE_SWIFTSHADER=1 → execv MATLAB_real）
   ```
   > ⚠️ **每次安装新版本 MATLAB 都要重做这一步**（bundle 主程序会被安装器覆盖）。
   > - 不要用 `launchctl setenv USE_SWIFTSHADER 1` 全局设置，会污染 PLECS 等
   >   Chromium 应用的 UI（详见 §2.4 作用域警告）。
   > - 不要用 Info.plist LSEnvironment（bundle 签名损坏，LaunchServices 不读取）。

7. **启动 MATLAB**，确认桌面打开、Control System Designer 面板正常。

---

## 五、踩坑记录（血泪经验）

| 现象 | 原因 | 处理 |
|---|---|---|
| 安装器报 `TS_PROCESS_CRASHED` | CEF JIT 检查崩溃（根因） | 补丁 `mov w0,#1` |
| 安装器装完后又反复弹窗要密码 | 可选的"启动加速器"服务要管理员授权，授权弹窗加载失败 | 忽略/停掉安装器，不影响使用 |
| 安装器一启动就退出 | 挂在终端会话下，终端关闭连带被杀 | 用 `launchctl submit` 交给 launchd |
| DMG 只读无法补丁 | 挂载卷只读 | 复制 bin 等可执行部分到 /tmp，archives 用符号链接 |
| 补丁后 MATLAB 桌面还崩 | ServiceHost 里还有一份 CEF 副本 | 找出所有 `Chromium Embedded Framework` 全部补丁 |
| Control System Designer 左侧面板空白 | Java Swing 用 Metal/OpenGL 加速，VM GPU 不完整 | `-Dsun.java2d.metal=false -Dsun.java2d.opengl=false` |
| 加了 Java 参数后桌面起不来 | `-Dapple.awt.graphics.UseQuartz=false` 在 Java 11 已废弃 | 去掉该参数 |
| **Live Editor 打字空白/右键菜单不显示** | **CEF WebUI 走 GPU 硬件加速合成，VM GPU 不完整** | **`disable-gpu-shader-disk-cache` 参数替换为 `disable-gpu`（见 §2.2）** |
| **Preferences 设置窗口画面不切换/重叠** | **同 Live Editor：MATLABWindow 体系的 CEF 渲染，需同一 GPU 补丁生效**。早期异常是运行中的旧进程未加载补丁所致 | **退出 MATLAB 完全重启（确保加载已补丁的 dylib）后恢复正常** |
| **figure 窗口 plot 区域空白（工具栏正常，导出图片正常）** | **两个原因叠加：① VM GPU OpenGL 加速不完整，默认 OpenGL 渲染器无法在屏幕合成；② MATLAB 已知 bug——undocked 浮动 figure 可能空白** | **`startup.m` 设 `defaultFigureRenderer='painters'` + `defaultFigureWindowStyle='docked'`（Quartz 矢量绘制不走 GPU；停靠规避空白 bug）。急救：`set(gcf,'WindowStyle','docked')` 再 `'normal'`** |
| **Editor/View 选项卡消失** | **CEF Ribbon 功能区刷新 bug（与 Preferences 同源）** | **无害。`Command+O` 打开任意文件或新建 .m 触发 Ribbon 重绘即恢复** |
| **Preferences 滚动慢、多次开关后重叠（增强修复）** | **CEF 子进程的 `disable-gpu` 添加受两个条件分支阻断**（① browser 层 `a2[1]` 非空即跳过；② 子进程层 `CommandLine::disableGpu()` 检查恒为假）。导致 renderer 始终走 `--use-gl=angle`（GPU 合成） | **`patch_cef_gpu_extra.py`：NOP 掉两个条件分支 + 强制 SwiftShader 参数组（3 处地址特定补丁）** |
| **试探补丁让 Preferences 更差** | 把 `enable-direct-write`（Windows 专用参数）改成 `disable-gpu`，产生参数冲突 | **已回滚**。正确修复只需 §2.2 的两处字符串替换，勿画蛇添足 |
| **PLECS 等应用 UI 拖拽/连线失灵** | **`USE_SWIFTSHADER` 被全局 `launchctl setenv` 设置，污染了所有 Chromium 应用（Qt WebEngine）** | **改用启动器 wrapper 只对 MATLAB 注入，并 `unsetenv` 全局变量（见 §2.4）** |
| **Devin Desktop（Electron）窗口不停闪烁** | **与 §2.2 同源：Electron 走 GPU 合成，VM GPU 合成残缺。应用不崩溃、日志里也没有任何 GPU/渲染错误（典型「能跑但画不对」）** | **`~/.devin/argv.json` 启用 `"disable-hardware-acceleration": true`，零侵入、不改 bundle、不怕自动更新（见 §十）** |
| **Devin 从 Editor 切 Agent 面板空白、AI 组件不加载** | **疑似软件合成下 OOPIF/webview 切换视图未提交新帧（未证实），与上表「Preferences 画面不切换/重叠」同族** | **先用 New Agent Window 开新窗口；或改「只关合成、保留光栅化」的中间态（见 §十）** |

---

## 六、黑库（Specialized Power Systems）版本时间线

> 用户装 R2024a 是为了电力电子仿真"黑库"。各版本状态：

| 版本 | 黑库 SPS 状态 |
|---|---|
| R2023a/b | ✅ 保留 |
| **R2024a** | ✅ 保留（本机已装） |
| R2024b | ✅ 保留 |
| R2025a | ✅ 保留 |
| R2025b | ⚠️ 移除后又在 R1 恢复（`sps_lib` 调出），宣布即将移除 |
| R2026a+ | ❌ 已彻底移除 |

黑库位置：Simulink Library Browser →
`Simscape → Electrical → Specialized Power Systems`
（含 powergui、Universal Bridge、IGBT、三相电源等）。
必备产品：**MATLAB + Simulink + Simscape + Simscape Electrical**。

---

## 七、全面审计结论（2026-08-13 傍晚）

对已修复系统做了一次完整审计（终端静态分析 + IDA Pro 交叉验证主程序）：

### ✅ 通过项

| 审计项 | 结果 |
|---|---|
| JIT 补丁覆盖 | ✅ 全系统仅 2 个 CEF 框架；唯一含 JIT bug 的已补丁（两处字节 `20008052` 验证通过）；另一个是 ServiceHost v2026.8.0.4 新版（0 个 JIT 导入，无需补丁） |
| GPU 补丁覆盖 | ✅ `libmwcef_common.dylib` 与 `libmwmatlabwindowlib.dylib` 均已补丁；旧字符串残留 0。CEF 主二进制内残留的 `disable-gpu-shader-disk-cache` 是 **Chromium 内置开关注册表**（周边全是 GPU 开关名），非 MathWorks 参数构建代码，正常无需处理 |
| 组件签名 | ✅ 三个被修改组件（CEF framework、2 个 dylib）`codesign --verify` 全部 valid on disk |
| 运行时 | ✅ MATLAB 运行中，崩溃报告零新增 |
| IDA 主程序交叉验证 | ✅ MATLAB 主程序（启动器）无 CEF/JIT 直接依赖；桌面由子进程 dylib 初始化（均已 patch）。主程序仅做：`webui::opt_in::isEnabled` 检查 → `runMatlabDesktop()` |
| IDA CEF 交叉验证 | ✅ IDA 对 `0x8301A78` 正确绑定符号 `_pthread_jit_write_protect_supported_np`，与手工解析一致；补丁点两处字节验证通过 |

### 🔧 本轮（最终审阅）修复的脚本健壮性问题

| 问题 | 影响 | 修复 |
|---|---|---|
| `patch_cef_jit.py` 用 fileoff 而非 vaddr 计算 adrp/bl 目标 | 当未来 Mach-O 的 `__TEXT` vmaddr≠0 时会静默失败（当前 R2024a CEF 恰为 0，侥幸工作） | 统一改用 vaddr 计算，并加了单元测试验证 `text_addr=0x100000000` 场景 |
| 两个补丁器遇到 fat binary 会静默破坏其他架构 slice | 数据损坏风险 | 检测到 fat binary 时安全拒绝，并提示用 `lipo` 提取/合并的正确流程 |

### ⚠️ 已知无害项

| 项 | 说明 | 影响 |
|---|---|---|
| 主 bundle 签名警告 `Info.plist not bound` | 早期一次不完整的 `--deep` 签名尝试残留 | 无害：SIP 已禁用 + adhoc 签名足够，MATLAB 一直正常运行。**勿强行重签整个 bundle**（曾触发 "unsealed contents" 报错） |
| `USE_SWIFTSHADER` 与 GPU 补丁功能重叠 | 二者都是让 CEF 走软件渲染 | 无害：保留其一即可；本机两者都保留，互为冗余 |
| `USE_SWIFTSHADER` 仅对 LaunchServices 启动生效 | 通过 `open`/双击启动时注入；终端直接执行二进制时不注入 | 无害：GPU 补丁（`--disable-gpu`）已提供等效软件渲染，见 §2.4 |
| LaunchAgent plist 硬编码 `/Users/ciscohe` 路径 | 若迁移到其他用户名/机器需改路径 | 无害：本机固定用户。迁移时改 `com.user.matlab-vm-fix.plist` 和 `matlab_vm_fix.sh` 中的绝对路径即可 |

### 结论

**无需进一步修复。** 系统处于稳定可用的最终状态。

**三个问题的最终修复映射：**

| 问题 | 修复 | 验证 |
|---|---|---|
| 安装器/桌面崩溃 | CEF JIT 补丁（`mov w0,#1` × 2 处） | ✅ IDA + 文件层双重验证 |
| Live Editor 渲染 | `libmwcef_common` 0x43788 + `libmwmatlabwindowlib` 0x11ad34 的 `disable-gpu` 补丁 | ✅ 打字/右键菜单正常 |
| Preferences 渲染 | 与 Live Editor 同源（MATLABWindow 体系共用上述 dylib），补丁生效后正常 | ✅ 重启后画面切换正常 |

> ⚠️ **重要教训**：补丁后**必须完全退出并重启 MATLAB**（`open` 之前先 `pkill`），
> 运行中的旧进程不会重新加载已修改的 dylib，会让人误判"补丁无效"。

若日后 MathWorks ServiceHost 自动更新或重装 MATLAB，重跑 `matlab_vm_fix.sh` 即可。

---

## 八、文件清单（本目录）

```
MATLAB_VM_Fix/
├── patch_cef_jit.py               # 补丁器 1：JIT 崩溃（TS_PROCESS_CRASHED）
├── patch_cef_gpu.py               # 补丁器 2：GPU 渲染（编辑器空白/菜单不显示，字符串替换）
├── patch_cef_gpu_extra.py         # 补丁器 2b：GPU 增强（Preferences 滚动/重叠，地址特定）
├── matlab_vm_fix.sh               # 一键修复：设环境变量 + 扫全部 CEF/dylib 补丁
├── com.user.matlab-vm-fix.plist   # LaunchAgent 配置（已装到 ~/Library/LaunchAgents/）
├── Log/matlab_vm_fix.log          # 每次运行的日志（自动生成）
└── README.md                      # 本文档

另（不在本目录，已部署到系统）：
├── ~/Documents/MATLAB/startup.m   # MATLAB 启动配置：figure 用 Painters + docked
└── /Applications/MATLAB_R2024a.app/Contents/MacOS/
    ├── MATLAB                      # 启动器 wrapper（setenv USE_SWIFTSHADER=1 → exec MATLAB_real）
    └── MATLAB_real                 # 原真正 MATLAB 二进制
```

---

## 九、当前版本状态（2026-08-24 VM 1.2 试验后）

### 稳定配置总览（所有项已验证）

| 组件 | 状态 |
|---|---|
| figure 渲染 | `startup.m`：Painters + docked（曲线完整、稳定） |
| CEF JIT 补丁 | ✅ 在位（TS_PROCESS_CRASHED 修复，**永久保留**——1.2 未修 Hypervisor 层） |
| GPU 字符串补丁 | ✅ 在位（Live Editor / Preferences） |
| 增强补丁（NOP×3 + SwiftShader 强制） | ✅ 在位 |
| USE_SWIFTSHADER | ✅ v2 wrapper 注入（无 NO_SWIFTSHADER 标记） |
| JAVA_TOOL_OPTIONS | ✅ LaunchAgent 设置（Swing 软件渲染） |
| LaunchAgent | ✅ 已加载，登录自动运行 |

### VM 1.2 试验结论（详见 experiment_vm12.md）

- 1.2 的 OpenGL 加速**对 MATLAB figure 不可用**：第一次 plot 勉强成功（慢），
  之后 GL 管线损坏全部空白。根因：兼容层只修简单游戏场景，
  未覆盖 MATLAB 的 VBO+着色器+MSAA 管线。
- Preferences 在 1.2 下**自发改善**（但多开后仍有撕裂）。
- 将来 VM 更新若提到 MSAA/VBO/着色器修复，可重试 OpenGL。

### 当前版本 vs ~/MATLAB_R2024a_BACKUP.app 的区别

备份是 2026-08-24 试验**前**做的。两者差异：

| 项 | 备份（试验前） | 当前版本 |
|---|---|---|
| 二进制补丁（JIT/GPU/增强） | 相同 ✅ | 相同 ✅ |
| startup.m | Painters + docked | Painters + docked（仅注释更新） |
| wrapper | v1（无条件注入） | **v2**（带 NO_SWIFTSHADER 标记检测，默认行为相同） |
| Info.plist LSEnvironment | **有** USE_SWIFTSHADER=1 | 无（已删，更干净，避免双注入） |
| launchctl 全局 USE_SWIFTSHADER | 可能有 | 无（已清） |

**结论：当前版本 ≥ 备份**（更干净、wrapper 更灵活、行为等价）。
若回滚到备份，需注意备份的 Info.plist 含旧 LSEnvironment 键（无害但冗余）。

### 已修复的脚本/文件错误历史（避免再犯）

- `patch_cef_jit.py`：fileoff/vaddr 混用 bug 已修（fat binary 拒绝处理）
- `patch_cef_gpu.py`：fat binary 静默破坏 bug 已修
- 诊断自污染：`ps eww | grep 变量名` 会匹配自身命令行 → 用 MATLAB `getenv()` 验证
- 补丁后必须完全重启 MATLAB（旧进程不加载新 dylib）
- 不要 `codesign --deep` 重签整个 MATLAB bundle（"unsealed contents" 报错）
- 不要全局 `launchctl setenv USE_SWIFTSHADER`（污染 PLECS 等 Chromium 应用）

---

## 十、同源案例：Devin Desktop（Electron）窗口不停闪烁（2026-09-23）

> §一 的根因是 **VM 级**的，不限于 MATLAB。这是第二个实例：
> 修复思路与 §2.2 一致（**关掉硬件加速，走软件渲染**），
> 但 Electron 系有**官方零侵入通道**，不需要改 bundle、不需要重签。

### 症状

- `/Applications/Devin.app` 启动后窗口**持续闪烁/重绘**；进程不崩溃
- 日志里**没有任何 GPU / 渲染错误**（典型「能跑但画不对」）
- 没有任何 GPU 进程崩溃报告

### 取证（含三个防误判要点）

```bash
# 1. 确认是 Electron 系 VS Code fork，且未打包（main.js 可直接读改，无需解 asar）
python3 -c "import json;d=json.load(open('/Applications/Devin.app/Contents/Resources/app/product.json'));print(d['dataFolderName'],d.get('windsurfVersion'),d['version'])"
#   -> .devin 3.10.31 1.126.0        （1.126.0 是 VS Code 基线版本）
#      bundle id = com.exafunction.windsurf（Windsurf/Codeium 的 Electron 壳）

# 2. 【防误判】崩溃报告必须靠 procPath / coalitionName 认领归属，不能只看进程名
ls -t ~/Library/Logs/DiagnosticReports/ | grep chrome_crashpad_handler | head
#   抽查最新一份 chrome_crashpad_handler-*.ips：
#     procPath      = /Applications/Qoder CN IDE.app/.../chrome_crashpad_handler
#     coalitionName = com.aliyun.lingma.ide
#   -> 属于 Qoder，与 Devin 无关，不要当成本次证据

# 3. 【防误判】logs 下短时间内多个批次目录 ≠ 崩溃循环
ls -1t ~/Library/Application\ Support/Devin/logs/
#   本次 5 个批次（20:19 / 21:42 / 21:45 / 21:46:03 / 21:46:40）均为**人为重启**（已确认）
```

### 修复：`~/.devin/argv.json`（零侵入）

VS Code 系的 `out/main.js` 里 `VK()` 会读
`path.join(homedir(), <dataFolderName>, "argv.json")`（有 `VSCODE_PORTABLE` 时改读 portable 目录），
命中的键经 Electron `app.disableHardwareAcceleration()` 生效。
**所以 Electron 系应用优先走这个通道，别去动二进制。**

```bash
cp ~/.devin/argv.json ~/.devin/argv.json.bak-$(date +%Y%m%d)   # 备份
```

把文件里那行注释打开（其余保持原值不动）：

```jsonc
{
    // 原为: // "disable-hardware-acceleration": true,
    "disable-hardware-acceleration": true,
    "enable-crash-reporter": true,
    "crash-reporter-id": "……保持原值……"
}
```

```bash
# 必须完全重启：关窗口不算，Electron 主进程不重启不会重读 argv.json
pkill -f "/Applications/Devin.app"; sleep 3; open -a Devin; sleep 15
```

**验证（两条都过才算生效）**：

```bash
pgrep -fl "Devin Helper (GPU)" || echo "✅ 无 GPU 进程 = 软件渲染已生效"
ps aux | grep "Devin Helper" | grep -oE '\-\-(disable-gpu[a-z-]*|use-gl|use-angle)[=a-z-]*' | sort -u
#   -> --disable-gpu-compositing
#      --use-gl=disabled
```

> ⚠️ **别在主进程命令行里找 `--disable-gpu`**：Electron 的
> `app.commandLine.appendSwitch()` 只改内存里的 `base::CommandLine`，**不写回 argv**，
> 所以 `ps` 在主进程上看不到它。只有 Chromium 派生的**子进程** argv 才会带上开关
> （且子进程拿到的是 `--disable-gpu-compositing` / `--use-gl=disabled`，不是 `--disable-gpu`）。
> 判据要认**「GPU 进程消失」**，不要认 `ps` 字符串。

### 通道对照：什么时候该用哪种修法

| 应用 | 注入通道 | 改 bundle / 重签 | 怕自动更新覆盖 |
|---|---|---|---|
| MATLAB（CEF） | 二进制字符串补丁改 `--disable-gpu`（§2.2） | ✅ 要 | 要重跑脚本 |
| MATLAB（CEF） | wrapper 注入 `USE_SWIFTSHADER=1`（§2.4） | ✅ 要 | 要重做 |
| **Devin（Electron）** | **`~/.devin/argv.json`** | ❌ 不要 | ❌ 不受影响 |

**结论：Electron / VS Code 系应用优先找 argv.json 这类官方配置通道；只有 CEF 这种没有配置通道的才需要动二进制。**

### 副作用与已知未解

- ⚠️ `--disable-gpu-compositing --use-gl=disabled` 是**最激进档**（渲染进程完全无 GL）。
  实测副作用：**Editor → Agent 切换视图时面板一片空白、AI 组件不加载**。
  - 实际绕法：用 **New Agent Window** 开新的 Agent 窗口，功能正常。
  - 疑似原因（**未证实**）：软件合成下 OOPIF/webview 切换视图未提交新帧，同上表「Preferences 画面不切换/重叠」同族。
- **未验证的中间态方案**：去掉 `disable-hardware-acceleration`，只加 `--disable-gpu-compositing`
  （需先扩 `out/main.js` 的 argv.json 白名单数组，再 adhoc 重签）。预期保留防闪同时恢复面板重绘，代价是动 bundle。
- **argv.json 白名单**（硬编码在 `out/main.js`）：
  `disable-hardware-acceleration` / `force-color-profile` / `disable-lcd-text` /
  `proxy-bypass-list` / `remote-debugging-port`（linux 另加 2 项）。
  想用别的 Chromium 开关，必须先扩这个数组。
- **无关噪音（勿误判）**：每条启动批次的 `main.log` 都有
  `[error] CodeWindow: failed to load (reason: ERR_BLOCKED_BY_RESPONSE, code: -27)`，
  在本次改动**之前**就存在，与闪烁无关。

### 回滚

```bash
cp ~/.devin/argv.json.bak-<日期> ~/.devin/argv.json
pkill -f "/Applications/Devin.app"; sleep 3; open -a Devin
```

---

*记录日期：2026-08-24（VM 1.2 试验后最终版）；2026-09-23 追加 §十*
