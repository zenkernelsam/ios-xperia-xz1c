# METHOD-DEBUG-PORTABLE — 无串口设备 iOS 移植方法论（lilac 验证 → 泛化）

> 从 XZ1C/lilac 调试栈提炼的可移植方法论。目标：换一台设备（Y700 Gen4、
> 或任何无 UART 的手机）时，只填一张常量表 + 重测少数寄存器，
> 整套"永不卡死 + 全通道取证"能力立刻可用。

## 一、分层模型（与设备无关的核心设计）

```
L0 恢复保证   —— 任何死法都落回可到达模式（Android 熄屏 / fastboot）
L1 遥测通道   —— 无串口无屏时代，从复位后的世界读回崩溃现场
L2 自动化     —— 发射→取证→判读一键化，夜间无人值守可跑
L3 构建/打包  —— payload/镜像/rootfs 生成，注入测试标记
```

### L0 恢复保证（lilac 实现 → 移植要求）

| 机制 | lilac 实现 | 移植要点 |
|---|---|---|
| 软复位路由 | PMIC PON `0x88f`: `0x04`=RECOVERY→Android(熄屏), `0x06`→fastboot | **每机重测**。PON 寄存器地址/位定义随 PMIC 代际变（PM8998→PM8550 不同）。先写 PON 探测 beacon 枚举 SPMI |
| 永不进充电图标 | 所有死路先写已知 reason 再死；未知 reason=充电图标=需按键 | 规则可移植，reason 值每机一份 |
| 永不写 PSHOLD | `wr32(PSHOLD,0)`=**断电**非复位，落入 charge 模式 | PSHOLD 地址每机不同（lilac `0x10ac000` / sagit `0x0c264000`）；规则：死路只能写 marker + wfe |
| 硬件 WDT 兜底 | APSS msm-watchdog @`0x17817000`，bark/bite 秒数可调 | 新平台 WDT 可能在 TZ secure 域（EL1 写不动），需 SMC 调用或靠 UEFI/TZ 托管——**先探测 EN 位是否可写** |
| 内核自复位 | timer IRQ 起算 deadline（默认 90s，挂根后延 15min），panic 入口也 arm；到期写路由再 PSCI SYSTEM_RESET | 纯软件，直接可移植。PSCI reset 在 secure-monitor 关闭/无 PSCI 的平台要换方案 |
| XNULDRST 回跳 | payload 里塞 slot，内核异常/return 跳回 shim 收尸 | 可移植（hackios 风格） |
| 临时介质发射 | `fastboot boot` 不落盘，零风险 | UEFI 路线（Y700）：fastboot boot 或 ESP 上的 UEFI app；角色同 shim |

**lilac 实测盲区**：PSHOLD 写=断电曾造成多次"手机消失"；USB 中途断开+fastboot boot 半成品=断电；已知两条都是"最坏结局"，所有路径现在都在防。

### L1 遥测通道（通道 × 存活级别矩阵）

| 通道 | 同 boot | 暖复位 | 冷复位 | 断电 | lilac 用法 |
|---|---|---|---|---|---|
| PON SPMI marker (`0x88e`) | ✅ | ✅ | ✅ | ✅* | 单字节步骤/异常码；Android `dd` 读 + shim 屏显 prev |
| PON route (`0x88f`) | — | ✅ | ✅ | ✅* | 决定复位后落点（=恢复机制的载体） |
| IMEM restart_reason | ✅ | ✅ | ❌ | ❌ | 32-bit marker；ABL 回显进下次 cmdline `warmboot=` |
| DDR scratch cells | ✅ | ✅(实测!) | ❌ | ❌ | 0xA300xxxx 五区：kernel exc dump/stage marks/shim fault/MMU 测试/panic cell |
| Kernel panic log (DDR 顶区) | ✅ | ✅ | ❌ | ❌ | mkadt 在 dram 顶切 1MB，`panic` 字串可被 shim 扫描 |
| fbcon 屏显 | ✅ | — | — | — | 无相机时只能拍；DroidCam 已自动化 |
| ramoops/pstore | ✅ | ✅ | ❌ | ❌ | Android 起来后 `/sys/fs/pstore` 可读 256KB console |
| UFS 指定块 (appslog) | ✅ | ✅ | ✅ | ✅ | 16MiB 预留区；lilac 写路径未根因（shim 写不回读） |
| UFS 尾区日志 | ✅ | ✅ | ✅ | ✅ | UniXNU 的 `sheng-log` 模式：userdata 尾 32MB + Linux log-reader 镜像 |

*PON 寄存器在 PMIC always-on 域，**断电后是否消费路由值每机需验证**（lilac 上电仍按组合键；若 Y700 冷启动消费 `0x88f`，"上电自动进 fastboot" 就能做成无人值守）。

**移植第一步永远是：写"DDR retention + PON 存活"探测 beacon**——写 magic → 触发各种复位 → 回来读回，填出本机通道矩阵。

### L2 自动化（基本可移植）

