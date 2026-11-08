#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
anyroute_squeeze.py
===================
AnyRouter / AgentRouter 自动"挤"进去工具（probe 探测 / proxy 自动重试代理）

多中转商与 Key 池
-----------------
--provider <any|agent>（默认 any）：
    any   → AnyRouter   https://anyrouter.top/v1
    agent → AgentRouter https://agentrouter.org/v1
--redeem-key <any|agent>（可重复指定；默认不启用）：
    只为指定的中转商**优先使用** .env 里对应 *_REDEEM_KEYS 的一次性（网上买的）Key，
    用完自动回落常驻 Key。例：--redeem-key any = 只让 AnyRouter 先用一次性 Key，
    AgentRouter 不受影响；--redeem-key any --redeem-key agent = 两家都启用。
    兼容写法：--redeem-key true = 所有 provider；--redeem-key false / 不写 = 不启用。

.env 例子（脚本目录 / 当前目录 / ~/.codex/.env，先找到的优先）：
    ANYROUTER_KEYS=sk-常驻Key1,sk-常驻Key2                 # 常驻（字符串）
    ANYROUTER_REDEEM_KEYS=["sk-买的一次性Key1","sk-一次性Key2"]  # 一次性（数组，可放很多个）
    AGENTROUTER_KEYS=sk-大号,sk-小号
    AGENTROUTER_REDEEM_KEYS=[]
    # 可选：覆盖上游地址
    # ANYROUTER_BASE_URL=https://anyrouter.top/v1
    # AGENTROUTER_BASE_URL=https://agentrouter.org/v1

余额耗尽/令牌失效（HTTP 401/402/403）时，代理会**自动换下一个 Key**；
当前 provider 的所有 Key 都不可用时，停止重试并把明确的错误返回给 Codex。

每家中转商有**独立的 User-Agent 策略**：默认**透传客户端（Codex）发来的 UA**
（保持透明，不改变上游看到的客户端），客户端没带 UA（如 probe）时才用兜底值：
any → anyroute-squeeze/1.0，agent → claude-cli/2.0.1 (external, cli)。
可用 .env 的 *_USER_AGENT 或 --user-agent 固定某个 UA。
脚本会区分 401/403 里的"Key 失效"（轮换）与"客户端被拒"（不轮换、把上游原文返回）。

模型分流（--router true 时生效）
--------------------------------------
.env 里直接一行一个「模型名 = any|agent」，就能按请求里的 model 把请求送到不同中转商
（优先级高于 --provider；没配映射的模型仍走 --provider）：
    gpt-6.1-sol = any
    gpt-6-astra  = agent
也可以一行写完：MODEL_ROUTES=gpt-6.1-sol=any,gpt-6-astra=agent
每个 provider 有自己独立的 Key 池，互不影响；某个 provider 的 Key 用完只影响它自己的模型。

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
- Key 无效 / 余额耗尽返回 HTTP 401/402（本工具会自动换 Key，全用尽才报错）。

两种模式
--------
1) probe（默认）
   每隔 interval 秒（带 jitter 随机抖动）向 /v1/responses 发一个最小请求，
   一旦成功(HTTP 200)就声音 + 系统通知（macOS 通知 / Windows 提示音）提醒"挤进去了"。
   用于高峰时等待窗口打开。

2) proxy
   在本机 127.0.0.1:<port> 起一个本地代理，把 Codex 的 /v1/responses 请求
   转发给上游；遇到负载上限 / 429 / 5xx 时自动带抖动间隔重发同一个请求，
   直到成功，再把流式(SSE)响应透传给 Codex。彻底免除手动重试。

   注意：**任何可重试错误都不返回给 Codex**（只有 Key 全部不可用等确定性错误才原样返回）。
   一旦把 400/500 返回，Codex 自己的 retry 计数就 +1，凑满 5/5 就会终止对话；
   同一错误连续出现很多次时本代理只会放慢重试节奏，永不放弃。

用法示例
--------
python3 anyroute_squeeze.py                        # probe 模式（默认 any）
python3 anyroute_squeeze.py --monitor              # 成功后继续监控
python3 anyroute_squeeze.py --mode proxy           # 起自动重试代理(127.0.0.1:18180)
python3 anyroute_squeeze.py --mode proxy --provider agent     # 走 AgentRouter
python3 anyroute_squeeze.py --mode proxy --redeem-key any        # 只有 AnyRouter 先用一次性 Key
python3 anyroute_squeeze.py --mode proxy --redeem-key any --redeem-key agent
python3 anyroute_squeeze.py --mode proxy --router true         # 按 .env 里的 model 映射分流
python3 anyroute_squeeze.py --mode proxy --provider any --redeem-key any --router true
python3 anyroute_squeeze.py --apply-config         # 把 config.toml 指到本地代理(含备份)
python3 anyroute_squeeze.py --restore-config       # 从备份还原 config.toml
python3 anyroute_squeeze.py --check-billing        # 逐个查当前 provider 的 Key 余额(单位$)
python3 anyroute_squeeze.py --check-billing sk-xxx # 只查指定 Key 的额度（不动任何配置，可先验货）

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
# 客户端没带 UA 时的兜底 UA：模仿 Codex CLI（npm @openai/codex 最新版 0.167.0，2026-11 查）。
# AgentRouter 只按**前缀**白名单放行（codex_cli_rs/ 与 claude-cli/），版本号不影响放行。
CODEX_UA = "codex_cli_rs/0.167.0"
DEFAULT_MODEL = "gpt-6.1-sol"
# 支持的中转商（--provider）。base_url 只是默认值，可用 --base-url 或 .env 覆盖：
#   ANYROUTER_BASE_URL / AGENTROUTER_BASE_URL
# keys / redeem 是 .env 变量名（第一个为主名，其余为兼容旧版的单 Key 变量）
PROVIDERS = {
    "any": {
        "name": "AnyRouter",
        "base_url": "https://anyrouter.top/v1",
        "keys": ("ANYROUTER_KEYS", "ANYROUTER_API_KEY"),
        "redeem": ("ANYROUTER_REDEEM_KEYS", "ANYROUTER_REDEEM_KEY"),
        "base_url_env": "ANYROUTER_BASE_URL",
        "user_agent_env": "ANYROUTER_USER_AGENT",
        "user_agent": CODEX_UA,
    },
    "agent": {
        "name": "AgentRouter",
        "base_url": "https://agentrouter.org/v1",
        "keys": ("AGENTROUTER_KEYS", "AGENTROUTER_API_KEY"),
        "redeem": ("AGENTROUTER_REDEEM_KEYS", "AGENTROUTER_REDEEM_KEY"),
        "base_url_env": "AGENTROUTER_BASE_URL",
        "user_agent_env": "AGENTROUTER_USER_AGENT",
        # AgentRouter 按 UA 前缀放行：实测 codex_cli_rs/... 与 claude-cli/... 能过，
        # anyroute-squeeze / curl / Mozilla 均返回 401 "unauthorized client detected"
        "user_agent": CODEX_UA,
    },
}
DEFAULT_PROVIDER = "any"
# User-Agent 特殊值：透传客户端（Codex 等）发来的 UA；只有客户端没带 UA 时才用
# provider 里的默认值兜底（例如 probe 模式没有客户端请求头）。
UA_FORWARD = "<forward>"
DEFAULT_BASE_URL = PROVIDERS[DEFAULT_PROVIDER]["base_url"]   # 向后兼容（--apply-config 用）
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
VERSION = "1.6.0"
# 重试间隔硬上限（秒）。**抢位置优先**：负载上限往往是秒级窗口，等太久（15s/60s）
# 就抢不到位置了，所以即使同一个错误连续出现，也只保持 ≤5s 一次的节奏。
# 注：429 带 Retry-After 时仍尊重服务端（避免被封），不受此上限约束。
SAME_ERROR_SLOWDOWN_AFTER = 8
RETRY_MAX_WAIT = 5.0
# 重试间隔下限（秒，可用 --min-interval 覆盖）。默认 0.3：允许 --interval 0.3 / 0.1 这种
# 抢位置的激进节奏；下限只是防手滑（interval=0 会变成竞速循环打爆上游）。
# 注意 0.3s≈3 次/秒、0.1s≈10 次/秒 对中转站算很猛，风控风险自负。
MIN_RETRY_WAIT = 0.3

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


