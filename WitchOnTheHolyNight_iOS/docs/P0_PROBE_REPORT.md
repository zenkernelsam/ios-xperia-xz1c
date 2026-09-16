# P0 探针报告 · 魔法使之夜 XP3 技术栈实测

> 目标：在**动手做 iOS 之前**，用数据回答「这套 XP3 到底要求引擎支持什么」。
> 所有数字都可由 `tools/xp3_tool.py` 复现，不是估计值。

---

## 0. 结论速览

| 项 | 结果 | 影响 |
|---|---|---|
| XP3 加密可逆性 | ✅ **8908/8908 条目全部解出**，并以索引自带 adler32 逐一自证 | 离线预处理路线完全打通 |
| 脚本编码 | ✅ **UTF-16LE + BOM**（不是 GBK！） | **GBK 转码风险清零**，Unicode 引擎直接可跑 |
| 中文出字机制 | ⚠️ **TVP 预渲染位图字体 `.tft`**（30 个、21.9 MiB） | 引擎**必须**有该机制，否则"能进游戏但没字" |
| 图片真实格式 | ⚠️ **WebP 占绝大多数**（伪装成 `.png`）+ TLG + PNG/BMP | 引擎需 WebP 解码能力，或离线转码 |
| 音频 | Ogg Vorbis 64 个 + WAV 817 个 | 引擎需 Vorbis 解码 |
| 视频 | **仅 1 个 `.amv`（0.8 MiB）** | 视频风险可忽略 |
| Win32 插件 | 归档内仅 1 个 PE（`stringutil.dll`），且已被 `patch.tjs` 打桩 | iOS 不需要加载任何 DLL |

**一句话**：这套数据对引擎的要求是「Unicode 脚本 + WebP + TLG + Ogg + 预渲染位图字体」，
而这正好是**安卓 Kirikiroid2 那套能力**（它靠内置 ffmpeg 覆盖了 WebP/Ogg）。

---

## 1. 方法（为什么这份报告可信）

### 1.1 不硬编码任何密钥，直接用游戏自带的滤镜

`xp3filter.tjs` 是**包外文件**（`Storages.setXP3ArchiveExtractionFilter`），
即算法本体就在游戏目录里、而且是 TJS 源码 —— 所以从它里面解析出那 1024 字的
`EncryptionControlBlock`，而不是把表抄进工具：

- 与 `plugin/魔法使いの夜.tpm` 里的控制块逐字比对：**0/1024 差异**（互为印证）。

### 1.2 用 adler32 当判据：解密"对不对"可以自证

索引每个条目的 `adlr` 段存着一个 32 位值，它**同时是解密密钥与明文 adler32**
（GARbro 的字段名就叫 `Hash`）。于是每个文件解出来都能自证：

```
adler32(解密后的明文) == 索引里那个值     ← 不成立就是解错了
```

这条判据在本项目里救了一次大命（见 §1.4）。

### 1.3 顺序：解密在 zlib **解压之后**

实测：段数据本身就是**合法 zlib 流**，解压后长度等于索引登记的明文长度。
所以流程是 `读段 → zlib 解压 → cxdec 解密`，与 GARbro 的实现一致
（它在 `ZLibStream` 之外套滤镜）。

### 1.4 用"已知明文头"把语义 bug 钉死（关键一步）

第一版移植后出现一个非常刁钻的现象：

```
明文长度 < boundary 的文件：全对（AppConfig.tjs 287B 一次通过）
明文长度 > boundary 的文件：全错
```

先排除掉 RNG/ECB/换键粒度（含 8 种语义组合穷举、六种块长模拟），全部不命中。
最后用**本作把图片重编码成了 WebP**这一事实破局 —— `RIFF....WEBP` 是铁定明文头，
可以反推出真实密钥流是常量 `0xCC`、`0xF0`……

```
反推密钥流 = 密文[0:8] XOR "RIFF..WEBP"   →  得到真实 key3
```

再统计「哪些槽位对、哪些错」，规律一目了然：

