# 无人值守记录 · 2026-09-16 夜 → 09-17 晨

> 读者是明早的自己。重点是：**做到哪了、日志怎么读、下一步做什么**。
> 更详细的技术依据在 [`P0_PROBE_REPORT.md`](P0_PROBE_REPORT.md) 与 [`DECISION_LOG.md`](DECISION_LOG.md)。

---

## 1. 今晚在做什么（一句话）

引擎（KrKr2-Next）的 **vcpkg 依赖编译**在跑（126 个包），我在等它的同时把
「无截图也能判定状态」的日志证据补到最强，并按代码审查修掉真缺陷。

---

## 2. 当前状态（离开时的快照）

| 项 | 状态 |
|---|---|
| **macOS 端到端** | ✅ **跑通了，中文正常出字**（证据帧：`docs/evidence_chinese_renders.png`） |
| vcpkg 依赖 | ✅ 126/126（macOS arm64-osx） |
| 引擎本体 | ✅ `libengine_api.dylib` 71.5 MB（含字体诊断补丁 ✓） |
| macOS 壳 | ✅ 编译 + 实跑：启动状态=成功、帧号在走、CPU 80%+ |
| Dart 测试 | ✅ 45 项通过 |
| 脚本测试 | ✅ 67 项通过（+ 新增 verify_ipa 共 71） |
| 引擎补丁 | ✅ 6 个（字体日志 / 跳 Live2D / 异常可见 / 建目录不致命 / 可写路径 / vcpkg iOS 交叉编译） |
| iOS 引擎 | ⏳ 夜里跑到 **95/126** 后**电脑关机中断**；已续跑（可续跑，已装的不重编） |

### 关机重启后的一个健壮性修复（顺手做掉）

早上发现自动恢复的那个 App 实例日志里有：
```
引擎出帧尺寸 24x24 与请求的 1600x900 不同，已以其为准
引擎出帧尺寸 1600x900 与请求的 24x24 不同，已以其为准   ← 反复横跳
```
即引擎过渡态短暂报过 24x24，而我们“照单全收”了 ✗ —— 尺寸会反复横跳，
还会把垃圾帧传上去、并把输入坐标基准带偏。
→ 已加可信度过滤：**小于 320x240 的出帧尺寸当作过渡态，跳过该帧**（并留日志痕迹），
已补 1 项测试（共 46 项）。

### 决定性证据（无需截图权限就能拿到画面）

引擎的帧数据本来经过我们手里（CPU 回读），所以新增了 **帧导出**：`frame_dump.dart` 把帧写成
零依赖的 BMP（首帧 + 之后每 5 秒一张，用 tick 号命名），需要时用 `sips` 转 PNG 即可。
这解决了两个真实困境：**没屏幕录制权限**、**iOS/LiveContainer 没有可见窗口**。

导出后看到（`docs/evidence_chinese_renders.png`）：
> 「成为这孩子的影子，是在8年前的冬天。」 —— 中文正常渲染，背景立绘/黑边都对

**重要附带发现**：中文是用**系统 CJK 字体**渲染的（`[won-font] default font name` 显示为
“冬青黑体简体中文 W3”，日志里因编码问题显示为乱码）。也就是说：
- macOS 上**系统字体就够**，不需要引擎补丁；
- iOS 上对应的苹方（PingFang SC）应该同理，我们放的 DroidSansFallback 是额外保险；
- 但它**没有被采用**（`[won-font]` 里没有 Droid Sans Fallback）—— 不阻塞，但值得日后查一下
  （可能是 `default_font` 期望“字体名”而非“路径”）。

### 夜里真实踩到的坑（都已修，供日后参考）

