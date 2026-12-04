# XZ1C 外设与系统攻关路线图 — 2026-12-05

本报告基于 `906c4a589e6038123637cd40df035041dff4161e` 基线（Sony Xperia XZ1 Compact / `lilac` / `SO-02K`，MSM8998 / Adreno 540，序列号 `BH905ND69G`）完成纯离线只读全景盘点，全部结论均来自实读仓库源码、`docs/STATUS.md`、`docs/LILAC-PERIPHERALS.md`、`reproducibility/*.json` 与 `wallpaper-screenclass-r1` `gpu-r1` 完整串口原始日志（token `f277e69b9d6fc527`，`8,106,080 B` / `49,672` 行，`raw_sha256` `c0797fcf23f381f11d77bc8f67c095d3f546a8b39f982b44d9ffeb0850be1f99`，`dropped=0`）。

## 1. 严格红线与基线锚点

- **内核冻结模块（严禁触碰）**：底层 GPU（`SweetGPU.cpp` SHA256 `aa2c36792a2298b060aa858eabdc039522fcdde3cfdbafd453c5fc6c0683c157`）、allocator、SCM、PON、RPC、VM。
- **已验主线内核**：v732（`f1d485a4f0306bcef003783ea9b2338188a6c8b65a4300fb207acbb15e9b387b`，`20,681,712 B`）。
- **最新实机里程碑**：`wallpaper-screenclass-r1` 已在 `CollectionsPoster` 内以最小作用域 swizzle 彻底修复黑壁纸（150s 扫描帧纯黑 `55.60% → 0.00%`，彩色 `99.69%`，`CAPackage` 命中 9 次，`1×1` 纯黑回退 0 次）。
- **本轮范围**：纯离线只读盘点与深度代码/日志/镜像定位，零刷机、零触碰冻结红线与支线隔离目录。

## 2. `f277e69b9d6fc527` 串口原始日志关键系统画像

对 `serial.raw.log`（`8,106,080 B`，49,672 行，含 150s 完整周期与四回程 `ACK→DRAIN→RESET→FINAL_DRAIN`）执行全量离线扫描，核实：

1. **已运行内核与外设驱动**：
   - `SWEET CPU`：8/8 Kryo 280 核心上线（4 Silver + 4 Gold，PSCI `CPU_ON rc=0`，SGI1 OK）。
   - `SWEET SPMI`：`arb=0x30000000`，`apids=512`（observer 只读模式）。
   - `SWEET BATTERY`：L146 读取 PMI8998 FG3 实测 `89% 4104mV 0mA current-valid=0 temperature=3585 temp-valid=1 external=1 charging=0 full=0`；`SpringBoard` 7 次匹配 `IOPMPowerSource` 成功。
   - `SWEET FB`：`AppleCLCD` `720×1280` stride `2160`（surface `2880`），PA `0x9d400000`，MDP VIG0 直扫，呈现节拍 `10 Hz`，`display on`。
   - `SWEET RMI4`：开机 60s 后上线，扫描到 5 项 PDT（`fn=0x34, 0x01, 0x12, 0x54, 0x55`），`F12 page=0 max=719×1279 obj=10 bytes=8`，L6373 注入上滑成功。
   - `SWEET KEYS`：L216/L219 `lilac PM8998 PON/GPIO5/GPIO6 polling ready (read-only)`，初态 `power=0 up=0x1 down=0x1 mode=0/0 enable=0x80/0x80`。
   - `SWEET UFS`：LUN 0 `"userdata"`（`first block 0x1f6285`，`22,473 MiB`，RW，DMA `0xb0bec000`）；注：L183 显示 `keys/touch/USB skipped (topaz, sweethw=0)`，常规 USB gadget/host 未启用（串口调试走 `vermeer_usb_debug.c`，VID `1209`/PID `0001`）。
   - `SWEET RTC`：`ready seconds=1796398651 source=host-reference raw=2769138`。
   - 基础系统服务：`AppleKeyStore`（无锁屏密码解锁态）、`IOWatchdog`、`IOCoreSurfaceRoot`、`SweetSandbox`、`hfs-627.100.6` 均注册正常。
