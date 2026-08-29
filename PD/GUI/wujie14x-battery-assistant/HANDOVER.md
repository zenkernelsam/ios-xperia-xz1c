# 无界14X 电池助手 — HANDOVER

> 这是接手提示文档，写给下一个 agent。
> 如果你是新会话的接手者，请先读完这份文件，再动代码。
> 不要重新设计架构，不要重构已完成部分。

---

## 1. 目标
用 C# WinForms（.NET 10）为 机械革命无界14X（MECHREVO WUJIE14XA）写一个轻量美观的电池助手 GUI。功能已经基本成型，主要剩余工作是**把 UI 改成 WMO 风格的实心饼图 + 信息卡优化 + 构建/发布验证**。

- 项目路径：`D:\Desktop\Patch\PD\GUI\wujie14x-battery-assistant\`
- 主窗体：`Form1.cs`
- 自绘控件：`Controls\PillButton.cs`、`Controls\SlimSlider.cs`
- 主题颜色：`AppTheme.cs`
- 进度饼图：`ProgressRing.cs`

## 2. 当前状态
- 项目已存在，`winform.csproj` 已配置。
- 已有 Release 构建通过。
- 已发布版本：`D:\Desktop\Patch\PD\GUI\publish\winform.exe`
- 离屏快照工具已存在：`D:\Desktop\Patch\PD\GUI\tools\Snapshot\`
- **不要启动 GUI**，用户现在在睡觉，只做离线构建/截图/静态验证。

## 3. 本轮任务（按优先级）
1. 把 `ProgressRing.cs` 从“细环”改成 WMO 式**实心饼图**。
   - 背景整圆用轨道色填充。
   - 前景用 `FillPie`/`AddPie` 画出实心扇形，起始角 -90°。
   - 保留颜色分段与中心白字。
2. 修复 `PillButton.OnMouseLeave` 里**误触发 `Clicked`** 的 bug。
   - `OnMouseLeave` 只应清状态，不应触发点击。
3. 把主界面信息区改成 WMO 式卡片。
   - 两张信息卡：电池状态、功率状态。
   - 卡片颜色：`AppTheme.Card`、`AppTheme.Border`。
   - 卡片圆角、边框、间距统一，视觉保持轻量。
4. 用 `tools\Snapshot` 离屏截图，检查：
   - 实心饼图视觉是否像 WMO；
   - 卡片是否对齐、无白底；
   - 按钮是否仍正常；
   - 文本不溢出。
5. 构建 + 发布验证：
   ```powershell
   dotnet build -c Release
   dotnet publish -c Release -r win-x64 --self-contained true -p:PublishAot=false -o ..\publish
   ```
   或直接在 `winform` 目录运行。
6. 更新 `HANDOVER.md`（如继续改动）或新建 `DEVLOG.md`。

## 4. 安全红线（必须遵守）
- **不要执行真实 EC 写入**。
- **不要启动 GUI**。
- **不要碰电池/功耗功能**。
- 不引入第三方 UI 库，只用 `System.Drawing`。
- 保持 `PublishAot=false` / `Trimming=false`（WinForms + trimming 不可靠）。
- 若需要启动进程，只能跑 `Snapshot`（离屏）或 `winform.exe backend-verify`、`diagnostics`、`safety-check`。
- `backend-verify` / `diagnostics` / `safety-check` 均为只读诊断。
- 不要删除或绕过安全校验。

## 5. 代码事实
- `ProgressRing.cs` 目前仍是 **22px 环带圆环**，不是实心饼图。
- `PillButton.cs` 在 `OnMouseLeave` 里错误地 `Clicked?.Invoke`，必须删掉。
- `Form1.cs` 当前有基本信息卡和按钮，但样式仍是普通 Label，需要升级成 WMO 卡片。
- `AppTheme.cs` 已有完整颜色：
  - `Background = #202838`
  - `Card = #272C3C`
  - `Border = #303C4F`
  - `OkGreen = #46AF0D`
  - `AccentButton = #F8A005`
  - `SliderBlue = #5F93FF`
  - `BadRed = #DF3A3A`
  - `RingText = #FDFDFD`
- `ProgressRing` 已有 `SetValues(byte? percentage, double? watts, double limitWatts, bool isCharging)`，不要改接口。
- `SlimSlider` / `PillButton` 已能离屏渲染。
- 快照工具路径：`D:\Desktop\Patch\PD\GUI\tools\Snapshot\Program.cs`

## 6. WMO UI 参考事实
- WMO 本体：`WiseMemoryOptimzer.exe`，Delphi 11 + FoxUI 自绘。
- 主面板颜色：`#303C4F`、`#272C3C`。
- 主按钮填充：`#F8A005`，描边 `#E69704`。
- 进度饼图：**实心饼盘**，绿色 `#46AF0D`，轨道/副色 `#CFEFC1`。
- 文本：`#F8F8F8` / `#FDFDFD` / 次级 `#B3B4B9`。
- 滑条蓝：`#5F93FF`，轨道 `#3C2C27`。
- 托盘图标色分段：<60% 绿 `#46AF0D`；60-79% 黄 `#FFBA01`；≥80% 红 `#DF3A3A`。
- 字体：`Segoe UI`；中文界面可用 `Microsoft YaHei UI`。

## 7. 构建注意
- 当前 `winform.csproj` 已关闭 AOT 与 Trimming。
- 发布目录：`D:\Desktop\Patch\PD\GUI\publish\`
- 不要打开 GUI。构建完后，如果要视觉验证，请使用 `Snapshot` 工具或直接打开 PNG。

## 8. 当前分支/改动
- 分支：`main`
- 有未提交改动，包含：
  - `ProgressRing.cs`
  - `Form1.cs`
  - `Controls\PillButton.cs`
  - `Controls\SlimSlider.cs`
  - `AppTheme.cs`
  - `DEVELOPMENT_LOG.md`
  - `Program.cs`
- 你可以直接继续修改，不要回滚这些文件。

## 9. 明确别做的事
- 不要重写 EcBackend / PowerGuard。
- 不要改 EC 寄存器协议。
- 不要尝试启用 AOT/Trimming。
- 不要把 UI 改成 WPF/Electron/Qt。
- 不要新增第三方依赖。
- 不要修改已发布目录结构。
- 不要生成新的启动说明。
- 不要创建自动化/定时任务。

## 10. 验收
完成的标准：
1. `dotnet build -c Release` 通过。
2. `dotnet publish ...` 通过。
3. `tools\Snapshot` 生成的 PNG 能看到 **实心饼图 + 正常卡片 + 按钮**。
4. `PillButton` 不再在 `MouseLeave` 触发 `Clicked`。
5. 没有启动 GUI，没有真实 EC 写入。
6. 项目目录没有新增无关文件。

如果无法完成，请把原因写清楚，不要把半成品伪装成已完成。
