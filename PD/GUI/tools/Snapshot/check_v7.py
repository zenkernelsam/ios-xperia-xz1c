# -*- coding: utf-8 -*-
"""直接复算 LayoutGrid v7 的 Validate() 断言，找出失败项。"""
seg_h = 58
ring_top = 190
ring_d = 288
panel1 = 560
panel2 = 672
panel_h = 84
opt_top = 780
opt_h = 50
strategy = 790          # ← 疑点：opt_top 780 + opt_h 50 = 830 > 790！
mode = strategy + 70    # 860
slider_label = mode + 70  # 930
slider = slider_label + 32  # 962
action = slider + 64    # 1026
action_h = 96
status_h = 34
footer = 40
canvas_h = 1240
status = canvas_h - footer - status_h  # 1166

checks = [
    ("环在面板上方(留足间距)", ring_top + ring_d + 20 <= panel1),
    ("面板1在面板2上方", panel1 + panel_h + 20 <= panel2),
    ("面板2在说明行上方", panel2 + panel_h + 16 <= opt_top),
    ("说明行在策略上方", opt_top + opt_h + 12 <= strategy),
    ("策略行在模式上方", strategy + seg_h + 12 <= mode),
    ("模式行在滑条上方", mode + seg_h + 12 <= slider_label),
    ("滑条在按钮上方", slider + slider_h + 16 <= action),
    ("按钮在状态栏上方", action + action_h + 12 <= status),
    ("状态栏上方留 footer", status + status_h + footer == canvas_h),
]
for n, ok in checks:
    print(("PASS" if ok else "FAIL"), n)

# 正确推导：
opt_end = opt_top + opt_h  # 830
strategy2 = opt_end + 20   # 850
mode2 = strategy2 + seg_h + 12  # 920
slider_label2 = mode2 + seg_h + 12  # 990
slider2 = slider_label2 + 26  # 1016
action2 = slider2 + 36 + 16  # 1068
action_bottom = action2 + action_h  # 1164
status2 = action_bottom + 12  # 1176
needed = status2 + status_h + footer  # 1250
print()
print(f"正确推导: strategy={strategy2} mode={mode2} slider_label={slider_label2}")
print(f"slider={slider2} action={action2}..{action_bottom} status={status2} 需画布={needed}")
