# -*- coding: utf-8 -*-
"""
Mach-O CodeDirectory 自验 (新版布局 v0xB17BC): 逐页 hash 比对
验证官方 macOS 主二进制签名完整性
输出: verify/codesig_result.json
"""
import hashlib
import json
import struct
import sys

sys.stdout.reconfigure(encoding="utf-8", errors="replace")

PATH = r"C:\Users\Cisco He\Desktop\PLECS\macOS_extract\PLECS 4.9.10\PLECS 4.9.app\Contents\MacOS\PLECS"
OUT = r"C:\Users\Cisco He\Desktop\PLECS\verify\codesig_result.json"


def main():
    data = open(PATH, "rb").read()
    out = {"file": PATH, "size": len(data)}

    # 1. LC_CODE_SIGNATURE
    ncmds = struct.unpack_from("<I", data, 16)[0]
    off = 32
    sig_off = None
    for _ in range(ncmds):
        cmd, cmdsize = struct.unpack_from("<II", data, off)
        if cmd == 0x1D:
            sig_off, sig_size = struct.unpack_from("<II", data, off + 8)
            break
        off += cmdsize
    if sig_off is None:
        out["error"] = "no LC_CODE_SIGNATURE"
        _save(out)
        return
    out["signature_blob"] = {"offset": hex(sig_off), "size": hex(sig_size)}

    # 2. SuperBlob (BE)
    magic, length, count = struct.unpack_from(">III", data, sig_off)
    out["superblob"] = {"magic": hex(magic), "length": length, "count": count}
    if magic != 0xFADE0CC0:
        out["error"] = "bad superblob magic"
        _save(out)
        return
    cd = None
    for i in range(count):
        typ, doff = struct.unpack_from(">II", data, sig_off + 12 + i * 8)
        if typ == 0:
            m2 = struct.unpack_from(">I", data, sig_off + doff)[0]
            if m2 == 0xFADE0C02:
                cd = sig_off + doff
                break
    if cd is None:
        out["error"] = "no CodeDirectory"
        _save(out)
        return

    # 3. CodeDirectory 字段 (新版布局 v0xB17BC, BE)
    ver, flags = struct.unpack_from(">II", data, cd + 4)
    hash_off = struct.unpack_from(">I", data, cd + 16)[0]
    ident_off = struct.unpack_from(">I", data, cd + 20)[0]
    n_special, n_code = struct.unpack_from(">II", data, cd + 24)
    code_limit = struct.unpack_from(">I", data, cd + 32)[0]
    hash_size = data[cd + 36]
    hash_type = data[cd + 37]
    page_log2 = data[cd + 39]
    team_off = struct.unpack_from(">I", data, cd + 52)[0]
    ident = data[cd + ident_off:cd + ident_off + 64].split(b"\0")[0]
    # team id 直接搜索 (新版布局 teamOffset 字段位置未定)
    team = b""
    tp = data.find(b"65S8P623ZX", cd, cd + 0x100)
    if tp >= 0:
        team = data[tp:tp + 32].split(b"\0")[0]
    out["codedirectory"] = {
        "version": hex(ver), "flags": hex(flags),
        "hash_offset": hex(cd + hash_off), "ident": ident.decode(errors="replace"),
        "team_id": team.decode(errors="replace"),
        "n_special": n_special, "n_code": n_code,
        "code_limit": hex(code_limit), "hash_size": hash_size,
        "hash_type": hash_type, "page_size_log2": page_log2,
    }

    # 4. 逐页验证
    if hash_type == 2:
        algo = hashlib.sha256
    elif hash_type == 1:
        algo = hashlib.sha1
    else:
        out["error"] = "unsupported hash_type %d" % hash_type
        _save(out)
        return
    page_size = 1 << page_log2
    bad = 0
    checked = 0
    for i in range(n_code):
        # hashOffset 指向普通页 hash 起点 (special 槽位在 ident 之后, 不含在内)
        h_off = cd + hash_off + i * hash_size
        stored = data[h_off:h_off + hash_size]
        ps = i * page_size
        pe = min(ps + page_size, code_limit)
        if ps >= code_limit:
            break
        computed = algo(data[ps:pe]).digest()[:hash_size]
        checked += 1
        if stored != computed:
            bad += 1
            if bad <= 3:
                out.setdefault("bad_pages", []).append(i)
    out["page_verify"] = {"page_size": page_size, "checked": checked,
                          "mismatch": bad, "valid": (bad == 0 and checked > 0)}
    _save(out)
    print("[CODESIG] pages=%d mismatch=%d valid=%s" % (checked, bad, bad == 0 and checked > 0))


def _save(out):
    with open(OUT, "w", encoding="utf-8") as f:
        json.dump(out, f, indent=1, ensure_ascii=False)
    print("[CODESIG] -> %s" % OUT)


if __name__ == "__main__":
    main()
