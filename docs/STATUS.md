# 当前状态 — 2026-12-05

2026-12-05 实机里程碑（**Top 2 完成：黑壁纸修复抽离为常驻极简零日志 Shim `gpu/compat/WallpaperScreenClassShim.m` → `wallpaper_shim.dylib`（RAM 别名 `/dev/sglram/w`），不挂任何诊断 observer 完成双轮实机 `PASS` + 150s 扫描帧目视验收**）。将已验证的 `+[WKWallpaperBundle shouldLoadWallpaperBundleAtURL:]` 逻辑彻底与 `CollectionsPosterObserve.h` 解耦，移除全部 18 个 ObjC 诊断 hook、2 个 C `__DATA,__interpose` 与高频串口日志，仅在 `CollectionsPoster` 进程内安装最小作用域 swizzle（零额外依赖，仅链 `Foundation`/`libobjc`/`libSystem`/`CoreFoundation`，ARM64 adhoc 签名 87,216 B，`glram.zblob` 相对 `gles-ram-r3` 仅增 +3,930 B；独立 Host ASan/UBSan 单测 14/14 PASS，`validate_current.py` 与全部设备门禁单测全绿）。① 新常驻 RAM（`wallpaper_shim.dylib` `f2052303…`，blob `44fff632…` 3,926,889 B，manifest `1b65c55c…`）自身 CPU 实机准入 `cpu-r1`（token `d1262b6aaae8742b`，image `aaad94ab…`，PID 39840）返回 **PASS / GOALS_STABLE**，`raw_sha256` `8f102f36e6ab1db5730d68ebf23453b1902fc56e044a077c94a2c57ec72e7ce4`（345,896 B），`dropped=0`（`events=4148, tx=log=342375`），37.422 秒四回程完整；② 纯常驻 `gpu-r1a`（不挂 `/dev/sglram/e` 诊断 observer，token `c03e7bb5775fb4f9`，image `77b81d32…`，PID 19708）直接返回 **PASS / GOALS_STABLE**，`actual_stage_verified=true`，`raw_sha256` `2e2dc1e284ee9ff6800808b0011460dd3741cde725c602fcdf4347556de99fd2`（7,070,055 B），`dropped=0`（`events=13466, tx=7046067, log=7046115`），37.235 秒四回程（`marker_positions=[7,135,182,184]`）且 ≥30s fastboot 健康，supervisor/worker 均干净退出，串口中 `SWEET CP`/`SWEET EXCEPTION`/`exception_observe` 均为 **0 行**，`CollectionsPoster` 两次 exec 创建高清 `1326×1326`/`1271×1823` 图面；③ 150s 扫描帧 `scanout-00000001.png`（`ab22121e…`，17,024 块，`verified=true`）纯黑像素仅 **386 / 921,600（0.04%，均为图标内部黑色细节）**、非黑 **99.96%**、高饱和彩色 **80.55%**、平均 RGB `(78.6, 144.7, 194.5)`，目视确认全彩 WWDC 2022 蓝青黄绿渐变壁纸 + 状态栏 + 主屏 5×4 图标 + 底部磨砂 Dock 完整清晰显示。详见[wallpaper-shim-r1 实机验证报告](../reproducibility/wallpaper-shim-r1-actual-observation-20261205.json)。

2026-12-04 实机里程碑（**黑壁纸最小作用域修复 `wallpaper-screenclass-r1` 双轮实机验证圆满通过，`CAPackage` 命中 `7400.WWDC_2022_{Background,Foreground,Floating}-375w-812h@3x~iphone.ca`，150s 扫描帧纯黑像素从 `55.60%` 归零至 `0.00%`、彩色像素占比达 `99.69%`**）。离线核验 `ios16-root-lilac.img` 内 `WallpaperKit`（`0x1b23ba000`）证实 `_WKLogicalScreenClassString`（`0x1b23cbc60`）为框架内直接 `BL` 调用，而 `+[WKWallpaperRepresentingCollection _loadWallpaperRepresentingContentFromURL:collectionMetadata:isLegacyContent:]` 通过 `na_filter:` 尾调用 `+[WKWallpaperBundle shouldLoadWallpaperBundleAtURL:]`（`0x1b23beca0`）。最小作用域 shim 仅在 `CollectionsPoster` 进程内 swizzle `+[WKWallpaperBundle shouldLoadWallpaperBundleAtURL:]`：原返回 `YES` 保持不变，原返回 `NO` 时仅对无同目录 `360w-640h@2x` 变体、无 `productTypes` 限制且 `Wallpaper.plist` 声明 `logicalScreenClass == "375w-812h@3x~iphone"` 的 bundle 返回 `YES`（零重复冲突、不改冻结内核/`gl5`/`georead.dylib` `720×1280@2x` 几何，保留 `CollectionsPosterObserve` 单行 ≤180 B 观测）。① 新 RAM（observer `48876871…` 109,232 B arm64，blob `365c5096…` 4,258,332 B，manifest `0881c7e1…`）自身 CPU 实机准入 `cpu-r1a`（token `4a30e8c97df8a169`，image `da39d499…`，PID 69000）返回 **PASS / GOALS_STABLE**，`raw_sha256` `8edbf01e5743d7499f1d847f9a6b4307a0ec5bbf92b2f823dd988f08446e3da6`（345,440 B），`dropped=0`（`events=4413, tx=log=342293`），37.219 秒四回程完整；② 修复实机轮 `gpu-r1`（token `f277e69b9d6fc527`，image `4ed91fd8…`，PID 30204）完整跑完 150 秒周期、21,184 块 720×1280 扫描帧（`scanout-00000001.png` `9a344ddc…`，`verified=true`）与四回程 `ACK→DRAIN→RESET→FINAL_DRAIN`（`marker_positions=[3,9,67,69]`，`raw_sha256` `c0797fcf23f381f11d77bc8f67c095d3f546a8b39f982b44d9ffeb0850be1f99`，8,106,080 B，`dropped=0`，`events=12546, tx=log=8101956`，38.407 秒回程，supervisor/worker 均退出，BH905ND69G 安全处于 fastboot）。独立解码实证：① `CollectionsPoster` 两次 exec（PID 233 与 PID 259）均成功安装 `16/19` ObjC hooks（含 `WKWallpaperBundle`）+ `2/2` C interpose hooks，单行最大 148 B、0 异常；② **`CAPackage` 共命中 9 次**：两个 PID 均成功加载 `7400.WWDC_2022_{Background,Foreground,Floating}-375w-812h@3x~iphone.ca`（6 次全 `nil=0, rnil=0, sub=1, err=0, ok=1`），PID 233 亦命中 `7420.Clownfish_*.ca`（3 次）；③ **`UIImage` 1×1 纯黑 `default@2x.jpg` 回退降至 0 次**，`SWEET SURF` 由 `1×1` 恢复为 `1326×1326` / `1271×1823` 高清图面；④ 150s 扫描帧量化：`pure_black` 由修复前 `512,376 / 921,600`（**55.60%**）降至 **`0 / 921,600`（`0.00%`）**，`nonblack` **100.00%**，高饱和彩色像素（`max-min >= 16`）**918,711 / 921,600（`99.69%`）**，平均 RGB `(20.3, 112.7, 186.8)`（iOS 16 WWDC 2022 经典蓝青渐变壁纸完整呈现）。详见[wallpaper-screenclass-r1 实机验证报告](../reproducibility/wallpaper-screenclass-r1-actual-observation-20261204.json)。

