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
| `anyroute_squeeze.py` | ✅ 稳定 v1.5.1 | AnyRouter 版，已验证整夜无人值守可用。**不要动它**（用户明确要求） |
| `openrouter_squeeze.py` | 🚧 开发中 v1.0.1 | OpenRouter 版，新脚本，**待 debug**（见第七节） |
| `mock_upstream.py` | 测试用 | 模拟上游：前 N 次返回 500 限流，之后返回 200 SSE。用于本地测试重试逻辑 |
| `README.md` | 仅覆盖 AnyRouter 版 | 用法文档，缺 OpenRouter 版说明 |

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

## 三、三种流式处理模式

| 模式 | 参数 | 行为 | 结论 |
|------|------|------|------|
| **先重试、成功后才发头**（默认） | 无 | 重试期间**不发任何字节**，上游成功后才发响应头+透传流 | ✅ **最稳**，Codex 显示"正在思考"，无 SSE idle 超时 |
| 缓冲完整流 | `--buffer-stream` | 完整读完上游流（截断则整次重试），再一次性发 | ✅ 次稳，防止上游中途截断；但完成前客户端看不到输出 |
| 提前发头+心跳 | `--early-headers` | 一收到请求就发 200 头 + 周期性 `: keepalive` 注释 | ❌ 会触发 `idle timeout waiting for SSE`（心跳注释不重置 SSE idle 计时器） |

**结论**：默认模式 + `--buffer-stream` 是实战验证过的推荐组合。

---

## 四、当前进度（截至本 commit）

- ✅ AnyRouter 版 v1.5.1：整夜无人值守实测通过（2026-08-14），核心目标达成
- ✅ OpenRouter 版 v1.0.1 已建好，语法检查通过
- ✅ OpenRouter 版已加：key 透传、双斜杠修复、Piebald/Codex 客户端识别
- 🚧 **待办**：OpenRouter 版 + Piebald 实测 debug（用户接下来要做的）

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

### Windows 上启动 OpenRouter 版

```bat
cd C:\路径\anyrouter-squeeze
python openrouter_squeeze.py --mode proxy --buffer-stream --debug-headers --log-file openrouter.log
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
