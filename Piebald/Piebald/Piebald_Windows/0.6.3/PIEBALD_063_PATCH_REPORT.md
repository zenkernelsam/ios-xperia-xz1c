# Piebald 0.6.3 Windows — Patch 报告

> 0.6.2 方法论的适配移植。**重大变化：SubscriptionData 结构体偏移整体 +0x10**
> （status +0x32→+0x42，plan +0x30→+0x40），全部特征重定位。
> 产物：`piebald_patched_0.6.3.exe`

## 目标

| 属性 | 值 |
|---|---|
| 原版 | `../piebald_unpatched_0.6.3.exe` |
| SHA256 | `ef5fd6428f48b0e9be3b67d5ea25479bd10fb6de0aed3dcda481550200b39262` |
| ImageBase | `0x140000000` |
| 产物 SHA256 | `66eb344722349fcbd62c321f076812d7d5a1e074c1113363d1a144471b30a5e0` |

## 门控拓扑对比（0.6.2 → 0.6.3）

| 层 | 0.6.2 | 0.6.3 | 变化 |
|---|---|---|---|
| L1 Status::Serialize | 1 | **2** | 新增一个 JSON 序列化器（两个都补） |
| L1 PlanType::Serialize | 1 | 1 | 地址漂移 |
| L2 async | 6 | 6 | 其中一个为 ecx 目标寄存器变体 |
| L3 async 三胞胎 + hybrid | 3+1 | 3+1 | plan jz 仍 `74 09` |
| 同步门 | 8 标准 | **7 标准 + 1 r9b 变体 + 2 内联** | 内联门用 6 字节 near-jz |
| **合计补丁操作** | 38 | **39** | |

## 关键变化：结构体布局 +0x10

0.6.3 中 `SubscriptionData` 所有字段访问偏移 +0x10：
- status discriminant: `+0x42`（0.5.2–0.6.2 为 `+0x32`）
- plan discriminant: `+0x40`（为 `+0x30`）

所有字节签名按新偏移重扫后全部命中：
- L2：`0F B6 42 42`（`movzx eax,[rdx+42h]`）×10 + `0F B6 4A 42`（ecx 变体）×2
- 同步门：`44 0F B6 42 42`（`movzx r8d,[rdx+42h]`）
- plan 检查：`80 7A 40 00`（`cmp byte [rdx+40h],0`）

**教训（已更新移植清单）**：新版本先做偏移指纹扫描，不要假设结构体布局稳定。

## 补丁表（39 处）

### L1（3 处）
| VA | 原始 | 补丁 | 说明 |
|---|---|---|---|
| `0x1409AA3D5` | `0F B6 01` | `6A 01 58` | PlanType::Serialize → pro |
| `0x140992CC5` | `0F B6 01` | `33 C0 90` | Status::Serialize#1 → active |
| `0x140992F15` | `0F B6 01` | `33 C0 90` | Status::Serialize#2 → active |

Status 序列化器定位方法：状态变体字符串簇
（`active/paused/blocked/usage_limited/budget_limited/complete`）窗口 LEA 反查，
锁定三个同构 jpt 函数（Display + 两个 JSON 写入器），两个 JSON 写入器都补。
注意 0.6.3 状态枚举变体已重构（不再有 canceled/past_due/trialing）。

### L2 disc（12 处 = 6 实例 × 2）
| 实例 | 读取点 | 说明 |
|---|---|---|
| sub_1410A72C0 (0xC87) | 0x1410A780D, 0x1410A7923 | |
| sub_14135FEA0 (0x9B9) | 0x1413602A8, 0x1413603C1 | |
| sub_141AD9580 (0x9B9) | 0x141AD9988, 0x141AD9AA1 | |
| sub_1424801C0 (0x9B9) | 0x1424805C8, 0x1424806E1 | |
| sub_1425ED8C0 (0x9B9) | 0x1425EDCC8, 0x1425EDDE1 | |
| sub_1437E6910 (0xCF1) | 0x1437E69E3, 0x1437E6A5E | **ecx 目标变体** |

`0F B6 42 42` → `33 C0 90 90`；ecx 变体 `0F B6 4A 42` → `31 C9 90 90`。

