# RESEARCH-FRONTIER.md — lilac 前沿探索与物资储备

> 本文档记录"不打断主排障线"的并行研究：rootfs 物资、驱动摸底、UniXNU 评估、Y700 调研。
> 主战场状态看 `AGENTS.md`；本文档只写离线可做的准备与结论。
> 规则：不碰 Sony 真机（隔壁在跑），编译尽量走 Mac(192.168.68.59)，不用 GitHub CI。

---

## 1. iPhone X rootfs 物资（✅ 完成 2026-10-25 00:23）

- **IPSW**: `iPhone10,3,iPhone10,6_16.7.16_20H392_Restore.ipsw` = **6,171,035,648 B** ✅
- 解包: `~/Desktop/ios-assets/ipsw-unpack/`（kernelcache.iphone10b + 5 dmg）
- **产物: `~/Desktop/ios-assets/iosroot-16.7.16.img` = 17GB UDRW dmg,
  case-sensitive journaled HFS+, fsck_hfs "appears to be OK" ✅**
  - iPhone X 16.7.16 OS rootfs + SystemOS/AppOS cryptexes +
    dyld cache 硬链 + systembag.kb + logd .migrated，11G用/4.6G余
  - sbin/launchd + usr/libexec/backboardd 实锤存在
- 构建脚本: `~/Desktop/ios-assets/mk.sh`（mkiosroot.sh macOS 移植，
  原生 APFS 挂载，无 apfs-fuse 依赖；本地副本 `research/firmware-extract/mkiosroot-mac.sh`）
- **macOS 挂载血泪教训**（详见 SUBAGENTS.md）：hdiutil 中文输出/
  synthesized盘序乱/nomount+mount_apfs不稳/SPARSE只读/UDRW可写/
  `-owners on`保属主/整脚本root跑。
- 下一步: img→raw hfs+ 写 userdata 分区（由隔壁主线决定时机；
  记得 dmg 是 UDIF 封装，写盘前要剥壳或 hdiutil convert -format UDTO）

## 2. lilac UFS 摸底（已完成初版）

### 2.1 硬件地图（sony-kernel-4.4 `msm8998.dtsi` 实锤）

```
ufshc@0x1da4000  (0x2500)  UFSHCI 主机, IRQ 265, 1 lane
ufsphy@0x1da7000 (0xda8)   QMP v3 PHY, lanes-per-direction=<2>
ufsice@0x1db0000 (0x8000)  ICE 加密引擎（可不用）
时钟: GCC_UFS_AXI_HW_CTL / AGGRE1_UFS_AXI / UFS_AHB / UNIPRO_CORE /
      ICE_CORE / LN_BB_CLK1(ref 19.2MHz) / TX/RX_SYMBOL_0
电源: gdsc_ufs (vdd-hba)
复位: UFS_BCR + pinctrl ufs_dev_reset_{assert,deassert}
PHY 源: drivers/phy/qualcomm/phy-qcom-ufs-qmp-v3.c（sony 4.4 内核里就有）
设备: SKhynix H28U62301AMR
```

### 2.2 关键结论：大概率不需要做 PHY 初始化

ios-sweet 的内核 UFS 驱动（`bsd/dev/sweet_ufs.c`，patch 0028）**复用
bootloader 留下的 link-up 状态**，从不做 PHY/link 初始化——只接管
UTRL（transfer request list）描述符队列发 SCSI。寄存器基址从 ADT
的 `reg` 属性读，**设备无关**。

我们的 boot 链：XBL/ABL 每次启动都从 UFS 读 boot/abl 分区 →
xperable 注入时 UFS link 大概率仍是 up。lilac shim 里已有
`ufs.c`（UFS_BASE 已改 0x1da4000），**主 agent 验证 shim 探针
能不能读到 UFSHCI 寄存器即可一锤定音**。

### 2.3 移植差异点（lilac vs sweet）

| 项 | sweet | lilac |
|---|---|---|
| ufshc | 0x1d84000 | **0x1da4000** |
| PHY | ? (SM7150) | QMP v3 @0x1da7000 |
| lanes | ? | 1（host 配置） |
| ICE | 有 | 有（0x1db0000，先不用） |
| root 分区名 | "userdata" | "userdata" ✓ 同名 |

### 2.4 若 link 不幸断掉的保底方案（已提取）

**PHY 校准序列（sony 4.4 源内完整表格，可直接照抄）：**
- `phy-qcom-ufs-qmp-v3.h:219-281` — `phy_cal_table_rate_A[]` **60 条**
  寄存器写（QSERDES_COM PLL/VCO/lock + RX sigdet/UCDR + TX amp 全套）
- `phy-qcom-ufs-qmp-v3.h:283-302` — `phy_cal_table_2nd_lane[]` **19 条**
  （仅 lanes-per-direction=2 时追加；lilac host 配 1 lane 可省）
- `phy-qcom-ufs-qmp-v3.h:304-306` — `phy_cal_table_rate_B[]` **1 条**
  （VCO_TUNE_MAP=0x44，仅 HS rate-B 时）
- 寄存器偏移宏: `phy-qcom-ufs-qmp-v3.h` 前 215 行 + `phy-qcom-ufs-i.h`
- 调用顺序: `ufs_qcom_phy_qmp_v3_phy_calibrate()`（v3.c:20-41）=
  先 power_on 时钟/稳压 → 写 rate_A 表 → 2 lane 表 → rate_B → `mb()`
- 上层: `ufs-qcom.c` 的 link_startup 流程（serdes start → PCS ready 轮询
  → lane clk 使能）；GCC 门控在 `gcc-msm8998.c` 的 `ufs_*` clk_regmap。

## 3. ADT 常量表（✅ 已完成——隔壁 mkadt.py 已全）

`ios-xperia-xz1c/tools/mkadt.py` 实锤常量（主 agent 已填，验收通过）：

```
PHYS_BASE = 0xA0000000   # 32MB 对齐（0x9F800000 不对齐是上一案真凶）
MEM_SIZE  = 0x5B000000   # →0xFB000000 ≈1.45GB（低段）
HIGH_PHYS_BASE = 0x100000000 / HIGH_MEM_SIZE = 0xFCC00000  # 高段4GB
SOC_BASE  = 0x01000000
GICD/GICR = 0x17A00000(64K) / 0x17B00000(1M)   ← lilac DTB 实值
FB        = 0x9D400000 / 0x2400000, 720×1280 RGB888 stride=2160
UFS       = 0x1DA4000 / 0x3000
VTIMER_INTID = 19        # arch timer PPI
PM8998    = pmic-arb@0x800f000（PON 门铃 0x88e/0x88f）
产物: artifacts/lilac{,-v2,-highmem,-hios}.adt 已生成
```

剩余可补：UART（lilac 无串口输出,fbcon 即控制台）、ufsroot 分区名、
touch 节点（接任务5）、WiFi 节点（接任务4）。

## 4. WiFi/BT/ADSP 固件（✅ 已提取 — 重大修正：是 QCA 不是博通！）

### 4.1 芯片定案

**lilac WiFi = Qualcomm Atheros WCNSS（非 Broadcom！）**
- `/vendor/firmware/wlan/qca_cld/` = qca_cld 驱动框架（Prima/WCNSS 系）
  - `bdwlan.bin` → 符号链接到 modem 分区板级数据
  - `WCNSS_qcom_cfg.ini`（驱动配置）、`wlan_mac.bin`
- **对 iOS 的含义**：苹果没有 QCA WiFi 驱动——跟 HackiOS/topaz
  处境一样，WiFi 只能走社区自制/用户态路径，不能指望 IO80211。
  topaz 的"WiFi 可用"方案要重点研究他们怎么做的。

### 4.2 固件提取战况（`research/firmware-extract/`）

**Sony .sin 解包链（通用流程，已验证）：**
```
xxx.sin = gzip(tar{cms签名 + NNN分片})
分片 = Android sparse image 的同一 fs 的不同增量变体
     （每片 total=393216 块相同，但各片只覆盖部分区间 → 增量包）
```
- `vendor.000` = 覆盖 fs 头部（superblock/GDT/早期元数据，有效）
- 7 个分片 union 覆盖 134662/393216 块(34%)，其余=与基线相同
  的内容，固件里拿不到 → 完整文件需 adb pull 兜底（手机空时做）
- `modem.000` = 单分片 FAT16 完整镜像（modem 分区无增量）→
  **全固件已抽出**

**已到手（`firmware-extract/fw/modem/`）：**
| 文件 | 大小 | 用途 |
|---|---|---|
| `wlanmdsp.mbn` | 3.3MB | QCA WiFi 固件（ELF!）|
| `bdwlan.b30-b35` 等 | 19KB×N | 板级RF数据各SKU变体（要挑 lilac 用哪个）|
| `adsp.b00-b11`+`adsp.mdt` | ~10MB | Hexagon 音频DSP全套 |
| `mba.mbn` | 230KB | modem boot |
| `cpe_9335/9340.*` | ~300KB | ClearPhase 音频 |

**还缺（等手机空闲 adb pull 或解 oem.sin/system.sin）：**
- vendor `/firmware/` 全部真身（union 只拿到 34% 元数据区）
  含 **a540_zap.elf + a540_gpmu.fw2（Adreno 540 GPU 微码！）**、
  cpp 相机固件、tz 应用、ipa_fws
- `bluetooth.sin`（BT 固件，待解）
- `oem.sin`（Sony OEM 配置/校准数据）

> ios-topaz 已证明 XNU 可直接读 stock `modem_a` 分区取 WiFi 固件——
> 我们的 modem 分区同样持有 wlanmdsp.mbn+bdwlan，同路线可行。

## 5. 触摸 Synaptics ClearPad（硬件地图✅，骨架待写）

**lilac 触摸 = Synaptics ClearPad in-cell（RMI4 协议族）**
- `synaptics_clearpad@2c` on `i2c@c179000`（BLSP1 QUP5，QUPv3 SE）
  - SDA/SCL = TLMM GPIO 87/88，IRQ = GPIO 125（falling edge）
  - i2c addr `0x2c`，clk 355kHz，10 指，坐标域 2159×3839→720×1280
  - 固件命名 `touch_module_id_0x%02x.img`（in-cell，固件在 TPIC 内）
  - 驱动栈：sony `clearpad_incell_core.c` + `clearpad_i2c.c`（RMI4）
- **i2c 走 QUP 而非 GPI-DMA**：MSM8998 BLSP QUP 有 FIFO/Block 模式，
  bring-up 期可以**轮询 QUP i2c**（不用 GPI-DMA），比 sheng 简单；
  sheng 的 Synaptics-over-GPI 是 SM8550 必需的（其 QUP 无 FIFO 兜底）。
- RMI4 协议要点（写驱动时按此）：页面选择 PDT 扫描 → F$01 控制/
  F$11 2D 数据/F$34 flash；read F11 data regs → finger abs x/y/z。
- 参考实现: `UniXNU-sheng` 触摸驱动 + topaz FT5452 XNU 端 HID 投递。
- **真值校验注意**：clearpad 驱动里寄存器表是否真的在本机跑通
  未验证（sony 源码即 Android 在用 = 可信），但**别**抄 UniXNU-sheng
  的 RMI 寄存器假设——那是不同 TPIC 世代，先读 PDT 实测再定。
lilac 是 BLSP/i2c-msm-v2 老控制器（非 GPI-DMA），看 sony 4.4
`i2c-msm-v2.c` + clearpad 驱动。

## 6. UniXNU 切换成本评估（结论：暂不切，用户态阶段再评估）

- lilac 已到 commpage/VM 初始化（step 174），切换=放弃 ios-sweet 补丁链
- UniXNU 价值在 NativePrelink（真 Apple kext）+ driver kits +
  iPadOS/macOS 终点 → **建议：到 userland 后再移植，现在拿它当参考**
- MSM8998 先例：nash(Moto Z2F)=UEFI+payload 过硬件，chiron(MIX2)=4K XNU+PID1 心跳

