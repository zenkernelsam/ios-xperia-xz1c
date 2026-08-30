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

## 2026-08-29 · M2-M4 功能补齐 + WinRing0/I2EC 实测打通 + WMO 风格定稿

### 驱动与 I2EC 通道（本次先决条件）
- 清理 StopPending 残留后成功安装 WinRing0 驱动（`install_winring0_retry2/start.ps1` 系列脚本，管理员 UAC）；服务 Running。
- **修复 EcBackend 致命 bug**：WinRing0 IOCTL 常量错误（原 `0x00222CCC/0x00222CD8` → 以已验证 Python 实现为准改为 `0x9C4060CC/0x9C40A0D8`）导致端口读写全部失败；修正后 `backend-verify` 实测 `CHANNELS ACPI=True I2EC=True` + `I2EC SELF-VALIDATION PASS`。
- 实测快照：RSOC=82%、I=0mA、V=15,645mV、Target=0xD2(82%+停充位)、Gate=0x26(bit2=1)、AP=0x81、Alert=0 —— 与真实硬件状态一致。

### EcBackend 新增（不改协议语义，沿用 250ms 节流+单写队列+五步闭环）
- `ReadChargeStrategy/SetChargeStrategy`（0x07A6 RMW 清 bits5:4、保留 bit3 触控板 LED；前置 ApExist=1）。
- `ReadPerformanceMode/SetPerformanceMode`（0x0751：办公 0xA0/游戏 0x00/极速 0x10；不生效时明示"仅插电生效"）。
- `ReadPlGate/SetPlOverride`（0x0783-85；门控 ApExist=1 且 0x0727.bit6=1，不满足拒绝写入）。
- `ReadTcc/SetTcc`（0x0786；启用=N|0x80，禁用=0x00，拦截裸 0x80）。
- `ReadFlexiChargeSlot/IsFlexiChargeLowerLimitAvailable`（0x0773；0xFF=未格式化=下限禁用）。
- `EnterPowerEventCooldown`（电源事件退避：冻结所有 EC 访问 10s，接入 250ms 节流器）。

### Form1 功能补齐（按 GUI_PLAN §三/§四）
- **托盘驻留**：关窗=缩托盘继续守护（NotifyIcon + 暗色菜单：显示/退出恢复电压）；退出才真正清理。
- **电源事件退避**：`WM_POWERBROADCAST`（AC 变化/恢复）→ 冻结 EC 10s（安全铁律落地）。
- **充电策略三段按钮**（标准/均衡/保养慢充）与**性能模式三段按钮**（办公 25W/游戏 45W/极速 65W），选中态由 EC 实时回读。
- **监控补全**：三张信息卡（电量/电压/温度/健康度/循环/功率/电流/设计容量；适配器等级/BAT_ALERT/e-marker 排障灯：AC 在+ADPT=0+I=0+ALERT=0 → 黄灯换线提示）。
- **高级设置对话框** `AdvancedSettingsForm`：PL override（门控显示+应用 30/38/42/跟随 BIOS）、TCC（60-100°C 滑条+启用/关闭）、充电下限（FlexiCharge 未检测到→禁用说明）。
- `PillButton` 升级：**WMO B.2 三层渐变** `#FEE3B1→#F8A005→#DC8300`（悬停/按下明暗变化）+ `Checked` 选中态（未选中=暗卡片样式）；主按钮改为渐变药丸。
- `CardPanel` 支持两行文本（WordBreak），`OnTextChanged` 触发重绘（修复自绘控件 Text 变化不重绘的 bug，`PillButton` 同步修复）。
- `ProcessProbe` 修复：由"每进程一次 WMI 查询"（阻塞数十秒）改为单次全量查询；黑名单去掉 python/pythonw（IDA MCP server 误报），只按 EC 相关命令行精确匹配。
- `ProgressRing` 按用户最新要求改回 **WMO 细环仪表**（B.2：22px 环带、-90° 平头起笔、轨道 #CFEFC1 淡化、中心白色大数字+灰副标签）。
- 修复刷新堆积：Timer 2000ms + `refreshing` 防重入（原 100ms 无限派发导致快照 12s+ 才完成）。

