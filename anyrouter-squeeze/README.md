# anyrouter-squeeze —— LLM 客户端「兜底 / 自动重试」工具集

本目录汇集了针对不同客户端与中转站的「本地兜底、自动重试、无人值守」工具。
**按方案分为 4 个子目录，各自独立、互不合并。**

| 目录 | 方案 | 面向 | 入口 |
|------|------|------|------|
| `AnyRouter/` | AnyRouter 兜底（本地代理 + 限流自动重试） | Codex | `AnyRouter/anyroute_squeeze.py`（见 `AnyRouter/README.md`） |
| `OpenRouter/` | OpenRouter 兜底（本地代理 + 限流自动重试） | Piebald / Codex | `OpenRouter/openrouter_squeeze.py` |
| `Claude/` | Claude Desktop「1m 上下文」注入代理 | Claude Desktop + 中转站 | `Claude/proxy/anyrouter_1m_proxy.py`（见 `Claude/Claude-Desktop-AnyRouter-1m-修复指南.md`） |
| （顶层） | Devin CLI 限流自动续跑看门狗 | Devin CLI | `devin_terminal_watch.py`（见 `README-devin-terminal-watch.md`） |

## 各方案一句话

- **AnyRouter/ 与 OpenRouter/**：在本机起一个代理，客户端走它；遇限流/高负载自动带抖动重试，成功后再透传（免手动重试、不中断对话）。两者**完全独立**（不共享代码/配置）。
- **Claude/**：本地代理强制给请求注入 `anthropic-beta: context-1m-...` 头，解决 Claude Desktop 接 Anthropic 兼容中转站时的 1m 上下文 400 报错。
- **Devin（顶层 `devin_terminal_watch.py`）**：绑定**正在运行的 Devin CLI 终端**，检测到「免费模型限流」提示后，等窗口重置再自动注入「继续」，让整夜无人值守不中断。

> ⚠️ 注意：这些 devin 脚本**必须留在顶层** —— `devin_relay.py`（codex ↔ Devin CLI 的交互工具，非本工具集）会 `from devin_terminal_watch import ...`，二者需**同目录**。

## 说明

- **`Archive/`**：历史版本归档（`anyrouter-squeeze_1.5.1`）。
- **`mock_upstream.py`**：测试用的模拟上游。AnyRouter/ 与 OpenRouter/ **各留一份**，保证各方案自包含、测试可直接跑。
- **`HANDOVER.md`**：本项目（AnyRouter / OpenRouter）的踩坑与交接记录。
- 顶层若出现 `devin_relay*` 等文件，属**其它工具**，不归本工具集管理。

> 各方案请进入其子目录后再执行（脚本内部多用**相对文件名**引用同目录的辅助文件）。
