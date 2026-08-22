#!/usr/bin/env python3
"""
通用补丁：修复 CEF 框架中 pthread_jit_write_protect_supported_np 检查导致的虚拟机崩溃。
在 Apple 虚拟化框架 VM 中，该函数返回 0，Chromium 的 CHECK 逻辑触发 brk 崩溃。
补丁：将所有 "bl <plt跳板>; cbz w0, ..." 模式中的 bl 替换为 mov w0, #1。

用法: python3 patch_cef_jit.py <Chromium Embedded Framework 路径>
"""
import struct
import sys
import os
import subprocess

MOV_W0_1 = bytes([0x20, 0x00, 0x80, 0x52])  # AArch64: mov w0, #1


def u32(d, i):
    return struct.unpack('<I', d[i:i+4])[0]


def parse_macho(data):
    """解析 Mach-O，返回 (ncmds, symtab, dysymtab, la_symbol_ptr, text_info, stubs_addr)"""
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
    symtab = None
    dysymtab = None
    la_symbol_ptr = None
    text_addr = text_size = text_file_off = None
    stubs_addr = None
    off = 32
    for _ in range(ncmds):
        cmd, cmdsize = struct.unpack('<II', data[off:off+8])
        if cmd == 0x2:  # LC_SYMTAB
            symtab = struct.unpack('<IIII', data[off+8:off+24])
        elif cmd == 0xb:  # LC_DYSYMTAB
            dysymtab = struct.unpack('<20I', data[off+8:off+88])
        elif cmd == 0x19:  # LC_SEGMENT_64
            nsects = struct.unpack('<I', data[off+64:off+68])[0]
            so = off + 72
            for _ in range(nsects):
                sname = data[so:so+16].split(b'\x00')[0].decode()
                addr, size = struct.unpack('<QQ', data[so+32:so+48])
                foff2 = struct.unpack('<I', data[so+48:so+52])[0]
                reserved1 = struct.unpack('<I', data[so+68:so+72])[0]
                if sname == '__text':
                    text_addr, text_size, text_file_off = addr, size, foff2
                elif sname == '__stubs':
                    stubs_addr = addr
                elif sname == '__la_symbol_ptr':
                    la_symbol_ptr = (addr, size, foff2, reserved1)
                so += 80
        off += cmdsize
    return ncmds, symtab, dysymtab, la_symbol_ptr, (text_addr, text_size, text_file_off), stubs_addr


def symbol_name(data, symtab, idx):
    symoff, nsyms, stroff, strsize = symtab
    n_strx = struct.unpack('<I', data[symoff + idx*16:symoff + idx*16 + 4])[0]
    return data[stroff + n_strx:].split(b'\x00')[0].decode()


def find_plt_trampolines(data, text_addr, text_file_off, text_size, target_stubs):
    """在 __text 段扫描 adrp x16,..; add x16,x16,#..; br x16 跳板。

    返回 {跳板地址(vaddr): 目标stub地址(vaddr)}
    注意：PC 必须用虚拟地址(vaddr)计算，不能用文件偏移(fileoff)，
    因为并非所有 Mach-O 的 __TEXT vmaddr 都等于 fileoff。
    """
    trampolines = {}
    end = text_file_off + text_size
    i = text_file_off
    while i + 12 <= end:
        pc = text_addr + (i - text_file_off)  # 转成 vaddr
        w1 = u32(data, i)
        w2 = u32(data, i + 4)
        w3 = u32(data, i + 8)
        # adrp x16: (w & 0x9F00001F) == 0x90000010
        # add  x16, x16, #imm: (w & 0xFFC0001F) == 0x91000010
        # br   x16: 0xD61F0200
        if (w1 & 0x9F00001F) == 0x90000010 and \
           (w2 & 0xFFC0001F) == 0x91000010 and \
           w3 == 0xD61F0200:
            immlo = (w1 >> 29) & 0x3
            immhi = (w1 >> 5) & 0x7FFFF
            imm = (immhi << 2) | immlo
            if imm & 0x100000:
                imm -= 0x200000
            page = (pc & ~0xFFF) + (imm << 12)
            off12 = (w2 >> 10) & 0xFFF
            target = page + off12
            if target in target_stubs:
                trampolines[pc] = target
        i += 4
    return trampolines


