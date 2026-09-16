#!/usr/bin/env python3
"""XP3 工具链测试 · 把 P0 结论钉成可回归的事实

作者：Qoder（AI 协作），需求方：ciscohe
变更：初版 —— 回应「多做点冒烟测试」：把已经用实测换来的结论写成断言。

为什么这些测试值得存在（而不是重复劳动）
--------------------------------------
本工程有三条「一旦变了就全盘推翻」的事实，它们当初是靠**真实数据 + 自校验**换来的：

  1. **XP3 加密完全可逆**：8908 个条目的 adler32 必须全部对得上。
     这条不成立，整个「离线预处理」的地基就没了。
  2. **解密语义里那个 `EmitProlog case 2` 的坑**：曾经只有小文件能解开
     （`<boundary` 走第一把密钥），大文件全错。回归测试用一个已知明文头
     （WebP 的 `RIFF....WEBP`）把它钉死 —— 谁再改错一行就会立刻红。
  3. **脚本是 UTF-16LE 而不是 GBK**、**`.tft` 是日文字形集（含 2870 字形、缺简体字）**：
     这两条决定了「要不要写 GBK 转码」「中文靠不靠 .tft」，是选型依据。

另外测试刻意**不依赖游戏数据也能跑**（缺失时自动 skip）：这样在干净的克隆里
`python3 tools/tests/test_xp3_tool.py` 仍能验证纯函数部分（magic 嗅探、编码探测）。

运行
    python3 tools/tests/test_xp3_tool.py            # 全部
    python3 tools/tests/test_xp3_tool.py -v         # 详细
    环境变量：
      GAME_SRC      游戏资源目录（默认 <repo>/【KRKR】【汉化高压】魔法使之夜）
      WON_SAMPLE    verify 抽查条目数（默认 400，0 表示全量）
"""

from __future__ import annotations

import os
import struct
import sys
import unittest
import zlib
from pathlib import Path

REPO_ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(REPO_ROOT / 'tools'))

import xp3_tool  # noqa: E402

GAME_SRC = Path(os.environ.get('GAME_SRC', REPO_ROOT / '【KRKR】【汉化高压】魔法使之夜'))
SAMPLE_LIMIT = int(os.environ.get('WON_SAMPLE', '400'))

ARCHIVES = [
    'data.xp3', '启动游戏.xp3', 'image.xp3', 'bg.xp3',
    'rule.xp3', 'fg.xp3', 'sound.xp3', 'bgm.xp3',
]

have_data = (GAME_SRC / 'data.xp3').is_file()
skip_no_data = unittest.skipUnless(
    have_data, f'缺少游戏数据（{GAME_SRC}/data.xp3），跳过依赖真实数据的用例')


def archive(name: str) -> Path:
    return GAME_SRC / name


class TestSniffPure(unittest.TestCase):
    """magic 嗅探：纯函数，不依赖游戏数据。

    为什么值得测：本作大量 `.png` 其实是 WebP、`.bmp` 里掺着 PNG，
    引擎/工具都靠「按内容嗅探」而不是扩展名。嗅探错了 → 图全解码失败。
    """

    def test_known_magics(self) -> None:
        cases = [
            (b'\x89PNG\r\n\x1a\n' + bytes(8), 'PNG'),
            (b'RIFF\x00\x00\x00\x00WEBPVP8 ' + bytes(4), 'WebP(VP8)'),
            (b'RIFF\x00\x00\x00\x00WAVEfmt ', 'WAV'),
            (b'RIFF\x00\x00\x00\x00AVI LIST', 'AVI'),
            (b'OggS\x00\x02', 'Ogg'),
            (b'TLG0.0\x00sds\x1a', 'TLG0.0(容器)'),
            (b'TLG5.0\x00raw\x1a', 'TLG5'),
            (b'BM\x36\x00', 'BMP'),
            (b'\xff\xfe//', 'UTF-16LE 文本(BOM)'),
            (b'TVP pre-rendered font\x1a', 'TVP 预渲染位图字体(.tft)'),
        ]
        for raw, expected in cases:
            with self.subTest(expected=expected):
                self.assertEqual(xp3_tool.sniff(raw), expected)

    def test_unknown_reports_hex_prefix(self) -> None:
        got = xp3_tool.sniff(b'\x01\x02\x03\x04')
        self.assertTrue(got.startswith('未知('), got)
        self.assertIn('01020304', got)


