## 当前状态（2026-10-02 晚，patchset=0023 已编译验证、待出包上真机）

- **0022 包真机结果（22:25 会话）**：零拷贝通了 ✅
  `AttachIOSurface: success (id=403, 2556x1179, fbo=2, tex=36)`、
  `帧通路=IOSURFACE 零拷贝`、加载流畅。但**跑到第 2~3 场景卡死只剩 BGM**：
  日志恰好停在 `@trans rule=crossfade time=2000 nowait=1`（22:25:38.983），
  之后双日志同时中断，**无 [won-hang]** → 单个 FFI API 没卡 >3s。
  tick 600→1200 存活 11s，debug 日志与 runtime 日志同时静默 ⇒
  嫌疑集中到 **Dart↔平台线程的上屏链**（每帧 await `notifyFrameAvailable`
  走 MethodChannel，平台线程若被合成器/GPU 拖死 → `_tickInFlight` 永久
  为真 → tick 循环假死；BGM 是独立音频线程所以照响）。
- **0023 改动**（针对该冻结，取证+疏解双管齐下）：
  ① `notifyFrameAvailable` 改 **fire-and-forget**：发出即走、不 await
    回执；回执里测耗时（>300ms 告警）与积压计数（>60/每300 告警
    「上屏链已堵」）。彻底去掉 Dart 每帧等平台线程的同步点。
  ② 帧看门狗改为**回执到达才重武装**：回执停了 5s 内 debug 日志留
    「无新帧」；CPU 回读路同样补上重武装。
  ③ 原生 `[won-hb]` 心跳：watchdog 线程每 5s 写
    `alive tick=N (+Δ) api=<name>`——下次冻结后看 tick 是否还涨、
    卡在哪个 api，一锤定音区分 engine_tick 死/Dart 死/平台线程死。
  ④ `engine_pause/resume/destroy` 也挂 `WonApiScope`（拆卸期可观测）。
  ⑤ iosurface/pbuffer 路 `glFlush→glFinish`（engine_api + ui_stubs）：
    写完先等 GPU 完成再交 Flutter 合成，消除 ANGLE/Metal 与 Flutter
    raster 对同一 IOSurface 的读写竞争；**若新日志显示 [won-hang] api=
    engine_tick 且 CPU 增量≈0，就是 glFinish 在 Metal 侧互等 → 退回
    glFlush 并改双缓冲**。
- 详见 DECISION_LOG §0023。

### 0020/0021/0022 定因存档

- 上一轮：能进游戏、中文正常、点击精准、二指呼菜单 ✓
- **0020 真机日志（19:26/19:27 两局）**：反复「采纳同一出帧尺寸+重建纹理」
  → Bug A（采纳基准误用输入空间）已修。
- **0021 真机日志（20:53 会话）**：无 [won-hang]（非锁死）；`past≈32` 稳态
  = CPU 回读打满主线程 → 看门狗杀；变形闪回=过渡尺寸帧照常上屏。均已修，
  但 IOSurface attach 在真机失败（FBO 0x0）。
- **0022 修复实证**：attach 补 `MakeCurrent()` 后零拷贝真机打通；全屏/
  cover/exitgame 同步落地（0022 三报已修，见 DECISION_LOG §0022）。
- **未验证**：真机尚未跑 0023 包 ⇒ 冻结是否由 fire-and-forget+glFinish
  解开、或 [won-hb] 给出新定位，待确认。

**开工第一件事**：`git log --oneline -3` → `./tools/preflight.sh`。

---

## P0 ⛔ 出 0023 真机包 + 验证（当前最高优先）

```bash
./tools/build_engine.sh ios release && bash ./tools/chain_ios.sh
./tools/build_ipa.sh && ./tools/publish.sh
```

**真机验证清单**（新一局日志 + `Documents/engine-runtime.log` 一起看）：
1. `帧通路=IOSURFACE 零拷贝` 仍在；跑到第 3+ 场景不冻结；
2. 若仍冻结，看 runtime 日志末尾的 `[won-hb] alive tick=N (+Δ) api=X`：
   - tick 不再涨 + api=engine_tick ⇒ 引擎内卡死（CPU 增量≈0=锁/GPU 等，
     ≈窗口时长=忙等；glFinish 是头号嫌疑，退 glFlush/双缓冲）；
   - tick 还在涨但 debug 日志停 ⇒ Dart isolate 死（看 debug 末尾异常）；
   - tick 涨 + debug 里 `notifyFrameAvailable 积压` 涨 ⇒ 平台线程/合成器死；
3. debug 日志找 `运行中 5s 无新帧上屏` / `notifyFrameAvailable 耗时` /
   `积压` 字样定位上屏链堵点；
