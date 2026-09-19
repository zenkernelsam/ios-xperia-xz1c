# 交接：字体与输入（当前进度快照）

> 作者：Qoder（AI 协作）；需求方：ciscohe
> 变更：初版 —— 应"写下来提醒未来的自己"的要求。**本文件是断点续跑的入口，先读它。**

## 一、现在的状态（到底能玩到哪一步）

**已通**：iOS 真机上**能进游戏并看到画面**（1.0.22 起），macOS 端到端也正常。

- 关键修复见 `patches/0012`（更准确地说在 `_ref/KrKr2-Next/cpp/core/environ/stubs/ui_stubs.cpp`
  的 `TVPGetApplicationHomeDirectory()`）：把**真实大小写的父目录 + `$HOME`** 注册为引擎
  home，使引擎自带的 iOS 前缀映射能命中**兄弟 xp3**，从而挂载归档。
  - 症状曾是启动报 `Cannot find storage startup.tjs`；macOS 因大小写不敏感永远测不出。
  - 已把该段 iOS 专属代码放宽到整个 Apple 平台，**本机大小写敏感冒烟即可覆盖**
    （`tools/smoke_case_sensitive.sh`，判据：启动成功 + 归档打开失败 0 次 + 首帧）。

## 二、两个待修问题（都已定位，不需要重新排查）

### 1) 右键无效（macOS 触控板"两指点按"/鼠标右键被当成左键）

- 现象：想让"右键"呼出 KiriKiri 系统菜单（存档/读档/设置），但触控板的真右键被吞成左键。
- 根因：`app/lib/main.dart` 的 `Listener` 里**不看 `event.buttons`**，而
  `app/lib/engine_controller.dart` 的 `pointerDown/pointerUp` 一律发 `button: 0`。
- 引擎约定：`tTVPMouseButton` → **mbLeft=0 / mbRight=1 / mbMiddle=2**（见
  `cpp/core/base/ScriptMgnIntf.cpp` 注释）。
- 修法：在 `Listener` 里读 `event.buttons`，含 `kSecondaryMouseButton` 时传 `button: 1`；
  触摸端保留"**双指轻点 = 右键**"（已实现，逻辑在 `main.dart` 的 `_activePointers`）。

### 2) iOS 缺字（`成为这孩子的影子` 显示成 `成__孩子的影子`）

- **macOS 验证结论（重要）**：macOS 上**完全不缺字**（导出帧 `/tmp/wonframe.png` 可证），
  且日志显示引擎用的是**系统默认字体**：
  ```
  [won-font] default font name = 冬青黑体简体中文 W3
  ```
  → 说明我们写在 `Kirikiroid2Preference.xml` 的
  `default_font = font/DroidSansFallback.ttf` **并没有被引擎采纳**。
- ⇒ iOS 上"系统默认字体"不是中文字体（日文/西文兜底），日文字形里没有 `为`/`这`，于是缺字。
- 修法（建议）：在引擎**取默认字体**的那一处（patch 0001 已在此处加 `[won-font]` 日志）
  **显式钉死为 `PingFang SC`（苹方简体，iOS 自带）**，与 macOS 用冬青黑体简体同理；
  或让引擎真正读取我们的 `DroidSansFallback`（该字体资源与偏好文件都已就位，
  IPA 内路径为 `Payload/Runner.app/game/font/DroidSansFallback.ttf`，7.3 MiB 全量版）。

## 三、待做的增强（用户已认可，尚未实现）

| 手势 | 功能 | 备注 |
|---|---|---|
| 三指按住 | **Ctrl 快进**（按住=快进，松开=停） | 桥接层事件结构体已有 `keyCode`/`modifiers`，可行 |
| 三指轻点 | 快进开/关切换 | — |
| 双指滑动（可选） | 滚轮 = 剧情回滚 | 也可用系统菜单的历史 |

## 四、常用命令（断点续跑）

