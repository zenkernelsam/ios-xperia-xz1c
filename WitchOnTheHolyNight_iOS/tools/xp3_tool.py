#!/usr/bin/env python3
"""魔法使之夜 iOS 移植 · XP3 只读解包 / 自校验 / 编码探针工具

作者：Qoder（AI 协作），需求方：ciscohe
变更：初版 —— 为「XP3 技术栈能否移植到 iOS」提供可验证的地基。

为什么需要它（而不是直接用 GARbro / KrkrExtract）
------------------------------------------------
移植前必须先回答两个**只能靠数据本身**回答的问题：

1. **脚本是什么编码？**（GBK / Shift-JIS / UTF-8 / UTF-16）
   这决定了引擎侧要不要做字符集转码。安卓 Kirikiroid2 原生支持 GBK，
   而 krkrsdl2 只吃 Unicode —— 编码不问清楚，后面所有工作量估算都是猜。

2. **中文到底靠什么出字？**（自绘位图字体 .tft / 还是 TTF 回退）
   本作 `image.xp3` 里有 30 个 `.tft`（共 21.9 MiB）与
   `patch.tjs` 里的 `Font.mapPrerenderedFont = function(){}`，
   这是「能进游戏但没字/方框」的最大风险点。

要回答它们就得先解密，而**本作的加密恰好是最好办的一种**：

- XP3 索引本身没加密（只有索引段被 zlib 压过），条目名可直接读出；
- 加密只作用在**解压之后**的明文上（实测：直接 zlib 解压能拿到正确长度
  的密文，所以解密必须在 inflate 之后做）；
- 解密算法不是黑盒 —— `xp3filter.tjs` 就是算法本体（TJS 源码，含
  1024 个 uint32 的 EncryptionControlBlock）；
- 每个条目的密钥明文存在索引的 `adlr` 段里，而它**同时又是明文流的
  adler32**（GARbro 的字段名就叫 `Hash`）。于是自带一个完美判据：
  **解出来的明文跑一遍 adler32，必须等于索引里那个值。**

所以本工具不是「尽力而为」的解包器：它每个文件都能自证对错。
这也意味着后续可以做离线预处理（解密 -> 转码 -> 散文件），
不必让 iOS 引擎去实现 cxdec / TLG / Vorbis。

解密语义来源（两处独立实现互相印证，二者一致）
---------------------------------------------
- 本作自带：`xp3filter.tjs` 的 `cxdec` 类（TJS，游戏运行时真正执行的那份）
- 引用实现：GARbro `ArcFormats/KiriKiri/KiriKiriCx.cs`（C#）
  - `GetBaseOffset(hash) = (hash & mask) + offset`，本作 mask=0x22A、offset=0x2A2
  - 偏移量 `offset` 是**文件明文流内**的位置，不是归档内偏移
  - 位运算全部按 uint32 回绕；`SHR` 是**逻辑**右移（x86 `SHR EAX, CL` 语义）

用法
----
    python3 tools/xp3_tool.py info    '<game>/data.xp3' [--grep 关键字] [--limit N]
    python3 tools/xp3_tool.py verify  '<game>/data.xp3' [--limit N]
    python3 tools/xp3_tool.py extract '<game>/data.xp3' <outdir> [--grep 关键字] [--limit N]
    python3 tools/xp3_tool.py probe   '<game>/data.xp3' scenario\\1-0.ks
    python3 tools/xp3_tool.py entropy '<game>/image.xp3' 筑紫明朝b.tft

`--limit N` 只处理前 N 个条目，用于快速冒烟（数据整体 9000+ 条目、1.04 GiB）。
"""

from __future__ import annotations

import argparse
import os
import re
import struct
import sys
import zlib
from dataclasses import dataclass, field
from typing import Iterable, List, Optional, Tuple

# XP3 归档魔数（11 字节），其后紧跟 u64 索引偏移
XP3_SIGNATURE = b"XP3\r\n \n\x1a\x8bg\x01"

# info 段 flags 的「受保护」位。注意 GARbro 判定为「非 0 即加密」，
# 本作 9000+ 条目实测全部为 0x80000000，因此两种判法等价。
XP3_FLAG_PROTECTED = 0x80000000

# 段标记：XP3 的段名是 4 字节 ASCII，可读性很好，排障时比数字友好
SEC_FILE = b"File"
SEC_INFO = b"info"
SEC_SEGM = b"segm"
SEC_ADLR = b"adlr"


