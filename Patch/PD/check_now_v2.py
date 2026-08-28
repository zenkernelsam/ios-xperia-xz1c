import sys, time, struct, ctypes
sys.path.insert(0, r'D:\Desktop\Patch\Patch\PD')
from charge_power_guard_win2 import I2EC

ec = I2EC()

def rd16(addr):
    return ec.read_word(addr)

rsoc = ec.read(0x04AB)
cur = rd16(0x0434)
vol = rd16(0x0438)
alert = ec.read(0x0494)
b9 = ec.read(0x07B9)
g = ec.read(0x0742)
des = rd16(0x0522)
que = rd16(0x0836)

print(f"RSOC = {rsoc}%")
print(f"current = {cur} mA")
print(f"voltage = {vol} mV")
print(f"BAT_ALERT = {alert}")
print(f"0x07B9 low7 = {b9 & 0x7F}, bit7 = {b9 >> 7}")
print(f"gate bit2 = {bool(g & 4)}")
print(f"desired = {des} mV")
print(f"queued  = {que} mV")

if cur is not None:
    if cur > 0:
        print(f"=> charging at +{cur} mA")
    elif cur < 0:
        print(f"=> discharging at {cur} mA")
    else:
        print("=> idle / not charging")

ec.close()
