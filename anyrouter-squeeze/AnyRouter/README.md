# AnyRouter 自动"挤"进去工具

解决 AnyRouter 中转站在 `gpt-5.6-sol` 高峰期提示
"We're currently experiencing high demand, which may cause temporary errors."
（实测底层是 **HTTP 500 + `code: get_channel_failed`，提示"负载已经达到上限"**）
时，需要反复手动重试的问题。

纯 Python 标准库实现，**零第三方依赖**，macOS / Windows / Linux 系统自带 `python3` 均可运行。

---

## 跨平台说明

**同一份脚本三平台通用**，无需另写独立脚本。核心（转发/重试/流式透传）用标准库
`urllib` + `http.server`，路径通过 `os.path.expanduser("~/.codex/...")` 解析，
在 Windows 上自动指向 `C:\Users\<你>\.codex\config.toml`（正好是 Windows 版 Codex 的位置）。

| 平台 | 通知方式 | 说明 |
|------|----------|------|
| macOS | `osascript` 系统通知 + 声音 | 自动识别 |
| Windows | `winsound` 系统提示音（连响3声） | 自动识别，零依赖 |
| Linux/其它 | 终端响铃 `\a` | 自动识别 |

> Windows 上如果你想要**弹窗/toast 通知**，可自行加 PowerShell 的
> `New-BurntToastNotification`（需装 BurntToast 模块），脚本其余部分无需改动。
> 或用 `--no-notify` 关闭声音，纯看终端输出。

### Windows 使用前检查
```bat
:: 确认 python 可用
python --version
:: 运行（与 macOS 完全相同的命令）
cd C:\anyrouter-squeeze
python anyroute_squeeze.py
python anyroute_squeeze.py --mode proxy
python anyroute_squeeze.py --apply-config
```
Windows 版 Codex 的配置文件也在 `%USERPROFILE%\.codex\config.toml`，
`--apply-config` / `--restore-config` 同样有效。

---

## 原理（研究结论）

- Codex 桌面端/CLI 用 OpenAI **Responses API** 与中转站通信（两者接口完全一致，只是域名不同）：

  ```
  POST {base_url}/responses
  Header: Authorization: Bearer <你的Key>
  Body:   {"model":"gpt-5.6-sol","input":..., ...}
  ```

- 支持的中转商（`--provider`，默认 `any`）：

  | `--provider` | 中转商 | 默认 base_url |
  |---|---|---|
  | `any`（默认） | AnyRouter | `https://anyrouter.top/v1` |
  | `agent` | AgentRouter | `https://agentrouter.org/v1` |

- 高峰期 AnyRouter 返回 `HTTP 500`，错误体含 `get_channel_failed` / "负载已经达到上限"；
  你看到的英文 "high demand" 是同一错误的另一种展示。
- Key 无效/余额耗尽返回 `HTTP 401/402`：脚本会**自动换下一个 Key**（同 provider 内），
  全部 Key 都不可用才停止重试并向 Codex 报错 `all_keys_exhausted`。

### User-Agent 与"客户端被拒"（重要）

AgentRouter 会按 **User-Agent** 拦客户端（实测是**前缀白名单**），不在白名单里的 UA 会拿到：

```json
HTTP 401 {"error":{"message":"unauthorized client detected, contact support..."}}
```

实测结果：

| UA | 结果 |
|---|---|
| `codex_cli_rs/0.55.0`（Codex 自己发的） | 200 |
| `claude-cli/1.0.0`、`claude-cli/2.0.1 (external, cli)` | 200 |
| `claude-code/1.0.0`、`anthropic-sdk-python`、`OpenAI/Python`、`curl`、`Mozilla` | 401 |

所以代理的默认策略是 **透传客户端（Codex）的 UA**，不写死固定值：
上游看到的始终是真实 Codex 客户端，不会因为 UA 被改写而落到别的通道/风控桶。

| provider | 默认策略 | 客户端没带 UA 时的兜底值 |
|---|---|---|
| any（AnyRouter） | **透传客户端 UA** | `codex_cli_rs/0.167.0` |
| agent（AgentRouter） | **透传客户端 UA** | `codex_cli_rs/0.167.0` |

兜底值模仿 Codex CLI（npm `@openai/codex` 最新版 0.167.0），因为日常主力是 Codex；
AgentRouter 只按前缀判断，版本号不影响放行。

