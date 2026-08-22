#!/usr/bin/env python3
"""待办3: 反汇编 x86_64 授权管理器初始化函数 sub_1000C7CB0, 分析 checkout 返回后的分支"""
import mmap, struct, sys
from capstone import *

path = sys.argv[1] if len(sys.argv) > 1 else \
    '/Users/ciscohe/Downloads/PLECS/extracted/4.9.10_maci64.app/Contents/MacOS/PLECS'

with open(path, 'rb') as f:
    mm = mmap.mmap(f.fileno(), 0, access=mmap.ACCESS_READ)
    # sub_1000C7CB0: file off = VA - 0x100000000
    start = 0xC7CB0
    length = 0x2000  # 反汇编 8KB 覆盖整个函数
    code = mm[start:start+length]

md = Cs(CS_ARCH_X86, CS_MODE_64)
md.detail = False

# 先线性反汇编, 找到函数边界(遇到下一个 int3 padding 后的新 prologue 或 ret 后大量 nop)
insns = list(md.disasm(code, 0x100000000 + start))

# 定位关键 call: checkout 封装 sub_100FEE990
TARGET_CHECKOUT_WRAPPER = 0x100FEE990
print(f'=== sub_1000C7CB0 线性反汇编 ({len(insns)} 条指令) ===')
print(f'=== 查找对 checkout 封装 0x{TARGET_CHECKOUT_WRAPPER:X} 的调用及后续分支 ===\n')

found_call_idx = None
for i, ins in enumerate(insns):
    if ins.mnemonic == 'call':
        try:
            target = int(ins.op_str, 16)
        except ValueError:
            continue
        if target == TARGET_CHECKOUT_WRAPPER:
            found_call_idx = i
            print(f'[+] call checkout_wrapper @ {ins.address:x} (idx {i})')

if found_call_idx is None:
    print('未直接找到, 打印所有 call 目标:')
    calls = {}
    for i, ins in enumerate(insns):
        if ins.mnemonic == 'call' and ins.op_str.startswith('0x'):
            t = int(ins.op_str, 16)
            calls.setdefault(t, []).append(ins.address)
    for t in sorted(calls):
        print(f'  -> 0x{t:X}  from {", ".join(f"{a:x}" for a in calls[t])}')
else:
    # 打印 call 之后 120 条指令
    print('\n--- checkout call 之后的控制流 ---')
    for ins in insns[found_call_idx:found_call_idx+130]:
        mark = ''
        if ins.mnemonic in ('test', 'cmp'):
            mark = '   ; <<< 判断'
        elif ins.mnemonic.startswith('j'):
            mark = '   ; <<< 分支'
        print(f'{ins.address:x}:  {ins.mnemonic} {ins.op_str}{mark}')
mm.close()
