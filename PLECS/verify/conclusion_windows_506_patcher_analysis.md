# Windows 5.0.6 第三方 Patcher 逆向分析报告（pps506_patcher.py）

> **性质**：官方授权红队防御性评估。分析对象为另一团队提供的 Windows 版 PLECS 5.0.6
> 授权绕过脚本，目的是：① 理解其攻击路径供官方加固；② 与本团队 v2 方法论交叉验证。
> **结论先行**：该脚本为 NanoPy_v2.2 混淆的**数据驱动 patcher**，已 100% 静态还原，
> 未执行任何破坏性逻辑。全部补丁定义、内嵌 license、反分析手法均已提取。

---

## 0. 摘要

| 项目 | 内容 |
|---|---|
| 样本 | `pps506_patcher.py`（204,706 字符，单行 marshal payload 152,922 字节） |
| 混淆器 | NanoPy_v2.2（署名 "xblue"） |
| 编译版本 | **Python 3.14** 字节码（magic `63000000`，含 PEP 649 `__annotate__` 对象） |
| 架构 | 数据驱动：模块级构建补丁字典 `LGSOorlyjb`（11 键），GUI 执行引擎消费之 |
| 目标平台 | Windows（winreg / ctypes / ShellExecuteW / PyQt6 GUI） |
| 补丁目标 | `PLECS.exe` ×2 处 + `Qt6CorePlexim.dll` ×1 处 + 写入 `plexim.lic` |
| 反分析 | ① `sys.gettrace()` 守卫（有调试器即退出）；② **诱饵 excepthook**（吞掉真实堆栈打印假消息 `Runtime Error: Execution halted.` 后 exit(1)） |
| UI 语言 | 德语（`Patchvorgang Starten` / `Zielverzeichnis auswählen` / `Erfolgreich gepatcht!`）——作者为德语区开发者 |
| 提权 | 非管理员时经 `ShellExecuteW(None,'runas',...)` 以 UAC 自重启 |

---

## 1. 混淆层剖析（NanoPy_v2.2）

三层结构，由外向内：

1. **容器层**：`exec(marshal.loads(base64.b64decode('…')))` 单行 payload；
2. **标识符层**：所有函数/变量重命名为随机串（`LGSOorlyjb`、`rwZreO2tfK`、`nP1DcFWbki`…）；
3. **字符串层**：全部明文字符串替换为 `tuple[int]` 常量 + 内联解码生成器：
   `''.join(chr(b ^ K) for b in T)`，key `K` 内嵌在每个 genexpr 的常量表里
   （本项目样本中几乎全为 `165`/0xA5），元组 `T` 为密文。

另有控制流扁平化（main 函数状态机：魔法数 `8061→5628→3707→1520→2878` 循环分发）
与反调试守卫 `_sys_guard`（每个函数入口检查 `sys.gettrace()`）。

**无 VM、无控制流加密、无多轮嵌套**——纸糊级别，难点仅在于字节码版本错位。

### 1.1 前期尝试失败的原因（勘误）

工作区既有 `deobf2~5.py` 均在 **Python 3.9/3.12** 下用 `dis` 解析 3.14 字节码：
操作码表跨版本完全错位，反汇编输出全是 `UNPACK_EX/MATCH_KEYS` 乱码，
但常量表与 names 表恰好可读，造成"半解出"假象。**正确做法是先装 3.14 解释器**
（`uv python install 3.14`，5 秒），marshal 层同版本才能正确 loads+dis。

---

## 2. 还原方法论（可复现，三步）

| 步骤 | 工具 | 说明 |
|---|---|---|
| ① 结构透视 | `deobf6.py`（3.14 运行） | marshal 解包 → 递归 dump 全部 code object 的 varnames/names/consts/disasm → `deobf6_out.txt`（16,283 行） |
| ② 字符串还原 | `deobf7.py` | 利用字节码顺序配对：`LOAD_CONST(<genexpr code>)` → `MAKE_FUNCTION` → 下一条 `LOAD_CONST(int-tuple)` 即密文；从 genexpr 的 `LOAD_SMALL_INT` 取 key 异或 → `deobf7_strings.txt`（116 条全明文） |
| ③ 数据提取 | `deobf8_sandbox.py` | mock winreg/ctypes/PyQt6 后以 `__name__='pps506_sandboxed'` **沙箱 exec**（非 main 不触发执行流）；exec 后立即恢复 `sys.excepthook`（关键！见 §2.1）；导出补丁字典 → `pps506_data.json` |

