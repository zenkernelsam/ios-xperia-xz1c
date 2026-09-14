# HANDOVER · Windows（RTX 2080）端视频重编码

> 本文件是**自包含**的：接手者（人或 AI Agent）只需本文件 + 本仓库，
> 不需要了解任何前置过程。
> 目标机器：Windows + NVIDIA RTX 2080（Turing）。

---

## 0. 一句话目标

把游戏资源里 `data/video/` 下**码率 ≥ 5000 kbps 的 207 个 `.webm`**
用 NVENC 重编码为**同基名的 `.mp4`**（并删除对应的 `.webm`），
使这部分体积从 **3.0 GiB 降到约 0.6~1.2 GiB**。

**其它一切都不做**（见 §1）。

---

## 0.5 【给 Windows 上 AI Agent 的启动指令】

> 把下面整段**原样复制**到 Windows 上 AI（编码 Agent）的对话框，作为第一条消息。

```text
你是运行在 Windows（NVIDIA RTX 2080）上的编码 Agent。请先获取仓库：

    git clone https://github.com/zenkernelsam/Patch.git
    cd Patch/NeetAndAngel_iOS

【任务】
只做一件事：把游戏资源 data/video/ 里码率 ≥ 5000 kbps 的 207 个 .webm
用 NVENC 重编码为同基名的 .mp4，并删除对应的 .webm。
其它一切都不做（详细边界见 HANDOVER_WINDOWS_VIDEO_SLIM.md §1）。

【执行要求】
1. 完整通读 HANDOVER_WINDOWS_VIDEO_SLIM.md，然后严格按 §3 → §7 的顺序执行：
   验证环境 → 取得视频源并做一致性对账 → 试跑 2 个 → 检验 → 全量 207 个。
2. 每一步都有「验收」标准，完成后必须对照自检并向我简报：
   做了什么、结果、是否通过、下一步。
3. 环境缺失（ffmpeg）按 §3 安装；缺少 NVENC 或驱动异常时停下来告诉我。
4. 【最重要】不要改动 .ks 剧本、HTML、引擎 JS；不要转码音频；
   不要碰 data/video 以外的任何目录；不要构建 IPA。
   （音频转码与其余瘦身已在 Mac 侧完成，你重做只会让回传量翻三倍。）
5. 在 §4 的一致性对账不通过时（文件数/文件名/字节数与仓库里的
   docs/video_manifest.csv 不符），**立即停下问我**，不要继续。
6. 遇到本文件未覆盖的歧义：先问我再继续；若确有必要偏离，
   在本文件末尾追加「决策记录（决策 / 理由 / 被否方案）」。

【最终交付物】
- 重编码后的 .mp4 文件（207 个中成功的那部分）
- 一份自检报告：处理数量、处理前/后体积、失败清单与原因、耗时

现在开始：先读文档，然后给我一个分步执行计划，等我确认后逐步执行。
```

---

## 1. 任务边界（先读这一节，避免做多余或有害的事）

### 要做

| # | 事项 |
|---|---|
| 1 | 从原始安装的 `resources/app.asar` 里解出 `data/video` 的视频 |
| 2 | 与仓库里的 `docs/video_manifest.csv` 对账，确认是同一份资源 |
| 3 | 把码率 ≥ 5000 kbps 的 207 个 `.webm` 用 NVENC 重编码为 `.mp4` |
| 4 | 每个文件**验证输出有效后**再删除对应的 `.webm` |
| 5 | 把 `.mp4` 交付回 Mac 侧（见 §8） |

### 绝对不要做

| 不做 | 原因 |
|---|---|
| ❌ 改动 `.ks` / HTML / 引擎 JS | 瘦身靠服务端「扩展名回退」支持，游戏数据须保持原样 |
| ❌ 转码音频、删 `.ogg`、删 `node_modules` | **Mac 侧已全部完成**，重做会让回传量从 1 GiB 变成 3.6 GiB |
| ❌ 处理 `data/video` 以外的目录 | 超出范围，且没有必要 |
| ❌ 构建 IPA / 碰 Xcode / 碰 Flutter | 与本次任务无关，Mac 侧负责 |
| ❌ 全量重编码 683 个视频 | 耗时翻三倍，还会给本已在合理码率的 476 个文件引入画质损失 |
| ❌ 改文件名、移动目录、放进子目录 | 服务端靠**同基名**匹配，改名会导致找不到 |