## 7. Y700 Gen4（TB322FC, SM8750/8Elite）调研结论

- **无现成 iOS/iPadOS 移植**；同 SoC 最近：OnePlus 13T(XNU S1-S6)、
  Pad2 Pro(XNU entry)、Ace5 Pro(UEFI+SMP 打点)
- **解锁可行**：zui.com/iunlock 有 Y700 四代专属入口（sn.img），或
  通用 sn.img 改 64 位 SN；避开 ZUXOS 1.1.11.121/120
- **Linux 侧资源丰富**（用户判断正确）：社区已有 SteamOS/Ubuntu/
  ColorOS 案例，Qualcomm SM8750 Linux 源码/DTB 可得 → UEFI 移植
  有参照物
- 定位：**UniXNU 新设备移植**（非抄作业），预计工作量≈sheng 的 60-80%

## 8. research/ 仓库清单 + 成色鉴定（用户要求：别把 WIP/dummy 当成功先例抄）

| 仓库 | 成色 | 能抄什么 | 警告 |
|---|---|---|---|
| ios-sweet | ✅ 真·桌面 | 全部（同源祖本）| 我们是它的 lilac 分支 |
| ios-topaz | ✅ 真·桌面+WiFi | armv8.0补丁(lilac同armv8.0无LSE/PAN！)、TopazModem WiFi 栈、MDP scanout | 其ARMv8.0补丁对我们**比sweet还关键** |
| ios-v60 | 🟡 GUI+触屏实机 | SD865 差异参考 | QCA6390 WiFi 未完成 |
| ios-flame | ✅ 真·桌面+Metal | SD855 路径（最近的全功能参考）| Adreno640≠540 |
| ios-raphael | 🟡 CI镜像+临时启动 | K20Pro SM8550 | 未实锤桌面 |
| ios-sweet-sagit | 🟡 早期(**同SoC MSM8998**) | "GIC distributor编程先于redistributor"(10-23新commit) | 早期但同SoC，持续跟踪 |
| ios-a5xelte | 🟡 QEMU 工具链 | qemu 增强 | 非实机 |
| ios-le-pro3 | 🟡 首次硬件接触 | 严谨方法论 | UFS有ICE坑警告→我们ufsice@0x1db0000 |
| xnu_kernel_sdm835 | 🟡 xnu-11417 | 未来换代备选 | kernel-only |
| UniXNU | ✅ 框架真 | 设计参考(NativeUfs/4K/prelink)，不直接抄 | 设备仓质量参差 |
| UniXNU-sweet | ❌ 远端已删 | — | 本地留档 |
| UniXNU-nash | 🟡 UEFI+payload实机(G1✅ 10-22) | MSM8998 board.toml 全模板 | 在 fcxuhaq3/ 下非org；XNU段需macOS(我们有✅) |
| UniXNU-sheng | ✅ 已clone | NativeNovatekTouch/Ufs/Wifi/GeniSpi kit 源码全在 | org 官方仓 |
| ios-party(chiron) | 🟡 PID1心跳 | SDM835 4K最小启动证明 | 无userland |
| sony-kernel-4.4 | ✅ 官方源 | **真值基准**——寄存器以它为准 | 只作参考 |

**抄码铁律**：sony-kernel-4.4 = 唯一"本机实跑"真值；ios-sweet/topaz
补丁 = 实机验证过；其余仓库一律先当假设，跑通前标记 WIP。

### 8.0 ⚠️ sagit 10-24 关键提交 `a3583ff`（对当前 commpage 调试有直接意义）

- **commpage panic 真凶（sagit 版）**：`pmap_create_commpages()` 随机滑
  commpage text 页到任意 4K 叶子；PAGE_RATIO=4 时 VM 页必须落在
  4 倍数叶子 → `write_pte_fast: PTE write is unaligned`。
  修复：组对齐槽位 + `pmap_enter_options` 加 sub-VM-page 守卫 +
  `pmap_sync_page_attributes_phys` 用 `ptoa(pp)`。
  补丁：`ios-sweet-sagit/xnu/patches/0118-sagit-16k-vm-pages.patch`
- **架构级炸弹**：iPhone X 用户态 CodeDirectory.pageSize=14；
  `cs_validate_codedirectory` 只收 12 或 PAGE_SHIFT → **纯 4K 内核
  exec 不了任何签名二进制**。sagit 解法：PAGE_SHIFT_CONST=14 保持
  user ABI + 4K PTE（16K VM over 4K granule）。UniXNU 对应物：
  `native-4k-signature-hash-cache`。**这是路线级抉择，已通报主线。**
- 另一 commit `1fa98a5`：为 iOS 16 WindowServer 发布真实显示几何/刷新率。

### 8.1 nash/cheeseburger board.toml 关键实机测量值（MSM8998 直接可借）

- FB=`0x9D400000` **与 lilac 相同**（MSM8998 splash 通用基址）
- UFS LUN0=29763584 blocks×4096（nash 实测；lilac 要自己量，
  用 CheeseburgerInfo.efi 同款方法）
- boot.img 布局: kernel@0x10000000 ramdisk@0x12000000 tags@0x18000000
- 目标 IPSW: iPhone10,2 / 16.7.16 / 20H392（**和我们下的 IPSW 同版本!**）
- UEFI: edk2-msm8998 GCC5 链路，G1 已过实机（2026-10-22）
- DarwinBoot 把 GOP framebuffer 经 boot_args->Video 传给内核 →
  kernel console 不需要 legacy display kit

---

*更新记录*
- 10-24 23:3x 初版：IPSW 下载中、UFS 初版完成、Y700/UniXNU 结论落盘
- 10-25 00:2x IPSW 到手、rootfs Mac 构建中、WiFi=**QCA 修正**、固件
  已提取、触摸/ADT 完成、成色鉴定落盘、SUBAGENTS.md 建立

---

## 9. vendor.sin GPU 固件提取（✅ 2026-10-25 完成）

**方法**（解决"稀疏分片=增量变体"难题的关键）：
vendor.sin = gzip → tar → 7 个 `vendor.NNN` Android sparse 分片，
各自是同一 1.6GB ext4 的**增量变体**。解稀疏后发现：
superblock/GDT/inode 表在 `vendor.000`、目录项与文件数据块在
`vendor.005`。跨分片取块即可拼出任意文件——无需完整 union。

提取脚本逻辑（`inode→extent→跨分片取数据块`）：
- inode table: GDT@blk1 → itab→inode(offset 256B)
- extent 头 12B（含 generation），leaf 项 12B：ee_block(4)/ee_len(2)/
  ee_start_hi(2)/ee_start_lo(4)
- 数据块逐分片探测首个非零副本

**`fw-vendor/` 已提取 86 项、82 完整**：
| 文件 | 大小 | 用途 |
|---|---|---|
| `a540_zap.elf/.mdt/.b00-.b02` | 17K/6.7K/... | **GPU TZ 启动握手（无 GMU 的 A5xx 必需）** |
| `a540_gpmu.fw2` | 11.7K | A540 电源序列 |
| `a530_*` 全套 | ~8-19K | A530 参考（同代构） |
| `cpp_firmware_v1_*` ×10 | ~16K | 相机 CPP 固件 |
| `ipa_fws.elf/.mdt/.b00-.b04` | 6.8K+ | IPA 数据加速器固件 |
| `tzfingerprint/tzhdcp/tzwidevine/tzwvcpybuf` | 各 ~8 段 | TEE 应用（4 个 .b03 分块缺失，反正我们用不上） |
| `cxd224x_firmware_ES*` | NFC 控制器固件 | NFC |
| `leia_pfp/pm4_470.fw` | Venus 视频编解码 | 视频 |
| `a225/a300/a330/a420_pfp+pm4` | 老 GPU 参考 | 不用 |

`a540_zap.elf` 经 readelf 验证：**ELF32 QUALCOMM DSP6、
entry 0x5000**——是 Hexagon/zap 真身，不是壳。
`qgpu/venus/slpi` 仅作为字符串出现在库里，vendor 分区
firmware 目录只有上表这些。

## 10. userdata 分区容量核算（✅ GPT 实拆）

`partition-image-LUN0_X-FLASH-ALL-99C3.sin` = gzip→tar→`partitionimage_0.000`
（24K）内嵌完整 GPT：

- sector = 4096B；GPT 头 @0x1000、条目数组 @0x2000、每条 128B、共 66 项
- **userdata = LBA 2056837..7810042 = 5,753,206 块 × 4K
  = 23,565,131,776 B ≈ 21.95 GiB**
- iOS rootfs 卷 16 GiB → **可写入且余量 ~6.4 GB**
- 部署注意：写前用 `hdiutil convert -format UDTO` 把 UDRW dmg
  剥成纯 raw，再 dd 到 userdata（等主线授权）
- 其他可用锚点：`system`=5.12GB、`vendor`=1.61GB、
  `oem`=608MB、`persist`=32MB、`boot`=64MB、`appslog`=16MB

## 11. UniXNU GPU 方案研读（对 A540 的适配成本）

看过 sheng 的完整 GPU 栈（`docs/drivers/native-adreno.md` +
`drivers/NativeAdreno` + `kits/Adreno{Firmware,PM4}` + `ArmSmmu4K`）：

**栈**：Metal/AIR → metal2vulkan → SPIR-V → Turnip → NIR → IR3 →
Darwin KMD → NativeAdreno（GMU HFI/CP ring/SMMU/fence）→ A740 →
NativeMobileDisplay scanout。**实锤 GPU 合成桌面已在 sheng 工作。**

**对 lilac A540 的缺口**：
1. `NativeAdrenoA740HwInit.h`——硬件 init 序列 A740 专用；
2. **A540 没有 GMU**——`AdrenoFirmware` 整套（GMU HFI/上电投票）
   是 A6xx+ 架构；A5xx 走**zap shader TZ 握手 + 直接 CP/RBBM +
   GCC/RPM 投票**（这就是必须挖出 `a540_zap.*` 的原因，已到手）；
3. PM4 包 + Turnip a5xx 后端（Turnip 官方支持 a6xx+，
   a5xx 是 Mesa 后期实验性加入，IR3 编译器跨代通用）；
4. ArmSmmu4K/NativeMetal/metal2vulkan/AirNir 可直接复用。

**结论**：UniXNU 的分层（drivers/kits/patches）是对的抄法，
但 lilac 需要写 "AdrenoPM4-a5xx" + "无 GMU 的 Firmware 替代
（zap+CP 直驱）"。工作量估计 = NativeAdreno 移植里最大的一块。
Y700 Gen4 的 Adreno 830 反而离 A740 栈近得多——
若做 UniXNU 设备，GPU 成本比 lilac 低。

## 12. bdwlan SKU 定位（部分完成）

modem FAT 内有两个板级 RF 数据：`bdwlan.102` 与 `bdwlan.104`
（各 19,152B，diff 1,731B，含频段/功率校准）。另有 `bdwlan.txt`
（193K，该数据的 NV 文本模板）与 `wlan_mac.bin`。
**选型机制**：WCNSS 驱动按 board_id 挑 `bdwlan.<id>`——
XZ1C 有 G8441（国际）与 SO-02K（Docomo）两个 SKU。
离线无法 100% 定版；两文件都已保留在
`research/firmware-extract/fw/modem/image/`，部署时
对照机器 persist/NV 或先两个都喂（错选只影响 RF 校准精度，
不影响链路建立）。

## 13. Mac 侧已剥壳物资（2026-10-25 10:35）

`~/Desktop/ios-assets/` 上 ready-to-use：
- `ramdisk/ramdisk-{a,b}.raw`——IM4P 壳已剥、Fletcher64 校验通过，
  mount 验证含 `sbin/launchd`/`mount_hfs`/`fsck_hfs`（真 iOS userspace）