2. **IOKit 服务查找未命中（`-> none` / `-> 0`，共 68 次）**：
   - **背光**：`SpringBoard` 查找 `{IOPropertyMatch: {backlight-control: true}}` 2 次未命中（核心用户可见缺口）。
   - **无线**：`SpringBoard` 查找 `wlan`（1）、`sdio`（1）、`marconi-wifi`（1）均未命中。
   - **音频/马达/相机/传感器/生物识别**：`IODeviceTree:/product/audio`（1）、`IODeviceTree:/product/haptics`（1）、`IODeviceTree:/product/camera`（2）、`IODeviceTree:/arm-io/isp`（1）、`als`（2）、`gyro`（1）、`ApplePearlSEPDriver`（1）、`IODeviceTree:/arm-io/pearl-sep`（1）、`IODeviceTree:/arm-io/sep`（1）。
   - **视频/加速/其他**：`SweetGPUScatter`（33，探测期正常查询）、`AGXAccelerator`（2）、`AppleM2ScalerCSCDriver`（2）、`AppleVXD375/390/393`（各 1）、`AppleJPEGDriver`（1）、`AppleCredentialManager`（1）、`AppleSPUTimesync`（1）。
3. **用户态进程循环重启与系统告警（全靴 719 次 `exec`，295 个唯一进程）**：
   - 高频循环：`fairplayd.H2`（22 次，无 SEP/硬件加密）、`bluetoothd`（22 次，无 BT 控制器）、`assetsd`（7 次）、`ReportMemoryException`（3 次）、`DumpPanic`（1 次）。
   - 系统日志报错：`UMD_INIT: Failed to retrieve info for kernel persona N: No such process`（5 次）、`failed to get filesystem info`（4 次）、`hfs_clonefile: cluster_write failed`（3 次）、`EXC_CORPSE_NOTIFY` 发送失败（3 次）、`launchd` 50 MB Jetsam high watermark `EINVAL`（1 次）。全程无内核 panic、无 `dropped` 丢包。

## 3. XZ1C 全外设与系统子系统状态矩阵

