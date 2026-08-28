# PD HACK 项目 - 完整经验与成果档案（上下文丢失保险）
# =====================================================
# 更新: 2026-08-27 v5 最终定稿：全部闭环+陷阱清单+GUI蓝图
# 机器: 机械革命无界14X (MECHREVO WUJIE14XA), AMD 8845HS, ODM=Uniwill
# BIOS: N.1.06MRO09 (SMBIOS 实测校准; 旧版此行曾误写 N.1.14MRO50, 已修正)
# EC: 21.200族 | Project ID 0x1A
# 充电器: 小米 MDY-15-EL 90W (英集芯IP2726, PD上限65W)

## ⚡ 新会话必读优先级
1. GUI_PLAN_TRAPS.md ← 踩坑清单，做GUI前必读！
2. EXPERIENCE_ARCHIVE.md ← 本文件
3. GUI_PLAN.md ← GUI蓝图
4. HANDOVER_LINUX.md / FINDINGS_LINUX.md

## 🏆 核心成果（全部实测验证）
### 需求1: 充电头总输出 ≤45W → ✅ charge_power_guard_win2.py
### 需求2: 充电上限75% + stationary → ✅ wujie14x_battery_tool.py
### 实测: 功率计~20W稳定, 小米头不再过热断充

## 💡 四大教训（违反=蓝屏/功能失效）
1. ACPIDriver >0x7FF 地址读写是假的 → 用WinRing0+I2EC
2. 0x07C3 不能碰 → 切断AC标志导致PD掉5V
3. EC轮询≥250ms → 高频会蓝屏(DRIVER_POWER_STATE_FAILURE)
4. 0x07B9 单独写无效 → 本机固件bug(limit_enabled永远false)

### ★ 2026-08-26 深夜补充：inpoutx64 第二后端实测成功！
用户系统里发现了签名版 inpoutx64（之前没查到）：
```
C:\Windows\System32\Drivers\inpoutx64.sys
  签名: Valid (Red Fox UK) | 大小: 15KB | 安装: 2023/02
  服务: inpoutx64 RUNNING (某软件预装)
```
配套 DLL 从 highrez 官网下载（用户态DLL无需签名）:
```python
dll = ctypes.WinDLL(r"...\inpoutx64.dll")
dll.Inp32(port)   # 读端口
dll.Out32(port, v) # 写端口
```
实测 I2EC 通过: 0x200D=0xCB(读写), 0x0522-23 读数与WinRing0一致 ✓

**两后端对比**:
| | WinRing0 | inpoutx64 |
|---|---|---|
| CVE | ⚠️ CVE-2020-14979 | 无此CVE |
| 预装 | 需自己装 | 系统已有(2023) |
| 大小 | 14.5KB | 15KB |

GUI 分发策略: 优先检测系统已有的 inpoutx64, 否则 fallback WinRing0。

### ⚠️ Type-C 线缆/e-marker 是 5V 卡死的隐藏原因 (2026-08-26 深夜)
小米头卡5V完整事后分析:
1. 写0x07C3=0x04 → EC的AC-present标志被清 → EC停止SMBus充电指令
2. 充电IC无负载 → 小米IP2726检测"无需PD功率" → 掉回5V safe mode
3. 恢复0x07C3=0x07 → EC恢复充电管理 → 但小米头仍卡在5V
4. 换联想头插入 → 正常协商20V → 确认EC/主板无硬件问题
5. 最终发现: **换了一根普通的USB-C线缆后小米头恢复正常**
结论: 线缆内的 e-marker 芯片在异常断联后可能锁存旧状态。
GUI 应包含此排查引导(检测到VBUS<9V时提示用户更换线缆或拔墙插30秒)。

### 补充修正：0x07C3=0x04 在本机(BIOS N.1.06MRO09)不能用
w568w 方案基于 BIOS N.1.14MRO17+ EC 2.08/2.12。你的机器是较老版本。
行为差异:
- w568w 机器: 写完自动恢复, limit_enabled 生效, 无副作用
- 你的机器: 0x07C3 控制综合状态(bit0=AC在线,bit1=电池会话),
  写0x04会同时切断这两位 → PD断联 + 适配器掉5V
正确做法: 直接写 0x07B9 = 目标%, 不碰 0x07C3
(mech-forza-control 的 battery.py 就是这么做的)

