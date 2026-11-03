# RECON-LILAC-20261103 — lilac 战略情报（黑苹果阵营全矿扫描）

扫描对象：`Patch/Xperia/research/` 下 78 仓全部 git fetch 后的最新远端 HEAD +
官方文档/邮件列表。按对 lilac（MSM8998/A540/iOS）的价值分层。

## S 级 — 同 SoC 同 GPU

### ios_sagit（dipa-studio，Mi6 MSM8998+A540）★ GPU 答案库
现状 GPU 1.88.0 / Metal 0.77.0 / Display 1.0.11（docs/gpu/README.md，
docs 截至 10-23）：
- **引导桥 XnuBridge.efi 完成全套**：PAS 签名 ZAP 装载 + SCM、SMMU 初始化、
  CP/PFP/GPMU 固件启动、CX/GX 与**私有 GPU 时钟**、RPM ACK/通道接续、
  状态交接——正是我们 recipe 说的"UEFI/桥阶段安全引导"的完整实现。
- **桥内 CP 自检**：ZAP bootstrap 用生产 Encoder/Engine 发 Fill32/Copy32/
  Barrier，等硬件 timestamp 验证边界，再 halt/drain 交接；
  IB 单独只读映射，复用 16KiB 保留页。
- 内核侧：原生 IOGPU buffer/异步准入队列、DMA 映射、硬件栅栏、每作业
  独立页表+ASID（ring 执行前后切换根）、CP 故障恢复（重跑 ZAP+新 timestamp）。
- round73：VBIF halt 建显示 MMU 页表 → IOMapper 接管 → GPU surface 经
  DPU 直扫上屏（4352 行跨度、参考像素全对）。当前卡点：原生屏幕唤醒后
  系统合成器停发新作业（Welcome 动画流畅度未过）。
- **对 lilac 的直接可移植件**：私有 GPU 时钟启动序列（我们可能缺）、
  bank0 页表"保留或新建"判定、RPM 通道接续、桥内 DMA 提交验证框架、
  Metal 插件模型（MTLDevice 基类+系统发现入口）。

### ios-poplar / xzp-ios（Yoshino 亲兄弟）
- **ios-poplar**（XZ1）：旧但同平台。"emulation LSE atomic instructions
  in userland"补丁——**MSM8998 大核无 LSE，userland 原子指令需模拟**，
  lilac 迟早踩中（SpringBoard/apps 用 LSE 时）。
- **xzp-ios**（XZ Premium maple）：10-28 发布 stages 1–4：Sony UEFI、
  原生 XNU/PID1、UniXNU UI、APFS userland。S4J 36项 init 检查 + IOSurface
  80项 + UFS 2427 次读 56MB 零错误。GPU/锁屏未动。

### xnu_kernel_sdm835
xnu 11417 树 + "allow UIKit CA_CLIENT work intervals"——UIKit/CoreAnimation
需要内核 work-interval 授权，与我们 launchd/WRONG_PLATFORM 同族修复。

### UniXNU MSM8998 三仓（nash/cheeseburger 多个 fork）
- unixnu-nash-fcxuhaq3 最新：**panic log region 写进 ADT**（崩溃日志回捞的
  干净做法，比我们现在 UFS 尾部埋点更正规）。
- cheeseburger：corecrypto/libm 进 prelink roots。无 GPU。

## A 级 — 同病症（CP/ring/SMMU 不吃）

### ios-fajita（OnePlus 6T，SDM845/A630）★ 同签名故障
- "**sample4 dispatch completes but writes nothing**"——dispatch 完成但
  零写入 = 与 lilac `consumed=0` 同族！
- "**level 3 blocks service mode**"——层级 3 阻断 service 模式（疑似 TZ
  特权分级，与我们 trust/CB5 同类墙）。
- sweetgpu-cli 从 shell 驱动 A630；sweetgpudelay/sweetgpuforce boot-arg。
- 最新：reboot-free GPU loop；SSH root 会冻 → 停在 GPU loop 探索。

### ios-mondrian（K60，A730）
- "**a wedged CP takes the CPU with it**"——CP 卡死连带 CPU 挂。
- "do not read a GPU register right after ringing the CP"——敲铃后立即读
  寄存器即挂（**时序陷阱，我们 poll consumed 的方式需核对**）。
- "ring write hangs too"——写 ring 本身就挂（映射/安全窗问题同族）。
- wsl 自动化：探针自己驱动手机、flash 法替代 fastboot boot。

### ios-s9（SDM845/A630）
- 最新 shim M11：GPU SMMU + **GMU HFI 消息通道**；GPU 调研明确引用
  Bergamota/Chlorophyll/HackiOS；sweet_parallelism=2 测 23→31fps。
