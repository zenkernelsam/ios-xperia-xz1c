# Handover / 交接文档

> 用途：让一个**全新的 AI 助手**（或人类）快速恢复本项目上下文，继续开发 / 调试。
> 阅读顺序：先看「一、项目概览」，再看「五、踩坑记录」和「六、错误速查表」。

---

## 一、项目概览

这是一个「本地代理自动重试」工具集，解决 **LLM 中转站高峰期挤不进去** 的问题。

核心思路：在本地 `127.0.0.1` 起一个代理，把 Codex / Piebald 等客户端的
OpenAI **Responses API** 请求转发给上游中转站；遇到限流/高负载错误时，
**自动带随机间隔重试同一个请求**，直到成功，再把流式(SSE)响应透传给客户端。
这样客户端（Codex/Piebald）全程无感，不用手动点重试，也不会中途停止对话。

### 文件清单

| 文件 | 状态 | 说明 |
|------|------|------|
| `anyroute_squeeze.py` | ✅ **v1.5.2** | Codex+AnyRouter 版。v1.5.2：**400 也兜住重试**（与 500 同待遇，渠道异常的 400 不再透传给 Codex 终止对话；连续 8 次相同错误才判确定性并返回，防死循环）。整夜无人值守可用。**其余部分不要动**（用户明确要求） |
| `openrouter_squeeze.py` | ✅ **v1.2.0** | OpenRouter 版。针对 Piebald 无人值守完成三轮大修：① Piebald 10054 断连（踩坑 #9-#18）② 兜住 OpenRouter 式 400 `Provider returned error` 自动重试 ③ `--no-thinking` 根治 DeepSeek 思考模式多轮 400 + 端口自动回退（Hyper-V/WinNAT 保留段）。默认模型 `z-ai/glm-5.3-flash` |
| `mock_upstream.py` | 测试用 | 模拟上游：前 N 次返回 500 限流，之后返回 200 SSE。用于本地测试重试逻辑（已加 Content-Length 定界防 close 竞态） |
| `smoke_test.py` | 测试用 | 裸 socket 冒烟测试：起 mock+代理，验证两种流模式（default / --buffer-stream）。**每次改完脚本必须跑** |
| `test_v120.py` | 测试用 | v1.2.0 专项回归：① OpenRouter 式 400 必须被兜住重试不透传 ② `--no-thinking` 注入生效 ③ 端口回退 |

### 两个脚本对比（关键差异）

| 项 | AnyRouter 版 | OpenRouter 版 |
|----|-------------|--------------|
| 上游 | `https://anyrouter.top/v1` | `https://openrouter.ai/api/v1` |
| 默认端口 | 18180 | **18181** |
| 限流特征 | HTTP 500 + `get_channel_failed` / "负载达到上限" | HTTP 429 + `rate-limited` / `shared_pool` / `Provider returned error` |
| Key 读取 | 读 `~/.codex/auth.json` | `--key` / `OPENROUTER_API_KEY` / `openrouter_key.txt` / `auth.json`；**proxy 模式优先透传客户端 header** |
| 客户端识别 | 无（硬编码"Codex"） | 有 `client_label()`：按 User-Agent 识别 Piebald / Codex |
| 双斜杠修复 | 无 | 有（`re.sub(r"/{2,}", "/", rest)`） |

**独立性要求**：两个脚本完全独立，不共享代码/配置，不合并成通用脚本（用户明确要求，认为会不稳定/不兼容）。

---

## 二、核心架构（两脚本同构）

```
Codex / Piebald ──▶ 本地代理 127.0.0.1:<port> ──▶ 上游中转站
                   │  (读取客户端 body)          │
                   │  遇到限流 → 带抖动重试      │
                   │  直到成功 → 透传 SSE        │
                   └─────────────────────────────┘
```

关键组件：
- `ProxyHandler`（继承 `BaseHTTPRequestHandler`，`ThreadingHTTPServer` 多线程）
- 三种流式处理模式（见下）
- `RETRY_LOCK`：全局锁，**同时只有 1 个请求在打上游**（防并发轰炸触发风控）
- `stream_timeout = 600s`：流式读取的长超时（高峰时上游推理停顿 >20s，短超时会截断流）
- `classify(status, body)`：把上游响应归类为 `success / capacity / retry / fatal`

---

## 三、三种流式处理模式（v1.2.0 起默认模式已改）

