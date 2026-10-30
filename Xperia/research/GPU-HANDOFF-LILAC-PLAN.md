# lilac GPU handoff 生产者设计（shim 阶段，草案）

> 依据：sagit `docs/gpu/hardware-submission.md` 的 40B `qcom,gpu-handoff`
> 契约 + vendor kgsl `a5xx_rb_start`。目标：由 shim（或未来 EFI 等价物）
> 完成 GPU 初始化并把 retained 状态交给 XNU；XNU 只校验与接管。

## 40B handoff（little-endian）
| off | 字段 | 值 |
|---|---|---|
| 0 | u32 version | 1 |
| 4 | u32 flags | 127（7 项承诺全满足） |
| 8 | u32 chip | 0x05040001 |
| 12 | u32 firmwareMode | 1（CP 固件已初始化并保留） |
| 16 | u64 pm4 | == CP_ME_INSTR_BASE |
| 24 | u64 pfp | == CP_PFP_INSTR_BASE |
| 32 | u64 reserved | 0 |

flags：clocks pinned / power pinned / NoC pinned / exclusive mapper /
firmware initialized / **non-secure** / firmware quiesced。

## shim 必须完成（按序）
1. 时钟/电源/带宽：GPUCC PLL、GX/CX GDSC、NoC vote；保持 pinned。
2. SMMU bank0：TTBR0/TCR/MAIR/CBAR/SCTLR + SMR/S2CR（SID0）；
   页表在普通 RAM，TLB 同步；保留 IOVA 窗口不与其他 DMA 重叠。
3. 认证 ZAP：PAS init_image/mem_setup/auth_and_reset（现有 0/0 已通）。
4. CP：INSTR_BASE=pm4/pfp（GPU VA），ME_INIT，`0x66` 切换；
   **trust 必须为 0**（vendor 由 ring 切换；不得直写寄存器）。
5. GPMU：经 CP ring 的 AGC 协议（不是 host IRAM 直写），ready=0xBABEFACE。
6. 停旧提交者：halt PFP/ME + VBIF 15，等 AXI drain，ring idle。
7. 生成 40B handoff 到 ADT `/chosen`（或 Apple DT provider）。

## lilac 已确认/未确认
- 已通：PAS（0/0）、zap auth、GPMU host 载入（但 ring 路径未验证）、
  SMMU 寄存器可写、CP 基址可设。
- 未通：**CP 取指**（ucode RAM 全 F）→ 由 trust=1 与安全域限制。
- 待测（今晚）：不写 TSB（保留 TZ 配置）是否让 CP 取指；
  shim 的 CurrentEL（EL2 才有更多权限）。

## 红线
- 不写 trust 寄存器（直写/TZ io_write 均复位）。
- 不写 SMR/S2CR bypass（曾导致充电界面）。
- 不做 RBBM reset。
- 任何新步骤前先 arm PON fastboot；失败必须 WDT 回 fastboot。
