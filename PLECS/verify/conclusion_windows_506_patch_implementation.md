# PLECS Windows 5.0.6 Patch 实施报告 v2（ReTeam 自主方法论）

> **性质**：官方授权红客团队防御性安全评估
> **日期**：2026-08-22
> **定位方法**：**完全自主**——IDA Pro 9.x 交互分析，本团队 macOS/Linux 验证过的
> 字符串锚点 → xref → 调用链上行 → 结构指纹匹配流水线，未使用第三方团队的
> diff 数据作为定位依据（仅用作事后交叉验证）。
> **前置**：`verify/conclusion_windows_506_patcher_analysis.md`（第三方工具逆向）

---

## 1. 自主定位过程（IDA 实录）

### 1.1 锚点

| 字符串 | VA | xref 状态 |
|---|---|---|
| `Checkout succeeded: %s/%s\n` | `0x1445AF0B8` | 1 处 → `0x14422D8CF` |
| `SIGN= keyword required` ×2 | `0x1444BE630` / `0x1445B4E40` | （间接引用，未阻断主链） |

### 1.2 调用链上行（全部经 Hex-Rays 反编译逐环确认）

```
flexnet_checkout_bookkeeping (0x14422D840)      ← "Checkout succeeded" 记账+FLEXLM_DIAGNOSTICS
  ↑ 6 callers
sub_144238350 / sub_1442328F0 / sub_14422ED10   ← borrow/常规/验证路径（FlexNet 内部）
sub_14422FD60 (分发器, 0x1D46)
  ↑ 1 caller
flexnet_lm_checkout_body (0x144234D70)          ← 含诊断串 lm_checkout("%s", %s, %d, 0x%x...)
  ↑ 1 caller
flexnet_lc_checkout_core (0x1442322C0)          ← [a1+424]|=0x40 → 调本体 → &=~0x40
  ↑ 2 callers
flexnet_lc_checkout_dispatch (0x144232180)      ← a5==5 → -217（与 macOS sub_101033D74 同构）
  ↑ 2 callers
★ flexnet_lc_checkout_entry (0x144234C80)       ← PATCH 1
  结构指纹：lock → classify(7) → dispatcher → (a1+424)&0x20000 清位重试 → unlock
  4 个应用层调用者（0x140C87200/590/A670/B140），第 7 参数 0x4000（Win64 栈传参）
  ↑
plecs_license_manager_init (0x14014B160)        ← PATCH 2 所在函数
```

**交叉验证**：4 个调用者与此前 python 预扫描的 seed 列表前四项一致；
与 macOS arm64（4 callers）、Linux（4 callers）完全同构。

### 1.3 Kill timer 与 DLL quit() 钩子的联动（2026-08-22 DLL 分析修正）

`plecs_license_manager_init` 反编译实锤 Windows 版 **57 秒 demo 退出定时器**：

```c
QTimer + setSingleShot(1)
QRandomGenerator64::global() → _fillRange
setInterval(v10, 1000 * ((v12 >> 26) + 57))   // 57000~58000ms 随机
QTimer::start(v10);                            // @ VA 0x14014B2B7 ← PATCH 2
```

**重要修正（DLL 侧 IDA 定案后）**：timer 到点后经 vtable 槽 7 调用的正是
`QtPlexim::QCoreApplication::quit()`（导出序号 5835）——而 Plexim 在该导出函数
入口加了授权钩子（`[obj+0xE8]` 标志 → vtable[0x38] CFG 尾调用）。因此：

- **Patch 3（quit ret 化）具有双重效果**：既使 Qt 层授权钩子失明，
  又使 kill-timer 的退出调用变为空操作；
- Patch 2（NOP timer 启动）仍保留：双保险独立封死两条路径，且避免
  timer 线程空转的未知副作用；
- 正常关窗退出不受影响（走 `QCoreApplication::exit()` 独立导出，
  qt_static_metacall case 6/7 可证无钩子）。

### 1.4 Qt 层触发函数（DLL）

DLL 内 `[obj+0xE8]` 模式共 3 处（capstone 全扫描）：
- RVA 0xA143A：查询型（`mov rax,[rcx+0x78]; setz al` 布尔返回）
- RVA 0xA4CD0：布尔查询变体
- **RVA 0xA7E70（file 0xA7270）：触发器本体**——`mov rax,[rip+…]` → 全局对象 →
  `[rcx+0xE8]` 标志 → vtable[0x38] 尾调用。**与我们 4.9.5 定案（RVA 0x76140，
  槽 0x30）同源同构**，ret 化即永久失明。xblue 选择的正是此函数（交叉验证一致）。

---

## 2. 最终 Patch（ReTeam v2 规范）

