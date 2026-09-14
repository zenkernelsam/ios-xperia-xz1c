#!/usr/bin/env python3
"""NeetAndAngel iOS 移植 · 媒体兼容性审计

为什么需要它
------------
整个移植方案的基石是一条「**视频不转码、只转音频**」的赌注：

  交接文档 §1.3 断言 WebM(VP9 + Opus) 自 iOS 17.4 起完整支持，所以 683 个
  .webm（4.8GB）一律保持原样；而 Ogg Vorbis 在 iOS 18 不支持，必须转 m4a。

这条赌注只要有一条 .webm 实际是 VP8/H.264，或音频不是 Opus，那一段剧情在真机上
就会无声/黑屏——而这类问题在浏览器里往往**连报错都没有**。真机之前必须先用
ffprobe 把所有 webm 的编解码格式逐个查清楚。

同时核对 Ogg ↔ M4A 的一一配对：引擎在 Safari 下会把全部 .ogg 请求改写成 .m4a，
少一个 m4a 就意味着游戏中某句语音静音。

用法
    python3 tools/audit_media.py game
    python3 tools/audit_media.py game --jobs 8
"""

from __future__ import annotations

import argparse
import collections
import json
import os
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor

# iOS 18 的 WebM 支持矩阵：只认 VP9 视频 + Opus 音频。
EXPECTED_WEBM_VIDEO = {"vp9"}
EXPECTED_WEBM_AUDIO = {"opus"}
# iOS 对 AAC 的要求：LC 档位（ffmpeg 的 aac 编码器默认即 LC）。
EXPECTED_M4A_CODEC = "aac"


def probe(path: str) -> dict:
    """调用 ffprobe 取流信息；失败时返回 error 字段而不是抛异常。"""
    try:
        result = subprocess.run(
            [
                "ffprobe", "-v", "error",
                "-show_entries", "stream=index,codec_type,codec_name,profile,channels,sample_rate",
                "-show_entries", "format=format_name,duration",
                "-of", "json", path,
            ],
            stdout=subprocess.PIPE, stderr=subprocess.PIPE, check=False,
        )
    except FileNotFoundError:
        return {"error": "未找到 ffprobe"}
    if result.returncode != 0:
        message = result.stderr.decode("utf-8", "ignore").strip().splitlines()
        return {"error": message[-1] if message else f"ffprobe 退出码 {result.returncode}"}
    try:
        return json.loads(result.stdout.decode("utf-8", "ignore"))
    except json.JSONDecodeError as error:
        return {"error": f"解析 ffprobe 输出失败: {error}"}


def collect(root: str, suffix: str) -> list[str]:
    found = []
    for dirpath, _dirnames, filenames in os.walk(root):
        for name in filenames:
            if name.lower().endswith(suffix):
                found.append(os.path.join(dirpath, name))
    found.sort()
    return found


def audit_webm(root: str, jobs: int) -> int:
    files = collect(root, ".webm")
    print(f"== WebM 编解码审计（{len(files)} 个）==")
    if not files:
        print("  [WARN] 未找到 .webm")
        return 0

    combos: collections.Counter = collections.Counter()
    problems: list[tuple[str, str]] = []
    failed: list[tuple[str, str]] = []

    with ThreadPoolExecutor(max_workers=jobs) as pool:
        results = list(pool.map(probe, files))

    for path, info in zip(files, results):
        if "error" in info:
            failed.append((path, info["error"]))
            continue
        video = audio = None
        for stream in info.get("streams", []):
            if stream.get("codec_type") == "video" and video is None:
                video = stream.get("codec_name")
            elif stream.get("codec_type") == "audio" and audio is None:
                audio = stream.get("codec_name")
        # 容器必须是 webm/matroska，否则 Safari 连解析都不做。
        container = (info.get("format", {}).get("format_name") or "").lower()
        combos[(video, audio, container)] += 1

        reasons = []
        if video not in EXPECTED_WEBM_VIDEO:
            reasons.append(f"视频编码 {video} 不在 iOS 18 支持范围 {sorted(EXPECTED_WEBM_VIDEO)}")
        if audio is not None and audio not in EXPECTED_WEBM_AUDIO:
            reasons.append(f"音频编码 {audio} 不是 Opus")
        if "webm" not in container and "matroska" not in container:
            reasons.append(f"容器为 {container}")
        if reasons:
            problems.append((path, "；".join(reasons)))

    print(f"{'视频/音频/容器':<40}{'数量':>6}")
    for (video, audio, container), count in combos.most_common():
        marker = "OK " if (
            video in EXPECTED_WEBM_VIDEO and (audio is None or audio in EXPECTED_WEBM_AUDIO)
        ) else "!! "
        print(f"  {marker}{str(video)}/{str(audio)}/{container:<20}{count:>6}")

    print(f"\n读取失败 : {len(failed)}")
    for path, reason in failed[:10]:
        print(f"    FAIL {path}\n         {reason}")
    print(f"不兼容   : {len(problems)}")
    for path, reason in problems[:20]:
        print(f"    BAD  {path}\n         {reason}")

    ok = not failed and not problems
    print(">>> WebM 审计: " + ("全部符合 iOS 18 支持范围 ✅" if ok else "存在不兼容项 ❌"))
    return 0 if ok else 1


