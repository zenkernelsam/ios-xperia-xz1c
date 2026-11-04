# Metal 栈选型侦察 — lilac/A540（2026-11-04）

## 结论先行

- **可以大规模抄作业**：iOS 侧的 Metal 前端、AIR→SPIR-V/着色器翻译、
  以及“Metal API on Vulkan”运行时都已有开源实现，且都是 MIT/GPL 可研究代码。
- **但 Vulkan 后端在 A540 上不是即插即用**：Turnip 官方目标现在是
  Adreno 600/700/800；a5xx 不在其支持面。直接复用“AdrenoMetal + Turnip”
  需要我们先把 Turnip 移植到 a5xx，工程量巨大。
- **最适合 lilac 的路线**：Metal API/前端参考 AdrenoMetal/metal2vulkan，
  **命令后端直接走我们已打通的 CP（PM4）**，着色器走
  AIR→NIR→IR3（freedreno IR3 完整支持 a5xx）。hakios-metal 已经把
  “Metal 命令模型直驱 Adreno（无 Mesa） + blit 实机验证”走通到 A642L。

## 已拉取/更新的仓库

| 仓库 | 作用 | 状态 |
|---|---|---|
| `UniXNU/AdrenoMetal`（本地 research/AdrenoMetal，MIT） | iOS `MTLAddDevice` 前端 + IOKit/IOGPU provider；AIR→metal2vulkan→SPIR-V→Turnip→NativeAdreno | A740/sheng 上系统 UI 合成已验证；最近提交集中在 tile/GMEM、UBWC、trace、内存复用 |
| `steelbrain/metal2vulkan`（本地 research/metal2vulkan，GPL-2.0+/LGPL-3.0+） | **AIR（metallib/bitcode）→ SPIR-V**；另有 `metal2vulkan-runtime`：Metal API on Vulkan（ash） | 0.2.0 beta；支持 compute/render/tess/tile/mesh pipeline、typed refusals、设备 profile |
| `oosexgang/hakios-metal`（本地 research/hakios-metal，MIT） | **Metal 命令模型直驱 Adreno，无 Mesa**：PM4 包、GEM/submit/fence（msm DRM）、blit/fill 用 CP_MEMCPY/CP_MEM_WRITE | A642L 实测 blit/fill/40 个 in-flight 命令全部通过；着色器尚未接入（计划 AIR→NIR→ir3） |
| `UniXNU/UniXNU-sheng`（本地，已 fetch） | SM8550 设备仓；近 449 个新提交：GPU 调度+Metal 修复、帧延迟诊断、Wi‑Fi 集成 | A740 Metal 驱动“fully working” |
| `dipa-studio/UniXNU-sweet` | sweet 的 UniXNU 移植（UEFI/timer 起步） | 尚无 Metal |
| `UniXNU-nash`（MSM8998！） | 同 SoC 兄弟 | 只到 XNU 引导，GPU 无货 |

## A540 的关键事实

- Turnip（Mesa Vulkan）当前官方范围：Adreno 600/700/800。a5xx 支持
  在历史资料里出现过，但今天的 Turnip 不以 a5xx 为目标；把
  AdrenoMetal 直接接 Turnip 到 A540 需要 a5xx Vulkan 后端工程。
- freedreno 的 **IR3 着色器编译器**完整支持 a5xx；GL 栈也成熟。
  这意味着“Metal 命令 + IR3 着色器”是 A540 最现实的组合。
- 我们的 XNU 侧刚打通 **CP LIVE、trust=0、SMMU 翻译**（v593/v594），
  已经具备“直接提交 PM4”的内核基础；缺的是内存对象/submit/fence/
  IOSurface 的 UAPI 层。

## 建议路线（按里程碑）

1. **KMD/UAPI 骨架**：照 hakios-metal 的 `gpu.hpp`（GEM buffer、submit、
   fence，msm DRM 请求）+ AdrenoMetal 的 `NativeIOGPUProviderProbe.cpp` /
   `OriginalGPUProviderABI.h`（IOKit provider/accelerator ABI），
   在我们 CP-live 的基础上实现最小提交与回读（CP DMA 自检已是第一步）。
2. **Metal 前端最小子集**：借 AdrenoMetal 的 `MTLAddDevice`/family 表/
   IOSurface 扫描输出接口；先支持 command buffer、blit/fill、event/fence
   （hakios 已验证这些在真 GPU 上可行）。
3. **着色器**：接 metal2vulkan 的 AIR 前端思路（AIR→NIR），用 freedreno
   IR3 生成 A540 指令；先跑一个全屏三角形/清屏到 IOSurface，再由
   SweetFramebuffer 扫描上屏。
4. **再评估 Vulkan 后端**：只有当我们要支持 A6xx+ 设备、或愿意做
   Turnip a5xx 移植时，才直接用 AdrenoMetal 的 Vulkan 路径。
   （若做，metal2vulkan + metal2vulkan-runtime 可原样复用。）

