# GPU warm-handoff contract — lilac (MSM8998 / A540)

状态：草案 v1（2026-11-04 04:05，基于 v568–v586 实测）
目的：绕过 TZ 对 HLOS 的安全 SMMU 封锁——让 **Android/kgsl** 把 GPU
完整启动到非安全运行态，再把运行中的 GPU 交给 XNU/我们的驱动。

## 为什么必须走这条路（实测依据）

- XNU 侧 GPMU 冷启动已成功（`GPMU host ready=1 0xbabeface`，v568）。
- PAS/ZAP SCM 参数与厂商 `subsys-pil-tz.c` 完全一致；auth 返回 0/0。
- 但 CP 从不取指（RPTR 恒 0，GFSR=0，CP 不发任何 SMMU 事务），
  两条驱动路径、auth 前后、16K/32K ring、厂商顺序、TSB、SID 路由均同。
- TZ 封锁证据：写 `RBBM_SW_RESET_CMD(0x43)` / `SECVID_TRUST_CNTL(0xf400)`
  挂总线；SID2/SID3 的 S2CR 写被忽略；正确流程的 ATOS 拿不到翻译；
  `PAS_IS_SUPPORTED(13)` 返回 0，且 `cmd7` 会卡死 SCM（v586）。
- 结论：CP 首次取指要经过 TZ 的 secure CB，而该 CB 的页表/路由只有
  kgsl/PIL 上下文能建立。HLOS 自建页表/身份映射不被 TZ 认。

## 交接记录（40 字节，放在 payload ADT `GPU-HANDOFF`）

小端，紧挨在 4 字节长度前缀之后（与其它 blob 一致，用
`mkpayload.py --blob GPU-HANDOFF=handoff.bin` 打包）：

| off | size | 字段 | 值 |
|----|----|------|----|
| 0  | 4  | magic | `0x4F484755` ("GWHO") |
| 4  | 4  | version | 1 |
| 8  | 4  | flags | bit0 non-secure，bit1 fw-initialized，bit2 quiesced，bit3 ring-valid |
| 12 | 4  | chip | 0x540（A540） |
| 16 | 8  | pm4_gpuva | PM4 微码 GPU VA（kgsl `pm4.gpuaddr`） |
| 24 | 8  | pfp_gpuva | PFP 微码 GPU VA |
| 32 | 8  | ring_gpuva | CP ring GPU VA（RB_BASE） |
| 40 | 4  | ring_dwords | ring 大小（dword，2 的幂，如 4096） |
| 44 | 4  | rptr_gpuva_lo | RPTR shadow GPU VA（低 32 位，可为 0） |

> 注：若实际记录放宽到 48 字节，保留 0–39 字段不变，尾部追加
> `rptr_gpuva_hi` 与 `smmu_bypass` 两个 u32。

## 生产者（Android 侧 kgsl）职责

1. 正常完成 `subsystem_get("gpu")` + kgsl 启动（PIL/ZAP/GPMU/CP）。
2. 保持 GPU 电源/GDSC/GPUCC/RPM 时钟与 NoC 投票，不要 power-collapse。
3. 停 CP：`CP_ME_CNTL=0x303`、VBIF halt=15，等待 drain；
   不清 RBBM、不清 trust、不释放 secure CB。
4. **不清空 ring**，把当前 `CP_RB_BASE/RB_CNTL/RPTR_ADDR` 与 pm4/pfp
   GPU VA 写入 40B 记录。
5. 通过自定义 bootloader/ramdisk 把控制权交给 XNU 镜像（kexec 或
   直接 `fastboot boot` 同一 payload），**不经过 ABL 重新初始化 GPU**。

## 消费者（XNU `sweet_gpu.c`）职责

1. `sweetgpuhandoff=1`：解析 ADT `GPU-HANDOFF`，校验 magic/version/chip
   与 flags 的 bit0–2；失败则打印原因并退回正常冷启动路径（安全）。
2. 跳过 PAS/ZAP/RBBM/CM3 复位/GPUCC 重写；只做：
   - 读回 `CP_RB_BASE/CP_RB_CNTL/CP_PFP_INSTR_BASE/CP_ME_INSTR_BASE`
     与记录比对；不一致则中止，不清 GPU。
   - 读 `0xf400` trust：记录 bit0 必须为 0（non-secure）。
   - 若 bit3（ring-valid）：直接把 ring 当作已配置，只补 WPTR 与
     ME_INIT（按需），然后测试 RPTR 前进。
3. 成功后进入我们现有的 Metal/IOGPU 用户态路径。

## 禁止事项（沿用红线）

- 不写 `0x43`、`0x45 BIT16`（post-boot）、`0xf400`；
- 不碰 secure SID2/SID3 的 SMR/S2CR；
- 不清 ring、不格式化 SD、不写 UFS 分区表。

## 验证计划（用今晚的新工具）

- 生产者成功：Android 屏上能渲染（kgsl 已工作）→ 交接后 XNU
  `sweetfbshot` 应显示锁屏/主页而非 Apple logo。
- 失败分支：无记录/记录不合法时，日志 `SWEET GPU: handoff absent`,
  仍走原冷启动路径，不影响现有镜像。
- 关键串口行：`SWEET GPU: handoff ok flags=... pm4=... pfp=... rb=...`、
  `trust=0`、`RPTR` 前进、`CP_SET_SECURE_MODE` 后 trust 保持 0。

## 仍未解决

- 生产者的“交接跳转”载体：Android 内核需支持 kexec 或能加载我们的
  payload；stock lilac 内核无 kexec。备选：自建 Android 内核 + 简单
  initramfs 只做 kgsl 启动后跳转（工作量大，需要单独立项）。
- 若坚持 XNU 冷启动，只剩 pre-TZ/XBL 桥一条路（需自定义 bootloader）。