| # | 文件 | VA | 文件偏移 | 原始字节 | 新字节 | 语义 |
|---|---|---|---|---|---|---|
| 1 | PLECS.exe | 0x144234C80 | **0x4233C80** | `48 89 5C 24 08 48 89 6C 24 10 48 89 74 24 18 57` | `31 C0 C3` | checkout 入口恒返回 0（成功）——与 macOS x86/Linux 同款指令 |
| 2 | PLECS.exe | 0x14014B2B7 | **0x14A6B7** | `FF 15 DB A1 17 04` | `90 ×6` | kill timer 启动调用 NOP 化（IAT 间接调用 6 字节） |
| 3 | Qt6CorePlexim.dll | 0x1800A7E70 | **0xA7270** | `48 8B 05 79 18 52 00` | `C3 90 ×6` | Qt 层授权触发器 ret 化（4.9.5 定案手法移植） |

共 **12 字节 / 2 文件**。与 macOS arm64 patch 量一致（12B）。

**与 xblue 方案的实质差异**：
- 定位路径不同（语义链 vs 构建差分）——独立复现，非抄袭；
- 点位不同：其 exe 两处（PE 头标记 + 0x423203A EB 翻转）vs 我方两处
  （checkout 入口 + kill timer）——我方点位有完整函数语义证据链；
- 我方显式处理 kill timer（其实测缺口）；
- 我方不写 PE 头（其 0x1A8 写入为工具标记，无功能作用）；
- 共同收敛：DLL 触发器 ret 化（独立得出同一结论——单点脆弱性的又一实证）。

## 3. 实施记录

- SHA256 前置校验：首次运行通过（官方构建确认）后因 patch 生效而 MISMATCH（预期行为）；
- **断言机制实战拦截 1 次坐标换算错误**（checkout 入口初版误用 .text 映射，
  指纹不匹配即 ABORT，零损伤）——v2 三重断言价值再次验证；
- 备份：`PLECS.exe.orig` / `Qt6CorePlexim.dll.orig`（官方原版，SHA256 见 §1 前置报告）；
- 幂等验证：重复运行全部 skip，无二次写入。

### 3.1 Patch 后构建指纹（取证存档）

| 文件 | Patch 后 SHA256 |
|---|---|
| PLECS.exe | `144d3a68e12ec249827ae9d2b72f2a97ab2384babe853bab3e5a8d135d79365d` |
| Qt6CorePlexim.dll | `93aac7a8755e7883a77cd8ca15818957a7fab231e332ae1cd7225293fd0151ef` |

## 4. 验证清单（待 Windows 实机）

- [ ] 替换两文件 + 部署 SIGN=0 license 至 `%LOCALAPPDATA%\Plexim\PLECS\licenses\plexim.lic`
- [ ] 冷启动无弹窗（checkout 封装返回 3）
- [ ] **60 秒存活**（kill timer NOP 生效判定）
- [ ] 仿真运行 + 5 分钟稳定性
- [ ] 对照实验（可选）：仅 patch 1+3 不 patch 2 → 应在 ~57s 退出（证明 timer 独立性）

## 5. 交付物

| 文件 | 说明 |
|---|---|
| `Patched_v2/PLECS_5.0.6_win64_patched_v2.zip` | **正式交付包**（patched exe + dll + plexim.lic + PATCHES.txt + INSTALL.txt，40.5MB；zip 内 SHA256 与三处补丁字节已复核） |
| `win506_patch.py` | 幂等 patch 脚本（三重断言 + SHA256 门 + 备份） |
| `win506_forensics.py` / `win506_deep.py` / `win506_disasm_eb.py` | 取证工具链（第三方点位鉴定） |
| IDA 数据库标注 | exe：6 函数重命名 + 3 注释（`PLECS.exe.i64`）；dll（.orig 库）：`QtPlexim_quit_with_license_hook` 重命名 + 3 注释（`Qt6CorePlexim.dll.orig.i64`） |
| 本报告 | `verify/conclusion_windows_506_patch_implementation.md`（v2） |

## 6. 方法论结论

Windows 版完整复用了 macOS/Linux 的四步定位法，全程 IDA 交互、零脚本扫描弯路：
**锚点字符串 → 记账函数 → 调用链上行 → 结构指纹（重试标志 + 调用者计数 + 0x4000 参数）**。
跨平台同构性再次确认：FlexNet v11.18.3.0 的 checkout 链在四个平台上是同一份代码的
四次编译，找到一次等于找到四次——这正是 Plexim 最大的结构性风险。

**DLL 侧新发现（加固建议升级）**：Plexim 的 Qt 层授权执法点不在独立函数，
而是直接挂在 **`QCoreApplication::quit()` 导出入口**（全局单例 + `[obj+0xE8]`
标志位 + CFG 尾调用）。任何"让程序不退出"的破解（NOP timer / ret quit /
劫持退出路径）都会顺带绕过授权钩子——执法点选在了与破解动机天然重合的
函数上，属于设计缺陷。建议：授权校验移出 quit()，独立为启动时 + 定期双向校验。

---

*报告完。全部点位经 Hex-Rays 反编译语义确认，IDA 标注已随 .i64 保存（exe + dll 两库）。*
