# menu_analysis2.py - 区域化分析: 找到圆环/按钮/文字区域, 逐区提取色卡
from PIL import Image
import collections

im = Image.open('Menu.PNG').convert('RGB')
W, H = im.size
px = im.load()

# ---------- 区域切分: 按典型 Wise 布局 ----------
# 主圆环在左半中央, 大按钮在圆环中央, 右侧是进度条/菜单列表, 底部有标签栏
regions = {
    '整个窗口顶部栏(标题栏区)':      (0, 0, W, 60),
    '左侧圆环区域':                  (int(W*0.05), int(H*0.15), int(W*0.45), int(H*0.75)),
    '圆环中心(按钮/百分比)':          (int(W*0.15), int(H*0.35), int(W*0.35), int(H*0.55)),
    '右侧内容区':                    (int(W*0.5), int(H*0.12), W, int(H*0.85)),
    '右侧菜单列表区':                (int(W*0.52), int(H*0.2), int(W*0.95), int(H*0.6)),
    '底部标签栏':                    (0, int(H*0.85), W, H),
}

def region_colors(name, box, topn=10):
    x0, y0, x1, y1 = box
    q = collections.Counter()
    for y in range(max(0,y0), min(H,y1), 2):
        for x in range(max(0,x0), min(W,x1), 2):
            r, g, b = px[x, y]
            q[(r//8*8, g//8*8, b//8*8)] += 1
    total = sum(q.values())
    print(f"\n=== {name}  box=({x0},{y0})-({x1},{y1})  采样={total} ===")
    for (r, g, b), c in q.most_common(topn):
        print(f"  #{r:02X}{g:02X}{b:02X}  {c*100.0/total:5.2f}%")
    return q

for name, box in regions.items():
    region_colors(name, box)
