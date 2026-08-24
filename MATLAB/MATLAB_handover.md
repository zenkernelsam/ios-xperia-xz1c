# MATLAB 虚拟机部署 Handover（macOS → Windows 交接文档）

> 用途：换机器/换平台继续 MATLAB 安装与电力电子仿真研究时，直接带这份文档开新对话。
> 生成日期：2026-08-14
> 来源环境：Apple 虚拟化框架 VM（VirtualMac2,1，macOS 15.6.1，Apple Silicon，12GB RAM）

---

## 0. 一句话总结

在 **Apple 虚拟机** 上装 MATLAB R2024a 做电力电子仿真，遇到的核心困难是
**Chromium (CEF) 在虚拟机里无法正常渲染**：
- ① JIT 检查崩溃 → 已用二进制补丁解决
- ② GPU 加速合成不完整 → 部分解决（Live Editor/Control System Designer 已正常）
- ③ figure 空白 → 已解决（Painters + docked）
- ④ 残余瑕疵（Preferences 重叠、Ribbon 选项卡不刷新）→ 无害，未根治

---

## 1. 项目目标

- 在虚拟机上安装 MATLAB，用于**电力电子仿真**（三电平 Flying Capacitor PFC 的补偿器设计，`Compensator_Design.m`）。
- 必须使用 **黑库（Specialized Power Systems, SPS）**，因此选 **R2024a**（黑库稳定可用）。
- 许可证：**淘宝买的 MathWorks 账号 + 密码**，Login Named User (LNU) 许可，首次启动时登录（两步验证需验证码）。

---

## 2. 黑库（SPS）版本时间线（重要，决定装哪个版本）

| 版本 | 黑库 SPS 状态 |
|---|---|
| R2023a/b | ✅ 保留 |
| **R2024a** | ✅ 保留（**本机已装，推荐**） |
| R2024b | ✅ 保留 |
| R2025a | ✅ 保留 |
| R2025b | ⚠️ 移除后又在 R1 恢复（`sps_lib` 调出），宣布即将移除 |
| R2026a+ | ❌ 已彻底移除 |

黑库位置：Simulink Library Browser → `Simscape → Electrical → Specialized Power Systems`
（含 powergui、Universal Bridge、IGBT、三相电源等）。
必备产品：**MATLAB + Simulink + Simscape + Simscape Electrical**（Simscape 会自动勾选）。

---

## 3. 已解决的问题（macOS 上）

### 问题 1：安装器/桌面崩溃 `TS_PROCESS_CRASHED`
- **根因**：CEF 里 V8 引擎初始化时调用 `pthread_jit_write_protect_supported_np`，
  该函数在 Apple 虚拟化框架 VM 里返回 0，Chromium 的 `CHECK` 失败 → `brk #0` → SIGTRAP。
- **崩溃点**：`Chromium Embedded Framework` 内 `0x688C08`（`brk #0`）。
- **修复**：把 2 处 `bl _pthread_jit_write_protect_supported_np; cbz w0` 里的 `bl`
  改为 `mov w0,#1`（字节 `20 00 80 52`），强制返回"支持"。
  - 补丁地址（R2024a CEF，fileoff==vaddr）：`0x1F53C0`、`0x688BF0`
- **脚本**：`patch_cef_jit.py`（幂等，自动解析 Mach-O 找所有调用点）

### 问题 2：Live Editor 打字空白 / 右键菜单不显示
- **根因**：CEF WebUI 走 GPU 硬件加速合成，VM GPU 合成不完整 → 局部不刷新。
- **修复**：把参数 `disable-gpu-shader-disk-cache`（29字符）替换为 `disable-gpu`（11字符）
  + 长度参数 `mov w1,#29` → `mov w1,#11`。
  - `libmwcef_common.dylib`：字符串 `0x43788`，长度指令 `0x68D4`
  - `libmwmatlabwindowlib.dylib`：字符串 `0x11AD34`，长度指令 `0x13DA0`
- **脚本**：`patch_cef_gpu.py`（通用字符串替换，幂等）

### 问题 3：Control System Designer 面板空白
- **根因**：Java Swing 用 Metal/OpenGL 加速，VM GPU 不完整。
- **修复**：全局环境变量
  ```bash
  launchctl setenv JAVA_TOOL_OPTIONS "-Dsun.java2d.metal=false -Dsun.java2d.opengl=false"
  ```
- ⚠️ 不要加 `-Dapple.awt.graphics.UseQuartz=false`（Java 11 已废弃，会导致桌面起不来）。

### 问题 4：figure（bode/plot）窗口空白，但导出图片正常
- **根因**：① VM GPU OpenGL 加速不完整；② MATLAB 已知 bug——undocked 浮动 figure 可能空白。
- **修复**（`~/Documents/MATLAB/startup.m`）：
  ```matlab
  set(groot, 'defaultFigureRenderer', 'painters');      % Quartz 矢量绘制，不走 GPU
  set(groot, 'defaultFigureWindowStyle', 'docked');     % 停靠规避空白 bug
  ```
- **急救**（当前会话空白 figure）：`set(gcf,'WindowStyle','docked')` 再 `'normal'`。
- ⚠️ macOS 不支持 `opengl('save','software')`（官方禁止，报错），Painters 是正确替代。