2026-12-04 实机决定性突破（**`CollectionsPoster` 定向只读观察 r2 双轮实机完成，彻底锁定壁纸 `7400` 渲染全黑 `(0,0,0,1)` 根因＝`WallpaperKit` `logicalScreenClass` 匹配失败回退至动态生成的 1×1 纯黑 `default@2x.jpg` 占位壁纸，非 GPU/Metal/HEIC/ASTC 故障**）。① 新 RAM（r2 observer `d478c67e…` 108,384 B，移除 `AegirPoster` 专属注册守卫并新增 2 个 C `__DATA,__interpose` hook；blob `26191005…` 4,256,904 B，manifest `15ad28fa…`）自身 CPU 实机准入 `cpu-r1`（token `0c664e307172bfeb`，image `9c332952…`，PID 74028）返回 **PASS / GOALS_STABLE**，`raw_sha256` `10d444d4ab90c31e3fcf4ee58bbf7c48d5a89b5ea6fb3327ab63be975ba1cc5c`（342,078 B），`dropped=0`（`events=4163, tx=log=336922`），38.500 秒四回程完整；② `CollectionsPoster` 定向只读观察 `gpu-r1`（token `dfec10c8cc39d86e`，image `bcea3f73ef24415ac3ea4df6f9bcf6ee5dd9969aeab3bfcf9bc284f63770ccf0`，PID 74756）完整跑完 150 秒周期、6,519 块 720×1280 扫描帧（`scanout-00000001.png` `verified=true`，纯黑像素 512,376/921,600 = 55.60%）与四回程 `ACK→DRAIN→RESET→FINAL_DRAIN`（`marker_positions=[3,6,100,102]`，`raw_sha256` `58067ee4eb3d40cb88238fc403cdde040e0fd491c13b26978dc6c3ea7448af42`，2,892,460 B，`dropped=0`，`events=7631, tx=log=2858488`，38.469 秒回程且连续 ≥30 秒 `FASTBOOT_HEALTHY`，supervisor/worker 均退出，BH905ND69G 安全处于 fastboot，原包不重发；注：controller 因纯只读观察未触发 Aegir 返回 `STOP / OBSERVATION_INCOMPLETE`，独立解码器 `collections_poster_evidence.verify()` 100% 通过）。完整独立解码与离线根镜像实证：① `CollectionsPoster` 两次 exec（PID 232 与 PID 262）均成功安装 `15/18` ObjC hooks + `2/2` C interpose hooks（`PUIImageEncoder` `present=0`，其余 7/8 类 `present=1`），单行最大 150 B（零截断）、0 异常；② 全程 150 秒共捕获 67 条事件：`PRRenderer`（`backgroundView/foregroundView/floatingView`）57 次（均 `nil=0, ok=1` 且 `sub=0→1`）、`UIImage`（`imageWithContentsOfFile:/initWithContentsOfFile:`）10 次（5 对），而 **Metal 全部 9 个 hook（`MTLCreateSystemDefaultDevice`、`SweetMTLDevice`×6、`SweetMTLCommandBuffer`×2）、`CAPackage`、`CIContext` 与 `CGImageSourceCreateImageAtIndex` 均为 0 次调用**；③ `UIImage` 实际加载的并非 `7400` 的 `.ca` 包，而是三个运行时随机 UUID 路径下的 **`1×1` 纯黑不透明 `default@2x.jpg`（`w=1 h=1 nz=1/4` = `RGBA(0,0,0,255)`）**（`D3689A24-06C6-48B2-B389-F8CD72451941.wallpaper/default@2x.jpg`、`5D9325BC-22C8-4234-AA0B-21EE1E51F9EB.wallpaper/default@2x.jpg`、`DE61489C-C64B-421B-9098-478C6B6A835E.wallpaper/default@2x.jpg`），并仅建 `1×1` BGRA IOSurface；④ 离线只读核验 `ios16-root-lilac.img` 证实静态根镜像中 0 处 `default@2x.jpg`，而 `/Library/Wallpaper/Collections/iOS_16~iphone.wallpaperCollection/Wallpapers/` 下壁纸 `7400`（WWDC 2022 `LayeredAnimation`）仅有 3 个 `@3x` 变体（`logicalScreenClass` 分别为 `375w-812h@3x~iphone`、`393w-852h@3x~iphone`、`430w-932h@3x~iphone`），无任何 `@2x` 变体；本机原生几何为 `720×1280` / `360×640pt` / `@2x`，导致 `WallpaperKit` 按 `logicalScreenClass` 匹配失败后直接跳过 `CAPackage` 回退到 1×1 纯黑占位图，`PosterBoard` 随即将其快照为 720×1280 纯黑 `RuntimeSnapshot-{home,lock}.atx`。下一步最小修复：在 `CollectionsPoster` 作用域内做无创 `logicalScreenClass` / 变体匹配映射（将 `360×640@2x` 映射到最接近的 `375w-812h@3x~iphone`，保持 `720×1280@2x` 显示几何不变）并单发验证 `CAPackage` 命中与彩色快照恢复。详见[CollectionsPoster r2 实机观察与根因锁定](../reproducibility/collections-poster-r2-actual-observation-20261204.json)。

