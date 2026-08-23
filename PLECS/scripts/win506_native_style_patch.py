#!/usr/bin/env python3
"""
win506_native_style_patch.py — PLECS 5.0.6 (win64) 原生样式恢复补丁
=====================================================================
目的：把全局样式工厂 sub_140BEF180 硬编码的 "Fusion" 改为 "windowsvista"，
     使 5.0 恢复 4.9 的 Windows 原生观感（Qt 自带 qmodernwindowsstyle 插件
     同时注册 windows11/windowsvista 两个 key，无需跨版本拷贝插件）。

点位（3 处 / 27 字节，全部经 IDA Pro MCP 静态实锤 + IDB 干跑验证）：
  [1] file 0x42D98D9 : .rdata 零填充区写入 "windowsvista\0"（13 字节）
      VA 0x1442DB4D9，原字节 71x00，无任何交叉引用
  [2] file 0x0BEE5AF : lea rdx, aFusion -> lea rdx, new_str（proxy 分支）
      VA 0x140BEF1AF，48 8D 15 C2 3A 86 03 -> 48 8D 15 23 C3 6E 03
  [3] file 0x0BEE60E : lea rdx, aFusion -> lea rdx, new_str（direct 分支）
      VA 0x140BEF20E，48 8D 15 63 3A 86 03 -> 48 8D 15 C4 C2 6E 03

安全性：
  - 仅改样式选择字符串与两条 lea 的 disp32；不触碰授权路径/UI 绘制逻辑；
  - 若 QStyleFactory::create("windowsvista") 因故失败，Qt 回落默认样式，
    最坏情况 = 观感不变，不会崩溃（create 返回 nullptr 时 Qt 走 fallback）。
用法：
  python win506_native_style_patch.py <PLECS.exe 路径>
"""
import hashlib
import shutil
import struct
import sys
from pathlib import Path

PATCHES = [
    # (file_off, expected_original_bytes, new_bytes, description)
    (0x42D98D9, b"\x00" * 13, b"windowsvista\x00", ".rdata zero-fill -> 'windowsvista'"),
    (0x0BEE5AF, bytes.fromhex("488d15c23a8603"), bytes.fromhex("488d1523c36e03"),
     "lea rdx, aFusion -> new_str (proxy branch)"),
    (0x0BEE60E, bytes.fromhex("488d15633a8603"), bytes.fromhex("488d15c4c26e03"),
     "lea rdx, aFusion -> new_str (direct branch)"),
]

# 已知构建指纹：官方原版 = patched 版 + 12 字节授权补丁（与本 UI 补丁零重叠）
KNOWN_SHA256 = {
    "official-unpatched": None,   # 如有官方原版哈希可填入做强校验
}


def sha256(p: Path) -> str:
    h = hashlib.sha256()
    with open(p, "rb") as f:
        for chunk in iter(lambda: f.read(1 << 20), b""):
            h.update(chunk)
    return h.hexdigest()


def main():
    if len(sys.argv) != 2:
        print(__doc__)
        sys.exit(1)
    target = Path(sys.argv[1])
    if not target.exists():
        print(f"[!] not found: {target}")
        sys.exit(1)

    print(f"[*] target : {target}")
    print(f"[*] size   : {target.stat().st_size:,}")
    digest = sha256(target)
    print(f"[*] sha256 : {digest}")

    data = bytearray(target.read_bytes())

    # ---- 断言 1：写前指纹校验 ----
    for off, orig, _new, desc in PATCHES:
        actual = bytes(data[off:off + len(orig)])
        if actual != orig:
            print(f"[!] ASSERT FAIL @ {hex(off)} ({desc})")
            print(f"    expected: {orig.hex(' ')}")
            print(f"    actual  : {actual.hex(' ')}")
            print("    目标文件与本次分析所用样本不一致，拒绝打补丁。")
            sys.exit(2)

    # ---- 幂等检测：已是补丁态则直接退出 ----
    if bytes(data[0x42D98D9:0x42D98D9+13]) == b"windowsvista\x00":
        print("[=] already patched (idempotent), nothing to do.")
        sys.exit(0)

    # ---- 写入 ----
    for off, _orig, new, desc in PATCHES:
        data[off:off + len(new)] = new
        print(f"[+] patched @ {hex(off)}: {desc}")

    out = target.with_suffix(target.suffix + ".uipatched")
    out.write_bytes(data)

    # ---- 断言 2：写后复核 ----
    check = out.read_bytes()
    for off, _orig, new, desc in PATCHES:
        if bytes(check[off:off + len(new)]) != new:
            print(f"[!] POST-WRITE VERIFY FAIL @ {hex(off)}")
            sys.exit(3)

    print(f"[+] wrote   : {out}")
    print(f"[+] sha256  : {sha256(out)}")
    print("[✓] all assertions passed. 请手动核对后替换程序目录中的 PLECS.exe")
    print("    （替换前务必备份原件；回滚 = 拷回备份）。")


if __name__ == "__main__":
    main()
