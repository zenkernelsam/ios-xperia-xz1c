# -*- coding: utf-8 -*-
"""直接复算 LayoutGrid.Validate 的 12 条规则（不经 GUI）。"""

# LayoutGrid v7 常量
CanvasWidth = 836
CanvasHeight = 1240
RingLeft, RingTop, RingDiameter = 246, 190, 288
PanelLeft, Panel1Top, Panel2Top = 165, 560, 672
PanelWidth, PanelHeight = 450, 84
OptInfoTop, OptInfoHeight = 780, 50
StrategyRowY = 850
ModeRowY = StrategyRowY + 70          # 920
SliderLabelY = ModeRowY + 70          # 990
SliderY = SliderLabelY + 32           # 1022
ActionTop = SliderY + 64              # 1086
SegmentHeight = 58
SliderLabelHeight = 26
SliderHeight = 42
ActionHeight = 96
StatusHeight = 34
FooterHeight = 40
StatusTop = CanvasHeight - FooterHeight - StatusHeight   # 1166
SegW = 184
SliderColW = 300
RightSliderX = CanvasWidth - PanelLeft - SliderColW   # 321
SegX2 = PanelLeft + 2 * (SegW + 16)                   # 165+400=565

print(f"各 y: strategy={StrategyRowY} mode={ModeRowY} slider_label={SliderLabelY} slider={SliderY} action={ActionTop} status={StatusTop}")

checks = [
    ("环在面板上方(留20)", RingTop + RingDiameter + 20 <= Panel1Top, f"{RingTop + RingDiameter} vs {Panel1Top}"),
    ("面板1在面板2上方(留20)", Panel1Top + PanelHeight + 20 <= Panel2Top, f"{Panel1Top + PanelHeight} vs {Panel2Top}"),
    ("面板2在说明行上方(留16)", Panel2Top + PanelHeight + 16 <= OptInfoTop, f"{Panel2Top + PanelHeight} vs {OptInfoTop}"),
    ("说明行在策略上方(留12)", OptInfoTop + OptInfoHeight + 12 <= StrategyRowY, f"{OptInfoTop + OptInfoHeight} vs {StrategyRowY}"),
    ("策略行在模式上方(留12)", StrategyRowY + SegmentHeight + 12 <= ModeRowY, f"{StrategyRowY + SegmentHeight} vs {ModeRowY}"),
    ("模式行在滑条上方(留12)", ModeRowY + SegmentHeight + 12 <= SliderLabelY, f"{ModeRowY + SegmentHeight} vs {SliderLabelY}"),
    ("滑条在按钮上方(留16)", SliderY + SliderHeight + 16 <= ActionTop, f"{SliderY + SliderHeight} vs {ActionTop}"),
    ("按钮在状态栏上方(留12)", ActionTop + ActionHeight + 12 <= StatusTop, f"{ActionTop + ActionHeight} vs {StatusTop}"),
    ("状态栏上方留footer", StatusTop + StatusHeight + FooterHeight == CanvasHeight, f"{StatusTop + StatusHeight + FooterHeight} vs {CanvasHeight}"),
    ("滑条右列不越界", RightSliderX + SliderColW <= CanvasWidth - 40, f"{RightSliderX + SliderColW} vs {CanvasWidth - 40}"),
    ("分段按钮不越界", SegX2 + SegW <= CanvasWidth - 40, f"{SegX2 + SegW} vs {CanvasWidth - 40}"),
    ("按钮不越界", 165 + 369 + 79 + 2 <= CanvasWidth - 20, f"{165 + 369 + 79 + 2} vs {CanvasWidth - 20}"),
]
fails = 0
for name, okv, detail in checks:
    print(("PASS" if okv else "FAIL"), name, detail)
    if not okv:
        fails += 1
print()
print("FAILS:", fails)