2026-12-04 实机更新（**`CollectionsPoster` 定向只读观察 r1 双轮实机完成，首次证实 `CollectionsPoster` 注入/ABI 14/17 hook 命中、单行 ≤94 B 零截断，并暴露已验 `MetalResources.dylib` 设备注册守卫硬编码 `AegirPoster`**）。离线只读 `gl5` 核实 `com.apple.WallpaperKit.CollectionsPoster` 真实进程名为 `CollectionsPoster`（`/System/Library/PrivateFrameworks/WallpaperKit.framework/PlugIns/CollectionsPoster.appex/CollectionsPoster`，175,552 B），活动壁纸 `7400`（WWDC 2022）为 `LayeredAnimation`（`Background/Foreground/Floating.ca` + `Head/Head Mask/Leg/Body/Arm.HEIC`），且 r5 串口证实每靴 `exec CollectionsPoster` 两次并在第二次后建 1×1 BGRA IOSurface。前置 30.640 秒独立只读 fastboot 健康观察 PASS（`download/boot/reset=0`）后：① 新 RAM（observer `86902a84…` 108,080 B，blob `165d5703…` 4,255,741 B，manifest `653476e0…`）自身 CPU 实机准入 `cpu-r1`（token `f9de3b95b9ab5d27`）返回 **PASS / GOALS_STABLE**，`raw_sha256` `9c2916af27cb2553893ecaf5a63aba32c60205e90bb275eb4323aa9ba72772f8`（344,584 B），`dropped=0`（`events=4454, tx=log=340928`），37.610 秒四回程完整；② `CollectionsPoster` 定向只读观察 `gpu-r1`（token `a850c76f7a87e385`，image `9bed6fc3…`）完整四回程安全返回（`raw_sha256` `f1266f87616c50c2a7e0d88ed77c804d2f549771b6322ce2493f9a9b6d8c7610`，301,203 B，38.203 秒，supervisor/worker 均退出，BH905ND69G 安全处于 fastboot，原包不重发），实机判定 **`REVISE / METAL_DISCOVERY_PROBE_FAILED`**。完整独立解码实证：① `CollectionsPoster`（PID 231）成功加载只读 observer，**单行最大仅 94 B**（远低于 200 B / 255 B 截断线，零截断）；② 7/8 探测类在 constructor 阶段即已加载（`SweetMTLDevice`/`SweetMTLCommandBuffer`/`CAPackage`/`CIContext`/`UIImage`/`PRRenderer`/`WKLayeredAnimationWallpaper` 全部 `present=1`，仅 `PUIImageEncoder` `present=0` 说明 ASTC 编码位于 `PosterBoard` 或延迟加载），**14/17 个只读 hook 一次性精准命中真实 iOS 16.7.16 ABI**；③ 提前 `REVISE` 的直接原因是已验 `MetalResources.dylib`（`19a08083…`）内 `SweetMTLCreateRegisteredDevice` 硬编码了进程名守卫（`SWEET METAL DISCOVERY failure reason=Original registry probe is scoped to AegirPoster`），导致约 30 s 时在第二次 `exec CollectionsPoster`、120 s 上滑与 150 s 扫描帧之前即触发安全回程。下一步（r2）：纯只读观察轮不再调用硬编码 `AegirPoster` 的 `SweetMTLCreateRegisteredDevice`，让 `CollectionsPoster` 完整跑完 150 s + 第二次 exec + 上滑/扫描帧，直接捕获 `CAPackage`/`UIImage`/`CIContext`/`PRRenderer` 真实调用轨迹。详见[CollectionsPoster r1 实机观察](../reproducibility/collections-poster-r1-observation-20261204.json)。

2026-12-04 实机重大突破（**容器采集 revision 5 完成双轮实机验证，一锤定音锁定黑壁纸根因＝分支 A：`CollectionsPoster` 在机生成 720×1280 `RuntimeSnapshot-{home,lock}.atx` 本身即为纯黑**）。前置 30.813 秒独立只读 fastboot 健康观察 PASS（`download/boot/reset=0`）后：① 新 RAM（observer `0f5a016d…` 275,280 B，blob `e70e9f79…` 4,336,376 B，manifest `3e622dbc…`）自身 CPU 实机准入 `cpu-r1`（token `3f1dd3ccac6afed8`，COM17）返回 **PASS / GOALS_STABLE**，`actual_stage_verified=true`，`raw_sha256` `60b48a0dd0c4a735838168636b46f43d06058c547abe63a87b8f4fcb58e8ef7a`（347,749 B），`dropped=0`，37.281 秒四回程完整；② 完整 native21/PNG6 + r5 采集 `gpu-r1`（token `2e9626780cc72ab6`，image `6931caa2…`）控制器返回 **PASS / GOALS_STABLE**，`raw_sha256` `02e82c8d94f4f803569635622d9ae8a91199ab2572a0e0a13f7626af7dfdf0a5`（4,789,926 B），`dropped=0`（`events=17516, tx=log=4786521`），37.938 秒四回程完整（`marker_positions=[3,5,58,60]`），supervisor/worker 均已退出，BH905ND69G 安全处于 fastboot（注：因内核 `|backboardd|` 单行写缓冲 255 B 截断/插前缀影响了新增的 `BEGIN`/`END`/5 条 `ATXSTAT` 超长行，`run_trial.py` 严格后置解码器返回 `exit_code=1`，原包不重发，但零丢包且全部 18 份内层配置文件 100% 通过独立 SHA256 核验、5 份 `.atx` 统计字段与 ASTC 头尺寸完整无损）。完整解码实证：① `59/SwitcherConfigurationOrdering.plist`（83 B）唯一选中 `483A4842-7CB9-468F-8774-9D66C2D17868`；② `com.apple.WallpaperKit.CollectionsPoster` 下 `userInfo`（85 B）为 `{'wallpaperRepresentingIdentifier': '7400'}`；③ **`RuntimeSnapshotMetadata-{home,lock}.plist`（384 B）记录 `PBUIColorStatistics` 为 `averageColor=BSColor(r=0.0, g=0.0, b=0.0, a=1.0)`、`averageContrast=0.0`（纯黑）**；④ **`RuntimeSnapshot-{home,lock}.atx`（各 937,992 B，同 SHA256 `11e3c1fd…`）为机上生成的 720×1280 `GL_COMPRESSED_RGBA_ASTC_4x4_KHR`（`0x93b0`），共 `180×320=57,600` 块，实测 `payload_nonzero=576,023` 精确吻合 57,600 块纯黑不透明 ASTC void-extent 块（每块 10 非零字节 × 57,600 = 576,000 + 23 B 头尾）**；⑤ 对比同目录预置的 1125×2436 `SNAPSHOT_SWITCHER_FULLQUALITY` `.atx`（2,764,200 B，`65dee89d…`），其 `payload_nonzero=2,747,550/2,764,136`（99.40% 非零全彩压缩数据）。黑壁纸根因已一锤定音锁定在 **`com.apple.WallpaperKit.CollectionsPoster`（壁纸 `7400`）机上生成 720×1280 运行时快照的渲染/编码阶段**（非 PaperBoard/SpringBoard 合成阶段）。详见[r5 实机观察与根因判定](../reproducibility/poster-container-r5-actual-observation-20261204.json)。

