# -*- coding: utf-8 -*-
"""v7 字号补丁：全部字体改用 LayoutGrid.FontPx（IDA 实测体系）。

关键语义修正：PixelFont(dfPx) 内部 sizePx*uiScale，而 uiScale=DPI/216，
所以物理px = df*DPI/216 —— 传 DFM 原值即可，任何 /uiScale 预处理都是错的。
"""
import io
import os

path = r"D:\Desktop\Patch\PD\GUI\winform\Form1.cs"
with io.open(path, encoding="utf-8") as f:
    src = f.read()

if len(src) < 50000:
    raise SystemExit("Form1.cs 异常")

replacements = [
    # ---- 标题栏 ----
    ('        const int titleFontPx = 26;   // DFM 26px@216 ≈ 标题（TextHeight30 的 0.87 倍）',
     '        int titleFontPx = LayoutGrid.FontPx.Title;   // IDA 实测体系'),
    ('        titleBarMark.Font = PixelFont("Segoe UI Symbol", 22F, FontStyle.Bold);',
     '        titleBarMark.Font = PixelFont("Segoe UI Symbol", LayoutGrid.FontPx.Title, FontStyle.Bold);'),
    ('        deviceLine.Font = PixelFont("Microsoft YaHei UI", 15F, FontStyle.Regular);',
     '        deviceLine.Font = PixelFont("Microsoft YaHei UI", LayoutGrid.FontPx.Sub, FontStyle.Regular);'),
    ('        advancedButton.Font = PixelFont("Microsoft YaHei UI", 15F, FontStyle.Bold);',
     '        advancedButton.Font = PixelFont("Microsoft YaHei UI", LayoutGrid.FontPx.Sub, FontStyle.Bold);'),
    # ---- 内容区字号声明 ----
    ('        const int bodyFontPx = 22;    // DFM 22px@216 → 面板正文',
     '        int bodyFontPx = LayoutGrid.FontPx.Body;    // IDA 实测 -25'),
    ('        const int subFontPx = 16;     // 次级/标签',
     '        int subFontPx = LayoutGrid.FontPx.Label;    // 行标题/标签'),
    ('        const int segFontPx = 18;     // 分段按钮',
     '        int segFontPx = LayoutGrid.FontPx.Segment;  // 分段按钮'),
    ('        const int btnFontPx = 30;     // 主按钮 = Wise DFM Font.Height=-30 原值',
     '        int btnFontPx = LayoutGrid.FontPx.Action;   // 主按钮 = DFM -30'),
    # ---- 状态栏小字 ----
    ('        statusLine.Font = PixelFont("Microsoft YaHei UI", subFontPx, FontStyle.Regular);',
     '        statusLine.Font = PixelFont("Microsoft YaHei UI", LayoutGrid.FontPx.Small, FontStyle.Regular);'),
]

applied = 0
for old, new in replacements:
    if old in src:
        src = src.replace(old, new)
        applied += 1
    else:
        print(f"WARN 未找到: {old[:70]}")

tmp = path + ".tmp"
with io.open(tmp, "w", encoding="utf-8", newline="\n") as f:
    f.write(src)
os.replace(tmp, path)
print(f"applied {applied}/{len(replacements)}, size={os.path.getsize(path)}")
