from pathlib import Path

data = Path(r"D:\plecs50\Qt6WidgetsPlexim.dll").read_bytes()
# key 注册表区：0x410700 起的接口元数据结构，hex+ascii 对照
start = 0x4106E0
chunk = data[start:start + 224]
for row in range(0, len(chunk), 16):
    seg = chunk[row:row + 16]
    hexs = " ".join(f"{b:02x}" for b in seg)
    asc = "".join(chr(b) if 32 <= b < 127 else "." for b in seg)
    print(f"{start+row:08x}  {hexs:<48}  {asc}")