- `iosroot-16.7.16.cdr`——UDTO 剥壳后的完整 GPT 盘
- `iosroot-hfs.raw`——**纯 HFS 分区数据**（16.1GB），直接 dd 到 userdata
- `kernelcache.release.iphone10b.macho`——IM4P→LZFSE 解出的 49MB
  真 iPhoneX 内核，可用 IDA/binja 对比我们的移植

ramdisk 是 mountroot 阶段的"零写盘路线"关键弹药。

## 14. 仓库新货（2026-10-25 拉取）

**⭐ 重大：ios-sweet-sagit 今天提交 Mi6 触摸 bring-up（同 QUP5@0xc179000）**
- `xnu/patches/0121-sagit-touch-i2c.patch`（1111 行）：MSM8998 QUP
  v2.2.1 polled I2C 全实现 + DSX RMI4 PDT/F01/F12 + 10ms 上报 +
  `sweet_hid_touch` 桥接 + 锁屏合成手势注入（5844038/d02a4d8）
- **我骨架的所有 VERIFY 项已被他们实机解决**：
  - GCC 时钟门：`GCC_BLSP1_AHB_CBCR@0x17004` + `GCC_BLSP1_QUP5_APPS_CBCR@0x21008`
  - 寄存器布局用 i2c-qup.c 版本（MX_OUTPUT_CNT@0x100，不是 i2c-msm-v2 的 0x024）
  - `QUP_IO_MODES = PACK_EN|UNPACK_EN`（bit15|14）
  - `QUP_I2C_CLK_CTL@0x400`：`400K=(14<<16)|28`、`100K=(62<<16)|124`
  - `QUP_I2C_MASTER_CFG=1` 启用 v2 tag + `MAST_GEN` 校验
  - 完整状态机：SW_RESET→RESET→cfg→RUN→CLK→PAUSE→push→RUN→poll
  - write-then-read（070de55）：单 FIFO 流 `START+addrW DATA_WR(不停)
    data... START+addrR DATA_RD_STOP len`
- 骨架已按 sagit 版重写（touch-skeleton 仍是 F11；他们 Mi6 是 F12，
  RMI4 框架相同但数据布局不同——**我们用 F11 因为 Sony clearpad
  dtsi/驱动明确是 F11**）

**hackios-xnu-userland 开源**（c5c92f6，10-25）：
- `ios165/fetch-from-ipsw.py`（IPSW 提取脚本）
- `ios165/mkvarskel.py`（/var skeleton 构建）
- `jb-preinstall.py`（jailbreak 预装）
- `prebuilt/userland`（可用 binaries 参考）

**xnu_kext_mi6**：远程 404（可能被私有/删除），本地保留。

**UniXNU-sheng 新提交**：ADSP 固件启动（2fa7290，从固件分区 boot
DSP+IPC router）、电量计 dual-gauge 修复、thermal probe——
电池/ADSP 子系统成熟度信号。

## 15. 全网新仓普查（2026-10-25 晚，ios-sweet 生态爆发）

ios-sweet 现有 **300+ active forks**，按"设备专属补丁"筛选成色：

### ⭐ 对 lilac（MSM8998）直接有用

| 仓库 | 设备/芯片 | 成色 |
|---|---|---|
| **`ios-poplar`** (wakanameko) | **Xperia XZ1 = lilac 亲兄弟，同 MSM8998/SoMC/FB@0x9d400000** | 89 补丁含 poplar 专属 0082-0086：**0082 实锤 Kryo280=ARMv8.0 无 LSE/PAN/UAO**（sweet 假设 8.1+，poplar 改了 PAN 使用处）、0083 commpage 无 CASA 的 acquire CAS、0084 只用 Gold 簇 MPIDR 0x100-103 作 CPU0-3、0085 CPU 5s tick 诊断线程、0086 GIC redistributor 取证（他们卡在 XNU 早期 hang+GICR 未动——和我们同阶段互查） |
| **`ios-sweet-sagit`** | Mi6 MSM8998 | QUP5 触摸已实机（§14） |
| **`ios-sailfish`** (joranv1, 79★) | Pixel 2016 SD821 | **187 补丁=最多**。Adreno 530 上 Mesa GPU 已跑通+WiFi+真电量+20s到锁屏，2GB RAM——**A530 是 A540 同代，GPU 路线最近参照**。内核侧 A5xx bring-up 序列全在补丁里：0119 GPU power probe→0120 CP test→0121 SMMU identity→0156 VM pad scratch；userspace 侧 `tools/sweetgl/`（mesa-setup.sh+mesa.patch=iOS 交叉构建）、`tools/sweetgpu-ca`（CoreAnimation 直渲）、`tools/gpu-shaders`——**A540 照这个顺序抄** |
| **`Bergamota`** (ry-diffusion, 54★) | Poco F1 SD845 | 161 补丁，**iOS 18.7.8 (iPhone XR userland)**！gpu/ 目录含 eagl（OpenGL ES over Mesa freedreno）、metal。自研 zap-split/adt-gpufw 工具链把 a630_zap 注入 ADT |
| **`ios-fajita`** | OnePlus 6T SD845 | 84=vanilla（早期） |
| **`ios-s9`** (syncmodz) | Galaxy S9 SD845 | 104 补丁，含 GPU study commit（注意：con.c/h 是 Windows 保留名签不出，WSL 里可取） |

### ⭐ 对 Y700 Gen4（SM8750，Adreno 830）直接有用

| 仓库 | 内容 |
|---|---|
| **`hackios-xnu-kernel-sm8750`** (SQMY-dor) | HackiOS→SM8750 port（OnePlus 13 dodge），单提交 c584700，UEFI 路线——Y700 未来路线的底座 |
| **`tb322fc-droidspaces-kernel`** (ll1zt) | **核弹级发现：Y700 Gen4 出厂用公共 AOSP testkey 签 AVB** → 自签内核可在**锁定 BL** 上过验证！+ EDL(9008) LTBox 写入。GKI 内核 6.6.89 构建参数全记录 |
| **`Snapintosh`** (668★) | macOS 27 on Snapdragon X2 Elite 笔记本：EL2 hypervisor + **air2ir3（AIR→ir3 shader 编译器）** + AdrenoMetal.bundle + AdrenoX2 IOGPU kext——GPU Metal 栈的独立实现，A830 参考 |

### 其他真材实料（有设备补丁/日志）

| 仓库 | 设备/芯片 | 状态 |
|---|---|---|
| `ios-apollo` (aTechGeekDev) | Mi 10T SM8250 | 115 补丁，**真机到 iOS Setup，SPI 触摸+按键全工作**（每次启动加载触摸固件） |
| `ios-cas` (binbin323) | Mi 10 Ultra SM8250 | 101 补丁，**真机锁屏**；修过 MobileGestalt local-mac-address 坑（IONetworkController 占位服务） |
| `ios-picasso` (minhtritt1996) | K30 5G SM7250 | 126 补丁，NOTES.md 工程日志+logs/ |
| `ios-qemu` (lgrachov) | QEMU | 111 补丁 |
| `pixelios-kernel` (PixOS) | Pixel 6a Tensor G1 | 106 补丁，锁屏+触摸+8核（**首个非高通**） |
| `ios-topaz-kunzite` | POCO M8 SD6G3 | kunzite 分支，SpringBoard+USB net，GPU WIP |
| `ios-sunfish`/`ios-surya`/`ios-mondrian`/`ios-great-exynos`/`ios-lemonadep` | Pixel4a/POCO X3/K60/Note8/OnePlus9Pro | 84 补丁=**vanilla fork，无实质改动**（早期占位） |

### 生态结论
- ios-sweet 上游 84 补丁是基线；**真实 port 增量 = 设备补丁 - 84**
- 两条 GPU 路线在收敛：**freedreno/Mesa 直出**（sailfish A530 ✅、topaz A610、flame A640、Bergamota A630 进行中）vs **Metal→Vulkan→Turnip**（UniXNU A740、Snapintosh air2ir3）
- 非高通的 Pixel 6a (Tensor) 也能跑——XNU 移植已平台无关化

## 16. 普查第二波：UEFI/UniXNU 生态（2026-10-25 晚）

### ⭐ lilac（MSM8998）UEFI 路线地基已存在

- **`edk2-msm8998`**（edk2-porting/Renegade）：MSM8998 EDK2 UEFI，
  覆盖 7 台同 SoC 设备（sagit/chiron/cheeseburger/dumpling/joan/
  nx563j/mata/ocmdtwl）。**加 lilac = 抄 sagit Device 目录改板级值**
- **`mu-silicium` cheeseburgerPkg**（OnePlus 5，MSM8998）：
  Display✅ Internal Storage✅——**UEFI 在 MSM8998 上已被证明可跑**
- **`ios_sagit`**（MC-XiaoXiao）：另一个独立的"Mi6 跑 iOS"项目
  （与 ios-sweet-sagit 不同源）
- sony 主线内核 `msm8998-sony-xperia-yoshino.dtsi`（sonyxperiadev/kernel，
  475 行三机共享）——比 4.4 stock 更干净的寄存器/GPIO 参照

### ⭐ Y700 Gen4（SM8750）UEFI 三件套齐了

- **`mu-silicium`**：**dodgePkg**（OnePlus 13 SM8750，Display✅ UFS✅
  USB✅ LinuxBoot✅）+ **paganiPkg**（OnePlus 13s，同 SM8750）——
  Y700 的 UEFI port = 抄 dodgePkg 改板级
- **`edk2-gunyah`**（Droid-VM）：crosvm+gunyah UEFI，**已测平台明列
  Y700 Gen4 (tb322fc, SM8750)** 与 SM8850
- **`tb322fc-droidspaces-kernel`**：testkey AVB 漏洞（§15）

### ⭐ UniXNU 新拆分 kit（GPU/驱动工具链，Y700+iOS 通用）

`Adreno740`（原 NativeAdreno 改名，A740 XNU kext）、`AdrenoMetal`
（Metal 前端+metal2vulkan，13★）、`AirNir`（**AIR→NIR→IR3 编译器**）、
`ShengUfs`（UFS 驱动，今日还在更新）、`DarwinBoot`（UEFI bootloader）、
`uefi-sheng`（sheng UEFI fork）——均已 clone。A830(A740 同系) 的
Metal 栈可直接参考；A540 需换 PM4/固件层但 AirNir/IR3 后端通用。

### unixnu.com 挂名的社区 port
`UniXNU-sagit`（dmnakzkahziamnk-a11y，Mi6 MSM8998 的 UniXNU 设备仓）
——仓库目前仅 sheng 模板未落地，跟踪即可。

---

## 17. 2026-10-26 00:10 GUI 到达 + 新情报归档（主线的下一步）

**主线里程碑**：userdata 整卷 fsck 修复回刷后，SpringBoard 已 exec 且
WindowServer/CA 已渲染出真实 UI（"hello" 引导画面）上屏——只是被
旋转 90°+镜像（面板扫描朝向/旋转变换未实现；引导 logo 是 CoreDisplay
按面板方向预旋转的，所以一直是对的）。下一步 = 抓 SpringBoard 用到的
IOMFB 选择器（控制台可见时看 `SWEET FB: <proc> sel N`），据此补
旋转/变换。

**触摸（做锁屏交互直接用）**：sagit(Mi6) 0121 已实机验证，同 MSM8998：
- QUP5 @ **0xc179000**；v2 tag；polled FIFO；read 需二次 START
  （START+addrW 写、START+addrR 读）
- 时钟门：**BLSP1_AHB_CBCR@0x17004** + **QUP5_APPS_CBCR@0x21008**；
  **QUP_IO_MODES = PACK_EN|UNPACK_EN (bit15|14)**；
  **I2C_CLK_CTL@0x400：400K = (14<<16)|28**
- 状态机：RESET→cfg→flags→RUN→CLK→PAUSE→push→RUN→poll
- lilac 差异：ClearPad 用 **RMI4 F11**（Sony dtsi/rmi_f11.c 真值），
  不跟 sagit 的 F12；sagit 还带**锁屏合成手势注入**（可先注入 swipe）
