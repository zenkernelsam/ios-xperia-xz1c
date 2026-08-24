# PD HACK 项目 — Linux 阶段 Agent 交接文档 (HANDOVER_LINUX)
# =============================================================
# 生成: 2026-08-24 | 平台: Windows -> 即将重启到 Linux (Ubuntu 22.04 Live/安装)
# 用途: 给 Linux 上的 DeepSeek Harness 新 agent 的完整交接
# 读本文件即可立刻理解任务、已有成果、下一步 Linux 探测计划

## 0. 任务定义（用户真实目标）
用户想在机械革命无界14X (MECHREVO WUJIE14XA, AMD Ryzen 7 8845HS, ODM=Uniwill, Project ID 0x1A) 上，
让小米 MDY-15-EL 充电器（对笔记本 PD 上限 65W）**只输出约 45W**。

真正控制 = 修改 PD 功率合同 (RDO)，**不是** CPU throttle。
同时解决“充电过热断充、拔插复活”问题（充电头 IP2726 NTC 过温保护触发）。

当前结论：Windows 软件层已确认无法通过 UCSI 标准命令改 PD 合同。
Linux 阶段的核心希望 = **直接访问 I2C 上的 PD/TCPC 芯片，绕过 EC 修改 RDO**。

## 1. 环境事实（重要）
- 机器: MECHREVO WUJIE14XA, AMD Ryzen 7 8845HS w/ Radeon 780M
- ODM: Uniwill (Project ID 0x1A)
- 充电器: 小米 MDY-15-EL 90W (对笔记本 PD 上限 65W, 5V3A/9V3A/15V3A/20V3.25A)
- 充电头协议IC: 英集芯 IP2726 同族; 过热会触发 NTC OTP 锁存断充, 拔插复活
- Windows 下电池电量/状态随时变化; 用户有 Type-C 功率计可实时观察
- 用户会重启到 Linux 并运行 DeepSeek Harness; 本文件放在原 Windows 项目目录

## 2. 已确认的技术事实（别走回头路）
1. PD 报文走 CC 线，不进 OS；充电头 IP2726 的 I2C 在壳内不可达。
2. UCSI 邮箱物理地址在 EC RAM:
   - 0x0EA0 UVER(16bit)
   - 0x0EA4 CCI(32bit)
   - 0x0EA8 CTL(64bit)
   - 0x0EB0 MGI(128bit, EC→OS 应答)
   - 0x0EC0 MGO(128bit, OS→EC 命令数据)
   - 注意: 本项目早期文档曾把 MGI/MGO 方向写反，以 SSDT_16 和实测为准:
     **MGI=应答, MGO=命令数据**
3. Windows 下已打通:
   - WMI→EC MMIO 读写 (AcpiTest_MULong, 需管理员)
   - WinRing0 IO 端口读写
   - 直接 UCSI 命令注入: WMI 写 CTL/MGO + WinRing0 写 IO 0x66=0x93 触发 EC
4. 标准 UCSI 命令码（已实测纠正）:
   - GET_CONNECTOR_STATUS = 0x12
   - GET_ERROR_STATUS = 0x13
   - SET_POWER_LEVEL = 0x14
   - GET_PDOS = 0x10, GET_CABLE_PROPERTY = 0x11
   - 新命令 SET_PDOS=0x1D, READ_POWER_LEVEL=0x1E 也试过
5. **这台 EC 对 SET_POWER_LEVEL (0x14) 返回 NOT_SUPPORTED**
   - 也试过 0x1D/0x1E/0x22，全部 NOT_SUPPORTED
   - 微软 HLK 文档: UCSI v1.1 不支持 SET_POWER_LEVEL 是正常的，可忽略
   - 本机 UVER=0x0001，属于 UCSI 1.x
6. 充电器所在连接器 = **Connector 2**
   - GET_CONNECTOR_STATUS 实测: Connector 1 无 PD, Connector 2 PD 活动, Connector 3 ERROR
   - 当前 RDO = 0x43051545 => PDO#4 @3.25A（约65W）
7. WinRing0 物理内存直读在此驱动上不可用于高地址:
   - IOCTL_OLS_READ_MEMORY = 0x9C406104
   - 输入结构是 `Address(8)+UnitSize(4)+Count(4)` 共16字节
   - 但驱动未编译 _PHYSICAL_MEMORY_SUPPORT，只允许 0xC0000~0xFFFFF
   - 所以 0xFED50000 读不了；这不影响 Linux 阶段

