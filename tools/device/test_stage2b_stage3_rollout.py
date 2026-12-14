import hashlib
import json
import sys
import tempfile
import unittest
from pathlib import Path

DEVICE_DIR = Path(__file__).resolve().parent
ROOT = DEVICE_DIR.parents[1]
for p in (str(ROOT / 'tools'), str(DEVICE_DIR)):
    if p not in sys.path:
        sys.path.insert(0, p)

from diagnostic_candidate import (
    PERIPH_V740_KERNEL_SHA,
    PERIPH_V740_VERSION,
    PERIPH_V744_KERNEL_SHA,
    PERIPH_V745_KERNEL_SHA,
    PERIPH_V745_R2_KERNEL_SHA,
    PERIPH_V746_KERNEL_SHA,
    PERIPH_V747_KERNEL_SHA,
    PERIPH_V748_KERNEL_SHA,
    PERIPH_V749_KERNEL_SHA,
    PERIPH_V750_KERNEL_SHA,
    PERIPH_V751_KERNEL_SHA,
    PERIPH_V752_KERNEL_SHA,
    PERIPH_V753_KERNEL_SHA,
    PERIPH_V754_KERNEL_SHA,
    PERIPH_V755_KERNEL_SHA,
    PERIPH_V756_KERNEL_SHA,
    PERIPH_V757_KERNEL_SHA,
    PERIPH_V758_KERNEL_SHA,
    PERIPH_V759_KERNEL_SHA,
    PERIPH_V760_KERNEL_SHA,
    PERIPH_V761_KERNEL_SHA,
    PERIPH_V762_KERNEL_SHA,
    PERIPH_V763_KERNEL_SHA,
    PERIPH_V764_KERNEL_SHA,
    PERIPH_V765_KERNEL_SHA,
    PERIPH_V766_KERNEL_SHA,
    PERIPH_V767_KERNEL_SHA,
    PERIPH_V768_KERNEL_SHA,
    PERIPH_V769_KERNEL_SHA,
    PERIPH_V770_KERNEL_SHA,
    PERIPH_V771_KERNEL_SHA,
    PERIPH_V772_KERNEL_SHA,
    PERIPH_V773_KERNEL_SHA,
    PERIPH_V774_KERNEL_SHA,
    PERIPH_V775_KERNEL_SHA,
    configuration,
)
from native_grid_control import validate as validate_grid_control
from numeric_boot_args import PARSER_SHA
from package_trial import (
    CMDLINE_MAX_BYTES,
    GALLIUM_POSTER_TARGETS,
    GALLIUM_STAGE3_PROCESSES,
    GALLIUM_STAGE5_PROCESSES,
    GALLIUM_STAGE6_PROCESSES,
    GALLIUM_STAGE7_PROCESSES,
    gallium_backend_environment,
    gallium_kernel_autoinject_binding,
    gallium_poster_environment,
    gallium_springboard_environment,
    parse_gallium_poster_targets,
    validate_gallium_cfg_target,
    validate_wled_gpu_record,
    wallpaper_shim_environment,
)
from scanout_snapshot import binding as screen_binding