- 骨架：`research/touch-skeleton/lilac_touch_rmi4.c`（sagit 验证版）

**存储**：SD-first/SD-as-appdata 为长期方案——shim 写 sdhci-msm 读
SD 比啃 QMP v3 PHY 简单；后期只把 `/var/containers`（Bundle/Data）
bind-mount 到 SD，keybags/log/preferences 留 NAND；UHS-I ~90MB/s、
4K 随机差，需 A2 卡。当前单卷 NAND 方案继续用。

**CPU 隐藏炸弹**：poplar 实锤 **Kryo280 = ARMv8.0，无 LSE/PAN/UAO**；
sweet 代码若假设 8.1+ 会踩。commpage 需 no-LSE 版；只用 Gold 簇
MPIDR 0x100-103。

**GPU 抄作业**：sailfish（187 补丁）在 Adreno 530 上跑通 Mesa；
A5xx 序列 power probe→CP test→SMMU identity→VM scratch；A540 照抄，
Mesa iOS 交叉构建脚本可复用。

**userspace 工具**：hackios-xnu-userland（fetch-from-ipsw.py /
mkvarskel.py / jb-preinstall.py / prebuilt/userland）——持久化/JB 时用。
UniXNU-sheng：ADSP 固件启动 + IPC router + 双电量计修复。
（Y700/SM8750 线按用户指示暂不投入。）

### 17.1 朝向实验（2026-10-26 01:05）

- v154 增加 `sweetfb_xf=0..7`：拷贝路径整幅重采样（4..7 = 转置+翻转），
  用于试面板朝向；`sweetfb_noconsole=1` 让 UI present 后不再被内核日志覆盖。
- **xf=4 实测**：CA 首帧变成"浅蓝绿渐变 + 白色苹果"（此前 xf=0 时是
  黑底 logo / 后来的 hello），说明变换确实作用在 CA 图层上；竖屏视角下
  苹果仍旋转 90°（叶朝左），需要换 flip 组合。
- v155 修好 `sweetar=<秒>`（之前两次 sed 未命中源码）：每轮可 6 分钟，
  已预打包 `shim-4k-v155-xf{5,6,7}-360-gzdtb.img` 逐一试向。
- 若 4..7 都不对：考虑 (a) 非转置分支的翻转（xf=1/2/3）；
  (b) IOMFB 层实现旋转 selector（需先抓到 CA 的 selector 调用号）。

### 17.2 朝向结论与触摸上滑（2026-10-26 08:20）

- **重要校正**：DroidCam 相机本身是**横装**的；照片里"竖排文字"其实是
  正常竖屏。用户也确认"第一次 hello 看着正常"→ **xf=0 才是正确朝向**；
  xf=4/5/6（转置）反而把画面转/拉坏（xf=4 的"压扁苹果"就是拉伸测试）。
- xf=6 下 hello 可读（因为相机横着装），但真实竖屏是旋转的——放弃转置。
- **合成上滑已生效**：xf=6 轮里 `sweetswipe=270` 成功把 hello 划掉，
  进入空白设置页/主屏（状态栏+home 条都在）；说明 HID 注入链路 OK。
- v158：上滑方向按 `sweetfb_xf` 自适应（xf<4 时沿面板 y 上滑），
  将以 **xf=0 + sweetswipe** 再验证一次"hello → 下一屏"。
- 另：native=1（上报 720x1280）会让 SpringBoard 卡在 appearance
  transition、不再 present；继续用 1125x2436。

### 17.3 hello 完整帧与上滑时机（2026-10-26 10:45）

- xf=0 下 hello 手写体完整显示（相机横装的缘故，照片里是竖排，实际正确）。
- **动画很慢**：从出现到"hello"写完约 7 分钟（无 GPU 的 CPU 渲染），
  270s/480s 的上滑都落在动画中途被忽略；上一轮 xf=6 的 270s 上滑之所以
  成功，是因为那轮显示的是本地化"안녕하세요~"静态图。
- 结论：上滑应安排在动画完成后（≥11 分钟）并**重复多次**；
  待加 `sweetswipe` 重复模式（v159）。
- DroidCam 仍周期性僵死（约 20-30 分钟流后），需在相机设备上重启 app。

### 17.4 hello 是多语言轮播 + 触摸被"中央裁切"挡住（2026-10-26 11:25）

- 观察：hello 在 hello → 你好 → hola… **循环轮播多语言问候**（不是
  动画慢），我们每次抓帧看到的是不同语言，属正常。
- **上滑不生效的真因**：面板只显示 1125×2436 场景的**中央 720×1280**
  带（上下各裁掉 ~578px）。hello 的"从底部上滑"起点在 y≈95%，落在
  可见区外，合成触摸够不到。
- v160：`sweetfulltouch=1` 让合成触摸按整幅场景归一化（x/720、
  y/1280），上滑改为 (360,1200)→(360,450)（94%→35%），每 60s 重复。
- DroidCam 绕过方案：`/override` 后从 **`/video?1280x720` MJPEG 流**
  抽最后一帧（`research/grab_cam.py`），`frame.jpg` 挂死也能观察。

## 17. 第三波：lilac 直用代码 + Y700 SM8750 生态爆发（2026-10-26）

### ⭐⭐ ios-poplar：iOS userland LSE 模拟器（188 行，直接可抄）

`0086-poplar-no-lse.patch`：Kryo280=ARMv8.0 跑不动 iOS 16 用户态里
绕开 capability 检查的 LSE 指令。他们在 kernel 里实现
`sweet_emulate_lse()`（machine_routines_asm.s），用 LDAXR/STLXR
在用户地址上原子模拟：LD<op>（8 种）、SWP、CAS、LDAPR；
CASP 故意留 EXC_BAD_INSTRUCTION。**lilac 跑 userland 的必备补丁**。

### ⭐⭐ Y700 Gen4 = SM8750 的 UniXNU port 已 5 家开花

UniXNU docs/devices 新增 SM8750 设备仓（均已 clone）：
- `UniXNU-Pagani_SM8750`（一加13T）：**UEFI 真机可跑，XNU 到 S1-S6**
- `UniXNU-erhai`（一加 Pad2 Pro，平板同形态）/`UniXNU-hummer`（Ace5 Pro）
  /`UniXNU-dada`（小米15）/`UniXNU-piano`（小米 Pad8 Pro+SunUEFI）
- `UniXNU-myron`（K90PM SM8850）：**`NativeAdreno-myron` 的 `a8xx`
  分支有 `NativeAdrenoChipA8xx`——A840/gen8 寄存器表**（对照高通
  gen8_reg.h 核对，含 CP_GLOBAL_INT/RBBM/ring 全套）。**A830 同 gen8**
- `UniXNU-pong`（Nothing Phone2 SM8+G1）：**home screen 已上屏**+触摸
- `UniXNU-umi`（Mi10 SM8250）：**触摸硬件已验证**（attempt 80 记录）

### ⭐ 其他动向
- `ios-sweet-sagit`：synthetic home gesture 改成从底部 edge band 起
- `ios-s9`：shim M11=GPU SMMU+GMU HFI 消息通道（A630 GMU 路线）
- `Bergamota`：**iOS 26 分支已推**（+Renegade Rust 重写、web flasher）
- `ios-apollo`→改名 **BadApple**：CoreAnimation bridge（libsweet-gl/
  libsweet-ca 内核+用户态两半）+ 手机版 Mesa 构建完成
- `ios-picasso`：手机上有 shell 了（sweetsh+dropbear via CI 构建）
- `ios-mondrian`（K60/POCO F5P SD8+G1）：dyld 库注入+timer unmask
- `UniXNU`：+272，shader cache keying、union lookup、USB terminal
  capture、umi 触摸验证标记
- `hackios-xnu-kernel`：+630（ramfb panel height、LICENSE、合并 PR）

## 18. GPU 路线决策记录（2026-10-26，方向评审）

**隔壁主线已定：sailfish 路线**（freedreno GLES + sweetgl.dylib，
CA 切 GLES）——对 A540 是正确选择，理由：

| 路线 | 实证 | 对 A540 |
|---|---|---|
| freedreno GLES | sailfish A530✅/topaz A610/Bergamota A630 | 唯一同代实证 |
| Metal→Vulkan→Turnip | UniXNU A740✅/flame A640 | Turnip a5xx 支持弱（主力 a6xx+/a7xx+）|
| AIR→NIR（hackios） | 321/456 shader 已翻译，_MTLDevice 未开工 | 远期补充 |

- **内核层共享**：GPU power/CP ring/PM4/zap/SMMU 两条路线都要，
  先 GLES 不浪费工作
- **A830（Y700）才是 Metal→Vulkan 的主场**：gen8 同 A740，UniXNU
  栈+myron a8xx 寄存器表对口，Turnip a8xx 活跃
- 远期折中：hackios AIR→NIR 成熟后可在不换 KMD 的情况下给 A540
  补 Metal shader 能力


## 19. QcomXnuUsbDebug（2026-10-26 群友分享，research/QcomXnuUsbDebug）

xiaoleGun 的高通 XNU USB 调试传输栈：**DWC3 CDC ACM 内核日志通道 +
双向控制 + 正常重启请求 + 按需截图，挂根/进 Android 之前可用、零 ADB**。
目标正是我们的"无串口眼睛"缺口的另一半——PON/DDR 只能给死后快照，
这是**内核活着时的实时双向管道**。

- **XNU 版本对口**：补丁锁 Darwin22 / xnu-8796.141.3——与我们内核同源
- **分层干净**：`usb/` 通用 DWC3（EP0/TRB/CDC，无平台依赖）、
  `soc/Sm8550.h` 单头文件装全部 SoC 常量（GCC/DWC3/SMMU 基址、SID、
  IOVA 域）、`kernel/` XNU 胶水、`scripts/` Mac 侧 host 工具
  （collect-xnu-usb 日志采集、xnu_usb_control 控制、screenshot 截图）
- **官方移植指南** `docs/porting-other-socs.md`：换 SoC = 新写
  `soc/<Name>.h` + 逐项验证 qualify 表（时钟/复位/PHY/SMMU/SID）
- **硬前提** = "固件已准备好的 DEVICE 模式 USB"——lilac 恰好满足：
  ABL fastboot 全程就是 DWC3 device 模式枚举（VID_0FCE），
  时钟/PHY/role 已就绪；SM8750/Y700 同样（fastboot device 模式）
- **MSM8998 利好**：非安全 QSMMUv500/SMMUv2 与 SM8550 同代架构，
  不是 SMMUv3 的坑
- **诚实状态**：作者自注"尚待完整内核链接和实机验收"——早期项目，
  代码组织/文档极好但还没在真机跑通过，移植时按"高潜半成品"对待
- **对我们的意义**：若跑通，kprintf/IOKit 日志直接流进 Mac/主机，
  告别相机拍屏和 PON 猜码；双向控制可下发重启/查询——比现有
  自动化层升一代。移植工作量 = Sm8998.h 常量表（stock DTB 里有
  USB3 DWC3 节点）+ qualify 逐项验证 + XNU 补丁合入


## 20. data-a-live / UniXNU-picasso GPT 方案（2026-10-26 群友分享）

### data-a-live（research/data-a-live）—— 生态最远的真机 port

小米 17 Pro（**pandora，SM8850 = 骁龙8Elite Gen5，Adreno 840**）跑
xnu-8796 + iOS 16.7.16：**GPU 全合成桌面 ~110fps@120Hz**、锁屏/触摸/
按键/亮度通、**8 核全开带调频**、ADSP 通信已起、234 个补丁。

**对 Y700 Gen4 是近乎 1:1 的参照**（SM8750/A830 同属 8Elite/gen8 家族）：

- **GPU 栈完整链路在 Linux 可编**：`tools/turnip/build_ios_linux.sh`
  （meson 交叉 `-Dvulkan-drivers=freedreno -Dfreedreno-kmds=darwin
  -Dtu-darwin-abi-dir` → `libvulkan_freedreno.dylib`，无需 Xcode）；
  `tools/metal/build_plugin_linux.sh`（NativeAdrenoMetal.bundle，
  clang18+ld64.lld+Rust metal2vulkan，WSL 可跑）