| 现象 | 真因 | 处理 |
|---|---|---|
| 构建在 103/126 自己失败退出 | `gperf` 缺 **autoconf/automake/autoconf-archive**；且 `libtoolize` 不在 PATH（Apple 只提供 `libtool`） | `brew install` 四件套；`build_engine.sh` 加 PATH + 开跑前硬校验；`preflight.sh` 加入体检 |
| 配置报 `No SOURCES given to target: CubismFramework` | Live2D Cubism 是**专有 SDK**，仓库只带一个头文件；本作不用 Live2D | 补丁 0002：SDK 不完整时跳过该插件 + 空实现补上被引用的两个符号 |
| ninja 第一步就失败 `require bison 3.8.2` | `/usr/bin/bison` 是 Apple 自带的 **2.3**；Homebrew 的 bison 是 keg-only | `brew install bison` + PATH + 显式 `-DBISON_EXECUTABLE`（缓存里存了旧路径） |
| 流水线“还在跑”却无进度 | 它在**空等一个已经死掉的构建**；且存活判据漏了 ninja 阶段 | 抽成 `builder_alive()` 统一判据（含 build_engine.sh/ninja） |
| cairo 下载反复被重置 | `gitlab.freedesktop.org` 的 curl 56，vcpkg 判为非瞬时错误不重试 | 重跑构建即重试（本次已成功） |
| iOS 构建在 libiconv 上**卡死**（CPU 0%、日志 10 分钟不动） | vcpkg 的 `vcpkg_configure_make.cmake:388` 对**所有 Apple 目标**硬编码 `--host=<arch>-apple-darwin`，iOS 也用了 `-darwin` → autotools 认为不是交叉编译 → 去**运行** iOS 目标的 conftest → 卡在 `_dyld_start` | 补丁 0006（改 vcpkg 脚本：iOS 用 `-apple-ios`）；`build_engine.sh` 里加幂等兜底（重拉 vcpkg 后自动重打） |

> 排查手法：`sample` 抓线程栈看到进程树 `configure → configure → ./conftest`，
> 再用 `file` 确认 conftest 是「Mach-O arm64 但目标是 iOS」；
> 卡住的那一行是 libiconv 的 `checking for an english Unicode locale...`。
> **经验：判断构建是否卡住要看进程与 per-port 目录，外层日志在单个包编译期间本来就不更新。**


---

## 3.5 端到端跑通之路：四个真根因（今晚最有价值的部分）

引擎库在 01:10 编出来（71.5 MB）。随后**启动一直失败**，靠日志 + `sample` 抓线程栈逐个破案：

### 根因 1：启动失败想弹框 → 与宿主主线程死锁（补丁 0003）

`sample` 抓到的阻塞栈：
```
OpenGameCore → StartApplication → ShowException → TVPShowSimpleMessageBox
  → dispatch_sync(main_queue) → __DISPATCH_WAIT_FOR_QUEUE__ → __ulock_wait
```
引擎在 **worker 线程**里启动失败要弹 NSAlert，而弹框同步等主队列；宿主占着主线程 → 互等卡死（CPU 0%、日志不再增长）。危害是双重的：不仅卡死，**异常文本也随之丢掉**（对话框没显示出来、日志里也没有）。

→ 补丁 0003：托管模式（`TVPHostSuppressProcessExit`）下只记日志不弹框 + `ShowException` 先打日志。效果立竿见影，第一行就透了病因：
```
[won-exception] 启动/运行异常：Cannot find storage startup.tjs
```

### 根因 2：XP3 一个都没挂载（**资源布局**，非引擎 bug）

错字“找不到 startup.tjs”的真因是 `data.xp3` 没被挂载。引擎 `core/base/impl/StorageImpl.cpp:1523-1545` 写明：`AutoMountXP3` 只扫**工程目录的父目录**里的 `*.xp3`，并跳过与工程目录同名的归档。而我们的（也是所有人自然的）放法是 xp3 全在工程目录**里面** ✗。

→ 修法有两层：
- `build_app.sh` / `build_ipa.sh`：布局改为 `…/game/`（松散脚本/字体/偏好）+ `…/*.xp3`（**同级**）；`verify_ipa.sh` / `build_ipa.sh` 自检同步。
- `game_root.dart` 新增 `prepareEngineRoot()`：若用户的资源是“一个文件夹装着 xp3”（放 Documents 的自然情形），就建一个**符号链接垫片**（不搬 1 GiB 文件）：`staging/project → 工程目录` + `staging/*.xp3 → 各归档`，把 `staging/project` 交给引擎。已补 2 项测试。

### 根因 3：建目录被沙箱拒绝 → 异常中止启动（补丁 0004）

过了前两关后，引擎已能读到 `data.xp3` 里的脚本（`initialize.tjs` / `storages.tjs` 都出来了）。新报错：
```
filesystem error: in create_directories: Operation not permitted
@line(82) storages.tjs   ← KAGLoadScript
```
即游戏脚本要建 `System.dataPath + "patches/"`（放 *.xp3 补丁的**可选**目录），而 `System.dataPath` = `TVPDataPath` 落在 **App 包内（只读）**；fstat 插件的 `createDirectory` 直接 `fs::create_directories` **不捕异常** → 异常冒到 KAG → 启动中止。

