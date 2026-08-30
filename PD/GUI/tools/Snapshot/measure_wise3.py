"""Round-3：最终裁决 Wise 主窗边界。

关键分歧：Menu.PNG 左侧窗 vs 右侧窗。用列向 BG 占比找窗口真实分割。
用户贴的第二张截图显示 Wise 窗口约 693x840（聊天缩略），含标题栏 60px。
"""
from PIL import Image

img = Image.open(r"D:\Desktop\Patch\PD\wise_assets\Menu.PNG").convert("RGB")
W, H = img.size


def close(p, q, tol=14):
    return max(abs(a - b) for a, b in zip(p, q)) <= tol


BG = (0x20, 0x28, 0x38)

# 每列统计 BG 占比（y 100..900），找出 Wise 窗与右侧窗的分界
col_frac = []
for x in range(0, W, 4):
    hits = sum(1 for y in range(100, 900, 10) if close(img.getpixel((x, y)), BG))
    col_frac.append((x, hits / len(range(100, 900, 10))))

# 找连续高占比段（>0.5）
segs = []
cur = None
for x, f in col_frac:
    if f > 0.5:
        if cur is None:
            cur = [x, x]
        else:
            cur[1] = x
    else:
        if cur:
            segs.append(tuple(cur))
            cur = None
if cur:
    segs.append(tuple(cur))
print("BG 高占比列段（窗口候选）:", [f"{a}..{b} 宽{b - a}" for a, b in segs if b - a > 100])

# 右窗（第二窗）探测：在 x>750 区域找自己的标题栏（#303848）
TITLE = (0x30, 0x38, 0x48)
for x_probe in (800, 1000, 1200):
    tt = None
    for y in range(0, 200):
        if close(img.getpixel((x_probe, y)), TITLE, 12):
            tt = y
            break
    print(f"x={x_probe}: TITLE 首现 y={tt}")