要强制固定 UA：`.env` 的 `ANYROUTER_USER_AGENT` / `AGENTROUTER_USER_AGENT`（写 `forward`/`auto` = 恢复透传），
或 `--user-agent`（仅默认 provider）。启动横幅会打每个 provider 实际使用的 UA 策略。

并且脚本会区分两类 401/403，**不会再把"客户端被拒"误报成"Key 用尽"**：

| 上游错误特征 | 处理 |
|---|---|
| `invalid api key` / `无效的令牌` / `quota` / `余额` / 402 | 真的 Key 问题 → 轮换下一个 Key |
| `unauthorized client` / `contact support` / `forbidden` / `blocked` / `region` | 客户端被拒 → **Key 池保持不变**，把上游原文原样返回给 Codex，并提示改 UA |

---

## 文件

| 文件 | 作用 |
|------|------|
| `anyroute_squeeze.py` | 主脚本（probe 探测 / proxy 自动重试代理 双模式） |
| `mock_upstream.py` | 仅供开发测试的模拟上游，正常使用无需理会 |
| `test_anyroute_400.py` | 纯逻辑单测（免网络）：Key 池、model 分流、≤5s 节奏、旧放弃逻辑回归 |
| `smoke_test_router.py` | model 分流的端到端冒烟测试（自启两个 mock 上游） |

---

## 模式一：探测 + 通知（probe，默认）

每隔几秒（默认 5s ± 2s 随机抖动，防封号/封IP）向 `/v1/responses` 发一个**最小请求**
`{"model":"gpt-5.6-sol","input":"hi","max_output_tokens":1}`。

- 一旦成功(HTTP 200) → 声音 + 系统通知「挤进去了」，默认退出。
- `--monitor` 可改为成功后继续监控。

```bash
cd ~/anyrouter-squeeze
python3 anyroute_squeeze.py                 # 默认 probe 模式
python3 anyroute_squeeze.py --monitor       # 成功后继续监控
python3 anyroute_squeeze.py --interval 3    # 调快/调慢重试节奏
```

> 注意：探测成功说明"此刻"有空位，但你切到 Codex 时负载可能又满了（竞态）。
> 想彻底免手动重试，用**模式二**。

---

## 模式二：自动重试代理（proxy，根治手动重试）

在本机 `127.0.0.1:18180` 起一个本地代理，把 Codex 的请求转发给 AnyRouter；
遇到负载上限(500 `get_channel_failed`) / 429 / 5xx 时，**自动带抖动间隔重发同一个请求**，
直到成功再把流式(SSE)响应透传回 Codex。你完全不用手动点重试。

### 工作原理（默认：先重试、成功后才发头 —— 第一版行为，最稳）

经过多次实测，Codex 对两种策略的反应是：

| 策略 | Codex 反应 |
|------|-----------|
| 成功前**不发任何东西**（第一版） | 显示"正在思考"，等待 HTTP 响应，**能坚持很久** ✅ |
| 提前发响应头 + 心跳注释 | `idle timeout waiting for SSE`（心跳注释不重置其 SSE idle 计时器）❌ |
| 提前发伪造的 response.created | `error decoding response body` ❌ |

所以**默认回到第一版行为**：先静默重试上游（向 Codex 不发任何字节），
上游挤进去成功后，才发响应头 + 透传真实 SSE 流。Codex 处于"等待响应"状态，
没有 SSE idle 超时问题，显示"正在思考"。

- ✅ 重试 → 挤进去 → 发头 → 真实流透传（标准格式）
- ✅ **永不把错误返回给 Codex**：负载上限 / 渠道异常 / 429 / 5xx / 网络错误一律无限重试。
  一旦把 400/500 返回给 Codex，**Codex 自己的 retry 计数就会 +1**，凑满 5/5 就终止对话 ——
  这正是旧版 v1.5.2「重试 8 次就原样返回 500」导致对话中断的根因（v1.5.4 已修）
- ✅ **永不放弃，且抢位置优先**：同一错误连续出现多少次都只保持 `--interval` 指定的节奏
  （默认 `5s±2`；`--interval 0.3 --jitter 0.1` 就是 **0.3~0.4s/次**；下限可用 `--min-interval` 改，
  默认 `0.3s`，写 `--min-interval 0.05` 可做到 0.05~0.15s/次）。日志会打印「实际 X~Ys」
