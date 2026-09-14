# Handover · 在 Windows（RTX 2080）上完成游戏资源瘦身

> **接手者只需本文件 + 本仓库的 `game/` 目录**，不需要了解之前的任何过程。
> 目标机器：Windows + NVIDIA RTX 2080（Turing 架构）。

---

## 0. 一句话任务

把 `game/data/video/` 里**码率异常偏高的 207 个 `.webm`** 用 GPU 重编码成 MP4，
使其体积从 **3.0 GiB 降到约 0.6~1.2 GiB**。

**绝对不要改动 `.ks` 剧本、HTML、引擎 JS**（原因见 §2）。

---

## 1. 当前状态：哪些已经做完，不要重做

| 项目 | 状态 |
|---|---|
| 游戏资源解包 | ✅ 完成（`game/`，原本 6.2 GiB） |
| 音频 ogg → m4a 转码 | ✅ 完成，2953 组 1:1 配对，零缺失 |
| 存档方式改 webstorage | ✅ 完成 |
| **瘦身 Tier A** | ✅ **已完成：删 `.ogg`(765 MiB) + Electron 残留(2.6 MiB) → 6.2 GiB 降到 5.4 GiB（-12.1%）** |
| 服务端「扩展名回退」机制 | ✅ 已实现，有 7 项测试覆盖 |
| **本次待做** | ⬜ **视频重编码**（3.0 GiB → 0.6~1.2 GiB） |
| 可选后续 | ⬜ 背景图 PNG→JPEG（另可省约 247 MiB，见 §8） |

瘦身前后的完整性均已用浏览器端到端验证（引擎启动、真进游戏、真实存档、刷新持久化）。

---

## 2. 为什么全程不需要改游戏数据（请先读这一节）

剧本里有 **229 处图片路径是用 `[eval]` 动态拼接**的，逐处改写引用风险极高。
因此瘦身**只增删资源文件**，改由服务端做一次「同基名、换扩展名」回退：

> 浏览器请求 `x.webm`，磁盘上只有 `x.mp4` → 服务端直接返回 `x.mp4`，
> 并把 `Content-Type` 设为 **`video/mp4`**（取自实际文件，而不是请求的扩展名）。

这条机制已在 `app/lib/local_server.dart` 实现，并有 7 项自动化测试覆盖，
其中包括「MIME 必须来自实际文件」这个关键点（否则解码器会静默失败）。

**所以你只需要产出文件、删掉旧文件，不需要理解或修改游戏逻辑。**

---

## 3. Windows 环境准备

```bat
:: 1) 安装 ffmpeg（必须包含 NVENC 编码器）
winget install Gyan.FFmpeg

:: 2) 安装 Python 3（仓库脚本需要）
winget install Python.Python.3.12
```

装完**新开一个终端**，逐条验证（这三条都必须通过再往下走）：

```bat
ffmpeg -version
ffmpeg -hide_banner -encoders | findstr nvenc
ffmpeg -hide_banner -h encoder=hevc_nvenc | findstr /C:"preset"
```

预期：第二条能看到 `h264_nvenc` 与 `hevc_nvenc`；第三条能列出 preset 选项。

**准备磁盘与退路**：

- 源视频 4.7 GiB + 输出约 1~1.5 GiB → **预留 15 GiB**
- **先把 `game\data\video` 整个复制一份到别处**（万一要回退，这是最快的路）

---

## 4. RTX 2080（Turing）上选哪种编码

Turing 的 NVENC 支持 **H.264 / HEVC**（均含 B 帧），**不支持 AV1 编码**
（AV1 编码要 Ada / RTX 40 系，所以那一条路不存在）。

| 方案 | 相对体积 | WKWebView 播放把握 | 建议 |
|---|---|---|---|
| `nvenc-h264` | 基准 | **很确定**（iOS 全平台硬件解码） | **默认用它** |
| `nvenc-hevc` | 再小约 **20~25%** | 较确定，但需真机确认一次 | 愿意先试播 2 个文件再用 |

关于 HEVC 的说明：iOS 自 iOS 11 起支持 MP4 里的 HEVC，但有两个硬性要求，
**参数里已经处理好**：必须是 8-bit `Main` profile，且 MP4 内必须是 **`hvc1`** 标签
（Apple 平台不播 `hev1`）。

