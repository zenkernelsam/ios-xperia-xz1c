# ShadowRocket PacketTunnel 逆向分析 — 总目录

> 目的：理解 iOS 代理引擎 PacketTunnel 的架构设计，为「从零自研、跨平台移植」提供实现级规格。
> 性质：个人学习与技术探索，非商业化；结论只服务架构理解与自研移植，不搬运反编译代码再发布。

## 交付物清单

| 文件 | 作用 |
|---|---|
| `HANDOVER.md` | 最初交接文档（任务背景/已确认事实） |
| `notes.md` | 分析工作日志（§1 样本、§2 IDA 日志、§3 深度分析、§4 紧凑设计、§5 交叉引用） |
| `PORT_SPEC.md` | **重实现规格书正文**（Tier0 地图 / Tier1 数据面 / Tier2-3 控制面扩展面 / §6 深水区协议 / §7 待补 / §8 语料管道） |
| `PORT_SPEC.symbols.md` | 函数清单索引（A~O 组，含地址/职责/档位） |
| `BACKENDS.md` | 28 个协议后端类的方法矩阵 |
| `CLASSES.md` | 全部 357 个 DLW 类及方法清单（导航地图） |
| `PORT_CHECKLIST.md` | **移植实施检查清单**（M0~M6 里程碑 + 验收 + 难度速判） |
| `EXEC_SUMMARY.md` | **一页纸执行摘要**（数据流 + 七大设计支柱 + 移植要点） |
| `.ida-mcp/raw/` | **完整语料库：20093 个函数的 Hex-Rays 伪代码**（约 83MB；含全部命名函数 20045 + 关键 sub_*，已校验完整） |
| `.ida-mcp/` 脚本 | 无人值守分析管道（见下） |

## 无人值守分析管道（.ida-mcp/）

| 脚本 | 说明 |
|---|---|
| `idamcp_client.py` | 直连 ida-pro-mcp 的 HTTP JSON-RPC（`POST http://127.0.0.1:13337/mcp`）；含 `wait_ready()` 就绪门禁 |
| `inida_decompile.py` | **在 IDA 进程内**批量反编译（`py_exec_file` 单次调用，~32 个/秒） |
| `inida_verify.py` | 完整性校验（missing/short/err 统计） |
| `inida_subset.py` + `KEYSUBS.txt` | 采集规格书引用的独立 `sub_*` 函数（名称族未覆盖的） |
| `run_inida.py` | 快批量一次性驱动 |
| `run_inida_loop.py` | 快批量 + 持续循环（无人值守） |
| `worker.py` | 逐条模式（慢，备用） |

### 使用
```
cd ShadowRocket/analysis/.ida-mcp
python3 idamcp_client.py health     # 确认 IDA/MCP 在
python3 run_inida_loop.py           # 持续增量采集（含就绪门禁）
python3 run_inida.py                # 一次性补齐
# 校验完整性（在 IDA 内执行）：
python3 -c "import idamcp_client as C; C.wait_ready(); print(C.call_tool('py_exec_file',{'file_path':'$(pwd)/inida_verify.py'}))"
```

## 核心结论速览（详见 PORT_SPEC.md）

- **骨架**：`TUN → lwIP(pretend-TCP) 零拷贝 → DLWTcpStream 状态机 → DLWBackend(注册表) → DLWChainSocket → 出站`。
- **双 lwIP**：主终结器 DLWTcpTunnel + 每服务器 DLWLowSocket/DLWLwipContext。
- **Backend**：`+[DLWBackend initialize]` 28 类注册表；工厂含链式(depth≤9)/WebSocket 包裹。
- **Fake-IP**：36B 结构，默认 `198.18.0.0/15`，`+12`DNS/`+16`网关·控制/`+20`黑洞；IPv6 伪地址 `"Shadowrocket"`+0xF0。
- **加密**：cipher 单派发覆盖全部 AEAD；libsodium/OpenSSL(REALITY/ECH)。
- **Lua 桥**：`f(self,data)->(code,data)`；backend 模块 15 个 API。
- **规则**：四源自适应（内存 Trie / SQLite 后缀走查 / dastrie 编译 trie / MMDB）。
- **紧凑设计**：零拷贝 + 位掩码状态机 + 每组件串行队列 + 合并定时器。

## 断点恢复
所有产物在磁盘；采集脚本「存在即跳过」，重跑即续。IDB 重生成后须等 `auto_analysis_ready=true` 再采集（门禁已内置）。

## 关键坑（已记入长期记忆）
- 重生成/重载 IDB 后函数数会先短暂偏小再稳定；须等就绪。
- 进程内批处理独占 IDA 主线程，期间其他 MCP 调用会阻塞 → 门禁须在批处理前完成。
