# Handover · 把剩下 476 个 VP9 视频统一转成 H.264（Windows 侧）

> **给 Windows 上的 AI Agent。**
>
> 上一份 `HANDOVER_WINDOWS_VIDEO_SLIM.md`（瘦身高码率的 207 个）**已完成**，本次是**新任务**，
> 两个任务的差别只有一点：
>
> | | 上次 | **本次** |
> |---|---|---|
> | 目的 | 省体积 | **兼容性**（顺带也省体积） |
> | 范围 | 207 个（码率 ≥5000 kbps） | **剩下 476 个（码率 <5000 kbps）** |
> | 产物 | `.mp4` | `.mp4` |
>
> **为什么必须全部是 H.264**：iOS 的原生播放器（AVFoundation）**不支持 VP9/WebM**。
> 当前 App 的视频全部由 WKWebView 的 `<video>` 播放，而它在 iOS 上会出现
> **「声音正常、画面长时间黑着不出」**的合成问题（已排查多轮：帧确实送达合成器、
> 元素可见且不透明、`translateZ(0)`／`will-change`／管线自愈均无效）。
> 因此要把播放改到**原生播放器**上 —— **前提就是所有视频都是 H.264/MP4**。
>
> **好消息**：本机实测这批转完**体积还会再降约 73%**，不是单纯为了兼容而付出代价。

---

## 0. 一句话任务

在 Windows 上把**剩下的 476 个 `.webm`（VP9）**用 NVENC 转成 **H.264/MP4**，
回传 `incoming/data/video/*.mp4`，交给 Mac 侧合并。

---

## 0.5 【可直接粘给 Windows 上 AI Agent 的启动指令】

```text
克隆 https://github.com/zenkernelsam/Patch.git ，然后阅读并严格执行
NeetAndAngel_iOS/HANDOVER_WINDOWS_VP9_TO_H264.md 。要点：

1. 转码工具用本机剪映（JianyingPro）自带的 ffmpeg——本机驱动 596.49 只支持
   NVENC API 13.0，portable/nightly 的 ffmpeg 要 13.1，一开就报错。
   不要 winget install，直接用剪映那套。
2. 解包必须用 tools/asar_tool.py，绝对不要用 npx @electron/asar
   （会静默产出体积正确、内容全零的伪文件）。
3. 先做 §3.2 的对账：把解包结果与 docs/video_todo_h264.csv 逐项比对，
   必须完全一致才能往下走；不一致就停下来问我。
4. 先 --limit 5 试跑，按 §4 验收；通过后再全量转那 476 个。
5. 回传目录必须是 incoming/data/video/*.mp4（只回传新生成的 mp4）。

文档里每一步都写了明确的验收标准与预期数字（数量、体积、时长）。
**遇到不符合预期的地方就停下来把命令和输出贴出来，不要自行绕过。**
```

---

## 1. 任务边界

### 要做

1. 从**原始安装**解包出 `data/video/`（不要用 Mac 上那份，那份已经改过了）。
2. 用 `tools/slim_game.py` 只处理**码率 <5000 kbps 的 476 个**。
3. 全程**只碰 `data/video`**，其它目录一个字节都不要动。
4. 回传**新生成的 476 个 `.mp4`**。

### 绝对不要做

| 不要 | 原因 |
|---|---|
| 重新处理**那 207 个** | 已在上次完成并合并进 Mac 侧资源，重做会引入不必要的差异 |
| 改动 `data/system/Config.tjs`、`data/scenario/`、图片 | 与本次任务无关，改了会让 Mac 侧的对账失效 |
| 用 `npx @electron/asar extract` 解包 | 本作 asar 头部的 `offset` 是**字符串**，会静默产出「体积正确、内容全零」的伪文件（上次实为 942 个文件全是 0 字节）。**必须用 `tools/asar_tool.py`** |
| 只转一部分就回传 | Mac 侧要按 476 个整体校验，缺一个都会拦住 |
| 让 ffmpeg 重采样音频 | 命令里已固定 `-c:a aac -b:a 128k`，不要另加参数 |