# ---------------------------------------------------------------------------
# cxdec：本作 XP3 加密滤镜的等价实现
# ---------------------------------------------------------------------------
class CxDec:
    """`xp3filter.tjs` 里 `cxdec` 类的等价实现。

    该滤镜本身是「按 hash 生成随机指令序列 + 解释执行」来派生密钥，
    结构上等价于一段混淆过的密钥扩展算法，并非真正加密强度：
    密钥明文就在索引里（`adlr` 段）。

    实现要点（照抄 TJS 的求值顺序，PRNG 状态必须逐步对齐，差一步后面全错）：
    - 程序按 `seed = hash & 0x7F` 缓存到 128 个槽位；
    - 每个槽位只在**第一次**用到时生成，且 5 级 stage 重试之间**不重置** PRNG；
    - `xcode_push` 在超限时已经加过长度计数（副作用保留），必须照搬。
    """

    # TJS 侧的指令编号（对应一段真实的 x86 代码片段）
    OP_MOV_VAL = 0
    OP_MOV_REG = 1
    OP_NOT = 2
    OP_NEG = 3
    OP_INC = 4
    OP_DEC = 5
    OP_ADD_VAL = 6
    OP_SUB_VAL = 7
    OP_XOR_VAL = 8
    OP_ADD_REG = 9
    OP_SUB_REG = 10
    OP_PUSH = 11
    OP_POP = 12
    OP_SHR_REG = 13
    OP_SHL_REG = 14
    OP_IMUL_REG = 15
    OP_LOAD_ARG = 16
    OP_INTERLACE = 79
    OP_TABLE_ECB = 80

    LENGTH_LIMIT = 128

    def __init__(self, control_block: List[int], mask: int = 0x22A, offset: int = 0x2A2):
        if len(control_block) != 0x400:
            raise ValueError(f"EncryptionControlBlock 长度应为 1024，实际 {len(control_block)}")
        self.ecb = control_block
        self.mask = mask
        self.base_offset = offset
        self._programs: List[Optional[list]] = [None] * 0x80
        self._seed = 0

    # -- 随机数：1103515245/12345 的 LCG，再做一次 xor 折叠（TJS 原样） ------
    def _rand(self) -> int:
        seed = self._seed
        self._seed = (1103515245 * seed + 12345) & 0xFFFFFFFF
        return (self._seed ^ ((seed << 16) & 0xFFFFFFFF) ^ (seed >> 16)) & 0xFFFFFFFF

    # -- 指令生成 ----------------------------------------------------------
    def _push(self, prog: list, size: int, inst: tuple) -> bool:
        prog[0] += size
        if prog[0] > self.LENGTH_LIMIT:
            return False
        prog.append(inst)
        return True

    def _first_stage(self, prog: list) -> bool:
        which = self._rand() % 3
        if which == 2:
            # 对应 GARbro EmitProlog 的 case 2：
            #   MOV EAX, (Random() & 0x3ff) / MOV EAX, EncryptionControlBlock[EAX]
            # 但那两步被 TJS 作者折叠成**一条带立即数的 MOV_VAL**（立即数就是表值）。
            #
            # 修正记录：最初这里错写成推入 OP_TABLE_ECB 并带立即数，于是解释器
            # 会拿着「表值」再查一次表。表现为：只有程序里含 TABLE_ECB 的槽位解错，
            # 不含它的槽位全对（实测 91/380 vs 全中）—— 这种错法正是
            # 「ADC 用可自校验数据当判据」才抓得出来的。
            prog[0] += 7
            if prog[0] > self.LENGTH_LIMIT:
                return False
            return self._push(prog, 4, (self.OP_MOV_VAL, self.ecb[self._rand() & 0x3FF]))
        if which == 1:
            prog[0] += 1
            if prog[0] > self.LENGTH_LIMIT:
                return False
            return self._push(prog, 4, (self.OP_MOV_VAL, self._rand()))
        return self._push(prog, 2, (self.OP_LOAD_ARG,))

    def _stage0(self, prog: list, stage: int) -> bool:
        if stage == 1:
            return self._first_stage(prog)
        stage -= 1

        if self._rand() & 1:
            if not self._stage1(prog, stage):
                return False
        else:
            if not self._stage0(prog, stage):
                return False

        which = self._rand() & 7
        if which == 4:
            return self._push(prog, 2, (self.OP_NOT,))
        if which == 7:
            return self._push(prog, 2, (self.OP_NEG,))
        if which == 5:
            return self._push(prog, 1, (self.OP_INC,))
        if which == 3:
            return self._push(prog, 1, (self.OP_DEC,))
        if which == 2:
            return self._push(prog, 21, (self.OP_INTERLACE,))
        if which == 1:
            prog[0] += 1
            if prog[0] > self.LENGTH_LIMIT:
                return False
            return self._push(prog, 4, (self.OP_XOR_VAL, self._rand()))
        if which == 0:
            # 注意顺序：先取随机数决定加/减，再累加长度并检查，最后才取立即数。
            # 与 TJS 里 `if (xcode_rand() & 1) { if(++xcode[0] > 128) ... }` 对齐。
            use_add = self._rand() & 1
            prog[0] += 1
            if prog[0] > self.LENGTH_LIMIT:
                return False
            op = self.OP_ADD_VAL if use_add else self.OP_SUB_VAL
            return self._push(prog, 4, (op, self._rand()))
        if which == 6:
            return self._push(prog, 13, (self.OP_TABLE_ECB,))
        return True

    def _stage1(self, prog: list, stage: int) -> bool:
        if stage == 1:
            return self._first_stage(prog)
        stage -= 1

        if not self._push(prog, 1, (self.OP_PUSH,)):  # PUSH EBX
            return False
        if self._rand() & 1:
            if not self._stage1(prog, stage):
                return False
        else:
            if not self._stage0(prog, stage):
                return False

        if not self._push(prog, 2, (self.OP_MOV_REG,)):  # MOV EBX, EAX
            return False
        if self._rand() & 1:
            if not self._stage1(prog, stage):
                return False
        else:
            if not self._stage0(prog, stage):
                return False

        which = self._rand() % 6
        if which == 1:
            if not self._push(prog, 2, (self.OP_ADD_REG,)):
                return False
        elif which == 4:
            if not self._push(prog, 2, (self.OP_SUB_REG,)):
                return False
        elif which == 0:
            if not self._push(prog, 2, (self.OP_NEG,)) or not self._push(prog, 2, (self.OP_ADD_REG,)):
                return False
        elif which == 3:
            if not self._push(prog, 3, (self.OP_IMUL_REG,)):
                return False
        elif which == 2:
            if not self._push(prog, 9, (self.OP_SHL_REG,)):
                return False
        elif which == 5:
            if not self._push(prog, 9, (self.OP_SHR_REG,)):
                return False

        if not self._push(prog, 1, (self.OP_POP,)):  # POP EBX
            return False
        return True

    def _build(self, seed: int) -> list:
        self._seed = seed & 0xFFFFFFFF
        prog: list = [9]  # prog[0] 是长度累加器（TJS 的 xcode[0] = 5 + 4）
        for stage in (5, 4, 3, 2, 1):
            prog = [9]
            if self._stage1(prog, stage) and prog[0] + 5 + 1 <= self.LENGTH_LIMIT:
                return prog
        return prog  # 与 TJS 一致：即使最后一级没通过也返回它

    def _execute(self, prog: list, arg: int) -> int:
        reg = 0
        reg2 = 0
        stack: List[int] = []
        for inst in prog[1:]:
            op = inst[0]
            if op == self.OP_MOV_VAL:
                reg = inst[1]
            elif op == self.OP_LOAD_ARG:
                reg = arg
            elif op == self.OP_MOV_REG:
                reg2 = reg
            elif op == self.OP_NOT:
                reg = (~reg) & 0xFFFFFFFF
            elif op == self.OP_NEG:
                reg = (-reg) & 0xFFFFFFFF
            elif op == self.OP_INC:
                reg = (reg + 1) & 0xFFFFFFFF
            elif op == self.OP_DEC:
                reg = (reg - 1) & 0xFFFFFFFF
            elif op == self.OP_ADD_VAL:
                reg = (reg + inst[1]) & 0xFFFFFFFF
            elif op == self.OP_SUB_VAL:
                reg = (reg - inst[1]) & 0xFFFFFFFF
            elif op == self.OP_XOR_VAL:
                reg = (reg ^ inst[1]) & 0xFFFFFFFF
            elif op == self.OP_ADD_REG:
                reg = (reg + reg2) & 0xFFFFFFFF
            elif op == self.OP_SUB_REG:
                reg = (reg - reg2) & 0xFFFFFFFF
            elif op == self.OP_PUSH:
                stack.append(reg2)
            elif op == self.OP_POP:
                reg2 = stack.pop()
            elif op == self.OP_SHR_REG:
                reg = (reg >> (reg2 & 0xF)) & 0xFFFFFFFF  # 逻辑右移（x86 SHR 语义）
            elif op == self.OP_SHL_REG:
                reg = (reg << (reg2 & 0xF)) & 0xFFFFFFFF
            elif op == self.OP_IMUL_REG:
                reg = (reg * reg2) & 0xFFFFFFFF
            elif op == self.OP_TABLE_ECB:
                # 仅来自 stage0 的 case 6（GARbro 的 EvenBranch case 4：
                # AND EAX,0x3ff + MOV EAX,[ECB+EAX*4]），不带立即数。
                reg = self.ecb[reg & 0x3FF]
            elif op == self.OP_INTERLACE:
                reg = (((reg & 0xAAAAAAAA) >> 1) | ((reg & 0x55555555) << 1)) & 0xFFFFFFFF
            else:
                raise ValueError(f"未知指令 {op}")
        return reg & 0xFFFFFFFF

    def _execute_xcode(self, key: int) -> Tuple[int, int]:
        slot = key & 0x7F
        if self._programs[slot] is None:
            self._programs[slot] = self._build(slot)
        prog = self._programs[slot]
        rest = key >> 7
        return (self._execute(prog, rest), self._execute(prog, (rest ^ 0xFFFFFFFF) & 0xFFFFFFFF))

    def _decode(self, key: int, offset: int, buf: bytearray, pos: int, count: int) -> None:
        ret1, ret2 = self._execute_xcode(key)
        key1 = ret2 >> 16
        key2 = ret2 & 0xFFFF
        key3 = ret1 & 0xFF
        if key1 == key2:
            key2 += 1
        if key3 == 0:
            key3 = 1
        if offset <= key2 < offset + count:
            buf[pos + key2 - offset] ^= (ret1 >> 16) & 0xFF
        if offset <= key1 < offset + count:
            buf[pos + key1 - offset] ^= (ret1 >> 8) & 0xFF
        for i in range(count):
            buf[pos + i] ^= key3

    def decrypt(self, key: int, offset: int, buf: bytearray, pos: int = 0, count: Optional[int] = None) -> None:
        """就地对 `buf[pos:pos+count]` 解密。

        `offset` 是该缓冲在**文件明文流**中的位置。跨段（多 segment）条目要
        把前面各段的长度累加进来，否则边界处的 1~2 个字节会漏改。
        """
        if count is None:
            count = len(buf) - pos
        boundary = (key & self.mask) + self.base_offset
        if offset < boundary:
            head = min(boundary - offset, count)
            self._decode(key, offset, buf, pos, head)
            offset += head
            pos += head
            count -= head
        if count > 0:
            self._decode((key >> 16) ^ key, offset, buf, pos, count)