- ✅ 唯一例外：`429` 带 `Retry-After` 时尊重服务端要求（避免被封号/IP）
- ✅ 客户端中途断开 → socket 探测到 → 自动停止重试（不产生僵尸线程）
- ✅ 全局重试锁：同时只有 1 个请求在打上游，多请求轮流，不并发轰炸
- ✅ **转发上游全部响应头**（含 Content-Encoding 等），避免因丢头导致解码错误
- ✅ **流式读取用长超时**（默认600s）：高峰时上游推理停顿 >20s 不再被切断（旧版20s超时会截断流 → `error decoding response body`）

```bash
cd ~/anyrouter-squeeze
python3 anyroute_squeeze.py --mode proxy        # 默认（第一版行为）
python3 anyroute_squeeze.py --mode proxy --buffer-stream   # 最稳：完整读完上游流再发（截断自动重试）
python3 anyroute_squeeze.py --mode proxy --early-headers   # 实验性：提前发头+心跳
```

### 为什么之前还是会“retry 5/5 然后终止”？

v1.5.2 引入了一个“连续 8 次相同错误 → 判定确定性失败 → 原样返回”的保护，本意是防止
请求体格式错误时无限刷上游，但它把**暂时性错误也算进去了**：

```
[22:50:11] [proxy] ⛔ 连续 8 次相同错误，判定为确定性失败（重试无效），原样返回：HTTP 500
```

500 一返回给 Codex，Codex 的 retry 计数就 +1；它自己重试 5 次、每次套 8 轮又都返回 500，
于是 5/5 后直接终止对话。v1.5.4 的处理：

1. **任何可重试错误都不返回**给 Codex（只有 401/402/403/404 这种确定性错误才原样返回）；
2. 同一错误连续出现越多，只是打印一行提醒，**仍保持 ≤5s 一次**（不再退避到 15s，否则抢不到位置），永不放弃；
3. 顺手修了一个 Windows 坑：日志里的 `✅` / `⛔` 在 GBK 控制台会抛
   `UnicodeEncodeError`，被兜底成 500 返回 —— 现在 `stdout` 用 `errors="replace"`，
   再也不会因此给 Codex 送 500。

日志现在会带“已兜底多久”，方便确认代理还活着：

```
[22:58:03] [proxy] 尝试 #5: HTTP 500 · 当前模型 gpt-5.6-sol 负载已经达到上限 → 等待后自动重试（已兜底 4s）
[22:58:07] [proxy] 同一错误已连续 9 次 → 本次等 3.5s 再试（保持快节奏继续重试，不返回给 Codex）
[22:58:36] [proxy] ✅ 重试成功（第 13 次），开始透传流式响应
```

### 排查 `error decoding response body` 的方法

若仍出现该错误，加 `--debug-headers` 启动，观察代理日志里上游返回的
**状态码和响应头**（尤其看有没有 `Content-Encoding`），以及是否有
`上游流读取超时` 的告警。把日志发来即可定位。

```bash
python3 anyroute_squeeze.py --mode proxy --debug-headers --log-file run.log
```

### 怎么去掉"正在重新连接 3/5"？（WebSocket → HTTP/SSE）

Codex 桌面端默认**优先尝试 WebSocket** 流式连接；你的本地代理只支持 HTTP/SSE，
所以每次新会话它都会先试 WebSocket、失败重试约 5 次（界面显示"正在重新连接 3/5"），
然后才降级到 HTTP/SSE（此时才轮到本代理的自动重试接管）。

**修复**：给 provider 加一行 `supports_websockets = false`，让 Codex **直接走 HTTP/SSE**，
不再做 5 次 WebSocket 重连，一进来就是"正在思考"。

手动改 `~/.codex/config.toml` 的 `[model_providers.custom]`：
```toml
[model_providers.custom]
name = "custom"
wire_api = "responses"
requires_openai_auth = true
base_url = "http://127.0.0.1:18180/v1"
supports_websockets = false   # ← 加这一行
```

或者直接跑一次（会自动加，含备份）：
```bash
python3 anyroute_squeeze.py --apply-config
```
> 改完必须**完全退出并重启** Codex 桌面端（已启动的进程可能仍用旧 provider 快照）。

### 模型名怎么处理？（重要结论）