def patch_framework(path):
    if not os.path.exists(path):
        print(f"[错误] 文件不存在: {path}")
        return False
    with open(path, 'rb') as f:
        data = bytearray(f.read())

    # 处理 fat binary
    magic = struct.unpack('<I', data[:4])[0]
    if magic == 0xcafebabe:
        print("[错误] 检测到 fat binary（多架构）。")
        print("       本工具暂不支持直接修改 fat binary（会破坏其他架构 slice）。")
        print("       请先用 lipo 提取 arm64 slice 后再补丁：")
        print(f"         lipo '{path}' -thin arm64 -output /tmp/cef_arm64")
        print("       补丁完成后用 lipo -create 合并回原文件。")
        return False

    ncmds, symtab, dysymtab, la_symbol_ptr, text_info, stubs_addr = parse_macho(bytes(data))
    symoff, nsyms, stroff, strsize = symtab
    indirectsymoff = dysymtab[12]
    la_addr, la_size, la_foff, la_reserved1 = la_symbol_ptr
    text_addr, text_size, text_file_off = text_info

    # 找到 _pthread_jit_write_protect_supported_np 对应的 __stubs 地址
    target_stubs = set()
    for indirect_i in range(la_reserved1, la_reserved1 + la_size // 8):
        si = struct.unpack('<I', data[indirectsymoff + indirect_i*4:indirectsymoff + indirect_i*4 + 4])[0]
        name = symbol_name(data, symtab, si)
        if name == '_pthread_jit_write_protect_supported_np':
            stub_index = indirect_i - la_reserved1
            stub_addr = stubs_addr + stub_index * 12
            target_stubs.add(stub_addr)
            print(f"找到导入函数 {name} @ __stubs {hex(stub_addr)}")

    if not target_stubs:
        print("[提示] 此二进制没有该导入函数，无需补丁")
        return False

    # 找 __text 中的 PLT 跳板
    trampolines = find_plt_trampolines(data, text_addr, text_file_off, text_size, target_stubs)
    if not trampolines:
        print("[错误] 未找到 PLT 跳板")
        return False
    for tramp, stub in trampolines.items():
        print(f"找到 PLT 跳板 @ {hex(tramp)} -> {hex(stub)}")

    # 扫描 __text 中的 bl <跳板>; cbz w0 模式并打补丁
    # bl 目标也用 vaddr 计算；写入仍用 fileoff 索引
    patched = 0
    end = text_file_off + text_size
    i = text_file_off
    while i + 8 <= end:
        pc = text_addr + (i - text_file_off)  # vaddr
        w = u32(data, i)
        if (w & 0xFC000000) == 0x94000000:  # BL
            imm26 = w & 0x03FFFFFF
            if imm26 & 0x02000000:
                imm26 -= 0x04000000
            target = pc + (imm26 << 2)
            if target in trampolines:
                nxt = u32(data, i + 4)
                is_cbz_w0 = (nxt & 0xFF00001F) == 0x34000000 and (nxt & 0x1F) == 0
                print(f"  找到调用 @ {hex(pc)} (bl -> {hex(target)}), 后续{'是 cbz w0' if is_cbz_w0 else '非 cbz w0'}")
                if is_cbz_w0:
                    data[i:i+4] = MOV_W0_1
                    print(f"    ✅ 补丁: bl → mov w0, #1 @ {hex(pc)}")
                    patched += 1
        i += 4

    if patched == 0:
        print("[提示] 未找到可补丁的模式（可能已打过补丁）")
        return False

    with open(path, 'wb') as f:
        f.write(data)
    print(f"\n✅ 成功写入 {patched} 处补丁到 {path}")

    # 重新签名所在 framework（仅当路径确实在 framework 内）
    framework_dir = path
    prev = None
    while framework_dir and framework_dir != prev:
        prev = framework_dir
        if os.path.basename(framework_dir) == 'Chromium Embedded Framework.framework':
            break
        framework_dir = os.path.dirname(framework_dir)
    else:
        framework_dir = None
    if framework_dir and os.path.exists(framework_dir):
        print(f"重新签名: {framework_dir}")
        r = subprocess.run(['codesign', '--force', '--sign', '-', '--timestamp=none', framework_dir],
                           capture_output=True, text=True)
        print("签名输出:", r.stdout.strip() if r.stdout else "(无)")
        if r.returncode != 0:
            print("签名 stderr:", r.stderr.strip())
        else:
            print("签名完成")
    else:
        print("[提示] 未定位到 framework 目录，跳过签名（可稍后手动签名）")
    return True


if __name__ == '__main__':
    if len(sys.argv) < 2:
        print(__doc__)
        sys.exit(1)
    ok = patch_framework(sys.argv[1])
    sys.exit(0 if ok else 1)
