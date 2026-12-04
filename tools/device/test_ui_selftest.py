import json
from pathlib import Path
import tempfile
import unittest

from PIL import Image, ImageDraw

from ui_selftest import (
    DeviceSafetyBinding,
    GuardrailError,
    PANEL_H,
    PANEL_W,
    BaseSelftestTransport,
    default_selftest_playbook,
    run_selftest,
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


if __name__ == "__main__":
    unittest.main()
