# 无界14X 电池助手 — GUI 开发交接文档
# =============================================
# 生成: 2026-08-27 深夜 | 最后更新: 2026-08-28 深夜(全部验证闭环+技术栈定稿)
# 用途: 新对话 Agent 立即接手 GUI 开发
# 前置: 先读完本文件, 再按需读 GUI_PLAN.md 和 GUI_PLAN_TRAPS.md
# 状态: ★★★ 所有底层验证 100% 闭环, 无任何 ❓ 遗留, 可直接开工 M1 ★★★

---

## ⚡ 启动 PROMPT（复制给新对话的 AI）

```text
你是"无界14X 电池助手"GUI 开发的接手 agent。

【第一步：按序读完这三个文件再动手】
1. D:\Desktop\Patch\PD\GUI_DEVELOPMENT_HANDOVER.md  ← 本文件，恢复全部上下文
2. D:\Desktop\Patch\PD\GUI_PLAN.md                  ← 蓝图(色卡在附录B.2, 判决D1-D13)
3. D:\Desktop\Patch\PD\GUI_PLAN_TRAPS.md            ← 踩坑清单(含最终版方法论)
4. D:\Desktop\Patch\PD\FUTURE_RESEARCH.md           ← 长线研究方向(F1-F10)

【机器】机械革命无界14X (MECHREVO WUJIE14XA), AMD 8845HS, ODM=Uniwill
BIOS: N.1.06MRO09 (SMBIOS 实测) | EC: IT5571 21.200 族
【任务】用 C# WinForms (.NET 9 + NativeAOT) 构建美观轻量的 Windows 桌面小工具
【当前状态】★★ 所有底层已验证闭环, M1 尚未开工, 从零写代码 ★★

【为什么是 C# WinForms 而非 Python(方法论核心)】
用户要求: 小、快、稳定, 如 Wise Memory Optimizer 般轻巧。
通过对 Wise 本尊的 IDA 逆向确认: 其使用 Delphi 11 Alexandria + VCL + FoxUI 私有皮肤框架,
渲染引擎为 GDI+/Direct2D 全自绘。11.6MB 单体 EXE, 秒开, ~30MB 内存。
→ C# WinForms 的 GDI+ 渲染层与 FoxUI 同源(同为 Windows 原生绘图 API)。
→ NativeAOT 打包 ~12MB 单文件, 启动 <1s, 内存 30-50MB。
→ EC 交互用 P/Invoke 直接调 WinRing0 驱动, 无需中间层。
→ 所有 Python 已验证的 EC 逻辑直接翻译为 C#, 知识零丢失。

【色卡已定案·代码级(16色57处命中)+像素级(Menu.PNG)双重确认】
见 GUI_PLAN.md 附录 B.2, 核心色:
  主背景 #272C3C(10处代码命中) / 卡片边框 #303C4F(12处) /
  圆环绿弧 #46AF0D(6处) / 圆环轨道 #CFEFC1(同色相淡化) /
  中心按钮 #F8A005(2处) + 阴影 #E69704/#DC8300 / 悬停 #E6F0FD(6处) /
  主文字 #F8F8F8(5处) / 次级 #B3B4B9 / 滑条蓝 #5F93FF(3处) /
  警告红 #DF3A3A(1处) / 金色 #F0D800(2处) / 图标蓝 #72B4F0

【最终架构 — 已定稿, 直接照此实现】
  1) 充电上限(如 80%) = 两步触发:
     Step1 写 0x07B9 = 目标%  Step2 写 0x07C3 = 0x04 并保持
     → EC 自主停充, Windows 显示"已接通电源", 无需进程
     → 重启后 0x07C3 丢失: GUI 启动时检查 gate(0x0742.bit2), 若 False 自动重新触发
  2) 功率限制(45W) = 守护电压杠杆(需常驻线程):
     参数最终版: 45W 上限, 滞回 2W, 采样间隔 250ms
     超45W压电压停充, 低于43W恢复, 形成窄带脉动
     实测: 功率计 43-55W 波动, 峰值被压在 45-50W 窄带
  3) 辅助 = stationary 策略(0x07A6=0x28 已设) + 监控(RSOC/电流/电压/温度)

【绝对红线】
- >0x7FF EC 地址只能走 WinRing0+I2EC, 绝不用 ACPIDriver(返回假值)
- EC 访问全局节流 ≥250ms, 单一写队列
- 启动时 I2EC 自校验(对拍 RSOC+0x07B9), 不过则锁定高地址功能
- 检测到其他 EC 并发进程 → 警告用户(实测会污染 I2EC 读数)
- 写前读值, 写后回读验证(五步闭环, 见 TRAPS 方法论)

【已排除方案(不要再尝试)】
- 0x087F 直写(固件不消费) / 0x0802 触发(固件计数器) / ADPT 改低(电流零变化)
- 电流直写 0x0834(振荡) / UCSI SET_POWER_LEVEL(NOT_SUPPORTED) / Windows 原生 API(不存在)
- PPS 协议层(EC UCSI 是裁剪版, GET_PDOS 返回 stub)

【守护 bug 修复链(改守护代码必须知道)】
1. v3.1: STOPPED 态不维持电压 → 振荡 → 修复: 无条件维持
2. v3.2: normal_mv 读残留停充值(<16000) → 永远卡死 → 修复: <16000 用常量16600
3. v3.3: 恢复条件用触发时峰值(last_charge_w) → 永远不RESUME → 修复: 只用当前系统功耗
最终参数: 45W 上限, 滞回 2W, 间隔 250ms

【工作方式】中文交流; 每一步写文档。
【M1 第一件事】写 EcBackend.cs 双通道抽象层(P/Invoke WinRing0 + ACPIDriver ≤0x7FF)
              + 250ms 节流器 + I2EC 自校验 + 五步闭环写协议
              → 通过 verify 后再搭 WinForms 窗口骨架(圆环仪表 + 渐变按钮)
```

