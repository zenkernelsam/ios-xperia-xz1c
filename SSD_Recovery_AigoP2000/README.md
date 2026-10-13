# SSD_Recovery — aigo 128G NVMe「开卡」恢复交接文档

> 交接对象：另一台电脑上的 Agent / 我本人。
> 目的：把这块**已锁死为只读的 NVMe SSD** 通过「开卡（量产）」尝试救回。
> 语言：中文为主；命令、提交信息用 ASCII。

---

## 0. 一句话现状（先看这个）

一块 **aigo NVMe SSD P2000 128GB** 在用 Rufus 制作 Ubuntu To Go 时**写入被中途打断**，之后整盘进入 **主控级硬只读锁死**（Windows / WinPE / Linux 全部无法写入，OS 层已无解）。
**当前计划：走「开卡（量产 / MP Tool）」尝试恢复。**
**主控已确认：`HG2283`（宏芯宇 HosinGlobal，实为群联 PS5013 二次开发）——详细方案见 §8。**
**下一步：准备 JMS583 转接板 + HG2283 量产工具，短接 ROM 开卡。**

> 该盘不值钱，**仅供练手**，不追求数据恢复（数据在做 Ubuntu To Go 时本就已清）。

---

## 1. 硬件信息

| 项目 | 值 |
|---|---|
| SSD 型号 | aigo NVMe SSD P2000 128GB |
| 接口 | NVMe（PCIe），512 B 逻辑扇区 |
| 容量 | 128.04 GB |
| 固件版本 (FW Rev) | `APF1M3R1` |
| 序列号 (SN) | `AA000000000000001500` |
| 特点 | 典型白牌贴标廉价盘，主控大概率为低端 DRAM-less（联芸 Maxio / 一芯 Yeestor / 慧荣 SMI 等，**待确认**） |

**手上装备（用于开卡）：**
- **NVMe→USB 硬盘盒**，桥接芯片 **ASMedia ASM2362**（`USB\VID_174C&PID_2362`），10 Gbps，跑 UASP。
- **CH341 TTL 串口模块**（有 3.3V/5V 跳线，**务必拨到 3.3V**）。
- 计划在**迷你主机（Windows）**上做开卡（开机箱插 M.2 很麻烦，所以优先走 USB 方案）。

**⚠️ 不要碰的盘**：同一台机器上还有一块 `/dev/nvme1n1` = **001T SSD 1.02TB**（另一块盘，可能有数据）。**任何 format/开卡操作都不要指向它。**

---

## 2. 故障时间线

1. 用 **Rufus** 制作 Ubuntu To Go，加载 Ubuntu ISO，设置了**持久化分区大小**。
2. 烧录过程中**手动中断停止**。
3. 重新选择持久化分区大小，**重新开始**，Rufus 进入**格式化**阶段。
4. 格式化**进行到中途报 I/O 错误**，此后盘再也写不进。

> 关键怀疑：**写入/格式化中途被打断**，是廉价 NVMe 主控进入「保护性只读 / 固件锁」的经典触发条件。

---

## 3. 诊断证据（已做过的，全部失败）

详细原始输出见同目录 [EVIDENCE.md](./EVIDENCE.md)。

### 3.1 Windows 侧
- `Get-Disk`：`aigo ... IsReadOnly=False, GPT, Online, BusType=USB`，`HealthStatus=Healthy`。
- `diskpart` → `clean`：报错 **1117 ERROR_IO_DEVICE（由于 I/O 设备错误，无法运行此项请求）**。
- 系统事件日志：
  - `disk` **Event 153（警告）**：在**磁盘 1 逻辑块地址 0x0** 处重试 I/O 操作。
  - `disk` **Event 154（错误）**：I/O 操作失败。
  - `UASPStor` **Event 129（警告）**：对设备发出**复位（Reset）**。

### 3.2 WinPE 侧（把 M.2 **直插另一台机主板 M.2 槽**测试）
- `diskpart` → `attributes disk`：
  ```
  当前只读状态: 是
  只读: 否
  ```
