#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""anyroute v1.5.4 逻辑单测（不经过网络，绕开本机 TUN 层 RST 干扰）：
1) classify: 400 渠道异常 → retry/capacity（不再 fatal）
2) classify: 401/402/403/404 仍是 fatal
3) retry_delay: 任何可重试错误都**不会**被放弃（否则 Codex retry +1），
   且等待一律 ≤5s（抢位置优先），只有 429 的 Retry-After 例外
"""
import sys
import types
import importlib.util

sys.stdout.reconfigure(encoding="utf-8", errors="replace")

# 直接 import 模块（不执行 main）
spec = importlib.util.spec_from_file_location("ar", "anyroute_squeeze.py")
ar = importlib.util.module_from_spec(spec)
spec.loader.exec_module(ar)

ok = []
def check(name, cond, detail=""):
    print(f"[{'PASS' if cond else 'FAIL'}] {name}: {detail}")
    if not cond:
        ok.append(False)

# ---- classify ----
check("400 渠道异常 → 可重试",
      ar.classify(400, '{"error":{"code":"channel_error","message":"渠道异常"}}') in ("retry", "capacity"))
check("400 渠道异常 → capacity",
      ar.classify(400, '{"error":{"code":"channel_error"}}') == "capacity")
check("400 负载上限 → capacity",
      ar.classify(400, '{"error":{"message":"当前模型 负载已经达到上限"}}') == "capacity")
check("400 空错误体 → 可重试", ar.classify(400, "") in ("retry", "capacity"))
check("401 → fatal", ar.classify(401, "token") == "fatal")
check("402 → fatal", ar.classify(402, "balance") == "fatal")
check("403 → fatal", ar.classify(403, "forbidden") == "fatal")
check("404 → fatal", ar.classify(404, "not found") == "fatal")
check("500 get_channel_failed → capacity",
      ar.classify(500, '{"error":{"code":"get_channel_failed"}}') == "capacity")
check("500 无特征体 → retry", ar.classify(500, '{"error":{"message":"boom"}}') == "retry")
check("200 → success", ar.classify(200, "") == "success")

# ---- retry_delay：核心回归 ----
def new_handler():
    hh = ar.ProxyHandler.__new__(ar.ProxyHandler)
    hh._consec_err_key = None
    hh._consec_err_count = 0
    return hh

ar.PROXY["interval"] = 5.0
ar.PROXY["jitter"] = 2.0

h = new_handler()
body500 = '{"error":{"code":"get_channel_failed","message":"当前模型 负载已经达到上限"}}'
delays = [h.retry_delay(500, None, body500) for _ in range(40)]

check("500 负载上限：40 次全部给得出等待时间（永不放弃）", len(delays) == 40 and all(d > 0 for d in delays))
check("500 负载上限：每次等待都 ≤ RETRY_MAX_WAIT(5s) —— 抢位置优先",
      all(d <= ar.RETRY_MAX_WAIT + 0.001 for d in delays), f"max={max(delays):.1f}s")
check("500 负载上限：连续 8 次以上也不会变慢（仍是 ≤5s）",
      all(d <= ar.RETRY_MAX_WAIT + 0.001 for d in delays[8:]), f"{max(delays[8:]):.1f}s")

h2 = new_handler()
body400bad = '{"error":{"message":"invalid request body"}}'
d400 = [h2.retry_delay(400, None, body400bad) for _ in range(40)]
check("确定性 400 也永不放弃，共 40 次", len(d400) == 40 and all(d > 0 for d in d400))

h3 = new_handler()
d429 = [h3.retry_delay(429, None, '{"error":{"message":"too many requests"}}') for _ in range(20)]
check("429 永不放弃", len(d429) == 20 and all(d > 0 for d in d429))

h3b = new_handler()
d429ra = [h3b.retry_delay(429, {"Retry-After": "30"}, "rate limited") for _ in range(3)]
check("429 带 Retry-After 仍尊重服务端（不受 5s 上限约束）",
      all(d == 30.0 for d in d429ra), f"{d429ra}")

h4 = new_handler()
d408 = [h4.retry_delay(408, None, "timeout") for _ in range(20)]
check("408 永不放弃", len(d408) == 20 and all(d > 0 for d in d408))

h5 = new_handler()
dnet = [h5.retry_delay(0, None, "connection reset") for _ in range(20)]
check("网络错误 永不放弃", len(dnet) == 20 and all(d > 0 for d in dnet))

h6 = new_handler()
h6.retry_delay(500, None, "A")
h6.retry_delay(500, None, "A")
check("同一错误计数累加", h6._consec_err_count == 2, f"{h6._consec_err_count}")
h6.retry_delay(500, None, "B")
check("错误体一变 → 计数重置为 1", h6._consec_err_count == 1, f"{h6._consec_err_count}")

# ---- parse_billing / mask_key（--check-billing）----
check("parse_billing: 100 额度 + 0 用量",
      ar.parse_billing('{"hard_limit_usd":100,"soft_limit_usd":100}', '{"total_usage":0}') == (100.0, 0.0))
check("parse_billing: total_usage 单位是分（1234 → $12.34）",
      ar.parse_billing('{"hard_limit_usd":10}', '{"total_usage":1234}') == (10.0, 12.34))
check("parse_billing: 无 hard_limit 时回退 soft_limit",
      ar.parse_billing('{"soft_limit_usd":50}', '{"total_usage":0}') == (50.0, 0.0))
check("parse_billing: usage 缺失 → used=None（不高估余额）",
      ar.parse_billing('{"hard_limit_usd":10}', '') == (10.0, None))
check("parse_billing: 垃圾数据 → None", ar.parse_billing('not json', '') is None)
check("mask_key: 不泄露完整 Key", ar.mask_key("sk-abcdefghijklmnop") == "sk-abcd...mnop",
      ar.mask_key("sk-abcdefghijklmnop"))

# ---- Key 数组写法（一次性能买很多个）----
check("parse_key_array: JSON 数组", ar.parse_key_array('["k1","k2"]') == ["k1", "k2"])
check("parse_key_array: 单引号/空格数组", ar.parse_key_array("[ 'a' , 'b' ]") == ["a", "b"])
check("parse_key_array: 去重", ar.parse_key_array('["a","a","b"]') == ["a", "b"])
check("parse_key_array: 逗号字符串兼容", ar.parse_key_array("k1,k2;k3") == ["k1", "k2", "k3"])
check("parse_key_array: 单个字符串", ar.parse_key_array("solo") == ["solo"])
check("parse_key_array: 空数组/空值", ar.parse_key_array("[]") == [] and ar.parse_key_array("") == [])
check("parse_key_array: 非法 JSON 退回分隔解析", ar.parse_key_array("[k1,k2]") == ["[k1", "k2]"])

# ---- 多 provider / Key 池（v1.6.0）----
check("provider any → AnyRouter", ar.PROVIDERS["any"]["base_url"] == "https://anyrouter.top/v1")
check("provider agent → AgentRouter", ar.PROVIDERS["agent"]["base_url"] == "https://agentrouter.org/v1")
check("split_key_list 去重保序", ar.split_key_list("a, b;a\nb  c") == ["a", "b", "c"])

pool = ar.KeyPool(["k1", "k2", "k3"])
check("KeyPool 初始 current", pool.current() == "k1")
check("KeyPool mark_dead 前进", pool.mark_dead("k1", "402") == "k2")
check("KeyPool 最后一个 → None", pool.mark_dead("k2") == "k3" and pool.mark_dead("k3") is None)
check("KeyPool 全用尽 is_empty", pool.is_empty() and pool.alive_count() == 0)

# Key 类型标签（常驻 / 一次性）要出现在状态行与 describe 里
pool_t = ar.KeyPool(["buy-key-long", "perm-key-long"], tags={
    "buy-key-long": "一次性", "perm-key-long": "常驻"})
check("KeyPool.tag_of", pool_t.tag_of("buy-key-long") == "一次性" and pool_t.tag_of("perm-key-long") == "常驻")
check("KeyPool.describe 带类型", pool_t.describe("buy-key-long").endswith("[一次性]"), pool_t.describe("buy-key-long"))
check("status_line 含当前 Key 的类型", "[一次性]" in pool_t.status_line(), pool_t.status_line())
pool_t.mark_dead("buy-key-long", "402")
check("切换后 status_line 变成常驻", "[常驻]" in pool_t.status_line(), pool_t.status_line())

# 清掉真实环境变量，避免干扰 build_keys 断言
import os as _os
for _k in [k for k in list(_os.environ) if k.startswith(("ANYROUTER_", "AGENTROUTER_"))]:
    _os.environ.pop(_k, None)

env = {"ANYROUTER_KEYS": "perm1,perm2", "ANYROUTER_REDEEM_KEYS": "buy1"}
A = types.SimpleNamespace(key=None, provider="any", redeem_providers=["all"])
ks, tags = ar.build_keys(A, env)
check("--redeem-key true：一次性优先", ks == ["buy1", "perm1", "perm2"] and tags["buy1"] == "一次性", f"{ks}")

A2 = types.SimpleNamespace(key=None, provider="any", redeem_providers=None)
ks2, _ = ar.build_keys(A2, env)
check("不写 --redeem-key：只用常驻 Key", ks2 == ["perm1", "perm2"], f"{ks2}")

A3 = types.SimpleNamespace(key="x1,x2", provider="any", redeem_providers=["all"])
ks3, _ = ar.build_keys(A3, env)
check("--key 优先级最高（忽略 .env）", ks3 == ["x1", "x2"], f"{ks3}")

A4 = types.SimpleNamespace(key=None, provider="agent", redeem_providers=["all"])
ks4, _ = ar.build_keys(A4, {"AGENTROUTER_KEYS": "big,small", "AGENTROUTER_REDEEM_KEYS": '["buyA","buyB"]'})
check("agent 读自己的 Key 组（redeem 数组）", ks4 == ["buyA", "buyB", "big", "small"], f"{ks4}")

# ---- --redeem-key 按 provider 生效（关键：不能牵连另一家）----
check("parse_redeem_flag: any/agent", ar.parse_redeem_flag("any") == "any" and ar.parse_redeem_flag("AGENT") == "agent")
check("parse_redeem_flag: true→all / false→none",
      ar.parse_redeem_flag("true") == "all" and ar.parse_redeem_flag("false") == "none")
try:
    ar.parse_redeem_flag("bogus")
    _bad_ok = False
except Exception:
    _bad_ok = True
check("parse_redeem_flag: 非法值报错", _bad_ok)

env_both = {
    "ANYROUTER_KEYS": "anyperm", "ANYROUTER_REDEEM_KEYS": "anybuy",
    "AGENTROUTER_KEYS": "agentperm", "AGENTROUTER_REDEEM_KEYS": "agentbuy",
}
AR = types.SimpleNamespace(key=None, provider="any", redeem_providers=["any"])
check("redeem_enabled_for: any=True / agent=False",
      ar.redeem_enabled_for(AR, "any") and not ar.redeem_enabled_for(AR, "agent"))
ka, _ = ar.build_keys(AR, env_both, provider_id="any")
kg, _ = ar.build_keys(AR, env_both, provider_id="agent")
check("--redeem-key any: AnyRouter 一次性优先", ka == ["anybuy", "anyperm"], f"{ka}")
check("--redeem-key any: AgentRouter 不受影响（不碰一次性）", kg == ["agentperm"], f"{kg}")

AR2 = types.SimpleNamespace(key=None, provider="any", redeem_providers=["any", "agent"])
kg2, _ = ar.build_keys(AR2, env_both, provider_id="agent")
check("--redeem-key any --redeem-key agent: 两家都启用",
      kg2 == ["agentbuy", "agentperm"], f"{kg2}")

check("base_url 随 provider",
      ar.resolve_base_url(types.SimpleNamespace(base_url=None, provider="agent"), {}) ==
      "https://agentrouter.org/v1")
check("base_url 可被 .env 覆盖",
      ar.resolve_base_url(types.SimpleNamespace(base_url=None, provider="any"),
                          {"ANYROUTER_BASE_URL": "https://x.test/v1"}) == "https://x.test/v1")
check("--base-url 最优先",
      ar.resolve_base_url(types.SimpleNamespace(base_url="https://y.test/v1/", provider="agent"), {}) ==
      "https://y.test/v1")
check("str2bool 兼容 true/false/1/0",
      ar.str2bool("true") is True and ar.str2bool("FALSE") is False
      and ar.str2bool(1) is True and ar.str2bool("0") is False)

# ---- 激进节奏：--interval 0.3 不被 1s 下限抬回去 ----
_saved = (ar.PROXY["interval"], ar.PROXY["jitter"])
ar.PROXY["interval"], ar.PROXY["jitter"] = 0.3, 0.1
_fast = [new_handler().retry_delay(500, None, f"fast{i}") for i in range(20)]
check("--interval 0.3 生效（下限 MIN_RETRY_WAIT=0.3）",
      all(ar.MIN_RETRY_WAIT - 0.001 <= d <= 0.41 for d in _fast),
      f"min={min(_fast):.2f}s max={max(_fast):.2f}s")
ar.PROXY["interval"], ar.PROXY["jitter"] = _saved

# ---- 间隔区间展示 / --min-interval 覆盖 ----
_lo, _hi = ar.effective_wait_range(0.3, 0.1)
check("effective_wait_range: 0.3±0.1", abs(_lo - 0.3) < 1e-6 and abs(_hi - 0.4) < 1e-6,
      f"{_lo:.3f}~{_hi:.3f}")
_lo2, _hi2 = ar.effective_wait_range(0.1, 0.05)
check("effective_wait_range: 低于下限时报告真实下限",
      abs(_lo2 - ar.MIN_RETRY_WAIT) < 1e-6 and abs(_hi2 - ar.MIN_RETRY_WAIT) < 1e-6,
      f"{_lo2:.3f}~{_hi2:.3f}")

_saved_min = ar.MIN_RETRY_WAIT
try:
    ar.MIN_RETRY_WAIT = 0.05           # 模拟 --min-interval 0.05
    _very_fast = [ar.jittered_wait(0.1, 0.05) for _ in range(30)]
    check("--min-interval 0.05 生效（0.05~0.15s）",
          all(0.049 <= d <= 0.151 for d in _very_fast),
          f"min={min(_very_fast):.3f}s max={max(_very_fast):.3f}s")
finally:
    ar.MIN_RETRY_WAIT = _saved_min

# ---- model 分流（--router）----
R = ar.parse_model_routes({"gpt-6.1-sol": "any", "gpt-6-astra": "agent", "ANYROUTER_KEYS": "sk-x"})
check("parse_model_routes 一行一个", R == {"gpt-6.1-sol": "any", "gpt-6-astra": "agent"}, f"{R}")
R2 = ar.parse_model_routes({"MODEL_ROUTES": "m1=any,m2=agent"})
check("parse_model_routes 紧凑写法", R2 == {"m1": "any", "m2": "agent"}, f"{R2}")
check("parse_model_routes 忽略非法 provider", ar.parse_model_routes({"x-model": "garbage"}) == {})

AA = types.SimpleNamespace(key=None, provider="any", redeem_providers=["any"],
                           base_url=None, router=True)
env2 = {"ANYROUTER_KEYS": "anykey", "ANYROUTER_REDEEM_KEYS": "buykey",
        "AGENTROUTER_KEYS": "agentk1,agentk2", "AGENTROUTER_REDEEM_KEYS": "agentbuy",
        "gpt-6-astra": "agent"}
st = ar.build_router(AA, env2)
check("build_router 开启分流", st["enabled"] and st["routes"] == {"gpt-6-astra": "agent"})
check("build_router：只有 any 池含一次性 Key，agent 池不含",
      st["pools"]["any"].keys == ["buykey", "anykey"]
      and st["pools"]["agent"].keys == ["agentk1", "agentk2"],
      f"{ {k: v.keys for k, v in st['pools'].items()} }")
check("build_router 各自 base_url",
      st["base_urls"]["any"] == "https://anyrouter.top/v1"
      and st["base_urls"]["agent"] == "https://agentrouter.org/v1")

ar.ROUTER.update(st)
hp = ar.ProxyHandler.__new__(ar.ProxyHandler)
check("select_provider: 命中映射 → agent", hp.select_provider("gpt-6-astra") == ("agent", True))
check("select_provider: 未命中 → 默认 any", hp.select_provider("gpt-other") == ("any", False))
check("select_provider: 未命中时 base_url 也跟着切", hp.base_url == "https://anyrouter.top/v1")
ar.ROUTER["enabled"] = False
check("--router false 时忽略映射", hp.select_provider("gpt-6-astra") == ("any", False))
ar.ROUTER["enabled"] = True

# ---- 401/403 分类：Key 失效 vs 客户端被拒（不能把 Key 池误判死）----
_A = types.SimpleNamespace(provider="agent", user_agent=None, base_url=None)
check("is_key_level_error: 401 无效令牌 → True",
      ar.is_key_level_error(401, '{"error":{"message":"无效的令牌"}}') is True)
check("is_key_level_error: 402 余额不足 → True",
      ar.is_key_level_error(402, '{"error":{"message":"insufficient quota"}}') is True)
check("is_key_level_error: 401 unauthorized client → False（不算 Key 问题）",
      ar.is_key_level_error(401, '{"error":"unauthorized client detected, contact support"}') is False)
check("is_key_level_error: 403 forbidden → False",
      ar.is_key_level_error(403, '{"error":"forbidden by region"}') is False)
check("is_key_level_error: 400 → False", ar.is_key_level_error(400, "bad request") is False)

check("resolve_user_agent: 默认透传客户端 UA",
      ar.resolve_user_agent(_A, {}, provider_id="agent") == ar.UA_FORWARD,
      ar.resolve_user_agent(_A, {}, provider_id="agent"))
check("resolve_user_agent: .env 可固定 UA",
      ar.resolve_user_agent(_A, {"AGENTROUTER_USER_AGENT": "my-ua/1.0"}, provider_id="agent") == "my-ua/1.0")
check("resolve_user_agent: 写 forward/auto 仍为透传",
      ar.resolve_user_agent(_A, {"AGENTROUTER_USER_AGENT": "forward"}, provider_id="agent") == ar.UA_FORWARD
      and ar.resolve_user_agent(_A, {"AGENTROUTER_USER_AGENT": "auto"}, provider_id="agent") == ar.UA_FORWARD)
check("fallback_user_agent: 两个 provider 都模仿 Codex UA",
      ar.fallback_user_agent("agent") == ar.CODEX_UA and ar.fallback_user_agent("any") == ar.CODEX_UA,
      ar.CODEX_UA)
check("CODEX_UA 前缀正确（AgentRouter 白名单）", ar.CODEX_UA.startswith("codex_cli_rs/"))

# _effective_user_agent：默认透传，固定值优先，无 UA 时兜底
hh = ar.ProxyHandler.__new__(ar.ProxyHandler)
hh.provider_id = "agent"
hh.user_agent = ar.UA_FORWARD
hh.headers = {"User-Agent": "codex_cli_rs/0.60.0"}
check("UA 默认透传客户端（codex_cli_rs）", hh._effective_user_agent() == "codex_cli_rs/0.60.0")
hh.headers = {}
check("客户端无 UA → 用兜底 UA（Codex UA）", hh._effective_user_agent() == ar.CODEX_UA)
hh.user_agent = "my-fixed/1.0"
check("固定 UA 优先于透传", hh._effective_user_agent() == "my-fixed/1.0")

# ---- 关键回归：旧版"连续 8 次就原样返回 500"的代码必须已消失 ----
check("源码中已不存在“连续 N 次就返回给 Codex”的放弃逻辑",
      "_should_stop_retrying" not in open("anyroute_squeeze.py", encoding="utf-8").read()
      and "判定为确定性失败" not in open("anyroute_squeeze.py", encoding="utf-8").read())

print("\nOVERALL:", "PASS" if not ok else "FAIL")
sys.exit(1 if ok else 0)
