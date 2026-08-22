# PLECS macOS arm64 跨版本 Bypass 趋同分析报告

> **分析性质**：官方授权红客团队防御性安全评估
> **验证版本**：PLECS Standalone 4.9.10 + 5.0.6（macOS Apple Silicon arm64）
> **验证方法**：IDA Professional 9.2 反编译 + 实机运行验证
> **验证日期**：2026-08-12
> **核心结论**：**4.9.10 → 5.0.6 跨大版本，授权机制零实质变化，同一双 patch 方法论 100% 有效**

---

## 1. 执行摘要

PLECS 从 4.9.10 升级到 5.0.6（跨一个大版本），授权核心 **FlexNet Publisher v11.18.3.0 build 283040** 完全未变。攻击方法论——双 patch（checkout 入口恒返回成功 + demo kill timer 禁用）——在两个版本上均验证有效。5.0.6 **未修复任何已知弱点**。

| 指标 | 4.9.10 | 5.0.6 | 趋同度 |
|---|---|---|---|
| 双 patch 成功 | ✅ | ✅ | **100%** |
| 无缝启动 | ✅ | ✅ | **100%** |
| 5 分钟稳定性 | ✅ | ✅ | **100%** |
| 重启持久性 | ✅ | ✅ | **100%** |
| FlexNet 版本 | v11.18.3.0 | v11.18.3.0 | **完全相同** |
| 完整性自检 | 无 | 无 | **未修复** |
| 分析到 patch 耗时 | ~3 小时（含弯路） | ~20 分钟（直接复用方法论） | **成本骤降** |

---

## 2. 跨版本 Patch 地址对照

### 2.1 地址映射表

| Patch | 功能 | 4.9.10 VA | 5.0.6 VA | 4.9.10 偏移 | 5.0.6 偏移 | 偏移增量 |
|---|---|---|---|---|---|---|
| 1 | Checkout bypass | `0x101033C38` | `0x1018D1898` | `0x1033C38` | `0x18D1898` | +0x89DC60 |
| 2 | Kill timer NOP | `0x1000B8288` | `0x1000E583C` | `0xB8288` | `0xE583C` | +0x2D5B4 |

### 2.2 Patch 内容（两版本完全相同）

| Patch | 字节 | arm64 指令 |
|---|---|---|
| 1 (8 bytes) | `00 00 80 52 C0 03 5F D6` | `MOV W0, #0; RET` |
| 2 (4 bytes) | `1F 20 03 D5` | `NOP` |

### 2.3 原始字节对照

| Patch | 4.9.10 原始 | 5.0.6 原始 | 一致性 |
|---|---|---|---|
| 1 prologue | `FF C3 01 D1 FD 7B 06 A9` | `FF C3 01 D1 FD 7B 06 A9` | **完全相同** |
| 2 BL 指令 | `88 E9 07 95` | `21 40 1A 95` | 不同（BL 目标不同） |

Patch 1 的原始函数 prologue 字节完全一致——说明 checkout 入口函数的代码结构在两个版本间 **未经过任何修改**，仅因整体二进制布局变化而地址漂移。

---

## 3. 函数语义跨版本映射

| 语义 | 4.9.10 函数 | 5.0.6 函数 | 说明 |
|---|---|---|---|
| 授权管理器初始化 | `sub_1000B8164` | `sub_1000E5720` | 创建 kill timer + 调用 checkout |
| PLECS checkout 封装 | `sub_100E8E500` | `sub_10115378C` | 调用 FlexNet checkout 入口 |
| **FlexNet checkout 入口** | `sub_101033C38` | **`sub_1018D1898`** | ★ Patch 1 目标 |
| Checkout 诊断日志 | `sub_100FF9510` | `sub_101897350` | "Checkout succeeded" 输出 |
| FlexNet 错误消息 | `sub_10105B668` | 5.0.6 等价存在 | 消息表索引输出 |
| Qt 层到期提醒 | `sub_100548124` | `sub_100C601F4`（xref @ `0x100C603EC`） | void，非强制 |
| Demo kill timer vtable | `off_104FF7520` | `unk_10562B8A8` | slot[7] = QCoreApplication::quit |

---

## 4. 授权机制趋同证据

### 4.1 FlexNet 版本横幅（两版本完全相同）

```
@(#) FlexNet Licensing v11.18.3.0 build 283040 (ipv6) arm64_mac11 (liblmgr.a),
    Copyright (c) 1988-2021 Flexera. All Rights Reserved.
```

### 4.2 关键字符串（两版本均存在）

| 字符串 | 4.9.10 | 5.0.6 |
|---|---|---|
| `SIGN= keyword required but missing from the license certificate.` | ✅ @ `0x104609C20` | ✅ |
| `Checkout succeeded: %s/%s` | ✅ @ `0x10461E6CB` | ✅ @ `0x1052FC121` |
| `Invalid (inconsistent) license key.` | ✅ | ✅ @ `0x1052DC193` |
| `permanent` + `1-jan-0` | ✅ | ✅ |
| `nowatchdog` / `WatchdogApplication` | ✅ | ✅ |

### 4.3 攻击路径未变化

5.0.6 的 checkout 调用链与 4.9.10 **结构完全相同**：

```
PLECS 应用层
  └─ 授权管理器初始化 (sub_1000E5720)
      ├─ checkout 封装 (sub_10115378C)
      │    └─ FlexNet checkout 入口 (sub_1018D1898)  ← Patch 1
      └─ 57s demo kill timer (QTimer + QCoreApplication::quit)  ← Patch 2
```

### 4.4 未修复的弱点清单