### L3 plan jz（4 处：3 三胞胎 + hybrid）
`0x14135E364`、`0x141AD6B24`、`0x1425ECD74`、`0x143274FA5`，`74 09` → `90 90`。

### 同步门（8 站点 × 2 = 16 处）
**标准 7 门**（0x123 克隆）：读点 → `45 31 C0 90 90`；plan jz `74 1C` → `90 90`
`0x140CDC33F/34E`、`0x140FFE97F/98E`、`0x14138214F/15E`、`0x141ADE6EF/6FE`、
`0x1424810EF/0FE`、`0x1425EED2F/D3E`、`0x14327724F/25E`

**r9b 变体 1 门**：`0x141502A51` 读（`44 0F B6 4A 42`）→ `45 31 C9 90 90`；
`0x141502A67` jz（`74 26`）→ `90 90`

**内联门 2 处**（巨型函数内，6 字节 near-jz）：
- `0x1413E3B69` 读 + `0x1413E3B7E` near-jz（`0F 84 EC FE FF FF`）→ 6×`90`
- `0x1432F76AD` 读 + `0x1432F76C2` near-jz（`0F 84 E8 FE FF FF`）→ 6×`90`

内联门形态：`44 0F B6 42 42 | 31 F6 | 41 80 F8 03 | 0F 84 ... | 80 7A 40 00 | 0F 84 ...`
（LLVM 把门逻辑内联进大函数，jz 变为 near 形式）。

## 定位方法记录（0.6.3 特有）

1. 旧偏移签名全零命中 → 先怀疑结构体漂移，扫 `+0x40/+0x42` 立即全部命中；
2. 同步门标准签名失效 → 改用新偏移重扫 `48 83 F9 02 74 ?? 44 0F B6 42 42 41 80 F8 03 74 ?? 80 7A 40 00 74 ??`；
3. 全库函数扫描超时（60s 限制）→ 改为"磁盘字节扫描 + 单点 IDA 归属"两段式；
4. 内联门通过 `cmp byte [rdx+40h],0` 的 27 处上下文分类逐一定身
   （jz/near-jz = 门；cmov/jnz = 业务逻辑）。

## 产物

- `piebald_patched_0.6.3.exe` — SHA256 `66eb3447...30a5e0`
- `patch_piebald_063.py` — dry-run / apply / verify
- 分析脚本：`analysis/scan_census_063.py`、`analysis/new_offsets_063.py`、
  `analysis/plan40_ctx_063.py`、`analysis/status_lea_063.py` 等

## 回归验证：Send-now stale-hint bug（上游，0.6.3 仍未修复）

**结论**：0.6.2 报告中的 `Send this queued message now` 失败 bug 在 0.6.3
中**依然存在**，根因相同。

**实测（2026-09-12）**：
- 工具调用期间排队消息正常（排队功能 OK）；
- 点击 Send now → 弹出与 0.6.2 完全相同的错误：
  `Failed to resolve parent: [bug] cannot walk forward from stale hint 25 245 2 156`
- **错误参数逐字节相同**（25 245 2 156）→ 排队消息记录里持久化的 parent
  hint 未被刷新，卡死行为一致；
- 后端日志零 queue 相关记录（失败路径仍无 tracing 埋点）。

**静态确认**：0.6.3 中相关代码机制全部保留——
- stale-hint 断言字符串宿主 `sub_141407BD0`、`sub_14149E910`（调用者
  `sub_14154E1A0`、`sub_1414A3E60`）；
- `Failed to resolve parent` 宿主 `sub_141539B70`（0x296F）、`sub_14153F320`（0xD3B）。

**给官方的复现步骤**（三次版本验证一致，100% 可靠）：
1. 在生成（尤其工具调用）进行中排队一条消息；
2. 点击 "Send this queued message now"；
3. 观察 `[bug] cannot walk forward from stale hint` 报错；
4. 该排队消息从此永久卡死（每次点击错误参数相同），只能删除重排。

**修复建议**（同前）：Send now 时以当前 leaf 重建挂载点，或刷新持久化 hint。

## 待办

- [x] 实机验证：启动 → 登录 → 排队（IDA 调用期间发送测试）✅ 通过
- [ ] 实机验证：订阅页 Pro 显示（L1）
- [ ] IDA 关闭后移入散装数据库文件与带时间戳的 .i64
