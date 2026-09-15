#!/usr/bin/env python3
"""NeetAndAngel iOS 移植 · 资源瘦身工具

为什么能瘦、以及为什么安全
--------------------------
体积集中在三处（实测）：`data/video` 4.67 GiB / `data/sound` 1008 MiB /
`data/bgimage` 314 MiB。分别有三种互不干扰的处理：

1. **删 Electron 残留与 Ogg 音频**（零风险）
   `node_modules/`、`main.js`、`package.json`、`*.icns/*.ico` 都是桌面端
   Electron 的东西，`index.html` 一个都不加载；`.ogg` 则是因为引擎在 Safari
   分支会把所有 `.ogg` 请求改写成 `.m4a`（kag.tag_audio.js 的 replaceAll），
   所以 iOS 上永远不会去读它。浏览器实测：这三类请求次数均为 0。

2. **背景图 PNG -> JPEG**（有损，收益极大：样本约为原体积的 19%）
   仅对**确认无 alpha** 的图执行；有 alpha 的一律保持 PNG。

3. **视频重编码**（有损，收益最大；实测可降到 23~40%）
   原码率异常高（平均 3464 kbps、最高 20000 kbps，720p VP9），
   用 CRF 质量档重编码收益巨大。默认走 H.264/MP4：
   libx264 实测比 libvpx-vp9 快约 4 倍、体积基本持平，
   而且 H.264 在 iPhone 上是**硬件解码**（更省电、更稳），
   VP9 只能软解。

为什么不需要改游戏数据里的任何引用
----------------------------------
剧本里有 229 处图片路径是 `[eval]` 动态拼的，逐处改写风险太高。
因此改由 `lib/local_server.dart` 做「同基名换扩展名」回退：
请求 `x.png` 但磁盘上只有 `x.jpg` 时，直接服务 `x.jpg` 并返回 image/jpeg。
所以本工具**只增删资源文件，绝不改动 .ks / 引擎**。

安全原则
--------
* **绝不先删后验**：删任何文件之前，必须先确认替代文件已存在且非空可读。
* **可重复执行**：已处理过的会跳过，中断后再跑不会重复劳动。
* **默认 dry-run**：不带 --apply 时只报告计划，不动任何文件。

用法
    # 先看计划（不改文件）
    python3 tools/slim_game.py game --report

    # 零风险部分
    python3 tools/slim_game.py game --strip-electron --strip-ogg --apply

    # 背景图转 JPEG（q92 实测约为原体积 19%）
    python3 tools/slim_game.py game --images-to-jpeg --jpeg-quality 92 --apply

    # 视频重编码（默认建议只动码率异常的那批；可中断续跑）
    # 先 --limit 2 试跑两个、抽看质量与体积，确认后再去掉 --limit 全量跑。
    python3 tools/slim_game.py game --video h264 --only-above-kbps 5000 --limit 2 --apply
    python3 tools/slim_game.py game --video h264 --only-above-kbps 5000 --apply

    # Windows + NVIDIA：用 GPU 编码，快一个数量级
    python3 tools/slim_game.py game --video nvenc-h264 --only-above-kbps 5000 --apply
    python3 tools/slim_game.py game --video nvenc-hevc --only-above-kbps 5000 --apply

    # 解码也交给 GPU（NVDEC）：源是 VP9 时加 --gpu-decode，CPU 只负责搬运与封装
    python3 tools/slim_game.py game --video nvenc-h264 --gpu-decode --only-above-kbps 5000 --apply

支持的编码器（--video）：
    h264         libx264，软件，质量/体积最划算，但慢
    vp9          libvpx-vp9，软件，体积与 h264 持平但慢得多；保持 .webm 扩展名
    nvenc-h264   NVIDIA GPU，快，同画质体积略大
    nvenc-hevc   NVIDIA GPU，体积再小约 25%（iOS 已原生支持 HEVC）
"""

from __future__ import annotations

import argparse
import collections
import json
import os
import shutil
import subprocess
import sys
import threading
import time
from concurrent.futures import ThreadPoolExecutor

# 判定「无 alpha」的 pix_fmt 白名单。刻意用白名单而不是黑名单：
# 出现没见过的格式时应当保守地保持 PNG，而不是冒险转成 JPEG 丢掉透明通道。
OPAQUE_PIX_FMTS = {"rgb24", "gray", "gray16be", "gray16le", "rgb48be", "rgb48le", "bgr24"}

