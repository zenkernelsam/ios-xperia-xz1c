# -*- coding: utf-8 -*-
"""
阶段 3: 汇总 IDA 复核结果 vs 原脚本结论, 生成 verification_checklist.md
输入: verify/*.json (IDA 复核结果 + codesig)
输出: verify/verification_checklist.md
"""
import json
import os
import sys

sys.stdout.reconfigure(encoding="utf-8", errors="replace")

VDIR = r"C:\Users\Cisco He\Desktop\PLECS\verify"
OUT = os.path.join(VDIR, "verification_checklist.md")

FILES = {
    "win": "ida_windows_result.json",
    "win_dll": "ida_windows_dll_result.json",
    "mac": "ida_macos_result.json",
    "mac_aux": "ida_macos_aux_hasp_darwin.json",
    "codesig": "codesig_result.json",
}


def load():
    d = {}
    for k, fn in FILES.items():
        p = os.path.join(VDIR, fn)
        if os.path.exists(p):
            with open(p, "r", encoding="utf-8") as f:
                d[k] = json.load(f)
        else:
            d[k] = None
    return d


def main():
    d = load()
    L = []
    L.append("# PLECS 取证结论 IDA 复核清单\n")
    L.append("生成时间: IDA Professional 9.0 批处理复核\n")
    L.append("状态图例: ✅ 一致 / ⚠️ 需注意 / ❌ 被纠正 / ⏳ 待定\n")

    # ============ W 组 ============
    L.append("\n## Windows 样本复核\n")
    win = d["win"]
    if win:
        chk = win.get("checks", {})

        # W-A5 双份字符串区
        s = chk.get("W_A5_sign_kw", {})
        md = chk.get("W_A5_missing_dongle", {})
        L.append("### W-A5: 双份字符串区\n")
        L.append("- `SIGN= keyword required...`: IDA 检出 **%s** 处 %s" % (s.get("count"), "✅" if s.get("count") == 2 else "⚠️"))
        L.append("  - 地址: %s" % ", ".join(s.get("addrs", [])))
        L.append("  - 内容: `%s`" % (s.get("content") or "?"))
        L.append("- `Missing Dongle Driver`: IDA 检出 **%s** 处 %s" % (md.get("count"), "✅" if md.get("count") == 2 else "⚠️"))
        L.append("  - 地址: %s" % ", ".join(md.get("addrs", [])))
        L.append("  - 结论: 双份字符串区结论 %s" % ("✅ 一致" if s.get("count") == 2 and md.get("count") == 2 else "⚠️ 需复核"))

        # W-A3 勘误
        bn = chk.get("W_A3_banner", {})
        ob = chk.get("W_A3_obtain_sign", {})
        L.append("\n### W-A3: 报告附录勘误复核\n")
        L.append("- FlexNet 横幅: IDA 检出 %s 处 %s -> %s" % (bn.get("count"), bn.get("addrs"), bn.get("content", "")))
        L.append("  - 原报告 `0x3AB3ED8` 应为指针表: %s" % ("✅ 一致(横幅在 0x3CCDEC5)" if bn.get("addrs") and "3CCDEC5" in bn.get("addrs", [])[0].upper() else "⚠️"))
        L.append("- `obtain a SIGN=`: IDA 检出 %s 处 %s" % (ob.get("count"), ob.get("addrs")))
        L.append("  - 原报告 `0x3CCB24A` 为 SIGN= 内部偏移, 字符串起点待确认: %s" % ("⚠️ 对比" if ob.get("addrs") else "?"))
        L.append("- `SIGN= keyword` 内容为 `license certificate.` 而非 `file`: %s" % ("✅ 一致" if s.get("content") and "certificate" in s.get("content", "") else "❌"))

        # W-A2 Checkout succeeded xref
        co = chk.get("W_A2_checkout_xref", {})
        L.append("\n### W-A2: `Checkout succeeded` xref 谜团\n")
        L.append("- 字符串地址: %s" % co.get("ea"))
        L.append("- 起始地址 xref 数: **%d** %s" % (len(co.get("xrefs", [])), "✅ 有 xref (我的 LEA 扫描有盲区)" if co.get("xrefs") else "⚠️ 无 xref"))
        for x in co.get("xrefs", [])[:8]:
            L.append("  - from 0x%s (func %s @ %s)" % (x.get("from"), x.get("func"), x.get("func_ea")))
        if co.get("xrefs_at_string"):
            L.append("- 字符串命中地址 xref 数: %d" % len(co.get("xrefs_at_string", [])))

        # W-A1 stub 定案
        for rva in ("614760", "119AA0"):
            st = chk.get("W_A1_stub_%s" % rva, {})
            L.append("\n### W-A1: 0x%s 定案\n" % rva)
            L.append("- IDA 函数识别: %s, 范围 %s" % (st.get("is_func"), st.get("func_range")))
            L.append("- 字节: `%s`" % (st.get("bytes") or "?"))
            L.append("- pdata 记录: %s" % (st.get("pdata") or "无"))
            L.append("- xref 数: %d" % len(st.get("xrefs", [])))
            for x in st.get("xrefs", [])[:10]:
                L.append("  - from 0x%s (func %s @ %s, type=%s)" % (x.get("from"), x.get("func"), x.get("func_ea"), x.get("type")))
            for cd in st.get("caller_decomp", []):
                dc = cd.get("decomp") or ""
                L.append("- 调用者 0x%s 反编译摘要(前 300 字符):" % cd.get("caller"))
                L.append("```")
                L.append(dc[:300].replace("\n", " ⏎ "))
                L.append("```")

        # 指针表
        pt = chk.get("W_A1_ptr_table_3CEC390", {})
        L.append("\n### W-A1: 指针表 0x3CEC390 (5 连击)\n")
        L.append("- RTTI: %s" % (pt.get("rtti") or "未识别到 RTTI"))
        if pt.get("slots"):
            vals = [(sl.get("slot"), sl.get("val"), sl.get("func_size")) for sl in pt.get("slots", [])]
            L.append("- 槽位(前12): %s" % ", ".join("%s->%s(sz=%s)" % v for v in vals))
    else:
        L.append("\n## Windows 复核结果缺失 (待跑)\n")

    # ============ M 组 ============
    L.append("\n## macOS 样本复核\n")
    mac = d["mac"]
    if mac:
        chk = mac.get("checks", {})
        s = chk.get("M_A1_sign_kw", {})
        md = chk.get("M_A1_missing_dongle", {})
        L.append("### M-A1: 字符串区单份\n")
        L.append("- `SIGN= keyword required...`: IDA 检出 **%s** 处 -> %s" % (s.get("count"), "✅ 单份(排除漏检)" if s.get("count") == 1 else "⚠️ 非单份"))
        L.append("  - 地址: %s" % ", ".join(s.get("addrs", [])))
        L.append("  - 内容: `%s`" % (s.get("content") or "?"))
        L.append("- `Missing Dongle Driver`: %s 处" % md.get("count"))

        for t in ("M_A2_msgtable_A", "M_A2_msgtable_B"):
            mt = chk.get(t, {})
            L.append("\n### %s\n" % t)
            L.append("- 表地址: %s" % mt.get("table_ea"))
            L.append("- xref 数: %d" % len(mt.get("xrefs", [])))
            for x in mt.get("xrefs", [])[:8]:
                L.append("  - from 0x%s (func %s)" % (x.get("from"), x.get("func")))
        co = chk.get("M_A2_checkout_ref_decomp", "")
        L.append("\n### M-A2: checkout 日志路径反编译\n")
        L.append("```")
        L.append((co or "N/A")[:500].replace("\n", " ⏎ "))
        L.append("```")
        for ref in ("M_A2_ref_100E8E6B4", "M_A2_ref_10105B718"):
            rf = chk.get(ref, {})
            if rf:
                L.append("\n### %s (消息表引用点语义)\n" % ref)
                L.append("- 所在函数: %s" % rf.get("in_func"))
                L.append("```")
                L.append((rf.get("decomp_head") or "")[:400].replace("\n", " ⏎ "))
                L.append("```")
        sym = chk.get("M_A3_symbols", {})
        L.append("\n### M-A3: 符号表\n")
        L.append("- Names 总数: %s" % sym.get("total_names"))
        L.append("- 非 LLVM/Clang 符号样本: %s" % (", ".join(sym.get("non_llvm_clang_sample", [])[:10]) or "(前 60 个全部为 LLVM/Clang)"))
    else:
        L.append("\n## macOS 复核结果缺失 (待跑)\n")

    # codesig
    cs = d.get("codesig")
    if cs:
        pv = cs.get("page_verify", {})
        L.append("\n## macOS 官方签名自验 (M-A3)\n")
        L.append("- CodeDirectory version: %s" % cs.get("codedirectory", {}).get("version"))
        L.append("- ident: `%s`, team: `%s`" % (cs.get("codedirectory", {}).get("ident"), cs.get("codedirectory", {}).get("team_id")))
        L.append("- 逐页验证: %d 页, mismatch=%d -> %s" % (pv.get("checked"), pv.get("mismatch"), "✅ 官方文件完整" if pv.get("valid") else "❌"))

    with open(OUT, "w", encoding="utf-8") as f:
        f.write("\n".join(L) + "\n")
    print("[COMPARE] -> %s" % OUT)


if __name__ == "__main__":
    main()
