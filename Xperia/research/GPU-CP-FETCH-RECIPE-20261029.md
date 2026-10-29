# A540 CP 取指解锁配方（sagit 实机版 · 2026-10-29）

> 来源：`research/ios_sagit`（Mi 6，**同一颗 MSM8998+A540**），
> iPadOS 18.7.10 / XNU 11417 真机验证——round71 已完成 22 笔原生
> 合成 GPU 作业、round73 DPU 零拷贝扫描 2,073,600 像素全对。
> 我们 v222-v237 卡在 `consumed=0 RPTR=0 trust=1`；他们的代码里有活答案。
> **lilac 移植优先级：最高。**

## 与我们的差异（五个关键点）

### 1. PAS-13 不是一次 SCM，是完整握手（QcomGPUSecure.cpp + SecureFirmwareProtocol.h）
我们 v236 只发了裸 `SET_REMOTE_STATE(0,13)`。他们的协议是
**Acquire → Resume → Validate** 三步带 token 的状态机：
- `QcomSCM` IOService 暴露 `SecureFirmwareRequest` 平台函数
  （64 字节 ABI，peripheral=13 与我们一致）
- Acquire 拿 token → Resume（PAS-13 warm handoff）→
  **Validate 必须回报 `state==Warm` 且 `capabilities&RemoteState`**
  才算数——我们缺的正是"握手确认"环节
- 返回带 `Quarantined` flag / `state>Faulted` 判故障；
  非 Warm 不往下走
- 文件：`drivers/gpu/QcomGPU/QcomGPUSecure.cpp`（85 行）、
  `drivers/include/SecureFirmwareProtocol.h`

### 2. 安全模式由 CP 自己在命令流里切（AdrenoSubmit.h start()）
- `authenticatedZAP` 时**在 ring 里发** `CP_SET_SECURE_MODE(non-secure)`
  （`packet7(0x66,1); put(0)`）+ `packet7(0x26,0)` 等待包——
  **trust 由 CP 取指执行时自己清掉**，不是 CPU 写
- 注释原话："A secure CP needs a confirmed PAS-13 operation and a
  firmware-handled CP_SET_SECURE_MODE transition. **Never write the
  trust register.**"——我们 v234 直接写 SECVID_TRUST 立即复位的
  坑他们早就标了红线
- **trust=1 不是死路**：`trust>1` 才拒绝，`trust==1 &&
  authenticatedZAP` 放行——我们读到的 trust=1 状态其实可解

### 3. 前置条件检查比我们的严格（GPU::Result start 的 13 项门禁）
逐项全过才允许 start：
- `read64(MEBase)==pm4 && read64(PFPBase)==pfp`（微码基址 latch）
- `GPMUReady==0xbabeface && GPMUError==0`（我们的 BABEFACE 同款）
- `ContextSwitch==0`、`(MEControl&Halt)==Halt`(0x303)、
  **`(VBIFHalted&15)==15`**（VBIF 四位全 halt——我们只查了部分）
- `haltedPipelineIdle(Status)`、`Status3&BIT24==0`、
  `InterruptStatus&ErrorIRQs==0`、`CPInterruptStatus&0x3f==0`
- `RBControl==RingControl && read64(RBBase)==ringVA`
- **`RBRead==RBWrite`**（环空游标校验）

### 4. 不重编程 RB_CNTL（保留固件的 PFP fetch 状态）
注释："Reprogramming RB_CNTL resets RPTR **without retiring the
retained PFP fetch state**. Reuse the already owned ring after
ME_INIT/GPMU; preserve its retired prefix and append at the
verified empty cursor."——**我们每次都在 zap 后重排 RB_CNTL**，
可能正是把固件已建立的 PFP 预取状态打掉了。
retained-firmware 路径：不写冷启动寄存器表、不走 SCM bypass。

### 5. 释放顺序：先 VBIF 后 ME
`r.write(VBIFHalt,0); r.write(MEControl,0)`——VBIF 释放先于 ME
释放（与我们顺序/时序可能不同），然后 100ms 内轮询首个
CP 生成的时间戳确认活。

## 启动序列摘要（照抄顺序）
```
halt 确认(ME=0x303, VBIF=15) → InterruptMask=0 → *fence=0 →
RBWrite=read → InterruptClear(OwnedIRQs) →
[authenticatedZAP: ring内 CP_SET_SECURE_MODE(0)+wait] →
timestamp 包 → publish RBWrite → VBIFHalt=0 → MEControl=0 →
轮询首 timestamp
```

## 相关文件（全在本仓库）
- `drivers/gpu/QcomGPU/AdrenoSubmit.h` — start() 全序（493 行）
- `drivers/gpu/QcomGPU/AdrenoStartup.h` — zap/初始化（530 行）
- `drivers/gpu/QcomGPU/QcomGPUHardware.cpp` — 1581 行硬件主体
- `drivers/gpu/QcomGPU/QcomGPUSecure.cpp` — SCM 握手（85 行）
- `drivers/include/SecureFirmwareProtocol.h` — 64B ABI 定义
- `drivers/gpu/QcomGPU/QcomGPUMapper.cpp` + `AdrenoMMU.h` —
  SMMU/IOMapper（显示 MMU 上下文+VBIF halt 建立）
- `docs/gpu/hardware-bringup.md` — 逐轮实机记录（round 系列）
- `docs/gpu/hardware-submission.md` — PM4/Compute/纹理提交细节
- `drivers/gpu/QcomGPU/AdrenoPipeline.h` — Render/Compute
  AOT/JIT（1227 行，IR3 指令、纹理状态、sampler）

## 额外收获（同一仓库）
- **XNU 11417 源构建**（Darwin 24.6，Linux x86_64 主机，无 Mac）
- **DVFS 全套**：QcomOSM 双簇 LUT、SAW AVS、CPRh——4+8 核真机
  （300MHz–2.36GHz，22/30 档）——"CPU 调度"问题的完整答案
- **kernelcache_patcher**：分析 iPad7c 原生 kernelcache 228 个
  kext，虚表 ABI 比对——跑原版 Apple kext 的工具链
- **DPU 零拷贝已通**：iOSurface→显示 MMU→DPU IOVA 直扫，
  与 nativemobiledisplay 同源思路但已在 MSM8998 上验证
- `powerctl` 等一套 ctl 用户态工具（带原生 entitlement 过沙箱）

## 建议行动（给师弟主线）
1. 先读 `AdrenoSubmit.h` start() 13 项门禁——对照我们 v225 的
   `CP cfg` 日志逐项补差（VBIF 15 位、ContextSwitch、ErrorIRQs
   大概率是我们没查的项）
2. 加 `authenticatedZAP` 路径：ring 内 CP_SET_SECURE_MODE + wait 包
   ——不动 trust 寄存器（v234 已证写即复位）
3. PAS-13 握手改三步：Acquire→Resume→Validate(Warm+RemoteState)
4. 停止 zap 后重排 RB_CNTL，复用固件环游标
5. 释放顺序 VBIF→ME
