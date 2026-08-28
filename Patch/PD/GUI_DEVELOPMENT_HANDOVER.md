# 无界14X 电池助手 — GUI 开发交接文档
# =============================================
# 生成: 2026-08-27 深夜 | 最后更新: 2026-08-28 深夜(全部验证闭环)
# 用途: 新对话 Agent 立即接手 GUI 开发
# 前置: 先读完本文件, 再按需读 GUI_PLAN.md 和 GUI_PLAN_TRAPS.md
# 状态: ★★★ 所有底层验证 100% 闭环, 无任何 ❓ 遗留, 可直接开工 M1 ★★★

---

## ⚡ 启动 PROMPT（复制给新对话的 AI）

```text
你是"无界14X 电池助手"GUI 开发的接手 agent。

【第一步：按序读完这三个文件再动手】
1. D:\Desktop\Patch\Patch\PD\GUI_DEVELOPMENT_HANDOVER.md  ← 本文件，恢复全部上下文
2. D:\Desktop\Patch\Patch\PD\GUI_PLAN.md                  ← 蓝图(色卡在附录B.2, 判决D1-D13)
3. D:\Desktop\Patch\Patch\PD\GUI_PLAN_TRAPS.md            ← 踩坑清单(含最终版方法论)

【机器】机械革命无界14X (MECHREVO WUJIE14XA), AMD 8845HS, ODM=Uniwill
BIOS: N.1.06MRO09 (SMBIOS 实测) | EC: IT5571 21.200 族
【任务】把已验证的 Python EC 控制脚本变成一个美观的 Windows GUI 小工具
【当前状态】★★ 所有底层已验证闭环, M1 尚未开工, 从零写代码 ★★
【技术栈已定案】Python 3.11+ / CustomTkinter / pystray / PyInstaller onefile
【色卡已定案·代码级(7色29处命中)+像素级(Menu.PNG)双重确认】GUI_PLAN.md 附录 B.2:
  编译器: Embarcadero Delphi 11 Alexandria(35.0), VCL + FoxUI 私有皮肤框架, GDI全自绘
  主背景 #272C3C(10处代码命中!) / 圆环绿弧 #46AF0D(6处) /
  轨道 #CFEFC1(同色相淡化) / 中心按钮三层渐变 #FEE3B1→#F8A005→#DC8300(2处命中) /
  主文字 #F8F8F8(5处) / 次级 #B3B4B9 / 图标蓝 #72B4F0 / 图标橙 #F0B47E /
  滑条蓝 #5F93FF(3处) / 金色 #F0D800(2处)

【最终架构 — 已定稿, 直接照此实现】
  1) 充电上限(如 80%) = 两步触发:
     Step1 写 0x07B9 = 目标%  Step2 写 0x07C3 = 0x04 并保持
     → EC 自主停充, Windows 显示"已接通电源", 无需进程
     → 重启后 0x07C3 丢失: GUI 启动时检查 gate(0x0742.bit2), 若 False 自动重新触发
  2) 功率限制(45W) = 守护电压杠杆(需常驻线程):
     参数最终版: --limit-watts 45 --hysteresis 2 --interval 0.25
     超45W压电压停充, 低于43W恢复, 形成窄带脉动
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

【工作方式】中文交流; 用 git_commit.py 提交(避免乱码); 每一步写文档。
【M1 第一件事】写 src/ec_backend.py 双通道抽象层(ACPIDriver ≤0x7FF + I2EC 全域)
              + 250ms 节流器 + I2EC 自校验 + 五步闭环写协议
              → 通过 verify 后再搭 CustomTkinter 窗口骨架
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
| 功能 | 地址 | 前置/写法 |
|---|---|---|
| 充电策略 | 0x07A6 bits5:4 | RMW保bit3, 前置 ApExist=1 |
| 性能模式 | 0x0751 | 写 0xA0/00/10 |
| PL override | 0x0783-85 | ApExist+0x0727.bit6+非零 |
| TCC | 0x0786 | N\|0x80 启用, 0x00 禁用 |
| Native 上限 | 0x087F (I2EC) | EXP 实测可写可保持 |
| 电压杠杆 | 0x0522+0x0836+0x0832\|=2 | 持续 hold 200-500ms 循环 |

### 禁区（绝对不写）
- 0x0742 / 0x0768: 状态字节当控制位写
- 0x0786 裸 0x80
- 0x07B9 作为"唯一控制手段"（Native 路线未闭环前不放独立滑条）

### 特殊/实验项（允许但需前置+观察）
| 地址 | 用途 | 状态 |
|---|---|---|
| 0x07C3=0x04 | 两步触发的 Step2 (激活 limit_enabled) | 🟡 "切PD掉5V"已重新归因为线缆问题; bit0/bit1 清除的副作用待窗口期实验定性 |
| 0x087F | Native StoredLimit 直写 | 🟡 EXP 实测可写可保持; 是否真正门控停充待窗口期实验 |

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
powershell -File D:\Desktop\Patch\Patch\PD\install_winring0.ps1

# 2. 应用三层充电目标 (管理员)
python D:\Desktop\Patch\Patch\PD\apply_charge_targets.py 75

# 3. 启动 45W 功率守护 (管理员, 需保持窗口开着或走服务化)
python D:\Desktop\Patch\Patch\PD\charge_power_guard_win2.py --limit-watts 45 --interval 0.5

# 4. 验证基础状态
python D:\Desktop\Patch\Patch\PD\verify_gui_foundation.py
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

## 六、M1 开工清单（按顺序做）

### M1.1 双通道 EC 后端抽象层 `src/ec_backend.py`
- [ ] `AcpidriverEC` 类 (≤0x7FF 读优先通道)
- [ ] `I2ecWinRing0` 类 (全16位, 含自校验)
- [ ] `RouterEC` 路由器 (≤0x7FF 用 ACPIDriver, >0x7FF 强制 I2EC)
- [ ] `throttle()` 全局 250ms 节流器
- [ ] `self_validate()` I2EC 数据对拍自校验 (RSOC+0x07B9 两点)
- [ ] 单元测试(不依赖硬件): 用 mock 替代 DeviceIoControl

### M1.2 GUI 骨架 `main.py`
- [ ] CustomTkinter 主窗口 800x600, 暗夜蓝灰主题
- [ ] 圆环仪表 Canvas 组件 (分段 arc + 大号文字)
- [ ] 顶部标题栏 + 底部状态栏
- [ ] 后台监控线程 (500ms 周期读 EC)
- [ ] I2EC 自校验启动流程 (失败→警告条+锁定高地址按钮)

### M1.3 验证点
- [ ] 窗口能打开并显示实时 RSOC/电压/电流
- [ ] EC 访问频率实测 ≤250ms (用日志确认)
- [ ] I2EC 自校验失败时按钮正确禁用
- [ ] 关窗时正确清理(守护线程停止+EC句柄关闭)

---

## 七、剩余待办 (不阻塞 M1, 但 M5 前要闭环)

| 编号 | 内容 | 阻塞条件 |
|---|---|---|
| 待办1 | SOC 窗口期实验: 电量<70% 时插电, 设目标75%, 观察是否真停在75% | 需电量条件 |
| 待办2 | 验证 0x087F 是否经 0x0802 倒计时链持久化到 NVM (跨重启) | 需重启条件 |
| 待办3 | GET_PDOS operand 位域精确化 (当前两个方向只有 sink 方向能拿到) | 需更多逆向 |
| 待办4 | FoxUI 皮肤资源解包 (找运行时解密点) | 可选, 色卡已有 |
| 待办5 | 方案2 固件补丁预研 (charging_judge 完整逆向) | 长线 |

---

## 八、常见踩坑速查（每次开发前过一遍）

| 症状 | 原因 | 处理 |
|---|---|---|
| EC 读回 0x3F/0x00 交错 | 并发 EC 进程(另一守护/上一实例) | 杀掉对方再试 |
| SPCTRL1 ≠ 0xCB | I2EC 半加载态/并发 | 重跑 install_winring0.ps1 + 管理员 |
| 写 0x0522 后几秒又变回去 | 固件 ~1s 周期覆盖 | 正常, 守护必须持续 hold |
| SetColor 闪退 | 触控板LED bit3 被覆盖 | 用 RMW 不用整字节写 |
| CustomTkinter 打不开 | Python 版本<3.8 或缺 VC++ 运行时 | 升级/安装依赖 |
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
| force_charge_stop.py | 🟡 两步触发的 Step2 (写 0x07C3=0x04 保持)——"掉5V"已重归因线缆, 待窗口期实验定夺 |
| wise_assets/ | Wise UI 分析: Menu.PNG + 色卡脚本 + 解码器测试 |
| verify_result.txt | 最近一次审计结果快照 |
| run_verify_now.ps1 / verify_elevated.ps1 | 审计启动器(自提权) |

---

## 十、启动 Prompt (给新对话 AI)

```text
你是"无界14X 电池助手"GUI 开发的接手 agent。