- **A8XX 已知差异全部录档**（GPU_PLAN.md）：fence `0x885→0x82c`、
  CP timer `0x980→0x8e7`、GMU timer 重算、BV 读指针 `0x808`；
  `TU_DEBUG=sysmem,nocb` 防 BR/BV 互等卡死（gen8 binning 通病）；
  NativeMetalPlugin.mm 里 iPadOS17 QuartzCore 硬编码地址 iOS16 必须删
- **ios-fuxi 的 backboardd 三拒已解**：mip10/memoryless RGBA16Float/
  第二颜色附件——pandora 全过（VK_EXT_rasterization_order_attachment_
  access 声明问题是 fuxi 181 个帧缓冲拒绝的根因）
- **黑科技**：drm-shim 在 PC 上模拟 A840（chip_id `0x44050a31`），
  离线把 590 个 Metal shader 编成 840 机器码 + 预编译管线缓存打进
  固件包（136 个 backboardd 管线，编译 744ms）
- **双系统成品方案**：userdata 尾部切 `ios` 分区（slot34）+
  boot_b 槽位开机菜单（音量上倒数5秒选 iOS，默认安卓）+
  Magisk guard 模块——**不接电脑也能进 iOS**
- **第三种 rootfs 策略**：ios-fuxi 路线 = iOS 根卷当 userdata 里
  一个固定文件（不改 GPT、不清数据）
- 音频线：SMEM/SMP2P/GLINK/GPR/ADSP 固件已通（喇叭在做）；
  SOCCP 电量计在做

### UniXNU-picasso PR#1：无刷机 GPT 重分区

自写 UEFI 驱动经 `fastboot boot`（纯 RAM）现场改写主+备份 GPT 及
CRC：缩 userdata，尾部新切 `unixnu` 分区（slot34,128GiB）——
**不 flash 任何分区**改完分区表；之后 format userdata+metadata，
Android 自愈。即"Android 必须保持可启动"约束下的双系统分区法，
与我们 METHOD-DEBUG-PORTABLE 的"临时介质→harness"模型完全一致。

**对 lilac**：gen8 特有内容不适用（A540 维持 GLES 路线），但双系统
分区法、bootmgr 菜单、Linux 构建链、ios-fuxi 的"根卷当文件"策略
都可借。lilac userdata 已整卷刷 iOS——将来想要 Android+iOS 共存，
可回退后改走 picasso/fuxi 分区方案重刷。


## 21. 2026-10-26 下午批量更新

- **hackios-xnu-kernel 重构为 HakiOS 公开**（+632，历史重写，
  本地 `hakios-v2` 分支存新树）：1454★，iOS 16.5 用户态
  （xnu-8796.121.2）、自研 EFI loader、UEFI port、Linux WiFi 兼容层、
  QEMU virt。移植杀手锏 `tools/soc-args.py`：**从设备 DTB 自动提取
  全部 16 个 soc_* 常量**（含 PAS 固件 id、IPA fw 名）——就是我们
  METHOD-DEBUG-PORTABLE 的"每机常量表"的现成实现；`devices/` 目录
  即 port 模板。`prebuilt/` 有现成内核/loader。
- **ios-apollo +22**（BadApple）：CA bridge 运行时找 texture 函数表
  + uniform switch，补齐 GL renderer 缺失函数（materials/vibrancy/
  variable blur），CA 自有 image surfaces、backboardd 不再逐帧等
  GPU；壁纸 PNG 走 boot image；touch 每 pulse 上报。
- **ios-sweet-sagit +4**：**fake AKS wrap/unwrap**（AppleKeyStore
  查询应答——数据迁移刚需）+ 采样器改 p_name 匹配；
  **合成 home 手势**：底边带注入 + 定时器重复解锁手势（自动过锁屏）。
- **ios-flame 确认 Metal-on-A640 实机**：Turnip+metal2vulkan，
  backboardd/SpringBoard/app 全 GPU 渲染，滑屏 20-26fps；
  PMIC reboot reason 回 fastboot 的路由与我们同款。
- UniXNU-Pagani_SM8750 +1（build 48 boot image + readback）。


## 22. UniXNU org kit 大爆发（2026-10-26 晚，13 个新仓入库）

UniXNU 把驱动栈拆成独立仓库公开（均含 AGENTS.md 工程记录）：

- `QcomGeniSpi` — GENI SPI 驱动（触摸/外设通道，lilac 也可参考）
- `Ath12kWifi` — ath12k Wi-Fi（QCA 系，Y700/多数新机的 WiFi 芯片族）
- `AppleKeyStoreState` — AKS 密钥存储状态机（sagit fake AKS 同期出现）
- `VerifiedRoot` — verified root/安全链相关
- `GopFramebuffer` — GOP/Legacy/MobileDisplay 呈现层（UEFI→XNU 显示桥）
- `ShengNovatekTouch`/`ShengHidInput`/`ShengPreflight` — 触摸/HID/预检
- `uefi-sheng`/`UniXNU-sm8550-common`/`VirtioMmioBlock`/`XnuPrelink` —
  UEFI、SoC 公共件、virtio、内核预链接
- DarwinBoot clone 失败（可能私有/改名）

均为 SM8550 世代为主，Y700（UEFI 路线）直接受益；QcomGeniSpi/
GopFramebuffer 的寄存器流程对 lilac 触摸/显示也有读法价值。


## 23. UniXNU 官方设备总表（docs/devices/index.md，33 台）

**SM8750 战线（Y700 同芯片，按进度排序）**：
| 设备 | 状态 | 维护者 |
|---|---|---|
| **oneplus13t**（一加13T/Pagani） | **XNU S1→S6 已到**，root device search panic | IssacL04 |
| hummer（一加 Ace5 Pro） | UEFI 层通，XNU CI 试跑 | 2426120557 |
| dada（小米15） | UEFI 固件通，XNU 未跑 | 7Night-kqx |
| piano（小米 Pad8 Pro） | 内核 CI 编译+prelink，未上平板 | code002-2 |
| erhai（一加 Pad2 Pro） | XNU entry bring-up | wally001012-cyber |

**关键情报**：SM8750 全军**还没有一台挂过根**——卡点就是
oneplus13t 的 "root device search"。**我们 lilac 的 sweet-UFS 挂根
+launchd 已经越过了这条线**——UFS root 实现是整个 SM8750 生态的
缺口知识，隔壁的 `sweet_ufs`/ufsroot 路径反而是领先件。

**其他重要行**：
- **cheeseburger（一加5，MSM8998!）**在 UniXNU 里已到 "XNU entry
  bar"——**我们 SoC 走 UEFI 路线的存在性证明**
- giulia（一加 Ace5，SM8650）：Hello/Setup+GUI 已上屏
- phy120（Find X7 Ultra，SM8650）：开机菜单已通
- guacamole（一加7 Pro）：iOS 16.7.16 userland 已进
- droidvm（Gunyah 虚拟机）：iPadOS 17 锁屏+桌面+virtio-net
- uke（小米 Pad7，SM7675）：XNU entry，等 root
- zeta（Surface Duo 2）：UEFI+菜单+payload 通，kernel 卡
- 每设备页记录：分区几何/prelink/固件/ADT/确切 boot 命令——
  正是我们常量表模板的官方版


## 24. 🔥 elden = Y700 Gen4 本机已有 UniXNU port（2026-10-26 晚）

`research/UNIXNU_elden`（jerry-2009）：**Lenovo Legion Y700 四代 TB322FC，
代号 elden，SM8750P**——我们自己的目标平板已有人在做格式 2 设备仓。

**进度**（docs/PHASE*.md 全套状态文档）：
- 阶段1 完成：UEFI 菜单+GOP 显示+音量键+FAT payload，**同一镜像两次
  实机 RAM 冷启动验收**
- 阶段2.1/2.2 完成：live FDT/内存保留区/ADT/boot CPU/boot-args 全审计；
  **57 项补丁、4KiB XNU、预链接 kernel.macho 已生成**
- **目标竟是 iPadOS 17.7.11 + iPad7,1(j120ap) 身份 + xnu-10063
  （Darwin 23）**——直接奔 iPadOS 17 去，Oryon PAC 红利
- 未做：DarwinBoot 打包、XNU 实机启动——**正好停在我们即将接力的位置**

配套：`unixnu.com/zh/devices/` 官方总表（~100 设备，比仓内 index 全）。
新补 clone：`UniXNU-pdx203`（Sony Xperia 1 II, SM8250——Sony 本家
UEFI 参照）、`UniXNU-fairlady`（一加15T）、`UniXNU-cheeseburger`
（一加5, MSM8998, UEFI 路线实证）。

**代号勘误**：myron = Redmi K90 Pro Max / Poco F8 Ultra（SM8850）——
Y700 Gen5 的直系参照；elden 才是 Y700 Gen4 本机。


## 25. lilac 亲兄弟普查（unixnu.com 官方设备表，MSM8998 全收录）

unixnu.com/zh/devices 上的 MSM8998 端口全集（Sony 系仅 pdx203=SM8250，
**lilac/poplar/maple 均不在 UniXNU 系**——我们是唯一 Sony 路线）：

| 代号 | 设备 | 仓 | 路线/状态 |
|---|---|---|---|
| sagit | 小米6 | dmnakzkahziamnk-a11y | UniXNU + ios-sweet-sagit 双仓（触摸已通） |
| chiron | 小米 MIX2 | `ios-party`（to-mid/sbccc1888 两 fork） | **HackiOS-8796 主线 + xnu-10063 基线分支并存**——两代 XNU 都在 MSM8998 上玩过 |
| cheeseburger | 一加5 | DinnerABC/lss717/maozedongae | UniXNU 格式2；**B线：DarwinBoot+4KiB XNU+stock ABL，目标 iPhone10,2 iOS16.7.16，用 iPad7,1/iPadOS17.7.11 当 MSM8998 隔离测试件** |
| nash | Moto Z2F | fcxuhaq3 | 同上 B 线思路 |

**对我们的意义**：
1. MSM8998 上 **4KiB XNU + DarwinBoot（UEFI）也被实证**——lilac 将来
   若换 UEFI 底座有同 SoC 先例（cheeseburger B 线）
2. `ios-party`/chiron 把 HackiOS 8796 和 xnu-10063 两条基线都放在
   MSM8998 上——**post-16 XNU 在我们 SoC 上的可行性有人趟过**
3. iPad7,1/iPadOS17.7.11 被当 "MSM8998 隔离测试件"——无 PAC 身份
   做新内核 bring-up 已成社区通用技巧，与 elden 的选择互证


---

## §26 日志传输双雄：nabu ESP 读回 + vermeer USB CDC（2026-10-26）

群友新货，两条"内核日志出机"的互补路线，均已**真机验证**：

### nabu-xnu-log-readback（zzweiqing，米板5/SM8150）

XNU console 钩子（编译期注入 `serial_putc_crlf`）→ 4MiB 静态 BSS
RAM 环（try-lock，竞争即弃绝不死等）→ **普通内核线程**写 ESP 里
预分配的 `XNU2LOG.BIN` → 复位进 Android/Recovery 后 ADB **只读**拉回。

硬核点：
- **卷归属证明链**：GPT 主备表 CRC → ESP GUID/名 → FAT32 BPB →
  双 FAT 逐块一致 → 目录链唯一文件 → `NABUCFG2` 配置块 → 窗口
  不与 OS 区重叠——**任何一步不过就拒写**，绝不"看起来像就写"。
- **双槽提交**：payload WRITE(10)+FUA → SYNC CACHE → header(CRC)
  → SYNC CACHE；读回按 sequence 选最新且校验通过的槽。
- **panic 路径零磁盘 I/O**——panic 只落 RAM 环，已提交槽保留最后态。
- 2026-10-26 实测：Recovery 只读回 **15,303 字节真 XNU 文本**。

