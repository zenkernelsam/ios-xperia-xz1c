#!/usr/bin/env python3
"""NeetAndAngel iOS 移植 · 瘦身方案实验台（先量后切）

为什么需要它
------------
`data/video` 占了游戏资源的 75%（4.67 GiB / 683 个 webm）。想动它之前必须回答：

1. 各候选编码器（H.264 硬编 / H.265 硬编 / libx264 / VP9）在**同样时长**下的
   实际体积与耗时各是多少？（本机是虚拟机，VideoToolbox 未必有硬件媒体引擎，
   必须实测而不能假定可用。）
2. 降到不同码率会带来多少体积收益，代价是什么。
3. 图片从 PNG 换 WebP / JPEG 能省多少。

因此本工具**只做对比实验、不改动任何原始资源**：从每个样本里切出等长片段，
用各方案编码后比较体积与耗时，输出一张决策表。

用法
    python3 tools/experiment_slim.py game --seconds 8 --videos 3
    python3 tools/experiment_slim.py game --skip-video        # 只测图片
    python3 tools/experiment_slim.py game --skip-image        # 只测视频
"""

from __future__ import annotations

import argparse
import os
import shutil
import subprocess
import sys
import tempfile
import time

VIDEO_CANDIDATES = [
    # (标签, 输出扩展名, 附加参数)
    ("H.264 硬编 2500k", ".mp4", ["-c:v", "h264_videotoolbox", "-b:v", "2500k"]),
    ("H.264 硬编 1500k", ".mp4", ["-c:v", "h264_videotoolbox", "-b:v", "1500k"]),
    ("H.265 硬编 1500k", ".mp4", ["-c:v", "hevc_videotoolbox", "-b:v", "1500k"]),
    ("H.264 libx264 crf26", ".mp4", ["-c:v", "libx264", "-crf", "26", "-preset", "medium"]),
    ("VP9 libvpx crf34", ".webm", ["-c:v", "libvpx-vp9", "-crf", "34", "-b:v", "0",
                                   "-row-mt", "1", "-cpu-used", "2"]),
]


def human(size: float) -> str:
    return f"{size / 1024 / 1024:.2f} MiB"


def run(cmd: list[str], timeout: int = 1800) -> tuple[int, float]:
    started = time.monotonic()
    try:
        result = subprocess.run(
            cmd, stdout=subprocess.DEVNULL, stderr=subprocess.PIPE,
            timeout=timeout, check=False,
        )
    except subprocess.TimeoutExpired:
        return 124, time.monotonic() - started
    return result.returncode, time.monotonic() - started


def probe_size(path: str) -> int:
    return os.path.getsize(path) if os.path.exists(path) else 0


def section(title: str) -> None:
    print(f"\n{'=' * 74}\n{title}\n{'=' * 74}")


