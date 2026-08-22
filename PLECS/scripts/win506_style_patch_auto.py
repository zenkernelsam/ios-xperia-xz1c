#!/usr/bin/env python3
"""
win506_style_patch_auto.py — PLECS(win64) 原生样式恢复 · 版本自适应补丁器 v2
=====================================================================
不依赖 IDA。定位原理（Qt 架构级锚点，跨版本稳定）：
  1. 解析 PE 导入表 -> 取 QStyleFactory::create 的 IAT 槽位 VA；
  2. 扫描 .text 中所有 `FF 15`(call [rip+d32]) 目标==该槽位的调用点；
  3. 调用点 ±窗口内找 `48 8D 15`(lea rdx,[rip+d32]) 并解析当前指向的串；
  4. 在零填充区（BASE RELOC 不覆盖）植入目标样式 key；
  5. 重写全部关联 lea 的 disp32。
  支持任意已部署皮肤之间的直接切换（v2 新增）。

用法：
  python win506_style_patch_auto.py <PLECS.exe>                    # 干跑（默认 vista）
  python win506_style_patch_auto.py <PLECS.exe> --apply            # 写出补丁版
  python win506_style_patch_auto.py <PLECS.exe> --key win11 --apply
  python win506_style_patch_auto.py <PLECS.exe> --list-styles      # 皮肤图鉴

皮肤别名（大小写不敏感，Qt key 本身亦不敏感）：
  vista / windowsvista        -> windowsvista   经典原生风（推荐）
  win11 / windows11           -> windows11      Fluent 圆角风
  classic / classicwin /
  win98 / windows             -> Windows        Win98/XP 复古浮雕风
  fusion                      -> Fusion         官方默认灰色风（还原用）
"""
import argparse
import hashlib
import struct
from pathlib import Path

# ---------------------------------------------------------------- 皮肤目录
STYLES = {
    "vista":        "windowsvista",
    "windowsvista": "windowsvista",
    "win11":        "windows11",
    "windows11":    "windows11",
    "classic":      "Windows",
    "classicwin":   "Windows",
    "win98":        "Windows",
    "windows":      "Windows",
    "fusion":       "Fusion",
}

STYLE_INFO = [
    ("windowsvista", "经典原生风（4.9 同款，推荐）", "✅ 实机验证通过"),
    ("windows11",    "Fluent 圆角现代风",            "⏳ 待 Win11 实测"),
    ("Windows",      "Win98/XP 复古浮雕风",          "✅ 实机验证通过"),
    ("Fusion",       "官方默认灰色跨平台风",          "出厂默认（还原用）"),
]


def resolve_key(name: str):
    return STYLES.get(name.strip().lower())


def parse_pe(data):
    pe = struct.unpack_from("<I", data, 0x3C)[0]
    assert data[pe:pe + 4] == b"PE\0\0", "not PE"
    machine = struct.unpack_from("<H", data, pe + 4)[0]
    assert machine == 0x8664, "x64 only"
    nsec = struct.unpack_from("<H", data, pe + 6)[0]
    opt_size = struct.unpack_from("<H", data, pe + 20)[0]
    opt = pe + 24
    magic = struct.unpack_from("<H", data, opt)[0]
    assert magic == 0x20B, "PE32+ only"
    base = struct.unpack_from("<Q", data, opt + 24)[0]
    dd = opt + 112
    imp_rva, _ = struct.unpack_from("<II", data, dd + 8)
    rel_rva, rel_sz = struct.unpack_from("<II", data, dd + 40)
    secs = []
    so = opt + opt_size
    for _ in range(nsec):
        vsize, vaddr, rawsz, rawptr = struct.unpack_from("<IIII", data, so + 8)
        secs.append((vaddr, vsize, rawptr, rawsz))
        so += 40

    def r2o(rva):
        for va, vs, rp, rs in secs:
            if va <= rva < va + max(vs, rs):
                return rp + (rva - va)
        return None

    return base, secs, imp_rva, rel_rva, rel_sz, r2o


def find_iat(data, imp_rva, r2o, needle):
    """返回符号名含 needle 的 (dll, sym, iat_slot_rva) 列表。
    注意：槽位 = FirstThunk + 8*thunk索引（不是描述符基址！）"""
    out = []
    off = r2o(imp_rva)
    while True:
        ilt, _ts, _fc, name_rva, iat = struct.unpack_from("<IIIII", data, off)
        if name_rva == 0:
            break
        noff = r2o(name_rva)
        dll = data[noff:data.find(b"\0", noff)].decode(errors="replace")
        toff = r2o(ilt or iat)
        k = 0
        while toff:
            val = struct.unpack_from("<Q", data, toff)[0]
            if val == 0:
                break
            if not val & (1 << 63):
                soff = r2o(val & 0x7FFFFFFF)
                sym = data[soff + 2:data.find(b"\0", soff + 2)].decode(errors="replace")
                if needle in sym:
                    out.append((dll, sym, iat + 8 * k))
            toff += 8
            k += 1
        off += 20
    return out