- `attributes disk clear readonly` → **无效**。
- **意义**：只读不是来自 Windows 标志位/策略，且**不经过 USB 盒子也一样只读 → 排除 USB 桥接芯片**。

### 3.3 Linux 侧
- `nvme list` 正常识别设备（`/dev/nvme0n1`，aigo 128GB）。
- `sudo nvme format /dev/nvme0n1 -f`：
  ```
  NVMe status: Attempted Write to Read Only Range: The LBA range specified contains read-only blocks(0x182)
  ```
- `sudo nvme sanitize /dev/nvme0 -a 2`：**同样报 0x182**。

### 3.4 结论
**主控 / 固件级硬只读锁死**（NVMe 状态码 `0x182` = Attempted Write to Read Only Range）。
- 非 OS 策略问题；直插 M.2 仍只读 → 与 USB 桥接无关；
- 连最底层的 `nvme format / sanitize` 都被拒 → **OS 层彻底无解**；
- **只剩两条路：保修换新，或「开卡（量产）」。** 本盘不值钱，选**开卡练手**。

---

## 4. 恢复方案：开卡（量产 / MP Tool）

### 4.0 先明确"开卡"是什么
用主控厂商的**量产工具（MP Tool）**重新初始化主控、重扫 NAND、重建 FTL 映射表、重刷固件——相当于给盘"重装固件 + 重建地址表"。

### 4.1 前提：必须先确认主控型号（整个开卡的钥匙）
- **拆开外壳看 PCB 丝印**（首选）：最大那颗芯片 = **主控**（常见丝印如 `MAP1202`、`YS9082HC`、`SM2263XT`、`RTS5765DL` …）；旁边贴的是 **NAND 颗粒**。
- 或 Linux 挖线索：`sudo nvme id-ctrl /dev/nvme0`、`sudo nvme list -v`（不保证有型号，但值得试）。
- **主控型号决定：走哪条进入路径、短接哪两点、用哪套工具。**

### 4.2 两条进入路径
| 路径 | 用什么 | 说明 |
|---|---|---|
| **A. USB 盒子 + 短接进 ROM** | NVMe 盒子 | 最常用；断电短接主控 ROM/BOOT 测试点后上电，主控进 ROM 模式，MP Tool 识别 |
| **B. CH341 TTL 串口** | CH341 + 焊盘 | 部分主控（尤其慧荣 SMI）需要串口发命令/初始化 |

> **重要坑**：**USB 桥接盒（UASP）常常不转发厂商专用命令**，MP Tool 走 USB **可能看不到盘**。
> **若 USB 认不到 → 改用"直插主板 M.2 槽"**（PCIe 直连，工具用 NVMe 驱动直接访问控制器），成功率最高。

### 4.3 CH341 TTL 接线（路径 B）
**交叉接线，只接三根：**

| CH341 TTL | 接到硬盘 UART 焊盘 |
|---|---|
| **TXD** | → **RXD** |
| **RXD** | → **TXD** |
| **GND** | → **GND** |
| VCC / 5V | **不要接！**（盘由 USB 盒子供电，避免双供电） |

- 参数：**115200 8N1**（部分主控波特率不同，认了主控再定）。
- **CH341 的 3.3V/5V 跳线 → 3.3V**（5V 可能烧 UART）。
- 软件：PuTTY / 串口助手。

### 4.4 找焊点（无图纸时）
- **UART**：主控附近或板边常见一排 **3~4 个圆焊盘**（可能标 `TX/RX/GND/3V3`，或 `J1`/`DEBUG`），也可能是 4-pin 空排针。
- **GND 定位**：万用表通断档，找与 **USB 外壳/螺丝孔/大电容负极** 相通的焊盘 = GND；TX/RX 通常紧挨着。
- **ROM 短接点**：主控旁一对小焊盘，常标 `ROM`/`JP`/`BOOT`。
- 实在找不到就试（反正是砖盘）：接 TTL 监听 115200，上电时若吐启动 log，说明 TX/RX 接对了。

