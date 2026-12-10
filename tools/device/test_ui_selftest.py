from contextlib import redirect_stdout
import io
import json
from pathlib import Path
import tempfile
import unittest

from PIL import Image, ImageDraw

import hashlib
from unittest import mock

from controller import Artifact, Journal
from run_trial import DiagnosticOps
import trial_evidence
from ui_selftest import (
    DeviceSafetyBinding,
    SELFTEST_DONE_FILENAME,
    resolve_parent_run_dir,
    write_selftest_done_marker,
    GLAYOUT_REV4_APPS,
    GuardrailError,
    HARNESS_VERSION,
    MAX_SCANOUT_FRAMES,
    PANEL_H,
    PANEL_W,
    POWER_KEY_MAX_MS,
    BaseSelftestTransport,
    SerialWorkerQueueTransport,
    compute_nonblack_pct,
    default_selftest_playbook,
    main as cli_main,
    parse_metal_m7_sys,
    parse_wled_events,
    playbook_metal_consumer_probe,
    playbook_settings_brightness,
    playbook_springboard_swipe,
    playbook_stage4_app_smoke,
    playbook_display_sleep_wake,
    playbook_stage5_multi_app_smoke,
    playbook_stage6_multi_app_smoke,
    playbook_stage7_multi_app_smoke,
    playbook_stage7_apps_round2,
    STAGE6_GALLIUM_PROCS,
    STAGE7_GALLIUM_PROCS,
    parse_display_sleep_wake_events,
    parse_crash_events,
    resolve_cycle_run_dir,
    run_selftest,
    validate_no_screen_collision,
    validate_playbook,
)

TOKEN = "0123456789abcdef"


def _make_home_png(path: Path, clock_tint: int = 0) -> None:
    im = Image.new("RGB", (PANEL_W, PANEL_H), (34, 72, 128))
    d = ImageDraw.Draw(im)
    # Simulated 2x2 widgets + icons + dock
    d.rectangle([38, 122, 326, 403], fill=(220, 230, 245))
    d.rectangle([393, 122, 681, 403], fill=(245, 220, 190))
    for r_y in (486, 672, 858):
        for c_x in (38, 215, 393, 570):
            d.rectangle([c_x, r_y, c_x + 112, r_y + 112], fill=(240, 240, 240))
    d.rectangle([30, 1106, 690, 1265], fill=(180, 190, 210))
    # Tiny status-bar clock delta on return (still >99% similar)
    if clock_tint:
        d.rectangle([320, 8, 400, 32], fill=(clock_tint, clock_tint, clock_tint))
    im.save(path, format="PNG")


def _make_home_page2_png(path: Path) -> None:
    im = Image.new("RGB", (PANEL_W, PANEL_H), (34, 72, 128))
    d = ImageDraw.Draw(im)
    for r_y in (114, 300, 486, 672, 858):
        for c_x in (38, 215, 393, 570):
            color = (142, 142, 147) if (r_y == 672 and c_x == 215) else (76, 175, 80)
            d.rectangle([c_x, r_y, c_x + 112, r_y + 112], fill=color)
    d.rectangle([30, 1106, 690, 1265], fill=(180, 190, 210))
    im.save(path, format="PNG")


def _make_settings_brightness_png(path: Path) -> None:
    im = Image.new("RGB", (PANEL_W, PANEL_H), (242, 242, 247))
    d = ImageDraw.Draw(im)
    d.rectangle([0, 0, PANEL_W, 130], fill=(255, 255, 255))
    d.rectangle([32, 180, PANEL_W - 32, 470], fill=(255, 255, 255))
    d.rectangle([32, 560, PANEL_W - 32, 700], fill=(255, 255, 255))
    d.rectangle([100, 634, 620, 646], fill=(0, 122, 255))
    im.save(path, format="PNG")


def _make_lockscreen_png(path: Path) -> None:
    im = Image.new("RGB", (PANEL_W, PANEL_H), (22, 90, 165))
    d = ImageDraw.Draw(im)
    d.rectangle([200, 140, 520, 300], fill=(245, 248, 255))
    im.save(path, format="PNG")


def _make_poster_switcher_png(path: Path) -> None:
    im = Image.new("RGB", (PANEL_W, PANEL_H), (12, 14, 18))
    d = ImageDraw.Draw(im)
    d.rectangle([110, 150, 610, 1020], fill=(195, 110, 235))
    d.rectangle([220, 1070, 500, 1140], fill=(60, 64, 72))
    im.save(path, format="PNG")


def _make_app_png(path: Path) -> None:
    im = Image.new("RGB", (PANEL_W, PANEL_H), (250, 250, 252))
    d = ImageDraw.Draw(im)
    d.rectangle([0, 0, PANEL_W, 120], fill=(235, 64, 52))
    for row in range(160, 1200, 120):
        d.rectangle([24, row, PANEL_W - 24, row + 80], fill=(230, 232, 238))
    im.save(path, format="PNG")


class MockTransport(BaseSelftestTransport):
    def __init__(self, frame_builders):
        self.frame_builders = frame_builders
        self.commands = []

    def wait_boot_ready(self, timeout_s: float) -> bool:
        return True

    def send_command(self, cmd: str) -> None:
        self.commands.append(cmd)

    def capture_scanout(self, frame_index: int, label: str, out_png: Path) -> Path:
        self.frame_builders[label](out_png)
        return out_png


class TelemetryMockTransport(MockTransport):
    def __init__(self, frame_builders, serial_log_text: str = ""):
        super().__init__(frame_builders)
        self._serial_log_text = serial_log_text

    def read_serial_log(self) -> str:
        return self._serial_log_text


class UiSelftestTests(unittest.TestCase):
    def test_e2e_three_frame_open_and_home_return_pass(self):
        with tempfile.TemporaryDirectory() as td:
            out = Path(td)
            tr = MockTransport({
                "home_before": lambda p: _make_home_png(p, 0),
                "app_opened": _make_app_png,
                "home_after": lambda p: _make_home_png(p, 200),
            })
            pb = default_selftest_playbook(271, 542, "Calendar")
            rep = run_selftest(pb, TOKEN, DeviceSafetyBinding(), tr, out, sleep_fn=lambda _: None)
            self.assertEqual(rep["verdict"], "PASS")
            self.assertGreater(rep["visual_checks"]["home_before_vs_app_opened_diff_pct"], 50.0)
            self.assertGreater(rep["visual_checks"]["home_before_vs_home_after_similarity_pct"], 99.0)
            self.assertEqual(tr.commands, ["tap 271 542 60", "key 3 80"])
            self.assertTrue((out / "selftest_contact_sheet.png").is_file())
            self.assertTrue((out / "selftest_report.json").is_file())
            loaded = json.loads((out / "selftest_report.json").read_text(encoding="utf-8"))
            self.assertEqual(loaded["verdict"], "PASS")

    def test_static_frame_fails_diff_check(self):
        with tempfile.TemporaryDirectory() as td:
            out = Path(td)
            tr = MockTransport({
                "home_before": lambda p: _make_home_png(p, 0),
                "app_opened": lambda p: _make_home_png(p, 0),
                "home_after": lambda p: _make_home_png(p, 0),
            })
            pb = default_selftest_playbook(271, 542, "Calendar")
            rep = run_selftest(pb, TOKEN, DeviceSafetyBinding(), tr, out, sleep_fn=lambda _: None)
            self.assertEqual(rep["verdict"], "FAIL")
            self.assertEqual(rep["visual_checks"]["home_before_vs_app_opened_diff_pct"], 0.0)
            self.assertTrue(any("open_diff_below_threshold" in f for f in rep["failures"]))

    def test_guardrail_rejects_power_key_over_500ms(self):
        pb = {"steps": [{"action": "key", "key": 0, "ms": 501}]}
        with self.assertRaises(GuardrailError):
            validate_playbook(pb, TOKEN, DeviceSafetyBinding())

    def test_guardrail_rejects_out_of_bounds_coords(self):
        with self.assertRaises(GuardrailError):
            validate_playbook({"steps": [{"action": "tap", "x": 720, "y": 100, "ms": 60}]}, TOKEN, DeviceSafetyBinding())
        with self.assertRaises(GuardrailError):
            validate_playbook(
                {"steps": [{"action": "swipe", "x1": 10, "y1": 10, "x2": 10, "y2": 1280, "ms": 300}]},
                TOKEN,
                DeviceSafetyBinding(),
            )

    def test_guardrail_rejects_too_many_scanouts(self):
        pb = {"steps": [{"action": "scanout", "label": f"f{i}"} for i in range(5)]}
        with self.assertRaises(GuardrailError):
            validate_playbook(pb, TOKEN, DeviceSafetyBinding())

    def test_guardrail_rejects_invalid_device_policy(self):
        pb = default_selftest_playbook()
        for bad in (
            DeviceSafetyBinding(serial="WRONG123"),
            DeviceSafetyBinding(com_port="COM4"),
            DeviceSafetyBinding(vid=0x18D1),
            DeviceSafetyBinding(max_cycles=2),
            DeviceSafetyBinding(expected_pon="0x00"),
        ):
            with self.assertRaises(GuardrailError):
                validate_playbook(pb, TOKEN, bad)


