# WitchOnTheHolyNight_iOS · 魔法使之夜 XP3 技术栈 iOS 移植工程

把 **KiriKiri Z（吉里吉里Z）+ Type-Moon 定制 KAG3** 制作的《魔法使之夜》
（`【KRKR】【汉化高压】` 中文重打包版）搬到 **iOS（LiveContainer，JIT-Less）** 上运行。

- **权威结论与实测证据**：[`docs/P0_PROBE_REPORT.md`](docs/P0_PROBE_REPORT.md)
- 参照工程（同一条 LiveContainer 路线上已跑通）：
  NeetAndAngel_iOS（Flutter + WKWebView 壳、双 IPA、Documents 资源分离）、
  SchoolBox_Flutter（原生 Swift 通道 + LiveContainer 兼容处理）

---

## 现状：P0 探针已完成

在动手做 iOS 之前，先解决了「这套 XP3 到底要求引擎支持什么」。实测结论：

| 项 | 结果 |
|---|---|
| XP3 加密 | ✅ **8908/8908 条目全部解出**，逐条以索引自带 adler32 自证 |
| 脚本编码 | ✅ **UTF-16LE + BOM**（**不是** GBK —— 原假设已被推翻） |
| 中文出字 | ⚠️ 依赖 **TVP 预渲染位图字体 `.tft`**（30 个 / 21.9 MiB） |
| 图片 | ⚠️ **WebP 伪装成 `.png`** + TLG + PNG/BMP（**必须按内容嗅探**） |
| 音频 | Ogg Vorbis 64 + WAV 817 |
| 视频 | **仅 1 个 `.amv`（0.8 MiB）**，可忽略 |
| Win32 插件 | 归档内仅 1 个 PE，且已被 `patch.tjs` 用 TJS 重写 → iOS 无需加载 DLL |

由此，引擎选型从"看起来最合适"变成"事实上的唯一低风险选择"：

> 本作资源（WebP + `.tft` + 预渲染字体钩子）本质上是**为 Kirikiroid2 的能力集定制**的，
> 因此应选 **krkr2 系**（`KrKr2-Next` 或 `krkr2`），而不是 krkrsdl2。

**JIT 不需要**：TJS2 是 C++ 解释器，Flutter release 走 AOT —— LiveContainer 的
JIT-Less 模式天然够用。

---

## 目录结构

```
WitchOnTheHolyNight_iOS/
├── docs/
│   └── P0_PROBE_REPORT.md        P0 实测报告（解密方法学 / 格式普查 / 风险矩阵）
├── tools/
│   └── xp3_tool.py              【只读】XP3 解包 / 自校验 / 编码探针 / 格式普查
└── 【KRKR】【汉化高压】魔法使之夜/   游戏本体（1.04 GiB，**已 gitignore**）
```

## 工具：`tools/xp3_tool.py`

解密不硬编码任何密钥：`EncryptionControlBlock` 直接从**游戏自带的**
`xp3filter.tjs` 解析（并已与 `plugin/魔法使いの夜.tpm` 逐字比对，0/1024 差异）。
每个条目解出后都用索引里的 `adlr` 值当 adler32 做自校验，因此**解错会立刻暴露**。

```bash
cd 'WitchOnTheHolyNight_iOS/【KRKR】【汉化高压】魔法使之夜'

# 全量自校验（8 个归档 / 8908 条 / 1.04 GiB；全绿才算通过）
for f in data.xp3 启动游戏.xp3 image.xp3 bg.xp3 rule.xp3 fg.xp3 sound.xp3 bgm.xp3; do
  python3 ../tools/xp3_tool.py verify "$f"
done

# 内容格式普查（引擎兼容性矩阵的事实依据）
python3 ../tools/xp3_tool.py census data.xp3 image.xp3 bg.xp3

# 编码证据 / 二进制头部
python3 ../tools/xp3_tool.py probe  data.xp3 'scenario\1-0.ks'
python3 ../tools/xp3_tool.py entropy image.xp3 '筑紫明朝b.tft'

# 导出明文（供离线转码/预处理）
python3 ../tools/xp3_tool.py extract data.xp3 ../work/data --grep scenario
```

> `keyinfo` / `solve` 是排障用子命令：本轮就是靠"已知明文头反推真实密钥流"
> 定位到 `EmitProlog case 2` 抄错（详见报告 §1.4）。

## 交付形态（规划）

沿用 NeetAndAngel 已验证的形态：

- **Flutter 壳**（iOS only）+ 静态链接的 krkr 引擎；触控经 MethodChannel 送入，
  引擎帧经 Texture 显示。
- **分级 Debug 日志**：启动每一步、引擎各阶段、资源解析路径、解码器命中/回退、
  脚本与字体加载结果，全部写入 **`Documents/WitchOnTheHolyNight-debug.log`**，
  面板内可直接查看与一键复制 —— 真机排查不依赖连电脑。
- **双 IPA**（同一二进制、同 `CFBundleIdentifier`）：
  - `full`：资源随包，首次启动提供"迁移到 Documents"入口；
  - `lite`：不含资源，资源放 Documents —— **日常 debug 构建用 lite，出包快**。

## 本机验证（无真机）

```bash
export DEVELOPER_DIR=/Applications/Xcode.app/Contents/Developer   # 本机 xcode-select 指向 CLT

# 1) 工具自检（P0 结论可复现）
for f in data.xp3 启动游戏.xp3 image.xp3 bg.xp3 rule.xp3 fg.xp3 sound.xp3 bgm.xp3; do
  python3 tools/xp3_tool.py verify "【KRKR】【汉化高压】魔法使之夜/$f"; done

# 2) 引擎侧先跑 macOS（KrKr2-Next 的 macOS 构建已「基本完成」）
#    重点观察：能否读 xp3 → 能否进标题 → **对话框有没有中文**
```

## 下一步

1. 取 `KrKr2-Next`，用本作数据在 **macOS** 上跑通并记录卡点（成本最低、信息量最大）。
2. 按卡点分三支处理：`.tft`/预渲染字体、WebP 解码、Ogg Vorbis。
3. 再进 iOS：Flutter 壳 → 分级日志 → 双 IPA 打包脚本。

## 入库边界

游戏数据（8 个 `.xp3` + 安卓 APK，约 1.04 GiB）与所有构建产物、`work/`、
`dist/`、运行期日志一律 **不入库**，见 [`.gitignore`](.gitignore)。
