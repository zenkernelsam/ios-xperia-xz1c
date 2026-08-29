# 无界14X 电池助手 M1 进展

## 2026-08-29

- `EcBackend` 已保留双通道路由：低区 ACPIDriver，`>0x7FF` 仅 WinRing0/I2EC；全 EC 访问 250ms 节流并串行化。
- 启动自检继续要求 RSOC/0x07B9 对拍和 SPCTRL1 模式检查；失败时锁定高地址写。
- 新增疑似并发 EC 进程探测，命中 Python/guard/ec/battery/charge 或命令行含 `charge_power_guard`、`WinRing0`、`I2EC` 时暂停 EC 读取并在 UI 警告。
- 新增 WinForms 暗色骨架：`#202838` 主背景、`#272C3C` 卡片、`#303C4F` 边框、`#F8F8F8` 主文字、`#B3B4B9` 次级文字。
- 新增 GDI+ 自绘圆环：外径约 280px、22px 环带；绿色 `#46AF0D` + 轨道 `#CFEFC1`，接近 45W 转 `#F8A005`，达到上限转 `#DF3A3A`。
- 主按钮按 WMO 药丸比例实现，首版使用滑条蓝 `#5F93FF` 保持整体冷色一致性；45W 守护逻辑留待 M2 接线。

## IDA 校正

- `sub_C7B600` 实为通知文案/状态文本处理，不是圆环绘制入口；附录 B.2 的“sub_C7B600 圆环绘制”需要后续调用链修正。
- `sub_C8EC90` 中 `3943463` 是 Delphi `TColor` 的 BGR 编码，对应 `#3C2C27`；本轮 UI 按 `GUI_PLAN.md` 像素级暗夜蓝灰定稿使用 `#272C3C`。
- 药丸按钮绘制确认：主体/描边各外扩 1px；绿色变体同样双层。

## 编译与阻塞

- `dotnet build` 已通过，0 警告 / 0 错误。
- `backend-verify` 上次被 WinRing0 服务路径错误和 StopPending 状态阻塞；当前非管理员会话无法修复服务，醒来后需管理员运行 `install_winring0.ps1`。
- 未启动 GUI，未执行任何 EC 写操作。
## 2026-08-29 · M2 功能接线

- 新增 `PowerGuard`：45W 上限、2W 滞回、250ms 采样；CHARGING/STOPPED 双态，STOPPED 无条件维持停充电压。
- 功率模型改用 Win32 `GetSystemTimes` 计算全系统 CPU 利用率，修正进程级 CPU 会低估总功耗的问题。
- 所有电压写入走 `SafeWriteByteAsync` 单一队列和 250ms 节流；`0x0522+0x0836` 双寄存器写入后触发 `0x0832.bit1`。
- 恢复电压沿用 v3.2 规则：`desired < 16000mV` 时使用常量 16600mV，避免把停充残留当正常电压。
- 恢复条件沿用 v3.3 规则：只看当前系统功耗 `< 43W`，不使用触发时充电功率峰值。
- UI 接入充电上限滑条（20–100%，松手提交），调用 `0x07B9 + 0x07C3=0x04` 两步闭环。
- 配置持久化到 `%LOCALAPPDATA%\Wujie14XBatteryHelper\settings.json`；只有用户先前启用过上限后，启动才会在 gate=False 时自动重触发。
- 修复启动竞态：先恢复充电 gate，再启动 45W 守护，避免两个操作并发抢 EC 队列。
- `dotnet build` 通过；`backend-verify` 复测确认当前仅 `ACPIDriver=True / I2EC=False`，仍被 WinRing0 服务路径与 StopPending 阻塞。

## 2026-08-29 · WMO 风格控件与诊断模式

- 继续用 IDA 拆 `TFoxTrackBar` 绘制链：控件默认 150×22，轨道厚度 6，滑块尺寸 20；暗色轨道常量 `3943463` 按 BGR 对应 `#3C2C27`，滑条蓝 `16749407` 对应 `#5F93FF`。
- 新增 `SlimSlider`：GDI+ 自绘圆角轨道、蓝色填充、20px 滑块；支持拖动、键盘增减和松手提交，不再使用原生 `TrackBar`。
- 新增 `PillButton`：复刻 WMO 药丸双层描边几何；IDA 确认主体填充 `0x05A1F8` 对应 `#F8A105`，描边 `0x0497E6` 对应 `#E69704`，替换临时蓝按钮。
- `Form1` 已切换到上述两个自绘控件；当前 `ClientSize` 为 700×720，圆环在 240px 边界内按 22px 环带居中绘制。
- 新增只读 `diagnostics` 模式：仅报告系统/权限/配置路径/并发进程/通道/自校验/快照，不执行 `SetChargeLimit`，不启动 `PowerGuard`。
- 新增 `GUI\tools\Snapshot` 离屏渲染工具，仅绘制样例控件，不创建 `Form1`、不触碰 EC；已用于静态视觉检查。
- Release 构建通过：0 警告 / 0 错误。`dotnet run -- diagnostics` 实测只读返回 `ACPIDriver=True / I2EC=False`，失败原因仍为 WinRing0 服务不可用。
- NativeAOT publish 被官方限制阻塞：`NETSDK1175` 明确说明 WinForms 不支持/不推荐启用裁剪；本轮不强行绕过，后续可评估非裁剪 NativeAOT 或保留框架依赖发布。

