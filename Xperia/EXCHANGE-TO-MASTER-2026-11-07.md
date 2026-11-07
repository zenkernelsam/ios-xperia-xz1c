# 交给师傅：lilac v653/gl5 实机反馈（2026-11-07 12:26）

> 对象：`research/lilac-loop` + `research/lilac-display` 的作者（师傅）。
> 目标：请据此改/给下一发镜像。手机当前安全停在 **fastboot**（BH905ND69G）。
> 原始证据：`research/evidence-20261107/`（`com17_v653.log` 1.25MB、
> `rpc_v653_return.log`、`cam_v653a/b.jpg`）。root = **gl5**
> （sha256 `e9bf1547b6a7e9a33b51c2749c643bc2`，迁移开启 + Setup 跳过，已刷）。

## 1. 本轮做了什么

- 按闭环文档：先离线 `OFFLINE VALIDATION OK`；相机恢复后，用
  `guarded_xperable.sh` 单发 **v653 rpc-cpu-long**
  （sha `4f6e6d7da1c0650c…`，`root up deadline -> 7200 s` 已实测正确，
  `SWEET LOOP READY token=1af70510845769c6`）。
- 实机从 11:05:11 跑到 12:25（80 分钟），全程串口捕获。

## 2. 结果 A：RPC 主动返回（两次都成功）

- 第一次（v652，11:02）：`fastboot c61643271b7b7268` →
  launchd quiesce → `vfs_unmountall` → `halt_all_cpus`，数秒后
  fastboot 出现（BH905ND69G）。**注意**：约 10 秒后设备又落进
  **E1F4 充电界面**，需按键退出。第二次（v653）返回 fastboot 后
  目前稳定（>1 分钟仍 0DDE）。
- 两次都在 USB 常连、外部供电状态下完成；`pon=0x06` 路径无 PSHOLD 写。

## 3. 结果 B：迁移长跑 80 分钟，UI 未离开启动 logo

时间线（串口）：
```
11:05  root up deadline 7200；GPU disabled(norpm)+async；exec launchd
11:06  exec SpringBoard/backboardd；datamigrator/migrationpluginwrapper 启动
11:07  SWEET FB SURF id=3 ... avg=2（启动 logo）
11:38  115k swaps；SURF 仍 logo
11:57  183k swaps；SURF 仍 logo
12:06  194k swaps；SURF 仍 logo
12:17  194k swaps（10 分钟无新增）；SURF 仍 logo
12:25  194k swaps；SURF 仍 logo -> 判定超时，RPC 收回 fastboot
```
- **swap 在 ~63 分钟后完全停增**（CA 不再出新帧），SURF 始终是
  居中的启动 logo（avg=2）。这与 ios-sweet “迁移走满后不再绘制”一致，
  但 SpringBoard 没有切到主页/锁屏。
- datamigrator 活跃期间：
  `AKS sel 101 -> ok`、`sel 93/34 -> 0xe00002c7`（不支持）、
  `sel 17` ok；`migrationpluginwrapper` 共 exec 3 次（与 ios-sweet 相同）。
- SpringBoard 线程栈仍是 LaunchServices 同步等待
  （`__LSCopyServerStore` → `LAUNCH_SERVICES_IS_RESEEDING…`），
  说明**迁移完成后 LS/图标库那一步仍未完成或再次进入**。
- 无 GUI 相关崩溃；崩溃循环只有 fairplayd.H2 / bluetoothd /
  TTS（MacinTalk、SiriTTS）/ driverkitd（无硬件，已知）。

## 4. 结果 C：QSEED3 direct=2 实机不出画（关键）

内核日志明确走到硬件路径：
```
SWEET FB: AppleCLCD 720x1280 stride 2880 (surface 2880) at 0x9d400000,
          default surface 1, presented as 1125x2436
SWEET FB: panel BGRA stride 2880 filter=1 direct=2
SWEET FB: direct 2 1125x2436 -> 720x1280 pa=0xb5300000 stride=4608 qseed=0x40034401
SWEET FB: direct 3 1125x2436 -> 720x1280 pa=0xb5db8000 stride=4608 qseed=0x40034401
```
但相机实拍（`cam_v653a/b.jpg`）面板显示的是**上一靴早期的红底
verbose 文本，且行重叠**；80 分钟内从未出现 CA 画面。串口里
`SWEET FB SURF` 正常、swap 计数在涨，说明 CA 侧没问题，
**问题在 MDP 扫描/缩放输出没有真正切换或格式不对**。

我们此前的实测基线（旧内核）：
- PE video：`720x1280 stride 2160 depth 24`；
  VIG0 dump：size/img/out 均 720x1280、stride 2160、unpack 0x20001；
- v643 整屏洋红/青探针（2160/RGB888）实拍**满屏可见**，
  证明面板扫描 0x9d400000 且 XNU 写屏有效。
- 因此怀疑：新契约把内部布局改成 **BGRA/2880**，但 MDP 实际
  扫描仍是 2160，或 QSEED3 的 DST/扫描输出格式未与新契约同步，
  导致面板停留在旧帧。旧红字重叠也符合“2160 内容按 2880 扫描”的错位。

## 5. 想请师傅确认/修改的点

1. **面板真实扫描契约**：新内核是否把 MDP VIG0 的
   src stride/out size/格式/dst 一并切到 BGRA/2880？请对照本机
   `PE video 2160/24 + VIG0 dump` 的真实值，给一版能在 2160 面板
   上出画的 direct2（或明确 2880 需要哪些 MDP 寄存器）。
2. **CPU direct=0 路径 A/B**：请给一版强制 CPU blit 的镜像
   （类似 v649/v652）供实机**先验呈现**；如果它也花屏，就能确认
   是 2880/BGRA 契约与面板不符，而不是 QSEED3 特有问题。
3. **迁移完成标记**：80 分钟后 swap 停增但 SURF 仍是 logo。是否有
   离线/串口可读的“迁移完成 / LS 建库完成”标记（文件、sysctl、
   计数器）？或者建议更长的等待（下一发 2h+）？
4. **LS 阻塞的绕法**：如果迁移已完成而 SpringBoard 仍卡
   `_LSContextInitCommon`，是否值得在 root 侧预置容器/LS 数据库，
   或调整 lsd/图标服务的启动顺序？（我们 gl4 跳过迁移时同样卡这里。）
5. **RPC 返回后 E1F4**：第一次 smoke 返回 fastboot 约 10s 后落
   E1F4；第二次没有。若这是 PON 复位与 USB 供电的竞态，是否要在
   ACK 后延迟/等待条件再复位？

## 6. 现场状态与可用物

- 手机：fastboot（0DDE，BH905ND69G）。USB 健康（getvar 正常）。
- 现刷 root：gl5（e9bf1547…）。
- 可复现镜像：v649/v650/v651/v652/v653/v654 均在 `research/`，
  sha 见 `research/lilac-loop/artifacts.json`。
- RPM 仍为常电域死锁（`txh=8/txt=0`，handshake timeout）；本机
  `长按电源断电` 不会复位它，拆电池之前 GPU 不可用。
  参考 `HANDOVER-2026-11-06.md` 第 3 节。
