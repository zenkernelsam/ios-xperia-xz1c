#!/usr/bin/env python3
"""NeetAndAngel iOS 移植 · 体积构成分析（为瘦身决策提供数据）

为什么需要它
------------
「IPA 太大」这个感受需要拆成数字才能动刀。本脚本回答四个问题：

1. 体积到底集中在哪一类文件上（按扩展名 / 按目录）；
2. 哪些内容是 **iOS 运行时根本用不到**的（Electron 残留、桌面图标、
   引擎在 Safari 下不会请求的格式），删掉是纯赚；
3. 音视频的实际编码参数（分辨率、码率、总时长），据此判断重编码还有多少
   可压缩空间——不然容易做了一次耗时数小时的转码，只省下几个百分点；
4. 各类内容的「可省」上限，便于排序决策。

所有结论都必须能被 `tools/` 下的脚本复现：本脚本**只读不写**，
任何删除/转码都由独立步骤完成并在 README 记录。

用法
    python3 tools/analyze_composition.py game
    python3 tools/analyze_composition.py game --sample 40
"""

from __future__ import annotations

import argparse
import collections
import json
import os
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor


def human(size: float) -> str:
    units = ["B", "KiB", "MiB", "GiB", "TiB"]
    value = float(size)
    index = 0
    while value >= 1024 and index < len(units) - 1:
        value /= 1024
        index += 1
    return f"{value:.2f} {units[index]}"


def walk_files(root: str):
    for dirpath, _dirnames, filenames in os.walk(root):
        for name in filenames:
            full = os.path.join(dirpath, name)
            try:
                yield full, os.path.getsize(full)
            except OSError:
                continue


def section(title: str) -> None:
    print(f"\n{'=' * 70}\n{title}\n{'=' * 70}")


def analyze_by_extension(root: str) -> tuple[int, int, dict]:
    counter: dict[str, list[int]] = collections.defaultdict(lambda: [0, 0])
    total_files = 0
    total_bytes = 0
    for path, size in walk_files(root):
        extension = os.path.splitext(path)[1].lower() or "(无扩展名)"
        counter[extension][0] += 1
        counter[extension][1] += size
        total_files += 1
        total_bytes += size

    section("① 按扩展名")
    print(f"{'扩展名':<14}{'数量':>8}{'体积':>14}{'占比':>9}")
    for extension, (count, size) in sorted(
        counter.items(), key=lambda kv: -kv[1][1]
    ):
        print(
            f"{extension:<14}{count:>8}{human(size):>14}"
            f"{size / total_bytes * 100:>8.1f}%"
        )
    print(f"{'总计':<14}{total_files:>8}{human(total_bytes):>14}")
    return total_files, total_bytes, dict(counter)


def analyze_by_directory(root: str) -> None:
    counter: dict[str, list[int]] = collections.defaultdict(lambda: [0, 0])
    for path, size in walk_files(root):
        relative = os.path.relpath(path, root)
        top = relative.split(os.sep)
        key = os.sep.join(top[:3]) if len(top) > 3 else relative
        # 收敛到两级目录即可，太细看不出趋势。
        key = os.sep.join(top[:2]) if len(top) > 2 else relative
        counter[key][0] += 1
        counter[key][1] += size

    section("② 按目录（取前 20）")
    print(f"{'目录':<44}{'数量':>7}{'体积':>14}")
    for key, (count, size) in sorted(
        counter.items(), key=lambda kv: -kv[1][1]
    )[:20]:
        print(f"{key:<44}{count:>7}{human(size):>14}")


def analyze_dead_weight(root: str) -> int:
    """iOS/WKWebView 运行时用不到的内容。

    判定依据不是猜测，而是「谁在加载它」：
      · node_modules / main.js / package.json —— Electron 主进程的东西，
        index.html 一个都不加载（浏览器实测网络日志里 0 次请求）；
      · *.icns / *.ico —— 桌面端图标，iOS 用 Assets.xcassets；
      · *.ogg —— 引擎在 Safari 分支会把所有 .ogg 请求改写成 .m4a
        （kag.tag_audio.js 里的 replaceAll），所以不会去读 .ogg
        （浏览器实测 0 次 .ogg 请求）。
    """
    candidates = {
        "Electron 主进程 (main.js/package.json)": [],
        "node_modules（Electron 依赖）": [],
        "桌面图标 (.icns/.ico)": [],
        "Ogg 音频（引擎在 Safari 只读 .m4a）": [],
    }
    total = 0
    for path, size in walk_files(root):
        relative = os.path.relpath(path, root)
        lower = path.lower()
        if relative in ("main.js", "package.json"):
            candidates["Electron 主进程 (main.js/package.json)"].append((relative, size))
        elif relative.startswith("node_modules" + os.sep):
            candidates["node_modules（Electron 依赖）"].append((relative, size))
        elif lower.endswith((".icns", ".ico")):
            candidates["桌面图标 (.icns/.ico)"].append((relative, size))
        elif lower.endswith(".ogg"):
            candidates["Ogg 音频（引擎在 Safari 只读 .m4a）"].append((relative, size))

    section("③ iOS 运行时用不到的内容（可安全删除）")
    print(f"{'类别':<40}{'数量':>8}{'体积':>14}")
    for label, items in candidates.items():
        size = sum(item[1] for item in items)
        total += size
        print(f"{label:<40}{len(items):>8}{human(size):>14}")
    print(f"{'合计可省':<40}{'':>8}{human(total):>14}")
    return total