2026-12-04 实机更新（容器采集 revision 4 `gpu-r1` 单发实机轮已完成并全部通过，首次命中真实活动壁纸数据存储 `PRBPosterExtensionDataStore/59` 与唯一非空配置 `com.apple.WallpaperKit.CollectionsPoster`）。前置 30.875 秒独立只读 fastboot 健康观察 PASS（`download/boot/reset=0`）及 `gpu-r1` 默认 offline 审计（含 `cpu-r3` 先验与 86 份 Mac 实际源）通过后，单发 `build/poster-container-r4-20261203/gpu-r1`（token `842ee7dbfd2cf394`，镜像 `c5208dc4…`，supervisor PID 70464，COM17）返回 **PASS / GOALS_STABLE**，独立解码 `actual_stage_verified=true`、`raw_sha256` `790a6d167bacfb40f21b61160c0f5fa2e6c26572cab1685a3654b6da67fafc4d`（5,640,408 B）、`dropped=0`、37.297 秒四回程（`ACK→DRAIN→RESET→FINAL_DRAIN`，`marker_positions=[3,9,62,64]`）完整，supervisor 与 worker 均已退出，BH905ND69G 安全处于 fastboot。五根 MCM 目录 100% 无截断枚举完成（共 747 容器／457,815 B／0 错误：Data/Application 156、Shared/AppGroup 44、Data/System 14、Shared/SystemGroup 17、PluginKitPlugin 516）；14 个 `targeted_inner` 根全部 `result=0`（0 `ENOENT`、0 错误），确认 `com.apple.PaperBoard`、`com.apple.springboard` 及全部 11 个相关 `PluginKitPlugin` 容器内部均为 0 文件，而真实壁纸存储位于 `/private/var/mobile/Library/Application Support/PRBPosterExtensionDataStore/59`（共 911 条目）。全部 10 个 Poster Extension 中仅 `com.apple.WallpaperKit.CollectionsPoster` 拥有非空 `configurations/`（唯一配置 `483A4842-7CB9-468F-8774-9D66C2D17868`，含 `providerInfo.plist`、`RuntimeSnapshot-{home,lock}.atx`、3 份 `SNAPSHOT_SWITCHER_*.atx`、`RuntimeSnapshotMetadata-{home,lock}.plist`、`titleStyleConfiguration.plist` 与 `contents/com.apple.posterkit.provider.contents.userInfo`），而 `com.apple.NanoUniverse.AegirProxyApp.AegirPoster` 仅 6 份 `staticdescriptors`、0 份 `configurations`（直接解释了此前 Aegir 未被触发执行）；顶层同时存在 `59/SwitcherConfigurationOrdering.plist`（83 B）。因 r4 `inner_max_files=64` 预算在字典序遍历 `EmojiPosterExtension/descriptors` 时即耗尽（`inner_truncated=true`、`inner_skipped=345`），`SwitcherConfigurationOrdering.plist` 与 `483A4842` 配置/快照字节尚未在 r4 读取，`selected_wallpaper_not_inferred=true` 保持。详见[r4 GPU 实机观察](../reproducibility/poster-container-r4-gpu-actual-observation-20261204.json)及[r4 CPU 准入记录](../reproducibility/poster-container-r4-cpu-admission-20261203.json)。

同日 revision 3 实机轮已完成：独立只读健康（31.437 秒）、CPU 准入（token `74b6a17efc8d55d3` PASS，`dropped=0`，36.719 秒）及完整 native21／PNG6 + r3 采集（token `0f97c226ee624522` PASS，`dropped=0`，38.469 秒四回程完整）。四根固定 MCM 目录 100% 无截断枚举完成（共 231 容器／122,310 B／0 错误：Data/Application 156、Shared/AppGroup 44、Data/System 14、Shared/SystemGroup 17），确认全机唯一 `com.apple.PosterBoard` 容器为 `/private/var/mobile/Containers/Data/Application/53BBBBEC-7517-426D-9C8C-23584A843B26`（`exact_PosterBoard_identity_unique=true`），但内部仅 6 个空目录（`inner_files=0`），不含 `PRBPosterExtensionDataStore`；同时定位到 `com.apple.PaperBoard`（`D0463134-8BBC-4E88-87E1-DB77A654A9EF`）与 `com.apple.springboard`（`Data/System/6D0EAF51-1637-442B-8587-038424F2F91B`）。详见[r3 实机观察](../reproducibility/poster-container-r3-actual-observation-20261203.json)及历史 [r2 观察](../reproducibility/poster-container-r2-actual-observation-20261203.json)。

CPU／launchd、触控／音量键、完整GLES9、Metal21／PNG6和原生720×1280几何已有真机证据。当前v732／局部SSA GLES／反射Metal组合完整准入通过且dropped0；最新原Aegir观察未见该provider执行，先定位实际壁纸配置与触发路径。历史Earth的NIR链接超时保留，原UI／FPS／睡眠／光学和其它外设保持未完成。内核GPU／allocator／SCM／PON／RPC／VM冻结。

## 设备与下一轮

当前Sony BH905ND69G健康fastboot（`product: SO-02K`）、无在途手机试验。2026-12-05 Top 2 常驻零日志 `wallpaper-shim-r1` `cpu-r1`（37.422 秒四回程完整、`dropped=0`）与纯常驻 `gpu-r1a`（37.235 秒四回程完整、`dropped=0`，零诊断刷屏）双轮 `PASS` 收尾后 supervisor／owned worker 均已退出，全彩壁纸与 5×4 主屏已永久固化在常驻 `/dev/sglram/w` 路径（冻结内核、`gl5` 与 `georead.dylib` 均未改动）。下一步按 `docs/PERIPHERALS-ROADMAP-2026-12-05.md` 推进 Top 1（WLED 背光 Stage 1 只读 APID lane 取证）。

当前v732／局部SSA GLES／反射Metal组合四轮独立通过：[实机索引](../reproducibility/ca-current-slots-SSA-device-round-20261128.json)。CPU、GLES9、native CPU、native21／PNG6分别单发，dropped0；native token `66a0459acc20c392`、raw SHA `ddf4b1b96b4a6949e0cb3179c8d7e701cef5c719afaaf267bb088f70b3551731`。[native21](../reproducibility/ca-current-slots-SSA-native21-proof-20261128.json)与[PNG6](../reproducibility/ca-current-slots-SSA-png6-proof-20261128.json)均由同一完整原流复算。正确RAM为build/nir-callee-ssa-ios-r2-20261128/gles-ram-r3及native-ram-r2；compiler overlay留在r1，仅作链接输入，不运行ninja。

