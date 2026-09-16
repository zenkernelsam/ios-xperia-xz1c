#!/usr/bin/env python3
"""NeetAndAngel iOS 移植 · 合并另一台机器回传的替换文件

为什么需要它
------------
视频重编码在 Windows 上做（本机是虚拟机，没有硬件媒体引擎）。那边拿**原始资源**
处理后回传 `.mp4`，本机已有的一整套改造（音频转 m4a、删 .ogg、删 Electron 残留）
不能因此推倒重来——只需把回传的文件并进来，替换掉同基名的旧文件。

合并之所以是安全的纯替换，有一个可验证的前提：**任何瘦身步骤都没有改动过
`data/video`**。已在合并前用 SHA-256 与源 app.asar 逐一比对确认
（207 个待替换视频全部逐字节一致）。

但"删除文件"这件事本身值得一次专门的校验，所以本工具不是简单的 copy+del：

1. **只做替换，不做新增**：回传的文件若找不到同基名的旧文件，判定为异常并拒绝，
   避免把无关文件悄悄塞进资源目录（回退机制会把它当成受支持的替代格式服务出去）。
2. **先验后删**：校验回传文件非空、且（能取到时）时长与旧文件一致，才允许删旧文件。
3. **可中断、可重跑**：先落位新文件再删旧文件；若中途中断导致两者并存，
   重跑会检测到并补删旧文件（否则服务端「精确命中优先」会继续用旧文件，白忙一场）。
4. **默认 dry-run**：不加 --apply 只打印计划，不动任何文件。

用法
    # 先看计划
    python3 tools/merge_incoming.py game /path/to/incoming

    # 确认后执行
    python3 tools/merge_incoming.py game /path/to/incoming --apply

    # 顺便核对是否覆盖了清单里全部待替换项
    python3 tools/merge_incoming.py game incoming --apply \
        --expect-manifest docs/video_manifest.csv --expect-column over_threshold
"""

from __future__ import annotations

import argparse
import csv
import filecmp
import json
import os
import shutil
import subprocess
import sys

# 新格式 -> 可能被它取代的旧格式。
# 方向与服务端 local_server.dart 的 extensionFallbacks 相反：
# 那边是「请求旧格式但只有新格式」，这边是「拿到新格式要去替换旧格式」。
SUPERSEDES: dict[str, list[str]] = {
    ".mp4": [".webm"],
    ".webm": [".mp4"],
    ".m4a": [".ogg", ".mp3"],
    ".ogg": [".m4a", ".mp3"],
    ".jpg": [".png", ".jpeg"],
    ".jpeg": [".png", ".jpg"],
    ".webp": [".png", ".jpg", ".jpeg"],
    ".png": [".webp", ".jpg", ".jpeg"],
    ".opus": [".ogg"],
}

# 时长容差。取值需要同时满足两个目标：
#   · 宽到能容忍编码器正常的首尾帧差异（实测在 0.1 秒量级）；
#   · 紧到能拦住「截断/编码中断」的产物。
# 第一版把绝对容差定成了 2.0 秒，结果一个 2 秒的源被 0.4 秒的截断文件替掉时
# 只差 1.6 秒、居然通过了（测试实测到）。改为「绝对 0.5 秒 与 3% 取较大者」：
#   2 秒的源 → 容差 0.5s，1.6s 的偏差会被拦下；
#   247 秒的源 → 容差 7.4s，实际上截断往往差几十秒，仍能拦住。
DURATION_TOLERANCE_SECONDS = 0.5
DURATION_TOLERANCE_RATIO = 0.03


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


def duration(path: str) -> float | None:
    """取媒体时长；非媒体或失败时返回 None（此时跳过时长校验）。"""
    try:
        result = subprocess.run(
            ["ffprobe", "-v", "error", "-show_entries", "format=duration",
             "-of", "json", path],
            stdout=subprocess.PIPE, stderr=subprocess.DEVNULL, check=False,
        )
        if result.returncode != 0:
            return None
        info = json.loads(result.stdout.decode("utf-8", "ignore"))
        value = info.get("format", {}).get("duration")
        return float(value) if value else None
    except (OSError, ValueError, json.JSONDecodeError):
        return None


def durations_compatible(left: float, right: float) -> bool:
    """时长是否在可接受范围内（取绝对下限与比例两者的较大值作为容差）。"""
    if right <= 0:
        return False
    tolerance = max(DURATION_TOLERANCE_SECONDS, right * DURATION_TOLERANCE_RATIO)
    return abs(left - right) <= tolerance


def superseded_candidates(target: str) -> list[str]:
    base, extension = os.path.splitext(target)
    return [base + other for other in SUPERSEDES.get(extension.lower(), [])]