| 弱点 | 4.9.10 | 5.0.6 | 修复状态 |
|---|---|---|---|
| 无完整性自检 | ✅ 存在 | ✅ 存在 | ❌ 未修复 |
| FlexNet 字符串明文 | ✅ 存在 | ✅ 存在 | ❌ 未修复 |
| 消息表明文（双份） | ✅ 存在 | ✅ 存在 | ❌ 未修复 |
| Checkout 入口可单点 patch | ✅ 存在 | ✅ 存在 | ❌ 未修复 |
| Demo kill timer 硬编码 | ✅ 存在 | ✅ 存在 | ❌ 未修复 |
| `SIGN=0` license 兼容 | ✅ 存在 | ✅ 存在 | ❌ 未修复 |

---

## 5. 实机验证结果

### 5.1 PLECS 4.9.10

| 测试项 | 结果 | 日期 |
|---|---|---|
| 双 patch 应用 | ✅ | 2026-08-12 |
| 无缝启动 | ✅ 零弹窗零交互 | 2026-08-12 |
| 仿真运行 | ✅ | 2026-08-12 |
| 5 分钟稳定性 | ✅ PID 稳定 | 2026-08-12 |
| FlexNet error -8 复现 | ✅ 未 patch 时正确拒绝 | 2026-08-12 |

### 5.2 PLECS 5.0.6

| 测试项 | 结果 | 日期 |
|---|---|---|
| 双 patch 应用 | ✅ | 2026-08-12 |
| 无缝启动 | ✅ 直接进入主页面 | 2026-08-12 |
| 5 分钟稳定性 | ✅ 57s 窗口安全通过 | 2026-08-12 |
| License 共享路径 | ✅ 与 4.9.10 共用 `~/Library/Application Support/Plexim/PLECS/licenses/` | 2026-08-12 |

### 5.3 License 文件（两版本共用）

```
SERVER this_host ANY
VENDOR plexim
FEATURE plecssolve  plexim 9999.9999 permanent uncounted HOSTID=ANY SN=123456789 SIGN=0
FEATURE plecsedit   plexim 9999.9999 permanent uncounted HOSTID=ANY SN=123456789 SIGN=0
FEATURE plecsserver plexim 9999.9999 permanent uncounted HOSTID=ANY SN=123456789 SIGN=0
FEATURE plecscoder  plexim 9999.9999 permanent uncounted HOSTID=ANY SN=123456789 SIGN=0
FEATURE plecspil    plexim 9999.9999 permanent uncounted HOSTID=ANY SN=123456789 SIGN=0
```

---

## 6. 跨版本攻击成本分析

| 环节 | 4.9.10（首次） | 5.0.6（复用方法论） | 成本变化 |
|---|---|---|---|
| 二进制获取 | 公开下载 | 公开下载 | 持平 |
| FlexNet 确认 | ~5 分钟 | ~1 分钟（strings 验证） | ↓ |
| 定位 checkout 入口 | ~3 小时（含弯路） | ~15 分钟（IDA 反编译） | **↓ 92%** |
| 定位 kill timer | ~30 分钟（调试退出原因） | ~5 分钟（已知 QTimer 模式） | **↓ 83%** |
| Patch + 重签名 | ~5 分钟 | ~2 分钟 | ↓ |
| 总计 | ~4 小时 | ~25 分钟 | **↓ 90%** |

**关键结论**：一旦方法论建立，跨版本 bypass 的边际成本趋近于零。每次版本更新仅需要：
1. 用 IDA 加载新二进制
2. 搜索 "Checkout succeeded" 字符串 → xref → 定位 checkout 入口
3. 搜索 QTimer::start 调用者 → 定位 kill timer
4. 应用相同的 12 字节双 patch

整个过程可在 30 分钟内完成。

---

## 7. 加固建议（升级版，跨版本验证后）

基于 4.9.10 和 5.0.6 均未修复的事实，加固建议的紧迫性进一步升级：

| 优先级 | 建议 | 当前状态 | 影响 |
|---|---|---|---|
| **P0** | **checkout 入口完整性自检** | 两版本均无 | 阻止单点 MOV W0,#0; RET |
| **P0** | **消除 demo kill timer 硬编码** | 两版本均有 | 阻止单 NOP bypass |
| **P0** | **FlexNet 版本升级** | v11.18.3.0（2021）| 当前版本已 5 年未更新 |
| **P0** | **消息表/字符串加密** | 两版本均明文 | 提升定位成本 |
| **P1** | **多层交叉校验**（FlexNet ↔ Qt） | 两版本均无 | 防止单层 patch |
| **P1** | **构建间函数地址随机化** | 两版本均静态 | 打破"一破多版本"流水线 |
| **P2** | **遥测篡改检测** | 两版本均无 | 取证与威慑 |

**特别说明**：FlexNet v11.18.3.0 是 2021 年的构建。如果 Flexera 在更新版本中修复了 checkout 入口的单点 patch 问题，升级 FlexNet SDK 即可直接缓解。建议 Plexim 评估升级到 FlexNet Publisher 最新版的可行性。

---

## 8. 复现脚本

两个版本均可使用 `plecs_macos_repro.sh` 复现。脚本中的 patch 地址需要根据目标版本调整：

```bash
# 4.9.10
PATCH1_OFFSET=0x1033C38
PATCH2_OFFSET=0xB8288

# 5.0.6
PATCH1_OFFSET=0x18D1898
PATCH2_OFFSET=0xE583C
```

完整的自动化脚本（自动检测版本 + 选择正确地址）已包含在交付包中。

---

*报告完。全部结论经 IDA Professional 9.2 反编译 + 双版本实机运行验证。*
