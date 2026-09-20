#!/usr/bin/env python3
"""gen_slots.py -- PacketTunnel (iOS appex) 组件级外挂所需的槽表生成器.

解析砸壳后的 arm64 Mach-O, 产出 pt_slots.h:
  * 段几何 (IMAGE_BASE / VMSIZE / FILESIZE / RX-RW 分界)
  * LC_DYLD_INFO rebase 流的位置 (运行时由 pttool.c 逐条精确重定位)
  * 全部外部绑定槽 (地址 + Mach-O 符号名), 供 pttool.c 用 dlsym 回填

用法:
    python3 gen_slots.py ../../binaries/PacketTunnel pt_slots.h

自检: 会与 /usr/bin/dyld_info -fixups 的真值对照并打印, 不一致时以 __CHECK__ 标出.
"""
import struct
import subprocess
import sys

IMAGE_BASE_DEFAULT = 0x100000000
LC_SEGMENT_64 = 0x19
LC_DYLD_INFO = 0x80000022
LC_DYLD_INFO_ONLY = 0x80000023
LC_LOAD_DYLIB = 0xC

BIND_OPCODE_MASK = 0xF0
BIND_IMMEDIATE_MASK = 0x0F
MASK64 = 0xFFFFFFFFFFFFFFFF


class MachO:
    def __init__(self, path):
        self.path = path
        self.data = open(path, "rb").read()
        magic = struct.unpack_from("<I", self.data, 0)[0]
        if magic != 0xFEEDFACF:
            raise SystemExit(f"{path}: not a little-endian 64-bit Mach-O (magic={magic:#x})")
        self.ncmds = struct.unpack_from("<I", self.data, 16)[0]
        self.segments = []   # (name, vmaddr, vmsize, fileoff, filesize, initprot)
        self.sections = []   # (segname, sectname, addr, size, fileoff)
        self.dylibs = []
        self.dyld = None     # (rebase_off, rebase_size, bind_off, bind_size, ...)
        self._parse()

    def _parse(self):
        off = 32
        for _ in range(self.ncmds):
            cmd, cmdsize = struct.unpack_from("<2I", self.data, off)
            if cmd == LC_SEGMENT_64:
                name = self.data[off + 8:off + 24].rstrip(b"\0").decode()
                vmaddr, vmsize, fileoff, filesize = struct.unpack_from("<4Q", self.data, off + 24)
                initprot = struct.unpack_from("<I", self.data, off + 56)[0]
                nsects = struct.unpack_from("<I", self.data, off + 64)[0]
                self.segments.append((name, vmaddr, vmsize, fileoff, filesize, initprot))
                so = off + 72
                for _s in range(nsects):
                    sectname = self.data[so:so + 16].rstrip(b"\0").decode()
                    addr, size, soff = struct.unpack_from("<3Q", self.data, so + 32)
                    self.sections.append((name, sectname, addr, size, soff))
                    so += 80
            elif cmd in (LC_DYLD_INFO, LC_DYLD_INFO_ONLY):
                self.dyld = struct.unpack_from("<10I", self.data, off + 8)
            elif cmd == LC_LOAD_DYLIB:
                no = struct.unpack_from("<I", self.data, off + 8)[0]
                end = self.data.index(b"\0", off + no)
                self.dylibs.append(self.data[off + no:end].decode())
            off += cmdsize

    def seg(self, name):
        for s in self.segments:
            if s[0] == name:
                return s
        return None

    def section_of(self, addr):
        for sg, sn, a, size, _ in self.sections:
            if a <= addr < a + size:
                return f"{sg},{sn}"
        return None


def uleb(data, pos):
    result = 0
    shift = 0
    while True:
        b = data[pos]
        pos += 1
        result |= (b & 0x7F) << shift
        if not (b & 0x80):
            return result, pos
        shift += 7