# 视频编码方案表。
#   名称 -> (输出扩展名, 质量参数前缀, 其余 ffmpeg 参数)
# 质量参数统一在最后拼一个数值：
#   libx264/libvpx 用 -crf；NVENC 用 -rc vbr -cq。
# 实测参考（本机软件编码，1280x720）：
#   h264      → 样本降到 23~40%，比 vp9 快约 4 倍
#   vp9       → 体积与 h264 基本持平，但慢很多；优势是保持 .webm 扩展名
#   nvenc-*   → 同画质体积略大于 libx264，但速度快一个数量级（Windows + NVIDIA）
# 目标是把 5~20 Mbps 的异常码率降到合理档位，NVENC 的这点体积劣势无关紧要。
VIDEO_ENCODERS: dict[str, tuple[str, list[str], list[str]]] = {
    "h264": (
        ".mp4",
        ["-crf"],
        ["-c:v", "libx264", "-preset", "medium",
         "-c:a", "aac", "-b:a", "128k", "-movflags", "+faststart"],
    ),
    "vp9": (
        ".webm",
        ["-crf"],
        ["-c:v", "libvpx-vp9", "-b:v", "0", "-row-mt", "1", "-cpu-used", "2",
         "-c:a", "copy"],
    ),
    "nvenc-h264": (
        ".mp4",
        ["-rc", "vbr", "-cq"],
        ["-c:v", "h264_nvenc",
         # p7 = 最慢/最好质量。GPU 编码时间本来就很短，没理由不用最高档；
         # 若显卡或 ffmpeg 版本不认 p7，删掉 -preset 参数即可（默认 p4）。
         "-preset", "p7", "-tune", "hq", "-multipass", "fullres",
         "-profile:v", "high", "-pix_fmt", "yuv420p", "-b:v", "0",
         "-c:a", "aac", "-b:a", "128k", "-movflags", "+faststart"],
    ),
    "nvenc-hevc": (
        ".mp4",
        ["-rc", "vbr", "-cq"],
        ["-c:v", "hevc_nvenc",
         "-preset", "p7", "-tune", "hq", "-multipass", "fullres",
         # iOS 只认 8-bit Main profile，且 MP4 里必须是 hvc1 标签
         # （Apple 平台不播 hev1），两个都是必需的。
         "-profile:v", "main", "-pix_fmt", "yuv420p", "-b:v", "0",
         "-c:a", "aac", "-b:a", "128k", "-movflags", "+faststart",
         "-tag:v", "hvc1"],
    ),
}


def human(size: float) -> str:
    value = float(size)
    for unit in ("B", "KiB", "MiB", "GiB"):
        if value < 1024 or unit == "GiB":
            return f"{value:.1f} {unit}"
        value /= 1024
    return f"{value:.1f} GiB"


def section(title: str) -> None:
    print(f"\n{'=' * 72}\n{title}\n{'=' * 72}")


def all_files(root: str):
    for dirpath, _dirnames, filenames in os.walk(root):
        for name in filenames:
            yield os.path.join(dirpath, name)


def total_size(root: str) -> tuple[int, int]:
    count = size = 0
    for path in all_files(root):
        try:
            size += os.path.getsize(path)
            count += 1
        except OSError:
            pass
    return count, size


def probe_pix_fmt(path: str) -> str | None:
    try:
        result = subprocess.run(
            ["ffprobe", "-v", "error", "-select_streams", "v",
             "-show_entries", "stream=pix_fmt", "-of", "csv=p=0", path],
            stdout=subprocess.PIPE, stderr=subprocess.DEVNULL, check=False,
        )
    except FileNotFoundError:
        return None
    if result.returncode != 0:
        return None
    return result.stdout.decode("utf-8", "ignore").strip() or None


def report(root: str) -> None:
    section("体积构成与可省估算")
    counter: dict[str, list[int]] = collections.defaultdict(lambda: [0, 0])
    for path in all_files(root):
        extension = os.path.splitext(path)[1].lower() or "(无)"
        counter[extension][0] += 1
        counter[extension][1] += os.path.getsize(path)
    _files, total = total_size(root)
    print(f"{'扩展名':<12}{'数量':>8}{'体积':>13}{'占比':>8}")
    for extension, (count, size) in sorted(counter.items(), key=lambda kv: -kv[1][1])[:10]:
        print(f"{extension:<12}{count:>8}{human(size):>13}{size / total * 100:>7.1f}%")
    print(f"{'总计':<12}{_files:>8}{human(total):>13}")


