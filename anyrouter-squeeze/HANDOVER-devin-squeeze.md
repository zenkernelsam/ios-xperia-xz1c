# HANDOVER — Devin CLI「自动重试」代理（devin-squeeze）

> 用途：让一个**全新的 AI 助手**（在本目录 `C:\Users\Cisco He\Desktop\Git\Patch\anyrouter-squeeze` 新开会话）快速接手本任务。
> 阅读顺序：先「一、任务目标」→「四、可复制的方案」→「五、前置第一步（抓包）」。
> 本文件独立于同目录的 `HANDOVER.md`（那份是本项目「Codex/OpenRouter 挤站」的交接，**不要改动它**）。

---

## 一、任务目标

给 **Devin CLI** 做一个类 `anyrouter-squeeze` 的**本地代理自动重试**，解决它在**无人值守整夜跑**时被**免费模型（SWE-2）速率限制**打断、对话停滞的问题。

**要消除的错误现象**（用户实机原话）：

```
⚠︎ Something went wrong
   Reached free model rate limit. Upgrade to Max for higher limits, or switch to a different model.
   Your limit will reset in 2 minutes. (trace ID: ...). Send a message to retry
```

**痛点**：这条错误会让 Agent **停下等用户手动重发** → 无人值守整夜推进 goal 被迫中断。

**目标产物**：在本机 `127.0.0.1:<port>` 起一个代理，让 Devin CLI 走它；代理在 **HTTP 层**拦截模型请求，遇到限流响应时**不返回给 CLI**，而是**等待（~2 分钟窗口）后带抖动重发同一请求**，成功后把（流式）响应**透传回 CLI**。CLI 全程无感，不中断对话。

---

## 二、TL;DR

- 参考物 = 同目录 `anyroute_squeeze.py`（本地代理 + 上游限流自动重试 + SSE 透传，纯标准库）。
- 移植的**关键接口**：**Devin CLI 支持出站代理**（`HTTPS_PROXY` 或 `config.json` 的 `proxy`），**且信任操作系统证书库** → 可用 mitmproxy 之类做 TLS 拦截并在代理层重试。
- ⚠️ **最大不确定点**：Devin CLI 用的是**自有协议**（非 OpenAI Responses API），对 `server.codeium.com` 发请求，**不以 OpenAI 兼容 base_url 暴露**。所以 **anyroute_squeeze.py 的请求/SSE 逻辑不能直接照搬**，必须先**抓包**看清真实请求/响应格式，再决定怎么拦截重试。

---

## 三、已核实的事实（可直接引用）

### 3.1 Devin CLI 环境（本机）
- 可执行：`C:\Users\Cisco He\AppData\Local\Programs\Devin\resources\app\extensions\windsurf\devin\bin\devin.exe`（**v3000.10.48**），**已加入用户 PATH**，可直接 `devin`。
- 会话库：`%APPDATA%\Devin\cli\sessions.db`（桌面端与 CLI 共用；会话按**工作目录**归类；`devin -c/-r <id>` 续接）。
- 用户配置：`%APPDATA%\Devin\config.json`（JSON-with-comments）。当前含 `permissions/devin.org_id/shell/theme_mode`。
- 用户 MCP：`%APPDATA%\Devin\mcp_config.json`（**= CLI 文档里的 `%APPDATA%\devin\mcp_config.json`，同一文件**）。
- 运行日志：`%APPDATA%\devin\cli\logs\devin_<ts>_<pid>.log`（48h 后 gzip）。

### 3.2 Devin CLI **支持出站代理**（官方文档原文要点）
- 环境变量（默认 `system` 模式会尊重）：`HTTPS_PROXY` / `HTTP_PROXY` / `ALL_PROXY` / `NO_PROXY`。
- `config.json`（与环境无关，优先级更高）：
  ```json
  { "proxy": { "mode": "manual", "url": "http://127.0.0.1:18180", "no_proxy": "localhost,127.0.0.1" } }
  ```
  `mode` = `system|manual|off`；支持 `http/https/socks5`。
- **TLS 拦截可行**：官方明确「若代理做 TLS 检查，CLI 使用**操作系统证书库**，把根 CA 装进系统即可」，并**直接给了 mitmproxy 示例**：
  ```
  mitmproxy --listen-port 8080
  set HTTPS_PROXY=http://127.0.0.1:8080
  ```
