## 当前状态（2026-10-02 深夜，patchset=0025 已出包待真机验证）

- **0023 包真机结果**：流畅度显著改善、跑到 tick=8400+ ✅；
  但**厚重场景整屏冻结、连 Flutter 设置钮都点不动**——Dart isolate
  本身被堵死（engine_tick 在 Dart 线程持 impl->mutex 跑，引擎内
  glFinish/TJS 长阻塞 → FFI 冻结 → UI 同 isolate 饿死）。
- **0023 迁移事故**：旧 migrator 只拷 game/ 内 49 个松散文件，
  xp3 归档（同级散放）全漏 → 覆盖装 lite 后 `startup.tjs` 缺失；
  `game/模拟器/Kirikiroid2_1.3.9.apk` 垃圾还被拷走。
- **0024 真机结果**：隔离生效但**全界面极度卡顿**——glFinish 在
  ANGLE/Metal 上把命令队列排到 ~2.4s/tick（won-hb 每 5s 只 +2），
  且派发器 cv_done 60ms 等待在同步 FFI 里堵死 Dart isolate（~13Hz）。
- **0025 改动**（卡顿修复）：
  ① glFinish→glFlush 回退（两处）——GPU 排空等待是负优化；
  ② engine_tick 派发改纯 fire-and-forget，返回上一帧 last_result——
    Dart isolate 永不被 FFI 内等待阻塞，UI 全程流畅；
  ③ 追帧超限日志限流（稳态 past≈65 每 tick 刷 warn 的 I/O 去掉）。
- **0024 改动**（结构修复 + 迁移修复）：
  ① engine_tick 挪**独立原生工作线程**，Dart 侧变 60ms 有界派发器；
  ② impl->mutex 全量改**超时 try-lock**（get_frame_desc/read_frame/
    flag/fill_mode/surface_size/destroy/last_error）——引擎再卡
    Dart/UI 不再陪葬，won-hb 照常报相位；
  ③ `WonEglScope`：MakeCurrent/ReleaseCurrent RAII，tick 线程/
    attach/resize 各自取用用完即还；AttachIOSurface 显式归还；
  ④ GameMigrator 把 game/ 同级 .xp3 一并迁到 Documents 根，
    排除 模拟器/apk/exe/.DS_Store 等垃圾；
  ⑤ Resolver 要求候选或父目录 ≥1 个非零 xp3 才命中（残缺目录
    不再伪装完整）；build_ipa/build_app 同步排除垃圾。
- 详见 DECISION_LOG §0024。

### 0020~0023 定因存档

- 0020：采纳基准错位（输入空间当基准）→ 修。
- 0021：CPU 回读打满主线程 past≈32 → 零拷贝通路打开。
- 0022：attach FBO 0x0（Dart 线程无 GL 上下文）→ MakeCurrent 修复，
  零拷贝真机打通；全屏/cover/exitgame 落地。
- 0023：fire-and-forget notify + [won-hb] 心跳 + glFinish；
  真机证流畅度改善但重场景仍冻（Dart isolate 堵死）。

**开工第一件事**：`git log --oneline -3` → `./tools/preflight.sh`。

---

## P0 ⛔ 0025 真机验证（当前最高优先）

```bash
./tools/build_engine.sh ios release && bash ./tools/chain_ios.sh
./tools/build_ipa.sh && ./tools/publish.sh
```

**真机验证清单**（两份日志一起看）：
1. `帧通路=IOSURFACE 零拷贝` 在；厚重场景跑到终局不冻结，
   **且冻结假象出现时右上角设置钮仍可点**（0024 的隔离目标）；
2. 迁移链路：装全量 → 「迁移到 Documents」→ 覆盖装 lite →
   直接启动成功（startup.tjs 来自同级 xp3）；
   Documents/game 里**没有** 模拟器/*.apk/*.exe；
3. 若仍冻结，`[won-hb] alive tick=N (+Δ) api=X` 判读：
   - tick 停 + api=engine_tick(worker) ⇒ 引擎内卡死——但 UI 应仍活
     （隔离生效的话），看 CPU 增量≈0 则 glFinish/锁，≈窗口则忙等；
   - tick 涨 + debug 停 ⇒ Dart 死（0024 后理论上不可能，出现即新 bug）；
   - tick 涨 + `notifyFrameAvailable 积压` 涨 ⇒ 合成器死 → 双缓冲；
4. exitgame 干净退回；「填充：铺满」消黑边。
5. 日志回收：`./tools/publish.sh --pull`。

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
