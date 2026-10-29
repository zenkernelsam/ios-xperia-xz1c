# lilac 离线任务总表（2026-10-29 深夜，compact 后照此续做）

> 只工作 D 盘：`D:\Desktop\Git\Patch\Xperia`、`D:\Desktop\Git\ios-xperia-xz1c`。
> 永不读写 `C:\Users\Cisco He\Desktop`。Mac `ciscohe@192.168.68.54`。
> 手机当前在充电界面，真机测试等用户晚上按键回 fastboot。

## A. 显示零拷贝 DPU scanout（最高优先，GPU 无关）
- **现状**：内核已有 topaz 版直扫（`SweetSurface.cpp` 池 6×16MiB@0x96000000；
  `SweetFramebuffer.cpp` `directPresent/scanFrom`，开关 `sweetfb_direct`）。
  实机日志证明 VIG0 基址正确（`src=0x9d400000 stride=2160`）。
- **已备镜像**：
  - v240 diag：`research/shim-4k-v240-gva-dispdiag-boot-gzdtb.img`（sha
    `da397632aa644416`）→ 启动打印 VIG0/CTL0 寄存器。
  - v241 selftest：`research/shim-4k-v241-disp-selftest-boot-gzdtb.img`
    （构建中；`sweetfb_selftest=1`）→ 0x96000000 画 720×1280 BGRA 彩条，
    写 SRC_FORMAT=0x236FF/UNPACK=0x03020001/SRC_SIZE/OUT_SIZE，
    flush 0x20001 + `CTL_START(0x1C)=1`。
- **SDE v1 常量**（sony-kernel-4.4）：
  - `SRC_SIZE=(h<<16)|w`、`OUT_SIZE` 同；`SRC_XY/OUT_XY=(y<<16)|x`。
  - BGRA8888：`SRC_FORMAT=0x236FF`、`UNPACK=0x03020001`。
  - flush：VIG0=BIT(0)、CTL=BIT(17)、LMn=BIT(6+n)。
  - CTL：`CTL_TOP 0x014`、`CTL_START 0x01C`。
  - QSEED 相位：`phase=(2^21*src)/dst`；1125→720=`0x320000`，
    2436→1280=`3991142`。
- **下一步**：
  1. v241 真机看彩条 → 若成功，直扫写通路成立；若黑屏，看 v240 dump
     （格式/尺寸/opmode）。
  2. 实现 `sweetfb_direct=2`：客户端 surface 1125×2436 BGRA + QSEED3
     缩放到 720×1280（VIG 0x210..0x22C 相位；QSEED3 preload/sharpen 按
     `mdss_mdp_pp.c` 落），cmd-mode CTL kick + TE/done。
  3. 验证后把默认路径切到直扫，保留拷贝 fallback（boot-arg 可回退）。
- **风险**：mdss iommu 可能受 `hyp_secure_alloc` 限制（显示 SMMU 未用；
  本方案直打 PA，不经过 SMMU）；CTL kick 无 IRQ 处理时可能卡显示，不影响
  USB 控制台/系统。

## B. CPU/SMP（战略第 1 步）
- **现状**：cmdline `cpus=1`；SWEET 支持 `SWEET_SMP_MAX_CPUS 8`，
  PSCI CPU_ON；topaz 需要 shim 预铺 `gold_gicr_prepare()`（我们缺）。
- **下一步**：
  1. 从 topaz shim（`research/` 或导入补丁 0085-0089 来源）提取
     `gold_gicr_prepare()`；在 shim 里为 Gold/Silver 全部 redistributor
     做 WAKER/IGROUPR/IPRIORITY 初始化。
  2. 先 `cpus=4`（Gold 0x100-0x103）候选镜像；再 8 核。
  3. 拓扑/调度：参考 `research/ArmCpu` 与 Pagani（Clutch pset 跨 8 核）。
- **风险**：Silver 核 16K granule 问题（我们 4K，理论上可用）；GIC
  redistributor 未初始化会挂。全程 WDT 兜底。

## C. 触摸 IOHID 发布层
- **现状**：`lilac_touch_rmi4.c` 骨架已有；DT 确认 Synaptics
  `clearpad@2c`；发布层未接。
- **下一步**：
  1. 先查 backboardd 为何不起：IOMFB/IOSurface/sandbox（不要先怪触摸）。
  2. 按 `research/ShengHidInput/NativeHidInput.cpp`、
     `research/UniXNU-sheng/package/HidInputProbe.cpp`、myron 同款，
     在 rmi4 骨架之上叠 IOHIDDevice 发布层（Digitizer/Touch Screen）。
  3. 用 `SweetHID` 现有通道先做自检注入，再接真 IC。

## D. xzp-ios（maple）长期后路
- **可搬**：1088MiB trick（4K 硬件跑 16K 签名页）、原生 APFS 根、
  无 Mac 的 GCC XNU 构建链、`kern.redwood_switch_root`。
- **下一步**：在 `research/` 找到 xzp-ios 仓（或让师兄同步），提取
  1) UEFI 构建脚本；2) APFS 挂载/根切换补丁；3) 1088MiB 常量与
  签名页处理；写成 lilac 迁移清单。