---

## 2. 背景：为什么不需要改游戏数据

剧本里有 **229 处图片路径是用 `[eval]` 动态拼接**的，逐处改写引用风险极高。
因此 Mac 侧在服务端实现了一个「同基名、换扩展名」回退：

> 浏览器请求 `x.webm`，磁盘上只有 `x.mp4` → 服务端直接返回 `x.mp4`，
> 且 `Content-Type` 设为 **`video/mp4`**（取自实际文件，而非请求的扩展名）。

所以你只需要**产出文件 + 删掉旧文件**，不必理解或修改任何游戏逻辑。

---

## 3. 环境准备与验证

```bat
:: 1) 安装 ffmpeg（必须包含 NVENC）
winget install Gyan.FFmpeg

:: 2) 安装 Python 3（仓库脚本需要，纯标准库，无第三方依赖）
winget install Python.Python.3.12
```

装完**新开一个终端**，逐条跑，三条全部通过才继续：

```bat
ffmpeg -version
ffmpeg -hide_banner -encoders | findstr nvenc
ffmpeg -hide_banner -h encoder=hevc_nvenc | findstr /C:"preset"
```

**验收**
- 能看到 `h264_nvenc` 与 `hevc_nvenc`；
- 第三条能列出 preset 选项（说明该 ffmpeg 支持 `-preset p7`）。

若第二条为空：ffmpeg 不是含 NVENC 的构建，换 gyan.dev 的 `full` 版本。

**磁盘准备**
- 源视频 4.7 GiB + 输出约 1~1.5 GiB → **预留 15 GiB**
- 建议先把要处理的 `data/video` 复制一份留底（回退用，见 §10）

---

## 4. 步骤 1：取得视频源 + 一致性对账（**最关键的一步**）

### 4.1 从原始安装包解出视频

假设你的游戏安装在 `D:\NeetAndAngel`（按实际路径替换）：

```bat
:: 只解包 data/video，不解其余六千多个文件——快得多
py tools\asar_tool.py extract "D:\NeetAndAngel\resources\app.asar" work --filter "data/video"
```

> `--filter` 是本仓库工具支持的按需解包。只要得到 `work\data\video\*.webm`（683 个）。

### 4.2 与仓库清单对账

```bat
py tools\slim_game.py work --write-video-manifest work\manifest.csv --only-above-kbps 5000
fc work\manifest.csv docs\video_manifest.csv
```

**验收（必须完全一致）**
- `fc` 无差异输出，或至少：**行数都是 684**（1 行表头 + 683 条）；
- 文件数 683、文件名集合一致；
- `bytes` 列逐行一致。

**如果对账不通过**：说明两侧的游戏资源不是同一版本（例如你那边更新过）。
**立即停下报告，不要继续**——否则会把不同版本的视频混进同一份资源里，
而这种污染在真机上极难定位。

> 若因换行符导致 `fc` 报差异，用 `py -c` 逐行比较即可，重点看「文件数、文件名、字节数」。

---

## 5. 步骤 2：试跑 2 个文件（不要跳过）

```bat
py tools\slim_game.py work --video nvenc-h264 --crf 26 --only-above-kbps 5000 --limit 2 --apply
```

脚本会自动：编码 → **验证输出非空** → 才删除对应的 `.webm`（「先验后删」）。
失败的文件会保留原文件并在末尾列出。

**验收**
- 输出末尾显示成功处理 2 个、失败 0 个；
- `work\data\video\` 下出现 2 个 `.mp4`，且对应 `.webm` 已消失；
- 脚本打印的「已省」为正数。

---

## 6. 步骤 3：检验试跑结果

```bat
ffprobe -v error -show_entries stream=codec_name,profile,pix_fmt,width,height ^
  -show_entries format=duration,bit_rate -of default=noprint_wrappers=1 ^
  work\data\video\mov_14_3_4.mp4

