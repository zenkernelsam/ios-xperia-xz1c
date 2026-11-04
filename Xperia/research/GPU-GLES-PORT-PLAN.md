# GPU/GLES 移植计划 — lilac/A540（2026-11-04）

目标：按 ios-sailfish 的 a5xx 方案，让 **CoreAnimation 的 OpenGL ES 渲染器**
跑在 Mesa freedreno 上，通过我们的 XNU 内核 GPU 驱动合成到面板，
先拿到锁屏/主页；Metal 留到以后。

## 架构

```
SpringBoard/backboardd
  └─ CoreAnimation GLES 渲染器
      └─ /usr/lib/sweetgl.dylib（注入 backboardd）
          ├─ Mesa freedreno（GLES 3.x，a540）
          ├─ sweet_drm：libdrm/msm 模拟
          └─ EAGL shim（Apple 接口外形）
              └─ IOKit “SweetGPU” 用户客户端（sel 10-15）
                  └─ bsd/dev/sweet_gpu.c：VM/BO/submit/fence/quad
                      └─ CP（已 LIVE）+ SMMU（已翻译）
```

## 阶段 1（已完成，已编译）

- `bsd/dev/sweet_gpu.h`：a540 UAPI（info/fence/wait/VM/quad）。
- `iokit/Kernel/arm/SweetGPU.cpp`：IOService + 用户客户端；
  sel 14 = wait，sel 15 = info（chip 0x05040001、GMEM 1MiB@0x100000、
  max 710MHz、fence PA）。
- `iokit/conf/files.arm64` 与 `iokit/KernelConfigTables.cpp` 注册。
- `sweet_gpu.c` 若干 API 桩；`sweet_gpu_ready()` 反映 CP LIVE。
- 目的：先让 `sweet_drm` 的 `connect_dev()`（sel 15）有服务可连。

## 阶段 2：VM + BO + submit（下一步）

照 sailfish 0150：

- GPU VA 空间：`GVA_BASE=0x200000000`，8 GiB；L1→L2→L3，
  **我们是 4K 页**（sailfish 16K），`sub = PAGE_SIZE/4096 = 1`；
  按页分配、first-fit rover、每块后留一个 guard 页。
- sel 10 BO new：`IOBufferMemoryDescriptor` 物理页 → `sweet_gpu_vm_map`
  → 返回 handle/GPU VA/用户地址；内核侧写合并映射。
- sel 11 BO free：等最后一次 submit 的 fence 后再解映射。
- sel 12 导入 IOSurface：取 surface 页，submit 前后做 cache 维护。
- sel 13 submit：`struct sweet_gpu_submit{nr_ibs,nr_bos}` +
  `ibs[]`（dword 偏移/长度）+ `handles[]`；内核把每条 IB 变成
  `CP_INDIRECT_BUFFER_PFE`，按 bo VA+offset 指向；返回 seqno。
- sel 14 wait：轮询 fence 页（u32 最后完成 seqno）或内核记录。
- sel 15 info：同上，fence_pa 指向只读页。

## 阶段 3：呈现与合成

- `SweetSurface` 导入/只读、行/地址对齐（sailfish 0157–0162）。
- `SweetFramebuffer` GPU present：双缓冲、GPU 缩放（a540 用 freedreno
  的 blit/quad）、面板逻辑尺寸 750×1334→720×1280（按 lilac 实际）。
- 失败时保留现有 CPU 拷贝兜底。

## 阶段 4：用户态 sweetgl

- 用 Mesa freedreno（a540 支持）构建 `sweetgl.dylib`（iOS 16.7/arm64），
  改 `sweet_drm` 适配我们的 sel 编号；EAGL shim 注入 backboardd：
  `sweetenv=backboardd:DYLD_INSERT_LIBRARIES=/usr/lib/sweetgl.dylib`。
- 先跑 sweetgl 自带 selftest（清屏/小三角形），再让 CA 接管。

## 风险与差异

- **4K vs 16K 页**：sailfish 的 VM/quad 代码按 16K 写；移植时所有
  `PAGE_SIZE` 相关的页数/偏移/guard 要按 4K 重算。
- **a530 → a540**：GPMU/RBCCU/UBWC 频率表与寄存器差异；着色器 IR3 同代。
- **MSM8996 → MSM8998**：RPM/GPUCC/SMMU 已有我们自己的实现（v593/v594
  的时钟+impl-defs 修复必须保留）。
- **许可证**：ios-sailfish 无 LICENSE（默认保留权利），仅作学习/按思路
  重写；AdrenoMetal/hakios-metal 为 MIT；metal2vulkan 为 GPL/LGPL。

## 验证阶梯

1. 编译通过（已完成）。
2. 手机回 fastboot：v595 CP DMA 自检（be8f84c7）。
3. 服务 sel 15：用户态小工具能连上 SweetGPU 并读到 chip/GMEM。
4. BO 往返：内核自检写/GPU 读，回读一致。
5. sweetgl selftest：清屏 + 三角形上屏。
6. CoreAnimation：锁屏 → 主页。
