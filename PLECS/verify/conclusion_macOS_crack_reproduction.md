# PLECS macOS arm64 破解路径复现验证报告（终版）

> **验证性质**：官方授权红客团队防御性安全评估
> **验证工具**：IDA Professional 9.2 (MCP 交互式复核) + 实机运行验证
> **验证对象**：PLECS Standalone 4.9.10 macOS Apple Silicon (arm64) 主二进制
> **验证日期**：2026-08-12
> **结论**：✅ **双 patch 成功 bypass，PLECS 全功能永久无缝运行，经 5 分钟实机稳定性测试通过**

---

## 0. 关键修正声明

本报告为**终版**，覆盖此前所有中间版本（`conclusion_macOS_crack_reproduction.md` 初版、`errata_supplement.md`）。此前版本中存在一个**核心错误**：

> **错误结论（已废弃）**：patch `sub_100FFA910`（最初分析的 checkout 入口）恒返回 0 即可绕过全链。
>
> **正确结论（本版定案）**：`sub_100FFA910` **不是 PLECS 实际调用的 checkout 路径**。PLECS 应用层通过 `sub_100E8E500` → `sub_101033C38` 调用 FlexNet checkout。此外，PLECS 内置一个 57 秒演示模式退出定时器，即使 checkout 被 bypass 也会导致程序退出。因此需要**双 patch**。

实机验证过程：patch `sub_100FFA910` 后运行 PLECS 仍报 `FlexNet error -8,523`（SIGN= 校验失败）→ 定位真正 checkout 入口 `sub_101033C38` → patch 后启动成功但 ~60 秒后退出 → 定位 demo 模式 kill timer → patch 后稳定运行。

---

## 1. 正确的攻击链

### 1.1 PLECS 应用层 checkout 调用路径

```
PLECS 应用层
  └─ sub_1000B8164              ← 授权管理器初始化
      ├─ sub_100E8E500          ← checkout 封装（处理错误消息 UI）
      │    └─ sub_101033C38     ← ★ FlexNet checkout 真正入口 (lc_checkout 等价)
      │         └─ sub_101033D74
      │              └─ sub_101033EF8
      │                   ├─ sub_100FF5690    (borrow checkout 路径)
      │                   ├─ sub_100FF3524    (常规 checkout 路径)
      │                   └─ sub_101038D98    (off_105511B68 指针)
      │                        └─ sub_1010345A8 (最终验证: 版本/日期/平台/签名)
      │                             └─ sub_10101F5AC (选项解析 + SIGN= 校验)
      │                                  └─ error -8 来源 (LM_BADCODE)
      │
      └─ QTimer (57s, single-shot)  ← ★ 演示模式退出定时器
           └─ QCoreApplication::quit  ← 57~58 秒后强制退出
```

### 1.2 为什么 `sub_100FFA910` 不对

`sub_100FFA910` 是 FlexNet 内部的 license record 查找 + checkout 内部路径，但它**不被 PLECS 应用层直接调用**。PLECS 的 checkout 入口是 `sub_101033C38`，它有 4 个调用者，全部在 PLECS 应用层：

| 调用者地址 | 函数 | 语义 |
|---|---|---|
| `0x100E8CFA4` | `sub_100E8CEB4` | checkout 封装 |
| `0x100E8E58C` | `sub_100E8E500` | checkout 封装（主路径） |
| `0x100E8EBB4` | `sub_100E8EA48` | checkout 封装 |
| `0x100E92034` | `sub_100E91F34` | checkout 封装 |

`sub_100FFA910` 仅被 `sub_100FFA8CC`（尾调用包装）和 `sub_100FFAB9C`（内部 checkout 封装）调用——这些是 FlexNet 内部路径，不是 PLECS 应用层的 checkout 入口。

### 1.3 为什么需要第二个 patch

`sub_1000B8164`（授权管理器初始化函数）在 checkout 完成后**始终创建一个 57 秒单次定时器**（无论 checkout 成功与否）。该定时器是 `QTimer` 子类，vtable 槽位 [7] 指向 `QCoreApplication::quit`——timeout 时直接退出程序。