class UiSelftestV5Tests(unittest.TestCase):
    MOCK_WLED_LOG_PASS = "\n".join([
        "L2588: SWEET BACKLIGHT: setProperties brightness=1024 mapped_duty=1024 level=1024 has_level=1 fade=0 rc=0x0 duty0=1024 duty1=1024 fault=0 poison=0",
        "L47702: SWEET WLED SAMPLE token=0123456789abcdef id=1 state=6 fault=0 enabled=1 sinks=3 modulators=3 duty0=1024 duty1=1024 read_only=1 wire_crc=f2bfde44",
        "L52010: SWEET BACKLIGHT: setProperties brightness=2600 mapped_duty=2600 level=2600 has_level=1 fade=0 rc=0x0 duty0=2600 duty1=2600 fault=0 poison=0",
        "L52440: SWEET BACKLIGHT: setProperties brightness=720 mapped_duty=720 level=720 has_level=1 fade=0 rc=0x0 duty0=720 duty1=720 fault=0 poison=0",
        "L53000: SWEET WLED SAMPLE token=0123456789abcdef id=2 state=6 fault=0 enabled=1 sinks=3 modulators=3 duty0=720 duty1=720 read_only=1 wire_crc=12345678",
    ])

    MOCK_M7_SYS_LOG = "\n".join([
        "L9100: SWEET METAL M7 SYS mode=gallium p=backboardd sc_g=0 sc_fb=0 sr_g=0 sr_fb=0 fb=air:0,vdesc:0,fmt:0,mrt:0,msaa:0,sten:0,inst:0,other:0",
        "L14200: SWEET METAL M7 SYS mode=gallium p=AegirPoster sc_g=1 sc_fb=0 sr_g=16 sr_fb=0 fb=air:0,vdesc:0,fmt:0,mrt:0,msaa:0,sten:0,inst:0,other:0",
        "L14800: SWEET METAL M7 SYS mode=gallium p=AegirPoster sc_g=4 sc_fb=0 sr_g=64 sr_fb=0 fb=air:0,vdesc:0,fmt:0,mrt:0,msaa:0,sten:0,inst:0,other:0",
        "L15100: SWEET METAL M7 SYS mode=gallium p=PosterBoard sc_g=0 sc_fb=0 sr_g=8 sr_fb=0 fb=air:0,vdesc:0,fmt:0,mrt:0,msaa:0,sten:0,inst:0,other:0",
    ])

    def test_v5_version_and_glayout_rev4_coordinates(self):
        self.assertGreaterEqual(HARNESS_VERSION, 5)
        self.assertEqual(GLAYOUT_REV4_APPS["Settings"]["page"], 2)
        self.assertEqual((GLAYOUT_REV4_APPS["Settings"]["x"], GLAYOUT_REV4_APPS["Settings"]["y"]), (271, 727))

    def test_scene_a_settings_brightness_pass_and_wled_parse(self):
        wled = parse_wled_events(self.MOCK_WLED_LOG_PASS)
        self.assertTrue(wled["has_nonzero_duty0_change"])
        self.assertEqual(wled["distinct_nonzero_duty0"], [720, 1024, 2600])
        self.assertEqual(len(wled["duty0_transitions"]), 2)
        with tempfile.TemporaryDirectory() as td:
            tr = TelemetryMockTransport(
                {
                    "home_before": lambda p: _make_home_png(p, 0),
                    "settings_brightness": _make_settings_brightness_png,
                    "home_after": lambda p: _make_home_png(p, 180),
                },
                serial_log_text=self.MOCK_WLED_LOG_PASS,
            )
            pb = playbook_settings_brightness()
            self.assertLessEqual(sum(1 for s in pb["steps"] if s["action"] == "scanout"), MAX_SCANOUT_FRAMES)
            rep = run_selftest(pb, TOKEN, DeviceSafetyBinding(com_port="COM17"), tr, Path(td), sleep_fn=lambda _: None)
            self.assertEqual(rep["verdict"], "PASS")
            self.assertTrue(rep["wled_checks"]["has_nonzero_duty0_change"])
            self.assertIn("tap 271 727 80", tr.commands)

    def test_scene_a_fails_on_static_wled_or_fault(self):
        static_log = "L1: SWEET BACKLIGHT: setProperties brightness=1024 mapped_duty=1024 duty0=1024 duty1=1024 fault=0 poison=0\n"
        fault_log = (
            "L1: SWEET BACKLIGHT: setProperties brightness=1024 mapped_duty=1024 duty0=1024 duty1=1024 fault=0 poison=0\n"
            "L2: SWEET BACKLIGHT: setProperties brightness=2048 mapped_duty=2048 duty0=2048 duty1=2048 fault=1 poison=0\n"
        )
        for label, log_txt, expected_err in (
            ("static", static_log, "wled_no_nonzero_duty0_change"),
            ("fault", fault_log, "wled_fault_or_poison_detected"),
        ):
            with self.subTest(case=label), tempfile.TemporaryDirectory() as td:
                tr = TelemetryMockTransport(
                    {
                        "home_before": lambda p: _make_home_png(p, 0),
                        "settings_brightness": _make_settings_brightness_png,
                        "home_after": lambda p: _make_home_png(p, 0),
                    },
                    serial_log_text=log_txt,
                )
                rep = run_selftest(playbook_settings_brightness(), TOKEN, DeviceSafetyBinding(), tr, Path(td), sleep_fn=lambda _: None)
                self.assertEqual(rep["verdict"], "FAIL")
                self.assertTrue(any(expected_err in f for f in rep["failures"]))

    def test_scene_b_springboard_swipe_pass_and_failures(self):
        with tempfile.TemporaryDirectory() as td:
            tr = TelemetryMockTransport({
                "page1": lambda p: _make_home_png(p, 0),
                "page2": _make_home_page2_png,
                "page1_after": lambda p: _make_home_png(p, 190),
            })
            rep = run_selftest(playbook_springboard_swipe(), TOKEN, DeviceSafetyBinding(com_port="COM17"), tr, Path(td), sleep_fn=lambda _: None)
            self.assertEqual(rep["verdict"], "PASS")
            self.assertGreaterEqual(rep["visual_checks"]["page1_vs_page2_diff_pct"], 5.0)
            self.assertGreaterEqual(rep["visual_checks"]["page1_vs_page1_after_similarity_pct"], 85.0)

        with tempfile.TemporaryDirectory() as td:
            tr_stuck = TelemetryMockTransport({
                "page1": lambda p: _make_home_png(p, 0),
                "page2": lambda p: _make_home_png(p, 0),
                "page1_after": lambda p: _make_home_png(p, 0),
            })
            rep_stuck = run_selftest(playbook_springboard_swipe(), TOKEN, DeviceSafetyBinding(), tr_stuck, Path(td), sleep_fn=lambda _: None)
            self.assertEqual(rep_stuck["verdict"], "FAIL")
            self.assertTrue(any("page1_vs_page2_diff_below_threshold" in f for f in rep_stuck["failures"]))

    def test_scene_c_metal_consumer_probe_and_m7_sys_parse(self):
        parsed = parse_metal_m7_sys(self.MOCK_M7_SYS_LOG)
        self.assertEqual(parsed["line_count"], 4)
        self.assertEqual(parsed["active_gallium_processes"], ["AegirPoster", "PosterBoard"])
        self.assertEqual(parsed["total_sc_g"], 4)
        self.assertEqual(parsed["total_sr_g"], 72)
        self.assertEqual(parsed["total_fb_sum"], 0)

        with tempfile.TemporaryDirectory() as td:
            tr = TelemetryMockTransport(
                {
                    "lockscreen_before": _make_lockscreen_png,
                    "metal_consumer_active": _make_poster_switcher_png,
                    "home_after": lambda p: _make_home_png(p, 0),
                },
                serial_log_text=self.MOCK_M7_SYS_LOG,
            )
            pb = playbook_metal_consumer_probe(
                probe_mode="lockscreen-poster",
                require_m7_sys_lines=True,
                require_gallium_activity=True,
                max_fallback_total=0,
            )
            rep = run_selftest(pb, TOKEN, DeviceSafetyBinding(com_port="COM17"), tr, Path(td), sleep_fn=lambda _: None)
            self.assertEqual(rep["verdict"], "PASS")
            self.assertIn("tap 360 640 1200", tr.commands)
            self.assertEqual(rep["metal_m7_sys"]["total_sr_g"], 72)

        with tempfile.TemporaryDirectory() as td:
            tr_app = TelemetryMockTransport(
                {
                    "home_before": lambda p: _make_home_png(p, 0),
                    "metal_consumer_active": _make_app_png,
                    "home_after": lambda p: _make_home_png(p, 150),
                },
                serial_log_text=self.MOCK_M7_SYS_LOG,
            )
            rep_app = run_selftest(
                playbook_metal_consumer_probe(probe_mode="builtin-app", require_gallium_activity=True),
                TOKEN,
                DeviceSafetyBinding(),
                tr_app,
                Path(td),
                sleep_fn=lambda _: None,
            )
            self.assertEqual(rep_app["verdict"], "PASS")

    def test_v5_guardrails_power_500ms_and_cli_dump_and_transport_log(self):
        validate_playbook({"steps": [{"action": "key", "key": 0, "ms": POWER_KEY_MAX_MS}]}, TOKEN, DeviceSafetyBinding())
        validate_playbook({"steps": [{"action": "scanout", "label": f"f{i}"} for i in range(4)]}, TOKEN, DeviceSafetyBinding())
        with self.assertRaises(GuardrailError):
            validate_playbook(
                {"steps": [{"action": "scanout", "label": "f1"}], "visual_comparisons": [{"kind": "diff", "a": "f1", "b": "bad", "min_pct": 5.0}]},
                TOKEN,
                DeviceSafetyBinding(),
            )
        with tempfile.TemporaryDirectory() as td:
            run_dir = Path(td)
            tr = SerialWorkerQueueTransport(run_dir, TOKEN)
            self.assertEqual(tr.read_serial_log(), "")
            (run_dir / "serial.raw.log").write_text("SWEET WLED SAMPLE duty0=900 duty1=900 fault=0\n", encoding="utf-8")
            self.assertEqual(parse_wled_events(tr.read_serial_log())["distinct_nonzero_duty0"], [900])
        for sc in ("default", "settings-brightness", "springboard-swipe", "metal-consumer-probe", "stage4-app-smoke"):
            buf = io.StringIO()
            with redirect_stdout(buf):
                rc = cli_main(["--scenario", sc, "--dump-playbook"])
            self.assertEqual(rc, 0)
            validate_playbook(json.loads(buf.getvalue()), TOKEN, DeviceSafetyBinding(com_port="COM17"))

    def test_resolve_cycle_run_dir_parent_and_direct(self):
        with tempfile.TemporaryDirectory() as td:
            parent = Path(td)
            # Before cycle-01 exists, resolves to parent, then refreshes once cycle-01 appears.
            tr = SerialWorkerQueueTransport(parent, TOKEN, require_rmi4=False)
            self.assertEqual(resolve_cycle_run_dir(parent), parent)
            cycle01 = parent / "cycle-01"
            cycle01.mkdir()
            self.assertEqual(resolve_cycle_run_dir(parent), cycle01)
            self.assertEqual(resolve_cycle_run_dir(cycle01), cycle01)

            (cycle01 / "serial.raw.log").write_text(
                f"SWEET LOOP LIVE proto=1 token={TOKEN}\n", encoding="utf-8"
            )
            self.assertTrue(tr.wait_boot_ready(1.0))
            self.assertEqual(tr.run_dir, cycle01)
            tr.send_command("key 3 80")
            self.assertTrue((cycle01 / "serial-commands.jsonl").is_file())
            self.assertFalse((parent / "serial-commands.jsonl").exists())

    def test_screen_collision_guard_rejects_and_allows(self):
        with tempfile.TemporaryDirectory() as td:
            root = Path(td)
            bundle = root / "bundle"
            bundle.mkdir()
            (bundle / "artifacts.json").write_text(
                json.dumps({"artifacts": [{"id": "a", "screen_capture_after_seconds": 150}]}),
                encoding="utf-8",
            )
            (bundle / "plan.json").write_text(
                json.dumps({"screen_required": True, "screen_capture_after_seconds": 150}),
                encoding="utf-8",
            )

            run_dir = root / "run"
            (run_dir / "cycle-01").mkdir(parents=True)
            (run_dir / "stage-inputs.json").write_text(
                json.dumps({"bundle": str(bundle), "disable_auto_screen": False}),
                encoding="utf-8",
            )
            with self.assertRaises(GuardrailError):
                validate_no_screen_collision(run_dir)
            with self.assertRaises(GuardrailError):
                validate_no_screen_collision(run_dir / "cycle-01")
            with self.assertRaises(GuardrailError):
                cli_main([
                    "--run-dir", str(run_dir),
                    "--out-dir", str(root / "out"),
                    "--token", TOKEN,
                    "--scenario", "springboard-swipe",
                ])

            # Explicitly disabling auto-screen via run_trial.py --disable-auto-screen unblocks ui_selftest.
            (run_dir / "stage-inputs.json").write_text(
                json.dumps({"bundle": str(bundle), "disable_auto_screen": True}),
                encoding="utf-8",
            )
            validate_no_screen_collision(run_dir)
            validate_no_screen_collision(run_dir / "cycle-01")



