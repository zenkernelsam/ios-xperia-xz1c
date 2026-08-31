# -*- coding: utf-8 -*-
W = 836
H = 1260
Strategy = 850
Segment = 58
Mode = Strategy + 70
SliderLabel = Mode + 70
Slider = SliderLabel + 30
SliderH = 42
Action = Slider + 58
ActionH = 96
StatusH = 34
Footer = 40
Status = H - Footer - StatusH
print("action_bottom", Action + ActionH, "status", Status)
print("strat->mode", Strategy + Segment + 12 <= Mode)
print("mode->slider", Mode + Segment + 12 <= SliderLabel)
print("slider->action", Slider + SliderH + 16 <= Action)
print("action->status", Action + ActionH + 12 <= Status)
print("footer", Status + StatusH + Footer == H)
