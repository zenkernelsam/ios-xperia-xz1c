# Devin Desktop 渲染进程 OOM 崩溃：排查与修复记录

> 记录日期：2026-09-29
> 主机：Windows 11 23H2 ｜ 32 GB RAM ｜ 1 TB NVMe SSD
> 产品：Devin Desktop v1.126.0（基于 Windsurf / VSCode 分支，Exafunction）

---

## 1. 现象

- 窗口**频繁崩溃**，高峰期约每 **30–60 分钟**一次（9/26 单日约 10 次）。
- 崩溃后该窗口的**扩展宿主（Extension Host）随之退出**，导致其中运行的 **Agent 任务被中断**。
- 目标是：`无法根治也要让 AI 对话不因窗口崩溃而中断`。

---

## 2. 关键日志位置

| 内容 | 路径 |
|------|------|
| 主进程日志（崩溃原因） | `%APPDATA%\Devin\logs\<会话>\main.log` |
| 窗口渲染日志（内存埋点） | `%APPDATA%\Devin\logs\<会话>\windowN\renderer.log` |
| ACP/Agent 日志 | `%APPDATA%\Devin\logs\<会话>\windowN\exthost\output_logging_*\3-Devin ACP devin-cli.log` |

**main.log 关键报错：**

```
[error] CodeWindow: renderer process gone (reason: oom, code: -536870904)
[info]  Extension host with pid XXXXX exited with code: 0
```

**renderer.log 关键埋点（Windsurf 自带 `[rendererMemory]`）：**

```
[rendererMemory] tier=critical heap=4103/4096MiB 100% dom=2515 sessions=2 msgs=1000 ... load=replay/acp-req-.../59740r
```

---

## 3. 根因分析

1. **直接原因：渲染进程 V8 堆上限 = 4096 MiB，堆涨到上限被杀。**
   `heap=4103/4096MiB 100%`，`code: -536870904`（0xE0000008）即 Chromium 判定的 OOM 终止。

2. **触发原因：超长会话使堆单调增长。**
   日志出现 `load=replay/.../59740r`、`msgs=53950`、`retained=8063MiB` —— 单个会话累积数万条消息、回放数万个事件，把渲染堆顶满。

3. **加剧因素：多窗口 + 内存紧张。**
   观察到同时 **7 个窗口 / 24 个 `Devin.exe` 进程 / 合计 8.3 GB**；系统 commit 一度到 39.7/58.8 GB，物理内存仅剩 ~10 GB。

4. **权威印证（官方 issue）**：`Exafunction/codeium#346` 记录了完全相同的崩溃特征，与上游 `VSCode#300339` 一致——根因是 **聊天工具调用(tool invocation)渲染路径的事件监听器泄漏**（`trackToolState/updateTitle/appendToolInvocation` 未释放），**泄漏量与工具调用次数成正比**（grep/read/exec 越多、崩得越快）。该 issue 明确：4GB 为 V8 指针压缩的**编译期硬顶、运行时不可更改**；`--max-old-space-size=4096` 只能延长跑道、不能根治。

> 结论：**不是物理内存绝对不足，而是渲染进程堆上限（4GB）被撑爆**。窗口渲染进程一死，扩展宿主与 `devin-cli` Agent 一并被回收 → 对话中断。

---

## 4. 修复措施（三处）

### 4.1 抬高渲染堆上限 —— ❌ 不可行（已实测否定）

> **重要更正**：最初设想用 `--js-flags=--max-old-space-size=8192` 把渲染堆从 4GB 抬到 8GB，**实测无效，此路不通**。

- **硬事实**：Chromium 渲染进程启用 V8 **指针压缩（pointer compression）**，堆上限被硬封顶在 ~4GB。`--js-flags=--max-old-space-size` 对渲染进程**只能调小、不能调大**。
- **实测证据**：把参数写入正确的 `C:\Users\<用户名>\.devin\argv.json` 并完全重启后，渲染进程命令行里**确实出现** `--js-flags=--max-old-space-size=8192`，但 `renderer.log` 的 `[rendererMemory]` 分母**仍是 4096**。
- **外部印证**：Electron issue #41248（jsHeapSizeLimit 不变）、淘宝直播客户端 OOM 治理文章（设 8192 不生效）、StackOverflow（只能减小不能增大），以及本项目官方 `Exafunction/codeium#346`（明确 4GB 为编译期硬顶、max-old-space-size=4096 仅延长跑道）均确认此限制。
- **附带记录——`argv.json` 的正确路径**：`C:\Users\<用户名>\.devin\argv.json`（由 `homedir() + product.json 的 dataFolderName(".devin")` 决定），**不是** `%APPDATA%\Devin\argv.json`（用户数据目录）；放错位置不会被读取。

结论：**放弃提升堆上限，转向降低堆占用**（见 §6）。

### 4.2 扩大系统页面文件（抬高 commit limit）

- 由「自动管理」改为**固定大小**：初始 `40960 MB` / 最大 `81920 MB`（C 盘 SSD，剩余空间充足）。
- 效果：commit 上限 58.8 GB → **71.8 GB**（初始档），减少系统级 OOM。
- 需要**管理员权限 + 重启 Windows** 生效。

参考脚本（管理员运行）：