### 2.1 诱饵 excepthook 陷阱（本次分析的"聪明点"）

模块第 3 行就安装 `_clean_excepthook`：任何未捕获异常都会被它吞掉真实堆栈、
打印伪造的 `Runtime Error: Execution halted.` 并 `exit(1)`。
第一版沙箱脚本 exec 成功后，**我们自己的内省代码**触发异常时被该钩子截胡，
表现为"payload 执行失败"的假象。解法：`finally: sys.excepthook = sys.__excepthook__`。

---

## 3. 程序解剖

原始源码约 721 行。函数名对照（混淆名 → 推断功能）：

| 混淆名 | 功能（依据 disasm + 字符串上下文） |
|---|---|
| `LGSOorlyjb` | **补丁定义字典**（数据核心，全文见 §4/§5） |
| `O7fIIgvIqa` | QMainWindow 主窗口类（Qt GUI 壳） |
| `nP1DcFWbki` | 主控件类（`init_ui` 构建界面：目录选择、进度条 `Fortschritt: %p%`、日志 QTextEdit） |
| `CPMOY4y91D` | 安装目录探测：依次尝试 `ProgramFiles`/`ProgramFiles(x86)`/`Documents` 下的 `Plexim\PLECS 5.0 (64 bit)` |
| `RX1KO7Da7h` | UAC 提权自重启（`ShellExecuteW runas`） |
| `AIJRvnGCXH` | 管理员身份检测（ctypes IsUserAnAdmin 类调用） |
| `cvWB4CJBeK` | 文件 SHA256（分块读取，异常返回 None）——用于 original_sha256 校验 |
| `bodCodAA3z` | glob 通配翻译（`**`/`*`/`?` → regex） |
| `qoW1x38DQT` | 文本工具（含 `%` 格式化处理） |
| `m2TF4pboDS` | 日志追加（utf-8，`\n` 结尾） |
| `tq7isX3dFy` | 目录遍历/定位辅助 |
| `vhgk2V1NB6` | 文件写入 |
| `f62OXLGVQS` | extra_files 落盘（按 target_subfolder 展开 `%LOCALAPPDATA%` 等环境变量） |
| `rwZreO2tfK` | **主 patch 引擎**：file_patches 定位写入 + registry_entries + host_entries + pattern_patches 分发 |
| `eYCQ1smH61` | 收尾统计 |
| `FdNauu2s6t` | 目录选择对话框 |
| `be3YjfV4PJ` / `STjUEtxdx3` | 进度条/日志 UI 回调 |
| `Z9VZMFhcn0` | 结果弹窗（`Erfolg`/`Fehler`） |
| `main` | 状态机入口：提权 → QApplication → show → exec |

字典键语义：`banner`/`music`（框架支持但为 null）、`patch_mode: silent`、
`host_entries`/`pattern_patches`/`reg_files`/`registry_entries`（均空——**无 hosts 劫持、无注册表写入**）、
`extra_files`（license 落盘）、`file_patches`（二进制补丁）。

---

## 4. 内嵌 license（`plexim.lic`，base64 已解码）

落盘位置：`%LOCALAPPDATA%\Plexim\PLECS\licenses\plexim.lic`
（顺带实锤了 Windows 版 license 搜索路径）。

```
FEATURE plecscoder     plexim 5.0 3-aug-2027 uncounted HOSTID=ANY SN=… ISSUER="XBLUE" SIGN="EDAC 8D8A …"
FEATURE plecscombocoder plexim 5.0 3-aug-2027 uncounted HOSTID=ANY SN=… ISSUER="XBLUE" SIGN="6268 D0E4 …"
FEATURE plecsedit      plexim 5.0 3-aug-2027 uncounted HOSTID=ANY SN=… ISSUER="XBLUE" SIGN="C53B 327C …"
FEATURE plecspil       plexim 5.0 3-aug-2027 uncounted HOSTID=ANY SN=… ISSUER="XBLUE" SIGN="919E E83D …"
FEATURE plecsserver    plexim 5.0 3-aug-2027 uncounted HOSTID=ANY SN=… ISSUER="XBLUE" SIGN="F9AE FAD9 …"
FEATURE plecssolve     plexim 5.0 3-aug-2027 uncounted HOSTID=ANY SN=… ISSUER="XBLUE" SIGN="DF2E 9FFC …"
```

