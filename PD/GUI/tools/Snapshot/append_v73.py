# -*- coding: utf-8 -*-
"""DEVELOPMENT_LOG 追加 v7.3。"""
import io

path = r"D:\Desktop\Patch\PD\GUI\winform\DEVELOPMENT_LOG.md"
with io.open(path, encoding="utf-8") as f:
    content = f.read()

marker = "### Snapshot 工程修正\nLayoutGrid 引用改为 winform.dll（此前 Compile Include 与 dll 双份定义产生\nCS0436 类型冲突警告 75 条——单一来源原则）。\n\n### 发布\n`publish\\winform.exe` 已更新。未执行任何 EC 写入。"

v73 = marker + """

## 2026-08-31 · v7.3：顶部字号再上调 + 面板全宽（用户截图反馈残留两处）

### 用户截图诊断
①高级设置按钮和标题字仍小（26px 在 200% 屏=23 物理px，观感不足）；
②面板文字截断："循环：10..." —— 文案 686px 超出面板 450px 宽。

### 修复（LayoutGrid.FontPx 全面上调 1.4 倍 + 面板全宽）
- Title 26→**34**、Sub 15→**20**、Body 25→**28**、Segment 20→**22**、
  Label 20→**22**、Small 16→**18**（Action 保持 30 = DFM 原值）；
- 标题栏高 56→**64** 配 34px 标题；高级设置按钮 160×36→**210×48**；
  最小化/关闭热区 88→**100**、字形 26→**34**；
- **信息面板 450→604 全宽**（= 内容区宽，"循环：100 次"不再截断）。

### 机器验证（verify_v73.py 8/8 PASS）
标题栏高度 64、标题白像素 1288（v7 560 → 翻倍）、高级设置按钮区 1184 非底色像素、
面板右缘 769 内卡片色、全宽完整 79%、按钮四角、关闭/最小化大字形。

### 发布
`publish\\winform.exe` 已更新。未执行任何 EC 写入。"""

assert marker in content
content = content.replace(marker, v73, 1)
with io.open(path, "w", encoding="utf-8", newline="\n") as f:
    f.write(content)
print("v7.3 log appended")