4. exitgame 应干净退回 LiveContainer；面板「填充：铺满」消黑边。
5. 用户若再把日志放飞牛夹，`./tools/publish.sh --pull` 拉回。

**残留嫌疑（按嫌疑度排序，验证后再动）**：
- iOS CPU 回读通路的原生 `EngineHostTexture.updateFrame` 尺寸切换是否
  线程安全（新机制下尺寸变时只 resize，不再换 id——若原生实现不
  resize 会花屏/越界，先看代码再验证）；
- `Application->Run()` 在 `impl->mutex` 内执行——若 0020 包仍卡死且
  `[won-hang]` 显示卡在 tick 内锁等待，下一个实验是把 Run() 挪出锁
  （PLAN 原「结构性根治」一节）。

---

## P1-1 文字底部被遮（降部补偿，patch 0018）

机制：DroidSansFallback `ascender+descender ≈ 1.17em`，版面按
`defaultFontSize = 26` 裁切 ⇒ 字形下缘约 4px 被切。
FreeType.cpp 两处 baseline 已减 `kWonDescenderPad`（2px）。
**验证**：`Documents/frames/*.bmp` → `sips -s format png` 看 が/ぎ/ざ/ぱ 下缘。

## P1-2 构建戳（已落地 ✅，下次出包自带）

- C++：`[won-build] patchset=0020`（sink 挂载后输出；HOME 缺失有告警）。
- Dart：`WON_BUILD_STAMP=<git短哈希>-<yymmddHHMM>` 由 `build_app.sh ios`
  经 `DART_DEFINES`(base64) 注入 → `String.fromEnvironment('WON_BUILD_STAMP')`
  → 启动日志 `BUILD=...`。**已二进制验证**：AOT 快照里查到 `37901e8b-2610012029`。
- 校验（注意：C++ 是 UTF-8；Dart AOT 里 ASCII 单字节存储、中文才是 UTF-16LE；
  macOS 自带 `strings` **没有 `-e` 选项**，查中文用 python）：
  ```bash
  strings -a Payload/Runner.app/Frameworks/flutter_engine_bridge.framework/flutter_engine_bridge | grep -a "won-build\|patchset=\|won-hang"
  strings -a Payload/Runner.app/Frameworks/App.framework/App | grep -a "BUILD=\|WON_BUILD"
  python3 -c "d=open('Payload/Runner.app/Frameworks/App.framework/App','rb').read(); print(d.count('启动流程开始'.encode('utf-16-le')))"
  ```

## P2 残留

- 会话 1（19:22）曾出现「资源未找到 → 失败页 → restart 不支持」——
  资源目录解析在**首次启动**有失败路径，0020 未动这块；若再现需查
  LiveContainer 资源部署时序。
- （已完成）`publish.sh` 钉住回退版本：`dist/.keep` 每行一个版本号，
  见 `dist/.keep.example`；Dart BUILD_STAMP 见 P1-2。

---

## 已完成的 P0/P1/P2（详见 DECISION_LOG）

| 项 | 状态 |
|---|---|
| Bug A 尺寸采纳基准错位 + 纹理重建循环 | ✅ 0020 |
| ProgressAllTimer 追帧 40-cap | ✅ 0020 |
| [won-hang] 看门狗线程 | ✅ 0020 |
| engine_tick 伪造全 0 帧 | ✅ 0020（删） |
| readFrameRgba 每帧 8MB calloc/free | ✅ 0020（复用缓冲） |
| 手势：双指误发左键/cancel 不补 up/button 按 pointer | ✅ 0020 |
| resume() `_tickInFlight` 复位 / tick 周期 drain / DLog 分流 | ✅ 0020 |
| engine-runtime.log 镜像到 App Documents | ✅ 0020 |
| patchset=0020 + HOME 告警 + API 相位标记推广 | ✅ 0020 |
| **M4 补丁沉淀**（0011~0020 合集 + vcpkg 补丁归位） | ✅ 0011-bundle + patches/vcpkg/ |
| fetch_engine.sh 对 vcpkg 补丁会 die 的隐患 | ✅（vcpkg 补丁移入子目录） |

---

## 常用命令（断点续跑）

```bash
./tools/preflight.sh
./tools/build_engine.sh macos release        # 改引擎后先做**编译校验**（不跑）
./tools/build_engine.sh ios release && bash ./tools/chain_ios.sh
./tools/build_ipa.sh && ./tools/publish.sh   # 出包 + 发飞牛夹
./tools/smoke_case_sensitive.sh              # 大小写敏感冒烟（等价 iOS 失效条件）
```