### 4.5 工具与平台要求
- **MP Tool 基本都是 Windows 程序（GUI .exe）**，Linux / Wine 跑不了。
- 需要：
  - **管理员**运行；
  - **关杀软 / 关 Windows Defender**（未签名软件会被拦）；
  - 可能需**禁用驱动程序强制签名**；
  - **挑系统版本**：部分老工具要 **Win7 / 32 位**，新工具可能要 Win10/11 64 位；
  - 开卡时盘**不应被 Windows 正常挂载**（无盘符 / ROM 模式反而是对的）。
- **不建议用虚拟机**（透传不了 USB/PCIe 与底层驱动）——用**一台不心疼的物理 Windows 机**。

### 4.6 资源站（找工具/方案）
- **量产吧**：https://club.liangchanba.com/
- 数码之家（bbs.mydigit.cn）、恩山论坛等。

### 4.7 预期与风险
- 盘已砖，**开卡失败 ≈ 维持现状，风险极低**；
- 成败关键：**MP Tool 版本 + NAND 参数要匹配**；
- 补一条判断：先看 `sudo nvme smart-log /dev/nvme0` 的 `critical_warning` / `available_spare` / `media_errors` / `percentage_used`——若 NAND/备用块真坏，开卡也难长期可靠，那就直接放弃换新。

---

## 5. 待办清单（给下一个 Agent）

- [x] ~~拆开硬盘拍主控丝印~~ → **已确认主控 = HG2283**（丝印：`HG2283-N13-31`）。
- [ ] 记录 `sudo nvme id-ctrl /dev/nvme0` 与 `sudo nvme smart-log /dev/nvme0` 输出。
- [ ] 确定**主控型号** → 决定走 **USB 短接** 还是 **CH341 串口**。
- [ ] 去量产吧/数码之家找**匹配主控的 MP Tool**。
- [ ] 进入 ROM 模式（短接 or 串口）→ MP Tool 识别主控 → 配 NAND 参数 → **开卡**。
- [ ] 成功后验证，再用 **Rufus** 制作 Ubuntu To Go（持久化分区）。

---

## 6. 有用命令速查

**Windows（管理员）：**
```powershell
Get-Disk | Format-Table Number,FriendlyName,Size,IsReadOnly,PartitionStyle,OperationalStatus,BusType -AutoSize
Get-PhysicalDisk | Select FriendlyName,MediaType,HealthStatus,OperationalStatus,BusType
# 事件日志（找 I/O 失败/复位）
Get-WinEvent -FilterHashtable @{LogName='System';ProviderName='disk';Id=153,154} -MaxEvents 3 | Format-List TimeCreated,Id,Message
Get-WinEvent -FilterHashtable @{LogName='System';ProviderName='UASPStor'} -MaxEvents 2 | Format-List TimeCreated,Id,Message
```

**Linux：**
```bash
sudo nvme list
sudo nvme id-ctrl /dev/nvme0
sudo nvme smart-log /dev/nvme0
sudo nvme format /dev/nvme0n1 -f            # 会返回 0x182（已证实被拒）
sudo nvme sanitize /dev/nvme0 -a 2          # 同样 0x182
```

---

## 7. 备注

- 原目标（未完成的）是把 **Ubuntu To Go** 装到移动盘上：用 **Rufus + 持久化分区**最省事；备选 **Ventoy**（多 ISO）或 **WSL2 + debootstrap**（真安装）。
- 本盘救回后**不建议再当 Ubuntu To Go 主力盘**（廉价 + 出过锁死，可靠性存疑）；换块靠谱的盘/盒子更省心。

---

## 8. 主控已确认：HG2283 —— 具体开卡方案（2026-10-11 更新）

**主控丝印（同一颗芯片）：**
```
HG2283-N13-31
XZ2322C
CGQY41AA
```

**身份**：`HG2283` = **宏芯宇 HosinGlobal** 的 PCIe NVMe 主控，**本质是群联 Phison PS5013 的二次开发**（另有说法对标 Phison E13）。PCI ID：VID `0x1ED0` / DID `0x2283`。固件家族 `APF1M3Rx`（本盘 `APF1M3R1`）吻合。

