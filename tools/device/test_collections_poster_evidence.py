import unittest
import sys
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent))
from collections_poster_evidence import inspect_scope, verify


class CollectionsPosterEvidenceTests(unittest.TestCase):
    def test_valid_stream_and_line_budget(self):
        token = '0123456789abcdef'
        text = '\n'.join([
            f'SWEET LOOP LIVE proto=1 token={token}',
            'SWEET ENV: CollectionsPoster += DYLD_INSERT_LIBRARIES=/dev/sglram/e',
            'exec CollectionsPoster',
            '|CollectionsPoster| SWEET EXCEPTION observer installed process=CollectionsPoster limit=16 original_chain=1',
            '|CollectionsPoster| SWEET CP CLASS pid=77 name=CAPackage present=1',
            '|CollectionsPoster| SWEET CP CLASS pid=77 name=PUIImageEncoder present=1',
            '|CollectionsPoster| SWEET CP CONFIG pid=77 rev=1 installed=14 expected=17 max_per_api=16 ro=1',
            '|CollectionsPoster| SWEET CP CAPKG pid=77 c=1 nil=0 rnil=0 sub=3 err=0 ok=1 p=7400.WWDC_2022_Background.ca',
            '|CollectionsPoster| SWEET CP UIIMG pid=77 c=2 k=cls nil=0 w=1125 h=2436 nz=4096/4096 p=7400/Head.HEIC',
            '|CollectionsPoster| SWEET CP PUI_SAVE pid=77 c=3 w=720 h=1280 nz=0/4096 nil=0 err=0 ok=1',
            'SWEET SURF: CollectionsPoster create id 26 1x1 fmt 0x42475241 bpe 4 bpr 16 planes 0 size 16384 keys 11 -> 0x0',
            f'SWEET LOOP ACK FASTBOOT token={token}',
        ])
        res = verify(text, token)
        self.assertEqual(res['exec_count'], 1)
        self.assertEqual(res['observer_installed_count'], 1)
        self.assertEqual(len(res['configs']), 1)
        self.assertEqual(res['configs'][0]['installed'], 14)
        self.assertTrue(res['classes']['CAPackage'])
        self.assertEqual(res['counts_by_kind'], {'CAPKG': 1, 'UIIMG': 1, 'PUI_SAVE': 1})
        self.assertEqual(len(res['surf_lines']), 1)
        self.assertLessEqual(res['max_cp_line_bytes'], 200)

    def test_rev2_interpose_records_decoded(self):
        token = 'fedcba9876543210'
        text = '\n'.join([
            f'SWEET LOOP LIVE proto=1 token={token}',
            'SWEET ENV: CollectionsPoster += DYLD_INSERT_LIBRARIES=/dev/sglram/e',
            'exec CollectionsPoster',
            '|CollectionsPoster| SWEET EXCEPTION observer installed process=CollectionsPoster limit=16 original_chain=1',
            '|CollectionsPoster| SWEET CP CONFIG pid=88 rev=2 installed=15 expected=18 interpose=2 max_per_api=16 ro=1',
            '|CollectionsPoster| SWEET CP MTL_DEV pid=88 c=1 n=1 nil=1 cls=nil ok=1',
            '|CollectionsPoster| SWEET CP CGIMGSRC pid=88 c=2 n=1 i=0 st=0 cnt=1 nil=0 w=1125 h=2436 nz=4096/4096 ok=1 t=public.heic',
            '|CollectionsPoster| SWEET CP PRVIEW pid=88 c=3 n=1 k=fg nil=0 sub=2 ok=1',
            f'SWEET LOOP ACK FASTBOOT token={token}',
        ])
        res = verify(text, token)
        self.assertEqual(res['configs'][0]['revision'], 2)
        self.assertEqual(res['configs'][0]['interpose'], 2)
        self.assertEqual(res['configs'][0]['installed'], 15)
        self.assertEqual(res['counts_by_kind'], {'MTL_DEV': 1, 'CGIMGSRC': 1, 'PRVIEW': 1})
        self.assertEqual(res['events'][0]['nil'], '1')
        self.assertLessEqual(res['max_cp_line_bytes'], 200)

    def test_rev3_screenclass_shim_records_decoded(self):
        token = '1122334455667788'
        text = '\n'.join([
            f'SWEET LOOP LIVE proto=1 token={token}',
            'SWEET ENV: CollectionsPoster += DYLD_INSERT_LIBRARIES=/dev/sglram/e',
            'exec CollectionsPoster',
            '|CollectionsPoster| SWEET EXCEPTION observer installed process=CollectionsPoster limit=16 original_chain=1',
            '|CollectionsPoster| SWEET CP CLASS pid=99 name=WKWallpaperBundle present=1',
            '|CollectionsPoster| SWEET CP CONFIG pid=99 rev=3 installed=16 expected=19 interpose=2 max_per_api=16 ro=0 shim=1',
            '|CollectionsPoster| SWEET CP WK_LOAD pid=99 c=1 n=1 orig=0 ret=1 map=1 ok=1 p=7400.WWDC_2022-375w-812h@3x~iphone.wallpaper',
            '|CollectionsPoster| SWEET CP CAPKG pid=99 c=2 n=1 nil=0 rnil=0 sub=4 err=0 ok=1 p=7400.WWDC_2022_Background-375w-812h@3x~iphone.ca',
            f'SWEET LOOP ACK FASTBOOT token={token}',
        ])
        res = verify(text, token)
        self.assertEqual(res['configs'][0]['revision'], 3)
        self.assertEqual(res['configs'][0]['installed'], 16)
        self.assertFalse(res['configs'][0]['read_only'])
        self.assertTrue(res['configs'][0]['shim'])
        self.assertFalse(res['read_only'])
        self.assertEqual(res['counts_by_kind'], {'WK_LOAD': 1, 'CAPKG': 1})
        self.assertLessEqual(res['max_cp_line_bytes'], 200)

    def test_rejects_overlong_cp_line(self):
        bad = '|CollectionsPoster| SWEET CP CAPKG pid=1 c=1 p=' + ('x' * 210)
        with self.assertRaises(ValueError):
            inspect_scope(bad, require_config=False)

    def test_rejects_missing_config(self):
        with self.assertRaises(ValueError):
            inspect_scope('exec CollectionsPoster\n', require_config=True)


if __name__ == '__main__':
    unittest.main()