class Stage2BStage3RolloutTests(unittest.TestCase):
    def test_parse_gallium_poster_targets_single_multi_and_invalid(self):
        self.assertEqual(parse_gallium_poster_targets('AegirPoster'), ('AegirPoster',))
        self.assertEqual(
            parse_gallium_poster_targets('PosterBoard,PaperBoard'),
            ('PosterBoard', 'PaperBoard'),
        )
        self.assertEqual(
            parse_gallium_poster_targets(' PosterBoard , PaperBoard , PosterBoard '),
            ('PosterBoard', 'PaperBoard'),
        )
        for bad in ('', ' , ', 'PosterBoard,', 'UnknownPoster', 'PosterBoard,BadPoster'):
            with self.subTest(bad=bad), self.assertRaises(AssertionError):
                parse_gallium_poster_targets(bad)

    def test_gallium_poster_environment_multi_target(self):
        base = (
            'sweetenv=backboardd:DYLD_INSERT_LIBRARIES=/dev/sglram/m,SWEETGL_TEST=1,SWEET_METAL_BACKEND=gallium;'
            'SpringBoard:DYLD_INSERT_LIBRARIES=/dev/sglram/g,GEO_FIX=1'
        )
        env = gallium_poster_environment(base, 'PosterBoard,PaperBoard')
        self.assertEqual(
            env,
            base
            + ';PosterBoard:DYLD_INSERT_LIBRARIES=/dev/sglram/m,SWEET_METAL_BACKEND=gallium'
            + ';PaperBoard:DYLD_INSERT_LIBRARIES=/dev/sglram/m,SWEET_METAL_BACKEND=gallium',
        )
        self.assertEqual(gallium_poster_environment(env, 'PosterBoard,PaperBoard'), env)

    def test_gallium_cfg_stage3_springboard_gate(self):
        pkg_r2 = {
            'gallium_cfg': {
                'default_backend': 'gles',
                'allowed_processes': ['AegirPoster', 'PosterBoard', 'CollectionsPoster', 'PaperBoard'],
            }
        }
        validate_gallium_cfg_target(pkg_r2, 'PosterBoard,PaperBoard')
        with self.assertRaises(AssertionError):
            validate_gallium_cfg_target(pkg_r2, 'SpringBoard')

        pkg_r3 = {
            'gallium_cfg': {
                'default_backend': 'gles',
                'allowed_processes': ['AegirPoster', 'PosterBoard', 'CollectionsPoster', 'PaperBoard', 'SpringBoard'],
            }
        }
        validate_gallium_cfg_target(pkg_r3, 'SpringBoard')
        validate_gallium_cfg_target(pkg_r3, 'PosterBoard,PaperBoard')

    def test_native_grid_control_allows_springboard_gallium_dyld(self):
        ram_manifest = ROOT / 'build/gallium-m15-r2b-turbo-20261207/ram-r2/manifest.json'
        if not ram_manifest.is_file():
            self.skipTest('gallium-m15-r2b ram-r2 unavailable')
        pkg = json.loads(ram_manifest.read_bytes())
        from native_grid_control import fitted_default

        rec = {
            'trial_mode': 'gpu',
            'display_geometry_binding': {'profile': 'xz1c-native-2x'},
            'native_grid_control': fitted_default(pkg),
            'cmdline': (
                'serial=3 sfscreen=1 sweetfb_noconsole=1 sf2x=0 sweetfb_native=1 '
                'sweetenv=backboardd:DYLD_INSERT_LIBRARIES=/dev/sglram/m,SWEETGL_TEST=1,SWEET_METAL_BACKEND=gallium;'
                'SpringBoard:DYLD_INSERT_LIBRARIES=/dev/sglram/g:/dev/sglram/m,GEO_FIX=1,SWEET_METAL_BACKEND=gallium'
            ),
        }
        validated = validate_grid_control(rec, pkg)
        self.assertEqual(validated['revision'], 2)

    def test_v740_r2_cmdline_budgets_stage2b_and_stage3(self):
        non_env_prefix = (
            'serial=3 cpus=8 rd=ufsroot0 ufsrw rootrw cs_enforcement_disable '
            'amfi_get_out_of_my_way launchd_unsecure_cache=1 sweetfb_noconsole '
            'lilac_usbdbg shimponly=1 sweetrmi4 sweetfb_xf=8 sweetfb_bootscan '
            'sweetar=420 sweetloop=0123456789abcdef sweetfptimeout=2000 '
            'sweetutc=1796656669 sweetbattery sweetgpuplan'
        )
        non_env_suffix = 'sweetloopdrain svmro=7 ssca sfscreen sweetfb_native'
        minimal_sweetenv = (
            'sweetenv=backboardd:DYLD_INSERT_LIBRARIES=/dev/sglram/m,SWEETGL_TEST=1,SWEET_METAL_BACKEND=gallium;'
            'SpringBoard:DYLD_INSERT_LIBRARIES=/dev/sglram/g,GEO_FIX=1;'
            'CollectionsPoster:DYLD_INSERT_LIBRARIES=/dev/sglram/w'
        )
        stage2b_cmd = f'{non_env_prefix} {minimal_sweetenv} sgallium=2 {non_env_suffix}'
        stage3_cmd = f'{non_env_prefix} {minimal_sweetenv} sgallium=3 {non_env_suffix}'
        self.assertEqual(len(stage2b_cmd.encode()), 573)
        self.assertEqual(len(stage3_cmd.encode()), 573)
        self.assertLessEqual(len(stage2b_cmd.encode()), CMDLINE_MAX_BYTES)
        self.assertLessEqual(len(stage3_cmd.encode()), CMDLINE_MAX_BYTES)

        stage2b_fast_touch = f'{non_env_prefix} sweetrmi4delay=10 {minimal_sweetenv} sgallium=2 {non_env_suffix}'
        stage3_fast_touch = f'{non_env_prefix} sweetrmi4delay=10 {minimal_sweetenv} sgallium=3 {non_env_suffix}'
        self.assertEqual(len(stage2b_fast_touch.encode()), 591)
        self.assertEqual(len(stage3_fast_touch.encode()), 591)
        self.assertLessEqual(len(stage2b_fast_touch.encode()), CMDLINE_MAX_BYTES)
        self.assertLessEqual(len(stage3_fast_touch.encode()), CMDLINE_MAX_BYTES)

        self.assertEqual(
            gallium_kernel_autoinject_binding('stage2b', ('PosterBoard', 'PaperBoard')),
            {'boot_arg': 'sgallium=2', 'stage': 'stage2b', 'processes': ['PosterBoard', 'PaperBoard']},
        )
        self.assertEqual(
            gallium_kernel_autoinject_binding('stage3', GALLIUM_STAGE3_PROCESSES),
            {
                'boot_arg': 'sgallium=3',
                'stage': 'stage3',
                'processes': ['backboardd', 'CollectionsPoster', 'PosterBoard', 'PaperBoard', 'SpringBoard'],
            },
        )

    def test_validate_wled_gpu_record_accepts_v740_autoinject_stage2b_and_stage3(self):
        ram_manifest = ROOT / 'build/gallium-m15-r2b-turbo-20261207/ram-r2/manifest.json'
        if not ram_manifest.is_file():
            self.skipTest('gallium-m15-r2b ram-r2 unavailable')
        raw = ram_manifest.read_bytes()
        pkg = json.loads(raw)
        binding = {
            'library_sha256': pkg['library_sha256'],
            'blob_sha256': pkg['blob_sha256'],
            'manifest_sha256': hashlib.sha256(raw).hexdigest(),
        }
        base_env = (
            'sweetenv=backboardd:DYLD_INSERT_LIBRARIES=/dev/sglram/m,SWEETGL_TEST=1,SWEET_METAL_BACKEND=gallium;'
            'SpringBoard:DYLD_INSERT_LIBRARIES=/dev/sglram/g,GEO_FIX=1,GEO_GRID=1;'
            'CollectionsPoster:DYLD_INSERT_LIBRARIES=/dev/sglram/w'
        )
        rec2b = {
            'version': PERIPH_V740_VERSION,
            'kernel_sha256': PERIPH_V740_KERNEL_SHA,
            'diagnostic_binding': configuration(PERIPH_V740_VERSION)['binding'],
            'source_revision': configuration(PERIPH_V740_VERSION)['binding']['manifest_sha256'],
            'display_geometry_binding': {
                'profile': 'xz1c-native-2x',
                'parser_sha256': PARSER_SHA,
                'required_boot_arguments': {'sweetfb_native': 1, 'sf2x': 0},
            },
            'native_grid_control': {'mode': 'fitted', 'revision': 1},
            'screen_capture_after_seconds': 150,
            'wallpaper_shim_binding': pkg['wallpaper_shim_binding'],
            'metal_backend_mode': 'gallium',
            'gallium_poster': 'PosterBoard,PaperBoard',
            'gallium_kernel_autoinject': gallium_kernel_autoinject_binding('stage2b', ('PosterBoard', 'PaperBoard')),
            'cmdline': 'serial=3 sfscreen=1 sweetfb_noconsole=1 sf2x=0 sweetfb_native=1 sgallium=2 ' + base_env,
        }
        rec2b['screen_snapshot_binding'] = screen_binding(rec2b)
        validate_wled_gpu_record(rec2b, pkg, binding)

        pkg_s3 = json.loads(json.dumps(pkg))
        pkg_s3['gallium_cfg']['allowed_processes'] = list(GALLIUM_STAGE3_PROCESSES)
        rec3 = dict(rec2b)
        rec3.pop('gallium_poster')
        rec3['gallium_springboard'] = True
        rec3['gallium_stage3'] = True
        rec3['gallium_kernel_autoinject'] = gallium_kernel_autoinject_binding('stage3', GALLIUM_STAGE3_PROCESSES)
        rec3['cmdline'] = 'serial=3 sfscreen=1 sweetfb_noconsole=1 sf2x=0 sweetfb_native=1 sgallium=3 ' + base_env
        rec3['screen_snapshot_binding'] = screen_binding(rec3)
        validate_wled_gpu_record(rec3, pkg_s3, binding)

    def test_gallium_stage6_32_process_cap_and_v744_ram_r15_validation(self):
        self.assertEqual(len(GALLIUM_STAGE5_PROCESSES), 28)
        self.assertEqual(len(GALLIUM_STAGE6_PROCESSES), 32)
        self.assertEqual(
            GALLIUM_STAGE6_PROCESSES[28:],
            ('MobilePhone', 'Freeform', 'Passbook', 'Shortcuts'),
        )
        cfg_path = ROOT / 'gpu/compat/gallium.cfg.stage6'
        self.assertTrue(cfg_path.is_file())
        cfg_raw = cfg_path.read_bytes()
        self.assertLessEqual(len(cfg_raw), 4096)
        cfg_procs = [
            line.strip()
            for line in cfg_raw.decode('utf-8').splitlines()
            if line.strip() and not line.strip().startswith('#') and '=' not in line
        ]
        self.assertEqual(tuple(cfg_procs), GALLIUM_STAGE6_PROCESSES)

        ram_manifest = ROOT / 'build/gallium-m15-r15-stage6-20261209/ram-r15-stage6/manifest.json'
        if not ram_manifest.is_file():
            self.skipTest('gallium-m15-r15-stage6 ram-r15-stage6 unavailable')
        raw = ram_manifest.read_bytes()
        pkg = json.loads(raw)
        binding = {
            'library_sha256': pkg['library_sha256'],
            'blob_sha256': pkg['blob_sha256'],
            'manifest_sha256': hashlib.sha256(raw).hexdigest(),
        }
        base_env = (
            'sweetenv=backboardd:DYLD_INSERT_LIBRARIES=/dev/sglram/m,SWEETGL_TEST=1,SWEET_METAL_BACKEND=gallium;'
            'SpringBoard:DYLD_INSERT_LIBRARIES=/dev/sglram/g,GEO_FIX=1,GEO_GRID=1;'
            'CollectionsPoster:DYLD_INSERT_LIBRARIES=/dev/sglram/w'
        )
        rec6 = {
            'version': PERIPH_V740_VERSION,
            'kernel_sha256': PERIPH_V744_KERNEL_SHA,
            'diagnostic_binding': configuration(PERIPH_V740_VERSION)['binding'],
            'source_revision': configuration(PERIPH_V740_VERSION)['binding']['manifest_sha256'],
            'display_geometry_binding': {
                'profile': 'xz1c-native-2x',
                'parser_sha256': PARSER_SHA,
                'required_boot_arguments': {'sweetfb_native': 1, 'sf2x': 0},
            },
            'native_grid_control': {'mode': 'fitted', 'revision': 1},
            'screen_capture_after_seconds': 150,
            'wallpaper_shim_binding': pkg['wallpaper_shim_binding'],
            'metal_backend_mode': 'gallium',
            'gallium_springboard': True,
            'gallium_stage3': True,
            'gallium_stage6': True,
            'gallium_kernel_autoinject': gallium_kernel_autoinject_binding('stage3', GALLIUM_STAGE3_PROCESSES),
            'cmdline': 'serial=3 sfscreen=1 sweetfb_noconsole=1 sf2x=0 sweetfb_native=1 sgallium=3 ' + base_env,
        }
        rec6['screen_snapshot_binding'] = screen_binding(rec6)
        validate_wled_gpu_record(rec6, pkg, binding)

        pkg_bad = json.loads(json.dumps(pkg))
        pkg_bad['gallium_cfg']['allowed_processes'] = list(GALLIUM_STAGE5_PROCESSES)
        with self.assertRaises(AssertionError):
            validate_wled_gpu_record(rec6, pkg_bad, binding)

    def test_v745_ram_r16_stage6_validation(self):
        ram_manifest = ROOT / 'build/gallium-m15-r16-stage6-20261209/ram-r16-stage6/manifest.json'
        if not ram_manifest.is_file():
            self.skipTest('gallium-m15-r16-stage6 ram-r16-stage6 unavailable')
        raw = ram_manifest.read_bytes()
        pkg = json.loads(raw)
        binding = {
            'library_sha256': pkg['library_sha256'],
            'blob_sha256': pkg['blob_sha256'],
            'manifest_sha256': hashlib.sha256(raw).hexdigest(),
        }
        base_env = (
            'sweetenv=backboardd:DYLD_INSERT_LIBRARIES=/dev/sglram/m,SWEETGL_TEST=1,SWEET_METAL_BACKEND=gallium;'
            'SpringBoard:DYLD_INSERT_LIBRARIES=/dev/sglram/g,GEO_FIX=1,GEO_GRID=1;'
            'CollectionsPoster:DYLD_INSERT_LIBRARIES=/dev/sglram/w'
        )
        rec = {
            'version': PERIPH_V740_VERSION,
            'kernel_sha256': PERIPH_V745_KERNEL_SHA,
            'diagnostic_binding': configuration(PERIPH_V740_VERSION)['binding'],
            'source_revision': configuration(PERIPH_V740_VERSION)['binding']['manifest_sha256'],
            'display_geometry_binding': {
                'profile': 'xz1c-native-2x',
                'parser_sha256': PARSER_SHA,
                'required_boot_arguments': {'sweetfb_native': 1, 'sf2x': 0},
            },
            'native_grid_control': {'mode': 'fitted', 'revision': 1},
            'screen_capture_after_seconds': 150,
            'wallpaper_shim_binding': pkg['wallpaper_shim_binding'],
            'metal_backend_mode': 'gallium',
            'gallium_springboard': True,
            'gallium_stage3': True,
            'gallium_stage6': True,
            'gallium_kernel_autoinject': gallium_kernel_autoinject_binding('stage3', GALLIUM_STAGE3_PROCESSES),
            'cmdline': 'serial=3 sfscreen=1 sweetfb_noconsole=1 sf2x=0 sweetfb_native=1 sgallium=3 ' + base_env,
        }
        rec['screen_snapshot_binding'] = screen_binding(rec)
        validate_wled_gpu_record(rec, pkg, binding)

    def test_v745_r2_ram_r16_stage6_validation(self):
        ram_manifest = ROOT / 'build/gallium-m15-r16-stage6-20261209/ram-r16-stage6/manifest.json'
        if not ram_manifest.is_file():
            self.skipTest('gallium-m15-r16-stage6 ram-r16-stage6 unavailable')
        raw = ram_manifest.read_bytes()
        pkg = json.loads(raw)
        binding = {
            'library_sha256': pkg['library_sha256'],
            'blob_sha256': pkg['blob_sha256'],
            'manifest_sha256': hashlib.sha256(raw).hexdigest(),
        }
        base_env = (
            'sweetenv=backboardd:DYLD_INSERT_LIBRARIES=/dev/sglram/m,SWEETGL_TEST=1,SWEET_METAL_BACKEND=gallium;'
            'SpringBoard:DYLD_INSERT_LIBRARIES=/dev/sglram/g,GEO_FIX=1,GEO_GRID=1;'
            'CollectionsPoster:DYLD_INSERT_LIBRARIES=/dev/sglram/w'
        )
        rec = {
            'version': PERIPH_V740_VERSION,
            'kernel_sha256': PERIPH_V745_R2_KERNEL_SHA,
            'diagnostic_binding': configuration(PERIPH_V740_VERSION)['binding'],
            'source_revision': configuration(PERIPH_V740_VERSION)['binding']['manifest_sha256'],
            'display_geometry_binding': {
                'profile': 'xz1c-native-2x',
                'parser_sha256': PARSER_SHA,
                'required_boot_arguments': {'sweetfb_native': 1, 'sf2x': 0},
            },
            'native_grid_control': {'mode': 'fitted', 'revision': 1},
            'screen_capture_after_seconds': 150,
            'wallpaper_shim_binding': pkg['wallpaper_shim_binding'],
            'metal_backend_mode': 'gallium',
            'gallium_springboard': True,
            'gallium_stage3': True,
            'gallium_stage6': True,
            'gallium_kernel_autoinject': gallium_kernel_autoinject_binding('stage3', GALLIUM_STAGE3_PROCESSES),
            'cmdline': 'serial=3 sfscreen=1 sweetfb_noconsole=1 sf2x=0 sweetfb_native=1 sgallium=3 ' + base_env,
        }
        rec['screen_snapshot_binding'] = screen_binding(rec)
        validate_wled_gpu_record(rec, pkg, binding)

    def test_gallium_stage7_48_process_cap_and_v746_ram_r17_validation(self):
        self.assertEqual(len(GALLIUM_STAGE7_PROCESSES), 48)
        self.assertEqual(
            GALLIUM_STAGE7_PROCESSES[32:],
            (
                'FaceTime', 'News', 'TV', 'Podcasts', 'FindMy', 'Home',
                'MobileStore', 'Fitness', 'Bridge', 'Translate', 'Measure', 'Magnifier',
                'WeatherPoster', 'GradientPosterExtension', 'PhotosPosterProvider',
                'CalendarWidgetExtension',
            ),
        )
        cfg_path = ROOT / 'gpu/compat/gallium.cfg.stage7'
        cfg_procs = [
            line.strip() for line in cfg_path.read_text(encoding='utf-8').splitlines()
            if line.strip() and not line.strip().startswith('#')
            and not line.strip().startswith('version=')
            and not line.strip().startswith('default_backend=')
        ]
        self.assertEqual(tuple(cfg_procs), GALLIUM_STAGE7_PROCESSES)

        ram_manifest = ROOT / 'build/gallium-m15-r17-stage7-20261209/ram-r17-stage7/manifest.json'
        if not ram_manifest.is_file():
            self.skipTest('gallium-m15-r17-stage7 ram-r17-stage7 unavailable')
        raw = ram_manifest.read_bytes()
        pkg = json.loads(raw)
        binding = {
            'library_sha256': pkg['library_sha256'],
            'blob_sha256': pkg['blob_sha256'],
            'manifest_sha256': hashlib.sha256(raw).hexdigest(),
        }
        base_env = (
            'sweetenv=backboardd:DYLD_INSERT_LIBRARIES=/dev/sglram/m,SWEETGL_TEST=1,SWEET_METAL_BACKEND=gallium;'
            'SpringBoard:DYLD_INSERT_LIBRARIES=/dev/sglram/g,GEO_FIX=1,GEO_GRID=1;'
            'CollectionsPoster:DYLD_INSERT_LIBRARIES=/dev/sglram/w'
        )
        rec7 = {
            'version': PERIPH_V740_VERSION,
            'kernel_sha256': PERIPH_V746_KERNEL_SHA,
            'diagnostic_binding': configuration(PERIPH_V740_VERSION)['binding'],
            'source_revision': configuration(PERIPH_V740_VERSION)['binding']['manifest_sha256'],
            'display_geometry_binding': {
                'profile': 'xz1c-native-2x',
                'parser_sha256': PARSER_SHA,
                'required_boot_arguments': {'sweetfb_native': 1, 'sf2x': 0},
            },
            'native_grid_control': {'mode': 'fitted', 'revision': 1},
            'screen_capture_after_seconds': 150,
            'wallpaper_shim_binding': pkg['wallpaper_shim_binding'],
            'metal_backend_mode': 'gallium',
            'gallium_springboard': True,
            'gallium_stage3': True,
            'gallium_stage6': True,
            'gallium_stage7': True,
            'gallium_kernel_autoinject': gallium_kernel_autoinject_binding('stage3', GALLIUM_STAGE3_PROCESSES),
            'cmdline': 'serial=3 sfscreen=1 sweetfb_noconsole=1 sf2x=0 sweetfb_native=1 sgallium=3 ' + base_env,
        }
        rec7['screen_snapshot_binding'] = screen_binding(rec7)
        validate_wled_gpu_record(rec7, pkg, binding)

        pkg_bad = json.loads(json.dumps(pkg))
        pkg_bad['gallium_cfg']['allowed_processes'] = list(GALLIUM_STAGE6_PROCESSES)
        with self.assertRaises(AssertionError):
            validate_wled_gpu_record(rec7, pkg_bad, binding)

        rec7_v747 = dict(rec7)
        rec7_v747['kernel_sha256'] = PERIPH_V747_KERNEL_SHA
        rec7_v747['screen_snapshot_binding'] = screen_binding(rec7_v747)
        validate_wled_gpu_record(rec7_v747, pkg, binding)

        rec7_v748 = dict(rec7)
        rec7_v748['kernel_sha256'] = PERIPH_V748_KERNEL_SHA
        rec7_v748['screen_snapshot_binding'] = screen_binding(rec7_v748)
        validate_wled_gpu_record(rec7_v748, pkg, binding)

        rec7_v749 = dict(rec7)
        rec7_v749['kernel_sha256'] = PERIPH_V749_KERNEL_SHA
        rec7_v749['screen_snapshot_binding'] = screen_binding(rec7_v749)
        validate_wled_gpu_record(rec7_v749, pkg, binding)

        rec7_v750 = dict(rec7)
        rec7_v750['kernel_sha256'] = PERIPH_V750_KERNEL_SHA
        rec7_v750['screen_snapshot_binding'] = screen_binding(rec7_v750)
        validate_wled_gpu_record(rec7_v750, pkg, binding)

        rec7_v751 = dict(rec7)
        rec7_v751['kernel_sha256'] = PERIPH_V751_KERNEL_SHA
        rec7_v751['screen_snapshot_binding'] = screen_binding(rec7_v751)
        validate_wled_gpu_record(rec7_v751, pkg, binding)

        rec7_v752 = dict(rec7)
        rec7_v752['kernel_sha256'] = PERIPH_V752_KERNEL_SHA
        rec7_v752['screen_snapshot_binding'] = screen_binding(rec7_v752)
        validate_wled_gpu_record(rec7_v752, pkg, binding)

        rec7_v753 = dict(rec7)
        rec7_v753['kernel_sha256'] = PERIPH_V753_KERNEL_SHA
        rec7_v753['screen_snapshot_binding'] = screen_binding(rec7_v753)
        validate_wled_gpu_record(rec7_v753, pkg, binding)

        rec7_v754 = dict(rec7)
        rec7_v754['kernel_sha256'] = PERIPH_V754_KERNEL_SHA
        rec7_v754['screen_snapshot_binding'] = screen_binding(rec7_v754)
        validate_wled_gpu_record(rec7_v754, pkg, binding)

        rec7_v755 = dict(rec7)
        rec7_v755['kernel_sha256'] = PERIPH_V755_KERNEL_SHA
        rec7_v755['screen_snapshot_binding'] = screen_binding(rec7_v755)
        validate_wled_gpu_record(rec7_v755, pkg, binding)

        rec7_v756 = dict(rec7)
        rec7_v756['kernel_sha256'] = PERIPH_V756_KERNEL_SHA
        rec7_v756['screen_snapshot_binding'] = screen_binding(rec7_v756)
        validate_wled_gpu_record(rec7_v756, pkg, binding)

        rec7_v757 = dict(rec7)
        rec7_v757['kernel_sha256'] = PERIPH_V757_KERNEL_SHA
        rec7_v757['screen_snapshot_binding'] = screen_binding(rec7_v757)
        validate_wled_gpu_record(rec7_v757, pkg, binding)

        rec7_v758 = dict(rec7)
        rec7_v758['kernel_sha256'] = PERIPH_V758_KERNEL_SHA
        rec7_v758['screen_snapshot_binding'] = screen_binding(rec7_v758)
        validate_wled_gpu_record(rec7_v758, pkg, binding)

        rec7_v759 = dict(rec7)
        rec7_v759['kernel_sha256'] = PERIPH_V759_KERNEL_SHA
        rec7_v759['screen_snapshot_binding'] = screen_binding(rec7_v759)
        validate_wled_gpu_record(rec7_v759, pkg, binding)

        rec7_v760 = dict(rec7)
        rec7_v760['kernel_sha256'] = PERIPH_V760_KERNEL_SHA
        rec7_v760['screen_snapshot_binding'] = screen_binding(rec7_v760)
        validate_wled_gpu_record(rec7_v760, pkg, binding)

        rec7_v761 = dict(rec7)
        rec7_v761['kernel_sha256'] = PERIPH_V761_KERNEL_SHA
        rec7_v761['screen_snapshot_binding'] = screen_binding(rec7_v761)
        validate_wled_gpu_record(rec7_v761, pkg, binding)

        rec7_v762 = dict(rec7)
        rec7_v762['kernel_sha256'] = PERIPH_V762_KERNEL_SHA
        rec7_v762['screen_snapshot_binding'] = screen_binding(rec7_v762)
        validate_wled_gpu_record(rec7_v762, pkg, binding)

        rec7_v763 = dict(rec7)
        rec7_v763['kernel_sha256'] = PERIPH_V763_KERNEL_SHA
        rec7_v763['screen_snapshot_binding'] = screen_binding(rec7_v763)
        validate_wled_gpu_record(rec7_v763, pkg, binding)

        rec7_v764 = dict(rec7)
        rec7_v764['kernel_sha256'] = PERIPH_V764_KERNEL_SHA
        rec7_v764['screen_snapshot_binding'] = screen_binding(rec7_v764)
        validate_wled_gpu_record(rec7_v764, pkg, binding)

        rec7_v765 = dict(rec7)
        rec7_v765['kernel_sha256'] = PERIPH_V765_KERNEL_SHA
        rec7_v765['screen_snapshot_binding'] = screen_binding(rec7_v765)
        validate_wled_gpu_record(rec7_v765, pkg, binding)

        rec7_v766 = dict(rec7)
        rec7_v766['kernel_sha256'] = PERIPH_V766_KERNEL_SHA
        rec7_v766['screen_snapshot_binding'] = screen_binding(rec7_v766)
        validate_wled_gpu_record(rec7_v766, pkg, binding)

        rec7_v767 = dict(rec7)
        rec7_v767['kernel_sha256'] = PERIPH_V767_KERNEL_SHA
        rec7_v767['screen_snapshot_binding'] = screen_binding(rec7_v767)
        validate_wled_gpu_record(rec7_v767, pkg, binding)

        rec7_v768 = dict(rec7)
        rec7_v768['kernel_sha256'] = PERIPH_V768_KERNEL_SHA
        rec7_v768['screen_snapshot_binding'] = screen_binding(rec7_v768)
        validate_wled_gpu_record(rec7_v768, pkg, binding)

        rec7_v769 = dict(rec7)
        rec7_v769['kernel_sha256'] = PERIPH_V769_KERNEL_SHA
        rec7_v769['screen_snapshot_binding'] = screen_binding(rec7_v769)
        validate_wled_gpu_record(rec7_v769, pkg, binding)

        rec7_v770 = dict(rec7)
        rec7_v770['kernel_sha256'] = PERIPH_V770_KERNEL_SHA
        rec7_v770['screen_snapshot_binding'] = screen_binding(rec7_v770)
        validate_wled_gpu_record(rec7_v770, pkg, binding)

        rec7_v771 = dict(rec7)
        rec7_v771['kernel_sha256'] = PERIPH_V771_KERNEL_SHA
        rec7_v771['screen_snapshot_binding'] = screen_binding(rec7_v771)
        validate_wled_gpu_record(rec7_v771, pkg, binding)

        rec7_v772 = dict(rec7)
        rec7_v772['kernel_sha256'] = PERIPH_V772_KERNEL_SHA
        rec7_v772['screen_snapshot_binding'] = screen_binding(rec7_v772)
        validate_wled_gpu_record(rec7_v772, pkg, binding)

        rec7_v773 = dict(rec7)
        rec7_v773['kernel_sha256'] = PERIPH_V773_KERNEL_SHA
        rec7_v773['screen_snapshot_binding'] = screen_binding(rec7_v773)
        validate_wled_gpu_record(rec7_v773, pkg, binding)

        rec7_v774 = dict(rec7)
        rec7_v774['kernel_sha256'] = PERIPH_V774_KERNEL_SHA
        rec7_v774['screen_snapshot_binding'] = screen_binding(rec7_v774)
        validate_wled_gpu_record(rec7_v774, pkg, binding)
        rec7_v775 = dict(rec7)
        rec7_v775['kernel_sha256'] = PERIPH_V775_KERNEL_SHA
        rec7_v775['screen_snapshot_binding'] = screen_binding(rec7_v775)
        validate_wled_gpu_record(rec7_v775, pkg, binding)


if __name__ == '__main__':
    unittest.main(verbosity=2)