## E. WDT / QR 日志
- WDT：四前提（armed 读回、bite 标定、复位落点、PON 判不了源）；
  需手机在手上实测（nabu 名义 240s/实测 ~40s）。
- QR 日志：sheng `BootLog.c` / `linux-log/` 的 OneSend QR 帧导出，
  作为相机/USB 不稳时的备胎；纯软件可先移植阅读。

- **kgsl_iommu.c 复核（2026-10-29）**：用户 CB 非安全、secure PT 仅
  受保护内容、msm8998 跳过 SCM aperture；CB0=SMMU+0x8000 再次确认。
  → 优先验证 v238 全局 aperture。

## F. GPU CP（今晚真机）
- v238（全局 aperture 0xFC000000，sha `676b7127…`）→ 失败换
  v239（SECVID TSB，sha `7be14eaf…`）→ 可选 v240（dump）。
- 仍失败则转 secure SMMU 研究（hyp_secure_alloc / scm_restore_sec_cfg），
  不再盲试。
- 一键：`bash research/run_v238.sh <img> <tag>`。

- **xzp-ios 已读档（2026-10-29）**：`research/xzp-ios/BUILD.md` + stage1-4。
  - **1088 MiB 区间 `[0xA4000000,0xE8000000)`**；4 KiB 硬件翻译 + 16 KiB
    软件页；恰好 1 GiB 会选 4 KiB 软件页并拒绝共享缓存 16 KiB 签名单元；
    交接 context 需完整对齐的 16 KiB 物理空间（`SonyUfsPrepare.h`、
    `fix_stage4j_page_policy.py`）。
  - 内核：`stage3/sony-xnu8796/` 打到 HackiOS XNU8796；iPhoneOS 16.5 SDK +
    Theos/cctools + 私有 Clang11；`build_worker.py` 记录审计。
  - UFS：`stage4/sony-xnu-storage/kernel_worker.py`、`SonyUfsContract.h`；
    用 `extent_probe.c` 在目标机重测 extent（lilac UFS 0x01da4000）。
  - PID1：`stage2/pid1-heartbeat` 或 `stage4/pid1-apfs-j`；
    `scripts/build_pid1_macho.py` + `KernelContract.h`。
  - APFS：`stage4/apfs_stream.py`、`build_apfs_images.py`（64 KiB 分块压缩）。
  - 公开包不含 Apple 镜像/SDK，无一键刷写；只用临时 `fastboot boot`。
- **下一步**：用 `extent_probe.c` 对 lilac 做只读 extent 测量，再评估
  xnu8796 补丁套到我们树上的可行性。
- **QSEED3 缩放配方（2026-10-29 提取，lilac SDE v1）**：
  - 基址：VIG0 块 `0x0C905000` + qseed 偏移 `0xA00`。
  - 寄存器（相对 qseed）：`OP_MODE 0x04`、`PHASE_INIT 0x0C`、
    `PHASE_STEP_Y_H 0x10`、`Y_V 0x14`、`UV_H 0x18`、`UV_V 0x1C`、
    `PRELOAD 0x20`、`SRC_SIZE_Y_RGB_A 0x40`、`SRC_SIZE_UV 0x44`、
    `DST_SIZE 0x48`；尺寸 `(h&0x1FFFF)<<16 | (w&0x1FFFF)`。
  - 相位：`phase=(2^21*src)/dst`（掩码 `0xFFFFFF`）；1125→720
    `0x320000`，2436→1280 `3991142`。
  - op_mode：`SCALER_EN BIT(0)`、`SCALER_ALPHA_EN BIT(10)`、
    `SCALER_BIT_WIDTH 14`、`Y_FILTER_CFG 16`（bilinear，枚举待查）；
    `PHASE_BITS 0x3F`；preload 默认 H=4/V=3。
  - 参考：`mdss_mdp_pp.c: mdss_mdp_qseed3_setup`、`mdss_mdp_pipe.c:
    mdss_mdp_pipe_calc_qseed3_cfg`、`mdss_mdp_hwio.h`。
  - **宿主单测（2026-10-29）**：`research/test_qseed3.c` 六项检查全过
    （px=0x320000、py=0x3CE666、pre=0x03040304、opmode=0xC0014401、
    src=0x09840465、dst=0x050002D0，RC=0）；v244 参数与原厂公式一致。
  - 待办：补 FILTER_BILINEAR/init_phase 精确值，再实现 `sweetfb_direct=2`
    （1125×2436→720×1280）。

- **v244（已构建，sha `ecc5debc`）**：`sweetfb_direct=2` QSEED3 缩放直扫
  （BGRA8888 + opmode 0xC0014401 + preload 0x03040304 + phase 公式），
  镜像 `research/shim-4k-v244-direct2-boot-gzdtb.img`。

