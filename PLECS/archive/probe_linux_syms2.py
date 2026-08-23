from pathlib import Path
import struct

# 精确找 QStyleFactory::create 与静态样式插件 keys() 的符号
data = Path(r"D:\Desktop\Patch\PLECS\archive\linux_extract\plecs\libQt6Widgets.so.6").read_bytes()

e_shoff = struct.unpack_from("<Q", data, 0x28)[0]
e_shentsize = struct.unpack_from("<H", data, 0x3A)[0]
e_shnum = struct.unpack_from("<H", data, 0x3C)[0]
e_shstrndx = struct.unpack_from("<H", data, 0x3E)[0]

sections = []
for i in range(e_shnum):
    off = e_shoff + i * e_shentsize
    name, typ, flags, addr, offset, size, link, info, align, entsize = struct.unpack_from("<IIQQQQIIQQ", data, off)
    sections.append({"name_off": name, "type": typ, "addr": addr, "offset": offset,
                     "size": size, "link": link, "entsize": entsize})
shstr = sections[e_shstrndx]
for s in sections:
    end = data.find(b"\0", shstr["offset"] + s["name_off"])
    s["name"] = data[shstr["offset"] + s["name_off"]:end].decode(errors="replace")

targets = []
st = next(s for s in sections if s["name"] == ".dynsym")
strtab = sections[st["link"]]
n = st["size"] // st["entsize"]
for i in range(n):
    off = st["offset"] + i * st["entsize"]
    name_off, info, other, shndx, value, size = struct.unpack_from("<IBBHQQ", data, off)
    end = data.find(b"\0", strtab["offset"] + name_off)
    nm = data[strtab["offset"] + name_off:end].decode(errors="replace")
    if any(t in nm for t in ("QStyleFactory", "QFusionStyleC", "QWindowsStyleC",
                             "styles_plugin", "QStylePlugin")):
        targets.append((nm, value, size))

for nm, va, sz in sorted(set(targets)):
    print(f"{nm}\n    @ {hex(va)}  size={sz}")
