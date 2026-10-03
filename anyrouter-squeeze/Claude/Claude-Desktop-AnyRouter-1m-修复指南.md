# Claude Desktop + AnyRouter（中转站）1m 上下文报错终极修复

> 完美解决：`API Error: 400 {"error":"1m 上下文已经全量可用，请启用 1m 上下文后重试","type":"error"}`
> 适用于 Claude Desktop 3P 模式（Cowork / Code / Chat）接 Anthropic 兼容中转站，任何强制要求 1m 上下文的网关通用。

---

## 一、问题现象

Claude Desktop 通过 CC Switch 切换到 AnyRouter 等中转站后，发送消息报错：

```
API Error: 400 {"error":"1m 上下文已经全量可用，请启用 1m 上下文后重试","type":"error"}
```

## 二、根因分析（为什么这么难配）

中转站（如 AnyRouter）要求每个推理请求必须携带请求头：

```
anthropic-beta: context-1m-2025-08-07
```

否则直接拒绝（400）。

而 Claude Desktop 3P 模式有两个「坑」，导致常规方法全部失效：

| 尝试过的方法 | 为什么失败 |
|---|---|
| 在 3P profile 加 `inferenceGatewayHeaders` | **只对 Chat/Cowork 模式可能生效，Code 模式（内置 Claude Code 引擎）根本不读** |
| 模型名加 `[1m]` 后缀（如 `claude-opus-5[1m]`） | `[1m]` 是 **Claude Code CLI** 的客户端约定（客户端识别后缀后自动加 beta 头），桌面端内置引擎**不识别，直接忽略**，透传不带头的请求 |
| 直接向中转站 API 发送模型名 `xxx[1m]` | 无头照样 400（实测） |

**结论：Claude Desktop 桌面端无法原生为网关请求注入 `anthropic-beta` 头。唯一可靠方案 = 本地代理强制注入。**

## 三、解决方案：本地代理注入请求头

```
Claude Desktop ──► http://127.0.0.1:18123（本地代理）──► 注入 anthropic-beta 头 ──► AnyRouter
```

代理在 HTTP 层强制加头，**不管桌面端怎么发请求都能兜住**，Code / Chat / Cowork 全模式生效。

### 文件清单

```
anyrouter-squeeze/
├── proxy/                          # 代理本体（本方案核心）
│   ├── anyrouter_1m_proxy.py       # 代理主程序（纯 Python 标准库，零依赖）
│   ├── start.bat                   # 启动脚本（无窗口，重复运行自动跳过）
│   ├── stop.bat                    # 停止脚本
│   └── logs/proxy.log              # 运行日志（自动生成）
├── config-backup/                  # Claude Desktop 运行时配置备份（只读参考）
├── debug/                          # 调试脚本（可选，日常不用）
└── Claude-Desktop-AnyRouter-1m-修复指南.md   # 本文档
```

### 1. 代理主程序 `anyrouter_1m_proxy.py`

