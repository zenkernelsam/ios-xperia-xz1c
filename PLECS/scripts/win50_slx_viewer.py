import zipfile
p = r"C:\Program Files\Plexim\PLECS Blockset 5.0 (64 bit)\demos\boost_converter\boost_converter.slx"
z = zipfile.ZipFile(p)
print("=== entries ===")
for zi in z.namelist():
    print(f"  {zi}  ({z.getinfo(zi).file_size}B)")
print()
raw = z.read("simulink/blockdiagram.xml")
i = raw.lower().find(b"viewer")
print("=== blockdiagram.xml around 'viewer' @0x%X ===" % i)
print(raw[i-300:i+300].decode("utf-8", errors="replace"))