对 lilac 的意义：**"内核线程 → UFS 写 + FUA + SYNC"跨复位存活**
已被同代 UFS 设备实锤——我们 shim 期 WRITE10+FUA 不持久的失败，
差别在"写入者是谁"：shim（存储栈未起）vs 内核线程（驱动已活）。
appslog(sda58) 磁盘日志器的路**通的**；归属证明链照抄到 appslog
边界即可（我们没有 ESP，但 appslog 是现成的日志分区）。

### ios-vermeer-lab（xyyyds0106，红米K70/SM8550）

SM8550 全实验室，已到 Hello/setup 界面、SpringBoard 在事件循环，
正在啃触摸冻结。三件东西对我们有直接价值：

1. **`vermeer_usb_debug.c`（456 行）：真机验收过的简化版 USB CDC**——
   `#if defined(ARM64_BOARD_CONFIG_SWEET)` **就是 sweet 系代码**！
   复用 ABL PHY/时钟，全程不改 GCC/SMMU/PMIC；16KiB DMA arena；
   SM8550 侧只需一条 identity SMMU 路由（lilac 无 SMMU 连这步都省）。
   实机：Windows Usbser COM6、108KB 早期日志+崩溃日志、ping/status/
   replay/sample 全通、close/reopen 活。boot-arg `vermeer_usb=1` 选择加入。
   **对 lilac 是比 QcomXnuUsbDebug 更贴的起点**：同家族、轻十倍、
   真机验证过；缺 panic drain/截图/重启（QcomXnuUsbDebug 的长项）。
2. **GUI 采样器（sample 命令）**：内核线程定期存用户线程栈 +
   dyld 私有镜像路径/基址 → USB 查询回传 → 可符号化——
   "画面冻结但系统活着"的专用诊断，GUI 调试期直接抄。
3. **`frame`/`input` 只读计数器**：提交/呈现帧数、拷贝字节、
   丢失面 + 触摸入口/HID 分发数——零侵入观测 GUI 管线活没活。

路线建议更新：**lilac 移植第一跳用 vermeer 薄驱动起步**
（枚举+日志流+查询，几天工作量），QcomXnuUsbDebug 作为
二期（panic drain/截图/双向控制/重启）。


---

## §27 nabu-usb-cdc：QcomXnuUsbDebug 首个真机验收 port（2026-10-27）

`github.com/Lux12138/nabu-usb-cdc`——小米平板5（SM8150）跑 **iPadOS
17.7.11（XNU 21H461）**，CDC ACM 上板实录全档：COM3 枚举 ~25-32s、
单轮 10,806B/179 行内核日志、**含 APFS 挂载与 launchd/dyld AMFI
拒绝正文**（`'/sbin/launchd' is adhoc signed`/`unsuitable CT policy 0`）。

### 对 lilac 的直接修正

1. **覆盖面更正**：userspace 的 AMFI 拒绝**会**经过 kernel console
   出 USB——上午交接文档里"只管 kernel console"偏保守，AMFI
   战场上 launchd/dyld 拒绝正文是能实时看到的。
2. **他们最苦的仗我们不用打**：r5-r7 全耗在 SMMU（SID 0x140 被固件
   占用→identity lease→S2CR TYPE 被重编码 FAULT→bypass-bank 才通）。
   **lilac USB 无 SMMU，整段省略**——这就是"无 iommus"判定的红利。
3. **他们确实做了 Prepare 层**（GCC/复位/PHY 冷启部分）——lilac 的
   ABL fastboot 把这些训得更好，大概率更省；但若 qualify 报"状态未
   就绪"，`QcomUsbPrepare.c` 的 SM8150 序列是同代最近参照。

### 普适踩坑（跨设备，全部录档 docs/03-traps.md）

- **panic 文本进不了串口是代码顺序问题**：`panic_spin_forever()` 里
  restart hook 排在 `panic_drain()` 之前→drain 永远执行不到。
  **我们接入时 drain 必须排在复位路径前**；且"串口没有 panic"
  ≠"没有 panic"（无 `QCOM PANIC END` 不能反证）。
- **WDT 名义 bite ≠ 实际**：写 240s 实测 ~40s 就咬——lilac 的
  32,765Hz 计数同理，先标定再规划。
- **PON 不能判复位源**：WDT 复位与 PSCI 复位同值 0x80041——
  判"内核跑没跑过"只能看 COM 口出没出现。
- **内核侧 hang-reset 不可靠**：只有平台侧（bootloader/UEFI）武装的
  硬件狗能兜底 panic 级挂死——印证我们 shim 期武装 WDT 的设计。
- **主机侧陷阱**：PnP 出现后 +0.5s 才能开 COM；**必须先置 DTR**
  （设备仅 dtr=1 才发 IN，否则"零字节"是假阴性）；捕获必须在
  boot 前启动（窗口 ~32s）；短超时连读到端口消失。
- **标记不可见性**：只写内存 ring 的标记"屏幕没显示"≠"没执行"——
  和我们 DDR cell 的判读规则一致：判"本轮到哪"要用
  **只有本轮可能出现的字符串**。
- **packaging**：`--trust-cache` 是独立打包参数，缺了内核打
  `no external trust caches found`——elden/iPadOS 路线同注意。


---

## §28 arm64e→arm64 强制转换路线评估（2026-10-27）

群友在搞的"剥 PAC"方向，参照系是 `research/Bergamota`（Poco F1/
SD845，sweet 同族）：`docs/IOS18_FEASIBILITY.md`（149 行指令普查）
+ `IOS18_PORT.md`（PoC 实录）+ `tools/pacstrip.py`。

**普查结论（623.4M 指令全扫）**：PAC 类全部有同尺寸 ARMv8.0
替换（HINT 空间本 NOP；RETAB→RET、BLRAA→BLR、PACIA→NOP 等）；
唯一不可 1:1 的是 FJCVTZS（474 处，仅 JSC/WebCore）。真正成本在
① xnu-11215 级内核契约（slide-info v5/新 trap/commpage）
② A12+ 硬件服务假设 ③ 2.4GB 缓存+全二进制重写+CS 绕过。
作者自估 SpringBoard-on-18 = **5-9 人月**；PoC 1-3 天（目前仅
静态验证，`sweetarm64e=1`+AMFI op0x5a 补丁已进树未跑机）。

**关键取件技巧**：iOS 18 restore ramdisk = 未加密完整 arm64e
用户态（dyld+116 dylib 真 fixups）；dyld cache 提取件不可加载。
iOS18 dyld 在 shared region magic 不符时自动无缓存从盘加载。

**对我们的定位**：
- Y700/Oryon：指令全有 → 只需剥 PAC 一类 = 绕开 Apple 私有
  PAC 契约的最短路；瓶颈只剩 xnu-11215 内核（=UniXNU 主线方向）。
  iPadOS 18+ 从"封顶"变"难但有路"。
- lilac/Kryo280(ARMv8.0)：比 SD845 更缺指令（LRCPC/DotProd/FP16），
  重写面更大 + 内核仍 8796——理论可破 16 天花板，需先换内核代
  （chiron xnu-10063 基线先例），远期项不进近期计划。

## §29 六连情报大扫荡（2026-10-28 晚，用户六连发）

### A. HID 到 userland 的正路（`D:\Desktop\iOS HID.txt`，群友解答）
- **核心**：触摸 IC 驱动只是 transport，backboardd/SpringBoard 永不直接读它。
  必须经 IOHIDFamily 发布 Digitizer/Touch Screen HID 设备再注入事件：
  `touch IC → NativeHidInput(IOHIDDevice) → IOHIDEventDriver →
  IOHIDEventSystem → backboardd → SpringBoard`。
- 参考文件已全部在库：`UniXNU-sheng/package/HidInputProbe.cpp`（= myron 同款：
  :192 `OSKextLoadKextWithIdentifier("com.apple.iokit.IOHIDFamily")` +
  match IOHIDEventDriver；:216-232 `init→attach(resource)→start(resource)`）、
  `ShengHidInput/NativeHidInput.cpp`、`UniXNU/drivers/NativeHidInput/`、
  `UniXNU-myron/drivers/NativeHidInput`。
- 描述符要点：Usage Page 0x0D/Usage 0x04、独立 digitizer 服务（**不可**做成
  keyboard-first 混合描述符——backboardd 按 primary usage+Built-In 匹配）、
  X/Y logical min/max 必须覆盖面板、TipSwitch/InRange/ContactID/ContactCount、
  report IDs。时间戳用 `mach_continuous_time`；myron 有 edge-tip 兜底
  wrapper（NativeHidInput.cpp:54-90，vtable copy+dispatch 替换）。
- **重要纠偏**：`backboardd 不起 ≠ 触摸问题`——它还依赖
  IOMobileFramebuffer/IOGPU/IOSurface + launchd/bootstrap + entitlements；
  HID 服务存在但 backboardd 退出时先查显示/GPU/sandbox 的退出原因行。
- **与 lilac 触摸骨架对接**：`research/touch-skeleton/lilac_touch_rmi4.c`
  （Synaptics clearpad@2c）是 IC 侧；需在其上叠 NativeHidInput 同款
  IOHIDDevice 发布层才算"接到 userland"。
- **Y700 更省事**：PaganiInput（见下）已是 SM8750 上验证可用的
  original-ABI HID 触摸驱动（S3910/GENI SPI）——elden 触摸大概率同系。

### B. "Mu 侧 WDT 打开就可以躺"——群友口诀核实
- 与 nabu-usb-cdc 实测互相印证：**平台侧（Mu/firmware）武装的硬件狗是
  唯一被证明可靠的 hang 复位**；内核自理的 panic/reboot 在硬死时指望不上。
- 但四条验收铁律（我们文档已定，此处重申）：
  ① 必须**读回**确认真的 armed，不是"配置了"；② 名义超时不可信——
  nabu 名义 240s 实测 ~40s 咬，**bite 必先标定**；③ 记录复位落点
  （fastboot/recovery/充电图标——lilac 禁 PSHOLD）；④ PON 判不了复位源，
  靠 CDC 有无/日志/其他证据交叉。
- 对 lilac：我们 shim 期武装 WDT 的既有设计就是"Mu 侧"的等价物——
  **结论：口诀正确，前提是把"武装+标定+落点"三件事先做扎实再躺**。
- 对 Y700/UniXNU：SM8750 上 WDT 是否 EL1 可写待探（方法论移植表已列）。

### C. unixnu.com/porting/log-capture（官方方法论文档）
- 官方分阶段模型与我们矩阵同构：固件日志（Advanced Logger）→
  XNU 入口（UART/fbcon）→ 持久存储（保留区+内核写+Linux/Recovery 读）
  → 自动化回归（定时回 bootloader + host runner + 按 boot ID 的证据目录）。
- **sheng 参考件**（官方点名）：`BootLog.c`、`BootReset.c`、
  `BootResetCore.h`、`package/linux-log/`、`scripts/read-sheng-log.py`
  ——UEFI 侧的日志环+复位+Linux 读回全实现，UniXNU 仓内可查。
- **独有新工具**：**OneSend QR 导出**——固件期日志经 QR 帧外带，
  Up/Down 或 j/k 调转速；文件名带 model/date/time/revision/checkpoint。
  给我们：①②期（shim/早期 XNU）在相机不稳时多一条**不依赖 USB 的
  日志外带通道**；Y700 UEFI 期直接可用。
- host runner 规范与我们 fire_harvest 同构（boot→观察返回→reader→
  decode→确认 bootloader 状态；超时记失败阶段+保留半成品证据）——
  **我们的方法论被官方文档独立印证**。

### D. iPadOS27 GPU parity 分支（UniXNU 三件套，sheng 主线、Y700 直接受益）
- **Adreno740/ipados27**（领先主干 35 commits）：
  msm hangcheck + **GPU restart with replay**（掉驱动可恢复）、
  按需 GPU 页表 + 2^ias 地址空间、IO-coherent owned BOs、
  BO pool 分块增长（免 XNU contiguous search）、GPU restart 后保客户端、
  SMMU fault 收尾→restart、render server 读 userdata import region。
