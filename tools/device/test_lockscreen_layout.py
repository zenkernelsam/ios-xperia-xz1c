#!/usr/bin/env python3
"""Offline unit & bounding-box geometry tests for lilac (720x1280@2x) Lock Screen layout fix."""
from __future__ import annotations

from pathlib import Path
import re
import unittest

from ui_selftest import GLAYOUT_REV4_APPS, PANEL_H, PANEL_W

REPO_ROOT = Path(__file__).resolve().parents[2]
POLICY_HEADER = REPO_ROOT / "gpu" / "geocompat" / "GeoLockScreenPolicy.h"
SCALE = 2.0
STATUS_BAR_H_PX = 40.0
HOME_INDICATOR_TOP_PX = 1254.0


def _parse_policy_constants() -> dict[str, float]:
    text = POLICY_HEADER.read_text(encoding="utf-8")
    out: dict[str, float] = {}
    for m in re.finditer(r"^#define\s+(SWEET_LS_[A-Z0-9_]+)\s+([0-9]+(?:\.[0-9]+)?)\s*$", text, re.M):
        out[m.group(1)] = float(m.group(2))
    return out


class TestLockScreenLayoutGeometry(unittest.TestCase):
    @classmethod
    def setUpClass(cls) -> None:
        cls.c = _parse_policy_constants()

    def test_policy_constants_present(self) -> None:
        required = (
            "SWEET_LS_PANEL_W_PT",
            "SWEET_LS_PANEL_H_PT",
            "SWEET_LS_SCALE",
            "SWEET_LS_STATUS_BAR_H_PT",
            "SWEET_LS_SUBTITLE_TOP_Y_PT",
            "SWEET_LS_SUBTITLE_DEFAULT_H_PT",
            "SWEET_LS_SUBTITLE_INNER_OFF_PT",
            "SWEET_LS_MIN_DATE_TIME_GAP_PT",
            "SWEET_LS_TIME_TOP_Y_PT",
            "SWEET_LS_TIME_DEFAULT_H_PT",
            "SWEET_LS_QUICK_INSET_X_PT",
            "SWEET_LS_QUICK_INSET_Y_PT",
            "SWEET_LS_QUICK_BTN_DEFAULT_PT",
        )
        for key in required:
            self.assertIn(key, self.c, f"Missing constant {key} in GeoLockScreenPolicy.h")
        self.assertEqual(self.c["SWEET_LS_PANEL_W_PT"] * self.c["SWEET_LS_SCALE"], PANEL_W)
        self.assertEqual(self.c["SWEET_LS_PANEL_H_PT"] * self.c["SWEET_LS_SCALE"], PANEL_H)

    def test_date_and_time_header_zero_overlap_and_in_bounds(self) -> None:
        c = self.c
        # Silicon-observed label widths/heights on Wave 41 (360x640@2x):
        # Date: x=52.5, w=255.0, h=26.5 (+5.0 internal label offset)
        # Time: x=100.0, w=160.417, h=100.242
        date_x = 52.5 * SCALE
        date_y = (c["SWEET_LS_SUBTITLE_TOP_Y_PT"] + c["SWEET_LS_SUBTITLE_INNER_OFF_PT"]) * SCALE
        date_w = 255.0 * SCALE
        date_h = c["SWEET_LS_SUBTITLE_DEFAULT_H_PT"] * SCALE

        time_x = 100.0 * SCALE
        time_y = c["SWEET_LS_TIME_TOP_Y_PT"] * SCALE
        time_w = 160.417 * SCALE
        time_h = c["SWEET_LS_TIME_DEFAULT_H_PT"] * SCALE

        # Strictly inside 720x1280 and below 40px status bar
        self.assertGreaterEqual(date_x, 24.0)
        self.assertLessEqual(date_x + date_w, PANEL_W - 24.0)
        self.assertGreaterEqual(date_y, STATUS_BAR_H_PX + 20.0)
        self.assertLessEqual(date_y + date_h, PANEL_H)

        self.assertGreaterEqual(time_x, 24.0)
        self.assertLessEqual(time_x + time_w, PANEL_W - 24.0)
        self.assertGreaterEqual(time_y, STATUS_BAR_H_PX + 20.0)
        self.assertLessEqual(time_y + time_h, PANEL_H)

        # Zero vertical overlap and >= 20px (10pt) separation
        gap_px = time_y - (date_y + date_h)
        self.assertGreaterEqual(gap_px, 20.0, f"Date/Time gap too small: {gap_px}px")

    def test_flashlight_and_camera_quick_actions_in_bounds(self) -> None:
        c = self.c
        btn_px = c["SWEET_LS_QUICK_BTN_DEFAULT_PT"] * SCALE
        inset_x_px = c["SWEET_LS_QUICK_INSET_X_PT"] * SCALE
        inset_y_px = c["SWEET_LS_QUICK_INSET_Y_PT"] * SCALE

        flash_x = inset_x_px
        flash_y = PANEL_H - inset_y_px - btn_px
        cam_x = PANEL_W - inset_x_px - btn_px
        cam_y = PANEL_H - inset_y_px - btn_px

        for name, x, y in (("flashlight", flash_x, flash_y), ("camera", cam_x, cam_y)):
            self.assertGreaterEqual(x, 40.0, f"{name} left margin too small")
            self.assertLessEqual(x + btn_px, PANEL_W - 40.0, f"{name} right margin too small")
            self.assertGreaterEqual(y, 0.0, f"{name} y < 0")
            self.assertLessEqual(y + btn_px, PANEL_H - 40.0, f"{name} bottom margin too small")
            self.assertLess(y + btn_px, HOME_INDICATOR_TOP_PX, f"{name} overlaps home indicator")

        # Symmetric horizontal spacing, zero horizontal overlap
        self.assertEqual(flash_y, cam_y)
        self.assertGreaterEqual(cam_x - (flash_x + btn_px), 200.0)

    def test_springboard_glayout_rev4_intact(self) -> None:
        self.assertIn("Settings", GLAYOUT_REV4_APPS)
        self.assertIn("Phone", GLAYOUT_REV4_APPS)
        for app, info in GLAYOUT_REV4_APPS.items():
            self.assertTrue(0 <= info["x"] < PANEL_W, f"{app} x out of bounds")
            self.assertTrue(0 <= info["y"] < PANEL_H, f"{app} y out of bounds")
        # Phone dock remains at y=1186
        self.assertEqual(GLAYOUT_REV4_APPS["Phone"]["y"], 1186)


if __name__ == "__main__":
    unittest.main()