→ 补丁 0004：`createDirectory` / `createDirectoryNoNormalize` 建不出目录时只记录、返回 false（脚本本就是 `if(!isExistentDirectory(...)) createDirectory(...)`，容忍 false）。

### 待验证：存档路径也得可写（下一关，候选）

`System.personalPath` / `System.appDataPath` 在 `SystemImpl.cpp:354/379` 的 `#if 0` 之后都退化为 `TVPGetAppPath()`（= 工程目录的父目录，包内只读）。补丁 0004 能让启动不再被打断，但**存档很可能还会撞同一面墙**。若日志出现写存档失败，就在托管模式下把这两个路径改指到容器可写目录（与 0004 同一思路：先记录、不致命）。

**编译是否卡住怎么判断**（今晚已验证过一轮，结论是没卡）：

```bash
# 看安装计数是否在动 + 日志是否有新行 + 有没有进程在占 CPU
grep -oE '^Installing [0-9]+/126' work/logs/build_macos_outer.log | tail -1
tail -3 work/logs/build_macos_outer.log
ps aux | grep -E '[c]lang|[n]inja' | awk '{print $3"%", $11}' | head -3
```
`gettext` / `opencv4` 这类包在 configure 阶段会**几分钟不打印新行**，
此时 `du` 体积也可能不涨 —— 只要计数在推进、或有 clang/configure 在吃 CPU，就是正常。

若真的连续 >15 分钟无任何变化（计数不动 + 无 CPU + 无新日志），重跑即可续跑：
```bash
./tools/build_engine.sh macos release      # 已编好的包不会重编
```

---

## 3. 今晚做了什么（按价值排序）

### 3.1 让「中文是否走对字体」在无截图时也能判断（关键）

`patches/0001-log-font-chain.patch`：在引擎 `FontImpl.cpp` 里加三行诊断日志，
打印枚举到的字体数量、前 8 个字体名、以及**最终默认字体名**。

**明早请这样读**（两个坑已写进补丁注释）：

```
[won-font] enumerated font count = N
[won-font] enumerated[0] = ...
[won-font] default font name = Droid Sans Fallback     ← 只看这一行！
```

- `default font name = Droid Sans Fallback` → 我们的 `default_font` 生效了，
  中文走的是我们放的 CJK 字体 ✅（这时若屏幕仍方框，才是别的问题）
- 是 `Hiragino...`/`PingFang...` → 说明 `default_font` 没生效，要查
  `Kirikiroid2Preference.xml` 的路径/内容 ⚠️
- **整段 `[won-font]` 都不在日志里** → **先不要怀疑字体配置**。引擎的 spdlog 只在
  启动窗口内（`g_runtime_startup_active`）才进可读队列，窗口外的输出会被丢弃。
  此时先看「首帧」有没有出现，字体链另找办法确认。

> ⚠️ 代码审查发现并已修正的一个坑：这段日志最初用 `TVPGetAllFontList().size()`
> 统计数量，而该函数的循环以 `GetLast()` 作哨兵会**漏掉最后一个元素**，默认字体
> 恰好就是被漏掉的那个 → 成功时会打印 `count = 0`（极易误导）。现已改用
> `TVPFontNames.GetCount()`，且整段移到函数末尾以报**最终状态**。

### 3.2 「画面是不是活的」—— 无截图时唯一能自动断言的证据

`app/lib/engine_controller.dart` 新增：

| 日志 | 含义 |
|---|---|
| `【首帧】第 N 次 tick / 启动后 Xms 首次上屏（方式=… 通路=… 分辨率=… 帧号=…）` | 渲染真的跑起来了（只记一条，重载会重置） |
| `自看门狗武装起 60 秒内没有新帧（tick=… 通路=…）` | 引擎起来了但**没有画面** —— 与「一切正常」区分开 |
| `本次运行小结：时长 … tick=… 通路=… 首帧=已出现/未出现` | 退出时回顾 |

判读提醒：**首帧看门狗文案里已写明「刚启动/正在加载资源时属正常」**。
本作资源 1.04 GiB，启动成功后第一次真正绘制可能还要几十秒，所以阈值定在 60 秒
（原来 25 秒会在正常场景下误报）。

### 3.3 按代码审查修掉的真缺陷

