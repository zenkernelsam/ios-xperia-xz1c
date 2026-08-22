# Piebald 0.6.0 Windows — Patch 报告

> 基于 0.5.2 v5 方法论的完整移植。普查 → 逐点字节校验 → 全宽度编码 → None 检查保留。
> 所有结论经 IDA Pro 9.0 静态分析 + 磁盘字节双重验证。

## 目标

| 属性 | 值 |
|---|---|
| 文件 | `piebald_unpatched_0.6.0.exe`（位于上级目录） |
| SHA256 | `f9cd3e04a6c15502fe74273848900faca0e5a629c808095f749108329985b731` |
| ImageBase | `0x140000000` |
| 节布局 | `.text@0x400` / `.rdata@0x45c3000`（**新增独立 .idata 节**，布局与 0.5.2 不同） |

偏移换算：使用 `peutil_060.py` 动态解析 PE 节表（0.5.2 的硬编码公式已废弃）。

## 补丁表（38 处）

### L1 Serialize（2 处）

| # | VA | 原始 | 补丁 | 说明 |
|---|---|---|---|---|
| 1 | `0x1412C3295` | `0F B6 01` | `33 C0 90` | Status::Serialize disc→active(0)，xor eax,eax |
| 2 | `0x1412C3145` | `0F B6 01` | `6A 01 58` | PlanType::Serialize disc→pro(1)，push+pop |

Serialize 实例定位方法变更：0.6.0 枚举字符串池拆散（`activetrialcanceled…`
合并串消失），改用 `basicproultra` 双副本 xref 反查 + 入口特征筛选
（`movzx eax,[rcx]` + switch 跳转表 + 引号写入）。Status 枚举仍为 6 变体
（6-case switch），语义未变。

### L2 validate_subscription disc（16 处 = 8 实例 × 双路径）

| 实例 | 大小 | disc1 | disc2 | 原始寄存器 |
|---|---|---|---|---|
| sub_1406BCB80 | 0xC87 | 0x1406BD0CD | 0x1406BD1E3 | rdx |
| sub_140996DC0 | 0x952 | 0x14099718A | 0x140997290 | **rbx** |
| sub_1410C00D0 | 0x9B9 | 0x1410C04D8 | 0x1410C05F1 | rdx |
| sub_1418FD470 | 0x9B9 | 0x1418FD878 | 0x1418FD991 | rdx |
| sub_142454F20 | 0x189F | 0x142455802 | 0x142455938 | rdx |
| sub_142783EF0 | 0x9B9 | 0x1427842F8 | 0x142784411 | rdx |
| sub_1428D1EF0 | 0x9B9 | 0x1428D22F8 | 0x1428D2411 | rdx |
| sub_143212600 (hybrid) | 0xE6D | 0x143212B47 | 0x143212C65 | rdx |

原始字节：`0F B6 42 32`（或 `43`）→ 补丁 `33 C0 90 90`。
None 检查（cmp rcx,2 等）**全部保留**——登录流依赖它。

### L3 validate_pro_plan plan-jz（4 处）

| 实例 | jz VA | 原始 | 补丁 |
|---|---|---|---|
| sub_1410BD4B0 (0x29A) | 0x1410BD674 | `74 09` | `90 90` |
| sub_1418FB770 (0x29A) | 0x1418FB934 | `74 09` | `90 90` |
| sub_1428D1540 (0x29A) | 0x1428D1704 | `74 09` | `90 90` |
| sub_143212600 hybrid | 0x1432130C5 | `74 09` | `90 90` |

注意：0.6.0 三胞胎的位移是 `09`（0.5.2 是 `0C`），且 None 检查改用
`cmp dword ptr [rdx],2`（与 0.5.2 相同编码但位置不同）——全部按实测字节处理。

### 同步 bool 门（16 处 = 8 站点 × 2）

八胞胎（全部 0x123 尺寸克隆，无内联变体）：基址
`0x14062F729, 0x140A63B89, 0x1410C5139, 0x141920259, 0x142408B49,
0x142785359, 0x1428D2E19, 0x143215369`

