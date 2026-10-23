# AGENTS.md — Sony SO-02K (Xperia XZ1 Compact / lilac) 工作日志

> 本文件是跨会话交接的**权威状态记录**。接手前先读 `## 当前状态` 和 `## 红线`。
> 每完成一个里程碑更新 `## 当前状态` 并在 `## 变更日志` 追加一条。沟通用简体中文。

---

## >>> 2026-10-24 06:35 修正：WDT 判决作废——06:04 起三发全是哑弹 <<<

- **事故**：06:04 起打包改用裸 Mach-O（`k.sweet`）作 ramdisk，
  loader `magic_ok` 拒跳（"no SWEETXNU payload"）→ **06:05/06:08
  两发 XNU 一行代码没跑**。ramdisk 必须走
  `tools/mkpayload.py KERNEL ADT OUT --cmdline 'debug=0xc serial=3
  cpus=1 keepsyms=1 -enable_kprintf_spam -noprogress'`（ADT=
  `/root/xnu9.adt`，SWEETXNU magic 开头才收）。
- **作废结论**：曾以为 `wdt_disarm()` 让 XNU 跑过死亡窗——实际那次
  是 loader 拒跳后 shim 走到底 PSHOLD 落充电模式。**APSS WDT 元凶论
  未证实**（"加探针死点提前"仍是弱旁证，需真弹复测）。
- **残留数据**：`0x88e=a7` 系 03:46 真弹（pon98 内核）遗留，仍有效。
- **现状**：手机在 E1F4 充电模式（`VID_0FCE&PID_01F4`，充电 App 自
  熄屏），远程无法退出——**需按电源键回 Android**。
- **待发弹药**：`shim-dog65-v2-gzdtb.img` = 0111 内核（永不 PSHOLD）
  + SWEETXNU payload + loader `wdt_arm(60,65)` 长绳兜底。
- **新 loader 模式**：`wdt_arm(60,65)` 跳前上 65 秒长绳——内核得足
  时跑/panic，挂死也由狗踢回 Android。
- **0111 补丁**：SweetPlatformExpert halt 也走 SYSTEM_RESET——堵死
  "panic→断电→充电模式"无人值守死路（若 TZ 拒收则 wfe→65s 狗兜）。
- **PON 标记通道**：`0x88e`=门铃（a1 entry→a3 common_start→a4
  pre-SCTLR→a6/a7 mid→a2 post-MMU），`0x88a-d`=异常字节，
  `0xffbff000`=POST V=P 铁证，`0xffc07000`=ramoops prz。

## 发射纪律（血泪教训，每次都要过）

1. `xperable -B -U -s 0xf49880 -x -4 -6` → **必须亲眼看到两条
   `patched successfully`**，缺一条都不发弹。
2. `xperable -I <img> -1 -c boot -1` 只发一发；跳没跳看
   `fastboot devices` 空不空，不看 OKAY。
3. 发射前清 PON 基线（`echo 088e:00 > .../regmap/spmi0-00/registers`，
   `count` 先设 1）。
4. 收割走 bindershell root + regmap debugfs（su 不可用）。
5. **终端安全态排序**：Android(熄屏) > fastboot > 充电模式(自熄屏但要按键) > 裸跑挂死。

---

## >>> 2026-10-23 22:20 重大突破：`fastboot boot` 镜像必须是 Image.gz-dtb <<<

- **根因**：ABL LinuxLoader 只接受 QCOM `Image.gz-dtb`（`gzip(Image)` 后
  **追加原始 DTB**）。只给 `Image.gz` 时日志报
  `DTB offset is incorrect, kernel image does not have appended DTB` +
  `Dtb offset goes beyond the kernel size`，然后**不跳转**、继续处理
  fastboot 命令。
- **假信号**：镜像被拒后 USB 也会消失、手机也会掉到充电画面，和
  “shim 执行后复位”无法区分 → 由此产生的“10 秒必死/看门狗/SPMI 在
  shim 里失效/MMU 被杀”等结论**全部作废**。
- **破局**：用 TWRP（`research/twrp-lilac.img`）做对照——同流程第一发就跳。
- **验证**：beacon65（红/绿/蓝闪屏）用新格式 boot 后屏幕出现 shim
  console（可见 `65` 等文字），长时间不重启。
- **工具**：`ios-xperia-xz1c/shim/build.sh` 现在默认产出
  `out/shim-*-gzdtb.img`（`GZ=1` 时先 gzip 再 `cat ../dtb.img`）。
- **教训**：payload 不执行时，第一步永远是用已知能启动的镜像做对照 +
  读 ABL 日志确认是否真的跳转，不要用“USB 消失”当执行证据。

## 当前状态（2026-10-20 深夜）

