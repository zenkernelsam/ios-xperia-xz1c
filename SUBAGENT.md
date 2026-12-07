# SUBAGENT.md — Xperia XZ1 Compact (`lilac`) 子代理快速上手手册

本手册面向新派发的工程子代理，读完即可直接开展构建、审计、真机验证与三端同步，无需二次摸索。详细历史与全量规范见 `AGENTS.md`、`docs/STATUS.md`、`docs/BUILD.md`、`docs/OPERATIONS.md`。

## 1. 仓库与环境速查

| 项目 | 精确路径 / 标识 |
| --- | --- |
| Windows 正式仓库 | `D:/Desktop/Git/ios-xperia-xz1c` |
| Coding Tools MCP Workspace | `workspace_id: e8c8cb3173fe44eebf1ee8355b5d2a41` |
| Mac 远程仓库 | `ciscohe@CiscoMac.local:/Users/ciscohe/Desktop/ios-xperia-xz1c` |
| Windows SSH 客户端 | `C:/Program Files/Git/usr/bin/ssh.exe`（必须 `-o StrictHostKeyChecking=yes`） |
| Mac 自动构建暂停锁 | `~/xnu-autobuild.pause`（**必须保持存在**，严禁删除或恢复旧常驻构建器） |
| Windows Python 3.12 | `C:\Users\Cisco He\AppData\Local\Programs\Python\Python312\python.exe` |
| WSL 发行版与仓库挂载 | `Ubuntu-22.04`（`root`），`/mnt/d/Desktop/Git/ios-xperia-xz1c` |
| WSL ARM64 iOS 16.0 工具链 | `/usr/bin/clang-24`、`/usr/bin/clang++-24`、`/usr/bin/ld64.lld-24`，`--target=arm64-apple-ios16.0 -isysroot /root/ios-sdk/iPhoneOS.sdk`，CommandLineTools `/opt/unixnu-linux/CommandLineTools/usr/bin` |
| WSL Mesa / Gallium 路径 | Mesa 源码 `build/air-nir-a540-m1-20261204/mesa-host/src`（上游 `deps/mesa`）；Mesa iOS 生成头 `build/gallium-m2-part2-20261204/mesa-ios`；Gallium M4 源码与库 `build/gallium-m4-20261205/src/{air,m2,bridge}`、`build/gallium-m4-20261205/out-arm64/libmetal_gallium_m4_core.a`、`build/gallium-m4-20261205/scripts/build_arm64_m4.py` |
| Mac Mesa 静态库归档 | `build/mesa-ir3-cache-r1`（及 `build/mesa-ios`） |

**Windows 设备脚本 Python 3.12 PATH 前置**：
```powershell
$env:PATH = "C:\Users\Cisco He\AppData\Local\Programs\Python\Python312;C:\Users\Cisco He\AppData\Local\Programs\Python\Python312\Scripts;" + $env:PATH
python -B --version
```

