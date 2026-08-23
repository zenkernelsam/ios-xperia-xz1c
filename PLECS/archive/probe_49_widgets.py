from pathlib import Path

# 4.9 的 Widgets DLL 也查一遍内置 key 注册表（对照：复古风是否 4.9 时代就有）
data = Path(r"D:\plecs49\Qt6WidgetsPlexim.dll").read_bytes()
print(f"49 Widgets size: {len(data):,}")
i = data.find(b"org.qt-project.Qt.QStyleFactoryInterface")
print(f"QStyleFactoryInterface iid @ {hex(i) if i != -1 else 'NOT FOUND'}")
if i != -1:
    chunk = data[i:i + 80]
    asc = "".join(chr(b) if 32 <= b < 127 else "." for b in chunk)
    print("ctx:", repr(asc))