---

## 2. 环境准备

### 2.1 ffmpeg —— **直接复用上次已验证的结论，不要重装**

上次在这台机器上踩过一个坑，结论仍然有效：

- 本机驱动 **596.49** 只提供 NVENC API **13.0**；
- 而 portable/nightly 的 ffmpeg 要求 API **13.1**，一开 `*_nvenc` 就报
  `Driver does not support the required nvenc API version. Required: 13.1 Found: 13.0`；
- **可用的是本机剪映（JianyingPro）自带的 ffmpeg**：经实编码验证 `h264_nvenc`
  可用，且具备 aac 编码、VP9 解码、mp4+faststart。

所以：**把 JianyingPro 自带 ffmpeg 所在目录加入 PATH 即可**，不要去 `winget install`。

先自证可用：

```bat
ffmpeg -hide_banner -encoders | findstr nvenc
ffmpeg -hide_banner -hwaccels | findstr cuda
```

### 2.2 取得脚本

```bat
git clone https://github.com/zenkernelsam/Patch.git
cd Patch\NeetAndAngel_iOS
```

---

## 3. 取源 + 与清单对账（**不通过就停手**）

### 3.1 解包

```bat
python tools\asar_tool.py info    <原始安装>\resources\app.asar
python tools\asar_tool.py extract <原始安装>\resources\app.asar work
```

解包后应有 `work\data\video\` 下 **683 个 `.webm`**。

### 3.2 对账（这一步是硬门槛）

仓库里 `docs/video_todo_h264.csv` 是**本次要处理的精确清单**（476 行）。
先核对它与你的解包结果是否**逐个吻合**（相对路径 + 字节数）：

```bat
python tools\slim_game.py work --write-video-manifest work\manifest.csv --jobs 4
python -c "import csv;a={r['relpath']:r['bytes'] for r in csv.DictReader(open('work/manifest.csv',encoding='utf-8'))};b={r['relpath']:r['bytes'] for r in csv.DictReader(open('docs/video_todo_h264.csv',encoding='utf-8'))};print('清单',len(b),'解包',len(a));print('完全一致' if all(a.get(k)==v for k,v in b.items()) else '存在差异，停手')"
```

**必须看到「完全一致」。** 若不一致，说明两侧不是同一份资源——**停手并把差异贴出来**，
不要继续往下跑（版本不同的视频混在一起会极难定位）。

### 3.3 先确认待处理数量

```bat
python tools\slim_game.py work --video nvenc-h264 --only-below-kbps 5000
```

应输出：

```
  <5000 kbps 待处理: 476 个 / 1.7 GiB（占视频 100.0%）
```

> 注：`--only-below-kbps 5000` 就是本次的选批条件。它天然排除了那 207 个
> （那批码率 ≥5000，已被上次处理），所以**不会重复劳动**。

---

## 4. 试跑 5 个（必须先做）

```bat
python tools\slim_game.py work --video nvenc-h264 --crf 26 --gpu-decode ^
  --only-below-kbps 5000 --limit 5 --apply --jobs 4
```

**验收标准**：

| 项 | 期望 |
|---|---|
| 5 个都成功 | 没有 `编码失败` |
| 体积 | **明显变小**（本机实测这批平均降 **约 73%**） |
| 时长 | 与源一致（Mac 侧会用 ffprobe 逐个比对，差 >0.5 秒会被拒收） |

**抽样看一眼画质**（可选但建议）：随便抽一个转后的 `.mp4` 播一下，
确认没有明显块状/闪烁。

> 参考数据：本机用 `libx264 CRF 26` 试转 8 个覆盖全码率档的样本，
> 39.4 MiB → 10.7 MiB（**−72.8%**），单个文件变化在 −48.7% ~ −88.5% 之间。
> 你那边用 NVENC，结果应当接近。

---

## 5. 全量跑 476 个

```bat
py tools\slim_game.py work --video nvenc-h264 --crf 26 --gpu-decode ^
  --only-below-kbps 5000 --apply --jobs 4