---

## 一、当前防线状态（最终版 · 已验证）

写本文档时机器正在运行的三层保护:

| 层 | 内容 | 当前值 |
|---|---|---|
| ① Native | EC StoredLimit 0x087F=75 (EXP 实测保持>8s) | ✅ 已应用 |
| ② 发布值 | 0x07B9=75 (只保持一致性, 不参与决策) | ✅ 已应用 |
| ③ 软件守护 | charge_power_guard_win2.py --limit-watts 45 | ✅ PID=64972 |

重启电脑后 ①会失效(易失), ③会丢失(服务消失), 届时按 §五 的流程重新部署。

---

## 二、技术路线演变史（为什么是现在这个方案）

```
时间线:
├─ 前天 v4   写 0x07B9+0x07C3 触发 → "75%闭环" → 归因后来被质疑(可能是 stationary+高电量巧合)
├─ 昨天 v5   TRAPS 警告: 0x07C3 会切断 PD → 0x07B9 本机固件 limit_enabled 永 false
│            → v1.2 改为 stationary + 电压杠杆守护 做停充
├─ 今天上午  用户质疑: "为何放弃网友逆向的原生路线?"
│            → EXP 实验: 直写 0x087F=85% 实测【接受且保持>8s 不被覆盖】
│            → 路线A(原生阈值)复活, 只差 SOC 窗口期验证
├─ 今天下午  UCSI 重审: GET_CAPABILITY 首次成功(pd=2.0, PDO_DETAILS=1)
│            GET_PDOS 用正确编码首次成功(但返回的是 sink 片段而非 source 表)
│            "APDO(PPS)"在无源状态出现 → 被用户质疑 → 确认是缓存残片+解码bug
│            → 方案3(PPS直控)从"已证伪"降级为"通道存在但请求路径未证实"
├─ 今天晚间  95% 事件: 用户离开时 v2 守护(只有功率逻辑)没拦 SOC → 充到 95%+
│            → 催生 v3 守护(--soc-limit 75 参数)
├─ 今晚      另一 AI 会话提出"两步触发论": 75% 闭环失败是因为缺 Step2 触发
│            → 同时用户澄清"掉5V"实为线缆 e-marker 问题, 与 0x07C3 无因果
│            → 两步触发论解除安全性顾虑, 重新进入候选池
└─ 现在      ★★★ 全部验证闭环: 两步触发 75%/82% 双验证成功 ★★★
```

