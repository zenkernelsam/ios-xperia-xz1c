#!/usr/bin/env python3
"""NeetAndAngel iOS 移植 · 音频转码工具（ogg -> m4a / AAC-LC）

为什么不用交接文档附带的 tools/transcode_audio.sh？
--------------------------------------------------
那份脚本用 ``find -print0 | xargs -0 -P N -I{}`` 驱动并行转码，在 macOS 的
BSD xargs 下会直接失败并终止整个脚本::

    xargs: command line cannot be assembled, too long

已排除「替换串超过 255 字节」这一常见原因（本作最长 ogg 路径仅 47 字节），
说明是 BSD xargs 对 ``-I`` 模式命令行长度计算的另一处限制。由于该脚本开头
是 ``set -euo pipefail``，xargs 一失败整条流水线立刻中止，实测 2953 个文件
一个都没转成功，且只在日志里留下一行报错——很容易被误判成「已经跑过」。

因此改为本脚本：用线程池直接调度 ffmpeg 子进程，不经过 shell 与 xargs，
具备以下交接文档脚本没有的能力：

* 可观测进度：每 N 个文件汇报完成数 / 失败数 / 速率 / 预计剩余时间；
* 断点续跑：同名 .m4a 已存在且非空则跳过，中断后重跑不会重头再来；
* 失败可定位：逐个收集失败文件与 ffmpeg 报错，末尾统一输出；
* 退出码可信：有失败则返回 1，可直接用于构建流水线门禁。

引擎侧配合
----------
TyranoScript 在 Safari/WKWebView 下会把 ``.ogg`` 请求自动改写为 ``.m4a``
（见 game/tyrano/plugins/kag/kag.tag_audio.js 中 replaceAll(storage, ".ogg", ".m4a")，
以及 libs.js 中 getBrowser() 对 applewebkit 判定为 safari）。
所以只要同名 .m4a 就位，iOS 即可播放，PC/Android 继续读 .ogg，无需改引擎。

用法
----
    python3 tools/transcode_audio.py game
    python3 tools/transcode_audio.py game --jobs 8 --bitrate 132k
    python3 tools/transcode_audio.py game --verify-only
"""

from __future__ import annotations

import argparse
import os
import shutil
import subprocess
import sys
import time
from concurrent.futures import ThreadPoolExecutor, as_completed

# 语音 / SE 足够；BGM 也不吃亏。调高到 160k+ 对这类素材收益有限。
DEFAULT_BITRATE = "132k"
DEFAULT_JOBS = min(8, (os.cpu_count() or 4))


def collect_ogg(root: str) -> list[str]:
    found: list[str] = []
    for dirpath, _dirnames, filenames in os.walk(root):
        for name in filenames:
            if name.lower().endswith(".ogg"):
                found.append(os.path.join(dirpath, name))
    found.sort()
    return found


def target_for(ogg_path: str) -> str:
    return ogg_path[: -len(".ogg")] + ".m4a"


def transcode_one(ogg_path: str, bitrate: str, overwrite: bool) -> tuple[str, str | None]:
    """转码单个文件；返回 (ogg 路径, 错误信息或 None)。"""
    output = target_for(ogg_path)
    if not overwrite and os.path.exists(output) and os.path.getsize(output) > 0:
        return ogg_path, None  # 断点续跑：已完成，跳过

    command = [
        "ffmpeg", "-hide_banner", "-loglevel", "error", "-y",
        "-i", ogg_path,
        "-vn",
        "-c:a", "aac",
        "-b:a", bitrate,
        "-ac", "2",
        output,
    ]
    try:
        result = subprocess.run(
            command, stdout=subprocess.DEVNULL, stderr=subprocess.PIPE, check=False
        )
    except FileNotFoundError:
        return ogg_path, "未找到 ffmpeg 可执行文件"

    if result.returncode != 0:
        message = result.stderr.decode("utf-8", "ignore").strip().splitlines()
        return ogg_path, (message[-1] if message else f"ffmpeg 退出码 {result.returncode}")
    if not os.path.exists(output) or os.path.getsize(output) == 0:
        return ogg_path, "ffmpeg 报成功但未产出非空 .m4a"
    return ogg_path, None


def human(seconds: float) -> str:
    if seconds < 60:
        return f"{seconds:.0f}s"
    minutes, rest = divmod(int(seconds), 60)
    if minutes < 60:
        return f"{minutes}m{rest:02d}s"
    hours, minutes = divmod(minutes, 60)
    return f"{hours}h{minutes:02d}m"