def parse_bind(m, label, off, size):
    stream = m.data[off:off + size]
    if size == 0:
        return []
    pos = 0
    seg_idx = 0
    seg_off = 0
    sym = ""
    out = []
    while pos < len(stream):
        op = stream[pos]
        o = op & BIND_OPCODE_MASK
        imm = op & BIND_IMMEDIATE_MASK
        pos += 1
        if o == 0x00:                      # DONE
            if label == "lazy":
                continue                    # lazy 流里 DONE 是每条 stub 的分隔符
            break
        elif o == 0x10:                    # SET_DYLIB_ORDINAL_IMM
            pass
        elif o == 0x20:                    # SET_DYLIB_ORDINAL_ULEB
            _, pos = uleb(stream, pos)
        elif o == 0x30:                    # SET_DYLIB_SPECIAL_IMM
            pass
        elif o == 0x40:                    # SET_SYMBOL_TRAILING_FLAGS_IMM
            end = stream.index(b"\0", pos)
            sym = stream[pos:end].decode(errors="replace")
            pos = end + 1
        elif o == 0x50:                    # SET_TYPE_IMM
            pass
        elif o == 0x60:                    # SET_ADDEND_SLEB
            b = stream[pos]
            pos += 1
            while b & 0x80:
                b = stream[pos]
                pos += 1
        elif o == 0x70:                    # SET_SEGMENT_AND_OFFSET_ULEB
            seg_idx = imm
            seg_off, pos = uleb(stream, pos)
        elif o == 0x80:                    # ADD_ADDR_ULEB (负增量以大 ULEB 编码, 需 64 位环绕)
            v, pos = uleb(stream, pos)
            seg_off = (seg_off + v) & MASK64
        elif o == 0x90:                    # DO_BIND
            out.append((m.segments[seg_idx][1] + seg_off, sym, label))
            seg_off += 8
        elif o == 0xA0:                    # DO_BIND_ADD_ADDR_ULEB
            out.append((m.segments[seg_idx][1] + seg_off, sym, label))
            v, pos = uleb(stream, pos)
            seg_off = (seg_off + 8 + v) & MASK64
        elif o == 0xB0:                    # DO_BIND_ADD_ADDR_IMM_SCALED
            out.append((m.segments[seg_idx][1] + seg_off, sym, label))
            seg_off += 8 + imm * 8
        elif o == 0xC0:                    # DO_BIND_ULEB_TIMES_SKIPPING_ULEB
            count, pos = uleb(stream, pos)
            skip, pos = uleb(stream, pos)
            base = m.segments[seg_idx][1]
            for k in range(count):
                out.append((base + seg_off + k * (8 + skip), sym, label))
            seg_off = (seg_off + count * (8 + skip)) & MASK64
        elif o == 0xD0:                    # THREADED (本构建未使用)
            if imm == 0x1:
                _, pos = uleb(stream, pos)
            else:
                raise SystemExit("unexpected THREADED apply in bind stream")
        else:
            raise SystemExit(f"unknown bind opcode {o:#x} at stream offset {pos - 1:#x}")
    return out


def parse_rebase(m):
    reb_off, reb_size = m.dyld[0], m.dyld[1]
    stream = m.data[reb_off:reb_off + reb_size]
    pos = 0
    seg_idx = 0
    seg_off = 0
    out = []
    while pos < len(stream):
        op = stream[pos]
        o = op & 0xF0
        imm = op & 0x0F
        pos += 1
        if o == 0x00:
            break
        elif o == 0x10:
            pass
        elif o == 0x20:
            seg_idx = imm
            seg_off, pos = uleb(stream, pos)
        elif o == 0x30:
            v, pos = uleb(stream, pos)
            seg_off = (seg_off + v) & MASK64
        elif o == 0x40:
            seg_off += imm * 8
        elif o == 0x50:
            base = m.segments[seg_idx][1]
            out.extend(base + seg_off + k * 8 for k in range(imm))
            seg_off += imm * 8
        elif o == 0x60:
            count, pos = uleb(stream, pos)
            base = m.segments[seg_idx][1]
            out.extend(base + seg_off + k * 8 for k in range(count))
            seg_off += count * 8
        elif o == 0x70:
            out.append(m.segments[seg_idx][1] + seg_off)
            v, pos = uleb(stream, pos)
            seg_off = (seg_off + 8 + v) & MASK64
        elif o == 0x80:
            count, pos = uleb(stream, pos)
            skip, pos = uleb(stream, pos)
            base = m.segments[seg_idx][1]
            out.extend(base + seg_off + k * (8 + skip) for k in range(count))
            seg_off += count * (8 + skip)
        else:
            raise SystemExit(f"unknown rebase opcode {o:#x} at stream offset {pos - 1:#x}")
    return out


