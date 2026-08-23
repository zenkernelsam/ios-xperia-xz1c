from pathlib import Path

data = Path(r"D:\plecs50\Qt6WidgetsPlexim.dll").read_bytes()
# 完整接口区：从 "/styles" 往后 200 字节，逐字节 hex+ascii 对照
i = data.find(b"/styles")
chunk = data[i:i + 220]
for row in range(0, len(chunk), 16):
    seg = chunk[row:row + 16]
    hexs = " ".join(f"{b:02x}" for b in seg)
    asc = "".join(chr(b) if 32 <= b < 127 else "." for b in seg)
    print(f"{i+row:08x}  {hexs:<48}  {asc}")
