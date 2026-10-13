# EVIDENCE — 原始诊断输出留档

> 本文件保存诊断时的**原始命令输出**，供下个 Agent 核对。
> 主机：Windows 23H2（DESKTOP-QXZH）。盘：aigo NVMe SSD P2000 128GB（USB 桥接 ASM2362）。

---

## 1. Windows — Get-Disk / Get-PhysicalDisk

```
> Get-Disk | Format-Table Number,FriendlyName,Size,IsReadOnly,PartitionStyle,OperationalStatus,BusType -AutoSize

Number FriendlyName                       Size IsReadOnly PartitionStyle OperationalStatus BusType
------ ------------                       ---- ---------- -------------- ----------------- -------
     1 aigo NVM e SSD P2000 128G  128035676160      False GPT            Online            USB
     0 YMTC PC300-1TB-B          1024209543168      False GPT            Online            NVMe

> Get-PhysicalDisk | Format-Table DeviceId,FriendlyName,MediaType,HealthStatus,OperationalStatus,BusType,Size -AutoSize

DeviceId FriendlyName              MediaType HealthStatus OperationalStatus BusType          Size
-------- ------------              --------- ------------ ----------------- -------          ----
0        YMTC PC300-1TB-B          SSD       Healthy      OK                NVMe   1024209543168
1        aigo NVM e SSD P2000 128G SSD       Healthy      OK                USB    128035676160
```

**要点**：OS 层面 `IsReadOnly=False`、`Healthy`、`Online`、能读能识别——**但一写就挂**。

---

## 2. Windows — 分区残留状态（写入中断后）

```
> Get-Partition -DiskNumber 1

PartitionNumber DriveLetter      Offset         Size Type    IsActive
--------------- -----------      ------         ---- ----    --------
              1                   1048576  20660355072 Basic      False
              2             20661451776 107374192128 Unknown    False
```

**要点**：两个无文件系统、无盘符的残留分区（分区 2 类型 `Unknown`）——中断写入留下的脏元数据。

---

## 3. Windows — diskpart clean 失败

```
> diskpart
DISKPART> select disk 1
磁盘 1 现在是所选磁盘。
DISKPART> clean
DiskPart 遇到错误: 由于 I/O 设备错误，无法运行此项请求。
```

对应错误码：**1117 = ERROR_IO_DEVICE**。

---

## 4. Windows — USB 桥接设备

```
> Get-PnpDevice

OK   aigo NVM e SSD P2000 128G SCSI Disk Device  SCSI\DISK&VEN_AIGO_NVM&PROD_E_SSD_P2000_128G\...
OK   USB Attached SCSI (UAS) 大容量存储设备        USB\VID_174C&PID_2362\MSFT30AA000000000000001500
```

**要点**：`VID_174C`(ASMedia) `PID_2362` = **ASM2362** 桥接芯片，UASP 模式。

---

## 5. Windows — 系统事件日志（I/O 失败与复位）

```
> Get-WinEvent -FilterHashtable @{LogName='System';Level=1,2,3} -MaxEvents 40 |
    Where-Object { $_.ProviderName -match 'disk|stor|usb|nvme|volmgr|Ntfs' } |
    Select TimeCreated,ProviderName,Id,LevelDisplayName

TimeCreated         ProviderName  Id LevelDisplayName
-----------         ------------  -- ----------------
2026/10/10 22:59:37 disk         153 警告
2026/10/10 22:59:08 disk         153 警告
2026/10/10 22:57:35 disk         153 警告
2026/10/10 22:57:35 disk         154 错误
...（154/153 反复出现）...
2026/10/10 22:55:56 UASPStor     129 警告
```

**153/154 详细内容：**
```
> Get-WinEvent -FilterHashtable @{LogName='System';ProviderName='disk';Id=153,154} -MaxEvents 3 | Format-List TimeCreated,Id,Message

TimeCreated : 2026/10/10 22:59:37
Id          : 153
Message     : 已在磁盘 1 (PDO 名称: \Device\0000015b)的逻辑块地址 0x0 处重试 IO 操作。

TimeCreated : 2026/10/10 22:59:08
Id          : 153
Message     : 已在磁盘 1 (PDO 名称: \Device\0000015b)的逻辑块地址 0x0 处重试 IO 操作。
```