| 子系统 / 外设 | 当前实测状态 | 涉及代码与配置位置 | 是否触及冻结内核红线 | 实机验证风险 | 关键缺口与实测备注 |
| --- | --- | --- | --- | --- | --- |
| **显示输出 & 几何** | **已通** | `iokit/Kernel/arm/SweetFramebuffer.cpp`、`gpu/geocompat/geocompat.mm`、`tools/mkadt.py` | 否（MDP/CLCD 现行稳定） | 低 | 720×1280@2x 直扫 + 10 Hz 呈现 + 38 应用布局已验；缺真实 FPS/睡眠唤醒/面板光学实测 |
| **锁屏/壁纸（CollectionsPoster）** | **已通（诊断态）** | `gpu/diagnostics/CollectionsPosterObserve.h`、`tools/ram_library.py` | **否**（纯用户态） | **极低** | `wallpaper-screenclass-r1` 已全彩点亮（纯黑 0.00%）；待抽离为无诊断常驻轻量 shim |
| **触摸屏（Synaptics RMI4）** | **部分通** | `bsd/dev/sweet_touch_rmi4.c`、`iokit/Kernel/arm/hid/SweetHID.cpp`、`SweetTouchGeometry.h` | 否 | 低 | 60s 延迟启动、PDT 5 项与 F12 `719×1279` 已通、120s 合成上滑已验；缺真人全屏多点手势与取消 60s 延迟评估 |
| **物理按键（电源/音量）** | **已通（只读轮询）** | `bsd/dev/sweet_keys.c`、`iokit/Kernel/arm/hid/SweetHID.cpp`、`tools/mkadt.py` | **注意**：PON 底层冻结，仅只读轮询 | 低（只读） | PM8998 PON/GPIO5/GPIO6 只读轮询就绪；严禁写 PON 寄存器 |
| **电池 / 电量 / 充电上报** | **部分通** | `iokit/Kernel/arm/SweetBattery.cpp`、`bsd/dev/LilacPMICUtils.h`、`bsd/dev/sweet_spmi.c` | **否**（SPMI 只读） | **极低** | MSOC（89%）、电压（4104 mV）、温度（35.85 °C）、`external=1` 与 `IOPMPowerSource` 已通；但 `current-valid=0`（0 mA）且 `charging=0` 待核查 |
| **背光 / WLED 亮度控制** | **未通（代码已就绪 90%）** | `xnu/support/AppleARMBacklight.cpp`、`LilacBacklightDutyBackend.h`、`LilacWled*.h`、`LilacSpmiLaneSnapshot.{h,inc}`、`xnu/lilac-{spmi-lane-observer,wled-lane-screen}.patch` | **否**（走 SPMI `0x3d8/0x3d9`，不碰冻结模块） | **低（Stage 1 零写入）→ 中低（Stage 2 限幅调光）** | v731 已读到 `fault=0, mask=3, duty=1989/1989`；`SpringBoard` 缺 `backlight-control` 服务；Stage 1 仅差 ARM64 链接实机取证 `0x3d8/0x3d9` APID owner |
| **存储（UFS） & RTC & WDT & AKS** | **已通** | `bsd/dev/sweet_ufs.c`、`iokit/Kernel/arm/SweetRTC.cpp`、`SweetWatchdog.cpp`、`SweetKeyStore.cpp` | 否 | 低 | UFS `userdata` RW DMA、主机基准 RTC、IOWatchdog、无密码 AppleKeyStore 均稳定 |
| **USB（数据 / 调试）** | **部分通** | `bsd/dev/vermeer_usb_debug.c`、`bsd/dev/sweet_usb.c` | 否 | 中 | `vermeer_usb_debug` 串口协议（VID 1209/PID 0001）稳定 `dropped=0`；`sweet_usb.c` 在 `sweethw=0` 下跳过，无 `usbmuxd`/USB 网络 |
| **音频 / ADSP / 扬声器 / 耳机** | **未通（离线协议完备）** | `xnu/support/LilacPcmRuntimeAPI.{h,cpp}`、`Lilac{Afe,Adm,Asm,Apr}*.h`、`iokit/Kernel/arm/SweetADSPAPR.cpp`、`bsd/dev/sweet_sample.c` | **是（间接依赖冻结 SCM/PIL 与共享 RPM）** | **高** | C11 PCM 运行时（60,624 B）已过 ASan/UBSan + ARM64 编译；但冷启动需 RPM 电压/时钟/带宽 + SCM/PIL 认证 + 持续 DSP 生命周期，且 DTB 含 Tasha/Tavil 双候选未决 |
| **Wi-Fi（`qcom,icnss`）** | **缺失驱动** | 原厂 DTB `/soc/qcom,icnss@18800000`（`wcn3990-wifi` 已禁用） | **是（需 SCM/PIL MSA 认证）** | 高 | `SpringBoard` 查找 `wlan` 失败；尚无内核驱动与网络接口 |
| **蓝牙（`qca,wcn3990`）** | **缺失驱动** | 原厂 DTB `/vendor/bt_wcn3990` | 中（UART/时钟/供电） | 中高 | `bluetoothd` 反复 exec 22 次；尚无 UART HCI 与供电初始化驱动 |
| **触觉 / 振动马达** | **缺失驱动** | `IODeviceTree:/product/haptics -> none` | 否（PMI8998 Haptics SPMI） | 中（物理硬件限幅要求） | 尚无内核驱动与安全限幅规范 |
| **传感器（ALS / 陀螺仪 / 加速度）** | **缺失驱动** | `als`（2）、`gyro`（1）匹配 `-> none` | 否（I2C/SLPI） | 中 | 尚无驱动；`als` 缺失不影响手动亮度控制 |
| **摄像头（ISP / 传感器）** | **缺失驱动** | `IODeviceTree:/product/camera`（2）、`isp`（1）`-> none` | 是（SCM/RPM/大内存） | 高 | 尚无驱动 |
| **Metal Shared Event / presentedTime** | **未通** | `iokit/Kernel/arm/SweetSurface.cpp`、`gpu/metal/` | 局部涉及 Surface/Metal | 中 | selectors `36/37/38/45` 仍零输出，`presentedTime=0` |