- **触摸线进展（2026-10-29）**：`SweetHID.cpp` 已有 Digitizer/TouchScreen
  发布层与 `sweet_hid_touch()`；`bsd/dev/sweet_touch.c` 目前是 **Goodix**
  后端（lilac 是 Synaptics RMI4）。骨架
  `research/touch-skeleton/lilac_touch_rmi4.c` 已按原厂 i2c-qup.c 回填：
  `QUP_I2C_STATUS=0x404/BUS_ACTIVE=BIT(8)`、`IO_MODE=0x008`
  （OUT_BLK 1<<10、IN_BLK 1<<12、UNPACK 1<<14、PACK 1<<15）、
  `CLK_CTL=0x400`（hs=3，fs=((src/clk)/2)-3；355k@50MHz=0x343，
  @19.2MHz=0x318）、`QUP_CONFIG=I2C_MINI_CORE|N_VAL_V2(7)`。
  - **2026-10-29 二次核实（关键修正）**：TLMM 实际 **EAST tile =
    0x03400000+0x900000 = 0x03D00000**，GPIO_CFG 步长 0x1000；GPIO87/88
    的 I2C5 功能索引=**3**（PINGROUP 顺序），IRQ125=gpio。GCC：AHB 是
    VOTED，使能 `0x52004 |= BIT(17)`；QUP5 apps `0x21008 |= BIT(0)`，
    halt 看 BIT(31)。I2C 分频用 i2c-qup 编码 `hs=3,
    fs=((src/clk)/2)-3`；保守取 fs=0xF7（50MHz→~100k，19.2MHz→~38k）。
    骨架已按以上修正并同步 Mac。
  - **宿主单测（2026-10-29）**：`research/touch-skeleton/test_f11.c` 用合成
    F$11 包验证解析/缩放（x=1087→362、y=1919→639、z=64），`RC=0`；
    RX 两字节 tag 回显已在内核驱动中固定先吞后读。
  - 下一步：实现 shim 侧 `touch_probe()`（qup_init → page0 0x13 →
    PDT 扫描 → F$01 唤醒 → F$11 读指），或直接接进 XNU 并调用
    `sweet_hid_touch()`；先做只读探测，不改分区。
- **参考**：`research/ios-sailfish/xnu/patches/0096-sweet-pixel1-touch-rmi4.patch`
  （A530 的 iOS RMI4 成品）、`research/ios_sagit/drivers/input/SynapticsTouch/RMI4.h`。

- **v245（已构建，sha `fa237f32`）**：内核 RMI4 驱动（QUP5+RMI4+
  SweetHID），`sweetrmi4=1 sweetrmi4delay=60`；镜像
  `research/shim-4k-v245-rmi4-boot-gzdtb.img`。

- **v247（已构建，sha `d9a09fe8`）**：RMI4 诊断版（F11 query、原始包
  hexdump、错误码），`research/shim-4k-v247-rmi4-diag-boot-gzdtb.img`；
  v246（b7ef99f3）诊断未写入，作废。

- **v248（已构建，sha `bc1874d2`）**：HID 自检（`sweethidtest=15`，
  15s 模拟 Home），验证 SweetHID 发布链路；
  `research/shim-4k-v248-hidtest-boot-gzdtb.img`。

- **v249（已构建，sha `04c96385`）**：RMI4 355kHz 精确分频
  （0x318；DT 19.2MHz src），诊断版；
  `research/shim-4k-v249-rmi4-355k-boot-gzdtb.img`。

- **WDT 四前提落地流程（2026-10-29 定稿，需手机在手上）**：
  1. **armed 读回**：shim `wdt_arm(2,3)` 后读 WDT 控制/LOAD 回读（shim 控制台
     或 PON 0x889-0x88d 打点）；确认 ENABLE=1、LOAD=BARK/BITE 预期。
  2. **bite 标定**：用 shim 的 PON timing 技巧——武装后不再 pet，记录从
     `xperable boot` 到 fastboot 重新枚举的秒数；对照名义 240s（nabu 实测
     约 40s），得到 lilac 的实际 bite 斜率。重复 2 次取稳定值。
  3. **复位落点**：每次 bite 后确认 `fastboot devices` 能看到 `BH905ND69G`
     （PON route 0x06 已武装），并记录 LED 颜色；若进 E1F4 立即停止并
     请用户按键（红线）。
  4. **PON 判源**：同时记录 0x88e(step)/0x88f(route)/0x889-0x88d(门铃)，
     证明 PON 单独不能区分 WDT/PSHOLD/异常复位——复位源必须配合
     shim 打点或 last-step 才能定。
  - 结论：shim 期 WDT 即 Mu 侧等价物；「躺」之前必须完成 1-3 的实测，
    **不做无人值守 bite 测试**（可能进 E1F4）。工具：`research/read_com.ps1`
    （若有 USB）＋ `fastboot devices` 计时。

## G. 镜像/提交索引
- `research/shim-4k-v238-gva-boot-gzdtb.img`（676b7127…）
- `research/shim-4k-v239-gva-secvid-boot-gzdtb.img`（7be14eaf…）
- `research/shim-4k-v240-gva-dispdiag-boot-gzdtb.img`（da397632…）
- `research/shim-4k-v241-disp-selftest-boot-gzdtb.img`（见 AGENTS 更新）
- Mac 分支 `lilac-gpu`：108642a00（v238+v239）、5c3f37bba（v240）。
- Patch 仓：d990f2d3（离线 checkpoint）。
