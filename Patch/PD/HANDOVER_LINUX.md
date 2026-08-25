# PD HACK 项目 — Linux 阶段 Agent 交接文档 (HANDOVER_LINUX)
# =============================================================
# 生成: 2026-08-24 | 平台: Windows -> 即将重启到 Linux (Ubuntu 22.04 Live/安装)
# 用途: 给 Linux 上的 DeepSeek Harness 新 agent 的完整交接
# 读本文件即可立刻理解任务、已有成果、下一步 Linux 探测计划

## 0. 任务定义（用户真实目标）
用户想在机械革命无界14X (MECHREVO WUJIE14XA, AMD Ryzen 7 8845HS, ODM=Uniwill, Project ID 0x1A) 上，
让小米 MDY-15-EL 充电器（对笔记本 PD 上限 65W）**只输出约 45W**。

**2026-08-25 晚 实测修正（结论性，见 FINDINGS_LINUX.md 第九节）**:
- 早前"0x0834 充电电流直控"的乐观判断【已被实测证伪】：
  0x0834 直写 ~2s 被固件覆盖；hold 循环导致 0↔1250mA 电流振荡。
- **真正有效的软件杠杆 = 充电电压 0x0522/0x0836 压到包电压以下** → 干净停充/恢复。
- 已落地 `charge_power_guard.py`（总功率估算充电守护，不碰 CPU）：估算总功率超上限即停充。
- 用户明确需求: "不想对cpu做任何设置，改变的只有充电头的电流"

真正控制 = 充电电压杠杆（停充/恢复），**不是** CPU throttle，也不是 0x0834 直写。
同时解决“充电过热断充、拔插复活”问题（充电头 IP2726 NTC 过温保护触发）。

当前结论（2026-08-25 晚修正）：
- UCSI 标准命令改 PD 合同：Windows/Linux 均 NOT_SUPPORTED，此路关闭。
- 充电电流 0x0834 直写：被固件 ~1s 覆盖，此路关闭。
- **充电电压 0x0522/0x0836 压到包电压以下：干净停充/恢复，已验证可行**（唯一不碰 CPU 的软件杠杆）。
- 落地工具 = `charge_power_guard.py`（`sudo python3 charge_power_guard.py`，--dry-run 只监控）。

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
   - IOCTL 值有过多个版本（0x841 / 0x9C4020D0 / 0x9C406104），最终因驱动未编译
     _PHYSICAL_MEMORY_SUPPORT 而无法读 0xFED50000
   - 这不影响 Linux 阶段（Linux 用 /dev/mem 或 i2ec_rw.py）