**建议做法**：先按 §5 用 `--limit 2` 试跑，把 `nvenc-h264` 跑通；
若想再压 20%，把编码器换成 `nvenc-hevc`、CQ 从 26 改 28，同样先 `--limit 2`
跑两个，装到手机上试播这两段——**能播再全量**。

---

## 5. 执行步骤（严格按顺序）

### 步骤 1：只看不改，确认范围与预估

```bat
cd NeetAndAngel_iOS
py tools\slim_game.py game --video nvenc-h264 --only-above-kbps 5000
```

这条是 **dry-run**（默认不动文件），会打印码率分布与预估节省量。
预期看到：`≥5000 kbps 待处理: 207 个 / 3.0 GiB（占视频 63.3%）`。

> **为什么是 5000 这个阈值**：`data/video` 全片平均 4336 kbps、最高 20000 kbps，
> 720p 动画根本不需要这个码率。≥5000 kbps 的 207 个文件就占了视频总量的 **63.3%**，
> 动它们性价比最高；其余 476 个已在合理码率，动它们收益小、画质风险大。

### 步骤 2：试跑 2 个文件（必须做，别跳过）

```bat
py tools\slim_game.py game --video nvenc-h264 --crf 26 --only-above-kbps 5000 --limit 2 --apply
```

脚本会自动：编码 → **验证输出非空** → 才删除对应的 `.webm`（「先验后删」）。
失败的文件会保留原文件并在末尾列出。

### 步骤 3：检查试跑结果

```bat
:: 看编码参数是否符合预期
ffprobe -v error -show_entries stream=codec_name,profile,pix_fmt,width,height -show_entries format=duration -of default=noprint_wrappers=1 game\data\video\mov_14_3_4.mp4

:: 对比体积
dir game\data\video\*.mp4
```

**人工确认**：用播放器打开 `mov_14_3_4.mp4`，与原 `.webm`（如果备份还在）对比一下
动画画面有没有可见劣化。觉得可以再继续。

### 步骤 4：全量跑这 207 个

```bat
py tools\slim_game.py game --video nvenc-h264 --crf 26 --only-above-kbps 5000 --apply --jobs 4
```

- `--jobs 4`：并发 4 个。2080 的 NVENC 是独立硬件单元，**并发不会让编码变慢**，
  瓶颈通常在解码与磁盘；`--jobs 4` 是稳妥值，想更快可试 `--jobs 6`。
- **可中断续跑**：同名 `.mp4` 已存在且非空就跳过，中途关机再跑不会重头来。
- RTX 2080 预计耗时：这 207 个约 1 小时素材，**几分钟到十几分钟**级别。

### 步骤 5（可选）：背景图转 JPEG

```bat
py tools\slim_game.py game --images-to-jpeg --jpeg-quality 92 --apply
```

预期省约 **247 MiB**。脚本会逐张用 ffprobe 判断是否含 alpha，
**只转无 alpha 的图**（实测 623 张可转、86 张含 alpha 会原样保留）。
默认只处理 `data/bgimage`（背景图）；`data/fgimage` 是角色立绘（含 alpha）不要动。

---

## 6. 质量档位怎么选

`--crf` 对 NVENC 而言实际是 **CQ**（数值越小质量越高、体积越大）：

| 编码器 | 建议值 | 说明 |
|---|---|---|
| `nvenc-h264` | **26**（默认） | 起点。想更保真用 23，想更小用 30 |
| `nvenc-hevc` | **28**（默认） | 同上，HEVC 数值需要略大 |

**如果输出体积反而变大**：说明 CQ 太小，把数值调大（如 30/32）。

**判定标准**：目标是「1080p 手机屏上看不出来」。注意游戏内视频是 1280×720，
而手机屏约 2500px 宽——**本来就要放大 2 倍显示**，所以适度降码率带来的
细节损失在放大后更不容易察觉。

---

## 7. 完成后必须做的验证

在 Windows 上先自检：

```bat
:: 每个 .mp4 都应能被解出时长，且与预期一致
for %f in (game\data\video\*.mp4) do @ffprobe -v error -show_entries format=duration -of csv=p=0 "%f"
```