| 当前输入 | SHA256／范围 |
| --- | --- |
| v732 kernel | `f1d485a4f0306bcef003783ea9b2338188a6c8b65a4300fb207acbb15e9b387b`；20681712B／86实际源 |
| 局部SSA GLES | `e7cf76d676f9211e3f87bf8ae8c420dc590488cd51e8f711a7c0b66ec01c0c2e`；14801376B |
| 反射Metal | `19a08083833851d5a13016473ec3c3db98629d6ce6fc928b70947af114abee49` |
| Metal source-map | `41bdf3e49258c8cf6d57a69beb99d15dec0e1404aec2509725c386941e0f25ee` |
| 容器采集r3 observer | `7abd0a1015e4c7445d665e0b44abde25a21f41e0bfb7bd6d5fdf77a892d893cf`；275120B（arm64 adhoc） |
| 容器采集r3 RAM blob／manifest | `949336c2058a5e3d0c38db9f69f6e8a7ccd1b3df6d17d9c2ffe0636b58380ffb`／`09c6f976b6743299f10bd498df997f583c92d8c424f04162b3bf22e8d4eb055b` |
| 容器采集r4 observer | `92eee3a3ba027b266f2ae94fa8b365ffcd4006c95111583c508f5022902eb28d`；275168B（arm64 adhoc） |
| 容器采集r4 RAM blob／manifest | `997d1c1de9162c3b4c9a61d7b45858fee3e2c35e54776f53aaaec8f1ea536256`／`8baf78729b613ea4418a97448e6e2ad368a0ff71a563030fae3fc189c72e10a6` |
| 容器采集r5 observer | `0f5a016d396e5b8f3ba500191d40a6a8681c91f5297fb51c1134fb93eaf2026d`；275280B（arm64 adhoc） |
| 容器采集r5 RAM blob／manifest | `e70e9f7904f43bda2b645c0a3aaa946c3d63ae3de215492d227fa9ab0c1475d8`／`3e622dbc99115abd58b2a7f8a53c7e550337295d88a68bc72d68964cc9302cf2` |
| CollectionsPoster r1 observer | `86902a84d2424312915f5da232fd90d86504ad3ced72c688366731cb7347421e`；108080B（arm64 adhoc） |
| CollectionsPoster r1 RAM blob／manifest | `165d570376af1bb5fa3d33e98192b54aea4c6e63665f11904c968ec9f2dc2ad7`／`653476e0e4bc1cbe88918542e92f072db7d0353f360058645f70fb295f6d7372` |
| CollectionsPoster r2 observer | `d478c67ec37f13770630a9f1f4b405755bf514507da6ca60af2c710b5acb437d`；108384B（arm64 adhoc） |
| CollectionsPoster r2 RAM blob／manifest | `261910059321add72d7b31b449d7037bd0f0443d6efa124b37d23982c306ab8c`／`15ad28faebd174182119c3d568c7fa375cd79a47341b856a38e7e4dd12d1a51f` |
| wallpaper-screenclass-r1 observer | `488768717dc1ad461e46700ac1a5eacf9ed026138be5b104e4295a6b04adac62`；109232B（arm64 adhoc） |
| wallpaper-screenclass-r1 RAM blob／manifest | `365c5096496d4d1a0b6fba1953b0cdb7bd108c6be2afba04dd5ebd6d67a25a7c`／`0881c7e167cd6eed5f1e612bc78acb5b2fea021aa75e62567690974c256c5f68` |
| wallpaper-shim-r1 常驻 shim（`/dev/sglram/w`） | `f2052303ee01458647c5ad6b3238930d70d992a676930ffeec4c15ca8d2fb7d7`；87216B（arm64 adhoc，零日志零额外依赖） |
| wallpaper-shim-r1 常驻 RAM blob／manifest | `44fff63278d3229bf66708de882e53b5cc870f77ede891c1d4798e69b7f5e8ea`／`1b65c55c16a5d5d6e7facf04c7cc42e1b8aed8aff8ba3caec52b75696a1527cf` |

新原Aegir自身CPU已通过，原GPU token `9a48ab546cabbc23`保持[STOP／OBSERVATION_INCOMPLETE](../reproducibility/aegir-callee-ssa-original-observation-20261128.json)：LIVE→ACK未见Aegir exec／Earth链接，有PosterBoard及其它poster启动记录；启动清单不证明当前选择。120秒一次上滑、150秒7968块原扫描及180秒status均复验，dropped0、39.25秒完整回程。主页图标／Dock颜色正常、背景黑；原包不重发，未执行的Earth不作设备耗时结论。

只读配置轮也完整结束：[CPU准入](../reproducibility/poster-config-cpu-actual-20261128.json) token `b3a1648b9a925df6`，38.109秒回程／健康；[GPU准入](../reproducibility/poster-config-gpu-actual-20261128.json) token `82eb8d92345155c0`，完整native21／PNG6及配置解码通过，43.031秒四回程／健康，raw SHA `8de88bc106018ba4f004e2737bfb5fb9530859a0b87e8ec754ead54638284a81`、dropped0。两靴supervisor和owned worker均退出；kernel／GLES／Metal及壁纸策略没有改变。

[实际采集](../reproducibility/poster-config-current-observation-20261128.json)只有两份偏好／209B：AegirRenderingReset=true；PosterBoard版本20H392及en_US区域记录。mobile Library下PosterBoard、Application Support/PosterBoard及Wallpaper三个目录ENOENT，没有选中配置或provider证明。[完整gl5 SHA核对](../reproducibility/poster-container-gl5-static-20261128.json)确认原镜像内MCM元数据0项，不能代替运行后容器。

下一步仍先按[固定开源容器身份方案](../reproducibility/poster-container-OSS-schema-reference-20261128.json)定位MCMMetadataIdentifier，再读取实际PosterBoard配置／索引。新的[源码接入及最终host证明](../reproducibility/poster-container-source-integration-r2-20261128.json)已把revision2采集接到完整native21／PNG6之后，四根／256项／128文件／每文件64KiB／总256KiB；命名元数据若是链接、未知签名或JSON均明确失败，不静默跳过后宣称唯一。13组真实文件系统ASan／UBSan、8类流损坏拒绝和4组源码接入检查通过；已验证精确16位LIVE token、PNG6→采集→完整suite end顺序，旧签名RAM不能靠增添字段得到新能力。已有47项准入／回程检查通过，2项按原规则skip。