## 3. Windows 阶段已做的事 / 工具（供参考）
项目目录: `D:\Desktop\Patch\Patch\PD\`，Linux 下通常挂载在:
- `~/桌面/Patch/Patch/PD/`
- 或 `/media/<user>/.../PD/`
请先找到该目录。

关键文件:
- `HANDOVER.md` — Windows 阶段交接
- `EXPERIENCE_ARCHIVE.md` — 全部经验单一真相源
- `FINDINGS_DSDT.md` — DSDT/SSDT 反编译发现
- `pd_ucsi_tool.py` — Windows 下直接 UCSI 命令注入工具
- `uniwill_ec.py` — WMI→EC 读写工具
- `ryzenadj/` — RyzenAdj Windows 版（限 APU 功耗，非目标方案）
- `winring0/` — WinRing0 驱动资源
- `ssdt_src/*.dsl` — 反编译 ACPI 表
- `IP2726.html/pdf` — 充电头协议IC手册

Windows 下已确认:
- ADPT 寄存器 (0x049F bits3-6) 可写，改低会降低充电电流，但不能真正限制充电器输出上限
- RyzenAdj 可限 APU 功耗，但那是需求侧，不是用户要的“充电器 45W”
- 所有测试改动已还原（ADPT=1, RyzenAdj=35/40/35, CPU=100%, 充电阈值=100%）

## 4. Linux 阶段主攻方向（按优先级）

### A. 寻找并直接访问 PD/TCPC 芯片（最大机会）
怀疑这颗 AMD 平台的 USB-C PD 控制器可能是一颗独立 TCPC，挂在 I2C 上。
ACPI SSDT_07 里有多个 I2C 控制器映射，例如:
- "I2C1", 0x93, 0x94, ..., 0xFED81E4C, 0xFEDC3000
- 这些可能是 AMD CPM I2C，也可能包含 PD 芯片

在 Linux 下执行:
```bash
# 1. 看内核是否识别 Type-C / UCSI / TCPC
dmesg | grep -i -E 'typec|ucsi|tcpci|fusb|parade|richtek|tps|ccg|usbpd'

# 2. 列出 I2C 总线
i2cdetect -l

# 3. 扫描每条 I2C 总线上的设备（需要 root）
for bus in /dev/i2c-*; do
  echo "=== $bus ==="
  i2cdetect -y -r "${bus##*/i2c-}"
done

# 4. 看 typec 类设备
ls -l /sys/class/typec/
ls -l /sys/bus/typec/devices/