**关键结论（社区实测，务必注意）：**
- **必须用 JMS583 主控的 USB-NVMe 转接板** 才能进 ROM 开卡；**RTL9210 不行**。
  → ⚠️ **现有 ASM2362 盒子很可能不成功 → 需另购一个 JMS583 转接盒/转接板**。
- 公开可用的 HG2283 量产工具**只带海力士(Hynix) 3DV7 固件**；先用 **`phison_e7_flash_id`** 读闪存 ID 确认颗粒（示例 `AD 7E 28 0B 00 C0` = 海力士 3DV7）。
- **本主控走「短接 ROM + USB」，不需要 CH341 TTL**（TTL 可先收起来）。

**操作流程：**
1. **进 ROM**：短接主控 **ROM 触点** → 用 **JMS583** 转接板接电脑 → 被识别为 ROM 模式 → **去掉短接**。
2. **读闪存**：用 `phison_e7_flash_id` 确认 主控=HG2283(ROM)、固件版本、闪存 ID。
3. **开卡**：运行 **`PCIeMPTool.exe`**：
   - Configuration → **Edit**（密码 **`123`**）
   - **Pretest = 0**（Reference Original Bad，参考原厂坏块）
   - 设 Model Name / SN（可默认）
   - **Save** → **Initialize INI**
   - 按提示**拔插**硬盘
   - Main → **Refresh** → **Start**，等待开卡
   - 结束后**再拔插**，在 Windows 磁盘管理里初始化即恢复可用
4. 恢复后 → 用 **Rufus** 做 Ubuntu To Go。

**工具/固件来源**：量产部落网（量产吧 https://club.liangchanba.com/ ）→ 群联(Phison)版块 → `HG2283 PCIe MP Tool` / `Phison PS5013 PCIe MP Tool`；Flash ID 工具 `phison_e7_flash_id`。

> ⚠️ **量产吧下载通常需付费会员/积分**。替代更划算：闲鱼/淘宝买 **「JMS583 转接板 + HG2283 开卡工具」套餐**，或直接买 **「代开卡/量产服务」**（寄盘或远程，约几十元）。黑片不确定时，**代开卡**可避免白买工具。

**注意**：开卡会**清空全盘数据**（本盘无数据，无所谓）。

### 8.1 NAND 颗粒信息（2026-10-11 补充）

**PCB 丝印**：`H012_HG2283_4BGA132_2280_NVME_230213`
→ 解读：`HG2283` 主控；**4 × BGA132 封装 NAND**；2280 规格；NVMe；板/批次日期 **2023-02-13**。

**NAND 颗粒丝印**：`CD07AF401O1`
→ 非原厂丝印（首字节 `CD` 不在标准厂商码内），**高度疑似白片/黑片（自封颗粒）** → 真实厂商需靠**电子 Flash ID** 判定，不能只看丝印。

**对开卡的影响**：
- HG2283 公开工具**只带海力士(Hynix) 3DV7 固件**；黑片真实 die 未知，若**不是海力士 3DV7** → 需匹配固件，公开渠道可能没有 → **开卡可能无解**。
→ 必须先用 `phison_e7_flash_id`（或 MP Tool 自带 Flash Detect）读出十六进制 ID，**首字节判厂商**（`AD`=海力士 / `EC`=三星 / `2C`=美光 / `98`=铠侠 / `45`=闪迪 / `9B`=长江）。

### 8.2 量产吧论坛页说明要点（2026-10-11 抓取）

来源：量产吧「HG2283 PCIe MP Tool」页。

- **必须搭配 JMicron 主控的转接板/硬盘盒，例如 JMS583**（页面原话）。→ 印证：非 JMS583 盒子会报 `Issue Identify CTL Command Fail`。
- **JMS583 转接板固件版本**建议 **v00.02.01.02 / v00.02.01.03 / v00.02.01.04**（固件太老可能不通）。
- 工具包确名：**`HG2283 PCIe MP Tool v1.3.4_20230607【HY3DV7】`** —— 括号 **[HY3DV7]** 即**只支持海力士 3D V7 颗粒**。
- **编辑密码：`123`**。
- **“测试站”由 `Common.ini` 控制**：在 `[General Info]` 下改 `TestStationSel`（`02_RDT`=1 / `04_MP`=3）。
- 相关配套下载：`JMicron JM2033x / JMS5xx / JMS901 M.P. Tool`、`JMicron JMS583 Firmware`。