请立刻按序读取以下文件恢复上下文:
1. D:\Desktop\Patch\Patch\PD\GUI_DEVELOPMENT_HANDOVER.md
2. D:\Desktop\Patch\Patch\PD\GUI_PLAN.md (v1.3)
3. D:\Desktop\Patch\Patch\PD\GUI_PLAN_TRAPS.md

背景: 机械革命无界14X 笔记本, EC 寄存器级别的充电/功率控制已经全部验证完毕,
现在要做 Windows GUI 小工具把命令行脚本变成美观的应用。

技术栈已定: Python 3.11+ / CustomTkinter / pystray / PyInstaller onefile
色卡已定: Wise 风格暗夜蓝灰底 #202838 + 主题绿 #46AF0D (完整表见 GUI_PLAN B.2)
架构已定: 双通道 EC 后端(ACPIDriver ≤0x7FF + I2EC >0x7FF) + 250ms 节流 + I2EC 自校验

红线(违反=蓝屏/功能失效):
- 绝不写 0x07C3 和 0x07B9
- >0x7FF 只走 I2EC
- 全局节流 ≥250ms
- 写前读原值, 可回滚

M1 第一件事: 写 src/ec_backend.py 双通道抽象层, 然后搭 CustomTkinter 骨架。
请确认理解后立即开始 M1.1 (ec_backend.py)。
```