- 代理**原样使用你 config.toml 里的模型名**（如裸名 `gpt-5.6-sol`），不做任何改写。
- 你真实的 Codex 请求用裸名 `gpt-5.6-sol` **可以正常工作**，请勿改成 `openai/gpt-5.6-sol`——
  那个带前缀的名字在 Anyrouter 上可能路由到 BYOK 专用通道，对你的 key **会一直显示"满载"**。
- 若上游返回 `invalid codex request`（400），通常是**请求体不是完整 codex 请求**导致的
  （例如本脚本探测模式的最小请求体），**不是模型名错误**；Codex 真实请求不受影响。

```bash
cd ~/anyrouter-squeeze
python3 anyroute_squeeze.py --mode proxy        # 默认监听 127.0.0.1:18180
python3 anyroute_squeeze.py --mode proxy --port 18180
```

### 让局域网另一台机器也走这个代理（可选）

代理**默认只监听 `127.0.0.1`，别的机器连不上**。要在自家多台机器共用同一台
主机上的代理，让那台主机用 `--bind 0.0.0.0` 启动：

```bash
python3 anyroute_squeeze.py --mode proxy --bind 0.0.0.0
# 启动日志会打印本机局域网 IP，例如：
#   其它机器请把 base_url 指向: http://192.168.68.66:18180/v1
```

然后**在其它机器**上把 `config.toml` 的 `base_url` 改成那个局域网 IP：

```toml
base_url = "http://192.168.68.66:18180/v1"   # 换成启动日志里打印的本机 IP
```

> ⚠️ 本代理**没有鉴权**，转发时用的是你的 AnyRouter Key。开 `0.0.0.0` 后同网段
> 任何设备都能白嫖你的额度，请只在可信网络/自己的机器上这么用。
> （跑代理那台机器自身仍可用 `127.0.0.1:18180`，不受影响。）

### 跨中转商续接旧对话（`--strip-foreign-state`）

Codex 走 Responses API 时，会话里带着**由原服务商签名的推理状态**（`reasoning` 项的
`encrypted_content`，以及 `previous_response_id`）。这些只对"当初生成它的那个服务商"
有效，一旦把 `base_url` 切到另一个中转商，**继续旧对话就会 400**（新对话则正常）。

加上 `--strip-foreign-state` 后，代理会在转发前把这些"跨商不兼容"的状态洗掉
（删除 `previous_response_id`、删除 `reasoning` 项、清掉 item 上的 `encrypted_content`），
从而让旧对话也能接到当前上游。

```bash
python3 anyroute_squeeze.py --mode proxy --bind 0.0.0.0 --strip-foreign-state
```

> ⚠️ 取舍：被删掉的是"隐藏的推理链"，可见的对话内容与工具调用（`function_call` /
> `function_call_output`）都保留，所以能续上；只是模型不再携带之前的内部思考，连续性略降。
> 配合客户端 `disable_response_storage = true`（让 Codex 每轮携带完整 `input`、不发
> `previous_response_id`）效果最稳。

### 让 Codex 走本地代理（二选一）

**方式 A（推荐，一键+自动备份）：**

```bash
python3 anyroute_squeeze.py --apply-config      # 备份并改写 ~/.codex/config.toml 的 base_url
# 然后【完全退出并重启 ChatGPT/Codex 桌面应用】让配置生效
```

**方式 B（手动）：** 编辑 `~/.codex/config.toml`，把 `[model_providers.custom]` 的：

```toml
base_url = "https://anyrouter.top/v1"
```

改为：

```toml
base_url = "http://127.0.0.1:18180/v1"
```

然后重启 ChatGPT/Codex 应用。

### 还原回直连 AnyRouter

```bash
python3 anyroute_squeeze.py --restore-config    # 从最近备份还原 config.toml
# 重启应用生效
```

> 前提：必须先启动过代理（代理要一直开着，Codex 才能连上）。
> 日常使用流程 = 先跑 `--mode proxy` → 再打开 Codex 正常聊天。

---

## 常用参数（两模式通用）

