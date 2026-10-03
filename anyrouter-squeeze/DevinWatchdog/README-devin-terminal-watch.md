# Devin 终端看门狗 —— 绑定「正在跑的 devin 终端」自动续跑（方案 B+）

> 解决 Devin CLI 整夜无人值守时，被**免费模型 2 分钟限流**打断、需手动补消息的问题。
> 脚本：`devin_terminal_watch.py`（本目录，纯标准库，Windows）
> 状态：**已在真机端到端验证成功**（见文末「验证记录」）

---

## 一、它做什么

不去改 Devin、不抓包、不装 CA、不装 MCP。它**直接绑定你已经开着的那个 devin 终端**：

1. 每 N 秒把目标 devin 终端的**当前屏幕**抓下来（= 你要的「最后三十行」）；
2. 若出现限流特征（`Reached free model rate limit` / `Send a message to retry` …）；
3. **等到窗口重置**（解析屏幕里的 `reset in N minutes/seconds`，默认约 120s + 余量）；
4. 往那个终端**注入** `Please continue and non-stop` + 回车；
5. 冷却一段时间防重复。

Devin 侧完全无感：它只是「收到了一条用户消息」，对话从断点继续，整夜推进不中断。

## 二、原理（已实测可行的两把钥匙）

Windows 上，一个进程可以 `AttachConsole` 到**另一个已存在进程**的 console：

| 能力 | Win32 API | 实测 |
|------|-----------|------|
| 读那块终端的当前屏幕 | `AttachConsole` + `ReadConsoleOutputCharacterW` | ✅ 在你的真 devin 上读到画面 |
| 往那块终端注入按键 | `AttachConsole` + `WriteConsoleInputW` | ✅ 注入后 devin 收到并提交 |

> 对比：`winterm-mcp`（你贴的 capecoma 仓库）= `cmd /c` + 内部 buffer + `taskkill node`，**无法 attach 现有终端**；
> npm 上的 `winterm-mcp`（fietiger）= node-pty，能交互但**只能新起进程**。它们都替代不了上面的 `AttachConsole` 路子。

## 三、用法

```bat
:: 0) 先看有哪些 devin 终端、各自屏幕末尾（确认能看到目标）
python devin_terminal_watch.py --list

:: 1) 干跑：只检测 + 打印，不注入
python devin_terminal_watch.py --once --dry-run

:: 2) 正式看门狗（自动识别「正在跑 Devin CLI 的终端」，排除 Devin Desktop；每 20s 扫一次）
python devin_terminal_watch.py

:: 3) 只盯某个 pid / 调参 / 落盘日志
python devin_terminal_watch.py --pid 22136 --interval 15 --log-file devin_watch.log

:: 4) 真机注入自测：往输入框打标记(**不回车**) → 读回确认 → 退格清除
python devin_terminal_watch.py --selftest

:: 5) 调试：向首个目标终端发一个单独回车并回显屏幕
python devin_terminal_watch.py --press-enter
```

**自动识别规则（v1.1.0）**：默认只盯「正在运行 Devin CLI 的终端」，规则是——
- 只看可执行文件为**CLI 二进制**（`…\windsurf\devin\bin\devin.exe`）的进程；
- 排除命令行含 `acp` 的进程（Devin Desktop 用的 ACP 代理）；
- Devin Desktop 的 Electron（`…\Programs\Devin\Devin.exe`）路径不同 → 天然排除。

并且**每轮都会重新识别**，所以**终端重启/新开都能自动跟上**，无需手动填 pid。

## 四、参数

| 参数 | 默认 | 说明 |
|------|------|------|
| `--pid` | 自动识别 CLI 终端 | 只盯指定 pid（可重复）；不给则自动识别 Devin CLI 终端并排除 Desktop |
| `--interval` | `20` | 轮询间隔秒 |
| `--lines` | `40` | 每次扫描末尾行数 |
| `--wait` | `130` | 限流后基础等待秒；`0`=命中即注入（不等待） |
| `--margin` / `--wait-jitter` | `10` / `10` | 解析到 reset 时间后的保险秒 / 抖动秒 |
| `--continue-text` | `Please continue and non-stop` | 命中限流后注入的消息 |
| `--enter-delay` | `0.6` | **正文与回车之间的间隔秒**（关键，见坑 #1） |
| `--cooldown` | `180` | 同一终端两次注入最小间隔秒 |
| `--dry-run` / `--once` | | 只检测不注入 / 只扫一轮 |
| `--list` / `--selftest` / `--press-enter` | | 见上文 |
| `--log-file` | 无 | 日志双写文件 |

## 五、踩坑记录（都已在真机复现并修复）