def run_transcode(root: str, bitrate: str, jobs: int, overwrite: bool) -> int:
    sources = collect_ogg(root)
    if not sources:
        print(f"[WARN] 在 {root} 下未找到任何 .ogg，请确认路径是否正确。")
        return 0

    before = sum(1 for p in sources if os.path.exists(target_for(p)) and os.path.getsize(target_for(p)) > 0)
    pending = len(sources) - before

    print("== NeetAndAngel 音频转码 (ogg -> m4a / AAC-LC) ==")
    print(f"资源根目录   : {root}")
    print(f"ogg 总数     : {len(sources)}   (交接文档实测预期 2953)")
    print(f"已是 m4a     : {before}")
    print(f"待转码       : {pending}")
    print(f"码率/声道    : {bitrate} / 2ch     并发: {jobs}")
    print("-" * 64, flush=True)

    if pending == 0:
        print("无需转码。")
    else:
        started = time.monotonic()
        done = 0
        failures: list[tuple[str, str]] = []
        report_every = max(1, min(50, pending // 20 or 1))

        with ThreadPoolExecutor(max_workers=jobs) as pool:
            futures = [pool.submit(transcode_one, p, bitrate, overwrite) for p in sources]
            for future in as_completed(futures):
                path, error = future.result()
                done += 1
                if error:
                    failures.append((path, error))
                if done % report_every == 0 or done == len(sources):
                    elapsed = time.monotonic() - started
                    rate = done / elapsed if elapsed > 0 else 0
                    eta = (len(sources) - done) / rate if rate > 0 else 0
                    print(
                        f"  {done}/{len(sources)}  "
                        f"已用 {human(elapsed)}  "
                        f"{rate:.1f} 文件/秒  "
                        f"预计剩余 {human(eta)}  "
                        f"失败 {len(failures)}",
                        flush=True,
                    )
        if failures:
            print("-" * 64)
            print(f"失败 {len(failures)} 个：")
            for path, error in failures[:20]:
                print(f"    FAIL {path}\n         {error}")

    produced = sum(
        1 for dirpath, _d, filenames in os.walk(root)
        for name in filenames if name.lower().endswith(".m4a")
    )
    print("-" * 64)
    print(f"m4a 总数     : {produced}   (交接文档实测预期 2954 = 原 2953 + 包内已有的 1 个)")
    return 0 if not (pending and produced < len(sources)) else 1


def run_verify(root: str) -> int:
    """核对 ogg 与 m4a 的一一对应关系——防止「转了一半」被当成完成。"""
    sources = collect_ogg(root)
    missing: list[str] = []
    empty: list[str] = []
    for ogg_path in sources:
        output = target_for(ogg_path)
        if not os.path.exists(output):
            missing.append(ogg_path)
        elif os.path.getsize(output) == 0:
            empty.append(ogg_path)

    orphans: list[str] = []
    ogg_set = {os.path.abspath(target_for(p)) for p in sources}
    for dirpath, _d, filenames in os.walk(root):
        for name in filenames:
            if name.lower().endswith(".m4a"):
                full = os.path.abspath(os.path.join(dirpath, name))
                if full not in ogg_set:
                    orphans.append(full)

    print("== 转码结果核对 ==")
    print(f"ogg 总数     : {len(sources)}")
    print(f"缺 m4a       : {len(missing)}")
    print(f"m4a 为空     : {len(empty)}")
    print(f"无对应 ogg   : {len(orphans)}   (原包自带，正常应为 1)")
    for path in orphans:
        print(f"    ORPHAN {path}")
    for path in missing[:10]:
        print(f"    MISS   {path}")
    ok = not missing and not empty
    print(">>> 核对结果: " + ("通过 ✅" if ok else "失败 ❌"))
    return 0 if ok else 1


def main() -> int:
    parser = argparse.ArgumentParser(description="NeetAndAngel 音频转码（ogg -> m4a）")
    parser.add_argument("root", help="解包后的 game 目录")
    parser.add_argument("--bitrate", default=DEFAULT_BITRATE, help=f"AAC 码率，默认 {DEFAULT_BITRATE}")
    parser.add_argument("--jobs", type=int, default=DEFAULT_JOBS, help=f"并发数，默认 {DEFAULT_JOBS}")
    parser.add_argument("--overwrite", action="store_true", help="重转已存在的 m4a")
    parser.add_argument("--verify-only", action="store_true", help="只核对，不转码")
    args = parser.parse_args()

    if not os.path.isdir(args.root):
        print(f"[ERROR] 目录不存在: {args.root}", file=sys.stderr)
        return 1
    if not args.verify_only and shutil.which("ffmpeg") is None:
        print("[ERROR] 未找到 ffmpeg，请先执行: brew install ffmpeg", file=sys.stderr)
        return 1

    if args.verify_only:
        return run_verify(args.root)
    code = run_transcode(args.root, args.bitrate, args.jobs, args.overwrite)
    print()
    return max(code, run_verify(args.root))


if __name__ == "__main__":
    sys.exit(main())