## 3. Windows 阶段已做的事 / 工具（供参考）
项目目录: `D:\Desktop\Patch\Patch\PD\`，Linux 下通常挂载在:
- `~/桌面/Patch/Patch/PD/`（按你的实际挂载路径为准）
- 或 `/media/<user>/.../PD/`
- 或 Windows 分区直接挂载

请先 `find / -name "HANDOVER_LINUX.md" 2>/dev/null` 定位。

关键文件:
- `HANDOVER.md` — Windows 阶段交接
- `EXPERIENCE_ARCHIVE.md` — 全部经验单一真相源（含0x0834发现）
- `FINDINGS_DSDT.md` — DSDT/SSDT 反编译发现
- `FINDINGS_LINUX.md` — Linux 阶段探测结果（已存在，含I2C扫描结论）
- `HANDOVER_LINUX.md` — 本文件
- `charge_current_limit.sh` — ★ 新脚本：一键读/写0x0834充电电流（Linux侧用）
- `clone_repos.bat` / `clone_ec_reverse.bat` — 外部仓库克隆脚本（Windows侧）

⚠️ **关于 `src/` 目录（重要！）**:
`src/` 下是三个外部克隆仓库，**没有提交到 git**（已加入 .gitignore）。
本仓库 clone 下来后 `src/` 是空的，Linux 上需要自己重新 clone：
```bash
cd <项目目录>/src
git clone --depth 1 https://github.com/minortex/ec_reverse.git
git clone --depth 1 https://github.com/minortex/mech-forza-control.git
git clone --depth 1 https://github.com/LongSang01/wujie14X-Linux-Driver.git
```
其中 **ec_reverse 是必须的**（含 tools/i2ec_rw.py 和 tools/ec_registers.tsv），
另外两个只需审阅文档时用到。
- `src/ec_reverse/tools/i2ec_rw.py` — ★ I2EC 读写工具（充电电流直控的核心）
- `src/ec_reverse/tools/ec_registers.tsv` — ★ EC寄存器符号表（0x0834来源）
- `uniwill_ec.py` — Windows WMI→EC 读写工具
- `winring0/` — WinRing0 驱动资源
- `ssdt_src/*.dsl` — 反编译 ACPI 表
- `IP2726.html/pdf` — 充电头协议IC手册

Windows 下已确认:
- ADPT 寄存器 (0x049F bits3-6) 可写，改低会降低充电电流，但不能真正限制充电器输出上限
- UCSI SET_POWER_LEVEL/GET_PDOS 等命令全部被 EC 拒绝（NOT_SUPPORTED）
- RyzenAdj 可限 APU 功耗，但那是需求侧，不是用户要的
- 所有测试改动已还原

## 4. Linux 阶段主攻方向（按优先级）

### ⭐⭐⭐ 0. 充电电流直控（已证伪！勿走此路）
> ⚠️ **2026-08-25 晚实测推翻**：0x0834 直写 ~2s 被固件覆盖，hold 循环导致电流振荡。
> 真正可行的杠杆是【充电电压 0x0522/0x0836 压到包电压以下】→ 见 `charge_power_guard.py`
> 和 FINDINGS_LINUX.md 第九节。本节保留作历史记录，**不要再按本节操作**。

**（历史）2026-08-25 曾误判为突破：EC[0x0834-35] = queued_charge_current 可以直接限制充电电流**

来源: `src/ec_reverse/tools/ec_registers.tsv`（EC固件二进制逆向出的159个符号化寄存器）

```
EC[0x0834-0x0835]: queued_charge_current (R/W)
  → SMBus Smart Battery Charger ChargingCurrent (command 0x14)
  → uint16 little-endian, 单位 mA
  → 写入此值 = EC 通过 SMBus 直接告诉主板充电IC限制给电池的电流
  → 这是【唯一】直接控制充电电流、且【不碰CPU】的寄存器！

EC[0x0836-0x0837]: queued_charge_voltage (R/W)
  ← 从 EC[0x0522:0x0523] 复制
  → SMBus ChargingVoltage (command 0x15), uint16 LE, mV

EC[0x0832]: charger_command_retry_flags
  bit0=1 → 请求重发 ChargingCurrent
  bit1=1 → 请求重发 ChargingVoltage

EC[0x0833]: charger_command_active_flags (SMBus worker 消费)

工作流:
  1. 写 EC[0x0834:35] = 目标充电电流(mA, uint16 LE)
  2. 置 EC[0x0832].bit0 = 1 (请求 ChargingCurrent 重发)
  3. EC 的 SMBus worker 自动发送给充电IC → 电流被硬件限制
```

**⚠️ 访问障碍**: `0x0834` 在 `0x0800` 以上, 超出 WMI/ACPI(ECRW)可写的 `0x0000-0x07FF`!
**✅ 解决**: ec_reverse 提供 `tools/i2ec_rw.py`, 通过 ITE I2EC 端口 0x681-0x683 访问完整16位EC空间

```bash
cd src/ec_reverse
# 1. 读当前充电电流 (安全只读)
sudo python3 tools/i2ec_rw.py read 0x0834
sudo python3 tools/i2ec_rw.py read 0x0835

# 2. 写入 1500mA 限制 (uint16 LE: 0xDC 0x05 = 0x05DC = 1500)
sudo python3 tools/i2ec_rw.py write 0x0834 0xDC --allow-write --confirm I_UNDERSTAND_I2EC_WRITES
sudo python3 tools/i2ec_rw.py write 0x0835 0x05 --allow-write --confirm I_UNDERSTAND_I2EC_WRITES

# 3. 触发重发给充电IC
sudo python3 tools/i2ec_rw.py write 0x0832 0x01 --allow-write --confirm I_UNDERSTAND_I2EC_WRITES

# 4. 验证: 监控充电电流应降到 ≤1500mA
watch -n1 cat /sys/class/power_supply/BAT0/current_now
```

**45W换算**: 目标总输入45W → 充电支路预算 ≈ 45W - 系统功耗(~15W idle) ≈ 30W
  电池电压16V, 充电效率~90% → 充电电流上限 ≈ 30W/16V ≈ 1800mA → 安全设1500mA

**一键脚本（已准备好）**: `charge_current_limit.sh`
```bash
sudo bash charge_current_limit.sh status        # 读当前0x0834电流/电压/功率
sudo bash charge_current_limit.sh limit 1500    # 限制充电电流1500mA
sudo bash charge_current_limit.sh restore       # 恢复原值
```

**⚠️ I2EC 读-写模式警告（重要！已确认 i2ec_rw.py 源码细节）**:

`tools/i2ec_rw.py` 的 `write` 命令在写入前【会自动】执行以下检查:
```python
control = i2ec.read(0x200D)          # SPCTRL1
if control & 0x03 != 0x03:           # bit1:0 必须 = 11
    raise RuntimeError("EC does not report I2EC read-write mode")
```
也就是说:
- **如果 `0x200D & 0x03 == 0x03`（读-写）→ 写入直接成功**
- **如果 `0x200D & 0x03 == 0x02`（只读）→ write 命令会直接报错退出**
- **如果 `0x200D & 0x03 == 0x00`（禁用）→ 连 read 都可能失败**

- ec_reverse README 指出: stock 镜像初始化表把 I2EC 配置为**读-写**(0x03)
- 但 `43 -> 42` 的 modded 补丁会降为只读(0x02)
- 如果本机是 stock 固件, 大概率是 0x03 读-写, 方案可行

### 🎯 明确执行路径（哪个命令先冲？按这个顺序！）

```bash
cd <项目目录>

# 步骤1【探路·必须先做】: 确认 I2EC 读-写模式
sudo python3 src/ec_reverse/tools/i2ec_rw.py read 0x200D
#   = 0x03 → 继续步骤2
#   = 0x02 → 只读, 写入无望, 报告用户
#   = 0x00 → 禁用, I2EC 不可用, 报告用户

# 步骤2【首选·一键封装】: 直接用 charge_current_limit.sh
#   (脚本已正确处理: 字节序/备份/触发0x0832/回读验证)
sudo bash charge_current_limit.sh status        # 看当前状态
sudo bash charge_current_limit.sh limit 1500    # 限流1500mA
sudo bash charge_current_limit.sh restore       # 恢复原值

# 步骤3【仅调试时】: 才用原始 i2ec_rw.py 单字节操作
#   场景: 脚本报错需要定位 / 需要 dump 连续地址 / 需要读其他寄存器
sudo python3 src/ec_reverse/tools/i2ec_rw.py dump 0x0830 8   # 看周边寄存器
```

**为什么优先用 charge_current_limit.sh 而不是直接 i2ec_rw.py write?**
1. 脚本自动读原值备份（可 restore 回滚）
2. 脚本自动处理 uint16 LE 字节序（1500 = lo 0xDC + hi 0x05, 手动易错）
3. 脚本自动触发 0x0832 重发 + 回读验证 + 被覆盖时的应对提示
4. 原始 i2ec_rw.py write 需要你手动算字节序、手动触发、手动验证

### A. 【已排除】寻找独立 PD/TCPC 芯片（旧方向，勿重复）
⚠️ 此方向在 FINDINGS_LINUX.md 已完整做过并确认失败：
- 全机 20 条 I2C 总线扫描完毕，唯一的 I2C 客户端是触摸板 HID
- 没有独立 TCPC（fusb302/tps6598x/tcpci/parade/rt1711/ccgx 全部未发现）
- PD 控制器 100% 封装在 EC 固件内
- **无需再重复 i2cdetect 扫描**，除非换内核后想再确认一次

### B. 使用 Linux UCSI debugfs 再次确认/尝试（低优先级）
⚠️ FINDINGS_LINUX.md 已确认本机内核(6.8.0-136)【没有】UCSI debugfs，直接跳过。
```bash
ls /sys/kernel/debug/ucsi/
# 预期: 不存在
```

### C. 检查 ACPI / DSDT 在 Linux 下的表现（可选）
Windows 侧已完整反编译了 DSDT + 20张SSDT（`ssdt_src/*.dsl`），无需重复。
Linux 侧若想对比，可：
```bash
sudo cat /sys/firmware/acpi/tables/DSDT > DSDT.dat
```
但 Windows 反编译结果已足够，PD 相关逻辑在 SSDT_16(CPMUCSI) 已查明。

### D. 如果 0x0834 写入被 EC 覆盖（需要应对的预期）
- EC 每秒会重新计算充电策略并可能覆盖 0x0834
- 如果写完几秒后又被覆盖回原值，需要常驻脚本每 1-2 秒重复写入
- 或者用 w568w 的 0x07C3=0x04 技巧触发 EC 接受新值（见 EXPERIENCE_ARCHIVE）
- 若 0x0834 确实无法保持，最后兜底仍是硬件 MITM (RP2040 + FUSB302)

## 5. Linux 下安全注意
- 不要高频读写 EC/ACPI（沿用 Windows 教训：间隔 ≥250ms）
- 拔插充电器前后 5~20 秒内不要访问 UCSI/PD 寄存器
- 写任何寄存器前，先读原值并记录，方便回滚
- i2ec_rw.py 一次只运行一个实例（I2EC 事务不可并发）
- 如果系统是 Live USB，改动重启即失效，风险较低，但仍要小心
- 用户有 Type-C 功率计，可以实时验证

## 6. 给 Linux Agent 的立刻行动清单（按顺序！）
1. 找到项目目录：`find / -name "HANDOVER_LINUX.md" 2>/dev/null`
2. 读本文件 + `EXPERIENCE_ARCHIVE.md` + `FINDINGS_LINUX.md`（重点读第九节实测结论）
3. **【探路】** `sudo python3 src/ec_reverse/tools/i2ec_rw.py read 0x200D` 检查 I2EC 模式
   - 0x03=读-写 → 继续；0x02=只读 → 报告用户；0x00=禁用 → 报告用户
4. **【主攻】** 直接跑守护：`sudo python3 charge_power_guard.py --dry-run` 先看监控
   （dry-run 只读不写，确认总功率估算正常后再去掉 --dry-run 实际守护）
5. 观察 `watch -n1 cat /sys/class/power_supply/BAT0/current_now` 配合用户功率计验证效果
6. 用 `--limit-watts` / `--idle-watts` / `--scale-watts` 按功率计读数校准模型
7. 把结果写回 `FINDINGS_LINUX.md`，向用户汇报

## 7. 文件索引（Linux 阶段）
- `FINDINGS_LINUX.md` — Linux 探测结果（第九节含 2026-08-25 晚实测 + 受控负载实验结论）
- `HANDOVER_LINUX.md` — 本文件
- `charge_power_guard.py` — ★ 总功率估算充电守护（电压杠杆停充/恢复，不碰CPU）
- `lever_load_test.py` — ★ 受控实验脚本（自动 CPU 负载循环，对比各 EC 杠杆）
- `charge_current_limit.sh` — 已废弃（0x0834 直写被固件覆盖，勿用）
- `src/ec_reverse/` — ★ EC逆向仓库（i2ec_rw.py + ec_registers.tsv）
- `HANDOVER_WINDOWS.md` — ★ Windows 侧接手文档（电压杠杆复现配方）
- `charge_power_guard_win.py` — Windows probe/杠杆/守护（ACPIDriver 路径，待 Windows 实测）
- 原 Windows 文件全部保留供参考

## 8. 用户偏好
- 中文交流
- 喜欢冒险尝试新方法，给足尝试次数
- 有 Type-C 功率计可实时验证
- **明确要求: 不碰CPU任何设置，只改变充电头的电流（=功耗）**
- 电压杠杆方案已验证可行；若仍不够，用户接受硬件 MITM 方案

## 9. 启动对话 Prompt（可直接复制给 Linux 上的 DeepSeek Harness）

```text
你是 PD 充电功率控制项目的 Linux 接手 agent。

【第一步：必读】
1. 先读 HANDOVER_LINUX.md（用 find / -name "HANDOVER_LINUX.md" 定位）
2. 再读 FINDINGS_LINUX.md 第九节（含 2026-08-25 晚实测结论：0x0834 已证伪、电压杠杆可行）
3. 再读 EXPERIENCE_ARCHIVE.md（历史档案，注意其中 0x0834 乐观判断已被实测推翻）

【任务目标（2026-08-25晚更新）】
用户想在机械革命无界14X（AMD 8845HS，ODM=Uniwill）上，
让小米 MDY-15-EL 充电器（PD上限65W）只输出约45W。
用户明确要求：【不碰CPU任何设置，只改变充电头的电流】。

【核心方案：充电电压杠杆 + 总功率守护（已验证可行）】
- 充电头输出 = 系统功耗 + 电池充电功率。
- 充电电压 EC[0x0522/0x0836] 压到包电压以下 → 充电电流归零（干净停充）；恢复电压即重新充电。
- 落地工具：charge_power_guard.py（估算总功率超上限即停充，低于上限-滞回恢复）。
- 用法：sudo python3 charge_power_guard.py --dry-run 先监控；去掉 --dry-run 实际守护。
- 校准：--idle-watts / --scale-watts 按 Type-C 功率计读数调整。

【已排除的旧方向（别重复，均已实测）】
- UCSI SET_POWER_LEVEL/GET_PDOS 等 → EC 全部 NOT_SUPPORTED（已实测）
- 独立 TCPC 芯片 → 全机20条I2C总线扫描无果（已实测）
- UCSI debugfs → 本机内核没有该节点（已实测）
- 充电电流 0x0834 直写 → 被固件 ~1s 覆盖/hold 振荡（已实测，勿用）
- 充电上限 0x07B9 停充 → 需 0x07C3 触发序列+固件 bug，不生效（已实测）

【立即行动（按顺序，不要跳步）】
1. find / -name "HANDOVER_LINUX.md" 2>/dev/null 定位项目目录
2. 【克隆外部仓库】src/ 未提交到 git, 需要自己 clone（ec_reverse 是必须的）:
   cd <项目目录>/src
   git clone --depth 1 https://github.com/minortex/ec_reverse.git
   cd ..
   （若 src 不存在, 先 mkdir src; 若已 clone 过可跳过）
3. 确认 src/ec_reverse/tools/i2ec_rw.py 存在
4. 【探路】sudo python3 src/ec_reverse/tools/i2ec_rw.py read 0x200D
   - 检查 I2EC 模式: 0x03=读-写(继续) / 0x02=只读(报告用户) / 0x00=禁用(报告用户)
5. 【主攻】sudo python3 charge_power_guard.py --dry-run  先看监控
   （确认总功率估算正常后，去掉 --dry-run 实际守护）
6. watch -n1 cat /sys/class/power_supply/BAT0/current_now 配合功率计观察实际效果
7. 结果写回 FINDINGS_LINUX.md 并汇报

【安全铁律】
- i2ec_rw.py 的 write 自带 0x200D 读-写检查，不是 0x03 会拒绝写入
- 读写间隔 ≥250ms；i2ec_rw.py 单实例（I2EC事务不可并发）
- 拔插充电器前后5-20秒内不碰EC
- 写任何寄存器前先读原值可回滚（charge_power_guard.py 退出自动恢复电压）
- 用户有Type-C功率计可实时验证

【工作方式】
- 中文交流；给足尝试次数再下结论
- 用户明确不碰CPU；电压杠杆已验证可行；若仍不够，接受硬件MITM方案
```