拷回 Mac 后（见 §8），在 Mac 上跑这三步 —— 这三套工具已经能捕获 404、
解码失败与引擎异常：

```bash
# ① 全量服务审计：逐文件 HEAD，验 MIME / 长度 / Range
python3 tools/audit_serving.py game --port 8123

# ② 浏览器冒烟：引擎启动、编解码、改写链路
node tools/browser_smoke.mjs --port 8123

# ③ 深度验证：真进游戏 + 真实存档 + 刷新持久化
node tools/browser_gameplay.mjs --port 8123
```

> ②③ 需要先起本地服务：`cd app && dart run tool/serve_game.dart ../game 8123`

**最后一步（不可省）**：装到 iPhone 上，**实际播放一段被重编码过的过场视频**。
前两步只能证明「文件能被正确服务与解码」，播放体验要在真机确认。

---

## 8. 拷回 Mac 的硬性要求

| 要求 | 原因 |
|---|---|
| 输出放在 `game/data/video/`，文件名与源相同、扩展名为 `.mp4` | 服务端回退靠**同基名**匹配 |
| **必须删除对应的 `.webm`** | 否则「精确命中优先」会继续用旧的 `.webm`，白做 |
| 不要改文件名、不要移动目录、不要放进子目录 | 同上 |
| 不要留下 `*-reenc*` 临时文件 | 只会在极少数中断时出现，可手动删 |

打包回 Mac 时只需回传 `game/data/video/` 里**新增的 `.mp4`**（约 0.6~1.2 GiB），
不需要把 4.7 GiB 源文件带回来。

---

## 9. 回退方案

1. **最快**：用 §3 里备份的 `game\data\video` 覆盖回去。
2. **彻底重建**（Mac 上）：
   ```bash
   python3 tools/asar_tool.py extract "/Users/ciscohe/Desktop/072 Project_NeetAndAngel/resources/app.asar" game --force
   python3 tools/transcode_audio.py game --jobs 6                      # 重建 m4a
   python3 tools/slim_game.py game --strip-electron --strip-ogg --apply  # 重做 Tier A
   ```
   源 `app.asar` 一直保留在 072 目录，不会被任何步骤修改。

---

## 10. 常见问题

| 现象 | 处理 |
|---|---|
| `Unknown encoder 'h264_nvenc'` | ffmpeg 不是含 NVENC 的构建；换 gyan.dev 的 `full` 版 |
| `Invalid preset` / preset 报错 | 该 ffmpeg 版本不认 `p7`；把命令里的 `-preset p7` 删掉（默认 p4） |
| `-multipass` 报错 | 删掉 `-multipass fullres` 再跑 |
| 编码失败且提示驱动 | 更新 NVIDIA 驱动到最新 Game Ready 版 |
| 输出比源还大 | CQ 太小 → 调大（h264 用 30、hevc 用 32） |
| 输出体积几乎没降 | 检查是否真的命中了 `--only-above-kbps` 选出的文件；也可能是 `-b:v 0` 被误删 |
| 手机上有画面没声音 | 检查音频参数是否被改动；应为 `-c:a aac -b:a 128k` |
| 某几个文件处理失败 | 脚本不会删原文件，直接重跑即可（其余已完成的会自动跳过） |

---

## 11. 预估收益汇总

| 阶段 | 体积 | 相对最初 |
|---|---|---|
| 最初（解包后） | 6.19 GiB | 100% |
| Tier A 已完成（删 ogg + Electron 残留） | **5.4 GiB** | 87.9% |
| ＋ 视频重编码（207 个，仅 H.264） | **约 3.6 GiB** | **约 58%** |
| ＋ 背景图转 JPEG（可选） | **约 3.4 GiB** | **约 55%** |

即：**最终可压到最初的一半左右，而游戏数据里的引用一个字节都没改。**

---

## 12. 本次不涉及但要知道的事

- 游戏资源的最终去处是 **iPhone 上 App 的 Documents 目录**（不是 App 包内），
  这样以后更新程序只需装 18 MB 的精简 IPA，资源和存档都不受影响。
- 资源目录的定位支持两种：App 包内优先，其次 `Documents/game`。
- 若资源本身有更新，需要删除 `Documents/game` 后重新放入（旧副本会拦住新资源）。