2026-12-03 容器采集 revision 2 历史记录保留于[r2 实际观察](../reproducibility/poster-container-r2-actual-observation-20261203.json)（原判定 `REVISE`／原包不重发）。同日 revision 3 实机轮已完成并全部通过：[r3 实际观察](../reproducibility/poster-container-r3-actual-observation-20261203.json)。新 RAM 自身 CPU token `74b6a17efc8d55d3` 通过（`raw_sha256` `3a35015f…`，36.719 秒完整回程，`dropped=0`）；完整 native21／PNG6 + r3 容器/配置采集 token `0f97c226ee624522` 通过（`raw_sha256` `40bc6865…`，38.469 秒四回程完整，`dropped=0`）。四个固定 MCM 根无截断采得全部 231 份容器元数据（122,310 B，`errors=0`），确认 `com.apple.PosterBoard` 全机唯一（`53BBBBEC-7517-426D-9C8C-23584A843B26`），但该应用数据容器内部仅 6 个空目录（无 `PRBPosterExtensionDataStore`、0 个配置文件），且全机无 `PosterBoard` AppGroup／SystemGroup 容器。下一步应只读采集 `com.apple.PaperBoard`（`D0463134-8BBC-4E88-87E1-DB77A654A9EF`）、`com.apple.springboard`（`Data/System/6D0EAF51-1637-442B-8587-038424F2F91B`）、`/private/var/mobile/Library/Application Support/PRBPosterExtensionDataStore` 及 `Containers/Data/PluginKitPlugin`，直接定位活动壁纸存储与 provider。

2026-12-03 收尾时 Sony BH905ND69G 处于健康 fastboot、无在途进程。原 UI／FPS／睡眠／光学及声音／无线保持未完成。

## 当前编译器与监督进程

[局部SSA host报告](../reproducibility/nir-callee-local-ssa-host-20261128.json)只改固定免费Mesa24.3.4的GLSL／NIR四文件。准确原Earth release host链接2.936→1.383秒，约52.9%减少；768个作者调用、3120字、48guard及131072个half／float32边界模式全字节对照通过。原LLVM14 host退出期失败保留；本靴原Earth未执行，不能把host改善当壁纸或FPS改善。

[实际compiler overlay审计](../reproducibility/compiler-overlay-actual-audit-20261128.json)绑定Mac四源、三个ARM64 object、24原／当前archive及原manifest；source／object／archive／CPU类型破坏均在USB／COM之前拒绝。新CA observation revision2在像素phase0前只读复验准确QC UUID／有界segment／代码锚点／当前已安装pointer及case，六阶段max_diff0；旧revision1的LIVE前安装拒绝保持，原失败包不重发。

[独立后台监督进程](../reproducibility/hidden-trial-supervisor-host-20261128.json)经真实两个shell核验0.75秒启动／20秒owned worker／晚到stdout完整。start_trial.ps1只从显式JSON启动一次background_trial.py，再调用原run_trial；不新增USB／COM操作或重试。原标准bin预热GPU中断及旧CA拒绝留在[历史原文](archive/20261128/poster-config-reader/document-manifest.json)和原报告，不作当前准入。

## v732日志票号候选

[离线报告](../reproducibility/log-tickets-r1-offline-20261127.json)与[准确内核身份](../reproducibility/log-tickets-linked-candidate-20261127.json)绑定多producer票号队列：8个并发writer／16000条／256000原字节通过WSL／Mac ASan／UBSan及Mac TSan。暂停前缀只等待，不读取未发布字节；超出一整圈的旧writer不能覆盖新generation。旧共享writer锁移除，RPC回调尾部逐字节保持；logger ARM64 object只导入原有printf。

新kernel SHA `f1d485a4f0306bcef003783ea9b2338188a6c8b65a4300fb207acbb15e9b387b`，20681712 B；v731基线重链接除UUID外完全一致，仅替换logger.o，原1112项filelist及4个额外link objects均保持。静态DATA虚拟区增长3MiB，非空vm span低于32MiB；无allocator／VM／GPU／SCM／PON／RPC代码修改。新版本单独为732、86源，不能借731准入。

v732已单发private `cfc7bfafb0c3c165`核对当前VM／SMEM、F12及单次原scanout，180秒一次现有status查询读取log／dropped；随后新732 owner→ready→RAM自身CPU→GLES9→native21／PNG6也已完成。[v732完整实机报告](../reproducibility/v732-log-tickets-full-actual-20261127.json)已验private／owner／ready／GLES RAM CPU／GLES9／native RAM CPU／完整native21及PNG6，七轮都单发完整回程，每次180秒状态dropped0、tx=log。完整native token `1cfd34d92fe4f08d`，raw SHA `697d3124f5888bb8bf53292c41c4fcf83b0fa47b9fe06c6f7d72954f27755025`，回程38.453秒；[native21 proof](../reproducibility/v732-native21-proof-20261127.json)和[PNG6 proof](../reproducibility/v732-PNG6-proof-20261127.json)同一原流，缺失Stencil PAGE／PNG DATA已在新靴完整核对。旧失败不提升、不重发。当前手机安全fastboot，无在途启动。

## 历史原Earth链接失败

[原v732 Earth失败](../reproducibility/v732-aegir-earth-link-observation-20261127.json)token02758c66f824e349保持REVISE／EXTENSION_CHECKIN_TIMEOUT，原3431块扫描及39.844秒完整回程保留；原encoder4212方法返回不证明GPU执行，第三个Earth pipeline在glLinkProgram未返回，可靠sig9样本落在NIR inline_function／block split。后续新SSA组合准入及未触发Aegir的原观察见本页最新状态；原失败不重发，旧配置／paused／mode和cache不强改。

## 已验基线

| 输入 | 精确身份 | 已验证范围 |
| --- | --- | --- |
| v731只读WLED内核 | `15fd8eee111bc880b9b54aeee284f9dc91cd2b7dbbbe302dc944b00d8d2d3e69`，20681752 B／85源 | 自身private／owner／ready，完整首帧后只读WLED |
| v730基础内核 | `f258dee9c6d142b90a573f796eeec5e92b39dd65feed6a21b2542d90fb66a88d`，20665112 B／83源 | 历史几何／原UI和诊断基线，底层冻结 |
| Mesa／Freedreno | 24.3.4／`769e51468b49b2a42f0a0eaf71cf9eed5ff4e5de`／FD540 GLES3.1 | 免费开源GLES后端；Vulkan未移植 |
| 已验GLES | `6efabfc0627a8818a8c4c45665459cd33d8ee814f2e50a3f3cdc4813bb254325`，14801120 B | 自身CPU、GLES9，与下列Metal完整native21／PNG6 |
| 反射Metal | `19a08083833851d5a13016473ec3c3db98629d6ce6fc928b70947af114abee49` | reflected buffer选择、unused绑定保留及pipeline切换 |
| Metal source-map | `41bdf3e49258c8cf6d57a69beb99d15dec0e1404aec2509725c386941e0f25ee` | 完整先验只准入准确GLES／Metal／kernel组合 |
| R21几何helper revision4 | `ee7a3207f26af5e9106cbd98c74392153b11a2d345386964db131110a2a6153c`，106544 B | ADT／MG／UIScreen／F12／scanout同靴720×1280像素、360×640点、scale2 |
| 已验cache build／scope | `16722b126d14e64954fc349d20626f9e639cc726ed1c24856a889b2249efd236`／`9f43d3e226e901f609eeba4b9f348e2050ed7e1bd790ef8f7b422dc31eec892a` | 原24对／48文件、missing0；后续真实请求扩充，不删除旧cache |

