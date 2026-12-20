# 当前状态 — Xperia XZ1 Compact (`lilac` / `BH905ND69G`)

> **实时状态与硬件锁（SSOT）**: 本文件仅维护已认证里程碑摘要与归档入口。实时硬件锁、近轮诊断结论与下一步操作统一以本地 `_relay/` 3+1 协调层为准：
> - 实时状态与近轮诊断：`_relay/ACTIVE-RELAY.md`
> - 硬件独占锁：`_relay/LOCK.json`
> - 开放待办与 DTS 依据：`_relay/PLAN.md`
> - 静态红线与零记忆模板：`_relay/SUBAGENT.md`（根目录入口：`SUBAGENT.md`）
> - **Wave 1–28 全量原始历史日志归档（原字节保留）**: [docs/archive/20261213/STATUS-waves-1-to-28-archive.md](archive/20261213/STATUS-waves-1-to-28-archive.md)（`378,636 B`，SHA-256 `53d81dcaedb70f71a47d72aad6704162ba4be1416b745e19cbf7e81d94ed4489`）

## 1. 当前已认证基线（2026-12-18）

| 项目 | 已认证状态 / 精确标识 |
| --- | --- |
| **目标硬件** | Sony Xperia XZ1 Compact (`lilac`, `-s BH905ND69G`, `COM17`) |
| **三端同步基线** | Windows `D:\Desktop\Git\ios-xperia-xz1c` == `origin/main` == Mac `ciscohe@CiscoMac.local:/Users/ciscohe/Desktop/ios-xperia-xz1c`（Wave 47 基线 `91ec338ee684409cb55847a52c6025bf316b3b2b`；Mac `~/xnu-autobuild.pause` `107 B` 保持存在） |
| **实机连续认证连胜** | **178/178** 轮零 `test4` 挂死、4-phase PON `0x06` `FASTBOOT_HEALTHY`、`dropped=0`（USB 稳健加固飞行路径 + `ResetSonyUsbPort` 零拔插自愈全闭环） |
| **已点亮外设数** | **56/56** 里程碑实机认证（`SWEET PERIPH V740:` 30 标志 + `SWEET PERIPH V740B:` 19 标志 + `SWEET PERIPH V740C: pm8998gpio9=1 pm8998gpio13=1 pm8998gpio14=1 pm8998gpio15=1 pm8998gpio17=1 pm8998gpio18=1 pm8998gpio19=1`） |
| **已认证用户态 Ramdisk** | `ram-r21-stage7/glram.zblob`（`4,847,916 B`，SHA-256 `3cc66cba2563baecef47f2398d1bcc2c24cd9a4ea8107672d6c4c28e71fed57d`，Phase C-3 `sweet_drm_bo_size` 导入 BO GMEM 边界修复：`gmem=3689`/`sysmem=1175`/`bo=2`，GMEM 命中率 `12.6% -> 75.8%`；保留 `FD_MESA_DEBUG=sysmem,nofp16` + `IR3_SHADER_DEBUG=nofp16` + Phase C-1 `eagl.c`） |
| **无停顿生产 Shim** | `build/shim-prod-no-stall-20261213/Image.gz-dtb`（`499,105 B`，SHA-256 `8605fe164bd368d6978323ce3994498d9ea0f9eda5a67792d24748e90cb590ae`，`ABS64=0`，移除 52s/12s stall，恢复零拔插背靠背无人值守飞行） |
| **冻结底层约束** | `SweetGPU.cpp` SHA-256 `aa2c36792a2298b060aa858eabdc039522fcdde3cfdbafd453c5fc6c0683c157`、`1,107` 冻结 `.o`、`xnu/lilac-current.patch`、`gpu/sweetgl/sweetgl.c` (`sysmem,nofp16` + `IR3_SHADER_DEBUG=nofp16`) 零改动；Phase C-1 授权更新 `gpu/sweetgl/eagl.c` (`08f904a0...`)；`tools/validate_current.py` `rc=0` |
| **当前状态（2026-12-20）** | **Wave 52 `v793` (`56/56` `pm8998gpio19=1` + `ram-r21-stage7`) 零拔插三连飞 3/3 PASS（178/178 连胜，56/56 外设）**！`r1` (`70c3cb86a74dc057`, `ramcpu`) + `r2` (`c807f58a9776355c`, `gmem=3506`/`bo=2`, `home_sim=99.31%`) + `r3` (`dda505ac01a3bbda`, `gmem=2818`/`bo=2`, `wake_sim=99.85%`) 全零故障；证据归档 `reproducibility/wave52-v793-live-suite-20261220.json` |