### 验证
- `dotnet build -c Release`：0 警告 / 0 错误。
- `dotnet publish -c Release -r win-x64 --self-contained true -p:PublishAot=false`：通过（PublishAot=false / Trimming=false 保持）。
- 离屏快照 `ui_snapshot4.png` + GUI 实机（用户授权只读）：细环 82%、双行实时信息卡（健康度 65%、循环 99 次）、EC 回读选中态（保养慢充/游戏 45W）、渐变药丸按钮、`ACPIDriver ✓ | WinRing0 ✓ · I2EC 可信` 全部正常；无白底/错位/文本溢出。
- 未执行任何 EC 写入（GUI 启动时 settings.json 不存在，无自动触发），未改动 EcBackend/PowerGuard 既有安全逻辑。

## 2026-08-29 · 审计报告 v1.0 逐条处置

> 审计官报告存档：`D:\Desktop\Patch\PD\GUI\AUDIT_REPORT_2026-08-29.md`

- **P0-1（不维持电压）核实为误报**：STOPPED 分支含"读 desired/queued → 不符则重写 vol-1000"无条件维持（v3.1 修复在案）。
- **P0-2 已修复**：`PowerGuardOptions.SocLimitPercent` 可选 SOC 兜底（GUI_PLAN 4.2 [B] SOC-守护联动）；Form1 启动守护时若用户已启用充电上限（且 <100%），守护带同一 SOC 阈值，两步触发 gate 之外双保险；恢复需 RSOC < 上限-1。
- **P0-3 保持现状**：16600 为最高充电电压安全写（v3.2 修复链依据，审计亦认可）。
- **P1 limit 恒等表达式已修复**：`powerGuard?.Report.State == Running ? 45D : 45D` → `powerGuard?.LimitWatts ?? 45D`（PowerGuard 暴露 LimitWatts）。
- **P1 功率上限滑条已实现**（审计问题④）：新增 15-65W 滑条（与充电上限滑条左右并排），松手即时生效；守护运行时 `PowerGuard.SetLimitWatts` 动态调整无需重启；`PowerGuardOptions.LimitWatts` 改可变；按钮文本动态显示当前值；设置持久化 `PowerGuardLimit`。
- **P1 电池温度保护已实现**：>50°C 主动停充、<45°C 恢复（滞回），消息区分原因（温度/电量/功率）。
- **P1 BAT_ALERT 假告警已修复**：0x0494 偶尔镜像 RSOC；连续 3 次非零才判定告警（Form1 计数器）。
- **P1 进度环细环**：已由用户裁决改回 B.2 规格（22px 细环，非饼图）——审计基于旧快照。
- **P1 SafeWriteByte 1s sleep 保持现状**：写路径低频+后台线程（不阻塞 UI）；sleep 即 D10 五步闭环 WAIT 步；异步化需重写整条同步写链，列入 M5 优化候选。
- **P1 SetChargeLimit 20-100**：注释记录来源（EC 支持 1-100，GUI 滑条限制 20-100 为产品决策）。
- **建议：区分"已达上限停充"**：statusCard 在 Gate=True 且电流=0 时显示"已达上限停充（Windows：已接通电源）"。
- 其余建议（±1% 容差说明、性能模式小字）列为 M5 打磨项（200% DPI 下标签空间受限）。
- 验证：`dotnet build` 0 警告 / 0 错误；快照 `ui_snapshot5.png` + GUI 实机（72%/24.5W 充电中、双滑条、卡片、选中态、通道状态全部正常）；未触发 EC 写。

## 2026-08-29 · WMO 实心饼图与信息卡收尾（HANDOVER 轮）

- `ProgressRing` 从 22px 细环改为 WMO 风格实心饼盘：整圆轨道用轨道色 `FillEllipse` 填充，前景用 `FillPie` 实心扇形（起始角 -90°，swipe = 百分比 × 3.6°）；保留三分段颜色（近上限琥珀 / 达上限红 / 其余绿）与中心 `#FDFDFD` 白字；`SetValues(byte?, double?, double, bool)` 接口未变。
- 修复 `PillButton.OnMouseLeave` 误触发：删除其中 `if (Enabled) Clicked?.Invoke(...)`，`MouseLeave` 现在只清空 `isHovered`/`isPressed` 并 `Invalidate()`；`Clicked` 仅在 `OnMouseUp` 触发。
- 新增 `Controls\CardPanel.cs`：GDI+ 自绘圆角信息卡（背景 `AppTheme.Card`、1px 边框 `AppTheme.Border`、圆角按 DPI 换算、14px 内边距文本），未引入任何第三方依赖。
- `Form1` 的 `usedCard` / `availableCard` 由普通 `Label` 换为 `CardPanel`，坐标与尺寸不变，仍为 604×52 两行布局。
- `tools\Snapshot` 扩展为 700×640 画布并按 `Form1` 布局同时离屏渲染：实心饼图（72% / 38.4 W / 45W 上限，绿色态）、两张信息卡、SlimSlider（80%）、PillButton；输出 `ui_snapshot.png` 已人工核对：实心饼盘、卡片圆角边框、橙色药丸按钮全部正常，无白底、无错位、文本无溢出。
- `dotnet build -c Release` 通过：0 警告 / 0 错误；`dotnet publish -c Release -r win-x64 --self-contained true -p:PublishAot=false -o ..\publish` 通过（保持 `PublishAot=false` / `Trimming=false`）。
- 未启动 GUI，未执行任何 EC 写入，未改动 `EcBackend` / `PowerGuard` / EC 协议，项目未新增第三方依赖。

