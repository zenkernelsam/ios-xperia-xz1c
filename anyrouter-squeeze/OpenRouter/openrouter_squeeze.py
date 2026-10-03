#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
openrouter_squeeze.py
=====================
OpenRouter 自动"挤"进去工具（probe 探测 / proxy 自动重试代理）

【独立脚本】与 anyroute_squeeze.py（AnyRouter 版）完全独立：
- 不共享配置、不共享代码、不互相影响
- 默认端口 18181（AnyRouter 版是 18180）
- 上游：OpenRouter https://openrouter.ai/api/v1

研究结论
--------
- Codex 桌面端 / Codex CLI 通过 OpenAI Responses API 与 OpenRouter 通信：
      POST {base_url}/responses      （例如 https://openrouter.ai/api/v1/responses）
      Header: Authorization: Bearer <OpenRouter Key>
      Body:   {"model":"provider/model","input":..., ...}
- OpenRouter 免费/热门模型被挤爆时返回 HTTP 429，错误体形如：
      {"error":{"message":"Provider returned error","code":429,
        "metadata":{"raw":"z-ai/glm-5.3-flash is temporarily rate-limited upstream...",
        "provider_name":"Stealth","is_byok":false,
        "limit_source":"upstream_provider_shared_pool",...}}}
  特征是 429 + "rate-limited" / "shared_pool" / "Provider returned error"。
- Key 无效返回 401/403，余额不足返回 402（这些是致命错误，不白刷）。

两种模式
--------
1) probe（默认）
   每隔 interval 秒（带 jitter 随机抖动）向 /api/v1/responses 发一个最小请求，
   一旦成功(HTTP 200)就声音 + 系统通知提醒"挤进去了"。

2) proxy
   在本机 127.0.0.1:<port> 起一个本地代理，把 Codex / Piebald 的 /api/v1/responses 请求
   转发给 OpenRouter；遇到 429 限流 / 5xx 上游故障时自动带抖动间隔重发同一个请求，
   直到成功，再把流式(SSE)响应透传给客户端。彻底免除手动重试。

流式模式说明（v1.1.0）
----------------------
默认 = 「先发响应头 + 静默重试」：一收到请求立即发 200 + SSE 响应头并 flush
（吊住 TCP 连接，Piebald 的 HTTP transport 不会因等不到头而断连重试），
然后零事件字节静默重试上游；成功后透传真实 SSE 流。
不发心跳注释（心跳会触发部分客户端 'idle timeout waiting for SSE'）。
--early-headers 与默认的区别只是多了 ': keepalive' 心跳（实验性，不推荐）。
--buffer-stream 仍是可选最稳模式（完整缓冲后一次发，完成前客户端无输出）。

用法示例
--------
python3 openrouter_squeeze.py --mode proxy --key sk-or-v1-xxxx --model z-ai/glm-5.3-flash
python3 openrouter_squeeze.py --mode proxy --key sk-or-v1-xxxx --buffer-stream
python3 openrouter_squeeze.py --mode probe --key sk-or-v1-xxxx --model z-ai/glm-5.3-flash
python3 openrouter_squeeze.py --apply-config   # 把 ~/.codex/config.toml 指到本地代理(含备份)

API Key 给法（任选其一；proxy 模式下也可以全都不配，直接透传 Codex 发来的 header）：
1) --key sk-or-v1-xxxx
2) 环境变量 OPENROUTER_API_KEY
3) 脚本同目录放一个 openrouter_key.txt（内容就是 key）
4) 把 key 写进 ~/.codex/auth.json（OPENAI_API_KEY 字段，即"在 Codex 里设置 key"）