### ★ 最关键的技术突破：WinRing0 + I2EC 是 Windows 唯一正解
之前卡了很久的根因终于查明：
- **ACPIDriver (\\.\ACPIDriver) 读写 >0x7FF 的 EC 地址是【假的】！**
  - 读 0x0836 返回 0xFFFF（垃圾值），写 0x0836 被静默丢弃
  - 所以之前 power_mode_ctl.py / charge_power_guard_win.py(ACPIDriver版) 全部无效
- **正确路径 = WinRing0 IO端口 + I2EC 协议**（与 Linux 的 i2ec_rw.py 同原理）：
  ```python
  IOCTL_READ_PORT_BYTE = CTL_CODE(40000, 0x833, 0, 1)
  IOCTL_WRITE_PORT_BYTE = CTL_CODE(40000, 0x836, 0, 2)
  # I2EC 端口: 0x681=地址高, 0x682=地址低, 0x683=数据
  # select协议: 写0x681, 写0x682, 然后读/写0x683
  ```
- WinRing0 服务名: WinRing0_1_2_0（驱动文件 winring0/WinRing0x64.sys）
- 重启后服务会丢失，需重新 install_winring0.ps1 加载

### ★ 为什么 WinRing0 是【唯一】可行解（2026-08-26 签名调查结论）
对比了所有 Windows IO 端口驱动方案：
| 驱动 | 签名状态 | Win11(DSE开启) |
|---|---|---|
| WinRing0x64.sys (FanControl内嵌) | ✅ Valid (LHM作者重签) | ✅ 唯一可用 |
| inpoutx64.sys (LHM内嵌) | ❌ NotSigned | 无法加载 |
| inpoutx64.dll (highrez官网最新) | ❌ NotSigned | 无法加载 |
| 自编译KMDF驱动 | 需自签名/测试模式 | 过度工程 |

结论: Win11 默认强制驱动签名(DSE)，InpOut 全生态未签名。
WinRing0 恰好被 LibreHardwareMonitor 作者签名 → 是当前唯一选择。
(除非关闭 Secure Boot + 测试模式，不推荐，削弱系统安全)

**⚠️ 已知风险（如实记录）**:
- WinRing0 被 CVE-2020-14979 标记为漏洞驱动(本地攻击面, 需已获管理员权限才能利用)
- 微软 Defender 会检测 VulnerableDriver:WinNT/Winring0 并可能隔离
- 微软漏洞驱动阻止列表(Blocklist)理论上覆盖它
- 本机实测: 用户用 ESET NOD32 + Defender服务不可用 → 无影响, 驱动RUNNING正常
- 个人自用风险极低(HWiNFO/LHM等数十万用户在跑同一个驱动)
- 若 GUI 公开分发: 需在 README 声明此已知事项, 或改走自签KMDF驱动正路

**2026-08-26 补充裁决（InpOut 彻底排除）**:
- highrez 官网首页明说: "This project is legacy and no longer actively
  supported... I am unable to build and sign the driver in any case"
  (作者弃坑且无法签名)
- **KB5121003 (2026-08 Win11更新) 正在封杀 inpoutx64.sys**，
  导致 ARC Raiders/THE FINALS 等游戏崩溃，微软建议删除该驱动
- 结论: 若选 InpOut，GUI 发布数月后即撞封杀墙；
  WinRing0 (BSD许可+生态广泛+LHM签名) 才是"过时但活着"的正确答案

### 实测数据（2026-08-26 晚，全部实测验证）
```
守护启动: 充电 1224mA → 超45W触发STOP → 34mA(≈0) 停充
总功率: 45.2W → 24.9W → 21.7W (稳定) | 用户功率计确认 ~20W
充电上限: 写0x07B9=75 + 0x07C3=0x04保持 → 96%时电流0mA停止
           → 55%时自动恢复充电(~1200mA)
           → 【2026-08-26 深夜确认】充到75%后Windows显示"已接通电源"
             且电量稳定保持在75%许久 → 充电上限功能完整闭环！✓
             (EC在RSOC≥75%时停充, 低于75%恢复, 完全自动化)
```