## 4. Top 3 优先攻关排序

按 **`用户可见收益 × 硬件安全可控度 × 零冻结红线冲突`** 排序：

1. **Top 1 — 背光 / WLED 两阶段闭环（Stage 1：只读 APID lane 实机取证；Stage 2：`AppleARMBacklight` 非零安全调光注册）**
   - **理由**：`SpringBoard` 每次启动均明确查找 `backlight-control` 失败，是当前用户最直接感知的硬件交互缺口；仓库内已有 **90% 完成且通过 ASan/UBSan + ARM64 独立链接验证的完整代码栈**；Stage 1 为 **100% 纯只读零写入**，不触碰 GPU/allocator/SCM/PON/RPC/VM 任何冻结模块，单轮即可拿到决定 Stage 2 是否具备写权限的关键硬件证据（`0x3d8`/`0x3d9` APID `owner_word` 与 `poisoned` 状态）。
2. **Top 2 — 黑壁纸 `wallpaper-screenclass-r1` 抽离为常驻轻量化 Shim（`wallpaper_screenclass_shim.dylib`）**
   - **理由**：当前全彩壁纸依赖 `109,232 B` 的诊断 observer（带 18 个观测 hook + 2 个 C interpose + 串口发射），一旦撤掉诊断 observer 或挂载其他诊断库，壁纸将退回纯黑。抽离为独立轻量常驻库（`<25 KB`，仅 swizzle `+[WKWallpaperBundle shouldLoadWallpaperBundleAtURL:]`，零诊断日志、零内核改动）可永久固化全彩壁纸里程碑，风险极低、零冻结冲突。
3. **Top 3 — `SweetBattery` 电流与充电状态只读核查修复（`current-valid=0` / `charging=0`）**
   - **理由**：`SweetBattery.cpp` 已实机跑通 PMI8998 FG3 真实电量（89%）、电压（4104 mV）与温度（35.85 °C），但外接 USB-C（`external=1`）时 `0mA current-valid=0 charging=0`。纯只读核对 `0x41a2/0x41a8`（IBAT shadow）与 `0x1006/0x1007`（charger state/error）寄存器定义即可让 iOS 状态栏正确显示充电电流与充电标志，100% 只读零硬件写入风险。

---

## 5. Top 2 专项方案：`wallpaper-screenclass-r1` 常驻轻量化 Shim 精确抽离设计

### 5.1 现状与抽离目标
- 现行 `wallpaper-screenclass-r1` 将壁纸修复耦合在 `gpu/diagnostics/CollectionsPosterObserve.h`（编译进 `exception_observe.dylib`，109,232 B，通过 `sweetenv=...;CollectionsPoster:DYLD_INSERT_LIBRARIES=/dev/sglram/e` 注入），附带 18 个 ObjC 诊断 hook、2 个 C `__DATA,__interpose` hook 及大量串口日志。
- **抽离目标**：新建独立极简常驻库 `gpu/compat/WallpaperScreenClassShim.m`（产物 `wallpaper_shim.dylib`，RAM 别名 `/dev/sglram/w`），彻底与诊断 observer 解耦。