| 参数 | 默认 | 说明 |
|------|------|------|
| `--mode {probe,proxy}` | `probe` | 模式 |
| `--provider {any,agent}` | `any` | 中转商：`any`=AnyRouter / `agent`=AgentRouter（决定默认 base_url 与读哪组 Key） |
| `--redeem-key [any\|agent]` | 不启用 | 只为指定中转商优先用 `*_REDEEM_KEYS` 一次性 Key；可重复：`--redeem-key any --redeem-key agent`；`true`=所有 provider |
| `--router [true|false]` | `false` | `true`=按 `.env` 里「模型名 = any\|agent」给每个请求选中转商（优先于 `--provider`）；旧名 `--enable-router` 仍可用 |
| `--base-url` | 随 `--provider` | 覆盖上游根地址（也可用 `.env` 的 `*_BASE_URL`） |
| `--model` | `gpt-6-astra` | 模型名 |
| `--key` | 读 `.env` | 直接指定 Key（支持逗号分隔多个），**优先级最高**，忽略 `.env` |
| `--user-agent` | 透传客户端 | 固定 User-Agent（仅默认 provider）；写 `forward` 恢复透传 |
| `--interval` | `5` | 重试基础间隔（秒） |
| `--min-interval` | `0.3` | 重试间隔**下限**（秒）；传的 interval 小于它时按它算，防止写成 0 把上游打爆 |
| `--jitter` | `2` | 随机抖动（秒），防封号/封IP |
| `--max-retries` | `0`（无限） | 最大尝试次数，设个值可防止无限跑 |
| `--timeout` | `20` | 单次请求超时（秒） |
| `--stream-timeout` | `600` | 流式读取上游响应的 socket 超时秒（高峰推理停顿>20s用这个保命） |
| `--buffer-stream` | 关 | 完整缓冲上游流再一次性发（最稳，截断自动重试；完成前 Codex 无输出） |
| `--debug-headers` | 关 | 打印上游响应状态和头（诊断 `error decoding response body`） |
| `--port` | `18180` | proxy 监听端口 |
| `--bind` | `127.0.0.1` | proxy 监听地址。默认仅本机；设 `0.0.0.0` 让局域网其它机器连（无鉴权，注意共用 Key） |
| `--strip-foreign-state` | 关 | 清洗跨中转商不兼容的请求体状态（删 reasoning/encrypted_content/previous_response_id），用于不同中转商之间续接旧对话 |
| `--early-headers` | 关 | 实验性：提前发响应头+心跳注释（可能触发 `idle timeout waiting for SSE`） |
| `--keepalive` | `10` | `--early-headers` 模式下心跳注释间隔秒 |
| `--verbose` | 关 | 记录每一个经过代理的请求（默认成功请求静默） |
| `--log-file` | 无 | 把日志双写到文件（终端仍实时显示） |
| `--no-notify` | 关 | 关闭系统通知/提示音 |
| `--monitor` | 关 | probe 成功后继续监控 |
| `--apply-config` / `--restore-config` | - | 切换/还原 config.toml（含备份） |
| `--check-billing [KEY]` | - | 查额度（$）后退出：不给 KEY 就逐个查当前 provider 的 Key 池（含一次性 Key） |

### 查 Key 余额（`--check-billing`）

买/换 Key 前先验货，或者随时看还剩多少（会**逐个打印当前 provider 的整个 Key 池**）：

```bash
python3 anyroute_squeeze.py --check-billing                    # 查当前 provider 的 Key 池（不含一次性）
python3 anyroute_squeeze.py --check-billing --redeem-key any      # 连同 AnyRouter 的一次性 Key 一起查
python3 anyroute_squeeze.py --provider agent --check-billing   # 查 AgentRouter 的 Key
python3 anyroute_squeeze.py --router true --check-billing # 分流模式下：两个中转的 Key 都查
python3 anyroute_squeeze.py --check-billing sk-xxxx             # 只查指定 Key（不动任何配置）
```

输出示例（`--provider any --redeem-key any`）：

```
================================================================
AnyRouter 额度查询  v1.6.0
================================================================
中转商   : AnyRouter（--provider any）
上游     : https://anyrouter.top/v1
Key 数量 : 2（--redeem-key any：一次性 Key 优先）

--- Key 1/2  sk-JCv5...Bd1t  [一次性] ---
   配额($) : 100.00
   已用($) : 4.56
   剩余($) : 95.44
   使用率  : 4.6%

--- Key 2/2  sk-vKh1...XLE9  [常驻] ---
   配额($) : 100000000.00
   已用($) : 3182.53
   剩余($) : 99996817.47
   使用率  : 0.0%

================================================================
汇总：2 个 Key，可用 2 个，已用完 0 个
```