# 401/402/403 里"确实是 Key 本身的问题"的特征（命中才算 Key 失效，才轮换）
KEY_ERROR_PATTERNS = [
    re.compile(r"invalid[_ ]?api[_ ]?key", re.I),
    re.compile(r"incorrect api key", re.I),
    re.compile(r"无效的令牌", re.I),
    re.compile(r"令牌", re.I),
    re.compile(r"api[_ ]?key", re.I),
    re.compile(r"insufficient", re.I),
    re.compile(r"quota", re.I),
    re.compile(r"余额", re.I),
    re.compile(r"额度", re.I),
    re.compile(r"expired", re.I),
    re.compile(r"billing", re.I),
]

# "客户端被拒"（UA / IP / 地区 / 白名单）的特征：这类不是 Key 失效，
# 不能把 Key 池判死（否则修好 UA 也得重启代理），要把上游原文如实报出来。
CLIENT_REJECT_PATTERNS = [
    re.compile(r"unauthorized client", re.I),
    re.compile(r"contact support", re.I),
    re.compile(r"client detected", re.I),
    re.compile(r"forbidden", re.I),
    re.compile(r"blocked", re.I),
    re.compile(r"not allowed", re.I),
    re.compile(r"region", re.I),
    re.compile(r"user[- ]?agent", re.I),
]


def is_key_level_error(status, body):
    """401/402/403 里，是否属于"Key 本身失效/余额耗尽"（需要轮换 Key）。

    - 402：一定是额度/余额问题 → 轮换
    - 401/403：命中"客户端被拒"特征 → 不算 Key 问题（不轮换、不判死）
                 命中"Key 失效"特征 → 轮换
                 都没命中 → 401 按 Key 问题处理（保守），403 按客户端问题
    """
    if status not in (401, 402, 403):
        return False
    if status == 402:
        return True
    text = (body or "").lower()
    if any(p.search(text) for p in CLIENT_REJECT_PATTERNS):
        return False
    if any(p.search(text) for p in KEY_ERROR_PATTERNS):
        return True
    return status == 401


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


def load_env_values():
    """把所有 .env 候选文件合并成 dict（先找到的优先，后面的只补缺）。"""
    values = {}
    seen = set()
    for path in ENV_FILE_CANDIDATES:
        real = os.path.abspath(path)
        if real in seen or not os.path.isfile(real):
            continue
        seen.add(real)
        for k, v in parse_env_file(real).items():
            values.setdefault(k, v)
    return values


def split_key_list(value):
    """把 "k1, k2; k3\nk4" 拆成去重保序的 Key 列表。"""
    out = []
    for tok in re.split(r"[,;\s]+", value or ""):
        tok = tok.strip().strip('"').strip("'")
        if tok and tok not in out:
            out.append(tok)
    return out


def parse_key_array(value):
    """把 .env 里的 Key 值解析成列表（支持"数组"写法）。

    三种写法都行：
      ANYROUTER_REDEEM_KEYS=["sk-a", "sk-b"]     ← JSON 数组（推荐，能放很多个）
      ANYROUTER_REDEEM_KEYS=sk-a,sk-b              ← 逗号/分号/空白分隔
      ANYROUTER_KEYS=sk-只有一个                      ← 单个字符串
    """
    raw = (value or "").strip()
    if not raw:
        return []
    if raw.startswith("[") and raw.endswith("]"):
        for candidate in (raw, raw.replace("'", '"')):   # 容错单引号数组
            try:
                arr = json.loads(candidate)
            except Exception:
                continue
            if isinstance(arr, list):
                out = []
                for it in arr:
                    s = str(it).strip().strip('"').strip("'")
                    if s and s not in out:
                        out.append(s)
                return out
    return split_key_list(raw)


