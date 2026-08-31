# -*- coding: utf-8 -*-
"""从解析好的 DFM JSON 提取 Wise 主窗完整布局规格（含 Font 嵌套、锚定）。"""
import json

with open(r"D:\Desktop\Patch\PD\GUI\tools\Snapshot\wise_dfm_main.json", encoding="utf-8") as f:
    dfm = json.load(f)

# 重跑解析器拿到完整 Font 信息（JSON 只存了平铺标量）
import importlib.util
spec = importlib.util.spec_from_file_location("pd", r"D:\Desktop\Patch\PD\GUI\tools\Snapshot\parse_dfm.py")
# 直接重用解析逻辑太绕——直接在这里重新解析一遍，带嵌套 Font
import struct

with open(r"D:\Desktop\Patch\PD\GUI\Wise Memory Optimizer\WiseMemoryOptimzer.exe", "rb") as f:
    RAW = f.read()

START = 0xaea678


class P:
    def __init__(self, d, o):
        self.d = d
        self.o = o

    def u8(self):
        v = self.d[self.o]
        self.o += 1
        return v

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

    def peek(self):
        return self.d[self.o]


def value(p):
    vt = p.u8()
    if vt == 2:
        b = p.d[p.o]
        p.o += 1
        return b - 256 if b > 127 else b  # int8 有符号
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
    raise ValueError(f"vt={vt}")


def obj(p):
    cls = p.s8()
    name = p.s8()
    props = {}
    while p.peek() != 0:
        nm = p.s8()
        props[nm] = value(p)
    p.o += 1
    children = []
    while p.peek() != 0:
        children.append(obj(p))
    p.o += 1
    return {"class": cls, "name": name, "props": props, "children": children}


p = P(RAW, START + 4)
root = obj(p)

print("=== Wise 主窗 DFM 完整规格 ===\n")
print(f"窗体: ClientWidth={root['props'].get('ClientWidth')} ClientHeight={root['props'].get('ClientHeight')}"
      f" PixelsPerInch={root['props'].get('PixelsPerInch')} TextHeight={root['props'].get('TextHeight')}")
rf = root["props"].get("Font", {})
print(f"窗体 Font: Name={rf.get('Name')} Height={rf.get('Height')} Size={rf.get('Size')}")
print()


def walk(node, depth=0):
    pr = node["props"]
    ind = "  " * depth
    f = pr.get("Font")
    fs = f"Font(H={f.get('Height')},N={f.get('Name')})" if isinstance(f, dict) else ""
    anchor = pr.get("Anchors", "")
    print(f"{ind}{node['class']} '{node['name']}' L={pr.get('Left','-')} T={pr.get('Top','-')} "
          f"W={pr.get('Width','-')} H={pr.get('Height','-')} {fs} {anchor}")
    for c in node["children"]:
        walk(c, depth + 1)


walk(root)

# WisePanel 内的子控件（lblused/lblav 是 WisePanel 子）
print("\n=== 关键布局推导 ===")
cw = root["props"].get("ClientWidth", 0)
ch = root["props"].get("ClientHeight", 0)
print(f"主窗客户区: {cw}x{ch}")
btn = root["children"][0]["props"]
print(f"BtnOpt(立即优化): L={btn['Left']} T={btn['Top']} W={btn['Width']} H={btn['Height']}"
      f" → 水平居中={(btn['Left'] + btn['Width'] / 2) == cw / 2}, 底边距={ch - (btn['Top'] + btn['Height'])}")
ring = root["children"][1]["props"]
print(f"FoxProgressEx1(环): L={ring['Left']} T={ring['Top']} W={ring['Width']} H={ring['Height']}"
      f" → 占窗宽 {ring['Width'] / cw * 100:.0f}%")
for c in root["children"]:
    if c["name"] in ("WisePanel1", "WisePanel2"):
        pp = c["props"]
        lbl = c["children"][0] if c["children"] else {"props": {}}
        lp = lbl.get("props", {})
        print(f"{c['name']}: L={pp['Left']} T={pp['Top']} W={pp['Width']} H={pp['Height']}"
              f" | 子标签 L={lp.get('Left')} T={lp.get('Top')} W={lp.get('Width')} H={lp.get('Height')}"
              f" Font(H={lp.get('Font', {}).get('Height')})")
    if c["name"] == "optinfo":
        op = c["props"]
        print(f"optinfo(TFoxAdvLabel): L={op['Left']} T={op['Top']} W={op['Width']} H={op['Height']}")
    if c["name"] == "btn1":
        b1 = c["props"]
        print(f"btn1(下拉): L={b1['Left']} T={b1['Top']} W={b1['Width']} H={b1['Height']}")
