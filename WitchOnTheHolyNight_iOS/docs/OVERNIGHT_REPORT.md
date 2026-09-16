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
| vcpkg 依赖 | 已装 **106/126**，剩 20 个（含大件 opencv4、libgdiplus）；cairo 曾因下载被对端重置而重试 |
| 引擎本体编译 | 未开始（依赖装完才 configure/build） |
| macOS 壳 | ✅ 已能编译（40.2 MB），**已实跑**：日志落盘、失败页列 6 条候选路径都正常 |
| Dart 测试 | ✅ 41 项通过 |
| 脚本测试 | ✅ 67 项通过 |
| 引擎字体诊断补丁 | ✅ 已应用（`patches/0001-log-font-chain.patch`）且构建脚本会自检产物里是否有 [won-font] |
| iOS 静态库 | ⬜ 未开始（见 §5 的耗时提醒） |

### 夜里真实踩到的三个坑（都已修，供日后参考）

| 现象 | 真因 | 处理 |
|---|---|---|
| 构建在 103/126 自己失败退出 | `gperf` 缺 **autoconf/automake/autoconf-archive**；且 `libtoolize` 不在 PATH（Apple 只提供 `libtool`，Homebrew 的在 `/opt/homebrew/opt/libtool/libexec/gnubin`） | `brew install` 四件套；`build_engine.sh` 加 PATH + 开跑前硬校验；`preflight.sh` 加入体检 |
| 流水线“还在跑”却无进度 | 它在**空等一个已经死掉的构建**，要等到 8 小时超时 | 流水线改为每分钟确认构建进程存活，死了且无产物就重启（限 3 次） |
| cairo 下载反复被重置 | `gitlab.freedesktop.org` 的 curl 56（对端断开），vcpkg 判为“非瞬时错误”不自动重试 | 重跑构建即重试（本次已在下）. 若持续失败，见 §5 的备选方案 |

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
