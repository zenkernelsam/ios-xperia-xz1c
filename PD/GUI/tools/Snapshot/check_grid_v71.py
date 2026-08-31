# -*- coding: utf-8 -*-
# 重算 v7.1
CanvasWidth, CanvasHeight = 836, 1240
StrategyRowY = 850
ModeRowY = StrategyRowY + 66
SliderLabelY = ModeRowY + 66
SliderY = SliderLabelY + 30
ActionTop = SliderY + 56
ActionHeight = 96
SliderHeight = 42
SegmentHeight = 58
StatusHeight = 34
FooterHeight = 40
StatusTop = CanvasHeight - FooterHeight - StatusHeight
SegmentHeight = 58
print("strategy", StrategyRowY, "mode", ModeRowY, "slider_label", SliderLabelY, "slider", SliderY)
print("action", ActionTop, "action_bottom", ActionTop + ActionHeight, "status", StatusTop)
print("btn->status gap:", StatusTop - (ActionTop + ActionHeight))
checks = [
    ("strat->mode", StrategyRowY + SegmentHeight + 12 <= ModeRowY),
    ("mode->slider", ModeRowY + SegmentHeight + 12 <= SliderLabelY),
    ("slider->action", SliderY + SliderHeight + 16 <= ActionTop),
    ("action->status", ActionTop + ActionHeight + 12 <= StatusTop),
    ("footer", StatusTop + StatusHeight + FooterHeight == CanvasHeight),
]
for n, okv in checks:
    print(("PASS" if okv else "FAIL"), n)