```python
# -*- coding: utf-8 -*-
"""
AnyRouter(及其他 Anthropic 兼容中转站) 1m 上下文注入代理

用途：
    Claude Desktop 3P 模式接中转站时，若中转站强制要求请求携带
    anthropic-beta: context-1m-2025-08-07 请求头（否则返回 400
    "1m 上下文已经全量可用，请启用 1m 上下文后重试"），而 Claude
    Desktop 又不支持配置该头，可将本代理作为中转：把 3P profile 的
    inferenceGatewayBaseUrl 指向本代理，由代理统一注入请求头。

运行：
    pythonw anyrouter_1m_proxy.py      # 无窗口后台运行
    python  anyrouter_1m_proxy.py      # 前台运行（便于调试）

自定义：
    换中转站时修改 UPSTREAM_HOST / UPSTREAM_PORT；
    换端口时修改 LISTEN_PORT，并同步修改 3P profile 的
    inferenceGatewayBaseUrl。
"""
import http.server
import http.client
import json
import os
import time

UPSTREAM_HOST = 'anyrouter.top'   # ← 你的中转站域名
UPSTREAM_PORT = 443
BETA_HEADER = 'context-1m-2025-08-07'
LISTEN_HOST = '127.0.0.1'
LISTEN_PORT = 18123               # ← 本地监听端口

BASE_DIR = os.path.dirname(os.path.abspath(__file__))
LOG_DIR = os.path.join(BASE_DIR, 'logs')
LOG_FILE = os.path.join(LOG_DIR, 'proxy.log')


def log(msg):
    line = '[%s] %s' % (time.strftime('%Y-%m-%d %H:%M:%S'), msg)
    try:
        print(line, flush=True)  # pythonw 下无 stdout，忽略
    except Exception:
        pass
    try:
        os.makedirs(LOG_DIR, exist_ok=True)
        with open(LOG_FILE, 'a', encoding='utf-8') as f:
            f.write(line + '\n')
    except Exception:
        pass


class Handler(http.server.BaseHTTPRequestHandler):
    protocol_version = 'HTTP/1.1'

    def log_message(self, fmt, *args):
        pass

    def _forward(self, method):
        try:
            length = int(self.headers.get('Content-Length', 0) or 0)
            body = self.rfile.read(length) if length else None

            model_name = '?'
            if body and method == 'POST':
                try:
                    j = json.loads(body.decode('utf-8'))
                    model_name = j.get('model', '?')
                except Exception:
                    pass

            fwd = {}
            skip = {'host', 'content-length', 'connection', 'transfer-encoding'}
            for k, v in self.headers.items():
                if k.lower() not in skip:
                    fwd[k] = v

            # 注入 1m beta header（若已有则合并）
            existing = fwd.get('anthropic-beta')
            if existing:
                fwd['anthropic-beta'] = existing + ',' + BETA_HEADER
            else:
                fwd['anthropic-beta'] = BETA_HEADER

            log('>> %s %s model=%s' % (method, self.path, model_name))

            conn = http.client.HTTPSConnection(UPSTREAM_HOST, UPSTREAM_PORT, timeout=180)
            conn.request(method, self.path, body=body, headers=fwd)
            resp = conn.getresponse()

            self.send_response(resp.status)
            for k, v in resp.getheaders():
                if k.lower() in ('connection', 'transfer-encoding', 'content-length'):
                    continue
                self.send_header(k, v)
            self.send_header('Transfer-Encoding', 'chunked')
            self.end_headers()

            log('<< %s model=%s status=%s' % (method, model_name, resp.status))

            # 流式转发 body（chunked）
            while True:
                chunk = resp.read(16384)
                if not chunk:
                    break
                self.wfile.write(('%x\r\n' % len(chunk)).encode('ascii'))
                self.wfile.write(chunk)
                self.wfile.write(b'\r\n')
                self.wfile.flush()
            self.wfile.write(b'0\r\n\r\n')
            self.wfile.flush()
            conn.close()
        except BrokenPipeError:
            pass
        except Exception as e:
            log('!! ERROR: %r' % e)
            try:
                self.send_error(502, 'proxy error: %r' % e)
            except Exception:
                pass

    def do_POST(self):
        self._forward('POST')

    def do_GET(self):
        self._forward('GET')

    def do_OPTIONS(self):
        self.send_response(204)
        self.send_header('Allow', 'GET, POST, OPTIONS')
        self.end_headers()


if __name__ == '__main__':
    try:
        server = http.server.ThreadingHTTPServer((LISTEN_HOST, LISTEN_PORT), Handler)
    except OSError as e:
        log('!! Port %d already in use (%r), another instance running? exit.' % (LISTEN_PORT, e))
        raise SystemExit(0)
    log('1m proxy listening on http://%s:%d -> https://%s (inject anthropic-beta: %s)'
        % (LISTEN_HOST, LISTEN_PORT, UPSTREAM_HOST, BETA_HEADER))
    try:
        server.serve_forever()
    except KeyboardInterrupt:
        server.shutdown()
```

