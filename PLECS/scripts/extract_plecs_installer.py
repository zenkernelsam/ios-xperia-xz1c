# -*- coding: utf-8 -*-
"""
通用 PlecsSetup 安装包解包器
用法: python extract_plecs_installer.py <安装包路径> <输出目录>
流程: 找 OLE 头 -> 找内嵌 CAB (MSCF) -> 提取完整 MSI -> olefile 重组 CAB -> 提示 7-Zip 解压
"""
import os
import struct
import subprocess
import sys

sys.stdout.reconfigure(encoding="utf-8", errors="replace")

SEVENZIP = r"C:\Program Files\7-Zip\7z.exe"


def find_magic(data, magic, start=0):
    i = start
    while True:
        i = data.find(magic, i)
        if i < 0:
            return None
        yield i
        i += 1


def main():
    if len(sys.argv) != 3:
        print("用法: python extract_plecs_installer.py <安装包> <输出目录>")
        sys.exit(1)
    pkg, outdir = sys.argv[1], sys.argv[2]
    os.makedirs(outdir, exist_ok=True)

    print("读取安装包...")
    data = open(pkg, "rb").read()

    # 1. OLE 头 (MSI 起点)
    oles = list(find_magic(data, b"\xd0\xcf\x11\xe0\xa1\xb1\x1a\xe1"))
    print("OLE 头: %s" % [hex(o) for o in oles])
    if not oles:
        print("!! 未找到 OLE 头 (可能不是 PlecsSetup 格式)")
        sys.exit(1)
    msi_off = oles[0]

    # 2. CAB 头 (MSCF, 在 MSI 之后)
    cabs = list(find_magic(data, b"MSCF", msi_off + 0x100))
    print("CAB 头: %s" % [hex(c) for c in cabs[:5]])
    if not cabs:
        print("!! 未找到 CAB")
        sys.exit(1)
    cab_off = cabs[0]
    cb = struct.unpack_from("<I", data, cab_off + 8)[0]
    msi_end = cab_off + cb
    print("CAB: 0x%X size 0x%X, MSI 结束: 0x%X" % (cab_off, cb, msi_end))

    # 3. 提取完整 MSI
    msi_path = os.path.join(outdir, "plecs-full.msi")
    with open(msi_path, "wb") as f:
        f.write(data[msi_off:msi_end])
    print("MSI 已写: %s (%d 字节)" % (msi_path, msi_end - msi_off))

    # 4. olefile 重组 CAB 流
    import olefile
    ole = olefile.OleFileIO(msi_path)
    streams = []
    for entry in ole.listdir():
        path = "/".join(entry)
        streams.append((path, ole.get_size(path)))
    streams.sort(key=lambda x: -x[1])
    biggest = streams[0]
    print("最大流: %s (%d 字节)" % (biggest[0], biggest[1]))
    cab_data = ole.openstream(biggest[0]).read()
    ole.close()
    if cab_data[:4] != b"MSCF":
        print("!! 最大流不是 CAB")
        sys.exit(1)
    cab_path = os.path.join(outdir, "disk1.cab")
    with open(cab_path, "wb") as f:
        f.write(cab_data)
    print("CAB 已写: %s (%d 字节)" % (cab_path, len(cab_data)))

    # 5. 7-Zip 解压
    sub_out = os.path.join(outdir, "out")
    print("7-Zip 解压中...")
    r = subprocess.run([SEVENZIP, "x", cab_path, "-o" + sub_out, "-y"],
                       capture_output=True, text=True)
    print(r.stdout[-500:])
    print("完成: %s" % sub_out)


if __name__ == "__main__":
    main()
