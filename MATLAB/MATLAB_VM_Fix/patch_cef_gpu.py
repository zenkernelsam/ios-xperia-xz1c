#!/usr/bin/env python3
"""
通用补丁：修复 MATLAB 在 Apple 虚拟机 (VM) 上的 Live Editor / WebUI 渲染问题。

症状：Live Editor 打字空白、右键菜单项不显示、内容要鼠标移过才刷新。
根因：MATLAB 的 CEF WebUI（MATLABWebUI/Live Editor）在 VM 里走 GPU 硬件加速合成，
      GPU 合成不完整导致局部不刷新。

修复：把 MathWorks 在 OnBeforeCommandLineProcessing 里添加的参数
      "disable-gpu-shader-disk-cache"（29 字符）替换成 "disable-gpu"（11 字符），
      并把对应的字符串长度参数 mov w1,#29 改成 mov w1,#11。
      -> 渲染进程收到 --disable-gpu，改用软件渲染。

用法: python3 patch_cef_gpu.py <dylib 路径>
适用: libmwcef_common.dylib / libmwmatlabwindowlib.dylib（含该字符串的库）
幂等: 已补丁过的文件再次运行无副作用。
"""
import struct
import sys
import os
import subprocess

OLD_STR = b'disable-gpu-shader-disk-cache'
NEW_STR = b'disable-gpu'
OLD_LEN_INSN = 0x528003A1  # mov w1, #0x1d (29)
NEW_LEN_INSN = 0x52800161  # mov w1, #0xb  (11)


def u32(d, i):
    return struct.unpack('<I', d[i:i+4])[0]


def parse_macho(data):
    """解析 Mach-O，返回 (segments, symtab, dysymtab, la_symbol_ptr, text_info, stubs_addr)"""
    magic = struct.unpack('<I', data[:4])[0]
    if magic != 0xfeedfacf:
        if magic == 0xcafebabe:
            nfat = struct.unpack('>I', data[4:8])[0]
            for i in range(nfat):
                o = 8 + i * 20
                cputype, cpusub, foff, fsize, align = struct.unpack('>IIIII', data[o:o+20])
                if cputype == 0x0100000c:  # arm64
                    data = data[foff:foff+fsize]
                    return parse_macho(data)
        raise ValueError(f"无法解析 Mach-O, magic={hex(magic)}")

    ncmds = struct.unpack('<I', data[16:20])[0]
    segments = []
    off = 32
    for _ in range(ncmds):
        cmd, cmdsize = struct.unpack('<II', data[off:off+8])
        if cmd == 0x19:  # LC_SEGMENT_64
            segname = data[off+8:off+24].split(b'\x00')[0].decode()
            vmaddr, vmsize, fileoff, filesize = struct.unpack('<QQQQ', data[off+24:off+56])
            segments.append((segname, vmaddr, vmsize, fileoff, filesize))
        off += cmdsize
    return segments


def foff2vaddr(segments, foff):
    for segname, vmaddr, vmsize, sfileoff, sfilesize in segments:
        if sfileoff <= foff < sfileoff + sfilesize:
            return vmaddr + (foff - sfileoff)
    return None


def vaddr2foff(segments, vaddr):
    for segname, vmaddr, vmsize, sfileoff, sfilesize in segments:
        if vmaddr <= vaddr < vmaddr + vmsize:
            return sfileoff + (vaddr - vmaddr)
    return None


def decode_adr(pc, w):
    immlo = (w >> 29) & 0x3
    immhi = (w >> 5) & 0x7FFFF
    imm = (immhi << 2) | immlo
    if imm & 0x100000:
        imm -= 0x200000
    return pc + imm


def decode_adrp_page(pc, w):
    immlo = (w >> 29) & 0x3
    immhi = (w >> 5) & 0x7FFFF
    imm = (immhi << 2) | immlo
    if imm & 0x100000:
        imm -= 0x200000
    return (pc & ~0xFFF) + (imm << 12)


