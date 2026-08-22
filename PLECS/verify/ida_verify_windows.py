# -*- coding: utf-8 -*-
"""
IDA 9.0 复核脚本 - Windows 样本 (W1: PLECS.exe / W2: Qt6CorePlexim.dll)
用法: idat.exe -A -S"ida_verify_windows.py" <target>
输出: verify/ida_windows_result.json 或 verify/ida_windows_dll_result.json

复核断言:
  W-A1: 0x614760 / 0x119AA0 是否为破解点 (函数边界/调用图/反编译/RTTI)
  W-A2: "Checkout succeeded" 的 xref (我的 LEA 扫描为何为空)
  W-A3: 报告勘误 (横幅 0x3CCDEC5; obtain a SIGN= 起点 0x3CCB235; certificate)
  W-A5: 双份字符串区 (SIGN= keyword x2 / Missing Dongle x2)
"""
import json
import struct
import sys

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
IS_DLL = "qt6coreplexim" in INFILE
OUTFILE = (OUTDIR + "\\ida_windows_dll_result.json") if IS_DLL else (OUTDIR + "\\ida_windows_result.json")

res = {"input": idc.get_input_file_path(), "image_base": hex(IMG), "checks": {}}


def seg_blobs():
    """返回 [(seg_start_ea, bytes)]"""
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
    """全镜像搜索 ASCII 子串, 返回 ea 列表"""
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


def xrefs_to(ea, limit=25):
    out = []
    for r in idautils.XrefsTo(ea, 0):
        fn = ida_funcs.get_func(r.frm)
        item = {
            "from": hex(r.frm),
            "type": r.type,
            "func": idc.get_func_name(r.frm) if fn else None,
            "func_ea": hex(fn.start_ea) if fn else None,
        }
        out.append(item)
        if len(out) >= limit:
            break
    return out


def decompile(ea, maxlen=3000):
    try:
        if not ida_hexrays.init_hexrays_plugin():
            return "NO_HEXRAYS"
        cf = ida_hexrays.decompile(ea)
        if cf is None:
            return "DECOMPILE_FAILED"
        return str(cf)[:maxlen]
    except Exception as ex:  # noqa: BLE001
        return "ERR:" + str(ex)[:200]


def rtti_check(vtable_ea):
    """检查 vtable 前是否 RTTICompleteObjectLocator"""
    try:
        col_ptr = ida_bytes.get_qword(vtable_ea - 8)
        sig = ida_bytes.get_dword(col_ptr)
        offset = ida_bytes.get_dword(col_ptr + 4)
        cd = ida_bytes.get_dword(col_ptr + 8)
        td_ptr = ida_bytes.get_qword(col_ptr + 16)
        if sig == 0 and offset == 0 and cd == 0 and td_ptr:
            name = ida_name.get_name(td_ptr) or ""
            return {"col": hex(col_ptr), "type_descriptor": name}
    except Exception:  # noqa: BLE001
        pass
    return None


def pdata_for(target_rva):
    """读 .pdata 找包含 target_rva 的记录"""
    for s in idautils.Segments():
        if idc.get_segm_name(s) == ".pdata":
            seg = ida_segment.getseg(s)
            data = ida_bytes.get_bytes(s, seg.end_ea - s)
            if not data:
                return None
            for i in range(0, len(data) - 11, 12):
                b, e, u = struct.unpack_from("<III", data, i)
                if b <= target_rva < e:
                    return {"begin": hex(b), "end": hex(e), "size": e - b, "unwind": hex(u)}
            return []
    return None


def check_string(label, pat, expect_count=None):
    hits = find_ea_all(pat)
    out = {"count": len(hits), "addrs": [hex(h) for h in hits[:8]]}
    if expect_count is not None:
        out["expect"] = expect_count
        out["match"] = (len(hits) == expect_count)
    # 读取完整字符串内容 (验证 certificate vs file)
    if hits:
        ea = hits[0]
        s = ida_bytes.get_strlit_contents(ea, -1, idc.STRTYPE_C)
        out["content"] = s.decode("ascii", errors="replace") if s else None
    res["checks"][label] = out