- s9-measure.sh 全家桶（fps/CPU/IPI/时钟/内存/电池测量报告）。

### ios-surya（Adreno 618）
- GPU 计划直接写 "following HackiOS / ios-topaz / ios-sailfish"——
  HackiOS 是多家 GPU 路线的源头。
- 做法：先 read-only 时钟/fuse/GPUCC 探针，不急着写。

### ios-vermeer-lab（K70）
- MMU500 reset ACTLR、SIDb6 分配冲突、GPU command DB 快照、
  GPI ring fetch 用隔离 NOP 验证——同为 ring/fetch 验证法。

### pixelios-kernel（Pixel）
- GPU path probes 0118-0120 + diagnostics 0140-0144、phone-postmortem。

## B 级 — 里程碑领先者（周边件照抄）

### ios-sweet（SM7150，dipa 旗舰）
**SpringBoard 主屏 + 触摸 + 按键 + Control Center 全工作**，USB 以太网通。
我们 SWEET 内核同族；其 sweetlog 持久 console、sweet-usbnet 日志流、
recovery 拉日志、同长 dd 改 image 的运维手册全可抄。

### ios-sailfish（Pixel 3a）★ 外设天花板
**Wi-Fi 在 iOS Settings 里能用**（IONetworkingFamily-170.140.2 原生栈 +
SailfishWLAN IOEthernetController，DHCP/Safari/lockdownd 通）；
Wi-Fi PCIe INTA 中断 + 触摸 GPIO TLMM 中断；sweetboost CPU 提频。
→ lilac 外设阶段的教科书。

### ios-sunfish（Pixel 4a）
**modem 经 TrustZone PAS 启动**（boot-arg mpss=1，无 MBA）——与我们
GPU zap 同族 SCM 调用，参数格式可交叉验证。

### ios-a5xelte / ios-v60 / ios-topaz / ios-qemu
- a5xelte（三星）：今晨还在更 lock-screen 性能读数。
- v60：home+touch 成功。
- topaz：GPU 用 HackiOS 补丁（源头开放后再发自己的）。
- ios-qemu：iOS 18 主屏壁纸已渲染（QEMU 参照系）。

### Bergamota（develop）
10-26 merge "chlorophyll-turnip-c432e2"：freedreno-sweet syncobjs、
prime fds、**Turnip 支持**——SWEET 内核上跑 Turnip 的活性仓库
（对 elden 有用；对 lilac 仅作 Turnip 架构参考，a5xx 已死）。

## 上游硬情报
- **Turnip-a5xx 官方判死**（mesa-dev 11/3 Connor Abbott：no plans，
  a6xx bindless 是架构鸿沟）。lilac GPU = sagit 原生 Metal 唯一活路。
- ir3 a5xx GL 编译器上游仍在修（Mesa 主线 a5xx 原子/镜像/分箱修复）。
- **a540_zap 是 OEM 签名**——必须用 lilac 本机提取件（fw-vendor/ 已有 ✓），
  linux-firmware 里 OnePlus 版过不了 Sony PAS。
- sonyxperiadev/kernel（Sony 官方 OSS）：yoshino mainline DT +
  aosp/K.P.1.0.r1 下游 kgsl（a540_hwcg_regs、protected regs 清单）。
- msm8998-mainline/linux：合法 A540 启动序列（zap 节点、gpu_mem 池、
  pm8005_s1 0.988V 高频稳压、gpio-reserved 0-4/81-4）——已浅克隆。
- UniXNU 驱动栈 = A740+ 专属，a5xx 零复用。

## 新入库（research/，均为浅克隆）
`msm8998-mainline-linux`(2b7263c) `sonyxperiadev-kernel`(2b118b6)
`unixnu-cheeseburger-dinner`(7c89ad4) `qcom-fw-setup`(f2320e7)
`whatawurst-lilac`(8b01c2f) `sony-yoshino-common`(7dfd5b9)

## 给师弟的行动排序（GPU）
1. sagit docs/gpu/hardware-bringup.md 逐节对照我们 shim 顺序——
   **私有 GPU 时钟 + RPM 通道**是我们最可能缺的件。
2. SID3 dump 验证 CP 取指流 → 若 secure 流，ring 移 secure 窗
   0xEC000000+ 或走 secure-global SCM 注册；若 user 流，SID3→CB0 即解。
3. fajita NOTES 的 "level 3 blocks service mode" 解读——可能就是我们
   trust=1 的同一堵墙的另一面描述。
4. mondrian 时序陷阱：敲铃后立即读 GPU 寄存器会挂——核对我们
   poll consumed 的间隔。
5. 删 `shimkgsl=1` 的 trust 写（A540 带 CONTENT_PROTECTION，死代码）。
6. poplar 的 LSE 原子模拟：预防针，userland 大 app 时代必中。
