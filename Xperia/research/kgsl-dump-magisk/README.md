# sweet-kgsl-dump (Magisk module, v1)

在 **stock Android（含 Magisk root）** 上开机后自动把 kgsl/SMMU/GPU 现场
写到 `/sdcard/kgsl-dump/log.txt`，**只读采集**，不写任何分区。

## 安装（需要一次用户操作）

1. 把 `research/sweet-kgsl-dump-v1.zip` 拷到手机（MTP 拖到
   `Download/` 即可）。
2. 打开 Magisk App → Modules → **Install from storage** → 选该 zip。
3. 重启手机；等 ~2 分钟（脚本 `sleep 90`）。
4. 用 MTP 取回 `内部存储/kgsl-dump/log.txt`，发回分析。

## 采集内容

- `id` / 版本 prop；
- kgsl debugfs：`registers`（截 400 行）、`mmu`、`dev`、`preempt`；
- kgsl sysfs：`gpu_model`、`gpu_busy_percentage`、devfreq；
- `dmesg` 中 kgsl/zap/gpmu/smmu/secure/hyp 行（末 250 行）；
- 原始 GPU 寄存器（busybox devmem）：`0x43/0xf00/0xf40`，
  CP `RB_BASE/RB_CNTL/RB_RPTR_ADDR/RPTR/WPTR/ME_CNTL/INSTR_BASE`，
  SMMU `0x5046000/0x5048000/0x5048010/0x5048048`。

## 我们想验证什么

- 正常 Android 下 `TRUST_CNTL(0xf400)` 的值与 `CP_RB_*` 布局；
- kgsl 启动后 CP/RB 的真实寄存器姿态，作为 XNU 暖接力消费者
  （`sweetgpuhandoff=1`）的对照；
- 若能拿到 kgsl 的 `registers`/`mmu` 转储，可确认 secure CB 的
  路由与 TZ 行为，解释 HLOS 冷启动为何 RPTR=0。

## 卸载

Magisk App → Modules → 移除 `sweet-kgsl-dump` → 重启。
