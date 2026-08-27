import re, struct, zlib

data = open('WMO.exe', 'rb').read()

pngs = [m.start() for m in re.finditer(re.escape(b'\x89PNG\r\n\x1a\n' + b'\x00\x00\x00\x0dIHDR'), data)]
print('strict PNG:', [hex(p) for p in pngs])

outdir = '.'
for idx, off in enumerate(pngs):
    # 从 IHDR 头取宽高
    w = int.from_bytes(data[off+16:off+20], 'big')
    h = int.from_bytes(data[off+20:off+24], 'big')
    bitdepth = data[off+24]
    print(f"PNG#{idx} @0x{off:X} {w}x{h} depth={bitdepth}")
    # 完整提取: 遍历 chunk 直到 IEND
    p = off + 8
    out = bytearray(b'\x89PNG\r\n\x1a\n')
    while p < len(data) - 8:
        ln = int.from_bytes(data[p:p+4], 'big')
        typ = data[p+4:p+8]
        if ln > 10_000_000:
            break
        out += data[p:p+12+ln]
        if typ == b'IEND':
            break
        p += 12 + ln
    fn = f"img_{idx}_0x{off:X}_{w}x{h}.png"
    open(fn, 'wb').write(out)
    print("   saved", fn, len(out), "bytes")
