# -*- coding: utf-8 -*-
"""单步模拟 parse_value 走 BtnOpt 属性区，找错位点。"""
import struct

with open(r"D:\Desktop\Patch\PD\GUI\Wise Memory Optimizer\WiseMemoryOptimzer.exe", "rb") as f:
    raw = f.read()

o = 0xaea851  # [0a]TFoxButton 的 0x0a 在 0xaea851
print("cls_len byte =", raw[o], "(TFoxButton = 10 字符)")
cls_len = raw[o]
cls = raw[o + 1:o + 1 + cls_len].decode()
p2 = o + 1 + cls_len
name_len = raw[p2]
name = raw[p2 + 1:p2 + 1 + name_len].decode()
cur = p2 + 1 + name_len
print(f"cls={cls} name={name} props_start={hex(cur)}")

VT_FIXED = {2: 1, 3: 2, 4: 4}


def read_value(o, depth=0):
    vt = raw[o]
    o += 1
    if vt in VT_FIXED:
        n = VT_FIXED[vt]
        v = int.from_bytes(raw[o:o + n], "little", signed=True)
        return o + n, v
    if vt in (6, 7):
        n = raw[o]
        return o + 1 + n, raw[o + 1:o + 1 + n].decode()
    if vt == 8:
        return o, False
    if vt == 9:
        return o, True
    if vt == 11:  # set
        while raw[o] != 0:
            n = raw[o]
            o += 1 + n
        return o + 1, "{set}"
    if vt == 12:
        n = raw[o]
        return o + 1 + n, raw[o + 1:o + 1 + n].decode()
    if vt == 13:
        return o, None
    if vt == 14:  # collection
        items = 0
        while raw[o] != 0:
            o += 1  # 0x02? 这版的 item 标记未知——打印看看
            print("  " * depth, f"collection item marker={raw[o - 1]:#x}")
            while raw[o] != 0:
                n = raw[o]
                name = raw[o + 1:o + 1 + n].decode()
                o, v = read_value(o + 1 + n, depth + 1)
            o += 1
            items += 1
            if items > 50:
                raise RuntimeError("collection runaway")
        return o + 1, f"collection({items})"
    if vt in (18, 20):
        n = raw[o]
        return o + 1 + n * 2, "wstr"
    if vt == 19:
        return o + 8, "i64"
    if vt == 21:
        return o + 8, "double"
    if vt == 15:
        return o + 4, "single"
    if vt == 16:
        return o + 8, "currency"
    if vt == 17:
        return o + 8, "date"
    raise RuntimeError(f"unknown vt={vt} at {o - 1:#x}")


props = {}
while raw[cur] != 0:
    n = raw[cur]
    name = raw[cur + 1:cur + 1 + n].decode()
    try:
        cur, v = read_value(cur + 1 + n)
        props[name] = v
    except RuntimeError as e:
        print(f"FAIL at prop '{name}': {e}")
        print("context:", "".join(chr(b) if 32 <= b < 127 else f"[{b:02x}]" for b in raw[cur - 8:cur + 40]))
        break
    if len(props) < 40:
        v_show = str(v)[:28].encode("ascii", "backslashreplace").decode()
        print(f"  {name} = {v_show}")

print()
print("parsed props:", len(props))