- `fire_harvest.sh` 发射+取证一键流（参数：镜像路径、cell 基址、内核 macho）
- `pon_steps.py` / `ddr_cell.py` 解码器（marker 空间 `0x7766xxxx` 通用约定，直接搬）
- `usbctl.ps1` PnP 重插守护（Windows 侧 VID 过滤，改 VID/PID 即用）
- `watchdog.sh` adb 阶梯升级（kill-server→adbreset→devreset→hardreplug→replug）
- `arm-xnu10.sh` 持久哨兵（sighting→发射→判落点→收证据→自 re-arm）
- `grab_cam.py` DroidCam 截图取证（通用）
- beacons：`SHIM_BEACON=nn` 编译期选终端测试——MMU 表测试、granule 探测、寄存器 dump 都走这个骨架

### L3 打包工具链（基本可移植）

- `mkpayload.py`（kernel+ADT+ramdisk+`--blob` GPU 固件注入 `/chosen/memory-map`）
- `mkadt.py`（ADT 生成器——每机常量表在这）
- `patch_vNNN_*.py` 版本化二进制注入脚本（保留版本史，可复现每一版）
- QEMU 对侧件：同源码地址重映射构建跑 virt 机——**任何没上真机的修复先在 QEMU 过**

## 二、每机一张常量表（移植时填这个）

```c
struct debug_map {
    /* 恢复 */
    uint64_t pshold;          /* 永不写；仅记录用于禁写检查 */
    uint64_t imem_rr;         /* restart_reason cell */
    uint32_t rr_android, rr_fastboot;
    /* PON (SPMI) */
    uint64_t spmi_arb;        /* SPMI arbiter base */
    uint8_t  pon_sid, pon_apid;
    uint16_t pon_telemetry, pon_route;
    uint8_t  route_android, route_fastboot;
    /* WDT */
    uint64_t wdt_base;        /* regs: RST+4 EN+8 STS+0xC BARK+0x10 BITE+0x14 */
    int      wdt_hz;
    /* 取证 */
    uint64_t ddr_cell_base;   /* 避开内核区/固件 carveout */
    uint64_t fb_base;         /* 引导器留的 splash fb */
    uint32_t fb_w, fb_h;
    /* 平台 */
    uint64_t gicd, gicr;
    uint32_t timer_mhz_x10;   /* 192 = 19.2MHz */
};
```

lilac 已填：`{0x10ac000, 0x146bf65c, 0x77665501, 0x77665500, 0x800f000, 4,4, 0x88e,0x88f, 0x04,0x06, 0x17817000, 32765, 0xA3000000, 0x9d400000, 720,1280, 0x17a00000,0x17b00000, 192}`

**Y700/TB322FC 待填**：PM8550 系 PMIC 的 PON 寄存器、WDT 位置/可写性、
DDR retention、fastboot 上限、按键组合（Power+Vol-?）、UEFI 下的替代 harness。

## 三、移植时先做的 5 个探测 beacon（顺序）

1. **存活探测**：写 DDR magic + PON marker + IMEM reason → 软复位/PSCI/WDT/断电各一次 → 读回 → 填通道矩阵
2. **PON 路由验证**：逐个写 candidate reason → 确认落点（Android?fastboot?charge?）→ 建立"永远可回"集合
3. **WDT 可写性**：EN/BARK 写后读回，不行则探测 TZ SMC 接口
4. **granule/CPU 探测**（lilac beacon 93）：`ID_AA64MMFR0` TGran4/16/64 + PARange + MIDR/MPIDR → 决定页大小和 Gold/Silver 策略
5. **FB/console**：确认引导器留的 fb 地址和几何 → 上屏 = 最强遥测通道

## 四、lilac 代码审核遗留小问题（给隔壁）

- `wdt_arm(180,185)` 注释仍写 "XNU gets 65s" —— 陈旧，改 180s
- `loader.c` 的 `spmi_write_apid` 局部 extern —— 应挪 shim.h
- PON 地址 `0x8420000` 在 start.S 硬编码 4 处 —— 抽 `#define PON_SPMI`
- DDR cell 基址 `0xA300xxxx` 散落 —— 抽 `debug_map` 常量
- README 状态段过时（commpage → 实际已到 AMFI/v140）

## 五、Y700 差异化路线备注

- **不走 ABL-shim**：UniXNU/UEFI 路线，`shim` 角色 = UEFI app 或 DarwinBoot；
  `edk2-gunyah` 已列 tb322fc 为已测平台，`dodgePkg`(SM8750) Display/UFS/USB 可用
- **替代遥测**：UEFI mass-storage 模式可直接读盘取证（比 lilac 的 Android-dd 链路短）；
  UniXNU `sheng-log` 尾区日志模式可直接用
- **额外通道**：Y700 AVB 用公共 testkey 签名 → 锁 BL 也能跑自签内核（EDL/LTBox 兜底）
- **未知**：PON 断电存活性、WDT 是否在 EL1 可写、fastboot 尺寸上限——第一批 beacon 就测这些
