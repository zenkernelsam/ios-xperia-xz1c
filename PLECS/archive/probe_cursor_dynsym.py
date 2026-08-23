from pathlib import Path
import struct

# 探针 v4（终审）：解析两代 libQt6XcbQpa.so.6 的 .dynsym，
# 列出全部含 "ursor" 的未定义导入符号 —— 看光标 API 代差
BASES = [
    ("4.9", r"D:\Desktop\Patch\PLECS\archive\linux_extract_49\plecs"),
    ("5.0", r"D:\Desktop\Patch\PLECS\archive\linux_extract\plecs"),
]

def imported_symbols(path):
    data = Path(path).read_bytes()
    # ELF64 头
    e_shoff = struct.unpack_from("<Q", data, 0x28)[0]
    e_shentsize = struct.unpack_from("<H", data, 0x3A)[0]
    e_shnum = struct.unpack_from("<H", data, 0x3C)[0]
    sections = []
    for i in range(e_shnum):
        off = e_shoff + i * e_shentsize
        sh_type = struct.unpack_from("<I", data, off + 4)[0]
        sh_offset = struct.unpack_from("<Q", data, off + 0x18)[0]
        sh_size = struct.unpack_from("<Q", data, off + 0x20)[0]
        sh_link = struct.unpack_from("<I", data, off + 0x28)[0]
        sections.append((sh_type, sh_offset, sh_size, sh_link))
    out = []
    for sh_type, sh_off, sh_size, sh_link in sections:
        if sh_type != 11:  # SHT_DYNSYM
            continue
        # 关联 strtab
        st_off = sections[sh_link][1]
        def get_str(n):
            end = data.index(b"\x00", st_off + n)
            return data[st_off + n:end].decode(errors="replace")
        for o in range(sh_off, sh_off + sh_size, 24):
            st_name, st_info, st_other, st_shndx = struct.unpack_from("<IBBH", data, o)
            if st_shndx == 0 and st_name:  # 未定义 => 导入
                out.append(get_str(st_name))
        break
    return out

for label, base in BASES:
    f = next(Path(base).glob("**/libQt6XcbQpa.so.6"))
    syms = imported_symbols(f)
    cur = sorted(s for s in syms if "ursor" in s)
    print(f"[{label}] {f.name} — cursor-related imports:")
    for s in cur:
        print(f"   {s}")
    print()
