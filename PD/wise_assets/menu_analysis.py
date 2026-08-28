# menu_analysis.py - 深度分析 Wise Memory Optimizer 主菜单 UI 截图的设计语言
# 提取: 全局色卡(主色/辅色/背景/文字) + 圆环渐变结构 + 布局网格
from PIL import Image
import collections

im = Image.open('Menu.PNG').convert('RGB')
W, H = im.size
print(f"截图尺寸: {W}x{H}")

px = im.load()

# ---------- 1. 全图主色统计 (量化到 16 级/通道) ----------
q = collections.Counter()
for y in range(0, H, 2):          # 采样步长2, 加速
    for x in range(0, W, 2):
        r, g, b = px[x, y]
        q[(r//16*16, g//16*16, b//16*16)] += 1

total = sum(q.values())
print("\n=== 全图色簇 TOP 20 ===")
for (r, g, b), c in q.most_common(20):
    print(f"  #{r:02X}{g:02X}{b:02X}  {c*100.0/total:5.2f}%")
