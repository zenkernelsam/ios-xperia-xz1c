# PLECS Blockset 5.0.6 (macOS arm64) 授权机制分析报告

> **分析性质**：官方授权红客团队防御性安全评估
> **分析对象**：`plecs-blockset-5-0-6_maca64.dmg` → `PLECS_Blockset_5.0/`
> **核心二进制**：`plecs.mexmaca64`（MATLAB S-Function 接口层，80MB arm64 bundle）
> **分析方法**：IDA Professional 9.2 MCP 交互式反编译 + 段映射计算 + BL 调用者全量扫描
> **分析日期**：2026-08-21
> **状态**：✅ mexmaca64 + libplecsrsim.dylib 分析完成；内嵌 PLECS.app 待定位
> **结论先行**：**Standalone 双 patch 方法论直接平移适用**。Blockset 的 mex 层与
> RSim 库各自拥有独立的 FlexNet 副本，checkout 入口与 Standalone 逐指令同构
> （连关键偏移 432 都一致），且 mex/RSim 路径**无 demo kill timer**（Patch 2 不需要）。
> 完整 bypass 需 patch：mexmaca64 ×1 + libplecsrsim.dylib ×1 + 内嵌 PLECS.app ×2（待定位）。

---

## 1. 产品结构与攻击面

Blockset 包内三个含 FlexNet 的二进制：

| 二进制 | 角色 | 大小 | FlexNet |
|---|---|---|---|
| `PLECS.app/Contents/MacOS/PLECS` | 内嵌 Standalone 编辑器（GUI） | 73M | ✅ 独立副本 |
| `plecs.mexmaca64` | MATLAB/Simulink S-Function 接口 | 80M | ✅ 独立副本 |
| `bin/maca64/libplecsrsim.dylib` | RSim 离线仿真运行时 | 43M | ✅ 独立副本 |

**关键事实**：Blockset 内嵌的 `PLECS.app` 与 Standalone 的主程序**不是同一份**
（尺寸 76M vs 101M，内容 100% 块级差异）——是独立构建，Standalone 的 patch 地址不可直接复用。

## 2. mexmaca64 授权调用链（IDA 反编译实锤）

```
mexFunction_init_plecs (0xF2D4)               ← MATLAB 加载入口, feature="plecsedit"
  └─ plecs_license_check_and_notify (0x325C0)      ← 应用层授权检查
       ├─ plecs_checkout_wrapper_mex (0x36C60C)    ← checkout 封装
       │    └─ flexnet_lc_checkout_entry (0x397E0AC)   ★ Patch 1 目标
       │         └─ flexnet_checkout_precheck (0x397E1E8)   [flag=5 → -217]
       │              └─ flexnet_checkout_core (0x397E36C)
       │                   └─ flexnet_lm_checkout_impl (0x3982CB0)
       │                        └─ flexnet_checkout_diag_log (0x394E560)
       └─ [失败分支] sub_F94420 错误消息 UI          ← Patch1 后死代码
```

### 2.1 checkout 入口结构验证（与 Standalone 同构性）

`flexnet_lc_checkout_entry` @ VA `0x397E0AC`：

```c
sub_395A5EC(a1);                    // 前置 call 1: 锁
sub_393B00C(a1);                    // 前置 call 2: 设置
sub_3959840(7);                     // 前置 call 3: 分类, 传参 7 ★
v7 = flexnet_checkout_precheck(...); // dispatcher
if (!v7) {
    sub_395A5EC(a1);
    if ((*(a1 + 432) & 0x20000) != 0) {   // ★ 重试标志, 偏移 432 与 Standalone 一致
        *(a1 + 432) ^= 0x20000;
        v7 = flexnet_checkout_precheck(...);  // 重试
    }
}
sub_39598B0(v7);
if (a1) sub_393B03C(a1);
return v12;                          // 0 = 成功
```

与 Standalone `sub_101033C38` 的 HANDOVER §5 特征**逐项吻合**。

### 2.2 封装返回值语义