纯 Python 标准库实现，无第三方依赖，macOS / Windows / Linux 系统自带 python3 均可运行。
"""

import argparse
import http.client
import json
import os
import random
import re
import shutil
import socket
import subprocess
import sys
import threading
import time
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from urllib import request as urllib_request
from urllib.error import HTTPError, URLError
from urllib.parse import urlparse

# ----------------------------------------------------------------------------
# 常量
# ----------------------------------------------------------------------------
# proxy 模式下模型名由 Codex 请求体决定（--model 仅用于 probe 模式与横幅显示）
DEFAULT_MODEL = "z-ai/glm-5.3-flash"
DEFAULT_BASE_URL = "https://openrouter.ai/api/v1"
DEFAULT_PORT = 18181
DEFAULT_INTERVAL = 5.0        # 基础间隔（秒）
DEFAULT_JITTER = 2.0          # 抖动幅度（秒），用于防封号/封IP
CONFIG_TOML_PATH = os.path.expanduser("~/.codex/config.toml")
SCRIPT_DIR = os.path.dirname(os.path.abspath(__file__))
USER_AGENT = "openrouter-squeeze/1.2"
VERSION = "1.2.0"

# 判定"容量/限流/上游故障"的错误特征（大小写不敏感）
CAPACITY_PATTERNS = [
    re.compile(r"rate[- ]limited", re.I),
    re.compile(r"rate limit", re.I),
    re.compile(r"shared_pool", re.I),
    re.compile(r"shared pool", re.I),
    re.compile(r"provider returned error", re.I),
    re.compile(r"no provider available", re.I),
    re.compile(r"limit_source", re.I),
    re.compile(r"temporarily", re.I),
    re.compile(r"retry shortly", re.I),
    re.compile(r"upstream", re.I),
    re.compile(r"overload", re.I),
    re.compile(r"capacity", re.I),
    re.compile(r"busy", re.I),
    re.compile(r"too many", re.I),
    re.compile(r"high demand", re.I),
]


def stream_is_complete(data):
    """判断一段 SSE 流是否已到达终点（含响应完成/失败/不完整/DONE 标记）。"""
    if isinstance(data, bytes):
        text = data.decode("utf-8", "replace")
    else:
        text = data
    markers = (
        '"type":"response.completed"', '"type": "response.completed"',
        '"type":"response.failed"', '"type": "response.failed"',
        '"type":"response.incomplete"', '"type": "response.incomplete"',
        'data: [DONE]',
    )
    return any(m in text for m in markers)

# ----------------------------------------------------------------------------
# 工具函数
# ----------------------------------------------------------------------------
def ts():
    """当前时间戳字符串，用于日志"""
    return time.strftime("%H:%M:%S")


def esc(s):
    """转义 osascript 字符串里的引号和反斜杠"""
    return str(s).replace("\\", "\\\\").replace('"', '\\"')


def load_key(args, required=True):
    """从 --key / OPENROUTER_API_KEY 环境变量 / 脚本同目录 openrouter_key.txt /
    ~/.codex/auth.json 读取 OpenRouter Key。

    proxy 模式下 required=False：若所有来源都没有，返回 None，
    此时代理会透传 Codex 发来的 Authorization header（即"在 Codex 里设置的 key"）。
    """
    if args.key:
        return args.key
    env = os.environ.get("OPENROUTER_API_KEY")
    if env:
        return env
    try:
        keyfile = os.path.join(SCRIPT_DIR, "openrouter_key.txt")
        if os.path.exists(keyfile):
            with open(keyfile, "r", encoding="utf-8") as f:
                k = f.read().strip()
                if k:
                    return k
    except Exception:
        pass
    try:
        auth_path = os.path.expanduser("~/.codex/auth.json")
        if os.path.exists(auth_path):
            with open(auth_path, "r", encoding="utf-8") as f:
                k = json.load(f).get("OPENAI_API_KEY")
                if k:
                    return k
    except Exception:
        pass
    if required:
        print("错误：未找到 OpenRouter API Key。")
        print("  请用 --key 指定，或设置环境变量 OPENROUTER_API_KEY，")
        print("  在脚本同目录放 openrouter_key.txt，或把 key 写进 ~/.codex/auth.json。")
        sys.exit(1)
    print("提示：未单独配置 OpenRouter key，将透传 Codex 发来的 Authorization header。", flush=True)
    return None


def classify(status, body):
    """
    把上游响应归类为：
      success  - 请求真正成功（挤进去了）
      capacity - 限流/上游故障，值得重试
      retry    - 其它可重试错误（网络层/5xx 等）
      fatal    - 不可重试（Key 无效 401/403、余额不足 402、格式错误 4xx 等），应停止
    """
    if 200 <= status < 300:
        return "success"
    text = (body or "").lower()
    if status in (401, 403, 402):
        return "fatal"
    if status == 429:
        return "capacity"  # 限流，OpenRouter 的 429 一律值得重试
    if status == 408:  # 请求超时，可以重试
        return "retry"
    if 500 <= status < 600:
        return "capacity" if any(p.search(text) for p in CAPACITY_PATTERNS) else "retry"
    # 其余 4xx 默认仍是 fatal（确定性参数错误，如 DeepSeek 的 reasoning_text 未回传）。
    # 但 OpenRouter 会把【上游供应商的临时故障】打包成 400 返回：
    #   {"error":{"message":"Provider returned error","code":400,"metadata":{"raw":"ERROR",...}}}
    # 这类本质是渠道临时挂了，重试就能过 —— 必须兜住自动重试，
    # 绝不能透传给 Piebald 导致对话终止（无人值守的核心保障）。
    if any(p.search(text) for p in CAPACITY_PATTERNS):
        return "capacity"
    return "fatal"


def short_reason(status, body):
    """从错误体里提取一句话原因"""
    if body:
        try:
            obj = json.loads(body)
            msg = obj.get("error", {}).get("message") or obj.get("message") or obj.get("detail")
            if msg:
                msg = str(msg).split("\n")[0]
                return f"HTTP {status} · {msg[:80]}"
            meta = obj.get("error", {}).get("metadata", {})
            if isinstance(meta, dict) and meta.get("raw"):
                return f"HTTP {status} · {str(meta['raw'])[:80]}"
        except Exception:
            pass
        t = re.sub(r"\s+", " ", body).strip()
        if t:
            return f"HTTP {status} · {t[:80]}"
    return f"HTTP {status}"


def notify(title, message, enabled=True):
    """跨平台通知：
    - macOS   : osascript 系统通知 + 声音
    - Windows : winsound 系统提示音（零依赖）
    - 其它/失败: 退回终端响铃
    """
    print(f"\n=== {title} ===\n{message}\n", flush=True)
    if not enabled:
        return
    try:
        if sys.platform == "darwin":
            script = (f'display notification "{esc(message)}" '
                      f'with title "{esc(title)}" sound name "Glass"')
            subprocess.run(["osascript", "-e", script], check=False,
                           capture_output=True, timeout=10)
        elif sys.platform == "win32":
            import winsound
            for _ in range(3):
                winsound.MessageBeep(winsound.MB_ICONASTERISK)
                time.sleep(0.4)
        else:
            sys.stdout.write("\a")
            sys.stdout.flush()
    except Exception:
        sys.stdout.write("\a")
        sys.stdout.flush()


def apply_no_thinking(body_bytes):
    """往请求体注入 {"reasoning":{"effort":"none"}}（DeepSeek 官方关闭思考模式的
    Responses API 参数）。用于规避 DeepSeek 思考模式多轮对话的确定性 400：
      The `reasoning_text` in the thinking mode must be passed back to the API.
    （Piebald 目前不会把上一轮 reasoning_text 回传，这类错误重试永远不会成功，
    只能让模型不产生 reasoning 才能根治。）非 JSON 体原样返回。"""
    try:
        obj = json.loads(body_bytes)
        if not isinstance(obj, dict):
            return body_bytes
    except Exception:
        return body_bytes
    obj["reasoning"] = {"effort": "none"}
    obj.pop("thinking", None)
    return json.dumps(obj, ensure_ascii=False).encode("utf-8")


def jittered_wait(interval, jitter, extra_base=0.0):
    """随机抖动后的等待秒数（最小 1 秒）"""
    return max(interval + extra_base + random.uniform(-jitter, jitter), 1.0)


class Tee:
    """同时写到终端和日志文件（双写），用于 --log-file"""

    def __init__(self, stream, path):
        self.stream = stream
        self.file = open(path, "a", encoding="utf-8", buffering=1)
        self.closed = False

    def write(self, data):
        if self.closed:
            return self.stream.write(data)
        self.stream.write(data)
        self.file.write(data)
        return len(data)

    def flush(self):
        self.stream.flush()
        if not self.closed:
            self.file.flush()

    def fileno(self):
        return self.stream.fileno()


def setup_logging(log_file):
    """若指定 --log-file，则把 stdout/stderr 双写到文件（保留终端输出）。"""
    if log_file:
        os.makedirs(os.path.dirname(os.path.abspath(log_file)), exist_ok=True)
        sys.stdout = Tee(sys.stdout, log_file)
        sys.stderr = Tee(sys.stderr, log_file)
        print(f"[{ts()}] 日志已双写至: {os.path.abspath(log_file)}", flush=True)


# ----------------------------------------------------------------------------
# HTTP 请求（纯标准库 urllib）
# ----------------------------------------------------------------------------
def build_request(url, body_bytes, key, stream):
    headers = {
        "Authorization": "Bearer " + key,
        "Content-Type": "application/json",
        "Accept": "text/event-stream" if stream else "application/json",
        "OpenAI-Beta": "responses=v1",
        "User-Agent": USER_AGENT,
    }
    return urllib_request.Request(url, data=body_bytes, headers=headers, method="POST")


def http_post_json(url, body_bytes, key, timeout):
    """发一次非流式 POST，返回 (status, headers, body_text)。
    网络/超时错误会以 URLError 抛出，由调用方捕获。"""
    req = build_request(url, body_bytes, key, stream=False)
    try:
        with urllib_request.urlopen(req, timeout=timeout) as resp:
            data = resp.read()
            return resp.status, resp.headers, data.decode("utf-8", "replace")
    except HTTPError as e:
        data = e.read()
        body = data.decode("utf-8", "replace") if data else ""
        return e.code, e.headers, body


# ----------------------------------------------------------------------------
# 模式一：probe 探测 + 通知
# ----------------------------------------------------------------------------
def run_probe(args, key):
    url = args.base_url.rstrip("/") + "/responses"
    body = json.dumps({
        "model": args.model,
        "input": "hi",
        "max_output_tokens": 1,
    }).encode("utf-8")

    print("=" * 64)
    print(f"OpenRouter 探测模式（probe）  v{VERSION}")
    print("=" * 64)
    print(f"目标     : POST {url}")
    print(f"模型     : {args.model}")
    print(f"间隔     : {args.interval}s ± {args.jitter}s"
          + ("" if args.max_retries else "（无限重试，Ctrl+C 退出）"))
    print("Ctrl+C 随时退出\n")

    attempt = 0
    start = time.time()
    try:
        while True:
            attempt += 1
            try:
                status, headers, resp_body = http_post_json(url, body, key, args.timeout)
            except URLError as e:
                print(f"[{ts()}] 尝试 #{attempt}: 网络错误 {e.reason}")
                if args.max_retries and attempt >= args.max_retries:
                    print("已达最大重试次数，退出。")
                    return 1
                time.sleep(jittered_wait(args.interval, args.jitter))
                continue
            except Exception as e:
                print(f"[{ts()}] 尝试 #{attempt}: 请求异常 {e}")
                if args.max_retries and attempt >= args.max_retries:
                    print("已达最大重试次数，退出。")
                    return 1
                time.sleep(jittered_wait(args.interval, args.jitter))
                continue

            kind = classify(status, resp_body)

            if kind == "success":
                elapsed = time.time() - start
                msg = (f"成功！第 {attempt} 次尝试，用时 {elapsed:.1f}s。"
                       f"模型 {args.model} 现在可用，可以去用 Codex 了！")
                print(f"[{ts()}] ✅ {msg}")
                notify("OpenRouter 挤进去了", msg, enabled=not args.no_notify)
                if args.monitor:
                    print(f"[{ts()}] （--monitor 模式：继续监控中...）")
                    time.sleep(jittered_wait(args.interval, args.jitter))
                    continue
                return 0

            if kind == "fatal":
                print(f"[{ts()}] ⛔ 不可重试错误（Key 失效 / 余额不足 / 模型不存在等）：")
                print("   " + short_reason(status, resp_body))
                return 1

            # capacity / retry
            print(f"[{ts()}] 尝试 #{attempt}: {short_reason(status, resp_body)} → 等待后重试")
            if args.max_retries and attempt >= args.max_retries:
                print("已达最大重试次数，退出。")
                return 1
            time.sleep(jittered_wait(args.interval, args.jitter))
    except KeyboardInterrupt:
        print(f"\n[{ts()}] 已手动停止（共尝试 {attempt} 次，耗时 {time.time()-start:.1f}s）")
        return 130


# ----------------------------------------------------------------------------
# 模式二：proxy 自动重试代理
# ----------------------------------------------------------------------------
PROXY = {
    "base_url": None,       # 上游根地址（用于路径映射）
    "key": None,
    "model": None,
    "interval": DEFAULT_INTERVAL,
    "jitter": DEFAULT_JITTER,
    "max_retries": 0,
    "timeout": 60.0,
    "keepalive": 10.0,      # --early-headers 模式下，重试期间发心跳注释的间隔（秒）
    "early_headers": False, # 默认 False=先重试上游、成功后才发头（第一版风格，最稳）
    "stream_timeout": 600.0,  # 流式读取上游响应的 socket 超时（秒）。高峰时上游推理停顿可能>20s，
                              # 若用默认20s会把流切断导致 Codex "error decoding response body"
    "buffer_stream": False, # True=完整缓冲上游流再一次性发出（最稳，完成前Codex看不到输出）
    "debug_headers": False, # True=打印上游响应头（诊断用）
    "no_thinking": False,   # True=往请求体注入 reasoning.effort=none（关思考模式，
                            # 根治 DeepSeek 思考模式多轮 400：reasoning_text must be passed back）
    "upstream_timeout": 45.0, # "挤进去"阶段（拿到上游响应头之前）的单次请求超时秒。
                              # 必须远小于 stream_timeout：否则单次请求以600s霸占 RETRY_LOCK，
                              # 其他对话的请求排队饿死 → 客户端等不到响应断连（10054连锁）。
}

# 逐跳(hop-by-hop)响应头，转发时必须剥离（RFC 2616 §13.5.1）
HOP_BY_HOP = {
    "connection", "keep-alive", "proxy-authenticate", "proxy-authorization",
    "te", "trailer", "transfer-encoding", "upgrade",
}
# 转发上游头时需要跳过的其它头（避免与 BaseHTTPRequestHandler 自动生成的头重复）
SKIP_FORWARD = HOP_BY_HOP | {"server", "date", "content-length"}

def _dbg(msg):
    if os.environ.get("OR_DEBUG"):
        print(f"[{ts()}.{int(time.time()*1000)%1000:03d}] [dbg] {msg}", flush=True)


# 全局重试锁：保证同时只有 1 个请求在打上游，避免多路并发轰炸 OpenRouter 触发风控。
# 锁只包住"发上游请求"这一小段（不放 sleep），多请求会轮流抢锁，而不是并行轰炸。
RETRY_LOCK = threading.Lock()


class ProxyServer(ThreadingHTTPServer):
    daemon_threads = True
    # ⚠️ Windows 专属大坑：SO_REUSEADDR 在 Windows 上允许【两个进程同时 bind 同一端口】，
    # 内核会把新连接随机分发给其中一个实例 → 表现为间歇性 10054（远程主机强迫关闭连接）、
    # 时好时坏、日志对不上。所以 Windows 上必须独占绑定；非 Windows 保留 REUSEADDR
    # 以便快速重启（绕过 TIME_WAIT）。
    allow_reuse_address = (os.name != "nt")
    # 默认 listen backlog 只有 5。多个对话同时被客户端传输层重试时，
    # 突发连接会挤爆 backlog 被 RST（同样是 10054 的来源之一），调大到 128。
    request_queue_size = 128

    def server_bind(self):
        if os.name == "nt":
            # 双保险：即使别的进程开了 SO_REUSEADDR，也不允许它再抢绑这个端口
            try:
                self.socket.setsockopt(socket.SOL_SOCKET, socket.SO_EXCLUSIVEADDRUSE, 1)
            except OSError:
                pass
        super().server_bind()

    def get_request(self):
        sock, addr = super().get_request()
        _dbg(f"accept() <- {addr}")
        return sock, addr


class ProxyHandler(BaseHTTPRequestHandler):
    protocol_version = "HTTP/1.1"
    server_version = "openrouter-squeeze/1.2.0"

    def __init__(self, *args, **kwargs):
        # 写锁：心跳线程与主线程可能同时写 wfile，需要串行化
        self._write_lock = threading.Lock()
        # 标记：响应头（SSE）是否已发给客户端。已发头后任何异常都不能再写
        # JSON 错误体（会造成协议错乱 → 客户端 10054），只能安静关闭连接。
        self._stream_headers_sent = False
        super().__init__(*args, **kwargs)

    def log_message(self, fmt, *args):
        # 默认静默成功请求；--verbose 时记录每一个经过代理的请求
        if PROXY.get("verbose"):
            print(f"[{ts()}] [proxy] {fmt % args}", flush=True)

    def handle(self):
        # Windows 上客户端断开时，BaseHTTPRequestHandler 在读下一条请求行处会抛
        # ConnectionResetError(10054)/ConnectionAbortedError(10053) 并刷整屏 traceback。
        # 这里统一安静处理（HANDOVER 踩坑记录 #8）。
        _dbg("handle() enter")
        try:
            super().handle()
        except (ConnectionError, BrokenPipeError, TimeoutError, OSError):
            _dbg(f"handle() caught OSError: {sys.exc_info()[1]!r}")
            self.close_connection = True
        _dbg("handle() exit")

    def finish(self):
        _dbg("finish() enter")
        try:
            super().finish()
        except Exception as e:
            _dbg(f"finish() error: {e!r}")
        _dbg("finish() exit")

    # ---------- 请求体读取（支持 Content-Length 与 chunked） ----------
    def read_body(self):
        te = (self.headers.get("Transfer-Encoding") or "").lower()
        if "chunked" in te:
            data = b""
            while True:
                line = self.rfile.readline().strip()
                if not line:
                    break
                try:
                    size = int(line, 16)
                except ValueError:
                    break
                if size == 0:
                    self.rfile.readline()  # 吃掉结尾 CRLF
                    break
                data += self.rfile.read(size)
                self.rfile.read(2)  # 吃掉块后的 CRLF
            return data
        length = int(self.headers.get("Content-Length") or 0)
        if length <= 0:
            return b""
        return self.rfile.read(length)

    # ---------- 路由 ----------
    def upstream_url_for(self, client_path):
        """把客户端相对 base_url 的路径映射回上游完整 URL。
        例：base_url=https://openrouter.ai/api/v1，客户端路径 /api/v1/responses
            → https://openrouter.ai/api/v1/responses
        注意：客户端（如 Piebald）可能发出 /api/v1//responses 这种双斜杠路径
        （base_url 末尾斜杠 + 请求路径开头斜杠叠加），需要折叠连续斜杠。
        """
        base = PROXY["base_url"].rstrip("/")
        base_path = urlparse(base).path.rstrip("/")  # 例如 "/api/v1"
        path_query = client_path
        path = path_query.split("?", 1)[0]
        query = path_query.split("?", 1)[1] if "?" in path_query else ""
        if base_path and path.startswith(base_path):
            rest = path[len(base_path):]
        else:
            rest = path
        # 折叠连续斜杠：//responses → /responses，避免转发成非法路径导致 404
        rest = re.sub(r"/{2,}", "/", rest)
        url = base + rest
        if query:
            url += "?" + query
        return url

    def client_label(self):
        """根据 User-Agent 判断客户端名称，用于日志输出。"""
        ua = (self.headers.get("User-Agent") or "").lower()
        if "piebald" in ua:
            return "Piebald"
        if "codex" in ua or "chatgpt" in ua or "openai" in ua:
            return "Codex"
        return "客户端"

    def do_POST(self):
        try:
            path = self.path.split("?", 1)[0]
            if path.rstrip("/").endswith("/responses"):
                self.handle_responses()
            else:
                self.forward_passthrough()
        except (ConnectionError, BrokenPipeError, OSError):
            # 客户端中途断开（Windows 上很常见：点了停止/关闭了连接）
            self.close_connection = True
        except Exception as e:
            print(f"[{ts()}] [proxy] 处理请求异常: {e}", flush=True)
            if getattr(self, "_stream_headers_sent", False):
                # 响应头已发出（SSE 已开始）后无法再写 JSON 错误体——此时再写会造成
                # 协议错乱，客户端表现为连接被强制关闭(10054)。安静关连接即可。
                self.close_connection = True
            else:
                try:
                    self.send_json_error(500, json.dumps({"error": {"message": f"proxy internal error: {e}"}}))
                except Exception:
                    # 响应头已发出（SSE 已开始）后无法再写 JSON 错误体——此时再写会造成协议错乱，
                    # 客户端表现为连接被强制关闭(10054)。安静关连接即可。
                    self.close_connection = True

    def do_GET(self):
        try:
            self.forward_passthrough()
        except (ConnectionError, BrokenPipeError, OSError):
            self.close_connection = True
        except Exception as e:
            print(f"[{ts()}] [proxy] 处理请求异常: {e}", flush=True)
            try:
                self.send_json_error(500, json.dumps({"error": {"message": f"proxy internal error: {e}"}}))
            except Exception:
                # 响应头已发出（SSE 已开始）后无法再写 JSON 错误体——此时再写会造成协议错乱，
                # 客户端表现为连接被强制关闭(10054)。安静关连接即可。
                self.close_connection = True

    # ---------- /api/v1/responses：自动重试转发 ----------
    def handle_responses(self):
        body = self.read_body()
        if not body:
            self.send_json_error(400, json.dumps({"error": {"message": "empty body"}}))
            return
        stream = False
        try:
            stream = bool(json.loads(body).get("stream"))
        except Exception:
            stream = False
        # --no-thinking：注入 reasoning.effort=none（关思考模式），
        # 根治 DeepSeek 思考模式多轮确定性 400（reasoning_text must be passed back）
        if PROXY.get("no_thinking"):
            body = apply_no_thinking(body)
        url = self.upstream_url_for(self.path)
        if stream:
            if PROXY.get("early_headers"):
                # 实验性：提前发头+心跳（可能触发 idle timeout waiting for SSE）
                self._hold_and_stream(url, body)
            elif PROXY.get("buffer_stream"):
                # 缓冲模式：完整读完上游流（截断则重试），再一次性发给 Codex
                self._buffer_and_stream(url, body)
            else:
                # 默认（第一版风格）：先静默重试上游，成功后才发响应头+增量透传真实流。
                self._retry_then_stream(url, body)
        else:
            self._retry_then_json(url, body)

    def _retry_then_stream(self, url, body):
        """流式请求（针对 Piebald 等客户端的默认模式）：
        先立即发 200 + SSE 响应头吊住 TCP 连接（不发任何假事件），再静默重试上游；
        成功后透传真实 SSE 流。与 --early-headers 的区别：
        - 不发 ': keepalive' 心跳注释（HANDOVER 记录过：心跳会触发部分客户端
          'idle timeout waiting for SSE'）；只发头、零字节等待。
          客户端处于"已收到响应头、等待 body"状态，其 HTTP 传输层不会因无数据而超时断连。
        - 上游请求用独立的短超时（PROXY["upstream_timeout"]），避免单次请求
          以 stream_timeout(600s) 霸占 RETRY_LOCK 导致其他请求饿死。"""
        # 0) 立即发送 SSE 响应头（chunked，零事件字节）。Piebald 的 HTTP 传输层
        #    在"已收到头、等待 body"状态下不会超时；重试期间保持零字节静默。
        if not self._begin_sse_stream():
            return
        attempt = 0
        while True:
            if not self._client_alive():
                print(f"[{ts()}] [proxy] 客户端已断开，停止重试（避免僵尸线程）", flush=True)
                return
            attempt += 1
            try:
                # 用全局锁串行化上游请求：同时只有 1 个请求在打 OpenRouter
                # （用有界超时版：挤进去阶段最多等 upstream_timeout，不霸占锁）
                with RETRY_LOCK:
                    resp = self.upstream_open_bounded(url, body)
            except HTTPError as e:
                err_body = e.read().decode("utf-8", "replace")
                kind = classify(e.code, err_body)
                if kind == "fatal":
                    # 已发头（SSE），只能以 error 事件收尾
                    print(f"[{ts()}] [proxy] ⛔ 不可重试错误 {e.code}，以 error 事件结束", flush=True)
                    self._send_error_event(e.code, err_body)
                    return
                self.log_retry(attempt, e.code, err_body)
                if PROXY["max_retries"] and attempt >= PROXY["max_retries"]:
                    self._send_error_event(e.code, err_body)
                    return
                if self._sleep_retry(retry_wait(e.code, e.headers)):
                    print(f"[{ts()}] [proxy] 客户端已断开，停止重试（避免僵尸线程）", flush=True)
                    return
                continue
            except Exception as e:
                self.log_retry(attempt, "network", str(e))
                if PROXY["max_retries"] and attempt >= PROXY["max_retries"]:
                    self._send_error_event(502, json.dumps({"error": {"message": str(e)}}))
                    return
                if self._sleep_retry(retry_wait(0, None)):
                    print(f"[{ts()}] [proxy] 客户端已断开，停止重试（避免僵尸线程）", flush=True)
                    return
                continue
            else:
                if attempt > 1:
                    print(f"[{ts()}] [proxy] ✅ 重试成功（第 {attempt} 次），开始透传流式响应", flush=True)
                self._forward_upstream(resp)
                return

    def _buffer_and_stream(self, url, body):
        """缓冲模式（--buffer-stream）：完整读完上游整条 SSE 流（直到出现完成标记）再一次性发给 Codex。
        上游若在完成前中断/超时，则整次重试。最稳，但 Codex 在完成前看不到任何输出。"""
        attempt = 0
        while True:
            if not self._client_alive():
                print(f"[{ts()}] [proxy] 客户端已断开，停止重试（避免僵尸线程）", flush=True)
                return
            attempt += 1
            try:
                with RETRY_LOCK:
                    resp = self.upstream_open_bounded(url, body)
            except HTTPError as e:
                err_body = e.read().decode("utf-8", "replace")
                kind = classify(e.code, err_body)
                if kind == "fatal":
                    print(f"[{ts()}] [proxy] ⛔ 不可重试错误 {e.code}，原样返回给 {self.client_label()}", flush=True)
                    self.send_json_error(e.code, err_body)
                    return
                self.log_retry(attempt, e.code, err_body)
                if PROXY["max_retries"] and attempt >= PROXY["max_retries"]:
                    self.send_json_error(e.code, err_body)
                    return
                if self._sleep_retry(retry_wait(e.code, e.headers)):
                    print(f"[{ts()}] [proxy] 客户端已断开，停止重试（避免僵尸线程）", flush=True)
                    return
                continue
            except Exception as e:
                self.log_retry(attempt, "network", str(e))
                if PROXY["max_retries"] and attempt >= PROXY["max_retries"]:
                    self.send_json_error(502, json.dumps({"error": {"message": str(e)}}))
                    return
                if self._sleep_retry(retry_wait(0, None)):
                    print(f"[{ts()}] [proxy] 客户端已断开，停止重试（避免僵尸线程）", flush=True)
                    return
                continue
            # 上游 2xx：读完整个响应体
            status = resp.status
            self.log_upstream_headers(resp)
            try:
                resp_headers = dict(resp.headers.items())
            except Exception:
                resp_headers = {}
            try:
                data = resp.read()
            except socket.timeout:
                try:
                    resp.close()
                except Exception:
                    pass
                self.log_retry(attempt, "read-timeout", "上游流读取超时（推理停顿过长），整次重试")
                if PROXY["max_retries"] and attempt >= PROXY["max_retries"]:
                    self.send_json_error(502, json.dumps({"error": {"message": "upstream read timeout"}}))
                    return
                if self._sleep_retry(retry_wait(0, None)):
                    return
                continue
            except Exception as e:
                try:
                    resp.close()
                except Exception:
                    pass
                self.log_retry(attempt, "read-error", str(e))
                if PROXY["max_retries"] and attempt >= PROXY["max_retries"]:
                    self.send_json_error(502, json.dumps({"error": {"message": str(e)}}))
                    return
                if self._sleep_retry(retry_wait(0, None)):
                    return
                continue
            finally:
                try:
                    resp.close()
                except Exception:
                    pass

            if not stream_is_complete(data):
                self.log_retry(attempt, "truncated-stream", "上游流在完成前中断，整次重试")
                if PROXY["max_retries"] and attempt >= PROXY["max_retries"]:
                    self.send_json_error(502, json.dumps({"error": {"message": "upstream stream truncated"}}))
                    return
                if self._sleep_retry(retry_wait(0, None)):
                    return
                continue

            # 完整流：一次性发出（Content-Length，无 chunked）
            if attempt > 1:
                print(f"[{ts()}] [proxy] ✅ 重试成功（第 {attempt} 次），已收到完整流，发送给 {self.client_label()}", flush=True)
            self._send_buffered(status, resp_headers, data)
            return

    def _send_buffered(self, status, resp_headers, data):
        """把已完整缓冲的上游响应一次性发给 Codex（带 Content-Length）。"""
        self.close_connection = True
        self.send_response(status)
        skip = set(SKIP_FORWARD)
        conn = resp_headers.get("Connection", "") or ""
        for tok in conn.split(","):
            tok = tok.strip().lower()
            if tok:
                skip.add(tok)
        for k, v in resp_headers.items():
            if k.lower() in skip:
                continue
            self.send_header(k, v)
        if resp_headers.get("Content-Type") is None:
            self.send_header("Content-Type", "text/event-stream")
        self.send_header("Content-Length", str(len(data)))
        self.send_header("Connection", "close")
        self.end_headers()
        try:
            self.wfile.write(data)
            self.wfile.flush()
        except (ConnectionError, BrokenPipeError, OSError):
            pass
        self._graceful_close()

    def _graceful_close(self):
        """写完响应后优雅关闭写端：shutdown(SHUT_WR) 让 FIN 排队在已写数据之后，
        对端必然先收齐数据再收到 EOF。避免 Windows 上直接 close 的竞态：
        close 时若对端尚未收完数据，内核可能发 RST 丢弃在途字节
        （表现为客户端 10054 + 缺最后几个字节/整个 body）。
        之后 socketserver 的 close 会正常完成。"""
        try:
            self.wfile.flush()
        except Exception:
            pass
        try:
            self.connection.shutdown(socket.SHUT_WR)
        except OSError:
            pass

    def _begin_sse_stream(self):
        """立即发送 SSE 响应头（chunked），返回是否发送成功。
        之后在重试期间保持零字节静默（不发心跳/假事件）。
        注意：头先于上游响应发出，因此上游响应头无法再转发给客户端；
        但由于 urllib 不发送 Accept-Encoding（不请求压缩），
        OpenRouter 的 SSE 流不会被 gzip，此限制安全。"""
        self.close_connection = True
        try:
            self.send_response(200)
            self.send_header("Content-Type", "text/event-stream")
            self.send_header("Transfer-Encoding", "chunked")
            self.send_header("Cache-Control", "no-cache")
            self.send_header("Connection", "close")
            self.end_headers()
            _dbg("_begin_sse_stream() before flush")
            # ⚠️ 关键：end_headers() 只把响应头写进 wfile 的内存缓冲区，
            # 不 flush。若不 flush，头字节会一直卡在代理进程里，直到重试成功后
            # 第一个 chunk 被写入才一起发出 → 客户端依旧"等不到响应"（TTFB=成功时刻）。
            self.wfile.flush()
            _dbg("_begin_sse_stream() flushed, sent=True")
            self._stream_headers_sent = True
            return True
        except (ConnectionError, BrokenPipeError, OSError) as e:
            _dbg(f"_begin_sse_stream() write error: {e!r}")
            return False

    def _client_alive(self):
        """用非阻塞 socket 探测客户端连接是否还活着（不发送任何数据）。"""
        _dbg("_client_alive() enter")
        try:
            import select
            r, _, _ = select.select([self.connection], [], [], 0)
            if r:
                # 可读：客户端发了数据（通常是 FIN/RST/关闭）
                try:
                    data = self.connection.recv(1, socket.MSG_PEEK)
                    _dbg(f"_client_alive() peek -> {data!r}")
                    return data != b""
                except (BlockingIOError, InterruptedError):
                    return True
                except (ConnectionError, OSError) as e:
                    _dbg(f"_client_alive() recv error: {e!r}")
                    return False
            return True
        except Exception as e:
            _dbg(f"_client_alive() select error: {e!r}")
            return True

    def _sleep_retry(self, seconds):
        """分段 sleep，客户端断开时提前返回 True（表示应停止）。"""
        _dbg(f"_sleep_retry({seconds:.2f}) enter")
        end = time.time() + max(seconds, 0)
        while time.time() < end:
            if not self._client_alive():
                _dbg("_sleep_retry -> client gone, return True")
                return True
            time.sleep(min(0.5, max(end - time.time(), 0)))
        _dbg("_sleep_retry -> done, return False")
        return False

    def _retry_then_json(self, url, body):
        """非流式请求：重试上游直到 200，然后一次性返回 JSON。"""
        attempt = 0
        while True:
            attempt += 1
            try:
                # 用全局锁串行化上游请求：同时只有 1 个请求在打 OpenRouter
                with RETRY_LOCK:
                    resp = self.upstream_open(url, body, stream=False)
            except HTTPError as e:
                err_body = e.read().decode("utf-8", "replace")
                kind = classify(e.code, err_body)
                if kind == "fatal":
                    print(f"[{ts()}] [proxy] ⛔ 不可重试错误 {e.code}，原样返回给 {self.client_label()}", flush=True)
                    self.send_json_error(e.code, err_body)
                    return
                self.log_retry(attempt, e.code, err_body)
                if PROXY["max_retries"] and attempt >= PROXY["max_retries"]:
                    self.send_json_error(e.code, err_body)
                    return
                time.sleep(retry_wait(e.code, e.headers))
                continue
            except Exception as e:
                self.log_retry(attempt, "network", str(e))
                if PROXY["max_retries"] and attempt >= PROXY["max_retries"]:
                    self.send_json_error(502, json.dumps({"error": {"message": str(e)}}))
                    return
                time.sleep(retry_wait(0, None))
                continue
            else:
                if attempt > 1:
                    print(f"[{ts()}] [proxy] ✅ 重试成功（第 {attempt} 次）", flush=True)
                self.stream_response(resp)
                return

    def _hold_and_stream(self, url, body):
        """流式请求（--early-headers 模式）：提前发响应头 + 标准心跳注释吊住连接，
        后台重试上游，成功后透传 SSE。注意：可能触发 Codex 'idle timeout waiting for SSE'
        （心跳注释不重置其 SSE idle 计时器），因此默认不启用，默认走 _retry_then_stream。"""
        # 1) 立即发送 SSE 响应头（不伪造任何事件）
        self.close_connection = True
        self.send_response(200)
        self.send_header("Content-Type", "text/event-stream")
        self.send_header("Transfer-Encoding", "chunked")
        self.send_header("Cache-Control", "no-cache")
        self.send_header("Connection", "close")
        self.end_headers()
        try:
            self.wfile.flush()  # 头立即发出，不等心跳/重试成功
        except (ConnectionError, BrokenPipeError, OSError):
            return

        # 2) 后台心跳线程：仅在"等待重试"期间发 SSE 注释，防止 Codex 空闲超时；
        #    一旦写失败（客户端断开），通知主循环停止重试，避免僵尸线程继续轰炸上游
        keepalive_stop = threading.Event()
        client_gone = threading.Event()

        def _keepalive():
            try:
                while not keepalive_stop.wait(PROXY["keepalive"]):
                    try:
                        self._send_chunk(b": keepalive\n\n")
                    except (ConnectionError, BrokenPipeError, OSError):
                        client_gone.set()
                        break
            except Exception:
                pass

        ka_thread = threading.Thread(target=_keepalive, daemon=True)
        ka_thread.start()

        def _stop_keepalive():
            """彻底停掉心跳线程并等它退出，防止它在转发/终结块之后继续写字节污染流。"""
            keepalive_stop.set()
            try:
                ka_thread.join(timeout=2.0)
            except Exception:
                pass

        # 3) 重试上游
        attempt = 0
        try:
            while True:
                if client_gone.is_set():
                    _stop_keepalive()
                    print(f"[{ts()}] [proxy] 客户端已断开，停止重试（避免僵尸线程）", flush=True)
                    return
                attempt += 1
                try:
                    with RETRY_LOCK:
                        resp = self.upstream_open_bounded(url, body)
                except HTTPError as e:
                    err_body = e.read().decode("utf-8", "replace")
                    kind = classify(e.code, err_body)
                    if kind == "fatal":
                        _stop_keepalive()
                        print(f"[{ts()}] [proxy] ⛔ 不可重试错误 {e.code}，以 error 事件结束", flush=True)
                        self._send_error_event(e.code, err_body)
                        return
                    self.log_retry(attempt, e.code, err_body)
                    if PROXY["max_retries"] and attempt >= PROXY["max_retries"]:
                        _stop_keepalive()
                        self._send_error_event(e.code, err_body)
                        return
                    if self._interruptible_sleep(retry_wait(e.code, e.headers), client_gone):
                        return
                    continue
                except Exception as e:
                    self.log_retry(attempt, "network", str(e))
                    if PROXY["max_retries"] and attempt >= PROXY["max_retries"]:
                        _stop_keepalive()
                        self._send_error_event(502, json.dumps({"error": {"message": str(e)}}))
                        return
                    if self._interruptible_sleep(retry_wait(0, None), client_gone):
                        return
                    continue
                else:
                    # 成功：先彻底停掉心跳线程，再转发真实流。
                    # 否则心跳注释可能插进上游 SSE 事件的 data 行中间，或写到终结块之后，
                    # 导致客户端 "error decoding response body"。
                    _stop_keepalive()
                    if attempt > 1:
                        print(f"[{ts()}] [proxy] ✅ 重试成功（第 {attempt} 次），开始透传流式响应", flush=True)
                    self._forward_upstream(resp)
                    return
        finally:
            keepalive_stop.set()

    def _interruptible_sleep(self, seconds, stop_event):
        """分段 sleep，客户端断开时可提前返回 True（表示被中断）。"""
        end = time.time() + max(seconds, 0)
        while time.time() < end:
            if stop_event.is_set():
                return True
            time.sleep(min(0.5, max(end - time.time(), 0)))
        return False

    def _send_chunk(self, data):
        """以 chunked 帧写一段数据（加写锁，避免心跳线程与主线程同时写）。"""
        if isinstance(data, str):
            data = data.encode("utf-8")
        with self._write_lock:
            self.wfile.write(f"{len(data):X}\r\n".encode("ascii") + data + b"\r\n")
            self.wfile.flush()

    def _forward_upstream(self, resp):
        """上游 2xx 流式响应：把上游 SSE 字节原样 chunked 透传给 Codex。
        返回透传的字节数。"""
        _dbg("_forward_upstream() enter")
        total = 0
        try:
            while True:
                chunk = resp.read(8192)
                _dbg(f"_forward_upstream() read {len(chunk) if chunk else 0}B")
                if not chunk:
                    break
                total += len(chunk)
                try:
                    self._send_chunk(chunk)
                except (ConnectionError, BrokenPipeError, OSError) as e:
                    _dbg(f"_forward_upstream() send error: {e!r}")
                    break
        finally:
            try:
                resp.close()
            except Exception:
                pass
        try:
            with self._write_lock:
                self.wfile.write(b"0\r\n\r\n")
                self.wfile.flush()
            _dbg("_forward_upstream() wrote terminator")
        except (ConnectionError, BrokenPipeError, OSError) as e:
            _dbg(f"_forward_upstream() terminator error: {e!r}")
            pass
        self._graceful_close()
        if total == 0:
            print(f"[{ts()}] [proxy] ⚠️ 上游返回了空流（0 字节）。{self.client_label()} 可能报"
                  f"'stream closed before response.completed'；若反复出现请改用 --buffer-stream", flush=True)
        return total

    def _send_error_event(self, status, body_text):
        """头部已是 SSE，无法再发 JSON 错误，改为发一个 error 事件后关闭。"""
        try:
            msg = ""
            try:
                msg = json.loads(body_text).get("error", {}).get("message", "") or body_text
            except Exception:
                msg = body_text
            evt = {"type": "error", "code": str(status), "message": str(msg)[:200]}
            data = f"event: error\ndata: {json.dumps(evt, ensure_ascii=False)}\n\n".encode("utf-8")
            self._send_chunk(data)
        except (ConnectionError, BrokenPipeError, OSError):
            pass
        try:
            with self._write_lock:
                self.wfile.write(b"0\r\n\r\n")
                self.wfile.flush()
        except (ConnectionError, BrokenPipeError, OSError):
            pass
        self._graceful_close()

    def effective_key(self):
        """优先透传 Codex 发来的 Authorization header（用户在 Codex 里设置的 key），
        否则用脚本配置的 key（--key / 环境变量 / openrouter_key.txt / auth.json）。"""
        auth = (self.headers.get("Authorization") or "").strip()
        if auth.lower().startswith("bearer "):
            k = auth[7:].strip()
            if k:
                return k
        return PROXY.get("key") or ""

    def upstream_open(self, url, body, stream, timeout=None):
        req = build_request(url, body, self.effective_key(), stream=stream)
        # 流式读取用更长的 socket 超时：高峰时上游推理停顿可能超过默认20s，
        # 否则流会被中途切断，客户端报 "error decoding response body"
        if timeout is None:
            timeout = PROXY["stream_timeout"] if stream else PROXY["timeout"]
        return urllib_request.urlopen(req, timeout=timeout)

    def upstream_open_bounded(self, url, body):
        """带独立短超时的上游请求（仅用于"挤进去"阶段，即拿到响应头之前）。
        作用：防止单次请求以 stream_timeout(600s) 霸占 RETRY_LOCK，
        导致其他对话的请求在锁上排队饿死（客户端等不到响应 → 断连 → 连锁 10054）。
        拿到响应头后把底层 socket 超时恢复为 stream_timeout，否则读流阶段也只剩
        upstream_timeout，高峰推理停顿 >45s 会被切断（v1.1.0 引入的回归，v1.1.1 修复）。"""
        resp = self.upstream_open(url, body, stream=True, timeout=PROXY["upstream_timeout"])
        try:
            # urllib 响应: resp.fp = BufferedReader(SocketIO)，SocketIO._sock 是底层 socket
            # （HTTPS 时是 SSLSocket，同样支持 settimeout）
            sock = getattr(getattr(resp.fp, "raw", None), "_sock", None)
            if sock is not None:
                sock.settimeout(PROXY["stream_timeout"])
        except Exception:
            pass
        return resp

    def log_retry(self, attempt, code, body):
        reason = short_reason(code, body) if isinstance(code, int) else f"网络错误 · {body}"
        print(f"[{ts()}] [proxy] 尝试 #{attempt}: {reason} → 等待后自动重试", flush=True)

    # ---------- 把上游 2xx 响应流式(chunked)透传给 Codex ----------
    def copy_upstream_headers(self, resp, extra_skip=None):
        """把上游响应头转发给 Codex（剥离 hop-by-hop 及会重复的头），保留 Content-Encoding 等关键头，
        避免因丢失编码头导致 Codex 'error decoding response body'。"""
        skip = set(SKIP_FORWARD)
        if extra_skip:
            skip.update(k.lower() for k in extra_skip)
        conn = resp.headers.get("Connection", "") or ""
        for tok in conn.split(","):
            tok = tok.strip().lower()
            if tok:
                skip.add(tok)
        for k, v in resp.headers.items():
            if k.lower() in skip:
                continue
            self.send_header(k, v)

    def log_upstream_headers(self, resp):
        """--debug-headers：打印上游响应状态与头，便于诊断。"""
        if not PROXY.get("debug_headers"):
            return
        try:
            hdrs = dict(resp.headers.items())
        except Exception:
            hdrs = {}
        print(f"[{ts()}] [proxy] 上游响应: HTTP {resp.status} headers={hdrs}", flush=True)

    def stream_response(self, resp):
        status = resp.status
        self.log_upstream_headers(resp)
        # 每个响应处理完就主动关连接：避免 Windows 上 keep-alive 复用导致
        # 服务器等"下一个请求"时读到客户端关闭产生的 ConnectionResetError
        self.close_connection = True
        self.send_response(status)
        self.copy_upstream_headers(resp, extra_skip=["content-length"])
        if resp.headers.get("Content-Type") is None:
            self.send_header("Content-Type", "text/event-stream")
        self.send_header("Transfer-Encoding", "chunked")
        self.send_header("Connection", "close")
        self.end_headers()
        try:
            while True:
                chunk = resp.read(8192)
                if not chunk:
                    break
                if isinstance(chunk, str):
                    chunk = chunk.encode("utf-8")
                try:
                    self.wfile.write(f"{len(chunk):X}\r\n".encode("ascii") + chunk + b"\r\n")
                    self.wfile.flush()
                except (ConnectionError, BrokenPipeError, OSError):
                    # 客户端中途断开（点了停止 / 关闭连接 / 超时），安静停止
                    break
        except socket.timeout:
            print(f"[{ts()}] [proxy] ⚠️ 上游流读取超时（推理停顿过长），流被截断，{self.client_label()} 可能报错", flush=True)
        except http.client.IncompleteRead as e:
            print(f"[{ts()}] [proxy] ⚠️ 上游流提前关闭（已读 {len(e.partial) if e.partial else 0} 字节，"
                  f"Content-Length 声明更多）→ 截断流已透传，{self.client_label()} 可能报 'stream closed before response.completed'。"
                  f"建议用 --buffer-stream 让代理自动整次重试", flush=True)
        finally:
            try:
                resp.close()
            except Exception:
                pass
        try:
            self.wfile.write(b"0\r\n\r\n")
            self.wfile.flush()
        except (ConnectionError, BrokenPipeError, OSError):
            pass
        self._graceful_close()

    # ---------- 通用透传（/api/v1/models 等，不做重试） ----------
    def forward_passthrough(self):
        body = self.read_body()
        url = self.upstream_url_for(self.path)
        headers = {
            "Authorization": "Bearer " + self.effective_key(),
            "Content-Type": "application/json",
            "Accept": "application/json",
            "User-Agent": USER_AGENT,
        }
        req = urllib_request.Request(url, data=body or None, headers=headers,
                                     method=self.command)
        try:
            resp = urllib_request.urlopen(req, timeout=PROXY["timeout"])
        except HTTPError as e:
            err = e.read().decode("utf-8", "replace")
            self.send_json_error(e.code, err)
            return
        except Exception as e:
            self.send_json_error(502, json.dumps({"error": {"message": str(e)}}))
            return
        data = resp.read()
        self.close_connection = True
        self.send_response(resp.status)
        self.copy_upstream_headers(resp, extra_skip=["content-length"])
        if resp.headers.get("Content-Type") is None:
            self.send_header("Content-Type", "application/json")
        self.send_header("Content-Length", str(len(data)))
        self.send_header("Connection", "close")
        self.end_headers()
        try:
            self.wfile.write(data)
            self.wfile.flush()
        except (ConnectionError, BrokenPipeError, OSError):
            pass
        self._graceful_close()

    # ---------- 返回 JSON 错误 ----------
    def send_json_error(self, status, body_text):
        data = body_text.encode("utf-8")
        self.close_connection = True
        self.send_response(status)
        self.send_header("Content-Type", "application/json")
        self.send_header("Content-Length", str(len(data)))
        self.send_header("Connection", "close")
        self.end_headers()
        try:
            self.wfile.write(data)
            self.wfile.flush()
        except (ConnectionError, BrokenPipeError, OSError):
            pass
        self._graceful_close()


def retry_wait(code, headers):
    """计算重试等待秒数（考虑 Retry-After + 抖动）"""
    if code == 429 and headers:
        ra = headers.get("Retry-After")
        if ra and ra.isdigit():
            return max(float(ra), 1.0)
    return jittered_wait(PROXY["interval"], PROXY["jitter"])


def find_free_port(preferred):
    """从候选端口列表里找到第一个能成功绑定的端口。
    背景：Windows 的 Hyper-V/WinNAT 会动态保留大段端口（netsh interface ipv4 show
    excludedportrange protocol=tcp 可见），保留段会随重启漂移——昨天还能用的端口今天
    可能 bind 报 10013（以一种访问权限不允许的方式做了套接字访问）。"""
    candidates = [preferred] + [p for p in (18500, 18501, 18502, 18510, 18520,
                                            18550, 18600, 18610, 18700) if p != preferred]
    last_err = None
    for p in candidates:
        try:
            srv = ProxyServer(("127.0.0.1", p), ProxyHandler)
            return srv, p
        except OSError as e:
            last_err = e
            print(f"[{ts()}] [proxy] ⚠️ 无法绑定 127.0.0.1:{p}（{e}），尝试下一个端口...", flush=True)
    print(f"错误：所有候选端口都不可用。最后错误：{last_err}", flush=True)
    print("提示：Windows 上可用 'netsh interface ipv4 show excludedportrange protocol=tcp' "
          "查看被系统保留的端口段（Hyper-V/WinNAT 动态保留，重启后会漂移）。", flush=True)
    return None, None


def run_proxy(args, key):
    PROXY.update({
        "base_url": args.base_url.rstrip("/"),
        "key": key,
        "model": args.model,
        "interval": args.interval,
        "jitter": args.jitter,
        "max_retries": args.max_retries,
        "timeout": args.timeout,
        "keepalive": args.keepalive,
        "early_headers": args.early_headers,
        "stream_timeout": args.stream_timeout,
        "buffer_stream": args.buffer_stream,
        "debug_headers": args.debug_headers,
        "no_thinking": args.no_thinking,
        "upstream_timeout": args.upstream_timeout,
        "verbose": args.verbose,
    })

    # 先绑定端口（Windows 上端口可能被 Hyper-V/WinNAT 动态保留段吞掉 → 10013），
    # 失败自动回退候选端口；成功后才打印横幅。
    try:
        server, actual_port = find_free_port(args.port)
    except OSError as e:
        print(f"错误：无法监听 127.0.0.1:{args.port}（{e}）。端口被占用？")
        sys.exit(1)
    if server is None:
        sys.exit(1)
    if actual_port != args.port:
        print("=" * 64, flush=True)
        print(f"⚠️ 原端口 {args.port} 不可用（可能被 Windows Hyper-V/WinNAT 动态保留段吞掉），")
        print(f"⚠️ 已自动改用端口 {actual_port}。", flush=True)
        print(f"⚠️ 请把 Piebald/Codex 里 provider 的 base_url 改为：")
        print(f'⚠️     http://127.0.0.1:{actual_port}/api/v1')
        print("⚠️ （或者以管理员运行: net stop winnat && net start winnat 释放保留段后重启代理）")
        print("=" * 64, flush=True)

    print("=" * 64)
    print(f"OpenRouter 自动重试代理（proxy）  v{VERSION}")
    print("=" * 64)
    print(f"本地监听 : http://127.0.0.1:{actual_port}/api/v1/responses")
    print(f"上游转发 : {args.base_url.rstrip('/')}/responses")
    print(f"模型     : {args.model}（proxy 模式下实际模型由 Codex 请求体决定）")
    print(f"重试间隔 : {args.interval}s ± {args.jitter}s"
          + ("" if args.max_retries else "（无限重试）"))
    mode = "提前发头+心跳（实验）" if args.early_headers else ("缓冲完整流（--buffer-stream）" if args.buffer_stream else "先发响应头+静默重试（默认，Piebald/Codex 通吃）")
    print(f"流模式   : {mode}")
    print("\n【Key 来源】优先透传 Codex 发来的 Authorization header（即你在 Codex 里设置的 key）；")
    print("            若客户端没带 header，则用脚本配置的 key（--key / 环境变量 / openrouter_key.txt / auth.json）。")
    print("\n要让 Codex 走这个代理，请把 ~/.codex/config.toml 中")
    print("  [model_providers.custom] 的 base_url 改成：")
    print(f'    base_url = "http://127.0.0.1:{actual_port}/api/v1"')
    print("（可运行: python3 openrouter_squeeze.py --apply-config 自动修改，含备份）")
    print("然后完全退出并重启 ChatGPT/Codex 应用。")
    print("Ctrl+C 随时退出", flush=True)

    try:
        server.serve_forever()
    except KeyboardInterrupt:
        print(f"\n[{ts()}] 代理已停止")
        return 130


# ----------------------------------------------------------------------------
# config.toml 辅助：切换 base_url（含备份 / 还原）
# ----------------------------------------------------------------------------
def apply_config(args):
    if not os.path.exists(CONFIG_TOML_PATH):
        print(f"找不到 {CONFIG_TOML_PATH}")
        return 1
    with open(CONFIG_TOML_PATH, "r", encoding="utf-8") as f:
        text = f.read()

    new_base = f"http://127.0.0.1:{args.port}/api/v1"
    changed = []

    # 无论当前 base_url 是什么（直连 OpenRouter、指向 AnyRouter 本地代理等），
    # 都改成指向本 OpenRouter 本地代理
    marker = "[model_providers.custom]"
    idx = text.find(marker)
    if idx == -1:
        print("未找到 [model_providers.custom] 块，请手动配置。")
        return 1
    m = re.search(r'(?m)(^[ \t]*base_url[ \t]*=[ \t]*")[^"]*(")', text[idx:])
    if not m:
        print("在 [model_providers.custom] 块中未找到 base_url 行，请手动配置。")
        return 1
    abs_start = idx + m.start(0)
    abs_end = idx + m.end(0)
    old_base = m.group(0)
    if new_base in m.group(0):
        print(f"base_url 已指向本代理（{new_base}）。")
    else:
        new_line = m.group(1) + new_base + m.group(2)
        text = text[:abs_start] + new_line + text[abs_end:]
        changed.append(f"base_url → {new_base}")

    # 强制 HTTP/SSE：给 custom provider 加 supports_websockets = false，
    # 让 Codex 不尝试 WebSocket（避免"正在重新连接 3/5"）
    if "supports_websockets" not in text:
        text = text.replace(marker + "\n", marker + "\nsupports_websockets = false\n", 1)
        changed.append("supports_websockets = false（强制 HTTP/SSE，消除 5 次 WebSocket 重连）")

    if not changed:
        print("config.toml 已是最新，无需修改。")
        return 0

    backup = CONFIG_TOML_PATH + f".bak-{time.strftime('%Y%m%d-%H%M%S')}"
    shutil.copyfile(CONFIG_TOML_PATH, backup)
    with open(CONFIG_TOML_PATH, "w", encoding="utf-8") as f:
        f.write(text)
    print(f"已备份原配置 → {backup}")
    for c in changed:
        print(f"已修改: {c}")
    print("提示：请完全退出并重启 ChatGPT/Codex 桌面应用，让新配置生效。")
    return 0


def restore_config(args):
    if not os.path.exists(CONFIG_TOML_PATH):
        print(f"找不到 {CONFIG_TOML_PATH}")
        return 1
    backups = sorted(glob_backups())
    if not backups:
        print("没有找到备份文件（*.bak-*）。")
        return 1
    latest = backups[-1]
    with open(latest, "r", encoding="utf-8") as f:
        text = f.read()
    with open(CONFIG_TOML_PATH, "w", encoding="utf-8") as f:
        f.write(text)
    print(f"已从备份还原 → {latest}")
    print("提示：请完全退出并重启 ChatGPT/Codex 桌面应用。")
    return 0


def glob_backups():
    import glob
    return glob.glob(CONFIG_TOML_PATH + ".bak-*")


# ----------------------------------------------------------------------------
# 入口
# ----------------------------------------------------------------------------
def main():
    p = argparse.ArgumentParser(
        description="OpenRouter 自动'挤'进去：probe 探测通知 / proxy 自动重试代理（独立于 AnyRouter 版）",
        formatter_class=argparse.RawDescriptionHelpFormatter,
        epilog=__doc__,
    )
    p.add_argument("--mode", choices=["probe", "proxy"], default="probe",
                   help="probe=探测通知(默认) / proxy=本地自动重试代理")
    p.add_argument("--base-url", default=DEFAULT_BASE_URL,
                   help=f"OpenRouter OpenAI 兼容根地址（默认 {DEFAULT_BASE_URL}）")
    p.add_argument("--model", default=DEFAULT_MODEL,
                   help=f"模型名（默认 {DEFAULT_MODEL}；proxy 模式下实际由 Codex 请求体决定）")
    p.add_argument("--key", default=None,
                   help="OpenRouter API Key（可选；不填则透传 Codex 发来的 header，或读 OPENROUTER_API_KEY / openrouter_key.txt / auth.json）")
    p.add_argument("--interval", type=float, default=DEFAULT_INTERVAL,
                   help=f"重试基础间隔秒（默认 {DEFAULT_INTERVAL}）")
    p.add_argument("--jitter", type=float, default=DEFAULT_JITTER,
                   help=f"抖动幅度秒，防封号/封IP（默认 {DEFAULT_JITTER}）")
    p.add_argument("--max-retries", type=int, default=0,
                   help="最大尝试次数，0=无限（默认 0）")
    p.add_argument("--timeout", type=float, default=20.0,
                   help="单次请求超时秒（默认 20）")
    p.add_argument("--stream-timeout", type=float, default=600.0,
                   help="流式读取上游响应的 socket 超时秒（默认600，高峰时推理停顿>20s会被切断）")
    p.add_argument("--upstream-timeout", type=float, default=45.0,
                   help="'挤进去'阶段（拿到上游响应头前）的单次请求超时秒（默认45）。"
                        "必须远小于 stream-timeout，防止单次请求霸占全局重试锁饿死其他对话")
    p.add_argument("--buffer-stream", action="store_true",
                   help="完整缓冲上游流再一次性发给Codex（最稳，防止上游中途截断；完成前Codex无输出）")
    p.add_argument("--no-thinking", action="store_true",
                   help="往请求体注入 reasoning.effort=none 关闭思考模式。"
                        "根治 DeepSeek 思考模式多轮 400（reasoning_text must be passed back）。"
                        "代价：模型不输出思维链（Piebald 里看不到思考过程），但无人值守稳定性大增")
    p.add_argument("--debug-headers", action="store_true",
                   help="打印上游响应头（诊断 error decoding response body 用）")
    p.add_argument("--port", type=int, default=DEFAULT_PORT,
                   help=f"proxy 模式监听端口（默认 {DEFAULT_PORT}）")
    p.add_argument("--log-file", default=None,
                   help="同时把日志写入该文件（终端仍会输出）")
    p.add_argument("--early-headers", action="store_true",
                   help="实验性：提前发响应头+心跳注释吊连接（可能触发 idle timeout waiting for SSE，默认关闭）")
    p.add_argument("--keepalive", type=float, default=10.0,
                   help="--early-headers 模式下心跳注释间隔秒（默认10）")
    p.add_argument("--verbose", action="store_true",
                   help="记录每一个经过代理的请求（默认成功请求静默）")
    p.add_argument("--no-notify", action="store_true",
                   help="关闭系统通知/提示音")
    p.add_argument("--monitor", action="store_true",
                   help="probe 成功后继续监控（否则成功后退出）")
    p.add_argument("--apply-config", action="store_true",
                   help="把 ~/.codex/config.toml 的 base_url 改为本代理 + 加 supports_websockets=false（先备份）")
    p.add_argument("--restore-config", action="store_true",
                   help="从最近备份还原 ~/.codex/config.toml")
    args = p.parse_args()

    # 无论是否在终端，都按行缓冲输出（便于重定向/后台运行看日志）
    # ⚠️ 必须强制 UTF-8：中文 Windows 上 stdout 一旦被重定向到文件/管道，
    # Python 会退回 GBK 编码，日志里的 ✅/⛔/⚠️ emoji 会触发 UnicodeEncodeError，
    # 直接炸掉请求处理线程（客户端表现为连接被强制重置 10054）。
    for _stream in (sys.stdout, sys.stderr):
        try:
            _stream.reconfigure(encoding="utf-8", errors="replace", line_buffering=True)
        except Exception:
            pass

    # 可选：双写日志到文件
    setup_logging(args.log_file)

    if args.apply_config:
        sys.exit(apply_config(args))
    if args.restore_config:
        sys.exit(restore_config(args))

    key = load_key(args, required=(args.mode != "proxy"))
    if args.mode == "probe":
        sys.exit(run_probe(args, key))
    sys.exit(run_proxy(args, key))


if __name__ == "__main__":
    main()
