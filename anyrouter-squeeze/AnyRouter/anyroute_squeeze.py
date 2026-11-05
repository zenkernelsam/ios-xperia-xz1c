#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
anyroute_squeeze.py
===================
AnyRouter 自动"挤"进去工具（probe 探测 / proxy 自动重试代理）

研究结论
--------
- Codex 桌面端 / Codex CLI 通过 OpenAI Responses API 与 AnyRouter 通信：
      POST {base_url}/responses      （例如 https://anyrouter.top/v1/responses）
      Header: Authorization: Bearer <key>
      Body:   {"model":"gpt-5.6-sol","input":..., ...}
- 高峰限流时 AnyRouter 返回 HTTP 500：
      {"error":{"code":"get_channel_failed","message":"当前模型 ... 负载已经达到上限..."}}
  你看到的英文 "We're currently experiencing high demand, which may cause temporary
  errors." 是同一个错误的另一种展示。
- Key 无效返回 HTTP 401 "无效的令牌"（此时应停止，不要白刷）。

两种模式
--------
1) probe（默认）
   每隔 interval 秒（带 jitter 随机抖动）向 /v1/responses 发一个最小请求，
   一旦成功(HTTP 200)就声音 + 系统通知（macOS 通知 / Windows 提示音）提醒"挤进去了"。
   用于高峰时等待窗口打开。

2) proxy
   在本机 127.0.0.1:<port> 起一个本地代理，把 Codex 的 /v1/responses 请求
   转发给 AnyRouter；遇到负载上限 / 429 / 5xx 时自动带抖动间隔重发同一个请求，
   直到成功，再把流式(SSE)响应透传给 Codex。彻底免除手动重试。

   注意：**任何可重试错误都不返回给 Codex**（只有 401/402/403/404 才原样返回）。
   一旦把 400/500 返回，Codex 自己的 retry 计数就 +1，凑满 5/5 就会终止对话；
   同一错误连续出现很多次时本代理只会放慢重试节奏，永不放弃。

用法示例
--------
python3 anyroute_squeeze.py                        # probe 模式（默认）
python3 anyroute_squeeze.py --monitor              # 成功后继续监控
python3 anyroute_squeeze.py --mode proxy           # 起自动重试代理(127.0.0.1:18180)
python3 anyroute_squeeze.py --mode proxy --port 18180
python3 anyroute_squeeze.py --apply-config         # 把 config.toml 指到本地代理(含备份)
python3 anyroute_squeeze.py --restore-config       # 从备份还原 config.toml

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
import ssl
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
DEFAULT_MODEL = "gpt-6.1-sol"
DEFAULT_BASE_URL = "https://anyrouter.top/v1"
DEFAULT_PORT = 18180
DEFAULT_INTERVAL = 5.0        # 基础间隔（秒）
DEFAULT_JITTER = 2.0          # 抖动幅度（秒），用于防封号/封IP
AUTH_JSON_PATH = os.path.expanduser("~/.codex/auth.json")
CONFIG_TOML_PATH = os.path.expanduser("~/.codex/config.toml")
SCRIPT_DIR = os.path.dirname(os.path.abspath(__file__))
# .env 兜底文件候选（按顺序查找）：脚本目录 → 当前目录 → ~/.codex/.env
ENV_FILE_CANDIDATES = [
    os.path.join(SCRIPT_DIR, ".env"),
    os.path.join(os.getcwd(), ".env"),
    os.path.expanduser("~/.codex/.env"),
]
USER_AGENT = "anyroute-squeeze/1.0"
VERSION = "1.5.4"
# 重试间隔硬上限（秒）。**抢位置优先**：负载上限往往是秒级窗口，等太久（15s/60s）
# 就抢不到位置了，所以即使同一个错误连续出现，也只保持 ≤5s 一次的节奏。
# 注：429 带 Retry-After 时仍尊重服务端（避免被封），不受此上限约束。
SAME_ERROR_SLOWDOWN_AFTER = 8
RETRY_MAX_WAIT = 5.0