def same_content(left: str, right: str) -> bool:
    """两个文件是否逐字节相同（先比大小，再逐块比较）。

    为什么要真的比内容，而不能只看「目标文件是否存在」：资源统一成 .mp4 之后
    回传与目标同名，目标必然存在——只看存在性会把全部文件误判成“已合并”。
    """
    try:
        if os.path.getsize(left) != os.path.getsize(right):
            return False
    except OSError:
        return False
    try:
        return filecmp.cmp(left, right, shallow=False)
    except OSError:
        return False


def build_plan(game_root: str, incoming_root: str):
    """返回 (计划项, 异常项)。计划项为 dict。"""
    plan: list[dict] = []
    problems: list[tuple[str, str]] = []

    for path in sorted(all_files(incoming_root)):
        relative = os.path.relpath(path, incoming_root)
        target = os.path.join(game_root, relative)
        size = os.path.getsize(path)
        if size == 0:
            problems.append((relative, "回传文件为空，拒绝合并"))
            continue

        found = [c for c in superseded_candidates(target) if os.path.exists(c)]
        if os.path.exists(target):
            if found:
                # 上次合并中途中断：新文件已落位但旧文件还在。
                # 必须补删旧文件，否则服务端会继续用旧文件。
                plan.append({"incoming": path, "target": target, "size": size,
                             "superseded": found, "action": "完成上次中断的合并"})
            elif same_content(path, target):
                # 目标与回传**逐字节相同** ⇒ 确实已合并过。
                #
                # 绝不能只用「目标是否存在」来判断！历史上回传是 .mp4、目标是
                # .webm（名字不同），所以“目标存在”确实等于“已合并过”；但资源
                # 统一成 .mp4 之后，**回传与目标同名，目标必然存在**，只看存在性
                # 会把全部 683 个误判成“已合并”，合并静默空转（dry-run 实测踩到）。
                plan.append({"incoming": path, "target": target, "size": size,
                             "superseded": [], "action": "已是合并后状态"})
            else:
                # 目标存在但内容不同：这是**同名替换**——既不是新增也不是已合并。
                plan.append({"incoming": path, "target": target, "size": size,
                             "superseded": [], "action": "替换"})
            continue

        if not found:
            problems.append(
                (relative, "找不到同基名的旧文件——本工具只做替换、不做新增，"
                           "请确认回传目录结构是否与 game/ 一致")
            )
            continue

        plan.append({"incoming": path, "target": target, "size": size,
                     "superseded": found, "action": "替换"})
    return plan, problems


def validate_incoming(entry: dict) -> str | None:
    """替换类项目在覆盖旧文件前的额外校验；返回错误描述或 None。"""
    new_duration = duration(entry["incoming"])
    if new_duration is None:
        return None  # 非媒体或探测失败：不做时长校验，但仍会校验非空

    # 情况一：旧文件是同基名的其它扩展名（历史上的 .webm → .mp4）。
    for old in entry["superseded"]:
        old_duration = duration(old)
        if old_duration is None:
            continue
        if not durations_compatible(new_duration, old_duration):
            return (f"时长不符：回传 {new_duration:.2f}s vs 原文件 {old_duration:.2f}s"
                    f"（{os.path.basename(old)}）——可能是截断或编码失败的产物")

    # 情况二：与目标**同名**的替换（资源统一成 .mp4 之后就是这种情况）。
    # 必须拿现有目标做时长比对：它同样是这部影片的上一版，时长必须一致。
    # 这正是发现「串号 / 截断」的关键校验，不能因为 superseded 为空就跳过。
    target = entry["target"]
    if os.path.exists(target):
        old_duration = duration(target)
        if old_duration is not None and not durations_compatible(new_duration, old_duration):
            return (f"时长不符：回传 {new_duration:.2f}s vs 现有文件 {old_duration:.2f}s"
                    f"（{os.path.basename(target)}）——可能是截断或编码失败的产物")
    return None


def check_manifest(incoming_root: str, manifest_path: str, column: str) -> int:
    """核对回传集合是否覆盖了清单中标记要处理的全部条目。"""
    expected: list[str] = []
    with open(manifest_path, encoding="utf-8") as handle:
        for row in csv.DictReader(handle):
            if row.get(column, "").strip().lower() == "yes":
                expected.append(row["relpath"])
    if not expected:
        print(f"  [WARN] 清单里没有 {column}=yes 的条目，跳过核对")
        return 0

    incoming_names = {
        os.path.splitext(os.path.basename(path))[0]
        for path in all_files(incoming_root)
    }
    expected_names = {os.path.splitext(os.path.basename(rel))[0] for rel in expected}
    missing = sorted(expected_names - incoming_names)
    extra = sorted(incoming_names - expected_names)

    print(f"  清单待处理 : {len(expected_names)} 个")
    print(f"  回传覆盖   : {len(expected_names) - len(missing)} 个")
    print(f"  未覆盖     : {len(missing)} 个")
    for name in missing[:15]:
        print(f"    MISS {name}")
    if len(missing) > 15:
        print(f"    …（共 {len(missing)} 个）")
    if extra:
        print(f"  清单外的多余文件: {len(extra)} 个")
        for name in extra[:10]:
            print(f"    EXTRA {name}")
    return 0