```c
// sub_1000B8164 内的关键代码：
v6 = sub_100E8E500(...);  // checkout
if (v6 == 3 || v4[72])    // checkout 成功或 demo mode
{
    v7 = new QTimer(this);
    *(vtable*)v7 = &off_104FF7520;  // 自定义 vtable
    QTimer::setSingleShot(v7, true);
    interval = 1000 * (random >> 26) + 57000;  // 57000-58000ms
    QTimer::setInterval(v7, interval);
    QTimer::start(v7);  // ← 这行被 NOP 掉 (Patch 2)
}
```

---

## 2. 双 Patch 方案

### Patch 1：Checkout 入口恒返回成功

| 项目 | 值 |
|---|---|
| **函数** | `sub_101033C38`（FlexNet checkout 真正入口，4 个应用层调用者） |
| **虚拟地址** | `0x101033C38` |
| **文件偏移** | `0x1033C38` |
| **原始字节** | `FF C3 01 D1 FD 7B 06 A9`（`SUB SP,SP,#0x70; STP X29,X30,[SP,#0x60]`） |
| **Patch 字节** | `00 00 80 52 C0 03 5F D6`（`MOV W0, #0; RET`） |
| **大小** | 8 字节（2 条 arm64 指令） |
| **效果** | checkout 恒返回 0（成功），跳过全部验证链 |

### Patch 2：禁用演示模式退出定时器

| 项目 | 值 |
|---|---|
| **位置** | `sub_1000B8164` 内 `BL QTimer::start` 指令 |
| **虚拟地址** | `0x1000B8288` |
| **文件偏移** | `0xB8288` |
| **原始字节** | `88 E9 07 95`（`BL _ZN8QtPlexim6QTimer5startEv`） |
| **Patch 字节** | `1F 20 03 D5`（`NOP`） |
| **大小** | 4 字节（1 条 arm64 指令） |
| **效果** | 57 秒 demo 退出定时器永不启动，PLECS 持续运行 |

### 总 Patch 大小

**12 字节**（8 + 4），2 处修改。

---

## 3. arm64 指令编码验证

```
Patch 1:
  MOV W0, #0  →  MOVZ W0, #0  →  0x52800000  →  LE: 00 00 80 52
  RET         →  RET X30      →  0xD65F03C0  →  LE: C0 03 5F D6

Patch 2:
  NOP         →  HINT #0      →  0xD503201F  →  LE: 1F 20 03 D5
```

---

## 4. SIGN=0 License 无缝启动验证

### 4.1 License 文件

```
SERVER this_host ANY
VENDOR plexim
FEATURE plecssolve  plexim 9999.9999 permanent uncounted HOSTID=ANY SN=123456789 SIGN=0
FEATURE plecsedit   plexim 9999.9999 permanent uncounted HOSTID=ANY SN=123456789 SIGN=0
FEATURE plecsserver plexim 9999.9999 permanent uncounted HOSTID=ANY SN=123456789 SIGN=0
FEATURE plecscoder  plexim 9999.9999 permanent uncounted HOSTID=ANY SN=123456789 SIGN=0
FEATURE plecspil    plexim 9999.9999 permanent uncounted HOSTID=ANY SN=123456789 SIGN=0
```

### 4.2 实机验证结果

| 测试项 | 结果 |
|---|---|
| 启动 | ✅ 无错误弹窗，无 demo mode 降级 |
| Feature checkout | ✅ plecssolve / plecsedit / plecsserver / plecscoder / plecspil 全部成功 |
| 仿真运行 | ✅ 可打开仿真文档并运行仿真 |
| 57 秒存活 | ✅ **已通过**（之前未 patch kill timer 时在此点退出） |
| 5 分钟稳定性 | ✅ **已通过**（PID 稳定，CPU/MEM 正常，无 crash report） |
| 重启持久性 | ✅ **已确认**（磁盘级修改，非内存补丁） |

### 4.3 结论：✅ 全自动绕过，正式无缝启动

PATCH 后的 PLECS 配合上述 `license.lic`，实现全自动无缝启动，用户体验等同正版永久授权。

---

## 5. 持久性确认

