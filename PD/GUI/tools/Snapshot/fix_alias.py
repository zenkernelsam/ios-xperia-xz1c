# -*- coding: utf-8 -*-
"""Snapshot Program.cs: 替换 G.* 别名为独立变量。"""
import io

p = r"D:\Desktop\Patch\PD\GUI\tools\Snapshot\Program.cs"
s = io.open(p, encoding="utf-8").read()
for old, new in [("G.Title", "FTitle"), ("G.Sub", "FSub"), ("G.Body", "FBody"),
                 ("G.Segment", "FSeg"), ("G.Action", "FAction"),
                 ("G.Label", "FLabel"), ("G.Small", "FSmall")]:
    s = s.replace(old, new)
io.open(p, "w", encoding="utf-8", newline="\n").write(s)
print("done")