| 模式 | 参数 | 行为 | 适用 |
|------|------|------|------|
| **先发响应头+静默重试**（**v1.2.0 默认**） | 无 | 一收到请求立即发 200+SSE 响应头并 flush 吊住 TCP，重试期间零事件字节静默；成功后透传真实流 | ✅ **Piebald/Codex 通吃**。Piebald 的 HTTP transport 等不到响应头会自己断连重试 10 次后终止对话（10054），此模式根治；不发心跳（坑 #2 仍成立） |
| 先重试、成功后才发头（旧默认） | - | 重试期间不发任何字节，上游成功后才发头+透传流 | ⚠️ 只适合 Codex（能无限"正在思考"）；对 Piebald 是 10054 根源之一，已弃用 |
| 缓冲完整流 | `--buffer-stream` | 完整读完上游流（截断则整次重试），再一次性发 | 备用。完成前客户端零字节（对 Piebald 不友好），一般不用 |
| 提前发头+心跳 | `--early-headers` | 一收到请求就发 200 头 + 周期性 `: keepalive` 注释 | ❌ 心跳会触发部分客户端 SSE idle timeout，仅实验 |

---

## 四、当前进度（截至本 commit）

- ✅ **OpenRouter 版 v1.2.0**（2026-08-24）：
  - 兜住 OpenRouter 式 HTTP 400「Provider returned error」（上游渠道临时故障打包成 400），
    classify 改为按错误体特征判定 → 自动重试，不再透传给 Piebald 终止对话
  - `--no-thinking`：注入 `{"reasoning":{"effort":"none"}}` 关思考模式，
    根治 DeepSeek 思考模式多轮确定性 400（`reasoning_text must be passed back`，
    Piebald 不会回传 reasoning_text，此类错误重试无效只能预防）
  - 端口自动回退：Windows Hyper-V/WinNAT 动态保留段会吞掉 18181（bind 报 10013），
    自动换候选端口并醒目提示改 base_url
  - 默认模型改为 `z-ai/glm-5.3-flash`（proxy 模式下实际由客户端请求体决定）
- ✅ Piebald 10054 断连修复链（v1.1.x，踩坑 #9-#18）：UTF-8 日志 / 发头即 flush /
  EXCL 单实例绑定 / graceful close / backlog 128 / 有界上游超时
- ✅ 回归测试双套件：`python smoke_test.py`（default+buffer-stream）、
  `python test_v120.py`（400兜底/no-thinking/端口回退）——**每次改动后必跑**
- 🚧 待办：真机长时间无人值守观察；偶发网络层 RST 与本机 TUN/VPN 相关（踩坑 #19）

---

## 五、踩坑记录（⚠️ 极其重要，勿重蹈覆辙）

1. **不要伪造 SSE 事件**：早期版本提前发假的 `response.created` 吊住连接，
   导致 Codex 报 `error decoding response body`。已放弃。
2. **不要提前发响应头**：提前发 200 + `: keepalive` 心跳注释，导致
   `idle timeout waiting for SSE`。心跳注释**不重置** Codex 的 SSE idle 计时器。
3. **流式读取不能用短超时**：20s 超时会切断上游长推理（reasoning=high 可达 80s+），
   导致截断流 → `error decoding response body` / `stream closed before response.completed`。
   已改为 600s。
4. **转发时要保留上游响应头**：早期只转发 Content-Type，丢掉 Content-Encoding
   会解码失败。现在转发全部头（剥离 hop-by-hop + Server/Date 防重复）。
5. **双斜杠导致 404**：Piebald 的 base_url 带末尾 `/`，拼 `/responses` 变成
   `//responses` → 404。已加连续斜杠折叠。
6. **模型名不要乱改**：AnyRouter 的 `gpt-5.6-sol` 必须用**裸名**；`openai/gpt-5.6-sol`
   是 BYOK 死通道（永远满载）。代理应**原样透传模型名**，绝不改写。
7. **改 config.toml 后必须完全退出并重启客户端**：Codex 有 provider 快照缓存。
8. **Windows 上客户端断连会刷 traceback**：`ConnectionAbortedError(10053)` /
   `ConnectionResetError(10054)` 需安静处理 + 每个响应后主动 `Connection: close`。
9. **中文 Windows + 日志重定向 = GBK 编码炸线程（v1.1.0 修复）**：stdout 被重定向到
   文件/管道时 Python 退回 GBK，日志里的 `✅/⛔/⚠️` 触发 `UnicodeEncodeError`
   → 整个请求处理线程崩 → 客户端 10054。已强制 stdout/stderr UTF-8
   （`reconfigure(encoding="utf-8", errors="replace")`）。**任何新脚本都要带这一条**。