def load_control_block(filter_tjs_path: str) -> List[int]:
    """从本作自带的 `xp3filter.tjs` 里读 EncryptionControlBlock。

    刻意不硬编码这 1024 个字：从游戏自带的滤镜里解析，才保证与运行时一致；
    换一个汉化组/换一版滤镜也能直接用。
    """
    with open(filter_tjs_path, "r", encoding="utf-8", errors="replace") as fp:
        text = fp.read()
    m = re.search(r"var\s+tempBlock\s*=\s*\[(.*?)\];", text, re.S)
    if not m:
        raise ValueError(f"{filter_tjs_path} 里找不到 tempBlock 数组")
    values = [int(t, 16) for t in re.findall(r"0x([0-9A-Fa-f]{2})", m.group(1))]
    if len(values) < 4096:
        raise ValueError(f"tempBlock 只有 {len(values)} 字节，期望 4096")
    values = values[:4096]
    return [struct.unpack_from("<I", bytes(values), i * 4)[0] for i in range(0x400)]


# ---------------------------------------------------------------------------
# XP3 归档读取
# ---------------------------------------------------------------------------
@dataclass
class Segment:
    compressed: bool
    offset: int
    size: int          # 段解压后的长度
    packed_size: int   # 段在归档里的长度


@dataclass
class Entry:
    name: str
    encrypted: bool
    size: int          # 解压后总长度
    packed_size: int
    hash: int = 0      # `adlr` 段的值：既是解密密钥，也是明文 adler32
    segments: List[Segment] = field(default_factory=list)


