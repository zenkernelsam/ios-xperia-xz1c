# -*- coding: utf-8 -*-
"""直接调用 LayoutGrid.Validate() 的逻辑复算（不经 GUI）。"""
seg_w = 158
margin = 48
title_w = 88
pad = 8
canvas_w = 700
canvas_h = 966

ring_d = 540
ring_top = 70
card_h = 52
sub_h = 30
seg_h = 40
slider_label_h = 18
slider_h = 30
action_h = 54
status_h = 22

gap_ring_card = 12
gap_card_card = 6
gap_card_row = 12
gap_rows = 10
gap_action_status = 6

ring_y = ring_top
info_y = ring_y + ring_d + gap_ring_card
sub_y = info_y + card_h + gap_card_card
strategy_y = sub_y + sub_h + gap_card_row
mode_y = strategy_y + seg_h + gap_rows
slider_label_y = mode_y + seg_h + gap_rows
slider_y = slider_label_y + slider_label_h
action_y = slider_y + slider_h + gap_rows
status_y = action_y + action_h + gap_action_status

print(f"ring_y={ring_y} info={info_y} sub={sub_y} strategy={strategy_y} mode={mode_y}")
print(f"slider_label={slider_label_y} slider={slider_y} action={action_y} status={status_y}")
print(f"status bottom = {status_y + status_h + 4} (canvas {canvas_h})")

checks = [
    ("状态栏底边=画布", status_y + status_h + 4 == canvas_h),
    ("主按钮底边在状态栏上方", action_y + action_h + gap_action_status <= status_y),
    ("滑条行在按钮上方", slider_y + slider_h + 10 <= action_y),
    ("模式行在滑条上方", mode_y + seg_h + 10 <= slider_label_y),
    ("策略行在模式上方", strategy_y + seg_h + 10 <= mode_y),
    ("次卡在策略上方", sub_y + sub_h + 12 <= strategy_y),
    ("主卡在次卡上方", info_y + card_h + 6 <= sub_y),
    ("环在主卡上方", ring_y + ring_d + 12 <= info_y),
    ("环不撞标题栏", ring_y >= 64),
]
fails = [n for n, ok in checks if not ok]
print("FAILS:", fails if fails else "无")
