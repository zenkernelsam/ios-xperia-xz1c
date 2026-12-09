"""Fault replay for prerequisites and live diagnostic failures; no device access."""
import hashlib
import copy
import json
import os
import subprocess
import tempfile
import unittest
from pathlib import Path
from types import SimpleNamespace
from unittest.mock import Mock, patch
from clock_evidence import verify as verify_clock
from owner_metadata import verify as verify_owner
from gpu_pixels import verify as verify_gpu
from run_trial import DiagnosticPolicy, prerequisites
from package_trial import GALLIUM_POSTER_TARGETS,gallium_backend_environment,gallium_poster_environment,gallium_springboard_environment,validate_wled_gpu_ram,validate_wled_gpu_record,wallpaper_shim_environment
from diagnostic_candidate import WLED_KERNEL_SHA, WLED_MARKER, WLED_VERSION, configuration, verify_record, verify_wled_kernel
from ram_library import require_same_library,load as load_ram
from readonly_pixels import verify as verify_readonly,expected_hash as readonly_hash
from exception_evidence import inspect_scope,verify_renderer


class FastbootPollingAndGuardTests(unittest.TestCase):
    def test_wait_return_uses_5s_poll_interval_and_deduplicates_devices(self):
        from controller import FASTBOOT_POLL_INTERVAL_SECONDS, LiveOps
        self.assertEqual(FASTBOOT_POLL_INTERVAL_SECONDS, 5)
        now = [0.0]
        ops = LiveOps(Mock())
        ops.lines = lambda: []
        ops.check_stop = lambda: None
        calls = []
        def command(argv, timeout=15, label='command'):
            calls.append((now[0], label, [str(x) for x in argv[1:]]))
            if str(argv[1]) == 'devices':
                return 'HA2A1PT2 fastboot\n' if now[0] < 2 else 'BH905ND69G fastboot\nHA2A1PT2 fastboot\n'
            self.assertEqual([str(x) for x in argv[1:]], ['-s', 'BH905ND69G', 'getvar', 'version-bootloader'])
            return 'version-bootloader: test\n'
        ops.command = command
        def sleep(seconds):
            now[0] += seconds
        with patch('controller.time.monotonic', side_effect=lambda: now[0]), \
                patch('controller.time.sleep', side_effect=sleep):
            returned, _, elapsed = ops.wait_return(Mock(token='0' * 16), 60)
        self.assertTrue(returned)
        self.assertGreaterEqual(elapsed, 30)
        device_calls = [c for c in calls if c[2] == ['devices']]
        getvar_calls = [c for c in calls if 'getvar' in c[2]]
        self.assertEqual([c[1] for c in device_calls], ['return_inventory'] * len(device_calls))
        self.assertGreaterEqual(len(device_calls), 7)
        self.assertEqual(len(getvar_calls), 2)
        self.assertLessEqual(len(getvar_calls), 2)
        for prev, curr in zip(device_calls, device_calls[1:]):
            self.assertGreaterEqual(curr[0] - prev[0], 5.0 - 1e-6)
        self.assertGreaterEqual(getvar_calls[1][0] - getvar_calls[0][0], 30.0 - 1e-6)

    def test_observe_fastboot_defaults_to_5s_poll_interval(self):
        import observe_fastboot
        now = [100.0]
        sleeps = []
        assert_calls = []
        def fake_sleep(seconds):
            sleeps.append(seconds)
            now[0] += seconds
        def fake_command(self, argv, timeout=15, label='command'):
            if label == 'process_preflight':
                return '[]'
            return 'BH905ND69G\n'
        def fake_assert_fastboot(self):
            assert_calls.append(now[0])
        with tempfile.TemporaryDirectory() as tmp:
            out_dir = Path(tmp) / 'health'
            with patch('observe_fastboot.LiveLock', return_value=Mock()), \
                    patch('observe_fastboot.LiveOps.command', fake_command), \
                    patch('observe_fastboot.LiveOps.assert_fastboot', fake_assert_fastboot), \
                    patch('observe_fastboot.time.monotonic', side_effect=lambda: now[0]), \
                    patch('observe_fastboot.time.sleep', side_effect=fake_sleep):
                report = observe_fastboot.observe(out_dir)
            self.assertEqual(report['result'], 'PASS')
            self.assertGreaterEqual(report['continuous_health_seconds'], 30)
            self.assertEqual(sleeps, [5] * len(sleeps))
            self.assertEqual(len(assert_calls), 7)

    def test_guarded_xperable_checks_python_libusb_before_fastboot(self):
        from controller import resolve_bash
        bash = resolve_bash()
        script = Path(__file__).resolve().parent / 'guarded_xperable.sh'
        with tempfile.TemporaryDirectory() as tmp:
            tmp_path = Path(tmp)
            marker = tmp_path / 'fastboot_called.txt'
            fake_fastboot = tmp_path / 'fastboot'
            fake_fastboot.write_text(f'#!/bin/sh\necho called > "{marker.as_posix()}"\nexit 0\n', encoding='utf-8', newline='\n')
            fake_py = tmp_path / 'bad_python.sh'
            fake_py.write_text('#!/bin/sh\nexit 1\n', encoding='utf-8', newline='\n')
            os.chmod(fake_fastboot, 0o755)
            os.chmod(fake_py, 0o755)
            env = dict(os.environ, MSYS_NO_PATHCONV='1',
                       PATH=f"{tmp_path}{os.pathsep}{os.environ.get('PATH', '')}",
                       LILAC_PYTHON=fake_py.as_posix())
            for extra in (['--verified-sony-only', '-B'], ['-B']):
                with self.subTest(args=extra):
                    proc = subprocess.run([str(bash), str(script), *extra],
                                          capture_output=True, text=True, env=env, timeout=20)
                    self.assertEqual(proc.returncode, 11)
                    self.assertIn('REFUSE:', proc.stderr)
                    self.assertFalse(marker.exists(), 'fastboot must not be called before Python/libusb preflight')

    def test_wait_return_getvar_diet_detects_midwindow_loss_and_exit_health_failure(self):
        from controller import LiveOps
        from policy import Refuse
        # Mid-window disappearance must trigger LOST after 1 entry getvar.
        now = [0.0]
        journal = Mock()
        ops = LiveOps(journal)
        ops.lines = lambda: []
        ops.check_stop = lambda: None
        getvars = []
        def cmd_lost(argv, timeout=15, label='command'):
            if str(argv[1]) == 'devices':
                return 'BH905ND69G fastboot\nHA2A1PT2 fastboot\n' if 5 <= now[0] < 15 else 'HA2A1PT2 fastboot\n'
            getvars.append(now[0])
            return 'version-bootloader: test\n'
        ops.command = cmd_lost
        with patch('controller.time.monotonic', side_effect=lambda: now[0]), \
                patch('controller.time.sleep', side_effect=lambda s: now.__setitem__(0, now[0] + s)):
            returned, _, _ = ops.wait_return(Mock(token='0' * 16), 60)
        self.assertFalse(returned)
        self.assertEqual(len(getvars), 1)
        self.assertTrue(any(c.args and c.args[0] == 'FASTBOOT_UNSTABLE' for c in journal.event.call_args_list))

        # Exit health check failure after 30s must NOT report STABLE.
        now = [0.0]
        ops2 = LiveOps(Mock())
        ops2.lines = lambda: []
        ops2.check_stop = lambda: None
        getvars2 = []
        def cmd_exit_fail(argv, timeout=15, label='command'):
            if str(argv[1]) == 'devices':
                return 'BH905ND69G fastboot\nHA2A1PT2 fastboot\n'
            getvars2.append(now[0])
            if len(getvars2) == 2:
                raise Refuse('health failed on exit probe')
            return 'version-bootloader: test\n'
        ops2.command = cmd_exit_fail
        with patch('controller.time.monotonic', side_effect=lambda: now[0]), \
                patch('controller.time.sleep', side_effect=lambda s: now.__setitem__(0, now[0] + s)):
            returned2, _, _ = ops2.wait_return(Mock(token='0' * 16), 60)
        self.assertFalse(returned2)
        self.assertEqual(len(getvars2), 2)

    def test_guarded_xperable_skip_health_getvar_keeps_usb_guard_and_default_probes(self):
        from controller import resolve_bash
        bash = resolve_bash()
        script = Path(__file__).resolve().parent / 'guarded_xperable.sh'
        with tempfile.TemporaryDirectory() as tmp:
            tmp_path = Path(tmp)
            fb_log = tmp_path / 'fastboot.log'
            fake_fb = tmp_path / 'fastboot'
            fake_fb.write_text(
                f'#!/bin/sh\necho "$*" >> "{fb_log.as_posix()}"\necho "version-bootloader: test"\nexit 0\n',
                encoding='utf-8', newline='\n')
            fake_py = tmp_path / 'fake_python.sh'
            fake_py.write_text(
                '#!/bin/sh\nif [ "$1" = "-B" ] && [ "$2" = "-c" ]; then exit 0; fi\necho "WRONG_SERIAL"\nexit 0\n',
                encoding='utf-8', newline='\n')
            os.chmod(fake_fb, 0o755)
            os.chmod(fake_py, 0o755)
            env = dict(os.environ, MSYS_NO_PATHCONV='1',
                       PATH=f"{tmp_path}{os.pathsep}{os.environ.get('PATH', '')}",
                       LILAC_PYTHON=fake_py.as_posix())
            # With --skip-health-getvar: no fastboot getvar, still enforces sony_usb_guard serial == BH905ND69G.
            proc_skip = subprocess.run(
                [str(bash), str(script), '--verified-sony-only', '--skip-health-getvar', '-B'],
                capture_output=True, text=True, env=env, timeout=20)
            self.assertEqual(proc_skip.returncode, 12, f'stderr={proc_skip.stderr!r} stdout={proc_skip.stdout!r}')
            self.assertIn('REFUSE: audited Sony USB identity=WRONG_SERIAL', proc_skip.stderr)
            self.assertFalse(fb_log.exists(), 'fastboot getvar should be skipped when --skip-health-getvar is set')
            # Standalone --verified-sony-only (without --skip-health-getvar) still runs fastboot getvar.
            proc_default = subprocess.run(
                [str(bash), str(script), '--verified-sony-only', '-B'],
                capture_output=True, text=True, env=env, timeout=20)
            self.assertEqual(proc_default.returncode, 12)
            self.assertTrue(fb_log.exists())
            self.assertIn('-s BH905ND69G getvar version-bootloader', fb_log.read_text(encoding='utf-8'))

    def test_single_fastboot_session_total_getvar_budget_le_4(self):
        from controller import LiveOps
        # Phase 1: previous cycle wait_return() in the same fastboot session.
        session_getvars = []
        now = [0.0]
        ops_ret = LiveOps(Mock())
        ops_ret.lines = lambda: []
        ops_ret.check_stop = lambda: None
        def ret_cmd(argv, timeout=15, label='command'):
            args = [str(x) for x in argv[1:]]
            if args == ['devices']:
                return 'BH905ND69G fastboot\nHA2A1PT2 fastboot\n'
            if 'getvar' in args:
                session_getvars.append(('wait_return', args))
                return 'version-bootloader: test\n'
            raise AssertionError(f'unexpected argv {args}')
        ops_ret.command = ret_cmd
        with patch('controller.time.monotonic', side_effect=lambda: now[0]), \
                patch('controller.time.sleep', side_effect=lambda s: now.__setitem__(0, now[0] + s)):
            returned, _, _ = ops_ret.wait_return(Mock(token='0' * 16), 60)
        self.assertTrue(returned)
        self.assertLessEqual(len(session_getvars), 2)

        # Phase 2: next cycle pre-patch assert_fastboot -> patch -> post-patch assert_fastboot.
        ops_next = LiveOps(Mock())
        ops_next.check_stop = lambda: None
        patch_argvs = []
        def next_cmd(argv, timeout=15, label='command'):
            args = [str(x) for x in argv[1:]]
            if label == 'host_process_preflight':
                return '[]'
            if label == 'inventory':
                return 'BH905ND69G fastboot\nHA2A1PT2 fastboot\n'
            if label == 'health':
                session_getvars.append(('next_cycle_health', args))
                return 'version-bootloader: test\n'
            if label == 'patch':
                patch_argvs.append([str(x) for x in argv])
                if '--skip-health-getvar' not in args:
                    session_getvars.append(('guarded_xperable', ['-s', 'BH905ND69G', 'getvar', 'version-bootloader']))
                return 'LinuxLoader patched successfully\nVerifiedBootDxe patched successfully\n'
            raise AssertionError(f'unexpected label {label}')
        ops_next.command = next_cmd
        with patch('sony_usb_guard.validate_inputs'), patch('controller.active_tool_processes', return_value=[]):
            ops_next.assert_fastboot()
            ops_next.patch()
            pre_xperable_getvars = len(session_getvars)
            ops_next.assert_fastboot()
            # Standalone ops.patch() without prior assert_fastboot() must NOT pass --skip-health-getvar.
            ops_standalone = LiveOps(Mock())
            ops_standalone.check_stop = lambda: None
            standalone_argvs = []
            def standalone_cmd(argv, timeout=15, label='command'):
                if label == 'host_process_preflight':
                    return '[]'
                standalone_argvs.append([str(x) for x in argv])
                return 'LinuxLoader patched successfully\nVerifiedBootDxe patched successfully\n'
            ops_standalone.command = standalone_cmd
            ops_standalone.patch()
        self.assertIn('--skip-health-getvar', patch_argvs[0])
        self.assertNotIn('--skip-health-getvar', standalone_argvs[0])
        self.assertEqual(pre_xperable_getvars, 3)
        self.assertLessEqual(len(session_getvars), 4)
        self.assertEqual(len(session_getvars), 4)


