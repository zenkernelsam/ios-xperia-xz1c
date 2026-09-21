# AI 操作手册：跑需要人工输密码的命令（后台终端 + 轮询）

> 面向对象：带「后台终端 + 读取终端输出」能力的 agentic 编码工具（Qoder / Claude Code / Cursor 等，
> 各家工具名与参数不同，思路一致）。
> 读完之后，AI 应当能独立完成：**起一个需要 sudo 的命令 → 让用户在终端里输密码 → 读回结果并自检**，
> 而不是卡在 `sudo: no tty present` 或者傻等到超时。

---

## 一、为什么必须这么干

| 事实 | 后果 |
| --- | --- |
| `sudo` 默认要求**从终端（TTY）读密码** | AI 用非交互管道跑 `sudo` 会直接失败：`sudo: no tty present and no askpass program specified` |
| AI **不能也不应该**替用户输密码 | 必须把交互权交回人类 |
| 非交互命令 stdin 不是 TTY | 就算把命令挂起来等，用户也没地方输入 |

**结论**：把命令托管到一个**用户可见、可输入的真实交互式终端**，然后由 AI 轮询读它的输出。

---

## 二、Qoder 里的具体做法（三步）

### 第 1 步：后台起命令，拿到 terminal_id

```
Bash(
  command       = "cd /path/to/proj && sudo bash install.sh",
  is_background = true,     // 关键：不阻塞 AI，把终端交给用户
  has_risk      = true      // 有系统改动/权限提升时如实标注
)
→ 返回: "Command is running, terminal_id is 1"
```

`is_background = true` 的语义是「丢到 IDE 的终端面板里跑，别卡住我」。
这个终端是**真实交互式 PTY**，所以 `Password:` 提示会正常出现，用户点开就能输。

> 若当普通前台命令跑，stdin 不是 TTY，`sudo` 直接报错，用户根本没机会输入。

### 第 2 步：明确告诉用户「去哪个终端、要做什么」

AI 只能读输出、不能打字，所以必须把 `terminal_id` 翻译成用户能定位的位置，并给出**预期现象**：

```
「请在终端 1 输入密码（输入时不显示字符），我这边轮询等结果」
```

### 第 3 步：轮询读输出，直到完成

```
GetTerminalOutput(terminal_id = "1", wait_seconds = 45)   // 必要时再 90 / 120 / 150
```

`wait_seconds` 是「最多等这么久再返回最新输出」。拿到输出后做两件事：

1. **判断状态**：还在 `Password:` → 继续等并提醒；出现命令输出/提示符 → 已结束
2. **独立复核**：不要只信脚本自己打印的成功字样，另跑一条只读命令验证（见第四节）

---

## 三、用户侧配合清单（AI 应主动交代）

- 终端位置：`terminal_id` 对应哪个面板
- 要输入什么、是否会回显（密码不回显）
- 预期现象（出现 `Password:` → 消失 → 出现自检输出）
- 大概需要多久（提示用户「装完我会报结果」）

---

## 四、输出判读与验收纪律

**不要把「还挂在 Password:」当成失败**：命令会静静等待，既不超时也不退出，只能靠轮询发现「还没动」。

**验收必须是独立命令，且要检查状态字段**：

```bash
# 反例：只看退出码 / 只 grep 关键字，会漏掉「格式对但语义错」的结果
# 正例：关键服务类断言必须读机器可判定的状态字段
dig @127.0.0.1 example.local | grep -E "status:"      # 别只看内容，要看 status 是否为 NOERROR
launchctl print system/<label> | grep -E "state =|runs ="
tail -n 20 /var/log/<service>.log
```

> 教训：曾因只用 `dig +short`（它不检查 RCODE）验收本地 DNS，把 FORMERR 当成成功，白排查了好几轮。

---

## 五、实测坑位清单

| 坑 | 说明 / 对策 |
| --- | --- |
| `sudo` 凭据**按 TTY 缓存**（默认 5 分钟） | 同一终端里连跑第二次不会再问密码；想省用户一次输入就把多件事合并到一次调用 |
| 后台进程寿命**跟着终端** | IDE 会话/终端关掉进程就没了；重要服务要装成 LaunchDaemon/systemd 而不是靠后台终端 |
| 轮询间隔 | 建议 30~150s。太短刷屏、太迟钝；等待期间 AI 是被阻塞的 |
| **绝不要** `sudo -S` 从 stdin 喂密码 | 既把密码写进命令历史/日志，又容易失败 |
| `pkill` 别用模糊关键字 | 用足够精确的 pattern，避免误杀同名进程 |
| 命令里含中文/空格路径 | 先 `find` 定位真实路径再引用，别凭拼写猜 |
| 一次会话里既改文件又跑依赖它的命令 | 先确认写入完成再执行，否则可能读到旧内容 |

---

## 六、非 Qoder 的等价方案（想让脚本脱离 IDE 也能跑）

```bash
# 1) 最朴素：用户自己开终端跑，AI 只负责写脚本 + 事后验证
sudo bash install.sh

# 2) macOS 弹一个真 GUI 终端（系统自带 osascript）
osascript -e 'tell app "Terminal" to do script "sudo bash /path/install.sh"'

# 3) 不依赖 TTY：用图形/脚本程序提供密码
export SUDO_ASKPASS=/path/to/askpass.sh
sudo -A bash install.sh

# 4) 全自动应答
expect -c 'spawn sudo bash install.sh; expect "Password:"; send "xxx\r"; interact'
```

第 5 种：`visudo` 给**具体某条命令**配 `NOPASSWD`（限定到最小命令范围）。属于降低安全性，谨慎使用。

**推论**：在**没有可见终端的 headless 环境**里，「后台终端 + 轮询」跑不通，只能走 `SUDO_ASKPASS` / `expect` / `NOPASSWD`。

---

## 七、给 AI 的行为准则

1. **能免 sudo 就免**：先 `sudo -n true` 探测是否有缓存凭据（`&& echo CACHED || echo EXPIRED`）
2. **一次密码，办完多件事**：把安装 + 自检 + 状态确认合并到一次调用，别让用户反复输
3. **如实标注风险**：有系统级改动时把风险参数置真，并在说明里写清会改什么、怎么回滚
4. **等待期间不要刷屏**：用一次长轮询代替多次短轮询
5. **结尾必须给出**：改了什么、怎么验证、怎么回滚

---

## 八、真实案例回放（iPad 上的 macOS 虚拟机打通 oes.local）

背景：虚拟机网络是 Apple VZ NAT，宿主是 iPadOS，无法桥接；需要装两个 root LaunchDaemon（同步服务 + 本地权威 DNS）。

```
第 1 次: Bash(cmd="cd <dir> && sudo bash install.sh", is_background=true) → terminal_id 1
         → 轮询 GetTerminalOutput(1, 45) → 读到 Password: 未动 → 提醒用户
         → 再轮询 GetTerminalOutput(1, 45) → 安装完成，读到 5 项自检结果
第 2、3 次: 同一终端 sudo 时间戳仍在有效期内 → 不再询问密码，直接跑完
```

安装脚本自带 5 项自检（`/etc/hosts` 托管块 / 本地 DNS `status: NOERROR` / 上游转发 / 系统 DNS 与
`resolv.conf` / 双栈解析耗时），AI 只需把输出读回来 + 再补一条独立验证命令即可交付。

---

## 九、一句话总结

> **`sudo` 要 TTY，AI 给不了自己，就把命令交给用户能看见的终端，然后轮询读回来。**
> 接口是 IDE 的，机制是 POSIX 的 —— 换个工具照样能用，只是调用名不同。