- 企业 `C:\ProgramData\Devin\system.json` 可强制代理，**会覆盖用户 config 且两者同时配置会报错**（用户非受管设备，可忽略，但要知道）。

### 3.3 相关但**不是**限流的官方后手
- `DEVIN_REFUSAL_FALLBACK=<model1,model2>`：模型因**使用政策拒绝**时自动换模型重试整轮（**非 rate limit**）。
- 会话内 `/compact` 会 queue 期间输入的 prompt；`/loop <prompt>` 可自动循环。
- `Stop` 钩子返回 `{"decision":"block","reason":...}` 可阻止停下并让 Agent 继续（⚠️ 无条件 block 会死循环，需完成哨兵）。

### 3.4 目标端点（**待抓包确认**）
- 模型目录缓存里出现 `https://server.codeium.com`（来自 `%LOCALAPPDATA%\devin\cli\model_configs_v5.*.bin` 的 protobuf 片段）。**实际模型调用域名/路径需抓包确认。**

---

## 四、可复制的方案（优先级从高到低）

### 方案 A（首选）：HTTP 层透明重试代理（is anyrouter-squeeze 式）
1. devin 走本地代理：`set HTTPS_PROXY=http://127.0.0.1:<port>`（或写入 `config.json` 的 `proxy`）。
2. 代理（mitmproxy addon 或自写 socket 代理）拦截对上游域名的模型请求。
3. 命中**限流特征**（状态码/错误体）→ **不发错误给 CLI**，等 ~120s（含抖动）→ **重发同一请求**，直到成功再透传（含 SSE）。
4. 要点：**成功前不要给 CLI 发任何字节**（否则 SSE idle 超时）；`401/鉴权失败` 直接放行（别白刷）。
5. 优点：CLI **完全无感**、不污染上下文。代价：要装 CA、写代理、属半维护。

### 方案 B（最省事，可先顶着）：回合级看门狗
- 用 print 模式逐轮驱动 + 检测限流就等待重发：
  ```powershell
  $prompt='继续推进当前目标；若因速率限制/报错中断，请从中断处继续，不要重复已完成的工作。全部完成时最后单独输出一行 GOAL_DONE'
  while($true){
    $out=(& devin --permission-mode dangerous -c -p $prompt 2>&1 | Out-String)
    if($out -match '(?i)rate limit|limit will reset|quota|usage limit'){ Start-Sleep 150; continue }
    if($out -match 'GOAL_DONE'){ break }
    Start-Sleep 5
  }
  ```
  缺点：每轮重发一个 prompt（会进入上下文），不如方案 A 干净。

### 方案 C：其它
- `/loop <prompt>`（应用层自动循环，简单但未必扛住限流）。
- 换**付费模型**（Opus/GPT-6/Gemini）——**不受免费限流**，不卡，但消耗额度。可用作整夜保命。

---

## 五、前置第一步（**必做**）：抓包确认限流响应形态

在写代理之前，先**复现并抓取**一次限流响应，拿到：
- 请求：完整 URL / 方法 / 关键 header（尤其鉴权头）/ body 结构；
- 限流响应：**HTTP 状态码** + **错误体 JSON**（是否 429？还是 200 带 error？字段名是什么？是否含 `resets in`/`trace ID`）。

抓法二选一：
1. **mitmproxy 拦截**（推荐，官方文档同款）：
   ```powershell
   mitmproxy --listen-port 8080
   # 另开终端：
   $env:HTTPS_PROXY='http://127.0.0.1:8080'; devin
   ```
   装 mitmproxy 根 CA 到 **Windows 证书存储**（否则 TLS 失败）：`%USERPROFILE%\.mitmproxy\mitmproxy-ca-cert.pem`。