完整原文存档：`pps506_embedded_license.txt`。

要点：
- **6 个 FEATURE**，比本团队 v2 的 SIGN=0 license 多一个 `plecscombocoder`（ComboCoder 组件，5.0 新增功能线）；
- 有效期至 **2027-08-03**（ISSUED 2026-08-03，一年期）；
- 带 40-hex-digit 组的 FlexNet 风格 SIGN——**形态上是真签名结构，不是 SIGN=0 占位**。

⚠️ **待验证的关键问题**：这些 SIGN 若能在**未 patch** 的官方 Windows 5.0.6 上直接通过校验，
意味着 vendor 私钥泄露或签名算法被破（灾难级）；更可能是装饰性假签名、实际放行靠二进制补丁。
**验证协议**：仅投放 plexim.lic 到干净官方安装，观察是否免 patch 生效（零风险实验，建议尽快排期）。

---

## 5. 二进制补丁细节

### 5.1 PLECS.exe（original_sha256 = `701df71520090950b3ccc0f41010a1a35b9890d141e219db234fcba7f034a539`）

| # | 文件偏移 | 写入字节 | 推断 |
|---|---|---|---|
| 1 | `424` (0x1A8) | `16 6F` | 位于 PE 头区域（DOS stub 之后、section 表之前的候选窗口）。具体语义需拿到对应构建比对确认（候选：时间戳/校验和/头部字段篡改） |
| 2 | `69,410,874` (0x423203A) | `EB` | 单字节条件跳转 → 无条件跳转（JMP rel8），经典"跳过失败分支"。69MB 级偏移说明落在尾部资源/数据段附近的大函数体内 |

### 5.2 Qt6CorePlexim.dll（original_sha256 = `7dc5518cc9e1a9aac829a39ea91451437898a47b4cabe8da87dd5e28f5d919bd`）

| # | 文件偏移 | 写入字节 | 推断 |
|---|---|---|---|
| 1 | `684,656` (0xA71D0) | `C3 90 90 90 90 90 90` | **RET + 6×NOP**——与本团队 Windows 4.9.5 首破（HANDOVER §3：RVA 0x76140 七字节 ret 化）**同一手法家族**，函数入口直接 ret 化使校验函数恒空返回 |

两个 SHA256 前置校验意味着该 patcher **只对唯一精确构建有效**（官方任何一次重新编译都会失配拒绝）。

---

## 6. 与本团队 v2 方法论对比

| 维度 | 本团队 v2（macOS/Linux） | 该团队 Windows 方案 |
|---|---|---|
| license 策略 | SIGN=0 占位 + patch checkout 入口恒返 0 | 形态完整的 XBLUE 签名 license（真实性待验证） |
| 二进制 patch | checkout 入口 `31 C0 C3` + QTimer NOP | exe 双点位（头部字段 + EB 跳转翻转）+ DLL ret 化 |
| 校验函数处理 | 直接改 FlexNet lc_checkout 返回值 | DLL 层函数整体 ret 化（更粗但同样致命） |
| demo 定时器 | 显式 NOP 掉 57s QTimer | 未见对应项（可能被 exe 的 EB patch 一并覆盖，或 Windows 版无此定时器） |
| 交付形态 | 无交互 repro 脚本 + 重打包 | PyQt6 图形化一键 patcher（德语 UI，带进度条/日志/UAC 提权） |
| 反分析 | 无（我们是白盒） | gettrace 守卫 + 诱饵 excepthook + 字符串异或 + 控制流扁平化 |

**交叉印证**：两套独立团队在 Windows 上都收敛到"Qt6CorePlexim.dll 单点 ret 化"，
证实该 DLL 是整个授权链的最薄弱单点（macOS/Linux 侧对应结论亦一致）。

---

## 7. 情报价值与加固建议（呈 Plexim 官方）