| 槽位 | 程序用到的指令集 | 结果 |
|---|---|---|
| 28 / 117 | **不含** `TABLE_ECB` | ✅ 全对 |
| 11 / 40 / 100 / 116 / 0 / 14 / 73 / 95 … | **含** `TABLE_ECB` | ❌ 全错 |

根因：`EmitProlog` 的 `case 2`（GARbro 里的 `MOV EAX, Random()&0x3ff` +
`MOV EAX, ECB[EAX]`）被我抄成了"推入 `TABLE_ECB` 且带立即数"，于是解释器
**拿表值又查了一次表**。修正为「推入 `MOV_VAL`，立即数即表值」后：

```
data.xp3   2276/2276     启动游戏.xp3  130/130
image.xp3  2259/2259     bg.xp3        593/593
rule.xp3   1045/1045     fg.xp3       1679/1679
sound.xp3   813/813      bgm.xp3       113/113
```

**这点值得记住**：这类"差一次查表/差一次移位"的 bug，靠肉眼比对 TJS 与 C#
两份实现是抓不住的；只有给工具配一个**可自校验的判据**，才能把它逼出来。

---

## 2. 内容格式普查（按**真实文件头**，不按扩展名）

```
=== data.xp3  条目 2276 ===
  WebP(VP8) 1403 / WebP(VP8X) 456 / PNG 15 / BMP -   ← 图片已被"高压"转成 WebP
  UTF-16LE 文本(BOM) 239                              ← 剧本脚本
  TJS 脚本 61 / KAG 脚本(@ ) 27 / KAG 脚本(;) 9
  WAV 12 / PE 可执行 1（scenario\stringutil.dll）
  [!] .png 混杂: WebP×1859, PNG×15
  [!] .ks  混杂: UTF-16LE×219, ';'开头×9, '@'开头×4, ...
  [!] .tjs 混杂: '//'开头×61, '/*'开头×41, '@'开头×19, ...

=== 启动游戏.xp3  条目 130 ===
  UTF-16LE 文本(BOM) 130                              ← KAG3 框架本体 + TypeMoon 扩展

=== image.xp3  条目 2259 ===
  WebP(VP8X) 853 / PNG 748 / WebP(VP8) 435 / BMP 188
  TVP 预渲染位图字体(.tft) 30                          ← 中文出字的关键
  8BPS（Photoshop） 1
  [!] .bmp 混杂: BMP×188, PNG×49
  [!] .png 混杂: WebP×1288, PNG×699

=== bg.xp3  条目 593 ===
  WebP(VP8) 387 / WebP(VP8X) 146 / PNG 45 / BMP 15
```

**两个隐型地雷**（只看扩展名一定会踩）：

1. `.png` 里绝大多数其实是 **WebP**（有的还带 VP8X 扩展头/alpha）。
   引擎如果用"扩展名 → 解码器"来派发，这些图会直接解不出来。
2. `.bmp` 里掺着 PNG。同理。

→ 结论：**引擎必须按内容嗅探（magic）派发**，或者我们离线转成统一格式。

---

## 3. P0 三问的答案

### 3.1 脚本编码 = UTF-16LE(BOM)，**不需要 GBK 转码**

`scenario\1-0.ks` 解密后（`adler32 OK`）开头即 `FF FE`，内容是中文剧本：

```
@call target=*tladata
*page0|
@bg time=100 rule=crossfade storage=black
@invisibleframe
@partbg rule=crossfade time=800 storage=im02空(曇り) ...
　成为这孩子的影子，是在8年前的冬天。[l][r]
　那是在少女第一次触及生命的某个[ruby char=1 text=しず]静谧清晨发生的事情。
```

- 中文 + 日文 ruby 混排 → 是**真正的 Unicode 文本**，不是 GBK 双字节。
- 这解释了 `patch.tjs` 里 `//Storages.setTextEncoding("gbk");` 为何被注释掉。
- **对移植是重大利好**：`krkrsdl2` 那条"只吃 UTF-8"的限制不再是阻塞项
  （UTF-16LE 也是 Unicode，引擎解析 BOM 即可）。

### 3.2 中文出字 = TVP 预渲染位图字体（`.tft`）