# 判定"容量/高负载"的错误特征（大小写不敏感）
CAPACITY_PATTERNS = [
    re.compile(r"get_channel_failed", re.I),
    re.compile(r"channel_error", re.I),
    re.compile(r"no available", re.I),
    re.compile(r"无可用", re.I),
    re.compile(r"high demand", re.I),
    re.compile(r"负载", re.I),
    re.compile(r"上限", re.I),
    re.compile(r"capacity", re.I),
    re.compile(r"overload", re.I),
    re.compile(r"temporarily", re.I),
    re.compile(r"busy", re.I),
    re.compile(r"too many", re.I),
]


def is_invalid_codex_request(status, body):
    """Anyrouter 返回 400 invalid codex request / invalid_responses_request 的判定。"""
    if status != 400:
        return False
    text = (body or "").lower()
    return ("invalid codex request" in text
            or "invalid_responses_request" in text
            or "invalid_responses" in text)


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


# 可从请求体里清洗掉的、跨服务商不兼容的状态字段
FOREIGN_STATE_ITEM_KEYS = ("encrypted_content", "encrypted_reasoning", "signature")


def sanitize_request_body(body):
    """清洗请求体里“跨中转商不兼容”的状态，便于在不同上游之间续接旧对话。

    处理内容：
      1) 删除顶层 previous_response_id（该响应链 ID 只对原服务商有效）；
      2) 从 input 列表里删除 type=reasoning 的项（其 encrypted_content 由原服务商
         签名，换上游后无法校验，会触发 400）；
      3) 删除任意 item 上的 encrypted_content / signature 等字段。

    返回 (new_body, removed_count)；无法解析时原样返回、计数为 0。
    """
    try:
        obj = json.loads(body)
    except Exception:
        return body, 0
    if not isinstance(obj, dict):
        return body, 0
    removed = 0
    if "previous_response_id" in obj:
        obj.pop("previous_response_id", None)
        removed += 1
    items = obj.get("input")
    if isinstance(items, list):
        cleaned = []
        for it in items:
            if isinstance(it, dict):
                if it.get("type") == "reasoning":
                    removed += 1
                    continue
                for k in FOREIGN_STATE_ITEM_KEYS:
                    if k in it:
                        it.pop(k, None)
                        removed += 1
            cleaned.append(it)
        obj["input"] = cleaned
    if removed == 0:
        return body, 0
    try:
        return json.dumps(obj, ensure_ascii=False).encode("utf-8"), removed
    except Exception:
        return body, 0

# ----------------------------------------------------------------------------
# 工具函数
# ----------------------------------------------------------------------------
def ts():
    """当前时间戳字符串，用于日志"""
    return time.strftime("%H:%M:%S")


def build_ssl_context():
    """构造开启证书校验的 HTTPS 上下文。

    解决 python.org 版 Python 未安装根证书时的
    `[SSL: CERTIFICATE_VERIFY_FAILED] unable to get local issuer certificate`：
    优先用 certifi（若已安装），否则依次尝试常见系统 CA bundle，最后回退默认。
    始终开启校验，不做任何降级（不关闭 verify）。
    """
    try:
        import certifi
        return ssl.create_default_context(cafile=certifi.where())
    except Exception:
        pass
    candidates = (
        "/etc/ssl/cert.pem",                             # macOS 系统根证书
        "/usr/local/etc/openssl@3/cert.pem",             # Homebrew (Intel)
        "/usr/local/etc/openssl/cert.pem",
        "/opt/homebrew/etc/openssl@3/cert.pem",          # Homebrew (Apple Silicon)
    )
    for cafile in candidates:
        if os.path.isfile(cafile):
            try:
                return ssl.create_default_context(cafile=cafile)
            except Exception:
                continue
    return ssl.create_default_context()


# 全局复用的 HTTPS 校验上下文
SSL_CONTEXT = build_ssl_context()


def esc(s):
    """转义 osascript 字符串里的引号和反斜杠"""
    return str(s).replace("\\", "\\\\").replace('"', '\\"')


def parse_env_file(path):
    """极简 .env 解析：支持 KEY=VALUE、# 注释、export 前缀、可选引号。返回 dict。"""
    values = {}
    try:
        with open(path, "r", encoding="utf-8") as f:
            for raw in f:
                line = raw.strip()
                if not line or line.startswith("#") or "=" not in line:
                    continue
                if line.startswith("export "):
                    line = line[len("export "):].strip()
                key, _, val = line.partition("=")
                key = key.strip()
                val = val.strip().strip('"').strip("'")
                if key:
                    values[key] = val
    except Exception:
        return {}
    return values


