from pathlib import Path

# 终极验证：模拟 fromUtf8(v3, 6, "Windows\0") 的实际效果
# QByteArrayView(ptr, 6) 只看前 6 字节 => QString = "Window"
# QStyleFactory::create("Window"):
#   toLower -> "window" (6字符)
#   v9 == 7? 否 (是6) -> 不进 windows 分支
#   v9 == 6 && equalStrings("window", "fusion")? 否
#   -> QFactoryLoader::indexOf("window") -> 静态表只有 fusion -> -1
#   -> return nullptr
#
# 而如果长度参数是 7: "Windows" -> toLower "windows"(7) -> 命中内置分支!
#
# 结论：Linux 补丁的 bug = 植入串与硬编码长度不匹配。
# 修复方案：植入一个 6 字节的 key！但 "windows" 是 7 字节...
# 可选 key（6字节）: 无内置命中
# 正确修复：把两处 mov esi, 6 改成 mov esi, 7（改立即数），同时植入 "Windows\0"
# 补丁点位变为 5 处：
#   [1] 植入 "Windows\0" @ file 0x63DB481 (不变)
#   [2] lea disp32 @ 0x17B2BC3+3 (不变)
#   [3] lea disp32 @ 0x17B2C10+3 (不变)
#   [4] mov esi, 6 -> 7 @ VA 0x1BB2BBE, file 0x17B2BBE: BE 06 00 00 00 -> BE 07 00 00 00
#   [5] mov esi, 6 -> 7 @ VA 0x1BB2C0B, file 0x17B2C0B: 同上

data = open(r"D:\Desktop\Patch\PLECS\archive\linux_extract\plecs\PLECS.bin.Windows.uipatched", "rb").read()
orig = open(r"D:\Desktop\Patch\PLECS\archive\linux_extract\plecs\PLECS.bin", "rb").read()

print("当前补丁产物状态:")
for va, label in ((0x1BB2BBE, "proxy"), (0x1BB2C0B, "direct")):
    off = va - 0x400000
    print(f"  {label} mov esi @ file {hex(off)}: {data[off:off+5].hex(' ')} (len={int.from_bytes(data[off+1:off+5],'little')})")

print("\n修复需要: BE 06 00 00 00 -> BE 07 00 00 00 (两处)")
print("\n修复后语义链:")
print('  fromUtf8(v3, 7, "Windows") -> QString("Windows")')
print('  create: toLower="windows"(7字符) -> equalStrings(7,"windows") HIT!')
print('  -> new QWindowsStyle -> setStyle 成功 -> Win98 复古风激活')