### 完整脚本清单（Windows, 全部可用）
| 脚本 | 功能 | 后端 |
|---|---|---|
| charge_power_guard_win2.py | ★ 45W总功率守护(停充/恢复) | WinRing0+I2EC |
| wujie14x_battery_tool.py | ★ 电池一体化工具 | ACPIDriver(≤0x7FF部分) |
| charge_power_guard_win.py | 旧版守护(无效, 勿用) | ACPIDriver |
| force_charge_stop.py | 0x07C3=0x04 触发停充 | ACPIDriver |
| uniwill_ec.py | EC寄存器读写(WMI) | WMI |
| ec_hexdump.py | EC RAM dump | WMI |

### 充电上限 75% 的完整流程（✅ 已完整验证闭环）
```powershell
# 1. 写上限
python wujie14x_battery_tool.py charge --up 75
# 2. 触发 limit_enabled (w568w方案, 保持0x07C3=0x04不恢复!)
python force_charge_stop.py
# 结果: EC每秒检查 RSOC vs 上限, 超限停充, 低于恢复
# 实测闭环: 96%停充(0mA) → 放电到55%自动恢复(~1200mA) → 充到75%再停
# Windows显示"已接通电源"且电量稳定在75% → 与其它品牌健康模式行为一致！
# 注意: 0x07C3=0x04 需保持(不要恢复原值0x07)
#       重启后丢失, 需重新执行
```

### 功率守护的完整流程（已验证）
```powershell
# 加载WinRing0 (每次开机一次)
powershell -File install_winring0.ps1  # 管理员
# 启动守护
python charge_power_guard_win2.py --limit-watts 45 --interval 0.5
# 原理: 总功率=系统(20+25*CPU%)+充电(电流*电压)
#       超45W → 写0x0522+0x0836=包电压-1000mV → 充电IC停充
#       低40W → 恢复16600mV → 充电恢复
```

### GUI 计划（用户野心）
用户想做美观的 GUI 小工具(无界14X 8845HS电池工具)。核心功能已全部验证：
- 充电上限 % (0x07B9 + 0x07C3触发)
- 45W总功率守护 (0x0522/0x0836电压杠杆)
- 充电策略 (0x07A6 stationary等)
- 功率模式 (0x0751 Office/Gaming/Turbo)
- CPU PL override (0x0783-85, 需Custom)
- USB-C优先级 (0x07CC)
- 实时监控 (电流/电压/RSOC/温度)

## 🚀 2026-08-25 重大突破：社区逆向成果整合

### 用户找到的关键资源（全部已分析）
1. **w568w gist x2**: ACPI调用逆向 + 充电限制bug修复
   - AMLI调试方法: bcdedit -debug on + WinDbg !amli set traceon spewon
   - EC固件bug: limit_enabled永远false, 因0x087F(stored limit)>0x07FF不可写
   - 修复: 写0x07B9=目标% → 写0x07C3=0x04触发limit_enabled → 等2秒store_limit() → 恢复
2. **minortex/mech-forza-control**: 完整EC寄存器地图(来自dnSpy反编译GCUService)
   - Windows后端: \\.\ACPIDriver IOCTL_EC_READ=2621482120 WRITE=2621482124
   - 输入结构: struct.pack("<II", addr, val) 8字节
3. **LongSang01/wujie14X-Linux-Driver**: wujie14xCC.go Go工具
   - 0x0751 = 性能模式: 0xA0=25W / 0x00=45W / 0x10=65W
4. **minortex/ec_reverse**: ★★★ EC固件二进制逆向(8051), 最深度资料
   - docs/performance_power/ec_ac_battery_power_profile_investigation_20260726.md
5. **deali.cn博客**: 刷Slimbook固件可解锁BIOS充电限制菜单
6. **ArchWiki中文**: 确认同方公模=Tuxedo兼容

### ★ 核心发现：功耗仲裁链（来自EC固件逆向）
```
用户/GCU 写 EC[0x0751] (模式: 0x00=Gaming 0xA0=Office 0x10=Turbo)
  ↓ 固件用 0x0751 & 0x90 区分模式
检查 AC状态 EC[0x0490].bit0 + 工作状态 EC[0x06E6]==1
  ↓
AC路径: 填候选槽 EC[0x0873/7B/8B]  (插电Turbo实测54/65/70W)
电池路径: 按RSOC(EC[0x04AB])阶梯查ROM表→填 EC[0x0872/7A/8A]
  ↓
bank1:0xB761 仲裁 = 所有非零候选取最小值
  ↓
最终值 EC[0x086B/6C/6E] → 公开镜像 0x046A/6B/6F → 发布给SMU
ryzenadj -i 可交叉验证 (STAPM/SPPT/FPPT)
```

