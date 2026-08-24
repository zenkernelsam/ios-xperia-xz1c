# PD HACK 项目 - 完整经验与成果档案（上下文丢失保险）
# =====================================================
# 更新: 2026-08-23 深夜 (v2, 补充UCSI大包与蓝屏分析)
# 机器: 机械革命无界14X (MECHREVO WUJIE14XA), AMD平台, AMI BIOS N.1.06MRO09
# ODM: Uniwill (Project ID 0x1A)
# 充电器: 小米 MDY-15-EL 90W (英集芯IP2726方案, 对笔记本PD输出上限65W)

## ⚡ 快速恢复上下文清单（新会话必读）
1. 本文件 = 所有经验的单一真相源
2. TOMORROW_PLAN.md = 明日实验步骤（放电池到60%再拔插抓148B包）
3. 核心工具 = uniwill_ec.py(读写EC) + ucsi_sniffer_v5.py(安全监听) + pd40_guard.py(功耗守护)
4. 蓝屏教训 = 永不<100ms轮询EC，电源事件后20秒退避
5. 最终目标 = 通过SET_RDO注入45W合同（当前卡点：IO端口扳机需内核驱动）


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