class Gates(unittest.TestCase):
    def test_gallium_springboard_opt_in_env_and_cmdline_budget(self):
        base='sweetenv=backboardd:DYLD_INSERT_LIBRARIES=/dev/sglram/m,SWEETGL_TRACE=1,SWEETGL_TEST=1;SpringBoard:DYLD_INSERT_LIBRARIES=/dev/sglram/g,GEO_FIX=1,GEO_GRID=1'
        bb_only=gallium_backend_environment(base)
        self.assertEqual(bb_only,'sweetenv=backboardd:DYLD_INSERT_LIBRARIES=/dev/sglram/m,SWEETGL_TEST=1,SWEET_METAL_BACKEND=gallium;SpringBoard:DYLD_INSERT_LIBRARIES=/dev/sglram/g,GEO_FIX=1,GEO_GRID=1')
        sb=gallium_springboard_environment(bb_only)
        expected='sweetenv=backboardd:DYLD_INSERT_LIBRARIES=/dev/sglram/m,SWEETGL_TEST=1,SWEET_METAL_BACKEND=gallium;SpringBoard:DYLD_INSERT_LIBRARIES=/dev/sglram/g:/dev/sglram/m,GEO_FIX=1,GEO_GRID=1,SWEET_METAL_BACKEND=gallium'
        self.assertEqual(sb,expected)
        self.assertEqual(gallium_springboard_environment(sb),expected)
        path=Path(__file__).resolve().parents[2]/'build/gallium-m7-r2-20261205/ram/manifest.json'
        if not path.is_file():self.skipTest('gallium-m7-r2 RAM unavailable')
        raw=path.read_bytes();package=json.loads(raw)
        binding=dict(library_sha256=package['library_sha256'],blob_sha256=package['blob_sha256'],manifest_sha256=hashlib.sha256(raw).hexdigest())
        self.assertEqual(validate_wled_gpu_ram(package,binding),'gles')
        from scanout_snapshot import binding as screen_binding
        from numeric_boot_args import PARSER_SHA
        rec={'version':739,'kernel_sha256':'91d10a6e11eee6c2cc49525bdb77142fa62c58afaddc426f5ec16ab8e409a30b',
             'diagnostic_binding':configuration(739)['binding'],
             'source_revision':configuration(739)['binding']['manifest_sha256'],
             'display_geometry_binding':{'profile':'xz1c-native-2x','parser_sha256':PARSER_SHA,'required_boot_arguments':{'sweetfb_native':1,'sf2x':0}},
             'native_grid_control':{'mode':'fitted','revision':1},
             'screen_capture_after_seconds':150,'wallpaper_shim_binding':package['wallpaper_shim_binding'],
             'metal_backend_mode':'gallium','gallium_springboard':True,'cmdline':'serial=3 sfscreen=1 sweetfb_noconsole=1 sf2x=0 sweetfb_native=1 '+sb}
        rec['screen_snapshot_binding']=screen_binding(rec)
        validate_wled_gpu_record(rec,package,binding)
        bad=dict(rec);bad.pop('metal_backend_mode')
        with self.assertRaises(AssertionError):validate_wled_gpu_record(bad,package,binding)
    def test_gallium_poster_opt_in_env_and_cmdline_budget(self):
        base='sweetenv=backboardd:DYLD_INSERT_LIBRARIES=/dev/sglram/m,SWEETGL_TRACE=1,SWEETGL_TEST=1;SpringBoard:DYLD_INSERT_LIBRARIES=/dev/sglram/g,GEO_FIX=1'
        bb_only=gallium_backend_environment(base)
        for target in GALLIUM_POSTER_TARGETS:
            p=gallium_poster_environment(bb_only,target)
            expected=bb_only+f';{target}:DYLD_INSERT_LIBRARIES=/dev/sglram/m,SWEET_METAL_BACKEND=gallium'
            self.assertEqual(p,expected)
            self.assertEqual(gallium_poster_environment(p,target),expected)
        merged=gallium_poster_environment(bb_only+';CollectionsPoster:DYLD_INSERT_LIBRARIES=/dev/sglram/w','CollectionsPoster')
        self.assertEqual(merged,bb_only+';CollectionsPoster:DYLD_INSERT_LIBRARIES=/dev/sglram/w:/dev/sglram/m,SWEET_METAL_BACKEND=gallium')
        with self.assertRaises(AssertionError):
            gallium_poster_environment(bb_only,'UnknownPoster')
        path=Path(__file__).resolve().parents[2]/'build/gallium-m7-r4-20261206/ram/manifest.json'
        if not path.is_file():self.skipTest('gallium-m7-r4 RAM unavailable')
        raw=path.read_bytes();package=json.loads(raw)
        binding=dict(library_sha256=package['library_sha256'],blob_sha256=package['blob_sha256'],manifest_sha256=hashlib.sha256(raw).hexdigest())
        self.assertEqual(validate_wled_gpu_ram(package,binding),'gles')
        from scanout_snapshot import binding as screen_binding
        from numeric_boot_args import PARSER_SHA
        aegir_env=gallium_poster_environment(bb_only,'AegirPoster')
        rec={'version':739,'kernel_sha256':'91d10a6e11eee6c2cc49525bdb77142fa62c58afaddc426f5ec16ab8e409a30b',
             'diagnostic_binding':configuration(739)['binding'],
             'source_revision':configuration(739)['binding']['manifest_sha256'],
             'display_geometry_binding':{'profile':'xz1c-native-2x','parser_sha256':PARSER_SHA,'required_boot_arguments':{'sweetfb_native':1,'sf2x':0}},
             'native_grid_control':{'mode':'fitted','revision':2},
             'screen_capture_after_seconds':150,'wallpaper_shim_binding':package['wallpaper_shim_binding'],
             'metal_backend_mode':'gallium','gallium_poster':'AegirPoster',
             'cmdline':'serial=3 sfscreen=1 sweetfb_noconsole=1 sf2x=0 sweetfb_native=1 '+aegir_env}
        rec['screen_snapshot_binding']=screen_binding(rec)
        validate_wled_gpu_record(rec,package,binding)
        bad=dict(rec);bad.pop('metal_backend_mode')
        with self.assertRaises(AssertionError):validate_wled_gpu_record(bad,package,binding)
        bad=dict(rec);bad['gallium_springboard']=True
        with self.assertRaises(AssertionError):validate_wled_gpu_record(bad,package,binding)
        bad=dict(rec);bad['gallium_poster']='BadPoster'
        with self.assertRaises(AssertionError):validate_wled_gpu_record(bad,package,binding)
    def test_gallium_m8_r1_coexistent_ram_admitted(self):
        path=Path(__file__).resolve().parents[2]/'build/gallium-m8-r1-20261206/ram/manifest.json'
        if not path.is_file():self.skipTest('gallium-m8-r1 RAM unavailable')
        raw=path.read_bytes();package=json.loads(raw)
        binding=dict(library_sha256=package['library_sha256'],blob_sha256=package['blob_sha256'],manifest_sha256=hashlib.sha256(raw).hexdigest())
        self.assertEqual(validate_wled_gpu_ram(package,binding),'gles')
        self.assertTrue(package.get('wallpaper_shim_alias_w_verified'))
        self.assertEqual(package['helper_sha256'],'ee7a3207f26af5e9106cbd98c74392153b11a2d345386964db131110a2a6153c')
    def test_wallpaper_shim_r1_permanent_gles_ram_and_env_coexistence(self):
        base='sweetenv=backboardd:DYLD_INSERT_LIBRARIES=/dev/sglram/m,SWEETGL_TRACE=1,SWEETGL_TEST=1;SpringBoard:DYLD_INSERT_LIBRARIES=/dev/sglram/g,GEO_FIX=1,GEO_GRID=1'
        self.assertEqual(wallpaper_shim_environment(base),base+';CollectionsPoster:DYLD_INSERT_LIBRARIES=/dev/sglram/w')
        coexist=base+';CollectionsPoster:DYLD_INSERT_LIBRARIES=/dev/sglram/e'
        self.assertEqual(wallpaper_shim_environment(coexist),base+';CollectionsPoster:DYLD_INSERT_LIBRARIES=/dev/sglram/w:/dev/sglram/e')
        self.assertEqual(wallpaper_shim_environment(wallpaper_shim_environment(coexist)),base+';CollectionsPoster:DYLD_INSERT_LIBRARIES=/dev/sglram/w:/dev/sglram/e')
        path=Path(__file__).resolve().parents[2]/'build/wallpaper-shim-r1-20261205/ram/manifest.json'
        if not path.is_file():self.skipTest('wallpaper-shim-r1 RAM unavailable')
        raw=path.read_bytes();package=json.loads(raw)
        binding=dict(library_sha256=package['library_sha256'],blob_sha256=package['blob_sha256'],manifest_sha256=hashlib.sha256(raw).hexdigest())
        self.assertEqual(validate_wled_gpu_ram(package,binding),'gles')
        for key,value in [('revision',2),('target_process','AegirPoster'),
            ('selector','+[WKWallpaperBundle other:]'),('target_logical_screen_class','393w-852h@3x~iphone'),
            ('preserves_display_geometry',False),('zero_log',False),('host_asan_ubsan_passed',False),
            ('library_sha256','0'*64)]:
            bad=copy.deepcopy(package);bad['wallpaper_shim_binding'][key]=value
            with self.subTest(field=key),self.assertRaises(AssertionError):validate_wled_gpu_ram(bad,binding)
        bad=copy.deepcopy(package);bad['wallpaper_shim_alias_w_verified']=False
        with self.assertRaises(AssertionError):validate_wled_gpu_ram(bad,binding)
        for key in ('blob_sha256','manifest_sha256','library_sha256'):
            bad=dict(binding);bad[key]='0'*64
            with self.subTest(binding=key),self.assertRaises(AssertionError):validate_wled_gpu_ram(package,bad)
        with self.assertRaises(AssertionError):
            validate_wled_gpu_record(dict(version=WLED_VERSION,kernel_sha256=WLED_KERNEL_SHA),package,binding)
    def test_wallpaper_screenclass_r1_shim_validates_exact_contract_and_preserves_geometry(self):
        path=Path(__file__).resolve().parents[2]/'build/wallpaper-screenclass-r1-20261204/ram/manifest.json'
        if not path.is_file():self.skipTest('wallpaper-screenclass-r1 RAM unavailable')
        raw=path.read_bytes();package=json.loads(raw)
        binding=dict(library_sha256=package['library_sha256'],blob_sha256=package['blob_sha256'],manifest_sha256=hashlib.sha256(raw).hexdigest())
        self.assertEqual(validate_wled_gpu_ram(package,binding),'poster')
        for key,value in [('target_process','AegirPoster'),('original_Metal_registry_probe',True),
            ('collections_poster_observer',False),('collections_poster_observer_revision',2),
            ('collections_poster_observer_readonly',True),('collections_poster_observer_max_line_bytes',255),
            ('collections_poster_observer_apis',18),('collections_poster_observer_interpose_pairs',1),
            ('wallpaper_screenclass_shim',False),('wallpaper_screenclass_shim_revision',2),
            ('wallpaper_screenclass_shim_target','393w-852h@3x~iphone'),
            ('wallpaper_screenclass_shim_preserves_display_geometry',False),('program_cache_prime',True)]:
            bad=copy.deepcopy(package);bad['exception_observer'][key]=value
            with self.subTest(field=key),self.assertRaises(AssertionError):validate_wled_gpu_ram(bad,binding)
        for key in ('blob_sha256','manifest_sha256','library_sha256'):
            bad=dict(binding);bad[key]='0'*64
            with self.subTest(binding=key),self.assertRaises(AssertionError):validate_wled_gpu_ram(package,bad)
    def test_collections_poster_r2_observer_drops_register_device_and_keeps_readonly_policy(self):
        path=Path(__file__).resolve().parents[2]/'build/collections-poster-r2-20261204/ram/manifest.json'
        if not path.is_file():self.skipTest('CollectionsPoster r2 RAM unavailable')
        raw=path.read_bytes();package=json.loads(raw)
        binding=dict(library_sha256=package['library_sha256'],blob_sha256=package['blob_sha256'],manifest_sha256=hashlib.sha256(raw).hexdigest())
        self.assertEqual(validate_wled_gpu_ram(package,binding),'poster')
        for key,value in [('target_process','AegirPoster'),('original_Metal_registry_probe',True),
            ('collections_poster_observer',False),('collections_poster_observer_revision',1),
            ('collections_poster_observer_readonly',False),('collections_poster_observer_max_line_bytes',255),
            ('collections_poster_observer_apis',17),('collections_poster_observer_interpose_pairs',1),
            ('program_cache_prime',True)]:
            bad=copy.deepcopy(package);bad['exception_observer'][key]=value
            with self.subTest(field=key),self.assertRaises(AssertionError):validate_wled_gpu_ram(bad,binding)
        for key in ('blob_sha256','manifest_sha256','library_sha256'):
            bad=dict(binding);bad[key]='0'*64
            with self.subTest(binding=key),self.assertRaises(AssertionError):validate_wled_gpu_ram(package,bad)
    def test_collections_poster_r1_observer_keeps_short_registration_and_readonly_policy(self):
        path=Path(__file__).resolve().parents[2]/'build/collections-poster-r1-20261204/ram/manifest.json'
        if not path.is_file():self.skipTest('CollectionsPoster r1 RAM unavailable')
        raw=path.read_bytes();package=json.loads(raw)
        binding=dict(library_sha256=package['library_sha256'],blob_sha256=package['blob_sha256'],manifest_sha256=hashlib.sha256(raw).hexdigest())
        self.assertEqual(validate_wled_gpu_ram(package,binding),'poster')
        for key,value in [('target_process','AegirPoster'),('collections_poster_observer',False),
            ('collections_poster_observer_revision',2),('collections_poster_observer_readonly',False),
            ('collections_poster_observer_max_line_bytes',255),('collections_poster_observer_apis',16),
            ('program_cache_prime',True)]:
            bad=copy.deepcopy(package);bad['exception_observer'][key]=value
            with self.subTest(field=key),self.assertRaises(AssertionError):validate_wled_gpu_ram(bad,binding)
        for key in ('blob_sha256','manifest_sha256','library_sha256'):
            bad=dict(binding);bad[key]='0'*64
            with self.subTest(binding=key),self.assertRaises(AssertionError):validate_wled_gpu_ram(package,bad)
    def test_poster_container_r5_reader_keeps_full_native_suite_and_readonly_policy(self):
        path=Path(__file__).resolve().parents[2]/'build/poster-container-r5-20261204/ram/manifest.json'
        if not path.is_file():self.skipTest('Container snapshot r5 RAM unavailable')
        raw=path.read_bytes();package=json.loads(raw)
        binding=dict(library_sha256=package['library_sha256'],blob_sha256=package['blob_sha256'],manifest_sha256=hashlib.sha256(raw).hexdigest())
        self.assertEqual(validate_wled_gpu_ram(package,binding),'native')
        for key,value in [('poster_container_snapshot_revision',4),('poster_container_snapshot_readonly',False),
            ('poster_container_snapshot_changes_UI_policy',True),('poster_container_snapshot_roots',4),
            ('poster_container_snapshot_max_bytes',1048577),('poster_container_snapshot_inner_max_roots',17),
            ('poster_container_snapshot_inner_max_entries',1025),('poster_container_snapshot_inner_max_files',65),
            ('poster_container_snapshot_inner_max_bytes',262145),('poster_container_snapshot_inner_max_depth',11),
            ('poster_container_snapshot_atx_max_files',9),('poster_container_snapshot_atx_max_bytes',4194305),
            ('poster_container_snapshot_atx_head_bytes',65),('poster_container_snapshot_after_native21_PNG6',False),
            ('cif10_reference_cases',5),('program_cache_prime',True)]:
            bad=copy.deepcopy(package);bad['exception_observer'][key]=value
            with self.subTest(field=key),self.assertRaises(AssertionError):validate_wled_gpu_ram(bad,binding)
        for key in ('blob_sha256','manifest_sha256','library_sha256'):
            bad=dict(binding);bad[key]='0'*64
            with self.subTest(binding=key),self.assertRaises(AssertionError):validate_wled_gpu_ram(package,bad)

    def test_poster_container_r4_reader_keeps_full_native_suite_and_readonly_policy(self):
        path=Path(__file__).resolve().parents[2]/'build/poster-container-r4-20261203/ram/manifest.json'
        if not path.is_file():self.skipTest('Container snapshot r4 RAM unavailable')
        raw=path.read_bytes();package=json.loads(raw)
        binding=dict(library_sha256=package['library_sha256'],blob_sha256=package['blob_sha256'],manifest_sha256=hashlib.sha256(raw).hexdigest())
        self.assertEqual(validate_wled_gpu_ram(package,binding),'native')
        for key,value in [('poster_container_snapshot_revision',3),('poster_container_snapshot_readonly',False),
            ('poster_container_snapshot_changes_UI_policy',True),('poster_container_snapshot_roots',4),
            ('poster_container_snapshot_max_bytes',1048577),('poster_container_snapshot_inner_max_roots',17),
            ('poster_container_snapshot_inner_max_entries',1025),('poster_container_snapshot_inner_max_files',65),
            ('poster_container_snapshot_inner_max_bytes',262145),('poster_container_snapshot_inner_max_depth',11),
            ('poster_container_snapshot_after_native21_PNG6',False),('cif10_reference_cases',5),('program_cache_prime',True)]:
            bad=copy.deepcopy(package);bad['exception_observer'][key]=value
            with self.subTest(field=key),self.assertRaises(AssertionError):validate_wled_gpu_ram(bad,binding)
        for key in ('blob_sha256','manifest_sha256','library_sha256'):
            bad=dict(binding);bad[key]='0'*64
            with self.subTest(binding=key),self.assertRaises(AssertionError):validate_wled_gpu_ram(package,bad)

    def test_poster_container_r3_reader_keeps_full_native_suite_and_readonly_policy(self):
        path=Path(__file__).resolve().parents[2]/'build/poster-container-r3-20261203/ram/manifest.json'
        if not path.is_file():self.skipTest('Container snapshot r3 RAM unavailable')
        raw=path.read_bytes();package=json.loads(raw)
        binding=dict(library_sha256=package['library_sha256'],blob_sha256=package['blob_sha256'],manifest_sha256=hashlib.sha256(raw).hexdigest())
        self.assertEqual(validate_wled_gpu_ram(package,binding),'native')
        for key,value in [('poster_container_snapshot_revision',2),('poster_container_snapshot_readonly',False),
            ('poster_container_snapshot_changes_UI_policy',True),('poster_container_snapshot_roots',5),
            ('poster_container_snapshot_max_bytes',1048577),('poster_container_snapshot_inner_max_files',65),
            ('poster_container_snapshot_inner_max_bytes',262145),('poster_container_snapshot_inner_max_depth',11),
            ('poster_container_snapshot_after_native21_PNG6',False),('cif10_reference_cases',5),('program_cache_prime',True)]:
            bad=copy.deepcopy(package);bad['exception_observer'][key]=value
            with self.subTest(field=key),self.assertRaises(AssertionError):validate_wled_gpu_ram(bad,binding)
        for key in ('blob_sha256','manifest_sha256','library_sha256'):
            bad=dict(binding);bad[key]='0'*64
            with self.subTest(binding=key),self.assertRaises(AssertionError):validate_wled_gpu_ram(package,bad)

    def test_poster_container_reader_keeps_full_native_suite_and_readonly_policy(self):
        path=Path(__file__).resolve().parents[2]/'build/poster-container-r2-20261203/ram/manifest.json'
        if not path.is_file():self.skipTest('Container snapshot RAM unavailable')
        raw=path.read_bytes();package=json.loads(raw)
        binding=dict(library_sha256=package['library_sha256'],blob_sha256=package['blob_sha256'],manifest_sha256=hashlib.sha256(raw).hexdigest())
        self.assertEqual(validate_wled_gpu_ram(package,binding),'native')
        for key,value in [('poster_container_snapshot_readonly',False),('poster_container_snapshot_changes_UI_policy',True),
            ('poster_container_snapshot_roots',5),('poster_container_snapshot_max_bytes',262145),
            ('poster_container_snapshot_after_native21_PNG6',False),('cif10_reference_cases',5),('program_cache_prime',True)]:
            bad=copy.deepcopy(package);bad['exception_observer'][key]=value
            with self.subTest(field=key),self.assertRaises(AssertionError):validate_wled_gpu_ram(bad,binding)
        for key in ('blob_sha256','manifest_sha256','library_sha256'):
            bad=dict(binding);bad[key]='0'*64
            with self.subTest(binding=key),self.assertRaises(AssertionError):validate_wled_gpu_ram(package,bad)

    def test_poster_config_reader_keeps_full_native_suite_and_readonly_policy(self):
        path=Path(__file__).resolve().parents[2]/'build/poster-config-r1-20261128/ram/manifest.json'
        if not path.is_file():self.skipTest('Config snapshot RAM unavailable')
        raw=path.read_bytes();package=json.loads(raw)
        binding=dict(library_sha256=package['library_sha256'],blob_sha256=package['blob_sha256'],manifest_sha256=hashlib.sha256(raw).hexdigest())
        self.assertEqual(validate_wled_gpu_ram(package,binding),'native')
        for key,value in [('poster_config_snapshot_readonly',False),('poster_config_snapshot_changes_UI_policy',True),
            ('poster_config_snapshot_roots',6),('poster_config_snapshot_max_bytes',131073),
            ('poster_config_snapshot_after_native21_PNG6',False),('cif10_reference_cases',5),('program_cache_prime',True)]:
            bad=copy.deepcopy(package);bad['exception_observer'][key]=value
            with self.subTest(field=key),self.assertRaises(AssertionError):validate_wled_gpu_ram(bad,binding)

    def test_current_SSA_poster_requires_own_native_and_PNG_proofs(self):
        path=Path(__file__).resolve().parents[2]/'build/aegir-callee-ssa-r2-20261128/ram/manifest.json'
        if not path.is_file():self.skipTest('Current SSA original observer RAM unavailable')
        raw=path.read_bytes();package=json.loads(raw)
        binding=dict(library_sha256=package['library_sha256'],blob_sha256=package['blob_sha256'],manifest_sha256=hashlib.sha256(raw).hexdigest())
        self.assertEqual(validate_wled_gpu_ram(package,binding),'poster')
        for field in ('native_run_token','native_run_log_sha256'):
            bad=copy.deepcopy(package);bad['exception_observer']['prior_native_hardware_proof'][field]='0'*len(bad['exception_observer']['prior_native_hardware_proof'][field])
            with self.subTest(native_field=field),self.assertRaises(AssertionError):validate_wled_gpu_ram(bad,binding)
        for field in ('reference_token','reference_raw_sha256'):
            bad=copy.deepcopy(package);bad['exception_observer']['png_encoder_prior_proof'][field]='0'*len(bad['exception_observer']['png_encoder_prior_proof'][field])
            with self.subTest(PNG_field=field),self.assertRaises(AssertionError):validate_wled_gpu_ram(bad,binding)
        for key,value in [('poster_snapshot_gate_observer',True),('program_cache_prime',True),('registration_only',False)]:
            bad=copy.deepcopy(package);bad['exception_observer'][key]=value
            with self.subTest(observer=key),self.assertRaises(AssertionError):validate_wled_gpu_ram(bad,binding)
        bad=copy.deepcopy(package);bad['exception_observer']['program_cache_scope']['identity']='0'*64
        with self.assertRaises(AssertionError):validate_wled_gpu_ram(bad,binding)
        with self.assertRaises(AssertionError):validate_wled_gpu_ram(package,dict(binding,manifest_sha256='0'*64))

    def test_current_CA_slots_requires_new_sources_and_complete_inventory(self):
        root=Path(__file__).resolve().parents[2]/'build/nir-callee-ssa-ios-r2-20261128'
        for folder,stage in [('gles-ram-r3','gles'),('native-ram-r2','native')]:
            path=root/folder/'manifest.json'
            if not path.is_file():self.skipTest('CA current-slot RAM unavailable')
            raw=path.read_bytes();package=json.loads(raw)
            binding=dict(library_sha256=package['library_sha256'],blob_sha256=package['blob_sha256'],manifest_sha256=hashlib.sha256(raw).hexdigest())
            self.assertEqual(validate_wled_gpu_ram(package,binding),stage)
            for key,value in [('CA_matrix_observation_revision',1),('CA_matrix_current_slots_read_only_revalidation',False)]:
                bad=copy.deepcopy(package);bad['frontend_build_binding'][key]=value
                with self.subTest(stage=stage,field=key),self.assertRaises(AssertionError):validate_wled_gpu_ram(bad,binding)
            for source in ('eagl.c','QuartzCoreMatrixLayout.h'):
                bad=copy.deepcopy(package);bad['frontend_build_binding']['source_files'][source]='0'*64
                with self.subTest(stage=stage,source=source),self.assertRaises(AssertionError):validate_wled_gpu_ram(bad,binding)
            with self.assertRaises(AssertionError):validate_wled_gpu_ram(package,dict(binding,blob_sha256='0'*64))
            if stage=='native':
                for key,value in [('program_cache_prime',True),('cif10_reference_cases',5),('cif10_export_pacing_microseconds',1)]:
                    bad=copy.deepcopy(package);bad['exception_observer'][key]=value
                    with self.subTest(stage=stage,field=key),self.assertRaises(AssertionError):validate_wled_gpu_ram(bad,binding)

    def test_callee_ssa_native_keeps_full_suite_readonly_inventory(self):
        path=Path(__file__).resolve().parents[2]/'build/nir-callee-ssa-ios-r1-20261128/native-ram/manifest.json'
        if not path.is_file():self.skipTest('Callee SSA native RAM unavailable')
        raw=path.read_bytes();package=json.loads(raw)
        binding=dict(library_sha256=package['library_sha256'],blob_sha256=package['blob_sha256'],manifest_sha256=hashlib.sha256(raw).hexdigest())
        self.assertEqual(validate_wled_gpu_ram(package,binding),'native')
        for key,value in [('program_cache_prime',True),('presentation_probe',False),('cif10_reference_cases',5),('cif10_export_pacing_microseconds',1)]:
            bad=copy.deepcopy(package);bad['exception_observer'][key]=value
            with self.subTest(observer=key),self.assertRaises(AssertionError):validate_wled_gpu_ram(bad,binding)
        bad=copy.deepcopy(package);bad['exception_observer']['program_cache_inventory']['conditional_prime']=True
        with self.assertRaises(AssertionError):validate_wled_gpu_ram(bad,binding)
        bad=copy.deepcopy(package);bad['frontend_build_binding']['Mesa_shader_compiler_overlay']['updated_archives']['src/compiler/nir/libnir.a']['after_sha256']='0'*64
        with self.assertRaises(AssertionError):validate_wled_gpu_ram(bad,binding)
        with self.assertRaises(AssertionError):validate_wled_gpu_record(dict(version=WLED_VERSION,kernel_sha256=WLED_KERNEL_SHA),package,binding)

    def test_callee_ssa_gles_requires_exact_archives_and_current_kernel(self):
        path=Path(__file__).resolve().parents[2]/'build/nir-callee-ssa-ios-r1-20261128/gles-ram/manifest.json'
        if not path.is_file():self.skipTest('Callee SSA GLES RAM unavailable')
        raw=path.read_bytes();package=json.loads(raw)
        binding=dict(library_sha256=package['library_sha256'],blob_sha256=package['blob_sha256'],manifest_sha256=hashlib.sha256(raw).hexdigest())
        self.assertEqual(validate_wled_gpu_ram(package,binding),'gles')
        for key,value in [('patch_sha256','0'*64),('source_binding_sha256','0'*64),('sources',{}),('device_operations',1),('link_input_overlay_only',False)]:
            bad=copy.deepcopy(package);bad['frontend_build_binding']['Mesa_shader_compiler_overlay'][key]=value
            with self.subTest(field=key),self.assertRaises(AssertionError):validate_wled_gpu_ram(bad,binding)
        bad=copy.deepcopy(package);bad['frontend_build_binding']['Mesa_shader_compiler_overlay']['updated_archives']['src/compiler/nir/libnir.a']['after_sha256']='0'*64
        with self.assertRaises(AssertionError):validate_wled_gpu_ram(bad,binding)
        with self.assertRaises(AssertionError):validate_wled_gpu_record(dict(version=WLED_VERSION,kernel_sha256=WLED_KERNEL_SHA),package,binding)

    def test_current_r5_conditional_primer_keeps_exact_scope_and_full_groups(self):
        path=Path(__file__).resolve().parents[2]/'build/earth-cache-prime-r1-20261127/ram/manifest.json'
        if not path.is_file():self.skipTest('Current Earth primer RAM unavailable')
        raw=path.read_bytes();package=json.loads(raw)
        binding=dict(library_sha256=package['library_sha256'],blob_sha256=package['blob_sha256'],manifest_sha256=hashlib.sha256(raw).hexdigest())
        self.assertEqual(validate_wled_gpu_ram(package,binding),'native')
        changes=[('context_identity','0'*64),('build_identity','0'*64),('scope_identity','0'*64),
                 ('directory','/private/var/tmp'),('max_prime_entries',9),('max_files',65),
                 ('max_bytes',33554433),('conditional_prime',False),
                 ('native_groups_before_inventory',20),('PNG_cases_before_inventory',5)]
        for key,value in changes:
            bad=copy.deepcopy(package);bad['exception_observer']['program_cache_inventory'][key]=value
            with self.subTest(inventory=key),self.assertRaises(AssertionError):validate_wled_gpu_ram(bad,binding)
        for key,value in [('program_cache_prime',False),('empty_primer_not_dispatched',False),
                          ('cache_inventory_after_complete_native21_PNG6',False),
                          ('cif10_export_pacing_microseconds',1),('cif10_reference_cases',5)]:
            bad=copy.deepcopy(package);bad['exception_observer'][key]=value
            with self.subTest(observer=key),self.assertRaises(AssertionError):validate_wled_gpu_ram(bad,binding)
        for key in ('manifest_sha256','blob_sha256','library_sha256'):
            bad=dict(binding);bad[key]='0'*64
            with self.subTest(binding=key),self.assertRaises(AssertionError):validate_wled_gpu_ram(package,bad)
        with self.assertRaises(AssertionError):
            validate_wled_gpu_record(dict(version=WLED_VERSION,kernel_sha256=WLED_KERNEL_SHA),package,binding)

    def test_logger_kernel_keeps_new_identity_and_prior_kernel_gates(self):
        from diagnostic_candidate import LOG_VERSION,LOG_KERNEL_SHA
        base=configuration(WLED_VERSION);new=configuration(LOG_VERSION)
        self.assertNotEqual(base['binding'],new['binding'])
        self.assertEqual(new['source_hashes']['iokit/Kernel/arm/SweetGPU.cpp'],base['source_hashes']['iokit/Kernel/arm/SweetGPU.cpp'])
        self.assertEqual(set(new['changed_sources']),{'bsd/dev/vermeer_debug.c','bsd/dev/SweetLogTickets.h'})
        record=dict(version=LOG_VERSION,diagnostic_binding=new['binding'],kernel_sha256=LOG_KERNEL_SHA,source_revision=new['binding']['manifest_sha256'])
        self.assertEqual(verify_record(record)['kernel_sha256'],LOG_KERNEL_SHA)
        for bad in (dict(record,kernel_sha256=WLED_KERNEL_SHA),dict(record,version=WLED_VERSION),
                    dict(record,diagnostic_binding=base['binding']),dict(record,source_revision='0'*64)):
            with self.assertRaises(AssertionError):verify_record(bad)
    def test_v732_original_poster_requires_its_actual_native_and_png(self):
        path=Path(__file__).resolve().parents[2]/'build/aegir-log-tickets-r1-20261127/ram/manifest.json'
        if not path.is_file():self.skipTest('Original v732 RAM unavailable')
        raw=path.read_bytes();package=json.loads(raw)
        binding=dict(library_sha256=package['library_sha256'],blob_sha256=package['blob_sha256'],manifest_sha256=hashlib.sha256(raw).hexdigest())
        self.assertEqual(validate_wled_gpu_ram(package,binding),'poster')
        changes=[('prior_native_hardware_proof','version',731),('prior_native_hardware_proof','kernel_sha256',WLED_KERNEL_SHA),
                 ('prior_native_hardware_proof','native_run_token','1e1bf33f91081ea2'),
                 ('prior_native_hardware_proof','native_tests',package['exception_observer']['prior_native_hardware_proof']['native_tests'][:20]),
                 ('png_encoder_prior_proof','kernel_sha256',WLED_KERNEL_SHA),('png_encoder_prior_proof','reference_raw_sha256','0'*64)]
        for section,key,value in changes:
            bad=copy.deepcopy(package);bad['exception_observer'][section][key]=value
            with self.subTest(section=section,key=key),self.assertRaises(AssertionError):validate_wled_gpu_ram(bad,binding)
        for key in ('blob_sha256','manifest_sha256','library_sha256'):
            bad=dict(binding);bad[key]='0'*64
            with self.subTest(identity=key),self.assertRaises(AssertionError):validate_wled_gpu_ram(package,bad)
    def test_original_command_error_routes_safe_return(self):
        for line, reason in (
            ('SWEET RQUEUE RESULT pid=7 call=1 status=5 error_nil=0 code=9 terminal_getters_only=1','ORIGINAL_METAL_COMMAND_ERROR'),
            ('SWEET RQUEUE CONFIG pid=7 revision=1 installed=0 limit=8','ORIGINAL_RENDER_QUEUE_OBSERVER_REFUSED'),
        ):
            policy=DiagnosticPolicy('0123456789abcdef',[],0)
            policy.feed('SWEET LOOP LIVE proto=1 token=0123456789abcdef',0)
            policy.feed(line,1)
            self.assertEqual(policy.decision(2).reason,reason)
    def test_extension_checkin_and_mip_failure_route_return(self):
        for line,reason in [('CRASH AegirPoster reason ns 7 code 0x3: extension check-in timeout','EXTENSION_CHECKIN_TIMEOUT'),
            ('SWEET METAL MIPS END result=1 formats=0','METAL_MIPMAP_PROBE_FAILED'),
            ('SWEET PCINV END pid=200 phase=B result=-22 files=0','PROGRAM_CACHE_INVENTORY_FAILED'),
            ('SWEET PCINV COMPLETE pid=200 result=-5 verified_before_after=0','PROGRAM_CACHE_INVENTORY_FAILED')]:
            policy=DiagnosticPolicy('0123456789abcdef',[],0);policy.feed('SWEET LOOP LIVE proto=1 token=0123456789abcdef',0);policy.feed(line,1)
            self.assertEqual(policy.recoverable,reason)
    def test_original_native_missing_selector_routes_return(self):
        policy=DiagnosticPolicy('0123456789abcdef',[],0)
        policy.feed('SWEET LOOP LIVE proto=1 token=0123456789abcdef',0)
        policy.feed('SWEET EXCEPTION detail call=1 reason="-[SweetMTLBlitEncoder generateMipmapsForTexture:]: unrecognized selector sent to instance 0x1" observational=1',1)
        self.assertEqual(policy.recoverable,'METAL_API_UNIMPLEMENTED')
        other=DiagnosticPolicy('0123456789abcdef',[],0)
        other.feed('SWEET LOOP LIVE proto=1 token=0123456789abcdef',0)
        other.feed('SWEET EXCEPTION detail call=1 reason="an unrelated application error" observational=1',1)
        self.assertNotEqual(other.recoverable,'METAL_API_UNIMPLEMENTED')
    def test_actual_renderer_metadata_requires_valid_abi_and_nil_identity(self):
        text=('SWEET METAL observer installed renderer=NUNIAegirRenderer limit=32 index_type=Q device_object=1 original_forwarded=1\n'
              'SWEET METAL uniform call=1 index=0 device_nil=1 device_class=nil new_buffer_method=0 metadata_only=1 original_called=1\n')
        self.assertTrue(verify_renderer(text)['all_observed_devices_nil'])
        for changed in (text.replace('index_type=Q','index_type=i'),text.replace('device_class=nil','device_class=MTLDevice'),
                        text.replace('new_buffer_method=0','new_buffer_method=1'),text.replace('index=0','index=3'),
                        text.replace('original_called=1','original_called=0'),text.replace('call=1','call=33')):
            with self.assertRaises(AssertionError):verify_renderer(changed)
    def test_exception_records_preserve_actual_metadata_and_complete_stack(self):
        text=('SWEET EXCEPTION observer installed process=AegirPoster limit=16 original_chain=1\n'
          'SWEET EXCEPTION begin call=1 class=NSException name="NSInvalidArgumentException" reason="missing method" observational=1\n'
          'SWEET EXCEPTION frame call=1 index=0 pc=0x100010000 base=0x100000000 image=e symbol=observe_exception\n'
          'SWEET EXCEPTION frame call=1 index=1 pc=0x180010000 base=0x180000000 image=Foundation symbol=raise\n'
          'SWEET EXCEPTION end call=1 frames=2 original_chain=1\n')
        proof=inspect_scope(text);self.assertEqual(proof['records'][0]['name'],'NSInvalidArgumentException')
        for changed in (text.replace('frames=2','frames=3'),text.replace('original_chain=1','original_chain=0'),
                        text.replace('index=1','index=3'),text.replace('call=1','call=17')):
            with self.assertRaises(AssertionError):inspect_scope(changed)
        wrapped=text.replace('missing method','missing me\nthod').replace('symbol=raise','symbol=ra\nise')
        self.assertEqual(inspect_scope(wrapped)['records'],proof['records'])
        separate=text.replace(' name="NSInvalidArgumentException" reason="missing method" observational=1',
            ' name="NSInvalidArgumentException" observational=1\nSWEET EXCEPTION detail call=1 reason="missing method" observational=1')
        self.assertEqual(inspect_scope(separate)['records'],proof['records'])
        truncated=separate.replace('SWEET EXCEPTION detail call=1 reason="missing method" observational=1\n','')
        with self.assertRaises(AssertionError):inspect_scope(truncated)
        missing=text.replace('SWEET EXCEPTION frame call=1 index=1 pc=0x180010000 base=0x180000000 image=Foundation symbol=raise\n','')
        combined=inspect_scope(missing+text)
        self.assertEqual(len(combined['records']),1)
        self.assertEqual(combined['incomplete_records'][0]['captured_frame_indices'],[0])

    def args(self, **changes):
        values = dict(private_evidence='private', owner_evidence='owner', ready_evidence='ready',
                      cpu_evidence='cpu', rpm_evidence='clock')
        values.update(changes)
        return SimpleNamespace(**values)

    def test_clock_required_for_all_gpu_starting_stages(self):
        for mode in ('owner', 'ready', 'gpu'):
            with self.subTest(mode=mode), patch('run_trial.verify'):
                with self.assertRaises(AssertionError):
                    prerequisites({'trial_mode': mode, 'kernel_sha256': 'kernel'}, self.args(rpm_evidence=None))

    def test_gpu_requires_owner_ready_and_cpu_for_same_kernel(self):
        with patch('run_trial.verify', return_value={}) as stages, patch('run_trial.verify_clock', return_value={}) as clock:
            prerequisites({'version':726,'trial_mode': 'gpu', 'kernel_sha256': 'kernel'}, self.args())
            self.assertEqual(stages.call_args_list, [unittest.mock.call('private', 'private', 'kernel',726),
                unittest.mock.call('owner', 'owner', 'kernel',726), unittest.mock.call('ready', 'ready', 'kernel',726),
                unittest.mock.call('cpu', 'ramcpu', 'kernel',726)])
            clock.assert_called_once_with('clock')

    def test_invalid_clock_blocks_stage(self):
        with patch('run_trial.verify'), patch('run_trial.verify_clock', side_effect=AssertionError('bad clock')):
            with self.assertRaises(AssertionError):
                prerequisites({'trial_mode': 'owner', 'kernel_sha256': 'kernel'}, self.args())

    def test_native_resources_require_complete_matching_GLES_evidence(self):
        record={'version':728,'trial_mode':'gpu','kernel_sha256':'kernel','metal_resources':{'gles_library_sha256':'new'}}
        with patch('run_trial.verify',return_value={}),patch('run_trial.verify_clock'),patch('run_trial.require_same_library'):
            with self.assertRaisesRegex(AssertionError,'full GLES stage'):prerequisites(record,self.args())
        def stage(path,mode,*args):return {'ram_library_binding':{'library_sha256':'old'}} if path=='gles' else {}
        with patch('run_trial.verify',side_effect=stage),patch('run_trial.verify_clock'),patch('run_trial.require_same_library'):
            with self.assertRaises(AssertionError):prerequisites(record,self.args(gles_evidence='gles'))

    def test_positive_and_negative_nonzero_failures_return_after_live(self):
        for line in ('SWEET SG OWN END snap=1 result=1', 'SWEET SG OWN END snap=2 result=-2',
                     'SWEET SCATTER READY END result=3', 'sweetgl: caller selftest -> WRONG phase=map',
                     'SWEET DEPTH32 END result=1', 'SWEET STENCIL8 END result=1', 'SWEET MEMORYLESS END result=1', 'SWEET MULTISAMPLE END result=1', 'SWEET PRESENT PROBE END result=1'):
            with self.subTest(line=line):
                policy = DiagnosticPolicy('0123456789abcdef', [], 30)
                policy.feed(line, 0)
                self.assertEqual(policy.decision(1).kind, 'WAIT')
                policy.feed('SWEET LOOP LIVE proto=1 token=0123456789abcdef', 2)
                policy.feed(line, 3)
                self.assertEqual(policy.decision(3).kind, 'REVISE')

    def test_gpu_minimum_window(self):
        policy = DiagnosticPolicy('0123456789abcdef', ['marker'], 30); policy.minimum = 180
        policy.feed('SWEET LOOP LIVE proto=1 token=0123456789abcdef', 1)
        policy.feed('marker', 2)
        self.assertEqual(policy.decision(50).kind, 'WAIT')
        self.assertEqual(policy.decision(180).kind, 'PASS')

    def test_new_version_cannot_omit_or_change_source_binding(self):
        with self.assertRaises((AssertionError,KeyError)):verify_record({'version':726})
        binding=configuration(726)['binding']
        verify_record({'version':726,'diagnostic_binding':binding})
        changed=json.loads(json.dumps(binding));changed['manifest_sha256']='0'*64
        with self.assertRaises(AssertionError):verify_record({'version':726,'diagnostic_binding':changed})
        screen=configuration(730)
        self.assertEqual(screen['manifest']['base_version'],729)
        self.assertEqual(len(screen['source_hashes']),83)
        self.assertEqual(screen['source_hashes']['iokit/Kernel/arm/SweetGPU.cpp'],configuration(729)['source_hashes']['iokit/Kernel/arm/SweetGPU.cpp'])
        from diagnostic_candidate import WLED_LANE_VERSION, WLED_LANE_KERNEL_SHA
        lane = configuration(WLED_LANE_VERSION)
        self.assertEqual(lane['kernel_sha256'], WLED_LANE_KERNEL_SHA)
        self.assertEqual(lane['source_hashes']['iokit/Kernel/arm/SweetGPU.cpp'], configuration(729)['source_hashes']['iokit/Kernel/arm/SweetGPU.cpp'])
        verify_record(dict(version=WLED_LANE_VERSION, diagnostic_binding=lane['binding'], kernel_sha256=WLED_LANE_KERNEL_SHA, source_revision=lane['binding']['manifest_sha256']))
        from diagnostic_candidate import WLED_STAGE2_VERSION, WLED_STAGE2_KERNEL_SHA
        stage2 = configuration(WLED_STAGE2_VERSION)
        self.assertEqual(stage2['kernel_sha256'], WLED_STAGE2_KERNEL_SHA)
        self.assertEqual(stage2['source_hashes']['iokit/Kernel/arm/SweetGPU.cpp'], configuration(729)['source_hashes']['iokit/Kernel/arm/SweetGPU.cpp'])
        verify_record(dict(version=WLED_STAGE2_VERSION, diagnostic_binding=stage2['binding'], kernel_sha256=WLED_STAGE2_KERNEL_SHA, source_revision=stage2['binding']['manifest_sha256']))
        from diagnostic_candidate import PERIPH_V740_VERSION, PERIPH_V740_KERNEL_SHA
        v740 = configuration(PERIPH_V740_VERSION)
        self.assertEqual(v740['kernel_sha256'], PERIPH_V740_KERNEL_SHA)
        self.assertEqual(v740['source_hashes']['iokit/Kernel/arm/SweetGPU.cpp'], configuration(729)['source_hashes']['iokit/Kernel/arm/SweetGPU.cpp'])
        verify_record(dict(version=PERIPH_V740_VERSION, diagnostic_binding=v740['binding'], kernel_sha256=PERIPH_V740_KERNEL_SHA, source_revision=v740['binding']['manifest_sha256']))
        with self.assertRaises(AssertionError):configuration(741)

    def test_wled_has_its_own_kernel_and_scanout_source_identity(self):
        baseline = configuration(730)
        candidate = configuration(WLED_VERSION)
        record = dict(version=WLED_VERSION, diagnostic_binding=candidate['binding'], kernel_sha256=WLED_KERNEL_SHA,
                      source_revision=candidate['binding']['manifest_sha256'])
        self.assertEqual(verify_record(record)['kernel_sha256'], WLED_KERNEL_SHA)
        self.assertEqual(len(candidate['source_hashes']), len(baseline['source_hashes']) + 2)
        self.assertEqual({name for name, digest in candidate['source_hashes'].items()
                          if baseline['source_hashes'].get(name) != digest}, set(candidate['changed_sources']))
        with self.assertRaises(AssertionError):
            verify_record(dict(record, diagnostic_binding=baseline['binding']))
        with self.assertRaises(AssertionError):
            verify_record(dict(record, kernel_sha256='0'*64))
        with self.assertRaises(AssertionError):
            verify_record(dict(record, source_revision=baseline['binding']['manifest_sha256']))
        with self.assertRaisesRegex(ValueError, 'own diagnostic version'):
            verify_wled_kernel(730, WLED_MARKER)

    def test_wled_gpu_admits_only_pinned_gles9_ram(self):
        package = {'frontend_build_binding': {'CA_matrix_revision': 1, 'GLES_suite_tests': 9}}
        binding = {
            'library_sha256': '0766d5c713a883426e801e6d162bbdc46df79c5bc094ca77a7b6d6462599d607',
            'blob_sha256': '4277931a612742a2eb2e02f67af8c2083116a13686c7594e7d0a3b5e87f0cf27',
            'manifest_sha256': '7c5da6c1025885e8e2c4c988475c138ec2a43d135987b88a316020f26c27cf46',
        }
        self.assertEqual(validate_wled_gpu_ram(package, binding), 'gles')
        new_binding = dict(
            library_sha256='6efabfc0627a8818a8c4c45665459cd33d8ee814f2e50a3f3cdc4813bb254325',
            blob_sha256='25a417018c2febc28f1c72fc14cb0d0a9ab0c4a3ec28536cbcb13406f01b6543',
            manifest_sha256='60680d669f037146a85b0a50e3353c0a2f991ff8be9ff9eedf4f734ef4191281')
        self.assertEqual(validate_wled_gpu_ram(package, new_binding), 'gles')
        with self.assertRaises(AssertionError):
            validate_wled_gpu_ram(package, dict(new_binding, library_sha256=binding['library_sha256']))
        for bad in (dict(package, exception_observer={}), dict(package, metal_resources={}),
                    {'frontend_build_binding': {'CA_matrix_revision': 1, 'GLES_suite_tests': 8}}):
            with self.subTest(package=bad), self.assertRaises(AssertionError):
                validate_wled_gpu_ram(bad, binding)
        with self.assertRaises(AssertionError):
            validate_wled_gpu_ram(package, dict(binding, blob_sha256='0'*64))

    def test_wled_metal_requires_pinned_background_suite(self):
        binding = {
            'blob_sha256': 'cb1960218b50b7d908eda964fad198a9394941c0db5b1af9cee7e84471837b0a',
            'manifest_sha256': '27c39aa515bbfd247012b887a163558421f21bbe38ffce54ce2182be422ad459',
        }
        observer = dict(target_process='backboardd', background_full_suite=True, presentation_probe=True,
                        cif10_reference_cases=6, cif10_reference_shared_encoder=True)
        resources = {'native_presentation_required_tests': 21}
        package = dict(exception_observer=observer, metal_resources=resources)
        self.assertEqual(validate_wled_gpu_ram(package, binding), 'native')
        for bad in (dict(observer, registration_only=True), dict(observer, target_process='AegirPoster'),
                    dict(observer, cif10_reference_cases=5)):
            with self.subTest(observer=bad), self.assertRaises(AssertionError):
                validate_wled_gpu_ram(dict(package, exception_observer=bad), binding)
        with self.assertRaises(AssertionError):
            validate_wled_gpu_ram(package, dict(binding, manifest_sha256='0'*64))

    def test_wled_poster_requires_its_own_native_proof(self):
        binding = {
            'blob_sha256': 'ab1990dfdaef042c06588d21c78fea999195efeff62b62916d95060879e78f3d',
            'manifest_sha256': '1e346d62937f85b21ae807f0164aad7e97c9bb2d94cb79f7e8b05cfc3cd6a4a1',
        }
        observer = dict(target_process='AegirPoster', registration_only=True,
                        prior_native_hardware_proof={'version': WLED_VERSION},
                        png_filter_encoder=True, snapshot_method_observer=True)
        self.assertEqual(validate_wled_gpu_ram({'exception_observer': observer}, binding), 'poster')
        for bad in (dict(observer, prior_native_hardware_proof={'version': 730}),
                    dict(observer, registration_only=False), dict(observer, png_filter_encoder=False)):
            with self.subTest(observer=bad), self.assertRaises(AssertionError):
                validate_wled_gpu_ram({'exception_observer': bad}, binding)

    def test_cache_budget_native_rejects_old_or_mixed_payloads(self):
        manifest = Path(__file__).resolve().parents[2] / 'build/poster-cache-budget-metal-20261124/reference-ram/manifest.json'
        if not manifest.is_file():
            self.skipTest('Local signed cache-budget native RAM is unavailable')
        package = json.loads(manifest.read_bytes())
        binding = dict(library_sha256=package['library_sha256'], blob_sha256=package['blob_sha256'],
                       manifest_sha256=hashlib.sha256(manifest.read_bytes()).hexdigest())
        self.assertEqual(validate_wled_gpu_ram(package, binding), 'native')
        for field in ('library_sha256', 'blob_sha256', 'manifest_sha256'):
            with self.subTest(binding=field), self.assertRaises(AssertionError):
                validate_wled_gpu_ram(package, dict(binding, **{field: '0'*64}))
        mutations = [
            ('metal_resources', 'gles_library_sha256', '0766d5c713a883426e801e6d162bbdc46df79c5bc094ca77a7b6d6462599d607'),
            ('metal_resources', 'library_sha256', '0'*64),
            ('metal_resources', 'source_files', {}),
            ('metal_resources', 'immutable_program_cache_identity', '0'*64),
            ('exception_observer', 'library_sha256', '0'*64),
            ('exception_observer', 'registration_only', True),
            ('exception_observer', 'cif10_reference_cases', 5),
            ('exception_observer', 'program_cache_inventory', dict(package['exception_observer']['program_cache_inventory'], conditional_prime=True)),
        ]
        for owner, field, value in mutations:
            changed = copy.deepcopy(package)
            changed[owner][field] = value
            with self.subTest(owner=owner, field=field), self.assertRaises(AssertionError):
                validate_wled_gpu_ram(changed, binding)
        changed = copy.deepcopy(package)
        changed['frontend_build_binding']['program_cache_build_identity']['build_identity'] = '0'*64
        with self.assertRaises(AssertionError):
            validate_wled_gpu_ram(changed, binding)

    def test_reflected_buffer_candidate_requires_own_full_probe_and_scope(self):
        manifest = Path(__file__).resolve().parents[2] / 'build/buffer-selection-r3-switch-20261125/ram/manifest.json'
        if not manifest.is_file():
            self.skipTest('Local signed reflected-buffer RAM is unavailable')
        package=json.loads(manifest.read_bytes())
        binding=dict(library_sha256=package['library_sha256'],blob_sha256=package['blob_sha256'],
                     manifest_sha256=hashlib.sha256(manifest.read_bytes()).hexdigest())
        self.assertEqual(validate_wled_gpu_ram(package,binding),'native')
        changes=(
            ('metal_resources','library_sha256','0'*64),
            ('metal_resources','missing_required_render_buffers_rejected',False),
            ('exception_observer','render_unused_buffer_binding_probe_revision',1),
            ('exception_observer','render_pipeline_switch_retains_unused_fragment_slot0',False),
            ('exception_observer','program_cache_prime',True),
            ('exception_observer','cif10_reference_cases',5),
        )
        for owner,field,value in changes:
            changed=copy.deepcopy(package);changed[owner][field]=value
            with self.subTest(owner=owner,field=field),self.assertRaises(AssertionError):
                validate_wled_gpu_ram(changed,binding)

    def test_original_reflected_buffer_observer_needs_current_native21_and_png6(self):
        manifest=Path(__file__).resolve().parents[2]/'build/aegir-buffer-selection-r1-20261125/ram/manifest.json'
        if not manifest.is_file():
            self.skipTest('Local signed original reflected-buffer observer is unavailable')
        package=json.loads(manifest.read_bytes())
        binding=dict(library_sha256=package['library_sha256'],blob_sha256=package['blob_sha256'],
                     manifest_sha256=hashlib.sha256(manifest.read_bytes()).hexdigest())
        self.assertEqual(validate_wled_gpu_ram(package,binding),'poster')
        for owner,field,value in (
            ('metal_resources','library_sha256','8feea4593116ffe9187204f5dd4cf4dd48d3027816d4763ecef20da200f86a27'),
            ('exception_observer','snapshot_render_queue_draws_max',9),
            ('exception_observer','snapshot_render_queue_no_extra_GPU_work',False),
            ('exception_observer','png_filter_encoder',False),
            ('exception_observer','quad_route_observer',True),
        ):
            changed=copy.deepcopy(package);changed[owner][field]=value
            with self.subTest(owner=owner,field=field),self.assertRaises(AssertionError):
                validate_wled_gpu_ram(changed,binding)
        changed=copy.deepcopy(package)
        changed['exception_observer']['prior_native_hardware_proof']['native_run_token']='2d1794b225c1a6c1'
        with self.assertRaises(AssertionError):
            validate_wled_gpu_ram(changed,binding)

    def test_timestamp_barrier_native_candidate_requires_its_own_exact_payload(self):
        root=Path(__file__).resolve().parents[2]
        manifest=root/'build/ordered-image-barrier-timestamp-r2-20261126/native-ram/manifest.json'
        if not manifest.is_file():
            self.skipTest('Local signed timestamp barrier native RAM is unavailable')
        package=json.loads(manifest.read_bytes());binding=dict(
            library_sha256=package['library_sha256'],blob_sha256=package['blob_sha256'],
            manifest_sha256=hashlib.sha256(manifest.read_bytes()).hexdigest())
        self.assertEqual(validate_wled_gpu_ram(package,binding),'native')
        for owner,field,value in (
            ('metal_resources','ordered_XR_image_barrier_revision',1),
            ('metal_resources','native_ordered_XR_image_barrier',False),
            ('metal_resources','gles_library_sha256','0'*64),
            ('exception_observer','program_cache_prime',True),
            ('exception_observer','cif10_reference_cases',5),
            ('exception_observer','library_sha256','0'*64),
        ):
            changed=copy.deepcopy(package);changed[owner][field]=value
            with self.subTest(owner=owner,field=field),self.assertRaises(AssertionError):
                validate_wled_gpu_ram(changed,binding)
    def test_cache_budget_primer_is_bound_to_distinct_reviewed_ram(self):
        manifest = Path(__file__).resolve().parents[2] / 'build/poster-cache-budget-metal-prime-20261124/reference-ram/manifest.json'
        if not manifest.is_file():
            self.skipTest('Local signed cache-budget conditional primer RAM is unavailable')
        package = json.loads(manifest.read_bytes())
        binding = dict(library_sha256=package['library_sha256'], blob_sha256=package['blob_sha256'],
                       manifest_sha256=hashlib.sha256(manifest.read_bytes()).hexdigest())
        self.assertEqual(validate_wled_gpu_ram(package, binding), 'native')
        changed = copy.deepcopy(package)
        changed['exception_observer']['program_cache_inventory']['conditional_prime'] = False
        with self.assertRaises(AssertionError):
            validate_wled_gpu_ram(changed, binding)
        changed = copy.deepcopy(package)
        changed['exception_observer']['program_cache_prime'] = False
        with self.assertRaises(AssertionError):
            validate_wled_gpu_ram(changed, binding)
        with self.assertRaises(AssertionError):
            validate_wled_gpu_ram(package, dict(binding, blob_sha256='a8821cead75c078861eed21733c6366b594c8de4a631c3848b8bfd55d3cb66bf'))

    def test_dense_image_barrier_candidate_keeps_exact_payload_and_mapping_flags(self):
        root=Path(__file__).resolve().parents[2]
        base=root/'build/ordered-image-barrier-dense-r5-20261126'
        if not (base/'native-ram/manifest.json').is_file():
            self.skipTest('Local signed dense-image barrier RAM is unavailable')
        from package_trial import validate_wled_gles_ram
        for folder,validate in [('gles-ram',validate_wled_gles_ram),('native-ram',validate_wled_gpu_ram)]:
            raw=(base/folder/'manifest.json').read_bytes()
            package=json.loads(raw)
            binding={'library_sha256':package['library_sha256'],
                     'blob_sha256':package['blob_sha256'],
                     'manifest_sha256':hashlib.sha256(raw).hexdigest()}
            validate(package,binding)
            for key,value in [('ordered_XR_image_barrier_revision',3),
                              ('ordered_XR_dense_driver_images_resolved_from_linked_GL_program',False),
                              ('ordered_XR_unknown_images_SSBO_writes_or_atomics_use_original_barrier',False),
                              ('ordered_XR_first_timestamp_scratch_initialized_by_GPU',False)]:
                altered=copy.deepcopy(package);altered['frontend_build_binding'][key]=value
                with self.subTest(folder=folder,key=key),self.assertRaises(AssertionError):
                    validate(altered,binding)
            for key in ('library_sha256','blob_sha256','manifest_sha256'):
                altered=dict(binding);altered[key]='0'*64
                with self.subTest(folder=folder,identity=key),self.assertRaises(AssertionError):
                    validate(package,altered)
    def test_paced_reference_keeps_exact_identity_and_failure_gates(self):
        p=Path(__file__).resolve().parents[2]/'build/cif10-export-paced-r3-20261127/ram-r2/manifest.json'
        if not p.is_file():self.skipTest('Local paced reference RAM is unavailable')
        raw=p.read_bytes();package=json.loads(raw)
        binding=dict(library_sha256=package['library_sha256'],blob_sha256=package['blob_sha256'],
                     manifest_sha256=hashlib.sha256(raw).hexdigest())
        self.assertEqual(validate_wled_gpu_ram(package,binding),'native')
        for key,value in [('cif10_export_pacing_revision',2),('cif10_export_pacing_microseconds',3000),
                          ('cif10_export_ranges_emitted_once',False),('cif10_export_remaining_time_EINTR_and_failure_host_passed',False),
                          ('observer_log_write_failures_checked',False),('observer_log_summary_revision',2),
                          ('cif10_reference_shared_encoder',False),('presentation_probe_phases',4)]:
            bad=copy.deepcopy(package);bad['exception_observer'][key]=value
            with self.subTest(key=key),self.assertRaises(AssertionError):validate_wled_gpu_ram(bad,binding)
        for key in ('library_sha256','blob_sha256','manifest_sha256'):
            bad=dict(binding);bad[key]='0'*64
            with self.subTest(identity=key),self.assertRaises(AssertionError):validate_wled_gpu_ram(package,bad)

    def test_new_poster_refuses_old_gles_native_and_png_proofs(self):
        manifest = Path(__file__).resolve().parents[2] / 'build/poster-cache-budget-wallpaper-20261124/ram/manifest.json'
        if not manifest.is_file():
            self.skipTest('Local signed cache-budget original poster RAM is unavailable')
        package = json.loads(manifest.read_bytes())
        binding = dict(library_sha256=package['library_sha256'], blob_sha256=package['blob_sha256'],
                       manifest_sha256=hashlib.sha256(manifest.read_bytes()).hexdigest())
        self.assertEqual(validate_wled_gpu_ram(package, binding), 'poster')
        mutations = [
            ('prior_native_hardware_proof', 'gles_library_sha256', '0766d5c713a883426e801e6d162bbdc46df79c5bc094ca77a7b6d6462599d607'),
            ('prior_native_hardware_proof', 'native_run_token', '97fa008727dbc047'),
            ('prior_native_hardware_proof', 'native_tests', package['exception_observer']['prior_native_hardware_proof']['native_tests'][:20]),
            ('png_encoder_prior_proof', 'GLES_sha256', '0766d5c713a883426e801e6d162bbdc46df79c5bc094ca77a7b6d6462599d607'),
            ('png_encoder_prior_proof', 'reference_token', '97fa008727dbc047'),
        ]
        for proof, field, value in mutations:
            changed = copy.deepcopy(package)
            changed['exception_observer'][proof][field] = value
            with self.subTest(proof=proof, field=field), self.assertRaises(AssertionError):
                validate_wled_gpu_ram(changed, binding)

    def test_minimal_poster_keeps_full_proofs_without_extra_observers(self):
        manifest = Path(__file__).resolve().parents[2] / 'build/poster-cache-budget-minimal-20261125/ram/manifest.json'
        if not manifest.is_file():
            self.skipTest('Local signed minimal original poster RAM is unavailable')
        package = json.loads(manifest.read_bytes())
        binding = dict(library_sha256=package['library_sha256'], blob_sha256=package['blob_sha256'],
                       manifest_sha256=hashlib.sha256(manifest.read_bytes()).hexdigest())
        self.assertEqual(validate_wled_gpu_ram(package, binding), 'poster')
        for key in ('original_request_observer','quad_route_observer','poster_state_observer_revision'):
            changed = copy.deepcopy(package)
            changed['exception_observer'][key] = True
            with self.subTest(key=key), self.assertRaises(AssertionError):
                validate_wled_gpu_ram(changed, binding)
        changed = copy.deepcopy(package)
        changed['exception_observer']['prior_native_hardware_proof']['native_tests'] = changed['exception_observer']['prior_native_hardware_proof']['native_tests'][:20]
        with self.assertRaises(AssertionError):
            validate_wled_gpu_ram(changed, binding)

    def test_poster_scanout_rejects_mixed_timing_sources_and_control(self):
        root = Path(__file__).resolve().parents[2]
        manifest = root / 'build/poster-cache-budget-minimal-20261125/ram/manifest.json'
        artifact = root / 'build/poster-cache-budget-minimal-20261125/gpu/artifacts.json'
        if not manifest.is_file() or not artifact.is_file():
            self.skipTest('Local exact original poster scanout package is unavailable')
        package = json.loads(manifest.read_bytes())
        record = json.loads(artifact.read_bytes())['artifacts'][0]
        binding = record['ram_library_binding']
        validate_wled_gpu_record(record, package, binding)
        mutations = [
            ('screen_capture_after_seconds', 45),
            ('poster_startup_serial_only', True),
            ('swipe_observation', {}),
            ('thread_sample_observation', {}),
            ('screen_snapshot_binding', dict(record['screen_snapshot_binding'], width=750)),
            ('process_log_binding', dict(record['process_log_binding'], processes=['backboardd'])),
        ]
        for field, value in mutations:
            changed = copy.deepcopy(record)
            changed[field] = value
            with self.subTest(field=field), self.assertRaises((AssertionError,ValueError)):
                validate_wled_gpu_record(changed, package, binding)
        with self.assertRaises(AssertionError):
            validate_wled_gpu_record(record, package, dict(binding, blob_sha256='0'*64))

    def test_poster_one_swipe_requires_exact_existing_gesture_and_frame(self):
        from controller import swipe_once_binding
        root = Path(__file__).resolve().parents[2]
        manifest = root / 'build/poster-cache-budget-minimal-20261125/ram/manifest.json'
        artifact = root / 'build/poster-cache-budget-minimal-20261125/gpu/artifacts.json'
        if not manifest.is_file() or not artifact.is_file():
            self.skipTest('Local exact original poster scanout package is unavailable')
        package = json.loads(manifest.read_bytes())
        record = json.loads(artifact.read_bytes())['artifacts'][0]
        binding = record['ram_library_binding']
        record['swipe_observation'] = swipe_once_binding()
        validate_wled_gpu_record(record, package, binding)
        for field, value in (('after_seconds',119),('max_commands',2),('requires_F12_ready',False)):
            changed = copy.deepcopy(record)
            changed['swipe_observation'][field] = value
            with self.subTest(field=field), self.assertRaises(AssertionError):
                validate_wled_gpu_record(changed, package, binding)
        changed = copy.deepcopy(record)
        changed.pop('screen_snapshot_binding')
        with self.assertRaises(AssertionError):
            validate_wled_gpu_record(changed, package, binding)

    def test_snapshot_gate_ram_rejects_changed_limits_or_unbound_observer(self):
        root = Path(__file__).resolve().parents[2]
        manifest = root / 'build/poster-snapshot-gate-20261125/ram/manifest.json'
        if not manifest.is_file():
            self.skipTest('Local signed original snapshot gate RAM is unavailable')
        package = json.loads(manifest.read_bytes())
        binding = dict(library_sha256=package['library_sha256'], blob_sha256=package['blob_sha256'],
                       manifest_sha256=hashlib.sha256(manifest.read_bytes()).hexdigest())
        self.assertEqual(validate_wled_gpu_ram(package, binding), 'poster')
        for field, value in (('poster_snapshot_gate_observer',False),('poster_snapshot_gate_max_calls',41),
                             ('poster_snapshot_gate_max_replies',65),('poster_snapshot_gate_methods',4),
                             ('poster_snapshot_gate_extra_getters_or_GPU_work',True),
                             ('original_request_observer',True),('library_sha256','0'*64)):
            changed = copy.deepcopy(package)
            changed['exception_observer'][field] = value
            with self.subTest(field=field), self.assertRaises(AssertionError):
                validate_wled_gpu_ram(changed, binding)

    def test_original_snapshot_namespace_requires_reviewed_scope_and_preservation(self):
        root = Path(__file__).resolve().parents[2]
        manifest = root / 'build/aegir-snapshot-namespace-20261125/ram/manifest.json'
        if not manifest.is_file():
            self.skipTest('Local signed original snapshot namespace RAM is unavailable')
        package = json.loads(manifest.read_bytes())
        binding = dict(library_sha256=package['library_sha256'],blob_sha256=package['blob_sha256'],
                       manifest_sha256=hashlib.sha256(manifest.read_bytes()).hexdigest())
        self.assertEqual(validate_wled_gpu_ram(package,binding),'poster')
        for field,value in (('identity','0'*64),('original_caller_offset',0x63b4),
                            ('directory_mode',0o777),('original_caches_root_preserved',False)):
            changed=copy.deepcopy(package)
            changed['exception_observer']['aegir_snapshot_cache_scope'][field]=value
            with self.subTest(field=field),self.assertRaises(AssertionError):
                validate_wled_gpu_ram(changed,binding)

    def test_audit_includes_upstream_memory_descriptor(self):
        first=configuration(725);next_=configuration(726)
        self.assertEqual(len(first['source_hashes']),79)
        self.assertEqual(len(next_['source_hashes']),79)
        path='iokit/Kernel/IOMemoryDescriptor.cpp'
        self.assertNotEqual(first['source_hashes'][path],next_['source_hashes'][path])
        readonly=configuration(727)
        self.assertEqual(len(readonly['source_hashes']),79)
        self.assertEqual(readonly['source_hashes'][path],next_['source_hashes'][path])
        self.assertNotEqual(readonly['source_hashes']['iokit/Kernel/arm/SweetSurface.cpp'],next_['source_hashes']['iokit/Kernel/arm/SweetSurface.cpp'])
        region64=configuration(728)
        self.assertNotEqual(region64['source_hashes']['iokit/Kernel/arm/SweetSurface.cpp'],readonly['source_hashes']['iokit/Kernel/arm/SweetSurface.cpp'])
        self.assertEqual(region64['source_hashes']['iokit/Kernel/arm/SGSharedMapper.cpp'],readonly['source_hashes']['iokit/Kernel/arm/SGSharedMapper.cpp'])

    def test_readonly_pixels_require_permissions_hashes_and_vm_lifetime(self):
        token='0123456789abcdef';pattern=readonly_hash();bgra=readonly_hash(True)
        text=('SWEET LOOP LIVE proto=1 token='+token+'\n'
          'SWEET SURF READONLY id=9 width=400 height=400 bytes=640000 source=0x112000020 direction=out cpu_write=0 gpu_write=0\n'
          'readonly view id=9 width=400 height=400 source=0x112000020 returned=0x113000020 region=0 prot=1 max=1 write_lock=e00002cf read_lock=0 checked=160000 mismatches=0 hash='+bgra+'\n'
          'readonly sampler id=9 handle=2 phase=0 checked=160000 mismatches=0 fbo=8cd5 linked=1 err=0 hash='+pattern+' source_vm_released=0\n'
          'readonly sampler id=9 handle=2 phase=1 checked=160000 mismatches=0 fbo=8cd5 linked=1 err=0 hash='+pattern+' source_vm_released=1\n'
          'readonly selftest -> PASS phase=held_sampler\nSWEET LOOP ACK FASTBOOT token='+token)
        self.assertEqual(verify_readonly(text,token)['pixels_per_gpu_check'],160000)
        for mutation in (text.replace('prot=1 max=1','prot=3 max=3'),text.replace('write_lock=e00002cf','write_lock=0'),
                         text.replace('source_vm_released=1','source_vm_released=0'),text.replace(pattern,'0'*16)):
            with self.assertRaises(AssertionError):verify_readonly(mutation,token)

    def test_new_library_requires_its_actual_cpu_evidence(self):
        record={'ram_library_binding':{'library_sha256':'new','blob_sha256':'new-blob'}}
        with self.assertRaisesRegex(AssertionError,'RAM CPU prerequisite library differs'):
            require_same_library(record,{})
        with self.assertRaises(AssertionError):
            require_same_library(record,{'ram_library_binding':{'library_sha256':'old','blob_sha256':'old-blob'}})
        require_same_library(record,{'ram_library_binding':record['ram_library_binding']})

    def test_production_readonly_gate_checks_all_paths_offsets_and_lifetimes(self):
        token='0123456789abcdef';rows=['SWEET LOOP LIVE proto=1 token='+token]
        for index,offset in enumerate((32,64,128),9):
            source=0x112000000+offset;returned=0x113000000+offset
            rows+=['SWEET SURF READONLY id=0 width=400 height=400 bytes=640000 source='+hex(source)+' direction=out cpu_write=0 gpu_write=0',
                'readonly view id='+str(index)+' width=400 height=400 source='+hex(source)+' returned='+hex(returned)+' region=0 prot=1 max=1 write_lock=e00002cf read_lock=0 checked=160000 mismatches=0 hash='+readonly_hash(True)]
            bind='production sampler id='+str(index)+' path='+('copy' if offset==32 else 'shared')+' offset='+str(offset)+' pitch=1600 result=1'
            rows.extend([bind,bind])
            rows.append('readonly sampler id='+str(index)+' offset='+str(offset)+' phase=0 checked=160000 mismatches=0 fbo=8cd5 linked=1 err=0 hash='+readonly_hash()+' source_vm_released=0')
            rows.append(bind)
            rows.append('readonly sampler id='+str(index)+' offset='+str(offset)+' phase=1 checked=160000 mismatches=0 fbo=8cd5 linked=1 err=0 hash='+readonly_hash()+' source_vm_released=1')
            rows.append('readonly case offset='+str(offset)+' -> PASS phase=held_sampler')
        rows+=['readonly selftest -> PASS phase=held_sampler','SWEET LOOP ACK FASTBOOT token='+token]
        text='\n'.join(rows)
        self.assertEqual(verify_readonly(text,token)['total_gpu_pixels'],960000)
        for changed in (text.replace('path=copy','path=shared'),text.replace('offset=64 phase=1','offset=64 phase=2'),
                        text.replace('source_vm_released=1','source_vm_released=0'),text.replace('prot=1 max=1','prot=1 max=3')):
            with self.assertRaises(AssertionError):verify_readonly(changed,token)