每站点：
- `base+6`: `44 0F B6 42 32` → `45 31 C0 90 90`（xor r8d,r8d）
- `base+21`: `74 1C` → `90 90`

## 与 0.5.2 的门控拓扑对比

| 层 | 0.5.2 | 0.6.0 | 变化 |
|---|---|---|---|
| L1 Serialize | 2 | 2 | 定位方法变更（枚举池拆散） |
| L2 async | 8 | 8 | 数量不变，地址全变 |
| L3 async | 3 | **4** | **+1**（三胞胎 0x29A×3 + hybrid） |
| 同步门 | 6 | **8** | **+2**（六→八胞胎） |
| 合计补丁 | 33 | **38** | |

Piebald 在 0.6.0 扩大了门控面（+1 个 L3 实例、+2 个同步门克隆），
印证了"新功能默认加门"的开发模式。

## 排查记录：两个疑似症状

### "立即发送排队消息有时发不出去"

- 0.5.2 patched v5 上复现过、且用户确认切回 unpatched 后行为相同 →
  **非 patch 引入**；
- 0.6.0 中 `queue_message` 宿主 A (`sub_140D8C510`) 经 BFS depth≤8 可达
  L3 门（已补）；宿主 B (`sub_140D8E770`, 0xC14) 无静态可达门——其内部为
  状态机分发（入口 jump table），发送失败更可能是队列状态机时序问题
  （`default_queue_type='yield'` 的 yield 语义下，"立即发送"需要等待当前
  生成让出，生成器繁忙时可能延迟/丢弃触发）；
- 建议：下次复现时抓 `%APPDATA%\piebald\logs\当日.log` 对应时间戳行。

### "Save & Regenerate 用不了"

- `regenerate_message`/`send_queued` 字符串共同宿主 `sub_140A09CE0`
  （巨型函数 0x12024），BFS depth≤8 未发现任何门调用——**该路径在 0.6.0
  无订阅门控**；
- 用户自述"开了 unpatched 版本"，unpatched 本来就没有 Pro 权限 →
  Save & Regenerate 被 upsell 拦截属预期行为；patched 版本上如仍复现，
  属于前端 i18n 文案/交互问题，非门控问题；
- 注意区分：0.6.0 新增的配额 UI（QuotaSnapshot，来自 GitHub Copilot
  provider 的 `/copilot_internal/user` 快照展示）与 Piebald 自身订阅无关，
  已排查排除（详见下节）。

### QuotaSnapshot 排查（虚惊记录）

普查中发现 `QuotaSnapshot/entitlement/percent_remaining/premium_interactions`
字符串簇，一度疑似 0.6.0 新增第四层验证。沿调用链
`sub_142E057D0 → sub_1429CFE60 → sub_142E07250 → sub_1429CFCD0 → sub_142E08500`
追至顶点，命中 `https://api.github.com/copilot_internal/user` ——
这是 **GitHub Copilot provider 的用量快照**（Piebald 聚合展示用），
与 Piebald 订阅门控无关。整条链不触及任何 L2/L3/同步门。

另：`app.db` 的 http_requests 表只记录 AI 提供商流量，WorkOS 订阅调用
不入库（0.6.0 同 0.5.2，订阅状态依然仅存内存 RwLock）。

## 产物

- `piebald_patched_060.exe` — SHA256 `ddb383615974d9af00494fbc9db2797574243ab8d1b16e54c167f843cc1c4bea`
- `patch_piebald_060.py` — dry-run / apply / verify 三模式
- `peutil_060.py` — 动态 PE 节表偏移计算

## 待办

- [ ] 实机测试 38 处补丁（启动 → 登录 → 排队 → Save & Regenerate）
- [ ] IDA 数据库散文件（`.id0/.id1/...`）在 IDA 关闭后移入本目录并打包 `.i64`
- [ ] `piebald_unpatched_0.6.0.exe` 移入本目录（IDA 锁释放后）
