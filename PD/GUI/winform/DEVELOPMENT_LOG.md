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

## 2026-08-30 · 用户反馈四连修复（错位/胶囊按钮/驱动自装/Debug 日志/EC 接管）

> 输入：用户实机截图反馈 4 条 + IDA MCP 反编译 WMO 按钮/菜单绘制函数。

### 1. 界面错位（根因 = 双重 DPI 缩放）
- 根因定位：窗体用 `AutoScaleMode.Font`（先按字体行高缩放坐标），代码里控件又用
  绝对像素坐标在 96DPI 基准摆放；200% 屏幕上控件被缩放两次且起点漂移 → 全局错位。
  截图佐证：标签文字叠印到彼此（"充电守护"压在"策略"上）。
- 修复：`AutoScaleMode.Dpi` + `uiScale = DeviceDpi/96F` 统一换算：
  - 所有 `SetBounds` 改走 `Place()/S()`（96DPI 基准 → 实际 DPI 只乘一次）；
  - 字体改 `PixelFont()`（`GraphicsUnit.Pixel`，Wise 像素分析口径）；
  - 窗口 700×980 也按 uiScale 缩放；manifest 加 `PerMonitorV2`。

### 2. 按钮"正正方方"（IDA 证据级）
- 反编译 `sub_C8CDB0`（主按钮绘制）：`sub_81F020` 矩形填充 `0x05A0F8=#F8A005` +
  `sub_81F110` 外扩 1px 矩形描边 `0x0497E6=#E69704` —— 全程无圆角弧调用，
  **Wise 本尊按钮就是直角矩形**；颜色由 `sub_819600`（Delphi TColor BGR→RGB）确认。
- 新增 `Controls/FoxButton.cs`：矩形填充+外扩1px描边、悬停 `#E6F0FD` 低透明覆盖、
  `CheckedFill/CheckedBorder` 可注入（接管态变红）；替换全部 `PillButton` 引用
  （PillButton 文件暂留，下一步删除）。
- 机器验证：`tools/Snapshot/verify_rect.py` 像素采样 7/7 PASS——四个角落
  (53,871)/(648,871)/(53,910)/(648,910) 均为纯 `#F8A005`，胶囊形状被数学排除。

### 3. 自带 WinRing0 + UAC（用户反馈 #2）
- `app.manifest`：`requireAdministrator` → 双击即弹 UAC（实测已生效：非管理员
  shell 直接启动被系统拒绝并要求提权）。
- `DriverBroker.cs`：嵌入资源自动探测 → 释放到
  `%LOCALAPPDATA%\Wujie14XBatteryHelper\drivers\WinRing0x64.sys` →
  `sc stop/delete/create/start WinRing0_1_2_0`（binPath 引号包裹）→ `sc query`
  确认 RUNNING。解决 TRAPS 记录的"重启后服务丢失 + 旧 binPath 路径漂移"问题。
- `EnsureWinRing0DriverAsync()`：Initialize 失败时自动走释放→装服务→重试链。

### 4. --debug 日志（用户反馈 #3）
- `DebugLog`：`AllocConsole()` 弹控制台 + 双写
  `%LOCALAPPDATA%\Wujie14XBatteryHelper\debug.log`；非 --debug 时零开销 no-op。
- 埋点：初始化/I2EC 自校验结果/驱动安装 `sc` 输出/守护状态机转换（消息变化才记）/写失败。

### 5. EC 接管（用户反馈 #4）
- 检测到占用进程时不再死锁界面：主按钮变红「结束 N 个占用进程并接管 EC」，
  点击弹确认框（列出进程名/说明后果），同意后 `ProcessProbe.StopConflictingControllers`：
  - 服务（GCUService）：`sc stop`（不改启动类型，重启后系统自恢复）；
  - 进程（GCUBridge/OSDTpDetect/Python 守护）：先 `CloseMainWindow()`，3s 不退才 `Kill(entireProcessTree)`；
  - 严格白名单（`TakeoverWhitelist`），非白名单跳过并记日志；任一失败即中止不硬闯。
- 接管成功 → 自动重跑 `InitializeBackendAsync()` 全链（含 I2EC 自校验）。