def patch_dylib(path):
    if not os.path.exists(path):
        print(f"[错误] 文件不存在: {path}")
        return False

    with open(path, 'rb') as f:
        data = bytearray(f.read())

    segments = parse_macho(bytes(data))

    # 处理 fat binary：拒绝（避免破坏其他架构 slice）
    magic = struct.unpack('<I', data[:4])[0]
    if magic == 0xcafebabe:
        print("[错误] 检测到 fat binary（多架构）。")
        print("       本工具暂不支持直接修改 fat binary。")
        print(f"       请先用 lipo '{path}' -thin arm64 -output /tmp/dylib_arm64")
        print("       补丁后再用 lipo -create 合并回原文件。")
        return False

    text_seg = [s for s in segments if s[0] == '__TEXT']
    if not text_seg:
        print("[错误] 未找到 __TEXT 段")
        return False
    _, tvmaddr, tvmsize, tfileoff, tfilesize = text_seg[0]

    # 1. 找字符串
    s_off = data.find(OLD_STR)
    if s_off < 0:
        print("[提示] 未找到 'disable-gpu-shader-disk-cache'，无需补丁")
        return False
    s_vaddr = foff2vaddr(segments, s_off)

    # 2. 找引用该字符串的指令（adr 或 adrp+add）
    ref_addr = None
    end = tfileoff + tfilesize
    i = tfileoff
    while i + 8 <= end:
        pc = tvmaddr + (i - tfileoff)
        w = u32(data, i)
        if (w & 0x9F000000) == 0x10000000:  # adr
            if decode_adr(pc, w) == s_vaddr:
                ref_addr = pc
                break
        elif (w & 0x9F000000) == 0x90000000:  # adrp
            page = decode_adrp_page(pc, w)
            if page == (s_vaddr & ~0xFFF):
                # 检查后续 add 指令补全地址
                w2 = u32(data, i + 4)
                if (w2 & 0xFFC00000) == 0x91000000:  # add x?, x?, #imm
                    off12 = (w2 >> 10) & 0xFFF
                    if page + off12 == s_vaddr:
                        ref_addr = pc
                        break
        i += 4

    if ref_addr is None:
        print("[错误] 未找到引用该字符串的指令")
        return False

    # 3. 在引用指令之后的 8 条指令里找 mov w1,#29
    len_addr = None
    ref_foff = vaddr2foff(segments, ref_addr)
    for k in range(1, 9):
        w = u32(data, ref_foff + k * 4)
        if w == OLD_LEN_INSN:
            len_addr = ref_addr + k * 4
            break
    if len_addr is None:
        # 尝试已经 patch 过的情况（长度已经是 #11）
        for k in range(1, 9):
            w = u32(data, ref_foff + k * 4)
            if w == NEW_LEN_INSN:
                print("[提示] 长度参数已 patch 过，跳过")
                return False
        print("[错误] 未找到 mov w1,#29 长度指令")
        return False

    # 4. 检查是否已 patch
    cur_str = data[s_off:s_off + len(NEW_STR)]
    cur_len = u32(data, vaddr2foff(segments, len_addr))
    if cur_str == NEW_STR and cur_len == NEW_LEN_INSN:
        print("[提示] 已补丁过，跳过（幂等）")
        return False

    # 5. 写补丁
    print(f"字符串 @ fileoff {hex(s_off)}: {data[s_off:s_off+len(OLD_STR)].decode()}")
    print(f"长度指令 @ vaddr {hex(len_addr)}: {hex(cur_len)}")
    data[s_off:s_off + len(OLD_STR)] = NEW_STR + b'\x00' + b'\x00' * (len(OLD_STR) - len(NEW_STR) - 1)
    data[vaddr2foff(segments, len_addr):vaddr2foff(segments, len_addr) + 4] = struct.pack('<I', NEW_LEN_INSN)
    print(f"  -> 字符串: {data[s_off:s_off+len(NEW_STR)+1].split(chr(0).encode())[0].decode()}")
    print(f"  -> 长度指令: {hex(NEW_LEN_INSN)} (mov w1, #11)")

    with open(path, 'wb') as f:
        f.write(data)
    print(f"✅ 补丁写入完成: {path}")

    # 6. 重新签名该文件
    r = subprocess.run(['codesign', '--force', '--sign', '-', '--timestamp=none', path],
                       capture_output=True, text=True)
    if r.returncode == 0:
        print("重新签名完成")
    else:
        print("签名警告:", r.stderr.strip())
    return True


if __name__ == '__main__':
    if len(sys.argv) < 2:
        print(__doc__)
        sys.exit(1)
    ok = patch_dylib(sys.argv[1])
    sys.exit(0 if ok else 1)