def load_key_from_env_files():
    """从 .env 兜底文件读取 API Key（脚本目录 → 当前目录 → ~/.codex/.env）。"""
    seen = set()
    for path in ENV_FILE_CANDIDATES:
        real = os.path.abspath(path)
        if real in seen or not os.path.isfile(real):
            continue
        seen.add(real)
        vals = parse_env_file(real)
        k = vals.get("ANYROUTER_API_KEY") or vals.get("OPENAI_API_KEY")
        if k:
            print(f"[{ts()}] 已从 .env 读取 API Key: {real}", flush=True)
            return k
    return None


def load_key(args):
    """读取 API Key，优先级：
       --key > 环境变量(ANYROUTER_API_KEY/OPENAI_API_KEY) > ~/.codex/auth.json
       > .env 兜底文件（脚本目录 / 当前目录 / ~/.codex/.env）

    注：新版 Codex 桌面端已不再写 ~/.codex/auth.json（token 挪到 config.toml 的
    experimental_bearer_token），因此 auth.json 缺失属正常，改由 .env 兜底。
    """
    if args.key:
        return args.key
    env = os.environ.get("ANYROUTER_API_KEY") or os.environ.get("OPENAI_API_KEY")
    if env:
        return env
    try:
        with open(AUTH_JSON_PATH, "r", encoding="utf-8") as f:
            data = json.load(f)
        k = data.get("OPENAI_API_KEY")
        if k:
            return k
    except Exception:
        pass
    k = load_key_from_env_files()
    if k:
        return k
    print("错误：未找到 API Key。请用 --key 指定，或设置环境变量 ANYROUTER_API_KEY，"
          f"或在 {os.path.join(SCRIPT_DIR, '.env')} 写入 ANYROUTER_API_KEY=sk-xxx，"
          "或确认 ~/.codex/auth.json 存在 OPENAI_API_KEY。")
    sys.exit(1)


def classify(status, body):
    """
    把上游响应归类为：
      success  - 请求真正成功（挤进去了）
      capacity - 高负载/限流，值得重试
      retry    - 其它可重试错误（网络层/5xx/429/400 渠道异常等）
      fatal    - 不可重试（Key 无效、余额不足、路径错误），应停止
    """
    if 200 <= status < 300:
        return "success"
    text = (body or "").lower()
    if status in (401, 403):
        return "fatal"
    if status == 402:
        return "fatal"   # 余额不足，确定性错误
    if status == 404:
        return "fatal"   # 路径错误（base_url 配置错等），确定性错误
    if status == 429:
        return "capacity" if any(p.search(text) for p in CAPACITY_PATTERNS) else "retry"
    if status == 408:  # 请求超时，可以重试
        return "retry"
    if 500 <= status < 600:
        return "capacity" if any(p.search(text) for p in CAPACITY_PATTERNS) else "retry"
    # 400 及其它 4xx：AnyRouter 在渠道满载/渠道异常时也会返回 400（实测与 500
    # 交错出现），同样是暂时性错误 —— 与 500 同待遇：兜住自动重试，不返回给 Codex
    # 免得 Codex 自己 retry +1、凑满 5/5 后终止对话。重试节奏由
    # ProxyHandler.retry_delay 的渐进退避控制，永不返回错误。
    return "capacity" if any(p.search(text) for p in CAPACITY_PATTERNS) else "retry"


def short_reason(status, body):
    """从错误体里提取一句话原因"""
    if body:
        try:
            obj = json.loads(body)
            msg = obj.get("error", {}).get("message") or obj.get("message") or obj.get("detail")
            if msg:
                msg = str(msg).split("\n")[0]
                return f"HTTP {status} · {msg[:80]}"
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
        # 终端响铃兜底
        sys.stdout.write("\a")
        sys.stdout.flush()


def jittered_wait(interval, jitter, extra_base=0.0):
    """随机抖动后的等待秒数（最小 1 秒）"""
    return max(interval + extra_base + random.uniform(-jitter, jitter), 1.0)


def fmt_duration(seconds):
    """把秒数格式化成 12s / 3m05s / 1h20m 便于日志阅读"""
    seconds = int(max(seconds, 0))
    if seconds < 60:
        return f"{seconds}s"
    if seconds < 3600:
        return f"{seconds // 60}m{seconds % 60:02d}s"
    return f"{seconds // 3600}h{(seconds % 3600) // 60:02d}m"