| 级别 | 问题 | 修法 |
|---|---|---|
| High | 字体补丁用错计数函数 → 成功时打印 `count=0` | 改用 `GetCount()` + 移到末尾 |
| High(待实测) | `[won-font]` 可能因启动窗口关闭被丢弃 | 已在补丁注释写明判读方式，见 §3.1 |
| Medium | `stop()` 取消不了在途 tick → 旧引擎的帧会被记成新会话「首帧」 | 加会话代际号，每个 await 后校验 |
| Medium | 挂起（pause）时看门狗仍武装 → 恢复瞬间可能补发假警报 | pause 时一并取消看门狗 |
| Medium | 「重新加载」按钮必然失败（引擎不支持同进程重开） | 改为明确告知（见 §3.4） |
| Medium | IOSurface 降级有**两处纹理泄漏**（字段不全 / attach 抛异常） | 统一用 orphan 纹理回收 |
| Medium | 备份脚本在「无改动」分支把推送失败静默吞掉 | 显式报错并返回非 0 |
| Low | 首帧日志在 IOSurface 通路帧号恒为 `null`、且跨会话不重置 | 会话开始时重置 |
| Low | 冒烟脚本的「打开游戏目录」断言可被引擎自己的日志满足（假通过） | 断言改为带 `返回=0 OK` |
| Low | `--app` 缺值会以 unbound variable 崩掉 | 补参数守卫 |
| Low | tick 抛异常会永久停摆、只有一条日志 | 前 5 次重试 + 停摆后再武装看门狗 |

新增测试 3 项（纹理回收 2 项 + tick 重试 1 项），总计 41 项全通过。

### 3.4 一个重要的行为纠正：「重新加载」在进程内做不到

实测引擎源码：`g_runtime_started_once` 只在启动时置 true，`engine_destroy()`
**不复位**，于是第二次 `engine_open_game_async` 直接返回
`NOT_SUPPORTED: runtime restart is not supported yet; restart process to open another game`。

以前这里真的走 stop→start，结果是「打开失败 → 等启动状态 30 秒超时 → 报『引擎启动失败』」，
而真因只在前一行日志里（典型错诊）。现在按钮改为「重开说明」，直接把原因写在面板上：
**需要彻底退出 App（后台任务列表划掉）后重新打开**。

---

## 4. 明早要做的三件事

1. **看编译结果**：`tail -30 work/logs/build_macos_outer.log`
   - 成功 → 直接进第 2 步；失败 → 日志里会有 `error:` 与 port 名，多半是某个包的
     工具缺失（参考今晚踩的 `pkg-config`），修复后重跑 `./tools/build_engine.sh macos release`
2. **装好 macOS App 并冒烟**（资源随包）：
   ```bash
   ./tools/build_app.sh macos --with-game     # 约 1 GiB 拷贝
   ./tools/smoke_macos.sh --wait 90           # 自动断言 + 截图
   ```
   然后看 `dist/smoke/macos_smoke.png`：
   - **中文正常** → 直接进 iOS 构建；若 `[won-font]` 也确认了 Droid Sans Fallback，
     说明「CJK 字体 + default_font」方案成立，**不需要**引擎补丁 0002
   - **方框** → 对照 `[won-font]` 那行判断：是字体没被采用（改配置），
     还是被采用了但没字形（换字体/查 .tft 与 mapPrerenderedFont 的交互）
3. **（可选）决定是否启动 iOS 引擎构建** —— 见下面的耗时提醒。

---

## 5. 重要提醒：iOS 构建要再编一遍全部依赖

iOS 用的是**另一个 vcpkg triplet**（`arm64-ios`），与 macOS（`arm64-osx`）的
二进制**不共用**（vcpkg 按 triplet 隔离）。所以 `./tools/build_engine.sh ios` 会把
126 个包**再编一遍**，是又一次数小时量级的构建（源码下载可复用 `_ref/vcpkg/downloads`，
编译时间不能复用）。

建议：**先在 macOS 上确认「中文出字」这一步过了**，再启动 iOS 构建 ——
否则万一字体方案要改，iOS 那边白编一遍。

---

## 6. 备份与流程

- 今晚所有改动都已通过 `tools/git_checkpoint.sh` 提交并推送到 `origin/main`
  （该脚本**只 add 本工程目录**，并有「暂存区出现外来文件就拒绝提交」的保护）。
- 无人值守期间的备份约定：每个有意义的小结都提交一次，不攒大提交。
- 若推送失败（网络/凭证），脚本会**非 0 退出并打印提示**，不会静默吞掉。

## 7. 待你决定

- **截图**：明早重启 Qoder 后（录屏权限生效）我立刻跑 `smoke_macos.sh` 出图；
  若你不想重启，也可以自己看一眼游戏窗口里中文是否正常 —— 其余断言我已自动化。
- **iOS 构建时机**：见 §5，建议等 macOS 那步验收完再开。