### ★ 45W注入的正解：0x0783/84/85 override 路径！
之前以为PL寄存器无效是错的。固件二进制确认 override 条件:
```
前提: APExist(0x0741.bit0)=1 AND Custom(0x0727.bit6)=1
写入: EC[0x0783]=STAPM_W, [0x0784]=SPPT_W, [0x0785]=FPPT_W (单位W,非零才生效)
效果: 覆盖内部字段 EC[0x08C0/1/3], 经仲裁后发布给SMU
注意: AP离线时0xC47C会清空这些寄存器; 需维持ApExist
建议45W配置: 0x0783=30, 0x0784=38, 0x0785=42 (留余量防过载)
```
配合已有手段: stationary慢充(限充电支路) + 45W模式override(限CPU) 
=> 整机需求<45W => 小米头永不过热 => 断充根除

### 其他重要寄存器（社区验证）
| 地址 | 功能 |
|---|---|
| 0x0742 bit2 | 充电限制门控已启用标志 |
| 0x07C3 / 0x0770 | 状态值(=4或5时limit_enabled=true); 本机0x07C3=0x05 |
| 0x087F | Stored Limit(>0x7FF不可经ACPI写) |
| 0x0983 bit1 | 电池降额组选择 |
| 0x0522/0x0523 | EC限制的充电电压(LE word, 实测17000mV) R |
| 0x04AB | RSOC% |
| 0x07CC bit7 | USB-C优先级(性能/充电) |

### Linux阶段结论(FINDINGS_LINUX.md)
- I2C全总线扫描: 无独立TCPC, PD完全封装在EC内
- /dev/mem直写UCSI邮箱+/dev/port触发0x93可行!
- SET_POWER_LEVEL(0x14)注入成功但EC返回NOT_SUPPORTED(0x82000000)
- 本机ACK命令码=0x04 ——【2026-08-27 纠偏】0x04 并非 Uniwill 定制, 它就是 UCSI 规范
  中 ACK_CC_CI 的标准位置(见微软 ucmucsispec 枚举: 0x01=PPM_RESET, 0x02=CANCEL,
  0x03=CONNECTOR_RESET, 0x04=ACK_CC_CI); 当年发 0x03 被拒是因为 0x03 是
  CONNECTOR_RESET 而非 ACK。旧记录"发0x03得0xC0000000"与重审"0x03被干净接受"
  的矛盾仍待归因(疑 CTL 包构造差异), 详见 GUI_PLAN.md 附录 D6a。
- 注入后需ACK清理恢复邮箱

### BIOS镜像分析(GXxHXxxN114MRO50_CAP.EXE)
- IDA已加载: AMI AFU刷写工具壳, 含SecureFlash EmbeddedEC模块
- EC固件本体在capsule内, 可用minortex/ec_reverse的firmware_tool.py解析
- ec_reverse提供8051反编译伪C生成器和寄存器符号表(tools/)



## 一、核心架构认知（最重要的心智模型）

```
[小米充电器 IP2726] ←CC线BMC信号→ [笔记本EC固件] ←WMI/ACPI→ [Windows]
     ↑                                    ↑                ↑
  固化不可改                        真正的控制者         只是个传话筒
  PD上限65W                    充电策略/阈值/优先级      UCSI邮箱代理
```

**关键事实：**
1. PD报文走CC线，不经过操作系统USB栈，Windows天生看不见
2. 笔记本内PD控制器被EC固件垄断，OS通过UCSI间接对话
3. EC = Embedded Controller，独立单片机，管电池/风扇/键盘灯/电源策略
4. UCSI邮箱(MGI/MGO/CCI/CTL)物理上在EC RAM里，UBTC设备只是ACPI镜像

## 二、已打通的通道（全部实测验证）

### 通道A: WMI → EC寄存器读写（最常用）
```
WMI类: root/wmi 的 AcpiTest_MULong
方法: GetSetULong(Data=打包64位) → Return(低8位有效, 0xFEFEFEFE=失败)
打包: [0:16]地址 | [16:32]数据 | [32:48]操作(0x0100读/0x0000写) | [48:64]保留
权限: 必须管理员
工具: uniwill_ec.py (status/monitor/read/threshold/profile/priority)
```

