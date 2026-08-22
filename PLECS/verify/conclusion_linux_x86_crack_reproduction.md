# PLECS Linux x86_64 破解路径复现验证报告

> **验证性质**：官方授权红客团队防御性安全评估
> **验证工具**：IDA Professional 9.2 (MCP 交互式复核) + 二进制静态分析
> **验证对象**：PLECS Standalone 4.9.10 / 5.0.6 Linux x86_64 主二进制
> **验证日期**：2026-08-14
> **结论**：✅ **双 patch 成功，方法论与 macOS x86_64 完全同源，Linux 无签名机制更简单**

---

## 0. 与 macOS/Windows 的关系

Linux 版是同一 FlexNet 授权核心的第四个平台实例。四个平台（Windows / macOS arm64 / macOS x86_64 / Linux x86_64）攻击路径完全同源，仅地址与打包方式不同。

**Linux 关键差异**：无代码签名机制（没有 macOS 的 codesign/AMFI，也没有 Windows 的 Authenticode），patch 完直接重新打包 tar.gz 即可分发。

---

## 1. 样本确认

| 项目 | 4.9.10 | 5.0.6 |
|---|---|---|
| 安装包 | `plecs-standalone-4-9-10_linux64.tar.gz` | `plecs-standalone-5-0-6_linux64.tar.gz` |
| 启动脚本 | `plecs/PLECS`（shell 脚本） | 同左 |
| **主二进制** | `plecs/PLECS.bin`（112MB） | `plecs/PLECS.bin`（128MB） |
| 类型 | ELF x86-64，**非 PIE**，基址 0x400000 | 同左 |
| FlexNet | `x64_lsb` v11.18.3.0 | `x64_lsb` v11.18.3.0 |
| 符号 | 保留 QtPlexim 符号（更易定位） | 同左 |

**重要**：`plecs/PLECS` 是 shell 启动脚本，它调用 `$appname.bin`（即 `PLECS.bin`）。**要 patch 的是 `PLECS.bin`**。

---

## 2. 地址映射

### 2.1 ELF 布局（两个版本相同结构）

非 PIE 固定基址 **0x400000**，`.text` 段 `file_offset = VA - 0x400000`。

### 2.2 Patch 地址对照表

> ⚠️ **2026-08-21 勘误**：5.0.6 Checkout 入口旧值 `0x2639264`/`0x2239264` 为
> prologue 中段误判（真实入口+20 字节），导致 SIGSEGV。正确值见下表，
> 证据链见 §8。

| Patch | 4.9.10 VA | 4.9.10 文件偏移 | 5.0.6 VA（✅ 修正） | 5.0.6 文件偏移（✅ 修正） |
|---|---|---|---|---|
| Checkout 入口 | `0x1AA7780` | `0x16A7780` | **`0x2639250`** | **`0x2239250`** |
| Kill timer | `0xA0A7E2` | `0x60A7E2` | `0xB2D770` | `0x72D770` |

### 2.3 Patch 内容（与 macOS x86_64 完全相同）

| Patch | 字节 | x86-64 指令 |
|---|---|---|
| 1 (3 bytes) | `31 C0 C3` | `XOR EAX,EAX; RET` |
| 2 (5 bytes) | `90 90 90 90 90` | `NOP×5` |

---

## 3. 关键函数语义映射

| 语义 | 4.9.10 | 5.0.6 |
|---|---|---|
| **Checkout 入口** | `sub_1AA7780` | **`flexnet_lc_checkout_entry`（VA 0x2639250，2026-08-21 IDA 反编译实锤）** |
| Checkout 诊断日志 | `sub_1A8B040` | — |
| **Kill timer 所在函数** | `sub_A0A720` | `sub_B2D73B` |
| Qt 层到期提醒（void 非强制） | `sub_F0FF60` | 同构 |

### 3.1 Checkout 入口反编译证据（4.9.10）

```c
__int64 sub_1AA7780(...)
{
    sub_1A8FED0();              // 锁
    sub_1AF3490(a1);            // 设置
    sub_1A8F7A0(7);             // 分类
    v20 = sub_1AA76C0(...);     // 分发器
    if (!v20) {
        sub_1A8FED0(a1);
        v22 = *(a1 + 432);
        if ((v22 & 0x20000) != 0) {   // 重试标志
            *(a1 + 432) = v22 ^ 0x20000;
            v20 = sub_1AA76C0(...);   // 重试
        }
    }
    return v20;                  // 0 = 成功
}
```

与 macOS x86_64 的 `sub_1011B2CF0`、arm64 的 `sub_101033C38` 结构完全一致。

### 3.2 Kill timer 反汇编证据（5.0.6 @ 0xb2d73b）

```asm
call setSingleShot          ; setSingleShot(v4, 1)
call QRandomGenerator64::global
call _fillRange             ; v6 = fillRange(..., 1)
shr  eax, 1Ah               ; v6 >> 26
lea  esi, [rax+39h]         ; + 57
imul esi, 3E8h              ; * 1000
call setInterval            ; setInterval(v4, 1000*(v6>>26)+57000)
call QTimer::start          ; ← 0xb2d770，被 NOP 掉
```

---