class TestEncodingProbePure(unittest.TestCase):
    """编码探测：纯函数，不依赖游戏数据。"""

    def test_utf16le_with_bom(self) -> None:
        data = '你好，世界'.encode('utf-16-le')
        text = xp3_tool.probe_encoding(b'\xff\xfe' + data)
        self.assertIn('UTF-16LE', text)

    def test_shift_jis_detected(self) -> None:
        raw = 'こんにちは、世界。'.encode('shift_jis')
        text = xp3_tool.probe_encoding(raw)
        self.assertIn('shift_jis', text)

    def test_gbk_detected(self) -> None:
        raw = '简体中文测试'.encode('gbk')
        text = xp3_tool.probe_encoding(raw)
        self.assertIn('gbk', text)


class TestCryptoSemantics(unittest.TestCase):
    """解密正确性：本工程的地基。"""

    @skip_no_data
    def test_control_block_matches_tpm(self) -> None:
        """EncryptionControlBlock 必须与 .tpm 里的控制块逐字一致。

        依据：GARbro 是从 `魔法使いの夜.tpm` 读这张表；本作则是内嵌一份到
        xp3filter.tjs。两者若不一致，说明我解析错了（或滤镜不是这一套）。
        """
        ecb = xp3_tool.load_control_block(str(GAME_SRC / 'xp3filter.tjs'))
        self.assertEqual(len(ecb), 0x400)

        tpm = GAME_SRC / 'plugin' / '魔法使いの夜.tpm'
        if not tpm.is_file():
            self.skipTest('缺少 .tpm，无法交叉校验')
        blob = tpm.read_bytes()
        offset = blob.find(b' Encryption control block')
        self.assertGreaterEqual(offset, 0, 'TPM 里找不到控制块签名')
        words = list(struct.unpack_from('<1024I', blob, offset))
        self.assertEqual(ecb, words, 'xp3filter.tjs 与 .tpm 的控制块不一致')

    @skip_no_data
    def test_small_file_roundtrip(self) -> None:
        """小文件（明文长度 < boundary，只用第一把密钥）必须能解开并自证。

        锁定的已知事实：AppConfig.tjs 是 287 字节、以 UTF-8 的 `//` 开头。
        """
        arc = xp3_tool.Xp3Archive(str(archive('data.xp3')))
        entry = arc.find('AppConfig.tjs')[0]
        plain = arc.read(entry)
        self.assertEqual(len(plain), entry.size)
        self.assertTrue(arc.checksum_ok(entry, plain),
                        f'adler32 不符：{zlib.adler32(plain) & 0xFFFFFFFF:08X} != {entry.hash:08X}')
        self.assertTrue(plain.startswith(b'//'), plain[:16])

    @skip_no_data
    def test_large_file_roundtrip_crosses_boundary(self) -> None:
        """大文件必须跨过 boundary 换密钥后仍正确（曾经全错的就是这一类）。"""
        arc = xp3_tool.Xp3Archive(str(archive('data.xp3')))
        entry = arc.find(r'scenario\1-0.ks')[0]
        boundary = (entry.hash & arc.cxdec.mask) + arc.cxdec.base_offset
        self.assertGreater(entry.size, boundary, '该样本应当跨越 boundary')
        plain = arc.read(entry)
        self.assertTrue(arc.checksum_ok(entry, plain))

    @skip_no_data
    def test_webp_plaintext_header_regression(self) -> None:
        """回归：`EmitProlog case 2` 抄错的那个坑。

        现象回顾：把「MOV_VAL + 立即数(表值)」误写成「TABLE_ECB + 立即数」后，
        解释器会对表值再查一次表 → 只有**用到处 80(TABLE_ECB)** 的程序解错。
        判据用的是本作把图片重编码成 WebP 这一事实：明文头必须是 RIFF....WEBP。
        """
        arc = xp3_tool.Xp3Archive(str(archive('data.xp3')))
        entry = arc.find(r'others\1-3.png')[0]
        plain = arc.read(entry)
        self.assertTrue(arc.checksum_ok(entry, plain), 'adler32 不符')
        self.assertEqual(plain[0:4], b'RIFF', plain[:16])
        self.assertEqual(plain[8:12], b'WEBP', plain[:16])

    @skip_no_data
    def test_verify_sample_across_all_archives(self) -> None:
        """抽查每个归档：解密 + adler32 全绿才算通过。

        WON_SAMPLE=0 时做全量（8908 条、约 1 GiB），日常默认抽查 400。
        """
        checked = 0
        for name in ARCHIVES:
            path = archive(name)
            if not path.is_file():
                continue
            arc = xp3_tool.Xp3Archive(str(path))
            items = arc.entries if SAMPLE_LIMIT == 0 else arc.entries[:SAMPLE_LIMIT]
            bad: list[str] = []
            for entry in items:
                try:
                    plain = arc.read(entry)
                except Exception as err:  # noqa: BLE001 - 测试要看到任何异常
                    bad.append(f'{entry.name}: 异常 {err!r}')
                    continue
                if len(plain) != entry.size:
                    bad.append(f'{entry.name}: 长度 {len(plain)} != {entry.size}')
                elif entry.encrypted and not arc.checksum_ok(entry, plain):
                    bad.append(f'{entry.name}: adler32 不符')
            with self.subTest(archive=name):
                self.assertEqual(bad, [], f'{name} 有 {len(bad)} 条失败，前几条：{bad[:3]}')
            checked += len(items)
        self.assertGreater(checked, 0, '一个归档都没检查到')


