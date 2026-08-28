import re
data = open('WMO.exe', 'rb').read()
print('file size:', len(data))

pngs = [m.start() for m in re.finditer(re.escape(b'\x89PNG\r\n\x1a\n' + b'\x00\x00\x00\x0dIHDR'), data)]
print('strict PNG w/IHDR:', [hex(p) for p in pngs])

jpgs = [m.start() for m in re.finditer(b'\xff\xd8\xff', data)]
print('JPEG-ish:', len(jpgs), [hex(x) for x in jpgs[:5]])

zips = [m.start() for m in re.finditer(b'PK\x03\x04', data)]
print('ZIP headers:', len(zips), [hex(x) for x in zips[:5]])

# FoxUI 皮肤常见: 自定义包。找 'Fox' 开头的资源名痕迹(UTF-16)
fox_utf16 = [m.start() for m in re.finditer('(F\x00o\x00x\x00)', data[:5_000_000])]
print('utf16 Fox hits:', len(fox_utf16))

# RC 数据段查找大块高熵数据的位置由 ZIP/JPEG 结果决定