## 2026-08-29 · FoxCircleProgress 真链校正

- 定位真实设计器事件链：`FoxCircleProgress1GetShowStr` 指向 `sub_C8DBD0`；同表相邻 `Timer1Timer` 指向 `sub_C8FC60`。
- `sub_C8DBD0` 确认圆环文本为控件百分比；启用态颜色 `896838 = 0x0DAF46` 按 Delphi BGR 对应 `#46AF0D`，动画/特殊态 `1035341 = 0x0FCC4D` 对应 `#4DCC0F`。
- `sub_C8FC60` 确认图标动画角度每 tick 增加 10°，到 360° 归零；`sub_C8FCB0` 是托盘图标渲染器，不是主窗圆环本体。
- 托盘图标百分比分段色确认：<60% `#46AF0D`；60–79% `0x01BAFF` BGR 对应 `#FFBA01`；>=80% `0x3A3ADF` BGR 对应 `#DF3A3A`；文本为 `0xFDFDFD` 对应 `#FDFDFD`。
- `ProgressRing` 已改用三分段证据色和 `#FDFDFD` 文本；字号改为控件高度比例，避免 DPI 缩放失真。
- `SlimSlider` / `PillButton` 改为暗背景填充，修正离屏渲染和暗色布局中的白色控件底；滑块尺寸与 1px 边线改为按 DPI 换算。
- `PillButton` 补自绘 `Clicked` 事件，避免控件状态与原生 Click 语义不一致；`Form1` 已接线。
- 精确按钮常量校正回 `sub_C8CDB0` 证据：填充 `368888 = 0x05A0F8` 对应 `#F8A005`，描边 `301030 = 0x0497E6` 对应 `#E69704`。
- Release 构建通过：0 警告 / 0 错误；离屏快照已复查圆环、滑条、按钮背景与色彩。

## 2026-08-29 · 安全加固与发布验证

- 修复 `WriteThrough` 通道防护缺口：即使存在 ACPIDriver，未通过 I2EC 自校验时也拒绝高地址写入。
- `PowerGuard` 新增采样失败退避：250ms 起步，连续失败指数延长到最多 4s；恢复后自动回到 250ms。
- `PowerGuard.Dispose` 现在清空 worker 引用，避免旧任务状态误判为运行中。
- 项目显式设置 `PublishAot=false` / `Trimming=false`，绕开 WinForms + 裁剪的官方限制，采用框架正确性优先的非裁剪发布。
- 修复 CLI 诊断模式被 GUI 单实例互斥体挡住的问题：`backend-verify`、`diagnostics`、`safety-check` 不再创建 GUI 互斥体。
- 新增 `safety-check` 只读验证：确认后端初始化、`0x800` 高地址写被策略阻止、写门未解锁；不发起 EC 写。
- Release 构建通过：0 警告 / 0 错误。
- 非裁剪自包含发布成功：`D:\Desktop\Patch\PD\GUI\publish\winform.exe`；发布版 `safety-check` 实测 PASS。
- 真实 I2EC 仍因 WinRing0 服务不可用阻塞，需管理员修复后执行 `backend-verify`。

## 2026-08-29 · WMO 实心饼图与信息卡收尾（HANDOVER 轮）

- `ProgressRing` 从 22px 细环改为 WMO 风格实心饼盘：整圆轨道用轨道色 `FillEllipse` 填充，前景用 `FillPie` 实心扇形（起始角 -90°，swipe = 百分比 × 3.6°）；保留三分段颜色（近上限琥珀 / 达上限红 / 其余绿）与中心 `#FDFDFD` 白字；`SetValues(byte?, double?, double, bool)` 接口未变。
- 修复 `PillButton.OnMouseLeave` 误触发：删除其中 `if (Enabled) Clicked?.Invoke(...)`，`MouseLeave` 现在只清空 `isHovered`/`isPressed` 并 `Invalidate()`；`Clicked` 仅在 `OnMouseUp` 触发。
- 新增 `Controls\CardPanel.cs`：GDI+ 自绘圆角信息卡（背景 `AppTheme.Card`、1px 边框 `AppTheme.Border`、圆角按 DPI 换算、14px 内边距文本），未引入任何第三方依赖。
- `Form1` 的 `usedCard` / `availableCard` 由普通 `Label` 换为 `CardPanel`，坐标与尺寸不变，仍为 604×52 两行布局。
- `tools\Snapshot` 扩展为 700×640 画布并按 `Form1` 布局同时离屏渲染：实心饼图（72% / 38.4 W / 45W 上限，绿色态）、两张信息卡、SlimSlider（80%）、PillButton；输出 `ui_snapshot.png` 已人工核对：实心饼盘、卡片圆角边框、橙色药丸按钮全部正常，无白底、无错位、文本无溢出。
- `dotnet build -c Release` 通过：0 警告 / 0 错误；`dotnet publish -c Release -r win-x64 --self-contained true -p:PublishAot=false -o ..\publish` 通过（保持 `PublishAot=false` / `Trimming=false`）。
- 未启动 GUI，未执行任何 EC 写入，未改动 `EcBackend` / `PowerGuard` / EC 协议，项目未新增第三方依赖。
