# Piebald 0.6.2 Windows — Patch 报告

> 0.6.0 方法论的直接移植。普查 → IDA 归属 → 逐点实测字节 → 全宽度编码 → None 保留。
> 产物：`piebald_patched_0.6.2.exe`

## 目标

| 属性 | 值 |
|---|---|
| 原版 | `../piebald_unpatched_0.6.2.exe` |
| SHA256 | `86539e5b53db7903aa4946b859845399c93b239c2f461ca3255f3dad3582987d` |
| ImageBase | `0x140000000` |
| 节布局 | 与 0.6.0 同构（.idata 独立节延续），偏移由 `../0.6.0/peutil_060.py` 动态解析 |

## 门控拓扑对比（0.6.0 → 0.6.2）

| 层 | 0.6.0 | 0.6.2 | 变化 |
|---|---|---|---|
| L1 Serialize | 2 | 2 | 地址漂移，结构不变（Status 仍 6-case） |
| L2 async | 8 | **6** | **−2**（LLVM 合并了两个实例） |
| L3 async 三胞胎 | 3 | 3 | 地址漂移 |
| L3 hybrid | 1 | 1 | 地址漂移（仍 0xE6D） |
| 同步门 | 8 | 8 | 八胞胎延续，全 0x123 |
| **合计补丁** | 38 | **36** | |

**Status 枚举变体在 0.6.2 发生变化**：字符串池从 `active/trial/canceled/past_due/
paused/trialing` 变为 `active/paused/blocked/usage_limited/budget_...` 簇。
6-case switch 结构与 discriminant 读取未变，case 0 仍为首变体，补丁语义不受影响。
（官方疑似重构了订阅状态机——值得在给官方的报告中提及。）

## 补丁表（36 处）

### L1（2 处）
| VA | 原始 | 补丁 |
|---|---|---|
| `0x140BABAF5` (Status::Serialize, 0x253) | `0F B6 01` | `33 C0 90` |
| `0x140BAB9A5` (PlanType::Serialize, 0x150) | `0F B6 01` | `6A 01 58` |

### L2 disc（12 处 = 6 实例 × 2）
| 实例 | disc1 | disc2 | 寄存器 |
|---|---|---|---|
| sub_1406B3C80 (0xC87) | 0x1406B41CD | 0x1406B42E3 | rdx |
| sub_14097F070 (0x952) | 0x14097F43A | 0x14097F540 | **rbx** |
| sub_1411E75E0 (0x9B9) | 0x1411E79E8 | 0x1411E7B01 | rdx |
| sub_141AAB7A0 (0x9B9) | 0x141AABBA8 | 0x141AABCC1 | rdx |
| sub_142A7DF10 (0x9B9) | 0x142A7E318 | 0x142A7E431 | rdx |
| sub_142E00EC0 (0x9B9) | 0x142E012C8 | 0x142E013E1 | rdx |

原始 `0F B6 42/43 32` → `33 C0 90 90`。

### L3 jz（3 处三胞胎）
jz 位于 `cmp byte [rdx+30h],0` 后 4 字节：
`0x1411E5AA4`、`0x141AA8D44`、`0x142E006D4`，`74 09` → `90 90`。

### Hybrid（3 处）
sub_143227F70 (0xE6D)：disc `0x1432284B7`/`0x1432285D5` + jz `0x143228A35`。

### 同步门（16 处 = 8 站点 × 2）
基址：`0x140629D89, 0x140A53B69, 0x14120A4D9, 0x141AB0809, 0x1428DA769,
0x142A7F379, 0x142E01DE9, 0x14322ACD9`
每站点 `+6` disc（`44 0F B6 42 32` → `45 31 C0 90 90`）、`+21` jz（`74 1C` → `90 90`）。

## 定位方法记录（0.6.2 特有坑）

1. **0.6.0 的 L1 VA 不能沿用**——代码整体挪位，直接读会拿到数据字节。
   本次通过 `basicproultra` 双池 xref + 入口特征（movzx [rcx] + jpt + 0x253/0x150
   尺寸）重新定位；
2. **Status::Serialize 的 jpt 目标未被 IDA 流分析**（显示为 db 字节），
   手动 `create_insn` 后确认 case 0 写 "active"；
3. **L2 实例数 8→6**：按尺寸特征（0xC87/0x952/0x9B9）+ DISC×2 + NONE64≥2
   全库扫描确认，无遗漏（错误串副本数同步降为 8→6 簇）；
4. hybrid 用"DISC×2 + PLAN + NONE32"组合特征全库扫描定位。

## 排查记录：Send now 失败（实机复现 + 完整根因）

**症状**：排队消息入队正常（工具调用期间发送可正常排队、正常送达），
但点击 "Send this queued message now" 弹出错误：
`Failed to resolve parent: [bug] cannot walk forward from stale hint 25 245 2 156`

**两次复现，错误参数完全相同** → hint 持久化在排队消息的数据库记录中，
失败后不会刷新，该消息永久卡死（只能删除重排）。

**执行链（静态分析 + 日志双重验证）**：
```
Send now 点击
→ send_queued_message_now handler (sub_14139F0A0, 0x2A1A)
→ validate_pro_plan_inst1 (0x1411E58E0) ✅ 已补、通过
→ parent 解析 (sub_14130D040, 0x11CA)
→ 消息树遍历器 (sub_141307FD0, 0x923)
→ 💥 "[bug] cannot walk forward from stale hint"
```

**根因**：入队时将当时的 leaf message_id 记录为 parent hint 并持久化；
生成期间（尤其工具调用链）leaf 持续前进（日志实测 477→480→492→496），
点击 Send now 时 hint 已 stale；walk forward 恢复机制在长会话（350+ 消息）
+ 工具调用产生的复杂树结构上失效，触发官方自己的 `[bug]` 断言。

**与 patch 无关的证据**：
1. 树遍历器到全部 18 个补丁函数的可达性 = NONE（BFS depth 6）；
2. 验证门在失败点之前且已通过（否则报 "Only available on the Pro plan"）；
3. 后端日志零 queue 相关记录——失败路径无 tracing 埋点（官方未测此场景）；
4. 0.5.2 原版（未 patch）即有同症状（"有时候发不出去"的随机性 =
   hint 失效窗口大小的随机性）。

**Workaround**：生成完全结束后再排队 + Send now（hint 新鲜、树稳定）；
已卡死的排队消息只能删除。

**给官方**：可复现、有错误链、有根因——建议入队时存储树坐标而非单点 hint，
或 Send now 时以当前 leaf 重建挂载点。

## 产物

- `piebald_patched_0.6.2.exe` — SHA256 `14e4d4c999dbf68c031a7058231fc68bc125df39e40c31402dd5116388e3baf0`
- `patch_piebald_062.py` — dry-run / apply / verify

## 待办

- [ ] 实机验证：启动 → 登录 → 排队（IDA 调用期间发送测试）→ Save & Regenerate
- [ ] IDA 关闭后将散装数据库移入本目录
- [ ] `piebald_unpatched_0.6.2.exe` 移入本目录（IDA 锁释放后）