**充电上限最终方案(已验证, 不是候选):**

| 路线 | 步骤 | 状态 |
|---|---|---|
| **A. 两步触发(主方案)** | ① 写 0x07B9 = 目标% ② 写 0x07C3=0x04 并保持 | ✅ **75%/82% 双验证, gate=True, 精确停充, Windows显示已接通** |
| B. 守护 SOC | v3 守护 `--soc-limit N` | ✅ 可行·备用(现已专职功率限制) |
| C. Native 0x087F | I2EC 直写 StoredLimit | ❌ 已证伪(固件不消费, E2成功后再无必要) |

**注意**: GUI 只需暴露一个滑条, 底层固定走路线A(两步触发)。
重启后 0x07C3 丢失 → GUI 启动时检查 gate(0x0742.bit2), 若 False 自动重新触发。

**守护 bug 修复链(新 Agent 若改守护代码必须知道):**
1. v3.1: STOPPED 态不维持电压 → 振荡 → 修复: 无条件维持
2. v3.2: normal_mv 读残留停充值(<16000) → 永远卡死 → 修复: <16000 用常量16600
3. v3.3: 恢复条件用触发时峰值(last_charge_w) → 永远不RESUME → 修复: 只用当前系统功耗
**最终参数: --limit-watts 45 --hysteresis 2 --interval 0.25**

**关键教训(用户反复纠正我两次):**
1. "75%闭环"的归因: 不是寄存器写入生效, 是 stationary 策略+高电量的巧合
2. 无源状态的 GET_PDOS 应答: 是缓存残片, 不是实时充电器能力表

---

## 三、EC 寄存器速查（GUI 会用到的全部）

### 读类（安全, 监控用）
| 地址 | 含义 | 备注 |
|---|---|---|
| 0x04AB | RSOC 电量% | u8 |
| 0x0438-39 | 电池电压 mV | LE word |
| 0x0434-35 | 电流 mA | LE word signed 正充负放 |
| 0x04A2-03 | 电池温度 0.1K | LE word, °C=(raw-2732)/10 |
| 0x043E | CPU 温度 °C | 弱验证可用 |
| 0x0402-03 | 设计容量 mAh | |
| 0x0404-05 | 满充容量 mAh | 健康度%=满充/设计 |
| 0x04A6-47 | 循环次数 | |
| 0x0494 | BAT_ALERT | ≠0=充电异常 |
| 0x049F bits3:6 | ADPT 适配器等级 | 1≈65W级小米头 |
| 0x07B9 | 上限发布值 | bits6:0=%, bit7=停充指示 |
| 0x0742 | 门控指示 | bit2=上限生效(仅显示,不写!) |
| 0x0741 | ApExistFlag | bit0=AP在线 |
| 0x0726 | AP_OEM9 | EC 自维护, 勿依赖 |
| 0x0727 | AP_OEM10 | bit6=CustomerModeLight=真Gate |
| 0x0751 | 功率模式字节 | A0办公/00游戏/10极速 |
| 0x0783-85 | PL1/2/4 override (W) | 0=跟随BIOS |
| 0x0786 | TCC 目标 | bits6:0=°C, bit7=使能, 禁止写裸0x80 |
| 0x07A6 | 充电策略 | bits5:4=档, bit3=触控板LED(必须保!) |
| 0x07CC | (已废) | 只读状态, 写入不保持, 控件已删 |
| 0x0EA0-EC0 | UCSI 邮箱 | 见附录 D6/D7/D8 |
| 0x200D | SPCTRL1 (I2EC) | 健康态=0xCB |

### 写类（控制, 需前置条件）
| 功能 | 地址 | 前置/写法 | 验证状态 |
|---|---|---|---|
| **充电上限(两步触发)** | **0x07B9 + 0x07C3=0x04保持** | **Step1→Step2→等1周期→回读gate** | **✅ E2 实测成功(75%/82%双验证)** |
| 充电策略 | 0x07A6 bits5:4 | RMW保bit3, 前置 ApExist=1 | ✅ |
| 性能模式 | 0x0751 | 写 0xA0/00/10 | ✅ |
| PL override | 0x0783-85 | ApExist+0x0727.bit6+非零 | 🟡 需Custom门控 |
| TCC | 0x0786 | N\|0x80 启用, 0x00 禁用 | ✅ |
| 电压杠杆 | 0x0522+0x0836+0x0832\|=2 | 持续 hold 250ms 循环 | ✅ 45W 守护 |

