from pathlib import Path

data = Path(r"D:\plecs50\Qt6WidgetsPlexim.dll").read_bytes()
# QStyleFactoryInterface 字符串周边 160 字节（接口 iid 区）
i = data.find(b"QStyleFactoryInterface")
chunk = data[i - 96:i + 64]
printable = "".join(chr(b) if 32 <= b < 127 else "." for b in chunk)
print("iid-zone ctx:", repr(printable))
print()
# key 注册表区完整 dump（0x4106F0 - 0x410780）
chunk2 = data[0x4106F0:0x410780]
printable2 = "".join(chr(b) if 32 <= b < 127 else "." for b in chunk2)
print("key-table ctx:", repr(printable2))
