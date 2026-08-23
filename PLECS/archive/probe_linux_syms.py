from pathlib import Path
import struct

# Linux Widgets: 解析 ELF 符号表，找 QStyleFactory::create / 静态插件 keys() 函数
data = Path(r"D:\Desktop\Patch\PLECS\archive\linux_extract\plecs\libQt6Widgets.so.6").read_bytes()

# ELF64 header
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
def sname(off):
    end = data.find(b"\0", shstr["offset"] + off)
    return data[shstr["offset"] + off:end].decode(errors="replace")

for s in sections:
    s["name"] = sname(s["name_off"])

symtabs = [s for s in sections if s["name"] in (".symtab", ".dynsym")]
print("symbol tables:", [(s["name"], hex(s["addr"]), s["size"]) for s in symtabs])

found = []
for st in symtabs:
    strtab = sections[st["link"]]
    n = st["size"] // st["entsize"]
    for i in range(n):
        off = st["offset"] + i * st["entsize"]
        name_off, info, other, shndx, value, size = struct.unpack_from("<IBBHQQ", data, off)
        end = data.find(b"\0", strtab["offset"] + name_off)
        nm = data[strtab["offset"] + name_off:end].decode(errors="replace")
        if "QStyleFactory" in nm or ("WindowsStyle" in nm and "C1" in nm or "D2" in nm) or "FusionStyle" in nm:
            found.append((nm, hex(value), size))
for nm, va, sz in sorted(set(found))[:40]:
    print(f"  {nm}  @ {va}  size={sz}")