def strip_electron(root: str, apply: bool) -> int:
    section("① 删除 Electron 残留与桌面图标（零风险）")
    targets: list[str] = []
    for name in ("main.js", "package.json"):
        candidate = os.path.join(root, name)
        if os.path.exists(candidate):
            targets.append(candidate)
    node_modules = os.path.join(root, "node_modules")
    if os.path.isdir(node_modules):
        targets.append(node_modules)
    for path in all_files(root):
        if path.lower().endswith((".icns", ".ico")):
            targets.append(path)

    freed = 0
    for path in targets:
        if os.path.isdir(path):
            for item in all_files(path):
                freed += os.path.getsize(item)
            if apply:
                shutil.rmtree(path)
        else:
            freed += os.path.getsize(path)
            if apply:
                os.remove(path)
    print(f"  目标 {len(targets)} 项，可释放 {human(freed)}")
    for path in targets[:6]:
        print(f"    · {os.path.relpath(path, root)}")
    if len(targets) > 6:
        print(f"    …（其余 {len(targets) - 6} 项）")
    return freed


def strip_ogg(root: str, apply: bool) -> int:
    """删 .ogg 的前提是**同名 .m4a 已存在且非空**。"""
    section("② 删除 Ogg 音频（引擎在 Safari 只读 .m4a）")
    paired: list[tuple[str, str, int]] = []
    unpaired: list[str] = []
    for path in all_files(root):
        if not path.lower().endswith(".ogg"):
            continue
        target = path[: -len(".ogg")] + ".m4a"
        if os.path.exists(target) and os.path.getsize(target) > 0:
            paired.append((path, target, os.path.getsize(path)))
        else:
            unpaired.append(path)

    freed = sum(item[2] for item in paired)
    print(f"  有对应 m4a 可删 : {len(paired)} 个 / {human(freed)}")
    print(f"  缺 m4a 不能删   : {len(unpaired)} 个")
    for path in unpaired[:8]:
        print(f"    ! 保留 {os.path.relpath(path, root)}（缺同名 m4a）")
    if unpaired:
        print("    提示：先跑 python3 tools/transcode_audio.py game 补齐 m4a 再瘦身。")
    if apply:
        for path, _target, _size in paired:
            os.remove(path)
        print(f"  已删除 {len(paired)} 个 .ogg")
    return freed


def images_to_jpeg(root: str, quality: int, apply: bool, jobs: int,
                   subdirs: list[str]) -> int:
    section(f"③ 背景图 PNG -> JPEG q{quality}（仅无 alpha 的图）")
    targets: list[str] = []
    for subdir in subdirs:
        base = os.path.join(root, subdir)
        if not os.path.isdir(base):
            continue
        targets.extend(p for p in all_files(base) if p.lower().endswith(".png"))
    targets.sort()
    if not targets:
        print("  未找到 PNG")
        return 0

    def decide(path: str) -> tuple[str, str | None, int]:
        fmt = probe_pix_fmt(path)
        return path, fmt, os.path.getsize(path)

    with ThreadPoolExecutor(max_workers=jobs) as pool:
        decided = list(pool.map(decide, targets))

    convertible = [item for item in decided if item[1] in OPAQUE_PIX_FMTS]
    keep = [item for item in decided if item[1] not in OPAQUE_PIX_FMTS]
    potential = sum(item[2] for item in convertible)
    print(f"  无 alpha、可转 : {len(convertible)} 个 / 原始 {human(potential)}")
    print(f"  有 alpha/未知  : {len(keep)} 个，保持 PNG 不动")
    formats = collections.Counter(item[1] for item in decided)
    print(f"  pix_fmt 分布   : {dict(formats.most_common(6))}")

    if not apply:
        # 估算必须用「转换后的体积」而不是原始体积，否则会把可省量夸大成 100%。
        # 系数来自本机实测（bgimage 抽 4 个最大的）：q92 约剩 19%、q88 约剩 12%。
        ratio = 0.19 if quality >= 90 else 0.12
        estimated = int(potential * ratio)
        print(f"  预估：{human(potential)} -> 约 {human(estimated)}"
              f"，可省约 {human(potential - estimated)}（有损，q{quality}；系数取自实测）")
        return potential - estimated

    conv_args = ["-c:v", "mjpeg", "-q:v", str(max(2, min(31, round((100 - quality) * 31 / 100))))]
    freed = 0
    for index, (path, _fmt, size) in enumerate(convertible, 1):
        output = path[: -len(".png")] + ".jpg"
        if os.path.exists(output) and os.path.getsize(output) > 0:
            os.remove(path)  # 上次已转换过，补删源文件
            freed += size
            continue
        code = subprocess.run(
            ["ffmpeg", "-hide_banner", "-loglevel", "error", "-y",
             "-i", path, *conv_args, output],
            stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL, check=False,
        ).returncode
        # 先验后删：转换必须成功且产物非空，才允许删掉原 PNG。
        if code == 0 and os.path.exists(output) and os.path.getsize(output) > 0:
            os.remove(path)
            freed += size - os.path.getsize(output)
        else:
            print(f"    ! 转换失败，保留原图：{os.path.relpath(path, root)}")
        if index % 100 == 0 or index == len(convertible):
            print(f"    进度 {index}/{len(convertible)}  已省 {human(freed)}", flush=True)
    return freed