反射Metal完整原字节token **`1e1bf33f91081ea2`**、raw SHA `882969267ed97fd71130e785bad05497b8eac636597aed5cba6120e4dc5d4bdd`、39.157秒完整回程：[实际验收](../reproducibility/buffer-selection-r3-gpu-actual-20261125.json)、[native21 proof](../reproducibility/buffer-selection-r3-native21-proof-20261125.json)、[PNG6 proof](../reproducibility/buffer-selection-r3-png6-proof-20261125.json)。完整页／guard／fence／退休、unused输入48 B及150秒扫描3460块通过。该组合功能通过不提升原壁纸、FPS、光学或睡眠。

## 当前GLES保留的r5提交优化

GLES SHA **`dc7113a10542c4b8de2036def8373a4574ab2092d17efd1a39e1c224f1bec308`**，Metal及source-map仍为上表准确身份。生产源与Mesa归档均绑定[r5离线报告](../reproducibility/ordered-image-barrier-dense-r5-offline-20261126.json)。

| 产物 | SHA256 |
| --- | --- |
| GLES RAM blob | `31b8ab8196b7bfa84987253b91f8bb7c4b8a3855b37e1eee000dd0f4488cf074` |
| GLES RAM manifest | `ad6365ab02e69674f54e35b7f70895afb63b39b72a848b1bceed028d2f7a94e9` |
| native RAM blob | `75b8f08201a972f9c67ca1a63110131e05286116bfbf47bb1a8fb19548b354f0` |
| native RAM manifest | `ae8acd03c0d7e2ef8a0bec81c01a133c73a3e09228f5beb58b534802a8419e08` |

r5四包已各单发一次，原结果保留：

| 顺序／目录 | token | 当前证据 |
| --- | --- | --- |
| CPU／cpu | `549746d4b51a7668` | 完整payload／85源及实机CPU通过，回程38.109秒 |
| GLES9／gles9 | `b5eea38cb400afa4` | 完整GLES9及3445块150秒scanout通过，回程39.172秒 |
| native CPU／native-cpu | `a0c42c1d43ab5734` | native RAM自身CPU通过，回程38.657秒 |
| native21／native21 | `2fb820a1d5198d03` | controller PASS，独立PNG缺块拒绝；无完整native／PNG准入 |

barrier revision4从当前linked fragment program的ImageUnits映射GL binding到dense Gallium槽位，按准确readonly／writeonly coherent RGBA32F资源检查。旧r4人为si[0]／si[8]布局会错走fallback，已用相同真实两槽输入复现，r4保留历史且不作为下一轮候选。新host直接编译锁定Mesa mapper核对255种mask／两种声明顺序，并生成1404次／29489字／117956 B连续CP流，11次模拟批次切换和9次guarded ring扩容通过ASan／UBSan。

优化仍保留每图元XR舍入、首次scratch64 GPU初始化、单调CACHE_FLUSH_TS／WAIT_REG_MEM／UCHE与final fence。异步GL、未知图像、其它stage image、写SSBO／atomic、深度或多样本保持原barrier。主机命令流／映射不证明实际A540缓存、像素、原壁纸或速度；完整native验收须逐项核对优化命中及重叠图元原页。

## 原壁纸与显示卡点

[原星点r5](../reproducibility/aegir-retirement-r5-gpu-refused-20261126.json)token `454044d0bb3177b8`已经进入后端call2：buffers2、count4212／ordered1404，停submit后签到超时3次；原REVISE及39.281秒回程保持。固定Mesa的fd_memory_barrier会fd_context_flush，支持继续验证上述提交优化。[ACK后ring sig11栈](../reproducibility/aegir-star-r5-post-ACK-ring-symbols-20261126.json)单列退出期，不归为本LIVE根因。更早大shader超时、primer缺SHA、旧黑PNG和缺scanout的原结果均保留，由[壁纸专题](METAL-REQUEST-OBSERVATION.md)索引。

原SnapshotManager已按准确库／source-map使用独立cache目录，旧目录不改删；原720×1280加载PNG全黑仍是实际失败证据。只读RBYTES／CGBYTES／queue retirement与无损OPNG只观察原返回，不造像素。尚无完整Earth／post／snapshot恢复证据，不强制解除Vista paused／mode或画替代UI。

[原生几何](DISPLAY-GEOMETRY.md)已核对original六行／fitted五行全部38应用、Dock顺序、Folder内容、平直状态栏及真实标签祖先／两处17.5点间距。完整safe area、真人全屏触控、应用启动和光学仍待验；串口合成上滑不代替真人。原scanout仅720×1280／BGR888／stride2160，每靴一次、45或150秒；缺块失败不补发。扫描帧不证明面板亮度、错行、FPS或睡眠。

## 其它外设

| 外设 | 当前实现／实际证据 | 仍待完成 |
| --- | --- | --- |
| WLED／背光 | v731首帧后只读fault0、mask3、duty1989／1989；非零属性／duty后端65535值及epoch／重入／写失败离线通过，service独立ARM64链接 | 实际注册／SPMI写入、亮度／灭屏／唤醒及光学 |
| ADSP／音频 | 实机只stage3固件核验和AP准备；AFE／ADM／ASM、GLINK／FIFO及PCM C接口完成主机和ARM64验证；启动源码审计确认RPM前置及stage4～7最终shutdown | 持续DSP供电／启动／关闭生命周期、endpoint／schema／token回显、Tasha／Tavil选用、实际mapping／cache回调、codec和物理声音 |
| Wi-Fi／蓝牙 | 原DTB和开源路径已核对，进程有启动日志 | 控制器初始化、扫描／连接和真实数据传输 |
| shared event／presentedTime | selectors36／37／38／45仍零输出，presentedTime0 | 端口／mapped page及实际呈现时间未实现；旧草稿不算通过 |

音频当前入口为[C ABI／运行时离线报告](../reproducibility/lilac-pcm-c-abi-offline-20261126.json)：60,624 B／8 B对齐的C接口context内含60,352 B运行时，拥有具体FIFO、原Link及transport。owner提供内核栈外、清零且不搬移的稳定存储，串行驱动；配置和回调表复制，backend contexts与PCM mapping继续保留。构造先纯验证FIFO／PCM／schema／policy和回调，不执行IO；复制的context、重入操作及覆盖PCM／context的输出指针均拒绝。准确epoch／DSP／codec／SMEM readiness、CPU映射／device地址和cache-line边界先验证；输入字节复制及release-to-device回调完成才允许APR排队，成功匹配WRITE_DONE和acquire-from-device回调都完成才复用跨度。四份跨度不能相交；在途／uncertain context拒绝销毁，只有未启动或完整会话及双向GLINK关闭后才能结束对象。真实cache指令／mapping／mailbox／驱动注册仍未连接，未启动DSP或产生物理声音。

