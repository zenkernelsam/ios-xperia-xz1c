# PQH 中转站 —— 1m 上下文注入代理

由 `../proxy/anyrouter_1m_proxy.py` **克隆**而来，作用相同：在本地做「透明转发 + 强制注入请求头」，
让 Claude Desktop 3P(Gateway) 模式能正常请求 **PQH** 的 Anthropic 兼容端点（`/v1/messages`）。

```
Claude Desktop(3P) ──► http://127.0.0.1:18123（本代理）──► 注入 anthropic-beta ──► pqh.ai
```

## 文件
| 文件 | 作用 |
|---|---|
| `pqh_1m_proxy.py` | 代理主程序（纯标准库，零依赖） |
| `start.bat` | 启动（无窗口，重复运行自动跳过；监听 18123） |
| `stop.bat` | 停止 |
| `logs/proxy.log` | 运行日志（自动生成） |

## 与 AnyRouter 版的差异
- 上游 `UPSTREAM_HOST = pqh.ai`；监听端口 **18123**（**与 AnyRouter 版一致** → 可复用同一份 Claude Desktop 配置；两者**互斥**，同时只能开一个）。
- `INJECT_BETA`：是否注入 `anthropic-beta: context-1m-2025-08-07`。**PQH 若不需要/报 400，改成 `False`。**
- `FORCE_MODEL`：可选，设为 `'claude-opus-5-5'` 即强制该模型；默认 `None`（透传客户端所发模型）。

## 用法
1. 双击 `start.bat`（或 `pythonw pqh_1m_proxy.py`）。
2. 在 Claude Desktop 的 3P profile（`%LOCALAPPDATA%\Claude-3p\configLibrary\*.json`）里，把
   `inferenceGatewayBaseUrl` 指向本代理，并把模型填成 PQH 的模型名：

```json
{
  "coworkEgressAllowedHosts": ["*"],
  "disableDeploymentModeChooser": true,
  "inferenceGatewayApiKey": "你的PQH_KEY",
  "inferenceGatewayAuthScheme": "bearer",
  "inferenceGatewayBaseUrl": "http://127.0.0.1:18123",
  "inferenceModels": [
    { "name": "claude-opus-5-5", "supports1m": true }
  ],
  "inferenceProvider": "gateway"
}
```

3. 完全退出并重启 Claude Desktop。

## 验证
```powershell
netstat -ano | findstr 18123
Get-Content ".\logs\proxy.log" -Tail 20
```

> 详见 `../Claude-Desktop-AnyRouter-1m-修复指南.md`（原理完全一致，仅上游与端口不同）。
