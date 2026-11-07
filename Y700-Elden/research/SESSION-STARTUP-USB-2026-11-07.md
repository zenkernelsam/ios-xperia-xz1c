# SESSION — startup+USB 候选首刷（2026-11-07，师兄执行）

## 操作记录（本轮仅 boot_a，floor `1738713600@0`）

1. PC 监听先行：`elden_usb_console.py --listen --status-interval 5 --seconds 1800
   --wait-seconds 180 --expect-session 02e0a963035676e7`（180s 未等到 CDC 枚举，
   工具报错退出——**不代表 panic，可能校验未完成**；已重启 `--wait-seconds 600`）。
2. fastboot(HA2A1PT2) → `oem edl` → COM7(05c6:9008, location 1-5, Status OK)。
   COM3=另一台 QDLoader 未碰。
3. `minifh.py --port COM7 load` sahara→firehose 正常。
4. `delta_boot_a manual/boot-signed.img(b0e9511b…) ref=ipados-6g-entry(87ab466b…)`：
   **目标基准摘要匹配**，3 runs / 2520 扇区（~10.3MB），主段 34.88MiB/s。
5. reset 发出，COM7 断开=设备重启判卷。
6. 用户确认菜单正常，选第 1 项 `iPadOS startup + USB - TEST`。

## 待验里程碑（师傅标准，不可降格）

连续 ≥10s：`configured=1 dtr=1 cache=0 data=0 init_exec=1 user_trap=1` 且无 panic。
仅出现 Darwin/launchd 字样不算通过。`ELDEN_USB qualification` panic 按 stage 分工
（时钟/电源/DEVICE/SID40/DWC3）。

## 实机判卷结果（第一发 manual，session 02e0a963）

**到挂根前一格全通**，panic 位置明确：

```
EldenRoot: verify ... accepted: SHA256 …(逐块校验全跑完)
NativeUfs: OS volume 04769D26-2CA0-4B25-B443-E2E5FB8380F2 ready
NativeUfs: SystemOS volume 8B46FE7B-2510-4297-AF97-D59BB6FBFC16 ready
nx_mount: disk2 stable checkpoint indices: desc 2 data 4
nx_mount: largest xid 418, best xid 418 @ 3
import_iboot_forward_roothash: could not retrieve
    system-volume-auth-blob from device tree
apfs_extract_roothash: No such file or directory (2)
Still waiting for root device
panic(cpu0): Failed to mount root device @IOKitBSDInit.cpp:984
```

### USB-only 条目第二发：CDC 链路实机证通

屏上 `ELDEN_USB` 资格全过：

```
ELDEN_USB: SM8750 power=fa22f880 master=08080801 cfg=08080801 aggre=08080801
ELDEN_USB: core=3313130 gctl=00102805 DMAwidth=64
ELDEN_USB: SID40 slot=3 CB=3 smr=00000040 s2cr=3 cbar=1f080 sctlr=a0
ELDEN_USB: CDC started DMA=8e9cca00; awaiting PC DTR; no SMMU writes
```

- **PC 侧枚举到 `USB\VID_1209&PID_7004\ELDEN-XNU`（COM13）**——DWC3 device
  模式真实上线。
- 随后同一 `Failed to mount root device` panic 杀内核，监听器未在窗口内
  连上 → `usb-logs/` 无字节残留。**USB 无故障，只是 panic 抢了先。**
- 屏照：`edl_work/startup-candidates-20261107/device-usbonly-panic.jpg`（待转存）。

### 结论

唯一阻塞 = `system-volume-auth-blob` DT 属性。修好它即同时解锁
挂根 + USB 日志流（两者都在 panic 点之前就绪）。

### 修法实施（authblob 变体，师兄造）

**社区方法核实（非 QEMU 补丁路，走 iBoot 原机制）**：
`system-volume-auth-blob` = iBoot 把 IPSW 里 `Firmware/<os>.dmg.root_hash`
（229B IM4P，`isys`=OS / `cssy`=CryptexSystemOS / `casy`?）的 **payload（208B）**
转发进 `/chosen`。文件本体 sha384 == BuildManifest `SystemVolume/Digest`。

- 从 Apple CDN IPSW **zip range 请求**（ZIP64 EOCD）抓回三件 229B：
  `edl_work/root-hash-20261107/`；sha384 全对版（OS `dae58a3c…`、
  SystemOS `56e91c70…`、App `4252d159…`）。
- 208B payload 结构：`{u32 2, u32 0, u32 1, u32 32, SHA256[32], …}`。
- 注入：ADT `/device-tree/chosen` +prop `system-volume-auth-blob`(208B)，
  np 19→20，ADT 13768→14012B，sha `703afe09…`。
- 打包：manual payload.img 换 adt → `startup-authblob.img` → 签名
  **`edl_work/authblob-20261107/startup-authblob-signed.img`
  SHA `c264290c…`，`1738713600@0`**。
- SystemOS 的 cssy blob 暂未注入（mount 阶段先过 OS 关再说）。

### 根因与修法方向

- `system-volume-auth-blob` = 真 iBoot 在 DT 里转交的 OS 卷根哈希凭证；
  我们的 ADT 缺该属性 → roothash import 失败 → mount 拒绝。
- **修法（离线）**：把正确 blob 作为 DT 属性注入内核 device tree；
  值应从 `root.img`（SHA `ae3c0e19…`）的 APFS 卷根哈希 / image-set
  manifest 提取。源侧修补，无需设备。
- USB 未枚举非故障：panic 发生在 USB CDC 初始化完成之前。
- panic 屏照片：微信 `e4833cf7…jpg`（建议转存 `edl_work/startup-candidates-20261107/device-mountroot-panic.jpg`）。

## 边界

- 本次仅 boot_a delta；无 GPT/userdata/ipados 写入，AVB 父链未动。
- 恢复件：`signing/phase5_resign/boot_signed.img`（SHA `8b8e72da…`，stock testkey）。
- 第二发候选 `autostart/`（`f452ebd4…`）备用，未刷。
- 监听原始日志目录：`edl_work/usb-logs/`。