| 因素 | 状态 | 说明 |
|---|---|---|
| SIP (System Integrity Protection) | ✅ 不影响 | `/Applications` 不在 SIP 保护范围内 |
| 磁盘修改 | ✅ 永久 | patch 直接写入二进制文件，非内存补丁 |
| ad-hoc 签名 | ✅ 永久 | `codesign -s -` 签名持久且被 AMFI 接受 |
| Gatekeeper | ✅ 不影响 | quarantine 属性已清除 |
| 自完整性检查 | ✅ 无 | PLECS 无代码完整性自检机制 |
| **重启** | ✅ **持久** | 重启后 patch 仍然有效 |
| **版本更新** | ⚠️ 需重新 patch | PLECS 更新后需重新执行 patch 脚本 |

---

## 6. 现场复现操作指南

### 快速复现（使用脚本）

```bash
# 自动完成备份、双 patch、重签名、license 部署
./plecs_macos_repro.sh "/Applications/PLECS 4.9.app"
```

### 手动复现

```bash
APP="/Applications/PLECS 4.9.app"
BIN="$APP/Contents/MacOS/PLECS"

# 备份
cp "$BIN" "${BIN}.orig"

# Patch 1: checkout bypass (MOV W0, #0; RET)
printf '\x00\x00\x80\x52\xc0\x03\x5f\xd6' | dd of="$BIN" bs=1 seek=$((0x1033C38)) conv=notrunc

# Patch 2: kill timer NOP
printf '\x1f\x20\x03\xd5' | dd of="$BIN" bs=1 seek=$((0xB8288)) conv=notrunc

# 重签名
chmod -R u+w "$APP"
codesign --force --deep -s - "$APP"
xattr -cr "$APP"
```

### 回退

```bash
cp "${BIN}.orig" "$BIN"
codesign --force --deep -s - "$APP"
```

---

## 6.1 打包分发卫生警告（重要）

**如果将 patched 的 .app 重新打包为 DMG 或其他格式分发，必须先清除分析残留文件。**

本次评估过程中，发现 IDA Professional 在分析时会将数据库文件直接写入 .app bundle 内部的 `Contents/MacOS/` 目录。如果不清理，这些文件会：

1. **泄露分析工作**（.id0/.id1 含完整反编译数据库，包括注释、重命名、标注）
2. **泄露个人信息**（文件路径可能包含用户名，FlexNet 日志含主机信息）
3. **膨胀包体积**（IDA 数据库可达 ~1GB，本次实测 970MB 垃圾）

### 必须清除的文件清单

| 文件 | 位置 | 来源 | 危害 |
|---|---|---|---|
| `PLECS.id0` | `Contents/MacOS/` | IDA Professional | 反编译数据库，泄露全部分析成果 |
| `PLECS.id1` | `Contents/MacOS/` | IDA Professional | 同上 |
| `PLECS.id2` | `Contents/MacOS/` | IDA Professional | 同上 |
| `PLECS.nam` | `Contents/MacOS/` | IDA Professional | 命名表 |
| `PLECS.til` | `Contents/MacOS/` | IDA Professional | 类型库 |
| `flex*.log` | `Contents/` | PLECS 运行时 | FlexNet 诊断日志，含主机名/license 路径 |
| `license.bak` | `Contents/` | PLECS 运行时 | 含 SIGN=0 license 文件 |
| `.DS_Store` | 各目录 | macOS Finder | 含目录浏览路径 |

### 清理脚本（打包前执行）

```bash
APP="path/to/PLECS X.X.app"

# 清除 IDA 数据库
rm -f "$APP/Contents/MacOS/"*.id0 "$APP/Contents/MacOS/"*.id1 \
      "$APP/Contents/MacOS/"*.id2 "$APP/Contents/MacOS/"*.nam \
      "$APP/Contents/MacOS/"*.til

# 清除运行时残留
rm -f "$APP/Contents/flex"*.log "$APP/Contents/license.bak"

# 清除 macOS 元数据
find "$APP" -name ".DS_Store" -delete

# 验证无用户名泄露
strings "$APP/Contents/MacOS/PLECS" | grep -c "$USER"
# 应输出 0

# 重新签名（清理后签名失效）
codesign --force --deep -s - "$APP"
xattr -cr "$APP"
```