```powershell
$ErrorActionPreference = 'Stop'
$cs = Get-CimInstance Win32_ComputerSystem
if ($cs.AutomaticManagedPagefile) {
    Set-CimInstance -InputObject $cs -Property @{ AutomaticManagedPagefile = $false }
}
$pf = @(Get-CimInstance Win32_PageFileSetting -ErrorAction SilentlyContinue)
if ($pf.Count -gt 0) {
    Set-CimInstance -InputObject $pf[0] -Property @{ InitialSize = 40960; MaximumSize = 81920 }
} else {
    New-CimInstance -ClassName Win32_PageFileSetting -Property @{ Name='C:\pagefile.sys'; InitialSize=40960; MaximumSize=81920 }
}
Get-CimInstance Win32_PageFileSetting | Format-List Name,InitialSize,MaximumSize
```

> 用管理员 PowerShell 执行；执行后重启系统。

### 4.3 降低索引/文件监视内存

- 文件：`%APPDATA%\Devin\User\settings.json`（改前已备份为 `settings.json.bak-20260929`）
- 追加：

```jsonc
{
  "files.watcherExclude": {
    "**/.git/objects/**": true,
    "**/.git/subtree-cache/**": true,
    "**/node_modules/**": true,
    "**/.gradle/**": true,
    "**/build/**": true,
    "**/dist/**": true,
    "**/out/**": true,
    "**/target/**": true,
    "**/.venv/**": true,
    "**/.dart_tool/**": true,
    "**/oh_modules/**": true,
    "**/decompiled*/**": true
  },
  "search.exclude": {
    "**/node_modules": true,
    "**/.gradle": true,
    "**/build": true,
    "**/dist": true,
    "**/target": true,
    "**/.dart_tool": true,
    "**/oh_modules": true,
    "**/decompiled*": true
  },
  "search.followSymlinks": false
}
```

---

## 5. 验证方法

| 项 | 方法 | 期望 |
|----|------|------|
| 堆上限 | 看最新 `windowN\renderer.log` 的 `[rendererMemory]` | 分母**仍为 4096**（4GB 硬顶，改不动） |
| 页面文件 | `Get-CimInstance Win32_PageFileSetting` | `Initial=40960 Max=81920` |
| commit 上限 | 任务管理器→性能→内存→「已提交」上限 | ~72 GB |

---

## 6. 使用注意事项（决定最终稳定性）

- **一个窗口只跑一个任务**：每个窗口渲染进程各自受 4 GB 堆所限，多开易爆。
- **长对话适时开新会话（最有效）**：泄漏量与工具调用次数成正比，**开新会话可清空已泄漏的监听器**（代价是丢上下文）。任务告一段落即新开（命令面板 `devin.newConversation`）。
- **崩溃后不要继续/重新加载旧会话**：重新渲染历史会**重新创建泄漏**，导致崩溃越来越频繁。
- 崩溃发生后，观察 `main.log` 的 `reason: oom` 频率是否显著下降。

---

## 7. 回滚方法

| 改动 | 回滚 |
|------|------|
| `argv.json` 的 js-flags | 删除该行或删除文件 |
| settings.json 排除项 | 用 `settings.json.bak-20260929` 覆盖 |
| 页面文件 | 系统属性→高级→性能→高级→虚拟内存，改回「自动管理」 |

---

## 8. 时间线 / 状态

- 2026-09-29：定位为渲染进程堆爆（4GB 上限）。
- 2026-09-29：尝试用 `argv.json` 的 `js-flags` 提到 8GB —— **实测无效**（4GB 为指针压缩硬顶，无法提升）。
- 已落地且有效：页面文件固定 40/80G（commit 上限 58.8G→71.8G）、settings.json 的 watcher/search 排除。
- 最终结论：**无法靠配置提升渲染堆上限**；只能通过「单窗口 + 长对话及时开新会话」降低堆占用，或对长任务改用 Devin CLI 使 Agent 脱离窗口运行。

---

## 9. 迁移到 Devin CLI（长任务推荐）

桌面端内部就是调用同一份 `devin.exe`（ACP 模式），因此 CLI 与桌面端**共用**：Agent 引擎、会话库、用户级 MCP 配置。

### 位置
- CLI 可执行：`...\Programs\Devin\resources\app\extensions\windsurf\devin\bin\devin.exe`（v3000.10.48），已加入用户 PATH。
- 会话库：`%APPDATA%\Devin\cli\sessions.db`（桌面端对话即存于此，**无需移植**）。
- 用户级 MCP：`%APPDATA%\Devin\mcp_config.json`（与 CLI 文档所说的 `%APPDATA%\devin\mcp_config.json` 是同一个文件，Windows 大小写不敏感）。

### 续接桌面对话
```powershell
cd <工作目录>          # 会话按工作目录归类，必须一致
devin auth login       # 首次：CLI 登录独立于桌面端
devin -c               # 续最近
devin -r <session-id>  # 按 id 续（id 形如 aspiring-lentil）
devin list             # 列出当前目录会话
```

### MCP
- **配置无需重做**（共用用户级 `mcp_config.json`；实测 `devin mcp list` 已含 ida-pro-mcp / dart / deveco-mcp）。
- **仅 OAuth 型远程 MCP 需各自登录**：`devin mcp login <name>`（stdio 型服务器不需要）。
- CLI 另可读项目级 `.devin/mcp_config.json`、`.devin/mcp_config.local.json`，并自动 import Cursor/Windsurf/Claude/OpenCode/Zed 的 MCP 配置。

### 注意
- 续接同一会话前先**完全关闭桌面端**，避免争用 `sessions.db`。
- 权限模式：桌面端用 `bypass`；CLI 默认 `auto`，可用 `--permission-mode bypass` 对齐（风险自负），或 `--sandbox --permission-mode autonomous` 更安全。
- CLI 无渲染进程，**不受 `reason: oom` 渲染堆崩溃影响**。