- **AdrenoMetal/ipados27**（~18 commits）：
  **encoding thread 默认开**（encoder 调用闭包入队，独立线程跑）、
  mimalloc 全局分配器、Core Image kernels by name、ahead-compiled
  pipelines、Apple 语义的 waits/imports/heaps/compiler 修复、
  block-compressed layouts、RenderBox、
  **draw-stats 诊断**（/private/var/ngpu/debug/draw-stats）+ 失败首尾日志。
- **GopFramebuffer/ipados27**（2 commits）：swapped surface 保留 client
  mapping；**向 GPU client 供 half-float 帧做转换**（GOP↔GPU 桥接）。
- 定位：A7xx/A8xx 驱动栈——**对 lilac(A540) 仅架构参考；对 Y700 是
  正主升级**（SM8750P 的 A830 与 sheng A750/A740 同代架构族）。
  "iPadOS27 parity" 意味渲染路径正在向 iPadOS 26 世代对齐——天花板情报。

### E. 🔥 baozi977/xzp-ios —— maple（XZ Premium SO-04J）已通 stage4，同 SoC 亲兄弟
- **进度（README 声明，reports/ 佐证）**：Sony 自建 UEFI（edk2-msm8998 钉版，
  SEC/4KiB MMU/DXE/自研 DXE 驱动）→ 源构建 **XNU 8796.121.2**（Darwin 22.5.0）
  → UniXNU 菜单+Sony 显示修复+Apple ABI 模拟 → **stage4：自研 UFS 驱动
  （控制器同一 0x01da4000）直读真 Apple APFS system image →
  `kern.redwood_switch_root` → 原版 Apple launchd "Early boot complete" +
  notifyd/cfprefsd 工作 + IOSurface 接口 80 检 0 失**。
- **对 lilac 可直接搬的神器**：
  1. **1088MiB 内存 trick**——1GiB→XNU 选 4K 软件页→共享缓存 16K 签名段被
     拒；改成 1088MiB 让 XNU 用 16KiB 软件页跑在 4K 硬件颗粒上。
     **4K 硬件跑 16K 页签名用户态的官方解法**，反向也启发我们的页表取舍。
  2. **APFS 原生根卷**：Android 把 system.apfs 分段推到未加密
     `/data/xzpios-stage4/`，XNU UFS 驱动直接挂真 Apple 镜像——比我们 HFS
     rootfs 高一代，**也是 iOS17+/iPadOS 的必需品**（17 起无 HFS 根）。
  3. **无 Mac 的 XNU 构建**：阿里云 GCC9.4/binutils2.35.2 源构建
     xnu-8796 全过程（edk2 同链）——Mac 依赖的潜在解绑路径。
  4. Sony ramoops/pstore console + SCM 定时复位 90s 自回 UEFI/Android——
     与我们的 WDT/自回模式同构且**同为 Sony Yoshino 平台实机验证**。
  5. `kern.redwood_switch_root` —— XNU 自带 switch_root，换根不用自研。
- 差异提醒：maple 是 4K 面板（3840×2160），lilac 720×1280；显示/触摸
  硬件不同，但 SoC/UFS/PMIC/电源域与 Yoshino 主板件 99% 相同
  （sonyxperiadev 官方 DT 原话）。
- 他们缺而我们领先：真 GUI（hello/WindowServer/SpringBoard）、USB CDC、
  PON/DDR 取证体系。他们领先：APFS 根、IOSurface、UEFI 底座、源构建链。
  **强互补，且 maple 是 lilac 一奶同胞（Yoshino 三兄弟）**。

### F. 全仓 sweep（11 仓有新货，已 fetch 入库）
| 仓 | 新 | 关键变化 |
|---|---|---|
| **UniXNU-Pagani_SM8750** | +43 | **🔥 elden 最近亲**（一加13T/SM8750）：build39 进 **iPadOS 17.7.11 系统界面**（4GiB DarwinBoot 窗口+1GiB RAM Data+CPU fb+60Hz 软刷新）；build63 **8核 SMP + 触摸可用**；Clutch pset 跨 8 核修复；PaganiPanel（真 AppleARMBacklight 血统，DCS 0x51/0x28/0x29 命令 FIFO）；launchd 停 8 服务策略（identityservicesd/locationd/CommCenter/bluetoothd/PerfPowerServices/iomfb_fdr_loader/iconservicesagent/watchdogd）；IOHIDEventDriver 等 IOHIDResource 再绑 |
| **UniXNU-hummer** | +98 | 整仓改基底=Pagani 移植（同 SM8750/同 21H461 IPSW）——**Pagani 配方正在 SM8750 家族内复制**，elden 可直接跟 |
| **data-a-live** | +66 | GPU 毕业后进军 **iOS 音频栈**：VirtualAudio/IOAudio2Device、喇叭功放 GPIO174、ring/silent switch ADT——我们 GUI 之后的下一站样板 |
| **UniXNU-nash** | +44 | MSM8998 上 `build-arm-driver.py` 只读 UFS probe：**先开全部 UFS GCC 时钟再 GDSC、AXI RCG 先于 branch 时钟、逐写 marker**——与我们 marker 法独立印证，UFS 时序表可对照 |
| **UniXNU-pong** | +26 | SM8475 iOS 16.6.1 已到桌面+触摸；A730 Metal 未验 |
| **UniXNU-picasso** | +3 | **🔥 CDC-ACM console 的 UniXNU 补丁版**：SM7250 DWC3@0x0a600000+QSCRATCH+0xf8800+GCC@0x100000，早期 bsd_init 轮询→内核线程交接，1209:0001 @480Mbps，完整内核日志拉回+macOS 采集脚本——**第三份真机验证的 CDC 参考（且是 patch 格式）** |
| **UniXNU-cheeseburger** | +11 | **🔥 MSM8998 走 iPad7,1 iPadOS 17.7.11 路线**（B3 隔离夹具）：dyld cache 签名/AMFI 兼容 args/DarwinBoot 窗口扩容全踩过——**"无 PAC 的 MSM8998 上 iPadOS17"已是社区实操，lilac 天花板可能不止 iOS16** |
| **UniXNU-dada** | +1 | SM8650 机 userland **已到 SpringBoard**（+UFS 诊断日志） |
| **QcomXnuUsbDebug** | +1 | 新 commit：完整内核**+用户**日志整合（sysctl+paged 收集器+CRC+原子重试+coverage gate；28+15+28 检过；仍待真机验收） |
| **UniXNU** | +149 | 全 docs 自动化（设备记录自动生成/发布）、porting 指南扩 GPU 内存路径/mic/WCN7850——无代码变更但情报密度升高 |
| **Bergamota** | +223 | 大量新增（pacstrip/iOS18 线持续推进，未细读，标记待深挖） |

- **新仓发现**：`polygraphene/android_device_lenovo_TB322FC`——
  **Y700 Gen4 的 TWRP 设备树**（锁机可 EDL+testkey 刷）→ Y700 的
  Recovery 读取环境有着落了（nabu 式 ESP 读回的前置条件）。
- **lilac 天花板重估**：cheeseburger 的 iPad7,1/iPadOS17.7.11 路线 +
  xzp-ios 的 APFS 根 + 1088MiB trick 组合起来——MSM8998 理论上可以
  摸到 iPadOS 17 userland（arm64 切片还在）。近期仍聚焦 iOS16 完全体，
  但"16 封顶"从硬墙降为软墙，记入远期选项。

## §30 群友"显示控制器"方法论核实 + unixnu-nativemobiledisplay 成品件（2026-10-29）

### 群友方法论（逐条核实 → 全部成立且已有上游实现）
1. **"别用 framebuffer copy，会非常卡"** → 正确。对应成品：
   `research/unixnu-nativemobiledisplay`（RigoLigoRLC，SM-T733/SM7325 实机验证）。
   **NativeDpuSurface.cpp**（790行）：把每张待呈现 IOSurface 的物理页
   映射进**显示 SMMU CB4**（两条 32MiB IOVA），按页属性选 MAIR
   （WB→coherent、Normal NC→NC、managed-RT 按策略），store barrier 发表
   → TLB 同步 → **VIG0 pipe 地址直接指 IOSurface IOVA → CTL0 flush 切换**。
   **零 CPU 拷贝、零 cache 维护**——群友说的"地址映射"就是这玩意。
2. **"高通显示控制器也有缩放实现，软件缩放很卡"** → 正确。
   SDE SSPP pipe 的 src/dst rect + scaler 寄存器组都在 offset 表里
   （`NativeDpuScanout.cpp` 的 PipeOffsets，源自下游 `sde_hw_sspp`）——
   源面尺寸 ≠ 面板分辨率时让 pipe 硬件缩放。
3. **"调试时分辨率指定最低的 ~600×300"** → 部分适用。
   对固定 GRAM 的 cmd 面板（lilac 720×1280）是"**缩小源面**再让 pipe
   放大"省渲染开销；对 Y700 高刷屏则真有 mode 可选。
4. **"先锁 1fps，调度搞不好会卡死"** → 正确且**机制现成**：
   `sheng-vsync=<Hz>` boot-arg——GOP scanout 无 vblank 中断时由定时器
   work-loop 发原版 vsync 消息；锁到 =1 就是群友说的"一秒一帧"。
   带 DPU 中断时走 INTF1 vblank→frame count→work loop，天然 pacing。
5. **"先搞 CPU 调度"** → 正确。Pagani 先例：先修 Clutch pset 跨 8 核
   再验显示。我们 cpus=1 状态下 unbounded 渲染循环必饿死系统——
   锁帧正是兜底；`ArmCpu` kit（GIC+timer+CPU start）是 SMP 底座。

### 附赠神器（同一个仓）
- **`native_legacy_frame_profile_dump`**：512 条完成请求历史，
  每行记 composition_start/accepted/read_fence_active/producer_ready/
  dpu_submit/display_lower_upper 的连续时钟 us——**呈现延迟全链路
  仪表化白拿**，比我们自己加 printf 高一个量级。
- **完成类型**：1=surface / 2=blanking / 3=firmware fallback / 4=dropped
  ——呈现失败模式已分类，排错直接读类型。
- **GPU 协调**：GPU scheduler 给 surface backing 加 read reservation，
  DPU 扫描期间禁止 GPU 覆写；**CPU 产生的 surface 无需 GPU 依赖**——
  **A540 还没通也能先上 DPU scanout**（重大：显示零拷贝不等 GPU！）。

### lilac 移植要点（MSM8998 = SDE v1.x，比 SM7325 老一代）
- 换寄存器表：`sony-kernel-4.4` 里 msm8998 `sde_hw_*`/`mdss_mdp` 头文件
  就是 offset 来源（MDP/SSP/CTL/LM/INTF 结构同族不同址）。
- **DSI cmd-mode**：scanout = MDP→DSI 写 GRAM，用 CTL kick +
  done/TE 中断代替连续 INTF vblank；我们 fbcon 能显示说明面板侧
  有现行通路（cmd/video 待实测——疑点待硬件确认）。
- **显示 SMMU 风险**（诚实标注）：mdss 的 iommus SID 是否同样受
  `hyp_secure_alloc` 安全域牵制未知——v237 GPU 结论可能同样适用；
  备选 = 显示 pipe 直打 PA 的 passthrough CB（参照 picasso USB 的
  "无 SMMU 直打"经验）。
- Pagani（Y700 参照系）：CPU fb → 此 DPU scanout 是其后继升级路线，
  SM8750 DPU 与 SM7325 同代更近。

### UniXNU org 补漏（本轮新 clone 7 个 kit）
`ArmCpu`（GIC/timer/CPU start）、`ArmDTPlatform`、`ArmSmmu4K`
（GPU/存储 SMMU 4K 页）、`ArmVirtPlatform`、`RamBlock`（RAM Data 卷
+稀疏种子）、`SoftwareAES`、`VirtioMmioConsole`——
org 47 仓自此**全部入库**（本地 68 仓）。

