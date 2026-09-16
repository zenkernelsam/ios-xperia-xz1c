# Handover · 全部 683 个视频以**更高画质**重压一遍（Windows 侧）

> **给 Windows 上的 AI Agent。**
>
> 前两份交接文档都已完成：
> - `HANDOVER_WINDOWS_VIDEO_SLIM.md`（207 个高码率 → H.264）✅
> - `HANDOVER_WINDOWS_VP9_TO_H264.md`（剩余 476 个 → H.264）✅
>
> **本次是新任务，目标完全不同：不是省体积，而是修画质。**

---

## 0. 一句话任务

从**原始安装包**重新取源，把**全部 683 个视频**用**更高画质**重压成 H.264，
让画面不再发软，同时把资源总量控制在 **3.5~4.5 GiB**。

---

## 0.5 【可直接粘给 Windows 上 AI Agent 的启动指令】

```text
克隆 https://github.com/zenkernelsam/Patch.git ，然后阅读并严格执行
NeetAndAngel_iOS/HANDOVER_WINDOWS_H264_HIGH_QUALITY.md 。要点：

1. **必须从原始安装的 app.asar 重新取源**，绝对不能拿现有的 mp4 再转一遍
   —— 那会变成真正的二次有损压缩，画质只会更差。这是本次任务最容易踩的坑。
2. 转码工具用本机剪映（JianyingPro）自带的 ffmpeg（驱动 596.49 只支持
   NVENC API 13.0，portable/nightly 要 13.1，不要 winget 重装）。
3. 解包必须用 tools/asar_tool.py，不要用 npx @electron/asar。
4. 先做 §3 的对账（与 docs/video_all_683.csv 逐项比对，必须 683 个全中）。
5. 先做 §4 的**试跑**：8 个样本 × CQ 18/21/24 三档，报告每档的体积比、
   VMAF、以及抽帧对比图 —— 等 Mac 侧定档后再跑 §5 全量。
6. 回传 incoming/data/video/*.mp4（683 个）。

遇到不符合预期的地方就停下来把命令和输出贴出来，不要自行绕过。
```

---

## 1. 为什么重压（背景，必须理解）

现在线上那份是**上一轮为了省体积**压的，码率砍得过狠：

| 批次 | 源（VP9） | 上一轮产物 | 码率变化 |
|---|---|---|---|
| 207 个高码率 | 2.954 GiB | 0.944 GiB | **−68%** |
| 476 个低码率 | 1.710 GiB | 0.948 GiB | **−45.9%** |
| 合计 | **4.67 GiB** | **1.89 GiB** | **0.41×** |

现场反馈：**画面明显发软（模糊）**。上一轮报的 VMAF 93.9~95.8 属于「良好」，
但动画片大量平坦色块，**VMAF 看着还行、观感已经明显变软**。

### 两个必须澄清的事实

1. **不存在链式二次压缩**：上一轮两批都是**从原始 VP9 转的**，每个文件的有损
   世代是 2（原始编码 + 一次转码），不是 3。
2. **但码率砍得太狠就是实打实的质量损失** —— 这才是模糊的成因。

### 本次目标

| 项 | 值 |
|---|---|
| 画质验收 | **VMAF ≥ 95**（对原版 VP9 计算） |
| 资源总量目标 | **3.5 ~ 4.5 GiB** |
| 折算到视频 | 2.79 ~ 3.79 GiB ⇒ **0.60 ~ 0.81× 源**（当前是 0.41×） |
| 分辨率 | **保持 1280×720**（源就是 720p，放大不会长出新细节） |

---

## 2. 环境准备

与上一轮相同，**直接复用结论，不要重装**：

- 本机驱动 **596.49** 只提供 NVENC API **13.0**；portable/nightly 的 ffmpeg
  要求 **13.1**，一开 `*_nvenc` 就报
  `Driver does not support the required nvenc API version`。
- **可用的是剪映自带的 ffmpeg**（已实测 `h264_nvenc` / `vp9_cuvid` / aac 都可用）。

```bat
ffmpeg -hide_banner -encoders | findstr nvenc
ffmpeg -hide_banner -hwaccels | findstr cuda
```

---

## 3. 取源 + 对账（**不通过就停手**）

```bat
git clone https://github.com/zenkernelsam/Patch.git
cd Patch\NeetAndAngel_iOS

python tools\asar_tool.py extract <原始安装>\resources\app.asar work
python tools\slim_game.py work --write-video-manifest work\manifest.csv --jobs 4
```

解包后 `work\data\video\` 应有 **683 个 `.webm`**（VP9 原版）。

**对账**（与 `docs/video_all_683.csv` 逐项比对相对路径 + 字节数）：

```bat
python -c "import csv;a={r['relpath']:r['bytes'] for r in csv.DictReader(open('work/manifest.csv',encoding='utf-8'))};b={r['relpath']:r['bytes'] for r in csv.DictReader(open('docs/video_all_683.csv',encoding='utf-8'))};print('清单',len(b),'解包',len(a));print('完全一致' if all(a.get(k)==v for k,v in b.items()) else '存在差异，停手')"
```

**必须看到「完全一致」**，且清单是 **683** 行。不一致就停手报差异。

---

## 4. 试跑：8 个样本 × 3 档（**必须先做，等 Mac 侧定档**）

### 4.1 抽样

按码率档各取 1~2 个，共 8 个（覆盖 400 ~ 9000+ kbps）：建议从
`docs/video_all_683.csv` 里按 `kbps` 排序后均匀取 8 个，复制到一个单独目录，
例如 `pilot/data/video/`。

### 4.2 三档各转一遍

**必须用三个独立目录**，每档各放一份同样的 8 个源：

```bat
:: 准备（同一批 8 个源，三个目录各放一份）
mkdir pilot18\data\video & mkdir pilot21\data\video & mkdir pilot24\data\video
copy samples\*.webm pilot18\data\video\
copy samples\*.webm pilot21\data\video\
copy samples\*.webm pilot24\data\video\