def probe(path: str) -> dict:
    try:
        result = subprocess.run(
            [
                "ffprobe", "-v", "error",
                "-show_entries", "stream=codec_type,codec_name,width,height,bit_rate",
                "-show_entries", "format=duration,bit_rate",
                "-of", "json", path,
            ],
            stdout=subprocess.PIPE, stderr=subprocess.PIPE, check=False,
        )
    except FileNotFoundError:
        return {"error": "未找到 ffprobe"}
    if result.returncode != 0:
        return {"error": "ffprobe 失败"}
    try:
        return json.loads(result.stdout.decode("utf-8", "ignore"))
    except json.JSONDecodeError:
        return {"error": "解析失败"}


def analyze_media(root: str, jobs: int, sample: int) -> None:
    videos = []
    audios = []
    for path, size in walk_files(root):
        if path.lower().endswith(".webm"):
            videos.append((path, size))
        elif path.lower().endswith(".m4a"):
            audios.append((path, size))
    videos.sort()
    audios.sort()

    section("④ 视频（webm）编码参数抽样")
    if videos:
        step = max(1, len(videos) // sample)
        picked = videos[::step][:sample]
        with ThreadPoolExecutor(max_workers=jobs) as pool:
            results = list(pool.map(lambda item: probe(item[0]), picked))
        resolutions: collections.Counter = collections.Counter()
        bitrates = []
        durations = []
        for info in results:
            if "error" in info:
                continue
            stream = next(
                (s for s in info.get("streams", []) if s.get("codec_type") == "video"),
                None,
            )
            if stream:
                resolutions[f"{stream.get('width')}x{stream.get('height')}"] += 1
            fmt = info.get("format", {})
            if fmt.get("duration"):
                durations.append(float(fmt["duration"]))
            if fmt.get("bit_rate"):
                bitrates.append(int(fmt["bit_rate"]) / 1000)
        total_bytes = sum(size for _, size in videos)
        avg_duration = sum(durations) / len(durations) if durations else 0
        print(f"  文件数        : {len(videos)}")
        print(f"  总体积        : {human(total_bytes)}")
        print(f"  分辨率分布    : {dict(resolutions)}")
        if bitrates:
            print(
                f"  码率(kbps)    : 平均 {sum(bitrates) / len(bitrates):.0f} / "
                f"最小 {min(bitrates):.0f} / 最大 {max(bitrates):.0f}"
            )
        if avg_duration:
            print(f"  平均时长      : {avg_duration:.1f}s（抽样）")
        # 按平均码率推算：降到某个码率大约能省多少（粗略上界）。
        if bitrates:
            avg_kbps = sum(bitrates) / len(bitrates)
            for target in (0.7, 0.5):
                saved = total_bytes * (1 - target)
                print(
                    f"  若码率降到 {avg_kbps * target:.0f}kbps（×{target}）"
                    f"→ 约省 {human(saved)}（画质有损）"
                )

    section("⑤ 音频（m4a）参数抽样")
    if audios:
        step = max(1, len(audios) // sample)
        picked = audios[::step][:sample]
        with ThreadPoolExecutor(max_workers=jobs) as pool:
            results = list(pool.map(lambda item: probe(item[0]), picked))
        params: collections.Counter = collections.Counter()
        bitrates = []
        durations = []
        for info in results:
            if "error" in info:
                continue
            stream = next(
                (s for s in info.get("streams", []) if s.get("codec_type") == "audio"),
                None,
            )
            if stream:
                params[f"{stream.get('codec_name')} {stream.get('channels')}ch"] += 1
            fmt = info.get("format", {})
            if fmt.get("bit_rate"):
                bitrates.append(int(fmt["bit_rate"]) / 1000)
            if fmt.get("duration"):
                durations.append(float(fmt["duration"]))
        total_bytes = sum(size for _, size in audios)
        total_duration = sum(durations)
        print(f"  文件数        : {len(audios)}")
        print(f"  总体积        : {human(total_bytes)}")
        print(f"  参数分布      : {dict(params)}")
        if bitrates:
            print(f"  码率(kbps)    : 平均 {sum(bitrates) / len(bitrates):.0f}")
        if total_duration and len(durations):
            share = total_duration / len(durations) * len(audios)
            print(
                f"  推算总时长    : 约 {share / 3600:.1f} 小时"
                f"（抽样 {len(durations)} 个的平均 × 总数）"
            )
            print(
                f"  推算平均码率  : 约 {total_bytes * 8 / share / 1000:.0f} kbps"
                f"（用总体积 ÷ 推算总时长）"
            )


def main() -> int:
    parser = argparse.ArgumentParser(description="NeetAndAngel 体积构成分析")
    parser.add_argument("root", help="解包后的 game 目录")
    parser.add_argument("--jobs", type=int, default=min(8, (os.cpu_count() or 4)))
    parser.add_argument("--sample", type=int, default=30)
    args = parser.parse_args()

    if not os.path.isdir(args.root):
        print(f"[ERROR] 目录不存在: {args.root}", file=sys.stderr)
        return 1

    total_files, total_bytes, _ = analyze_by_extension(args.root)
    analyze_by_directory(args.root)
    dead = analyze_dead_weight(args.root)
    analyze_media(args.root, args.jobs, args.sample)

    section("⑥ 小结")
    print(f"  当前游戏资源总量      : {human(total_bytes)}（{total_files} 个文件）")
    print(f"  零风险可省            : {human(dead)}"
          f"（{dead / total_bytes * 100:.1f}%）")
    print("  重编码/优化类节省需按 ④⑤ 的码率与分辨率另行评估。")
    return 0


if __name__ == "__main__":
    sys.exit(main())