## 2026-08-29 · 以「AI万能字典」权威资料复核核心逻辑

> 权威依据（`AI万能字典.md` 引用）：`charge_power_guard_win2.py`（守护 v3.3）、`apply_charge_targets.py`、`wujie14x_battery_tool.py`、`verify_gui_foundation.py`、`ec-mode-switch.md`、`ec-register-map.md`。

复核发现并修复 5 处：

- **B1 SOC 兜底滞回 1%→5%**：`PowerGuard` 恢复阈值对齐守护 v3.3（`rsoc < soc_limit - 5`，权威 `charge_power_guard_win2.py` L214）。
- **B2 两步触发写 0x07B9 保留 bit7**：对齐 `apply_charge_targets.py` L135 的 `(cur & 0x80) | target` RMW（bit7=停充指示位），原直接写目标值会清掉 bit7。
- **B3 PL override 启用序列**：新增 `EcBackend.EnablePlGate()`（先 0x0741.bit0=1 → 0x0727|=0x40，对齐 GUI_PLAN 4.2 与 `wujie14x_battery_tool.py`）；`AdvancedSettingsForm` 加"启用门控"按钮。
- **B4 I2EC 自校验 SPCTRL1 采样 3 次**：对齐 `verify_gui_foundation.py`（固件模式位可能瞬态），任一样本低 2 位=11 即可写。
- **B5 PL4 双倍标志**：0x0727.bit7=1 时 PL4 写入 ÷2（对齐 `ec-mode-switch.md` L427-446）。

以实测为准、不改的文档冲突（记录备查）：
- 0x0434 电流符号：`ec-register-map.md` 注"正值=放电" vs `HANDOVER`+守护实测"正充负放"（GUI 实测充电中 I>0 → 正充负放，C# 正确）。
- 电池温度换算 273.15 vs 权威 `(raw-2732)/10`：0.05°C 差异，可忽略。
- 0x049F 命名："BIOS_INFO_3"（ec-register-map）vs "适配器等级 bits3:6"（HANDOVER/TRAPS）：显示功能，待进一步位级核实。

验证：`dotnet build` 0 警告 / 0 错误；`backend-verify` 只读实测 `I2EC SELF-VALIDATION PASS`（RSOC=63%、充电 2857mA/41.7W、上限 89% gate ON），未触发 EC 写。

## 2026-08-30 · 权威资料复核后的安全与 UI 收尾

依据：`PD/GUI/Chat/2026-08-29.md`、`AI万能字典.md`、`GUI_DEVELOPMENT_HANDOVER.md`、
`GUI_PLAN.md`、`GUI_PLAN_TRAPS.md`、`FUTURE_RESEARCH.md`，以及字典指定的
`verify_gui_foundation.py`、`charge_power_guard_win2.py`、`apply_charge_targets.py`、
`force_charge_stop.py`、`ec-register-map.md` 和 `wise_assets/menu_analysis*.py`。