def _make_black_png(path: Path) -> None:
    Image.new("RGB", (PANEL_W, PANEL_H), (0, 0, 0)).save(path, format="PNG")


class UiSelftestV6Tests(unittest.TestCase):
    MOCK_STAGE4_M7_SYS_LOG = "\n".join([
        "L9100: SWEET METAL M7 SYS mode=gallium p=SpringBoard sc_g=2 sc_fb=0 sr_g=14 sr_fb=0 fb=air:0,vdesc:0,fmt:0,mrt:0,msaa:0,sten:0,inst:0,other:0",
        "L16400: SWEET METAL M7 SYS mode=gallium p=Preferences sc_g=1 sc_fb=0 sr_g=22 sr_fb=0 fb=air:0,vdesc:0,fmt:0,mrt:0,msaa:0,sten:0,inst:0,other:0",
    ])

    def test_v6_version_and_stage4_app_smoke_pass(self):
        self.assertGreaterEqual(HARNESS_VERSION, 6)
        pb = playbook_stage4_app_smoke(require_m7_sys_lines=True, require_gallium_activity=True, max_fallback_total=0)
        scanout_labels = [s["label"] for s in pb["steps"] if s["action"] == "scanout"]
        self.assertEqual(scanout_labels, ["home_before", "settings_opened", "home_after"])
        self.assertLessEqual(len(scanout_labels), MAX_SCANOUT_FRAMES)
        self.assertEqual(sum(1 for s in pb["steps"] if s["action"] == "key" and s.get("key") == 0), 0)

        with tempfile.TemporaryDirectory() as td:
            tr = TelemetryMockTransport(
                {
                    "home_before": lambda p: _make_home_png(p, 0),
                    "settings_opened": _make_settings_brightness_png,
                    "home_after": lambda p: _make_home_png(p, 175),
                },
                serial_log_text=self.MOCK_STAGE4_M7_SYS_LOG,
            )
            rep = run_selftest(pb, TOKEN, DeviceSafetyBinding(com_port="COM17"), tr, Path(td), sleep_fn=lambda _: None)
            self.assertEqual(rep["verdict"], "PASS")
            self.assertEqual(rep["harness_version"], HARNESS_VERSION)
            self.assertGreaterEqual(rep["visual_checks"]["home_before_vs_settings_opened_diff_pct"], 5.0)
            self.assertGreaterEqual(rep["visual_checks"]["settings_opened_nonblack_pct"], 5.0)
            self.assertGreaterEqual(rep["visual_checks"]["home_before_vs_home_after_similarity_pct"], 85.0)
            self.assertIn("tap 271 727 80", tr.commands)
            self.assertEqual(rep["metal_m7_sys"]["active_gallium_processes"], ["Preferences", "SpringBoard"])
            self.assertEqual(rep["metal_m7_sys"]["total_fb_sum"], 0)

    def test_stage4_app_smoke_fails_on_black_settings_frame(self):
        with tempfile.TemporaryDirectory() as td:
            black_png = Path(td) / "black.png"
            _make_black_png(black_png)
            self.assertEqual(compute_nonblack_pct(black_png), 0.0)

            tr = TelemetryMockTransport(
                {
                    "home_before": lambda p: _make_home_png(p, 0),
                    "settings_opened": _make_black_png,
                    "home_after": lambda p: _make_home_png(p, 160),
                },
                serial_log_text=self.MOCK_STAGE4_M7_SYS_LOG,
            )
            rep = run_selftest(playbook_stage4_app_smoke(), TOKEN, DeviceSafetyBinding(), tr, Path(td), sleep_fn=lambda _: None)
            self.assertEqual(rep["verdict"], "FAIL")
            self.assertEqual(rep["visual_checks"]["settings_opened_nonblack_pct"], 0.0)
            self.assertTrue(any("settings_opened_nonblack_below_threshold" in f for f in rep["failures"]))

    def test_stage4_app_smoke_fails_on_static_or_broken_home_return(self):
        with tempfile.TemporaryDirectory() as td:
            tr_static = TelemetryMockTransport({
                "home_before": lambda p: _make_home_png(p, 0),
                "settings_opened": lambda p: _make_home_png(p, 0),
                "home_after": lambda p: _make_home_png(p, 0),
            })
            rep_static = run_selftest(playbook_stage4_app_smoke(), TOKEN, DeviceSafetyBinding(), tr_static, Path(td), sleep_fn=lambda _: None)
            self.assertEqual(rep_static["verdict"], "FAIL")
            self.assertTrue(any("home_before_vs_settings_opened_diff_below_threshold" in f for f in rep_static["failures"]))

        with tempfile.TemporaryDirectory() as td:
            tr_stuck = TelemetryMockTransport({
                "home_before": lambda p: _make_home_png(p, 0),
                "settings_opened": _make_settings_brightness_png,
                "home_after": _make_settings_brightness_png,
            })
            rep_stuck = run_selftest(playbook_stage4_app_smoke(), TOKEN, DeviceSafetyBinding(), tr_stuck, Path(td), sleep_fn=lambda _: None)
            self.assertEqual(rep_stuck["verdict"], "FAIL")
            self.assertTrue(any("home_before_vs_home_after_similarity_below_threshold" in f for f in rep_stuck["failures"]))

    def test_stage4_app_smoke_guardrails_and_collision_integration(self):
        with self.assertRaises(GuardrailError):
            validate_playbook(
                {"steps": [{"action": "scanout", "label": "home_before"}], "nonblack_checks": [{"label": "missing", "min_pct": 5.0}]},
                TOKEN,
                DeviceSafetyBinding(),
            )
        with tempfile.TemporaryDirectory() as td:
            root = Path(td)
            bundle = root / "bundle"
            bundle.mkdir()
            (bundle / "artifacts.json").write_text(
                json.dumps({"artifacts": [{"id": "a", "screen_capture_after_seconds": 150}]}),
                encoding="utf-8",
            )
            run_dir = root / "run"
            (run_dir / "cycle-01").mkdir(parents=True)
            (run_dir / "stage-inputs.json").write_text(
                json.dumps({"bundle": str(bundle), "disable_auto_screen": False}),
                encoding="utf-8",
            )
            with self.assertRaises(GuardrailError):
                cli_main([
                    "--run-dir", str(run_dir),
                    "--out-dir", str(root / "out"),
                    "--token", TOKEN,
                    "--scenario", "stage4-app-smoke",
                ])