## 2. 已认证 Wave 里程碑汇总（Wave 1 – Wave 45）

| Wave | 日期 | 内核 | 累计连胜 | 外设 / 能力里程碑 | 认证状态 |
| --- | --- | --- | --- | --- | --- |
| **Wave 1** | 2026-12-08 | `v740`–`v742` | 6/6 | 首套 `v740` 外设框架 + TSENS 20/20 温区 + UX-Turbo (`30Hz`/`10s`) | 实机认证 PASS |
| **Wave 2** | 2026-12-09 | `v743` (`r2`/`r3`) | 11/11 | `display-sleep-wake` WLED 唤醒同步闭环 + `ram-r14-stage5` | 实机认证 PASS |
| **Wave 3** | 2026-12-09 | `v744` | 16/16 | PM8998 PON + PMI8998 SMB2/FG3 只读 SPMI Observer + `ram-r15-stage6` | 实机认证 PASS |
| **Wave 4** | 2026-12-09 | `v745-r2` | 20/20 | PM8998 RTC Observer (`PERPH_TYPE` 修复) + `stage6-multi-app-smoke` | 实机认证 PASS |
| **Wave 5** | 2026-12-09 | `v746` | 23/23 | PMI8998 IBB/LAB + PM8998 S10/S13 + PM8005 S1 只读 VREG Observer | 实机认证 PASS |
| **Wave 6** | 2026-12-09 | `v747` | 26/26 | PM8998 GPIO 5/6/20/21 + PMI8998 GPIO 1/5 PMICGPIO Observer + `ram-r17-stage7` | 实机认证 PASS |
| **Wave 7–8** | 2026-12-09 | `v748`–`v749` | 32/32 | PM8998 VADC/ADC-TM + PMI8998 RRADC + Clock/PMIC 扩展只读观测 | 实机认证 PASS |
| **Wave 9** | 2026-12-10 | `v750` | 35/35 | PM8998 Coincell 只读 SPMI Observer + `stage7-apps-round2` | 实机认证 PASS |
| **Wave 10** | 2026-12-10 | `v751` | 38/38 | PM8998 + PMI8998 + PM8005 REVID 三芯只读 Observer | 实机认证 PASS |
| **Wave 11** | 2026-12-10 | `v752` | 41/41 | PMI8998 BCL + LMH 只读 SPMI Observer | 实机认证 PASS |
| **Wave 12** | 2026-12-10 | `v753` | 44/44 | PMI8998 SMB2 USBIN / Type-C 只读 SPMI Observer | 实机认证 PASS |
| **Wave 13–19** | 2026-12-10 | `v754`–`v760` | 67/67 | 连续 7 波只读 SPMI 外设扩展（含 Haptics/Vibrator、Flash/RGB、Type-C PDPHY 等，详见归档原文） | 实机认证 PASS |
| **Wave 20** | 2026-12-10 | `v761` | 70/70 | PMI8998 WLED4 LCD 背光 Boost + 电流源 (`PPID 0x3D8`/`0x3D9`) | 实机认证 PASS |
| **Wave 21** | 2026-12-10 | `v762` | 73/73 | PMI8998 LPG/PWM 通知 LED 通道 3/4/5 (`PPID 0x3B3`–`0x3B5`, 25/25) | 实机认证 PASS |
| **Wave 22** | 2026-12-10 | `v763` | 76/76 | PMI8998 Qnovo 脉冲充电引擎 (`PPID 0x215`, 26/26) | 实机认证 PASS |
| **Wave 23** | 2026-12-11 | `v764` | 79/79 | PMI8998 MISC (`PPID 0x209`, 27/27) + 异步首读 + 2-strike CDC 熔断器 | 实机认证 PASS |
| **Wave 24** | 2026-12-11 | `v765` | 82/82 | PMI8998 Secondary PON (`PPID 0x208`, 28/28) | 实机认证 PASS |
| **Wave 25** | 2026-12-12 | `v766` | 88/88 | PMI8998 SMB2 Charger MISC (`PPID 0x216`, 29/29) | 实机认证 PASS |
| **Wave 26** | 2026-12-12 | `v767` | 91/91 | PMI8998 SMB2 OTG (`PPID 0x211`, `V740` **30/30** 里程碑) | 实机认证 PASS |
| **Wave 27** | 2026-12-12 | `v768` | 94/94 | PM8005 GPIO (`PPID 0x4C0`/`0x4C1`, **31/31**) | 实机认证 PASS |
| **Wave 28** | 2026-12-12 | `v769` | 97/97 | PM8998 ADC_TM HC (`PPID 0x034`, **32/32**) + 255 B `IOLog` 双行拆分修复 | 实机认证 PASS |
| **Wave 29** | 2026-12-13 | `v770` | **100/100** | PMI8998 LPG LUT (`lpglut=1`, **33/33**) + 无停顿生产 Shim (`8605fe16...`) 背靠背零拔插闭环 (`r2e` + `r3d`, `verify_v740_live_suite --v770 3/3 PASS`) | **实机认证 PASS** |
| **Wave 30** | 2026-12-14 | `v771` | **103/103** | PMI8998 FG Gen3 MEMIF (`PPID 0x244`, **34/34** `fgmemif=1`, `writes=0`) + 无停顿生产 Shim (`8605fe16...`) 背靠背零拔插三连飞 (`r1b`+`r2b`+`r3b`, `verify_v740_live_suite --v771 3/3 PASS`) | **实机认证 PASS** |
| **Wave 31** | 2026-12-14 | `v772` | **106/106** | PMI8998 FG Gen3 Batt SoC (`PPID 0x240`, **35/35** `fgbattsoc=1`, `writes=0`) + 无停顿生产 Shim (`8605fe16...`) 实机三飞全绿 (`r1b`+`r2c`+`r3b`, `verify_v740_live_suite --v772 3/3 PASS`) | **实机认证 PASS** |
| **Wave 32b** | 2026-12-14 | `v773b` | **109/109** | PMI8998 FG Gen3 Batt Info (`PPID 0x241`, **36/36** `fgbattinfo=1`, `writes=0`, LE `VBATT`/`IBATT` + `NO_VALID` 修复) + 无停顿生产 Shim (`8605fe16...`) 背靠背零拔插三连飞 (`r1b`+`r2b`+`r3b`, `verify_v740_live_suite --v773 3/3 PASS`) | **实机认证 PASS** |
| **Wave 33** | 2026-12-14 | `v774` | **112/112** | PM8005 S1 FTS426 Regulator (`regulator@1400`, `PPID 0x514`, **37/37** `pm8005s1=1`, `writes=0`, `id=1c/0a rev=0.1`, `vset=752mV->900mV`) + 无停顿生产 Shim (`8605fe16...`) 背靠背零拔插三连飞 (`r1`+`r2`+`r3`, `verify_v740_live_suite --v774 3/3 PASS`) | **实机认证 PASS** |
| **Wave 34b** | 2026-12-15 | `v775b` | **115/115** | PM8005 Temp Alarm (`qcom,temp-alarm@2400`, `SID 4`, `PPID 0x424`, **38/38** `pm8005ta=1`, `writes=0`, `id=09/09 rev=0.1`, `thr=115C`) + USB 稳健加固飞行路径实机三飞全绿 (`r1b`+`r2c`+`r3d`, `verify_v740_live_suite --v775 3/3 PASS`) | **实机认证 PASS** |
| **Wave 35** | 2026-12-16 | `v776` | **118/118** | PMI8998 Temp Alarm (`qcom,temp-alarm@2400`, `SID 2`, `PPID 0x224`, **39/39** `pmi8998ta=1`, `writes=0`, `id=09/09 rev=0.1`, `thr=115C`) + `ResetSonyUsbPort` 零拔插自愈 + `SMB2 st2=0xc0` (`err=sft_exp`) 非致命告警校验修复，实机三飞全绿 (`r1`+`r2`+`r3b`, `verify_v740_live_suite --v776 3/3 PASS`) | **实机认证 PASS** |
| **Wave 36b** | 2026-12-16 | `v777b` | **121/121** | PM8998 Temp Alarm (`qcom,temp-alarm@2400`, `SID 0`, `PPID 0x024`, **40/40** `pm8998ta=1`, `writes=0`, `id=09/09 rev=0.1`, `thr=115C`) + `ResetSonyUsbPort` 零拔插自愈后零拔插三连飞全绿 (`r1`+`r2`+`r3`, `verify_v740_live_suite --v777 3/3 PASS`) | **实机认证 PASS** |
| **Wave 37** | 2026-12-16 | `v778` | **124/124** | PM8998 S10 Regulator (`regulator@2f00`, `SID 1`, `PPID 0x12F`, **41/41** `pm8998s10=1`, `writes=0`, `id=1c/0a rev=0.1`, `sts=84`, `en=1`, `vok=1`, `mode=06`, `vset=828mV`) + `ResetSonyUsbPort` 零拔插自愈后零拔插三连飞全绿 (`r1b`+`r2`+`r3`, `verify_v740_live_suite --v778 3/3 PASS`) | **实机认证 PASS** |
| **Wave 38** | 2026-12-16 | `v779` | **127/127** | PM8998 S13 Regulator (`regulator@3800`, `SID 1`, `PPID 0x138`, **42/42** `pm8998s13=1`, `writes=0`, `id=1c/0a rev=0.1`, `sts=84`, `en=1`, `vok=1`, `mode=06`, `vset=896mV`) + 零拔插三连飞全绿 (`r1`+`r2b`+`r3`, `verify_v740_live_suite --v779 3/3 PASS`) | **实机认证 PASS** |
| **Wave 39** | 2026-12-16 | `v780` | **130/130** | PMI8998 IBB (`qcom,ibb@dc00`, `SID 3`, `PPID 0x3DC`, **43/43** `pmi8998ibb=1`, `writes=0`, `id=20/01 rev=2.1`, `sts=80`, `en=1`, `vok=1`, `sc=0`, `rdy=1`, `vset=5600mV`) + 零拔插一次三连飞全绿 (`r1`+`r2`+`r3`, `verify_v740_live_suite --v780 3/3 PASS`) | **实机认证 PASS** |
| **Wave 40** | 2026-12-16 | `v781` | **133/133** | PMI8998 LAB (`qcom,lab@de00`, `SID 3`, `PPID 0x3DE`, **44/44** `pmi8998lab=1`, `writes=0`, `id=24/01 rev=2.1`, `sts=a0`, `en=0`, `vok=1`, `sc=0`, `rdy=1`, `vset=5600mV`) + 零拔插一次三连飞全绿 (`r1`+`r2`+`r3`, `verify_v740_live_suite --v781 3/3 PASS`) | **实机认证 PASS** |
| **Wave 41** | 2026-12-16 | `v782` | **136/136** | PMI8998 TRI-LED (`qcom,leds@d000`, `SID 3`, `PPID 0x3D0`, **45/45** `pmi8998triled=1`, `writes=0`, `id=19/02 rev=0.0`, `sts=00`, `src=03`, `en=20`, `r=0 g=0 b=1`) + 零拔插一次三连飞全绿 (`r1`+`r2`+`r3`, `verify_v740_live_suite --v782 3/3 PASS`) | **实机认证 PASS** |
| **Lock Screen Fix** | 2026-12-17 | `v782` + `ram-r18-stage7` | **138/138** | Lock Screen 布局修复 (`GeoLockScreenPolicy.h` + `geocompat.mm` 7 ObjC hooks, `ram-r18-stage7` `4ef4a5d6...`) Phase B 零拔插双飞全绿 (`r2` `f26732647dbdb368` + `r3` `a1e20cfc3efa8dde`, `45/45`, `ui_selftest PASS`, `home_sim=99.85%`, `wake_sim=99.85%`) | **实机认证 PASS** |
| **Wave 42** | 2026-12-17 | `v783` | **141/141** | PMI8998 Haptics LRA/ERM (`qcom,haptic@c000`, `SID 3`, `PPID 0x3C0`, **46/46** `pmi8998hap=1`, `writes=0`, `id=15/09 rev=0.2 sts=00 en=00 act=14 vm=00 il=01 h_en=0 lra=1`) + 零拔插一次三连飞全绿 (`r1` `b26a74ce626d8f78` + `r2` `dcc06c973c521032` + `r3` `ec64f27adedb1375`, `verify_v740_live_suite --v783 3/3 PASS`, `dab8b54c...`) | **实机认证 PASS** |
| **Wave 43** | 2026-12-17 | `v784` | **144/144** | PM8998 GPIO 2 (`gpio@c100`, `SID 0`, `PPID 0x0C1`, **47/47** `pm8998gpio2=1`, `writes=0`, `id=10/10 rev=2.1 sts=80 rt=00 mode=00 vin=00 pull=04 en=80`) + 零拔插一次三连飞全绿 (`r1` `64a0826983cb9ad9` + `r2` `a832a6d5c0966f30` + `r3` `64d3c68a295878a1`, `verify_v740_live_suite --v784 3/3 PASS`, `c6dde875...`) | **实机认证 PASS** |
| **Wave 44** | 2026-12-17 | `v785` | **147/147** | PM8998 GPIO 7 (`gpio@c600`, `SID 0`, `PPID 0x0C6`, **48/48** `pm8998gpio7=1`, `writes=0`, `id=10/10 rev=2.1 sts=81 rt=01 mode=00 vin=00 pull=00 en=80`) + 零拔插一次三连飞全绿 (`r1` `4d533a199ea39fed` + `r2` `ad7eda6a543f8cf8` + `r3` `c55e94080bffd9d8`, `verify_v740_live_suite --v785 3/3 PASS`) | **实机认证 PASS** |
| **Wave 45** | 2026-12-17 | `v786` | **150/150** | PM8998 GPIO 8 (`gpio@c700`, `SID 0`, `PPID 0x0C7`, **49/49** `pm8998gpio8=1`, `writes=0`, `id=10/10 rev=2.1 sts=81 rt=01 mode=00 vin=00 pull=00 en=80`) + 零拔插一次三连飞全绿 (`r1` `5924bd2a4cd7ccca` + `r2` `e9c4783f1c3660bd` + `r3` `02f8565a108f833a`, `verify_v740_live_suite --v786 3/3 PASS`, `c0844ff9...`) | **实机认证 PASS** |
| **Wave 46** | 2026-12-18 | `v787b` | **153/153** | PM8998 GPIO 9 (`gpio@c800`, `SID 0`, `PPID 0x0C8`, **50/50** 里程碑 `pm8998gpio9=1`, `writes=0`, `id=10/10 rev=2.1 sts=80 rt=00 mode=00 vin=00 pull=04 en=80`) 零 `__DATA_CONST` 溢页重构 (`__DATA_CONST=0x124000`, `__TEXT_EXEC=0xfffffff00729c000`, `21,422,864 B`, `b53c2de6...`) + 三飞全绿 (`r1` `50bcac5769742601` + `r2` `827c4e62f27e89d8` + `r3c` `b8e8fe0a9176a62b`, `verify_v740_live_suite --v787 PASS`, `v740_periph_verifier --v787 PASS`) | **实机认证 PASS** |
| **Phase C** | 2026-12-19 | `v787b` + `ram-r19-stage7` | **155/155** | Adreno 540 用户态延迟优化 (`gpu/sweetgl/eagl.c` 延迟 `GLsync` 流水线 `sgl_Flush` + 非阻塞 `sgl_TestObjectAPPLE`, `ram-r19-stage7` `4,860,426 B`, `f027cda8...`) 实机双飞全绿 (`F2` `c91cdb1e41487e59` + `F3` `79229559f16f971a`, `50/50`, `HW_FAULT=0`, `dropped=0`, `panic=0`, F2 稳态 `21–28 us` / 峰值 avg `-27.1%`, F3 峰值 avg `-38.2%` / max `-12.6%`) | **实机认证 PASS** |
| **Phase C-2** | 2026-12-19 | `v787b` + `ram-r20-stage7` | **157/157** | 隔离 `libfreedreno.a` 安全每 FBO 32 行对齐 GMEM 缓存 (`ram-r20-stage7`, `4,862,300 B`, `13a4a258...`) 双飞全绿 (`F2b` `d9f0f23ddfbf148f` `gmem=680` peak avg `-33.1%` / max `-12.4%` `home_sim=99.69%` + `F3` `813ecc8a24b193ef` `gmem=206` `wake_sim=99.87%`, `HW_FAULT=0`, `GFSR=0`) | **实机认证 PASS** |
| **Wave 47** | 2026-12-20 | `v788` + `ram-r20-stage7` | **160/160** | PM8998 GPIO 13 (`gpio@cc00`, `SID 0`, `PPID 0x0CC`, **51/51** `pm8998gpio13=1`, `writes=0`, `id=10/10 rev=2.1 sts=80 rt=00 mode=01 vin=00 pull=04 en=80`, `__DATA_CONST=0x124000`, `21,423,456 B`, `e8e96b86...`) 三飞全绿 (`r1` `1d30df1c39e22fb4` + `r2` `962bc7054ffb5976` + `r3b` `330e3272e4ce5321`) | **实机认证 PASS** |
| **P1-4** | 2026-12-20 | `v787b-p14` + `ram-r20-stage7` | **161/161** | Session-Bound USB CDC `fastboot <session>` RPC (`patches/0043-kernel-session-fastboot-rpc.patch`, `token=11650190d538d40e`, `session=1b09ef3c5e23d7d1`) 负向 2/2 拒绝 + 正向 `ACK -> DRAIN -> RESET -> FINAL_DRAIN` -> `PON 0x06` (`panic=0`, `dropped=0`) | **实机认证 PASS** |
| **Phase C-3** | 2026-12-20 | `v788` + `ram-r21-stage7` | **163/163** | `sweet_drm_bo_size` 导入 BO GMEM 修复 (`ram-r21-stage7`, `4,847,916 B`, `3cc66cba...`) 双飞全绿：`f2b` (`0e87f62e256f520b`, `gmem=3689`, `bo=2`, `75.8%`, `home_sim=99.66%`) + `f3` (`960998bba226e9cc`, `gmem=3243`, `bo=2`, `79.2%`, `wake_sim=99.84%`, `PON 0x06 7.14s`), `HW_FAULT=0`, `GFSR=0` | **实机认证 PASS** |
| **Wave 48** | 2026-12-20 | `v789` + `ram-r21-stage7` | **166/166** | PM8998 GPIO 14 (`gpio@cd00`, `SID 0`, `PPID 0x0CD`, **52/52** `pm8998gpio14=1`, `writes=0`, `id=10/10 rev=2.1 sts=80 rt=00 mode=01 vin=00 pull=04 en=80`, `__DATA_CONST=0x124000`, `21,424,048 B`, `e24846df...`, Mac ASan/UBSan `516/516`) 零拔插三连飞全绿 (`r1` `52e32738...` + `r2` `8b103848...` `home_sim=99.4%` + `r3` `1007f7db...` `wake_sim=99.90%`) | **实机认证 PASS** |
| **Wave 49** | 2026-12-20 | `v790` + `ram-r21-stage7` | **169/169** | PM8998 GPIO 15 (`gpio@ce00`, `SID 0`, `PPID 0x0CE`, **53/53** `pm8998gpio15=1`, `writes=0`, `id=10/10 rev=2.1 sts=80 rt=00 mode=00 vin=00 pull=04 en=80`, `__DATA_CONST=0x124000`, `21,441,032 B`, `f30eb679...`, Mac ASan/UBSan `516/516`) 零拔插三连飞全绿 (`r1` `1e12671c...` + `r2` `c2809784...` `gmem=3763`/`bo=2` `home_sim=99.64%` + `r3` `bfc98e8b...` `gmem=2767`/`bo=2` `wake_sim=99.40%`) | **实机认证 PASS** |
| **Wave 50** | 2026-12-20 | `v791` + `ram-r21-stage7` | **172/172** | PM8998 GPIO 17 (`gpio@d000`, `SID 0`, `PPID 0x0D0`, **54/54** `pm8998gpio17=1`, `writes=0`, `id=10/10 rev=2.1 sts=80 rt=00 mode=00 vin=00 pull=04 en=80`, `__DATA_CONST=0x124000`, `21,441,624 B`, `e3ed0e12...`, Mac ASan/UBSan `516/516`) 零拔插三连飞全绿 (`r1b` `48951b15...` `5/5` + `r2` `5d434a23...` `gmem=3774`/`bo=2` `home_sim=99.34%` + `r3` `d5f6f4f3...` `gmem=2753`/`bo=2` `wake_sim=90.49%`) | **实机认证 PASS** |
| **Wave 51** | 2026-12-20 | `v792` + `ram-r21-stage7` | **175/175** | PM8998 GPIO 18 (`gpio@d100`, `SID 0`, `PPID 0x0D1`, **55/55** `pm8998gpio18=1`, `writes=0`, `id=10/10 rev=2.1 sts=81 rt=01 mode=00 vin=00 pull=00 en=80`, `__DATA_CONST=0x124000`, `21,442,216 B`, `583d26a4...`, Mac ASan/UBSan `516/516`) 零拔插三连飞全绿 (`r1` `bd2788dc...` + `r2` `283c654d...` `gmem=3692`/`bo=2` `home_sim=99.90%` + `r3` `caee0c1f...` `gmem=2801`/`bo=2` `wake_sim=99.40%`) | **实机认证 PASS** |
| **Wave 52** | 2026-12-20 | `v793` + `ram-r21-stage7` | **178/178** | PM8998 GPIO 19 (`gpio@d200`, `SID 0`, `PPID 0x0D2`, **56/56** `pm8998gpio19=1`, `writes=0`, `id=10/11 rev=2.1 sts=80 rt=00 mode=00 vin=00 pull=04 en=80`, `__DATA_CONST=0x124000`, `21,442,808 B`, `deebbfea...`, Mac ASan/UBSan `516/516`) 零拔插三连飞全绿 (`r1` `70c3cb86...` + `r2` `c807f58a...` `gmem=3506`/`bo=2` `home_sim=99.31%` + `r3` `dda505ac...` `gmem=2818`/`bo=2` `wake_sim=99.85%`) | **实机认证 PASS** |

## 3. 核心规范与证据指针

- 操作红线与刷机规则：[AGENTS.md](../AGENTS.md)、[docs/OPERATIONS.md](OPERATIONS.md)
- 构建与复现手册：[docs/BUILD.md](BUILD.md)、[docs/LAYOUT.md](LAYOUT.md)
- 文档总索引与历史归档映射：[docs/INDEX.md](INDEX.md)
- 全部可复现 JSON 证据与源码锁：`reproducibility/`（提交前必过 `py -3.12 tools/validate_current.py` `rc=0`）