### 验证
- `dotnet build -c Release`：0 警告 / 0 错误（Snapshot 同）。
- `dotnet publish`（非 AOT 自包含）：通过，`publish\winform.exe` 已更新；
  反射确认嵌入资源 `winform.Drivers.WinRing0x64.sys` 存在。
- `verify_rect.py`：7/7 PASS（矩形按钮 + 背景无溢出 + 未选中态卡片色正确）。
- `--debug` 控制台与文件日志代码路径已接通（真实 EC 链路待用户以管理员运行验证）。
- 未执行任何 EC 写入；未改动 EcBackend/PowerGuard 安全协议。

## 2026-08-30 · 窗口撑爆全屏 + 标题栏按钮被盖（用户实测反馈第二轮）

> 用户截图：200% DPI 实机上窗口占满全屏、右上角关闭/最小化按钮找不到。

### 根因 1：窗口撑爆 = 缩放链仍有两处叠加 + 设计稿本身超高
- `AutoScaleMode.Dpi` 会让 WinForms 框架在句柄创建时**自动**按 DPI 再缩放一次全部
  控件与窗体尺寸；加上代码内 `uiScale` 预缩放，200% 屏 = 坐标被乘 4 倍。
- 即便没有叠加，旧设计稿 980 逻辑高 × 2 = 1960 物理像素，也超出 2.5K/200% 屏的
  工作区（约 1600px），Windows 会把超屏窗口钳到全屏 → 用户看到"铺满桌面"。
- **修复**：
  1. `AutoScaleMode.None`——缩放来源唯一化（只有 uiScale），框架不再插手；
  2. 设计稿紧凑化 700×980 → **700×760**（对照 Wise 本尊实际仅 ~590×460）：
     圆环 240→180 并去掉页首小标题、三张信息卡 76→48 高改单行文本、
     分段按钮 40→36、滑条区/主按钮/状态栏整体上收（内容总高 752 ≤ 760）；
  3. 工作区钳制：`uiScale = min(DPI比, 工作区适配比)`，任何屏幕都不会超界。

### 根因 2：关闭/最小化按钮"消失" = WinForms z-order 规则
- 平级 Add 时 z-order 是**先加者在最上层**：`titleBar`（700×64 不透明底板）
  排在 `headline/titleBarMinimize/titleBarClose` 之前 → 底板把按钮全部盖住。
  Snapshot 离屏渲染按"逐个控件平铺"画，掩盖了这个只在真实 Form 出现的问题。
- **修复**：标题栏 6 个子元素（⚡/标题/副标题/高级设置/最小化/关闭）改挂到
  `titleBar.Controls` 下（`PlaceIn` 相对坐标）+ `titleBar.SendToBack()`。
  子控件 z-order 封闭在 titleBar 内部，不再依赖 Add 顺序，也不会遮内容区。

### 机器验证（verify_compact.py，15/15 PASS）
- 标题栏底色/标题文字/最小化"‑"字形/关闭"×"字形/高级设置按钮均可见；
- 矩形主按钮四角采样仍全橙（回归不破）；
- 圆环轨道色、信息卡卡片色、状态栏底色与页面背景全部按新坐标命中；
- 画布 700×760、状态栏底边 752 + 8px 余量完整可见。

### 状态
- `dotnet build -c Release` 0 警告/0 错误；Snapshot 同步重写为紧凑布局；
- `dotnet publish` 已更新 `publish\winform.exe`；
- 未执行任何 EC 写入。待用户实机复核：窗口完整可见、标题栏按钮可点、
  `--debug` 日志中 `uiScale=...` 一行可确认实际缩放系数。

## 2026-08-30 · 用户实测反馈第三轮（4 项）

### 1. `--debug` 无任何输出（用户实测）
- 根因：本项目是 `/target:winexe`（WinExe），.NET 运行时在进程启动时就把
  `Console.Out` 绑定成 `TextWriter.Null`。`AllocConsole()` 只是分配了新控制台
  设备，旧绑定不变 → 所有 WriteLine 写进黑洞。
- 修复（DebugLog v2）：`AllocConsole()` 成功后用 `CreateFileW("CONOUT$")` 重建
  文件句柄 → `StreamWriter(AutoFlush)` → `Console.SetOut/SetError` 重绑；
  **文件日志无条件常开**（`%LOCALAPPDATA%\Wujie14XBatteryHelper\debug.log`），
  即使控制台分配失败也有完整记录，每次会话写分隔头。

