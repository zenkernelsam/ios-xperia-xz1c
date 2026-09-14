#!/usr/bin/env python3
"""NeetAndAngel iOS 移植 · asar 解包 / 校验工具

为什么不用现成的 @electron/asar？
--------------------------------
本游戏的 app.asar 头部把每个条目的 ``offset`` 序列化成了**字符串**
（老版本 asar 打包器的产物）：::

    "offset": "12345"      # 而非数字 12345

新版 @electron/asar 解包时执行 ``数据区起点 + offset``，在 JS 里字符串相加
变成**拼接**（``331992 + "12345"`` -> ``"33199212345"``），随后拿这个天文
数字当文件偏移去 read，越过 EOF 读回 0 字节；而目标文件早已被预分配成正确
大小，于是产出「体积正确、内容全零」的伪文件。实测 6294 个文件中有 942 个
（约 4093 MB，包含 index.html / tyrano/*.js / 大量 .webm）被写坏，且
进程退出码仍为 0、无任何报错，非常隐蔽。

本脚本显式把 offset 转成 int 再 seek，因此结果与头部记录严格一一对应。

用法
----
    python3 tools/asar_tool.py info   <app.asar>
    python3 tools/asar_tool.py extract <app.asar> <目标目录> [--force]
    python3 tools/asar_tool.py verify  <app.asar> <目标目录> [--quiet]
"""

from __future__ import annotations

import argparse
import hashlib
import json
import os
import struct
import sys
from typing import Iterator

CHUNK = 1 << 20  # 1 MiB


def read_header(asar_path: str) -> tuple[dict, int]:
    """解析 asar 头部，返回 (头部 JSON, 数据区起始偏移)。

    asar 布局：
        [0:4]   uint32  pickle 中数据长度
        [4:8]   uint32  头部 pickle 长度（即 JSON 块长度）
        [8:8+n] 头部 pickle（内嵌 UTF-8 JSON）
        之后    数据区，每个文件按头部的 offset/size 排列
    """
    file_size = os.path.getsize(asar_path)
    with open(asar_path, "rb") as handle:
        prefix = handle.read(8)
        if len(prefix) < 8:
            raise SystemExit(f"[ERROR] {asar_path} 头部不足 8 字节，不是合法 asar")
        pickle_size = struct.unpack("<I", prefix[4:8])[0]
        if pickle_size <= 0 or 8 + pickle_size > file_size:
            raise SystemExit(f"[ERROR] 头部长度 {pickle_size} 越界，asar 可能损坏")
        payload = handle.read(pickle_size)

    start = payload.find(b"{")
    if start < 0:
        raise SystemExit("[ERROR] 头部未找到 JSON 起始符")
    # 尾部含 pickle 对齐填充，必须用 raw_decode 而非 json.loads
    header, _ = json.JSONDecoder().raw_decode(payload[start:].decode("utf-8", "ignore"))
    return header, 8 + pickle_size


def walk(node: dict, prefix: str = "") -> Iterator[tuple[str, dict]]:
    """深度优先遍历头部，产出 (相对路径, 条目) —— 只含叶子文件。"""
    for name, value in node.get("files", {}).items():
        path = f"{prefix}/{name}" if prefix else name
        if "files" in value:
            yield from walk(value, path)
        else:
            yield path, value


def entry_offset(entry: dict) -> int:
    """把 offset 显式转 int —— 本脚本存在的全部理由，见模块文档。"""
    raw = entry.get("offset", 0)
    try:
        return int(raw)
    except (TypeError, ValueError):
        raise SystemExit(f"[ERROR] 无法解析 offset: {raw!r}")


def cmd_info(asar_path: str) -> int:
    header, data_start = read_header(asar_path)
    entries = list(walk(header))
    total = sum(e["size"] for _, e in entries)
    declared = os.path.getsize(asar_path) - data_start
    unpacked = [p for p, e in entries if e.get("unpacked")]

    ordered = sorted(entries, key=lambda kv: entry_offset(kv[1]))
    cumulative = 0
    gaps = 0
    for _, entry in ordered:
        if entry_offset(entry) != cumulative:
            gaps += 1
        cumulative += entry["size"]

    print(f"asar 文件        : {asar_path}")
    print(f"asar 体积        : {os.path.getsize(asar_path)}")
    print(f"头部长度         : {data_start - 8}  (+8 字节 pickle 前缀 = {data_start})")
    print(f"登记文件数       : {len(entries)}")
    print(f"登记 size 之和   : {total}")
    print(f"数据区长度       : {declared}")
    print(f"缺口字节         : {declared - total}   (0 表示数据区连续、无空洞)")
    print(f"偏移不连续条目   : {gaps}   (0 表示按 offset 累加可完整覆盖数据区)")
    print(f"unpacked 条目    : {len(unpacked)}")
    if unpacked:
        for path in unpacked[:10]:
            print(f"    - {path}")
    return 0