---

## 4. 残余未解决问题（无害，不影响干活）

| 问题 | 症状 | 临时缓解 |
|---|---|---|
| Preferences 设置窗口 | 滚动慢、多次开关后画面重叠 | 少用；需要时重启 MATLAB |
| Ribbon 选项卡（Editor/View） | 偶尔不显示 | `Command+O` 打开任意文件触发重绘即恢复 |
| figure 默认 docked | 不再是弹窗，变成桌面 Tab | 可 `set(groot,'defaultFigureWindowStyle','normal')` 改回 |

这些是 CEF 渲染在 VM 上的固有限制，与 Preferences 同源，未找到彻底根治手段。

### 4.1 VM 1.2 OpenGL 加速试验结论（2026-08-24）

VirtualMacOniPad 1.2 引入了 OpenGL/OpenCL 加速（OpenGLPVGCompat 兼容层），
对 MATLAB figure **不可用**：
- 坐标轴/网格/标签正常，但**曲线(line)不显示**；关闭 GraphicsSmoothing 后仅第一次成功（极慢），之后 GL 管线损坏全部空白
- 离屏渲染（print 导出）正常 = 数据管线没问题，仅屏幕上屏失败
- 根因：兼容层只修了简单游戏场景（清 FSAA 采样、Rosetta 顶点缓冲内联），未覆盖 MATLAB 的 VBO+着色器+MSAA 管线
- **结论：figure 保持 Painters + docked 稳定方案；JIT/GPU 补丁全部保留**
- 将来 VM 更新若 changelog 提到 MSAA/VBO/着色器修复，可重试 OpenGL

---

## 5. 关键文件清单（macOS）

```
~/Desktop/Patch/MATLAB/MATLAB_VM_Fix/
├── patch_cef_jit.py           # 补丁器1：JIT 崩溃（通用，幂等）
├── patch_cef_gpu.py           # 补丁器2：GPU 参数字符串替换（通用，幂等）
├── patch_cef_gpu_extra.py     # 补丁器2b：地址特定增强（R2024a 专用）
├── matlab_vm_fix.sh           # 一键修复（LaunchAgent 登录自动运行）
├── com.user.matlab-vm-fix.plist  # LaunchAgent 配置
├── matlab_launcher_v2.c       # wrapper 源码（NO_SWIFTSHADER 标记检测）
├── experiment_vm12.md         # VM 1.2 OpenGL 加速试验方案与结论
├── backups/                   # 备份资产（UNPATCHED 原始版 + PATCHED 工作版）
├── Log/matlab_vm_fix.log      # 运行日志（git 已忽略）
└── README.md                  # 完整文档（根因/修复/踩坑/审计/版本状态）

~/Documents/MATLAB/startup.m   # figure 修复（Painters + docked）

~/Library/LaunchAgents/com.user.matlab-vm-fix.plist  # 已部署的 LaunchAgent

/Applications/MATLAB_R2024a.app/Contents/MacOS/
├── MATLAB                      # v2 启动器 wrapper（注入 USE_SWIFTSHADER=1）
└── MATLAB_real                 # 原真正 MATLAB 二进制
```

安装包：
- `~/Desktop/matlab_R2024b_macOSAppleSilicon.dmg`（R2024b，未用）
- 已挂载过的 R2024a 完整离线包（6.1GB archives，现已卸载）

---

## 6. 转移到 Windows 的关键注意事项

### 6.1 macOS 的补丁在 Windows 上大概率不需要
- `pthread_jit_write_protect_supported_np` 是 **macOS 专属** API，Windows 的 CEF 没有这个检查。
- macOS 的 JIT/GPU 补丁**全部不适用于 Windows**（Mach-O vs PE，地址完全不同）。

### 6.2 Windows 上要重新诊断的问题（如果有）
- **figure 空白**：Windows 下 `opengl('save','software')` **是支持的**，
  遇到空白直接：
  ```matlab
  opengl software
  ```
  （macOS 上这条被禁止，Windows 无此限制）
- **CEF 渲染**：如果是 Windows 虚拟机（VMware/Hyper-V），
  可能遇到 `vm3dgl64.dll` 崩溃（VMware 3D 驱动问题），
  MATLAB 官方建议在 VMware 里**关闭 3D 加速**或用软件 OpenGL。
- **JIT 崩溃**：Windows 无此问题，不需要补丁。

### 6.3 许可证（淘宝账号）
- LNU 许可，**首次启动 MATLAB 时登录**，两步验证需验证码。
- 安装时选"登录 MathWorks 账号"，产品文件若用离线包则安装不耗流量，登录那一步才联网。

### 6.4 黑库验证命令
装完后验证黑库存在：
```matlab
sps_lib    % 或检查工具箱目录
ver        % 看是否有 Simscape Electrical
```

---

## 7. 如果开新对话，这样开头最省时间

> "我在 Windows 上装 MATLAB R2024a 做电力电子仿真（要用黑库 SPS），
> 之前 macOS 虚拟机上遇到过 CEF 渲染问题（见 HANDOVER.md），
> 现在 [描述你遇到的具体现象]。"

---

*完*