### 2. 启动脚本 `start.bat`

```bat
@echo off
rem AnyRouter 1m proxy - start
cd /d "%~dp0"

netstat -ano | findstr ":18123.*LISTENING" >nul 2>&1
if %errorlevel%==0 (
    echo [INFO] Proxy already running on port 18123, skip.
    exit /b 0
)

where pythonw >nul 2>&1
if %errorlevel%==0 (
    start "" /b pythonw anyrouter_1m_proxy.py
) else (
    start "" /b "%LOCALAPPDATA%\Programs\Python\Python312\pythonw.exe" anyrouter_1m_proxy.py
)
echo [OK] Proxy started: http://127.0.0.1:18123  (log: logs\proxy.log)
```

### 3. 停止脚本 `stop.bat`

```bat
@echo off
rem AnyRouter 1m proxy - stop
cd /d "%~dp0"

set FOUND=0
for /f "tokens=5" %%p in ('netstat -ano ^| findstr ":18123.*LISTENING"') do (
    taskkill /f /pid %%p >nul 2>&1
    set FOUND=1
)

if %FOUND%==1 (
    echo [OK] Proxy stopped.
) else (
    echo [INFO] Proxy not running.
)
```

### 4.1 方式 A：CC Switch 写入 profile（适合已装 CC Switch 的用户）

1. CC Switch → Claude Desktop → 添加 AnyRouter 供应商（填 API key、勾选 supports1m）
2. **关键一步**：CC Switch 写入后，`inferenceGatewayBaseUrl` 默认是直连中转站，必须改成 `http://127.0.0.1:18123`（见下方 JSON）
3. 双击 `start.bat` 启动代理
4. 完全退出并重启 Claude Desktop

> ⚠️ 之后在 CC Switch 里再点切换/应用会覆盖 baseUrl，需要重新改一次。

找到 profile 文件（Windows 路径）：

```
%LOCALAPPDATA%\Claude-3p\configLibrary\00000000-0000-4000-8000-000000157210.json
```

（如不存在则按 `%LOCALAPPDATA%\Claude-3p\configLibrary\*.json` 找）

关键修改 —— `inferenceGatewayBaseUrl` 指向本地代理：

```json
{
  "coworkEgressAllowedHosts": ["*"],
  "disableDeploymentModeChooser": true,
  "inferenceGatewayApiKey": "sk-你的中转站KEY",
  "inferenceGatewayAuthScheme": "bearer",
  "inferenceGatewayBaseUrl": "http://127.0.0.1:18123",
  "inferenceGatewayHeaders": "[\"anthropic-beta: context-1m-2025-08-07\"]",
  "inferenceModels": [
    { "name": "claude-fable-5", "supports1m": true },
    "claude-haiku-4-5",
    { "name": "claude-opus-5", "supports1m": true },
    { "name": "claude-sonnet-5", "supports1m": true }
  ],
  "inferenceProvider": "gateway"
}
```

> 模型名按你中转站实际支持的填；`inferenceGatewayHeaders` 留着无害（有些模式能读）。

### 5. 重启 Claude Desktop

完全退出（托盘 Quit 或任务管理器结束所有 claude 进程）后重新打开，发消息即可。

### 4.2 方式 B：官方开发者模式 UI 配置

**注意：此方式要求能正常访问 Anthropic 官方服务（登录页），国内用户大概率被地区封锁卡在登录页，请直接用方式 C。**

1. 启动 Claude Desktop，菜单栏 `Help → Troubleshooting → Enable Developer Mode`（启用后自动重启）
2. `Developer → Configure third-party inference`，连接方式选 **Gateway**：
   - `Gateway base URL`：`http://127.0.0.1:18123`（指向本地代理，**不要**直接填中转站域名）
   - `Gateway API key`：你自己的中转站 key
   - `Gateway auth scheme`：`bearer`（或 auto）
   - 模型列表若未自动加载，手动添加中转站支持的模型 ID（如 `claude-opus-5`、`claude-sonnet-5`）