### 2. 接管会杀掉机械革命控制中心（用户纠正）
- 用户依据字典实测：`charge_power_guard_40w.py` 与控制中心**共存**即可实现
  40W 上限 + 75% 充电上限，无需结束对方。
- 修复：检测到占用进程**不再锁定 EC/不再刷新暂停**——显示进程名摘要
  （`DescribeConflicts()`：名称去重最多 3 个）+ 黄色警告后**继续初始化链**，
  I2EC 自校验是权威裁决（对拍通过=共存可用；读数被污染会在此现形并锁定）。
  自校验通过后接管按钮自动复位为守护开关；"结束进程"动作仅保留在状态异常
  时由用户显式点击。

### 3. 界面粗阔（对比 Wise 截图）
- Wise 在任何系统缩放下都是固定 ~693×840 **物理像素**小窗（DPI 虚拟化拉
  伸位图，观感不变粗）。本工具此前按 DPI 比例放大几何 → 200% 屏观感粗一倍。
- 修复：`uiScale = 1.0` 固定——700×760 逻辑像素 = 700×760 物理像素，
  与 Wise 同款"小而精"观感；`S()/Place()` 退化为直通，坐标体系零改动。

### 4. 高级设置对话框错位（用户补充截图：文字互相叠印）
- 同主窗首个 bug 的翻版：对话框用默认 Font 缩放模式 + pt 字体。
- 修复：`AutoScaleMode.None` + 全部字体 `GraphicsUnit.Pixel`（MakeLabel/
  MakeButton 改像素口径），620×360 固定布局。

### 验证
- `dotnet build -c Release`（备用目录 bin\verify）：0 警告/0 错误；
- Snapshot 紧凑布局 15/15 PASS（回归不破）；
- 主 bin 与 publish 因旧实例（PID 190376，管理员）占用 exe 锁未完成复制，
  待进程退出后 `dotnet build` + `dotnet publish` 即出正式包。
- 未执行任何 EC 写入。

## 2026-08-30 · 尺寸定稿：PIL 实测 Wise 原版 → 占比对齐布局

> 方法论突破：AI 无看图 MCP，但用户提供 Menu.PNG 原版截图 + PIL 逐像素测量
> = 比肉眼更精确的几何规格。全部测量脚本存档于 tools/Snapshot/measure_wise*.py。

### Wise 原版实测（Menu.PNG 左主窗 660×914）
| 元素 | 实测 | 占比 |
|---|---|---|
| 标题栏 | 60px | 6.6% 窗高 |
| 圆环组合（中心饼+环）外径 | ≈524px | **79% 窗宽，水平居中** |
| 中心饼 | ≈466px | 70.6% 窗宽 |
| 信息条高 | 60px | 6.6% 窗高 |
| 底部主按钮 | 400×78px | 宽 61% / 高 8.5% / 下边距 15.6% |

### 我们旧布局的差距（对照上表）
圆环只占窗宽 34%（Wise 79%）→"界面粗阔"的真实原因不是几何太大，而是
**环太小+行太多**——信息密度挤压出"表格感"，Wise 的设计重心是大环+大按钮。

### 新布局（700×916，96DPI 基准）
- 圆环 554×554 @ (73,70)：占窗宽 79%，水平居中，中心白字 82%/0.0W；
- 信息卡两行 500px 宽（左缘 100px 对齐），高 52/30；
- 主按钮 424×52 @ 底部居中（占窗宽 61%，Wise 同款宽按钮重心）；
- 策略/模式分段按钮 158×34 三列居中；双滑条 245px 双列；
- 状态栏 604×20 底部；冗余 hint 行隐藏（并入卡片文案）。

### 缩放体系终稿
`uiScale = min(用户覆盖, min(DPI比, 1.5), 工作区适配比)`；200% 屏 →
1050×1374 物理窗（< 2.5K 屏工作区），圆环物理 ≈830px 直径、按钮物理 ≈636px 宽，
接近 Wise 原版实物的视觉重量。settings.json `"UiScale": 1.25~2.0` 可手动覆盖。