### 5.2 精确实现规格
1. **单进程作用域守卫**：在 `__attribute__((constructor))` 中校验 `getprogname()`（或 `_NSGetExecutablePath` basename）严格等于 `"CollectionsPoster"`；非目标进程直接 `return`，零副作用。
2. **唯一 Hook 锚点**（已在 `ios16-root-lilac.img` `WallpaperKit` `0x1b23ba000` 核实）：
   - 目标类：`WKWallpaperBundle`
   - 目标类方法：`+[WKWallpaperBundle shouldLoadWallpaperBundleAtURL:]`（`0x1b23beca0`，3 参数，返回 `BOOL`/`c`）
   - ABI 校验：`method_getNumberOfArguments(m) == 3` 且返回类型首字节为 `'B'` 或 `'c'`，否则拒绝安装（fail-closed）。
3. **精确过滤逻辑**（原样保留自 `cp_should_map_375w_bundle`，已通过双轮实机验证）：
   - 先调用原 IMP，保存并恢复 `errno`；原返回 `YES` 直接透传。
   - 原返回 `NO` 时，仅当同时满足以下 5 项才返回 `YES`：
     1. `url` 为 `NSURL`，路径后缀为 `"-375w-812h@3x~iphone.wallpaper"`；
     2. 同目录不存在 `"-360w-640h@2x~iphone.wallpaper"` 变体；
     3. `Wallpaper.plist` 可解析为 `NSDictionary`；
     4. `logicalScreenClass` 严格等于 `"375w-812h@3x~iphone"`（保持 `393w-852h@3x` 与 `430w-932h@3x` 拒绝，避免重复 ID 冲突）；
     5. `productTypes` 缺失或为空数组。
   - 内部 `@try/@catch` 兜底，任何异常恢复原 `errno` 并返回 `NO`。
4. **零诊断开销**：去除全部 `SweetMTL*`/`CAPackage`/`CIContext`/`UIImage`/`PRRenderer`/`PUIImageEncoder` hook 与 `__DATA,__interpose` 表，仅在 constructor 安装成功时可选择性静默（或受 `SWEET_WALLPAPER_SHIM_LOG=1` 控制单行输出 ≤96 B）。
5. **RAM 打包与注入集成**：
   - `tools/ram_library.py`：新增常驻可选成员 `wallpaper_shim.dylib`（别名 `/dev/sglram/w`）及 `wallpaper_shim_binding` SHA256 绑定校验。
   - `tools/device/package_trial.py`：在默认 `sweetenv` 中追加 `;CollectionsPoster:DYLD_INSERT_LIBRARIES=/dev/sglram/w`（若同靴同时挂载诊断 `/dev/sglram/e` 则拼接为 `/dev/sglram/w:/dev/sglram/e`）。
   - **单测**：在 WSL/Mac 复用 `tools/build/test_collections_poster_observe.m` 中的 `WKWallpaperBundle` 边界用例，拆出独立 `tools/build/test_wallpaper_screenclass_shim.m`（ASan/UBSan 覆盖 `errno` 保留、非目标进程跳过、同目录 `@2x` 存在拒绝、`productTypes` 非空拒绝、`393w/430w` 拒绝、`375w` 命中）。

---

## 6. Top-1 深度离线定位与下一轮实施蓝图：WLED / 背光闭环

### 6.1 端到端根因与符号/硬件契约（全部离线实证）

