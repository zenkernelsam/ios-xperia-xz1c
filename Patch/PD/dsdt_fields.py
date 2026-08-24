# -*- coding: utf-8 -*-
"""dsdt_fields.py - 解析 DSDT 中所有 Field 块, 输出字段名->位偏移映射
重点找 EC0 区域的 GFID/ADPT 等字段的真实 EC 地址"""
import re
import sys

data = open(r"D:\Desktop\Patch\Patch\PD\dsdt.aml", "rb").read()

# ---- AML 基元 ----
def pkglen(buf, i):
    """解析 PkgLength, 返回 (length, new_i)。"""
    b = buf[i]
    if b & 0x80 == 0:
        return b & 0x3F, i + 1
    n = (b >> 6) & 0b11
    val = b & 0x0F
    for k in range(n):
        val |= buf[i + 1 + k] << (8 + 4 * k)
    return val, i + 1 + n


def nameseg(buf, i):
    s = buf[i:i+4].decode("ascii", errors="replace")
    return s.rstrip("_"), i + 4


def namepath(buf, i):
    """简化 NamePath 解析, 返回 (path_str, new_i)。"""
    b = buf[i]
    if b == 0x5C:                      # RootPrefix '\'
        p, i2 = namepath(buf, i + 1)
        return "\\" + p, i2
    if b == 0x2E:                      # DualNamePath
        n1, i2 = nameseg(buf, i + 1)
        n2, i3 = nameseg(buf, i2)
        return f"{n1}.{n2}", i3
    if b == 0x2F:                      # MultiNamePath
        cnt = buf[i + 1]
        segs, j = [], i + 2
        for _ in range(cnt):
            s, j = nameseg(buf, j)
            segs.append(s)
        return ".".join(segs), j
    # 单 NameSeg
    s, i2 = nameseg(buf, i)
    return s, i2


# ---- 扫描所有 FieldOp (5B 81) 与 IndexFieldOp (5B 86) ----
results = []
i = 0
guard = 0
while guard < 20000:
    guard += 1
    idx = data.find(b"\x5B\x81", i)
    idx86 = data.find(b"\x5B\x86", i)
    cand = min(x for x in (idx, idx86, len(data)))
    if cand >= len(data):
        break
    op = "FIELD" if cand == idx else "IDXFIELD"
    j = cand + 2
    try:
        plen, j2 = pkglen(data, j)
    except Exception:
        i = cand + 1
        continue
    body_start = j2
    # PkgLength 包含自身编码字节
    body_end = min(body_start + max(plen - (j2 - j), 0) + (j2 - j), len(data))
    if body_end <= cand:
        i = cand + 1
        continue

    try:
        regname, k = namepath(data, body_start)
        flags = data[k]
        k += 1
    except Exception:
        i = cand + 1
        continue

    fields = {}
    cur_bit = 0
    inner_guard = 0
    while k < body_end and inner_guard < 5000:
        inner_guard += 1
        b = data[k]
        if b == 0x00:                  # ReservedField: 位长度
            try:
                bits, k2 = pkglen(data, k + 1)
                cur_bit += bits
                k = k2
            except Exception:
                k += 1
        elif 0x41 <= b <= 0x5A or b == 0x5F:   # NamedField
            nm, k2 = nameseg(data, k)
            off = int.from_bytes(data[k2:k2+4], "little")
            fields[nm] = cur_bit
            cur_bit = off + 8          # 记录的是该字段起始位
            k = k2 + 4
        else:
            k += 1
    results.append((op, regname, fields))
    i = body_end

# ---- 输出 ----
INTEREST = {"GFID", "ADPT", "BPST", "XIF1", "XIF4", "CPTM", "VGAT", "SDAN",
            "CMD0", "CMD2", "CMD4", "CMD6", "INPS", "OUTS",
            "MGI0", "MGO0", "CCI0", "CTL0"}

print(f"共找到 {len(results)} 个 Field/IndexField 块\n")
for op, reg, flds in results:
    interesting = {k: v for k, v in flds.items()
                   if k.rstrip("0123456789") in {w.rstrip('0123456789') for w in INTEREST}
                   or k in INTEREST}
    tag = ""
    if any(k.startswith(("MGI","MGO","CCI","CTL")) for k in flds):
        tag = " <== UCSI 邮箱"
    if any(k in INTEREST for k in flds):
        tag += " <== EC 关键字段"

    print(f"[{op}] region={reg:<28} ({len(flds):3d} fields){tag}")
    if interesting:
        for nm, off in sorted(interesting.items(), key=lambda x: x[1]):
            print(f"      {nm:<6} bit_off={off:<5} byte≈{off//8:#05x}")
