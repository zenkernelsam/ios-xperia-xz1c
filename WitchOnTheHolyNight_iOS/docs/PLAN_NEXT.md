# 下一步正式待办（重启后从这里开工）

> 作者：Qoder（AI 协作）；需求方：ciscohe
> 本文件是下一轮开工的唯一入口。背景：`docs/HANDOVER_FONT_INPUT.md`、
> `docs/DECISION_LOG.md`（逐条结论与证据）。
> 验收标准：**iOS 为准**（macOS 只做"能否启动/能否编译"的冒烟）。

---

## 当前状态（2026-10-01 夜，patchset=0021 已编译验证、待出包上真机）

- **0020 包真机二报定因**（新日志 20:53 会话）：无 [won-hang]（非锁死）；
  `past≈32` 稳态 = CPU 回读把主线程打满（~8MB×3/tick）→ 看门狗杀进程。
  「点对话画面突然放大弹回」= pending 期过渡尺寸帧照常上屏的副作用。
- **0021 已修**：① 摘掉 `AttachIOSurface` 的 macOS-only 门 → iOS 零拷贝
  通路打通（ANGLE iOS 库符号/框架链接均已实证）；② iosurface 模式 desc
  恒报表面尺寸；③ Dart 过渡尺寸 pending 期不上屏 + 交替复位 + 90tick
  兜底；④ past 告警阈值 8→96。详见 DECISION_LOG §0021。

### 0020 定因存档

- 上一轮：能进游戏、中文正常、点击精准、二指呼菜单 ✓
- **本轮真机日志（WitchOnTheHolyNight-debug.log，19:26/19:27 两局）定因**：
  两局死亡模式一致 —— 反复「采纳同一出帧尺寸 + 重建纹理」（17 连击 1024x576），
  最后一行停在「采纳 2048x1024（系统菜单分辨率）」后 Dart 全静默 ~26s → 进程被杀。
- **根因 Bug A（已修）**：`engine_controller.dart` 出帧尺寸稳定检测误用
  `_surfaceWidth/_surfaceHeight`（锁定的**输入空间** 2096x1179）当基准，
  凡是出帧≠输入空间的场景每 8 帧重新「采纳」并重建纹理 → 内存/GPU 颠簸 +
  「采纳 2048x1024」那次 `engine_set_surface_size` 把输入空间也改了，
  引发连锁卡顿直至 `engine_tick` 同步 FFI 阻塞 → iOS 看门狗 ~20s 杀进程。
  **修法**：新增 `_adoptedFrameWidth/Height` 做采纳基准；输入空间只在
  「首组稳定尺寸≠请求值」时同步一次；纹理全程单 id（见下）。
- **连带根因（已修）**：`ProgressAllTimer` 追帧无上限 → 加 40-cap
  （对齐 `TimerImpl.cpp:132` 的 `n>40` 丢弃语义，`TVPTimer.cpp:127`）。
  `[won-hang]` 看门狗线程落地（0019 计划里一直没写监控线程）。
- 其余已修见 DECISION_LOG §0020。产物自检：`patchset=0020`/`won-hang` 均在
  macOS dylib 内；`flutter analyze` 0 issue；smoke_case_sensitive 5/5；
  test_scripts 79/79。
- **未验证**：真机尚未跑 0020 包 ⇒ 不能宣布卡死已修。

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