3. 点 `Apply locally`，按提示重启 Claude Desktop

### 4.3 方式 C：手动放置 profile 文件（无需登录 / 无需 CC Switch，国内用户推荐）

Claude Desktop 启动时检测到 `configLibrary` 下有 profile 文件，**直接进入第三方推理模式，跳过官方登录**。

1. 双击 `start.bat` 启动代理
2. 找到目录（没有就新建）：

```
%LOCALAPPDATA%\Claude-3p\configLibrary\
```

3. 在该目录下新建文件 `00000000-0000-4000-8000-000000157210.json`（文件名随意，沿用即可），内容：

```json
{
  "coworkEgressAllowedHosts": ["*"],
  "disableDeploymentModeChooser": true,
  "inferenceGatewayApiKey": "sk-你的中转站KEY",
  "inferenceGatewayAuthScheme": "bearer",
  "inferenceGatewayBaseUrl": "http://127.0.0.1:18123",
  "inferenceModels": [
    { "name": "claude-opus-5", "supports1m": true },
    { "name": "claude-sonnet-5", "supports1m": true },
    "claude-haiku-4-5"
  ],
  "inferenceProvider": "gateway"
}
```

> `inferenceModels` 按你中转站实际支持的模型填，模型名不用加 `[1m]` 后缀（代理已统一注入头）。

4. 启动 Claude Desktop → 自动进入 3P 模式（左下角显示 `Cowork 3P | Gateway`），无需官方账号登录
5. 若启动后仍停在官方登录页，检查 `%LOCALAPPDATA%\Claude\claude_desktop_config.json` 是否存在且内容为 `{"deploymentMode": "3p"}`，没有则创建

---

## 四、开机自启（Windows）

```bat
reg add "HKCU\Software\Microsoft\Windows\CurrentVersion\Run" /v "AnyRouter1mProxy" /t REG_SZ /d "\"C:\你的路径\pythonw.exe\" \"C:\你的路径\anyrouter-squeeze\proxy\anyrouter_1m_proxy.py\"" /f
```

或用任务计划程序：触发器=登录时，操作=启动 `start.bat`，条件=不勾选"只有在计算机使用交流电源时才启动"。

## 五、常见问题

| 问题 | 说明 |
|---|---|
| 报 429 Too Many Requests | **说明代理已生效**（过了 1m 检查）！中转站对 1m 模型限流较狠，多试几次/稍后再试 |
| 报 503 Service Unavailable | 中转站上游暂时不可用，稍后重试 |
| 还报 400 的 1m 错误 | 代理没启动：`netstat -ano | findstr 18123` 无输出则运行 `start.bat`；或 profile 的 baseUrl 没改对 |
| 换中转站了 | 改脚本里 `UPSTREAM_HOST`，重启代理 |
| CC Switch 重新应用配置 | 会重新生成 profile 覆盖 baseUrl，需要重新改一次 |

## 六、验证代理是否生效

```powershell
# 1. 代理日志（能看到每次请求的模型名和状态码）
Get-Content ".\proxy\logs\proxy.log" -Tail 20

# 2. 端口监听确认
netstat -ano | findstr 18123
```

日志样例（429 = 已通过 1m 检查，只是被限流）：

```
[2026-08-03 20:45:13] >> POST /v1/messages?beta=true model=claude-opus-5
[2026-08-03 20:45:17] << POST model=claude-opus-5 status=429
```

---

*原理：Anthropic 官方 1M 上下文要求请求携带 `anthropic-beta: context-1m-2025-08-07`；中转站按此头判定是否放行。Claude Desktop 3P 模式无法配置该头，本地代理在传输层强制注入，对客户端完全透明。*