def reloc_covered_vas(data, rel_rva, rel_sz, base, r2o):
    """BASE RELOC 覆盖的全部 VA（类型 DIR64=10 / HIGHLOW=7）"""
    cov = set()
    off = r2o(rel_rva)
    end = off + rel_sz
    while off < end:
        page, blk = struct.unpack_from("<II", data, off)
        if blk == 0:
            break
        for k in range((blk - 8) // 2):
            e = struct.unpack_from("<H", data, off + 8 + 2 * k)[0]
            typ, ofs = e >> 12, e & 0xFFF
            if typ in (7, 10):
                cov.add(base + page + ofs)
        off += blk
    return cov


def main():
    ap = argparse.ArgumentParser(
        formatter_class=argparse.RawDescriptionHelpFormatter,
        epilog="皮肤别名: " + ", ".join(sorted(STYLES)) + "\n"
               "示例: python %(prog)s PLECS.exe --key win11 --apply")
    ap.add_argument("exe", nargs="?", help="PLECS.exe 路径")
    ap.add_argument("--apply", action="store_true", help="写入补丁（缺省=干跑）")
    ap.add_argument("--key", default="windowsvista",
                    help="皮肤名或别名（默认 windowsvista），见 --list-styles")
    ap.add_argument("--list-styles", action="store_true", help="列出可用皮肤并退出")
    args = ap.parse_args()

    if args.list_styles:
        print(f"{'key':<14} {'观感':<28} 状态")
        print("-" * 66)
        for k, desc, st in STYLE_INFO:
            print(f"{k:<14} {desc:<28} {st}")
        print("\n别名映射:")
        for alias in sorted(STYLES):
            print(f"  {alias:<14} -> {STYLES[alias]}")
        return

    key_name = resolve_key(args.key)
    if key_name is None:
        print(f"[!] 未知皮肤 '{args.key}'。已知目录：")
        for k, desc, _ in STYLE_INFO:
            print(f"    {k:<14} {desc}")
        print("    （如需第三方自定义样式插件 key，请改代码中 STYLES 表）")
        raise SystemExit(1)
    if args.key.strip() != key_name and args.key.lower() != key_name.lower():
        print(f"[*] 别名 '{args.key}' -> '{key_name}'")
    key = key_name.encode() + b"\x00"

    if not args.exe:
        ap.error("需要 PLECS.exe 路径（或用 --list-styles 查看皮肤）")

    p = Path(args.exe)
    data = bytearray(p.read_bytes())
    print(f"[*] {p}  size={len(data):,}  sha256={hashlib.sha256(data).hexdigest()}")
    print(f"[*] 目标皮肤: {key_name}")

    base, secs, imp_rva, rel_rva, rel_sz, r2o = parse_pe(data)

    # --- 1. IAT 槽位 ---
    hits = find_iat(data, imp_rva, r2o,
                    "@QStyleFactory@QtPlexim@@SAPEAVQStyle@2@AEBVQString@2@@Z")
    assert len(hits) == 1, f"expect exactly 1 create import, got {hits}"
    _dll, sym, iat_rva = hits[0]
    iat_va = base + iat_rva
    print(f"[1] IAT slot: {hex(iat_va)}")

    # --- 2. .text 中 call [rip+d32] -> IAT ---
    text = max(secs, key=lambda s: s[1])          # 最大节 = .text（98MB 单体 exe）
    tva, tvsz, trp, trsz = text
    raw = bytes(data[trp:trp + trsz])
    calls = []
    i = 0
    while True:
        i = raw.find(b"\xff\x15", i)
        if i == -1:
            break
        disp = struct.unpack_from("<i", raw, i + 2)[0]
        if base + tva + i + 6 + disp == iat_va:
            calls.append(base + tva + i)
        i += 2
    assert calls, "no call sites to QStyleFactory::create found"
    print(f"[2] create() call sites: {[hex(c) for c in calls]}")

    # --- 3. 调用点附近全部 lea rdx,[rip+d32]，解析当前指向 ---
    def cstr(va, maxlen=32):
        soff = r2o(va - base)
        if not soff:
            return None
        return bytes(data[soff:soff + maxlen]).split(b"\0")[0]

    leas = {}
    for c in calls:
        ci = c - base - tva
        lo, hi = max(0, ci - 0x120), min(len(raw), ci + 0x20)
        j = lo
        while True:
            j = raw.find(b"\x48\x8d\x15", j, hi)
            if j == -1:
                break
            d = struct.unpack_from("<i", raw, j + 3)[0]
            sv = base + tva + j + 7 + d
            s = cstr(sv)
            if s:  # 可读字符串即认为有效（无论当前是 Fusion 还是别的皮肤）
                leas[base + tva + j] = (sv, s)
            j += 3
    assert leas, "no string lea near create calls — 布局未知，拒绝操作"

    # 分类：已知皮肤 key 的 lea 才是样式选择点；未知串一律拒绝（防误伤）
    KNOWN = {v.lower() for v in set(STYLES.values())}
    style_leas = {}
    unknown = []
    for lva, (sv, s) in leas.items():
        sl = s.decode(errors="replace").lower()
        if sl in KNOWN:
            style_leas[lva] = (sv, s)
        else:
            unknown.append((hex(lva), s.decode(errors="replace")))
    if unknown:
        raise AssertionError(f"create() 附近存在非样式字符串 lea {unknown}，布局未知，拒绝操作")

    cur_keys = sorted({s.decode(errors="replace").lower() for _, s in style_leas.values()})
    print(f"[3] style leas x{len(style_leas)}: 当前指向 {cur_keys}")

    if cur_keys == [key_name.lower()]:
        print(f"[=] already '{key_name}', nothing to do.")
        return
    print(f"[*] 检测到现有皮肤 {'/'.join(cur_keys)} -> 切换为 '{key_name}'"
          f"（混合态属正常：旧补丁可能未覆盖全部调用点）")

    # --- 4. 零填充区（RELOC 不覆盖）---
    cov = reloc_covered_vas(data, rel_rva, rel_sz, base, r2o)
    need = len(key) + 16
    spot = None
    for va, vs, rp, rs in secs:
        if rs == 0:
            continue
        raw2 = bytes(data[rp:rp + rs])
        k = 0
        while True:
            k = raw2.find(b"\x00" * 16, k)
            if k == -1:
                break
            ln = 16
            while ln < min(len(raw2) - k, 128) and raw2[k + ln] == 0:
                ln += 1
            if ln >= need:
                sva = base + va + k
                if not any(v in cov for v in range(sva, sva + len(key))):
                    spot = sva
                    break
            k += 16
        if spot:
            break
    assert spot, "no reloc-free zero run found"
    print(f"[4] plant '{key_name}' @ {hex(spot)} (zero-run, reloc-free)")

    # --- 5. 补丁计划 ---
    patches = [(r2o(spot - base), b"\x00" * len(key), key, "plant string")]
    for lva, (old_sv, old_s) in sorted(leas.items()):
        loff = r2o(lva - base)
        old = bytes(data[loff:loff + 7])
        exp = b"\x48\x8d\x15" + struct.pack("<i", old_sv - (lva + 7))
        assert old == exp, f"lea encoding mismatch @ {hex(lva)}: {old.hex(' ')}"
        new = b"\x48\x8d\x15" + struct.pack("<i", spot - (lva + 7))
        patches.append((loff, old, new,
                        f"lea rdx @ {hex(lva)} ('{old_s.decode(errors='replace')}' -> '{key_name}')"))

    print("[5] patch plan:")
    for off, o, n, d in patches:
        print(f"    file {hex(off)}: {o.hex(' ')} -> {n.hex(' ')}   ({d})")

    if not args.apply:
        print("[dry-run] add --apply to write.")
        return

    for off, o, _n, _d in patches:
        assert bytes(data[off:off + len(o)]) == o, f"assert fail @ {hex(off)}"
    for off, _o, n, _d in patches:
        data[off:off + len(n)] = n
    safe = "".join(ch if ch.isalnum() else "_" for ch in key_name)
    out = p.parent / f"{p.stem}.{safe}.uipatched{p.suffix}"
    out.write_bytes(bytes(data))
    chk = out.read_bytes()
    for off, _o, n, _d in patches:
        assert bytes(chk[off:off + len(n)]) == n
    print(f"[OK] wrote {out}  sha256={hashlib.sha256(chk).hexdigest()}")


if __name__ == "__main__":
    main()
