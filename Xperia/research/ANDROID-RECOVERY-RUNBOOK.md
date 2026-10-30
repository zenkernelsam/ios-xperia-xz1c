# Android 恢复 runbook（lilac，newflasher）

> 触发条件：Android 卡 Docomo 残影、无 adb；根因是 userdata FBE 损坏
> （见 AGENTS 2026-10-24 11:15）。`fastboot format userdata` 单独不够。

## 前置（硬性）
1. 手机进 **绿灯 flash mode**：关机后按住 **音量下** 插 USB。
2. 固件包：`SO-02K_47.1.F.1.105_1311-8845_R14B.zip`（本仓库根）。
3. **隔离**：把 `*.ta`（实际 9 个，以 zip 列表为准）与 `partition/` 移到
   `flash/_holdback/`。
   `.ta` 会写 Trim Area，`master-reset.ta` 可能清 unlock → Docomo 重锁。
   zip 中 9 个 `.ta` 的构成（2026-10-30 已核对）：
   - 根目录 8 个（auto-boot / cust-reset / fota-reset / master-reset /
     osv-restriction / reset-kernel-cmd-debug / reset-non-secure-adb /
     reset-wipe-reason）→ 已在 `_holdback/`；
   - 第 9 个是 `boot/Lilac_Docomo_XBootConfig_MiscTA.ta`，**整目录 boot/ 不
     解压即天然隔离**（flash/ 当前无 boot/，同时避免刷 bootloader sins）。
4. `fw/tadump/tadump_1.ta`、`tadump_2.ta` 是 TA 导出件，**不得删除**
   （硬性）。源码确认 newflasher 只扫描**工作目录根层**的 `.ta`（不递归
   子目录，v58 `process .ta files` 段），所以 `fw/tadump/` 天然不会被刷，
   无需改名。
5. 确认 `flash/` 中无 boot/xfl 相关 sin（O_77 exploit + P_114 ABL 不受影响）。
   `fw/` 中确实没有 bootloader sin，也无需解压 zip 的 `boot/`。
6. 运行目录必须是 `flash/fw/`（exe 与 .sin 同层），`_holdback/` 在上一层，
   不在扫描范围内。

## 刷写
- 在 `flash/fw/` 下运行 `./newflasher.exe`。`update.xml` 不存在 → 会出现
  keep-userdata 询问（这是我们要的）。
- 交互答案（按 newflasher 源码顺序，2026-10-30 已核对）：
  1. GordonGate driver → `n`
  2. keep userdata → `n`（**n = 擦除 userdata**，FBE 修复必需）
  3. reboot mode → `a`（进 Android；任何未列字符含 `n` 都=关机）
  4. dump trim area → `n`
  即 `printf 'n\nn\na\nn\n'`。
- 条件提示：若开机信息显示电量 <15%，会多出一次
  “understand the risk (y/n)”，此时必须**手动补 `y`**；'n' 会
  `goto endflashing` 中止。所以刷前先充到 >15%。
- `.ta` 刷写无询问、自动执行 —— 全靠第 3 步的隔离。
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