### 机器验证（verify_wise_align.py 16/16 PASS）
圆环 78% 居中 / 按钮 59% 居中+矩形四角纯橙 / 中心白字 / 卡片色 / 状态栏 /
标题栏三元素 / 分段按钮选中态——全部与 Wise 规格对齐。

### 发布
`publish\winform.exe` 已更新（0 警告/0 错误）。未执行任何 EC 写入。

## 2026-08-31 · v3.2 主页面重构：LayoutGrid 行网格系统（用户裁决"翻倒重做 x/y"）

> 用户反馈：上一轮"越改越差"（滑条越界出屏/标签重叠），要求推翻手工 x/y 坐标
> 重构主页面；高级设置已好但字体偏小；先 commit 再改。

### 事故记录（透明存档）
1. 补丁脚本 bug（在打开文件的 with 块抛异常前 truncate）把 Form1.cs 写成 0 字节；
2. 用户按字典执行 `git_commit.py --help` 验证脚本用法，被脚本当作 message 把
   空文件提交（95816e3）——**git_commit.py 无参数校验是工具缺陷**，--help/--push
   裸调用不应走 add -A + commit；
3. 恢复：`git checkout 00625a6 -- PD/GUI/winform/Form1.cs`（66KB 完整取回）；
4. 防再犯：补丁脚本改为「大小前置校验 + 标记定位失败即退出 + 临时文件原子替换」。

### LayoutGrid.cs = 唯一布局真值表（新架构）
- 行网格：环 → 主信息卡 → 次信息卡 → [策略行] → [模式行] → [滑条组] → 主按钮 → 状态栏；
  每行 y = 上一行 y + 行高 + 行距，自上而下推导，**消灭手工散点坐标**；
- 分区标题与按钮同行（左 88px 标题 + 右三按钮），省两条标题行；
- **Validate() 守恒断言**（12 条：无重叠/无越界/居中/贴底），Form1 启动时与
  Snapshot 运行时都执行，断言失败立即报错——本轮就实抓并修正了
  RightSliderX 366+288=654>652 的越界（改为对称双列 48/364）；
- 快照项目以 `<Compile Include>` 源码级共享 LayoutGrid（单一定义，不会两边漂移）。

### 主页面规格（700×966，96DPI 基准）
- 环 540px（77% 窗宽）居中 @y70；信息卡 500×52 / 500×30；
- 策略/模式行 40px（158×40 三按钮 + 17px 间距，均分无重叠）；
- 双滑条列 288px 对称（48/364），标签在上滑条在下；
- 主按钮 424×54（61% 窗宽）居中 @y880；状态栏 604×22 贴底 @y940，底边留 4px。

### 机器验证（verify_grid.py 21/21 PASS + LayoutGrid.Validate EXIT=0）
圆环居中/直径/占比、圆心白字、双卡覆盖、分段按钮 x 坐标无重叠、选中态、
双滑条存在且不压标签、按钮矩形四角、状态栏贴底有间隔、标题栏元素——全绿。

### 高级设置字体增大（用户反馈"字体偏小"）
正文 10→12px、小注 9→10.5、按钮 9.5→11、标题 14→16；按钮加宽
（140→150/120→124）；对话框 620×360 → 620×420；坐标整体重排防溢出。

### 发布
`publish\winform.exe` 已更新（0 警告/0 错误）。未执行任何 EC 写入。

## 2026-08-31 · v5 终版：IDA 解析 Wise DFM 拿到权威布局（用户提议"别猜了，用 py_val 确认"）

> 用户判断正确：截图量测两轮都有偏差。DFM（Delphi 窗体资源）是唯一权威——
> 它就是 Wise 编译进 exe 的窗体定义本身。

### DFM 挖掘过程（tools/Snapshot/parse_dfm.py 存档）
1. 全文件扫 `TPF0` 魔数 → 11 个窗体 DFM；主窗 = **TFrmMOMain @ 文件偏移 0xaea678**；
2. 二进制 DFM 解析器要点（与教科书格式的差异全部实测校准）：
   - 对象头**无 flags 字节**（TPF0 后直接 cls_len）；
   - vaInt8/16/32 = 固定 1/2/4 字节有符号（0xFF = -1）；
   - vaString/UTF8 长度 = **1 字节**；vaBinary = int32 长度 + 数据、**无终止符**；
   - vaCollection（FoxUI 版）：每个 item 以 **0x01 前缀**，item 属性表以 00 结束；
   - 子对象列表以 00 结束（父层必须消费这个 00，否则整体错位 1 字节满盘崩）。
