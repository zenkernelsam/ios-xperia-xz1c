# -*- coding: utf-8 -*-
"""完整解析 Wise 主窗 TFrmMOMain 的二进制 DFM → 输出控件几何规格表。v2 修正版。

修正：
  1. 整数属性用 Delphi 压缩整数编码（<=250 直接字节；0xFB/0xFC/0xFD 前缀）；
  2. 对象首字节 flags：0xFF=继承，其它值直接是 cls 长度；
  3. 子对象判断改为 "0xFF 且后随合理长度字符串"。
"""
import struct
import json
import sys

sys.stdout.reconfigure(encoding="utf-8", errors="replace")

PATH = r"D:\Desktop\Patch\PD\GUI\Wise Memory Optimizer\WiseMemoryOptimzer.exe"
START = 0xaea678

with open(PATH, "rb") as f:
    RAW = f.read()


class P:
    def __init__(self, data, off):
        self.d = data
        self.o = off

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

    def s16(self):
        n = self.i16()
        v = self.d[self.o:self.o + n]
        self.o += n
        return v.decode("utf-8", "replace")


def compact_int(p):
    # 官方 DFM: vt=2 → 固定 1 字节有符号；vt=3 → 固定 2 字节；vt=4 → 固定 4 字节。
    # （无压缩前缀格式——此前猜的 0xFB/0xFC/0xFD 是 FilterString 的编码，不是整数。）
    return p.i16()


def parse_value(p):
    vt = p.u8()
    if vt == 2:
        return p.u8()  # vaInt8：1 字节有符号（0xFF=-1）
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
    if vt == 11:
        items = []
        while p.peek() != 0:
            items.append(p.s8())
        p.o += 1
        return "set(" + ",".join(items) + ")"
    if vt == 12:
        # 长度是压缩字节（<=255 直接字节；这版 DFM 未见更长字符串需 int16 的情况，
        # 如遇 >255 长度再扩展）
        n = p.u8()
        v = p.d[p.o:p.o + n]
        p.o += n
        return v.decode("utf-8", "replace")
    if vt == 13:
        return None
    if vt == 10:  # vaBinary: 4字节长度 + 数据（此版 DFM 无终止符）
        n = p.i32()
        p.o += n
        return f"<binary {n}B>"
    if vt == 14:
        # vaCollection（FoxUI/Delphi11 版实测）：结构 = [01] item属性表 [01] item属性表 ... [00]
        # item 前缀 [01]，item 内属性表以 00 结束，整个 collection 以 00 结束。
        items = []
        while p.peek() == 0x01:
            p.o += 1  # item 标记
            props = {}
            while p.peek() != 0:
                nm = p.s8()
                props[nm] = parse_value(p)
            p.o += 1  # item 属性表终止
            items.append(props)
        p.o += 1  # collection 终止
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
    if vt == 15:
        v = struct.unpack_from("<f", p.d, p.o)[0]
        p.o += 4
        return v
    if vt == 16:
        v = struct.unpack_from("<q", p.d, p.o)[0]
        p.o += 8
        return v
    raise ValueError(f"unknown vt={vt} @ {p.o - 1:#x}")


def looks_like_object_start(d, o):
    """判断 o 处是否是子对象开头：0xFF 或 合法长度+T 开头类名。"""
    b = d[o]
    if b == 0xFF:
        return True
    if 2 <= b <= 40 and o + 1 + b < len(d) and d[o + 1:o + 2].isalpha():
        return d[o + 1] in b"TFoMGPSLIEB"  # 常见 VCL/Fox 类首字母
    return False


def parse_object(p, trace=False):
    # 标准 DFM 对象头：cls_len + cls + obj_len + obj（无 flags 字节）
    cls = p.s8()
    name = p.s8()
    if trace:
        print(f"  OBJ @{p.o:#x} {cls} '{name}'")
    props = {}
    while p.peek() != 0:
        pname = p.s8()
        try:
            props[pname] = parse_value(p)
        except Exception as e:
            raise RuntimeError(f"@{p.o:#x} 属性 '{pname}' 解析失败: {e}") from e
        if trace:
            v = str(props[pname])[:30].encode("ascii", "backslashreplace").decode()
            print(f"    {pname} = {v}")
    p.o += 1  # 属性表终止 0x00

    # 子对象序列：非 0x00 → 子对象；0x00 → 空列表/列表终止（消费之）
    children = []
    while p.peek() != 0:
        children.append(parse_object(p, trace))
    p.o += 1  # 子对象列表终止 0x00
    return {"class": cls, "name": name, "props": props, "children": children}


p = P(RAW, START + 4)
import sys
trace = "--trace" in sys.argv
root = parse_object(p, trace)
if trace:
    raise SystemExit(0)  # trace 模式只看前几个对象

rows = []


def flatten(node, parent=""):
    cur = parent + "/" + node["name"]
    rows.append((cur, node))
    for c in node["children"]:
        flatten(c, cur)


flatten(root)

print(f"root: {root['class']} '{root['name']}' objects={len(rows)}")
print()
print(f"{'class':22s} {'name':22s} {'L':>5s} {'T':>5s} {'W':>5s} {'H':>5s}  FontH Caption")
for path_, n in rows:
    pr = n["props"]
    l, t, w, h = (pr.get(k, "-") for k in ("Left", "Top", "Width", "Height"))
    font = pr.get("Font")
    fonth = font.get("Height", "") if isinstance(font, dict) else ""
    cap = pr.get("Caption", "")
    if isinstance(cap, str) and len(cap) > 18:
        cap = cap[:18]
    print(f"{n['class']:22s} {n['name']:22s} {str(l):>5s} {str(t):>5s} {str(w):>5s} {str(h):>5s}  {str(fonth):>5s} {cap}")

out = {}
for path_, n in rows:
    d = {"class": n["class"]}
    for k, v in n["props"].items():
        if isinstance(v, (int, str, bool)):
            d[k] = v
    out[path_] = d

with open(r"D:\Desktop\Patch\PD\GUI\tools\Snapshot\wise_dfm_main.json", "w", encoding="utf-8") as f:
    json.dump(out, f, ensure_ascii=False, indent=1)
print("\nsaved: wise_dfm_main.json")
