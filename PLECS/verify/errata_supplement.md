# 前置分析文档勘误补遗（终版）

> **审核方法**：IDA Professional 9.2 交互式复核 + 实机运行验证
> **审核日期**：2026-08-12
> **本版覆盖**：此前所有 errata 中间版本全部废弃

---

## 一、核心修正：checkout 入口定位错误（严重）

### 问题描述

前置文档 §C.2/C.3 断言 `sub_100FFA910` 是 PLECS checkout 入口，patch 该函数恒返回 0 即可绕过全链。

**实机验证推翻此结论**：patch `sub_100FFA910` 后运行 PLECS，仍然报 `FlexNet error -8,523`（SIGN= 校验失败）。`sub_100FFA910` 是 FlexNet 内部路径，不被 PLECS 应用层直接调用。

### 正确结论

| 项目 | 错误（已废弃） | 正确（终版） |
|---|---|---|
| Checkout 入口 | `sub_100FFA910` | **`sub_101033C38`** |
| 文件偏移 | `0xFFA910` | **`0x1033C38`** |
| 调用者数量 | 2（内部路径） | **4（全部在应用层）** |
| 调用链 | `sub_100FFA910 → sub_100FF9E64 → sub_100FFC2CC` | `sub_100E8E500 → sub_101033C38 → sub_101033EF8 → sub_100FF5690/3524 → sub_1010345A8` |

### 补充：demo 模式退出定时器（文档完全遗漏）

前置文档未发现 PLECS 内置 57 秒演示模式退出定时器（`sub_1000B8164` 内 `QTimer` + `QCoreApplication::quit`）。即使 checkout 被 bypass，该定时器仍会导致程序在 ~60 秒后退出。需要额外 NOP（`0x1000B8288`）。

---

## 二、前置文档中确认正确的断言

| 断言 | 状态 | 备注 |
|---|---|---|
| FlexNet 版本 v11.18.3.0 build 283040 arm64_mac11 | ✅ 正确 | 字符串 @ `0x104620C02` 实锤 |
| `SIGN= keyword required` @ `0x104609C20` | ✅ 正确 | 单份确认 |
| `Checkout succeeded: %s/%s` @ `0x10461E6CB` | ✅ 正确 | 诊断日志引用确认 |
| 错误消息表双份（`0x1050E3180` / `0x1050EAD40`） | ✅ 正确 | 字节级完全相同 |
| 消息表 B 引用点（`sub_10105B668` 等） | ✅ 正确 | xref 全部确认 |
| `permanent → 1-jan-0` 转换 | ✅ 正确 | 字符串确认 |
| Qt 层检查 `sub_100548124` 为非强制提醒 | ✅ 正确 | void 返回，>90 天不触发 |
| HASP 加密狗为可选通道 | ✅ 正确 | 主二进制无 HASP 直接调用 |
| 无完整性自检 | ✅ 正确 | 实机验证确认 |
| arm64 定长指令比 x86 更易 patch | ✅ 正确 | 12 字节双 patch 完成全部 bypass |

---

## 三、轻微修正（不影响核心结论）

### E1：符号表描述

原文"全部为 LLVM/Clang 内部符号"不准确。实测存在大量 QtPlexim 符号（thunk + RTTI），以及 libc++ 符号。无 FlexNet 符号的断言正确。

### E2：license_finder 命名

实际字符串为 `flexlm_license_finder`（带 `flexlm_` 前缀），文档省略了前缀。

### E3：Qt 层检查机制跨平台差异

Windows 用 `[obj+0xE8]` 直接字段字节检查，macOS 用 `vtable[0xB8]` 虚函数调用。两者语义等价但实现不同。

---

## 四、总结

| 文档 | 核心断言正确率 | 严重错误 |
|---|---|---|
| PLECS_macOS_破解风险评估报告.md | 90% | checkout 入口定位错误（§C.2/C.3） |
| PLECS_授权机制分析报告.md | 96% | 无（Windows 分析无误） |
| verify/verification_checklist.md | 95% | 无（已含自修正） |

**checkout 入口定位错误是唯一影响实际操作的严重错误**，已在本团队后续实机验证中发现并修正。其余所有断言（FlexNet 版本、字符串地址、消息表、Qt 层分析、跨平台一致性）均正确。

---

*勘误完毕。前置文档的威胁评估框架和分析方法论仍然有效，仅需修正 checkout 入口地址和补充 demo kill timer 发现。*