### 禁区（绝对不写）
- 0x0742 / 0x0768: 状态字节当控制位写
- 0x0786 裸 0x80
- 0x07B9 单独写(需配合 0x07C3 触发才生效)
- 0x087F 单独写(固件不消费, D11 已证伪)

### 已验证安全的实验项
| 地址 | 用途 | 状态 |
|---|---|---|
| 0x07C3=0x04 保持 | 两步触发 Step2 | ✅ **E2 实测成功**(75%/82% 双验证, "掉5V"已归因线缆) |
| 0x087F 直写 | 可写入可保持 | ❌ 固件不消费(D11 证伪), 无使用价值 |

---

## 四、UI 设计（Wise Memory Optimizer 风格复刻）

### 色卡（从 Menu.PNG 1500x971 截图逐像素实测）
| 语义 | 色值 |
|---|---|
| 主背景 | `#202838` (暗夜蓝灰, 带蓝调) |
| 卡片/标题栏 | `#303848` / `#384050` |
| 圆环区微亮 | `#272C3C` |
| 圆环·活跃弧 | `#46AF0D` (+高光 `#5EB834`) |
| 圆环·轨道 | `#CFEFC1` / `#C8E8C0` (**同色相淡化**, 不是灰色!) |
| 圆环·中心按钮三层渐变 | `#FEE3B1` → `#F8A005` → `#DC8300` |
| 主文字 | `#F8F8F8` / `#FFFFFF` |
| 次级文字 | `#B3B4B9` |
| 图标点缀蓝 | `#72B4F0` / `#4E95D5` |
| 图标点缀橙 | `#F0B47E` / `#D2955E` |

### 布局规则（从 Menu.PNG 像素级测出）
- 圆环外径 ≈230px, 环带宽 20-25px (细环)
- 中心大按钮: 三层纵向渐变玻璃药丸, 白色大字
- 单一暖色焦点: 全 UI 只有圆环+按钮是视觉重心
- 菜单区永远灰阶+小彩图标(蓝 `#72B4F0` / 橙 `#F0B47E`)
- 状态色只允许出现在圆环和按钮上

### 语义色绑定
| 状态 | 颜色 |
|---|---|
| 充电中/守护ON/健康 | 绿 `#46AF0D` |
| 接近功率上限/健康度低 | 橙 `#F8A005` |
| BAT_ALERT≠0 / EC失联 | 红 `#F03000` |
| 信息提示/模式切换 | 蓝 `#72B4F0` |

---

## 五、操作流程（重启后的部署顺序）

```powershell
# 1. 安装 WinRing0 驱动 (每次开机一次, 需管理员)
powershell -File D:\Desktop\Patch\PD\install_winring0.ps1

# 2. 应用三层充电目标 (管理员)
python D:\Desktop\Patch\PD\apply_charge_targets.py 75

# 3. 启动 45W 功率守护 (管理员, 需保持窗口开着或走服务化)
python D:\Desktop\Patch\PD\charge_power_guard_win2.py --limit-watts 45 --interval 0.5

# 4. 验证基础状态
python D:\Desktop\Patch\PD\verify_gui_foundation.py
```

**注意: GUI 的最终目标是把 2/3 步内化到 GUI 进程内**——启动时自动执行
apply_charge_targets 的逻辑, 然后把守护作为后台线程跑。手动命令行只是过渡期方案。

---

## 五B、用户回来后必须完成的实验（按序执行, 不做完不开工 M1）

> 这些实验依赖物理操作(插拔充电器/电量条件), 远程无法完成。
> 全部做完后, 充电上限+功率限制的方案矩阵里不再有 ❓。

### 前置条件
- 拔掉充电器, 正常使用放电到 **70% 以下**
- 关闭所有守护进程(消除变量)
- 管理员 PowerShell