## §31 Y700 Gen4 的正主 Linux 内核：h0cheung/tb322fc-linux-kernel（2026-10-29）

### 定位结论
- `mydanyi/armadaos-freedom`（128★，1157 commits）才是 Y700 Gen4/Gen5
  的真身项目——ArmadaOS fork + **kShimC 多系统启动**（中文菜单已实机验证），
  不是 hashtagbasit 那个从没真机启动过的 SteamOS 分支。
- 其板级 DTS 原样取自 **`h0cheung/tb322fc-linux-kernel`**（v7.2.8-elden
  分支，GEEKiDoS/linux fork，作者 Pengyu Luo）——**这就是 lilac 项目里
  sony-kernel-4.4 的 Y700 等价物：权威硬件常量源**。
- 已稀疏检出入库 `research/tb322fc-linux-kernel`：
  `sm8750-lenovo-elden.dts`（2471行手写）+ `sm8750.dtsi`（8051行 SoC 全集）。

### 挖到的硬件情报（实机验证过的）
- **设备树身份**：`lenovo,elden` + `qcom,sm8750`——与 UniXNU elden 仓
  代号完全对上。
- **触摸**：**Novatek NT36536 on SPI4**（QUP SPI，10MHz，固件
  `novatek_ts_csot_3k_fw.bin`）——**不是 Pagani 的 Synaptics S3910**！
  坐标 19041×30401（即 1904×3040 屏 ×10）。UniXNU 的
  `ShengNovatekTouch` kit 正好是 Novatek 系驱动——**Y700 触摸直接对口**。
- **显示**：**dual-DSI bonded**（dsi0 master + dsi1 共 dsi0_phy PLL），
  mdss iommus SID `0x800/ctx2`（接口 SID 0x1003-0x1005 系列），
  splash_mem `0xfc800000`。
- **PMIC 家族**：pm8550 + pm8550ve + pmih0108 + pmk8550（SM8750 全套）。
- **热区**：CPU 12 区 + GPU 8 区，junction 105℃/滞回5℃（库存阈值）。
- **USB**：双 Type-C 口共一个控制器切换（eusb_repeater @I2C 0x4f +
  eusb_mux），usb-role-switch。

### 🔑 Qualcomm 地址复用定律（本次最大发现）
SM8750 的基址与 SM7325/SM7250 **逐字节相同**：
| 块 | SM8750(elden) | SM7325(nativemobiledisplay) | SM7250(picasso) |
|---|---|---|---|
| DWC3 | 0x0a600000 | — | 0x0a600000 |
| MDSS/DPU | 0x0ae00000 | 0x0ae00000 | — |
| apps_smmu | 0x15000000 | 0x15000000 | 0x15000000 |
| GCC | 0x00100000 | — | 0x00100000 |
| SPMI | 0x0c400000 | — | — |
| TLMM | 0x0f100000 | — | — |
| UFS hc | 0x07760000 | — | — |

→ **NativeDpuScanout 的寄存器框架对 Y700 大概率近乎直译**
（DPU 基址相同，只需换 SDE 代际 offset 表）；picasso CDC 的 DWC3 代码
在 SM8750 上基址都不用改。

### armadaos-freedom 的可移植方法（kShimC 哲学 = 我们的 SWEET shim 镜像）
- **kShimC**：4MiB runtime 打进 Android boot image 提供多系统菜单——
  概念上与我们的 shim 完全相同（不刷分区、菜单选目标系统、可回 Android）。
- **SMMU boot-handoff 知识**：`qcom,preserve-boot-mappings` +
  `0146-iommu-arm-smmu-elden-boot-handoff.patch`——**保留 bootloader
  SMMU 映射的交接手法**，正是我们 GOP/显示直扫要用的同款思路。
- **DT 修补哲学**：ramoops `0xc2000000`/splash `0xfc800000` 保留地址
  但 status=disabled（未验证先停用）；memory 由 kShim handoff 重建；
  mdss 去 iommus——**谨慎值标定的示范**。
- 实机已验证：kShimC 中文菜单、Android/Linux 双启动、触摸（坐标修正后）、
  Steam 会话重开显示、G9 手柄。长期稳定性在验中。
- 五代（baldur/SM8850）共用内核但 DT/载荷独立——boot 镜像不可互刷
  （我们 elden 专属配置同理）。

### 对周末计划的影响
Y700 的"硬件宪法"已就位：`tb322fc-linux-kernel` DTS 当寄存器真源 +
`armadaos-freedom` 当 boot-handoff/方法论参照 + `UNIXNU_elden` 当 fork
基底 + `Pagani_SM8750` 当 SoC 配方——**四件套齐，比 lilac 当年的起点
高了一个数量级**。

## §32 (2026-10-30) GPU 全景：三条已验证路径 + sagit 完成态

**本轮核心问题：有没有人真的把 GPU 驱动起来了？答案：有，而且三条路都通。**

### 路径对比（全部真机验证）

| 路径 | 代表 | GPU | 栈 | 状态 |
|---|---|---|---|---|
| **原生 Metal** | `ios_sagit` | **A540（lilac 同款！）** | 内核 QcomGPU + 用户态 QcomMTL(_MTLDevice 子类) + 自研 AIR→NIR→a5xx 编译器 | 系统合成器单启动 22 笔 GPU 作业；GPU surface 经显示 MMU→DPU 零拷贝上屏全对；Metal0.77/GPU1.88；完整 UI 动画仍 WIP |
| **Turnip+metal2vulkan** | `data-a-live`(pandora) | A840/SM8850 | 内核驱动(msm-DRM式user client) + Mesa Turnip(darwin后端,iOS16 CI交叉编译) + UniXNU NativeMetal | **GPU 合成 UI ~110fps@120Hz**，8核DVFS+idle，ADSP已通 |
| 同上 | `ios-flame`(Pixel4) | A640/SM8150 | 同上（SweetMetal 模板→正在迁 UniXNU 栈） | iOS16.7.16 GPU 合成 20-26fps；**WCN3990 WiFi 用户态驱动(wland)、USB 以太网+SSH+内核文件服务+实时内核日志**——全是现成的传输/外设参考 |
| Mesa GLES | `hakios` | A642L/SD778G | 内核 HakiosGPU(msm DRM 请求) + freedreno GLES；AIR→NIR→ir3 Metal 翻译 WIP(321/456 模块到 ir3，54 已上机) | GLES 已渲染；**喇叭+麦、振动、摄像头进 Camera.app、`/private/var` UFS 持久写入、Sileo/Procursus** |

### lilac 定案：走 sagit（唯一同 GPU 且最深）
- Turnip-a5xx **上游还在开发**（mesa-dev 2025-11 Connor Abbott，a5xx 无 bindless → Vulkan 1.2 不可达，基础 Vulkan 可期）——metal2vulkan 路线对 A540 是未来选项不是现在
- sagit 补发 5 个 GPU commit：原生 Metal 渲染扩展、按协商字节上限批量命令、raster 状态复用、版本化 RB/CCU 计数器诊断、普通混合进 GMEM 诊断——**仍在快速推进，值得钉版本跟踪**
- 其 `boot/bridge/` 真机已验证 PAS+ZAP+CP 提交；`tools/gpu-compiler/` 是完整 AIR→NIR→a5xx（间接调用/矩阵/SIMD/可见函数专项文件）

### elden 定案：Turnip 路（A830 属 a8xx 家族）
- data-a-live 的 `tools/turnip`/`tools/metal` GitHub Actions 交叉编译链 + `vktest/pgputest/mtltest` 测试程序 = Y700 的现成 GPU 验证脚手架
- NativeMetal(UniXNU) + metal2vulkan + Turnip-darwin 已证实能在 iOS16 合成桌面——elden 到时候不用等"27 parity"

### 彩蛋
- Bergamota `9c43ca4` 独立修了 SCM 延续 ABI（x6 token 续传）——**和我们 v324 卡死同一个坑**，写法已收进 CP 配方文档
- Bergamota 还在做 `renegade-rs`（Rust 版：sparse/HFS+ reader/pacstrip/fixupcheck）和 `83be578` 集成了 QcomXnuUsbDebug

## §33 (2026-10-30) elden 锁BL永续路线：testkey recovery + GPT 双系统（已验证）

**用户设备：Y700 Gen4 TB322FC 1TB，ZUXOS 1.5.10.229（超 testkey 窗）**

### 已验证的架构（社区每段都有先例）
- **testkey AVB**：联想出厂用 AOSP 公共 testkey 签启动链——testkey 重签
  的镜像在**锁 BL** 下过 AVB（ll1zt 内核、polygraphene TWRP、LTBox、
  学术论文 AVBTestKeyInTheWild 四重印证）
- **recovery 当宿主**：TWRP 就是锁 BL 下 EDL 写 recovery_a+b 的现货先例；
  我们的 UniXNU loader 包成 boot/recovery 镜像格式（同容器）→
  `adb reboot recovery`（锁 BL 合法功能）→ UniXNU → XNU → iPadOS
- **混合 recovery**：单一镜像内置菜单（kShimC 模式）——
  [UniXNU 链] / [stock recovery] / [回 Android]；TWRP 也可作为菜单项
- **fastboot flash 锁 BL 不可用** → 一切写盘走 9008（qdl-rs/bkerler-edl/
  LTBox，loader=`xbl_s_devprg_ns.melf`，phys-part-idx=4）
- **vbmeta 链**：改镜像字节必须重算 digest + 重建 vbmeta 描述符 +
  testkey 重签 vbmeta（LTBox 流程）；boot footer 需保留 3 个 Prop 描述符
- **ARB 是软 AVB rollback index**（按分区记账）非 e-fuse——重签时
  index 写够即绕开；LTBox 用 fastboot 读设备 floor
- **⚠️ relock 有变砖先例**——方案里**永不解锁**，无需回锁
- **9008 无加密**永远可救；`userdata备份=加密字节意义不大`

### 版本红线（新约束）
- testkey 窗口 **ZUXOS ≤ 1.5.10.138**（信任在 ABL 里，新 ABL 已拔）
- 官方解锁最后版本 1.1.11.076
- **用户在 .229 → 前置步骤二选一**：
  a) 9008 只写旧 `abl_a`+`abl_b`（≤138 stock，Lenovo 签名 XBL 照收，
     LTBox 就是靠"留旧ABL"在新固件上续命）——最小改动
  b) QFIL 全量降级到 ≤138 包（1.5.10.117 有完整包）——最干净
- **先做便宜实验**：签个 trivial 镜像写 recovery_b 试启动——
  若 .229 的 ABL 其实还认 testkey（窗口边界可能保守），直接跳过降级

### GPT 双系统手术（趁新机器先做）
- 先例：pmOS 双系统通用套路——TWRP 里跑 `sgdisk`/`parted`（设备上现做，
  不用离线 hex）；userdata 是末分区，**尾部缩** 96-128GB → 追加
  `ipados` 分区（FAT32，UEFI 免费读）
- 条目规则：现有条目逐字节保留；只改 userdata size + 追加新条目；
  4K 对齐；主备 GPT + CRC 同步
- Android 按 name 找分区，不认识的无视；FBE 只管 userdata
- **顺序**：testkey-signed TWRP 先进 recovery → 机上 sgdisk 手术 →
  再换 UniXNU recovery（或菜单共存）

### 阶段规划（定稿）
P0 查版本(已得 .229) → P1 9008 全备份+验证 → P2 abl 降级 or 实证
testkey → P3 签名 recovery 混合体（UniXNU存根+TWRP菜单）+ vbmeta →
P4 TWRP 里 sgdisk 开 ipados 区 → P5 迭代期（adb push→dd→reboot
recovery，payload 永不签名永不刷flash）→ P6 iPadOS rootfs 落区
