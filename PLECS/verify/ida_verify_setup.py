# -*- coding: utf-8 -*-
"""
IDA 分析 PlecsSetup 安装器 (setup.exe, 32位)
目标: 确定清单偏移基址与解压算法, 以便解包官方 PLECS.exe
导入表用纯 Python 解析 (IDA 9.0 移除了 idautils.Imports)
"""
import json
import struct
import sys

import ida_hexrays
import ida_funcs
import idaapi
import idautils
import idc

idaapi.auto_wait()

OUT = r"C:\Users\Cisco He\Desktop\PLECS\verify\ida_setup_result.json"
res = {"input": idc.get_input_file_path(), "imports": [], "strings_sample": [], "funcs": {}}

# 1. 导入表 (纯 Python 解析 PE)
try:
    with open(idc.get_input_file_path(), "rb") as f:
        blob = f.read()
    e = struct.unpack_from("<I", blob, 0x3C)[0]
    opt = e + 4 + 20
    imp_rva = struct.unpack_from("<I", blob, opt + 104)[0]
    imp_size = struct.unpack_from("<I", blob, opt + 108)[0]
    # 节区映射
    nsec = struct.unpack_from("<H", blob, e + 6)[0]
    opt_size = struct.unpack_from("<H", blob, e + 16)[0]
    for i in range(nsec):
        off = opt + opt_size + i * 40
        va, vs, ra, rs = struct.unpack_from("<IIII", blob, off + 8)
        if va <= imp_rva < va + max(vs, rs):
            imp_off = ra + (imp_rva - va)
            break
    pos = imp_off
    while True:
        name_rva = struct.unpack_from("<I", blob, pos + 12)[0]
        if name_rva == 0:
            break
        # 找 name_rva 的文件偏移
        noff = None
        for i in range(nsec):
            off = opt + opt_size + i * 40
            va, vs, ra, rs = struct.unpack_from("<IIII", blob, off + 8)
            if va <= name_rva < va + max(vs, rs):
                noff = ra + (name_rva - va)
                break
        if noff:
            nm = blob[noff:noff + 64].split(b"\0")[0].decode(errors="replace")
            res["imports"].append(nm)
        pos += 20
        if pos > imp_off + imp_size:
            break
except Exception as ex:
    res["imports_error"] = str(ex)[:200]

# 2. 关键字符串引用 (file_ 清单 + 解压相关)
import re as _re
res["strings_sample"] = []
for s in idautils.Strings():
    txt = str(s)
    if any(k in txt for k in ("file_", "BZ", "zlib", "inflate", "decompress", "GetTempPath", "WinMain")):
        res["strings_sample"].append({"ea": hex(s.ea), "s": txt[:80]})
        if len(res["strings_sample"]) >= 30:
            break

# 3. 反编译入口/解压相关函数 (WinMain + 大函数)
entry = idc.get_inf_attr(idc.INF_START_EA)
res["entry"] = hex(entry)
if ida_hexrays.init_hexrays_plugin():
    # 反编译入口函数
    for f in idautils.Functions():
        sz = ida_funcs.get_func(f).end_ea - f
        if sz > 0x300:  # 大函数候选 (解压逻辑)
            nm = idc.get_func_name(f)
            try:
                cf = ida_hexrays.decompile(f)
                txt = str(cf) if cf else ""
                res["funcs"][nm] = {"ea": hex(f), "size": hex(sz), "decomp": txt[:3000]}
            except Exception:
                res["funcs"][nm] = {"ea": hex(f), "size": hex(sz), "decomp": "FAILED"}
            if len(res["funcs"]) >= 5:
                break

with open(OUT, "w", encoding="utf-8") as f:
    json.dump(res, f, indent=1, ensure_ascii=False)
print("[SETUP] OK -> %s" % OUT)
idc.qexit(0)