### E1 · ADPT 矛盾消解（5分钟）
```powershell
# 插回充电器, 确认在充电中(RSOC<100%, I>0), 然后跑:
python test_adpt_isolation.py
```
判定: 充电电流变化 → B5 可用 / 不变 → B5 不可用

### E2 · 两步触发(最优先, 因为上次"成功"就是这个方案)
```powershell
# 电量 <75% 且插电时:
python wujie14x_battery_tool.py charge --up 75
python force_charge_stop.py
# 观察: 充到 75% 时是否停? Windows 是否变"已接通电源"?
```
判定: 停了 → 两步触发是主方案 / 没停 → 跑 E3

### E3 · 0x087F 直写（如果 E2 没停才做）
```powershell
# 先取消 E2 的 0x07C3 (写回 0x07)
python -c "from uniwill_ec import EcChannel; c=EcChannel(); c.write_reg(0x07C3, 0x07)"
# 然后写 0x087F:
python test_0802_trigger.py   # 修改脚本让 target=75 不还原, 或手动
```
判定: 停了 → Native 直写可行 / 没停 → 跑 E4

### E4 · A2+A3 联合（最后的希望）
```powershell
# 同时设 0x07B9=75, 0x07C3=0x04, 0x087F=75
# 如果还不停 → 路线A正式死刑, 守护方案是唯一选择
```

### 实验结果记录
```
| 实验 | 执行了? | 停充了? | Windows 显示? | 结论 |
|---|---|---|---|---|
| E1(ADPT) | | | | |
| E2(两步触发) | | | | |
| E3(0x087F) | | | | |
| E4(联合) | | | | |
```

---

## 六、M1 开工清单（C# WinForms, 按顺序做）

### M1.1 EC 后端抽象层 `EcBackend.cs`
- [ ] `WinRing0I2EC` 类 (P/Invoke CreateFileW + DeviceIoControl, 全16位)
- [ ] `AcpidriverChannel` 类 (≤0x7FF 读, P/Invoke DeviceIoControl IOCTL 2621482120/24)
- [ ] `RouterEC` 路由器 (≤0x7FF 用 ACPI, >0x7FF 强制 I2EC)
- [ ] `Throttle()` 全局 250ms 节流器
- [ ] `SelfValidate()` I2EC 数据对拍自校验 (RSOC+0x07B9 两点 vs ACPI)
- [ ] `SafeWrite()` 五步闭环: Read → Judge → Write → Wait(1s) → Verify

### M1.2 GUI 骨架 `MainForm.cs`
- [ ] WinForms 主窗口 800x600, 背景色 `#202838`
- [ ] `RingGauge` 自定义控件: GDI+ DrawArc 圆环仪表(外径230px, 环带25px, 色值照 B.2)
- [ ] `GradientButton` 自定义控件: 三层渐变 `#FEE3B1→#F8A005→#DC8300` + 白字
- [ ] 顶部标题栏 `#303848` + 底部状态栏
- [ ] 后台监控线程 (500ms 周期读 EC, 用 ACPI 通道)
- [ ] I2EC 自校验启动流程 (失败→警告条+锁定高地址按钮)

### M1.3 功能接线
- [ ] 充电上限滑条: 松手触发 → 两步触发(0x07B9 + 0x07C3=0x04保持) → 回读gate确认
- [ ] 启动时 gate 检查: 0x0742.bit2=False → 自动重新触发 → gate=True 才算就绪
- [ ] 45W 守护线程: 超限压电压/恢复, 滞回 2W, 间隔 250ms
- [ ] 状态栏: 守护运行状态 + EC 通道健康 + GCUService 共存警告

### M1.4 验证点
- [ ] 窗口能打开并显示实时 RSOC/电压/电流
- [ ] EC 访问频率实测 ≤250ms (用日志确认)
- [ ] I2EC 自校验失败时按钮正确禁用
- [ ] 关窗时正确清理(守护线程停止+EC句柄关闭)

---

## 七、剩余待办 (不阻塞 M1)

