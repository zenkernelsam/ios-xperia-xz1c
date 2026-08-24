# PD HACK 项目 — Agent 交接文档 (HANDOVER)
# =====================================================
# 生成: 2026-08-24 22:00 | 平台: Windows 11 (机械革命无界14X)
# 用途: 给 DeepSeek Harness 新 agent 的完整交接, 读本文件即可立刻工作

## 0. 任务定义（用户真实目标）
用户想**从笔记本软件层控制小米充电器的输出功率**, 核心诉求:
1. 让充电器"只给 ~45W", 避免 90W/65W 头过载过热断充
2. 解决"充着充着过热断了, 要拔插复活"的问题
3. 真正的控制 = 改 PD 功率合同 (RDO), 而非仅限制笔记本 CPU

**当前已确认的技术结论(别走回头路):**
- 小米 MDY-15-EL 对笔记本 PD 输出上限=65W (5V3A/9V3A/15V3A/20V3.25A)
- PD 报文走 CC 线不进 OS; 充电器内 IP2726 芯片的 I2C 封壳内不可达
- 纯 WMI 轮询 UCSI 邮箱 **抢不过** OS 的 UCSI 驱动(毫秒级 vs 我们25ms/字节)
- 唯一可行路径: **内核驱动直读物理内存** 或 **硬件 MITM 板**
- 需求侧管理(CPU throttle)只能缓解, 不是真控制

## 1. 环境事实（重要!）
- 机器: MECHREVO WUJIE14XA, AMD 平台, ODM=Uniwill (Project ID 0x1A)
- 充电器: 小米 MDY-15-EL 90W (英集芯IP2726同族, 对笔记本65W)
- 电池: 4S 串联, 当前 69% 电量 (满充锁定 16443mV ÷ 4 = 4111mV/节, 长寿模式)
- **⚠️ 蓝屏红线**: 曾两次 DRIVER_POWER_STATE_FAILURE(0x9F)!
  元凶=20-50ms 高频轮询 EC + 同时拔插充电器
  => 铁律: EC 轮询间隔 ≥250ms, 电源事件后 5-20 秒内零访问

## 2. 已打通的通道与工具（全部可用, 已实测）

### A. WMI→EC 寄存器 (唯一已验证的读写通道, 需管理员)
- WMI: root/wmi AcpiTest_MULong.GetSetULong
- 打包: [0:16]=地址 [16:32]=数据 [32:48]=操作(0x0100读/0) [48:64]=0
- 返回低8位, 0xFEFEFEFE=失败
- 工具: `uniwill_ec.py` (status/monitor/read/threshold/profile/priority)

### B. UCSI 邮箱 (EC RAM 物理地址, 监听/注入点)
```
0x0EA0 UVER(16bit)  0x0EA4 CCI(32bit)  0x0EA8 CTL(64bit)
0x0EB0 MGI(128bit)  0x0EC0+ MGO(最多148B, GET_CONNECTOR_STATUS应答)
CCI: bit31=CMD_CMPL bit29=ACK_CMPL bit30=ERROR bits15:8=len bits6:1=连接器号
```
- 工具: `ucsi_sniffer_v5.py`(安全250ms+退避) / `v6`(0.5s突袭) / `v7`
- 命令码: 0x03=GET_CONNECTOR_STATUS(应答含RDO) 0x04=GET_CONNECTOR_ERROR
  0x0C=GET_CABLE_PROPERTY 0x13=SET_RDO★(45W注入入口)
- 提交链路(从SSDT_16反编译): OS→_DSM(UUID 6f8398c2...)→复制CTL/MGO→ECMD(0x93)

### C. 内核驱动 (今日最新进展! 已加载成功)
- 已从 FanControl 的 LibreHardwareMonitorLib.dll 解压出:
  `winring0/WinRing0x64.sys` (签名有效, 已作为服务 WinRing0_1_2_0 加载 RUNNING!)
- `winring0_mem.py` 已验证驱动版本读取出 1.2.0.5 ✓
- **⚠️ 卡点**: IOCTL_OLS_READ_MEMORY(0x841) 读物理内存返回错误87(参数无效)
  已试 10 种输入布局全失败 (u64/u32地址, 各种头长, 页对齐, 4096大小)
  => 这是**下一步的核心突破口**, 见下方作战计划

## 3. 当前卡点与下一步作战计划

### 卡点: WinRing0 READ_MEMORY IOCTL 结构
- 驱动: `winring0\WinRing0x64.sys` 服务名 `WinRing0_1_2_0`
- IOCTL: CTL_CODE(40000, 0x841, METHOD_BUFFERED=0, FILE_READ_ACCESS=1) = 0x9C4020D0? 需重算
  (注意: 正确值 = (40000<<16)|(1<<14)|(0x841<<2)|0, 我之前的 CTL_CODE 可能算错!)
- **下一步候选 (按优先级):**
  1. 重新核对 CTL_CODE 计算: (40000 << 16) | (1 << 14) | (0x841 << 2) = 0x9C4020D0
     我当前代码可能用了错位 (用了 function<<2 而不是 <<2? 需验证)
  2. 参考 LHM 源码 Ring0.cs 的 IOCTL_OLS_READ_MEMORY 实际常量值
  3. 尝试 inpoutx64.sys (也已解压, 同样签名检查) —— 它有 READ_IO_PORT_BYTE
     可直接读 IO 端口(如果 UCSI 邮箱也可通过 IO 端口访问而不是 MMIO)
  4. 直接读 EC IO 端口 62h/66h (ACPI EC 标准端口), 绕过 MMIO