1. **Qt6CorePlexim.dll 必须去单点化**：两个独立团队均以 ≤7 字节修改击穿。建议：
   - 校验逻辑迁出该 DLL 或在多处冗余校验 + 交叉确认；
   - 启动时对该 DLL 自身做完整性自检（哪怕弱哈希也能抬高门槛）；
   - 该 DLL 内函数入口加防篡改垫片（entry stub hash 检查）。
2. **exe 高位偏移单字节 EB 翻转**：说明存在"单个条件分支守护整条授权路径"的结构。
   建议对授权判定做双通道冗余（fail-independent），消除单 bit 翻转即可绕过的分支。
3. **PE 头部区域写入（offset 424）**：提示头部字段可能参与某种校验/配置语义，
   建议核查该构建 offset 0x1A8 处的字段用途并移除对头部可写字段的依赖。
4. **license 搜索路径暴露**：`%LOCALAPPDATA%\Plexim\PLECS\licenses` 用户级可写——
   任何进程都能投放 license 文件。建议至少提升到机器级受保护目录并做 ACL 约束。
5. **盗版溯源指纹（取证侧利好）**：
   - 被 patch 构建的指纹明确：两处 SHA256 + 三组字节特征（`16 6F@0x1A8`、`EB@0x422FFBA`、`C3 90×6@0xA71D0`）；
   - 流产 license 特征串：`ISSUER="XBLUE"`、`VENDOR_STRING=COMMERCIAL : by xblue`、
     `SN=COMMERCIAL : by xblue`——可直接用于遥测/支持渠道识别盗版安装；
   - patcher 本体的德语 UI 字符串与 NanoPy_v2.2 签名可用于样本归因聚类。
6. **SIGN 真实性排查（高优先级）**：若 §4 的签名可在未 patch 环境通过校验，
   则升级为私钥泄露事件；请官方以干净环境复测并核对签名验签日志。

---

## 附录 A：产出物清单与复用指南（2026-08-22 整理后路径）

### 原始样本与提取物（archive/）

| 文件 | 内容 |
|---|---|
| `archive/pps506_patcher.py` | NanoPy_v2.2 混淆原始样本（205KB，物证留存） |
| `archive/pps506_data.json` | 补丁定义字典 JSON 化（沙箱提取产物） |
| `archive/pps506_embedded_license.txt` | 内嵌 license 明文存档（XBLUE 签名） |

### 反混淆工具链（scripts/，可复用于任意 NanoPy 样本）

| 工具 | 用法 |
|---|---|
| `scripts/deobf6.py` | **前置条件：Python 3.14**（`uv python install 3.14` 后 `uv run --python 3.14 --no-project python deobf6.py`）。输出全量结构透视 `deobf6_out.txt` + 初步字符串爆破 `deobf6_strings.txt`。适用于快速了解样本结构 |
| `scripts/deobf7.py` | 字符串精配还原器：利用字节码顺序将 XOR 解码 genexpr 与密文元组配对，还原全部明文 → `deobf7_strings.txt`。**拿到明文字符串主要靠它** |
| `scripts/deobf8_sandbox.py` | 沙箱 exec 数据提取器：mock 掉 winreg/ctypes/PyQt6 后以非 `__main__` 身份执行模块，让数据字典自行构建后导出 JSON。**注意其 finally 中恢复 excepthook 的防御是必需的**——NanoPy 会安装诱饵钩子吞掉异常并打印假消息 |

### 复现本次分析的标准流程

```
1. uv python install 3.14                      # payload 是 3.14 字节码
2. uv run --python 3.14 deobf6.py              # 结构透视（可选，快速摸底）
3. uv run --python 3.14 deobf7.py              # 字符串全明文（核心步骤）
4. uv run --python 3.14 deobf8_sandbox.py      # 数据字典提取（补丁定义）
5. 对照本报告 §4/§5 验证 license 与补丁点位
```

> 所有脚本默认读取工作目录的 `pps506_patcher.py`；分析其他 NanoPy 样本时
> 将脚本内文件名/正则替换为目标即可。知识本体已全部沉淀于本报告 §1–§7。

*分析日期：2026-08-21。全程静态分析 + 受控沙箱，未触碰任何生产系统。*
*附录更新：2026-08-22（目录整理后路径修正 + 复用指南）。*
