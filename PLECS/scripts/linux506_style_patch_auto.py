#!/usr/bin/env python3
"""
linux506_style_patch_auto.py v2 — 修复版：处理 fromUtf8 长度立即数
=====================================================================
v1 的 bug：只重定向了 lea 指针，但漏改 fromUtf8 的长度立即数
（mov esi, 6 硬编码为 "Fusion" 的长度）。植入 "Windows\0"(7字节) 后
fromUtf8 只读前 6 字节 = "Window" → create("window") 不命中 → 回落 Fusion。
这就是 Ubuntu 实测「没变化」的根因。

v2 补丁点位（5 处 / 27 字节，Windows key 变体）：
  [1] file 0x63DB481 : 植入 "Windows\0"（8B）
  [2] file 0x17B2BC6 : lea disp32 重定向（proxy 分支）
  [3] file 0x17B2C13 : lea disp32 重定向（direct 分支）
  [4] file 0x17B2BBE : mov esi, 6 -> 7（proxy fromUtf8 长度）
  [5] file 0x17B2C0B : mov esi, 6 -> 7（direct fromUtf8 长度）

通用规则：新 key 长度 != 6 时必须同步改两处长度立即数；
若新 key 长度恰好 = 6（如 "fusion"），则无需改长度位。
"""
import argparse
import hashlib
from pathlib import Path

LEAS = [
    (0x17B2BC3, 0x1BB2BC3, bytes.fromhex("488d15d6eaa604")),
    (0x17B2C10, 0x1BB2C10, bytes.fromhex("488d1589eaa604")),
]
OLD_STR_VA = 0x66216A0
SPOT_VA, SPOT_FILE_OFF = 0x67DB481, 0x63DB481
LEN_SITES = [
    (0x17B2BBE, 0x1BB2BBE),   # proxy fromUtf8 len
    (0x17B2C0B, 0x1BB2C0B),   # direct fromUtf8 len
]

STYLES = {
    "classic": "Windows", "classicwin": "Windows", "win98": "Windows",
    "windows": "Windows",
    "vista": "windowsvista", "windowsvista": "windowsvista",
    "win11": "windows11", "windows11": "windows11",
    "fusion": "Fusion",
}


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("bin")
    ap.add_argument("--apply", action="store_true")
    ap.add_argument("--key", default="Windows")
    args = ap.parse_args()

    key_name = STYLES.get(args.key.strip().lower())
    if key_name is None:
        print(f"[!] unknown style '{args.key}'. known: {sorted(set(STYLES.values()))}")
        raise SystemExit(1)
    if key_name in ("windowsvista", "windows11"):
        print("[!] warning: win32-only plugin styles; will fall back on Linux.")
    key = key_name.encode() + b"\x00"

    p = Path(args.bin)
    data = bytearray(p.read_bytes())
    print(f"[*] {p}  size={len(data):,}  sha256={hashlib.sha256(data).hexdigest()}")
    print(f"[*] target style: {key_name}  (len={len(key)-1})")

    # --- 断言 1: lea 指纹 ---
    for off, _va, orig in LEAS:
        actual = bytes(data[off:off + 7])
        assert actual == orig, f"lea mismatch @ {hex(off)}: {actual.hex(' ')}"
    # --- 断言 2: 零填充区 ---
    assert all(b == 0 for b in data[SPOT_FILE_OFF:SPOT_FILE_OFF + 64]), "spot not zero"
    # --- 断言 3: 长度立即数当前值 ---
    old_len = None
    for off, _va in LEN_SITES:
        enc = bytes(data[off:off + 5])
        assert enc[0] == 0xBE, f"mov esi expected @ {hex(off)}: {enc.hex(' ')}"
        ln = int.from_bytes(enc[1:5], "little")
        if old_len is None:
            old_len = ln
        assert ln == old_len, f"length imm mismatch between sites"
    print(f"[*] current fromUtf8 length imm = {old_len}")

    # 幂等：已指向目标 key 且长度一致
    cur = bytes(data[SPOT_FILE_OFF:SPOT_FILE_OFF + len(key)]).rstrip(b"\0")
    new_len_needed = len(key) - 1
    if cur.decode(errors="ignore") == key_name and old_len == new_len_needed:
        print("[=] already patched, nothing to do.")
        return

    # --- 补丁计划 ---
    patches = [(SPOT_FILE_OFF, b"\x00" * len(key), key, f"plant '{key_name}'")]
    for off, va, orig in LEAS:
        new_disp = (SPOT_VA - (va + 7)) & 0xFFFFFFFF
        new = b"\x48\x8d\x15" + new_disp.to_bytes(4, "little")
        patches.append((off, orig, new, f"lea rdx @ {hex(va)}"))
    if old_len != new_len_needed:
        for off, _va in LEN_SITES:
            patches.append((off, bytes(data[off:off+5]),
                            b"\xBE" + new_len_needed.to_bytes(4, "little"),
                            f"mov esi, {old_len} -> {new_len_needed} (fromUtf8 len)"))

    print("[*] patch plan:")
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
    out = p.parent / f"{p.name}.{safe}.uipatched"
    out.write_bytes(bytes(data))
    chk = out.read_bytes()
    for off, _o, n, _d in patches:
        assert bytes(chk[off:off + len(n)]) == n
    print(f"[OK] wrote {out}  sha256={hashlib.sha256(chk).hexdigest()}")


if __name__ == "__main__":
    main()