class KeyPool:
    """按顺序使用一组 Key；某个 Key 被判死（余额耗尽/令牌失效）后自动换下一个。

    - current()            : 当前应使用的 Key（全部用尽返回 None）
    - mark_dead(key, why)  : 标记不可用并前进，返回下一个可用 Key（None=全用完）
    代理是多线程的，多个请求可能同时报 401/402，因此全部操作加锁。
    """

    def __init__(self, keys, provider=DEFAULT_PROVIDER, tags=None):
        self.keys = list(keys)
        self.provider = provider
        self.tags = dict(tags or {})   # key -> "常驻" / "一次性" / "命令行 --key"
        self.idx = 0
        self.dead = {}          # key -> 被判死的原因
        self.lock = threading.RLock()

    def tag_of(self, key):
        """这个 Key 属于哪类（常驻 / 一次性 / 命令行），没标记时返回空。"""
        return self.tags.get(key, "")

    def describe(self, key):
        """打码 + 类型，日志用：sk-JCv5...Bd1t [一次性]"""
        if not key:
            return "（无）"
        tag = self.tag_of(key)
        return f"{mask_key(key)} [{tag}]" if tag else mask_key(key)

    def current(self):
        with self.lock:
            while self.idx < len(self.keys) and self.keys[self.idx] in self.dead:
                self.idx += 1
            return self.keys[self.idx] if self.idx < len(self.keys) else None

    def mark_dead(self, key, reason=""):
        """把 key 记为不可用并前进；返回下一个可用 key（None 表示已全部用尽）。"""
        with self.lock:
            if key and key not in self.dead:
                self.dead[key] = reason or "fatal"
            while self.idx < len(self.keys) and self.keys[self.idx] in self.dead:
                self.idx += 1
            return self.keys[self.idx] if self.idx < len(self.keys) else None

    def alive_count(self):
        with self.lock:
            return sum(1 for k in self.keys if k not in self.dead)

    def is_empty(self):
        return self.current() is None

    def status_line(self):
        cur = self.current()
        total = len(self.keys)
        if not cur:
            return f"0/{total} 可用（全部用尽）"
        return f"{self.alive_count()}/{total} 可用，当前 {self.describe(cur)}"


# 全局 Key 池（main 启动时按 --provider / --redeem-key 填充）
KEY_POOL = KeyPool([])


class NoKeyAvailable(Exception):
    """当前 provider 的所有 Key 都已用尽。"""


def provider_conf(provider_id):
    """取 provider 配置（未知值回落到 any）。"""
    return PROVIDERS.get((provider_id or DEFAULT_PROVIDER).lower()) or PROVIDERS[DEFAULT_PROVIDER]


def provider_name(provider_id):
    return provider_conf(provider_id)["name"]


def resolve_base_url(args, env, provider_id=None):
    """确定上游根地址：--base-url > .env 的 *_BASE_URL > provider 默认值。

    provider_id 不传时用 args.provider；--base-url 只覆盖"命令行选中的那个 provider"，
    被 model 分流过去的小中转商仍走它自己的 .env/默认地址。
    """
    pid = provider_id or getattr(args, "provider", DEFAULT_PROVIDER)
    if getattr(args, "base_url", None) and pid == getattr(args, "provider", DEFAULT_PROVIDER):
        return args.base_url.rstrip("/")
    conf = provider_conf(pid)
    raw, _src = _env_lookup([conf["base_url_env"]], env)
    return (raw or conf["base_url"]).rstrip("/")


def _env_lookup(names, env):
    """按顺序取值：进程环境变量优先，其次 .env 文件。"""
    for n in names:
        v = os.environ.get(n)
        if v:
            return v, f"环境变量 {n}"
    for n in names:
        v = env.get(n)
        if v:
            return v, f".env 的 {n}"
    return "", ""


def build_keys(args, env, provider_id=None):
    """按 --key / --provider / --redeem-key 组装 Key 列表，返回 (keys, tags)。

    provider_id 不传时用 args.provider（model 分流时会传入目标 provider）。
    tags: key -> "一次性" / "常驻"，用于日志与 --check-billing 展示。
    --redeem-key true 时把 *_REDEEM_KEYS（网上买的一次性 Key）排在前面，
    这些用完后再自动回落到常驻 Key。
    """
    pid = provider_id or getattr(args, "provider", DEFAULT_PROVIDER)
    if getattr(args, "key", None):
        ks = parse_key_array(args.key)
        return ks, {k: "命令行 --key" for k in ks}

    conf = provider_conf(pid)
    tiers = []
    if redeem_enabled_for(args, pid):
        tiers.append(("一次性", conf["redeem"]))
    tiers.append(("常驻", conf["keys"]))

    keys, tags = [], {}
    for label, names in tiers:
        raw, _src = _env_lookup(names, env)
        for k in parse_key_array(raw):
            if k not in keys:
                keys.append(k)
                tags[k] = label

    # 老用户兜底（仅 any）：OPENAI_API_KEY 环境变量 / ~/.codex/auth.json
    if not keys and pid == DEFAULT_PROVIDER:
        k = os.environ.get("OPENAI_API_KEY")
        if k:
            keys, tags = [k], {k: "常驻(OPENAI_API_KEY)"}
        else:
            try:
                with open(AUTH_JSON_PATH, "r", encoding="utf-8") as f:
                    k = (json.load(f) or {}).get("OPENAI_API_KEY")
                if k:
                    keys, tags = [k], {k: "常驻(auth.json)"}
            except Exception:
                pass
    return keys, tags


def parse_redeem_flag(v):
    """解析 --redeem-key 的取值：any / agent / true(=all) / false(=none)。

    可重复指定，例如：--redeem-key any --redeem-key agent
    这样"哪个中转商用一次性 Key"是分开控制的，不会牵连另一家。
    """
    s = str(v).strip().lower()
    if s in ("true", "1", "yes", "y", "on", "all", "*"):
        return "all"
    if s in ("false", "0", "no", "n", "off", "none", ""):
        return "none"
    if s in PROVIDERS:
        return s
    raise argparse.ArgumentTypeError(
        f"需要 any / agent / true / false，收到 {v!r}")


def redeem_enabled_for(args, provider_id):
    """该 provider 是否启用"一次性 Key 优先"（默认不启用）。"""
    vals = getattr(args, "redeem_providers", None) or []
    return provider_id in vals or "all" in vals


def keys_hint_text(provider_id):
    """找不到任何 Key 时的提示文案（直接给 .env 写法）。"""
    conf = provider_conf(provider_id)
    main_var, redeem_var = conf["keys"][0], conf["redeem"][0]
    return (f"错误：{conf['name']}（--provider {provider_id}）没有可用的 API Key。\n"
            f"  请在 {os.path.join(SCRIPT_DIR, '.env')} 里写：\n"
            f"    {main_var}=sk-常驻Key1,sk-常驻Key2\n"
            f"    {redeem_var}=sk-一次性Key（配合 --redeem-key true 优先使用）\n"
            f"  或用 --key sk-xxx 直接指定（优先级最高）。")


# ----------------------------------------------------------------------------
# 模型 → provider 分流（--router）
# ----------------------------------------------------------------------------
MODEL_ROUTES_ENV = "MODEL_ROUTES"


def all_provider_env_names():
    """所有"内部使用"的 .env 变量名（用于把 model 映射与它们区分开）。"""
    names = {MODEL_ROUTES_ENV, "OPENAI_API_KEY"}
    for conf in PROVIDERS.values():
        names.update(conf["keys"])
        names.update(conf["redeem"])
        names.add(conf["base_url_env"])
        names.add(conf["user_agent_env"])
    return {n.upper() for n in names}