def main() -> int:
    parser = argparse.ArgumentParser(
        description="合并另一台机器回传的替换文件（默认 dry-run）")
    parser.add_argument("game", help="目标资源根目录（game/）")
    parser.add_argument("incoming", help="回传文件所在目录（结构需与 game/ 一致）")
    parser.add_argument("--apply", action="store_true", help="真正执行（默认只报告）")
    parser.add_argument("--expect-manifest", help="核对覆盖情况的 CSV 清单路径")
    parser.add_argument("--expect-column", default="over_threshold",
                        help="清单里用来标记「应处理」的列名")
    args = parser.parse_args()

    if not os.path.isdir(args.game):
        print(f"[ERROR] 资源目录不存在: {args.game}", file=sys.stderr)
        return 1
    if not os.path.isdir(args.incoming):
        print(f"[ERROR] 回传目录不存在: {args.incoming}", file=sys.stderr)
        return 1

    section("① 生成合并计划")
    plan, problems = build_plan(args.game, args.incoming)
    if not plan and not problems:
        print("  回传目录里没有文件。")
        return 1

    replaces = [p for p in plan if p["action"].startswith("替换")]
    completes = [p for p in plan if p["action"].startswith("完成")]
    already = [p for p in plan if p["action"].startswith("已是")]
    print(f"  待替换     : {len(replaces)} 个 / {human(sum(p['size'] for p in replaces))}")
    print(f"  补完中断   : {len(completes)} 个")
    print(f"  已合并过   : {len(already)} 个")
    print(f"  异常       : {len(problems)} 个")
    for relative, reason in problems[:15]:
        print(f"    FAIL {relative}\n         {reason}")
    if len(problems) > 15:
        print(f"    …（共 {len(problems)} 个）")

    section("② 回传文件校验（先验后删）")
    rejected: list[tuple[str, str]] = []
    accepted: list[dict] = []
    for entry in replaces + completes:
        error = validate_incoming(entry)
        if error:
            rejected.append((os.path.relpath(entry["incoming"], args.incoming), error))
            continue
        accepted.append(entry)
    print(f"  通过 : {len(accepted)}")
    print(f"  拒绝 : {len(rejected)}")
    for relative, reason in rejected[:15]:
        print(f"    BAD  {relative}\n         {reason}")
    if len(rejected) > 15:
        print(f"    …（共 {len(rejected)} 个）")

    if args.expect_manifest:
        section("③ 与清单核对覆盖情况")
        check_manifest(args.incoming, args.expect_manifest, args.expect_column)

    if not args.apply:
        section("④ 结果（dry-run）")
        print("  未修改任何文件。确认无误后加 --apply 执行。")
        print(f"  预计：替换 {len(accepted)} 个，删除对应的旧文件。")
        return 0

    section("④ 执行合并")
    installed = 0
    deleted = 0
    for entry in accepted:
        target = entry["target"]
        if not os.path.exists(target) or os.path.getsize(target) != entry["size"]:
            # 先落位新文件（原子替换），再删旧文件。顺序不能反：
            # 若先删旧文件而落位失败，这一项的资源就彻底没了。
            os.makedirs(os.path.dirname(target) or ".", exist_ok=True)
            temp = target + ".incoming"
            shutil.copy2(entry["incoming"], temp)
            os.replace(temp, target)
            installed += 1
        for old in entry["superseded"]:
            # 只在目标文件确认存在且非空之后才删旧文件。
            if os.path.exists(target) and os.path.getsize(target) > 0:
                os.remove(old)
                deleted += 1

    print(f"  落位 : {installed} 个")
    print(f"  删除旧文件 : {deleted} 个")

    section("⑤ 合并后核对")
    video_dir = os.path.join(args.game, "data", "video")
    if os.path.isdir(video_dir):
        mp4 = [p for p in all_files(video_dir) if p.lower().endswith(".mp4")]
        webm = [p for p in all_files(video_dir) if p.lower().endswith(".webm")]
        print(f"  data/video: .mp4 {len(mp4)} 个 / .webm {len(webm)} 个")
        print("  预期：.mp4 数量等于本次替换数，.webm 数量相应减少。")
    total_files = sum(1 for _ in all_files(args.game))
    total_bytes = sum(os.path.getsize(p) for p in all_files(args.game))
    print(f"  资源总量 : {total_files} 个文件 / {human(total_bytes)}")
    print("\n  下一步建议：")
    print("    python3 tools/audit_serving.py game --port 8123   # 全量服务审计")
    print("    node tools/browser_smoke.mjs --port 8123          # 浏览器端到端验证")
    return 0


if __name__ == "__main__":
    sys.exit(main())