def detect_lan_ip():
    """探测本机在局域网中的 IP（不实际发包，仅用路由表选源地址）。
    用于 --bind 非回环时提示其它机器该连哪个地址。失败返回 None。"""
    s = None
    try:
        s = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
        s.connect(("8.8.8.8", 80))
        return s.getsockname()[0]
    except Exception:
        return None
    finally:
        if s:
            try:
                s.close()
            except Exception:
                pass


class Tee:
    """同时写到终端和日志文件（双写），用于 --log-file"""

    def __init__(self, stream, path):
        self.stream = stream
        self.file = open(path, "a", encoding="utf-8", buffering=1)
        self.closed = False

    def write(self, data):
        # 防止 emoji 在 GBK 等窄编码终端/文件里抛 UnicodeEncodeError
        # （异常会冲破代理循环 → 变成 500 返回给 Codex → retry +1）
        try:
            self.stream.write(data)
        except UnicodeEncodeError:
            self.stream.write(data.encode("ascii", "replace").decode("ascii"))
        if self.closed:
            return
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
        with urllib_request.urlopen(req, timeout=timeout, context=SSL_CONTEXT) as resp:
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
    print(f"AnyRouter 探测模式（probe）  v{VERSION}")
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
                notify("AnyRouter 挤进去了", msg, enabled=not args.no_notify)
                if args.monitor:
                    print(f"[{ts()}] （--monitor 模式：继续监控中...）")
                    time.sleep(jittered_wait(args.interval, args.jitter))
                    continue
                return 0

            if kind == "fatal":
                if is_invalid_codex_request(status, resp_body):
                    print(f"[{ts()}] ⚠️ Anyrouter 返回 invalid codex request。")
                    print("   这通常是探测体不是完整的 codex 请求导致的，并不代表模型名错误。")
                    print("   你的 Codex 真实请求可能仍可用；建议直接用 --mode proxy（让 Codex 自己发请求）。")
                else:
                    print(f"[{ts()}] ⛔ 不可重试错误（可能是 Key 失效或路径错误）：")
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
    "strip_foreign_state": False, # True=清洗跨中转商不兼容的请求体状态（用于续接旧对话）
}

# 逐跳(hop-by-hop)响应头，转发时必须剥离（RFC 2616 §13.5.1）
HOP_BY_HOP = {
    "connection", "keep-alive", "proxy-authenticate", "proxy-authorization",
    "te", "trailer", "transfer-encoding", "upgrade",
}
# 转发上游头时需要跳过的其它头（避免与 BaseHTTPRequestHandler 自动生成的头重复）
SKIP_FORWARD = HOP_BY_HOP | {"server", "date", "content-length"}

# 全局重试锁：保证同时只有 1 个请求在打上游，避免多路并发轰炸 Anyrouter 触发风控。
# 锁只包住"发上游请求"这一小段（不放 sleep），多请求会轮流抢锁，而不是并行轰炸。
RETRY_LOCK = threading.Lock()


class ProxyServer(ThreadingHTTPServer):
    daemon_threads = True
    allow_reuse_address = True


