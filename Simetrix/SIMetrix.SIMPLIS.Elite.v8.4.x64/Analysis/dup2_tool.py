#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
dup2_tool.py — DUP2 补丁脚本记录工具箱
========================================
用途：SIMetrix/SIMPLIS v8.4 Patch.exe（diablo2oo2's Universal Patcher 定制宿主）
      的补丁记录解析、加解密、S&R 块重建、PE 资源注入与目标扫描。
      供红队授权分析与「新版本 bypass 复现」阶段使用。

子命令:
  info     <patch.exe>                                样本概要 / 资源列表 / 密钥与记录定位
  dump     <patch.exe> [-o outdir]                    导出 RCDATA#1/#2、解密记录、blocks.json
  rebuild  <template.exe> <blocks.json> -o <new.exe>  用新块重建补丁记录并注入资源
  scan     <target_file_or_dir> <blocks.json>         在目标二进制中搜索 S&R 模式（含通配）
  selftest <patch.exe>                                无损验证（加解密/重建/注入 往返一致性）

格式说明（实测于 Patch.exe，2025 逆向确认）:
  RCDATA#1  密钥记录: 首字节=1, 运行时 key = CRC32(整条记录)   [引擎 sub_401000]
  RCDATA#2  指令记录: 首字节=4 => [SEARCH & REPLACE PATCH]      [引擎 sub_4045B6]
    记录头(DEC 字节偏移): +0 u8 type; +6 u32 size; +22 u32 sr_tab_off;
                          +30 u32 flags; +34 ASCIIZ 文件名('*.*' => 运行时弹窗浏览选择)
    块链: [u32 len][u32 maxrep][search:len][mask:len][repl:len][rmask:len] ... [u32 0][u32 0]
  XOR:  从字节 1 起, 按 DWORD 与 key 异或 ((len-1)//4 个 DWORD), 尾部余字节不动 [sub_401B70]
  mask: search.mask==1 => 通配(不比较);  repl.rmask==1 => 保留目标原字节(不写入)
"""
import argparse, hashlib, json, os, re, struct, sys, zlib

RCDATA = 10


# ---------------- 基础 ----------------
def u16(b, o): return struct.unpack_from('<H', b, o)[0]
def u32(b, o): return struct.unpack_from('<I', b, o)[0]
def p32(v): return struct.pack('<I', v)
def align(v, a): return (v + (a - 1)) & ~(a - 1)
def hexs(b): return ' '.join('%02x' % x for x in b)
def bhex(s): return bytes.fromhex(s.replace(' ', ''))


# ---------------- PE ----------------
class PE:
    def __init__(self, data):
        self.data = data
        e = self.e = u32(data, 0x3c)
        if data[e:e + 4] != b'PE\0\0':
            raise ValueError('not a PE file')
        self.nsec = u16(data, e + 6)
        size_opt = u16(data, e + 20)
        self.opt = opt = e + 24
        self.magic = u16(data, opt)
        self.section_align = u32(data, opt + 32)
        self.file_align = u32(data, opt + 36)
        self.size_image = u32(data, opt + 56)
        self.dd_off = opt + (96 if self.magic == 0x10b else 112)
        so = opt + size_opt
        self.sections = []
        for i in range(self.nsec):
            h = so + 40 * i
            name = data[h:h + 8].rstrip(b'\0').decode('latin1')
            vsize, va, rsize, praw = struct.unpack_from('<IIII', data, h + 8)
            self.sections.append(dict(name=name, vsize=vsize, va=va,
                                      rsize=rsize, raw=praw, hdr=h))

    def rva2off(self, rva):
        for s in self.sections:
            if s['va'] <= rva < s['va'] + max(s['vsize'], s['rsize']):
                return s['raw'] + (rva - s['va'])
        raise ValueError('RVA %#x not mapped' % rva)

    def section_of_rva(self, rva):
        for s in self.sections:
            if s['va'] <= rva < s['va'] + max(s['vsize'], s['rsize']):
                return s
        raise ValueError('RVA %#x not mapped' % rva)


# ---------------- 资源解析 ----------------
def walk_res(pe):
    data = pe.data
    rsrc_rva, _ = struct.unpack_from('<II', data, pe.dd_off + 16)
    root = pe.rva2off(rsrc_rva)
    out, stack = [], [(0, [])]
    while stack:
        rel, path = stack.pop()
        o = root + rel
        nnamed, nid = u16(data, o + 12), u16(data, o + 14)
        for i in range(nnamed + nid):
            ent = o + 16 + 8 * i
            nm, off = u32(data, ent), u32(data, ent + 4)
            if nm & 0x80000000:
                no = root + (nm & 0x7fffffff)
                ln = u16(data, no)
                name = data[no + 2:no + 2 + ln * 2].decode('utf-16le')
            else:
                name = nm
            if off & 0x80000000:
                stack.append((off & 0x7fffffff, path + [name]))
            else:
                de = root + off
                rva, size, cp = struct.unpack_from('<III', data, de)
                out.append(dict(path=path + [name], data_rva=rva, size=size,
                                entry_off=de))
    return out


def read_res(pe, ent):
    off = pe.rva2off(ent['data_rva'])
    return pe.data[off:off + ent['size']]


def find_dup2_records(pe):
    recs = {}
    for e in walk_res(pe):
        p = e['path']
        if len(p) >= 2 and p[0] == RCDATA:
            recs[p[1]] = e
    return recs


# ---------------- DUP2 记录加解密 ----------------
def rec_crc_key(record1):
    return zlib.crc32(record1) & 0xffffffff


def xor_rec(buf, key):
    b = bytearray(buf)
    n = ((len(b) - 1) // 4) * 4
    for i in range(n):
        b[1 + i] ^= (key >> (8 * (i % 4))) & 0xff
    return bytes(b)


def parse_sr_blocks(dec):
    off = u32(dec, 22)
    blocks = []
    while True:
        if off + 8 > len(dec):
            raise ValueError('block chain OOB @%#x' % off)
        ln, mx = u32(dec, off), u32(dec, off + 4)
        if ln == 0:
            return blocks, off + 8
        need = 8 + 4 * ln
        if off + need > len(dec):
            raise ValueError('block data OOB @%#x' % off)
        blocks.append(dict(
            off=off, len=ln, maxrep=mx,
            search=hexs(dec[off + 8:off + 8 + ln]),
            mask=hexs(dec[off + 8 + ln:off + 8 + 2 * ln]),
            repl=hexs(dec[off + 8 + 2 * ln:off + 8 + 3 * ln]),
            rmask=hexs(dec[off + 8 + 3 * ln:off + 8 + 4 * ln])))
        off += need


def build_sr_chain(blocks):
    chain = b''
    for b in blocks:
        s, m, r, rm = bhex(b['search']), bhex(b['mask']), bhex(b['repl']), bhex(b['rmask'])
        ln = len(s)
        if not (len(m) == len(r) == len(rm) == ln):
            raise ValueError('block arrays length mismatch')
        chain += p32(ln) + p32(int(b.get('maxrep', 1))) + s + m + r + rm
    return chain + p32(0) + p32(0)


def build_record2(dec_template, blocks):
    sr_off = u32(dec_template, 22)
    out = dec_template[:sr_off] + build_sr_chain(blocks)
    if len(out) < len(dec_template):
        out += b'\0' * (len(dec_template) - len(out))
    return out


# ---------------- PE 资源注入 ----------------
def inject_record(pe, ent, new_bytes):
    """把新记录写回 RCDATA 资源（同尺寸就地覆写；更大则追加到资源段尾部并更新头部尺寸）"""
    data = bytearray(pe.data)
    if len(new_bytes) <= ent['size']:
        off = pe.rva2off(ent['data_rva'])
        data[off:off + ent['size']] = new_bytes + b'\0' * (ent['size'] - len(new_bytes))
        return bytes(data), 'in-place'
    sec = pe.section_of_rva(ent['data_rva'])
    if pe.sections[-1] is not sec or sec['raw'] + sec['rsize'] != len(data):
        raise SystemExit('resource section is not last/at-EOF; manual rebuild required')
    new_off = len(data)
    if new_off % 4:
        pad = 4 - new_off % 4
        data += b'\0' * pad
        new_off += pad
    new_rva = sec['va'] + (new_off - sec['raw'])
    data += new_bytes
    vsize_need = max(sec['vsize'], new_off + len(new_bytes) - sec['raw'])
    raw_need = align(new_off + len(new_bytes) - sec['raw'], pe.file_align)
    struct.pack_into('<I', data, sec['hdr'] + 8, vsize_need)      # VirtualSize
    struct.pack_into('<I', data, sec['hdr'] + 16, raw_need)       # SizeOfRawData
    struct.pack_into('<I', data, pe.dd_off + 16 + 4, vsize_need)  # resource dir size
    new_img = align(sec['va'] + align(vsize_need, pe.section_align), pe.section_align)
    struct.pack_into('<I', data, pe.opt + 56, max(new_img, pe.size_image))
    if len(data) < sec['raw'] + raw_need:
        data += b'\0' * (sec['raw'] + raw_need - len(data))
    struct.pack_into('<II', data, ent['entry_off'], new_rva, len(new_bytes))
    return bytes(data), 'grown'


# ---------------- 模式扫描 ----------------
def build_regex(block):
    s, m = bhex(block['search']), bhex(block['mask'])
    pat = b''.join(b'.' if (i < len(m) and m[i] == 1) else re.escape(s[i:i + 1])
                   for i in range(len(s)))
    return re.compile(pat, re.S)


def scan_bytes(data, blocks):
    out = []
    for b in blocks:
        rx = build_regex(b)
        out.append([mm.start() for mm in rx.finditer(data)])
    return out


# ---------------- 子命令 ----------------
def cmd_info(args):
    data = open(args.exe, 'rb').read()
    pe = PE(data)
    print('file : %s' % args.exe)
    print('size : %d (0x%x)' % (len(data), len(data)))
    print('md5  : %s' % hashlib.md5(data).hexdigest())
    print('sha256: %s' % hashlib.sha256(data).hexdigest())
    print('sections:')
    for s in pe.sections:
        print('  %-8s va=%#08x vsize=%#08x raw=%#06x rsize=%#06x'
              % (s['name'], s['va'], s['vsize'], s['raw'], s['rsize']))
    ents = walk_res(pe)
    print('resources (%d):' % len(ents))
    for e in ents:
        print('  %-16s rva=%#08x size=%#08x' % ('/'.join(str(x) for x in e['path']),
                                                e['data_rva'], e['size']))
    recs = find_dup2_records(pe)
    if 1 in recs and 2 in recs:
        r1 = read_res(pe, recs[1])
        r2 = read_res(pe, recs[2])
        key = rec_crc_key(r1)
        dec = xor_rec(r2, key)
        blocks, end = parse_sr_blocks(dec)
        name = dec[34:].split(b'\0')[0].decode('latin1', 'replace')
        print('DUP2 records: #1 key-record %dB first=%d | #2 instr-record %dB first=%d'
              % (len(r1), r1[0], len(r2), r2[0]))
        print('key(CRC32) = %#010x' % key)
        print('instr: type=%d flags=%#x name=%r blocks=%d chain_end=%#x'
              % (dec[0], u32(dec, 30), name, len(blocks), end))
    else:
        print('no standard DUP2 record pair found')


def cmd_dump(args):
    data = open(args.exe, 'rb').read()
    pe = PE(data)
    recs = find_dup2_records(pe)
    r1 = read_res(pe, recs[1])
    r2 = read_res(pe, recs[2])
    key = rec_crc_key(r1)
    dec = xor_rec(r2, key)
    blocks, end = parse_sr_blocks(dec)
    os.makedirs(args.outdir, exist_ok=True)

    def w(name, b):
        open(os.path.join(args.outdir, name), 'wb').write(b)

    w('rdata1_key.raw.bin', r1)
    w('rdata2_patch.enc.bin', r2)
    w('rdata2_patch.dec.bin', dec)
    name = dec[34:].split(b'\0')[0].decode('latin1', 'replace')
    j = dict(tool='dup2_tool.py',
             source=os.path.abspath(args.exe),
             record1_crc32_key='0x%08x' % key,
             record2=dict(type=dec[0], flags='0x%x' % u32(dec, 30), name=name,
                          sr_off=u32(dec, 22), total_len=len(dec),
                          chain_end=end, blocks=blocks))
    open(os.path.join(args.outdir, 'blocks.json'), 'w',
         encoding='utf-8').write(json.dumps(j, indent=2, ensure_ascii=False))
    print('key = %#010x  blocks = %d  outdir = %s' % (key, len(blocks), args.outdir))
    for i, b in enumerate(blocks):
        wilds = [k for k, v in enumerate(bhex(b['mask'])) if v == 1]
        print('  BLOCK %d: len=%d maxrep=%#x wildcard_pos=%s' % (i, b['len'], b['maxrep'], wilds))


def cmd_rebuild(args):
    data = open(args.template, 'rb').read()
    pe = PE(data)
    recs = find_dup2_records(pe)
    r1 = read_res(pe, recs[1])
    r2 = read_res(pe, recs[2])
    key = rec_crc_key(r1)
    dec = xor_rec(r2, key)
    j = json.load(open(args.json, encoding='utf-8'))
    blocks = j['record2']['blocks']
    new_dec = build_record2(dec, blocks)
    new_enc = xor_rec(new_dec, key)
    newdata, mode = inject_record(pe, recs[2], new_enc)
    open(args.out, 'wb').write(newdata)
    nd = open(args.out, 'rb').read()
    vpe = PE(nd)
    vrecs = find_dup2_records(vpe)
    vdec = xor_rec(read_res(vpe, vrecs[2]), rec_crc_key(read_res(vpe, vrecs[1])))
    ok = vdec == new_dec
    print('rebuild: %s (mode=%s, res %d -> %d, verify=%s)'
          % (args.out, mode, len(r2), len(new_enc), 'PASS' if ok else 'FAIL'))
    if not ok:
        sys.exit(2)


def cmd_scan(args):
    j = json.load(open(args.json, encoding='utf-8'))
    blocks = j['record2']['blocks']
    targets = []
    if os.path.isdir(args.target):
        for root, _, files in os.walk(args.target):
            for f in files:
                if f.lower().endswith(('.exe', '.dll')):
                    targets.append(os.path.join(root, f))
    else:
        targets.append(args.target)
    for t in targets:
        data = open(t, 'rb').read()
        try:
            pe = PE(data)
            ispe = True
        except Exception:
            pe, ispe = None, False
        hits = scan_bytes(data, blocks)
        total = sum(len(h) for h in hits)
        print('%s (%d B, %s) hits=%d' % (t, len(data), 'PE' if ispe else 'bin', total))
        for i, hs in enumerate(hits):
            for h in hs:
                rva = ''
                if ispe:
                    for s in pe.sections:
                        if s['raw'] <= h < s['raw'] + s['rsize']:
                            rva = ' RVA=%#x' % (s['va'] + h - s['raw'])
                            break
                print('  BLOCK %d hit @ file=%#x%s' % (i, h, rva))
        if total == 0:
            print('  (no hits: different version or already patched)')


def cmd_selftest(args):
    data = open(args.exe, 'rb').read()
    pe = PE(data)
    recs = find_dup2_records(pe)
    r1 = read_res(pe, recs[1])
    r2 = read_res(pe, recs[2])
    assert r1[0] == 1 and r2[0] == 4, 'record type mismatch'
    key = rec_crc_key(r1)
    print('[1] key = %#010x' % key)
    dec = xor_rec(r2, key)
    assert xor_rec(dec, key) == r2, 'crypto roundtrip failed'
    print('[PASS] XOR roundtrip')
    blocks, end = parse_sr_blocks(dec)
    print('[2] blocks = %d, chain_end = %#x' % (len(blocks), end))
    rebuilt = build_record2(dec, blocks)
    assert rebuilt == dec, 'rebuild identity failed'
    print('[PASS] block chain rebuild byte-identical')
    newdata, mode = inject_record(pe, recs[2], xor_rec(rebuilt, key))
    assert newdata == data, 'same-size injection altered file'
    print('[PASS] same-size injection byte-identical (%s)' % mode)
    ok = True
    for i, b in enumerate(blocks):
        rx = build_regex(b)
        want = b['off'] + 8
        hits = [m.start() for m in rx.finditer(dec)]
        if want not in hits:
            ok = False
            print('[FAIL] BLOCK %d not found at %#x (hits=%s)'
                  % (i, want, [hex(x) for x in hits]))
    assert ok, 'scanner check failed'
    print('[PASS] scanner finds all blocks at expected offsets')
    print('SELFTEST OK')


def main():
    ap = argparse.ArgumentParser(description='DUP2 patch-record toolkit')
    sub = ap.add_subparsers(dest='cmd', required=True)
    p = sub.add_parser('info'); p.add_argument('exe'); p.set_defaults(fn=cmd_info)
    p = sub.add_parser('dump'); p.add_argument('exe')
    p.add_argument('-o', '--outdir', default='dumps'); p.set_defaults(fn=cmd_dump)
    p = sub.add_parser('rebuild'); p.add_argument('template'); p.add_argument('json')
    p.add_argument('-o', '--out', required=True); p.set_defaults(fn=cmd_rebuild)
    p = sub.add_parser('scan'); p.add_argument('target')
    p.add_argument('json'); p.set_defaults(fn=cmd_scan)
    p = sub.add_parser('selftest'); p.add_argument('exe'); p.set_defaults(fn=cmd_selftest)
    args = ap.parse_args()
    args.fn(args)


if __name__ == '__main__':
    main()
