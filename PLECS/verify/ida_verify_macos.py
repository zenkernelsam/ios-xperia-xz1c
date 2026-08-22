# -*- coding: utf-8 -*-
"""
IDA 9.0 复核脚本 - macOS 样本
用法: idat.exe -A -S"ida_verify_macos.py" <target>
M1 (PLECS 主二进制): 全量复核 -> verify/ida_macos_result.json
M2/M3/M4 (dylib/辅助进程): 快速模式 -> verify/ida_macos_aux_result.json

复核断言:
  M-A1: SIGN= keyword 单份 (排除双份漏检)
  M-A2: 错误消息表双份 + 5 引用点 + checkout 引用点
  M-A3: 符号表全 LLVM/Clang
"""
import json
import os

import ida_bytes
import ida_entry
import ida_funcs
import ida_hexrays
import ida_name
import ida_segment
import idaapi
import idautils
import idc

idaapi.auto_wait()

OUTDIR = r"C:\Users\Cisco He\Desktop\PLECS\verify"
IMG = idaapi.get_imagebase()
INFILE = idc.get_input_file_path().lower()
BASENAME = os.path.basename(INFILE)
IS_MAIN = "plecs" in BASENAME and "server" not in BASENAME and "crash" not in BASENAME
if IS_MAIN:
    OUTFILE = OUTDIR + "\\ida_macos_result.json"
else:
    stem = BASENAME.replace(".dylib", "").replace(".exe", "").replace(".", "_")[:24]
    OUTFILE = OUTDIR + "\\ida_macos_aux_%s.json" % stem

res = {"input": idc.get_input_file_path(), "image_base": hex(IMG), "checks": {}}


def seg_blobs():
    out = []
    for s in idautils.Segments():
        seg = ida_segment.getseg(s)
        size = seg.end_ea - s
        if size <= 0:
            continue
        data = ida_bytes.get_bytes(s, size)
        if data:
            out.append((s, data))
    return out


def find_ea_all(pat_ascii):
    hits = []
    for base, data in seg_blobs():
        i = 0
        while True:
            i = data.find(pat_ascii, i)
            if i < 0:
                break
            hits.append(base + i)
            i += 1
    return hits


def xrefs_to(ea, limit=30):
    out = []
    for r in idautils.XrefsTo(ea, 0):
        fn = ida_funcs.get_func(r.frm)
        out.append({
            "from": hex(r.frm),
            "type": r.type,
            "func": idc.get_func_name(r.frm) if fn else None,
            "func_ea": hex(fn.start_ea) if fn else None,
        })
        if len(out) >= limit:
            break
    return out


def decompile(ea, maxlen=2500):
    try:
        if not ida_hexrays.init_hexrays_plugin():
            return "NO_HEXRAYS"
        cf = ida_hexrays.decompile(ea)
        if cf is None:
            return "DECOMPILE_FAILED"
        return str(cf)[:maxlen]
    except Exception as ex:  # noqa: BLE001
        return "ERR:" + str(ex)[:200]


def check_string(label, pat):
    hits = find_ea_all(pat)
    out = {"count": len(hits), "addrs": [hex(h) for h in hits[:8]]}
    if hits:
        s = ida_bytes.get_strlit_contents(hits[0], -1, idc.STRTYPE_C)
        out["content"] = s.decode("ascii", errors="replace") if s else None
    res["checks"][label] = out


def main():
    if IS_MAIN:
        # ===== M1: 全量 =====
        # M-A1: SIGN= keyword 出现次数 (单份?)
        check_string("M_A1_sign_kw", b"SIGN= keyword required but missing from the license certificate")
        check_string("M_A1_missing_dongle", b"Missing Dongle Driver")
        check_string("M_A1_banner", b"FlexNet Licensing v11.18.3.0")
        check_string("M_A2_checkout_str", b"Checkout succeeded")

        # M-A2: 消息表 xref
        for tva, label in [(0x1050E3180, "M_A2_msgtable_A"), (0x1050EAD40, "M_A2_msgtable_B")]:
            res["checks"][label] = {
                "table_ea": hex(tva),
                "xrefs": xrefs_to(tva),
            }
        # 引用点反编译 (checkout 日志路径)
        res["checks"]["M_A2_checkout_ref_decomp"] = decompile(0x100FF95EC, 2500)
        # 消息表引用点语义 (取前两个引用点反编译)
        for ref in (0x100E8E6B4, 0x10105B718):
            fn = ida_funcs.get_func(ref)
            if fn:
                res["checks"]["M_A2_ref_%X" % ref] = {
                    "in_func": hex(fn.start_ea),
                    "decomp_head": decompile(fn.start_ea, 2000),
                }

        # M-A3: 符号表过滤 (LLVM/Clang 之外)
        non_llvm = []
        total = 0
        for ea, nm in idautils.Names():
            total += 1
            ln = nm.lower()
            if "llvm" in ln or "clang" in ln:
                continue
            non_llvm.append(nm)
            if len(non_llvm) >= 60:
                break
        res["checks"]["M_A3_symbols"] = {
            "total_names": total,
            "non_llvm_clang_sample": non_llvm,
        }
    else:
        # ===== M2/M3/M4: 快速 =====
        for pat, label in [
            (b"license", "license_kw"), (b"FlexNet", "flexnet_kw"),
            (b"SIGN=", "sign_kw"), (b"hasp_", "hasp_kw"),
            (b"Sentinel", "sentinel_kw"), (b"checkout", "checkout_kw"),
        ]:
            hits = find_ea_all(pat)
            res["checks"][label] = {"count": len(hits), "addrs": [hex(h) for h in hits[:6]]}
        res["checks"]["exports"] = ida_entry.get_entry_qty()
        res["checks"]["func_count"] = len(list(idautils.Functions()))

    with open(OUTFILE, "w", encoding="utf-8") as f:
        json.dump(res, f, indent=1, ensure_ascii=False)
    print("[IDA-VERIFY-MACOS] OK -> %s" % OUTFILE)
    idc.qexit(0)


main()