1. **正文+回车一口气灌入 → 被当成「粘贴」→ 回车只算换行，消息发不出去。**
   现象：输入框里留下一行 `❯ Please continue and non-stop` 却不动。
   修复：**分两次注入**——先发正文，`--enter-delay`(默认0.6s) 后再**单独**发一个回车。
   实测：单独回车 → 立刻提交，devin 进入 `Typing/Thinking`。

2. **恢复后限流提示仍留在滚动缓冲区 → 会被误判为「又限流」而反复注入。**
   修复：只要当前屏出现「正在跑」标记 `esc twice to interrupt`（即 `Thinking · Ns` / `Typing · Ns`）就跳过。
   配合 `--cooldown` 双保险。

3. **后台运行若 stdout 是被中途关闭的管道 → 逐秒写 `\r` 会 BrokenPipe 静默崩退。**
   现象：后台跑一会儿就没了，日志停在某行不动。
   修复：倒计时改成「开始时打一行 + 静默 sleep」，并在日志写入处加保护；后台请用 `Start-Process` 重定向到文件（见第八节）。

4. **后台看门狗“弹黑框”闪一下 —— 子进程没加 `CREATE_NO_WINDOW`。**
   现象：无控制台的后台看门狗每轮（每 20s）闪出一个小黑窗又消失。
   原因：看门狗自身无控制台，它用 `subprocess` 起 `powershell.exe` 查进程时，Windows 会给这个控制台子程序**新建一个控制台窗口**。
   修复：该子进程加 `creationflags=subprocess.CREATE_NO_WINDOW`。

（另：中文 Windows 下日志需强制 UTF-8，否则 `⚠/❯` 触发 GBK 编码崩线程——脚本已内置。）

## 六、Mac 等价做法（复现你的原设想）

Mac 上无法用 `AttachConsole`，等价物是终端多路复用器/iTerm API：

- **tmux**（通用）：把 devin 开在 tmux 里 →
  读屏 `tmux capture-pane -t devin -p | tail -40`；注入 `tmux send-keys -t devin "Please continue and non-stop" Enter`。
  `send-keys` 的 `Enter` 是独立按键，天然没有坑 #1。
- **iTerm2**：用其 Python API（`it2`）读 session 画面 + `send_text` 注入。

逻辑与参数与本脚本一致，只是「读屏/注入」两个原语换成 tmux/iTerm。

> ✅ **已落地**：MAC 版已按 iTerm2 官方 Python API 实现，见 `DevinWatchdog_mac/` 目录
> （`devin_iterm_watch.py` 与 `README-devin-iterm-watch.md`，真机端到端验证通过）。

## 七、安全与注意

- **只在检测到限流特征时才注入**；正常工作时绝不发消息。
- 脚本**只读屏 + 注入按键**，不删会话、不改文件、不动 `sessions.db`。
- 多个 devin 终端时按屏幕内容去重，同一块屏幕只处理一次。
- 目标进程需是「控制台进程」（在 Windows Terminal / conhost 里跑的 devin 才行）。

## 八、让它常驻运行（关键！）

看门狗是**常驻进程**：**必须一直开着它**，才会在限流时「自动续跑」。它不会自己后台守着。

- **你自己开一个终端跑**（推荐，能实时看日志）：
  ```bat
  cd C:\Users\Cisco He\Desktop\Git\Patch\anyrouter-squeeze
  python devin_terminal_watch.py --log-file devin_watch.log
  ```
- **脱离式后台常驻**（无窗口、跨会话存活）：
  ```powershell
  Start-Process python -ArgumentList 'devin_terminal_watch.py','--log-file','devin_watch.log' `
    -WorkingDirectory 'C:\Users\Cisco He\Desktop\Git\Patch\anyrouter-squeeze' `
    -WindowStyle Hidden -RedirectStandardOutput devin_watch.stdout.log -RedirectStandardError devin_watch.stderr.log
  ```
- **查看 / 停止**：
  ```powershell
  Get-Process python | Select-Object Id,StartTime    # 看有没有看门狗的 python
  Stop-Process -Id <pid>                             # 停止
  ```

---

## 验证记录（2026-09-30，真机）

- `--list` 读到两个正在跑的 devin 会话（Notability / ShadowCore-Windows），并**实时抓到二者同时处于限流状态**。
- `AttachConsole` + `ReadConsoleOutputCharacterW` → 成功读到屏幕（`Thinking · 10m 46s`、`Context 109k/262k`）。
- `AttachConsole` + `WriteConsoleInputW` → 成功注入文本；修复回车后**单独回车成功提交**：
  - PID 22136/22976（Notability）→ 提交后 `⚡ Thinking · 1s` → 复活
  - PID 33320/27780（ShadowCore）→ 提交后 `✎ Typing · 1s` → 复活
- 修复坑 #2 后，`--once` 在两任务运行中正确**全部跳过、零误注入**。