:: 看体积对比
for %f in (work\data\video\*.mp4) do @echo %~zf %f
```

**验收**
- `codec_name=h264`、`profile=High`、`pix_fmt=yuv420p`、`width=1280 height=720`；
- `duration` 与源文件一致（±1 秒）；
- 体积明显小于源文件（这几档预计降到约 1/4）；
- **人工播放一遍**：与源 `.webm` 对照，动画画面无明显劣化。

> 关于质量判断：游戏内视频是 1280×720，而手机屏约 2500px 宽——
> **本来就要放大 2 倍显示**，所以适度降码率带来的细节损失在放大后更不易察觉。

确认没问题再进入下一步。

---

## 7. 步骤 4：处理全部 207 个

```bat
py tools\slim_game.py work --video nvenc-h264 --crf 26 --only-above-kbps 5000 --apply --jobs 4
```

- `--jobs 4`：2080 的 NVENC 是独立硬件单元，**并发不会让编码变慢**
  （瓶颈通常在解码与磁盘），4~6 都合适。
- **可中断续跑**：同名 `.mp4` 已存在且非空就跳过，中途关机再跑不会重头来。
- 预计耗时：这 207 个约 1 小时素材，**几分钟到十几分钟**级别。

**验收**
- 脚本报告的「已省」总量在 **1.8 ~ 2.3 GiB** 区间；
- 失败清单为空（若有失败，逐个看原因，见 §9）；
- `work\data\video` 下 `.mp4` 数量为 207，且这 207 个 `.webm` 全部消失；
- **其余 476 个 `.webm` 原样保留**（这是预期，不要动它们）。

### 可选：想再小 20~25%

把编码器换成 HEVC（Turing 支持，iOS 11+ 原生支持）：

```bat
py tools\slim_game.py work --video nvenc-hevc --crf 28 --only-above-kbps 5000 --limit 2 --apply
```

**但 HEVC 在 WKWebView 里播放需要先确认一次**：先只跑 `--limit 2`，
把那两个 `.mp4` 拿到 Mac 侧装到手机上试播；能播再全量。
脚本已自动加上 Apple 要求的 `-tag:v hvc1` 与 8-bit `Main` profile。

---

## 8. 步骤 5：交付与回传

### 需要回传的内容

**只回传 `work\data\video\` 下新生成的 207 个 `.mp4`**（约 0.6~1.2 GiB）。
不需要回传 4.7 GiB 源文件（Mac 侧已有），也不需要回传任何其它目录。

### 回传目录结构要求（必须遵守）

必须保留 `data/video/` 的相对层级，文件名与源相同、只改扩展名：

```
incoming/                              ← 回传包的根
└── data/
    └── video/
        ├── mov_14_3_4.mp4             ← 文件名与源 mov_14_3_4.webm 同基名
        ├── mov_38_22.mp4
        └── …（共 207 个，只含处理成功的）
```

> **为什么结构不能省**：Mac 侧用 `tools/merge_incoming.py` 把这个目录与
> `game/` 对位合并。它靠**同基名**找到要被替换的旧文件，并会做这些校验：
>
> - 回传文件非空；
> - 时长与原文件一致（容差 0.5 秒或 3%，取较大值）——**能拦住截断/编码中断的产物**；
> - **只做替换、不做新增**：若找不到同基名的旧文件就拒绝，避免把无关文件
>   悄悄塞进资源目录（服务端的扩展名回退会把它当成受支持的替代格式服务出去）；
> - 先落位新文件、再删旧文件；若中途中断导致新旧并存，重跑会自动补删旧文件
>   （否则服务端「精确命中优先」会继续用旧的 `.webm`，等于白做）。
>
> 校验不通过的文件会被拒绝并列出原因，**不会动你的原文件**；
> 把那几个重新编码后单独回传即可。

### 回传前的自检

```bat
:: 逐个确认能解出时长（0 或报错的文件要挑出来重做）
for %f in (work\data\video\*.mp4) do @ffprobe -v error -show_entries format=duration -of csv=p=0 "%f"