class ActualFaultReplay(unittest.TestCase):
    def test_new_ram_package_actual_bytes(self):
        path=Path(__file__).resolve().parents[2]/'build/surface-region-r1/ramfs'
        if not path.exists():self.skipTest('New RAM package not installed')
        blob,binding,_=load_ram(path)
        self.assertGreater(len(blob),0)
        changed=dict(binding);changed['library_sha256']='0'*64
        with self.assertRaisesRegex(AssertionError,'RAM library binding differs'):load_ram(path,changed)

    def test_embedded_kernel_and_blob_binding(self):
        path=Path(__file__).resolve().parents[2]/'build/surface-diag-v726/gpu/artifacts.json'
        if not path.is_file():self.skipTest('Packaged v726 input not installed')
        from package_trial import prove_payload
        original=json.loads(path.read_bytes())['artifacts'][0]
        self.assertTrue(prove_payload(original)['complete_payload_reconstructed_from_compiled_kernel'])
        changed=json.loads(json.dumps(original));changed['kernel_sha256']='0'*64
        with self.assertRaisesRegex(AssertionError,'Compiled kernel differs'):prove_payload(changed)
        changed=json.loads(json.dumps(original));changed['blobs']['GPU-PM4']['sha256']='0'*64
        with self.assertRaisesRegex(AssertionError,'Trial firmware/RAM inputs differ'):prove_payload(changed)

    def test_previous_version_private_cannot_admit_v726(self):
        source=Path(os.environ['TEMP'])/'lilac-live-7zbjhric'
        if not source.is_dir():self.skipTest('Preserved v725 private evidence not installed')
        from trial_evidence import verify
        with self.assertRaisesRegex(AssertionError,'Prerequisite version differs'):
            verify(source,'private',version=726)

    def test_clock_bytes_and_protocol(self):
        source = Path(os.environ.get('LILAC_CLOCK_TEST_EVIDENCE', str(Path(os.environ['TEMP']) / 'lilac-v676-clock-20261107-2354')))
        if not source.is_dir(): self.skipTest('Preserved v676 raw evidence not installed')
        verify_clock(source)
        rows = json.loads((source / 'results.json').read_text())
        original = (source / 'cycle-01/serial.raw.log').read_bytes()
        for kind in ('hash', 'duplicate_reply', 'missing_ack', 'wrong_token', 'health', 'simulated'):
            # Keep one-use fixtures under TEMP for the native recycle workflow.
            folder = Path(tempfile.mkdtemp(prefix='lilac-clock-fault-', dir=os.environ['TEMP']))
            (folder / 'cycle-01').mkdir()
            row = json.loads(json.dumps(rows))[0]; raw = original
            if kind == 'hash': raw += b'changed'
            elif kind == 'duplicate_reply': raw = raw.replace(b'reply 0x52503033', b'reply 0x52503032')
            elif kind == 'missing_ack': raw = raw.replace(b'SWEET LOOP ACK FASTBOOT', b'SWEET LOOP BAD FASTBOOT')
            elif kind == 'wrong_token': row['artifact']['token'] = '0' * 16
            elif kind == 'health': row['reset_to_fastboot_seconds'] = 5
            elif kind == 'simulated': row['simulated'] = True
            if kind != 'hash':
                row['log_sha256'] = hashlib.sha256(raw).hexdigest()
                row['checkpoint_log_sha256'] = hashlib.sha256(raw[:row['checkpoint_log_bytes']]).hexdigest()
            (folder / 'cycle-01/serial.raw.log').write_bytes(raw)
            (folder / 'results.json').write_text(json.dumps([row]))
            with self.subTest(kind=kind), self.assertRaises((AssertionError, ValueError)):
                verify_clock(folder)

    def test_owner_root_word_and_state_rejected(self):
        source = Path(os.environ.get('LILAC_OWNER_TEST_EVIDENCE', str(Path(os.environ['TEMP']) / 'lilac-v724-owner-20261111-135928')))
        if not source.is_dir(): self.skipTest('Preserved v724 owner evidence not installed')
        text = (source / 'cycle-01/serial.raw.log').read_text(errors='replace')
        import re
        text = re.sub(r'\r?\n(?!SWEET|CRASH|Process|\||exec|IOK|MESA)', '', text)
        snapshots = verify_owner(text)
        self.assertEqual(len(snapshots), 2)
        for changed in (text.replace('index=2 value=0x80000641', 'index=2 value=0x80000601'),
                        text.replace('root_reads=512', 'root_reads=511'),
                        text.replace('context=1 identity=1 idle=1', 'context=1 identity=1 idle=0')):
            self.assertNotEqual(changed, text)
            with self.assertRaises(AssertionError): verify_owner(changed)

    def test_gpu_pixels_and_retirement_faults(self):
        evidence = os.environ.get('LILAC_GPU_TEST_LOG')
        if not evidence: self.skipTest('Set LILAC_GPU_TEST_LOG to preserved raw GPU evidence')
        import re
        text = Path(evidence).read_text(errors='replace')
        text = re.sub(r'\r?\n(?!SWEET|CRASH|Process|\||exec|IOK|MESA)', '', text)
        token = re.search(r'SWEET LOOP LIVE proto=1 token=([0-9a-f]{16})', text)[1]
        report = verify_gpu(text, token)
        self.assertEqual(report['lifecycle_pixels'], 20480)
        for changed in (text.replace('hash=ed689397267e7cf5', 'hash=ed689397267e7cf4'),
                        text.replace('same_names=1', 'same_names=0'),
                        text.replace('source_vm_released=1', 'source_vm_released=0'),
                        text.replace('orphaned=0 active=0 root=0', 'orphaned=1 active=0 root=0')):
            self.assertNotEqual(changed, text)
            with self.assertRaises(AssertionError): verify_gpu(changed, token)

    def test_gallium_m8_r2_coexistent_metal_resources_ram_admitted_and_validated(self):
        ram_dir = Path(__file__).resolve().parents[2] / 'build/gallium-m8-r2-20261206/ram'
        if not (ram_dir / 'manifest.json').is_file():
            self.skipTest('gallium-m8-r2 RAM unavailable')
        raw_manifest = (ram_dir / 'manifest.json').read_bytes()
        package = json.loads(raw_manifest)
        binding = dict(
            library_sha256=package['library_sha256'],
            blob_sha256=package['blob_sha256'],
            manifest_sha256=hashlib.sha256(raw_manifest).hexdigest(),
        )
        loaded_blob, loaded_binding, loaded_pkg = load_ram(str(ram_dir))
        self.assertEqual(loaded_binding['library_sha256'], binding['library_sha256'])
        self.assertEqual(loaded_binding['manifest_sha256'], binding['manifest_sha256'])
        self.assertGreater(len(loaded_blob), 0)
        self.assertEqual(loaded_binding['blob_sha256'], binding['blob_sha256'])
        self.assertIn('MetalResources.dylib', loaded_pkg['files'])
        self.assertIn('wallpaper_shim.dylib', loaded_pkg['files'])
        self.assertIn('georead.dylib', loaded_pkg['files'])
        self.assertIn('gallium_metal_resources', loaded_pkg)
        self.assertEqual(loaded_pkg['gallium_metal_resources']['gles_library_sha256'], loaded_pkg['library_sha256'])
        self.assertEqual(validate_wled_gpu_ram(loaded_pkg, loaded_binding), 'gles')
        pkg_script = (Path(__file__).resolve().parents[2] / 'tools/build/package_glram.py').read_text(encoding='utf-8')
        self.assertIn('--metal-resources-gallium', pkg_script)
        self.assertIn("manifest['gallium_metal_resources']", pkg_script)

    def test_gallium_m9_r1_coexistent_metal_resources_ram_admitted_and_validated(self):
        ram_dir = Path(__file__).resolve().parents[2] / 'build/gallium-m9-r1-20261206/ram'
        if not (ram_dir / 'manifest.json').is_file():
            self.skipTest('gallium-m9-r1 RAM unavailable')
        raw_manifest = (ram_dir / 'manifest.json').read_bytes()
        package = json.loads(raw_manifest)
        binding = dict(
            library_sha256=package['library_sha256'],
            blob_sha256=package['blob_sha256'],
            manifest_sha256=hashlib.sha256(raw_manifest).hexdigest(),
        )
        loaded_blob, loaded_binding, loaded_pkg = load_ram(str(ram_dir))
        self.assertEqual(loaded_binding['library_sha256'], binding['library_sha256'])
        self.assertEqual(loaded_binding['manifest_sha256'], binding['manifest_sha256'])
        self.assertGreater(len(loaded_blob), 0)
        self.assertEqual(loaded_binding['blob_sha256'], binding['blob_sha256'])
        self.assertIn('MetalResources.dylib', loaded_pkg['files'])
        self.assertIn('wallpaper_shim.dylib', loaded_pkg['files'])
        self.assertIn('georead.dylib', loaded_pkg['files'])
        self.assertIn('gallium_metal_resources', loaded_pkg)
        self.assertEqual(loaded_pkg['gallium_metal_resources']['gles_library_sha256'], loaded_pkg['library_sha256'])
        self.assertEqual(validate_wled_gpu_ram(loaded_pkg, loaded_binding), 'gles')

    def test_gallium_m9_r2_coexistent_metal_resources_ram_admitted_and_validated(self):
        ram_dir = Path(__file__).resolve().parents[2] / 'build/gallium-m9-r2-20261206/ram'
        if not (ram_dir / 'manifest.json').is_file():
            self.skipTest('gallium-m9-r2 RAM unavailable')
        raw_manifest = (ram_dir / 'manifest.json').read_bytes()
        package = json.loads(raw_manifest)
        binding = dict(
            library_sha256=package['library_sha256'],
            blob_sha256=package['blob_sha256'],
            manifest_sha256=hashlib.sha256(raw_manifest).hexdigest(),
        )
        loaded_blob, loaded_binding, loaded_pkg = load_ram(str(ram_dir))
        self.assertEqual(loaded_binding['library_sha256'], binding['library_sha256'])
        self.assertEqual(loaded_binding['manifest_sha256'], binding['manifest_sha256'])
        self.assertGreater(len(loaded_blob), 0)
        self.assertEqual(loaded_binding['blob_sha256'], binding['blob_sha256'])
        self.assertIn('MetalResources.dylib', loaded_pkg['files'])
        self.assertIn('wallpaper_shim.dylib', loaded_pkg['files'])
        self.assertIn('georead.dylib', loaded_pkg['files'])
        self.assertIn('gallium_metal_resources', loaded_pkg)
        self.assertEqual(loaded_pkg['gallium_metal_resources']['gles_library_sha256'], loaded_pkg['library_sha256'])
        self.assertEqual(validate_wled_gpu_ram(loaded_pkg, loaded_binding), 'gles')

    def test_gallium_m10_r1_coexistent_metal_resources_ram_admitted_and_validated(self):
        ram_dir = Path(__file__).resolve().parents[2] / 'build/gallium-m10-r1-20261206/ram'
        if not (ram_dir / 'manifest.json').is_file():
            self.skipTest('gallium-m10-r1 RAM unavailable')
        raw_manifest = (ram_dir / 'manifest.json').read_bytes()
        package = json.loads(raw_manifest)
        binding = dict(
            library_sha256=package['library_sha256'],
            blob_sha256=package['blob_sha256'],
            manifest_sha256=hashlib.sha256(raw_manifest).hexdigest(),
        )
        loaded_blob, loaded_binding, loaded_pkg = load_ram(str(ram_dir))
        self.assertEqual(loaded_binding['library_sha256'], binding['library_sha256'])
        self.assertEqual(loaded_binding['manifest_sha256'], binding['manifest_sha256'])
        self.assertGreater(len(loaded_blob), 0)
        self.assertEqual(loaded_binding['blob_sha256'], binding['blob_sha256'])
        self.assertIn('MetalResources.dylib', loaded_pkg['files'])
        self.assertIn('wallpaper_shim.dylib', loaded_pkg['files'])
        self.assertIn('georead.dylib', loaded_pkg['files'])
        self.assertIn('gallium_metal_resources', loaded_pkg)
        self.assertEqual(loaded_pkg['gallium_metal_resources']['gles_library_sha256'], loaded_pkg['library_sha256'])
        self.assertEqual(validate_wled_gpu_ram(loaded_pkg, loaded_binding), 'gles')

    def test_gallium_m10_r2_coexistent_metal_resources_ram_admitted_and_validated(self):
        ram_dir = Path(__file__).resolve().parents[2] / 'build/gallium-m10-r2-r2-20261206/ram'
        if not (ram_dir / 'manifest.json').is_file():
            self.skipTest('gallium-m10-r2 RAM unavailable')
        raw_manifest = (ram_dir / 'manifest.json').read_bytes()
        package = json.loads(raw_manifest)
        binding = dict(
            library_sha256=package['library_sha256'],
            blob_sha256=package['blob_sha256'],
            manifest_sha256=hashlib.sha256(raw_manifest).hexdigest(),
        )
        loaded_blob, loaded_binding, loaded_pkg = load_ram(str(ram_dir))
        self.assertEqual(loaded_binding['library_sha256'], binding['library_sha256'])
        self.assertEqual(loaded_binding['manifest_sha256'], binding['manifest_sha256'])
        self.assertGreater(len(loaded_blob), 0)
        self.assertEqual(loaded_binding['blob_sha256'], binding['blob_sha256'])
        self.assertIn('MetalResources.dylib', loaded_pkg['files'])
        self.assertIn('wallpaper_shim.dylib', loaded_pkg['files'])
        self.assertIn('georead.dylib', loaded_pkg['files'])
        self.assertIn('gallium_metal_resources', loaded_pkg)
        self.assertEqual(loaded_pkg['gallium_metal_resources']['gles_library_sha256'], loaded_pkg['library_sha256'])
        self.assertEqual(validate_wled_gpu_ram(loaded_pkg, loaded_binding), 'gles')

    def test_gallium_m11_r1_coexistent_metal_resources_ram_admitted_and_validated(self):
        ram_dir = Path(__file__).resolve().parents[2] / 'build/gallium-m11-r1-r2-20261206/ram'
        if not (ram_dir / 'manifest.json').is_file():
            self.skipTest('gallium-m11-r1 RAM unavailable')
        raw_manifest = (ram_dir / 'manifest.json').read_bytes()
        package = json.loads(raw_manifest)
        binding = dict(
            library_sha256=package['library_sha256'],
            blob_sha256=package['blob_sha256'],
            manifest_sha256=hashlib.sha256(raw_manifest).hexdigest(),
        )
        loaded_blob, loaded_binding, loaded_pkg = load_ram(str(ram_dir))
        self.assertEqual(loaded_binding['library_sha256'], binding['library_sha256'])
        self.assertEqual(loaded_binding['manifest_sha256'], binding['manifest_sha256'])
        self.assertGreater(len(loaded_blob), 0)
        self.assertEqual(loaded_binding['blob_sha256'], binding['blob_sha256'])
        self.assertIn('MetalResources.dylib', loaded_pkg['files'])
        self.assertIn('wallpaper_shim.dylib', loaded_pkg['files'])
        self.assertIn('georead.dylib', loaded_pkg['files'])
        self.assertIn('gallium_metal_resources', loaded_pkg)
        self.assertEqual(loaded_pkg['gallium_metal_resources']['gles_library_sha256'], loaded_pkg['library_sha256'])
        self.assertEqual(validate_wled_gpu_ram(loaded_pkg, loaded_binding), 'gles')

    def test_gallium_m11_r2_coexistent_metal_resources_ram_admitted_and_validated(self):
        ram_dir = Path(__file__).resolve().parents[2] / 'build/gallium-m11-r2-20261206/ram'
        if not (ram_dir / 'manifest.json').is_file():
            self.skipTest('gallium-m11-r2 RAM unavailable')
        raw_manifest = (ram_dir / 'manifest.json').read_bytes()
        package = json.loads(raw_manifest)
        binding = dict(
            library_sha256=package['library_sha256'],
            blob_sha256=package['blob_sha256'],
            manifest_sha256=hashlib.sha256(raw_manifest).hexdigest(),
        )
        loaded_blob, loaded_binding, loaded_pkg = load_ram(str(ram_dir))
        self.assertEqual(loaded_binding['library_sha256'], binding['library_sha256'])
        self.assertEqual(loaded_binding['manifest_sha256'], binding['manifest_sha256'])
        self.assertGreater(len(loaded_blob), 0)
        self.assertEqual(loaded_binding['blob_sha256'], binding['blob_sha256'])
        self.assertIn('MetalResources.dylib', loaded_pkg['files'])
        self.assertIn('wallpaper_shim.dylib', loaded_pkg['files'])
        self.assertIn('georead.dylib', loaded_pkg['files'])
        self.assertIn('gallium_metal_resources', loaded_pkg)
        self.assertEqual(loaded_pkg['gallium_metal_resources']['gles_library_sha256'], loaded_pkg['library_sha256'])
        self.assertEqual(validate_wled_gpu_ram(loaded_pkg, loaded_binding), 'gles')

    def test_gallium_m12_r1_coexistent_metal_resources_ram_admitted_and_validated(self):
        ram_dir = Path(__file__).resolve().parents[2] / 'build/gallium-m12-r1-20261206/ram'
        if not (ram_dir / 'manifest.json').is_file():
            self.skipTest('gallium-m12-r1 RAM unavailable')
        raw_manifest = (ram_dir / 'manifest.json').read_bytes()
        package = json.loads(raw_manifest)
        binding = dict(
            library_sha256=package['library_sha256'],
            blob_sha256=package['blob_sha256'],
            manifest_sha256=hashlib.sha256(raw_manifest).hexdigest(),
        )
        loaded_blob, loaded_binding, loaded_pkg = load_ram(str(ram_dir))
        self.assertEqual(loaded_binding['library_sha256'], binding['library_sha256'])
        self.assertEqual(loaded_binding['manifest_sha256'], binding['manifest_sha256'])
        self.assertGreater(len(loaded_blob), 0)
        self.assertEqual(loaded_binding['blob_sha256'], binding['blob_sha256'])
        self.assertIn('MetalResources.dylib', loaded_pkg['files'])
        self.assertIn('wallpaper_shim.dylib', loaded_pkg['files'])
        self.assertIn('georead.dylib', loaded_pkg['files'])
        self.assertIn('gallium_metal_resources', loaded_pkg)
        self.assertEqual(loaded_pkg['gallium_metal_resources']['gles_library_sha256'], loaded_pkg['library_sha256'])
        self.assertEqual(validate_wled_gpu_ram(loaded_pkg, loaded_binding), 'gles')

    def test_gallium_m12_r2_coexistent_metal_resources_ram_admitted_and_validated(self):
        ram_dir = Path(__file__).resolve().parents[2] / 'build/gallium-m12-r2b-20261206/ram'
        if not (ram_dir / 'manifest.json').is_file():
            self.skipTest('gallium-m12-r2 RAM unavailable')
        raw_manifest = (ram_dir / 'manifest.json').read_bytes()
        package = json.loads(raw_manifest)
        binding = dict(
            library_sha256=package['library_sha256'],
            blob_sha256=package['blob_sha256'],
            manifest_sha256=hashlib.sha256(raw_manifest).hexdigest(),
        )
        loaded_blob, loaded_binding, loaded_pkg = load_ram(str(ram_dir))
        self.assertEqual(loaded_binding['library_sha256'], binding['library_sha256'])
        self.assertEqual(loaded_binding['manifest_sha256'], binding['manifest_sha256'])
        self.assertGreater(len(loaded_blob), 0)
        self.assertEqual(loaded_binding['blob_sha256'], binding['blob_sha256'])
        self.assertIn('MetalResources.dylib', loaded_pkg['files'])
        self.assertIn('wallpaper_shim.dylib', loaded_pkg['files'])
        self.assertIn('georead.dylib', loaded_pkg['files'])
        self.assertIn('gallium_metal_resources', loaded_pkg)
        self.assertEqual(loaded_pkg['gallium_metal_resources']['gles_library_sha256'], loaded_pkg['library_sha256'])
        self.assertEqual(validate_wled_gpu_ram(loaded_pkg, loaded_binding), 'gles')

    def test_gallium_m13_coexistent_metal_resources_ram_admitted_and_validated(self):
        ram_dir = Path(__file__).resolve().parents[2] / 'build/gallium-m13-20261206/ram'
        if not (ram_dir / 'manifest.json').is_file():
            self.skipTest('gallium-m13 RAM unavailable')
        raw_manifest = (ram_dir / 'manifest.json').read_bytes()
        package = json.loads(raw_manifest)
        binding = dict(
            library_sha256=package['library_sha256'],
            blob_sha256=package['blob_sha256'],
            manifest_sha256=hashlib.sha256(raw_manifest).hexdigest(),
        )
        loaded_blob, loaded_binding, loaded_pkg = load_ram(str(ram_dir))
        self.assertEqual(loaded_binding['library_sha256'], binding['library_sha256'])
        self.assertEqual(loaded_binding['manifest_sha256'], binding['manifest_sha256'])
        self.assertGreater(len(loaded_blob), 0)
        self.assertEqual(loaded_binding['blob_sha256'], binding['blob_sha256'])
        self.assertIn('MetalResources.dylib', loaded_pkg['files'])
        self.assertIn('wallpaper_shim.dylib', loaded_pkg['files'])
        self.assertIn('georead.dylib', loaded_pkg['files'])
        self.assertIn('gallium_metal_resources', loaded_pkg)
        self.assertEqual(loaded_pkg['gallium_metal_resources']['gles_library_sha256'], loaded_pkg['library_sha256'])
        self.assertEqual(validate_wled_gpu_ram(loaded_pkg, loaded_binding), 'gles')

    def test_gallium_m14_coexistent_metal_resources_ram_admitted_and_validated(self):
        ram_dir = Path(__file__).resolve().parents[2] / 'build/gallium-m14-20261206/ram'
        if not (ram_dir / 'manifest.json').is_file():
            self.skipTest('gallium-m14 RAM unavailable')
        raw_manifest = (ram_dir / 'manifest.json').read_bytes()
        package = json.loads(raw_manifest)
        binding = dict(
            library_sha256=package['library_sha256'],
            blob_sha256=package['blob_sha256'],
            manifest_sha256=hashlib.sha256(raw_manifest).hexdigest(),
        )
        loaded_blob, loaded_binding, loaded_pkg = load_ram(str(ram_dir))
        self.assertEqual(loaded_binding['library_sha256'], binding['library_sha256'])
        self.assertEqual(loaded_binding['manifest_sha256'], binding['manifest_sha256'])
        self.assertGreater(len(loaded_blob), 0)
        self.assertEqual(loaded_binding['blob_sha256'], binding['blob_sha256'])
        self.assertIn('MetalResources.dylib', loaded_pkg['files'])
        self.assertIn('wallpaper_shim.dylib', loaded_pkg['files'])
        self.assertIn('georead.dylib', loaded_pkg['files'])
        self.assertIn('gallium_metal_resources', loaded_pkg)
        self.assertEqual(loaded_pkg['gallium_metal_resources']['gles_library_sha256'], loaded_pkg['library_sha256'])
        self.assertEqual(validate_wled_gpu_ram(loaded_pkg, loaded_binding), 'gles')

    def test_gallium_m15_r1_coexistent_metal_resources_and_cfg_ram_admitted_and_validated(self):
        ram_dir = Path(__file__).resolve().parents[2] / 'build/gallium-m15-r1-20261206/ram-r2'
        if not (ram_dir / 'manifest.json').is_file():
            self.skipTest('gallium-m15-r1 RAM unavailable')
        raw_manifest = (ram_dir / 'manifest.json').read_bytes()
        package = json.loads(raw_manifest)
        binding = dict(
            library_sha256=package['library_sha256'],
            blob_sha256=package['blob_sha256'],
            manifest_sha256=hashlib.sha256(raw_manifest).hexdigest(),
        )
        loaded_blob, loaded_binding, loaded_pkg = load_ram(str(ram_dir))
        self.assertEqual(loaded_binding['library_sha256'], binding['library_sha256'])
        self.assertEqual(loaded_binding['manifest_sha256'], binding['manifest_sha256'])
        self.assertGreater(len(loaded_blob), 0)
        self.assertEqual(loaded_binding['blob_sha256'], binding['blob_sha256'])
        self.assertIn('MetalResources.dylib', loaded_pkg['files'])
        self.assertIn('wallpaper_shim.dylib', loaded_pkg['files'])
        self.assertIn('georead.dylib', loaded_pkg['files'])
        self.assertIn('gallium.cfg', loaded_pkg['files'])
        self.assertIn('gallium_metal_resources', loaded_pkg)
        self.assertIn('gallium_cfg', loaded_pkg)
        self.assertEqual(loaded_pkg['gallium_cfg']['allowed_processes'], ['AegirPoster', 'PosterBoard'])
        self.assertEqual(loaded_pkg['gallium_cfg']['cmdline_bytes_added'], 0)
        self.assertEqual(loaded_pkg['gallium_metal_resources']['gles_library_sha256'], loaded_pkg['library_sha256'])
        self.assertEqual(validate_wled_gpu_ram(loaded_pkg, loaded_binding), 'gles')

    def test_gallium_m15_r2_coexistent_metal_resources_and_cfg_ram_admitted_and_validated(self):
        ram_dir = Path(__file__).resolve().parents[2] / 'build/gallium-m15-r2-20261206/ram'
        if not (ram_dir / 'manifest.json').is_file():
            self.skipTest('gallium-m15-r2 RAM unavailable')
        raw_manifest = (ram_dir / 'manifest.json').read_bytes()
        package = json.loads(raw_manifest)
        binding = dict(
            library_sha256=package['library_sha256'],
            blob_sha256=package['blob_sha256'],
            manifest_sha256=hashlib.sha256(raw_manifest).hexdigest(),
        )
        loaded_blob, loaded_binding, loaded_pkg = load_ram(str(ram_dir))
        self.assertEqual(loaded_binding['library_sha256'], binding['library_sha256'])
        self.assertEqual(loaded_binding['manifest_sha256'], binding['manifest_sha256'])
        self.assertGreater(len(loaded_blob), 0)
        self.assertEqual(loaded_binding['blob_sha256'], binding['blob_sha256'])
        self.assertIn('MetalResources.dylib', loaded_pkg['files'])
        self.assertIn('wallpaper_shim.dylib', loaded_pkg['files'])
        self.assertIn('georead.dylib', loaded_pkg['files'])
        self.assertIn('gallium.cfg', loaded_pkg['files'])
        self.assertIn('gallium_metal_resources', loaded_pkg)
        self.assertIn('gallium_cfg', loaded_pkg)
        self.assertEqual(loaded_pkg['gallium_cfg']['allowed_processes'], ['AegirPoster', 'PosterBoard'])
        self.assertEqual(loaded_pkg['gallium_cfg']['cmdline_bytes_added'], 0)
        self.assertEqual(loaded_pkg['gallium_metal_resources']['gles_library_sha256'], loaded_pkg['library_sha256'])
        self.assertEqual(validate_wled_gpu_ram(loaded_pkg, loaded_binding), 'gles')

    def test_gallium_m15_r2b_turbo_coexistent_ram_admitted_and_validated(self):
        ram_dir = Path(__file__).resolve().parents[2] / 'build/gallium-m15-r2b-turbo-20261207/ram'
        if not (ram_dir / 'manifest.json').is_file():
            self.skipTest('gallium-m15-r2b-turbo RAM unavailable')
        raw_manifest = (ram_dir / 'manifest.json').read_bytes()
        package = json.loads(raw_manifest)
        binding = dict(
            library_sha256=package['library_sha256'],
            blob_sha256=package['blob_sha256'],
            manifest_sha256=hashlib.sha256(raw_manifest).hexdigest(),
        )
        loaded_blob, loaded_binding, loaded_pkg = load_ram(str(ram_dir))
        self.assertEqual(loaded_binding['library_sha256'], binding['library_sha256'])
        self.assertEqual(loaded_binding['manifest_sha256'], binding['manifest_sha256'])
        self.assertGreater(len(loaded_blob), 0)
        self.assertEqual(loaded_binding['blob_sha256'], binding['blob_sha256'])
        self.assertIn('MetalResources.dylib', loaded_pkg['files'])
        self.assertIn('wallpaper_shim.dylib', loaded_pkg['files'])
        self.assertIn('georead.dylib', loaded_pkg['files'])
        self.assertIn('gallium.cfg', loaded_pkg['files'])
        self.assertIn('quiet_stub.dylib', loaded_pkg['files'])
        self.assertIn('quiet.cfg', loaded_pkg['files'])
        self.assertTrue(loaded_pkg.get('wallpaper_shim_alias_w_verified'))
        self.assertTrue(loaded_pkg.get('quiet_stub_alias_q_verified'))
        self.assertEqual(loaded_pkg['gallium_cfg']['allowed_processes'], ['AegirPoster', 'PosterBoard', 'CollectionsPoster', 'PaperBoard'])
        self.assertEqual(loaded_pkg['gallium_cfg']['cmdline_bytes_added'], 0)
        self.assertEqual(loaded_pkg['quiet_cfg']['cmdline_bytes_added'], 0)
        self.assertEqual(loaded_pkg['gallium_metal_resources']['gles_library_sha256'], loaded_pkg['library_sha256'])
        self.assertEqual(validate_wled_gpu_ram(loaded_pkg, loaded_binding), 'gles')

    def test_gallium_m15_r2b_turbo_r2_coexistent_ram_admitted_and_validated(self):
        ram_dir = Path(__file__).resolve().parents[2] / 'build/gallium-m15-r2b-turbo-20261207/ram-r2'
        if not (ram_dir / 'manifest.json').is_file():
            self.skipTest('gallium-m15-r2b-turbo ram-r2 unavailable')
        raw_manifest = (ram_dir / 'manifest.json').read_bytes()
        package = json.loads(raw_manifest)
        binding = dict(
            library_sha256=package['library_sha256'],
            blob_sha256=package['blob_sha256'],
            manifest_sha256=hashlib.sha256(raw_manifest).hexdigest(),
        )
        loaded_blob, loaded_binding, loaded_pkg = load_ram(str(ram_dir))
        self.assertEqual(loaded_binding['library_sha256'], binding['library_sha256'])
        self.assertEqual(loaded_binding['manifest_sha256'], binding['manifest_sha256'])
        self.assertGreater(len(loaded_blob), 0)
        self.assertEqual(loaded_binding['blob_sha256'], binding['blob_sha256'])
        self.assertIn('MetalResources.dylib', loaded_pkg['files'])
        self.assertIn('wallpaper_shim.dylib', loaded_pkg['files'])
        self.assertIn('georead.dylib', loaded_pkg['files'])
        self.assertIn('gallium.cfg', loaded_pkg['files'])
        self.assertIn('quiet_stub.dylib', loaded_pkg['files'])
        self.assertIn('quiet.cfg', loaded_pkg['files'])
        self.assertTrue(loaded_pkg.get('wallpaper_shim_alias_w_verified'))
        self.assertTrue(loaded_pkg.get('quiet_stub_alias_q_verified'))
        self.assertEqual(loaded_pkg['gallium_cfg']['allowed_processes'], ['AegirPoster', 'PosterBoard', 'CollectionsPoster', 'PaperBoard'])
        self.assertEqual(loaded_pkg['gallium_cfg']['cmdline_bytes_added'], 0)
        self.assertEqual(loaded_pkg['quiet_cfg']['cmdline_bytes_added'], 0)
        self.assertEqual(loaded_pkg['gallium_metal_resources']['gles_library_sha256'], loaded_pkg['library_sha256'])
        self.assertEqual(validate_wled_gpu_ram(loaded_pkg, loaded_binding), 'gles')

    def test_v740_periph_kernel_opt_in_admission_and_default_v739_preserved(self):
        from diagnostic_candidate import (
            WLED_STAGE2_VERSION, WLED_STAGE2_KERNEL_SHA,
            PERIPH_V740_VERSION, PERIPH_V740_KERNEL_SHA, PERIPH_V740_MARKER,
            kernel_path,
        )
        from package_trial import REVIEWED_GALLIUM_M15_R2B_TURBO_R2_BLOB
        v739 = configuration(WLED_STAGE2_VERSION)
        v740 = configuration(PERIPH_V740_VERSION)
        self.assertEqual(v739['kernel_sha256'], WLED_STAGE2_KERNEL_SHA)
        self.assertEqual(v740['kernel_sha256'], PERIPH_V740_KERNEL_SHA)
        self.assertNotEqual(v739['kernel_sha256'], v740['kernel_sha256'])
        self.assertEqual(v740['source_hashes']['iokit/Kernel/arm/SweetGPU.cpp'], 'aa2c36792a2298b060aa858eabdc039522fcdde3cfdbafd453c5fc6c0683c157')
        self.assertEqual(kernel_path(PERIPH_V740_VERSION).name, 'kernel.v740.macho')
        k740 = kernel_path(PERIPH_V740_VERSION)
        k739 = kernel_path(WLED_STAGE2_VERSION)
        if k740.is_file() and k739.is_file():
            raw740 = k740.read_bytes()
            raw739 = k739.read_bytes()
            verify_wled_kernel(PERIPH_V740_VERSION, raw740)
            verify_wled_kernel(WLED_STAGE2_VERSION, raw739)
            with self.assertRaises(AssertionError):
                verify_wled_kernel(WLED_STAGE2_VERSION, raw740)
            with self.assertRaises(AssertionError):
                verify_wled_kernel(PERIPH_V740_VERSION, raw739)
            with self.assertRaisesRegex(ValueError, 'own diagnostic version'):
                verify_wled_kernel(730, PERIPH_V740_MARKER)
        rec = {
            'version': PERIPH_V740_VERSION,
            'trial_mode': 'gpu',
            'kernel_sha256': PERIPH_V740_KERNEL_SHA,
            'ram_library_binding': {'blob_sha256': REVIEWED_GALLIUM_M15_R2B_TURBO_R2_BLOB},
        }
        proof = prerequisites(rec, SimpleNamespace())
        self.assertEqual(proof['v740_offline_audit'], '13/13')
        with self.assertRaises(AssertionError):
            prerequisites(dict(rec, kernel_sha256=WLED_STAGE2_KERNEL_SHA), SimpleNamespace())
        with self.assertRaises(AssertionError):
            prerequisites(dict(rec, ram_library_binding={'blob_sha256': '0' * 64}), SimpleNamespace())


if __name__ == '__main__': unittest.main(verbosity=2)