class _FakePollProcess:
    def __init__(self, poll_result=None):
        self._poll_result = poll_result

    def poll(self):
        return self._poll_result


class _FakeCaptureProcess:
    def __init__(self, poll_result=None):
        self.process = _FakePollProcess(poll_result)


class Stage4SelftestRaceAndEvidenceFixTests(unittest.TestCase):
    def _make_observe_ops(self, root: Path, token: str, scripted_lines, *, hold=False, min_obs=0, hold_timeout=0, on_tick=None):
        journal = Journal(root)
        cycle_dir = root / "cycle-01"
        cycle_dir.mkdir(parents=True, exist_ok=True)
        (cycle_dir / "serial.raw.log").write_text("", encoding="utf-8")

        class _TestDiagnosticOps(DiagnosticOps):
            def __init__(self, j):
                super().__init__(j)
                self.directory = cycle_dir
                self.capture_process = _FakeCaptureProcess(None)
                self.disable_auto_screen = True
                self.hold_for_selftest = hold
                self.min_observe_seconds = min_obs
                self.selftest_hold_timeout = hold_timeout
                self._tick = 0
                self._scripted = list(scripted_lines)
                self._on_tick = on_tick

            def lines(self):
                self._tick += 1
                if self._on_tick is not None:
                    self._on_tick(self._tick)
                if self._scripted:
                    return self._scripted.pop(0)
                return []

        return _TestDiagnosticOps(journal), journal, cycle_dir

    def _make_artifact(self, token: str, mode: str = "gpu"):
        return Artifact({
            "id": "test-art",
            "token": token,
            "trial_mode": mode,
            "watchdog_seconds": 420,
            "screen_capture_after_seconds": 150,
        })

    def test_hold_for_selftest_delays_goals_stable_until_matching_done_marker(self):
        with tempfile.TemporaryDirectory() as td:
            root = Path(td)
            out_dir = root / "selftest-out"
            now_box = [0.0]

            def fake_monotonic():
                return now_box[0]

            def fake_sleep(_dt):
                now_box[0] += 10.0

            def on_tick(tick):
                if tick == 4:
                    # Wrong token must NOT release the hold.
                    write_selftest_done_marker(root, {"token": "fedcba9876543210", "verdict": "PASS"})
                elif tick == 6:
                    # Real ui_selftest completion writes matching token atomically.
                    tr = TelemetryMockTransport({
                        "home_before": lambda path: _make_home_png(path, 0),
                        "settings_opened": _make_settings_brightness_png,
                        "home_after": lambda path: _make_home_png(path, 175),
                    })
                    run_selftest(
                        playbook_stage4_app_smoke(),
                        TOKEN,
                        DeviceSafetyBinding(com_port="COM17"),
                        tr,
                        out_dir,
                        sleep_fn=lambda _: None,
                        done_marker_dir=root / "cycle-01",
                    )

            scripted = [
                [
                    f"SWEET LOOP LIVE proto=1 token={TOKEN}",
                    "SWEET GLAYOUT END rev=4",
                ]
            ]
            ops, _journal, _cycle = self._make_observe_ops(
                root, TOKEN, scripted, hold=True, min_obs=0, hold_timeout=0, on_tick=on_tick
            )
            # Advance clock past 180s + stable_seconds quickly by stepping 50s per sleep.
            def fast_sleep(_dt):
                now_box[0] += 50.0

            step = {
                "observe_seconds": 360,
                "stable_seconds": 30,
                "goals": [f"SWEET LOOP LIVE proto=1 token={TOKEN}", "SWEET GLAYOUT END rev=4"],
            }
            with mock.patch("run_trial.time.monotonic", side_effect=fake_monotonic),                  mock.patch("run_trial.time.sleep", side_effect=fast_sleep):
                decision, live = ops.observe(self._make_artifact(TOKEN), step)

            self.assertEqual(decision.kind, "PASS")
            self.assertEqual(decision.reason, "GOALS_STABLE")
            self.assertTrue(live)
            # Tick 1=0s, 2=50s, 3=100s, 4=150s(wrong token), 5=200s(HOLD ACTIVE), 6=250s(matching marker -> PASS).
            self.assertGreaterEqual(now_box[0], 250.0)
            events = [json.loads(l) for l in (root / "events.jsonl").read_text(encoding="utf-8").splitlines()]
            states = [e["state"] for e in events]
            self.assertIn("SELFTEST_HOLD_ACTIVE", states)
            self.assertIn("SELFTEST_DONE_DETECTED", states)
            self.assertTrue((root / SELFTEST_DONE_FILENAME).is_file())
            self.assertEqual(resolve_parent_run_dir(root / "cycle-01"), root)

    def test_selftest_error_still_writes_done_marker_for_clean_return(self):
        class _FailingTransport(BaseSelftestTransport):
            def wait_boot_ready(self, timeout_s: float) -> bool:
                return True

            def send_command(self, cmd: str) -> None:
                pass

            def capture_scanout(self, frame_index: int, label: str, out_png: Path) -> Path:
                raise TimeoutError("simulated scanout timeout")

        with tempfile.TemporaryDirectory() as td:
            root = Path(td)
            (root / "stage-inputs.json").write_text(json.dumps({"disable_auto_screen": True}), encoding="utf-8")
            (root / "cycle-01").mkdir()
            with self.assertRaises(TimeoutError):
                run_selftest(
                    playbook_stage4_app_smoke(),
                    TOKEN,
                    DeviceSafetyBinding(com_port="COM17"),
                    _FailingTransport(),
                    root / "out",
                    sleep_fn=lambda _: None,
                    done_marker_dir=root / "cycle-01",
                )
            marker = json.loads((root / SELFTEST_DONE_FILENAME).read_text(encoding="utf-8"))
            self.assertEqual(marker["token"], TOKEN)
            self.assertEqual(marker["verdict"], "ERROR")
            self.assertIn("TimeoutError", marker["error"])

    def test_hold_timeout_and_panic_bypass_and_default_unchanged(self):
        # 1) Explicit selftest_hold_timeout triggers STOP/SELFTEST_HOLD_TIMEOUT with live=True.
        with tempfile.TemporaryDirectory() as td:
            root = Path(td)
            now_box = [0.0]
            ops, _j, _c = self._make_observe_ops(
                root,
                TOKEN,
                [[f"SWEET LOOP LIVE proto=1 token={TOKEN}", "SWEET GLAYOUT END rev=4"]],
                hold=True,
                hold_timeout=240,
            )
            step = {
                "observe_seconds": 360,
                "stable_seconds": 30,
                "goals": [f"SWEET LOOP LIVE proto=1 token={TOKEN}", "SWEET GLAYOUT END rev=4"],
            }
            with mock.patch("run_trial.time.monotonic", side_effect=lambda: now_box[0]),                  mock.patch("run_trial.time.sleep", side_effect=lambda _: now_box.__setitem__(0, now_box[0] + 60.0)):
                decision, live = ops.observe(self._make_artifact(TOKEN), step)
            self.assertEqual((decision.kind, decision.reason, live), ("STOP", "SELFTEST_HOLD_TIMEOUT", True))

        # 2) Kernel panic during hold bypasses hold immediately.
        with tempfile.TemporaryDirectory() as td:
            root = Path(td)
            now_box = [0.0]
            ops, _j, _c = self._make_observe_ops(
                root,
                TOKEN,
                [
                    [f"SWEET LOOP LIVE proto=1 token={TOKEN}", "SWEET GLAYOUT END rev=4"],
                    [],
                    [],
                    [],
                    ["panic(cpu 0 caller 0xffff): simulated"],
                ],
                hold=True,
            )
            step = {
                "observe_seconds": 360,
                "stable_seconds": 30,
                "goals": [f"SWEET LOOP LIVE proto=1 token={TOKEN}", "SWEET GLAYOUT END rev=4"],
            }
            with mock.patch("run_trial.time.monotonic", side_effect=lambda: now_box[0]),                  mock.patch("run_trial.time.sleep", side_effect=lambda _: now_box.__setitem__(0, now_box[0] + 50.0)):
                decision, live = ops.observe(self._make_artifact(TOKEN), step)
            self.assertEqual((decision.kind, decision.reason, live), ("REVISE", "KERNEL_PANIC", True))

        # 3) min_observe_seconds raises minimum window; default (hold=False, min_obs=0) returns at 180s unchanged.
        with tempfile.TemporaryDirectory() as td:
            root = Path(td)
            now_box = [0.0]
            ops_def, _j, _c = self._make_observe_ops(
                root,
                TOKEN,
                [[f"SWEET LOOP LIVE proto=1 token={TOKEN}", "SWEET GLAYOUT END rev=4"]],
                hold=False,
                min_obs=0,
            )
            step = {
                "observe_seconds": 360,
                "stable_seconds": 30,
                "goals": [f"SWEET LOOP LIVE proto=1 token={TOKEN}", "SWEET GLAYOUT END rev=4"],
            }
            with mock.patch("run_trial.time.monotonic", side_effect=lambda: now_box[0]),                  mock.patch("run_trial.time.sleep", side_effect=lambda _: now_box.__setitem__(0, now_box[0] + 60.0)):
                decision, live = ops_def.observe(self._make_artifact(TOKEN), step)
            self.assertEqual((decision.kind, decision.reason, live), ("PASS", "GOALS_STABLE", True))
            self.assertEqual(now_box[0], 180.0)

        with tempfile.TemporaryDirectory() as td:
            root = Path(td)
            now_box = [0.0]
            ops_min, _j, _c = self._make_observe_ops(
                root,
                TOKEN,
                [[f"SWEET LOOP LIVE proto=1 token={TOKEN}", "SWEET GLAYOUT END rev=4"]],
                hold=False,
                min_obs=260,
            )
            step = {
                "observe_seconds": 360,
                "stable_seconds": 30,
                "goals": [f"SWEET LOOP LIVE proto=1 token={TOKEN}", "SWEET GLAYOUT END rev=4"],
            }
            with mock.patch("run_trial.time.monotonic", side_effect=lambda: now_box[0]),                  mock.patch("run_trial.time.sleep", side_effect=lambda _: now_box.__setitem__(0, now_box[0] + 60.0)):
                decision, live = ops_min.observe(self._make_artifact(TOKEN), step)
            self.assertEqual((decision.kind, decision.reason, live), ("PASS", "GOALS_STABLE", True))
            self.assertEqual(now_box[0], 300.0)

    def _build_minimal_private_trial_dir(self, root: Path, *, disable_auto_screen: bool, frame_cmds: int, external_frames: int = 0, write_done: bool = False):
        cycle = root / "cycle-01"
        cycle.mkdir(parents=True, exist_ok=True)
        lines = [
            f"SWEET LOOP LIVE proto=1 token={TOKEN}",
            "SWEET RMI4: F12 page=0x12",
            "SWEET VM RO END snap=1 valid=1 hash=deadbeef writes=0 complete=1",
            "SWEET VM RO END snap=2 valid=1 hash=deadbeef writes=0 complete=1",
            "SWEET SMEM STATE END snap=1 mode=2 attempted=9 writes=0 unowned_reads=0 complete=1",
            "SWEET SMEM STATE END snap=2 mode=2 attempted=9 writes=0 unowned_reads=0 complete=1",
            f"SWEET LOOP MAP_BOUNDARY token={TOKEN} serialized=0 claimed=1",
        ]
        for idx in range(1, external_frames + 1):
            lines.append(f"SWEET SCREEN END token={TOKEN} id={idx} ok=1")
        checkpoint_raw = ("\n".join(lines) + "\n").encode("ascii")
        tail_raw = f"SWEET LOOP ACK FASTBOOT token={TOKEN}\nSWEET LOOP RESET pon=0x06\n".encode("ascii")
        full_raw = checkpoint_raw + tail_raw
        (cycle / "serial.raw.log").write_bytes(full_raw)
        cmds = [{"command": "frame"} for _ in range(frame_cmds)]
        (cycle / "serial-commands.jsonl").write_text(
            "\n".join(json.dumps(c) for c in cmds) + ("\n" if cmds else ""),
            encoding="utf-8",
        )
        (root / "stage-inputs.json").write_text(
            json.dumps({"disable_auto_screen": disable_auto_screen}),
            encoding="utf-8",
        )
        events = []
        if disable_auto_screen:
            events.append({"state": "AUTO_SCREEN_DISABLED", "reason": "ui_selftest_owns_scanout", "original_capture_after": 150})
        (root / "events.jsonl").write_text(
            "\n".join(json.dumps(e) for e in events) + ("\n" if events else ""),
            encoding="utf-8",
        )
        if write_done:
            write_selftest_done_marker(root, {"token": TOKEN, "verdict": "PASS", "frames": ["home_before", "settings_opened", "home_after"]})
        artifact = {
            "id": "priv-1",
            "version": 740,
            "trial_mode": "private",
            "token": TOKEN,
            "kernel_sha256": "a" * 64,
            "sha256": "b" * 64,
            "watchdog_seconds": 420,
            "screen_capture_after_seconds": 150,
            "screen_snapshot_binding": {"protocol": 1},
        }
        row = {
            "cycle": 1,
            "artifact": artifact,
            "simulated": False,
            "result": "PASS",
            "live": True,
            "boot_wire": {
                "serial": "BH905ND69G",
                "retries": 0,
                "download_command_attempts": 1,
                "boot_command_attempts": 1,
                "image_sha256": "b" * 64,
            },
            "boot_dispatches": 1,
            "reset_requests": 1,
            "reset_ack": True,
            "fastboot_returned": True,
            "reset_to_fastboot_seconds": 35.0,
            "log_sha256": hashlib.sha256(full_raw).hexdigest(),
            "checkpoint_log_bytes": len(checkpoint_raw),
            "checkpoint_log_sha256": hashlib.sha256(checkpoint_raw).hexdigest(),
        }
        (root / "results.json").write_text(json.dumps([row]), encoding="utf-8")

    def test_trial_evidence_tolerates_missing_screen_when_auto_screen_disabled_and_rejects_otherwise(self):
        # 1) --disable-auto-screen with 0, 1, or 3 external ui_selftest frames succeeds cleanly without KeyError.
        for frame_cmds, ext_frames, write_done in ((0, 0, False), (1, 0, False), (3, 3, True)):
            with self.subTest(frame_cmds=frame_cmds, ext_frames=ext_frames), tempfile.TemporaryDirectory() as td:
                root = Path(td)
                self._build_minimal_private_trial_dir(
                    root, disable_auto_screen=True, frame_cmds=frame_cmds, external_frames=ext_frames, write_done=write_done
                )
                with mock.patch.object(trial_evidence, "verify_record", return_value={}),                      mock.patch.object(trial_evidence, "prove_payload", return_value={"ok": True}),                      mock.patch.object(trial_evidence, "inspect_return", return_value={"complete": True}),                      mock.patch.object(trial_evidence.Artifact, "validate", return_value=None):
                    rep = trial_evidence.verify(root, "private")
                self.assertTrue(rep["screen"]["auto_screen_disabled"])
                self.assertEqual(rep["screen"]["reason"], "ui_selftest_owns_scanout")
                self.assertEqual(rep["screen"]["frame_commands_logged"], frame_cmds)
                self.assertEqual(rep["screen"]["external_screen_frames_in_log"], ext_frames)
                self.assertFalse(rep["screen"]["current_boot_source_and_payload_checked"])
                if write_done:
                    self.assertEqual(rep["screen"]["external_selftest_done"]["verdict"], "PASS")
                else:
                    self.assertIsNone(rep["screen"]["external_selftest_done"])

        # 2) Regular run (disable_auto_screen=False) missing row['screen'] MUST still fail strictly.
        with tempfile.TemporaryDirectory() as td:
            root = Path(td)
            self._build_minimal_private_trial_dir(root, disable_auto_screen=False, frame_cmds=1)
            with mock.patch.object(trial_evidence, "verify_record", return_value={}),                  mock.patch.object(trial_evidence, "prove_payload", return_value={"ok": True}),                  mock.patch.object(trial_evidence, "inspect_return", return_value={"complete": True}),                  mock.patch.object(trial_evidence.Artifact, "validate", return_value=None):
                with self.assertRaises(AssertionError):
                    trial_evidence.verify(root, "private")