```
筑紫明朝b.tft  1128836 字节  adler32 OK
  head: 54 56 50 20 70 72 65 2d 72 65 6e 64 65 72 65 64 20 66 6f 6e 74 1a ...
  ascii: "TVP pre-rendered font"
```

- 30 个 `.tft`（共 **21.9 MiB**），命名对应日文字体族（筑紫ゴシック / 筑紫明朝）
  的多种字重、斜体与 ruby 变体。
- 配套钩子：`patch.tjs` 末尾 `Plugins.link("kirikiroid2.dll")` 之后紧跟
  `Font.mapPrerenderedFont = function() {};` —— 这个 API 就是"预渲染字体"通路。
- **风险等级：高**。若目标引擎没有"预渲染位图字体"机制，表现将是
  **能进游戏、能播音频、但文字是空白/方框**。这也是"必须先跑 macOS 验一遍"的
  第一优先观察点。
- 待确认：这 30 个 `.tft` 是**原版日文**（那中文靠 `mapPrerenderedFont` 回退到 TTF
  渲染），还是**已被汉化组替换成含中文字形**的版本。前者要求引擎支持字体回退，
  后者要求引擎支持 `.tft` 渲染 —— 两者对引擎的要求不同，需要用文字实际出字来判。
  macOS 验证时截一张对话框截图即可定论。

### 3.3 其它依赖（都是低风险）

| 依赖 | 数量 | 说明 |
|---|---|---|
| TLG（`TLG0.0` 包 `TLG5.0`） | 1679（fg.xp3 全部） | KiriKiri 系引擎内建解码；否则离线转 PNG |
| Ogg Vorbis | 64 | bgm 60 + se 4；krkr2 系有 ffmpeg/Vorbis |
| WAV | 817 | 内建即可 |
| `.amv` 视频 | **1 个（0.8 MiB）** | 可以忽略；缺 krmovie 时打个桩 |
| `stringutil.dll`（PE） | 1 | **已被 `patch.tjs` 用 TJS 重写**（`isNumber`/`parseKeyFrame`），iOS 无需加载 DLL |

---

## 4. 本次结论对引擎选型的影响（修订版）

| 需求 | krkr2 系（Kirikiroid2 / KrKr2-Next） | krkrsdl2 | 备注 |
|---|---|---|---|
| 标准 XP3 + TJS 层 cxdec | ✅ 同源 | ✅ | 加密不需引擎特殊支持 |
| UTF-16LE 脚本 | ✅ | ✅ | **不再是问题** |
| WebP（含 VP8X/alpha） | ✅（内置 ffmpeg，安卓上正是它在解） | ❓ | 需实测；必要时离线转 PNG |
| TLG（TLG0.0/TLG5） | ✅（安卓上已验证） | ✅ | — |
| Ogg Vorbis | ✅ | ❌（新版已移除） | 需补 libvorbis |
| `.tft` 预渲染字体 | ✅（`Font.mapPrerenderedFont`） | ❓ | **最大不确定项** |
| 无需 JIT | ✅ TJS2 是解释器 | ✅ | LiveContainer JIT-Less 可用 |

**结论**：**路线 A（KrKr2-Next / krkr2 系）从"看起来最合适"升级为"事实上的唯一低风险选择"** ——
因为这份重打包的资源（WebP + `.tft`）本质上是**为 Kirikiroid2 的能力集定制的**。

---

## 5. 下一步（按优先级）

1. **macOS 上跑通**：拿 KrKr2-Next 的 macOS 构建喂本作数据（`WitchOnTheHolyNight_iOS/【KRKR】【汉化高压】魔法使之夜/`），记录卡点：
   - 能否读 xp3 / cxdec 是否被引擎自身正确应用；
   - 能否进标题；
   - **对话框有没有中文**（一锤定音判定 `.tft` 路径）。
2. 若文字不显示 → 优先查 `Font.mapPrerenderedFont` 与 `.tft` 解析；
   必要时做**离线渲染替换**（把 `.tft` 转成引擎能吃的普通字体，或转 PNG 贴图）。
3. 若 WebP 解不出 → 离线把 WebP 转 PNG（体积会涨，但可用 NeetAndAngel 那套
   `slim_game.py` 思路反向做：只改格式不改引用，文件名保持不变）。
