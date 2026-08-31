# -*- coding: utf-8 -*-
"""修复字号双重除法 bug：DFM 像素值直接传 PixelFont（它内部已乘 uiScale）。"""
import io
import os

path = r"D:\Desktop\Patch\PD\GUI\winform\Form1.cs"
with io.open(path, "r", encoding="utf-8") as f:
    src = f.read()

if len(src) < 50000:
    raise SystemExit("Form1.cs 异常")

# 字号基准（DFM @216DPI）：TextHeight=30。df(px) 直接传 PixelFont。
# 逻辑：PixelFont 内部 sizePx*uiScale，而 uiScale=DPI/216 → 物理px = df*DPI/216 ✓
replacements = [
    # 标题栏
    ('        int titleFontPx = (int)Math.Round(20F / uiScale);',
     '        const int titleFontPx = 26;   // DFM 26px@216 ≈ 标题（TextHeight30 的 0.87 倍）'),
    ('        titleBarMark.Font = PixelFont("Segoe UI Symbol", titleFontPx * 0.9F, FontStyle.Bold);',
     '        titleBarMark.Font = PixelFont("Segoe UI Symbol", 22F, FontStyle.Bold);'),
    ('        deviceLine.Font = PixelFont("Microsoft YaHei UI", titleFontPx * 0.65F, FontStyle.Regular);',
     '        deviceLine.Font = PixelFont("Microsoft YaHei UI", 15F, FontStyle.Regular);'),
    ('        advancedButton.Font = PixelFont("Microsoft YaHei UI", titleFontPx * 0.7F, FontStyle.Bold);',
     '        advancedButton.Font = PixelFont("Microsoft YaHei UI", 15F, FontStyle.Bold);'),
    # 内容区
    ('        int bodyFontPx = (int)Math.Round(20F / uiScale);   // 面板正文 20 物理px',
     '        const int bodyFontPx = 22;    // DFM 22px@216 → 面板正文'),
    ('        int subFontPx = (int)Math.Round(15F / uiScale);    // 次级文字 15 物理px',
     '        const int subFontPx = 16;     // 次级/标签'),
    ('        int segFontPx = (int)Math.Round(17F / uiScale);    // 分段按钮 17 物理px',
     '        const int segFontPx = 18;     // 分段按钮'),
    ('        int btnFontPx = (int)Math.Round(22F / uiScale);    // 主按钮 22 物理px（Wise -30）',
     '        const int btnFontPx = 30;     // 主按钮 = Wise DFM Font.Height=-30 原值'),
    # ConfigureChoiceButton 的固定 14px 也改用 segFontPx 口径
    ('        button.Font = PixelFont("Microsoft YaHei UI", 14F, FontStyle.Bold);',
     '        button.Font = PixelFont("Microsoft YaHei UI", 18F, FontStyle.Bold);'),
]

applied = 0
for old, new in replacements:
    if old in src:
        src = src.replace(old, new)
        applied += 1
    else:
        print(f"WARN 未找到: {old[:60]}...")

tmp = path + ".tmp"
with io.open(tmp, "w", encoding="utf-8", newline="\n") as f:
    f.write(src)
os.replace(tmp, path)
print(f"applied {applied}/{len(replacements)} replacements, size={os.path.getsize(path)}")
