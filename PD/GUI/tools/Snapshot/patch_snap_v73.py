# -*- coding: utf-8 -*-
"""Snapshot Program.cs → v7.3（标题栏 64px/FontPx 上调/面板 604 全宽）。"""
import io

p = r"D:\Desktop\Patch\PD\GUI\tools\Snapshot\Program.cs"
s = io.open(p, encoding="utf-8").read()

# 标题栏高度 56→64 由 LayoutGrid 读取，无需改。需改：
# 1. titleMark/headline/deviceLine/advanced/min/close 的 bounds
s = s.replace('titleMark.SetBounds(16, 6, 40, 44);', 'titleMark.SetBounds(16, 8, 44, 48);')
s = s.replace('headline.SetBounds(64, 2, 500, 28);', 'headline.SetBounds(68, 2, 480, 30);')
s = s.replace('deviceLine.SetBounds(66, 30, 500, 20);', 'deviceLine.SetBounds(70, 34, 480, 22);')
s = s.replace('advanced.SetBounds(W - 270, 6, 170, 44);', 'advanced.SetBounds(W - 340, 8, 210, 48);')
s = s.replace('titleMinimize.SetBounds(W - 200, 0, 96, winform.LayoutGrid.TitleBarHeight);',
              'titleMinimize.SetBounds(W - 230, 0, 100, winform.LayoutGrid.TitleBarHeight);')
s = s.replace('titleClose.SetBounds(W - 104, 0, 96, winform.LayoutGrid.TitleBarHeight);',
              'titleClose.SetBounds(W - 115, 0, 100, winform.LayoutGrid.TitleBarHeight);')
# 2. 字号由 FontPx 读取——已是 FTitle 等，无需改
# 3. 面板宽度由 LayoutGrid 读取（InfoCardWidth 604），无需改
# 4. 最小化/关闭字形字号 28→34
s = s.replace('Font = new Font("Segoe UI", 28F, FontStyle.Regular, GraphicsUnit.Pixel),',
              'Font = new Font("Segoe UI", 34F, FontStyle.Regular, GraphicsUnit.Pixel),')

io.open(p, "w", encoding="utf-8", newline="\n").write(s)
print("snapshot v7.3 OK")