- **Bootloader：已永久解锁**（`unlocked:yes` / `secure:no`），P_114 ABL 完好。
- 系统：Android 8.0.0 `47.1.F.1.105`（为 exploit 降级），正常进桌面。
- XFL：当前是 **O_77**（exploit 垫片，原 P_114 配套 XFL 已备份可刷回）。
- **Magisk v30.7 已装**（boot 分区刷了 `research/magisk-patched-lilac.img`）：
  `adb shell su -c '...'` 直接 root，**永久免授权 adb**（adb_keys 已固化 +
  `/data/adb/service.d/adbalways.sh` 每 boot 兜底）。bindershell 降级为备胎。
- SD 卡 `/storage/654F-41A6`：4GB 全量备份完好，**全程未被刷写**。
- 项目阶段：解锁完成 ✅ → iOS 16 移植进行中（ios-xperia-xz1c 仓库主导）。

## 红线（不可违反）

1. **永不格式化/擦写物理 SD 卡**（`/storage/654F-41A6`）—— 用户全部数据备份在上面的 `Backup/`。
2. `flash/fw/tadump/`（TA 分区 dump）和 `unlock/xfl-backup-original.img`（原 XFL）**不得删除**，是救砖材料。
3. 破坏性刷写（userdata、分区覆写）前必须向用户确认，并明确区分：**内部 userdata ≠ SD 卡**。
4. 不删除 `Backup/`、`research/`、`unlock/` 下任何产物。
5. Windows + Git Bash 环境：`adb shell` 里所有以 `/` 开头的路径会被 MSYS 转义成 Windows 路径 —— **必须 `export MSYS_NO_PATHCONV=1`** 或用绝对 Windows 路径。

## 设备档案

| 项 | 值 |
|---|---|
| 型号 | Sony Xperia XZ1 Compact，Docomo 日版 |
| 代号 | `lilac` / `SO-02K`（fastboot product: `SO-02K`） |
| 序列号 | `BH905ND69G`（adb/fastboot `-s` 指定，旁边还有个 `emulator-5556` 干扰源） |
| SoC | 骁龙 835（MSM8998），Kryo 280：Silver `cpu@0-3` + Gold `cpu@100-103` |
| RAM | 4GB；存储 **UFS**（SKhynix H28U62301AMR，`ufshc@0x1da4000` + QMP v3 PHY） |
| 屏幕 | 4.6" **720×1280** `somc,5_panel`，**DSI command 模式**（注意：非 video mode） |
| 触摸 | Synaptics ClearPad `synaptics,clearpad@0x2c`，I²C 控制器 `i2c@c179000`（BLSP/i2c-msm-v2） |
| 按键 | PM8998 PON（`power-on@800`）：电源 linux,code `0x74`，音量 `0x73` |
| PMIC/供电 | `qcom,spmi@0x800f000` pmic-arb，**老 RPM**（`rpm-msg-ram@0x200000`）非 RPMh |
| GIC/Timer | GICv3 `@0x17a00000`（ITS `@0x17a20000`）；armv8-timer 19.2MHz |
| Framebuffer | `splash_region@0x9d400000` 大小 `0x2400000`（ABL continuous splash） |
| 原系统 | Android 9 `47.2.B.5.38`，bootloader `1306-5035_X_Boot_MSM8998_LA2.0_P_114` |
| 解锁前 | `unlocked:no` / `secure:yes` / **`oem_unlock_allowed:0`**（官方解锁对日版关闭） |

## 工作目录布局（`C:\Users\Cisco He\Desktop\Git\Patch\Xperia`）

| 路径 | 内容 |
|---|---|
| `unlock/` | `xperable.exe`、`LinuxLoader-p114.pe`、`bindershell`、`xfl-o77.mbn`、`xfl-backup-original.img`（31,457,280 B，dd 出的原 xfl 分区） |
| `flash/fw/` | Newflasher v58 + 解包的 `SO-02K_47.1.F.1.105` 固件；`tadump/tadump_{1,2}.ta`；`flash_session/` 为临时产物 |
| `research/` | iOS 移植研究：`ios-sweet/`、`ios-topaz/`、`ios-v60/`、`UniXNU/`（均为浅克隆）；`lilac-stock.dtb`（从 kernel.sin 提取的原版设备树，478,430 B） |
| 备份副本 | `backup_apps.ab`（147MB 未加密 adb backup）、`contacts.vcf`、`contacts_raw.txt`、`sms_ie.apk` |
| 其他 | `make_vcf.py`（联系人转换）、`zadig.exe`、各 zip 原始包 |