:: 汇总体积
py -c "import os,glob;p=r'work\data\video';f=glob.glob(p+r'\*.mp4');print(len(f),'个',round(sum(os.path.getsize(x) for x in f)/1048576,1),'MiB')"
```

### 交付报告（请一并给出）

| 项 | 值 |
|---|---|
| 处理成功 / 失败数量 | |
| 这 207 个处理前总体积 | |
| 处理后总体积 | |
| 实际节省 | |
| 编码器与质量值 | |
| 总耗时 | |
| 失败文件与原因 | |

---

## 9. 常见问题

| 现象 | 处理 |
|---|---|
| `Unknown encoder 'h264_nvenc'` | ffmpeg 不含 NVENC；换 gyan.dev 的 `full` 构建 |
| `Invalid preset` 或 preset 报错 | 该 ffmpeg 不认 `p7`；编辑 `tools/slim_game.py` 的 `VIDEO_ENCODERS`，把 `-preset p7` 删掉（默认 p4） |
| `-multipass` 报错 | 同上，删掉 `-multipass fullres` |
| 编码失败并提示驱动 | 更新 NVIDIA 驱动到最新 Game Ready 版本 |
| 输出比源还大 | CQ 太小 → 调大（h264 用 30、hevc 用 32），重跑（会自动跳过已成功的） |
| 体积几乎没降 | 确认确实命中了 `--only-above-kbps` 选出的文件；确认 `-b:v 0` 没被删 |
| 手机上画面正常但无声音 | 检查音频参数是否被改过；应为 `-c:a aac -b:a 128k` |
| 个别文件反复失败 | 用原始的 ffmpeg 命令单独跑一次看完整报错；把该文件列进失败清单，不要删它的 `.webm` |
| 对账行数不符 | **停下报告**，两侧资源不是同一份（见 §4.2） |

---

## 10. 回退

1. **最快**：用 §3 里复制的 `data/video` 备份覆盖回去。
2. **重新解包**：`py tools\asar_tool.py extract "<asar>" work --filter "data/video" --force`
   —— 源 `app.asar` 不会被任何步骤修改。

---

## 11. 验收清单（逐项打勾后交付）

- [ ] `ffmpeg` 含 `h264_nvenc` / `hevc_nvenc`
- [ ] `work\data\video` 解出 683 个 `.webm`
- [ ] 与 `docs/video_manifest.csv` 对账通过（文件数 683、字节数逐行一致）
- [ ] 试跑 2 个成功，`ffprobe` 参数与时长符合预期，人工播放无明显劣化
- [ ] 207 个全部处理，失败清单为空（或已逐条说明）
- [ ] 这 207 个 `.webm` 已删除，其余 476 个 `.webm` 原样保留
- [ ] 每个 `.mp4` 都能被 `ffprobe` 解出时长
- [ ] 交付报告数据齐全并与实测一致
- [ ] **未触碰** `.ks` / HTML / 引擎 JS / 音频 / 其它目录

---

## 12. 参考数据（本机实测，供判断是否合理）

资源解包后 6.19 GiB，其中 `data/video` **4.67 GiB（75%）**：

| 码率档 | 个数 | 体积 | 占视频比 |
|---|---|---|---|
| ≤1000 kbps | 64 | 54 MiB | 1.1% |
| 1000-2000 | 165 | 349 MiB | 7.3% |
| 2000-3000 | 107 | 455 MiB | 9.5% |
| 3000-5000 | 140 | 895 MiB | 18.7% |
| **5000-8000** | 138 | **1683 MiB** | 35.2% |
| **>8000** | 69 | **1342 MiB** | 28.1% |

- 683 个视频，总时长 2.57 小时，**平均 4336 kbps**，最高 20000 kbps
  （`mov_14_3_4.webm`：14.7 秒 35 MiB）。
- **≥5000 kbps 的 207 个就占了视频总量的 63.3%** —— 所以只动这批。
- Mac 侧软件编码实测：样本可降到 **23~40%**；本机因虚拟机无硬件媒体引擎
  （`h264_videotoolbox` / `hevc_videotoolbox` 全部失败），只能软编，故移交 GPU 处理。