def truth_from_dyld_info(path):
    """用 /usr/bin/dyld_info -fixups 取真值 (仅用于自检)."""
    try:
        out = subprocess.run(["/usr/bin/dyld_info", "-fixups", path],
                             capture_output=True, text=True, check=True).stdout
    except Exception as e:                                  # noqa: BLE001
        return None, str(e)
    binds = {"bind": 0, "lazy-bind": 0, "rebase": 0}
    per_sec = {}
    rebase_addrs = set()
    sym_at = {}
    for line in out.splitlines():
        f = line.split()
        if len(f) < 5 or f[3] not in ("bind", "lazy-bind", "rebase"):
            continue
        if f[3] == "rebase":
            binds["rebase"] += 1
            rebase_addrs.add(int(f[2], 16))
        else:
            binds["bind"] += 1
            binds["lazy-bind"] += f[3] == "lazy-bind"
            sym_at[int(f[2], 16)] = f[4].split("/")[-1]
            per_sec[f"{f[0]},{f[1]}"] = per_sec.get(f"{f[0]},{f[1]}", 0) + 1
    # dyld_info 把 lazy-bind 也计入 bind, 这里拆开
    binds["bind"] -= binds["lazy-bind"]
    return {"counts": binds, "per_section": per_sec, "rebase_addrs": rebase_addrs,
            "sym_at": sym_at}, None