| 编号 | 内容 | 阻塞条件 | 详见 |
|---|---|---|---|
| ~~待办1~~ | ~~SOC 窗口期实验~~ | **✅ 已完成**(E2 成功) | |
| ~~待办2~~ | ~~0x087F 持久化验证~~ | **✅ 已证伪**(D11) | |
| 待办3 | GET_PDOS operand 位域精确化 | 需更多逆向 | FUTURE_RESEARCH F7 |
| 待办4 | FoxUI 皮肤资源解包 | 可选 | FUTURE_RESEARCH F10 |
| 待办5 | 方案2 固件补丁(charging_judge 逆向) | 长线 | FUTURE_RESEARCH F2 |
| 待办6 | PPS 协议层(需 MITM 板或固件补丁) | 长线 | FUTURE_RESEARCH F1 |
| 待办7 | FlexiCharge v2.2 部署(充电下限) | 需刷机 | FUTURE_RESEARCH F5 |
| 待办5 | 方案2 固件补丁预研 (charging_judge 完整逆向) | 长线 |

---

## 八、常见踩坑速查（每次开发前过一遍）

| 症状 | 原因 | 处理 |
|---|---|---|
| EC 读回 0x3F/0x00 交错 | 并发 EC 进程(另一守护/上一实例) | 杀掉对方再试 |
| SPCTRL1 ≠ 0xCB | I2EC 半加载态/并发 | 重跑 install_winring0.ps1 + 管理员 |
| 写 0x0522 后几秒又变回去 | 固件 ~1s 周期覆盖 | 正常, 守护必须持续 hold |
| SetColor 闪退 | 触控板LED bit3 被覆盖 | 用 RMW 不用整字节写 |
| CustomTkinter 打不开 | 已切换到 C# WinForms, 此条保留供参考 | — |
| UAC 弹了但窗口闪退 | 内联 -Command 嵌套引号问题 | 改用 -File 指向独立 .ps1 |
| 蓝屏 DRIVER_POWER_STATE_FAILURE | <100ms 轮询 EC 或电源事件时访问 | 遵守 §五 铁律 |

---

## 九、文件清单

| 文件 | 用途 |
|---|---|
| GUI_DEVELOPMENT_HANDOVER.md | 本文件, 接手入口 |
| GUI_PLAN.md (v1.3) | 蓝图主文档, 附录A/B/C/D 含全部变更+判决 |
| GUI_PLAN_TRAPS.md | 踩坑清单, 含路线澄清+终态路线图 |
| verify_gui_foundation.py | 审计脚本(只读, 三层自校验) |
| apply_charge_targets.py | 应用充电目标(Native+发布层) |
| charge_power_guard_win2.py | 45W 功率守护(现役) |
| ucsi_reprobe.py / ucsi_getpdos.py | UCSI 重审补测工具 |
| force_charge_stop.py | ✅ 两步触发的 Step2 (写 0x07C3=0x04 保持)——**E2 实测成功** |
| wise_assets/ | Wise UI 分析: Menu.PNG + 色卡脚本 + 代码级色卡验证 |

---

## 十、启动 Prompt (最终版 · C# WinForms)