`plecs_checkout_wrapper_mex`：checkout 返回 0 → 清错误状态、返回 **3**；
非 0 → 错误消息表索引（`off_4A12060[|err|]`，≤0x115）+ UI 通知、返回 0。
应用层 `plecs_license_check_and_notify` 判 `!= 3` 走失败分支——
**Patch 1 后恒返回 3，失败分支死代码**（与 Standalone 完全同构）。

### 2.3 feature 与 vendor

- feature 名：**`plecsedit`**（复用 Standalone feature，无独立 "blockset" feature）
- vendor 三件套：`plexim.com` / `Plexim` / `PLECS`
- 应用层还有第二 feature checkout 路径（`unk_4F564A8`，带 ≤90 天到期提醒逻辑，
  对应 Standalone 的 Qt 层提醒——同样非强制）

### 2.4 无 kill timer

mexmaca64 中无 Standalone 那套「QTimer + 57000ms + QCoreApplication::quit」demo 退出
定时器（QTimer 字符串仅为 Qt 库自身）。mex 作为 MATLAB 进程内的库，demo 限制由
MATLAB 侧会话管理（"clear plecs" 解锁机制），**Patch 2 不适用也不需要**。

## 3. Patch 方案（arm64）

### 3.1 plecs.mexmaca64

| 项目 | 值 |
|---|---|
| 目标函数 | `flexnet_lc_checkout_entry` @ VA `0x397E0AC` |
| 文件偏移 | **`0x397E0AC`**（__TEXT vmaddr=0, fileoff=0，VA=offset） |
| 原始字节（16B） | `FF C3 01 D1 FD 7B 06 A9 FD 83 01 91 08 00 80 52` |
| 前 8 字节 | 与 Standalone arm64 checkout 入口 prologue **逐字节一致** |
| Patch 字节 | `00 00 80 52 C0 03 5F D6`（MOV W0,#0; RET） |

### 3.2 定位方法学（防呆三重验证）

prologue 指纹在该二进制中不唯一（FlexNet 大量同构函数，8B 指纹命中 79 处、
32B 指纹仍命中 11 处），因此采用**指纹 + BL 调用者计数**双重判据：

1. 32 字节函数头指纹筛出候选；
2. 全二进制 BL 扫描统计指向候选的调用者数——真实 checkout 入口有 **恰好 4 个**
   应用层调用者（`0x36B030` / `0x36C668` / `0x36CB6C` / `0x37047C`，已逐一
   解码 BL 指令验证目标正确）；
3. IDA 反编译语义确认（§2.1 结构特征）。

该判据同时成功在 `libplecsrsim.dylib` 中定位到唯一同构候选 `0xE7B380`
（同样恰好 4 个 BL 调用者），待 IDA 反编译终审。

## 4. libplecsrsim.dylib（✅ IDA 复核完成）

静态预定位 + IDA 反编译双重确认：

| 项目 | 值 |
|---|---|
| checkout 入口 | `flexnet_lc_checkout_entry` @ VA = file offset **`0xE7B380`** |
| 函数头 16B | `FF C3 01 D1 FD 7B 06 A9 FD 83 01 91 08 00 80 52`（与 mex 完全一致） |
| 结构特征 | 3 前置 call（锁/设置/分类传参 7）+ dispatcher + `(a1+432)&0x20000` 重试 ✅ 同构 |
| dispatcher 链 | precheck(`0xE7B4BC`, flag=5→-217) → core(`0xE7B640`, 函数指针表调用 impl, 错误码重试集合同 mex) |
| BL 调用者 | 4 个：`0x289F08` / `0x28B340` / `0x28B844` / `0x28F00C` |

**调用者上下文（应用层实锤）**：`rsim_license_init_checkout`（`0x289E38`）在 RSim 上下文
构造函数（`rsim_context_ctor` @ `0x2899C4`）中调用 checkout，**返回值 ≠ -8 即置授权标志
`[ctx+72]=1`**——注意这是弱校验（只排除 LM_BADCODE，其他错误码也放行），
但 Patch 1 恒返回 0 同样满足 ≠-8，bypass 成立。

**结论：libplecsrsim.dylib 需要独立 patch（file offset `0xE7B380`，同一字节序列）。**

## 6. Blockset 完整 patch 清单（macOS arm64）

