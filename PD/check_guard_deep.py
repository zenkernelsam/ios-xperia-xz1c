import sys, time
sys.path.insert(0, r'D:\Desktop\Patch\PD')
from charge_power_guard_win2 import I2EC

ec = I2EC()
print("=== 守护停充状态深查 ===")
print(f"RSOC     = {ec.read(0x04AB)}%")
print(f"电流     = {ec.read_word(0x0434)} mA")
print(f"包电压   = {ec.read_word(0x0438)} mV")
print(f"desired  = {ec.read_word(0x0522)} mV")
print(f"queued   = {ec.read_word(0x0836)} mV")
print(f"pending  = 0x{ec.read(0x0832):02X} (bit0=电流重发 bit1=电压重发)")
print(f"0x200D   = 0x{ec.read(0x200D):02X}")
print(f"0x0432   = 0x{ec.read(0x0432):02X} (BAT_STATUS)")
print(f"0x0833   = 0x{ec.read(0x0833):02X} (active flags)")
print(f"0x0834-35 = {ec.read_word(0x0834)} mA (queued current)")
ec.close()
