# IDA Pro MCP 安装到 Piebald 完整指南

> 本文档记录了在 macOS 上将 **IDA Pro MCP** 安装并配置到 **Piebald**（AI 编程助手）的完整过程，供 Windows 环境参考学习。

---

## 一、核心信息速览

| 项目 | 说明 |
|------|------|
| **MCP 项目** | [mrexodia/ida-pro-mcp](https://github.com/mrexodia/ida-pro-mcp)（GitHub 11.3k+ stars） |
| **IDA 版本** | IDA Professional 9.2（也支持 9.x 系列） |
| **Python 版本** | Python **3.12**（项目要求 **≥ 3.11**，必须高于 IDA 自带/系统默认的 3.9） |
| **Python 管理工具** | **uv**（Astral 出品，跨平台） |
| **MCP 客户端** | Piebald（agentic AI 开发工具，支持远程 HTTP MCP） |
| **连接方式** | GUI 模式：MCP 服务器运行在 IDA 内部，通过 HTTP `http://127.0.0.1:13337/mcp` 对外提供 |
| **可用工具数** | 66 个（decompile、disasm、list_funcs、patch_asm、rename、find_bytes 等） |

---

## 二、原理架构

```
┌─────────────────────────┐
│   Piebald (MCP 客户端)   │
│   Settings → MCP Servers │
└────────────┬────────────┘
             │  HTTP (streamable)
             ▼
  http://127.0.0.1:13337/mcp
             │
┌────────────┴────────────┐
│      IDA Pro 9.2        │
│   ┌──────────────────┐  │
│   │ ida_mcp 插件      │  │  ← 运行在 IDA 内部
│   │ (Python 3.12)    │  │
│   └──────────────────┘  │
└─────────────────────────┘
```

**关键点**：MCP 服务器**不是独立进程**，而是 IDA 插件在 IDA 内部启动的一个 HTTP 服务。所以：
- 必须**保持 IDA 打开**，MCP 才能工作
- 插件分析的是**当前 IDA 打开的二进制文件**
- 大文件自动分析期间 MCP 可能暂时无响应（正常现象）

---

## 三、安装步骤（macOS 实测流程）

### Step 1：安装 uv（Python 包/环境管理工具）

```bash
curl -LsSf https://astral.sh/uv/install.sh | sh
# 安装后确保 ~/.local/bin 在 PATH 中
export PATH="$HOME/.local/bin:$PATH"
uv --version
```

> **Windows 安装 uv**：
> ```powershell
> powershell -ExecutionPolicy ByPass -c "irm https://astral.sh/uv/install.ps1 | iex"
> ```
> 安装后添加到 PATH：`%USERPROFILE%\.local\bin`

### Step 2：安装 Python 3.12（项目要求 ≥3.11）

```bash
uv python install 3.12
uv python find 3.12   # 确认安装位置
```

> ⚠️ **为什么必须升级 Python？**
> IDA 默认使用的是系统/安装时捆绑的 Python（macOS 上是 Xcode 的 3.9，Windows 上可能是 3.8/3.9）。
> 而 `ida-pro-mcp` 使用了 `X | Y` 联合类型等**新语法**，在 3.9 下无法加载，IDA 会**静默跳过该插件**（无任何报错）。
> 这是最常见的"插件装了但不生效"的原因！

### Step 3：激活 idalib（IDA Python 库）

```bash
# macOS
uv run --python 3.12 "/Applications/IDA Professional 9.2.app/Contents/MacOS/idalib/python/py-activate-idalib.py"
# Windows
uv run "C:\Program Files\IDA Professional 9.x\idalib\python\py-activate-idalib.py"
```

这个脚本只会把 IDA 安装目录写入 `~/.idapro/ida-config.json`（安全无害）。

### Step 4：安装 ida-pro-mcp 包

```bash
uv tool install "ida-pro-mcp @ git+https://github.com/mrexodia/ida-pro-mcp"
```

安装后会提供 4 个命令：
- `ida-pro-mcp`（GUI 模式服务器 + 安装器）
- `idalib-mcp`（headless 模式服务器）
- `ida-mcp-test` / `ida-mcp-trace-dump`（测试工具）

### Step 5：安装 IDA 插件

```bash
ida-pro-mcp --install
```

默认安装到用户插件目录 `~/.idapro/plugins/`（Windows 是 `%APPDATA%\Hex-Rays\IDA Pro\plugins`）。

> ⚠️ **macOS 特别注意**：如果只装到 `~/.idapro/plugins/` 却没被加载，可以**直接把插件复制到 IDA 运行目录**（Windows 用户的习惯做法，效果最直接）：
> ```bash
> SP=~/.local/share/uv/tools/ida-pro-mcp/lib/python3.12/site-packages/ida_pro_mcp
> cp "$SP/ida_mcp.py" "/Applications/IDA Professional 9.2.app/Contents/MacOS/plugins/"
> cp -R "$SP/ida_mcp" "/Applications/IDA Professional 9.2.app/Contents/MacOS/plugins/"
> ```
> Windows 对应目录：`C:\Program Files\IDA Professional 9.x\plugins`

### Step 6：用 idapyswitch 切换 IDA 到 Python 3.12（关键！）

IDA 自带 `idapyswitch` 工具用于选择 Python 运行时：

```bash
# macOS / Linux
"/Applications/IDA Professional 9.2.app/Contents/MacOS/idapyswitch" \
  -s "/Users/<你的用户名>/.local/share/uv/python/cpython-3.12-macos-aarch64-none/lib/libpython3.12.dylib" \
  -k   # -k 表示跳过 python-config
```

> **Windows 切换方法**：在 IDA 安装目录运行 `idapyswitch.exe`，交互式选择 Python 3.11/3.12。也可用命令行：
> ```powershell
> cd "C:\Program Files\IDA Professional 9.x"
> .\idapyswitch.exe   # 交互式选择
> ```

**验证是否切换成功**：查看 IDA 配置文件（macOS 是 `~/.idapro/ida.reg`，Windows 是注册表），确认 `Python3TargetDLL` 指向 Python 3.12。

### Step 7：在 Piebald 中添加 MCP 服务器

1. 打开 **Piebald** → **Settings（设置）→ MCP Servers**
2. 点击 **Add → Add Server**
3. 填写：
   - **Name**: `IDA Pro MCP`
   - **Transport Type**: `HTTP`
   - **URL**: `http://127.0.0.1:13337/mcp`
4. 点击 **Create Server**

或者用 **Paste JSON** 方式直接粘贴：

```json
{
  "mcpServers": {
    "ida-pro-mcp": {
      "type": "http",
      "url": "http://127.0.0.1:13337/mcp"
    }
  }
}
```

> **其他 MCP 客户端配置**：运行 `ida-pro-mcp --config` 可生成各客户端的配置 JSON（支持 Claude、Cursor、VS Code、Codex 等）。

### Step 8：验证

1. **重启 IDA**，打开一个二进制文件
2. 观察 IDA Output 窗口出现 `[MCP] Autostarting server...` 和 `Config: http://127.0.0.1:13337/config.html`
3. 检查端口监听：
   ```bash
   lsof -i :13337   # macOS
   netstat -ano | findstr 13337   # Windows
   ```
4. 在 Piebald 中确认 MCP 服务器显示已连接，可调用 `server_health` / `list_funcs` 验证

---

## 四、遇到问题的排查清单

| 症状 | 可能原因 | 解决办法 |
|------|---------|---------|
| 插件装了但 IDA 里看不到 MCP 菜单 | **IDA 用了旧版 Python（<3.11）** | 用 `idapyswitch` 切到 Python 3.12，重启 IDA |
| 端口 13337 未监听 | 插件没加载 / 自动启动关闭 | 菜单 Edit → Plugins → MCP（Ctrl+Option+M）手动启动 |
| MCP 连接超时无响应 | 大程序自动分析进行中 | 等分析跑完（看 IDA CPU 占用），或先关掉自动分析 |
| 找不到函数 | macOS 符号带下划线前缀 | 用 `_main` 而非 `main` |
| headless (idalib-mcp) 卡住 | idalib 兼容性问题 | 改用 GUI 模式（推荐） |

---

## 五、常用 MCP 工具（66 个）示例

```text
server_health    — 服务器/数据库健康状态
list_funcs       — 列出函数（可过滤、分页）
lookup_funcs     — 按地址/名字查函数
decompile        — 反编译函数（Hex-Rays）
disasm           — 反汇编函数（含参数/栈帧）
xrefs_to         — 交叉引用
callees          — 调用关系
get_string       — 读取字符串
get_bytes        — 读取原始字节
find_bytes       — 查找字节模式
find_regex       — 正则搜索字符串
patch_asm        — 汇编级补丁
rename           — 批量重命名
set_comments     — 添加注释
declare_type     — 声明类型
int_convert      — 进制转换（LLM 必备，避免幻觉）
```

---

## 六、Windows 环境使用提示

1. **Python**：建议直接用 uv 安装 3.12（`uv python install 3.12`），并确保 IDA 用 `idapyswitch.exe` 指向它
2. **路径差异**：
   - IDA 插件目录：`C:\Program Files\IDA Professional 9.x\plugins`
   - 用户插件目录：`%APPDATA%\Hex-Rays\IDA Pro\plugins`
   - idalib 激活脚本：`C:\Program Files\IDA Professional 9.x\idalib\python\py-activate-idalib.py`
3. **Piebald 配置方式完全相同**（HTTP + URL），因为 MCP 是跨平台协议
4. **防火墙**：如果 IDA 和 Piebald 在不同机器，需要放行 13337 端口（默认只监听 127.0.0.1 本机，跨机需改插件配置的 host）

---

## 七、参考资料

- 项目主页：https://github.com/mrexodia/ida-pro-mcp
- Hex-Rays 插件仓库：https://plugins.hex-rays.com/mrexodia/ida-pro-mcp
- Piebald MCP 文档：https://docs.piebald.ai/features/agentic/mcp-servers
- uv 官网：https://astral.sh/uv