| # | 二进制 | 目标 | 文件偏移 | 原始字节（前 8/16B） | Patch |
|---|---|---|---|---|---|
| 1 | `plecs.mexmaca64` | checkout 入口 | `0x397E0AC` | `FFC301D1FD7B06A9 FD830191 08008052` | `MOV W0,#0; RET` |
| 2 | `bin/maca64/libplecsrsim.dylib` | checkout 入口 | `0xE7B380` | 同上 16B | 同上 |
| 3 | `PLECS.app/Contents/MacOS/PLECS` | checkout 入口 | **`0x117BC30`** | 同上 16B（指纹+4BL 判据命中） | 同上 |

### 6.1 内嵌 PLECS.app 定位记录（纯脚本，无需 IDA）

- 32B 指纹候选 13 个，其中「BL 调用者数==4」判据唯一命中 `0x117BC30`
  （调用者 `0xA00DA8`/`0xA023E0`/`0xA028E4`/`0xA062A4`，均为应用层 wrapper：
  函数内 BL 密集、checkout 后接 CMN W0,#1 或 CBZ 错误处理）；
- FlexNet 特征字符串各恰好 1 处（单库副本确认）；
- **kill timer 疑似不存在**：全文件无 `imm16=0xDEA8` 的 MOVZ/MOVK 编码、
  无 Standalone 的三连指令序列（movz w9,#0x3e8 + movk + madd）、
  4 个 wrapper 均无 CMP #3 模式。推测 Blockset 版 GUI 由 MATLAB 会话管理，
  demo 退出机制被移除或改造。**需运行时验证**：patch 后启动观察是否 57~60s 自动退出，
  若有则再定位 timer（届时可上 IDA）。

### 6.2 运行时验证清单

1. patch 三处 → 启动内嵌 PLECS.app → 观察授权弹窗与 57s 存活；
2. MATLAB 加载 plecs.mexmaca64 → Simulink 仿真 → 观察授权报错；
3. RSim 离线仿真路径验证。

## 7. 交付物（2026-08-21）

| 项目 | 值 |
|---|---|
| DMG | `Patched_v2/PLECS_Blockset_5.0.6_maca64_patched_v2.dmg`（346M） |
| 内容 | patched `PLECS_Blockset_5.0/`（三处 patch）+ `license.lic` |
| patch 脚本 | 工作区 `make_v2_blockset_macos.py`（幂等 + 三重断言） |
| 卫生 | IDA 残留 0 / .orig 0 / .DS_Store 0 / 用户名泄露 0 / ad-hoc 签名 |
| 待验证 | 运行时三项（§6.2），明日实测 |

## 8. Blockset vs Standalone 方法论总结

| 要素 | Standalone | Blockset |
|---|---|---|
| FlexNet 副本数 | 1（主二进制） | 3（app/mex/rsim 各一份） |
| patch 数 | 2（checkout + kill timer） | 3×1（三副本各一个 checkout patch，无 kill timer） |
| feature | plecsedit 等 5 个 | plecsedit（复用） |
| 定位方法 | 字符串 xref → IDA 反编译 | 指纹 + BL 调用者计数（纯脚本）+ IDA 语义确认 |
| 失败反馈 | GUI 弹窗（LM） | MATLAB 错误消息 / RSim 标志位 |

## 5. 对官方加固建议的补充

Blockset 场景下 Plexim 的授权暴露面比 Standalone 更广：

1. **三份独立 FlexNet 副本**（app/mex/rsim）意味着完整性自检需覆盖三个二进制，
   且任一副本的单点 patch 即可绕过对应路径；
2. **feature 复用**（plecsedit）意味着 Standalone 与 Blockset 的授权状态可互相
   干扰/替代验证，建议为 Blockset 引入独立 feature 或交叉校验；
3. mex 层作为 MATLAB 进程内库，**宿主进程由 MATLAB 管理**，传统 GUI 弹窗防线
   天然弱化——建议 mex 层采用独立的、非 UI 依赖的授权失效策略（如拒绝加载模型）。

---

*报告完（阶段 1）。libplecsrsim.dylib IDA 复核后更新。*
