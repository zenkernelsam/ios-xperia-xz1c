from pathlib import Path

data = Path(r"D:\Desktop\Patch\PLECS\archive\linux_extract\plecs\libQt6Widgets.so.6").read_bytes()
i = data.find(b"fusion\x00")
print(f"fusion key @ file {hex(i)}")
# Windows DLL 对照位置
w = Path(r"D:\plecs50\Qt6WidgetsPlexim.dll").read_bytes()
j = w.find(b"fusion\x00")
print(f"win fusion key @ file {hex(j)}")