def _make_calendar_app_png(path: Path) -> None:
    im = Image.new("RGB", (PANEL_W, PANEL_H), (250, 245, 240))
    d = ImageDraw.Draw(im)
    d.rectangle([0, 0, PANEL_W, 130], fill=(220, 48, 48))
    for row in range(6):
        y = 180 + row * 170
        d.rectangle([32, y, PANEL_W - 32, y + 120], fill=(230, 232, 238))
    im.save(path, format="PNG")


class UiSelftestV7Tests(unittest.TestCase):
    MOCK_SLEEP_WAKE_LOG = "\n".join([
        "SWEET FB: display off",
        "SWEET FB BL SYNC: off=1 rc=0 duty=0 sleeps=1 wakes=0 faults=0",
        "SWEET FB: sleep idle VSync 100ms (10 Hz)",
        "SWEET FB: display on",
        "SWEET FB BL SYNC: off=0 rc=0 duty=1024 sleeps=1 wakes=1 faults=0",
    ])

    MOCK_STAGE5_CLEAN_LOG = "\n".join([
        "SWEET METAL M7 SYS mode=gallium p=SpringBoard sc_g=2 sc_fb=0 sr_g=16 sr_fb=0 fb=air:0,vdesc:0,fmt:0,mrt:0,msaa:0,sten:0,inst:0,other:0",
        "SWEET METAL M7 SYS mode=gallium p=MobileCal sc_g=1 sc_fb=0 sr_g=11 sr_fb=0 fb=air:0,vdesc:0,fmt:0,mrt:0,msaa:0,sten:0,inst:0,other:0",
        "SWEET METAL M7 SYS mode=gallium p=Preferences sc_g=1 sc_fb=0 sr_g=22 sr_fb=0 fb=air:0,vdesc:0,fmt:0,mrt:0,msaa:0,sten:0,inst:0,other:0",
    ])

    def test_v7_display_sleep_wake_pass_and_done_marker(self):
        self.assertEqual(HARNESS_VERSION, 8)
        pb = playbook_display_sleep_wake(require_vsync_downclock=True)
        scanout_labels = [s["label"] for s in pb["steps"] if s["action"] == "scanout"]
        self.assertEqual(scanout_labels, ["home_before", "after_wake"])
        self.assertLessEqual(len(scanout_labels), MAX_SCANOUT_FRAMES)
        power_keys = [s for s in pb["steps"] if s["action"] == "key" and s.get("key") == 0]
        self.assertEqual(len(power_keys), 2)
        self.assertTrue(all(20 <= s["ms"] <= 500 for s in power_keys))

        with tempfile.TemporaryDirectory() as td:
            root = Path(td)
            (root / "stage-inputs.json").write_text(json.dumps({"disable_auto_screen": True}), encoding="utf-8")
            cycle = root / "cycle-01"
            cycle.mkdir()
            tr = TelemetryMockTransport(
                {
                    "home_before": lambda p: _make_home_png(p, 0),
                    "after_wake": lambda p: _make_home_png(p, 175),
                },
                serial_log_text=self.MOCK_SLEEP_WAKE_LOG,
            )
            rep = run_selftest(
                pb,
                TOKEN,
                DeviceSafetyBinding(com_port="COM17"),
                tr,
                root / "out",
                sleep_fn=lambda _: None,
                done_marker_dir=cycle,
            )
            self.assertEqual(rep["verdict"], "PASS", rep["failures"])
            self.assertEqual(rep["harness_version"], 8)
            self.assertGreaterEqual(rep["visual_checks"]["home_before_vs_after_wake_similarity_pct"], 85.0)
            self.assertGreaterEqual(rep["visual_checks"]["after_wake_nonblack_pct"], 5.0)
            self.assertTrue(rep["display_sleep_wake"]["wled_off_and_wake_verified"])
            self.assertTrue(rep["display_sleep_wake"]["vsync_downclock_observed"])
            self.assertEqual(rep["crash_checks"]["total_crashes"], 0)
            self.assertEqual(tr.commands.count("key 0 80"), 2)
            marker = json.loads((root / SELFTEST_DONE_FILENAME).read_text(encoding="utf-8"))
            self.assertEqual(marker["token"], TOKEN)
            self.assertEqual(marker["scenario"], "display-sleep-wake")
            self.assertEqual(marker["verdict"], "PASS")

    def test_v7_display_sleep_wake_rejects_black_wake_missing_sync_and_bad_power_ms(self):
        with self.assertRaises(GuardrailError):
            playbook_display_sleep_wake(power_key_ms=600)

        # 1) Black post-wake frame fails nonblack & similarity checks.
        with tempfile.TemporaryDirectory() as td:
            tr = TelemetryMockTransport(
                {
                    "home_before": lambda p: _make_home_png(p, 0),
                    "after_wake": _make_black_png,
                },
                serial_log_text=self.MOCK_SLEEP_WAKE_LOG,
            )
            rep = run_selftest(
                playbook_display_sleep_wake(),
                TOKEN,
                DeviceSafetyBinding(),
                tr,
                Path(td),
                sleep_fn=lambda _: None,
            )
            self.assertEqual(rep["verdict"], "FAIL")
            self.assertTrue(any("after_wake_nonblack_below_threshold" in f for f in rep["failures"]))

        # 2) Missing WLED BL SYNC or VSync downclock fails when required.
        with tempfile.TemporaryDirectory() as td:
            tr = TelemetryMockTransport(
                {
                    "home_before": lambda p: _make_home_png(p, 0),
                    "after_wake": lambda p: _make_home_png(p, 0),
                },
                serial_log_text="SWEET FB: display off\nSWEET FB: display on\n",
            )
            rep = run_selftest(
                playbook_display_sleep_wake(require_vsync_downclock=True),
                TOKEN,
                DeviceSafetyBinding(),
                tr,
                Path(td),
                sleep_fn=lambda _: None,
            )
            self.assertEqual(rep["verdict"], "FAIL")
            self.assertTrue(any("wled_sync_incomplete" in f for f in rep["failures"]))
            self.assertTrue(any("vsync_downclock_missing" in f for f in rep["failures"]))

    def test_v7_stage5_multi_app_smoke_pass_and_done_marker(self):
        pb = playbook_stage5_multi_app_smoke(
            require_m7_sys_lines=True,
            require_gallium_activity=True,
            max_fallback_total=0,
        )
        scanout_labels = [s["label"] for s in pb["steps"] if s["action"] == "scanout"]
        self.assertEqual(scanout_labels, ["home_before", "app1_opened", "app2_opened", "home_after"])
        self.assertEqual(len(scanout_labels), MAX_SCANOUT_FRAMES)
        self.assertEqual(sum(1 for s in pb["steps"] if s["action"] == "key" and s.get("key") == 0), 0)

        with tempfile.TemporaryDirectory() as td:
            root = Path(td)
            (root / "stage-inputs.json").write_text(json.dumps({"disable_auto_screen": True}), encoding="utf-8")
            cycle = root / "cycle-01"
            cycle.mkdir()
            tr = TelemetryMockTransport(
                {
                    "home_before": lambda p: _make_home_png(p, 0),
                    "app1_opened": _make_calendar_app_png,
                    "app2_opened": _make_settings_brightness_png,
                    "home_after": lambda p: _make_home_png(p, 175),
                },
                serial_log_text=self.MOCK_STAGE5_CLEAN_LOG,
            )
            rep = run_selftest(
                pb,
                TOKEN,
                DeviceSafetyBinding(com_port="COM17"),
                tr,
                root / "out",
                sleep_fn=lambda _: None,
                done_marker_dir=cycle,
            )
            self.assertEqual(rep["verdict"], "PASS", rep["failures"])
            self.assertGreaterEqual(rep["visual_checks"]["home_before_vs_app1_opened_diff_pct"], 5.0)
            self.assertGreaterEqual(rep["visual_checks"]["home_before_vs_app2_opened_diff_pct"], 5.0)
            self.assertGreaterEqual(rep["visual_checks"]["app1_opened_vs_app2_opened_diff_pct"], 5.0)
            self.assertGreaterEqual(rep["visual_checks"]["home_before_vs_home_after_similarity_pct"], 85.0)
            self.assertEqual(rep["crash_checks"]["total_crashes"], 0)
            self.assertEqual(
                rep["metal_m7_sys"]["active_gallium_processes"],
                ["MobileCal", "Preferences", "SpringBoard"],
            )
            self.assertIn("tap 271 542 80", tr.commands)
            self.assertIn("tap 271 727 80", tr.commands)
            marker = json.loads((root / SELFTEST_DONE_FILENAME).read_text(encoding="utf-8"))
            self.assertEqual(marker["token"], TOKEN)
            self.assertEqual(marker["scenario"], "stage5-multi-app-smoke")
            self.assertEqual(marker["verdict"], "PASS")

    def test_v7_stage5_multi_app_smoke_fails_on_crash_or_identical_apps(self):
        with self.assertRaises(GuardrailError):
            playbook_stage5_multi_app_smoke(first_app="Settings", second_app="Settings")

        # Crash injection: SIGSEGV + strict max_reportcrash_exec=0 must fail 0-crash gate.
        crash_log = self.MOCK_STAGE5_CLEAN_LOG + "\nMobileCal[412]: SIGSEGV far=0x0\nexec ReportCrash\n"
        with tempfile.TemporaryDirectory() as td:
            tr = TelemetryMockTransport(
                {
                    "home_before": lambda p: _make_home_png(p, 0),
                    "app1_opened": _make_calendar_app_png,
                    "app2_opened": _make_settings_brightness_png,
                    "home_after": lambda p: _make_home_png(p, 175),
                },
                serial_log_text=crash_log,
            )
            rep = run_selftest(
                playbook_stage5_multi_app_smoke(max_reportcrash_exec=0),
                TOKEN,
                DeviceSafetyBinding(),
                tr,
                Path(td),
                sleep_fn=lambda _: None,
            )
            self.assertEqual(rep["verdict"], "FAIL")
            self.assertEqual(rep["crash_checks"]["fatal_signal_count"], 1)
            self.assertEqual(rep["crash_checks"]["reportcrash_exec_count"], 1)
            self.assertTrue(any("fatal_signal_crash_detected" in f for f in rep["failures"]))
            self.assertTrue(any("reportcrash_exec_exceeded" in f for f in rep["failures"]))

    def test_v7_cli_dump_playbook_for_new_scenarios(self):
        for sc, expected_frames in (("display-sleep-wake", 2), ("stage5-multi-app-smoke", 4)):
            with self.subTest(scenario=sc):
                buf = io.StringIO()
                with redirect_stdout(buf):
                    rc = cli_main(["--scenario", sc, "--dump-playbook"])
                self.assertEqual(rc, 0)
                pb = json.loads(buf.getvalue())
                self.assertEqual(pb["scenario"], sc)
                self.assertEqual(sum(1 for s in pb["steps"] if s["action"] == "scanout"), expected_frames)
                validate_playbook(pb, TOKEN, DeviceSafetyBinding(com_port="COM17"))



