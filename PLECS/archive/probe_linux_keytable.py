from pathlib import Path

# 关键诊断：Linux Widgets 的 key 注册表区（"fusion./styles.Fusion" 那块）前后文
# 对照 Windows DLL 的 "....fusion......Windows.Fusion..qdial"
data = Path(r"D:\Desktop\Patch\PLECS\archive\linux_extract\plecs\libQt6Widgets.so.6").read_bytes()
i = data.find(b"fusion\x00")
start = i - 48
chunk = data[start:start + 160]
for row in range(0, len(chunk), 16):
    seg = chunk[row:row + 16]
    hexs = " ".join(f"{b:02x}" for b in seg)
    asc = "".join(chr(b) if 32 <= b < 127 else "." for b in seg)
    print(f"{start+row:08x}  {hexs:<48}  {asc}")