def audit_pairing(root: str) -> int:
    ogg = collect(root, ".ogg")
    m4a = set(os.path.abspath(p) for p in collect(root, ".m4a"))
    print(f"\n== Ogg ↔ M4A 配对审计（ogg {len(ogg)} 个）==")
    if not ogg:
        print("  [WARN] 未找到 .ogg")
        return 0

    missing = []
    empty = []
    for path in ogg:
        target = os.path.abspath(path[: -len(".ogg")] + ".m4a")
        if target not in m4a:
            missing.append(path)
        elif os.path.getsize(target) == 0:
            empty.append(path)

    orphans = sorted(m4a - {os.path.abspath(p[: -len(".ogg")] + ".m4a") for p in ogg})

    print(f"m4a 总数   : {len(m4a)}")
    print(f"缺 m4a     : {len(missing)}")
    print(f"m4a 为空   : {len(empty)}")
    print(f"无对应 ogg : {len(orphans)}")
    for path in missing[:10]:
        print(f"    MISS {path}")
    for path in orphans[:10]:
        print(f"    ORPHAN {path}")
    ok = not missing and not empty
    print(">>> 配对审计: " + ("通过 ✅" if ok else "失败 ❌"))
    return 0 if ok else 1


def audit_m4a_codec(root: str, jobs: int, sample: int) -> int:
    files = collect(root, ".m4a")
    print(f"\n== M4A 编解码抽查（共 {len(files)} 个，抽 {min(sample, len(files))} 个）==")
    if not files:
        return 0
    # 均匀抽样，避免只看开头导致漏掉后半段异常。
    step = max(1, len(files) // sample)
    picked = files[:: step][:sample] if step > 1 else files[:sample]

    with ThreadPoolExecutor(max_workers=jobs) as pool:
        results = list(pool.map(probe, picked))

    codes: collections.Counter = collections.Counter()
    problems: list[tuple[str, str]] = []
    for path, info in zip(picked, results):
        if "error" in info:
            problems.append((path, info["error"]))
            continue
        audio = next((s for s in info.get("streams", []) if s.get("codec_type") == "audio"), None)
        if audio is None:
            problems.append((path, "没有音频流"))
            continue
        codec = audio.get("codec_name")
        profile = audio.get("profile")
        channels = audio.get("channels")
        sample_rate = audio.get("sample_rate")
        codes[(codec, profile, channels, sample_rate)] += 1
        if codec != EXPECTED_M4A_CODEC:
            problems.append((path, f"编码为 {codec}，非 AAC"))
        # iOS 只保证 AAC-LC 可靠播放；HE-AAC 在部分场景会降级或不出声。
        if profile is not None and profile.lower() not in ("lc", "aac lc"):
            problems.append((path, f"AAC 档位为 {profile}，非 LC，iOS 兼容性存疑"))

    print(f"{'编码/档位/声道/采样率':<44}{'数量':>6}")
    for (codec, profile, channels, rate), count in codes.most_common():
        print(f"  {str(codec)}/{str(profile)}/{str(channels)}ch/{str(rate)}Hz{'':<8}{count:>6}")
    print(f"异常 : {len(problems)}")
    for path, reason in problems[:10]:
        print(f"    BAD  {path}\n         {reason}")
    ok = not problems
    print(">>> M4A 审计: " + ("全部为 AAC-LC 可用格式 ✅" if ok else "存在异常 ❌"))
    return 0 if ok else 1


def main() -> int:
    parser = argparse.ArgumentParser(description="NeetAndAngel 媒体兼容性审计")
    parser.add_argument("root", help="解包后的 game 目录")
    parser.add_argument("--jobs", type=int, default=min(8, (os.cpu_count() or 4)))
    parser.add_argument("--m4a-sample", type=int, default=60, help="M4A 抽查数量")
    args = parser.parse_args()

    if not os.path.isdir(args.root):
        print(f"[ERROR] 目录不存在: {args.root}", file=sys.stderr)
        return 1

    codes = [
        audit_webm(args.root, args.jobs),
        audit_pairing(args.root),
        audit_m4a_codec(args.root, args.jobs, args.m4a_sample),
    ]
    print("\n" + "=" * 64)
    print(">>> 媒体审计总结果: " + ("全部通过 ✅" if max(codes) == 0 else "存在问题 ❌"))
    return max(codes)


if __name__ == "__main__":
    sys.exit(main())