def main():
    if IS_DLL:
        # ===== W2: Qt6CorePlexim.dll 快速复核 =====
        r = res["checks"]
        for pat, label in [
            (b"license", "license_kw"), (b"SIGN=", "sign_kw"),
            (b"FlexNet", "flexnet_kw"), (b"Checkout", "checkout_kw"),
        ]:
            hits = find_ea_all(pat)
            r[label] = {"count": len(hits), "addrs": [hex(h) for h in hits[:6]]}
        # 函数统计
        funcs = list(idautils.Functions())
        stub3 = 0
        stub_ref = 0
        small = 0
        for f in funcs:
            size = ida_funcs.get_func(f).end_ea - f
            if size <= 5:
                small += 1
            b = ida_bytes.get_bytes(f, 3)
            if b == b"\x33\xc0\xc3":
                stub3 += 1
                if list(idautils.XrefsTo(f, 0)):
                    stub_ref += 1
        r["func_stats"] = {
            "total": len(funcs), "small_le5": small,
            "xor_eax_ret": stub3, "xor_eax_ret_with_xref": stub_ref,
        }
        r["exports"] = ida_entry.get_entry_qty()
    else:
        # ===== W1: PLECS.exe 全量复核 =====
        # W-A5 / W-A3: 字符串锚点
        check_string("W_A5_sign_kw", b"SIGN= keyword required but missing from the license certificate", 2)
        check_string("W_A5_missing_dongle", b"Missing Dongle Driver", 2)
        check_string("W_A3_banner", b"FlexNet Licensing v11.18.3.0")
        check_string("W_A2_checkout_succeeded", b"Checkout succeeded", 1)
        check_string("W_A3_obtain_sign", b"You need to obtain a SIGN= version of this license")

        # W-A2: Checkout succeeded xref (地址 0x1403CC6D00)
        checkout_ea = IMG + 0x3CC6D00
        res["checks"]["W_A2_checkout_xref"] = {
            "ea": hex(checkout_ea), "xrefs": xrefs_to(checkout_ea),
        }
        # 补充: 从字符串命中地址反查 (可能命中地址 != 0x3CC6D00)
        hits = find_ea_all(b"Checkout succeeded")
        if hits:
            res["checks"]["W_A2_checkout_xref"]["string_ea"] = hex(hits[0])
            res["checks"]["W_A2_checkout_xref"]["xrefs_at_string"] = xrefs_to(hits[0])

        # W-A1: 0x614760 / 0x119AA0
        for rva in (0x614760, 0x119AA0):
            ea = IMG + rva
            fn = ida_funcs.get_func(ea)
            entry = {
                "rva": hex(rva), "ea": hex(ea),
                "is_func": fn is not None,
                "func_range": [hex(fn.start_ea), hex(fn.end_ea)] if fn else None,
                "bytes": ida_bytes.get_bytes(ea, 16).hex(" ") if ida_bytes.get_bytes(ea, 16) else None,
                "xrefs": xrefs_to(ea, 30),
                "pdata": pdata_for(rva),
            }
            # 反编译前 3 个调用者
            callers = []
            for r in idautils.XrefsTo(ea, 0):
                if r.frm not in callers:
                    callers.append(r.frm)
                if len(callers) >= 3:
                    break
            entry["caller_decomp"] = []
            for c in callers[:3]:
                fn2 = ida_funcs.get_func(c)
                entry["caller_decomp"].append({
                    "caller": hex(c),
                    "func_ea": hex(fn2.start_ea) if fn2 else None,
                    "decomp": decompile(c if fn2 else c, 2500),
                })
            res["checks"]["W_A1_stub_%X" % rva] = entry

        # 指针表 0x3CEC390 (5 连击) + RTTI
        table_ea = IMG + 0x3CEC390
        tbl = {"table_ea": hex(table_ea), "slots": [], "rtti": None}
        for i in range(-4, 12):
            ea = table_ea + i * 8
            val = ida_bytes.get_qword(ea)
            f = ida_funcs.get_func(val)
            tbl["slots"].append({
                "slot": hex(ea), "val": hex(val),
                "func_size": (f.end_ea - f.start_ea) if f else None,
                "rva": hex(val - IMG) if val >= IMG and val < IMG + 0x6000000 else None,
            })
        tbl["rtti"] = rtti_check(table_ea)
        res["checks"]["W_A1_ptr_table_3CEC390"] = tbl

    with open(OUTFILE, "w", encoding="utf-8") as f:
        json.dump(res, f, indent=1, ensure_ascii=False)
    print("[IDA-VERIFY] OK -> %s" % OUTFILE)
    idc.qexit(0)


main()