4. 之后再进 iOS：Flutter 壳 + 分级 Debug 日志（写 Documents）+ 双 IPA（full/lite）。

---

## 6. 引擎侧能力核验（源码级，不是猜测）

数据侧搞清楚之后，同一条思路把**引擎侧**也先钉死：与其花几小时编译，不如先在源码里
找齐「这个引擎到底有没有对应解码器」。结果如下（`_ref/KrKr2-Next/cpp/`）：

| 本作需求 | 引擎支持 | 源码证据 |
|---|---|---|
| **TVP 预渲染位图字体 `.tft`** | ✅ | `core/visual/PrerenderedFont.cpp:43` 逐字比对本作实测到的魔数<br>`memcmp("TVP pre-rendered font\x1a", Image, 22)`；<br>另有 `LayerBitmapImpl.h` 的 `MapPrerenderedFont()/UnmapPrerenderedFont()` |
| **WebP（伪装成 .png）** | ✅ | `core/visual/LoadWEBP.cpp` 调 `WebPDecode`；<br>`visual/CMakeLists.txt:88` 链接 `WebP::webp/webpdecoder/webpdemux` |
| **TLG（TLG5/TLG6/Golomb）** | ✅ | `core/visual/tvpgl.cpp`（`TVPTLG6Golomb*`、`TVPTLG5DecompressSlide`） |
| **Ogg Vorbis** | ✅ | `core/sound/VorbisWaveDecoder.cpp`（`vorbis/vorbisfile.h`）并在 `WaveIntf.cpp` 注册；<br>`plugins/extrans.cpp` 还把 `wuvorbis.dll` 做成桩模块 |
| **UTF-16LE 脚本（含 BOM）** | ✅ | `core/base/TextStream.cpp:59-61` 识别 UTF-16LE BOM；<br>第 136 行还专门处理「跳过未加密的 UTF-16LE BOM」 |
| **XP3 提取滤镜 TJS API** | ✅ | `plugins/xp3filter.cpp:408` 注册 `setXP3ArchiveExtractionFilter`；<br>`core/base/XP3Archive.cpp:1025` 实际回调该滤镜 |
| Win32 插件名兼容 | ✅ | `cpp/plugins/` 下有一整套以 Windows DLL 命名的原生实现/桩：<br>`windowEx / layerExMovie / layerExImage / layerExRaster / fstat / saveStruct /<br>motionplayer / csvParser / json / psbfile / wutcwf / xp3filter / wuvorbis …` |

### 6.1 已排除的一个启动风险：`Plugins.link("kirikiroid2.dll")`

引擎里**没有**名为 `kirikiroid2.dll` 的模块，本来担心这一句会让 `patch.tjs` 直接报错退出。
实测源码否定了这个担心：

```cpp
// cpp/core/plugin/PluginImpl.cpp:565
TJS_BEGIN_NATIVE_METHOD_DECL(link) {
    ...
    TVPLoadPlugin(name);      // 失败只会 spdlog::error，不抛
    return TJS_S_OK;          // 永远成功返回
}
```

并且 `TVPLoadPlugin` 对缺失插件已有既定的打桩先例（`proxyfs.dll`、`gamepad.dll`）。
所以这句话**无害**；若以后确需其提供的 API，照 `ncbind` 那套加一个同名桩即可。

### 6.2 字体链路（已查清，并得出一个必须做的动作）

`patch.tjs` 末尾把 `Font.mapPrerenderedFont` 覆盖成空函数：

```tjs
// for chinese patch
Plugins.link("kirikiroid2.dll");
Font.mapPrerenderedFont = function() {};
```

这句话到底意味着什么？查两头：

**（a）游戏确实在用 `.tft`。** `data.xp3` 解密后，override/kagwindow.override.tjs 里有：

```tjs
if(historyLayer.font.face == "筑紫明朝D") with(historyLayer.font)
{
    .mapPrerenderedFont("筑紫明朝d.tft");
    .mapPrerenderedFont("筑紫明朝d_rb.tft");   // ruby 用
}
```