3. 调试方法：最小逐步模拟器 + 属性名 trace，错位 1 字节即可从乱码属性名定位。

### Wise 主窗权威规格（DFM 原坐标，836×1064 @ 216DPI 设计稿）
| 控件 | L | T | W | H | 备注 |
|---|---|---|---|---|---|
| FoxProgressEx1(环) | 246 | 169 | **288** | 288 | **34% 窗宽**，中心 x=390（46.6%，非严格居中）|
| WisePanel1(已用内存) | 165 | 540 | 450 | 70 | |
| WisePanel2(可用内存) | 165 | 648 | 450 | 70 | |
| optinfo | 165 | 732 | 540 | 45 | |
| **BtnOpt(主按钮)** | 165 | 797 | **369** | **88** | Font.Height=-30（30px@216）|
| btn1(下拉) | 536 | 797 | 79 | 88 | 紧贴 BtnOpt 右侧 |
| 窗体 | | | 836 | 1064 | TextHeight=30 |

### 换算公式（本轮最重要的产出）
**物理像素 = DFM 坐标 × (DeviceDpi / 216)**

| 用户屏 | 系数 | Wise 窗口物理 | 环物理 |
|---|---|---|---|
| 150% | 0.667 | 557×709 | 192 |
| **200%（用户）** | **0.889** | **743×945** | **256** |

此前 3 轮失败的根因全在此：把截图/聊天压缩图当物理真值（693×840 是被压缩的），
或按 96DPI 基准猜比例（77% 大环）——而 Wise 实际是 216DPI 设计稿、环只占 34%。

### v5 实现（LayoutGrid.cs 全量重写）
- 画布 836×1120（Wise 1064 + 我们的控制区 56px）；
- 环/信息面板/主按钮**逐字节采用 DFM 坐标**（含"环不居中"这一 Wise 原始特征）；
- 控制区（策略/模式/滑条）插在 optinfo(732) 与 BtnOpt(797→988) 之间，左对齐 165；
- 字号体系：DFM TextHeight=30 → 正文 20px 物理、分段 17、主按钮 22、次级 15（全部
  经 uiScale 折算）；标题栏 48px 自绘（Wise 用系统边框）；
- uiScale = DeviceDpi/216（可 settings.json 覆盖）；Validate() 断言 11 条全过。

### 机器验证（verify_v5.py 20/20 PASS）
环 DFM 坐标/直径/34% 占比、圆心白字、双面板 82%/84% 覆盖、分段按钮 16px 间距无重叠、
双滑条、按钮 369×88 矩形、状态栏贴底、标题栏 4 元素——全部按 DFM 权威值命中。

### 发布
`publish\winform.exe` 已更新（0 警告/0 错误）。未执行任何 EC 写入。

## 2026-08-31 · v6：底部裁切 bug + 字号双重除法修复 + 高级设置 DFM 对齐

> 用户实测三连：①底部错位（按钮被裁）②顶部字体太小 ③高级设置过小。指示"有问题继续查 IDA"。

### 问题 1 根因：窗口高度硬编码漂移
`ConfigureWindow` 高度硬编码 `1064`（Wise 原高），LayoutGrid 画布已是 `1120`
（含我们的控制区 56px）→ 窗口矮 56 逻辑像素 → 主按钮底部正好被裁。
**修复**：画布尺寸改从 `LayoutGrid.CanvasWidth/Height` 单一来源读取（杜绝再漂移）。

### 问题 2 根因：字号双重除法（自摆乌龙）
`PixelFont` 内部已 `sizePx * uiScale`，但我传入前又 `20F / uiScale` ——
两次相抵，200% 屏字号回到 96DPI 尺寸（物理上小一半）。
**修复**：直接传 DFM 像素值（PixelFont 语义="DFM px"）：标题 26、面板正文 22、
分段 18、主按钮 **30（= BtnOpt DFM Font.Height=-30 原值）**、次级 16、小注 15。

