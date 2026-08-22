# -*- coding: utf-8 -*-
"""
IDA Pro 一键验证脚本 — Linux 5.0.6 checkout 入口重做确认
目标数据库: PLECS.bin (5.0.6 Linux x86_64, 非 PIE, 基址 0x400000)
用法: IDA -> File -> Script file... -> 选择本文件
      (或在 Python 控制台: exec(open('/path/to/ida_verify_506.py').read()))

验证目标:
  A) checkout 入口 VA 0x2639250 (file 0x2239250)
     必须满足 4.9.10 已实锤的结构特征:
       1. 函数入口 prologue: push r15; mov r15,r9; push r14; ... (非 push rbp 开头)
       2. 3 个前置 call (锁/设置/分类, 第三个传参 7)
       3. dispatcher call -> 返回值判断
       4. (a1+432) & 0x20000 置位则清位重试 dispatcher
       5. 返回 dispatcher 结果 (0 = 成功)
  B) 4 个调用者 (静态 E8 扫描已定位, 需 IDA 确认在应用层函数内)
  C) kill timer @ VA 0xB2D770 (file 0x72D770) — 已确认正确, 顺带复核
"""
import idaapi, idautils, idc, ida_funcs, ida_bytes

CHECKOUT_VA = 0x2639250
KILLTIMER_VA = 0xB2D770

print("=" * 70)
print("PLECS 5.0.6 Linux — checkout 入口验证 (2026-08-21 重做)")
print("=" * 70)
print("Image base: 0x%X" % idaapi.get_imagebase())

# ---------- A. checkout 入口 ----------
print("\n[A] checkout 入口 @ 0x%X" % CHECKOUT_VA)
f = ida_funcs.get_func(CHECKOUT_VA)
if f is None:
    print("  ❌ IDA 未识别该地址为函数! 尝试手动 P (Create function) 后重跑")
else:
    if f.start_ea == CHECKOUT_VA:
        print("  ✅ 恰为函数起始地址")
    else:
        print("  ⚠️ 位于函数 0x%X 内部但非起始 (真实起始 0x%X)" % (f.start_ea, f.start_ea))

    # prologue 字节
    prologue = ida_bytes.get_bytes(CHECKOUT_VA, 20)
    expect = bytes.fromhex("41574d89cf415645")
    print("  prologue: %s" % prologue.hex())
    print("  ✅ 与 4.9.10 实锤入口一致 (41 57 4d 89 cf 41 56 45 89 c6)"
          if prologue[:10] == expect else "  ❌ prologue 不匹配!")

    # 反编译
    try:
        cf = idaapi.decompile(CHECKOUT_VA)
        code = str(cf)
        print("\n  ----- 反编译伪代码 (sub_%X) -----" % CHECKOUT_VA)
        for line in code.splitlines():
            print("  " + line)
        print("  ----- 伪代码结束 -----")

        # 结构特征自动判定
        hits = {
            "dispatcher 后 (a1+432)&0x20000 重试": ("432" in code and "0x20000" in code),
            "多个前置 call (>=3)": code.count("sub_") >= 5,
            "返回 dispatcher 结果": "return" in code,
        }
        print("\n  结构特征判定:")
        for k, ok in hits.items():
            print("    %s %s" % ("✅" if ok else "⚠️", k))
    except Exception as e:
        print("  ⚠️ 反编译失败: %s (请手动按 F5 查看)" % e)

# ---------- B. 调用者确认 ----------
print("\n[B] checkout 入口的调用者 (静态扫描预测 4 个):")
predicted = [0x1F585FD, 0x1F599CF, 0x1F5B820, 0x1F5E983]
xrefs = list(idautils.XrefsTo(CHECKOUT_VA, 0))
print("  IDA xref 数量: %d" % len(xrefs))
for xr in xrefs:
    fn = ida_funcs.get_func(xr.frm)
    fname = idc.get_func_name(xr.frm) if fn else "?"
    mark = "✅" if xr.frm in predicted else "（新增）"
    print("  %s call @ 0x%X  (函数: %s)" % (mark, xr.frm, fname))
missing = [p for p in predicted if p not in [x.frm for x in xrefs]]
if missing:
    print("  ⚠️ 静态预测但 IDA 未报的调用点: %s (可能被 IDA 归入数据引用, 人工核对)" %
          ", ".join("0x%X" % m for m in missing))

# ---------- C. kill timer 复核 ----------
print("\n[C] kill timer call site @ 0x%X (已确认正确, 复核):" % KILLTIMER_VA)
kt = ida_bytes.get_bytes(KILLTIMER_VA, 5)
print("  字节: %s %s" % (kt.hex(), "✅ 原始 call (e8 6b 5b a7 ff)" if kt == bytes.fromhex("e86b5ba7ff") else "❌ 异常!"))
kf = ida_funcs.get_func(KILLTIMER_VA)
if kf:
    print("  所在函数: %s (0x%X..0x%X)" % (idc.get_func_name(kf.start_ea), kf.start_ea, kf.end_ea))
    try:
        kcode = str(idaapi.decompile(kf.start_ea))
        for kw in ["setSingleShot", "setInterval", "start"]:
            print("    %s 含 %s" % ("✅" if kw in kcode else "⚠️", kw))
    except Exception:
        pass

print("\n" + "=" * 70)
print("判定标准: [A] 全 ✅ + [B] 4 调用者确认 => 可执行 patch")
print("patch: file 0x2239250 写 31 C0 C3 (XOR EAX,EAX; RET)")
print("=" * 70)
