# 下一步正式待办（重启后从这里开工）

> 作者：Qoder（AI 协作）；需求方：ciscohe
> 变更：应"重启前写 plan"的要求创建。**本文件是下一轮开工的唯一入口。**
> 背景文档：`docs/HANDOVER_FONT_INPUT.md`（状态与踩坑）、两轮 Subagent 复核报告（见下文引用）。
> 验收标准：**iOS 为准**（macOS 只做"能否启动/能否编译"的冒烟）。

---

## 当前状态（重启后先复核这三点）

- iOS 真机**能进游戏、中文正常、点击精准、二指呼出菜单** ✓
- **未解决**：① 切场景/新对话**偶发花屏**；② 进某个场景**完全卡死**（UI 也点不动、BGM 仍响）；③ **文字底部被遮一点点**
- 最近提交：`WitchOnTheHolyNight_iOS: 【必须落库】输入空间真锁死 + 导出几何同源 + iOS 弹框守卫(0016) + 运行时日志门控(0017)`

**开工第一件事**：`git log --oneline -3` 确认上面这条在；再跑 `./tools/preflight.sh` 体检。

---

## P0-1 ⛔ 让引擎自己写盘 + 主线程看门狗（**唯一能诊断卡死的办法**）

**为什么必须做**：两次复核都指向同一结论 —— 卡死时**主线程被同步 FFI 顶住**（`sample` 栈：
`Dart_HandleMessage → TJS 脚本 → std::mutex → __psynch_mutexwait`，CPU 97%），
**任何 Dart 侧取证（含 patch 0017 + drain）都不会被执行** ⇒ 必须让 **C++ 侧独立线程写文件**。

改动点（`_ref/KrKr2-Next/bridge/engine_api/src/engine_api.cpp`）：
1. 运行期 **file sink**：`<Documents>/engine-runtime.log`，挂在 core/tjs2/plugin 三个 logger 上，
   `spdlog::flush_on(spdlog::level::trace)`（保证卡死前最后几行已落盘）。
2. **当前 API 标记**（RAII）：`g_main_api` + `g_main_api_since_ms`，覆盖 `engine_tick` 等公开 API。
3. **看门狗线程**（`engine_create` 起、`engine_destroy` 退出；只读原子量、**不碰** `impl->mutex`）：
   每秒检查"主线程卡在哪个 API 多久了"，超 3s 就写 `[won-hang] …`，并附主线程 CPU 时间增量。
4. `_ref/KrKr2-Next/cpp/core/utils/win32/TVPTimer.cpp:109` 打印
   `[won-trace] ProgressAllTimer past={}`（>8 才打）。

**判据（下次卡死后看 `engine-runtime.log` 末尾）**：
- 只有 `→ Run() 开始` 没有 `Run() 完成` ⇒ 堵点在 TJS/计时器链路（排除 Dart/回读/GL）
- `past` **>100 且递增** ⇒ **(b) 追帧正反馈**（`ProgressAllTimer` 无上限保护，而 `tTVPTimerThread` 有 40 上限）
- `[won-hang] … 主线程CPU增量≈0` ⇒ **(c) 锁/条件变量**；`≈卡片时长` ⇒ (a)/(b)
- 出现 `[won-modal]`/`[won-exception]` ⇒ 回到异常路

**顺带**：`engine_controller.dart` 的 tick 心跳从每 600 帧改成每 120 帧；并在末尾补 `_drainEngineLogs('runtime')`
（仅提升非卡死期可观测性，不是卡死修复）。

---

## P0-2 ⛔ `TVPShowSimpleInputBox` 同类死锁源（patch 0016 未覆盖）

`_ref/KrKr2-Next/cpp/core/environ/apple/ios/platform.mm:403` 仍是
`dispatch_semaphore_wait(sem, DISPATCH_TIME_FOREVER)`，而 signal 只在 UIAlertAction 里。
照 patch 0016 的做法，在函数开头加 `if (TVPHostSuppressProcessExit) { 只记日志; return 0; }`。
（存档命名/输入框场景会走到它。）

---

## P1-1 文字底部被遮（降部补偿，patch 0018）