## 风险与注意

- `metal2vulkan` 是 GPL/LGPL，链接进 iOS userland 组件前要想清楚
  许可证边界；AdrenoMetal/hakios-metal 为 MIT，更适合直接改。
- AIR 版本：iOS 13.5 的 metallib/AIR ABI 与新版 metal2vulkan 的假设
  可能有差异，需要按样本验证。
- AdrenoMetal 的 NativeAdreno KMD 是 A740 专用；我们只能抄它的
  ABI/前端，不能直接搬驱动。
- Turnip a5xx 移植是一项独立大工程，不应与“先让主页出画面”绑定。

---

# 修正 v2（2026-11-04 06:30）：方向改抄 ios-sailfish

## 先纠正上一版

- **hakios-metal 不是渲染器**：它自己的 README 写明 “Not yet: shaders … only after
  that can CoreAnimation draw through Metal instead of through OpenGL ES”。
  目前只有 blit/fill 命令模型，**无法渲染 iOS UI**。群友说得对。
  它只能当 PM4/提交/fence 的参考。
- **Turnip 不支持 a5xx**：Mesa `src/freedreno/vulkan/tu_device.cc` 中
  `A5XX` 出现 **0 次**（只有 A6XX/A7XX/A8XX）。因此 AdrenoMetal +
  Turnip 在 A540 上不能直接复用；要走 Vulkan 必须先移植 Turnip a5xx（大工程）。
- 同 SoC 的 UniXNU-cheeseburger / nash（MSM8998）**尚无 GPU**；
  生态里没有现成的 a5xx Vulkan 方案。

## 新的主参考：joranv1/ios-sailfish（Pixel 1，Adreno 530，a5xx）

本地已克隆 `research/ios-sailfish`。它的实机状态（2026-10-22）：

- `fastboot boot` 20 秒到**锁屏**，锁屏/主页/App Library/控制中心/设置/全部
  系统 App 可用；触控、亮度、显示睡眠、Wi-Fi 都通了。
- **GPU：CoreAnimation 自带的 OpenGL ES 渲染器，跑在 Mesa freedreno 上，
  通过自研 XNU 内核 GPU 驱动**（Adreno 530 @600MHz，power/clock/SMMU/CP
  微码/zap via TrustZone/BO+提交）。
- **明确 No Metal**：CA 回退到 GLES；需要 Metal 的 App 不工作。
  ——但“主页可达”的目标用 GLES 就够了。
- 用户态同为 iOS 16.7.16（iPhone 8 userland），和 lilac 的 iOS 16.7 同代。
- 关键件：
  - `xnu/patches/0119–0151`：GPU power/CP/SMMU/zap/compute/blit/
    BO submit/user client；
  - `0155–0165`：SMMU fault 非致命、IOSurface 行/地址/只读、GPU present@600MHz、
    IO map 64MB、IOAcceleratorES 静默；
  - `tools/sweetgl/`：Mesa freedreno + `sweet_drm`（libdrm/msm 模拟，
    接内核 BO/submit）+ `eagl.c`（EAGL shim）+ 注入用 `sweetgl.dylib`；
  - boot args：`sweetgpu=8 sweetgpuclk=600 … sweetenv=backboardd:
    DYLD_INSERT_LIBRARIES=/usr/lib/sweetgl.dylib`。
  - 内核侧 compute shader（`tools/gpu-shaders`、`ir3asm`）用于帧缩放。

## 对 lilac 的移植清单（修正后的路线）

1. **内核 UAPI**：把 sailfish 的 BO/submit user client（0138/0150）与
   IOSurface present（0157–0162）移植到我们已 CP-live 的 `sweet_gpu.c`；
   注意我们是 **4K 页**（sailfish 16K），补丁里的页/偏移假设要改。
2. **用户态 sweetgl**：为 iOS 16.7/arm64 构建 Mesa freedreno（a540 已支持），
   改 `sweet_drm` 适配我们的 UAPI；EAGL shim 注入 backboardd。
3. **呈现链**：SweetFramebuffer/SweetSurface 走 GPU present（双缓冲、
   GPU 缩放 750×1334 → 720×1280/或面板逻辑尺寸），保留现有 CPU 路径兜底。
4. **里程碑**：clear color → 全屏 quad → CA 合成一层 → 锁屏 → 主页。
5. **风险**：a530→a540 的 GPMU/RBCCU/UBWC 差异；MSM8996→MSM8998 的
   RPM/GPUCC/SMMU 差异；4K 页适配；面板方向/缩放。

## Vulkan/Metal2Vulkan 的定位

- 保留 AdrenoMetal/metal2vulkan 作为 **Metal 前端与 AIR→SPIR-V 的参考**；
  只有未来做 Turnip a5xx 移植或转 A6xx+ 设备时才启用。
- 当前不把主页押在 Vulkan 上。