**Coding Tools MCP `exec_command` 注意事项**：
- 命令字符串禁止包含 shell 组合语法（`;` `&` `|` `>` `<` `` ` `` `$(` `${` 或换行）；多步操作写脚本文件执行。
- 长耗时任务使用 `yield_time_ms: 0` + `read_output` 轮询、`kill_session` 收尾。
- 禁止永久删除文件；废弃文件一律移入原生回收站（Windows/WSL 进 Windows 回收站，Mac 进 Finder Trash）。

## 2. 真机刷机与观测标准流程

### 2.1 核心工具（`tools/device/`）
- **只读 fastboot 健康观测（严禁在正常连续双轮之间“双夹心”调用）**：
  ```powershell
  python -B tools/device/observe_fastboot.py --output "$env:TEMP\fastboot-health-<tag>"
  ```
  要求连续 `>= 30s` 健康（`5s` 轮询间隔，30s 窗口内仅发 6~7 次 `getvar`），`download_commands=0 / boot_commands=0 / reset_commands=0`。**严禁在正常连续双轮之间跑“双夹心” `observe_fastboot.py`！** `controller.py` 的 `wait_return()` 已内置 30s 连续 fastboot 健康门禁（`FASTBOOT_HEALTHY`，同样 `5s` 轮询间隔）；仅在**物理冷重进蓝灯后首次确认、发生异常 `STOP`/未确认回程、或整批任务全部结束收尾时**才允许跑 1 次 `observe_fastboot.py`；上一轮已 `FASTBOOT_HEALTHY` 退出后，直接进下一轮，严禁再补 post-flight 或 pre-flight `observe_fastboot.py`！
- **打包试运行 Bundle**：
  ```powershell
  # Round 1: 新 RAM 自身 CPU 准入（默认 gles，0 行 Gallium）
  python -B tools/device/package_trial.py ramcpu --kernel build/<kernel> --ram build/<ram-dir> --output build/<tag>/ramcpu-r1
  # Round 2: Gallium opt-in 实机验证（--gallium-backend）
  python -B tools/device/package_trial.py gpu --kernel build/<kernel> --ram build/<ram-dir> --output build/<tag>/gpu-gallium-r2 --gallium-backend --screen-after150
  ```
- **离线审计与实机投递（默认 offline，加 `--live` 才下发）**：
  ```powershell
  # Offline 审计（不触碰 USB/COM）
  python -B tools/device/run_trial.py --bundle build/<tag>/ramcpu-r1 --directory "$env:TEMP\audit-r1" --private-evidence <private-dir>
  # Live 单发（每个目录必须全新不存在，位于 Windows TEMP）
  python -B tools/device/run_trial.py --bundle build/<tag>/ramcpu-r1 --directory "$env:TEMP\live-r1" --private-evidence <private-dir> --live
  ```
  GPU 轮需补充 `--owner-evidence`、`--ready-evidence`、`--rpm-evidence`、`--cpu-evidence`（有 Metal/short registry/PNG 时再加对应先验参数）。
- **独立后台单发监督器**：
  ```powershell
  powershell -NoProfile -ExecutionPolicy Bypass -File tools/device/start_trial.ps1 -Request <request.json> -Directory "$env:TEMP\launch-<tag>"
  ```
- **UI 触控与扫描帧视觉自测**：
  ```powershell
  python -B tools/device/ui_selftest.py --run-dir <run-dir> --out-dir <out-dir> --token <token> --playbook <playbook.json> --com-port COM17
  ```

### 2.2 单次双轮验证规范与遇险铁律
1. **Round 1（默认 `gles` 路径，`ramcpu`）**：验证 `inflate/mount/library read=0`、0 行 Gallium 日志、零回归、`dropped=0`、四阶段回退 + `wait_return()` 内置 `>= 30s` 连续 fastboot 健康（`FASTBOOT_HEALTHY`）。
2. **Round 2（`--gallium-backend`，`gpu`）**：携带 Round 1 `--cpu-evidence` 离线审计通过后直接单发（**严禁在 Round 1 `FASTBOOT_HEALTHY` 退出与 Round 2 之间再补 post-flight 或 pre-flight `observe_fastboot.py`**），验证目标 Gallium 指标 + 9 项 GLES + `CA MATRIX` + `v739` 全硬件 + 150s 扫描帧零回归、`dropped=0`、四阶段回退 + `>= 30s` fastboot 健康 + 0 残留 worker。
3. **四阶段安全回退与严禁“双夹心” `observe_fastboot.py`**：仅在当前 `LIVE` 匹配本轮 `token` 时发送回程指令，必须逐项观察到 `ACK → DRAIN → RESET → FINAL_DRAIN`（PON 仅 `0x06`），随后由 `controller.py` 的 `wait_return()`（`5s` 轮询）确认 `>= 30s` 连续 fastboot 健康（`FASTBOOT_HEALTHY`）且旧 worker 退出，即可直接进入下一轮。**严禁在正常连续双轮之间跑“双夹心” `observe_fastboot.py`！** 仅在**物理冷重进蓝灯后首次确认、发生异常 `STOP`/未确认回程、或整批任务全部结束收尾时**才允许跑 1 次 `observe_fastboot.py`。
4. **`xperable test4` 遇险即停与严禁 `fastboot reboot bootloader`**：若 `xperable` / ABL guard 或 `test4 code=1` 报错，**立即停机并回报**，**绝不重发失败包**，也不得换 token 重试同一失败；**严禁用 `fastboot reboot bootloader` 恢复 `test4`**——`fastboot reboot bootloader` 在长会话下有概率掉进无软件出口的 `E1F4` 充电模式（`formal-AGENTS.md` L4042），遇 `test4 code=1` 严格停机不重试，等待物理冷断电重进蓝灯。

## 3. Mac 侧 `sweetgl.dylib` / `glram.zblob` 构建与签名流水线

1. **同步 ARM64 静态库到 Mac**（如需更新 Gallium 核心）：将 WSL 编译产物 `libmetal_gallium_m4_core.a`（`-Wall -Wextra -Werror` 0 warning）及对应头文件同步至 Mac 隔离目录。
2. **编译与签名 `sweetgl.dylib`**：
   - 入口：`gpu/sweetgl/build.sh`（支持 `SWEETGL_MESA_SOURCE`、`SWEETGL_MESA_BUILD`、`SWEETGL_OUTPUT`、`SWEETGL_METAL_GALLIUM_CORE`、`SWEETGL_METAL_GALLIUM_INC`、`SWEETGL_METAL_AIR_INC`）或封装脚本 `tools/build/build_frontend_trial.py --mesa-build build/mesa-ir3-cache-r1 --output build/<tag>/frontend`。
   - 自动执行 `install_name_tool` 与 `codesign -f -s -`、`codesign --verify`。
3. **打包只读 HFS+ `glram.zblob`**：
   - 入口：`python3 -B tools/build/package_glram.py --frontend build/<tag>/frontend --output build/<tag>/ram --presigned --wallpaper-shim build/<wallpaper-shim-dir>`（或按需由未预签前端生成并叠加壁纸 shim）。
   - **必须保留 `/dev/sglram/w`**：`wallpaper_shim.dylib`（**`87,216 B`**，SHA256 `f2052303ee01458647c5ad6b3238930d70d992a676930ffeec4c15ca8d2fb7d7`），同时校验 `/dev/sglram/m`（`sweetgl.dylib`）与 `/dev/sglram/g`（`georead.dylib`）硬链接及只读 HFS+。
   - **体积硬上限**：`glram.zblob <= 8 MiB`（`8,388,608 B`）。
4. **精确 SHA 锁与门禁**：
   - 源码锁：`reproducibility/source-lock.json`
   - 设备工具与共享源码锁：`reproducibility/current-device-tools.json`
   - 必跑门禁（提交前全绿）：
     ```powershell
     python -B tools/validate_current.py
     python -B -m unittest discover -s tools/device -p "test_*.py"
     ```

## 4. 不可触碰的冻结红线与受保护文件清单

### 4.1 冻结内核层（0 字节改动）
- `SweetGPU.cpp` SHA256 必须恒为 `aa2c36792a2298b060aa858eabdc039522fcdde3cfdbafd453c5fc6c0683c157`。
- 所有 `v732` 冻结对象（内核 GPU 底层 / allocator / SCM / PON / RPC / VM）绝对冻结。

### 4.2 绝不触碰的受保护文件 / 分区
- `gpu/metal/air/fixtures/sampler.air.ll`
- `docs/ORGANIZATION.md`
- `docs/ADRENO540-NATIVE-METAL-SURVEY-2026-12-03.md`
- `docs/handover/`
- `gl5`、`userdata`（及 SD / TA / XFL / 校准 / 救砖固件 / 备份，严禁 flash/erase）
- `georead.dylib`
- `xnu/lilac-current.patch`
- `gpu/sweetgl/eagl.c`、`gpu/sweetgl/sweetgl.c`

### 4.3 硬件安全、日志与同步硬约束
- **设备与串口**：仅操作 `-s BH905ND69G`；串口仅限 `COM>=10` 且 VID `1209` / PID `0001`；单 worker 独占串口，严禁并发或碰 `COM3`/其他设备。
- **刷机约束**：单次 `download/boot`、`max_cycles=1`、PON 仅 `0x06`、pass/failure 均 stop、失败绝不重发。
- **日志长度**：单行内核 / observer 日志严格 `<= 180 B`。
- **三端同步**：任何提交后必须同步至 Windows = `origin/main` = Mac，并核对三端 `HEAD` 一致且 Mac `~/xnu-autobuild.pause` 仍存在。

## 5. 当前黄金基线指针（2026-12-07）

- **第二波 `v740` 内核双轮实机完成（`BH905ND69G` 两轮均 `FASTBOOT_HEALTHY` 停在蓝灯；`verify_v740_live_suite.py` `verdict: FAIL`，`reproducibility/v740-periph-ux-turbo-actual-observation-20261207.json`）**：
  1. `build/gallium-m15-r2b-turbo-20261207/ramcpu-r2`（**已完成 `PASS / GOALS_STABLE`**，`token=d79696251b8460e4`，0 Gallium 泄漏，`dropped=0`，回程 `getvar=7` → `FASTBOOT_HEALTHY`）
  2. `build/gallium-m15-r2b-turbo-20261207/gpu-gallium-r2`（**已完成 `PASS / GOALS_STABLE`**，`token=96c25ee418754834`，`M6 RT` 恢复 100% ZERO FALLBACK `cg=18 ce=0 cfb=0 rg=48 re=0 rfb=0 rdfb=0 c_ok=18/18 r_px=76/77 blit=21/21 fsn=1 fb=air:0,blend:0,depth:0,msaa:0,cull:0`，150s 扫描帧 `verified=true`，`dropped=0`，回程 `getvar=7` → `FASTBOOT_HEALTHY`）
  3. `build/gallium-m15-r2b-turbo-20261207/gpu-ux-turbo-r2`（**已完成实机观察 `STOP_ERROR / SCREEN_EVIDENCE_MISSING`**，`token=ccd09d8feca2f238`，`SweetFramebuffer 30 Hz` PASS + `10s` 触控 PASS + `M6 RT` ZERO FALLBACK + `dropped=0`；98.52% 全彩扫描帧处 USB 断连并安全回蓝灯，`quiet_stub` 在 `v739` 0 命中待 `v740` 内核验证；`reproducibility/gallium-m15-r2b-ux-turbo-actual-observation-20261207.json`）
  4. `build/v740-kernel-r1-20261207/ramcpu-v740-r1`（**已完成实机 `PASS / GOALS_STABLE`**，`v740` `3acb80df…`，`token=ebe1377380438e8d`，0 Gallium 泄漏，`v740` 外设/RMI4/Battery/Backlight 均就绪，`dropped=0`，回程 `getvar=7` → `FASTBOOT_HEALTHY`；`verify_v740_live_suite.py` 仅因 `L323` `AppleARMBacklight registered` 与 `libignition` 并发换行粘连触发 `^` 正则未命中）
  5. `build/v740-kernel-r1-20261207/gpu-v740-turbo-r1`（**已完成实机 `STOP / OBSERVATION_INCOMPLETE`**，`token=7568372dd8921d7b`，`M6 RT` ZERO FALLBACK + `M5 64/64` + `M5-R3 5/5` + `CA MATRIX` + `GLAYOUT rev=4` + `30 Hz` + `10s` 触控 + 150s 全彩扫描帧 `verified=true` + `dropped=0`，回程 `getvar=7` → `FASTBOOT_HEALTHY`；`quiet_stub` 仍 `0` 命中、`ReportCrash AKS=211`、250s 窗口被 70.89s 扫描帧回传占满导致 `OBSERVATION_INCOMPLETE`）
- **`v740` Opt-In 候选内核（离线 13/13 PASS，冻结层 0 B 改动）**：`build/v740-kernel-r1-20261207/kernel.v740.macho`（`20,761,872 B`，SHA256 `3acb80dfeaaefd31488b8ea9b5918f6e72b880809ea8d54bd1f64891174c3549`，需显式 `--version 740 --kernel build/v740-kernel-r1-20261207/kernel.v740.macho` 启用）
- **最新 UI 自测 v5 实机闭环（boot #39）**：`ui_selftest.py` v5（`metal-consumer-probe: lockscreen-poster`）复用 `v739` + `M15-r2` `glram.zblob` 单发实机 **`verdict: PASS`**（`token=14ebbd6de692974b`，3 帧扫描帧 diff `96.14% >= 5.0%`，`M7 SYS` 命中 `mode=gallium p=backboardd fb_total=0`，`v739` WLED 只读 `duty0=1989 fault=0`，`16.56 MB` 串口 `dropped=0`，4-phase 回程 + 收尾 5s `observe_fastboot.py` 7 `getvar` / `34.813s` 健康，单次 ABL 会话累计 39 轮 0 `test4` 挂死，`reproducibility/ui-selftest-v5-m15r2-actual-observation-20261207.json`）。
- **最新实机双轮观测（`M15-r2`，boot #37–38）**：Gallium `M15-r2`（`MTLLinkedFunctions` + SceneKit 100% + `ConstGlobalData` + Aggregate/Wide-Vector PHI/Spill SROA，提交 `ed9d8577` / `18b56ff2`）双轮 `PASS / GOALS_STABLE`：4/4 新增 Compute 探针真机 `FD540` 全绿（`SWEET METAL M6 RT mode=gallium cg=18 ce=0 cfb=0 rg=47 re=0 rfb=1 rdfb=0 c_ok=18/18 r_px=75/77 blit=21/21 fsn=1 fb=air:0,blend:0,depth:0,msaa:0,cull:0`），同步实证 `C74` Render 探针因 `m6_r3_tex_vs` 缺少 `slot_32` varying 输出触发 `rfb=1`（待 `M15-r2b` 修复）；其余 `M7 SYS` / `M5 64/64` / `M5-R3 5/5` / 9 GLES / `CA MATRIX` / `GLAYOUT rev=4` / 150s 全彩壁纸扫描帧（`21,180` blocks，PNG `8b6ae8a4…`） / `dropped=0` 全零回归，单次 ABL 会话累计 38 轮 0 `test4` 挂死（`reproducibility/gallium-m15-r2-linkedfn-sroa-ceiling-actual-observation-20261207.json`）。
- **最新实机里程碑基线**：Gallium `M15-r1`（Runtime `MTLFunctionConstantValues` Compute/Render + LRU 缓存隔离 + 32/32 `nir_validate` + 高槽位 `[[texture(10)]]` `image_store` 紧凑重映射）+ 系统切换 A2/A3（只读 `/dev/sglram/gallium.cfg` 保守放量 `AegirPoster`/`PosterBoard` + `SweetMTLDevice` `FD540` 能力 + Gallium `renderClear`/`mipmaps`）+ `ui_selftest.py` v5 实机 `FD540` 全栈 **ZERO FALLBACK** 双轮 `PASS / GOALS_STABLE`（`M6 RT cg=14 ce=0 cfb=0 rg=47 re=0 rfb=0 rdfb=0 c_ok=14/14 r_px=75/75 blit=21/21 fsn=1 fb=air:0,blend:0,depth:0,msaa:0,cull:0` + `M7 SYS` + `M5 64/64` + `M5-R3 5/5` + 9 GLES + `CA MATRIX` + `GLAYOUT rev=4` + 150s 全彩壁纸扫描帧 `verified=true` + `dropped=0` + 单次 ABL 会话累计 36 轮 0 `test4` 挂死，`reproducibility/gallium-m15-r1-fc-imgslot-syscfg-actual-observation-20261206.json`）
- **上一里程碑**：Gallium `M14`（`M14-r1` + `M14-r2` 合并）Compute `read_texture_2d`+`get_width`/`get_height` + Vertex Texture Fetch (VTF) + 完整 `MTLPrimitiveType`+`[[point_size]]` + Fragment `dfdx`/`dfdy`/`fwidth`/`discard`/`front_facing` + Indexed Primitive Restart/`baseVertex` + Texture Swizzle & sRGB Views 实机 `FD540` 全栈 **ZERO FALLBACK** 双轮 `PASS / GOALS_STABLE`（`M6 RT cg=11 ce=0 cfb=0 rg=45 re=0 rfb=0 rdfb=0 c_ok=11/11 r_px=73/73 blit=21/21 fsn=1 fb=air:0,blend:0,depth:0,msaa:0,cull:0` + `M7 SYS` + `M5 64/64` + `M5-R3 5/5` + 9 GLES + `CA MATRIX` + `GLAYOUT rev=4` + 150s 全彩壁纸扫描帧 `verified=true` + `dropped=0` + 单次 ABL 会话累计 34 轮 0 `test4` 挂死，`reproducibility/gallium-m14-vtf-deriv-texview-actual-observation-20261206.json`）
- **`v739` 冻结复用内核**：`build/wave2-stage2-v739-r2-20261205/kernel.wave2-stage2.macho`（`20,727,480 B`，SHA256 `91d10a6e11eee6c2cc49525bdb77142fa62c58afaddc426f5ec16ab8e409a30b`）
- **最新共存版 `glram.zblob`（M15-r1）**：`build/gallium-m15-r1-20261206/ram-r2/glram.zblob`（`4,788,644 B` = `4.567 MiB`，SHA256 `501e28fc7a3577af4dd1a6eb8e4bb81f6ff4f62ee0bc9a4026d0bcda2eee9bef`，`sweetgl.dylib` `16,099,008 B` `f68764f4…` / `fnv=0029018c3ad8e95a` + `MetalResources.dylib` `853,136 B` `e362e834…` + `/dev/sglram/w` 壁纸 `f2052303…` + `georead.dylib` rev 4 `ee7a3207…` + `gallium.cfg` `115 B` `ed83c917…`）
- **Gallium M5 / M6 / M7 / M8 / M9 / M10 / M11 / M12 / M13 / M14 里程碑状态**：
  - `M5-r1`：Opt-in Gallium `pipe_context` 实机 `drv=FD540` 初始化与安全回退 PASS。
  - `M5-r2`：真机 `FD540` Metal AIR Compute 闭环全绿 PASS（`match=64/64 guard=16/16 out=107,108,109,170`）。
  - `M5-r3c`：**真机 `FD540` Graphics `px_match=5/5`（`center_rgba=129,126,127,255`, `vs_us=73441`, `fs_us=3978`）+ Compute `match=64/64` 双管线全绿闭环 PASS**，9 项 GLES + `CA MATRIX` + `v739` 全硬件 + 150s 扫描帧零回归、`dropped=0`。
  - `M6-r1`：**真机 `FD540` Metal API 垂直切片双轮闭环全绿 PASS**（`SWEET METAL M6 RT mode=gallium cg=2 ce=1 cfb=1 rg=1 re=5 rfb=4 rdfb=1 c_ok=2/2 r_px=5/5 fsn=1 fb=air:2,blend:1,depth:1,msaa:1,cull:1`），`M5 COMPUTE 64/64` + `M5-R3 GFX 5/5` + 9 项 GLES + `CA MATRIX` + `v739` 全硬件 + 150s 扫描帧全零回归、`dropped=0`。
  - `M6-r2`：**真机 `FD540` 原生固定管线状态（`blend`/`cull`/`depth`）零 GLES 直通双轮闭环全绿 PASS**（`SWEET METAL M6 RT mode=gallium cg=2 ce=1 cfb=1 rg=4 re=2 rfb=2 rdfb=0 c_ok=2/2 r_px=9/9 fsn=1 fb=air:2,blend:0,depth:0,msaa:1,cull:0`），`M5 COMPUTE 64/64` + `M5-R3 GFX 5/5` + 9 项 GLES + `CA MATRIX` + `v739` 全硬件 + 150s 扫描帧全零回归、`dropped=0`。
  - `M6-r3`：**真机 `FD540` 纹理采样 + `UInt16` 索引绘制 + `setFragmentBytes` 内联常量零 GLES 直通双轮闭环全绿 PASS**（`SWEET METAL M6 RT mode=gallium cg=2 ce=1 cfb=1 rg=6 re=2 rfb=2 rdfb=0 c_ok=2/2 r_px=16/16 fsn=1 fb=air:2,blend:0,depth:0,msaa:1,cull:0`），`M5 COMPUTE 64/64` + `M5-R3 GFX 5/5` + 9 项 GLES + `CA MATRIX` + `v739` 全硬件 + 150s 扫描帧全零回归、`dropped=0`。
  - `M7-r1`：**真机 `FD540` `BGRA8Unorm` RT + `MTLVertexDescriptor` (`[[stage_in]]`) + 2-Target MRT + 真实系统 Metal 流量遥测零 GLES 直通双轮闭环全绿 PASS**（`SWEET METAL M6 RT mode=gallium cg=2 ce=1 cfb=1 rg=9 re=2 rfb=2 rdfb=0 c_ok=2/2 r_px=22/22 fsn=1 fb=air:2,blend:0,depth:0,msaa:1,cull:0`；`SWEET METAL M7 SYS mode=gallium sc_g=0 sc_fb=0 sr_g=0 sr_fb=0 fb=air:0,vdesc:0,fmt:0,mrt:0,msaa:0,sten:0,inst:0,other:0`），`M5 COMPUTE 64/64` + `M5-R3 GFX 5/5` + 9 项 GLES + `CA MATRIX` + `v739` 全硬件 + 150s 扫描帧全零回归、`dropped=0`。
  - `M7-r2`：**真机 `FD540` Instanced Draw (`[[instance_id]]`) + `MTLBlitCommandEncoder` + 多进程限频 `M7 SYS` 遥测零 GLES 直通双轮闭环全绿 PASS**（`SWEET METAL M6 RT mode=gallium cg=2 ce=1 cfb=1 rg=10 re=2 rfb=2 rdfb=0 c_ok=2/2 r_px=24/24 blit=2/2 fsn=1 fb=air:2,blend:0,depth:0,msaa:1,cull:0`；`SWEET METAL M7 SYS mode=gallium p=backboardd sc_g=0 sc_fb=0 sr_g=0 sr_fb=0 fb=air:0,vdesc:0,fmt:0,mrt:0,msaa:0,sten:0,inst:0,other:0`），`M5 COMPUTE 64/64` + `M5-R3 GFX 5/5` + 9 项 GLES + `CA MATRIX` + `v739` 全硬件 + 150s 扫描帧全零回归、`dropped=0`、controller `PASS/GOALS_STABLE`。
  - `M7-r3`：**`--gallium-springboard` 零重编实机观测与定因**（`reproducibility/gallium-m7-r3-springboard-observation-20261206.json`，提交 `d9410688`）：`backboardd` 侧 `M6 RT`（`24/24`, `blit=2/2`）+ `M5`/`M5-R3` + 9 GLES + `CA MATRIX` + `v739` 全硬件 + `dropped=0` 全零回归；实证 `SpringBoard` 成功加载 `/dev/sglram/m` + `SWEET_METAL_BACKEND=gallium` 且在 2×90s 稳态期发出 0 次真实 Metal compute/render 流量，同时定位 `gallium_m5_smoke_ctor()` 未门控 `SWEETGL_TEST=1` 导致非测试进程 90s 超时后触发 `SIGSEGV far=0x4`（下一步 `M7-r4` 门控修复并转向真实 Metal 消费者如 `CollectionsPoster` / `AegirPoster`）。
  - `M7-r4`：**多进程 `SWEETGL_TEST=1` 门控修复 + 低 `getvar` 单次 ABL 会话双轮连续实机闭环全绿 PASS**（`reproducibility/gallium-m7-r4-multiprocess-fix-observation-20261206.json`，提交 `2514edbb` / `7dac931f` / `d62373fb`）：`SpringBoard` 全程 `0` 次崩溃、0 次 90s smoke 线程拉起，完整命中 `SWEET GLAYOUT END rev=4` 与 16/16 `PASS/GOALS_STABLE`，150s 扫描帧 `12.26%`（`112,949/921,600`）非黑屏完好（PNG `bedadfb3…`）；`backboardd` `M6 RT`（`rg=10, r_px=24/24, blit=2/2, c_ok=2/2`）+ `M7 SYS` + `M5 COMPUTE`（`64/64`）+ `M5-R3 GFX`（`5/5`）+ 9 GLES + `CA MATRIX` + `v739` 全硬件 + `dropped=0` 全零回归；单次干净蓝灯会话 0 次双夹心 `observe_fastboot.py` + 每轮仅 7 次回程 5s `getvar` 两轮一把通过。
  - `M7-r5`：**`--gallium-poster`（默认 `AegirPoster`）零重编单轮实机全绿 PASS 与 `MetalResources.dylib` 并包定因**（`reproducibility/gallium-m7-r5-poster-observation-20261206.json`）：复用冻结 `v739` + `M7-r4` `glram.zblob`（`cmdline_bytes=607/607`），单次 ABL 会话连续第 3 轮 0 次双夹心 `observe_fastboot.py` + 7 次回程 5s `getvar` 一把通过（`token=d2eb9f9ad62f1006`）；实证 `AegirPoster[307]` 成功注入 `/dev/sglram/m` + `SWEET_METAL_BACKEND=gallium` 且 `0` 崩溃，16/16 `PASS/GOALS_STABLE`、`GLAYOUT rev=4`、150s 桌面扫描帧 `13.02%` 非零（PNG `522ab6ce…`）、`M6 RT`（`24/24, blit=2/2`）+ `M7 SYS p=backboardd` + `M5`/`M5-R3` + 9 GLES + `CA MATRIX` + `v739` 全硬件 + `dropped=0` 全零回归；同时实锤零重编 `M7-r4` `glram.zblob` 未包含 `MetalResources.dylib`（`SweetMTLDevice` + `MTLAddDevice` + `sweet_metal_sys_maybe_log()`），故 `AegirPoster` 产生 0 行 `M7 SYS`（下一步 `M7-r6/M8-r1` 在 Mac 侧并包 `MetalResources.dylib` 即可捕获非零 `p=AegirPoster` Metal 流量）。
  - `M8-r1`：**真机 `FD540` Native Stencil + Combined Depth-Stencil (`Depth32Float_Stencil8`/`Depth24Unorm_Stencil8`) + Blit `Buffer↔Texture` 零 GLES 直通双轮实机闭环全绿 PASS**（`reproducibility/gallium-m8-r1-stencil-blit-actual-observation-20261206.json`，提交 `40779799` / `e70268e8`）：`SWEET METAL M6 RT mode=gallium cg=2 ce=1 cfb=1 rg=12 re=2 rfb=2 rdfb=0 c_ok=2/2 r_px=26/26 blit=4/4 fsn=1 fb=air:2,blend:0,depth:0,msaa:1,cull:0`；`SWEET METAL M7 SYS mode=gallium p=backboardd sc_g=0 sc_fb=0 sr_g=0 sr_fb=0 fb=air:0,vdesc:0,fmt:0,mrt:0,msaa:0,sten:0,inst:0,other:0`；`M5 COMPUTE`（`64/64`）+ `M5-R3 GFX`（`5/5`）+ 9 GLES + `CA MATRIX` + `GLAYOUT rev=4` + `v739` 全硬件 + 150s 扫描帧（PNG `5a93dce7…`）+ `dropped=0` + 双轮 `PASS/GOALS_STABLE` + 每轮 7 次回程 5s `getvar` 0 `test4` 报错一把通过。
  - `M8-r2`：**真机 `FD540` Native MSAA 4x/2x Resolve (`msaa:0` 全非 AIR 回退清零) + `MetalResources.dylib` 共存入包双轮实机闭环全绿 PASS**（`reproducibility/gallium-m8-r2-msaa-aegir-actual-observation-20261206.json`，提交 `d8d0ae54` / `a8fb679f` / `2080bf16` / `405fa3c3`）：`SWEET METAL M6 RT mode=gallium cg=2 ce=1 cfb=1 rg=13 re=1 rfb=1 rdfb=0 c_ok=2/2 r_px=27/27 blit=4/4 fsn=1 fb=air:2,blend:0,depth:0,msaa:0,cull:0`；`MetalResources.dylib`（`850,736 B`，`78fca1c3…`）与 Option 1 `AegirPoster` 零字节 cmdline 钩子共存入包（`4,676,895 B`，`cmdline_bytes=607/607`）；`M5 COMPUTE`（`64/64`）+ `M5-R3 GFX`（`5/5`）+ 9 GLES + `CA MATRIX` + `GLAYOUT rev=4` + `v739` 全硬件 + 150s 扫描帧（PNG `d9a391a2…`）+ `dropped=0` + 双轮 `PASS/GOALS_STABLE` + 每轮 7 次回程 5s `getvar` 0 `test4` 报错一把通过（本轮 150s 窗口内 `PosterBoard` 枚举了 8 个其他插件，尚未轮到 `exec AegirPoster`，0 崩溃）。
  - `M9-r1`：**真机 `FD540` 零 `libLLVM` 原生 MTLB/FAT32 AIR->NIR->Gallium 全栈 ZERO FALLBACK 达成**（`reproducibility/gallium-m9-r1-zero-fallback-actual-observation-20261206.json`，提交 `3d295b48` / `4bef1359`）：`SWEET METAL M6 RT mode=gallium cg=3 ce=0 cfb=0 rg=14 re=0 rfb=0 rdfb=0 c_ok=3/3 r_px=28/28 blit=4/4 fsn=1 fb=air:0,blend:0,depth:0,msaa:0,cull:0`；`M7 SYS` + `M5 COMPUTE`（`64/64`）+ `M5-R3 GFX`（`5/5`）+ 9 GLES + `CA MATRIX` + `GLAYOUT rev=4` + `v739` 全硬件 + 150s 全彩壁纸扫描帧（`21,179` blocks，PNG `05e560be…` `105,565 B`，`verified=true`）+ `dropped=0` + 单次 ABL 会话累计 9 轮（每轮 7 次回程 5s `getvar`）0 `test4` 挂死。
  - `M9-r2`：**真机 `FD540` Native Mipmaps + `generateMipmapsForTexture:` + Sampler LOD/mipFilter + Compute Non-Uniform `dispatchThreads` 全栈 ZERO FALLBACK 双轮 `PASS / GOALS_STABLE`**（`reproducibility/gallium-m9-r2-mipmaps-dispatch-actual-observation-20261206.json`，提交 `5c527090` / `262c605b`）：`SWEET METAL M6 RT mode=gallium cg=4 ce=0 cfb=0 rg=15 re=0 rfb=0 rdfb=0 c_ok=4/4 r_px=29/29 blit=5/5 fsn=1 fb=air:0,blend:0,depth:0,msaa:0,cull:0`；`--observe-seconds 270` 留足全彩壁纸 87.858s 串口回传后的 30s 稳定窗口，双轮 `PASS / GOALS_STABLE`；`M7 SYS` + `M5 COMPUTE`（`64/64`）+ `M5-R3 GFX`（`5/5`）+ 9 GLES + `CA MATRIX` + `GLAYOUT rev=4` + `v739` 全硬件 + 150s 全彩壁纸扫描帧（`21,176` blocks，PNG `7bb0c4c1…` `106,506 B`，`verified=true`）+ `dropped=0` + 单次 ABL 会话累计 11 轮（每轮 7 次回程 5s `getvar`）0 `test4` 挂死。
  - `M10-r1`：**真机 `FD540` Native `MTLTextureType2DArray` + `MTLTextureTypeCube` + Compute Threadgroup Shared Memory 全栈 ZERO FALLBACK 双轮 `PASS / GOALS_STABLE`**（`reproducibility/gallium-m10-r1-array-cube-tgmem-actual-observation-20261206.json`，提交 `8a845205` / `a4ca2479`）：`SWEET METAL M6 RT mode=gallium cg=5 ce=0 cfb=0 rg=17 re=0 rfb=0 rdfb=0 c_ok=5/5 r_px=33/33 blit=7/7 fsn=1 fb=air:0,blend:0,depth:0,msaa:0,cull:0`；`M7 SYS` + `M5 COMPUTE`（`64/64`）+ `M5-R3 GFX`（`5/5`）+ 9 GLES + `CA MATRIX` + `GLAYOUT rev=4` + `v739` 全硬件 + 150s 全彩壁纸扫描帧（`21,180` blocks，PNG `04cde6ea…` `106,449 B`，`verified=true`）+ `dropped=0` + 单次 ABL 会话累计 13 轮（每轮 7 次回程 5s `getvar`）0 `test4` 挂死。
  - `M10-r2`：**真机 `FD540` Native HDR/Float RT (`R16F`/`RG16F`/`RGBA16F`/`R32F`/`RGBA32F`) + Indirect Draw & Indirect Compute Dispatch（`a5xx/ir3 baseInstance=0` 契约）全栈 ZERO FALLBACK 双轮 `PASS / GOALS_STABLE`**（`reproducibility/gallium-m10-r2-float-indirect-actual-observation-20261206.json`，提交 `865b29b6` / `f23d4b38` / `9ce89716`）：`SWEET METAL M6 RT mode=gallium cg=6 ce=0 cfb=0 rg=19 re=0 rfb=0 rdfb=0 c_ok=6/6 r_px=37/37 blit=8/8 fsn=1 fb=air:0,blend:0,depth:0,msaa:0,cull:0`；`M7 SYS` + `M5 64/64` + `M5-R3 5/5` + 9 GLES + `CA MATRIX` + `GLAYOUT rev=4` + `v739` 全硬件 + 150s 全彩壁纸扫描帧（PNG `cb97094f…` `102,478 B`）+ `dropped=0` + 单次 ABL 会话累计 17 轮 0 `test4` 挂死。
  - `M11-r1`：**真机 `FD540` Native 3D Volume Texture (`MTLTextureType3D`) + 阴影深度偏移/裁剪模式（`a5xx PIPE_CAP_DEPTH_CLIP_DISABLE=0` 契约）+ GPU 内存屏障/Fence 同步（Zero CPU Stall）全栈 ZERO FALLBACK 双轮 `PASS / GOALS_STABLE`**（`reproducibility/gallium-m11-r1-tex3d-depthbias-sync-actual-observation-20261206.json`，提交 `b4ab259f` / `eefdd0bf` / `492982d2` / `b45fcb89`）：`SWEET METAL M6 RT mode=gallium cg=7 ce=0 cfb=0 rg=22 re=0 rfb=0 rdfb=0 c_ok=7/7 r_px=42/42 blit=11/11 fsn=1 fb=air:0,blend:0,depth:0,msaa:0,cull:0`；`M7 SYS` + `M5 64/64` + `M5-R3 5/5` + 9 GLES + `CA MATRIX` + `GLAYOUT rev=4` + `v739` 全硬件 + 150s 扫描帧（PNG `5fab46aa…` `30,917 B`，`verified=true`）+ `dropped=0` + 单次 ABL 会话累计 21 轮（每轮 7 次回程 5s `getvar`）0 `test4` 挂死。
  - `M11-r2`：**真机 `FD540` Native Shader/Pipeline LRU 缓存 + 原生 Occlusion Queries（`Boolean`/`Counting` + 负面契约）全栈 ZERO FALLBACK 双轮 `PASS / GOALS_STABLE`**（`reproducibility/gallium-m11-r2-cache-occlusion-actual-observation-20261206.json`，提交 `cffe18f5` / `2c40d84a`）：`SWEET METAL M6 RT mode=gallium cg=8 ce=0 cfb=0 rg=24 re=0 rfb=0 rdfb=0 c_ok=8/8 r_px=44/44 blit=11/11 fsn=1 fb=air:0,blend:0,depth:0,msaa:0,cull:0`；`M7 SYS` + `M5 64/64` + `M5-R3 5/5` + 9 GLES + `CA MATRIX` + `GLAYOUT rev=4` + `v739` 全硬件 + 150s 全彩壁纸扫描帧（`21,184` blocks，PNG `4766666e…` `102,576 B`，`verified=true`）+ `dropped=0` + 单次 ABL 会话累计 23 轮（每轮 7 次回程 5s `getvar`）0 `test4` 挂死。
  - `M12-r1`：**真机 `FD540` Native `RGB10A2Unorm` / 整数格式 (`R32Uint`/`RG32Uint`/`RGBA8Uint`) + PerInstance `stepRate > 1` + Multi-Viewport/Scissor 数组全栈 ZERO FALLBACK 双轮 `PASS / GOALS_STABLE`**（`reproducibility/gallium-m12-r1-intfmt-vp-steprate-actual-observation-20261206.json`，提交 `2b595861` / `c32e1071` / `90bf93b1`）：`SWEET METAL M6 RT mode=gallium cg=8 ce=0 cfb=0 rg=27 re=0 rfb=0 rdfb=0 c_ok=8/8 r_px=48/48 blit=14/14 fsn=1 fb=air:0,blend:0,depth:0,msaa:0,cull:0`；`M7 SYS` + `M5 64/64` + `M5-R3 5/5` + 9 GLES + `CA MATRIX` + `GLAYOUT rev=4` + `v739` 全硬件 + 150s 全彩壁纸扫描帧（`21,187` blocks，PNG `0ca09f97…`，`verified=true`）+ `dropped=0` + 单次 ABL 会话累计 25 轮（每轮 7 次回程 5s `getvar`）0 `test4` 挂死。
  - `M12-r2b`：**真机 `FD540` Native ASTC/ETC2/EAC 硬件压缩纹理 + 高级采样器模式（`ClampToBorderColor` 适配 `a5xx` `border_color_format=PIPE_FORMAT_R8G8B8A8_UNORM` + `MirrorRepeat` + `maxAnisotropy=8`）全栈 ZERO FALLBACK 双轮 `PASS / GOALS_STABLE`**（`reproducibility/gallium-m12-r2-astc-sampler-actual-observation-20261206.json`，提交 `39831943` / `777daad4` / `e169c9ff` / `7e24d8c0`）：`SWEET METAL M6 RT mode=gallium cg=8 ce=0 cfb=0 rg=29 re=0 rfb=0 rdfb=0 c_ok=8/8 r_px=51/51 blit=16/16 fsn=1 fb=air:0,blend:0,depth:0,msaa:0,cull:0`；`M7 SYS` + `M5 64/64` + `M5-R3 5/5` + 9 GLES + `CA MATRIX` + `GLAYOUT rev=4` + `v739` 全硬件 + 150s 全彩壁纸扫描帧（`21,184` blocks，PNG `102,604 B` `4c827610…`，`verified=true`）+ `dropped=0` + 单次 ABL 会话累计 29 轮（每轮 7 次回程 5s `getvar`）0 `test4` 挂死。
  - `M13`：**真机 `FD540` Compute SSBO 原生原子操作 + Compute `image_store` + Render-to-MipLevel/ArraySlice/4x MSAA Resolve + Blit Buffer/Texture 复制与 `fillBuffer` + 16-bit/Snorm 纹理格式全栈 ZERO FALLBACK 双轮 `PASS / GOALS_STABLE`**（`reproducibility/gallium-m13-atomics-imgstore-texblit-actual-observation-20261206.json`，提交 `0340168e` / `4f6a8498`）：`SWEET METAL M6 RT mode=gallium cg=10 ce=0 cfb=0 rg=37 re=0 rfb=0 rdfb=0 c_ok=10/10 r_px=60/60 blit=21/21 fsn=1 fb=air:0,blend:0,depth:0,msaa:0,cull:0`；`M7 SYS` + `M5 64/64` + `M5-R3 5/5` + 9 GLES + `CA MATRIX` + `GLAYOUT rev=4` + `v739` 全硬件 + 150s 全彩壁纸扫描帧（`17,041` blocks，PNG `318,863 B` `f784984d…`，`verified=true`）+ `dropped=0` + 单次 ABL 会话累计 31 轮（每轮 7 次回程 5s `getvar`）0 `test4` 挂死。
  - `M14`：**真机 `FD540` Compute `read_texture_2d`+`get_width`/`get_height` + Vertex Texture Fetch (VTF) + 完整 `MTLPrimitiveType`+`[[point_size]]` + Fragment `dfdx`/`dfdy`/`fwidth`/`discard`/`front_facing` + Indexed Primitive Restart/`baseVertex` + Texture Swizzle & sRGB Views 全栈 ZERO FALLBACK 双轮 `PASS / GOALS_STABLE`**（`reproducibility/gallium-m14-vtf-deriv-texview-actual-observation-20261206.json`，提交 `a507b0d0` / `4f158e74` / `dce55c67`）：`SWEET METAL M6 RT mode=gallium cg=11 ce=0 cfb=0 rg=45 re=0 rfb=0 rdfb=0 c_ok=11/11 r_px=73/73 blit=21/21 fsn=1 fb=air:0,blend:0,depth:0,msaa:0,cull:0`；`M7 SYS` + `M5 64/64` + `M5-R3 5/5` + 9 GLES + `CA MATRIX` + `GLAYOUT rev=4` + `v739` 全硬件 + 150s 全彩壁纸扫描帧（`21,182` blocks，PNG `104,571 B` `fa1c1fe1…`，`verified=true`）+ `dropped=0` + 单次 ABL 会话累计 34 轮（每轮 7 次回程 5s `getvar`）0 `test4` 挂死。
  - `M15-r1`：**真机 `FD540` Runtime `MTLFunctionConstantValues` Compute/Render + LRU 缓存隔离 + 32/32 `nir_validate` + 高槽位 `[[texture(10)]]` `image_store` 紧凑重映射 + 系统切换 A2/A3 (`/dev/sglram/gallium.cfg` 保守放量 `AegirPoster`/`PosterBoard` + `SweetMTLDevice` `FD540` 能力 + Gallium `renderClear`/`mipmaps`) + `ui_selftest.py` v5 全栈 ZERO FALLBACK 双轮 `PASS / GOALS_STABLE`**（`reproducibility/gallium-m15-r1-fc-imgslot-syscfg-actual-observation-20261206.json`，提交 `c2c5c233` / `a0a22559` / `c442374c`）：`SWEET METAL M6 RT mode=gallium cg=14 ce=0 cfb=0 rg=47 re=0 rfb=0 rdfb=0 c_ok=14/14 r_px=75/75 blit=21/21 fsn=1 fb=air:0,blend:0,depth:0,msaa:0,cull:0`；`M7 SYS` + `M5 64/64` + `M5-R3 5/5` + 9 GLES + `CA MATRIX` + `GLAYOUT rev=4` + `v739` 全硬件 + 150s 全彩壁纸扫描帧（`17,040` blocks，PNG `fba91dda…`，`verified=true`）+ `dropped=0` + 单次 ABL 会话累计 36 轮（每轮 7 次回程 5s `getvar`）0 `test4` 挂死。
- **已合入实证通过补丁**：
  - `build/gallium-m15-r1-prep-20261206/m15-r1-fc-nirval-imgslot.patch`（`29,862 B`，SHA256 `6b1bc1e7…`）、`build/gallium-sys-switchover-prep-20261206/sys-switchover-gallium-cfg.patch`（`42,837 B`，SHA256 `9ab14842…`）、`build/ui-selftest-v5-prep-20261206/ui-selftest-v5.patch`（`42,731 B`，SHA256 `86d0da0b…`）（已在 `M15-r1` 真机实证全栈 ZERO FALLBACK 双轮 `PASS / GOALS_STABLE` 通过）
  - `build/gallium-m14-r2-prep-20261206/m14-r2-deriv-discard-texview.patch`（`27,496 B`，SHA256 `82640f18…`，已在 `M14` 真机实证全栈 ZERO FALLBACK 双轮 `PASS / GOALS_STABLE` 通过）
  - `build/gallium-m14-r1-prep-20261206/m14-r1-imgload-vtf-primtopo.patch`（`64,570 B`，SHA256 `91b773b9…`，已在 `M14` 真机实证全栈 ZERO FALLBACK 双轮 `PASS / GOALS_STABLE` 通过）
  - `build/gallium-m13-r2-prep-20261206/m13-r2-imgstore-texblit-normfmt.patch`（`49,607 B`，SHA256 `f6a345c9…`，已在 `M13` 真机实证全栈 ZERO FALLBACK 双轮 `PASS / GOALS_STABLE` 通过）
  - `build/gallium-m13-r1-prep-20261206/m13-r1-atomics-rtmip-blit.patch`（`36,876 B`，SHA256 `a76e7a70…`，已在 `M13` 真机实证全栈 ZERO FALLBACK 双轮 `PASS / GOALS_STABLE` 通过）
  - `build/gallium-m12-r2-prep-20261206/m12-r2-astc-sampler.patch`（`39,356 B`，SHA256 `5434c4ab…`，已在 `M12-r2b` 真机实证全栈 ZERO FALLBACK 双轮 `PASS / GOALS_STABLE` 通过）
  - `build/gallium-m12-r1-prep-20261206/m12-r1-intfmt-vp-steprate.patch`（`36,998 B`，SHA256 `c94bf782…`，已在 `M12-r1` 真机实证全栈 ZERO FALLBACK 双轮 `PASS / GOALS_STABLE` 通过）
  - `build/gallium-m11-r2-prep-20261206/m11-r2-cache-occlusion.patch`（`58,728 B`，SHA256 `1912f2eb…`，已在 `M11-r2` 真机实证全栈 ZERO FALLBACK 双轮 `PASS / GOALS_STABLE` 通过）
  - `build/gallium-m11-r1-prep-20261206/m11-r1-tex3d-depthbias-sync.patch`（`62,107 B`，SHA256 `0943851e…`，已在 `M11-r1` 真机实证全栈 ZERO FALLBACK 双轮 `PASS / GOALS_STABLE` 通过）
  - `build/gallium-m10-r2-prep-20261206/m10-r2-float-indirect.patch`（`51,919 B`，SHA256 `09f712bc…`，已在 `M10-r2` 真机实证全栈 ZERO FALLBACK 双轮 `PASS / GOALS_STABLE` 通过）
  - `build/gallium-m10-r1-prep-20261206/m10-r1-array-cube-tgmem.patch`（`45,763 B`，SHA256 `16e21118…`，已在 `M10-r1` 真机实证全栈 ZERO FALLBACK 双轮 `PASS / GOALS_STABLE` 通过）
  - `build/gallium-m9-r2-prep-20261206/m9-r2-mipmaps-dispatch.patch`（`15,402 B`，SHA256 `d12f2ce1…`，已在 `M9-r2` 真机实证全栈 ZERO FALLBACK 双轮 `PASS / GOALS_STABLE` 通过）
  - `build/gallium-m9-r1-prep-20261206/m9-r1-air-nir.patch`（`50,281 B`，SHA256 `e0b5f579…`，已在 `M9-r1` 真机实证全栈 ZERO FALLBACK 通过）
  - `build/gallium-m8-r2-prep-20261206/m8-r2-msaa.patch`（`22,797 B`，SHA256 `1d915d1b…`，已在 `M8-r2` 真机实证通过）
  - `build/gallium-m8-r1-prep-20261206/m8-r1.patch`（`57,725 B`，SHA256 `4b144992…`，已在 `M8-r1` 真机实证通过）
  - `build/gallium-m7-r2-prep-20261205/0001-gallium-m7-r2-instanced-blit-systel.patch`（`54,854 B`，`a4e3e43c…`）与 `0002-metal-gallium-m7-r2-instanced-blit.patch`（`17,620 B`，`b17fcb7e…`，已在 `M7-r2` 真机实证通过）
  - `build/gallium-m7-r1-prep-20261205/0001-gallium-m7-r1-bgra-vdesc-mrt-systel.patch`（`73,028 B`，SHA256 `8dcf7756…`，已在 `M7-r1` 真机实证通过）
  - `build/gallium-m6-r3-prep-20261205/0001-gallium-m6-r3-tex-indexed-bytes.patch`（`59,079 B`，SHA256 `e1470377…`，已在 `M6-r3` 真机实证通过）
  - `build/gallium-m6-metal-api-prep-20261205/0001-gallium-m6-metal-api-vertical-slice.patch`（`25,294 B`，SHA256 `d7ea2747…`，已在 `M6-r1` 真机实证通过）
  - `build/gallium-m6-a540-vs-ubo-prep-20261205/0001-gallium-m6-a540-vs-ro-ssbo-to-ubo.patch`（`18,573 B`，SHA256 `5ee29652…`，已在 `M5-r3c` / `M6-r1` 真机实证通过）
