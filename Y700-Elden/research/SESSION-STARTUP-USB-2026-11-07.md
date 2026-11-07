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

## 边界

- 本次仅 boot_a delta；无 GPT/userdata/ipados 写入，AVB 父链未动。
- 恢复件：`signing/phase5_resign/boot_signed.img`（SHA `8b8e72da…`，stock testkey）。
- 第二发候选 `autostart/`（`f452ebd4…`）备用，未刷。
- 监听原始日志目录：`edl_work/usb-logs/`。