def video_bitrate(path: str) -> tuple[str, int, float]:
    """返回 (路径, 字节数, 时长秒)。用于算码率并决定是否值得重编码。"""
    duration = 0.0
    try:
        result = subprocess.run(
            ["ffprobe", "-v", "error", "-show_entries", "format=duration",
             "-of", "json", path],
            stdout=subprocess.PIPE, stderr=subprocess.DEVNULL, check=False,
        )
        if result.returncode == 0:
            duration = float(
                json.loads(result.stdout.decode("utf-8", "ignore"))
                .get("format", {}).get("duration") or 0
            )
    except (ValueError, json.JSONDecodeError, OSError):
        duration = 0.0
    try:
        size = os.path.getsize(path)
    except OSError:
        size = 0
    return path, size, duration


# 码率分档：本作实测分布很宽（637kbps ~ 20000kbps），
# 分档展示才能看出「值得动的其实是哪一段」。
BITRATE_BUCKETS = [(0, 1000), (1000, 2000), (2000, 3000),
                   (3000, 5000), (5000, 8000), (8000, 10 ** 9)]


def write_video_manifest(root: str, output: str, jobs: int, threshold: int) -> int:
    """把 data/video 下的视频清单写成 CSV。

    用途是**跨机器一致性校验**：Windows 那边重新解包后先生成一份清单，
    与本仓已提交的那份逐行对账。若文件数/文件名/字节数不一致，
    说明两侧拿到的不是同一份资源（例如游戏版本不同），必须先查清楚再动手，
    否则会把不同版本的视频混进同一份资源里。
    """
    video_dir = os.path.join(root, "data", "video")
    if not os.path.isdir(video_dir):
        print(f"[ERROR] 找不到 {video_dir}", file=sys.stderr)
        return 1
    sources = sorted(
        path for path in all_files(video_dir) if path.lower().endswith(".webm")
    )
    print(f"正在统计 {len(sources)} 个视频…", flush=True)
    with ThreadPoolExecutor(max_workers=jobs) as pool:
        probed = list(pool.map(video_bitrate, sources))

    os.makedirs(os.path.dirname(os.path.abspath(output)) or ".", exist_ok=True)
    rows = 0
    with open(output, "w", encoding="utf-8", newline="") as handle:
        handle.write("relpath,bytes,seconds,kbps,over_threshold\n")
        for path, size, seconds in probed:
            relative = os.path.relpath(path, root).replace(os.sep, "/")
            kbps = (size * 8 / seconds / 1000) if seconds > 0 else 0
            handle.write(
                f"{relative},{size},{seconds:.3f},{kbps:.1f},"
                f"{'yes' if kbps >= threshold else 'no'}\n"
            )
            rows += 1
    print(f"已写入 {output}（{rows} 行）")
    print("用途：Windows 端解包后重新生成一份并逐行对账，确认两侧是同一份资源。")
    return 0


