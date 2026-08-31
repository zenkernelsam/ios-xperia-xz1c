# -*- coding: utf-8 -*-
"""v7.2 全 12 条复算（CanvasHeight=1260）。"""
W = 836
H = 1260
RingTop, RingD = 190, 288
P1, P2, PH = 560, 672, 84
OI, OIH = 780, 50
Strategy = 850
Segment = 58
Mode = Strategy + 66          # 916
SliderLabel = Mode + 66       # 982
Slider = SliderLabel + 30     # 1012
SliderH = 42
Action = Slider + 56          # 1068
ActionH = 96
StatusH = 34
Footer = 40
Status = H - Footer - StatusH  # 1186

checks = [
    ("环->面板1", RingTop + RingD + 20 <= P1, f"{RingTop + RingD} vs {P1}"),
    ("面板1->面板2", P1 + PH + 20 <= P2, f"{P1 + PH} vs {P2}"),
    ("面板2->说明", P2 + PH + 16 <= OI, f"{P2 + PH} vs {OI}"),
    ("说明->策略", OI + OIH + 12 <= Strategy, f"{OI + OIH} vs {Strategy}"),
    ("策略->模式", Strategy + Segment + 12 <= Mode, f"{Strategy + Segment} vs {Mode}"),
    ("模式->滑条标签", Mode + Segment + 12 <= SliderLabel, f"{Mode + Segment} vs {SliderLabel}"),
    ("滑条->按钮", Slider + SliderH + 16 <= Action, f"{Slider + SliderH} vs {Action}"),
    ("按钮->状态栏", Action + ActionH + 12 <= Status, f"{Action + ActionH} vs {Status}"),
    ("footer", Status + StatusH + Footer == H, f"{Status + StatusH + Footer} vs {H}"),
    ("滑条右列", 371 + 300 <= W - 40, f"{371 + 300} vs {W - 40}"),
    ("分段右列", 165 + 2 * 200 + 184 <= W - 40, ""),
    ("按钮右缘", 165 + 369 + 79 + 2 <= W - 20, ""),
]
fails = 0
for name, okv, detail in checks:
    print(("PASS" if okv else "FAIL"), name, detail)
    fails += 0 if okv else 1
print("FAILS:", fails)