#### A. 用户态 `CoreBrightness` 真实 ABI（`ios16-root-lilac.img`，iOS 16.7.16 / `20H392`）
源自 `reproducibility/backlight-discovery-20H392.json` 与 `reproducibility/backlight-brightness-20H392-offline-20261124.json`（已对 `17,179,869,184 B` 根镜像与共享缓存逐字节核验）：
- **发现入口**：`CBDisplayContaineriOS`（method list `0x1af13ff50`）
  - `-[CBDisplayContaineriOS findBacklight]`（VA `0x1af0cb224`，608 B）：构造 `IOPropertyMatch: {"backlight-control": true}` 调用 `IOServiceGetMatchingServices`，迭代后调用 `IOObjectConformsTo(service, "AppleARMBacklight")`，命中后调用 `handleDisplayArrival:`。
  - `-[CBDisplayContaineriOS initWithBacklightService:]`（VA `0x1af0c9f20`，1940 B）与 `-[CBDisplayContaineriOS handleDisplayArrival:]`（VA `0x1af0cba00`，1892 B）：二次核验 `AppleARMBacklight` 类，并在 `IOService` 平面查询 `kUSBContainerID`（options=`3`，校验 `NSString` → `initWithUUIDString:`；对内置 LCD 为可选分支）。
- **读写契约（10 个函数已核对）**：
  - 初始化读取 `IODisplayParameters` 字典下的 `brightness.{value, min, max}`（32-bit 整型），另查 `new-backlight-architecture`。
  - 旧式写入通过 `IORegistryEntrySetCFProperties` 向 `AppleARMBacklight::setProperties()` 写入 32-bit `brightness`、`FadePeriod`（浮点秒数 × `65536` 截断）及条件性 `backlight-level`。
- **实机日志印证**：`f277e69b9d6fc527` 串口中 `SpringBoard` 2 次以 `{backlight-control: true}` 匹配均返回 `-> none`，直接证实当前内核未注册 `AppleARMBacklight`。

#### B. 硬件寄存器契约（SO-02K 原厂 DTB `47.1.F.1.105` + v731 实机只读采样）
源自 `reproducibility/lilac-dcm-stock-peripherals-47.1.F.1.105.json` 与 `reproducibility/lilac-wled-v731-private-actual-20261124.json`：
- **DTB 节点**：`/soc/qcom,spmi@800f000/qcom,pmi8998@3/qcom,leds@d800`（`qcom,qpnp-wled`，SID=`3`，`led_strings=[0, 1]`，`full_scale_current_microamps=17500`，`initial_current_microamps=8500`，面板非零亮度范围 `1..4095`，0.4% 硬件安全下限 `floor(4095*4/1000)=16`，SYNC 等待 `1000 us`）。
- **PPID 与寄存器表**：
  - **CTRL（PPID `0x3d8` = SID 3 + `0xd8`）**：
    - `0x08`：`FAULT_STATUS`（bits `[2:0]`，须为 `0`）
    - `0x46`：`MODULE_EN`（bit 7 = `1`）
  - **SINK（PPID `0x3d9` = SID 3 + `0xd9`）**：
    - `0x46`：`CURR_SINK_EN`（`val >> 4` = `sink_mask`，须为 `0x3`）
    - `0x47`：`WLED_SYNC_BIT`（空闲态读回 `0x00`；提交占空比写 `0x0f` → 延迟 `1000 us` → 写 `0x00`）
    - `0x50` / `0x60`：String 0 / String 1 `MODULATOR_EN`（bit 7 均须为 `1`）
    - `0x57` / `0x58`：String 0 12-bit 占空比 LSB / MSB（MSB 低 4 位）
    - `0x67` / `0x68`：String 1 12-bit 占空比 LSB / MSB（MSB 低 4 位）
- **v731 实机只读读数**：`state=CONFIGURED, fault=0, enabled=1, sinks=3, modulators=3, duty0=1989, duty1=1989`（两条灯串对称，占空比约 48.6%）。