def video_reencode(root: str, encoder: str, crf: int, jobs: int, apply: bool,
                   min_kbps: int = 0, limit: int = 0, gpu_decode: bool = False,
                   max_kbps: int = 0, cap_factor: float = 0.0) -> int:
    section(f"④ 视频重编码 -> {encoder}（质量值 {crf}）")
    if encoder not in VIDEO_ENCODERS:
        print(f"  [ERROR] 未知编码器 {encoder}；可用：{', '.join(VIDEO_ENCODERS)}")
        return 0
    extension, quality_args, codec_args = VIDEO_ENCODERS[encoder]
    # GPU 解码（NVDEC）：把 VP9 解码也交给 GPU，CPU 只做搬运与封装。
    # 这是输入侧选项，必须放在 -i 之前；只对 VP9 源有效（本作视频全部是 VP9 webm）。
    # 默认关闭，保证与交接文档的命令行完全一致；显卡不支持时 ffmpeg 会报错，
    # 加 --gpu-decode 才启用，不加即退化为原来的 CPU 软解。
    decode_args = ["-c:v", "vp9_cuvid"] if gpu_decode else []
    if gpu_decode:
        print("  GPU 解码：启用 NVDEC(vp9_cuvid)，解码与编码都在 GPU 上")
    sources = sorted(
        path for path in all_files(os.path.join(root, "data", "video"))
        if path.lower().endswith(".webm")
    )
    if not sources:
        print("  未找到 webm")
        return 0

    print("  正在统计码率（只读文件头，不改动任何文件）…", flush=True)
    with ThreadPoolExecutor(max_workers=jobs) as pool:
        probed = [item for item in pool.map(video_bitrate, sources) if item[2] > 0]
    if not probed:
        print("  [ERROR] 无法获取任何视频时长，请确认 ffprobe 可用")
        return 0

    total_bytes = sum(item[1] for item in probed)
    total_seconds = sum(item[2] for item in probed)
    print(f"  源 {len(probed)} 个 / {human(total_bytes)} / 总时长 {total_seconds / 3600:.2f} 小时"
          f" / 平均 {total_bytes * 8 / total_seconds / 1000:.0f} kbps")
    print(f"  {'码率档':<16}{'个数':>6}{'体积':>12}{'占视频':>8}")
    for low, high in BITRATE_BUCKETS:
        bucket = [r for r in probed if low <= r[1] * 8 / r[2] / 1000 < high]
        bucket_bytes = sum(r[1] for r in bucket)
        label = f"{low}-{high}" if high < 10 ** 9 else f">{low}"
        print(f"  {(label + ' kbps'):<16}{len(bucket):>6}"
              f"{human(bucket_bytes):>12}{bucket_bytes / total_bytes * 100:>7.1f}%")

    # 选批：min_kbps 与 max_kbps 互斥（同时给以后者为准）。
    # max_kbps 是为“把剩下那批低码率素材也转成 H.264”准备的：
    # 本作 683 个视频里 207 个高码率的已转，剩下 476 个都低于 5000 kbps。
    if min_kbps > 0:
        selected = [r for r in probed if r[1] * 8 / r[2] / 1000 >= min_kbps]
        range_label = f"≥{min_kbps} kbps"
    elif max_kbps > 0:
        selected = [r for r in probed if r[1] * 8 / r[2] / 1000 < max_kbps]
        range_label = f"<{max_kbps} kbps"
    else:
        selected = list(probed)
        range_label = "全部"
    selected_bytes = sum(r[1] for r in selected)
    print(f"  {range_label} 待处理: {len(selected)} 个 / {human(selected_bytes)}"
          f"（占视频 {selected_bytes / total_bytes * 100:.1f}%）")
    if limit > 0 and limit < len(selected):
        print(f"  试跑模式 --limit {limit}：本次只处理前 {limit} 个"
              "（建议先试跑、抽看质量与体积，确认后再去掉 --limit 全量跑）")
        selected = selected[:limit]
        selected_bytes = sum(r[1] for r in selected)
    if min_kbps <= 0 and max_kbps <= 0:
        print("  提示：加 --only-above-kbps 5000 可只动码率异常的那批，"
              "耗时与画质风险都降到约 1/3；"
              "加 --only-below-kbps 5000 则相反，只动低码率那批。")

    if not apply:
        if max_kbps > 0:
            # 这批是“为了统一成 H.264（以便原生播放）”而转，目标不是省体积。
            # 而且低码率素材用 CQ 重编码**很可能反而变大**（H.264 的码率效率
            # 低于 VP9），所以这里**不给“可省”预估**，免得误导。
            print("  注意：这批的目的是统一编码，不是省体积——“预估可省”不适用。")
            print("  建议先 --limit 5 试跑看实际数字，并用 --cap-factor 1.2 "
                  "给单文件码率设上限，避免整体膨胀。")
        else:
            # 实测样本降到 23~40%；高码率文件通常更乐观，这里保守按省 60% 估。
            print(f"  预估可省 {human(selected_bytes * 0.6)} ~ "
                  f"{human(selected_bytes * 0.77)}（有损）")
        print(f"  输出扩展名 {extension}；同名输出已存在则跳过（断点续跑）")
        return 0

    freed = 0
    failures: list[str] = []
    lock = threading.Lock()
    started = time.monotonic()
    done = 0

    def encode(item: tuple[str, int, float]) -> tuple[str, int, str | None]:
        # 注意：probed 存的是 3 元组（路径 / 字节 / 秒），码率是现算的。
        # 这里曾经按 4 元组解包，结果是每个文件都抛 ValueError 而失败
        # （本地跑一次测试就抓到了，没带到对方机器上）。
        path, src_bytes, src_seconds = item
        src_kbps = src_bytes * 8 / src_seconds / 1000 if src_seconds > 0 else 0
        # 输出与源同扩展名时（如 vp9 保持 .webm），输出路径会与输入重合：
        # 直接 `ffmpeg -i x.webm ... x.webm` 会把输入覆盖掉，是致命的。
        # 因此写到临时文件，成功后用 os.replace 原子替换。
        in_place = os.path.splitext(path)[1].lower() == extension
        output = path if in_place else os.path.splitext(path)[0] + extension
        target = (path + "-reenc" + extension) if in_place else output

        # 断点续跑：输出已存在且非空即视为完成。
        if os.path.exists(target) and os.path.getsize(target) > 0:
            return path, 0, "已存在"
        if os.path.exists(target):
            os.remove(target)

        # 码率上限：低码率素材用固定 CQ 重编码**可能反而变大**——
        # VP9 在同画质下的码率效率高于 H.264，所以拿 CQ 直接转很容易膨胀。
        # cap_factor 按「源码率的倍数」给一个 VBV 上限，保证单个文件不会胀。
        # 0 表示不限（高码率那批不需要，它们本来就在降）。
        cap_args: list[str] = []
        if cap_factor > 0 and src_kbps > 0:
            cap = max(200, int(src_kbps * cap_factor))
            cap_args = ["-maxrate", f"{cap}k", "-bufsize", f"{cap * 2}k"]

        before = os.path.getsize(path)
        code = subprocess.run(
            ["ffmpeg", "-hide_banner", "-loglevel", "error", "-y",
             *decode_args, "-i", path, *codec_args, *quality_args, str(crf),
             *cap_args, target],
            stdout=subprocess.DEVNULL, stderr=subprocess.PIPE, check=False,
        ).returncode
        # 先验后删：编码必须成功且产物非空，才允许动原文件。
        if code != 0 or not os.path.exists(target) or os.path.getsize(target) == 0:
            if os.path.exists(target):
                os.remove(target)
            return path, 0, "编码失败（检查 ffmpeg 是否支持该编码器）"
        after = os.path.getsize(target)
        if in_place:
            os.replace(target, output)
        os.remove(path)
        return path, before - after, None

    with ThreadPoolExecutor(max_workers=jobs) as pool:
        for path, saved, error in pool.map(encode, selected):
            done += 1
            if error == "已存在":
                continue
            if error:
                failures.append(path)
                print(f"    ! {os.path.relpath(path, root)} :: {error}")
                continue
            with lock:
                freed += saved
            if done % 10 == 0 or done == len(selected):
                elapsed = time.monotonic() - started
                print(f"    {done}/{len(selected)}  已省 {human(freed)}"
                      f"  用时 {elapsed / 60:.1f} 分", flush=True)

    if failures:
        print(f"  失败 {len(failures)} 个（原文件已保留）")
    return freed


