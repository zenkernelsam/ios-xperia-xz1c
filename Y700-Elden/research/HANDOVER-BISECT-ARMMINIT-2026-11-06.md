# HANDOVER — Y700 elden XNU 早死指令级二分（2026-11-06 深夜）

> 给师傅：本轮用 `--reset-at` 桩把内核死亡窗口从"交接后某处"收窄到
> **`_arm_init` 入口 → `_pmap_bootstrap` 之间**。
> 内核确实执行了（蓝带 + 跳回 + arm_init 都实锤到达），
> 死在 arm_init 内部、MMU/pmap 初始化之前——最可能是早期 MMU/页表、
> 异常向量、或源码 console 的 framebuffer 访问在映射建立前踩雷。

---

## 0. 红线（不变）

| 项 | 值 |
|---|---|
| boot floor | **rollback `1738713600` @ location `0`（签名脚本 hardcode，每发签名输出核过）** |
| 签名 | SHA256_RSA4096 / testkey `2597c218aae470a130f61162feaae70afd97f011` |
| Y700 serial | `HA2A1PT2`；EDL = **COM7**；`COM3` 是另一台 QDLoader **勿碰** |
| 其它 fastboot | `BH905ND69G`（Sony lilac，勿碰）；COM12=lilac、COM17=i9100 |
| boot_a 当前 | `bisect-pmap_bootstrap` 判卷像（验尸件，非 Android） |
| 恢复件 | `research/boot_signed.img`（stock testkey，刷即回 Android） |
| 老 FD | `out/phase3/old-fd-verified.bin` sha `e50e1d6e…`，勿换 |

## 1. 判卷协议（reset-at 语义）

`scripts/make_entry_probe_kernel.py` 的 `--reset-at SYM` / `--reset-va VA`：
在目标指令处插入 48B 原位桩 → **执行到达即延时 2s → PSCI SYSTEM_RESET → 自动重启回 UniXNU 菜单**。

判决：**蓝带后自动重启回菜单 = 到达；蓝带后冻住 = 没到达**。
（蓝带入口桩恒定保留——证明桩执行+跳回真入口。）

## 2. 二分判决表（实机）

内核 = rootcheck 基线 `07d4df1d…` + 蓝带 + AMFI `0x4aaecfc→0x17ffffd4` + 各一个 reset 桩。
菜单选 `UFS registers - read only`（probe2），但结论与条目无关（同内核）。

| 检查点 | VA | 结果 | 含义 |
|---|---|---|---|
| 入口蓝带 | stub@0x83c4000 | ✅ 每次出现 | 桩执行、跳回成功 |
| **第一条真指令** | `0xfffffff0073ef05c` | ✅ **重启** | 内核真代码运行 |
| **`_arm_init`** | `0xfffffff0079bd19c` | ✅ **重启** | C 层 arm_init 进入 |
| **`_pmap_bootstrap`** | `0xfffffff0073cac14` | ❌ 冻住 | 没到 pmap |
| **`_machine_startup`** | `0xfffffff0073f0d04` | ❌ 冻住 | 没到 machine_startup |
| **`_initialize_screen`** | `0xfffffff0073bdb34` | ❌ 冻住 | 没到 console init |

### 死亡窗口

```
_arm_init (0x79bd19c) ──[💀 死在此间]──> pmap_bootstrap (0x73cac14)
```

arm_init 前 0x40 字节反汇编：标准栈帧 → **第一个 callee `bl _arm_set_kernel_tbi`（0x73e649c，arm_init+0x3c 处调用）** → adrp 取 boot_args 区、比较、分支……

## 3. 下一发建议检查点（含 VA，直接可造）

在 `_arm_init` 内部掐指令级二分：

| 点 | VA | 判定 |
|---|---|---|
| `_arm_set_kernel_tbi` 返回后 | `0xfffffff0079bd1dc` | 第一 callee 是否生还 |
| arm_init 中后段各 `bl` | 待扫描（本档 §5 有扫描脚本） | 逐步逼近 |
| `pmap_bootstrap` 的**调用点前一指令** | 在 arm_init 内找 `bl 0x73cac14` | 区分"死在调用前"vs"死在 pmap 内" |
| `_pmap_bootstrap` 内部 | 同上法 | 若 pmap 是凶手 |