2. **看日志**：`RUST_LOG="chisel=trace,windsurf_api_client=trace,connect_rpc=trace,reqwest=trace,hyper=trace,hyper_util=trace,rustls=trace"` + `CHISEL_LOG_STDOUT=1` 跑一次；日志在 `%APPDATA%\devin\cli\logs\`。
   ⚠️ trace 日志可能含 `Authorization` token，分享前先脱敏。

**拿到形态后**：把「限流判定规则」写进代理（参照 `anyroute_squeeze.py` 的 `classify(status, body)`），再实现「等待+抖动重发+SSE 透传」。

---

## 六、风险与未知

1. **协议未知**：Devin CLI 非 OpenAI API，请求/SSE 格式要抓包确认；anyroute_squeeze 的处理逻辑**不能**直接复用。
2. **服务端限制绕不过**：这只是**自动等待+重试**，不是破解；若限流窗口变长/更严，重试只是延后。
3. **TLS 拦截**：必须装代理 CA 到 OS 信任库；会解密本机流量（本地场景可接受）。
4. **流式 + 重试**：注意「成功前零字节」、长读超时、保留上游响应头（Content-Encoding 等）、连接优雅关闭（参考本目录 HANDOVER.md 踩坑 #1~#18）。
5. **鉴权**：401/无效 token 必须直接放行，别无效刷。
6. **企业策略**：若设备被 `system.json` 管，用户 `proxy` 会冲突报错（本机应不受影响，但需留意）。
7. **端点/协议随版本变化**：属半维护方案。

---

## 七、本目录可复用的资产

| 文件 | 可复用什么 |
|------|-----------|
| `anyroute_squeeze.py` | 架构模板：`ThreadingHTTPServer` + `ProxyHandler` + `classify()` + 抖动重试 + SSE 透传 + 全局 `RETRY_LOCK` |
| `openrouter_squeeze.py` | 更成熟的版本：`client_label()`、三流式模式、端口回退、`--no-thinking` 等 |
| `mock_upstream.py` | 模拟上游「前 N 次限流、之后成功」——**改造成 Devin 上游 mock 用于本地回归** |
| `smoke_test.py` / `test_v120.py` | 回归测试写法，可照着写 devin 版测试 |
| `HANDOVER.md` | 本项目踩坑全记录（**重点看「五、踩坑记录」和「六、错误速查表」**，很多坑是通用的：GBK 日志、close 竞态、发头即 flush、Windows 独占绑定、backlog 等） |

---

## 八、对新 Agent 的建议动作

1. **先读** 本目录 `HANDOVER.md` 的「核心架构 + 踩坑记录 + 错误速查表」（避免重蹈覆辙）。
2. **先抓包**（见 §五），确认限流响应形态与上游域名/路径。**不要先写代码。**
3. 基于 `anyroute_squeeze.py` **新建独立脚本**（如 `devin_squeeze.py`，**不要改动已有脚本**——用户明确要求各脚本独立、不合并不复改）。
4. 本地用改造版 `mock_upstream.py` 做回归（限流→重试→成功→透传完整）。
5. 交付标准：起代理 → 让 Devin CLI 走它 → 人为/模拟触发限流 → **CLI 不中断、自动等到窗口重置后继续**。

---

## 九、开放问题（留给新 Agent 与用户确认）

1. Devin CLI 模型调用的**确切域名与路径**？（疑似 `server.codeium.com`，待抓包）
2. 限流响应的**状态码与错误体字段**？是否同一连接可重发？是否有 `Retry-After`？
3. 是**流式(SSE)** 还是非流式？重发时是否需要处理半截流？
4. 代理用 **mitmproxy addon** 还是**自写 socket 代理**？（自写更贴近本项目风格，但要处理 TLS）
5. 是否接受「装 CA + 走代理」这种半维护方案，还是先用**方案 B 看门狗**顶一段？

---

## 十、环境备忘

- 系统：Windows 11 23H2；Python 3.12（`C:\Users\Cisco He\AppData\Local\Programs\Python\Python312\python.exe`）。
- 建议用 **Windows Terminal** 跑（1.25+ 体验最佳；本机当前 1.24）。
- Devin CLI 续接会话：`cd <项目目录>; devin -c` 或 `devin -r <session-id>`。
- 本任务与「Devin Desktop 渲染进程 OOM」是**两个不同问题**（后者是 Electron 4GB 指针压缩硬顶，无法提升；详见用户桌面 `Desktop\Git\Patch\DevinDesktop\README.md`）。