### 问题 3：高级设置对齐 TfrmSettings DFM（parse_settings_dfm.py）
IDA 解析 `TfrmSettings` @0xB08078：**914×1109 @ 216DPI**；CheckBox 高 45、
按钮 225×56、ComboBox 52、TrackBar 449×49 —— 全部 30px 级字号。
**重写**：940×760@216 口径（三块功能紧凑化），标题 30、正文/按钮 22、小注 17，
按钮 210-210×62（DFM 225×56 比例），Slider 高 56。观感与 Wise 设置页同量级。

### 机器验证（verify_v6.py 14/14 PASS）
按钮四角完整+下方有背景（裁切修复）、按钮白像素 395（大字号生效，阈值 150）、
环 282/288 DFM 坐标、圆心白字、双面板 79/80%、分段/滑条/状态栏/标题大字（305 白像素）。

### 发布
`publish\winform.exe` 已更新。未执行任何 EC 写入。

## 2026-08-31 · v7：IDA 实测字号体系 + 行距拉开 + footer（用户四连反馈）

> 用户：顶部字还小/区域折叠重叠/缺 footer/高级设置末行被裁。"加大力度一把过"。

### IDA 字号体系实测（主窗 DFM 全量 Font.Height 分布）
{-30: 主按钮×1, -25: 面板文字×6, -13: 次级×1, -12: 次级×1, -11: 小字×2, -9: 小字×3}
→ 据此定 LayoutGrid.FontPx：Title=26 / Body=25 / Segment=20 / Label=20 /
  Sub=15 / Small=16 / Action=30（全部直传 PixelFont，禁止再除 uiScale）。

### 三处修复
1. **字号**：上一轮 `/uiScale` 预除 + PixelFont 内 `*uiScale` 相互抵消 → 全部
   改为直接传 FontPx 常量（编译期确定，无换算链）。
2. **重叠**：画布 1120 → **1260**；控制区行距 66→70（行间距 =70-58=12 满足断言）；
   按钮前间隙 58；Snapshot 网格断言两次抓到重叠（EXIT=2），数学复算后定稿。
3. **footer**：状态栏不再贴底——StatusTop = H-34-40，底部留 40px 呼吸区。

### 高级设置
画布 760→**880**；末行 lowerInfo 高 34→60 且距底 60px 空白（用户实测被裁）。

### 机器验证（verify_v7.py 17/17 PASS @836×1260）
环 282/288@34%、DFM 中心 390、圆心白字、双面板 76/75%、分段无重叠、双滑条、
按钮四角+间隔带+30px 大字（395 白像素）、状态栏、footer 空白、标题大字（560 白像素）。

### Snapshot 工程修正
LayoutGrid 引用改为 winform.dll（此前 Compile Include 与 dll 双份定义产生
CS0436 类型冲突警告 75 条——单一来源原则）。

### 发布
`publish\winform.exe` 已更新。未执行任何 EC 写入。

## 2026-08-31 · v7.3：顶部字号再上调 + 面板全宽（用户截图反馈残留两处）

### 用户截图诊断
①高级设置按钮和标题字仍小（26px 在 200% 屏=23 物理px，观感不足）；
②面板文字截断："循环：10..." —— 文案 686px 超出面板 450px 宽。

### 修复（LayoutGrid.FontPx 全面上调 1.4 倍 + 面板全宽）
- Title 26→**34**、Sub 15→**20**、Body 25→**28**、Segment 20→**22**、
  Label 20→**22**、Small 16→**18**（Action 保持 30 = DFM 原值）；
- 标题栏高 56→**64** 配 34px 标题；高级设置按钮 160×36→**210×48**；
  最小化/关闭热区 88→**100**、字形 26→**34**；
- **信息面板 450→604 全宽**（= 内容区宽，"循环：100 次"不再截断）。

### 机器验证（verify_v73.py 8/8 PASS）
标题栏高度 64、标题白像素 1288（v7 560 → 翻倍）、高级设置按钮区 1184 非底色像素、
面板右缘 769 内卡片色、全宽完整 79%、按钮四角、关闭/最小化大字形。

### 发布
`publish\winform.exe` 已更新。未执行任何 EC 写入。