### 关键EC寄存器地址表（Uniwill内核驱动逆向）
| 地址 | 名称 | 功能 |
|---|---|---|
| 0x0432 | BAT_STATUS | bit0=放电中 |
| 0x0434/35 | BAT_CURRENT | 电流mA(16bit有符号,正充负放) |
| 0x0438/39 | BAT_VOLTAGE | 电压mV(×10后为实际值? 实测16302=16.3V,即单位10mV) |
| 0x043E/44F | CPU/GPU_TEMP | 温度°C |
| 0x0494 | **BAT_ALERT** | **充电异常标志!非0即有问题** |
| 0x049F bits3-6 | ADPT | 适配器功率等级(本机插小米头=1) |
| 0x0741 bit0 | ENABLE_MANUAL_CTRL | 写敏感寄存器前需置1 |
| 0x0783/84/85 | PL1/PL2/PL4_SETTING | 功耗墙(本机全0=跟随BIOS,无单位定义勿写!) |
| 0x07A6 bits5:4 | CHARGING_PROFILE | 充电策略:00标准/01均衡/10涓流 |
| 0x07B9 | CHARGE_CTRL | bits6:0=阈值%(100或0=不限),bit7=已达 |
| 0x07CC bit7 | USB_C_POWER_PRIORITY | 1=性能优先 0=充电优先 |
| 0x0EA0-0x0EFF | **UCSI邮箱区** | 见下文详表 |

### 通道B: UCSI 邮箱（PD对话的监听/注入点）
```
EC RAM 布局:
  0x0EA0  UVER(16bit)  UCSI接口版本, 本机=1
  0x0EA4  CCI(32bit)   状态: bit31=命令完成 bit29=ACK完成 bit30=错误
                       bits15:8=应答长度(字节) bits6:1=变更连接器号
  0x0EA8  CTL(64bit)   OS写的命令: 字节0=命令码, 字节2=连接器号
  0x0EB0  MGI(128bit)  消息输入(OS→EC参数)
  0x0EC0+ MGO(最多148B) 消息输出(EC→OS应答, 含GET_CONNECTOR_STATUS完整数据)

命令提交流程(从SSDT_16反编译得出):
  Windows UCSI驱动 → _DSM(UUID 6f8398c2-7ca4-11e4-ad36-631042b5008f, 函数1)
    → 复制CTL/MGO到EC字段 → 调用EC方法 ECMD(0x93) → EC执行真正的PD操作
  应答返回走 _DSM 函数2 读回MGI/CCI

UCSI命令码:
  0x03=GET_CONNECTOR_STATUS(应答含RDO合同!) 0x04=GET_CONNECTOR_ERROR
  0x05=SET_UOM 0x06=SET_UOR 0x0C=GET_CABLE_PROPERTY 0x0B=GET_PDOS
  0x12=SET_CCOM 0x13=SET_RDO ★(45W注入的正规入口!)
```