class UiSelftestV8Tests(unittest.TestCase):
    def test_v8_desktop_ready_wait_aligned_across_sleep_wake_stage4_stage5(self):
        for name, pb in (
            ("display-sleep-wake", playbook_display_sleep_wake()),
            ("stage4-app-smoke", playbook_stage4_app_smoke()),
            ("stage5-multi-app-smoke", playbook_stage5_multi_app_smoke()),
        ):
            with self.subTest(scenario=name):
                actions = [s["action"] for s in pb["steps"]]
                self.assertIn("wait_desktop_ready", actions)
                wdr_idx = actions.index("wait_desktop_ready")
                scan_idx = actions.index("scanout")
                self.assertLess(wdr_idx, scan_idx)
                self.assertEqual(pb["steps"][wdr_idx]["marker"], "SWEET GLAYOUT END rev=4")
                # Must include post-GLAYOUT settle sleep and double Home unlock before home_before scanout
                self.assertIn("sleep", actions[wdr_idx + 1 : scan_idx])
                unlock_targets = [s.get("target") for s in pb["steps"][wdr_idx + 1 : scan_idx] if s["action"] == "key"]
                self.assertEqual(unlock_targets, ["UnlockLockScreen1", "UnlockLockScreen2"])

    def test_v8_serial_transport_wait_desktop_ready_detects_glayout_marker(self):
        with tempfile.TemporaryDirectory() as td:
            root = Path(td)
            c1 = root / "cycle-01"
            c1.mkdir()
            (c1 / "serial.raw.log").write_text(
                f"SWEET LOOP LIVE proto=1 token={TOKEN}\n"
                "SWEET RMI4: F12 page=0 max=719x1279 obj=10 bytes=8\n"
                "|SpringBoard| SWEET GLAYOUT END rev=4 visited=927 recorded=158\n",
                encoding="utf-8",
            )
            tr = SerialWorkerQueueTransport(root, TOKEN)
            self.assertTrue(tr.wait_desktop_ready(2.0))
            self.assertFalse(tr.wait_desktop_ready(0.1, marker="NEVER_SEEN_MARKER"))

    def test_v8_r2_r4_background_reportcrash_and_post_ack_do_not_false_fail(self):
        # Mirrors actual 2026-12-09 morning flight r2/r4 serial patterns:
        # 4 quiet-stubbed background ReportCrash execs + non-UI sig 9 extension timeouts
        # + post-ACK shutdown backboardd sig 11 -> 0 live UI fatal crashes, PASS!
        r2_style_log = "\n".join([
            "SWEET METAL M7 SYS mode=gallium p=SpringBoard sc_g=0 sc_fb=0 sr_g=0 sr_fb=1 fb=air:1,vdesc:0,fmt:0,mrt:0,msaa:0,sten:0,inst:0,other:0",
            "CRASH driverkitd[66] sig 9 code 0x0 sub 0x0",
            "exec ReportCrash",
            "SWEET QUIET STUB proc=ReportCrash pid=95 action=pause",
            "exec ReportCrash",
            "CRASH MacinTalkAUSP[297] sig 9 code 0x0 sub 0x0",
            "CRASH KonaSynthesizer[298] sig 9 code 0x0 sub 0x0",
            "CRASH SiriTTSSynthesiz[299] sig 9 code 0x0 sub 0x0",
            "exec ReportCrash",
            "exec ReportCrash",
            f"SWEET LOOP ACK FASTBOOT token={TOKEN} mode=graceful pon=0x06",
            "CRASH backboardd[56] sig 11 code 0x100000001 sub 0x1c",
        ])
        with tempfile.TemporaryDirectory() as td:
            tr = TelemetryMockTransport(
                {
                    "home_before": lambda p: _make_home_png(p, 0),
                    "app1_opened": _make_calendar_app_png,
                    "app2_opened": _make_settings_brightness_png,
                    "home_after": lambda p: _make_home_png(p, 175),
                },
                serial_log_text=r2_style_log,
            )
            rep = run_selftest(
                playbook_stage5_multi_app_smoke(),
                TOKEN,
                DeviceSafetyBinding(com_port="COM17"),
                tr,
                Path(td),
                sleep_fn=lambda _: None,
            )
            self.assertEqual(rep["verdict"], "PASS", rep["failures"])
            cc = rep["crash_checks"]
            self.assertEqual(cc["ui_fatal_crash_count"], 0)
            self.assertEqual(cc["reportcrash_exec_count"], 4)
            self.assertEqual(cc["reportcrash_aks_count"], 0)
            self.assertEqual(cc["non_ui_sig9_count"], 4)
            self.assertEqual(cc["post_ack_crash_count"], 1)
            self.assertEqual(cc["total_crashes"], 0)

    def test_v8_ui_fatal_crash_and_reportcrash_aks_still_strictly_fail(self):
        # 1) Pre-ACK SpringBoard sig 11 MUST fail strictly.
        sb_crash_log = "\n".join([
            "SWEET FB: display off",
            "SWEET FB BL SYNC: off=1 rc=0 duty=0 sleeps=1 wakes=0 faults=0",
            "SWEET FB: display on",
            "SWEET FB BL SYNC: off=0 rc=0 duty=1024 sleeps=1 wakes=1 faults=0",
            "CRASH SpringBoard[88] sig 11 code 0x1 sub 0x0",
        ])
        with tempfile.TemporaryDirectory() as td:
            tr = TelemetryMockTransport(
                {
                    "home_before": lambda p: _make_home_png(p, 0),
                    "after_wake": lambda p: _make_home_png(p, 175),
                },
                serial_log_text=sb_crash_log,
            )
            rep = run_selftest(
                playbook_display_sleep_wake(),
                TOKEN,
                DeviceSafetyBinding(),
                tr,
                Path(td),
                sleep_fn=lambda _: None,
            )
            self.assertEqual(rep["verdict"], "FAIL")
            self.assertEqual(rep["crash_checks"]["ui_fatal_crash_count"], 1)
            self.assertEqual(rep["crash_checks"]["ui_fatal_crash_procs"], ["SpringBoard"])
            self.assertTrue(any("ui_fatal_crash_detected" in f for f in rep["failures"]))

        # 2) Pre-ACK ReportCrash AKS storm MUST fail strictly (max_reportcrash_aks=0).
        aks_log = "\n".join([
            "SWEET FB: display off",
            "SWEET FB BL SYNC: off=1 rc=0 duty=0 sleeps=1 wakes=0 faults=0",
            "SWEET FB: display on",
            "SWEET FB BL SYNC: off=0 rc=0 duty=1024 sleeps=1 wakes=1 faults=0",
            "SWEET AKS: ReportCrash pid=211",
        ])
        with tempfile.TemporaryDirectory() as td:
            tr = TelemetryMockTransport(
                {
                    "home_before": lambda p: _make_home_png(p, 0),
                    "after_wake": lambda p: _make_home_png(p, 175),
                },
                serial_log_text=aks_log,
            )
            rep = run_selftest(
                playbook_display_sleep_wake(),
                TOKEN,
                DeviceSafetyBinding(),
                tr,
                Path(td),
                sleep_fn=lambda _: None,
            )
            self.assertEqual(rep["verdict"], "FAIL")
            self.assertEqual(rep["crash_checks"]["reportcrash_aks_count"], 1)
            self.assertTrue(any("reportcrash_aks_exceeded" in f for f in rep["failures"]))


    def test_stage6_multi_app_smoke_playbook_and_crash_coverage(self) -> None:
        self.assertEqual(len(STAGE6_GALLIUM_PROCS), 32)
        for app in ("Phone", "Freeform", "Wallet", "Shortcuts"):
            self.assertIn(app, GLAYOUT_REV4_APPS)
        pb = playbook_stage6_multi_app_smoke()
        validate_playbook(pb, TOKEN, DeviceSafetyBinding())
        self.assertEqual(pb["scenario"], "stage6-multi-app-smoke")
        self.assertEqual(pb["target_apps"], ["Calendar", "Shortcuts"])
        self.assertEqual(pb["target_bundle_ids"], ["com.apple.mobilecal", "com.apple.shortcuts"])
        launch_sleeps = [
            s["seconds"] for i, s in enumerate(pb["steps"])
            if s.get("action") == "sleep" and i > 0 and pb["steps"][i - 1].get("action") == "tap"
        ]
        self.assertEqual(launch_sleeps, [8.0, 8.0])
        pb_alt = playbook_stage6_multi_app_smoke(first_app="Wallet", second_app="Freeform")
        validate_playbook(pb_alt, TOKEN, DeviceSafetyBinding())
        self.assertEqual(pb_alt["target_bundle_ids"], ["com.apple.Passbook", "com.apple.freeform"])
        # Verify fatal crash in a newly admitted Stage 6 app is flagged as UI fatal
        c = parse_crash_events("CRASH Freeform[312] sig 11\nSWEET LOOP ACK FASTBOOT\n")
        self.assertEqual(c["ui_fatal_crash_count"], 1)
        self.assertEqual(c["ui_fatal_crash_procs"], ["Freeform"])

    def test_stage7_multi_app_smoke_playbook_and_crash_coverage(self) -> None:
        self.assertEqual(len(STAGE7_GALLIUM_PROCS), 48)
        for app in (
            "FaceTime", "News", "TV", "Podcasts", "FindMy", "Home",
            "MobileStore", "Fitness", "Bridge", "Translate", "Files",
        ):
            self.assertIn(app, GLAYOUT_REV4_APPS)
        self.assertEqual(GLAYOUT_REV4_APPS["Translate"]["bundle_id"], "com.apple.Translate")
        self.assertEqual((GLAYOUT_REV4_APPS["Translate"]["x"], GLAYOUT_REV4_APPS["Translate"]["y"]), (271, 542))
        self.assertEqual(GLAYOUT_REV4_APPS["News"]["bundle_id"], "com.apple.news")
        self.assertEqual((GLAYOUT_REV4_APPS["News"]["x"], GLAYOUT_REV4_APPS["News"]["y"]), (626, 727))

        pb = playbook_stage7_multi_app_smoke()
        validate_playbook(pb, TOKEN, DeviceSafetyBinding())
        self.assertEqual(pb["scenario"], "stage7-multi-app-smoke")
        self.assertEqual(pb["target_apps"], ["Calendar", "Translate"])
        self.assertEqual(pb["target_bundle_ids"], ["com.apple.mobilecal", "com.apple.Translate"])
        launch_sleeps = [
            s["seconds"] for i, s in enumerate(pb["steps"])
            if s.get("action") == "sleep" and i > 0 and pb["steps"][i - 1].get("action") == "tap"
        ]
        self.assertEqual(launch_sleeps, [8.0, 8.0])

        pb_alt = playbook_stage7_multi_app_smoke(first_app="News", second_app="Bridge")
        validate_playbook(pb_alt, TOKEN, DeviceSafetyBinding())
        self.assertEqual(pb_alt["target_bundle_ids"], ["com.apple.news", "com.apple.Bridge"])

        # E2E smoke with mock frames verifies app1 vs app2 >= 5%, sim >= 85%, 0 crashes
        stage7_clean_log = "\n".join([
            "SWEET METAL M7 SYS mode=gallium p=SpringBoard sc_g=0 sc_fb=0 sr_g=0 sr_fb=0 fb=air:0,vdesc:0,fmt:0,mrt:0,msaa:0,sten:0,inst:0,other:0",
            "SWEET METAL M7 SYS mode=gallium p=MobileCal sc_g=1 sc_fb=0 sr_g=12 sr_fb=0 fb=air:0,vdesc:0,fmt:0,mrt:0,msaa:0,sten:0,inst:0,other:0",
            "SWEET METAL M7 SYS mode=gallium p=Translate sc_g=2 sc_fb=0 sr_g=18 sr_fb=0 fb=air:0,vdesc:0,fmt:0,mrt:0,msaa:0,sten:0,inst:0,other:0",
        ])
        with tempfile.TemporaryDirectory() as td:
            tr = TelemetryMockTransport(
                {
                    "home_before": lambda p: _make_home_png(p, 0),
                    "app1_opened": _make_calendar_app_png,
                    "app2_opened": _make_settings_brightness_png,
                    "home_after": lambda p: _make_home_png(p, 175),
                },
                serial_log_text=stage7_clean_log,
            )
            rep = run_selftest(
                pb, TOKEN, DeviceSafetyBinding(com_port="COM17"), tr, Path(td), sleep_fn=lambda _: None,
            )
            self.assertEqual(rep["verdict"], "PASS", rep["failures"])
            self.assertGreaterEqual(rep["visual_checks"]["app1_opened_vs_app2_opened_diff_pct"], 5.0)
            self.assertGreaterEqual(rep["visual_checks"]["home_before_vs_home_after_similarity_pct"], 85.0)
            self.assertEqual(rep["crash_checks"]["total_crashes"], 0)

        # CLI --dump-playbook check
        buf = io.StringIO()
        with redirect_stdout(buf):
            rc = cli_main(["--scenario", "stage7-multi-app-smoke", "--dump-playbook"])
        self.assertEqual(rc, 0)
        validate_playbook(json.loads(buf.getvalue()), TOKEN, DeviceSafetyBinding(com_port="COM17"))

        # Verify fatal crash in a newly admitted Stage 7A app is flagged as UI fatal
        c = parse_crash_events("CRASH Translate[401] sig 11\nSWEET LOOP ACK FASTBOOT\n")
        self.assertEqual(c["ui_fatal_crash_count"], 1)
        self.assertEqual(c["ui_fatal_crash_procs"], ["Translate"])

    def test_stage7_apps_round2_news_translate_and_cli_override(self) -> None:
        self.assertEqual(GLAYOUT_REV4_APPS["Bridge"]["bundle_id"], "com.apple.Bridge")
        self.assertEqual((GLAYOUT_REV4_APPS["Bridge"]["x"], GLAYOUT_REV4_APPS["Bridge"]["y"]), (626, 356))
        self.assertEqual(GLAYOUT_REV4_APPS["Files"]["bundle_id"], "com.apple.DocumentsApp")
        self.assertEqual((GLAYOUT_REV4_APPS["Files"]["x"], GLAYOUT_REV4_APPS["Files"]["y"]), (448, 542))
        self.assertEqual(GLAYOUT_REV4_APPS["News"]["bundle_id"], "com.apple.news")
        self.assertEqual((GLAYOUT_REV4_APPS["News"]["x"], GLAYOUT_REV4_APPS["News"]["y"]), (626, 727))
        self.assertEqual(GLAYOUT_REV4_APPS["Translate"]["bundle_id"], "com.apple.Translate")
        self.assertEqual((GLAYOUT_REV4_APPS["Translate"]["x"], GLAYOUT_REV4_APPS["Translate"]["y"]), (271, 542))
        self.assertIn("Bridge", STAGE7_GALLIUM_PROCS)
        self.assertIn("Files", STAGE7_GALLIUM_PROCS)
        self.assertIn("News", STAGE7_GALLIUM_PROCS)
        self.assertIn("Translate", STAGE7_GALLIUM_PROCS)

        pb = playbook_stage7_apps_round2()
        validate_playbook(pb, TOKEN, DeviceSafetyBinding())
        self.assertEqual(pb["scenario"], "stage7-apps-round2")
        self.assertEqual(pb["target_apps"], ["News", "Translate"])
        self.assertEqual(pb["target_bundle_ids"], ["com.apple.news", "com.apple.Translate"])

        def _make_news_png(path: Path) -> None:
            im = Image.new("RGB", (PANEL_W, PANEL_H), (0, 0, 0))
            d = ImageDraw.Draw(im)
            d.rectangle([180, 260, 540, 760], fill=(44, 44, 46))
            d.rectangle([140, 1020, 580, 1120], fill=(255, 149, 0))
            im.save(path, format="PNG")

        round2_log = "\n".join([
            "SWEET METAL M7 SYS mode=gallium p=News sc_g=1 sc_fb=0 sr_g=10 sr_fb=0 fb=air:0,vdesc:0,fmt:0,mrt:0,msaa:0,sten:0,inst:0,other:0",
            "SWEET METAL M7 SYS mode=gallium p=Translate sc_g=2 sc_fb=0 sr_g=16 sr_fb=0 fb=air:0,vdesc:0,fmt:0,mrt:0,msaa:0,sten:0,inst:0,other:0",
        ])
        with tempfile.TemporaryDirectory() as td:
            tr = TelemetryMockTransport(
                {
                    "home_before": lambda p: _make_home_png(p, 0),
                    "app1_opened": _make_news_png,
                    "app2_opened": _make_app_png,
                    "home_after": lambda p: _make_home_png(p, 165),
                },
                serial_log_text=round2_log,
            )
            rep = run_selftest(
                pb, TOKEN, DeviceSafetyBinding(com_port="COM17"), tr, Path(td), sleep_fn=lambda _: None,
            )
            self.assertEqual(rep["verdict"], "PASS", rep["failures"])
            self.assertIn("tap 626 727 80", tr.commands)
            self.assertIn("tap 271 542 80", tr.commands)
            self.assertGreaterEqual(rep["visual_checks"]["app1_opened_vs_app2_opened_diff_pct"], 5.0)
            self.assertGreaterEqual(rep["visual_checks"]["home_before_vs_home_after_similarity_pct"], 85.0)
            self.assertEqual(rep["crash_checks"]["total_crashes"], 0)

        for argv in (
            ["--scenario", "stage7-apps-round2", "--dump-playbook"],
            ["--scenario", "stage7-apps-round2", "--app1", "Bridge", "--app2", "Files", "--dump-playbook"],
        ):
            buf = io.StringIO()
            with redirect_stdout(buf):
                rc = cli_main(argv)
            self.assertEqual(rc, 0)
            validate_playbook(json.loads(buf.getvalue()), TOKEN, DeviceSafetyBinding(com_port="COM17"))


if __name__ == "__main__":
    unittest.main()
