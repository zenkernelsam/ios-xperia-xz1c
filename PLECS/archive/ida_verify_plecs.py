"""
IDA Pro (IDAPython) 验证脚本 — PLECS.exe FlexNet 破解分析辅助
用法: 在 IDA 中 File -> Script file... 运行，或在 Python 控制台 exec(open(path).read())
目的: 1) 定位 FlexNet 签名验证相关的字符串与交叉引用
      2) 粗扫描 .text 中可疑的 patch 痕迹 (xor eax,eax;ret / 无条件短跳转 / NOP 串)
"""
import idaapi, idc, idautils, ida_bytes, ida_search

IMAGE_BASE = idaapi.get_imagebase()
print("Image base: 0x%X" % IMAGE_BASE)

# ---- 1. 关键字符串 xref ----
KEY_STRINGS = [
    "SIGN= keyword required but missing from the license file",
    "You need to obtain a SIGN= version of this license from your vendor",
    "Invalid syntax for SUPERSEDE_SIGN=",
    "Missing Dongle Driver",
    "FlexNet Licensing v11.18.3.0",
    "No socket connection to license server manager",
    "Checkout succeeded",
    "Invalid license file",
]

print("\n========== 关键字符串 & xref ==========")
for s in KEY_STRINGS:
    # 全段搜索字符串
    ea = ida_search.find_binary(0, idaapi.BADADDR, '"%s"' % s.replace('"', '\\"'), 16, ida_search.SEARCH_DOWN | ida_search.SEARCH_CASE)
    if ea == idaapi.BADADDR:
        # 备选: 用文本搜索
        ea = idc.find_text(0, idaapi.BADADDR, 0, 0, s, ida_search.SEARCH_DOWN)
    if ea == idaapi.BADADDR:
        print("[-] not found: %s" % s[:50])
        continue
    print("[+] 0x%X: %s" % (ea, s[:60]))
    for ref in idautils.XrefsTo(ea, 0):
        fn = idaapi.get_func(ref.frm)
        fname = idaapi.get_func_name(ref.frm) if fn else "?"
        print("      xref from 0x%X (func: %s)" % (ref.frm, fname))

# ---- 2. patch 痕迹粗扫 ----
print("\n========== 可疑 patch 痕迹扫描 (xor eax,eax;ret / 孤立 jmp) ==========")
seg = idaapi.get_segm_by_name(".text")
if seg:
    start, end = seg.start_ea, seg.end_ea
    n_patch = 0
    ea = start
    while ea < end - 8:
        # 模式1: 33 C0 C3 (xor eax,eax; ret) / 33 C0 C2 xx xx (xor eax,eax; ret imm16)
        if ida_bytes.get_byte(ea) == 0x33 and ida_bytes.get_byte(ea + 1) == 0xC0 and \
           (ida_bytes.get_byte(ea + 2) == 0xC3 or ida_bytes.get_byte(ea + 2) == 0xC2):
            fn = idaapi.get_func(ea)
            # 只报函数入口处的(整函数被替换成恒成功/恒失败)
            if fn and fn.start_ea == ea:
                print("[+] 函数入口被改为 xor eax,eax;ret: 0x%X (%s)" % (ea, idaapi.get_func_name(ea)))
                n_patch += 1
        # 模式2: B8 00 00 00 00 C3 (mov eax,0; ret)
        elif ida_bytes.get_byte(ea) == 0xB8 and ida_bytes.get_dword(ea + 1) == 0 and \
             ida_bytes.get_byte(ea + 5) == 0xC3:
            fn = idaapi.get_func(ea)
            if fn and fn.start_ea == ea:
                print("[+] 函数入口被改为 mov eax,0;ret: 0x%X (%s)" % (ea, idaapi.get_func_name(ea)))
                n_patch += 1
        # 模式3: 连续 NOP 填充 (>=6 个 0x90，且紧邻条件跳转)
        elif ida_bytes.get_byte(ea) == 0x90:
            j = ea
            while j < end and ida_bytes.get_byte(j) == 0x90:
                j += 1
            if j - ea >= 6:
                # 检查前面是否有条件跳转指令 (0F 8x / 7x)
                prev = ida_bytes.get_byte(ea - 1) if ea > start else 0
                prev2 = ida_bytes.get_byte(ea - 2) if ea > start + 1 else 0
                if (0x70 <= prev <= 0x7F) or (prev == 0x0F and 0x80 <= prev2 <= 0x8F):
                    print("[+] 条件跳转被 NOP 掉: 0x%X (NOP x%d, 前一条 0x%02X)" % (ea - 1, j - ea, prev))
                    n_patch += 1
                ea = j
                continue
        ea += 1
    print("扫描完成，共 %d 处可疑点（人工复核: 检查这些函数是否属于 FlexNet 字符串的引用链）" % n_patch)
else:
    print("[-] .text 段未找到")

print("\n提示: 优先在 IDA 中打开 Strings 窗口(Ctrl+F12)搜索 'SIGN='，"
      "对 'SIGN= keyword required' 按 X 看交叉引用，其调用者附近就是签名验证逻辑。")
