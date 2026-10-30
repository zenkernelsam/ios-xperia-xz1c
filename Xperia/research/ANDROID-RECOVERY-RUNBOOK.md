# Android 恢复 runbook（lilac，newflasher）

> 触发条件：Android 卡 Docomo 残影、无 adb；根因是 userdata FBE 损坏
> （见 AGENTS 2026-10-24 11:15）。`fastboot format userdata` 单独不够。

## 前置（硬性）
1. 手机进 **绿灯 flash mode**：关机后按住 **音量下** 插 USB。
2. 固件包：`SO-02K_47.1.F.1.105_1311-8845_R14B.zip`（本仓库根）。
3. **隔离**：把 `*.ta`（实际 9 个，以 zip 列表为准）与 `partition/` 移到
   `flash/_holdback/`。
   `.ta` 会写 Trim Area，`master-reset.ta` 可能清 unlock → Docomo 重锁。
4. 确认 `flash/` 中无 boot/xfl 相关 sin（O_77 exploit + P_114 ABL 不受影响）。

## 刷写
- newflasher 交互答案序列：`printf 'n\na\nn\nn\nn\n'`
  （driver=n, reboot=android, dumpTA=n, wipe=n, 最后一问 n）。
- kernel.sin = 官方 boot，会覆盖 Magisk（root 通道丢失，需重装）。

## 恢复后
- 等 Android 桌面；`adb devices` 应为 `device`（已授权）。
- 验证：`adb shell getprop sys.boot_completed` = 1、
  `ro.crypto.state=encrypted`。
- 若要 adb 免授权镜像：`research/boot-adb-force-lilac.img`（注意
  fastboot boot 标准镜像有 ~40–90s 死于充电模式的历史缺陷）。

## 后续（GPU retained 实验）
- Android 正常后，**普通 `adb reboot bootloader` 不保留 GPU 状态**；
  需要 kexec 路径才可能保留（尚未实现）。在实现前，retained 探针
  只用于确认“热复位后状态是否存在”，不要据此下结论。
