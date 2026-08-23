from pathlib import Path

data = Path(r"D:\plecs50\Qt6WidgetsPlexim.dll").read_bytes()
for off in (0x412460, 0x4124a0):
    chunk = data[off:off + 120]
    printable = "".join(chr(b) if 32 <= b < 127 else "." for b in chunk)
    print(hex(off), repr(printable))

for k in (b"windowsvista", b"windows11", b"macos", b"macintosh", b"qmodernwindowsstyle"):
    print(k.decode(), "->", data.count(k))