**现象记录**：用非 JMS583 盒子 + 短接后，工具报 `Lx06 Issue Identify CTL Command Fail` → 端口点亮但 Identify 命令失败 → **判定为转接盒不兼容，需换 JMS583（且固件版本达标）**。

**根因确认（2026-10-11，`phison_e7_flash_id v0.3a` 实测）**：
```
Drive : 1(USB)
ASM2362 with old firmware is not supported, need to update firmware to 19xxxx
Identify error!
FID data unavailable(1) - possible incompatible nvme driver
```
→ **根因 = 转接盒为 ASM2362 且固件过旧**。解决路径：① 换 **JMS583**（首选，开箱即用，社区验证）；② 将 ASM2362 固件升级到 **19xxxx**。
→ `phison_e7_flash_id.txt` 报告为空（Identify 失败，无数据）。

### 8.3 MP Tool 的“颗粒绑定”在哪里（2026-10-11 拆解）

工具包结构：
```
PCIeMPTool.exe        主程序
PCIe_MPAPI.dll        核心引擎（14.5MB，含颗粒驱动逻辑）
PCIe_FlashInfo.dat    内置颗粒表（8KB，二进制无明文）
Common.ini            通用配置（TestStationSel=3 → 选 04=MP 站）
Config\04_MP.ini      ★ 关键：把配置钉死为“海力士 3DV7”
Bin\*.bin             固件镜像（APF*/APS*），由 ISP_MPBINCode 指定
```

`Config\04_MP.ini` 关键字段：
```
[Flash Info]
Flh_MakeCode=HYNIX
Flh_ID=AD 7E 28 0B 00 C0 00 00
[Device Info]
ISP_MPBINCode=.\Bin\APF1M3R0.bin
[ConfigID]
ID=AD 7E 28 0B 00 C0 00 00-3DV7
```

→ **“只支持海力士 3DV7” = 这套工具包（config + Bin + FlashInfo）就是按海力士 3D V7 编译的**，不是一个能随便切换的选项。
→ 想支持别的颗粒 = 得换一个“为该颗粒编译的 HG2283 工具包”（自带对应的 04_MP.ini + FW bin）；**光改 ini 不够**（缺对应 FW bin 与引擎驱动）。
→ 这也解释了工具默认界面里的 `512GB / AD 7E 28 0B…` = `04_MP.ini` 的预设值，**不是读到的盘**。

### 8.4 ★ 关键突破：Flash ID 确认 = 海力士 3DV7（2026-10-12）

**JMS583 到位后，`phison_e7_flash_id v0.3a` 读取成功（不再报 ASM2362）：**
```
Drive     : 1(USB)
Bridge    : JMS
Model     : PCIe SSD
Fw        : APR1M1R0
Controller: HG2283 in Rom Mode
FlashID   : 0xad,0x7e,0x28,0x0b,0x00,0xc0,0x00,0x00 - Hynix 3dv7-176L TLC 16k 512Gb/CE 512Gb/die
Bank00/01 : 0xad,0x7e,0x28,0x0b,0x00,0xc0,0x00,0x00 - Hynix 3dv7-176L ...
```

**结论**：
- 颗粒 = **海力士 Hynix 3D V7-176L TLC**（首字节 `0xAD` = 海力士）；
- 与 MP Tool `Config\04_MP.ini` 的 `Flh_ID=AD 7E 28 0B 00 C0 00 00` **完全一致**；
- → **现有【HY3DV7】包直接可用，无需换包、无需缝合**！
- 客户之前的“黑片不是海力士”的担心**排除**：这盘就是海力士 3D V7（只是自封丝印）。

**下一步（开卡）**：用 `PCIeMPTool.exe`（v1.3.4）→ JMS583 + 短接 ROM → 刷新 → **核对容量=128GB**（模板是 512GB，需改为实际）→ 开卡。