嫌疑排序（个人判断）：
1. **源码 GOP console 在映射建立前写 framebuffer VA** → data abort 无声死
   （V03010019 的 video base 是物理 PA `0xFC800000`，内核若以 VA 访问而页表未含映射即挂）
2. **启动页表不含 kernel 自身某段**（新 __ELDEN_PROBE 段 vmaddr 0x83c4000
   在高 VA 区，若内核早期页表按老布局建，访问 stub/段即挂——但 stub 在 MMU 关时执行无恙）
3. 异常向量未装 → 任何 abort 死循环
4. `_arm_set_kernel_tbi` / TCR/MAIR 配置在真机 SM8750P 上触发异常

## 4. 镜像清单（全 `1738713600@0`）

均位于 `edl_work/bisect-<tag>-20261106/ufsprobe-bisect-signed.img`：

| tag | reset 桩 | 实机结果 |
|---|---|---|
| machine_startup | `_machine_startup` | ❌ 冻 |
| PE_init_platform | `_PE_init_platform` | 未测（大概率冻） |
| initialize_screen | `_initialize_screen` | ❌ 冻 |
| kernel_bootstrap_thread | `_kernel_bootstrap_thread` | 未测（大概率冻） |
| **firstinstr** | `va 0x73ef05c` | ✅ 重启 |
| **arm_init** | `_arm_init` | ✅ 重启 |
| **pmap_bootstrap** | `_pmap_bootstrap` | ❌ 冻 |

母件：`edl_work/rootcheck-entry-20261106/boot-signed.img` sha `345e5052…`（R1，四条目全部同签名：蓝带+V03010019 冻）。

## 5. 工具链（一条命令复刻任意变体）

```bash
# Mac ~/Desktop/UniXNU_elden
python3 scripts/make_entry_probe_kernel.py \
  --kernel third_party/UniXNU/out/elden/ipados-17.7.11-21H461/elden-ufs_rootcheck/kernel/kernel.macho \
  --adt out/offline-20261105/kernel.macho.adt \
  --expect-kernel-bytes 52023296 \
  --expect-kernel-sha256 07d4df1d49e0dd64acab02e84a74d452c7034acd92e5a44b0ce37d67f53e4b15 \
  --poke 0xfffffff004aaecfc=0x17ffffd4 \
  --reset-at _SYMBOL   # 或 --reset-va 0xfffffff007xxxxxx \
  --reset-delay 2 \
  --output-dir out/bisect-<tag>-20261106

# 灌 payload + 打包（mcopy 需 .cache/mtools/bin 在 PATH）
cp out/rootcheck-entry-20261106/payload.img out/bisect-<tag>-20261106/payload.img
mcopy -o -i out/bisect-<tag>-20261106/payload.img \
  out/bisect-<tag>-20261106/probe/kernel.macho ::EFI/UniXNU/Payloads/kernel.macho
python3 scripts/build_phase2_image.py --kind boot \
  --fd out/phase3/old-fd-verified.bin \
  --payload out/bisect-<tag>-20261106/payload.img \
  --output out/bisect-<tag>-20261106/ufsprobe-bisect.img \
  --embed-payload --work out/bisect-<tag>-20261106 --clang /usr/bin/clang
```

```bat
REM Windows 签名 + 刷机（设备 fastboot → oem edl → COM7）
python research\sign-probe-bootimg.py ufsprobe-bisect.img ufsprobe-bisect-signed.img
python edl_work\minifh.py --port COM7 load
python edl_work\minifh.py --port COM7 delta_boot_a <new> <ref=当前盘上像>
python edl_work\minifh.py --port COM7 reset
```

arm_init 内 BL 扫描脚本（选检查点用）见本档 git 历史或重跑 §3 逻辑：
读 macho 段映射 → `va2fo` → 扫 `0x94xxxxxx` → 符号表 nearest 解析。

## 6. 关键历史定位

- `research/HANDOVER-UNIXNU-CONSOLE-2026-11-05.md`——console poke 判卷失败+V03010019 屏转录
- `research/HANDOVER-UNIXNU-PAYLOAD-2026-11-04.md`——payload 8MiB 截断根因（已修，菜单现 7 条目）
- `research/STRATEGY-Y700-XNU-20261106.md` / `PLAN-NOV06.md`——师傅的 R1 战略与判据
- rootcheck 内核构建：`Mac out/rootcheck-20261106/`（`elden-ufs_rootcheck_defconfig`）