def experiment_video(root: str, seconds: int, count: int, workdir: str) -> None:
    videos = []
    for dirpath, _dirnames, filenames in os.walk(os.path.join(root, "data", "video")):
        for name in filenames:
            if name.lower().endswith(".webm"):
                full = os.path.join(dirpath, name)
                videos.append((full, os.path.getsize(full)))
    videos.sort(key=lambda item: -item[1])
    if not videos:
        print("[WARN] 未找到 webm")
        return

    # 取最大、中位、最小各一个：码率分布很宽（637kbps~20Mbps），
    # 只看最大的会高估收益，只看中位会低估。
    picks = [videos[0], videos[len(videos) // 2], videos[-1]]
    picks = picks[:count]

    section(f"① 视频编码方案对比（每个样本取前 {seconds} 秒，只比视频轨）")
    for source, full_size in picks:
        name = os.path.basename(source)
        # 用 -c copy 切出等长片段作为基准，保证比较的是同一段内容。
        baseline = os.path.join(workdir, f"base_{name}")
        code, _ = run([
            "ffmpeg", "-hide_banner", "-loglevel", "error", "-y",
            "-t", str(seconds), "-i", source, "-c", "copy", "-an", baseline,
        ])
        if code != 0:
            baseline = source
        base_size = probe_size(baseline)
        print(f"\n样本 {name}")
        print(f"  整文件 {human(full_size)}   │  前 {seconds}s 基准 {human(base_size)}")
        print(f"  {'方案':<22}{'体积':>11}{'相对基准':>10}{'耗时':>10}")

        for label, extension, extra in VIDEO_CANDIDATES:
            output = os.path.join(workdir, f"out_{label}{extension}")
            if os.path.exists(output):
                os.remove(output)
            code, elapsed = run([
                "ffmpeg", "-hide_banner", "-loglevel", "error", "-y",
                "-t", str(seconds), "-i", source,
                "-an", *extra, "-movflags", "+faststart", output,
            ])
            if code == 124:
                print(f"  {label:<22}{'超时':>11}")
                continue
            if code != 0 or not os.path.exists(output):
                print(f"  {label:<22}{'失败':>11}   ← 该编码器在本机不可用")
                continue
            size = probe_size(output)
            ratio = size / base_size if base_size else 0
            print(
                f"  {label:<22}{human(size):>11}{ratio * 100:>9.0f}%"
                f"{elapsed:>9.1f}s"
            )


IMAGE_CANDIDATES = [
    ("WebP 无损", ".webp", ["-c:v", "libwebp", "-lossless", "1", "-q:v", "100"]),
    ("WebP q90", ".webp", ["-c:v", "libwebp", "-lossless", "0", "-q:v", "90"]),
    ("WebP q80", ".webp", ["-c:v", "libwebp", "-lossless", "0", "-q:v", "80"]),
    ("JPEG q92", ".jpg", ["-c:v", "mjpeg", "-q:v", "2"]),
    ("JPEG q88", ".jpg", ["-c:v", "mjpeg", "-q:v", "4"]),
]


def experiment_image(root: str, count: int, workdir: str) -> None:
    images = []
    for dirpath, _dirnames, filenames in os.walk(os.path.join(root, "data", "bgimage")):
        for name in filenames:
            if name.lower().endswith(".png"):
                full = os.path.join(dirpath, name)
                images.append((full, os.path.getsize(full)))
    images.sort(key=lambda item: -item[1])
    if not images:
        print("[WARN] 未找到 bgimage/png")
        return

    section(f"② 背景图格式对比（data/bgimage 里最大的 {count} 个）")
    picks = images[:count]
    totals: dict[str, int] = {}
    originals = 0
    for source, full_size in picks:
        name = os.path.basename(source)
        originals += full_size
        print(f"\n样本 {name}   原始 {human(full_size)}")
        print(f"  {'方案':<14}{'体积':>11}{'相对原始':>10}{'耗时':>9}")
        for label, extension, extra in IMAGE_CANDIDATES:
            output = os.path.join(workdir, f"{label.replace(' ', '_')}_{name}{extension}")
            code, elapsed = run([
                "ffmpeg", "-hide_banner", "-loglevel", "error", "-y",
                "-i", source, *extra, output,
            ])
            if code != 0 or not os.path.exists(output):
                print(f"  {label:<14}{'失败':>11}   ← 该编码器在本机不可用")
                continue
            size = probe_size(output)
            totals[label] = totals.get(label, 0) + size
            print(
                f"  {label:<14}{human(size):>11}"
                f"{size / full_size * 100:>9.0f}%{elapsed:>8.1f}s"
            )

    if totals:
        print(f"\n  {'（样本合计）':<14}{'体积':>11}{'相对原始':>10}")
        print(f"  {'PNG 原样':<14}{human(originals):>11}{100:>9.0f}%")
        for label in [item[0] for item in IMAGE_CANDIDATES]:
            if label in totals:
                size = totals[label]
                print(
                    f"  {label:<14}{human(size):>11}{size / originals * 100:>9.0f}%"
                )


def main() -> int:
    parser = argparse.ArgumentParser(description="瘦身方案实验台（只读原始资源）")
    parser.add_argument("root", help="解包后的 game 目录")
    parser.add_argument("--seconds", type=int, default=8, help="视频样本截取时长")
    parser.add_argument("--videos", type=int, default=3)
    parser.add_argument("--images", type=int, default=4)
    parser.add_argument("--skip-video", action="store_true")
    parser.add_argument("--skip-image", action="store_true")
    parser.add_argument("--workdir", default=None, help="中间产物目录（默认临时目录）")
    args = parser.parse_args()

    if not os.path.isdir(args.root):
        print(f"[ERROR] 目录不存在: {args.root}", file=sys.stderr)
        return 1
    if shutil.which("ffmpeg") is None:
        print("[ERROR] 未找到 ffmpeg", file=sys.stderr)
        return 1

    workdir = args.workdir or tempfile.mkdtemp(prefix="slim_exp_")
    os.makedirs(workdir, exist_ok=True)
    print(f"实验目录: {workdir}")

    if not args.skip_video:
        experiment_video(args.root, args.seconds, args.videos, workdir)
    if not args.skip_image:
        experiment_image(args.root, args.images, workdir)

    section("③ 说明")
    print("  · 视频对比只保留视频轨（-an），以隔离编码器差异；")
    print("    实际成品还需加上音轨（约 96~128 kbps）。")
    print("  · 体积按样本片段线性外推只适用于同码率档位；")
    print("    本作码率分布很宽（637kbps~20Mbps），应按具体码率分档处理。")
    print("  · 本工具不修改 game/ 下任何文件。")
    return 0


if __name__ == "__main__":
    sys.exit(main())
