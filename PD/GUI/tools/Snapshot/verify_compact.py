"""紧凑版布局的像素级机器验证（v2 布局 + 矩形按钮 + 标题栏可见性）。

坐标基于 Form1 / Snapshot 96DPI 基准（700×760 画布）。
"""
from PIL import Image

img = Image.open(r"D:\Desktop\Patch\PD\GUI\tools\Snapshot\ui_snapshot_compact.png").convert("RGB")
W, H = img.size
print("canvas:", img.size)
assert (W, H) == (700, 760), "画布必须是 700x760"


def px(x, y):
    r, g, b = img.getpixel((x, y))
    return f"{r:02X}{g:02X}{b:02X}"


def expect(name, x, y, want, tol=24):
    got = img.getpixel((x, y))
    dist = max(abs(a - b) for a, b in zip(got, want))
    ok = "PASS" if dist <= tol else "FAIL"
    print(f"{ok}  {name} ({x},{y}) got={ '%02X%02X%02X' % got} want={'%02X%02X%02X' % want} dist={dist}")
    return dist <= tol


BG = (0x20, 0x28, 0x38)
TITLE = (0x30, 0x38, 0x48)
ORANGE = (0xF8, 0xA0, 0x05)
CARD = (0x27, 0x2C, 0x3C)

all_ok = True

# --- 1. 标题栏自身与按钮可见（z-order 修复验证）---
all_ok &= expect("标题栏底色", 350, 30, TITLE)
# 关闭按钮 (628,0,48,64) 中心 ≈ (652,32)：字形是白/灰"×"，但至少不能是 titleBar 底色被盖
close_px = img.getpixel((652, 32))
is_title = max(abs(a - b) for a, b in zip(close_px, TITLE)) <= 8
print(("FAIL" if is_title else "PASS"), f"关闭按钮区域有字形 (652,32)={'%02X%02X%02X' % close_px} (不等于底色=可见)")
all_ok &= not is_title
min_px = img.getpixel((590, 35))
is_title = max(abs(a - b) for a, b in zip(min_px, TITLE)) <= 8
print(("FAIL" if is_title else "PASS"), f"最小化按钮区域有字形 (590,35)={'%02X%02X%02X' % min_px}")
all_ok &= not is_title
# 标题文字区 (44..404, 8..40) 至少一个白像素
has_text = any(
    max(abs(a - b) for a, b in zip(img.getpixel((x, y)), (248, 248, 248))) <= 40
    for x in range(50, 260, 4) for y in range(12, 36, 2)
)
print(("PASS" if has_text else "FAIL"), "标题文字可见")
all_ok &= has_text

# --- 2. 矩形主按钮（四角采样，胶囊必 FAIL）---
all_ok &= expect("主按钮左上内侧=橙", 51, 681, ORANGE)
all_ok &= expect("主按钮右上内侧=橙", 649, 681, ORANGE)
all_ok &= expect("主按钮左下内侧=橙", 51, 717, ORANGE)
all_ok &= expect("主按钮右下内侧=橙", 649, 717, ORANGE)
all_ok &= expect("主按钮中心=橙", 350, 699, ORANGE)

# --- 3. 圆环居中（紧凑版 260,70 180x180 → 中心 350,160）---
all_ok &= expect("圆环轨道(中心正上)", 350, 76, (0xCF, 0xEF, 0xC1))

# --- 4. 信息卡（48,256 604x48）---
all_ok &= expect("信息卡一中心=卡片色", 350, 280, CARD)
all_ok &= expect("信息卡三中心=卡片色", 350, 388, CARD)

# --- 5. 底部状态栏完整可见（48,724 604x28；724+28=752 < 760）---
all_ok &= expect("状态栏底色", 350, 738, TITLE)
all_ok &= expect("状态栏下方=页面背景", 350, 756, BG)

# --- 6. 高级设置按钮在标题栏内（474,14 104x36 → 暗卡片矩形）---
adv = img.getpixel((520, 32))
is_bg = max(abs(a - b) for a, b in zip(adv, BG)) <= 10
print(("FAIL" if is_bg else "PASS"), f"高级设置按钮可见 (520,32)={'%02X%02X%02X' % adv}")
all_ok &= not is_bg

print()
print("== 全部通过 ==" if all_ok else "== 存在失败项 ==")
raise SystemExit(0 if all_ok else 1)