- Key 自动打码（`sk-JCv5...Bd1t`），截图/日志不会泄露。
- 数据源：`GET /v1/dashboard/billing/subscription`（配额）+ `/v1/dashboard/billing/usage`（已用，单位是“分”，脚本已换算成 $）。
- `usage` 接口拿不到时只报配额，**不会**把未知当成 0 而高估余额。
- 返回 `401` 会直接提示“Key 无效或已失效”；`404` 说明该中转站不支持这套接口。
- 额度用完会标 `⛔`，90% 以上标 `⚠️`。
- 纯 GET 查询，**不消耗额度、不改任何配置**，随时可跑。

### Key 怎么配？（`.env` 里的 Key 池）

所有 Key 都写在 `.env`（依次找 *脚本目录* → *当前目录* → `~/.codex/.env`，先找到的优先），
本脚本**不读** `auth.json` / `config.toml` 里的 token（那些可能属于别家中转站）。

```ini
# --- AnyRouter（--provider any，默认）---
ANYROUTER_KEYS=sk-常驻Key1,sk-常驻Key2        # 常驻：永久/大号，按顺序使用
ANYROUTER_REDEEM_KEYS=["sk-买的一次性Key1","sk-买的一次性Key2"]  # 一次性：数组，可放多个
# ANYROUTER_BASE_URL=https://anyrouter.top/v1  # 可选：覆盖上游地址

# --- AgentRouter（--provider agent）---
AGENTROUTER_KEYS=sk-大号,sk-小号
AGENTROUTER_REDEEM_KEYS=[]
# AGENTROUTER_BASE_URL=https://agentrouter.org/v1

# --- 模型分流（仅在 --router true 时生效）---
gpt-6.1-sol = any
gpt-6-astra  = agent
# 也可以一行写完：MODEL_ROUTES=gpt-6.1-sol=any,gpt-6-astra=agent
```

取值优先级：

> `*_REDEEM_KEYS` 是**数组**：`["k1","k2"]`（推荐，可放很多个）/ 逗号分隔 / 单引号数组都行，
> 按顺序使用；`*_KEYS`（个人常驻 Key）保持普通字符串即可，但写多个/数组也兼容。
1. `--key`（支持逗号分隔多个，**最高**，完全忽略 `.env`）
2. 进程环境变量（如 `set ANYROUTER_KEYS=...`）
3. `.env` 文件里的 `*_KEYS` / `*_REDEEM_KEYS` / `*_API_KEY`（旧版单 Key 变量也兼容）
4. 兜底（仅 `--provider any`）：`OPENAI_API_KEY` → `~/.codex/auth.json`

### Key 池与自动轮换

- `--redeem-key any`：**只给 AnyRouter** 把一次性 Key 排在最前，用完自动回落常驻 Key；
  AgentRouter 完全不受影响（仍然只用它自己的常驻 Key）。
- 两家都想先烧一次性余额：`--redeem-key any --redeem-key agent`。
- 不写 `--redeem-key`（默认）= 都不启用，只用常驻 Key。
- 运行时遇到 `401/402/403`（令牌失效 / 余额耗尽 / 无权）→ 自动标记该 Key 不可用、
  **切换到池中下一个 Key 重试**，不会把错误抛给 Codex：

  ```
  [proxy] 🔄 Key sk-JCv5...Bd1t 不可用（HTTP 402 · 余额不足）
  [proxy]   → 已切换到 sk-vKh1...XLE9（剩余可用 1 个）
  ```

- 当前 provider 的 **所有 Key 都不可用** → 停止重试，日志刷红并给 Codex 返回明确错误：

  ```json
  {"error": {"code": "all_keys_exhausted",
            "message": "AnyRouter 的所有 API Key 都已用尽或失效，请编辑 .env 补充 Key 后重启代理。"}}
  ```

  此时编辑 `.env` 补充 Key 并**重启代理**即可（无需重启 Codex）。

本目录已自带 `AnyRouter/.env`，已被 `.gitignore` 忽略、不会提交进 git。

### 模型分流（`--router true`）

不同模型在不同中转站的速度不一样时，可以按请求里的 `model` 分流：

```ini
# .env 里直接一行一个，一眼就能看懂
gpt-6.1-sol = any      # 这个模型走 AnyRouter
gpt-6-astra  = agent    # 这个模型走 AgentRouter
```

```bash
python3 anyroute_squeeze.py --mode proxy --router true
```

- 优先级：`model 映射` > `--provider`。没配映射的模型、以及非 `/responses` 请求（如 `/v1/models`），
  都走 `--provider` 指定的默认中转。
