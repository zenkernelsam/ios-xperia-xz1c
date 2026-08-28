# palette.py - 提取 Wise 资源 PNG 的主色卡(量化到常见语义组)
try:
    from PIL import Image
except ImportError:
    raise SystemExit("需要 Pillow: pip install pillow")

import glob, collections

def analyze(path):
    im = Image.open(path).convert('RGBA')
    px = list(im.getdata())
    # 过滤透明像素
    opaque = [(r, g, b) for (r, g, b, a) in px if a > 128]
    total = len(opaque)
    if not total:
        return
    # 量化: 每通道 32 级步进聚合主簇
    q = collections.Counter(((r // 24) * 24, (g // 24) * 24, (b // 24) * 24)
                            for (r, g, b) in opaque)
    print(f"\n== {path}  ({im.size[0]}x{im.size[1]}, opaque px={total}) ==")
    for (r, g, b), c in q.most_common(10):
        pct = c * 100.0 / total
        print(f"   #{r:02X}{g:02X}{b:02X}  {pct:5.1f}%")

for f in sorted(glob.glob('img_*.png')):
    analyze(f)
