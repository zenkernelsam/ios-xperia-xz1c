# -*- coding: utf-8 -*-
"""在 DEVELOPMENT_LOG.md 的 v5 小节之后追加 v6 小节。"""
import io

path = r"D:\Desktop\Patch\PD\GUI\winform\DEVELOPMENT_LOG.md"
with io.open(path, encoding="utf-8") as f:
    content = f.read()

marker = "环 DFM 坐标/直径/34% 占比、圆心白字、双面板 82%/84% 覆盖、分段按钮 16px 间距无重叠、\n双滑条、按钮 369×88 矩形、状态栏贴底、标题栏 4 元素——全部按 DFM 权威值命中。\n\n### 发布\n`publish\\winform.exe` 已更新（0 警告/0 错误）。未执行任何 EC 写入。"

v6 = marker + """

## 2026-08-31 · v6：底部裁切 bug + 字号双重除法修复 + 高级设置 DFM 对齐

> 用户实测三连：①底部错位（按钮被裁）②顶部字体太小 ③高级设置过小。指示"有问题继续查 IDA"。

### 问题 1 根因：窗口高度硬编码漂移
`ConfigureWindow` 高度硬编码 `1064`（Wise 原高），LayoutGrid 画布已是 `1120`
（含我们的控制区 56px）→ 窗口矮 56 逻辑像素 → 主按钮底部正好被裁。
**修复**：画布尺寸改从 `LayoutGrid.CanvasWidth/Height` 单一来源读取（杜绝再漂移）。

### 问题 2 根因：字号双重除法（自摆乌龙）
`PixelFont` 内部已 `sizePx * uiScale`，但我传入前又 `20F / uiScale` ——
两次相抵，200% 屏字号回到 96DPI 尺寸（物理上小一半）。
**修复**：直接传 DFM 像素值（PixelFont 语义="DFM px"）：标题 26、面板正文 22、
分段 18、主按钮 **30（= BtnOpt DFM Font.Height=-30 原值）**、次级 16、小注 15。

### 问题 3：高级设置对齐 TfrmSettings DFM（parse_settings_dfm.py）
IDA 解析 `TfrmSettings` @0xB08078：**914×1109 @ 216DPI**；CheckBox 高 45、
按钮 225×56、ComboBox 52、TrackBar 449×49 —— 全部 30px 级字号。
**重写**：940×760@216 口径（三块功能紧凑化），标题 30、正文/按钮 22、小注 17，
按钮 210-210×62（DFM 225×56 比例），Slider 高 56。观感与 Wise 设置页同量级。

### 机器验证（verify_v6.py 14/14 PASS）
按钮四角完整+下方有背景（裁切修复）、按钮白像素 395（大字号生效，阈值 150）、
环 282/288 DFM 坐标、圆心白字、双面板 79/80%、分段/滑条/状态栏/标题大字（305 白像素）。

### 发布
`publish\\winform.exe` 已更新。未执行任何 EC 写入。"""

assert marker in content, "v5 小节标记未找到"
content = content.replace(marker, v6, 1)
with io.open(path, "w", encoding="utf-8", newline="\n") as f:
    f.write(content)
print("appended v6 section OK")