:: 三档各跑一次
py tools\slim_game.py pilot18 --video nvenc-h264 --crf 18 --gpu-decode --cap-factor 2.0 --apply --jobs 4
py tools\slim_game.py pilot21 --video nvenc-h264 --crf 21 --gpu-decode --cap-factor 2.0 --apply --jobs 4
py tools\slim_game.py pilot24 --video nvenc-h264 --crf 24 --gpu-decode --cap-factor 2.0 --apply --jobs 4
```

> **为什么必须分开三个目录**：脚本的规则是「产物先验证成功、再删源」——
> 跑完一档，那 8 个源 `.webm` 已经被删掉了。想在同一目录换档就得手工把源
> 拷回来，很容易出错。三个目录各跑一档最干净。

### 4.3 每档要报告的数据

| 项 | 说明 |
|---|---|
| **体积比** | `Σ产物 / Σ源`（这是定档的关键：目标 0.60~0.81×） |
| **VMAF** | 对**原版 VP9** 计算（`libvmaf`），报告 min/mean |
| **抽帧对比图** | 每档 1 组：从**同一个样本的同一时间点**抽 1 帧，原版 1 张 + 产物 1 张 |
| 编码耗时 | 每档总耗时 |

抽帧命令（时间点取 3 秒，或该视频的中段）：

```bat
ffmpeg -v error -y -ss 3 -i 样本源.webm -frames:v 1 源.png
ffmpeg -v error -y -ss 3 -i 产物.mp4  -frames:v 1 cq18.png
```

VMAF（需要带 libvmaf 的 ffmpeg；若剪映那套没有 libvmaf，就把
**抽帧对比图**作为画质证据，并说明 VMAF 不可用）：

```bat
ffmpeg -v error -i 产物.mp4 -i 样本源.webm -lavfi libvmaf -f null -
```

### 4.4 然后停下来

把以上数据贴回给 Mac 侧，**等定档结论**再执行 §5。不要自行选档。

---

## 5. 全量 683 个（定档后执行）

```bat
py tools\slim_game.py work --video nvenc-h264 --crf <定档值> --gpu-decode ^
  --cap-factor 2.0 --apply --jobs 4
```

（不带 `--only-above/below-kbps` ⇒ **处理全部 683 个**。）

**预期**：

| 项 | 期望 |
|---|---|
| 成功 / 失败 | **683 / 0** |
| 成功后 `work\data\video` | 683 个 `.mp4`、0 个 `.webm` |
| 视频总量 | **2.79 ~ 3.79 GiB**（即源的 0.60~0.81×） |
| 总耗时 | 上一轮 683 个约 14 分钟；本档码率更高，预计 **20~35 分钟** |
| 时长不一致 | 0 |

支持断点续跑（同名产物已存在则跳过）。

---

## 6. 回传

```
incoming/
└── data/
    └── video/
        └── *.mp4        ← 683 个，文件名与源 .webm 同基名
```

**不要回传** `.webm` 源、也不要回传 `data/` 下的其它东西。

```bat
dir /b /s incoming\data\video\*.mp4 | find /c /v ""      :: 应为 683
dir /b /s incoming\data\video\*.webm                     :: 应为空
```

---

## 7. 常见问题

| 现象 | 处理 |
|---|---|
| `Driver does not support the required nvenc API version` | 用的不是剪映那套 ffmpeg，换回 §2 |
| 数量不是 683 | **停手**，回 §3 对账 |
| VMAF 命令报 `No such filter: libvmaf` | 该 ffmpeg 没带 libvmaf；改用抽帧图作为画质证据并说明 |
| 某档体积比远超 0.81× | 正常（CQ18 会偏大）；三档数据一起给，Mac 侧会挑 |
| 单文件失败 | 失败文件的源会**保留**，可单独重跑 |

---

## 8. 验收清单（逐项打勾）

- [ ] ffmpeg 的 `h264_nvenc` 可用（复用剪映那套，未重装）
- [ ] **从原始 app.asar 重新取源**（不是拿现有 mp4 再转）
- [ ] 用 `asar_tool.py` 解包（未用 `npx @electron/asar`）
- [ ] 与 `docs/video_all_683.csv` 对账**完全一致，683 个全中**
- [ ] 试跑 3 档完成，数据（体积比 / VMAF / 抽帧图）已回报
- [ ] **等 Mac 侧定档后**才跑全量
- [ ] 全量 683 成功、失败 0
- [ ] 视频总量落在 2.79~3.79 GiB
- [ ] 回传 `incoming/data/video/*.mp4` 共 683 个
- [ ] 未改动 `data/video` 以外的任何文件

---

## 附：本机可算出的参考基线

| 项 | 值 |
|---|---|
| 源（原版 VP9） | 683 个 / **4.67 GiB** / 154 分钟 / 平均 4336 kbps |
| 上一轮产物（CQ26） | 683 个 / **1.89 GiB** = **0.41× 源** ← 画质偏软的元凶 |
| 本次目标带 | 视频 2.79~3.79 GiB = **0.60~0.81× 源** |
| 高档位参考 | CQ18 预计 ~1.0×+ 源；CQ21 预计 ~0.7×；CQ24 预计 ~0.5× |
| 排版预期 | H.264 High / yuv420p / 1280×720 / AAC-LC 128k / MP4 `+faststart` |

> 上面 CQ 与倍率的对应是**估算**，不是实测——真实数字以你的试跑为准，
> 这也是必须先试跑的原因。
