# Codex 迁移手册（WindsurfAPI / Devin 反代）

> 目标：把 Devin Pro 会员的模型通过本地反代接进 Codex 用。
> 本文档集是这轮漫长排查的沉淀，**下次照方抓药，别再走错路**。
> 记录时间：2026-09-22（周二晚）。文中所有时间均为本机本地时间。

---

## 一、当前状态快照

| 项 | 值 |
|---|---|
| Codex 指向 | `http://127.0.0.1:3003/v1` |
| 在跑的服务 | **WindsurfAPI**（`node src/index.js`，端口 3003） |
| 已停的服务 | **devin-2api**（端口 17888）—— 实测对 Codex 不可用，见 `01-架构与路由.md` |
| 模型 | `swe-2-max`（档位 `max`） |
| 上下文窗口 | `model_context_window = 262000` / `model_auto_compact_token_limit = 220000` |
| 唯一可用模型 | `swe-2-max`（其余 premium 模型被周配额挡住） |
| 周配额重置 | **09-27 16:00**（写此文时为 0%，即已用尽） |
| 日配额 | 46% 剩余（09-23 16:00 重置），但它救不了 premium 模型 |
| 会话状态 | 37 个会话 = `swe-2-max`，10 个 = `codex-auto-review` |

---

## 二、链路一眼看全

```
Codex(桌面端)
   │  读 ~/.codex/config.toml 的 [model_providers.custom]
   ▼
http://127.0.0.1:3003/v1           ← WindsurfAPI（本地网关，源码模式运行）
   │  DEVIN_CONNECT 直连（Connect-RPC + protobuf，GetChatMessage）
   ▼
https://server.codeium.com          ← Devin/Codeium 上游（账号池里的 session token 鉴权）
```

要点：
- **不需要**本地 Language Server binary（`DEVIN_CONNECT=1` 会跳过它）。
- 上游模型名（selector）与客户端模型名是两套命名，映射见 `02-配置与启动.md`。
- 另有一个同类实现 devin-2api（Go）在 `C:\Users\Cisco He\Desktop\Git\devin-2api`，**当前停用**。

---

## 三、最常用的命令（复制即用）

```powershell
# 1) 启动网关（源码模式；改过 src/** 必须用这个，exe 里没有你的改动）
cd "c:\Users\Cisco He\Desktop\Git\WindsurfAPI"; node src/index.js

# 2) 健康检查 + 账号状态
curl.exe -s http://127.0.0.1:3003/health

# 3) 看配额（lowestWeeklyPercent / lowestDailyPercent 是「剩余」百分比，0 = 用尽）
curl.exe -s -H "x-dashboard-password: <见 .env 的 DASHBOARD_PASSWORD>" http://127.0.0.1:3003/dashboard/api/drought

# 4) 看面板（浏览器）: http://127.0.0.1:3003/dashboard

# 5) 看会话模型分布（Codex 必须已关闭才可靠）
node -e "const{DatabaseSync}=require('node:sqlite');const d=new DatabaseSync(process.env.USERPROFILE+'/.codex/state_5.sqlite',{readOnly:true});for(const r of d.prepare('SELECT model,COUNT(*) n FROM threads WHERE archived=0 GROUP BY model').all())console.log(r.model,r.n);"

# 6) 复验「上游真实用了哪个模型」（看网关日志的上游 selector）
Get-Content "c:\Users\Cisco He\Desktop\Git\WindsurfAPI\Windsurf_data\logs\app-*.jsonl" -Tail 200 | Select-String "-> selector=" | Select-Object -Last 5
```

---

## 四、红线（踩过的坑，别再踩）

1. **别在 Codex 开着的时候改会话模型**。Codex 会把内存里的模型写回数据库，你的修改会被覆盖。必须先**完全退出** Codex（含托盘/后台进程），改完再开。
2. **开着 CC Switch 就别手改 `~/.codex/config.toml`**。CC Switch 是那个文件的真正所有者：它会在退出/切换 provider 时**整份重写**，手改会被冲掉；而且它的 provider 文本里没有的键（如窗口设置）会被丢掉。
3. **别用裸 `node --test` 跑测试**。必须 `node --import ./test/setup-env.mjs --test ...`（或直接 `npm test`），否则测试会写进真实数据目录，**曾把 `Windsurf_data\accounts.json` 清成 2 字节**。
4. **别把 premium 模型钉到配额已尽的账号上**。周配额 0 时，GPT/Claude/Gemini 全系直接 502 / `permission_denied`；只有 `swe-2-max` 能用。
5. **删文件一律走回收站**（不永久删除），磁盘空间只在清空回收站后才真正释放。

---

## 五、文档索引 & 症状速查

| 文件 | 内容 |
|---|---|
| `01-架构与路由.md` | 两个反代实现的对比、选型理由、devin-2api 为什么不可用 |
| `02-配置与启动.md` | `config.toml` / `.env` 关键项、端口地图、备份命名规范、密钥存放位置 |
| `03-故障手册.md` | **按症状查**：配额、内容策略、脏历史、模型被写回、CC Switch 覆盖、端口冲突、测试隔离 |
| `04-会话级模型迁移.md` | 把已有会话换到新模型的**三处同步修改法**（含脚本） |
| `05-实验记录与待办.md` | 本轮 A/B 实验数据、官方抓包证据位置、待办清单 |

### 我遇到 X，该看哪篇？

| 症状 | 去看 |
|---|---|
| `Your weekly usage quota has been exhausted` | `03` §1 |
| `permission_denied: an internal error occurred`（走 devin-2api 时） | `03` §1 |
| `blocked by our content policy` | `03` §2 |
| `function call output references unknown call_id ""` | `03` §3 |
| 改了会话模型又被改回去 | `03` §4 → `04` 全文 |
| 回复前卡 10~60 秒才出字 | `03` §5（**正常现象**） |
| 我的 `config.toml` 改动自己消失了 | `03` §6 |
| 端口起不来（8080/8180 等） | `03` §8 |
| 模型名报 400 / not a valid model | `03` §9 |
| 要把老会话换模型 | `04` 全文 |
| 想知道当初为什么这么选 | `01`、`05` |