# 5. 看 I2C 设备名称
find /sys/bus/i2c/devices/ -maxdepth 2 -name name -exec sh -c 'echo "$1: $(cat "$1")"' _ {} \;
```

如果找到类似 `fusb302`, `tps6598x`, `tcpci`, `parade`, `rt1711`, `ccgx`, `stm32g0` 等设备:
- 先记录设备地址和驱动
- 尝试读取芯片寄存器/版本
- 搜索该芯片手册，找到 Sink 侧 RDO/PDO 控制寄存器
- 目标是直接向 PD 芯片写入新的 RDO（例如 20V@2.25A=45W），绕过 EC

### B. 使用 Linux UCSI debugfs 再次确认/尝试
如果内核有 UCSI debugfs:
```bash
ls /sys/kernel/debug/ucsi/
# 查看支持的命令格式
cat /sys/kernel/debug/ucsi/*/command 2>/dev/null
# 发送 SET_POWER_LEVEL (0x14) 到 connector 2
echo 0x14 > /sys/kernel/debug/ucsi/0/command
```
预期大概率仍是 NOT_SUPPORTED，但值得确认。

### C. 检查 ACPI / DSDT 在 Linux 下的表现
```bash
# 导出 ACPI 表
sudo cat /sys/firmware/acpi/tables/DSDT > DSDT.dat
sudo cat /sys/firmware/acpi/tables/SSDT* > SSDT.dat
# 或使用 acpidbg / acpixtract / iasl 反编译
```
对比 Windows 已反编译的 `ssdt_src/`，看有没有遗漏的 PD 相关方法。

### D. 如果找不到独立 PD 芯片
- 基本可以判定 PD 控制器完全集成在 EC 内
- 软件层无法真正改 PD 合同
- 最终只能硬件 MITM (RP2040 + FUSB302)

## 5. Linux 下安全注意
- 不要高频读写 EC/ACPI（沿用 Windows 教训：间隔 ≥250ms）
- 拔插充电器前后 5~20 秒内不要访问 UCSI/PD 寄存器
- 写任何 I2C 寄存器前，先读原值并记录，方便回滚
- 如果系统是 Live USB，改动重启即失效，风险较低，但仍要小心
- 用户有功率计，可以让用户配合观察实际功率变化

## 6. 给 Linux Agent 的立刻行动清单
1. 找到项目目录（通常 `~/桌面/Patch/Patch/PD/`）
2. 读 `EXPERIENCE_ARCHIVE.md` 和本文件，建立完整上下文
3. 运行第4节 A 组探测命令，收集 dmesg / i2cdetect / typec 信息
4. 如果发现 PD/TCPC 芯片，研究其寄存器并设计 RDO 注入
5. 把结果写入 `FINDINGS_LINUX.md` 或追加到 `EXPERIENCE_ARCHIVE.md`
6. 向用户汇报进度，不要过早下结论

## 7. 文件索引（Linux 阶段新增建议）
- `FINDINGS_LINUX.md` — Linux 探测结果（尚未创建）
- `HANDOVER_LINUX.md` — 本文件
- 原 Windows 文件全部保留供参考

## 8. 用户偏好
- 中文交流
- 喜欢冒险尝试新方法，给足尝试次数
- 有 Type-C 功率计可实时验证
- 如果 Linux 也确认无解，用户接受硬件 MITM 方案

## 9. 启动对话 Prompt（可直接复制给 Linux 上的 DeepSeek Harness）

```text
你是 PD 充电功率控制项目的 Linux 接手 agent。

【第一步：必读】
1. 先读 ~/桌面/Patch/Patch/PD/HANDOVER_LINUX.md（本文件）
2. 再读 ~/桌面/Patch/Patch/PD/EXPERIENCE_ARCHIVE.md
3. 如有需要再读 FINDINGS_DSDT.md / HANDOVER.md

【任务目标】
用户想在机械革命无界14X（AMD Ryzen 7 8845HS，ODM=Uniwill，Project ID 0x1A）上，
让小米 MDY-15-EL 充电器（对笔记本 PD 上限 65W）只输出约 45W。
真正控制 = 修改 PD 功率合同(RDO)，不是 CPU throttle。
Windows 阶段已确认：UCSI SET_POWER_LEVEL(0x14) 在这台 EC 上返回 NOT_SUPPORTED，
所以 Linux 阶段的核心希望是：找到并直接访问 I2C 上的 PD/TCPC 芯片，绕过 EC 修改 RDO。

【已确认事实（别走回头路）】
- 充电器在 Connector 2，当前 RDO=0x43051545（约65W）
- UCSI 标准命令：GET_CONNECTOR_STATUS=0x12, SET_POWER_LEVEL=0x14（不支持）
- 新命令 SET_PDOS=0x1D / READ_POWER_LEVEL=0x1E 也试过，均 NOT_SUPPORTED
- Windows 下已有直接 UCSI 注入工具 pd_ucsi_tool.py，但无法突破 EC 固件限制

【立即行动】
1. 找到项目目录（通常 ~/桌面/Patch/Patch/PD/）
2. 运行诊断：
   dmesg | grep -i -E 'typec|ucsi|tcpci|fusb|parade|richtek|tps|ccg|usbpd'
   i2cdetect -l
   for bus in /dev/i2c-*; do echo "=== $bus ==="; i2cdetect -y -r "${bus##*/i2c-}"; done
   ls -l /sys/class/typec/
   find /sys/bus/i2c/devices/ -maxdepth 2 -name name -exec sh -c 'echo "$1: $(cat "$1")"' _ {} \;
3. 如果发现 PD/TCPC 芯片（如 fusb302/tps6598x/tcpci/parade/rt1711/ccgx 等），
   记录芯片型号、I2C 地址、驱动、寄存器，并研究如何写入新的 RDO（20V@2.25A=45W）。
4. 尝试 UCSI debugfs：
   ls /sys/kernel/debug/ucsi/
   echo 0x14 > /sys/kernel/debug/ucsi/0/command
5. 把发现写入 ~/桌面/Patch/Patch/PD/FINDINGS_LINUX.md，
   并向用户汇报进度。

【安全铁律】
- 不要高频读写 EC/ACPI，间隔 ≥250ms
- 拔插充电器前后 5~20 秒内不要访问 UCSI/PD 寄存器
- 写任何 I2C 寄存器前先读原值，可回滚
- 用户有 Type-C 功率计，可实时验证

【工作方式】
- 中文交流
- 给足尝试次数再下结论，别太早放弃
- 如果 Linux 也确认无解，用户接受硬件 MITM 方案（RP2040 + FUSB302）
```


