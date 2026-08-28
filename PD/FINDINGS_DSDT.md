# DSDT 反编译关键发现 (iasl 20260408)

## UCSI v3 全量捕获 (22:26-22:35)
- v3窃听器验证: 20ms轮询CCI+CTL可行, EC应答延迟~1.6s, 捕获窗口充足
- 观察到OS周期性GET_CONNECTOR_ERROR(0x04)轮询三个连接器(CN1/2/3)
- 应答len=9 CMD_CMPL出现 => MGO全量突发读逻辑工作正常
- 148B大包未再现(需重协商触发), 但通道已就绪
- **下一步TX实验设计**: SET_RDO注入需先解决IO端口扳机(ECMD 0x93走0xFED50000 MMIO),
  用户态替代路径=监控EC RAM中RFLG类标志位, 或竞态写入(脆)

## 拔插捕获实验 (2026-08-23 22:15, ucsi_sniffer v2)- 抓到完整充电启动曲线: 插入瞬间1.6A涌入 → 2秒阶梯限流 → CV段锁定16443mV
- **长寿模式化学证据**: 16443mV÷4串 = **4111mV/节** (标准应为4200mV)
  => stationary策略真实压低了单节截止电压, 用户"慢充护电池"的选择在硅层生效
- **UCSI 148字节应答实锤**: CCI bits15:8=0x94=148字节完整应答包
  (GET_CONNECTOR_STATUS全量: 含PDO协商结果/线缆状态)
  => 完整PD协商数据确实流经邮箱, 升级窃听器读MGO全量(0x0EC0-0x0F54)即可截获
- CCI位级解码修正: bit29=ACK_COMPLETE(非连接器变更), 连接器号在bits6:1

## IP2726 数据手册分析 (2026-08-23, 本地文档 IP2726.html/PDF)
- 电压控制原理: 协议栈 -> FB脚(5) -> 前级AC-DC误差放大器基准, 纯模拟注入
- I2C模式存在(SDA/SCK=3/4脚)但: 引脚封装在壳内 / 命令集小米定制不公开 / 开壳即毁
- **OTP实锤**(手册L680): NTC脚输出20µA测温, 异常时关断功率路径NMOS => 用户断充现象硅级确认
- **PPS支持确认**(特性列表): PD3.0 PPS = 受电方可自定电压电流!
  => 协议层合法通道存在, 卡点仅在笔记本EC不发PPS请求
  => pd_mitm_tool.py 未来升级方向: MITM板向充电器发 PPS 20V@2A 实现真·充电器限流
- 结论矩阵: 软件直控❌ / 笔记本原生PPS❌(EC不支持) / MITM-PPS✅(需硬件) / 需求侧throttle✅(已运行)

## 充电器身份确认 (2026-08-23)
用户充电器: **小米 MDY-15-EL** (小米15系列90W小布丁出口版, 国行对应MDY-14-EC家族)
- 代工: 辰阳电子 | 协议IC: **英集芯定制** | 功率级: 纳微NV9580+NV9701合封GaN
- **PD输出上限仅65W**: 5V3A/9V3A/15V3A/20V3.25A (90W需小米私有协议, 笔记本拿不到)
- 必须用原装A-to-C线(私有桥接), 第三方线可能只出5V或行为异常
=> 解释: "90W模式压力大"(实际天花板65W) / 小体积高负载易触OTP断充拔插复活
=> 40W守护方案校准: 65×0.75≈48W可用, CPU 75%+stationary≈40-45W, 适配器永不过热

## 架构真相
- PD 控制器 100% 藏在 EC 固件后面, OS 只通过 UCSI-over-ACPI 与其间接对话
- UCSI 邮箱字段 (CCI/MGI/MGO) 物理上位于 **EC RAM 0x0EA0+**, UBTC 设备只是镜像
- 因此: 软件层面**读不到 PD 芯片身份**, 也读不到完整历史报文(OS读后即清空)

## 字段地图 (DSDT Field 块, 与 Uniwill 内核驱动互补)
| 字段 | EC地址 | 说明 |
|---|---|---|
| ADPT | 0x049F bit3-6 (4位) | 适配器功率等级, 实测=1 |
| PDIN | 0x074C 低4位 | "PD输入"指示, 实测=4 |
| GFID | 0x07D2 低5位 | EC固件ID, 本机=0(项目未启用) |
| UVER | 0x0EA0 (16位) | UCSI接口固件版本, 实测=1 |
| CCI0-3 | 0x0EA8 | UCSI状态, 实测0x20000000=连接器变更事件 |
| MGI0-15 | 0x0EB4+ | UCSI消息输入(OS->EC) |
| MGO0-7  | 后续 | UCSI消息输出(EC->OS) |
| APL1/2/4 | 0x0783/84/85 | 平台功耗墙(此项目0=跟随BIOS) |

## PWUP 电源策略逻辑 (DSDT Method)
开机时按 `ADPT` 等级写 CPU 功耗预算:
- ADPT==1: 预算 0xC8=200 (20W? 单位0.1W)
- ADPT==2: 预算 0x50/0x168=360 (不同GFID分支)
=> 证实: **EC 会根据适配器等级自动调整性能释放**, 90W头会被固件限制

## 结论: "读PD厂商信息+hex编号+上网查芯片" 在此机不可行
1. EC RAM 无芯片ID字符串 (0x0F60-0x0FFF/0x0880 区域已扫)
2. GFID=0, 无法反查EC固件版本分支
3. PD芯片身份只能通过: 拆充电头看丝印 / 搜充电头型号拆解 / 外接PD分析器抓VDM
4. 即便知道PD芯片型号, 笔记本也无法直接与充电头PD芯片对话(EC代理墙存在)

## 真正有用的软件侧能力 (已全部打通)
- EC 充电策略/阈值/优先级控制 (uniwill_ec.py)
- CPU 功耗封顶 (pd40_guard.py) — 与PWUP逻辑同一杠杆, 更细粒度
- 断充异常监控 (BAT_ALERT 0x0494)

## 2026-08-24 新进展（纠正旧结论）
- **WinRing0 物理内存直读此驱动不可行**：OlsIoctl.h 正确结构是 `Address(8)+UnitSize(4)+Count(4)`，InputBufferLength=16；但当前驱动未编译 `_PHYSICAL_MEMORY_SUPPORT`，只允许 0xC0000-0xFFFFF，读 0xFED50000 报 87。
- **UCSI 标准命令码纠正**：
  - GET_CONNECTOR_STATUS = **0x12**（不是 0x03）
  - SET_POWER_LEVEL = **0x14**（不是 SET_RDO 0x13）
- **直接命令注入已跑通**：WMI 写 CTL + WinRing0 写 IO 0x66=0x93 触发。
- **目标连接器 = 2**：GET_CONNECTOR_STATUS 实测 connector 2 为 PD 活动，RDO=0x43051545（PDO#4 @3.25A，约65W）。
- 工具：`pd_ucsi_tool.py`（status/probe/set45/ack）。
- 下一步：管理员执行 `python pd_ucsi_tool.py set45 2 45`。