WSL／Mac同源十二组ASan／UBSan及六个ARM64对象通过，C11 caller和C++实现独立编译／链接；具体ARM64 C接口只留下正常stack guard导入，没有分配器或未实现FIFO符号。保留原2048环位置／逐字故障／EOS／关闭测试，另核对PCM字节和guard、重叠复制、外来token、缓存交接顺序与IO／cache回调内部过期。真实时钟在receive、poll后、publish后和cache回调后重采样；轮询入口的旧时间不能准入迟到回复或CloseAck。旧仅手动时间的transport接口仍供离线测试，实际运行时始终绑定clock hook。GPU r5源码与包未改。

原session／GLINK适配保证Busy只发同一未发布包、成功publication才开始回复deadline，Accepted／typed等待不延长；控制与WRITE完成必须匹配已发布token／epoch／端口。四WRITE排空、EOS普通回复及RENDERED_EOS都确认，再Close／Unmap／COPP／AFE Stop和双向GLINK关闭后才确认region可释放。细节与历史协议证据由[LILAC-PERIPHERALS](LILAC-PERIPHERALS.md)索引。

[ADSP启动源码审计](../reproducibility/lilac-adsp-boot-source-audit-20261126.json)确认当前cold pilot先要求RPM电压／时钟／带宽；stage4～7成功后也最终PIL shutdown，不能给后续PCM runtime提供持续运行的DSP。真实音频接入须另定义保留的DSP生命周期与当前readiness；本次没有改冻结RPM／SCM或调用PIL，不把源依赖当当前RPM故障／健康证据。

## 正式复现与规则

正式源码、增量、工具、锁和报告只在本仓库。Windows／WSL使用同一正式目录，Mac为`~/Desktop/ios-xperia-xz1c`且旧autobuild保持pause。[BUILD](BUILD.md)给准确源码复现，[OPERATIONS](OPERATIONS.md)给准入与回程，[INDEX](INDEX.md)串技术和历史，[ORGANIZATION](ORGANIZATION.md)维护回收与可恢复stash凭据。所有已验binary仅准入自己的准确组合；HEAD候选不冒充生产UI。SDK／签名变化须新产物实机验证，全新gl5首次启动仍未独立验收。

本轮C接口源码与准确编译报告只在正式仓库维护，WSL与Mac的40份编译输入逐字节一致；提交、Mac正式同步和回收凭据由[ORGANIZATION](ORGANIZATION.md)索引。前轮[运行时同步](../reproducibility/pcm-runtime-formal-git-sync-20261126.json)与原stash继续保留。GPU候选及冻结内核保持。 [最新Mac核验](../reproducibility/adsp-boot-audit-pause-recovery-20261127.json)确认源码审计同步及24份Mesa归档／v731／冻结SweetGPU SHA；发现缺失的旧autobuild pause已恢复，检查时无相关构建进程。

只操作BH905ND69G，fastboot设备命令显式`-s`；COM≥10、VID1209/PID0001且一个worker；PON只0x06，单download／boot、失败不重发。内核GPU底层／allocator／SCM／PON／RPC／VM冻结，SweetGPU.cpp SHA **`aa2c36792a2298b060aa858eabdc039522fcdde3cfdbafd453c5fc6c0683c157`**。gl5／userdata／SD／TA／XFL／校准／备份／救砖输入受保护。

本轮整合前五份入口与原SHA在[原文archive](archive/20261126/pcm-c-abi/original-document-manifest.json)。废弃host产物进入原生回收站，WSL共享build产物走Windows回收站，准确receipt由ORGANIZATION索引；不永久删除或清空Windows／Mac垃圾桶。原失败、准确候选、少量所需raw／proof和受保护输入保留。

[当前非零背光候选](../reproducibility/backlight-nonzero-duty-backend-20261128.json)已接通可选service后端代码，构造不做硬件IO；成功要完整事务／读回／同epoch。缺实际owner／SPMI／注册，brightness0／fade／辅助level仍Unsupported，无面板调光或睡眠实测。kernel GPU／allocator／SCM／PON／RPC／VM冻结，新service未加入启动。

[背光最新逐IO epoch候选](../reproducibility/backlight-duty-per-io-epoch-20261128.json)已补上每次read／write／wait前后readiness／epoch检查；中途变化及时停止后续IO并保留uncertain。38／6／1故障位置、65535请求映射及重入回归通过，独立ARM64链接已验；没有新kernel投递、真实bus回调或光学，brightness0／fade／level保持待实现。GPU候选包及合法新会话待验条件保持。

[WLED真实SPMI依赖](../reproducibility/backlight-spmi-binding-audit-20261128.json)已核对锁定源码：observer样本不能准入write ownership。现有describe只返回映射数量，真实backend尚缺当前APID owner／unpoisoned／bounded callback验证。未重分配owner或改共享SPMI／PON源码；当前新GPU和WLED候选仍待恢复合法实机会话及完整回程条件。

[WLED只读APID状态接口候选](../reproducibility/spmi-wled-lane-snapshot-host-20261128.json)已按锁定SPMI源导出：14组实际状态／API和7组错误结构ASan／UBSan通过，112B结构包含匹配APID、原选择结果、owner原字、poison和读写lane是否已映射。两次观察在现有锁下相同才发布，失败不修改输出；只限定0x3d8／0x3d9，不初始化／映射／改owner或发PMIC命令。候选只加include，生产lilac-current.patch及当前kernel未改；尚未编ARM64、接入当前内核／实际采样、提供epoch／保留write lease或连接背光回调／注册。写入仍须独立验证实际owner和总线回调。

[首帧后WLED lane记录候选](../reproducibility/wled-lane-screen-host-r2-20261128.json)已完成源码及host验证：8组实际生产器、4组完整解码和12类损坏／边界拒绝；只在首帧完成后的本LIVE记录两块状态，不重复查询，getter失败／LIVE结束不补造记录。候选header patch未应用到生产源，实际ARM64／新kernel和原帧字节／真实APID均未验，记录始终声明epoch0／write_lease0。

2026-11-28 的构建阻断见[当时的 Mac 可用性审计](../reproducibility/mac-build-blocker-audit-20261128.json)。旧地址连续连接失败，当时没有可跟踪的远端构建进程。2026-12-01 已恢复 Mac 远程登录，下一次真机前先完成当前 ARM64 构建、源与归档审计及新包准入。Sony 可保持 fastboot 等待。