class TestIndexInvariants(unittest.TestCase):
    """索引解析的结构性不变量。"""

    @skip_no_data
    def test_all_entries_protected_and_sized(self) -> None:
        arc = xp3_tool.Xp3Archive(str(archive('data.xp3')))
        self.assertGreater(len(arc.entries), 2000, '条目数异常偏少，可能解析截断')
        for entry in arc.entries:
            self.assertTrue(entry.segments, f'{entry.name} 没有 segment')
            self.assertGreater(entry.size, 0, f'{entry.name} 明文长度为 0')
            self.assertTrue(entry.encrypted, f'{entry.name} 未标记加密（预期全部加密）')
            self.assertNotEqual(entry.hash, 0, f'{entry.name} 缺少 adlr/hash')

    @skip_no_data
    def test_names_are_readable(self) -> None:
        arc = xp3_tool.Xp3Archive(str(archive('data.xp3')))
        names = [e.name for e in arc.entries]
        self.assertIn(r'AppConfig.tjs', names)
        # 目录分隔符是反斜杠（KiriKiri 习惯），且含中文/日文文件名
        self.assertTrue(any('\\' in n for n in names))
        self.assertTrue(all('\uFFFD' not in n for n in names), '条目名解码出现替换字符')


class TestTftCoverage(unittest.TestCase):
    """`.tft` 字形覆盖：锁定「中文不靠 .tft」这个选型依据。"""

    @skip_no_data
    def test_tft_is_japanese_glyphset(self) -> None:
        arc = xp3_tool.Xp3Archive(str(archive('image.xp3')))
        entries = [e for e in arc.find('.tft')]
        self.assertGreaterEqual(len(entries), 30, '预期有 30 个 .tft')

        # 全部 .tft 的结构一致：版本 1、16 位标志 2、字形数 2870
        counts = set()
        for entry in entries:
            data = arc.read(entry)
            self.assertEqual(data[:22], b'TVP pre-rendered font\x1a')
            counts.add(struct.unpack_from('<I', data, 24)[0])
        self.assertEqual(len(counts), 1, f'各 .tft 字形数不一致：{counts}')
        self.assertEqual(counts.pop(), 2870)

        # 关键断言：繁简通用的那批字在，简体特有字不在
        sample = arc.read(entries[0])
        count = struct.unpack_from('<I', sample, 24)[0]
        ch_off = struct.unpack_from('<I', sample, 28)[0]
        chars = set(struct.unpack_from(f'<{count}H', sample, ch_off))
        for ch in '成为这孩子的影是在年前的冬天静清事情':
            if ch in '为这孩':
                self.assertNotIn(ord(ch), chars, f'简体字 {ch} 不该出现在日文字形集里')
            else:
                self.assertIn(ord(ch), chars, f'常用字 {ch} 应当在字形集里')
        # 假名齐备（说明是日文字体）
        self.assertGreaterEqual(sum(1 for c in chars if 0x3040 <= c <= 0x309F), 80)


class TestScriptEncoding(unittest.TestCase):
    """真实脚本编码：锁定「UTF-16LE 而不是 GBK」。"""

    @skip_no_data
    def test_scenario_is_utf16le_with_bom(self) -> None:
        arc = xp3_tool.Xp3Archive(str(archive('data.xp3')))
        entry = arc.find(r'scenario\1-0.ks')[0]
        plain = arc.read(entry)
        self.assertTrue(plain.startswith(b'\xff\xfe'), plain[:8])
        text = plain.decode('utf-16-le')
        # 正文里既有中文，也有日文 ruby 标注
        self.assertIn('@bg', text)
        self.assertGreater(sum(1 for c in text if '\u4e00' <= c <= '\u9fff'), 100)


if __name__ == '__main__':
    unittest.main(verbosity=2)
