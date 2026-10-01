## 当前状态（2026-10-02 凌晨，patchset=0022 已编译验证、待出包上真机）

- **0021 包真机三报**（新日志+截图）：「好了许多，可以流畅加载游戏」——
  但帧通路仍是 CPU 回读（AttachIOSurface FBO status=0x0 失败），
  流畅是 0021 的 Dart 侧改动（pending 不上屏）+ 加载优化的功劳。
- **0022 已修**（针对三报的三点）：
  ① `AttachIOSurface` 补 `MakeCurrent()`——EGL current 是线程私有的，
    attach 跑在 Dart 线程而上下文是启动 worker 建的 → GL 调用全落空 →
    FBO status=0x0。这是 0021 包仍走 CPU 回读的根因。
  ② 游戏内「全屏模式」按钮无效 → `iWindowLayer::SetFullScreenMode`
    原是非虚内联空桩（Form 静态派发打不到），改 virtual +
    `FlutterWindowLayer` 实现 → cover 铺满；`tTVPScreen` 报真实表面
    尺寸（原来恒 2048）；`TVPEnumerateAllDisplayModes` 单表面平台
    返回当前模式（否则全屏候选为空）；运行面板新增「填充」循环按钮
    （信箱/铺满/拉伸，FFI `engine_set_fill_mode` 直达同一全局）。
  ③ 点 exitgame 冻住只剩 BGM → tick 检测 `terminated` → 干净 stop
    + `exit(0)`（LiveContainer 里即退回启动器）；插件 deinit 不再对
    已死 registrar `unregisterTexture`（真机 SIGSEGV 现场）。
  详见 DECISION_LOG §0022。

### 0020/0021 定因存档

- 上一轮：能进游戏、中文正常、点击精准、二指呼菜单 ✓
- **0020 真机日志（19:26/19:27 两局）**：反复「采纳同一出帧尺寸+重建纹理」
  → Bug A（采纳基准误用输入空间）已修。
- **0021 真机日志（20:53 会话）**：无 [won-hang]（非锁死）；`past≈32` 稳态
  = CPU 回读打满主线程 → 看门狗杀；变形闪回=过渡尺寸帧照常上屏。均已修，
  但 IOSurface attach 在真机失败（FBO 0x0）——0022 已补 MakeCurrent。
- 其余已修见 DECISION_LOG §0020/§0021。
- **未验证**：真机尚未跑 0022 包 ⇒ 零拷贝/全屏/exitgame 退出待确认。

**开工第一件事**：`git log --oneline -3` → `./tools/preflight.sh`。

---

## P0 ⛔ 出 0020 真机包 + 验证（当前最高优先）

```bash
./tools/build_engine.sh ios release && bash ./tools/chain_ios.sh
./tools/build_ipa.sh && ./tools/publish.sh
```

**真机验证清单**（新一局日志 + `Documents/engine-runtime.log` 一起看）：
1. 不再出现同一尺寸反复「采纳并重建纹理」连击（0020 已去掉纹理重建）；
2. 打开系统菜单/设置页不再卡死闪退（Bug A 的死亡现场）；
3. 若仍卡死：`engine-runtime.log` 末尾应有 `[won-hang] 主线程卡在 <api>`
   + `窗口CPU增量`（≈0 ⇒ 锁；≈窗口时长 ⇒ 忙等追帧）与
   `[won-trace] ProgressAllTimer 追帧超限` —— 据此二选一继续修；
4. 观察 `[won-trace] ... past=` 是否频繁 >8（慢机追帧压力）。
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