- 重新核对 D13 最终裁决：充电上限使用 `0x07B9 → 0x07C3=0x04` 两步触发并验证 gate；功率守护使用 45W / 2W / 250ms 电压杠杆。旧文档中的废弃路线仅作历史记录，不再作为代码依据。
- `EcBackend`：I2EC 自校验必须有独立 ACPIDriver 对拍；保存三次 SPCTRL1 样本；高地址读写在未验证时均锁定；增加状态/禁区策略检查；`safety-check` 不再通过真实写入测试安全策略。
- `EcBackend`：加入紧凑的 I2EC 守护采样和电压杠杆事务；保留 `0x07B9` bit7；两步上限设置最终同时验证 target、trigger、gate；FlexiCharge 只有有效位和合法范围同时满足才可识别。
- `PowerGuard`：守护循环不再调用完整 UI 快照；STOPPED 态持续 hold，v3.2 残留电压使用 16600mV，v3.3 恢复只看当前系统功耗并保留 SOC/温度保护；拔电期间不写电压，重新接电后重新捕获正常电压基线；控制事务取消时不截断 READ/WRITE/VERIFY 链。
- 并发保护：除 Python/EC 工具外，名称兜底识别 `GCUService`、`GCUBridge`、`OSDTpDetect`；发现并发控制器时 GUI、诊断和 backend-verify 均锁定或停止 EC 访问。
- UI：按 `wise_assets` 像素分析结果统一暗蓝灰底、`#CFEFC1` 轨道、`#46AF0D` 绿弧、`#F8A005/#E69704/#DC8300` 渐变药丸、`#5F93FF` 滑条；卡片和分组线使用统一圆角/边框；自绘标题栏关闭按钮遵循“最小化到托盘”，真正退出仍走托盘菜单。
- `PillButton` 修复鼠标离开误触发点击，并增加捕获/键盘触发边界；`SlimSlider` 只在松手或键盘提交时触发写入；离屏 Snapshot 扩展为完整 700×980 主界面。

验证结果（当前现场）：

- 串行 `dotnet build -c Release --no-restore`：0 警告 / 0 错误。
- 串行 Snapshot 构建和离屏渲染：通过；截图检查标题栏、细环、卡片、分段按钮、滑条、主药丸和底部状态栏无白底/明显裁切。
- `safety-check`：策略表通过且不执行 EC 写入；当前若检测到厂商控制中心会在打开 EC 句柄前报告 BLOCKED。
- 只读现场检查曾确认 WinRing0 服务 Running、I2EC 对拍通过；当前仍有 `GCUService/GCUBridge/OSDTpDetect`，因此未继续执行任何硬件读写。
- 未启动主 GUI，未执行真实 EC 写入，未改动 PLECS 或其它并行任务文件。

## 2026-08-30 · 安全策略与守护生命周期复核

本轮继续以 `AI万能字典.md`、`GUI_PLAN_TRAPS.md`、`GUI_PLAN.md` D10/D13 及其引用脚本为准，
只做源码、离屏和只读验证：

- `EcBackend` 的通用写入口现在拒绝 `0x07CC`、电压杠杆寄存器裸写，以及对 `0x07A6`、
  `0x0767`、`0x0741`、`0x0727` 的非 RMW 覆盖；TCC、性能模式和 PL 值也做编码/范围校验。
  专用的两步充电上限、电压杠杆和 RMW 流程保持原有协议不变。
- `PowerGuard` 在正常电压救援回读失败时会使缓存基线失效，下一轮继续重试，不会误回到
  未保护的 `CHARGING` 状态；停止清理最多做三次有限恢复尝试。
- 停止守护前增加只读原生 gate 判定：若 `0x0742.bit2` 置位且目标值合法，便保留 EC
  自主停充而不写回 16600mV；无法确认 gate 时也不盲写，并显示待救援状态。
- 停止守护后的 UI 提示改为读取实际恢复结果，恢复失败时显示告警而不是报告成功；守护线程
  意外结束时清除持久化的运行标志并刷新按钮状态。
- 记录适配器事件后的待恢复标志：冷却期结束且电源稳定后，已启用的充电上限自动重新走
  `0x07B9 → 0x07C3=0x04 → gate` 闭环；首次运行仍保持只读，未自动触发。
- `safety-check` 增加上述禁区和编码回归项；当前检测到 `GCUBridge`/`GCUService` 时，
  仍在打开 EC 句柄前停止，未执行任何真实 EC 写入。
- Snapshot 补齐 Form1 的策略/模式/双滑条标签，并修正主药丸按钮的页面底色，避免自绘
  控件清屏时出现矩形橙色背景。

验证：主项目 Release 构建 0 警告/0 错误；Snapshot 离屏构建与渲染通过；只读
`safety-check` 策略项全部 PASS，并报告并发控制器后停止；未启动主 GUI、未执行真实 EC 写入。
