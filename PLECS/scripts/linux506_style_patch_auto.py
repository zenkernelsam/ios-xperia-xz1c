#!/usr/bin/env python3
"""
linux506_style_patch_auto.py — PLECS 5.0.6 (linux64) 样式切换补丁器 v1
=====================================================================
目标：把 PLECS.bin 全局样式工厂 plecs_style_factory (VA 0x1BB2BA0) 硬编码的
"Fusion" 改为目标 key（如 "Windows" = Win98 复古风，QtWidgets 内置实现）。

点位（3 处，全部经 IDA Pro MCP 静态实锤 + IDB 干跑验证）：
  [1] file 0x63DB481 : .rodata 零填充区写入目标 key（"Windows\0" 8B）
      VA 0x67DB481，原字节 ≥64x00，无 xref
  [2] file 0x17B2BC3 : lea rdx, aFusion -> 新串（proxy 分支）
      VA 0x1BB2BC3，48 8D 15 D6 EA A6 04 -> 48 8D 15 87 28 C2 04
  [3] file 0x17B2C10 : lea rdx, aFusion -> 新串（direct 分支）
      VA 0x1BB2C10，48 8D 15 89 EA A6 04 -> 48 8D 15 6A 28 C2 04

注意：
  - 目标文件是 ReTeam patched v2 包内的 PLECS.bin（授权 12 字节补丁与本补丁零重叠）
  - Linux 实测需在 Ubuntu 22.04+（Qt xcb 需要 libxcb-cursor0，见主 HANDOVER §4）
用法：
  python linux506_style_patch_auto.py <PLECS.bin>            # 干跑
  python linux506_style_patch_auto.py <PLECS.bin> --apply    # 写出 *.uipatched
"""
import argparse
import hashlib
import struct
from pathlib import Path

# IDA 终审点位（PLECS_5.0.6_linux64_patched_v2 构建指纹）
LEAS = [
    # (file_off, va, expected_orig_7bytes)
    (0x17B2BC3, 0x1BB2BC3, bytes.fromhex("488d15d6eaa604")),
    (0x17B2C10, 0x1BB2C10, bytes.fromhex("488d1589eaa604")),
]
OLD_STR_VA = 0x66216A0          # "Fusion"（LLVM 区复用串 aLoopFusion_0+5）
SPOT_VA = 0x67DB481             # .rodata 零填充区（≥64B 全零，无 xref）
SPOT_FILE_OFF = 0x63DB481

STYLES = {
    "vista": "windowsvista", "windowsvista": "windowsvista",   # ❌ Linux 无此插件，会回落默认
    "win11": "windows11", "windows11": "windows11",           # ❌ 同上
    "classic": "Windows", "classicwin": "Windows",
    "win98": "Windows", "windows": "Windows",                 # ✅ QtWidgets 内置
    "fusion": "Fusion",                                        # 出厂默认（还原用）
}


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("bin")
    ap.add_argument("--apply", action="store_true")
    ap.add_argument("--key", default="Windows")
    args = ap.parse_args()

    key_name = STYLES.get(args.key.strip().lower())
    if key_name is None:
        print(f"[!] 未知皮肤 '{args.key}'。可用: {sorted(set(STYLES.values()))}")
        raise SystemExit(1)
    if key_name in ("windowsvista", "windows11"):
        print("[!] 警告: windowsvista/windows11 是 Win32 专属插件样式，Linux 包未携带，")
        print("    create() 将返回 nullptr 并回落系统默认样式。建议用 Windows/classicwin。")
    key = key_name.encode() + b"\x00"

    p = Path(args.bin)
    data = bytearray(p.read_bytes())
    print(f"[*] {p}  size={len(data):,}  sha256={hashlib.sha256(data).hexdigest()}")
    print(f"[*] 目标皮肤: {key_name}")

    # --- 断言 1：写前指纹 ---
    for off, _va, orig in LEAS:
        actual = bytes(data[off:off + 7])
        assert actual == orig, (
            f"lea fingerprint mismatch @ {hex(off)}: got {actual.hex(' ')}, want {orig.hex(' ')}\n"
            f"    目标文件与本次分析样本不一致，拒绝操作")
    zero_zone = bytes(data[SPOT_FILE_OFF:SPOT_FILE_OFF + 64])
    assert all(b == 0 for b in zero_zone), \
        f"zero-fill zone @ {hex(SPOT_FILE_OFF)} is not zero — 文件不符"

    # 幂等检测
    cur = bytes(data[SPOT_FILE_OFF:SPOT_FILE_OFF + len(key)]).rstrip(b"\0")
    if cur.decode(errors="ignore") == key_name:
        print(f"[=] already '{key_name}', nothing to do.")
        return

    # --- 补丁计划 ---
    patches = [(SPOT_FILE_OFF, b"\x00" * len(key), key, f"plant '{key_name}'")]
    for off, va, orig in LEAS:
        new_disp = (SPOT_VA - (va + 7)) & 0xFFFFFFFF
        new = b"\x48\x8d\x15" + struct.pack("<i", new_disp)
        patches.append((off, orig, new, f"lea rdx @ {hex(va)}"))

    print("[*] patch plan:")
    for off, o, n, d in patches:
        print(f"    file {hex(off)}: {o.hex(' ')} -> {n.hex(' ')}   ({d})")

    if not args.apply:
        print("[dry-run] add --apply to write.")
        return

    for off, o, _n, _d in patches:
        assert bytes(data[off:off + len(o)]) == o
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