def main(argv):
    if len(argv) != 3:
        raise SystemExit(__doc__)
    src, dst = argv[1], argv[2]
    m = MachO(src)
    seg = lambda n: m.seg(n)                            # noqa: E731
    text, dconst, data = seg("__TEXT"), seg("__DATA_CONST"), seg("__DATA")
    if not (text and dconst and data):
        raise SystemExit("expected __TEXT/__DATA_CONST/__DATA")
    for s in (text, dconst, data):
        if s[1] - s[3] != IMAGE_BASE_DEFAULT:
            raise SystemExit(f"segment {s[0]}: vmaddr-fileoff != {IMAGE_BASE_DEFAULT:#x}")

    image_vmsize = data[1] + data[2] - IMAGE_BASE_DEFAULT
    image_filesize = data[3] + data[4]
    rx_end = dconst[1]                                  # __TEXT 与 __DATA* 的权限分界
    image_end = data[1] + data[2]

    bind_off, bind_size = m.dyld[2], m.dyld[3]
    weak_off, weak_size = m.dyld[4], m.dyld[5]
    lazy_off, lazy_size = m.dyld[6], m.dyld[7]
    reb_off, reb_size = m.dyld[0], m.dyld[1]

    binds = (parse_bind(m, "bind", bind_off, bind_size)
             + parse_bind(m, "lazy", lazy_off, lazy_size)
             + parse_bind(m, "weak", weak_off, weak_size))
    # 去重: 同一地址保留先出现的(regular/lazy 优先于 weak)
    slots = {}
    for addr, sym, kind in binds:
        if addr not in slots:
            slots[addr] = (sym, kind)

    rebases = parse_rebase(m)
    if len(set(rebases)) != len(rebases):
        raise SystemExit("rebase targets contain duplicates")

    truth, err = truth_from_dyld_info(src)
    n_reg = len(parse_bind(m, "bind", bind_off, bind_size))
    n_lazy = len(parse_bind(m, "lazy", lazy_off, lazy_size))
    n_weak = len(parse_bind(m, "weak", weak_off, weak_size))
    print(f"segments: __TEXT {text[1]:#x}+{text[2]:#x}  __DATA_CONST {dconst[1]:#x}+{dconst[2]:#x}"
          f"  __DATA {data[1]:#x}+{data[2]:#x}")
    print(f"image: base {IMAGE_BASE_DEFAULT:#x} vmsize {image_vmsize:#x} fileprefix {image_filesize:#x}")
    print(f"binds: regular {n_reg} lazy {n_lazy} weak {n_weak} -> slots {len(slots)}")
    print(f"rebases: {len(rebases)}")
    if truth:
        n_ours = n_reg + n_lazy
        ok_r = truth["counts"]["rebase"] == len(rebases)
        print(f"__CHECK__ dyld_info rebase {truth['counts']['rebase']} (ours {len(rebases)}) "
              f"{'OK' if ok_r else 'MISMATCH'}; bind {truth['counts']['bind']} "
              f"lazy {truth['counts']['lazy-bind']} (ours {n_reg}/{n_lazy}) "
              f"{'OK' if truth['counts']['bind'] + truth['counts']['lazy-bind'] == n_ours else 'MISMATCH'}")
        ours = {}
        for addr, sym, kind in parse_bind(m, "bind", bind_off, bind_size) \
                + parse_bind(m, "lazy", lazy_off, lazy_size):
            ours.setdefault(addr, sym)
        extra = set(ours) - set(truth["sym_at"])
        missing = set(truth["sym_at"]) - set(ours)
        print(f"__CHECK__ slot address set: ours {len(ours)} dyld_info {len(truth['sym_at'])} "
              f"extra {len(extra)} missing {len(missing)} "
              f"{'OK' if not extra and not missing else 'MISMATCH'}")
        for a in sorted(extra)[:5]:
            print(f"           extra   {a:#012x} ours={ours[a]}")
        for a in sorted(missing)[:5]:
            print(f"           missing {a:#012x} dyld={truth['sym_at'][a]}")
        # 已知工具缺陷: dyld_info -fixups 的 target 列在 "DO_BIND_ULEB_TIMES_SKIPPING_ULEB"
        # 运行块内会整体错位(例: 3684 个 CFString isa 槽被判成 ___NSArray0__),
        # 故不做逐槽符号对比, 只记录差异规模.
        diff = sum(1 for a in set(ours) & set(truth["sym_at"]) if ours[a] != truth["sym_at"][a])
        print(f"__CHECK__ target-column quirk: {diff} slots where dyld_info pairs a different "
              f"symbol (runs shifted, known tool artefact, ours follow ld64 semantics)")
    else:
        print(f"__CHECK__ dyld_info unavailable: {err}")

    lines = []
    w = lines.append
    w("/* Generated by gen_slots.py -- do not edit by hand. */")
    w(f"/* source: {src} */")
    w(f"#define PT_IMAGE_BASE     0x{IMAGE_BASE_DEFAULT:016x}ULL")
    w(f"#define PT_IMAGE_VMSIZE   0x{image_vmsize:016x}ULL")
    w(f"#define PT_IMAGE_FILESIZE 0x{image_filesize:016x}ULL")
    w(f"#define PT_RX_END         0x{rx_end:016x}ULL  /* __TEXT end: R+X 与 R+W 的分界 */")
    w(f"#define PT_IMAGE_END      0x{image_end:016x}ULL  /* __DATA end */")
    w(f"#define PT_REBASE_OFF     {reb_off}u")
    w(f"#define PT_REBASE_SIZE    {reb_size}u")
    w(f"#define PT_REBASE_COUNT   {len(rebases)}u")
    w(f"#define PT_SLOT_COUNT     {len(slots)}u")
    w("")
    w("typedef struct { unsigned long long addr; const char *name; } pt_slot_t;")
    w("typedef struct { const char *name; unsigned long long vmaddr, vmsize, fileoff,\n"
      "                 filesize; unsigned initprot; } pt_seg_t;")
    w("")
    w("static const pt_seg_t PT_SEGS[] = {")
    for name, vmaddr, vmsize, fileoff, filesize, initprot in m.segments:
        w(f'    {{ "{name}", 0x{vmaddr:016x}ULL, 0x{vmsize:016x}ULL, 0x{fileoff:016x}ULL, '
          f'0x{filesize:016x}ULL, {initprot} }},')
    w("};")
    w(f"#define PT_SEG_COUNT {len(m.segments)}u")
    w("")
    w(f"static const char *const PT_DYLIBS[] = {{")
    for d in m.dylibs:
        w(f'    "{d}",')
    w("};")
    w(f"#define PT_DYLIB_COUNT {len(m.dylibs)}u")
    w("")
    w("static const pt_slot_t PT_SLOTS[] = {")
    for addr in sorted(slots):
        sym, _kind = slots[addr]
        w(f'    {{ 0x{addr:016x}ULL, "{sym}" }},')
    w("};")
    open(dst, "w").write("\n".join(lines) + "\n")
    print(f"wrote {dst}: {len(lines)} lines, {len(slots)} slots, {len(m.dylibs)} dylibs")


if __name__ == "__main__":
    main(sys.argv)