class Xp3Archive:
    def __init__(self, path: str, filter_tjs_path: Optional[str] = None):
        self.path = path
        # 用上下文管理器：测试里会反复打开 8 个归档，不关句柄会刷一堆
        # ResourceWarning，把真正的失败信息淹掉。
        with open(path, "rb") as fp:
            self._raw = fp.read()
        if not self._raw.startswith(XP3_SIGNATURE):
            raise ValueError(f"{path} 不是 XP3 归档（魔数不符）")
        if filter_tjs_path is None:
            filter_tjs_path = os.path.join(os.path.dirname(os.path.abspath(path)), "xp3filter.tjs")
        self.cxdec = CxDec(load_control_block(filter_tjs_path))
        self.entries: List[Entry] = []
        self._parse_index()

    def _parse_index(self) -> None:
        index_offset = struct.unpack_from("<Q", self._raw, 11)[0]
        tail = self._raw[index_offset:]
        # 索引段：File 头 + zlib 数据。实测索引段前 17 字节是头部，
        # 之后紧跟 zlib 流（0x78 0xDA），因此直接按 zlib 流定位最稳。
        m = re.search(rb"\x78[\x01\x5E\x9C\xDA]", tail)
        if not m:
            raise ValueError("索引段找不到 zlib 流")
        index = zlib.decompressobj().decompress(tail[m.start():])

        pos = 0
        n = len(index)
        while pos + 12 <= n:
            section = index[pos:pos + 4]
            size = struct.unpack_from("<Q", index, pos + 4)[0]
            pos += 12
            if section == SEC_FILE:
                entry = self._parse_file(index[pos:pos + size])
                if entry is not None:
                    self.entries.append(entry)
            pos += size

    def _parse_file(self, blob: bytes) -> Optional[Entry]:
        entry: Optional[Entry] = None
        pos = 0
        n = len(blob)
        while pos + 12 <= n:
            section = blob[pos:pos + 4]
            size = struct.unpack_from("<Q", blob, pos + 4)[0]
            body = blob[pos + 12:pos + 12 + size]
            pos += 12 + size
            if section == SEC_INFO:
                if len(body) < 22:
                    return None
                flags = struct.unpack_from("<I", body, 0)[0]
                entry = Entry(
                    name="",
                    encrypted=(flags & XP3_FLAG_PROTECTED) != 0,
                    size=struct.unpack_from("<Q", body, 4)[0],
                    packed_size=struct.unpack_from("<Q", body, 12)[0],
                )
                name_len = struct.unpack_from("<H", body, 20)[0]
                entry.name = body[22:22 + name_len * 2].decode("utf-16-le", "replace")
            elif section == SEC_SEGM and entry is not None:
                for i in range(size // 0x1C):
                    off = i * 0x1C
                    entry.segments.append(Segment(
                        compressed=struct.unpack_from("<I", body, off)[0] != 0,
                        offset=struct.unpack_from("<Q", body, off + 4)[0],
                        size=struct.unpack_from("<Q", body, off + 12)[0],
                        packed_size=struct.unpack_from("<Q", body, off + 20)[0],
                    ))
            elif section == SEC_ADLR and entry is not None and size == 4:
                entry.hash = struct.unpack_from("<I", body, 0)[0]
        if entry is None or not entry.segments:
            return None
        return entry

    def read_cipher(self, entry: Entry) -> bytes:
        """只解压、不解密。用于定位「解密策略」的行为差异。

        实测依据：所有条目（含 PNG）的段数据都是**合法 zlib 流**，
        说明加密作用在解压后的明文上，且解压这一步无需任何密钥。
        """
        out = bytearray()
        for seg in entry.segments:
            raw = self._raw[seg.offset:seg.offset + seg.packed_size]
            out += zlib.decompress(raw) if seg.compressed else raw
        return bytes(out)

    def read(self, entry: Entry) -> bytes:
        """取回明文。加密条目会自动解密，并顺带校验 adler32。"""
        out = bytearray()
        for seg in entry.segments:
            raw = self._raw[seg.offset:seg.offset + seg.packed_size]
            data = zlib.decompress(raw) if seg.compressed else raw
            if entry.encrypted:
                # 关键：解密作用在**解压后**的明文上（GARbro 也在 ZLibStream 之后套滤镜）
                buf = bytearray(data)
                self.cxdec.decrypt(entry.hash, len(out), buf, 0, len(buf))
                data = bytes(buf)
            out += data
        return bytes(out)

    def checksum_ok(self, entry: Entry, plain: bytes) -> bool:
        return (zlib.adler32(plain) & 0xFFFFFFFF) == entry.hash

    def find(self, pattern: str) -> List[Entry]:
        needle = pattern.lower()
        return [e for e in self.entries if needle in e.name.lower()]


# ---------------------------------------------------------------------------
# 编码探针：直接回答「中文靠什么出字」的第一步
# ---------------------------------------------------------------------------
def probe_encoding(data: bytes, preview: int = 400) -> str:
    """猜测文本编码并给出证据。

    判据不是「能 decode 就算对」（GBK 与 Shift-JIS 经常互不报错），
    而是「报错/替换字符最少 + 非 ASCII 字节密度」，并把候选一起打印出来，
    由人复核 —— 这一步的结论会直接决定引擎侧要不要写转码层。
    """
    lines = [f"字节数: {len(data)}"]
    non_ascii = sum(1 for b in data if b >= 0x80)
    lines.append(f"非 ASCII 字节: {non_ascii} ({non_ascii * 100.0 / max(1, len(data)):.1f}%)")
    for bom, label in ((b"\xff\xfe", "UTF-16LE(BOM)"), (b"\xfe\xff", "UTF-16BE(BOM)"), (b"\xef\xbb\xbf", "UTF-8(BOM)")):
        if data.startswith(bom):
            lines.append(f"命中 BOM: {label}")
    if data[:2] == b"\xff\xfe":
        text = data.decode("utf-16-le", "replace")
        lines.append("→ 判定：UTF-16LE（本作 patch.tjs 就是这种）")
        lines.append("样例:\n" + text[:preview])
        return "\n".join(lines)

    scores = []
    for codec in ("utf-8", "shift_jis", "gbk", "big5", "euc-jp"):
        try:
            text = data.decode(codec)
            bad = text.count("\ufffd")
            scores.append((bad, codec, text))
        except UnicodeDecodeError as exc:
            bad = data.count(b"\xef\xbf\xbd") + (len(data) - exc.start)
            scores.append((bad, codec, None))
    scores.sort(key=lambda x: x[0])
    lines.append("候选（错误字节越少越好）: " + ", ".join(f"{c}={b}" for b, c, _ in scores))
    best_bad, best_codec, best_text = scores[0]
    lines.append(f"→ 最可能: {best_codec}")
    if best_text:
        lines.append("样例:\n" + best_text[:preview])
    return "\n".join(lines)


# ---------------------------------------------------------------------------
# CLI
# ---------------------------------------------------------------------------
def cmd_info(args) -> int:
    arc = Xp3Archive(args.archive, args.filter)
    items = arc.find(args.grep) if args.grep else arc.entries
    if args.limit:
        items = items[:args.limit]
    print(f"归档 {args.archive}")
    print(f"条目总数 {len(arc.entries)}（本次列出 {len(items)}）")
    for e in items:
        flags = []
        if e.encrypted:
            flags.append("enc")
        if any(s.compressed for s in e.segments):
            flags.append("zlib")
        if len(e.segments) > 1:
            flags.append(f"segs={len(e.segments)}")
        print(f"  {e.size:>10}  {e.hash:08X}  {','.join(flags):<18} {e.name}")
    return 0


def cmd_verify(args) -> int:
    """逐个条目解密并校验 adler32 —— 解密正确性的硬证据。"""
    arc = Xp3Archive(args.archive, args.filter)
    items = arc.entries[:args.limit] if args.limit else arc.entries
    ok = bad = empty = 0
    failures: List[str] = []
    for e in items:
        try:
            plain = arc.read(e)
        except Exception as exc:  # noqa: BLE001 - 这里就是要看到任何异常
            bad += 1
            failures.append(f"{e.name}: 异常 {exc!r}")
            continue
        if len(plain) != e.size:
            bad += 1
            failures.append(f"{e.name}: 长度 {len(plain)} != 索引 {e.size}")
            continue
        if not e.encrypted:
            empty += 1
            continue
        if arc.checksum_ok(e, plain):
            ok += 1
        else:
            bad += 1
            failures.append(
                f"{e.name}: adler32 {zlib.adler32(plain) & 0xFFFFFFFF:08X} != 索引 {e.hash:08X}")
    print(f"校验 {len(items)} 条：通过 {ok}，失败 {bad}，未加密 {empty}")
    for line in failures[:20]:
        print("  失败 " + line)
    return 0 if bad == 0 else 1


def cmd_extract(args) -> int:
    arc = Xp3Archive(args.archive, args.filter)
    items = arc.find(args.grep) if args.grep else arc.entries
    if args.limit:
        items = items[:args.limit]
    os.makedirs(args.outdir, exist_ok=True)
    ok = bad = 0
    for e in items:
        plain = arc.read(e)
        if e.encrypted and not arc.checksum_ok(e, plain):
            bad += 1
            print(f"  跳过（校验失败） {e.name}")
            continue
        rel = e.name.replace("\\", "/").lstrip("/")
        dst = os.path.join(args.outdir, rel)
        os.makedirs(os.path.dirname(dst) or args.outdir, exist_ok=True)
        with open(dst, "wb") as fp:
            fp.write(plain)
        ok += 1
    print(f"导出 {ok} 个文件到 {args.outdir}（校验失败跳过 {bad}）")
    return 0


# 已知文件头 → 真实格式。刻意按**内容**判定而不是扩展名：
# 本作的 "高压" 重打包把大量 .png 换成了 WebP（扩展名没改），
# 只看扩展名会得到一个完全错误的「引擎需支持 PNG」的结论。
MAGIC_TABLE: Tuple[Tuple[bytes, str], ...] = (
    (b"\x89PNG\r\n\x1a\n", "PNG"),
    (b"RIFF", "RIFF(WebP/WAV/AVI)"),
    (b"\xff\xd8\xff", "JPEG"),
    (b"BM", "BMP"),
    (b"TLG0.0\x00", "TLG0.0(容器)"),
    (b"TLG5.0\x00", "TLG5"),
    (b"TLG6.0\x00", "TLG6"),
    (b"OggS", "Ogg"),
    (b"TVP pre-rendered font", "TVP 预渲染位图字体(.tft)"),
    (b"\xff\xfe", "UTF-16LE 文本(BOM)"),
    (b"\xef\xbb\xbf", "UTF-8 文本(BOM)"),
    (b"\x78\x9c", "zlib 流(双层压缩?)"),
    (b"\x78\xda", "zlib 流(双层压缩?)"),
    (b"@", "KAG 脚本(@ 指令)"),
    (b";", "KAG 脚本(; 注释)"),
    (b"//", "TJS/脚本(// 注释)"),
)


def sniff(data: bytes) -> str:
    """根据头部字节判定真实格式（RIFF 会细分到 WEBP/WAVE）。"""
    for magic, label in MAGIC_TABLE:
        if data.startswith(magic):
            if magic == b"RIFF" and len(data) >= 12:
                fourcc = data[8:12]
                if fourcc == b"WEBP":
                    return f"WebP({data[12:16].decode('ascii', 'replace').strip()})"
                if fourcc == b"WAVE":
                    return "WAV"
                if fourcc == b"AVI ":
                    return "AVI"
            return label
    return "未知(" + data[:8].hex() + ")"


def cmd_tft(args) -> int:
    """解析 `.tft`（TVP 预渲染位图字体）并统计**字形覆盖**。

    为什么这个统计能定案：中文"能不能出字"取决于 `.tft` 里到底有没有中文字形。
    格式来自引擎自身解析器（`cpp/core/visual/PrerenderedFont.cpp`）：

        [0:22]  签名 "TVP pre-rendered font\\x1a"
        [22]    Version（0 或 1）
        [23]    必须为 2（表示 16 位 Unicode）
        [24]    u32 IndexCount（字形个数）
        [28]    u32 → ChIndex（IndexCount 个 UTF-16 码元，**已排序**，二分查找用）
        [32]    u32 → Index（IndexCount × 20 字节的字形条目）

    所以只要读 ChIndex，就能看出它覆盖了哪些 Unicode 区间 —— 
    包含 CJK 统一表意文字（含中文常用字）还是只有日文假名/汉字。
    """
    import collections

    # 取自本作实际剧本里的中文句子（scenario\1-0.ks）：
    # 「成为这孩子的影子，是在8年前的冬天。」「静谧清晨」「发生的事情」
    SAMPLE_CN = "成为这孩子的影是在年前的冬天静谧清发事情"
    arc = Xp3Archive(args.archive, args.filter)
    matches = arc.find(args.name)
    if not matches:
        print(f"找不到条目：{args.name}")
        return 1
    for entry in matches[:args.limit or 1]:
        data = arc.read(entry)
        if data[:22] != b"TVP pre-rendered font\x1a":
            print(f"{entry.name}: 不是 .tft（头部 {data[:22]!r}）")
            continue
        version, bits = data[22], data[23]
        count = struct.unpack_from("<I", data, 24)[0]
        ch_off = struct.unpack_from("<I", data, 28)[0]
        idx_off = struct.unpack_from("<I", data, 32)[0]
        if count == 0 or ch_off + count * 2 > len(data):
            print(f"{entry.name}: 索引异常（count={count} ch_off={ch_off}）")
            continue
        chars = struct.unpack_from(f"<{count}H", data, ch_off)
        aset = set(chars)
        blocks = (
            (0x0020, 0x007E, "ASCII"),
            (0x3000, 0x303F, "CJK 标点"),
            (0x3040, 0x309F, "平假名"),
            (0x30A0, 0x30FF, "片假名"),
            (0x4E00, 0x9FFF, "CJK 统一表意"),
            (0x3400, 0x4DBF, "CJK 扩展 A"),
            (0xFF00, 0xFFEF, "半角/全角形式"),
        )
        print(f"=== {entry.name} ===")
        print(f"  版本 {version}  位宽标志 {bits}  字形数 {count}  "
              f"ChIndex@{ch_off}  Index@{idx_off}  文件 {len(data)} 字节")
        print(f"  码位范围 U+{min(chars):04X} .. U+{max(chars):04X}  "
              f"（去重 {len(aset)}）")
        for lo, hi, label in blocks:
            n = sum(1 for c in chars if lo <= c <= hi)
            if n:
                print(f"    {label:<14} {n}")
        hit = [c for c in SAMPLE_CN if ord(c) in aset]
        miss = [c for c in SAMPLE_CN if ord(c) not in aset]
        print(f"  本作中文样本 {len(SAMPLE_CN)} 字：命中 {len(hit)}（{''.join(hit)}）"
              f"  缺失 {len(miss)}（{''.join(miss)}）")
        if not miss:
            print("  → 结论：该 .tft **包含中文字形**，中文靠它直接渲染（无需字体回退）")
        else:
            print("  → 结论：样本字有缺失，需配合字体回退或另有其他 .tft 补位")
    return 0


def cmd_census(args) -> int:
    """按**真实文件头**统计每个归档的内容构成。

    这是引擎兼容性矩阵的事实依据：报告里写的「需要支持哪几种解码器」，
    应该直接来自这张表，而不是来自扩展名。
    """
    import collections

    for path in args.archives:
        arc = Xp3Archive(path, args.filter)
        items = arc.entries[:args.limit] if args.limit else arc.entries
        hist = collections.Counter()
        by_ext = collections.defaultdict(collections.Counter)
        for e in items:
            cipher = arc.read_cipher(e)
            # 只需前 64 字节：offset=0 的那一段一定用第一把密钥，
            # 且 key1/key2 的额外修正与调用长度无关（只取决于是否落在区间内）。
            head = bytearray(cipher[:64])
            if e.encrypted:
                arc.cxdec.decrypt(e.hash, 0, head, 0, len(head))
            fmt = sniff(bytes(head))
            hist[fmt] += 1
            by_ext[os.path.splitext(e.name)[1].lower()][fmt] += 1
        print(f"=== {path}  条目 {len(items)} ===")
        for fmt, cnt in hist.most_common():
            print(f"  {fmt:<30} {cnt}")
        # 扩展名与真实格式不符的，单独点出来（移植时的隐型地雷）
        for ext, counter in sorted(by_ext.items()):
            if len(counter) > 1:
                detail = ", ".join(f"{k}×{v}" for k, v in counter.most_common())
                print(f"  [!] 扩展名 {ext or '(无)'} 混杂多种格式: {detail}")
    return 0


def cmd_keyinfo(args) -> int:
    """用**已知明文头**反推密钥流，把「密钥派生错在哪一步」钉死。

    原理：cxdec 的解码本质上是一串「整个缓冲 XOR key3」+「两个位置各多 XOR
    一个字节」。所以只要知道明文开头的几个字节（PNG 就是铁固定的
    `89 50 4E 47 0D 0A 1A 0A`），就能反推出真实密钥流：

        密钥流[i] = 密文[i] XOR 已知明文[i]

    意义在于：adler32 只能告诉你「整个文件不对」，而这里能告诉你
    「第一把密钥的 key3 就已经不对」还是「开头对、到 boundary 之后才错」——
    两者的排查方向完全不同。
    """
    arc = Xp3Archive(args.archive, args.filter)
    matches = arc.find(args.name)
    if not matches:
        print(f"找不到条目：{args.name}")
        return 1
    entry = matches[0]
    cipher = arc.read_cipher(entry)
    key = entry.hash
    cx = arc.cxdec
    boundary = (key & cx.mask) + cx.base_offset
    alt = ((key >> 16) ^ key) & 0xFFFFFFFF

    print(f"条目 {entry.name}  密文长度 {len(cipher)}  key={key:08X}  boundary={boundary}")
    print(f"  cipher[0:24] = {cipher[:24].hex(' ')}")
    for label, k in (("key ", key), ("alt ", alt)):
        ret1, ret2 = cx._execute_xcode(k)
        print(f"  {label} slot={k & 0x7F:3d} arg={k >> 7:08X} → ret1={ret1:08X} ret2={ret2:08X} "
              f"key1={ret2 >> 16:5d} key2={ret2 & 0xFFFF:5d} key3={ret1 & 0xFF:02X}")

    if not args.assume_hex:
        return 0
    plain = bytes.fromhex(args.assume_hex)
    ks = bytes(c ^ p for c, p in zip(cipher, plain))
    print(f"\n假定明文头 {args.assume_hex}（{len(plain)} 字节）")
    print(f"  反推密钥流 = {ks.hex(' ')}")
    uniq = sorted(set(ks))
    print(f"  密钥流去重 {len(uniq)} 个: {[f'{b:02X}' for b in uniq]}")
    if len(uniq) == 1:
        print(f"  → 开头是纯常量 XOR，常量 = {uniq[0]:02X}")
        for label, k in (("key", key), ("alt", alt)):
            ret1, _ = cx._execute_xcode(k)
            mark = "← 与 key3 一致" if (ret1 & 0xFF) == uniq[0] else ""
            print(f"     {label} 的 key3 = {ret1 & 0xFF:02X} {mark}")
    else:
        print("  → 开头非常量：说明前若干个字节内就撞上了 key1/key2 的额外修正，"
              "或假定明文头不对")
    return 0


def cmd_solve(args) -> int:
    """用 adler32 作判据，自动找出**引擎真实采用**的换键策略。

    为什么要这么做：`cxdec_decode` 里有一步「偏移越过 boundary 后用
    (hash>>16)^hash 作为新密钥」，而 boundary 依赖 hash、换键点又依赖
    **调用方给的 offset 粒度**。GARbro 与 TJS 都把逻辑写成「按传入 offset
    判断」，但引擎按块读取时，换键点可能落在块边界而非 boundary 上。

    本命令把候选策略全部试一遍，谁能让 adler32 对上就是谁 —— 
    这一点必须钉死，否则后续所有离线预处理都会产出「差几个字节」的坏文件。
    """
    arc = Xp3Archive(args.archive, args.filter)
    matches = arc.find(args.name)
    if not matches:
        print(f"找不到条目：{args.name}")
        return 1
    entry = matches[0]
    cipher = arc.read_cipher(entry)
    key = entry.hash
    cx = arc.cxdec
    boundary = (key & cx.mask) + cx.base_offset
    alt = ((key >> 16) ^ key) & 0xFFFFFFFF
    print(f"条目 {entry.name}  明文长度 {len(cipher)}  key={key:08X}")
    print(f"boundary=(key & {cx.mask:#X}) + {cx.base_offset:#X} = {boundary}")
    print(f"次密钥 (key>>16)^key = {alt:08X}")

    def run(label: str, mutate) -> bool:
        buf = bytearray(cipher)
        try:
            mutate(buf)
        except Exception as exc:  # noqa: BLE001 - 诊断就是要看到任何异常
            print(f"  {label:<46} 异常 {exc!r}")
            return False
        got = zlib.adler32(bytes(buf)) & 0xFFFFFFFF
        ok = got == key
        print(f"  {label:<46} adler={got:08X} {'← 命中' if ok else ''}")
        return ok

    hits: List[str] = []

    def check(label: str, mutate) -> None:
        if run(label, mutate):
            hits.append(label)

    # S1：当前实现 —— 整块读入，在 boundary 处切键（TJS/GARbro 的字面语义）
    check("整块 + 在 boundary 切键（TJS 字面语义）",
          lambda b: cx.decrypt(key, 0, b, 0, len(b)))
    # S2：整块 + 永不换键
    check("整块 + 全程用 key",
          lambda b: cx._decode(key, 0, b, 0, len(b)))
    # S3：整块 + 全程用次密钥
    check("整块 + 全程用次密钥",
          lambda b: cx._decode(alt, 0, b, 0, len(b)))
    # S4：整块 + 在 boundary 切键，但次段 offset 从 0 重新计数
    check("整块 + 切键且次段 offset 归零",
          lambda b: (cx._decode(key, 0, b, 0, min(boundary, len(b))),
                     cx._decode(alt, 0, b, min(boundary, len(b)), len(b) - min(boundary, len(b)))))

    # S5/S6：按固定块长调用，块内**不**再切键 —— 模拟「引擎按块读、换键点落在块首」
    for chunk in (0x200, 0x400, 0x1000, 0x2000, 0x4000, 0x10000):
        def by_block(b, chunk=chunk):
            off = 0
            while off < len(b):
                n = min(chunk, len(b) - off)
                k = key if off < boundary else alt
                cx._decode(k, off, b, off, n)
                off += n
        check(f"按块读（块长 {chunk:#x}，块内不切键）", by_block)
        check(f"按块读（块长 {chunk:#x}，块内可切键）",
              lambda b, chunk=chunk: [cx.decrypt(key, off, b, off, min(chunk, len(b) - off))
                                      for off in range(0, len(b), chunk)])

    # S7：offset 以「段在归档内的偏移」为基准（而非明文偏移）
    if entry.segments:
        base = entry.segments[0].offset
        check(f"offset 以段归档偏移 {base} 为基准",
              lambda b: cx.decrypt(key, base, b, 0, len(b)))

    if hits:
        print(f"\n命中策略 {len(hits)} 个：")
        for h in hits:
            print("  - " + h)
        return 0
    print("\n没有策略命中 —— 说明问题不在换键粒度，需要回到指令生成环节排查")
    return 1


def cmd_probe(args) -> int:
    arc = Xp3Archive(args.archive, args.filter)
    matches = arc.find(args.name)
    if not matches:
        print(f"找不到条目：{args.name}")
        return 1
    entry = matches[0]
    plain = arc.read(entry)
    print(f"条目 {entry.name}  长度 {len(plain)}  加密 {entry.encrypted}  "
          f"adler32 {'OK' if arc.checksum_ok(entry, plain) else 'MISMATCH'}")
    print(probe_encoding(plain))
    return 0


def cmd_entropy(args) -> int:
    """看某个二进制条目的头几个字节，用于判断它的真实格式（如 .tft/.tlg）。"""
    arc = Xp3Archive(args.archive, args.filter)
    matches = arc.find(args.name)
    if not matches:
        print(f"找不到条目：{args.name}")
        return 1
    for entry in matches[: args.limit or 1]:
        plain = arc.read(entry)
        head = plain[:32]
        printable = "".join(chr(b) if 32 <= b < 127 else "." for b in head)
        print(f"{entry.name}  {len(plain)} 字节  adler32 "
              f"{'OK' if arc.checksum_ok(entry, plain) else 'MISMATCH'}")
        print(f"  head: {head.hex(' ')}")
        print(f"  ascii: {printable}")
    return 0


def main(argv: Optional[Iterable[str]] = None) -> int:
    parser = argparse.ArgumentParser(description="XP3 只读解包/自校验/编码探针")
    parser.add_argument("--filter", help="xp3filter.tjs 路径（默认与归档同目录）")
    sub = parser.add_subparsers(dest="cmd", required=True)

    p = sub.add_parser("info", help="列出条目")
    p.add_argument("archive")
    p.add_argument("--grep")
    p.add_argument("--limit", type=int)
    p.set_defaults(func=cmd_info)

    p = sub.add_parser("verify", help="解密并校验 adler32")
    p.add_argument("archive")
    p.add_argument("--limit", type=int)
    p.set_defaults(func=cmd_verify)

    p = sub.add_parser("extract", help="导出明文")
    p.add_argument("archive")
    p.add_argument("outdir")
    p.add_argument("--grep")
    p.add_argument("--limit", type=int)
    p.set_defaults(func=cmd_extract)

    p = sub.add_parser("tft", help="解析 .tft 预渲染字体并统计字形覆盖（判定中文出字路径）")
    p.add_argument("archive")
    p.add_argument("name")
    p.add_argument("--limit", type=int)
    p.set_defaults(func=cmd_tft)

    p = sub.add_parser("census", help="按真实文件头统计内容构成（引擎兼容性矩阵依据）")
    p.add_argument("archives", nargs="+")
    p.add_argument("--limit", type=int)
    p.set_defaults(func=cmd_census)

    p = sub.add_parser("keyinfo", help="用已知明文头反推密钥流（排障用）")
    p.add_argument("archive")
    p.add_argument("name")
    p.add_argument("--assume-hex", help="已知明文开头的十六进制字节，如 89504E470D0A1A0A")
    p.set_defaults(func=cmd_keyinfo)

    p = sub.add_parser("solve", help="用 adler32 判定引擎真实的换键策略（排障用）")
    p.add_argument("archive")
    p.add_argument("name")
    p.set_defaults(func=cmd_solve)

    p = sub.add_parser("probe", help="取单个文本条目的编码证据")
    p.add_argument("archive")
    p.add_argument("name")
    p.set_defaults(func=cmd_probe)

    p = sub.add_parser("entropy", help="取单个二进制条目的头部字节")
    p.add_argument("archive")
    p.add_argument("name")
    p.add_argument("--limit", type=int)
    p.set_defaults(func=cmd_entropy)

    args = parser.parse_args(argv)
    return args.func(args)


if __name__ == "__main__":
    sys.exit(main())
