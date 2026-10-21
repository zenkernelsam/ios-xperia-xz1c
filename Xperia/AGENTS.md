# AGENTS.md — Sony SO-02K (Xperia XZ1 Compact / lilac) 工作日志

> 本文件是跨会话交接的**权威状态记录**。接手前先读 `## 当前状态` 和 `## 红线`。
> 每完成一个里程碑更新 `## 当前状态` 并在 `## 变更日志` 追加一条。沟通用简体中文。

---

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

## 下一步（按序）

1. [ ] 验证 `fastboot boot` 可用（蓝灯后 `fastboot boot <任意img>` 看命令是否被接受）
2. [ ] 活设备树补采：开 USB 调试 → bindershell → `/sys/firmware/fdt` + `/proc/iomem`
3. [ ] 克隆 `sonyxperiadev/kernel` yoshino 分支，查 clearpad 协议/面板 cmd-mode 细节
4. [ ] fork ios-sweet → mkadt.py 填 lilac 地址 → shim framebuffer 打印 = 里程碑 1
5. [ ] （可选）恢复原 XFL / 刷回 Android 9（解锁状态永久保留）

## 变更日志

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
