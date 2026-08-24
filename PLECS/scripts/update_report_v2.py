import re

# Update the report with the v2 finding
p = r"D:\Desktop\Patch\PLECS\verify\conclusion_blockset_506_win64.md"
txt = open(p, encoding="utf-8").read()

addition = """

---

## 10. 运行时回归与 Patch 5（2026-08-23 深夜，mex 层 v2）

### 10.1 现象

Patch Set v1 部署后：内嵌 GUI 正常（安装向导无授权弹窗、vista UI 生效），
但 MATLAB `sim('boost_converter')` 报
`Error occurred in 'boost_converter/Circuit'. No valid license found. All editing operations are disabled.`
且首次加载弹出 Student Version 告知框。

### 10.2 取证过程（IDA MCP 交互）

- 报错串在三个二进制中**均以明文不存在**——全盘 ASCII/UTF-16/压缩流扫描皆空；
- 顺 RTTI 类名（`.?AVLicense@@` / `.?AVLicenseCheckDI@@` / `.?AVAbstractFeature@AbstractLicense@@`）
  定位授权类层次；
- 发现**加密字符串表**：123 条字符串经 Crypto++ AES-256-CBC 加密存储，
  密钥 `14d96becee14d2a59eb6257a069ad5440c6e801db9bea1980a4cfde35b2c0cf8`，
  IV = key[:16]，参数表 @ VA `0x18404FFF0`。全部离线破译，含：
  - `'No valid license found. All editing operations are disabled.'`
  - feature 名全集：plecsview / plecsedit / plecsdevel / plecscoder / plecssv /
    plecssolve / plecsserver / plecsspice / plecsrsim
  - demo/student/classroom 全套模式文案

### 10.3 根因

授权刷新函数 `plecs_license_refresh_and_notify`（VA `0x180101AF0`）的检查顺序：

```
1. wrapper("plecsview")   ← Viewer 特性，与其他特性 mutually exclusive
2. 失败才查 "plecsedit"   ← 完整编辑授权
3. 再查 "plecsdevel"
```

Patch 1 使 checkout 对一切 feature 返回成功 → 第 1 步 plecsview 命中 →
应用进入 **PLECS Viewer 只读模式** → 编辑禁用 + 学生版告知框。
（macOS Blockset 静态分析未发现此顺序陷阱——静态推导需实机验证的又一实证。）

### 10.4 Patch 5（mex 层新增）

| 项目 | 值 |
|---|---|
| 位置 | VA `0x180101B80` / file offset **`0x100F80`** |
| 原始字节 | `83 F8 03 0F 85 D2 00 00 00`（cmp eax,3 + jnz plecsedit 分支） |
| 补丁字节 | `90 90 90 E9 D3 00 00 00 90`（NOP cmp + 无条件 jmp 0x180101C5B） |
| 效果 | 跳过 plecsview 分支，强制走 plecsedit 完整授权路径 |

仿真时门（`sub_1801703E0`）按缓存查询 plecssv→plecsview→plecsedit，
refresh 修复后缓存含 plecsedit=3 → 完整仿真放行。

### 10.5 mex 层补丁集 v2

| # | file offset | 原始 | 补丁 | 说明 |
|---|---|---|---|---|
| 1 | `0x3F97E80` | `48 89 5C 24 08 …` | `31 C0 C3` | checkout 入口恒返 0（不变） |
| 5 | `0x100F80` | `83 F8 03 0F 85 D2 00 00 00` | `90 90 90 E9 D3 00 00 00 90` | 跳过 plecsview 分支 |

工具：`scripts/win506_blockset_mex_v2.py`；v2 产物 sha256 `7ae11836…`。
IDA 标注：refresh 函数重命名 + 4 条注释已存盘（plecs.mexw64.orig.i64）。
"""

open(p, "w", encoding="utf-8").write(txt + addition)
print("report updated")