def _add_model_route(routes, model, provider_id):
    """写入一条分流规则（忽略非法值）。"""
    model = (model or "").strip().strip('"').strip("'")
    prov = (provider_id or "").strip().strip('"').strip("'").lower()
    if model and prov in PROVIDERS:
        routes[model.lower()] = prov


def parse_model_routes(env):
    """解析「模型 → provider」分流规则，返回 {模型名(小写): provider_id}。

    支持两种写法（可混用，`--router true` 时才生效）：

      1) .env 里直接一行一个（推荐，一眼看懂）：
             gpt-6.1-sol = any
             gpt-6-astra  = agent

      2) 单行紧凑写法：
             MODEL_ROUTES=gpt-6.1-sol=any,gpt-6-astra=agent
    """
    routes = {}
    raw = env.get(MODEL_ROUTES_ENV) or os.environ.get(MODEL_ROUTES_ENV) or ""
    for item in re.split(r"[,;\n]+", raw):
        item = item.strip()
        if not item:
            continue
        model, sep, prov = item.partition("=")
        if sep:
            _add_model_route(routes, model, prov)

    known = all_provider_env_names()
    for k, v in env.items():
        if k.upper() in known:
            continue
        _add_model_route(routes, k, v)
    return routes


# 运行时分流状态（main 启动时填充）
ROUTER = {
    "enabled": False,
    "routes": {},            # 模型名(小写) -> provider
    "default_provider": DEFAULT_PROVIDER,
    "pools": {},             # provider -> KeyPool
    "base_urls": {},         # provider -> base_url
    "user_agents": {},       # provider -> User-Agent（AgentRouter 必须用 claude-cli/...）
}


def resolve_user_agent(args, env, provider_id=None):
    """该 provider 的 UA 策略，返回 UA_FORWARD（默认，透传客户端）或一个固定 UA 字符串。

    优先级：.env 的 *_USER_AGENT > --user-agent（仅默认 provider）> 默认透传。
    写 forward / auto / client 表示显式透传；写其它值则固定使用该 UA。

    背景：AgentRouter 按 UA 前缀放行，实测 codex_cli_rs/... 与 claude-cli/... 能过，
    curl / anthropic-sdk-python / OpenAI/Python 等均返回 401 unauthorized client。
    所以默认策略是"透传 Codex 自己的 UA"（保持透明、不改变上游看到的客户端）。
    """
    pid = provider_id or getattr(args, "provider", DEFAULT_PROVIDER)
    conf = provider_conf(pid)
    raw, _src = _env_lookup([conf["user_agent_env"]], env)
    val = raw.strip() if raw else None
    if val is None and getattr(args, "user_agent", None) and pid == getattr(args, "provider", DEFAULT_PROVIDER):
        val = args.user_agent.strip()
    if val and val.lower() not in ("forward", "auto", "client", UA_FORWARD):
        return val
    return UA_FORWARD


def fallback_user_agent(provider_id):
    """客户端没带 UA 时的兜底 UA（probe 模式、curl 无 -A 等）。"""
    return provider_conf(provider_id).get("user_agent") or USER_AGENT


def build_router(args, env):
    """按 --provider / --router / .env 构造分流表与各 provider 的 Key 池。"""
    enabled = bool(getattr(args, "router", False))
    routes = parse_model_routes(env) if enabled else {}
    default_pid = getattr(args, "provider", DEFAULT_PROVIDER) or DEFAULT_PROVIDER

    needed = [default_pid]
    for pid in routes.values():
        if pid not in needed:
            needed.append(pid)

    pools, base_urls, user_agents = {}, {}, {}
    for pid in needed:
        keys, tags = build_keys(args, env, provider_id=pid)
        pools[pid] = KeyPool(keys, provider=pid, tags=tags)
        base_urls[pid] = resolve_base_url(args, env, provider_id=pid)
        user_agents[pid] = resolve_user_agent(args, env, provider_id=pid)
    return {
        "enabled": enabled,
        "routes": routes,
        "default_provider": default_pid,
        "pools": pools,
        "base_urls": base_urls,
        "user_agents": user_agents,
    }


def router_summary():
    """启动横幅用的分流摘要。"""
    if not ROUTER.get("enabled"):
        return ["分流     : 关闭（始终用 --provider）"]
    lines = ["分流     : 已开启（--router true，按请求里的 model 选 provider）"]
    if not ROUTER["routes"]:
        lines.append("            （.env 里还没配 model 映射，全部走默认 provider）")
    for model, pid in sorted(ROUTER["routes"].items()):
        lines.append(f"            {model:<24} → {provider_name(pid)}")
    return lines


def pools_summary():
    """启动横幅用的各 provider 上游地址 + Key 池状态 + UA。"""
    lines = []
    for pid, pool in ROUTER.get("pools", {}).items():
        url = ROUTER.get("base_urls", {}).get(pid, "")
        ua = ROUTER.get("user_agents", {}).get(pid, "")
        lines.append(f"           {provider_name(pid):<12} {url}")
        lines.append(f"           {'':<12} {pool.status_line()}")
        if ua == UA_FORWARD:
            lines.append(f"           {'':<12} UA=跟随客户端（无则 {fallback_user_agent(pid)}）")
        elif ua:
            lines.append(f"           {'':<12} UA=固定 {ua}")
    return lines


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
    """随机抖动后的等待秒数（下限 MIN_RETRY_WAIT，默认 0.3s，可用 --min-interval 改）"""
    return max(interval + extra_base + random.uniform(-jitter, jitter), MIN_RETRY_WAIT)


def effective_wait_range(interval, jitter):
    """算出实际生效的间隔区间 (最小, 最大)，用于日志展示，避免"设了 0.1 实际跑 1s"的误解。"""
    lo = max(interval - jitter, MIN_RETRY_WAIT)
    hi = min(interval + jitter, RETRY_MAX_WAIT)
    if hi < lo:
        hi = lo
    return lo, hi


def mask_key(key):
    """把 Key 打码后显示，避免终端/截图泄露完整 Key。"""
    key = (key or "").strip()
    if len(key) <= 12:
        return key[:4] + "***"
    return f"{key[:7]}...{key[-4:]}"


