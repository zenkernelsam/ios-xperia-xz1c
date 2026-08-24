import sys, os
sys.path.insert(0, r"D:\Desktop\Patch\Patch\PD")
from uniwill_ec import EcChannel
ec = EcChannel()
addr = 0x049F
old = ec.read_reg(addr)
print("old", hex(old) if old is not None else None)
# set ADPT bits 3-6 to 0, preserve others
new = (old & ~0x78) | (0 << 3)
print("new", hex(new))
ok = ec.write_reg(addr, new)
print("write ok", ok)
print("readback", hex(ec.read_reg(addr)) if ec.read_reg(addr) is not None else None)