**机制**：DroidSansFallback 的 `ascender+descender ≈ 1.17em`，而版面按 `config.tjs` 的
`defaultFontSize = 26` 裁切 ⇒ 字形下缘超出约 4px 被切。

**修法（引擎侧，2 行，**必须两处同改**否则文字错位）**：
`_ref/KrKr2-Next/cpp/core/visual/FreeType.cpp:498` 与 `:547` 的 baseline 计算里减去 `kWonDescenderPad`（先试 2px）。
**验证**：导出帧 `Documents/frames/*.bmp` → `sips -s format png x.bmp --out y.png` 后肉眼看带降部的字（が/ぎ/ざ/ぱ）不再被切。

---

## P1-2 构建戳（以后一眼确认包里有啥）

- C++：`spdlog::info("[won-build] patchset=0018 api=…")`（0017 只改门控、没有新字符串，`strings` 查不到）
- Dart：`DLog.init` 横幅加 `BUILD=<stamp>`，由 `tools/build_ipa.sh` 用
  `--dart-define=BUILD_STAMP=$(git rev-parse --short HEAD)-$(date +%y%m%d%H%M)` 注入
- 校验命令（**注意：C++ 是 UTF-8，Dart AOT 是 UTF-16LE，用 `strings` 查中文一定漏**）：
  ```bash
  strings -a Payload/Runner.app/Frameworks/Runner.framework/Runner | grep -a "won-build\|won-modal\|已加载游戏偏好"
  strings -a -e l Payload/Runner.app/Frameworks/App.framework/App | grep -a "输入空间保持\|已同步输入坐标空间"
  ```

---

## P1-3 纹理只用一个 id（去掉 19 次重建）

原生 `EngineHostTexture.updateFrame` **自己会在尺寸变化时重建 CVPixelBuffer**，
Dart 侧 `createTexture/disposeTexture` 轮换毫无必要，还引入"旧 id 仍被光栅线程引用"的花屏窗口。
改成：全程单纹理 id，尺寸变化只改显示框（`frameWidth/frameHeight`）与上传几何。

---

## P2 其它（来自两轮复核，按序做）

1. `engine_api.cpp:1301-1308`：`engine_tick` 仍在**伪造全 0 帧**（patch 0015 打在了无关分支）→ 改为不置 `ready`、不增 `serial`
2. `engine_ffi.dart:328/338`：每帧 `calloc(8MB)` + `fromList(8MB)` → 复用 module 级缓冲
3. `main.dart` 手势：多指时**不发左键**（现在双指会先发 1~2 次左键）、`onPointerCancel` 补发 up、`_currentButton` 按 pointer 存 Map
4. `engine_controller.dart` `resume()` 重置 `_tickInFlight`（否则可能永久定格且无日志）
5. `debug_log.dart`：按行前缀分流级别（现在引擎的 `[core] [error]` 被降级成 info，"ERROR 0 条"是假象）
6. **M4 补丁沉淀**（一定要做）：把 `_ref/KrKr2-Next` 工作区改动导出为 `patches/0011~0018`，
   删除已被推翻的 `0010`，更新 `patches/README.md`，并让 `build_engine.sh` 做**全量校验**（现在只兜底 0006/0008/0009）
7. `publish.sh` 支持"钉住回退版本"（上次自动清理把用户想留的 36/37 删掉了）

---

## 结构性根治（**等 P0-1 数据出来再动** ✗）

卡死若是 (c) 锁：第一个实验是**把 `Application->Run()` 挪出 `impl->mutex` 覆盖范围**。
若要彻底解耦，推荐复核报告给的**方案 B**：引擎自驱线程（所有 API 同线程，满足 `ValidateHandleThreadLocked`）
+ Dart 侧只"取最新帧"。**注意**：方案 A（裸迁 Isolate）风险更高（EGL 上下文、弹框路径、验证更复杂）。

---

## 常用命令（断点续跑）

```bash
./tools/preflight.sh
./tools/build_engine.sh macos release        # 改引擎后先做**编译校验**（不跑）
./tools/build_engine.sh ios release && bash ./tools/chain_ios.sh
./tools/publish.sh                           # 自动探测飞牛目录 + 清旧包
./tools/smoke_case_sensitive.sh              # 大小写敏感冒烟（等价 iOS 失效条件）
```