def main() -> int:
    parser = argparse.ArgumentParser(description="NeetAndAngel 资源瘦身（默认只报告）")
    parser.add_argument("root", help="解包后的 game 目录")
    parser.add_argument("--apply", action="store_true", help="真正执行（默认 dry-run）")
    parser.add_argument("--report", action="store_true", help="只打印体积构成")
    parser.add_argument("--strip-electron", action="store_true")
    parser.add_argument("--strip-ogg", action="store_true")
    parser.add_argument("--images-to-jpeg", action="store_true")
    parser.add_argument("--jpeg-quality", type=int, default=92)
    parser.add_argument("--image-dirs", default="data/bgimage",
                        help="参与转 JPEG 的目录（逗号分隔，默认只动背景图）")
    parser.add_argument("--video", choices=sorted(VIDEO_ENCODERS),
                        help="重编码视频；nvenc-* 为 GPU 编码（Windows + NVIDIA 推荐）")
    parser.add_argument("--crf", type=int, default=None,
                        help="质量值：libx264/vp9 用 CRF（26 较好）；"
                             "NVENC 用 CQ（h264 建议 26，hevc 建议 28）")
    parser.add_argument("--only-above-kbps", type=int, default=0,
                        help="只重编码码率高于该值的视频（0=全部）；"
                             "本作实测建议 5000，可只动 63%% 的体积但只需约 1/3 的时间")
    parser.add_argument("--only-below-kbps", type=int, default=0,
                        help="只重编码码率低于该值的视频（0=不限）；"
                             "把剩下的低码率素材也统一转成 H.264 时用 5000")
    parser.add_argument("--cap-factor", type=float, default=0.0,
                        help="输出码率上限 = 源码率 × 该倍数（0=不限）。"
                             "低码率素材用固定 CQ 转成 H.264 容易反而变大，"
                             "给个 1.2 左右的上限可以保证单文件不膨胀")
    parser.add_argument("--limit", type=int, default=0,
                        help="只处理前 N 个（0=全部），用于先试跑几个再批量")
    parser.add_argument("--write-video-manifest", metavar="PATH",
                        help="把 data/video 清单写成 CSV（只读，用于跨机器对账）")
    parser.add_argument("--jobs", type=int, default=min(6, (os.cpu_count() or 4)))
    parser.add_argument("--gpu-decode", action="store_true",
                        help="用 GPU(NVDEC) 解码 VP9 源，把解码也从 CPU 卸下（需 NVIDIA；"
                             "与 nvenc-* 编码搭配最快）")
    args = parser.parse_args()

    if not os.path.isdir(args.root):
        print(f"[ERROR] 目录不存在: {args.root}", file=sys.stderr)
        return 1

    if args.write_video_manifest:
        return write_video_manifest(args.root, args.write_video_manifest,
                                    args.jobs, args.only_above_kbps or 5000)

    before_files, before_bytes = total_size(args.root)
    print(f"处理前：{before_files} 个文件 / {human(before_bytes)}"
          f"{'' if args.apply else '（dry-run，不会修改任何文件）'}")

    if args.report:
        report(args.root)
        return 0

    saved = 0
    if args.strip_electron:
        saved += strip_electron(args.root, args.apply)
    if args.strip_ogg:
        saved += strip_ogg(args.root, args.apply)
    if args.images_to_jpeg:
        subdirs = [item.strip() for item in args.image_dirs.split(",") if item.strip()]
        saved += images_to_jpeg(args.root, args.jpeg_quality, args.apply, args.jobs, subdirs)
    if args.video:
        # 质量值默认按编码器给不同起点：GPU 编码同画质下需要略大的数值。
        default_crf = {"h264": 26, "vp9": 28, "nvenc-h264": 26, "nvenc-hevc": 28}
        crf = args.crf if args.crf is not None else default_crf.get(args.video, 26)
        saved += video_reencode(args.root, args.video, crf, args.jobs, args.apply,
                                args.only_above_kbps, args.limit, args.gpu_decode,
                                args.only_below_kbps, args.cap_factor)

    after_files, after_bytes = total_size(args.root)
    section("结果")
    print(f"  处理前：{before_files} 个文件 / {human(before_bytes)}")
    print(f"  处理后：{after_files} 个文件 / {human(after_bytes)}")
    if args.apply:
        print(f"  实际减少：{human(before_bytes - after_bytes)}"
              f"（{(before_bytes - after_bytes) / before_bytes * 100:.1f}%）")
    else:
        print(f"  预计可减少：{human(saved)}（{saved / before_bytes * 100:.1f}%）")
        print("  确认无误后加 --apply 真正执行。")
    return 0


if __name__ == "__main__":
    sys.exit(main())
