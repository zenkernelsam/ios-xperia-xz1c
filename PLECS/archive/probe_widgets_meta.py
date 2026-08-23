from pathlib import Path

data = Path(r"D:\plecs50\Qt6WidgetsPlexim.dll").read_bytes()
print(f"size: {len(data):,}")
for nd in (b"QTMETADATA", b"QT_PLUGIN_CLASS_NAME", b"QStyleFactoryInterface"):
    cnt = data.count(nd)
    offs = []
    i = data.find(nd)
    while i != -1 and len(offs) < 8:
        offs.append(hex(i))
        i = data.find(nd, i + 1)
    print(f"{nd.decode():<26} x{cnt}  {offs}")