**（b）但这 30 个 `.tft` 是原版日文字形集，而不是中文集。** 用引擎自己的解析器
（`core/visual/PrerenderedFont.cpp` 的 `IndexCount/ChIndex/Index` 三段结构）
逐个读出字形表：

| 统计项 | 结果 |
|---|---|
| 字形总数 | **30 个文件全部是 2870**（完全一致） |
| 构成 | ASCII 95 / CJK 标点 22 / 平假名 87 / 片假名 90 / **CJK 表意 2422** / 全角 94 |
| 本作中文样本 20 字 | **命中 15，缺失 `为 这 孩 谧 发`** |

`为 / 这 / 孩` 是简体特有的常用字，JIS 字形集里本就没有 —— 若中文正文走 `.tft`，
这些字会直接显示不出来。所以：

> **中文正文不是靠 `.tft` 出字的，而是靠宿主机提供的 CJK TrueType 字体。**
> `patch.tjs` 把 `mapPrerenderedFont` 置空，正是为了**强制走 TTF**，
> 因为那批 `.tft` 根本不含中文字形。

**安卓为什么能显示中文**：Kirikiroid2 的 APK 里带着
`assets/DroidSansFallback.ttf`（7.2 MB，Apache-2.0），由引擎侧当回退字体用。
本工程已从游戏自带的 `模拟器/Kirikiroid2_1.3.9.apk` 里核到该文件。

**相应，iOS 侧必须做的一件事**（新发现的硬需求）：

- 随 App 内置一份 **CJK TrueType**（可直接用游戏自带 APK 里那个
  `DroidSansFallback.ttf`，Apache-2.0，与安卓端表现一致）；
- 在引擎启动早期把它注册进字体系统（引擎已提供 `System.addFont(path)`：
  `cpp/plugins/addFont.cpp` → `TVPEnumFontsProc`），或用 `-deffont` 指定默认字体名；
- 因为游戏脚本里到处是 Windows 字体名（如 `fontFace:"MS ゴシック"`、
  `"筑紫明朝"`），还必须确认**找不到该名字时会回退到我们注册的 CJK 字体**。

> 这一步风险不高（引擎已有注册接口），但**不做就是方框字**，属于 P0 级别。

---

## 7. 构建前置条件（本机实测）

| 项 | 状态 |
|---|---|
| cmake | ✅ 4.4.2 |
| Flutter | ✅ 3.44.8 stable |
| Xcode | ✅ `/Applications/Xcode.app`（`xcode-select` 指向 CLT，需显式 `DEVELOPER_DIR`） |
| ninja | ❌ 缺失 |
| vcpkg | ❌ 未安装、`VCPKG_ROOT` 未设 |
| 机器 | 8 核 / Apple 处理器（**虚拟机**），可用磁盘 340 GiB |

vcpkg 需要现编的依赖里有几个「大件」：`ffmpeg`、`opencv4`、`bullet3`、`angle(metal)`、
`boost-spirit/phoenix/locale`、`libarchive`、`openal-soft`、`spdlog`。
在 8 核虚拟机上预估**数小时**量级（含下载数 GB）。

---

## 8. 复现命令

```bash
cd 'WitchOnTheHolyNight_iOS/【KRKR】【汉化高压】魔法使之夜'

# 全量自校验（8908 条，约 1.04 GiB；全绿才算通过）
for f in data.xp3 启动游戏.xp3 image.xp3 bg.xp3 rule.xp3 fg.xp3 sound.xp3 bgm.xp3; do
  python3 ../tools/xp3_tool.py verify "$f"
done

# 内容格式普查（引擎兼容性矩阵的依据）
python3 ../tools/xp3_tool.py census data.xp3 image.xp3 bg.xp3

# 单文件编码证据 / 二进制头部
python3 ../tools/xp3_tool.py probe data.xp3 'scenario\1-0.ks'
python3 ../tools/xp3_tool.py entropy image.xp3 '筑紫明朝b.tft'

# 解密语义排障（用已知明文头反推真实密钥流）
python3 ../tools/xp3_tool.py keyinfo data.xp3 'others\1-3.png' --assume-hex 89504E470D0A1A0A
```