#### C. 唯一剩余阻塞点（`bsd/dev/sweet_spmi.c` 写通道归属未实测）
实读 `bsd/dev/sweet_spmi.c`（SHA256 `78e81f5826347e3589691e3cedfa71d78dab716ca66753f0830c35def74ce334`）确认：
- `sp_core + 0x800 + 4*apid` 存储 `map_word`（`(map >> 8) & 0xfff == ppid`），`sp_cfg + 0x700 + 4*apid` 存储 `owner_word`（`owner = word & 7`，AP EE0 为 `0`）。
- `sweet_spmi_read_ppid` 使用 observer 通道 `sp_obs_ch[apid]`（v731 已证可读），但 `sweet_spmi_write_ppid` 使用懒映射写通道 `sp_wr_ch[apid]`（基址独立），且**超时会永久置位 `sp_poisoned[apid] = true`**。
- 若 `0x3d8` 或 `0x3d9` 的实机 `owner_word & 7 != 0`（被非 EE0 子系统持有），直接发写事务将超时并毒化该 APID。因此**严禁盲写**，必须先完成 Stage 1 只读 APID lane 取证。

### 6.2 下一轮可直接派发执行的实施蓝图

#### 阶段一（下一轮立即可执行 — 纯只读 WLED APID Lane 实机取证，v733 候选）
1. **涉及源码与补丁（均已在仓库就绪，零冻结红线改动）**：
   - `xnu/lilac-spmi-lane-observer.patch` → 在 `bsd/dev/sweet_spmi.c:270` 追加 `#include "LilacSpmiLaneSnapshot.inc"`，导出 `int sweet_lilac_wled_lane_snapshot(unsigned ppid, struct LilacSpmiLaneSnapshot *out)`（锁内双遍一致性读取 `0x3d8`/`0x3d9` 的 `apid/map_word/owner_word/obs/wr/poison`，不映射、不写 PMIC、不改 owner）。
   - `xnu/lilac-wled-lane-screen.patch` → 在 `iokit/Kernel/arm/LilacWledScreenProbe.h` 尾部（首帧 `END` 与现有 `SWEET WLED SAMPLE` 之后）调用 `lilac_wled_lane_screen_probe(token, frame_id)`，每靴仅输出一次 `SWEET WLED LANES BEGIN/STATE/ITEM/END`（声明 `read_only=1 epoch=0 write_lease=0`）。
   - 支持头文件：`xnu/support/LilacSpmiLaneSnapshot.h`、`xnu/support/LilacSpmiLaneSnapshot.inc`、`xnu/support/LilacWledLaneScreenProbe.h`。
2. **精确离线复验与构建步骤**：
   - **主机单测复验（WSL Ubuntu-22.04，ASan/UBSan）**：
     ```powershell
     python -B tools/build/check_lilac_wled_lane_screen.py --output build/wled-lane-check-20261205 --shadow "$env:TEMP\lilac-wled-lane-shadow-20261205"
     ```
     预期：8 组 producer + 4 组 decoder + 12 类损坏/边界拒绝全 PASS。
   - **Mac 隔离 ARM64 编译与链接（仅替换 `sweet_spmi.o` 与 `SweetFramebuffer.cpo`，保留其余全部 v732 链接输入）**：
     基于现有 `tools/build/link_lilac_wled_candidate.py` 模式，将上述两份补丁应用到隔离源码副本，编出 `v733` 只读取证内核（不修改 `SweetGPU.cpp` 或任何冻结模块）。
   - **标准实机准入（单发 `private` 模式）**：
     按 `docs/OPERATIONS.md` 走前置 30s 只读 fastboot 健康检查 → `package_trial.py --mode private --version 733 --screen-evidence` → 单发实机轮 → 独立解码器验证：
     ```powershell
     python -B tools/device/wled_lane_evidence.py --directory <run_dir> --image-sha256 <img_sha> --output build/wled-lane-actual-20261205.json
     ```
3. **阶段一判定门禁**：
   - 核验 `0x3d8` 与 `0x3d9` 的 `matches >= 1`、`selected != 0xffff`、`poison == 0`、`owner_word & 7` 数值：
     - **分支 A（`0x3d9` `owner == 0` 且 `poison == 0`）**：无需任何 owner 改写，直接进入阶段二！
     - **分支 B（`0x3d9` `owner != 0`）**：保持只读不强写，先离线审计原厂 Linux/ABL 为何将该 PPID 分配给其他 EE 及安全仲裁路径。