class ProxyHandler(BaseHTTPRequestHandler):
    protocol_version = "HTTP/1.1"
    server_version = "anyroute-squeeze/1.0"

    def __init__(self, *args, **kwargs):
        # 写锁：心跳线程与主线程可能同时写 wfile，需要串行化
        self._write_lock = threading.Lock()
        # 连续相同错误计数（只用于放慢重试节奏，绝不用来放弃重试）
        self._consec_err_key = None
        self._consec_err_count = 0
        # 本次请求开始重试的时间戳，仅用于日志里显示已兜底多久
        self._retry_started = None
        super().__init__(*args, **kwargs)

    def _note_same_error(self, code, err_body):
        """累加"连续相同错误"的次数并返回该次数（错误一变就重新计 1）。"""
        key = f"{code}:{err_body}"
        if key == self._consec_err_key:
            self._consec_err_count += 1
        else:
            self._consec_err_key = key
            self._consec_err_count = 1
        return self._consec_err_count

    def retry_delay(self, code, headers, err_body=""):
        """本次重试前要等多久（抢位置优先，一律 ≤ RETRY_MAX_WAIT 秒）。

        **任何可重试错误都不会返回给 Codex** —— 一旦返回（哪怕只是 400/500），
        Codex 自己的 retry 计数就会 +1，凑满 5/5 就终止对话。所以这里只控制节奏、
        永不放弃：同一错误连续出现多少都保持 5 秒内的快节奏去抢位置。
        """
        streak = self._note_same_error(code, err_body)
        ra = headers.get("Retry-After") if (code == 429 and headers) else None
        if ra and str(ra).isdigit():
            # 服务端明确要求等待（且不想被封）时，尊重它
            delay = max(float(ra), 1.0)
        else:
            delay = retry_wait(code, None)
        if streak > SAME_ERROR_SLOWDOWN_AFTER:
            print(f"[{ts()}] [proxy] 同一错误已连续 {streak} 次 → 本次等 {delay:.1f}s 再试"
                  f"（保持快节奏继续重试，不返回给 Codex）", flush=True)
        return delay

    def log_message(self, fmt, *args):
        # 默认静默成功请求；--verbose 时记录每一个经过代理的请求
        if PROXY.get("verbose"):
            print(f"[{ts()}] [proxy] {fmt % args}", flush=True)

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
        例：base_url=https://anyrouter.top/v1，客户端路径 /v1/models → https://anyrouter.top/v1/models
        """
        base = PROXY["base_url"].rstrip("/")
        base_path = urlparse(base).path.rstrip("/")  # 例如 "/v1"
        path_query = client_path
        path = path_query.split("?", 1)[0]
        query = path_query.split("?", 1)[1] if "?" in path_query else ""
        if base_path and path.startswith(base_path):
            rest = path[len(base_path):]
        else:
            rest = path
        url = base + rest
        if query:
            url += "?" + query
        return url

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
            try:
                self.send_json_error(500, json.dumps({"error": {"message": f"proxy internal error: {e}"}}))
            except Exception:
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
                self.close_connection = True

    # ---------- /v1/responses：自动重试转发 ----------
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
        if PROXY.get("strip_foreign_state"):
            body, _removed = sanitize_request_body(body)
            if _removed:
                print(f"[{ts()}] [proxy] 已清洗 {_removed} 处跨商状态（reasoning/encrypted_content/previous_response_id）", flush=True)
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
        """纯透传流式：重试上游直到 200，再一次性发头+转发真实 SSE。
        不注入任何假事件/心跳（避免 Codex 'error decoding response body'）。"""
        attempt = 0
        while True:
            if not self._client_alive():
                print(f"[{ts()}] [proxy] 客户端已断开，停止重试（避免僵尸线程）", flush=True)
                return
            attempt += 1
            try:
                # 用全局锁串行化上游请求：同时只有 1 个请求在打 Anyrouter
                with RETRY_LOCK:
                    resp = self.upstream_open(url, body, stream=True)
            except HTTPError as e:
                err_body = e.read().decode("utf-8", "replace")
                kind = classify(e.code, err_body)
                if kind == "fatal":
                    print(f"[{ts()}] [proxy] ⛔ 不可重试错误 {e.code}，原样返回给 Codex：{short_reason(e.code, err_body)}", flush=True)
                    self.send_json_error(e.code, err_body)
                    return
                self.log_retry(attempt, e.code, err_body)
                if PROXY["max_retries"] and attempt >= PROXY["max_retries"]:
                    self.send_json_error(e.code, err_body)
                    return
                if self._sleep_retry(self.retry_delay(e.code, e.headers, err_body)):
                    print(f"[{ts()}] [proxy] 客户端已断开，停止重试（避免僵尸线程）", flush=True)
                    return
                continue
            except Exception as e:
                self.log_retry(attempt, "network", str(e))
                if PROXY["max_retries"] and attempt >= PROXY["max_retries"]:
                    self.send_json_error(502, json.dumps({"error": {"message": str(e)}}))
                    return
                if self._sleep_retry(self.retry_delay(0, None, str(e))):
                    print(f"[{ts()}] [proxy] 客户端已断开，停止重试（避免僵尸线程）", flush=True)
                    return
                continue
            else:
                if attempt > 1:
                    print(f"[{ts()}] [proxy] ✅ 重试成功（第 {attempt} 次），开始透传流式响应", flush=True)
                self.stream_response(resp)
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
                    resp = self.upstream_open(url, body, stream=True)
            except HTTPError as e:
                err_body = e.read().decode("utf-8", "replace")
                kind = classify(e.code, err_body)
                if kind == "fatal":
                    print(f"[{ts()}] [proxy] ⛔ 不可重试错误 {e.code}，原样返回给 Codex：{short_reason(e.code, err_body)}", flush=True)
                    self.send_json_error(e.code, err_body)
                    return
                self.log_retry(attempt, e.code, err_body)
                if PROXY["max_retries"] and attempt >= PROXY["max_retries"]:
                    self.send_json_error(e.code, err_body)
                    return
                if self._sleep_retry(self.retry_delay(e.code, e.headers, err_body)):
                    print(f"[{ts()}] [proxy] 客户端已断开，停止重试（避免僵尸线程）", flush=True)
                    return
                continue
            except Exception as e:
                self.log_retry(attempt, "network", str(e))
                if PROXY["max_retries"] and attempt >= PROXY["max_retries"]:
                    self.send_json_error(502, json.dumps({"error": {"message": str(e)}}))
                    return
                if self._sleep_retry(self.retry_delay(0, None, str(e))):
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
                if self._sleep_retry(self.retry_delay(0, None, "read-timeout")):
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
                if self._sleep_retry(self.retry_delay(0, None, str(e))):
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
                if self._sleep_retry(self.retry_delay(0, None, "truncated-stream")):
                    return
                continue

            # 完整流：一次性发出（Content-Length，无 chunked）
            if attempt > 1:
                print(f"[{ts()}] [proxy] ✅ 重试成功（第 {attempt} 次），已收到完整流，发送给 Codex", flush=True)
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
        except (ConnectionError, BrokenPipeError, OSError):
            pass

    def _client_alive(self):
        """用非阻塞 socket 探测客户端连接是否还活着（不发送任何数据）。"""
        try:
            import select
            r, _, _ = select.select([self.connection], [], [], 0)
            if r:
                # 可读：客户端发了数据（通常是 FIN/RST/关闭）
                try:
                    data = self.connection.recv(1, socket.MSG_PEEK)
                    return data != b""
                except (BlockingIOError, InterruptedError):
                    return True
                except (ConnectionError, OSError):
                    return False
            return True
        except Exception:
            return True

    def _sleep_retry(self, seconds):
        """分段 sleep，客户端断开时提前返回 True（表示应停止）。"""
        end = time.time() + max(seconds, 0)
        while time.time() < end:
            if not self._client_alive():
                return True
            time.sleep(min(0.5, max(end - time.time(), 0)))
        return False

    def _retry_then_json(self, url, body):
        """非流式请求：重试上游直到 200，然后一次性返回 JSON。"""
        attempt = 0
        while True:
            attempt += 1
            try:
                # 用全局锁串行化上游请求：同时只有 1 个请求在打 Anyrouter
                with RETRY_LOCK:
                    resp = self.upstream_open(url, body, stream=False)
            except HTTPError as e:
                err_body = e.read().decode("utf-8", "replace")
                kind = classify(e.code, err_body)
                if kind == "fatal":
                    print(f"[{ts()}] [proxy] ⛔ 不可重试错误 {e.code}，原样返回给 Codex：{short_reason(e.code, err_body)}", flush=True)
                    self.send_json_error(e.code, err_body)
                    return
                self.log_retry(attempt, e.code, err_body)
                if PROXY["max_retries"] and attempt >= PROXY["max_retries"]:
                    self.send_json_error(e.code, err_body)
                    return
                time.sleep(self.retry_delay(e.code, e.headers, err_body))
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
                        resp = self.upstream_open(url, body, stream=True)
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
                    if self._interruptible_sleep(self.retry_delay(e.code, e.headers, err_body), client_gone):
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
        """上游 2xx 流式响应：把上游 SSE 字节原样 chunked 透传给 Codex。"""
        try:
            while True:
                chunk = resp.read(8192)
                if not chunk:
                    break
                try:
                    self._send_chunk(chunk)
                except (ConnectionError, BrokenPipeError, OSError):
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
        except (ConnectionError, BrokenPipeError, OSError):
            pass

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

    def upstream_open(self, url, body, stream):
        req = build_request(url, body, PROXY["key"], stream=stream)
        # 流式读取用更长的 socket 超时：高峰时上游推理停顿可能超过默认20s，
        # 否则流会被中途切断，Codex 报 "error decoding response body"
        timeout = PROXY["stream_timeout"] if stream else PROXY["timeout"]
        return urllib_request.urlopen(req, timeout=timeout, context=SSL_CONTEXT)

    def log_retry(self, attempt, code, body):
        reason = short_reason(code, body) if isinstance(code, int) else f"网络错误 · {body}"
        if self._retry_started is None:
            self._retry_started = time.time()
        held = time.time() - self._retry_started
        print(f"[{ts()}] [proxy] 尝试 #{attempt}: {reason} → 等待后自动重试（已兜底 {fmt_duration(held)}）", flush=True)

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
            print(f"[{ts()}] [proxy] ⚠️ 上游流读取超时（推理停顿过长），流被截断，Codex 可能报错", flush=True)
        except http.client.IncompleteRead as e:
            print(f"[{ts()}] [proxy] ⚠️ 上游流提前关闭（已读 {len(e.partial) if e.partial else 0} 字节，"
                  f"Content-Length 声明更多）→ 截断流已透传，Codex 可能报 'stream closed before response.completed'。"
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

    # ---------- 通用透传（/v1/models 等，不做重试） ----------
    def forward_passthrough(self):
        body = self.read_body()
        url = self.upstream_url_for(self.path)
        headers = {
            "Authorization": "Bearer " + PROXY["key"],
            "Content-Type": "application/json",
            "Accept": "application/json",
            "User-Agent": USER_AGENT,
        }
        req = urllib_request.Request(url, data=body or None, headers=headers,
                                     method=self.command)
        try:
            resp = urllib_request.urlopen(req, timeout=PROXY["timeout"], context=SSL_CONTEXT)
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
        except (ConnectionError, BrokenPipeError, OSError):
            pass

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
        except (ConnectionError, BrokenPipeError, OSError):
            pass


def retry_wait(code, headers):
    """计算重试等待秒数（考虑 Retry-After + 抖动，且不超过 RETRY_MAX_WAIT）。

    单独保留成函数，方便网络错误等场景直接调用（这些场景没有 429 的 Retry-After）。
    """
    if code == 429 and headers:
        ra = headers.get("Retry-After")
        if ra and str(ra).isdigit():
            return max(float(ra), 1.0)
    return min(jittered_wait(PROXY["interval"], PROXY["jitter"]), RETRY_MAX_WAIT)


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
        "verbose": args.verbose,
        "strip_foreign_state": args.strip_foreign_state,
    })

    bind = args.bind
    exposed = bind not in ("127.0.0.1", "localhost", "::1")
    lan_ip = detect_lan_ip() if exposed else None

    print("=" * 64)
    print(f"AnyRouter 自动重试代理（proxy）  v{VERSION}")
    print("=" * 64)
    print(f"本地监听 : http://{bind}:{args.port}/v1/responses")
    print(f"上游转发 : {args.base_url.rstrip('/')}/responses")
    print(f"模型     : {args.model}")
    print(f"重试间隔 : {args.interval}s ± {args.jitter}s（单次等待上限 {RETRY_MAX_WAIT:.0f}s）"
          + ("" if args.max_retries else "，无限重试"))
    mode = "提前发头+心跳（实验）" if args.early_headers else ("缓冲完整流（--buffer-stream）" if args.buffer_stream else "先重试、成功后才发头（默认，第一版风格）")
    print(f"流模式   : {mode}")
    if args.strip_foreign_state:
        print("跨商清洗 : 已开启（删除 reasoning / encrypted_content / previous_response_id）")
    print("\n要让 Codex 走这个代理，请把 ~/.codex/config.toml 中")
    print("  [model_providers.custom] 的 base_url 改成：")
    print(f'    base_url = "http://127.0.0.1:{args.port}/v1"')
    print("（可运行: python3 anyroute_squeeze.py --apply-config 自动修改，含备份）")
    if exposed:
        print("\n⚠️  已绑定到非回环地址，局域网内其它机器也能连（本代理无鉴权，会共用你的 Key）。")
        if lan_ip:
            print(f"   其它机器请把 base_url 指向: http://{lan_ip}:{args.port}/v1")
        else:
            print(f"   其它机器请把 base_url 指向: http://<本机局域网IP>:{args.port}/v1")
    print("然后完全退出并重启 ChatGPT/Codex 应用。")
    print("Ctrl+C 随时退出", flush=True)

    try:
        server = ProxyServer((bind, args.port), ProxyHandler)
    except OSError as e:
        print(f"错误：无法监听 {bind}:{args.port}（{e}）。端口被占用？")
        sys.exit(1)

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

    new_base = f"http://127.0.0.1:{args.port}/v1"
    changed = []
    if new_base in text:
        print("base_url 已指向本地代理。")
    elif DEFAULT_BASE_URL in text:
        text = text.replace(DEFAULT_BASE_URL, new_base)
        changed.append(f"base_url → {new_base}")
    else:
        print(f"未在 config.toml 中找到 {DEFAULT_BASE_URL}，请手动修改 model_providers.custom 的 base_url。")
        return 1

    # 强制 HTTP/SSE：给 custom provider 加 supports_websockets = false，
    # 让 Codex 不尝试 WebSocket（避免"正在重新连接 3/5"），直接走 SSE 交给本代理吊连接
    marker = "[model_providers.custom]"
    if marker in text and "supports_websockets" not in text:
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
        description="AnyRouter 自动'挤'进去：probe 探测通知 / proxy 自动重试代理",
        formatter_class=argparse.RawDescriptionHelpFormatter,
        epilog=__doc__,
    )
    p.add_argument("--mode", choices=["probe", "proxy"], default="probe",
                   help="probe=探测通知(默认) / proxy=本地自动重试代理")
    p.add_argument("--base-url", default=DEFAULT_BASE_URL,
                   help=f"AnyRouter OpenAI 兼容根地址（默认 {DEFAULT_BASE_URL}）")
    p.add_argument("--model", default=DEFAULT_MODEL,
                   help=f"模型名（默认 {DEFAULT_MODEL}）")
    p.add_argument("--key", default=None,
                   help="API Key（默认读环境变量 / ~/.codex/auth.json / .env 兜底文件）")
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
    p.add_argument("--buffer-stream", action="store_true",
                   help="完整缓冲上游流再一次性发给Codex（最稳，防止上游中途截断；完成前Codex无输出）")
    p.add_argument("--debug-headers", action="store_true",
                   help="打印上游响应头（诊断 error decoding response body 用）")
    p.add_argument("--port", type=int, default=DEFAULT_PORT,
                   help=f"proxy 模式监听端口（默认 {DEFAULT_PORT}）")
    p.add_argument("--bind", default="127.0.0.1",
                   help="proxy 监听地址（默认 127.0.0.1 仅本机；设 0.0.0.0 让局域网其它机器连）")
    p.add_argument("--strip-foreign-state", action="store_true",
                   help="清洗跨中转商不兼容的请求体状态（删除 reasoning/encrypted_content/previous_response_id），用于不同中转商之间续接旧对话")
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
                   help="把 base_url 改为本地代理 + 加 supports_websockets=false（强制HTTP/SSE，先备份）")
    p.add_argument("--restore-config", action="store_true",
                   help="从最近备份还原 ~/.codex/config.toml")
    args = p.parse_args()

    # 无论是否在终端，都按行缓冲输出（便于重定向/后台运行看日志）。
    # errors="replace" 非常重要：Windows 控制台/重定向到 GBK 文件时，
    # 日志里的 ✅/⛔ emoji 会抛 UnicodeEncodeError，被 do_POST 兜底成 500 返回给
    # Codex（= 又给 Codex 的 retry 计数 +1），因此这里必须容忍不可编码字符。
    try:
        sys.stdout.reconfigure(line_buffering=True, errors="replace")
    except Exception:
        pass
    try:
        sys.stderr.reconfigure(line_buffering=True, errors="replace")
    except Exception:
        pass

    # 可选：双写日志到文件
    setup_logging(args.log_file)

    if args.apply_config:
        sys.exit(apply_config(args))
    if args.restore_config:
        sys.exit(restore_config(args))

    key = load_key(args)
    if args.mode == "probe":
        sys.exit(run_probe(args, key))
    sys.exit(run_proxy(args, key))


if __name__ == "__main__":
    main()