```

- 上次 207 个只用约 **4 分钟**；这次 476 个、总时长 98.5 分钟，预计 **10 分钟以内**。
- 支持断点续跑：中断后重跑会跳过已生成的同名 `.mp4`。
- 每个文件编码成功且产物非空，才会删除源 `.webm`（先验后删）。

**跑完必须核对**：

| 项 | 期望值 |
|---|---|
| 成功数 | **476**，失败 0 |
| `work\data\video\*.mp4` | 476 个 |
| `work\data\video\*.webm` | **0 个**（都被替换掉了） |
| 总体积 | 从 1.71 GiB 降到约 **0.45~0.55 GiB**（降 65%~75%） |

若体积几乎没降（例如只降了 5% 以内），说明编码参数没生效——**先停下来贴出命令与结果**。

---

## 6. 回传

### 目录结构（必须遵守）

```
incoming/
└── data/
    └── video/
        ├── mov_203_1.mp4          ← 文件名与源 mov_203_1.webm 同基名
        └── …（共 476 个）
```

**不要回传** 源 `.webm`、也不要回传 `data/` 下的其它东西。

### 回传前自检

```bat
dir /b /s incoming\data\video\*.mp4 | find /c /v ""      :: 应为 476
dir /b /s incoming\data\video\*.webm                     :: 应为空
```

---

## 7. Mac 侧会做什么（你不需要做）

1. `tools/merge_incoming.py` 把回传的 `.mp4` 与现有资源对位合并（同基名替换）；
   它会校验非空、时长与源一致、只替换不新增，不通过的文件会被拒绝并列出原因。
2. 全量服务审计 + 浏览器端到端验证（进游戏、过场视频、存档）。
3. 重新出 IPA。

> 合并的安全性前提：`data/video` 从未被任何瘦身步骤改动过，
> 这已在 Mac 侧用 SHA-256 与源 `app.asar` 逐字节核对确认。

---

## 8. 常见问题

| 现象 | 处理 |
|---|---|
| `Driver does not support the required nvenc API version` | 你用的不是剪映那套 ffmpeg，换回 §2.1 的构建 |
| `Unknown encoder 'h264_nvenc'` | 同上 |
| `-preset p7` 不被识别 | 删掉 `-preset p7`（默认 p4，画质略降、速度更快） |
| 单个文件失败 | 看报错；失败文件的源 `.webm` 会**保留**，可单独重跑 |
| `--only-below-kbps` 数量不是 476 | **停手**，说明资源版本不符（回到 §3.2 对账） |

---

## 9. 验收清单（逐项打勾）

- [ ] ffmpeg 的 `h264_nvenc` 可用（复用剪映自带构建，未重装）
- [ ] 用 `asar_tool.py` 解包，**没有**用 `npx @electron/asar`
- [ ] `docs/video_todo_h264.csv` 与解包结果**逐项完全一致**（476 个）
- [ ] `--only-below-kbps 5000` 报出 **476 个 / 1.7 GiB**
- [ ] 试跑 5 个成功、时长一致、体积明显变小
- [ ] 全量 476 个成功、失败 0
- [ ] `work\data\video` 下只剩 476 个 `.mp4`、没有 `.webm`
- [ ] 总体积降到 0.45~0.55 GiB
- [ ] 回传目录结构为 `incoming/data/video/*.mp4`，共 476 个
- [ ] 未改动 `data/video` 以外的任何文件

---

## 附：本机实测数据（供你判断结果是否合理）

| 项 | 值 |
|---|---|
| 待处理 | 476 个 / 1.71 GiB / 总时长 98.5 分钟 / 平均 2490 kbps |
| 码率范围 | 402 ~ 4999 kbps |
| 本机 8 样本试转（libx264 CRF 26） | 39.4 MiB → 10.7 MiB（**−72.8%**） |
| 外推全量 | 1.71 GiB → **约 0.47 GiB** |
| 排版预期 | H.264 High / yuv420p / 1280×720 / 24fps / AAC-LC 128k / `+faststart` |
