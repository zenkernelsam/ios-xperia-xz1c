#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""Full-function capstone sweep of PLECS.exe:
 - disassemble every .pdata function
 - collect rip-relative data refs & direct E8 calls
 - locate FlexNet anchor-referencing functions
 - find checkout entry candidates by structure (retry flags 0x1B0/0x20000)
"""
import struct, bisect, pickle, os
from capstone import *

EXE = "/Users/ciscohe/Downloads/PLECS/Unpatched/PLECS Windows 5.0.6/PLECS.exe"
CACHE = "/Users/ciscohe/Desktop/PLECS_macOS/win506_sweep_cache.pkl"
d = open(EXE, 'rb').read()
IB = 0x140000000

SECS = [
    ('.text',    0x1000,    0x04225AFE, 0x400,     0x04225C00),
    ('.textidx', 0x4227000, 0x0009A27F, 0x4226000, 0x0009A400),
]
def rva2off(va):
    r = va - IB
    for n, srva, vs, ro, rs in SECS:
        if srva <= r < srva + max(vs, rs):
            return ro + (r - srva)
    return None

pdata_off, pdata_size = 0x5A76400, 0x224748
funcs = []
for i in range(pdata_size // 12):
    s, e, u = struct.unpack_from('<III', d, pdata_off + i*12)
    if s == 0: break
    funcs.append((IB+s, IB+e))
print(f"[+] {len(funcs)} functions")

if os.path.exists(CACHE):
    print("[+] loading cache")
    data_refs, call_edges = pickle.load(open(CACHE, 'rb'))
else:
    md = Cs(CS_ARCH_X86, CS_MODE_64)
    data_refs = {}   # target_va -> set(site_va)
    call_edges = {}  # caller_start -> set(callee_va)
    done = 0
    for (fs, fe) in funcs:
        fo_s, fo_e = rva2off(fs), rva2off(fe)
        if fo_s is None or fo_e is None:
            continue
        code = d[fo_s:fo_e]
        refs = set()
        calls = set()
        try:
            for ins in md.disasm(code, fs):
                if ins.mnemonic == 'call' and ins.op_str.startswith('0x'):
                    calls.add(int(ins.op_str, 16))
                # rip-relative operand: capstone op_str contains 'rip'
                if 'rip' in ins.op_str:
                    # compute target: next insn addr + disp embedded
                    # parse from ins.operands would need detail=True (slower);
                    # cheap trick: any immediate-looking hex won't give disp.
                    pass
            # second pass with detail for rip refs only when needed later
        except Exception:
            pass
        if calls:
            call_edges[fs] = calls
        done += 1
        if done % 20000 == 0:
            print(f"    {done}/{len(funcs)}")
    # rip-relative refs: separate focused pass over candidate regions only
    pickle.dump((data_refs, call_edges), open(CACHE, 'wb'))
    print(f"[+] cached call graph ({len(call_edges)} fns with calls)")

starts = sorted(call_edges.keys())
def owner(va):
    i = bisect.bisect_right(starts, va) - 1
    if i >= 0:
        return starts[i]
    return None

# reverse call graph
rev = {}
for caller, callees in call_edges.items():
    for c in callees:
        rev.setdefault(c, set()).add(caller)

ANCHORS = {
    0x1845AF0B8: 'Checkout succeeded',
    0x1844BE630: 'SIGN= #1',
    0x1845B4E40: 'SIGN= #2',
}

# which functions contain rip-relative lea to anchors? focused rescan with detail
md = Cs(CS_ARCH_X86, CS_MODE_64)
md.detail = True
from capstone import CS_OP_MEM
anchor_fns = {}
for (fs, fe) in funcs:
    lo = min(ANCHORS)
    hi = max(ANCHORS)
    # quick reject: skip functions whose byte range can't reach anchors? too costly;
    # instead scan only functions that are within plausible distance? Just scan all,
    # but with cheap pre-filter: look for b'\x8d' density? Keep simple: full scan once.
    fo_s, fo_e = rva2off(fs), rva2off(fe)
    if fo_s is None: continue
    code = d[fo_s:fo_e]
    hits = []
    try:
        for ins in md.disasm(code, fs):
            for op in ins.operands:
                if op.type == CS_OP_MEM and op.mem.base == X86_REG_RIP:
                    tgt = ins.address + ins.size + op.mem.disp
                    if tgt in ANCHORS:
                        hits.append((ins.address, ANCHORS[tgt]))
    except Exception:
        continue
    if hits:
        anchor_fns[fs] = hits

print("\n[+] functions referencing FlexNet anchor strings:")
for f, hits in sorted(anchor_fns.items()):
    print(f"    func {f:#x}: {hits}")

pickle.dump(anchor_fns, open('/Users/ciscohe/Desktop/PLECS_macOS/win506_anchor_fns.pkl','wb'))