def parse_billing(sub_text, usage_text):
    """把 /dashboard/billing/subscription 与 /usage 的 JSON 解析成 (额度, 已用)。

    OpenAI/one-api 风格：hard_limit_usd 是额度（单位 $），total_usage 是已用（单位“分”）。
    usage 拿不到（或解析失败）时返回 used=None，避免把“未知”当成 0 而高估余额。
    解析不出额度时返回 None。
    """
    try:
        sub = json.loads(sub_text or "{}")
    except Exception:
        return None
    if not isinstance(sub, dict):
        return None
    limit = None
    for k in ("hard_limit_usd", "system_hard_limit_usd", "soft_limit_usd"):
        v = sub.get(k)
        if isinstance(v, (int, float)):
            limit = float(v)
            break
    if limit is None:
        return None
    used = None
    try:
        u = json.loads(usage_text or "{}")
        total = u.get("total_usage")
        if isinstance(total, (int, float)):
            used = float(total) / 100.0   # 单位是“分”，除以 100 得到 $
    except Exception:
        used = None
    return limit, used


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
def build_request(url, body_bytes, key, stream, user_agent=None):
    headers = {
        "Authorization": "Bearer " + key,
        "Content-Type": "application/json",
        "Accept": "text/event-stream" if stream else "application/json",
        "OpenAI-Beta": "responses=v1",
        "User-Agent": user_agent or USER_AGENT,
    }
    return urllib_request.Request(url, data=body_bytes, headers=headers, method="POST")


def http_post_json(url, body_bytes, key, timeout, user_agent=None):
    """发一次非流式 POST，返回 (status, headers, body_text)。
    网络/超时错误会以 URLError 抛出，由调用方捕获。"""
    req = build_request(url, body_bytes, key, stream=False, user_agent=user_agent)
    try:
        with urllib_request.urlopen(req, timeout=timeout, context=SSL_CONTEXT) as resp:
            data = resp.read()
            return resp.status, resp.headers, data.decode("utf-8", "replace")
    except HTTPError as e:
        data = e.read()
        body = data.decode("utf-8", "replace") if data else ""
        return e.code, e.headers, body


def http_get_json(url, key, timeout):
    """发一次 GET（查额度用），返回 (status, headers, body_text)。
    网络/超时错误会以 URLError 抛出，由调用方捕获。"""
    headers = {
        "Authorization": "Bearer " + key,
        "Accept": "application/json",
        "User-Agent": USER_AGENT,
    }
    req = urllib_request.Request(url, headers=headers, method="GET")
    try:
        with urllib_request.urlopen(req, timeout=timeout, context=SSL_CONTEXT) as resp:
            return resp.status, resp.headers, resp.read().decode("utf-8", "replace")
    except HTTPError as e:
        data = e.read()
        body = data.decode("utf-8", "replace") if data else ""
        return e.code, e.headers, body


