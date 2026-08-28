import sys, io
sys.path.insert(0, '.')
import ucsi_getpdos as m

# 复现当日误报: 0x990619F4 高两位是 10b = Variable, 不是 APDO!
print('0x990619F4 ->', m.pdo_decode(0x990619F4))
print('0x3E01912C ->', m.pdo_decode(0x3E01912C))
# 正规的 SPR-PPS APDO 例子(45W档): 高两位=11 且 sub=00
print('0xFF1A9141 ->', m.pdo_decode(0xFF1A9141))
# 5V/3A 标准 Fixed
print('0x00019096 ->', m.pdo_decode(0x00019096))
