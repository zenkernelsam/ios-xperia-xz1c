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

- Codex 桌面端/CLI 用 OpenAI **Responses API** 与 AnyRouter 通信：

  ```
  POST https://anyrouter.top/v1/responses
  Header: Authorization: Bearer <你的Key>
  Body:   {"model":"gpt-5.6-sol","input":..., ...}
  ```

- 高峰期 AnyRouter 返回 `HTTP 500`，错误体含 `get_channel_failed` / "负载已经达到上限"；
  你看到的英文 "high demand" 是同一错误的另一种展示。
- Key 无效返回 `HTTP 401`「无效的令牌」——脚本识别到会**直接停止**，避免白刷。

---

## 文件

| 文件 | 作用 |
|------|------|
| `anyroute_squeeze.py` | 主脚本（probe 探测 / proxy 自动重试代理 双模式） |
| `mock_upstream.py` | 仅供开发测试的模拟上游，正常使用无需理会 |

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
- ✅ **永不放弃，且抢位置优先**：同一错误连续出现多少次都只保持 **≤5s 一次**的快节奏
  （`RETRY_MAX_WAIT = 5`），日志会打印「本次等 3.5s 再试（保持快节奏继续重试，不返回给 Codex）」。
  负载上限往往是秒级窗口，退避到 15s/60s 就抢不到位置了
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
| `--base-url` | `https://anyrouter.top/v1` | AnyRouter 根地址 |
| `--model` | `gpt-6-astra` | 模型名 |
| `--key` | 依次读 环境变量 → `~/.codex/auth.json` → `.env` | API Key（`--key` 显式指定优先级最高） |
| `--interval` | `5` | 重试基础间隔（秒） |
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

### API Key 从哪来？（`auth.json` 找不到就靠 `.env` 兜底）

新版 Codex 桌面端**已不再写 `~/.codex/auth.json`**（token 挪到了 `config.toml` 的
`experimental_bearer_token`），所以脚本读 `auth.json` 落空、每次都要 `--key` 手动贴。
脚本现在的取值顺序（命中即用）：

1. `--key` 命令行参数
2. 环境变量 `ANYROUTER_API_KEY` / `OPENAI_API_KEY`
3. `~/.codex/auth.json` 的 `OPENAI_API_KEY`（旧版 Codex 遗留）
4. **`.env` 兜底文件**：依次找 *脚本目录* → *当前目录* → `~/.codex/.env`，
   读其中的 `ANYROUTER_API_KEY`（或 `OPENAI_API_KEY`）

本目录已自带 `AnyRouter/.env`（含 `ANYROUTER_API_KEY=sk-...`），且已被 `.gitignore`
忽略、不会提交进 git。想换 Key 直接改该文件即可，不用再敲 `--key`。

> 注意：脚本**不会**去读 `config.toml` 的 `experimental_bearer_token`——那份 token 可能
> 属于另一个中转站（如 kuaipao.ai），拿来打 AnyRouter 会 401。AnyRouter 的 Key 只认上面的
> `.env` / 环境变量 / `--key`。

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