### 通道C: DSDT/SSDT 反编译（已完成, 文件都在PD文件夹）
- dsdt.dsl (364KB) + ssdt_src/*.dsl (20张SSDT全反编译)
- SSDT_16 = "CPMUCSI" 表, 含UBTC设备完整实现
- iasl.exe 已下载到PD文件夹可复用

## 三、充电器真相（小米 MDY-15-EL）

- 出口版小布丁, 国行对应MDY-14-EC家族, 辰阳电子代工
- 协议IC: 英集芯定制款(IP2726同族), 功率级: 纳微NV9580合封GaN
- **对笔记本PD输出上限65W**: PDO表推测为5V3A/9V3A/15V3A/20V3.25A
- 90W只有小米私有协议(A口+米机+专用线)才能触发
- IP2726特性: 支持PPS但需受电方主动请求 / NTC过温保护关断MOS /
  I2C调压模式存在但引脚封壳内且寄存器保密
- **断充元凶实锤**: IP2726的NTC过温保护(手册L680), 触发后锁存,
  拔插重连清故障 => 你的"热了就不充,拔插复活"就是这个

## 四、已验证的安全参数与危险红线

### ✅ 安全(实测零事故):
- WMI单次EC读约15-25ms
- 轮询间隔 ≥250ms 单线程
- v5的"电源事件后退避20秒"机制

### ❌ 危险(实测蓝屏!):
- 2026-08-23晚两次DRIVER_POWER_STATE_FAILURE(0x9F)蓝屏
- 元凶: 20-50ms高频轮询EC + 同时拔插充电器(电源IRP风暴叠加EC总线拥塞)
- 教训: 电源事件前后20秒内不碰UCSI区; 绝不高频轮询

## 五、实验数据精华

### 拔插充电曲线(22:16实验, 60%电量时)
```
插入瞬间: +1599mA(~25W) → 2秒阶梯限流 → CV恒压段
满充锁定: 16443mV ÷ 4串 = 4111mV/节 (标准4200, 长寿模式压低89mV!)
=> stationary策略真实生效, 保护电池化学层
```

### UCSI流量特征
- 平时邮箱死寂(满电状态OS懒得问)
- 拔插会触发: OS发GET_CONNECTOR_ERROR轮询连接器
- 大包(GET_CONNECTOR_STATUS应答148B)只在真正重协商时出现
- EC应答存活时间: 至少数百ms(v3实测1.6s后才被清), 抓取窗口足够
- **v5实验关键发现(23:44-23:51)**: 电池满电时拔插8次, OS只发了2条
  GET_CONNECTOR_ERROR, 148B大包零出现!
  => **EC在满电状态根本不重新协商PD合同**, 只沿用缓存
  => 必须低电量(60%)冷启动插入才能触发完整协商
  => 这就是为什么明天要放电到60%再测

## 六、下一步计划(明天执行)

见 TOMORROW_PLAN.md 核心思路:
1. 放电到60% (低电量才会触发认真协商)
2. 布防v5 → 拔头等30秒 → 插回(冷启动协商) → 抓148B大包
3. 解码RDO得到当前合同格式
4. 构造45W RDO (20V@2250mA 或 15V@3000mA)
5. 注入路径: 需要内核驱动写IO端口扳机(ECMD 0x93), 或找到EC RAM软触发位

## 七、工具清单(PD文件夹, 全部可用)

| 文件 | 用途 | 备注 |
|---|---|---|
| uniwill_ec.py | EC读写核心库+WMI通道 | status/monitor/threshold/profile/priority |
| pd40_guard.py | CPU功耗封顶守护器 | apply/run/restore, 防止90W头过载 |
| pd_watchdog.py | Windows电源事件日志 | 轻量常驻 |
| ucsi_sniffer.py | UCSI邮箱窃听v2 | 已验证双向捕获 |
| ucsi_sniffer_v3.py | 快速轮询版 | 20ms(危险,仅参考) |
| ucsi_sniffer_v4.py | 双线程版 | 有COM并发bug已修未测 |
| ucsi_sniffer_v5.py | ★安全分段捕获版 | 250ms+退避, 实测稳定 |
| ec_hexdump.py | EC RAM任意区域dump | python ec_hexdump.py START END |
| profile_power_test.py | 三档充电策略功率对比 | 已跑过,结果在profile_power_result.txt |
| dump_dsdt.ps1 / pull_all_aml.ps1 | 从注册表抽ACPI表 | |
| decomp_all.bat | 批量反编译SSDT | 需iasl.exe同目录 |
| run_v5_admin.ps1 | v5提权启动器 | UAC自动弹 |

## 八、重要教训

1. **ControlCenter4是兄弟打印机软件**, 与机械革命无关(Br*=Brother)
2. **FanControl目录里的LibreHardwareMonitorLib.dll** 可做EC访问备选方案
3. ACPI\INOU0000 设备 = Uniwill虚拟设备(EC访问入口之一)
4. ACPI\USBC000 = UCM-UCSI ACPI设备(微软驱动, HID USBC000/PNP0CA0)
5. 另一个AI会话可能并发操作PowerShell, 注意进程互杀和资源竞争
6. 写敏感寄存器前先置0x0741 bit0=1 (ENABLE_MANUAL_CTRL)
7. 所有写操作前先读原值, 出问题可回滚

## 九、45W注入的理论完整路径(待验证)

```
目标: 让笔记本向充电器请求 20V@2.25A=45W 或 15V@3A=45W
现状: EC固件按自己的策略请求(通常拉满PDO档位)
卡点: SET_RDO需要通过ECMD(0x93)提交, 该方法走IO端口用户态摸不到

可行方案:
A. 找到EC RAM中的软触发标志位(类似RECM方法的RFLG机制)
   → 全量dump EC RAM对比拔插前后差异, 找出哪个字节变了
B. 使用现成内核驱动(InpOut32/RwDrv/WinIo)直接写IO端口
   → 需要确定具体端口号(从DSDT的EC区域声明找)
C. 修改ACPI表(危险, 需关闭Secure Boot刷测试签名)
D. 最省事: 接受65W上限, 用pd40_guard.py管理需求侧
```

## 九B、新agent重大突破 (2026-08-24 续)

### 1. WinRing0 物理内存卡点真相
- 从 LHM 源码 `OlsIoctl.h` / `OpenLibSys.c` 确认:
  - IOCTL_OLS_READ_MEMORY = CTL_CODE(40000, 0x841, METHOD_BUFFERED, FILE_READ_ACCESS) = **0x9C406104**
  - 输入结构是 `_OLS_READ_MEMORY_INPUT`:
    ```c
    typedef struct {
      PHYSICAL_ADDRESS Address;  // 8B
      ULONG UnitSize;            // 4B
      ULONG Count;               // 4B
    } OLS_READ_MEMORY_INPUT;     // sizeof=16
    ```
  - InputBufferLength 必须**恰好 16**，OutputBufferLength ≥ UnitSize*Count，数据从输出缓冲偏移0开始。
- 之前所有失败原因 = 输入长度/结构错误 + 驱动未编译 `_PHYSICAL_MEMORY_SUPPORT`。
- 实测该驱动只允许读 legacy 0xC0000~0xFFFFF，**读 0xFED50000 返回 87**。
  - 所以物理内存直读 UCSI 这条路在当前 WinRing0 驱动上走不通。
  - 但 IO 端口读写完全可用。

### 2. 真正的 UCSI 命令码（纠正 handover 错误）
- UCSI 2.0 / 1.2 标准命令:
  - GET_CONNECTOR_STATUS = **0x12**（不是 0x03）
  - GET_ERROR_STATUS = **0x13**
  - **SET_POWER_LEVEL = 0x14**（不是 SET_RDO 0x13；标准里没有 SET_RDO）
- 45W 注入应使用 **SET_POWER_LEVEL**:
  - Control: `14 00 <conn> <0.5W功率值> 00 00 00 00`
  - 例 45W = 90 * 0.5W => `14 00 02 5A 00 00 00 00`
  - 无需 MGO 数据。

### 3. 已打通直接 UCSI 命令注入
- 通道组合:
  - WMI (`AcpiTest_MULong`) 写 EC MMIO 的 CTL/MGI/MGO
  - WinRing0 IO 端口写 **0x66 = 0x93** 触发 EC 命令（等价于 ACPI `ECMD(0x93)`）
- 新工具: `pd_ucsi_tool.py`
  - `status` 读当前邮箱
  - `probe 1 2 3` 发 GET_CONNECTOR_STATUS
  - `set45 <conn> [watts]` 发 SET_POWER_LEVEL
  - `ack` 清残留 CMD_COMPLETE
- 实测 probe:
  - Connector 1: len=9，基本无 PD
  - **Connector 2: PD 活动，RDO=0x43051545 => PDO#4, 3.25A（当前合同，约65W）**
  - Connector 3: ERROR（无此连接器）
- 因此目标连接器是 **2**。

### 4. 待执行（需要管理员/UAC）
```
python D:\Desktop\Patch\Patch\PD\pd_ucsi_tool.py set45 2 45
```
- 该命令会向 connector 2 发送 SET_POWER_LEVEL 45W。
- 若成功，CCI 应 CMD_COMPLETE，之后电池/充电电流应下降。
- ⚠️ 当前 UAC 弹窗疑似因策略改为 never 后无法自动批准，需用户手动在管理员 PowerShell 执行。


## 十、文件快速索引

- FINDINGS.md — 机器识别+EC实测数据
- FINDINGS_DSDT.md — DSDT反编译发现+芯片分析
- TOMORROW_PLAN.md — 明日实验步骤
- UNATTENDED_REPORT.txt — 今晚无人值守报告
- TODO_v4_test.md — v4遗留问题说明