```bash
./tools/preflight.sh                       # 10 秒体检
./tools/build_engine.sh macos release      # 改引擎后先编 macOS（快）
./tools/build_app.sh macos release --with-game
./tools/smoke_case_sensitive.sh            # ★ 关键冒烟：等价 iOS 的大小写敏感卷
./tools/build_engine.sh ios release && bash ./tools/chain_ios.sh
./tools/publish.sh                         # 自动探测 CloudStorage/飞牛同步-* 并发布，清旧包
```

看画面而无需截图权限：帧导出在 `~/Library/Containers/com.local.witchontheholynight/Data/Documents/frames/`
（BMP，可用 `sips -s format png x.bmp --out y.png` 转好后直接读图）。

## 六、最新进展（2026-09-19 中午，务必先看这段）

**验收标准已纠正：iOS 才是目标 ✗，macOS 只当“能不能启动”的快速冒烟**（其虚拟机 + CPU 回读
的表现不代表 iOS，不要在 macOS 上反复调）。

### 已做完
- **归档挂载** ✓：`ui_stubs.cpp` 的 `TVPGetApplicationHomeDirectory` 注册真实大小写父目录 + `$HOME`（patch 0012）。已能进游戏看画面。
- **输入** ✓：左键 `button=0`（原来错发 `1=mbRight` → 点一下就弹系统菜单）；双指轻点=右键；三指按住=Ctrl 快进（`VK_CONTROL=0x11`，`KeyDown/KeyUp`）。
- **点击错位** ✓（已改，待 iOS 验证）：根因是**引擎的输入坐标系 = 我们请求的 surface 尺寸**
  （源码注释明写“输入坐标也用它”），而帧尺寸会被游戏改成 1600x900 → 两者不一致就整体偏移。
  修法：采纳稳定尺寸时**回设** `engine_set_surface_size`，让两边永远一致。
  尺寸振荡用“连续 8 帧才采纳”抑制（引擎会逐帧翻转 1600x1200 ⇄ 1600x900）。
- **字体缺字** ✓（已改，待 iOS 验证）：iOS 上引擎只有**日文**系统字体
  （`[won-font] default font name = ヒラギノ角ゴシック W3`），日文字形无简体字。
  patch 0013：`default_font` 相对路径失败后，再用“**工程目录绝对路径**”加载包内
  `game/font/DroidSansFallback.ttf`（`FontImpl.cpp:200` 附近）。

### 待办
1. iOS 上验三件事：中文是否完整 / 点菜单项是否“点哪是哪” / 多点是否卡。
2. **卡死**：macOS 上 `sample` 抓到主线程停在
   `Dart_HandleMessage → TJS 脚本 → std::mutex::lock → __psynch_mutexwait`
   （CPU 97%、非死锁）——即 tick 在主线程同步调用引擎脚本时被锁顶住。
   先看 **iOS 是否复现**；复现就把 tick 移出主线程（或让引擎自驱、我们只取帧）。
   **macOS 侧不追** ✗。
3. 产物：`1.0.34` / `lite 1.0.35`，已发布 `~/Library/CloudStorage/飞牛同步-HomeNAS`。

### 校验字符串的坑（必记）
C++ 引擎库里的字符串是 **UTF-8**，Dart AOT 里是 **UTF-16LE** —— 用 `strings` 查中文 **一定查不到** ✗。

---

## 五、踩过的坑（别再重复）

- `button: 1` 就是**右键**，KiriKiri 里右键=系统菜单 —— 曾因此"点一下就弹菜单"。
- 本机（macOS）插桩的调用链**不能**直接套用到 iOS；两平台代码路径不同。
- 大小写敏感类问题必须用**大小写敏感卷**冒烟，否则本机永远绿。
- `std::string::length()` 是 UTF-8 字节数，和 `ttstr`/`char16_t` 的码元数**不同单位**，
  不能混用（CJK 路径会多推进）。
- 从 `/` 逐级 `readdir` 纠正路径在 iOS 上会因**沙箱禁止 opendir 祖先目录**而失效。