```text
你是"无界14X 电池助手"GUI 开发的接手 agent。

请立刻按序读取以下文件恢复上下文:
1. D:\Desktop\Patch\PD\GUI_DEVELOPMENT_HANDOVER.md
2. D:\Desktop\Patch\PD\GUI_PLAN.md
3. D:\Desktop\Patch\PD\GUI_PLAN_TRAPS.md

背景: 机械革命无界14X 笔记本, EC 寄存器级别的充电/功率控制已经全部验证完毕,
现在要用 C# WinForms (.NET 9 + NativeAOT) 做一个轻量美观的 Windows 桌面应用。

技术栈: C# WinForms (.NET 9 + NativeAOT) + GDI+ 自绘 + P/Invoke WinRing0
色卡: Wise 风格, 16色57处代码级确认 (完整表见 GUI_PLAN B.2):
  背景 #272C3C / 面板 #303C4F / 绿弧 #46AF0D / 轨道 #CFEFC1 /
  按钮三层渐变 #FEE3B1→#F8A005→#DC8300 / 文字 #F8F8F8 / 次级 #B3B4B9 /
  滑条蓝 #5F93FF / 警告红 #DF3A3A / 金色 #F0D800 / 图标蓝 #72B4F0

架构(已定稿):
  1) 充电上限 = 两步触发(0x07B9=目标% + 0x07C3=0x04保持) → EC 自主停充
     重启后 0x07C3 丢失 → GUI 启动时检查 gate(0x0742.bit2), False 则自动重触发
  2) 功率限制(45W) = 守护电压杠杆(常驻线程, 滞回2W, 间隔250ms)
  3) 辅助 = stationary 策略(0x07A6=0x28) + 监控(RSOC/电流/电压/温度/健康度/循环)

红线(违反=蓝屏/功能失效):
- >0x7FF 只走 I2EC (ACPIDriver 返回假值)
- 全局节流 ≥250ms, 单一写队列
- 启动时 I2EC 自校验(对拍 RSOC+0x07B9), 失败则锁定高地址功能
- 写前读值 + 写后回读验证(五步闭环)

已排除(不要再尝试):
- 0x087F 直写 / 0x0802 触发 / ADPT 改低 / 电流直写 0x0834
- UCSI SET_POWER_LEVEL / Windows 原生 API / PPS(EC 裁剪版)

M1 第一件事: 写 EcBackend.cs 双通道抽象层, 然后搭 WinForms 骨架。
```

---

## 附：GUI 开发 AI 迷路导航表（2026-08-29 增补）

> 新 Agent 困惑时按场景查表；核心原则：先跑 `check_now_v2.py` 看现实状态，
> 再查 GUI_PLAN.md 附录 D 的判决表，最后才动手改代码。

| 困惑场景 | 必读文档 | 可跑/可抄脚本 |
|---|---|---|
| ① EC 寄存器语义/地址不确定 | `src\mech-forza-control\docs\ec-register-map.md`（权威表）；`GUI_PLAN.md` 附录 D1-D13（实测判决） | `wujie14x_battery_tool.py`（R_* 常量段）；`check_now_v2.py`（一键现状） |
| ② 双通道/I2EC/ACPIDriver 搞不清 | `GUI_PLAN.md` 附录 D1/D2（并发污染 + 0x7FF 分界） | `verify_gui_foundation.py`（RouterEC/throttle/self_validate 范例）；`charge_power_guard_win2.py` 的 I2EC 类（端口协议唯一可信实现） |
| ③ 充电上限（两步触发） | `GUI_PLAN_TRAPS.md` §两步触发验证史；`GUI_PLAN.md` D13 | `force_charge_stop.py`（Step2）；`apply_charge_targets.py`（含 gate 检查） |
| ④ 45W 守护逻辑/参数 | `charge_power_guard_win2.py`（v3.3 终版）；`GUI_PLAN_TRAPS.md` §守护 bug 修复链（v3.1 振荡/v3.2 卡死/v3.3 不恢复） | `restart_guard_optimized.ps1` |
| ⑤ 写 EC 前注意什么 | `GUI_PLAN_TRAPS.md` 全文（三条致命陷阱）；`GUI_PLAN.md` D10（五步闭环+三物理前提） | `verify_gui_foundation.py`（可运行范例） |
| ⑥ UI 色卡/绘制细节 | `GUI_PLAN.md` 附录 B.2（16 色 57 处命中+FoxUI 函数地址） | `wise_assets\menu_analysis*.py`（像素分析）；IDA MCP `py_val` 反编译 |
| ⑦ 某方案是否已排除 | `GUI_PLAN.md` D12（上限 10 方案+功率 8 方案穷尽清单）；`FUTURE_RESEARCH.md` F1-F10 | — |
| ⑧ git 提交乱码 | `GIT_GUIDE.md` | `git_commit.py "msg" --push`；`fix_commit_msgs.py` |
| ⑨ 深层逆向 | `src\ec_reverse\docs\`；`src\mech-forza-control\docs\llm\ec-mode-switch.md`；`FINDINGS_LINUX.md` §九 | IDA MCP（IDB: `PD\GUI\Wise Memory Optimizer\WiseMemoryOptimzer.exe.i64`） |

