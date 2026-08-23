from pathlib import Path

data = Path(r"D:\Desktop\Patch\PLECS\archive\linux_extract\plecs\libQt6Widgets.so.6").read_bytes()
# iid 串后面直接是 keys 区（ELF .rodata 无对齐洞），dump 出来看
j = data.find(b"org.qt-project.Qt.QStyleFactoryInterface")
start = j - 16
chunk = data[start:start + 160]
for row in range(0, len(chunk), 16):
    seg = chunk[row:row + 16]
    hexs = " ".join(f"{b:02x}" for b in seg)
    asc = "".join(chr(b) if 32 <= b < 127 else "." for b in seg)
    print(f"{start+row:08x}  {hexs:<48}  {asc}")