def cmd_extract(asar_path: str, target: str, force: bool, only: str | None) -> int:
    header, data_start = read_header(asar_path)
    entries = list(walk(header))
    if not entries:
        raise SystemExit("[ERROR] 头部登记文件数为 0")
    if only:
        # 按需解包子集：只要几百个大文件时，比整包解出六千多个小文件快很多
        # （Windows/NTFS 上小文件的元数据开销往往比字节数更耗时）。
        entries = [(p, e) for p, e in entries if only in p]
        if not entries:
            raise SystemExit(f"[ERROR] --filter {only!r} 没有匹配到任何条目")
        print(f"  仅解包匹配 {only!r} 的 {len(entries)} 个条目")

    os.makedirs(target, exist_ok=True)
    written = 0
    skipped = 0
    failed: list[tuple[str, str]] = []

    with open(asar_path, "rb") as archive:
        for index, (path, entry) in enumerate(entries, 1):
            size = entry["size"]
            destination = os.path.join(target, *path.split("/"))
            os.makedirs(os.path.dirname(destination) or ".", exist_ok=True)

            if size == 0:
                open(destination, "wb").close()
                written += 1
                continue
            if not force and os.path.exists(destination):
                if os.path.getsize(destination) == size:
                    skipped += 1
                    continue

            try:
                archive.seek(data_start + entry_offset(entry))
                remaining = size
                with open(destination, "wb") as out:
                    while remaining > 0:
                        block = archive.read(min(CHUNK, remaining))
                        if not block:
                            raise IOError(
                                f"asar 提前结束：期望 {size} 字节，"
                                f"还差 {remaining} 字节"
                            )
                        out.write(block)
                        remaining -= len(block)
                written += 1
            except Exception as error:  # noqa: BLE001 - 逐条容错，末尾统一汇报
                failed.append((path, str(error)))

            if index % 500 == 0 or index == len(entries):
                print(f"  进度 {index}/{len(entries)}", flush=True)

    print("-" * 60)
    print(f"写入成功 : {written}")
    print(f"跳过     : {skipped}")
    print(f"失败     : {len(failed)}")
    for path, reason in failed[:10]:
        print(f"    FAIL {path} :: {reason}")
    return 1 if failed else 0


def cmd_verify(asar_path: str, source: str, quiet: bool) -> int:
    """逐文件比对 asar 内字节与磁盘文件字节，输出 SHA-256 摘要。

    这是防止「体积对、内容全零」这类静默损坏的唯一可靠手段，
    所以比对的是内容哈希而不是大小。
    """
    header, data_start = read_header(asar_path)
    entries = list(walk(header))
    mismatch: list[str] = []
    missing: list[str] = []
    checked = 0
    verified_bytes = 0

    with open(asar_path, "rb") as archive:
        for index, (path, entry) in enumerate(entries, 1):
            destination = os.path.join(source, *path.split("/"))
            if not os.path.exists(destination):
                missing.append(path)
                continue

            size = entry["size"]
            archive.seek(data_start + entry_offset(entry))
            remaining = size
            archive_hash = hashlib.sha256()
            while remaining > 0:
                block = archive.read(min(CHUNK, remaining))
                if not block:
                    break
                archive_hash.update(block)
                remaining -= len(block)

            disk_hash = hashlib.sha256()
            with open(destination, "rb") as handle:
                while True:
                    block = handle.read(CHUNK)
                    if not block:
                        break
                    disk_hash.update(block)

            if os.path.getsize(destination) != size:
                mismatch.append(f"{path} (大小 {os.path.getsize(destination)} != {size})")
            elif archive_hash.digest() != disk_hash.digest():
                mismatch.append(f"{path} (哈希不一致 {archive_hash.hexdigest()[:12]} / {disk_hash.hexdigest()[:12]})")
            else:
                verified_bytes += size
            checked += 1
            if not quiet and (index % 500 == 0 or index == len(entries)):
                print(f"  进度 {index}/{len(entries)}", flush=True)

    print("-" * 60)
    print(f"比对文件数 : {checked}")
    print(f"校验字节数 : {verified_bytes}  ({verified_bytes / 1024 / 1024 / 1024:.2f} GiB)")
    print(f"缺失       : {len(missing)}")
    print(f"不一致     : {len(mismatch)}")
    for item in mismatch[:10]:
        print(f"    BAD  {item}")
    for item in missing[:10]:
        print(f"    MISS {item}")
    print(">>> 校验结果: " + ("通过 ✅" if not mismatch and not missing else "失败 ❌"))
    return 0 if not mismatch and not missing else 1


def main() -> int:
    parser = argparse.ArgumentParser(
        description="NeetAndAngel asar 解包/校验工具（修正字符串 offset 问题）"
    )
    sub = parser.add_subparsers(dest="command", required=True)

    p_info = sub.add_parser("info", help="打印头部结构信息并检测空洞")
    p_info.add_argument("asar")

    p_extract = sub.add_parser("extract", help="按头部偏移精确解包")
    p_extract.add_argument("asar")
    p_extract.add_argument("target")
    p_extract.add_argument("--force", action="store_true", help="覆盖已存在文件")
    p_extract.add_argument(
        "--filter", default=None, metavar="SUBSTR",
        help="只解包路径包含该子串的条目（如 data/video），用于在另一台机器上按需取子集",
    )

    p_verify = sub.add_parser("verify", help="逐文件哈希比对 asar 与磁盘")
    p_verify.add_argument("asar")
    p_verify.add_argument("source")
    p_verify.add_argument("--quiet", action="store_true", help="不打印进度")

    args = parser.parse_args()
    if args.command == "info":
        return cmd_info(args.asar)
    if args.command == "extract":
        return cmd_extract(args.asar, args.target, args.force, args.filter)
    if args.command == "verify":
        return cmd_verify(args.asar, args.source, args.quiet)
    return 2


if __name__ == "__main__":
    sys.exit(main())