**129 详细内容：**
```
> Get-WinEvent -FilterHashtable @{LogName='System';ProviderName='UASPStor'} -MaxEvents 2 | Format-List TimeCreated,Id,Message

TimeCreated : 2026/10/10 22:55:56
Id          : 129
Message     : 发出了对设备 \Device\RaidPort5 的重置。
```

**要点**：写 **LBA 0** 反复重试→失败（153/154），UASP 传输层**复位设备**（129）——链路层写失败特征。

---

## 6. WinPE — 直插主板 M.2 槽（排除 USB 桥接）

```
DISKPART> select disk N
DISKPART> attributes disk
当前只读状态: 是
只读: 否
DISKPART> attributes disk clear readonly
（无效，仍只读）
```

**要点**：**不经过 USB 盒子、直插 M.2 也一样只读** → **USB 桥接芯片排除，问题在盘本身（主控/固件）**。`clear readonly` 无效 → 只读不是 OS 标志位。

---

## 7. Linux — nvme list / format / sanitize

```
root@ubuntu:~# nvme list
Node             Generic               SN                       Model                                    FW Rev
---------------- --------------------- ------------------------ ---------------------------------------- --------
/dev/nvme0n1     /dev/ng0n1            AA000000000000001500     aigo NVMe SSD P2000 128GB                APF1M3R1
0x1              128.04 GB / 128.04 GB  512 B + 0 B
/dev/nvme1n1     /dev/ng1n1            CP164BW2100467           001T SSD                                 SN12221
0x1              1.02 TB / 1.02 TB      512 B + 0 B
```

```
root@ubuntu:~# nvme format /dev/nvme0n1 -f
NVMe status: Attempted Write to Read Only Range: The LBA range specified contains read-only blocks(0x182)
```

```
root@ubuntu:~# nvme sanitize /dev/nvme0 -a 2
NVMe status: Attempted Write to Read Only Range: The LBA range specified contains read-only blocks(0x182)
```

**要点（决定性）**：连最底层的 `nvme format` / `nvme sanitize` 都被拒 → **NVMe 状态码 0x182 = 硬只读锁死**。
**⚠️ `/dev/nvme1n1` 是另一块 1TB 盘，任何操作都不要指向它。**

---

## 8. 事件时间线小结

| 时间 | 事件 |
|---|---|
| ~22:54–22:59 | disk 153/154 反复出现（写 LBA 0 重试/失败） |
| ~22:55 | UASPStor 129 设备复位 |
| 之后 | WinPE 直插 M.2 仍只读；Linux nvme format/sanitize 返回 0x182 |

**最终结论：主控/固件级硬只读锁死。OS 层无解，走「开卡（量产）」或保修换新。**

---

## 9. 主控丝印（2026-10-11 补充）

同一颗主控芯片上的丝印（三行）：
```
HG2283-N13-31
XZ2322C
CGQY41AA
```

→ 主控 = **HG2283**（宏芯宇 HosinGlobal，实为群联 Phison PS5013 二次开发；VID `0x1ED0` / DID `0x2283`）。
→ 与 §7 中 `nvme list` 的固件版本 `APF1M3R1` 吻合（同族 `APF1M3Rx`）。
→ 开卡方案见 README §8。

**NAND 相关信息（2026-10-11 补充）**
- PCB 丝印：`H012_HG2283_4BGA132_2280_NVME_230213`（= HG2283 主控 + 4×BGA132 NAND + 2280，日期 2023-02-13）
- NAND 颗粒丝印：`CD07AF401O1`（非原厂码，首字节 `CD` 不在标准厂商码内，疑似白片/黑片）
- **待补**：`phison_e7_flash_id` 读出的十六进制 Flash ID（首字节判厂商：AD=海力士/EC=三星/2C=美光/98=铠侠/45=闪迪/9B=长江）
