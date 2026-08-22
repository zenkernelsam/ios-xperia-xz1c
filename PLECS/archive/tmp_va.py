from pathlib import Path
import struct

# 计算 Linux Widgets 的 VA（ELF program header 映射）
data = Path(r"D:\Desktop\Patch\PLECS\archive\linux_extract\plecs\libQt6Widgets.so.6").read_bytes()
e_phoff = struct.unpack_from("<Q", data, 0x20)[0]
e_phentsize = struct.unpack_from("<H", data, 0x36)[0]
e_phnum = struct.unpack_from("<H", data, 0x38)[0]

def va2off(va):
    for i in range(e_phnum):
        off = e_phoff + i * e_phentsize
        p_type, p_flags = struct.unpack_from("<II", data, off)
        p_offset, p_vaddr, _p_paddr, p_filesz, _p_memsz, _p_align = struct.unpack_from("<QQQQQQ", data, off + 8)
        if p_type == 1 and p_offset <= va < p_offset + p_filesz:
            return p_vaddr + (va - p_offset)
    return None

for fo in (0x645A45, 0x645A54):  # "fusion" key / "Fusion" class shortname
    print(f"file {hex(fo)} -> VA {hex(va2off(fo))}")