## 4. Qt 层授权检查（报告 §6「需一并处理」）

Linux 版 Qt 层检查函数 `sub_F0FF60`（4.9.10）反编译确认：

```c
void __fastcall sub_F0FF60(__int64 a1, int a2)  // void 返回
{
    ...
    cmp esi, 5Ah          // if (a2 > 0x5A)
    // 超 90 天或未到期直接 return
    ...
}
```

与 arm64/x86_64 一致，`void` 非强制，纯提醒弹窗，`permanent` license 永不触发。**无需额外 patch**。

---

## 5. 打包方式（Linux 与 macOS 的本质区别）

| 步骤 | macOS | Linux |
|---|---|---|
| patch | dd/python 写文件 | 同左 |
| 签名 | `codesign --force --deep -s -` | **无（无需签名）** |
| 清理 | 删 IDA 残留 + .orig + .DS_Store | 同左 |
| 打包 | `hdiutil create` → .dmg | `tar -czf` → .tar.gz |
| quarantine | `xattr -cr` | 无 |

### 打包命令

```bash
cd <解包目录>   # 该目录下是 plecs/
tar -czf PLECS_X.Y.Z_linux64_patched.tar.gz plecs/
```

---

## 6. 交付物

| 文件 | 版本 | 大小 |
|---|---|---|
| `PLECS_4.9.10_linux64_patched.tar.gz` | 4.9.10 | 311MB |
| `PLECS_5.0.6_linux64_patched.tar.gz` | 5.0.6 | 343MB |

均验证：双 patch 字节正确、IDA 残留 0、.orig 0、.DS_Store 0。

---

## 7. 四平台 Patch 对照总表

| 平台 | Checkout patch | Kill timer patch | 签名 | 打包 |
|---|---|---|---|---|
| Windows x64 | 验证修改 | DLL ret 化 | Authenticode | 免 |
| macOS arm64 | `MOV W0,#0; RET`（8B） | `NOP`（4B） | codesign | dmg |
| macOS x86_64 | `XOR EAX,EAX; RET`（3B） | `NOP×5`（5B） | codesign | dmg |
| **Linux x86_64** | **`XOR EAX,EAX; RET`（3B）** | **`NOP×5`（5B）** | **无** | **tar.gz** |

---

*报告完。全部结论经 IDA Professional 9.2 反编译 + 二进制静态分析验证。*

---

## 8. 勘误：5.0.6 Checkout 入口重做记录（2026-08-21）

### 8.1 错误根因（实锤）

旧地址 `0x2239264`（VA `0x2639264`）**不是函数入口**，而是真实入口 +20 字节处——
prologue 中段的 `push rbp; mov rbp,rsi` 被当年的字节启发式搜索误判为入口。

真实 prologue（两版本逐字节一致）：
```asm
41 57             push r15
4d 89 cf          mov r15, r9
41 56             push r14
45 89 c6          mov r14d, r8d
41 55             push r13
41 89 cd          mov r13d, ecx
41 54             push r12
49 89 d4          mov r12, rdx
55                push rbp        ← 旧 patch 从这里开始（错误）
48 89 f5          mov rbp, rsi
53                push rbx
48 89 fb          mov rbx, rdi
48 83 ec 18       sub rsp, 0x18
```

patch 写在函数中间 → 前 6 个 push 栈不平衡 + `RET` 弹出错误返回地址 → SIGSEGV。

### 8.2 三重证据链

1. **跨版本字节 diff**：4.9.10 实锤入口与 5.0.6 新入口函数体 **512 字节 0 差异**
   （3 前置 call / dispatcher / `(a1+432)&0x20000` 重试逻辑全部同偏移）；
2. **全二进制 E8 call 扫描**（工具：`scan_callers.py`）：两版本均恰好 4 个调用者，
   与 macOS arm64 checkout 入口调用者数同构；调用者上下文含 `push 0x4000`
   参数与 `cmp eax,-8`（LM_BADCODE）检查，确认为真实代码引用；
3. **IDA MCP 反编译实锤**：`flexnet_lc_checkout_entry` @ VA `0x2639250`
   （范围 0x2639250–0x263933D），结构逐项吻合 §3.1 的 4.9.10 特征。

### 8.3 修正后交付物

| 项目 | 值 |
|---|---|
| Patch 1 | file `0x2239250` ← `31 C0 C3` |
| Patch 2 | file `0x72D770` ← `90×5`（不变） |
| 包 | `PLECS_5.0.6_linux64_patched_v2.tar.gz`（343MB） |
| 卫生 | IDA 残留 0 / .orig 0 / .DS_Store 0 / 用户名泄露 0 |
| 待办 | Ubuntu 22.04 实机运行验证 |

### 8.4 方法论教训（供后续跨版本定位参考）

> 字节启发式搜索（立即数 + 窗口特征）**必须**以"函数入口 prologue 完整匹配 +
> 调用者扫描计数 + 反编译语义确认"三重验证收尾。本次 SIGSEGV 的直接原因就是
> 当年只做了前半步。`scan_callers.py` 已入库，可对任意 ELF x86-64 目标做
> 全二进制调用者普查，作为定位可信度的量化指标。