# ----------------------------------------------------------------------------
# 模式一：probe 探测 + 通知
# ----------------------------------------------------------------------------
def run_probe(args, env=None):
    env = env or {}
    probe_ua = resolve_user_agent(args, env, provider_id=args.provider)
    if probe_ua == UA_FORWARD:
        probe_ua = fallback_user_agent(args.provider)   # probe 没有客户端请求头
    url = args.base_url.rstrip("/") + "/responses"
    body = json.dumps({
        "model": args.model,
        "input": "hi",
        "max_output_tokens": 1,
    }).encode("utf-8")

    print("=" * 64)
    print(f"{provider_name(args.provider)} 探测模式（probe）  v{VERSION}")
    print("=" * 64)
    print(f"中转商   : {provider_name(args.provider)}（--provider {args.provider}）")
    print(f"目标     : POST {url}")
    print(f"模型     : {args.model}")
    print(f"Key 池   : {KEY_POOL.status_line()}")
    print(f"User-Agent: {probe_ua}")
    _lo, _hi = effective_wait_range(args.interval, args.jitter)
    print(f"间隔     : {args.interval}s ± {args.jitter}s（实际 {_lo:.2f}~{_hi:.2f}s，"
          f"下限 {MIN_RETRY_WAIT}s）"
          + ("" if args.max_retries else "（无限重试，Ctrl+C 退出）"))
    print("Ctrl+C 随时退出\n")

    attempt = 0
    start = time.time()
    try:
        while True:
            attempt += 1
            key = KEY_POOL.current()
            if not key:
                print(f"[{ts()}] ⛔ {provider_name(args.provider)} 的所有 Key 都已用尽/失效，停止探测。")
                print(f"   请编辑 {os.path.join(SCRIPT_DIR, '.env')} 补充 Key，或换 --provider。")
                return 1
            try:
                status, headers, resp_body = http_post_json(url, body, key, args.timeout,
                                                            user_agent=probe_ua)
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
                notify(f"{provider_name(args.provider)} 挤进去了", msg, enabled=not args.no_notify)
                if args.monitor:
                    print(f"[{ts()}] （--monitor 模式：继续监控中...）")
                    time.sleep(jittered_wait(args.interval, args.jitter))
                    continue
                return 0

            if kind == "fatal":
                if is_invalid_codex_request(status, resp_body):
                    print(f"[{ts()}] ⚠️ 上游返回 invalid codex request。")
                    print("   这通常是探测体不是完整的 codex 请求导致的，并不代表模型名错误。")
                    print("   你的 Codex 真实请求可能仍可用；建议直接用 --mode proxy（让 Codex 自己发请求）。")
                    return 1
                if status in (401, 402, 403):
                    nxt = KEY_POOL.mark_dead(key, f"HTTP {status}")
                    print(f"[{ts()}] 🔄 Key {mask_key(key)} 不可用（{short_reason(status, resp_body)}）")
                    if nxt:
                        print(f"   → 已切换到 {mask_key(nxt)}（剩余可用 {KEY_POOL.alive_count()} 个）")
                        continue
                    print(f"[{ts()}] ⛔ {provider_name(args.provider)} 的所有 Key 都已用尽/失效，停止探测。")
                    print(f"   请编辑 {os.path.join(SCRIPT_DIR, '.env')} 补充 Key，或换 --provider。")
                    return 1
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
    "user_agent": USER_AGENT,     # 默认 provider 的 User-Agent（分流时每个 provider 各自覆盖）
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
        # 本次请求选中的 provider / Key 池 / 上游地址（handle_responses 里按 model 覆盖）
        self.provider_id = (PROXY.get("provider") or DEFAULT_PROVIDER)
        self.pool = KEY_POOL
        self.base_url = PROXY.get("base_url")
        self.user_agent = PROXY.get("user_agent") or USER_AGENT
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
            delay = max(float(ra), MIN_RETRY_WAIT)
        else:
            delay = retry_wait(code, None)
        if streak > SAME_ERROR_SLOWDOWN_AFTER:
            print(f"[{ts()}] [proxy] 同一错误已连续 {streak} 次 → 本次等 {delay:.1f}s 再试"
                  f"（保持快节奏继续重试，不返回给 Codex）", flush=True)
        return delay

    # ---------- 模型分流：按请求里的 model 选 provider ----------
    def _effective_user_agent(self):
        """本次请求实际发给上游的 UA。

        默认透传客户端（Codex）带来的 User-Agent——这样上游看到的仍是“Codex 客户端”，
        不会因为被写成固定值而落到不同通道/风控桶；客户端没带 UA（如内部调用）时
        才用该 provider 的兜底值。
        """
        ua = (self.user_agent or "").strip()
        if ua and ua != UA_FORWARD:
            return ua
        try:
            ua = (self.headers.get("User-Agent") or "").strip()
        except Exception:
            ua = ""
        return ua or fallback_user_agent(self.provider_id)

    def select_provider(self, model):
        """确定本次请求该用哪个 provider，并绑定 pool / base_url。

        --router true 时优先按 .env 里的 model 映射（覆盖 --provider）；
        没命中映射、或 router 关闭时，用 --provider 指定的默认 provider。
        返回 (provider_id, 是否命中分流)。
        """
        pid = ROUTER.get("default_provider") or DEFAULT_PROVIDER
        hit = False
        if ROUTER.get("enabled") and model:
            mapped = ROUTER["routes"].get(str(model).strip().lower())
            if mapped:
                pid, hit = mapped, True
        self.provider_id = pid
        self.pool = ROUTER.get("pools", {}).get(pid) or KEY_POOL
        self.base_url = ROUTER.get("base_urls", {}).get(pid) or PROXY["base_url"]
        self.user_agent = (ROUTER.get("user_agents", {}).get(pid)
                           or PROXY.get("user_agent") or USER_AGENT)
        return pid, hit

    # ---------- Key 轮换（余额耗尽/令牌失效时自动换下一个） ----------
    def try_rotate_key(self, status, err_body, as_event=False):
        """401/402/403 的处理：

        - 确实是 Key 失效/额度耗尽 → 标记该 Key、切下一个，返回 True（调用方 continue 重试）
        - 是"上游拒绝本客户端"（UA/IP/地区）→ **不动 Key 池**，返回 False，
          让调用方把上游原文原样返回给 Codex（不谎报"Key 用尽"）
        """
        if status not in (401, 402, 403):
            return False

        if not is_key_level_error(status, err_body):
            conf = provider_conf(self.provider_id)
            print(f"[{ts()}] [proxy] ⛔ [{provider_name(self.provider_id)}] 上游拒绝本代理客户端（HTTP {status}）："
                  f"{short_reason(status, err_body)}", flush=True)
            print(f"[{ts()}] [proxy]    这不是 Key 额度问题，Key 池保持不变"
                  f"（{self.pool.alive_count()}/{len(self.pool.keys)} 可用，无需重启即可重试）。", flush=True)
            print(f"[{ts()}] [proxy]    常见原因：上游按 User-Agent / IP / 地区限制。可在 .env 里设 "
                  f"{conf['user_agent_env']}=你的合法客户端UA 后重启代理。", flush=True)
            return False

        pool = self.pool
        cur = pool.current()
        if not cur:
            return False
        nxt = pool.mark_dead(cur, f"HTTP {status}")
        print(f"[{ts()}] [proxy] 🔄 [{provider_name(self.provider_id)}] Key {pool.describe(cur)} 不可用"
              f"（{short_reason(status, err_body)}）", flush=True)
        if nxt:
            print(f"[{ts()}] [proxy]   → 已切换到 {pool.describe(nxt)}"
                  f"（剩余可用 {pool.alive_count()} 个）", flush=True)
            return True
        self.abort_no_keys(already_logged=True, as_event=as_event,
                           reason=short_reason(status, err_body))
        return False

    def abort_no_keys(self, already_logged=False, as_event=False, reason=""):
        """当前 provider 的所有 Key 都已用尽：停止重试，并把**上游最后一句错误**带上。"""
        name = provider_name(self.provider_id)
        conf = provider_conf(self.provider_id)
        if not already_logged:
            print(f"[{ts()}] [proxy] ⛔ {name} 的所有 Key 都已用尽/失效，停止重试。", flush=True)
        if reason:
            print(f"[{ts()}] [proxy]    上游最后返回：{reason}", flush=True)
        if self.pool.dead:
            dead_txt = "、".join(f"{self.pool.describe(k)} ({w})"
                                 for k, w in self.pool.dead.items())
            print(f"[{ts()}] [proxy]    已判死的 Key：{dead_txt}", flush=True)
        print(f"[{ts()}] [proxy]    请编辑 {os.path.join(SCRIPT_DIR, '.env')} 补充 {conf['keys'][0]}"
              f"（或先跑 --check-billing 确认余额），然后重启代理。", flush=True)
        extra = f"上游最后返回：{reason}" if reason else ""
        msg = json.dumps({"error": {
            "code": "all_keys_exhausted",
            "message": f"{name} 的所有 API Key 都已用尽或失效。{extra}",
        }}, ensure_ascii=False)
        try:
            if as_event:
                self._send_error_event(402, msg)
            else:
                self.send_json_error(402, msg)
        except Exception:
            self.close_connection = True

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
        base = (self.base_url or PROXY["base_url"]).rstrip("/")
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
        model = None
        try:
            obj = json.loads(body)
            stream = bool(obj.get("stream"))
            model = obj.get("model")
        except Exception:
            stream = False

        # 模型 → provider 分流（--router true 时按 model 选上游）
        pid, routed = self.select_provider(model)
        if routed:
            print(f"[{ts()}] [proxy] 🧭 model={model} → {provider_name(pid)}"
                  f"（{self.base_url}，Key {self.pool.describe(self.pool.current())}，"
                  f"{self.pool.alive_count()}/{len(self.pool.keys)} 可用）", flush=True)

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
            if self.pool.is_empty():
                self.abort_no_keys()
                return
            try:
                # 用全局锁串行化上游请求：同时只有 1 个请求在打 Anyrouter
                with RETRY_LOCK:
                    resp = self.upstream_open(url, body, stream=True)
            except HTTPError as e:
                err_body = e.read().decode("utf-8", "replace")
                kind = classify(e.code, err_body)
                if kind == "fatal":
                    if self.try_rotate_key(e.code, err_body):
                        continue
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
            if self.pool.is_empty():
                self.abort_no_keys()
                return
            try:
                with RETRY_LOCK:
                    resp = self.upstream_open(url, body, stream=True)
            except HTTPError as e:
                err_body = e.read().decode("utf-8", "replace")
                kind = classify(e.code, err_body)
                if kind == "fatal":
                    if self.try_rotate_key(e.code, err_body):
                        continue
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
            if self.pool.is_empty():
                self.abort_no_keys()
                return
            try:
                # 用全局锁串行化上游请求：同时只有 1 个请求在打 Anyrouter
                with RETRY_LOCK:
                    resp = self.upstream_open(url, body, stream=False)
            except HTTPError as e:
                err_body = e.read().decode("utf-8", "replace")
                kind = classify(e.code, err_body)
                if kind == "fatal":
                    if self.try_rotate_key(e.code, err_body):
                        continue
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
                if self.pool.is_empty():
                    _stop_keepalive()
                    self.abort_no_keys(as_event=True)
                    return
                try:
                    with RETRY_LOCK:
                        resp = self.upstream_open(url, body, stream=True)
                except HTTPError as e:
                    err_body = e.read().decode("utf-8", "replace")
                    kind = classify(e.code, err_body)
                    if kind == "fatal":
                        if self.try_rotate_key(e.code, err_body, as_event=True):
                            continue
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
        key = self.pool.current()
        if not key:
            raise NoKeyAvailable(provider_name(self.provider_id))
        req = build_request(url, body, key, stream=stream, user_agent=self._effective_user_agent())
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
        # 非 /responses（如 GET /v1/models）没有 model 字段，一律用默认 provider
        self.select_provider(None)
        url = self.upstream_url_for(self.path)
        key = self.pool.current()
        if not key:
            self.abort_no_keys()
            return
        headers = {
            "Authorization": "Bearer " + key,
            "Content-Type": "application/json",
            "Accept": "application/json",
            "User-Agent": self._effective_user_agent(),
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


def run_proxy(args, env=None):
    env = env or {}
    PROXY.update({
        "base_url": args.base_url.rstrip("/"),
        "provider": args.provider,
        "key": KEY_POOL.current(),
        "user_agent": resolve_user_agent(args, env, provider_id=args.provider),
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
    print(f"{provider_name(args.provider)} 自动重试代理（proxy）  v{VERSION}")
    print("=" * 64)
    print(f"本地监听 : http://{bind}:{args.port}/v1/responses")
    print(f"默认中转 : {provider_name(args.provider)}（--provider {args.provider}）")
    print(f"上游转发 : {args.base_url.rstrip('/')}/responses")
    print(f"模型     : {args.model}")
    for line in router_summary():
        print(line)
    print("Key 池   :")
    for line in pools_summary():
        print(line)
    redeem_pids = [p for p in ROUTER["pools"] if redeem_enabled_for(args, p)]
    if redeem_pids:
        print("一次性Key: " + "、".join(provider_name(p) for p in redeem_pids)
              + " 优先用（用完自动回落常驻 Key）")
    _lo, _hi = effective_wait_range(args.interval, args.jitter)
    print(f"重试间隔 : {args.interval}s ± {args.jitter}s（实际 {_lo:.2f}~{_hi:.2f}s，"
          f"下限 {MIN_RETRY_WAIT}s，上限 {RETRY_MAX_WAIT:.0f}s）"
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
# 额度查询（--check-billing）
# ----------------------------------------------------------------------------
def billing_of(base, key, timeout):
    """查单个 Key 的额度，返回 dict（error 字段非空表示失败）。"""
    today = time.strftime("%Y-%m-%d")
    try:
        status, _hdrs, sub_text = http_get_json(
            base + "/dashboard/billing/subscription", key, timeout)
    except URLError as e:
        return {"error": f"网络错误：{e.reason}（检查网络 / TUN / 系统代理）"}
    except Exception as e:
        return {"error": f"请求异常：{e}"}

    if status == 401:
        return {"error": "Key 无效或已失效（HTTP 401）"}
    if status == 403:
        return {"error": "Key 无权访问（HTTP 403）"}
    if status == 404:
        return {"error": "不支持 /dashboard/billing 接口（HTTP 404），查不了额度"}
    if status != 200:
        return {"error": f"查询失败：{short_reason(status, sub_text)}"}

    # usage 拿不到不算致命，只是无法算“已用”
    try:
        u_status, _h, usage_text = http_get_json(
            f"{base}/dashboard/billing/usage?start_date=2020-01-01&end_date={today}",
            key, timeout)
    except Exception:
        u_status, usage_text = 0, ""
    if u_status != 200:
        usage_text = ""

    parsed = parse_billing(sub_text, usage_text)
    if not parsed:
        return {"error": "上游返回了无法解析的额度数据：" + (sub_text or "")[:120]}
    limit, used = parsed
    return {"limit": limit, "used": used}


def check_billing(args, keys, tags=None, provider_id=None):
    """查询额度（单位 $）：逐个打印指定 provider 的 Key 池每个 Key 的配额/已用/剩余。

    走 OpenAI/one-api 兼容的两个接口：
      GET {base_url}/dashboard/billing/subscription
      GET {base_url}/dashboard/billing/usage?start_date=..&end_date=..
    """
    pid = provider_id or getattr(args, "provider", DEFAULT_PROVIDER)
    base = (ROUTER.get("base_urls", {}).get(pid) or args.base_url).rstrip("/")
    tags = tags or {}
    print("=" * 64)
    print(f"{provider_name(pid)} 额度查询  v{VERSION}")
    print("=" * 64)
    print(f"中转商   : {provider_name(pid)}（--provider {pid}）")
    print(f"上游     : {base}")
    print(f"Key 数量 : {len(keys)}" +
          (f"（--redeem-key {pid}：一次性 Key 优先）" if redeem_enabled_for(args, pid) else ""))

    alive = 0
    used_up = 0
    for i, key in enumerate(keys, 1):
        tag = tags.get(key, "")
        print(f"\n--- Key {i}/{len(keys)}  {mask_key(key)}"
              + (f"  [{tag}]" if tag else "") + " ---")
        info = billing_of(base, key, args.timeout)
        if info.get("error"):
            print(f"   不可用：{info['error']}")
            continue
        limit, used = info["limit"], info["used"]
        print(f"   配额($) : {limit:.2f}")
        if used is None:
            print("   已用($) : 未知（usage 接口不可用）")
            print(f"   剩余($) : 无法精确计算，但配置额度为 {limit:.2f}")
            alive += 1
            continue
        remaining = limit - used
        pct = (used / limit * 100.0) if limit > 0 else 0.0
        print(f"   已用($) : {used:.2f}")
        print(f"   剩余($) : {remaining:.2f}")
        print(f"   使用率  : {pct:.1f}%")
        if remaining <= 0:
            print("   ⛔ 额度已用完（/responses 会返回 401/402，代理会自动换下一个 Key）")
            used_up += 1
        else:
            alive += 1
            if pct >= 90:
                print("   ⚠️ 已用到 90% 以上，建议准备新 Key")

    print("\n" + "=" * 64)
    print(f"汇总：{len(keys)} 个 Key，可用 {alive} 个，已用完 {used_up} 个")
    if alive == 0:
        print(f"⛔ {provider_name(pid)} 没有任何可用 Key，代理启动后会立即报错。"
              f"请编辑 {os.path.join(SCRIPT_DIR, '.env')} 补充。")
        return 1
    return 0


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
def str2bool(v):
    """argparse 用的 true/false 解析（支持 1/0、yes/no、on/off）。"""
    if isinstance(v, bool):
        return v
    s = str(v).strip().lower()
    if s in ("1", "true", "yes", "y", "on"):
        return True
    if s in ("0", "false", "no", "n", "off", ""):
        return False
    raise argparse.ArgumentTypeError(f"需要 true/false，收到 {v!r}")


def main():
    # 先声明全局变量（argparse 的 help 里就引用了 MIN_RETRY_WAIT，不能放到后面）
    global KEY_POOL, MIN_RETRY_WAIT

    p = argparse.ArgumentParser(
        description="AnyRouter/AgentRouter 自动'挤'进去：probe 探测通知 / proxy 自动重试代理（支持多 Key 池）",
        formatter_class=argparse.RawDescriptionHelpFormatter,
        epilog=__doc__,
    )
    p.add_argument("--mode", choices=["probe", "proxy"], default="probe",
                   help="probe=探测通知(默认) / proxy=本地自动重试代理")
    p.add_argument("--provider", choices=sorted(PROVIDERS), default=DEFAULT_PROVIDER,
                   help="中转商：any=AnyRouter(默认) / agent=AgentRouter。"
                        "只影响默认 base_url 与从 .env 读哪组 Key")
    p.add_argument("--redeem-key", dest="redeem_providers", action="append",
                   type=parse_redeem_flag, nargs="?", const="all", default=None,
                   metavar="any|agent",
                   help="只为指定中转商优先使用 .env 里 *_REDEEM_KEYS 的一次性 Key；"
                        "可重复：--redeem-key any --redeem-key agent；"
                        "写 true=所有 provider；不写=不启用")
    p.add_argument("--router", "--enable-router", dest="router", type=str2bool, nargs="?",
                   const=True, default=False, metavar="true|false",
                   help="true=按 .env 里「模型名 = any|agent」的映射给每个请求选中转商"
                        "（优先于 --provider；未命中映射的模型仍走 --provider）。"
                        "旧名 --enable-router 仍可用")
    p.add_argument("--base-url", default=None,
                   help=f"覆盖上游根地址（默认按 --provider："
                        f"{PROVIDERS['any']['base_url']} / {PROVIDERS['agent']['base_url']}）")
    p.add_argument("--model", default=DEFAULT_MODEL,
                   help=f"模型名（默认 {DEFAULT_MODEL}）")
    p.add_argument("--key", default=None,
                   help="直接指定 Key（支持逗号分隔多个，优先级最高，忽略 .env）")
    p.add_argument("--user-agent", dest="user_agent", default=None,
                   help="覆盖 User-Agent（仅默认 provider）；AgentRouter 默认用 claude-cli/2.0.1，"
                        "按 UA 拦客户端时可用这个临时试；也可在 .env 设 *_USER_AGENT")
    p.add_argument("--interval", type=float, default=DEFAULT_INTERVAL,
                   help=f"重试基础间隔秒（默认 {DEFAULT_INTERVAL}）；下限默认 {MIN_RETRY_WAIT}s，"
                        f"可用 --min-interval 调；0.3s≈3 次/秒、0.1s≈10 次/秒，风控风险自负")
    p.add_argument("--jitter", type=float, default=DEFAULT_JITTER,
                   help=f"抖动幅度秒，防封号/封IP（默认 {DEFAULT_JITTER}）")
    p.add_argument("--min-interval", type=float, default=None,
                   help=f"重试间隔下限秒（默认 {MIN_RETRY_WAIT}）；传入的 interval 小于它时按它算，"
                        f"防止写成 0 变成竞速循环把上游打爆")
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
    p.add_argument("--check-billing", "--checkbilling", dest="check_billing",
                   nargs="?", const=True, default=False, metavar="KEY",
                   help="查额度（单位$）：不给 KEY 就逐个查当前 provider 的 Key 池"
                        "（含一次性 Key），给了就只查那一个")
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

    # ---- 解析 provider / base_url / Key 池 / model 分流 ----
    if getattr(args, "min_interval", None) is not None:
        MIN_RETRY_WAIT = max(0.01, float(args.min_interval))

    env = load_env_values()
    args.base_url = resolve_base_url(args, env)
    if args.check_billing:
        if isinstance(args.check_billing, str):
            bil_keys = split_key_list(args.check_billing)
            bil_tags = {k: "命令行指定" for k in bil_keys}
            sys.exit(check_billing(args, bil_keys, bil_tags, provider_id=args.provider))
        # 未指定 KEY：把（分流会用到的）每个 provider 的 Key 池都查一遍
        ROUTER.update(build_router(args, env))
        rc = 0
        checked = 0
        for pid, pool in ROUTER["pools"].items():
            if not pool.keys:
                continue
            keys, tags = build_keys(args, env, provider_id=pid)
            rc = max(rc, check_billing(args, keys, tags, provider_id=pid))
            checked += 1
        if not checked:
            print(keys_hint_text(args.provider))
            sys.exit(1)
        sys.exit(rc)

    ROUTER.update(build_router(args, env))
    KEY_POOL = ROUTER["pools"].get(args.provider) or KeyPool([])
    if not any(p.keys for p in ROUTER["pools"].values()):
        print(keys_hint_text(args.provider))
        sys.exit(1)
    if not KEY_POOL.keys:
        print(f"⚠️ 默认中转 {provider_name(args.provider)} 没有 Key；"
              f"只有命中 model 分流的请求能正常工作"
              f"（见 .env 的 {provider_conf(args.provider)['keys'][0]}）。")

    if args.mode == "probe":
        sys.exit(run_probe(args, env))
    sys.exit(run_proxy(args, env))


if __name__ == "__main__":
    main()