#### 阶段二（阶段一分支 A 通过后执行 — `AppleARMBacklight` 非零安全调光闭环）
1. **涉及源码（全部已有主机 ASan/UBSan + ARM64 独立链接证明）**：
   - `xnu/support/AppleARMBacklight.cpp`：`lilac_backlight_create_service_with_duty_backend(provider, range, &backend)`，注册 `backlight-control=true`、`IODisplayParameters.{brightness.{value,min,max}}`、`kIORegistryEntryAllowableSetPropertiesKey`；`setProperties()` 经 `IOLockTryLock` 串行化。
   - `xnu/support/LilacBacklightDutyBackend.h`：`lilac_backlight_apply_nonzero()` 执行整数 ceiling 归一化 + `0.4%` 下限（16）+ 逐 IO（38 read / 6 write / 1 wait）两侧 epoch 检查；`brightness==0` / `fade!=0` / `has_level` 明确返回 `kIOReturnUnsupported`（零误写电源/渐变寄存器）。
   - `xnu/support/LilacWledDutyTransaction.h` + `LilacWledDutyPlan.h`：6 步写入序列（`0x57` LSB → `0x58` MSB → `0x67` LSB → `0x68` MSB → `0x47=0x0f` 等 `1000 us` → `0x47=0x00`），写入前后双遍读回校验与 SYNC 空闲校验，任一步失败永久置 `uncertain=1` 拒绝后续写入（不盲目重试或回滚）。
2. **需补齐的最小胶水（仅约 80 行）**：
   - 在 `SweetFramebuffer.cpp`（或独立 `LilacBacklightOwner.cpp`）中持有静态不搬移 `lilac_backlight_duty_backend` 实例，仅在启动期读得有效 `CONFIGURED` 快照（如 `duty=1989`）且 `0x3d9` `owner==0 && !poison` 时分配非零 `verified_epoch`，绑定有界 `read/write_sink/wait_us` 回调，设定保守上限 `verified_ceiling = 2048`（略高于当前 `1989`，远低于 `4095` 满额电流，保护面板），注册 `AppleARMBacklight` 到 `SweetFramebuffer` provider 下。
3. **主机与实机验证计划**：
   - 主机复验：`tools/build/test_lilac_backlight_properties.cpp` + `tools/build/check_lilac_backlight_duty_backend.py`（65,535 映射值 + 38/6/1 故障注入 + 重入 + `uncertain` 锁定全 PASS）。
   - 实机验证：确认 `SpringBoard` `backlight-control` 匹配由 `-> none` 转为命中 `AppleARMBacklight`，并在安全限幅区间（如 `duty 1989 → 1024 → 1989`）验证读回一致 + 相机光学亮度变化闭环。

## 7. 排期总结与并发纪律

- **下一轮主线建议顺序**：
  1. **首选并行/串行启动**：`Top 2`（`wallpaper_shim.dylib` 抽离，纯用户态零内核改动，可 1 轮快速固化）或直接推进 **`Top 1 Stage 1`**（WLED 只读 APID lane 取证 v733，零写入风险、解锁背光硬门槛）。
  2. **`Top 1 Stage 2`**（拿到 `0x3d9 owner==0` 实证后，接入 `AppleARMBacklight` 保守上限非零调光并光学闭环）。
  3. **`Top 3`**（`SweetBattery` 电流/充电寄存器只读核查修复）。
- **冻结与隔离红线**：全程不触碰 `SweetGPU.cpp` / allocator / SCM / PON / RPC / VM，不干扰支线 Gallium M2 Part 3 隔离目录，保持 Mac `~/xnu-autobuild.pause` 不动。
