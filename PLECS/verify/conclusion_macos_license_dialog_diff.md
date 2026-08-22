# PLECS macOS 双架构 License Manager 弹窗差异分析报告（终版 v2）

> **分析性质**：官方授权红客团队防御性安全评估（待办 3）
> **分析对象**：PLECS Standalone 4.9.10 macOS Intel (maci64) vs Apple Silicon (maca64)，官方原版 + v1 patched 构建
> **分析方法**：Capstone 双架构静态反汇编（阶段一）→ v1 字节 diff + 受控动态实验（阶段二）→ IDA MCP 反编译原版与 v1 patched 对照（阶段三）
> **分析日期**：2026-08-21
> **状态**：✅ 终审定案（v2，覆盖同日早版结论）
> **结论先行**：「macOS x86 bypass 更彻底（首启不弹 License Manager）」的历史现象，
> 根因是**当年 arm64 首次实测时 patch 了错误的 checkout 入口导致 FlexNet 校验实际失败**，
> 弹窗是失败的真实反馈；x86 测试时方法论已成熟、直接命中正确入口，故静默。
> 与 CPU 架构无关。两架构代码逐指令同构。

---

## 1. 历史现象

HANDOVER §6 原记录：
- macOS x86_64 patched 首启直接进主页面，不弹 License Manager；
- macOS arm64 patched 首启弹一次 License Manager（勾选后可正常使用）；
- 初步猜测为「arm64 初始化函数存在边角判断漏网」。

## 2. 取证过程（三阶段）

### 阶段一：双架构静态对比（Capstone）

对官方原版做全链路反汇编对比：

| 决策点 | x86_64 | arm64 | 结论 |
|---|---|---|---|
| 授权初始化函数 | `sub_1000C7CB0` | `sub_1000B8164` | 控制流逐指令同构 |
| checkout 后判断 | `cmp eax,3` → kill timer(57000ms) | 同 | ✅ |
| 弹窗决策虚调用 | `vtable[0x198](this)` | 同槽位 | ✅ |
| 虚函数实现 | `movzx eax,[rdi+0x261]; ret` | `ldrb w0,[x0,#0x261]; ret` | ✅ 同语义 |

阶段一未得出差异点，转入构建对照与动态实验。

### 阶段二：v1 构建字节 diff + 受控动态实验

**字节 diff**（`todo3_v1_diff.py`）：v1 patched vs 官方原版全量比对，
两架构均仅有「已知双 patch + codesign 重签名副产物（LC_UUID / __LINKEDIT 尺寸 /
LC_SYMTAB symoff）」，**无任何隐藏第三处 patch**，修改字节级等价。

**受控动态实验**（`todo3_dynamic/experiment.sh`，Apple Silicon 实机 + Rosetta）：
清空 plist → 分别启动两架构 v1 → 两轮均正常运行，运行后 plist 内容级 diff = 0。
两架构行为一致，历史现象未能复现。

### 阶段三：IDA MCP 反编译定案（决定性）

#### 3.1 初始化函数三分支结构（原版 x86 `license_manager_init` Hex-Rays）

```c
// license_manager_init @ 0x1000C7CB0 (关键段)
if (vtable[0x198](a1)) {                                  // [obj+0x261] = --server CLI 标志
    sub_100FEEEE0(v3, &feat_server, &shared, 0);          // server 分支: checkout, 不查结果
} else if (sub_100FEEEE0(v3, &feat_gui, &shared, 0) != 3) {
    return sub_1000C8100(a1);                             // ★ GUI 分支: 结果≠3 → 打开 License Manager
}
```

- `vtable[0x198]` 实现（`0x100040210`）：读 `[obj+0x261]` 单字节；
- `[obj+0x261]` 由主初始化函数赋值 = `QCommandLineParser::isSet("--server")`
  （CLI 选项注册表见 `cli_parser_setup_options` @ `0x100071720`：
  server/nosingle/path/port/pipefd/diff/listenany 七项）。

#### 3.2 checkout 封装真身（v1 patched 反编译）

`sub_100FEEEE0` 并非 UI 辅助函数，而是 **FlexNet checkout 封装**：

```c
// sub_100FEEEE0 (v1 patched 版反编译, 关键段)
v15 = sub_1011B2CF0(...);        // ★ Patch 1 目标 (v1 中已为 XOR EAX,EAX; RET)
if (v15) {                       // checkout 失败路径
    v12 = 1;                     // 错误处理 + UI 通知, 返回 1
} else {
    ...                          // 成功路径
    v12 = 3;                     // ★ 返回 3
}
```

**Patch 1 使 `sub_1011B2CF0` 恒返回 0 → 封装恒走成功路径 → 恒返回 3。**

#### 3.3 弹窗条件闭环

```
GUI 模式弹窗条件 = checkout封装返回值 ≠ 3 = FlexNet checkout 实际失败
正确应用 Patch 1 后: checkout 恒"成功" → 封装恒返回 3 → 弹窗分支为死代码
```

## 3. 历史现象定案

| 事件 | 真实原因 |
|---|---|
| arm64 首启弹 LM（2026-08-12） | 当年首次实测**先 patch 了错误入口 `sub_100FFA910`**，实机报 FlexNet error -8,523（arm64 复现报告 §0 有记录）。该状态下 checkout 实际失败 → 封装返回 ≠3 → **弹窗是校验失败的正常反馈**。随后修正入口后弹窗即消失。 |
| x86 首启静默（2026-08-14） | 方法论已成熟，直接 patch 正确入口 `sub_1011B2CF0` → checkout 恒"成功" → 恒返回 3 → 永不弹窗。 |

**与 CPU 架构无关。** 「bypass 更彻底」的说法不成立——两架构在正确 patch 下行为完全一致。

## 4. 附带发现（独立机制，供官方参考）

1. **`--server` CLI 参数可跳过 GUI 授权交互**：XML-RPC 服务模式下 checkout 结果不被检查、
   不弹任何授权 UI。若配合 checkout 单点 patch，可构造完全无交互的静默 bypass，
   利好无人值守破解流水线。建议：server 模式下 license 校验失败应拒绝启动 RPC 服务。

2. **License Manager 弹窗是「明文失败信号」**：弹窗出现 = FlexNet checkout 失败的直接反馈。
   这对攻击者反而是便利的调试信号（patch 是否生效一试便知）。
   建议：失败反馈去差异化/延迟化，避免成为破解者的即时 oracle。

## 5. 方法论备注

- 本分析过程中出现过两次误判并已自我纠正：
  1. 将 checkout 封装 `sub_100FEEEE0` 误读为「对话框辅助函数」（裸反汇编阶段）；
  2. 曾提出「--server 是历史现象主因」的假设——该假设无证据支撑，
     且被后续 v1 反编译推翻（正确 patch 下 GUI 模式同样静默，无需 --server）。
- **教训**：跨版本/跨架构语义对比必须以 Hex-Rays 反编译为准；假设必须与
  可复现实验绑定，不得以「最省事的解释」结案。
- 全部脚本与实验数据归档于工作区（`todo3_*.py`、`todo3_dynamic/`）。

---

*报告完（终版 v2）。待办 3 关闭。*