工具路径：`C:\Users\Cisco He\Desktop\Git\SchoolBox\Tools\platform-tools_ADB\` 下的 `adb.exe` / `fastboot.exe`。

## 已验证的操作手册

**三种 USB 模式**：
- Flash Mode（**绿灯**，VID_0FCE&PID_B00B）：关机 → **按住音量下 + 插 USB**。驱动 = GordonGate（`SOMC Flash Device`，由 newflasher 生成的 MSI 安装，需 UAC）。
- Fastboot（**蓝灯**，VID_0FCE&PID_0DDE）：关机 → **按住音量上 + 插 USB**。
- ADB：需系统里开 USB 调试 + 授权。

**Newflasher 刷机**（`flash/fw/` 下运行，交互输入 `n\na\nn\nn`）：驱动=n，结束重启=a(android)，dump TA=n（已 dump 过），清 userdata=n。**若不想动 bootloader 先删 `boot/` 目录**（本次靠此保住 P_114；固件自带的是 O_82）。

**临时 root（仅 Android 8）**：
```
adb push unlock/bindershell /data/local/tmp/ && chmod 755
{ sleep 4; printf '<命令>\nexit\n'; } | adb shell /data/local/tmp/bindershell
```
拿到 `uid=0(root)` + SELinux permissive（CVE-2019-2215）。注意此 toybox 无 `head -c`，读固定字节用 `dd bs=<N> count=1`。

**xperable 解锁**（蓝灯 fastboot 下，`unlock/` 目录，需 XFL=O_77 已写入）：
```
xperable.exe -v -V -B -U -s 0xf49880 -4     # → 期望 "LinuxLoader @ 0x... patched successfully"
xperable.exe -c "oem unlock Y" -1 -c reboot -1
fastboot getvar unlocked                    # → unlocked:yes
```
解锁后若卡在开锁警告循环重启：`fastboot format userdata`（本次实测修复）。

**写 XFL**（bindershell root 下）：`dd if=/data/local/tmp/xfl-o77.mbn of=/dev/block/bootdevice/by-name/xfl`（分区 30MB=`/dev/block/sda25`）。恢复原 XFL：`dd if=xfl-backup-original.img of=.../xfl` 或解锁后 `fastboot flash xfl`。

## iOS 移植决策（2026-10-20 定案）

- **路线：ios-sweet**（ABL→shim→XNU）。UniXNU 需要先做 UEFI port，绕路且手机侧无先例。
- **版本：iOS 16.7.16 (20H392)**，iPhone X userland —— PAC 锁死 16.x 上限（XS 起 arm64e）。
- **远期课题（iOS 17+）**：SD835 无 PAC 硅，arm64e 用户态不能原生执行；理论路径 = ① 内核 trap 模拟 retab/braa（热点指令，性能不可行）② 离线 PAC 剥离 dyld_shared_cache（机械改写 pacia→nop/retab→ret，巨大但纯机械）③ 换 SD855+ 自带 FEAT_PAuth 的芯片；且 iOS 17 需配套 xnu-10002+ ABI 移植。公开成果中无完成品（QEMU 模拟 PAC 除外，太慢）。列为 v2.0 研究课题，不影响当前 16.7.16 路线。
- **设备身份两步走**：先 `iPhone10,3/D22AP`（继承上游验证过的配置点亮 GUI）→ 再实验 `iPhone10,1/D20AP`（750×1334 ≈ 720×1280 面板绝配；XZ1c 相机键可映射 Home）。

## iOS 移植评估结论（详见研究报告）

- 硬指标**全过**：解锁 ✅、ARM64 ✅、UFS ✅、4GB ✅、splash FB ✅。
- 官网兼容性分级属 **"Hard" 档**：RPM 供电（非 RPMh）、BLSP I²C（非 GENI）、ARMv8.0 老架构。
- 关键继承：`ios-topaz` 刚解决 ARMv8.0 的 LSE/ldapr 用户态模拟（patch 0081）+ Silver 核 16K 页缺失问题；`ios-sweet` 提供 84 个基础补丁 + shim + mkadt。
- 独特优势：lilac 是 Sony Open Devices 官方 AOSP 设备（内核源码/设备树公开）；720×1280 ≈ iPhone 8 的 750×1334；救砖链路已验证。
- **最大未知数**：cmd-mode 面板的 MDP 自动刷新（FB 写入可能不会上屏）、`fastboot boot` 是否被索尼 ABL 支持、Silver 核 TGran16。

## 构建环境（已配好，2026-10-20）

**WSL2 `Ubuntu-22.04`（root）** = 编译/镜像车间，**Windows** = 设备刷写台，**GitHub Actions** = XNU 内核。WSL 内 `/root/xperia` → Windows 工作目录。

已装：`aarch64-linux-gnu-gcc`、`mkbootimg`（AOSP 源码 `/opt/mkbootimg`，symlink 到 PATH）、`img2simg`/`simg2img`、`hfsprogs`（mkfs/fsck）、`apfs-fuse`（源码编译 `/opt/apfs-fuse` → /usr/local/bin）、`rsync`、`dtc`、`gh` v2.62、`python3`、`cpio`。

注意：XNU 内核走 CI（`gh workflow run xnu.yml`，需 fork 公开仓库，runner macos-14/Xcode 15 —— 新 Xcode 的 iig 与 xnu-8796 IORPC ABI 不兼容）；shim 需先解包 stock boot.img 拿 dtb 到 `shim/../dtb/boot_unpacked/dtb`。

## 拦路狗档案 —— 已破案（2026-10-23，见 HANDOVER-2026-10-23.md）

**根因**：ABL 的 LinuxLoader 只接受 **QCOM `Image.gz-dtb`**（`gzip(Image)` 后**追加原始 DTB**，DTB 不压进 gz）。格式不对时 ABL 不跳转也不报错，设备悬停至复位——**"~10s 死亡"全是假象，我们的代码从未被执行过**。此前"WDT/PMIC/SPMI/EL2/MMU 杀手"清单全部作废。

**正确流程（每会话）**：
```bash
cd unlock && ./xperable.exe -B -U -s 0xf49880 -x -4 -6   # ABL 运行时补丁，每次复位后必重打
./xperable.exe -I <image-gzdtb.img> -1 -c boot -1         # 只发一发！~8-9s 后才跳转
```
**只发一发 boot**；第二发会崩 ABL 掉电（历史误判来源）。
**⚠️ 发射硬条件（2026-10-24 02:38 实锤）**：补丁 stdout 必须亲眼确认
`patched successfully`（grep 计数>0）才准发射。补丁下载中途 stall
（只有 `Starting test4` 无 patched 行）时**发射未打补丁的弹 = ABL 拒收
→ 直接掉 E1F4 充电模式**。宁可重打补丁或 `fastboot reboot bootloader`
刷新会话，也绝不带着未确认的补丁状态发 `-I ... boot`。

**构建**：`cd shim && GZ=1 BEACON=N bash build.sh /root/stock-ramdisk.img` → `out/shim-beacon-gzdtb.img`。

**已验证能力**：shim 稳定执行（beacon65-78）；shim 内 SPMI 正常（PON 0x88F 写 reason=BOOTLOADER(3)<<1=0x06 → 复位自动回 fastboot，**无人值守循环成立**）；UFS 写仍不落地；屏幕 RGB565 但 ABL EBS 后无新帧（显示通道暂废）。

<details>
<summary>旧版排除清单（历史存档，全部作废勿读）</summary>

`fastboot boot` 自定义 shim **必在 ~10s 落充电图标**；stock/TWRP 同路径存活（TWRP 实测活着 >20min）。以下为 lilac 上已确认存在的看门狗清单与排除/嫌疑状态：

| 狗 | 地址/寄存器 | 超时 | 状态 |
|---|---|---|---|
| **APSS WDT**（`qcom,wdt@17817000` msm-watchdog） | RST=+0x04(写1 pet) EN=+0x08 STS=+0x0C BARK=+0x10 BITE=+0x14，tick=32765Hz | DTB bark=12000ms **pet=10000ms** | ⚠️ 头号嫌疑：pet/disarm 实验均失败，但寄存器读写正确性未验证（pure9 待发） |
| **PMIC PON_WD**（PM8998 `power-on@800`） | 走 SPMI，不可裸 MMIO；`QPNP_PON_WD_RST_S2_CTL2=+0x57` bit7=EN | **S1_TIMER_MAX=10256ms ≈ 10s** | ⚠️ 与处决窗口吻合度最高；PMIC 级复位=断电=充电图标。但 Linux 正常启动并不关它（全树仅 ramdump 路径调用 `qpnp_pon_wd_config(0)`） |
| TZ/Secure WDT | SCM `0x02000107` arg=1 disarm（CAF `SCM_SVC_BOOT/SEC_WDOG_DIS`） | — | ❌ smc5 调用后照死，已排除或调用未生效 |
| Synaptics 触摸狗 | DTB `watchdog_enabled=1, delay=3000` | 3s | ❌ 外设内部狗，不关 CPU 事 |

**已排除的死亡假设**：MMU/cache（pure8）、EL2 入口（pure4）、PSCI 全核签到（pure6）、SMCCC keepalive（pure3）、镜像 ARM\x64 头（本来就有）、FB 画屏越界（0x9d400000 合法 720x1280 已验证）、fastboot 闲置超时（空闲无限活）。

**充电图标新解读（重要）**：不一定是"被谋杀"——可能是 **复位后 XBL/PMIC 对异常 restart_reason 的默认落点**。处决与落地是两件事，死亡时刻需要心跳探针实测（pure9）。

**IMEM 分区图（stock DTB 实测）**：`qcom,msm-imem@146bf000` 4KB 页内含 `tz-log@146bf720`（3KB）。**写标记只能用 <0x720 的区域**；v7 的 0x146bf700/780/800 撞进了 tz-log —— 后续标记一律用 `0x146bf000-0x146bf71f`。

**fastboot boot 怪癖**：同一 fastboot 会话内，第一发 `boot` 常 `OKAY` 但滞留 fastboot（蓝灯未跳），**第二发才真执行**（usb_read failed）。判断真执行看 USB 断连，不看 OKAY。

## 下一步（按序）

1. [ ] 验证 `fastboot boot` 可用（蓝灯后 `fastboot boot <任意img>` 看命令是否被接受）
2. [ ] 活设备树补采：开 USB 调试 → bindershell → `/sys/firmware/fdt` + `/proc/iomem`
3. [ ] 克隆 `sonyxperiadev/kernel` yoshino 分支，查 clearpad 协议/面板 cmd-mode 细节
4. [ ] fork ios-sweet → mkadt.py 填 lilac 地址 → shim framebuffer 打印 = 里程碑 1
5. [ ] （可选）恢复原 XFL / 刷回 Android 9（解锁状态永久保留）

## 变更日志

- **2026-10-24 01:xx**：**xperable `-r/-w` 仅限 DDR——碰 MMIO 会崩 ABL（两次实锤）。**
  第二次 fastboot 会话补丁成功（`LinuxLoader @ 0x98db9000` +
  `VerifiedBootDxe @ 0x9b2f0000` patched）后，一条 `-a 0x800f000 -r`（SPMI
  仲裁器探活）立刻 pipe error → 设备复位 → E1F4 充电。此前想走
  `xperable -w 0x84200xx` 从 fastboot 直接 arm PON reason 的方案**作废**；
  arm-pon-fastboot.sh 已停用（改 header 说明）。PON arm 唯一可行路径 =
  shim 内 SPMI（RET=1，`spmi_write_apid(4,0x88f,0x06)`）。
  **fastboot 会话防逃逸只能靠：缩短窗口 + 周期性无害 fastboot 命令保活**
  （ABL 空闲超时会把设备踢出 fastboot）。
  **E1F4 充电模式恢复**：无软件通道，必须按键 —— 插线状态下 **音量上+电源
  长按 ~10s** 强制重启，重启中保持音量上 → 直接回 fastboot 蓝灯；
  或松手进 Android 再 `adb reboot bootloader`。
  **IMEM mortem 取证协议**（shim loader.c 已内置，只欠收割脚本）：
  pre-jump 全态 dump `0x146bf700..77f`（magic `0x77667374`）、
  vectors2 异常 dump `0x146bf780`、XNULDRST 返回记录 `0x146bf800`、
  early stage `0x146bf200/300/400/500`、restart_reason `0x146bf65c`。
  收割：`unattend/harvest.sh` = patch → **单字** xperable -r 各槽
  （禁块读！Android 侧 fmem 块读 IMEM 会 panic，TZ/XPU 保护区）→ `xperable -l`。
  **DDR 复位即死（xnu5/AGENTS 双证）**：early_durable `0xffbff000`、
  prz `0xffc07000`、console prz `0xffcc0000`、`/pram` `0xfaff0000`、
  `sweet_log_ring` 等所有 RAM 通道 = **复位后取证无效**；之前读到的
  "内核代码"实为新一轮 ABL/XBL 映像残留。panic 全文本暂时只能看屏幕，
  标记级死因走 IMEM。
  **>>> 2026-10-24 02:30 标记通道终局定论（实测全家桶）<<<**
  - **IMEM 全灭**：`0x146bf65c`/`0x764`/`0xb14` NS 可写（shim/Android
    fmem 写后回读正确）但 **TZ 在复位路径重写整段 tz-log 区**
    （0x146bf720+ 属 TZ），任何 NS 标记不活到下个 XBL。
    `0x146bf764` 是 20B 记录体（reason+元数据），`0x146bfb14=cookie
    0xDEADD00D`；XBL 只在 cookie 有效时把 `0x764` 搬到 `0x146bfaa4`
    （XResetReasonDxe 读槽）。**写入者 = TZ 复位 teardown，不是 NS。**
  - **PSCI SYSTEM_RESET 从 shim/ABL 上下文被 TZ 拒绝**（HANDOVER 旧
    笔记已记，又忘了一次）→ 落到 wfe → WDT 咬 → crash 复位 →
    `warmboot=0x52d0`。所以 shim 侧做不出"干净 warm reset"。
  - **0x52d0 = "CRASH W/O DUMPER"** = GCC 硬件原因码回退（record
    无效时 XBL 用 `0x161020&0x3ff`）。XNU 死→WDT/crash→恒 52d0。
  - **`warmboot=` 只回显 enum 类**（5500=FASTBOOT/5501-02=NORMAL/
    5503+≈enum10），不透传任意值；`adb/fastboot reboot` 命令路径
    会规范化覆盖。
  - **★ 真通道 = PON spare 寄存器（PMIC 侧，跨一切复位存活）**：
    `0x88e` 实测 **warm reset（sysrq b）和 crash panic（sysrq c）
    都存活**；`0x88f`=SOFT_RB_SPARE 路由字节（reason<<1，RET=1
    机制）。XNU/shim 标记 → SPMI 写 `0x88e` → 收标在 Android：
    ```
    echo 0x88e > /sys/kernel/debug/regmap/spmi0-00/address
    cat /sys/kernel/debug/regmap/spmi0-00/data
    写：echo "88e <hex>" > .../registers   # ASCII "addr val" 对
    ```
    （regmap debugfs 全程无需内核模块；`data` 二进制写会 EINVAL，
    用 `registers` 文本接口。）
  - **自动 panic 提取定案**：XNU stage mark → `0x88e`（1B=128
    标记空间）→ 任意死法存活 → 下个 Android 启动 regmap 直读。
    warmboot= 保留做粗粒度路由旁证。
  - **屏幕叠字病灶定位（02:5x 修正）**：~3 次横重复的旧"2160 列
    GRAM 窗口"假设被 Android fb0 实测**推翻**：`fb0/bits_per_pixel
    =32`、`fb0/stride=2944`、`virtual_size=720,2560` —— MDP 实际
    吃 **XRGB8888 @ 2944B/行**（720px+64B 补齐 128B）。我们写
    RGB565@1440B → 每显示行吞 ~2 行 → 横向重复+纵向压缩。修法 =
    console/XNU fbcon 全改 **32bpp @ stride 2944**（像素 720 不变，
    行内 16px 尾垫）。待 BEACON=80v2 照片终验（图案按 32bpp/2944
    写的，整齐网格=定案）。
  - **xperable -r/-w 仅限 DDR**（IMEM/MMIО 崩 ABL —— 两次充电
    模式事故实锤）；探活只看 patch stdout。
  - **>>> 02:47 PON 通道端到端实锤 <<<**：清 `0x88e=0` → patch →
    发 XNU 弹 → 落 Android → regmap 读回 **`0x88e=0x02`** = loader
    最后标记 `0x77665502` 低字节（D010..D018 全过 + 已跳 XNU）。
    **自动 panic 提取 shim 半段闭环完成**；收割脚本 =
    `unattend/harvest-pon.sh`（adb+bindershell+regmap，已实测：
    读 0x88e/0x88f + warmboot + 解码 + 归档 out/pon-*/）。
  - **0095 XNU 侧 PON 补丁已备**（`xnu/patches/0095-lilac-pon-
    stage-marks.patch`，待 Mac 构建）：start.s 第 4 slot 映
    `0x8000000` block（SPMI arbiter 写通道），arm_vm_init 加
    `slot[3]`，sweet_early.c `early_pon_write()` 裸写
    `0x8420000`（apid4 WDATA0/CMD/STATUS 轮询）。**PON 编码**：
    `0x00-0x7f`=stage 低字节，`0x80|stage`=panic（与 stage 区分）。
  - **BEACON=80 v2**（02:53 发射持屏中）：32bpp XRGB8888 @2944
    写的上半绿/品红横带+下半黑/白竖条。照片判读：整齐网格=
    32bpp/2944 定案；斜切=stride 偏；仍重复=bpp 还不对。

  **不进充电模式的零探测安全循环**（2026-10-24 定型，勿再用内存探测）：
  `xperable patch → xperable -I <img> -1 -c boot -1 → 等 ~54s 自动回
  fastboot（shim RET=1 PON）→ fastboot reboot → Android → cmdline
  warmboot=`。**xperable 探活只用 stdout 验证补丁（"patched
  successfully"），绝不做 -r/-w 探针**；IMEM/MMIО 读取一律走 Android
  root（fmem 单字 / bindershell），不走 xperable。fastboot 会话唯一威胁
  = ABL 空闲超时 → 流程要快或周期 getvar 保活。

- **2026-10-24 00:10**：**panic-hang 根因定位 + 0094 PSCI halt_restart。**
  首射 16bpp 内核后设备没回 fastboot：XNU 晚期 panic 走
  `panic()->halt_all_cpus(TRUE)->PEHaltRestart(kPEPanicRestartCPU)`，
  但 **ARM 平台无人注册 `PE_halt_restart`**（`IOPlatformExpert.cpp:336`
  默认 NULL）→ `haltRestart` 返回 -1 → CPU 进 wfe 死循环 = 黑屏 hang，
  不再 reset，RET 无法接管。期间设备停在 `VID_0FCE&PID_E1F4`
  (USB mass-storage 描述符, XBL 层残留/救援模式)。
  **0094-sweet-arm-psci-halt-restart.patch**：`SweetPlatformExpert::start`
  里 `PE_halt_restart = sweet_psci_halt_restart`（kPEHaltCPU→
  SMC 0x84000008 SYSTEM_OFF；其余→SMC 0x84000009 SYSTEM_RESET）
  —— 所有 panic/halt 经 PSCI 退出 → shim 预置的 PON reason 接管路由。
  kernel.development.sweet.16bpp-psci (17,076,504B) 已编入验证。
  另：stage 脚本幂等防御已修（target 存在则 `sys.exit(0)` 跳过而非
  报错）；deps 启动须显式 `env PATH=/usr/local/bin:...`（install_deps
  跑在 PATH 重建之前）；`MACOS_VERSION/KERNEL_CONFIG/ARCH_CONFIG/
  MACHINE_CONFIG` env 传参跳过 gum TTY 菜单。
- **2026-10-24 凌晨**：**XNU 首次在 lilac 真机运行。**
  `xperable -B -U -s 0xf49880 -x -4 -6` 补丁后 boot `shim-xnu-16bpp-gzdtb.img`
  → shim→loader→XNU 全链通，屏幕出 early console 文本（叠字），
  ramoops `0xffc07000` 读到 `DBGC` 标记（`early_stage_write` 实锤执行）。
  叠字根因：XNU early console 硬编码 32bpp（`EARLY_STRIDE` 按 dword
  计），lilac 面板 RGB565/16bpp/1440B stride。**修复 = `0093-lilac-
  fbcon-16bpp.patch`**（`uint16_t`+`0xffff`+word stride；Stage-0 asm
  band 已被 0092 禁，不动）。注意 dxb 树补丁应用顺序会覆盖原始
  context，补丁须以**打完前序补丁后的树**为准生成（本补丁已验证
  apply）。
  **RET=1 无人值守机制**：`build.sh RET=1` 在 `loader_boot` 前写 PMIC
  `SOFT_RB_SPARE(0x88f)=0x06`（BOOTLOADER reason）→ XNU panic/PSCI/
  WDT 任一复位自动回 fastboot，闭环测试无需人工。
  **Mac 构建环境打通**（AMD Ryzen 5825U Hackintosh, Xcode 26.3）：
  KDK 13.5_22G74 已装 `/Library/Developer/KDKs/`；`dxb/build.sh` 的
  `-j8` 已提 `-j16`；deps 缺 `gum/xcodes/cmake/ninja` → `/usr/local/bin`
  放 stub 但注意 **build.sh 会重建 PATH**（/usr/local/bin 幸存）且
  `install_deps` 跑在重建**之前** → 启动须
  `env PATH=/usr/local/bin:... MACOS_VERSION=13.5 KERNEL_CONFIG=
  DEVELOPMENT ARCH_CONFIG=ARM64 MACHINE_CONFIG=SWEET ./build.sh`
  （env 传参跳过 gum TTY 菜单）；stage 脚本幂等防御 → 重建前删
  `xnu/bsd/pthread/sweet_libpthread`、`xnu/bsd/sweet_hfs`、
  `xnu/libkern/crypto/sweet_bearssl`。
  Git：`617b82c`(beacon 体系)+`54c573a`(upstream panic /pram merge)
  +`94a5874`(0093 补丁)+`97ee29c`(RET=1) 已推 origin/main。

- **2026-10-23 晚**：**突破 2 —— 尾部追加 DTB 导致 ABL 不跳转。**
  `xperable -l` 读 P_114 ABL 日志发现标准 `fastboot boot` 已解压/加载内核
  （Kernel Load 0x80080000），但报 `DTB offset is incorrect` /
  `Dtb offset goes beyond the kernel size` 后不跳转。根因是
  `shim/build.sh` 把 478KB dtb.img 追加到 Image 尾部，与 Image 头
  `image_size`（~250KB）不符。**修复：`NO_DTB=1` 构建**（ABL 用 x0 传
  DTB）。实测无 DTB beacon 用**标准 `fastboot boot` 第一发**即跳转执行
  （PSHOLD 断电）。同时从 RAM dump 了 P_114 VerifiedBootDxe
  （`research/VerifiedBootDxe-P114.pe`，0x25FC 已被 `-6` 改为 `b`），
  `VBDeviceInit` 确认解锁时跳过 AVB。ABL 日志还给出启动标志位表
  （0x4=USB INSERTED、0x8000=HARD RESET……）和 reset-key/shutdown-timer
  逻辑；电池画面 = XBL QcomChargerApp 的充电启动 UI，不是故障。
  新镜像格式：`NO_DTB=1 GZ=1 BEACON=N` + stock ramdisk。
- **2026-10-22 深夜（23:45 追加）**：**"10s 必死"谜底 = `fastboot boot` 需要
  xperable 运行时补丁。** 详见 `HANDOVER-BOOT-KILLER.md` 顶部两节。
  要点：① 每个新 fastboot 会话先 `xperable -B -U -s 0xf49880 -x -4 -6`，
  再用 `xperable -I <img> -1 -c boot -1` 发 boot（标准 fastboot 客户端不行；
  打完补丁后第一条 boot 常不跳转，需发两次）；② 补丁重启即失效；
  ③ shim 确实能执行（PSHOLD/自复位可证）；④ 自复位回 fastboot（RR=
  0x77665500 + PSCI SYSTEM_RESET）可行，可做全自动测试闭环；
  ⑤ start.S 曾有 ICH_EISR_EL2 只读寄存器笔误（已 git 回滚）；空 ramdisk
  会被 ABL 静默拒绝（用 stock ramdisk）；⑥ 待查：delay_ms 是否失效、
  WDT MMIO 是否挂总线、shim 的 SPMI 写为何不落地（PMIC spare 通道已
  验证跨冷启动持久）。手机最终状态：stock boot + Android 8.0.0（充电
  画面按 2 秒电源键回 Android）。
- **2026-10-23**：**BOOT 谜案破案**（HANDOVER-2026-10-23.md）——根因 = ABL
  LinuxLoader 只认 `Image.gz-dtb`（gzip+追加裸DTB），格式错时不跳转不报错，
  悬停复位伪装成"~10s 死亡"。另发现**每会话须先打 xperable ABL 补丁**
  （`-x -4 -6`，复位失效）。shim 已实测稳定执行+SPMI 可控 PON reason
  自动回 fastboot（无人值守循环）。屏幕 RGB565 但 EBS 后无帧，显示暂废。
  下一步：lilac XNU 内核（CI）→ mkpayload → gzdtb shim。
- **2026-10-22 夜**：**`fastboot boot` shim 必死调查 22+ 发全灭，交接 `HANDOVER-BOOT-KILLER.md`**。
  TWRP 同路径存活 >20min（环境放行），但 v10 化石镜像今晚也死（非代码退化）。
  排除：text_offset/gzip/el2全套/MMU/APSS-WDT/TZ-SCM/PSCI/全核/PMIC-PON_WD(SPMI裸驱动)/boot污染/低电。
  关键认知：① 充电图标=PMIC 冷启动（warmboot=0，一切易失证据销毁，死后取证不可能）
  ② DSI cmd-mode 面板 FB 写入不上屏，"看屏幕"通道作废
  ③ `tz-log@146bf720` 占了 IMEM 页 —— 标记限 <0x720
  ④ SPMI v2 裸驱动已实现 `shim/spmi.c`（PON_WD disarm 无效）。
  boot 分区已 `flash` 回 stock（`boot-stock-lilac.img`）。
  **下一棒**：先做 pure12-exec 精确秒表（<3s=代码在跑查定时器；~10s=从未执行查 ABL 路径），
  再考虑 TWRP kernel 缝合（patch code0 跳 payload）。
- **2026-10-21 晚**：**Magisk v30.7 永久 root 上线**。流程：Magisk app 修补
  `research/boot-stock-lilac.img` → `fastboot flash boot magisk-patched-lilac.img`
  → bindershell 最后出力（写 `/data/misc/adb/adb_keys` + `magisk --sqlite`
  灌 uid2000 白名单）→ 重启生效。注意 **magiskd 缓存策略，直改 db 须重启**。
  `/data/adb/service.d/adbalways.sh` 每 boot 兜底 adb_keys。bindershell 降级备胎。
  新增 `DISK-CLEANUP.md`（WSL 虚盘瘦身 ~34G + 可再生 DMG ~7.4G 清单）。
- **2026-10-21 上午**：**shim 真机验证成功 + iOS root 镜像建成**。
  `fastboot boot shim-lilac-v11-ping` 完整跑完（`warmboot=0x77665501`
  只在结尾写 = 全程无崩溃）；v11 起每个 cp_mark 检查点写唯一值
  `0x7766XY` 到 IMEM，卡死也能从下个 cmdline 读出最后位置。
  `ios16-root-lilac.img`（16GiB HFS+）构建+fsck 通过。
  **教训：`devreset`（卸载活设备节点）会把手机侧 USB 打挂** →
  `VID_0000` 描述符失败，软件全救不回，恢复阶梯止步于 `replug`。
  手机在外置 hub `VID_214B` 后面（重启 hub 要针对它而非 ROOT_HUB）。
- **2026-10-21 晨**：**PC 硬件约束 —— ES CPU 稳定性问题，限 70% CPU**。夜间
  mkiosroot 满负荷 rsync 时电脑整体重启（WSL/进程全灭，/tmp 清空）。此后所有
  重负载命令必须套 `taskset -c 0-13`（14/20 核）+ `nice -n10` + `ionice -c2 -n7`。
  hfsplus 模块是运行时装载，重启后需 `insmod /root/wslk/fs/hfsplus/hfsplus.ko`
  重新加载（模块文件持久在 WSL /root/wslk 下）。mkiosroot 已带 CPU 限重启。
- **2026-10-20**：xperable CVE-2021-1931 解锁成功（`unlocked:yes`）。流程：Newflasher 降 47.1.F.1.105（删 boot/ 保 P_114、TA 已 dump）→ bindershell root → dd 写 xfl-o77（MD5 `26bd1901...` 校验过）→ xperable 打 LinuxLoader-p114 补丁 → `oem unlock Y` → `format userdata` 修复解锁后循环重启。SD 卡备份 4GB 完好。提取 `lilac-stock.dtb`，完成 iOS 移植可行性评估并克隆 4 个研究仓库到 `research/`。
