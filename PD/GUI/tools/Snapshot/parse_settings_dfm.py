# -*- coding: utf-8 -*-
"""解析 Wise TfrmSettings（高级设置窗）DFM 的关键控件几何。"""
import struct

PATH = r"D:\Desktop\Patch\PD\GUI\Wise Memory Optimizer\WiseMemoryOptimzer.exe"
START = 0xB08078

with open(PATH, "rb") as f:
    RAW = f.read()


class P:
    def __init__(self, d, o):
        self.d = d
        self.o = o

    def u8(self):
        v = self.d[self.o]
        self.o += 1
        return v

    def peek(self):
        return self.d[self.o]

    def i16(self):
        v = struct.unpack_from("<h", self.d, self.o)[0]
        self.o += 2
        return v

    def i32(self):
        v = struct.unpack_from("<i", self.d, self.o)[0]
        self.o += 4
        return v

    def s8(self):
        n = self.u8()
        v = self.d[self.o:self.o + n]
        self.o += n
        return v.decode("utf-8", "replace")


def value(p):
    vt = p.u8()
    if vt == 2:
        b = p.d[p.o]
        p.o += 1
        return b - 256 if b > 127 else b
    if vt == 3:
        return p.i16()
    if vt == 4:
        return p.i32()
    if vt in (6, 7):
        return p.s8()
    if vt == 8:
        return False
    if vt == 9:
        return True
    if vt == 10:
        n = p.i32()
        p.o += n
        return f"<bin {n}>"
    if vt == 11:
        items = []
        while p.peek() != 0:
            items.append(p.s8())
        p.o += 1
        return ",".join(items)
    if vt == 12:
        n = p.u8()
        v = p.d[p.o:p.o + n]
        p.o += n
        return v.decode("utf-8", "replace")
    if vt == 13:
        return None
    if vt == 14:
        items = []
        while p.peek() == 0x01:
            p.o += 1
            props = {}
            while p.peek() != 0:
                nm = p.s8()
                props[nm] = value(p)
            p.o += 1
            items.append(props)
        p.o += 1
        return items
    if vt in (18, 20):
        n = p.u8()
        v = p.d[p.o:p.o + n * 2]
        p.o += n * 2
        return v.decode("utf-16-le", "replace")
    if vt == 19:
        v = struct.unpack_from("<q", p.d, p.o)[0]
        p.o += 8
        return v
    if vt == 21:
        v = struct.unpack_from("<d", p.d, p.o)[0]
        p.o += 8
        return v
    raise ValueError(f"vt={vt} @ {p.o - 1:#x}")


def obj(p, depth=0):
    cls = p.s8()
    name = p.s8()
    props = {}
    while p.peek() != 0:
        nm = p.s8()
        props[nm] = value(p)
    p.o += 1
    children = []
    while p.peek() != 0:
        children.append(obj(p, depth + 1))
    p.o += 1
    return {"class": cls, "name": name, "props": props, "children": children}


p = P(RAW, START + 4)
root = obj(p)
cw = root["props"].get("ClientWidth", "?")
ch = root["props"].get("ClientHeight", "?")
ppi = root["props"].get("PixelsPerInch", "?")
print(f"root: {root['class']}  ClientWidth={cw} ClientHeight={ch} PixelsPerInch={ppi}")
print()
print(f"{'class':22s} {'name':24s} {'L':>5s} {'T':>5s} {'W':>5s} {'H':>5s}  FontH")
for c in root["children"]:
    pr = c["props"]
    f = pr.get("Font")
    fh = f.get("Height") if isinstance(f, dict) else ""
    print(f"{c['class']:22s} {c['name']:24s} {str(pr.get('Left','-')):>5s} {str(pr.get('Top','-')):>5s} "
          f"{str(pr.get('Width','-')):>5s} {str(pr.get('Height','-')):>5s}  {str(fh):>5s}")
    for gc in c["children"][:6]:
        gp = gc["props"]
        gf = gp.get("Font")
        gfh = gf.get("Height") if isinstance(gf, dict) else ""
        print(f"  {gc['class']:20s} {gc['name']:24s} {str(gp.get('Left','-')):>5s} {str(gp.get('Top','-')):>5s} "
              f"{str(gp.get('Width','-')):>5s} {str(gp.get('Height','-')):>5s}  {str(gfh):>5s}")