10. **`end_headers()` 不 flush（v1.1.0 修复）**：响应头只是写进 wfile 内存缓冲区，
    重试期间零字节静默时头永远不会真正发出 → Piebald 等不到响应 → 传输层重试 10 次 → 10054。
    发头后必须立即 `wfile.flush()`。这就是「先发头吊连接」模式必须配套的细节。
11. **Piebald 与 Codex 对"静默等待"耐受度完全不同**：Codex 能等几分钟"正在思考"；
    **Piebald 的 HTTP transport 只给很短时间**，等不到响应头就自己断连并内部重试
    （错误样式：`HTTP transport failed ... os error 10054 (Retried 10 times)`）。
    所以 OpenRouter 版默认流模式改为**先发 200+SSE 响应头、零事件字节静默重试**
    （不发心跳注释——HANDOVER #2 的坑依然成立）。Codex 也兼容此模式。
12. **全局重试锁可被单请求霸占 600s**：原版把 stream_timeout(600s) 套在拿响应头上，
    上游一黑洞其他对话全部饿死。新增 `--upstream-timeout`（默认45s）：只管"挤进去"
    阶段（拿到上游响应头之前），拿到头之后仍用 600s 慢慢读流。
13. **Windows 双开陷阱（v1.1.0 修复）**：`allow_reuse_address=True` 在 Linux 是防
    TIME_WAIT 的常规操作，但 **Windows 上 SO_REUSEADDR 允许两个进程同时 bind 同一端口**，
    新连接被随机分发给新旧实例 → 时好时坏的 10054。已改为：Windows 独占绑定
    （REUSEADDR 关 + `SO_EXCLUSIVEADDRUSE`），非 Windows 保持 REUSEADDR。
14. **Windows close 竞态会丢尾部字节 / 发 RST（v1.1.0 修复）**：写完响应直接 close，
    内核可能在数据还在路上时就发 RST（客户端表现为 10054 + body 缺失/截断）。
    已在所有响应路径加 `_graceful_close()`：`shutdown(SHUT_WR)` 让 FIN 排队在数据后面。
15. **listen backlog 默认只有 5**：多对话突发连接会溢出被 RST。已调到 128
    （`request_queue_size`）。
16. **大编辑后必须跑冒烟测试（v1.1.1 血泪教训）**：某次编辑重构 `_retry_then_stream`
    时把 `_buffer_and_stream` 整个方法误删了（方法体还在但名字变成了另一个方法），
    `--buffer-stream` 模式一收到请求就 `AttributeError` → 给 Piebald 写 500 → 10054。
    `smoke_test.py` 已扩展为 default + buffer-stream 双场景，**改完必跑**：
    `python smoke_test.py` 输出 `OVERALL: PASS` 才能交付。
17. **"挤进去"短超时不能污染读流阶段（v1.1.1 修复）**：`upstream_open_bounded` 用
    upstream_timeout(45s) 开 urlopen 防锁霸占，但 urllib 的 timeout 是套在整个
    socket 生命周期上的——不处理的话读流阶段也只剩 45s，高峰推理停顿 >45s 会被切断。
    修复：拿到响应头后 `resp.fp.raw._sock.settimeout(stream_timeout)` 恢复长超时。
18. **Windows 上 REUSEADDR 与 EXCLUSIVEADDRUSE 不能同时设置**（setsockopt 直接 10022），
    只能二选一。实测结论（本机）：
    - 仅 EXCL（无 REUSEADDR）：TIME_WAIT 下重启 **不受影响**，且能挡住仅 REUSEADDR 的
      旧实例双开（第二个进程 bind 报 10048）→ v1.1.x 的绑定配置就是最优解，不要动。
19. **OpenRouter 会把上游渠道临时故障打包成 HTTP 400**（v1.2.0 修复）：
    `{"error":{"message":"Provider returned error","code":400,"metadata":{"raw":"ERROR",
    "provider_name":"Stealth",...}}}` —— 本质是渠道临时挂了，重试就能过。
    若按通用语义把所有 4xx 判 fatal，这类错误会直接透传给 Piebald → 对话终止、
    破坏无人值守。classify 现在对带临时故障特征的错误体（provider returned error /
    temporarily / upstream / busy 等）一律判 capacity 自动重试。