- 每个中转商有**自己独立的 Key 池**，互不干扰；某个中转的 Key 用完只影响路由到它的那些模型。
- 启动横幅会打出一张分流表，运行时可看 `🧭 model=... → ...` 日志：

  ```
  分流     : 已开启（--router true，按请求里的 model 选 provider）
              gpt-6-astra              → AgentRouter
              gpt-6.1-sol              → AnyRouter
  Key 池   :
             AnyRouter    https://anyrouter.top/v1
                          2/2 可用，当前 sk-JCv5...Bd1t [一次性]     ← 会标明 Key 类型
                          UA=跟随客户端（无则 codex_cli_rs/0.167.0）
             AgentRouter  https://agentrouter.org/v1
                          2/2 可用，当前 sk-WjRz...L1rY [常驻]
                          UA=跟随客户端（无则 codex_cli_rs/0.167.0）
  [proxy] 🧭 model=gpt-6.1-sol → AnyRouter（…，Key sk-JCv5...Bd1t [一次性]，2/2 可用）
  [proxy] 🧭 model=gpt-6-astra → AgentRouter（…，Key sk-WjRz...L1rY [常驻]，2/2 可用）
  ```

- `--router false`（默认）：映射全部忽略，一律走 `--provider`，行为与以前完全一致。
- 冒烟测试（自造两个 mock 上游，不碰真实中转站）：`python smoke_test_router.py`。

---

## 日志去哪了？

脚本把日志打到 **标准输出（终端）**，每条带时间戳，例如：

```
[19:14:23] [proxy] 尝试 #1: HTTP 500 · 当前模型 gpt-5.6-sol 负载已经达到上限，请稍后重试 → 等待后自动重试
[19:14:25] [proxy] ✅ 重试成功（第 3 次），开始透传流式响应
```

| 启动方式 | 日志去向 |
|----------|----------|
| 前台终端运行 | 实时显示在终端（最直观） |
| `python3 anyroute_squeeze.py --mode proxy --log-file ~/ar.log` | 终端 + 文件双写（推荐） |
| `nohup python3 ... > run.log 2>&1 &` 后台 | 重定向到 run.log |

推荐后台/长期运行加 `--log-file`，这样终端和文件都有记录，重启也不丢。

---

## 安全与注意事项

1. **代理默认只绑定 `127.0.0.1`**，不会暴露到局域网/公网，避免他人借用你的 Key。
   确有需要时用 `--bind 0.0.0.0` 开放给局域网（**本代理无鉴权、转发用你的 Key**，
   请确保只在可信网络/自己的机器上用）；届时其它机器的 `base_url` 要指向
   **本机局域网 IP**（脚本启动时会打印，如 `http://192.168.x.x:18180/v1`），
   而不是 `127.0.0.1`。
2. **保留礼貌节奏**：默认 5s+抖动，不会高频轰炸；`--max-retries` 可设上限。
3. **全局重试锁**：即使 Codex 同时发起多个请求，也保证**同时只有 1 个请求在打上游**，
   多请求轮流抢锁，避免多路并发轰炸 Anyrouter 触发风控。
4. **客户端断开不崩**：Codex 中途停止/关闭连接（Windows 上常见的
   `ConnectionAbortedError`/`ConnectionResetError`）会被安静处理，不刷 traceback；
   每个响应处理完主动关连接，不依赖 keep-alive 复用。
5. **`401` 会直接停止**：Key 失效时不要傻刷。
6. 每次 `--apply-config` 都会备份原配置到 `~/.codex/config.toml.bak-<时间戳>`，
   可随时 `--restore-config` 还原。
7. 改配置后必须**完全退出并重启** ChatGPT/Codex 应用，桌面端有配置缓存。
8. 这是个人自动化工具，请自行遵守 AnyRouter 服务条款，别用极端参数滥用。

---

## 一键启动示例

```bash
# 探测模式（等窗口，成功后通知你）
python3 ~/anyrouter-squeeze/anyroute_squeeze.py

# 自动重试代理（免手动重试，配合 --apply-config 使用）
python3 ~/anyrouter-squeeze/anyroute_squeeze.py --mode proxy

# 自动重试代理 + 日志落盘（推荐后台长期跑）
python3 ~/anyrouter-squeeze/anyroute_squeeze.py --mode proxy --log-file ~/anyrouter-squeeze/run.log
```
