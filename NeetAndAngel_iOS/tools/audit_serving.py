#!/usr/bin/env python3
"""NeetAndAngel iOS 移植 · 本地服务全量审计

对**真实运行中的 LocalServer** 逐个资源发 HEAD 请求，验证：

1. 每个文件都能被正确定位（路由 + 百分号编码 + 目录穿越守卫）；
2. 每个文件的 Content-Type 与扩展名匹配（MIME 表逐项核对）；
3. Content-Length 与磁盘上的字节数一致；
4. 响应 200，且带 Accept-Ranges。

为什么用 HEAD 而不是 GET：6.9GB 全量下载毫无必要，而且内容正确性已由
`asar_tool.py verify` 的全量 SHA-256 比对保证。这里要验的是**服务层**，
HEAD 请求会返回完整的 Content-Type / Content-Length 却不带正文，9 千多个
文件几秒就能扫完。

为什么必须做这一轮：交接文档 §11 把「中文/空格文件名请求 404」列为坑位之一。
本作资源里有大量非 ASCII 文件名（`初めにお読み下さいV143.txt` 之类）与
含空格的文件名，只要有百分号编码处理不当，对应资源在真机上就会静默加载失败。

用法：
    # 先起服务：cd app && dart run tool/serve_game.dart ../game 8123
    python3 tools/audit_serving.py game --port 8123
    python3 tools/audit_serving.py game --port 8123 --jobs 16 --verbose
"""

from __future__ import annotations

import argparse
import collections
import http.client
import os
import sys
import urllib.parse
from concurrent.futures import ThreadPoolExecutor

# 与 app/lib/local_server.dart 的 _contentType 保持一致的期望值。
# 这里刻意重复一份而不是去解析 Dart 源码：一旦两处不一致，测试会失败，
# 正好起到"改了 MIME 表必须同步更新审计"的提醒作用。
EXPECTED_TYPES = {
    "html": "text/html", "htm": "text/html",
    "js": "text/javascript", "mjs": "text/javascript",
    "css": "text/css", "json": "application/json",
    "ks": "text/plain", "txt": "text/plain", "ini": "text/plain", "tjs": "text/plain",
    "csv": "text/csv", "xml": "text/xml",
    "png": "image/png", "jpg": "image/jpeg", "jpeg": "image/jpeg",
    "gif": "image/gif", "webp": "image/webp", "svg": "image/svg+xml",
    "bmp": "image/bmp", "ico": "image/x-icon",
    "webm": "video/webm", "mp4": "video/mp4", "m4v": "video/mp4",
    "m4a": "audio/mp4", "mp3": "audio/mpeg",
    "ogg": "audio/ogg", "oga": "audio/ogg", "wav": "audio/wav",
    "woff": "font/woff", "woff2": "font/woff2", "ttf": "font/ttf", "otf": "font/otf",
}


def collect(root: str) -> list[str]:
    found = []
    for dirpath, _dirnames, filenames in os.walk(root):
        for name in filenames:
            full = os.path.join(dirpath, name)
            found.append(os.path.relpath(full, root))
    found.sort()
    return found


def encode_path(relative: str) -> str:
    """按 segment 逐段百分号编码，保留 '/' 分隔符。"""
    return "/" + "/".join(urllib.parse.quote(part) for part in relative.split(os.sep))


def head_one(relative: str, port: int, root: str) -> tuple[str, str | None]:
    """返回 (相对路径, 错误描述或 None)。"""
    encoded = encode_path(relative)
    connection = http.client.HTTPConnection("127.0.0.1", port, timeout=15)
    try:
        connection.request("HEAD", encoded)
        response = connection.getresponse()
        response.read()
    except Exception as error:  # noqa: BLE001 - 逐条容错，末尾统一汇报
        connection.close()
        return relative, f"请求异常: {error}"
    finally:
        try:
            connection.close()
        except Exception:
            pass

    if response.status != 200:
        return relative, f"HTTP {response.status}（请求路径 {encoded}）"

    content_type = (response.getheader("Content-Type") or "").split(";")[0].strip().lower()
    extension = relative.rsplit(".", 1)[-1].lower() if "." in relative else ""
    expected = EXPECTED_TYPES.get(extension)
    if expected is not None and content_type != expected:
        return relative, f"Content-Type 为 {content_type}，期望 {expected}"

    declared = response.getheader("Content-Length")
    actual = os.path.getsize(os.path.join(root, relative))
    if declared is not None and int(declared) != actual:
        return relative, f"Content-Length {declared} != 磁盘 {actual}"

    if (response.getheader("Accept-Ranges") or "").lower() != "bytes":
        return relative, "缺少 Accept-Ranges: bytes"
    return relative, None


def main() -> int:
    parser = argparse.ArgumentParser(description="LocalServer 全量服务审计")
    parser.add_argument("root", help="服务的目标目录（应与服务器 root 一致）")
    parser.add_argument("--port", type=int, default=8123)
    parser.add_argument("--jobs", type=int, default=16)
    parser.add_argument("--verbose", action="store_true", help="打印每个文件的结果")
    args = parser.parse_args()

    if not os.path.isdir(args.root):
        print(f"[ERROR] 目录不存在: {args.root}", file=sys.stderr)
        return 1

    # 先确认服务确实在跑，避免把"没起服务"误报成"全部文件有问题"。
    try:
        probe = http.client.HTTPConnection("127.0.0.1", args.port, timeout=5)
        probe.request("HEAD", "/index.html")
        probe_status = probe.getresponse().status
        probe.close()
    except Exception as error:  # noqa: BLE001
        print(f"[ERROR] 无法连接 127.0.0.1:{args.port}（{error}）。"
              f"请先执行：cd app && dart run tool/serve_game.dart ../game {args.port}",
              file=sys.stderr)
        return 1
    if probe_status != 200:
        print(f"[ERROR] 服务返回 {probe_status}，index.html 不可达", file=sys.stderr)
        return 1

    files = collect(args.root)
    print(f"== LocalServer 全量服务审计 ==")
    print(f"端口        : {args.port}")
    print(f"目标目录    : {os.path.abspath(args.root)}")
    print(f"文件总数    : {len(files)}")
    print(f"并发        : {args.jobs}")
    print("-" * 64, flush=True)

    failures: list[tuple[str, str]] = []
    by_extension: collections.Counter = collections.Counter()
    with ThreadPoolExecutor(max_workers=args.jobs) as pool:
        for index, (relative, error) in enumerate(
            pool.map(lambda r: head_one(r, args.port, args.root), files), 1
        ):
            extension = relative.rsplit(".", 1)[-1].lower() if "." in relative else "(无)"
            by_extension[extension] += 1
            if error:
                failures.append((relative, error))
                print(f"    FAIL {relative}\n         {error}", flush=True)
            elif args.verbose:
                print(f"    OK   {relative}")
            if index % 1000 == 0 or index == len(files):
                print(f"  进度 {index}/{len(files)}  失败 {len(failures)}", flush=True)

    print("-" * 64)
    print(f"通过 : {len(files) - len(failures)}")
    print(f"失败 : {len(failures)}")
    ok = not failures
    print(">>> 服务审计: " + ("全部资源可正常服务 ✅" if ok else "存在无法服务的资源 ❌"))
    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main())