### 若物理内存直读成功:
- 抢在 OS 前读 MGO(0xFED50EC0) → 抓 148B GET_CONNECTOR_STATUS 应答
- 解码 RDO 得到当前合同格式
- 构造 45W RDO (20V@2250mA 或 15V@3000mA), 写入 MGI + 触发
- 提交需 ECMD(0x93) —— 这个走 EC 命令端口, 用驱动写 IO 端口可触发

### 若内核驱动路线受阻:
- 硬件 MITM 板: RP2040 + FUSB302 (~¥80), 已有 pd_mitm_tool.py 上位机框架
- 或接受现实: 用 pd40_guard.py 需求侧管理 (非真控制, 但能防过热)

## 4. 文件清单 (D:\Desktop\Patch\Patch\PD\)
```
核心工具:
  uniwill_ec.py         EC读写 (status/monitor/threshold/profile/priority)
  ucsi_sniffer_v5.py    安全邮箱监听 (250ms+退避, 实测零事故)
  ucsi_sniffer_v6.py    0.5s突袭抓取版
  ucsi_sniffer_v7.py    事件突袭+静默版
  winring0_mem.py       物理内存读 (IOCTL 0x841, 卡在87)
  winring0_mem2.py      修正版 (页对齐读取)
  winring0_probe.py     批量布局测试 (10种组合)
  pd40_guard.py         CPU功耗守护 (apply/run/restore)
  pd_watchdog.py        Windows电源事件监控
  pd_battery_query.py   电池IOCTL读取(本机不适用)
  pd_mitm_tool.py       硬件MITM上位机框架(模拟模式可用)
  ec_hexdump.py         EC RAM任意区dump

ACPI反编译(已完成):
  dsdt.dsl              主表 (364KB)
  ssdt_src/*.dsl        20张SSDT
  SSDT_16 = CPMUCSI表 (UBTC设备完整实现, UCSI邮箱字段定义在此!)
  iasl.exe              反编译器

驱动资源(已解压):
  winring0/WinRing0x64.sys   (签名有效, 服务已加载)
  winring0/inpoutx64.sys     (备选IO端口驱动)
  winring0/inpout32.sys

实验数据:
  v5_capture.csv / v6_capture.csv / v7_capture.csv  拔插捕获
  ec_monitor.csv        EC状态采样
  profile_power_result.txt  三档策略功率对比
  UNATTENDED_REPORT.txt    无人值守报告

文档:
  EXPERIENCE_ARCHIVE.md  全部经验的单一真相源(务必先读!)
  FINDINGS.md            机器识别+EC实测
  FINDINGS_DSDT.md       DSDT反编译+芯片分析+UCSI协议
  TOMORROW_PLAN.md       60%电量冷启动计划
  README.md / next_steps.md

辅助脚本:
  run_v6_admin.ps1 / run_v7_admin.ps1  提权启动捕获器
  unplug_reminder.ps1   弹窗提醒用户拔插充电器(无需管理员!)
  install_winring0.ps1  安装加载WinRing0驱动
  cleanup.ps1 / stop_all.ps1  进程清理
  reflect_*.ps1 / find_*.ps1 / extract_drivers.py  逆向辅助
```

## 5. 给新 agent 的立刻行动清单
1. 读 `EXPERIENCE_ARCHIVE.md` (最重要)
2. 检查 WinRing0 服务还在不在: `sc query WinRing0_1_2_0`
3. **重算并验证 IOCTL_READ_MEMORY 的 CTL_CODE 值** (见作战计划)
   - 正确: CTL_CODE(40000, 0x841, 0, 1) = (40000<<16)|(1<<14)|(0x841<<2)|0
   - 我代码里可能用了错误的函数码偏移, 先打印实际值确认
4. 若 IOCTL 通了 → 读 0xFED50000 页 → 提 UCSI 数据 → 设计 RDO 注入
5. 若仍 87 → 试 inpoutx64.sys 读 IO 端口 62h/66h (EC标准端口)
6. 任何 EC 访问: ≥250ms 间隔, 电源事件后退避 (防蓝屏!)

## 6. 安全铁律 (违反=蓝屏/可能损坏)
- ❌ 永不 <100ms 轮询 EC
- ❌ 电源事件(拔插)后 5 秒内碰 UCSI 区
- ✅ 所有写操作前读原值, 可回滚
- ✅ 写敏感寄存器前先置 0x0741 bit0=1 (ENABLE_MANUAL_CTRL)
- 注: 用户机器上可能有另一个 AI 会话并发操作, 注意进程互杀

## 7. 用户偏好
- 中文交流
- 喜欢冒险/尝试新方法 ("我们最爱玩patch了")
- 上次被打断说"别太早放弃", 所以要给足尝试次数再下结论
- 电池当前 69%, 拔插实验的最佳电量(60-75%会认真协商)