20. **DeepSeek 思考模式多轮对话是确定性 400**（v1.2.0 提供 `--no-thinking` 规避）：
    思考模式默认开启且 effort=high；多轮时客户端必须把上一轮 `reasoning_text`
    原样回传，Piebald 目前不会回传 → 每轮必报
    `The reasoning_text in the thinking mode must be passed back to the API`。
    这类错误**重试一万次也不会成功**（不是网络问题），只能预防：
    启动代理加 `--no-thinking` 注入 `reasoning.effort=none` 让模型不产生思维链。
    （代价：看不到思考过程。）官方文档：api-docs.deepseek.com/guides/thinking_mode
21. **Windows Hyper-V/WinNAT 动态保留端口段会吞掉常用端口**（v1.2.0 加自动回退）：
    实测 18179–18278 等多个段被系统保留（且随重启漂移），bind 直接报 10013
    「以一种访问权限不允许的方式做了一个访问套接字的尝试」——不是端口被占用！
    查看：`netsh interface ipv4 show excludedportrange protocol=tcp`；
    释放：管理员运行 `net stop winnat && net start winnat`；脚本已自动换候选端口。
22. **(anyroute v1.5.2) 400 也可能是暂时性错误，必须兜住**：Codex 遇到上游 400 会
    `stream disconnected before completion` 直接停止对话。实测 Codex+AnyRouter 高峰期
    400 与 500 `get_channel_failed` 交错出现（同一 key 同一请求）→ 400 同样是渠道
    暂时性故障，不能当 fatal 透传。classify 改为：仅 401/402/403/404 fatal，
    其余 4xx 与 500 同待遇重试。
23. **(anyroute v1.5.2) 兜住 400 必须配"确定性错误防死循环"**：如果 400 是请求体
    格式错误等确定性错误，无限重试会永远刷上游。对策：同一错误（状态码+错误体）
    连续出现 8 次（`DETERMINISTIC_ERR_LIMIT`）才判确定性、原样返回。
    网络层偶发 RST 不影响此计数（那是网络错误分支，不走 HTTPError）。

---

## 六、错误速查表

| 错误信息 | 原因 | 解法 |
|----------|------|------|
| `error decoding response body` | 上游流被截断 / 转发丢头 / 伪造事件 | 用 `--buffer-stream`；`--debug-headers` 看上游头 |
| `idle timeout waiting for SSE` | 提前发头但无真实事件 | 用默认模式（不要 `--early-headers`） |
| `stream closed before response.completed` | 上游 Content-Length 声明但中途断 | `--buffer-stream`（自动整次重试） |
| `正在重新连接 1/5…5/5`（WebSocket） | Codex 优先试 WebSocket，代理不支持 | config 加 `supports_websockets = false` |
| HTTP 429（OpenRouter） | 上游 provider 共享池限流 | 代理自动重试（`classify` 判为 capacity） |
| HTTP 500 `get_channel_failed`（AnyRouter） | 所有渠道满载 | 代理自动重试 |
| HTTP 401/403/402 | Key 无效 / 余额不足 | 立即停止（fatal），不白刷 |
| HTTP 404 `/api/v1//responses`（双斜杠） | 客户端 base_url 末尾斜杠叠加 | 已修复（斜杠折叠） |
| `IncompleteRead (N bytes read)` | 上游提前关闭 | `--buffer-stream` 自动重试 |
| Codex `stream disconnected before completion`（anyroute 代理日志有 `⛔ 不可重试错误 400`） | 上游渠道暂时性故障被打包成 400，v1.5.1 会透传 → Codex 停止对话（踩坑 #22） | 升级 **v1.5.2**：400 已与 500 同待遇兜住重试；连续 8 次相同错误才原样返回（防死循环，踩坑 #23） |
| Piebald `HTTP transport failed ... os error 10054 ... [Retried 10 times]` | 见踩坑 #9-#18：旧版"成功后才发头"+头未 flush / 日志 GBK 炸线程 / 双开旧实例 / close 竞态 RST / 某次编辑误删 `_buffer_and_stream` 导致 `--buffer-stream` 全崩 | 升级 **v1.2.0** 且**启动命令不要带 `--buffer-stream`**（默认模式已通吃）；重启前确认旧进程已退出 |
| Piebald `HTTP error 400 ... Provider returned error ... provider_name: Stealth` | 上游渠道临时故障被 OpenRouter 打包成 400（踩坑 #19） | v1.2.0 已兜住自动重试，无需干预；若仍出现说明是持续故障，换模型或稍后再试 |
| DeepSeek `The reasoning_text in the thinking mode must be passed back to the API`（HTTP 400） | 思考模式多轮对话要求回传思维链，Piebald 不回传（踩坑 #20） | 启动代理加 `--no-thinking`（确定性错误，重试无效） |
| 代理启动报 `10013 以一种访问权限不允许的方式做了一个访问套接字的尝试` | 端口落入 Windows Hyper-V/WinNAT 动态保留段（踩坑 #21），不是被占用 | v1.2.0 自动回退候选端口并提示；或管理员 `net stop winnat && net start winnat` |
| Piebald `tcp connect error ... os error 10061` | **目标端口上没有任何进程在监听**（代理没启动/已关闭/端口已回退），不是脚本 bug | 先启动代理，看横幅「本地监听」实际端口并确认 base_url 一致 |
| `'gbk' codec can't encode character '\u2705'` | 中文 Windows 下 stdout 重定向到文件后用 GBK 编码日志 | 已修复（强制 UTF-8）；新脚本记得带同样的 reconfigure |