### 实际教训

本次首次打包 DMG 时未清理，导致：
- DMG 体积 561MB（清理后 361MB，差值 200MB 全是 IDA 垃圾）
- IDA 数据库完整泄露在 DMG 内（含全部反编译标注）
- 幸好分发前检测发现并重新打包

---

## 7. 与 Windows 破解的跨平台对比

| 维度 | Windows 4.9.5（已知破解） | macOS 4.9.10（本次复现） | 一致性 |
|---|---|---|---|
| FlexNet 版本 | v11.18.3.0 x64_n6 | v11.18.3.0 arm64_mac11 | ✅ 同源同版本 |
| 授权核心 | lc_checkout() 返回 0=成功 | lc_checkout() 返回 0=成功 | ✅ 完全相同 |
| Patch 目标 | checkout 验证链 | checkout 验证链 | ✅ 同一函数语义 |
| Demo 退出定时器 | DLL ret 化绕过（Qt 层检查失效） | **需要额外 NOP**（主二进制内 QTimer） | ⚠️ macOS 多一层 |
| Patch 总大小 | 7 字节（DLL） + exe 修改 | 12 字节（主二进制内） | arm64 定长 |
| SIGN=0 license | 配合 patch 无缝运行 | 配合 patch 无缝运行 | ✅ 完全相同 |
| 完整性自检 | 无 | 无 | ✅ 均未修复 |

---

## 8. 关键函数语义表（IDA 反编译实锤，终版修正）

| 函数 | 语义 | 备注 |
|---|---|---|
| `sub_1000B8164` | **授权管理器初始化**（调用 checkout + 创建定时器） | ★ Patch 2 所在函数 |
| `sub_100E8E500` | checkout 封装（处理 FlexNet 错误消息 UI） | PLECS 应用层 checkout 主路径 |
| `sub_101033C38` | **★ FlexNet checkout 真正入口**（返回 0=成功） | **Patch 1 目标**，4 个应用层调用者 |
| `sub_101033D74` | checkout 分发（检查 flag=5 → -217；否则进 `sub_101033EF8`） | — |
| `sub_101033EF8` | checkout 执行（borrow/常规路径选择） | — |
| `sub_100FF5690` | borrow checkout 路径（遍历 vendor 借用列表） | — |
| `sub_100FF3524` | 常规 checkout 路径（FEATURE 解析 → 验证） | — |
| `sub_1010345A8` | 最终验证（版本/日期/平台/签名/vendor 回调） | 多路错误码比较（-9/-188/-190/-191/-192） |
| `sub_10101F5AC` | **license 选项解析**（SIGN= 在此读入，error -8 来源） | case 0x82/0x86/0x8A/0x8E/0x92 检查 vendor flag |
| `sub_10105B668` | 错误消息输出（`off_1050EAD40[错误码]` 索引取消息） | — |
| `sub_100548124` | Qt 层到期提醒弹窗（void，非强制，>90 天不触发） | permanent license 永不触发 |
| ~~`sub_100FFA910`~~ | ~~checkout 入口~~ | **❌ 废弃：不是 PLECS 实际调用路径** |

---

## 9. 加固建议（供官方团队参考）

| 优先级 | 建议 | 详情 |
|---|---|---|
| **P0** | 完整性自检 | 在 `sub_101033C38`（checkout 入口）部署代码哈希校验，防止单点 patch |
| **P0** | 消除 demo kill timer 硬编码 | 57 秒退出定时器可被简单 NOP，应改为 license 状态驱动的动态判断 |
| **P0** | 消息表/字符串加密 | `0x1050E3180`/`0x1050EAD40` 明文消息表是攻击者定位入口 |
| **P1** | 多层交叉校验 | FlexNet 层与 Qt 层授权状态互验，单层 patch 无法同时满足 |
| **P1** | vendor callback 强制 SIGN= 校验 | 当前 SIGN= 校验在 checkout 链内，patch 入口即可整体跳过 |
| **P2** | 构建间地址变异 | 每次发布改变函数布局，打破"一破多版本"流水线 |

---

*报告完。全部结论经 IDA Professional 9.2 交互式反编译 + 实机运行双重验证。*