---

## 七、OpenRouter 脚本 debug 重点（下一步）

用户即将在 **Windows + Piebald** 上实测 OpenRouter 版，重点观察：

1. **Piebald 的 User-Agent 是什么**：`client_label()` 目前按 UA 含 `piebald` 判断。
   若日志仍显示"Codex"，说明 Piebald 的 UA 不含该词，需 `--debug-headers`（或临时打印
   `self.headers`）确认真实 UA 再补判断。
2. **429 限流是否被正确识别并重试**：观察日志是否出现
   `尝试 #N: HTTP 429 · ... rate-limited ... → 等待后自动重试`。
3. **模型名透传**：Piebald 请求的 `model` 字段应原样透传，不要改写。
4. **双斜杠修复是否生效**：不再出现 `//responses` 的 404。
5. **截断流**：若出现 `stream closed before response.completed`，推荐 `--buffer-stream`。

### Windows 上启动 OpenRouter 版（v1.2.0）

```bat
cd C:\路径\anyrouter-squeeze
python openrouter_squeeze.py --mode proxy --no-thinking --log-file openrouter.log
```

- 默认模式已是「先发响应头+静默重试」，Piebald/Codex 通吃，**不要加** `--buffer-stream`
  （缓冲模式下重试期间 Piebald 收不到任何字节，长时间排队仍可能超时）。
- `--no-thinking`：关思考模式（推荐）。若走 DeepSeek 且 Piebald 不回传 reasoning_text，
  不加必报确定性 400；代价是看不到思维链。
- `--upstream-timeout 45`：挤进去阶段单次请求超时（防单请求霸占全局锁饿死其他对话）。

**启动后必须确认两件事：**
```bat
:: 1) 横幅显示 v1.2.0
:: 2) 横幅「本地监听」的端口 —— 若 18181 被系统保留段吞掉会自动回退（如 18500），
::    必须把 Piebald 里 provider 的 base_url 改成横幅提示的端口！
```

**⚠️ 重启新版前必须确认旧进程已退出**（Windows 双开旧实例 = 间歇 10054 的来源之一）：

```bat
netstat -ano | findstr :18181
:: 有输出就按 PID 杀掉
taskkill /F /PID <pid>
```

### 回归测试（改完代码必跑）

```bash
python smoke_test.py    # 双场景（default + --buffer-stream）
python test_v120.py     # v1.2.0 专项（400兜底 / --no-thinking / 端口回退）
# 两个都输出 OVERALL: PASS 才可交付
```

### 语法检查
```bash
python3 -m py_compile openrouter_squeeze.py && echo "语法 OK"
```

---

## 八、测试手法

`mock_upstream.py` 可模拟上游：
```bash
python3 mock_upstream.py <端口> <失败次数>
# 例：前 2 次返回 500 限流，之后返回 200 SSE
python3 mock_upstream.py 18200 2
```
然后让代理指向它：
```bash
python3 openrouter_squeeze.py --mode proxy --port 18199 --base-url http://127.0.0.1:18200/api/v1 --interval 0.3
```
用 `curl` 或裸 socket 验证流完整性（重点看终结块 `0\r\n\r\n` 后无多余字节）。

---

## 九、Git 约定

- 仓库根：`~/Desktop/Patch`
- 脚本目录：`anyrouter-squeeze/`
- 提交信息用英文，描述清楚（如 `Fix OpenRouter squeeze: collapse double-slash path & detect Piebald client`）
- 不要把 `run.log` / `*.log` / `.DS_Store` 等提交（已在 .gitignore）
