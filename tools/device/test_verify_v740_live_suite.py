#!/usr/bin/env python3
"""Unit tests for verify_v740_live_suite.py (Python 3.12 stdlib only, 0 external deps).

Covers 20 positive, negative, missing-file, and forgery-interception test cases.
"""

from __future__ import annotations

import hashlib
import io
import json
import struct
import sys
import tempfile
import unittest
import zlib
from contextlib import redirect_stderr, redirect_stdout
from pathlib import Path
from typing import Any

THIS_DIR = Path(__file__).resolve().parent
if str(THIS_DIR) not in sys.path:
    sys.path.insert(0, str(THIS_DIR))

import verify_v740_live_suite as suite  # noqa: E402


def _make_minimal_png(width: int, height: int, fill_byte: int) -> bytes:
    """Build a valid minimal PNG with IHDR (width x height) without Pillow."""
    def _chunk(ctype: bytes, payload: bytes) -> bytes:
        crc = zlib.crc32(ctype + payload) & 0xFFFFFFFF
        return struct.pack(">I", len(payload)) + ctype + payload + struct.pack(">I", crc)

    ihdr = struct.pack(">IIBBBBB", width, height, 8, 0, 0, 0, 0)  # 8-bit grayscale
    # Single compressed scanline repeated height times (very fast & tiny via zlib).
    row = b"\x00" + bytes([fill_byte]) * width
    raw_img = row * height
    idat = zlib.compress(raw_img, level=1)
    return b"\x89PNG\r\n\x1a\n" + _chunk(b"IHDR", ihdr) + _chunk(b"IDAT", idat) + _chunk(b"IEND", b"")


PNG_HOME_A = _make_minimal_png(720, 1280, 0x10)
PNG_BRIGHTNESS_B = _make_minimal_png(720, 1280, 0x80)
PNG_HOME_C = _make_minimal_png(720, 1280, 0x11)


def _base_v740_periph_lines(token: str, *, sinks: int = 7) -> list[str]:
    return [
        f"SWEET LOOP LIVE proto=1 token={token} boot=0",
        "SWEET PERIPH V740: dt_hap=1 hap=1 rgb=1 hall=1",
        "SWEET HAP SVC: ms=15 vm=0x0 rc=0 total=1 rl=0",
        "SWEET RGB SVC: rgb=0,12,24 rc=0 upd=1",
        "SWEET BACKLIGHT: AppleARMBacklight registered service=0xfffffff001234560 range=0..2048 value=1989 ceiling=2048 min=16 epoch=1",
        f"SWEET BACKLIGHT: selftest dim target=1024 res=0 duty0=1024 duty1=1024 fault=0 enabled=1 sinks={sinks} modulators=3 poison=0",
        f"SWEET BACKLIGHT: selftest restore target=1989 res=0 duty0=1989 duty1=1989 fault=0 enabled=1 sinks={sinks} modulators=3 poison=0",
        f"SWEET WLED SAMPLE token={token} id=1 state=2 fault=0 enabled=1 sinks={sinks} modulators=3 duty0=1989 duty1=1989 read_only=1",
        "SWEET BATTERY: PMI8998 FG3 / measured MSOC, 100% 4240mV 0mA current-valid=1 temperature=295 temp-valid=1 external=1 charging=0 full=1 usb=0x03 st1=0x06 st2=0x00 rev=4 ibat_raw=0x0000",
        "SWEET BATTERY SMB2: st3=0x00 st4=0x00 st7=0x00 cfg2=0x01",
        "SWEET RMI4: starting in 10 s",
        "SWEET RMI4: fast-boot sweep skipped (sweetrmi4dbg=0)",
        "SWEET RMI4: v740 poll_ms=10 idle_skip=1 hb_skip=16",
        "SWEET RMI4: F12 page=0 max=720x1280 obj=10 bytes=8",
    ]


def _ux_turbo_lines() -> list[str]:
    return [
        "SWEET FB: present cadence 30 Hz",
        "SWEET QUIET STUB proc=fairplayd.H2 pid=142 action=pause",
        "SWEET QUIET STUB proc=bluetoothd pid=188 action=pause",
        "SWEET GEOSAFEAREA MODE enabled=1 window_hook=1 corner_hook=1",
        "SWEET GEO: window=1 safe_area=20,0,0,0 ABI=UIEdgeInsets64",
        "SWEET GLAYOUT BEGIN rev=4",
        "SWEET GLAYOUT GRID page=1 rows=5 cols=4 valid=1",
        "SWEET GLAYOUT END rev=4 visited=936 recorded=156 grids=3 refused=0 truncated=0 write_failures=0",
        "|backboardd| SWEET METAL M6 RT mode=gallium cg=18 ce=0 cfb=0 rg=48 re=0 rfb=0 rdfb=0 c_ok=18/18 r_px=77/77 blit=21/21 fsn=1 fb=air:0,blend:0,depth:0,msaa:0,cull:0",
        "|backboardd| SWEET METAL M7 SYS mode=gallium p=backboardd sc_g=0 sc_fb=0 sr_g=0 sr_fb=0 fb=air:0,vdesc:0,fmt:0,mrt:0,msaa:0,sten:0,inst:0,other:0",
    ]


def _four_phase_return_lines(
    token: str,
    *,
    dropped: int = 0,
    include_final_drain: bool = True,
    inject_reject: bool = False,
    swap_order: bool = False,
) -> list[str]:
    lines = [
        f"VERMEER DEBUG: K70DBG004 events=4209 tx=338096 rx=36 log=338096 dropped={dropped}",
        f"SWEET LOOP ACK FASTBOOT token={token} mode=graceful pon=0x06",
        f"SWEET LOOP DRAIN token={token} mode=graceful pon=0x06 backstop=120",
        "SWEET LOOP RESET pon=0x06 after graceful shutdown",
    ]
    if swap_order:
        lines[2], lines[3] = lines[3], lines[2]
    if include_final_drain:
        lines.append(f"SWEET LOOP FINAL_DRAIN token={token} max_ms=250")
    if inject_reject:
        lines.append(f"SWEET LOOP REJECT token={token} reason=test")
    return lines


def _write_trial_dir(
    root: Path,
    token: str,
    log_lines: list[str],
    *,
    results_result: str = "PASS",
    results_token: str | None = None,
) -> Path:
    root.mkdir(parents=True, exist_ok=True)
    c1 = root / "cycle-01"
    c1.mkdir(parents=True, exist_ok=True)
    raw_bytes = ("\n".join(log_lines) + "\n").encode("utf-8")
    (c1 / "serial.raw.log").write_bytes(raw_bytes)
    row = {
        "artifact": {"token": results_token or token},
        "result": results_result,
        "reason": "GOALS_STABLE",
        "final_state": "FASTBOOT_HEALTHY",
        "return_evidence": {
            "complete": True,
            "reason": "COMPLETE_CURRENT_BOOT_RETURN",
            "current_token": results_token or token,
        },
    }
    (root / "results.json").write_text(json.dumps([row], indent=2), encoding="utf-8")
    return root


def _write_selftest_pair(
    selftest_dir: Path,
    run_dir: Path | None,
    token: str,
    *,
    sinks: int = 7,
    set_props_lines: list[str] | None = None,
    verdict: str = "PASS",
    diff_pct: float = 42.5,
    sim_pct: float = 96.8,
    png_a: bytes = PNG_HOME_A,
    png_b: bytes = PNG_BRIGHTNESS_B,
    png_c: bytes = PNG_HOME_C,
    tamper_png_b_hash: bool = False,
    report_wled_distinct: list[int] | None = None,
    dropped: int = 0,
    include_final_drain: bool = True,
) -> tuple[Path, Path | None]:
    selftest_dir.mkdir(parents=True, exist_ok=True)
    f1 = selftest_dir / "scanout-01-home_before.png"
    f2 = selftest_dir / "scanout-02-settings_brightness.png"
    f3 = selftest_dir / "scanout-03-home_after.png"
    f1.write_bytes(png_a)
    f2.write_bytes(png_b)
    f3.write_bytes(png_c)

    sha_b = hashlib.sha256(png_b).hexdigest()
    if tamper_png_b_hash:
        sha_b = "0" * 64

    distinct = report_wled_distinct if report_wled_distinct is not None else [640, 1680, 1989]
    report = {
        "harness_version": 5,
        "playbook": "v5_settings_brightness_wled_stage3",
        "token": token,
        "device_binding": {
            "serial": "BH905ND69G",
            "com_port": "COM17",
            "vid": "0x1209",
            "pid": "0x0001",
            "max_cycles": 1,
            "expected_pon": "0x06",
        },
        "commands_sent": ["frame", "swipe 360 640 560 640 450", "swipe 560 640 200 640 450", "frame", "key 3 80", "frame"],
        "frames": {
            "home_before": {
                "file": f1.name,
                "bytes": len(png_a),
                "sha256": hashlib.sha256(png_a).hexdigest(),
                "width": 720,
                "height": 1280,
                "mode": "L",
                "valid": True,
            },
            "settings_brightness": {
                "file": f2.name,
                "bytes": len(png_b),
                "sha256": sha_b,
                "width": 720,
                "height": 1280,
                "mode": "L",
                "valid": True,
            },
            "home_after": {
                "file": f3.name,
                "bytes": len(png_c),
                "sha256": hashlib.sha256(png_c).hexdigest(),
                "width": 720,
                "height": 1280,
                "mode": "L",
                "valid": True,
            },
        },
        "visual_checks": {
            "home_before_vs_settings_brightness_diff_pct": diff_pct,
            "home_before_vs_settings_brightness_min_diff_pct": 5.0,
            "home_before_vs_home_after_diff_pct": round(100.0 - sim_pct, 2),
            "home_before_vs_home_after_similarity_pct": sim_pct,
            "home_before_vs_home_after_min_similarity_pct": 85.0,
        },
        "wled_checks": {
            "event_count": 4,
            "set_properties_count": 2,
            "distinct_nonzero_duty0": distinct,
            "duty0_transitions": [
                {"from": 1989, "to": 1680, "delta": -309, "kind": "setProperties"},
                {"from": 1680, "to": 640, "delta": -1040, "kind": "setProperties"},
            ],
            "has_nonzero_duty0_change": True,
            "fault_events": 0,
            "poison_events": 0,
        },
        "failures": [] if verdict == "PASS" else ["forced_failure"],
        "contact_sheet": "selftest_contact_sheet.png",
        "verdict": verdict,
    }
    (selftest_dir / "selftest_report.json").write_text(json.dumps(report, indent=2), encoding="utf-8")

    if run_dir is not None:
        sp_lines = set_props_lines if set_props_lines is not None else [
            "SWEET BACKLIGHT: setProperties brightness=1680 mapped_duty=1680 level=1680 has_level=1 fade=16384 rc=0x0 duty0=1680 duty1=1680 fault=0 poison=0",
            "SWEET BACKLIGHT: setProperties brightness=640 mapped_duty=640 level=640 has_level=1 fade=32768 rc=0x0 duty0=640 duty1=640 fault=0 poison=0",
        ]
        log_lines = (
            _base_v740_periph_lines(token, sinks=sinks)
            + sp_lines
            + _four_phase_return_lines(token, dropped=dropped, include_final_drain=include_final_drain)
        )
        _write_trial_dir(run_dir, token, log_lines)
    return selftest_dir, run_dir


class TestVerifyV740LiveSuite(unittest.TestCase):
    def setUp(self) -> None:
        self._tmp = tempfile.TemporaryDirectory(prefix="v740_live_suite_test_")
        self.tmp = Path(self._tmp.name)
        self.tok_r1 = "ebe1377380438e8d"
        self.tok_r2 = "7568372dd8921d7b"
        self.tok_r3 = "a1b2c3d4e5f60718"

    def tearDown(self) -> None:
        self._tmp.cleanup()

    def _make_good_r1(self) -> Path:
        lines = _base_v740_periph_lines(self.tok_r1) + _four_phase_return_lines(self.tok_r1)
        return _write_trial_dir(self.tmp / "ramcpu-v740-r1", self.tok_r1, lines)

    def _make_good_r2(self) -> Path:
        lines = (
            _base_v740_periph_lines(self.tok_r2)
            + _ux_turbo_lines()
            + _four_phase_return_lines(self.tok_r2)
        )
        return _write_trial_dir(self.tmp / "gpu-v740-turbo-r1", self.tok_r2, lines)

    def _make_good_r3(self) -> tuple[Path, Path]:
        st, rd = _write_selftest_pair(
            self.tmp / "selftest-out",
            self.tmp / "selftest-run",
            self.tok_r3,
        )
        assert rd is not None
        return st, rd

    def test_01_full_triple_round_pass_and_evidence_draft(self) -> None:
        r1 = self._make_good_r1()
        r2 = self._make_good_r2()
        st_dir, st_run = self._make_good_r3()

        rep = suite.verify_v740_live_suite(
            ramcpu_dir=r1,
            gpu_dir=r2,
            selftest_dir=st_dir,
            selftest_run_dir=st_run,
            require_ramcpu=True,
            require_gpu=True,
            require_selftest=True,
        )
        self.assertEqual(rep["verdict"], "PASS", rep["regressions"])
        self.assertEqual(rep["summary"]["rounds_passed"], 3)
        self.assertEqual(rep["device_operations"], 0)

        draft = suite.build_reproducibility_draft(rep, report_id="v740-test-draft", date_str="2026-12-07")
        self.assertEqual(draft["overall_verdict"], "PASS")
        self.assertEqual(draft["draft_status"], "AUTO_GENERATED_FROM_LOGS_ONLY")
        self.assertEqual(draft["rounds"]["round_1_ramcpu_v740"]["gallium_lines"], 0)
        self.assertTrue(draft["rounds"]["round_2_gpu_v740_turbo"]["dropped_zero"])
        self.assertIsNotNone(draft["rounds"]["round_2_gpu_v740_turbo"]["gpu_telemetry"]["m6_rt_line"])
        self.assertIsNone(draft["rounds"]["round_2_gpu_v740_turbo"]["gpu_telemetry"]["m5_compute_line"])
        r3_wled = draft["rounds"]["round_3_ui_selftest_settings_brightness"]["wled_v740_serial"]
        self.assertTrue(r3_wled["sinks7_confirmed"])
        self.assertTrue(r3_wled["fade_bounded"])
        self.assertEqual(r3_wled["max_abs_duty0_delta"], 1040)
        self.assertEqual(r3_wled["max_fade_ms"], 500)

    def test_02_dual_round_without_selftest_pass(self) -> None:
        r1 = self._make_good_r1()
        r2 = self._make_good_r2()
        rep = suite.verify_v740_live_suite(ramcpu_dir=r1, gpu_dir=r2)
        self.assertEqual(rep["verdict"], "PASS", rep["regressions"])
        self.assertEqual(rep["summary"]["rounds_total"], 2)

    def test_03_require_selftest_fails_when_omitted(self) -> None:
        r1 = self._make_good_r1()
        r2 = self._make_good_r2()
        rep = suite.verify_v740_live_suite(ramcpu_dir=r1, gpu_dir=r2, require_selftest=True)
        self.assertEqual(rep["verdict"], "FAIL")
        self.assertTrue(any("required --selftest-dir" in msg for msg in rep["regressions"]))

    def test_04_ramcpu_gallium_leak_fails(self) -> None:
        lines = (
            _base_v740_periph_lines(self.tok_r1)
            + ["|backboardd| SWEET GALLIUM M5 COMPUTE pol=1(gallium) ready=0"]
            + _four_phase_return_lines(self.tok_r1)
        )
        r1 = _write_trial_dir(self.tmp / "ramcpu-leak", self.tok_r1, lines)
        rep = suite.verify_v740_live_suite(ramcpu_dir=r1)
        self.assertEqual(rep["verdict"], "FAIL")
        self.assertTrue(any("leaked 1 Gallium" in msg for msg in rep["regressions"]))

    def test_05_gpu_ux_turbo_fb_10hz_fails(self) -> None:
        ux = [line.replace("30 Hz", "10 Hz") for line in _ux_turbo_lines()]
        lines = _base_v740_periph_lines(self.tok_r2) + ux + _four_phase_return_lines(self.tok_r2)
        r2 = _write_trial_dir(self.tmp / "gpu-10hz", self.tok_r2, lines)
        rep = suite.verify_v740_live_suite(gpu_dir=r2)
        self.assertEqual(rep["verdict"], "FAIL")
        self.assertTrue(any("cadence=10 Hz" in msg for msg in rep["regressions"]))

    def test_06_dropped_nonzero_fails(self) -> None:
        lines = _base_v740_periph_lines(self.tok_r1) + _four_phase_return_lines(self.tok_r1, dropped=4)
        r1 = _write_trial_dir(self.tmp / "ramcpu-drop", self.tok_r1, lines)
        rep = suite.verify_v740_live_suite(ramcpu_dir=r1)
        self.assertEqual(rep["verdict"], "FAIL")
        self.assertTrue(any("dropped=4" in msg for msg in rep["regressions"]))

    def test_07_four_phase_return_missing_final_drain_fails(self) -> None:
        lines = _base_v740_periph_lines(self.tok_r1) + _four_phase_return_lines(
            self.tok_r1, include_final_drain=False
        )
        r1 = _write_trial_dir(self.tmp / "ramcpu-nodrain", self.tok_r1, lines)
        rep = suite.verify_v740_live_suite(ramcpu_dir=r1)
        self.assertEqual(rep["verdict"], "FAIL")
        self.assertTrue(any("FINAL_RESET_OR_DRAIN_MISSING" in msg for msg in rep["regressions"]))

    def test_08_four_phase_return_rejected_or_out_of_order_fails(self) -> None:
        lines_rej = _base_v740_periph_lines(self.tok_r1) + _four_phase_return_lines(
            self.tok_r1, inject_reject=True
        )
        r1 = _write_trial_dir(self.tmp / "ramcpu-rej", self.tok_r1, lines_rej)
        rep1 = suite.verify_v740_live_suite(ramcpu_dir=r1)
        self.assertEqual(rep1["verdict"], "FAIL")
        self.assertTrue(any("RETURN_REJECTED_OR_DUPLICATE" in msg for msg in rep1["regressions"]))

        lines_ooo = _base_v740_periph_lines(self.tok_r2) + _ux_turbo_lines() + _four_phase_return_lines(
            self.tok_r2, swap_order=True
        )
        r2 = _write_trial_dir(self.tmp / "gpu-ooo", self.tok_r2, lines_ooo)
        rep2 = suite.verify_v740_live_suite(gpu_dir=r2)
        self.assertEqual(rep2["verdict"], "FAIL")
        self.assertTrue(any("RETURN_MARKERS_OUT_OF_ORDER" in msg for msg in rep2["regressions"]))

    def test_09_selftest_report_verdict_fail_intercepted(self) -> None:
        st, rd = _write_selftest_pair(self.tmp / "st-fail", self.tmp / "st-fail-run", self.tok_r3, verdict="FAIL")
        rep = suite.verify_v740_live_suite(selftest_dir=st, selftest_run_dir=rd)
        self.assertEqual(rep["verdict"], "FAIL")
        self.assertTrue(any("verdict='FAIL'" in msg for msg in rep["regressions"]))

    def test_10_selftest_visual_diff_below_threshold_fails(self) -> None:
        st, rd = _write_selftest_pair(self.tmp / "st-diff", self.tmp / "st-diff-run", self.tok_r3, diff_pct=1.2)
        rep = suite.verify_v740_live_suite(selftest_dir=st, selftest_run_dir=rd)
        self.assertEqual(rep["verdict"], "FAIL")
        self.assertTrue(any("1.2% < min 5.0%" in msg for msg in rep["regressions"]))

    def test_11_selftest_forged_png_sha256_mismatch_intercepted(self) -> None:
        st, rd = _write_selftest_pair(
            self.tmp / "st-hash", self.tmp / "st-hash-run", self.tok_r3, tamper_png_b_hash=True
        )
        rep = suite.verify_v740_live_suite(selftest_dir=st, selftest_run_dir=rd)
        self.assertEqual(rep["verdict"], "FAIL")
        self.assertTrue(any("possible forged report" in msg for msg in rep["regressions"]))

    def test_12_selftest_identical_before_after_png_intercepted(self) -> None:
        st, rd = _write_selftest_pair(
            self.tmp / "st-samepng",
            self.tmp / "st-samepng-run",
            self.tok_r3,
            png_a=PNG_HOME_A,
            png_b=PNG_HOME_A,
        )
        rep = suite.verify_v740_live_suite(selftest_dir=st, selftest_run_dir=rd)
        self.assertEqual(rep["verdict"], "FAIL")
        self.assertTrue(any("identical SHA256" in msg for msg in rep["regressions"]))

    def test_13_selftest_wled_zero_duty0_change_fails(self) -> None:
        static_sp = [
            "SWEET BACKLIGHT: setProperties brightness=1989 mapped_duty=1989 level=1989 has_level=1 fade=0 rc=0x0 duty0=1989 duty1=1989 fault=0 poison=0",
        ]
        st, rd = _write_selftest_pair(
            self.tmp / "st-static",
            self.tmp / "st-static-run",
            self.tok_r3,
            set_props_lines=static_sp,
            report_wled_distinct=[1989],
        )
        rep = suite.verify_v740_live_suite(selftest_dir=st, selftest_run_dir=rd)
        self.assertEqual(rep["verdict"], "FAIL")
        self.assertTrue(any("no real non-zero WLED duty0 change" in msg for msg in rep["regressions"]))

    def test_14_selftest_forged_wled_report_vs_raw_log_intercepted(self) -> None:
        # Report claims duty0=512 occurred, but raw serial log only saw 1989 -> 1680.
        sp = [
            "SWEET BACKLIGHT: setProperties brightness=1680 mapped_duty=1680 level=1680 has_level=1 fade=16384 rc=0x0 duty0=1680 duty1=1680 fault=0 poison=0",
        ]
        st, rd = _write_selftest_pair(
            self.tmp / "st-forge-wled",
            self.tmp / "st-forge-wled-run",
            self.tok_r3,
            set_props_lines=sp,
            report_wled_distinct=[512, 1680, 1989],
        )
        rep = suite.verify_v740_live_suite(selftest_dir=st, selftest_run_dir=rd)
        self.assertEqual(rep["verdict"], "FAIL")
        self.assertTrue(any("forged wled_checks detected" in msg for msg in rep["regressions"]))

    def test_15_selftest_missing_sinks7_fails(self) -> None:
        st, rd = _write_selftest_pair(
            self.tmp / "st-sinks3",
            self.tmp / "st-sinks3-run",
            self.tok_r3,
            sinks=3,
        )
        rep = suite.verify_v740_live_suite(selftest_dir=st, selftest_run_dir=rd)
        self.assertEqual(rep["verdict"], "FAIL")
        self.assertTrue(any("sinks=7 not observed" in msg for msg in rep["regressions"]))

    def test_16_selftest_fade_period_exceeds_1500ms_bound_fails(self) -> None:
        # fade=131072 => 2000 ms > 1500 ms (V740_BL_MAX_FADE_Q16 = 98304).
        sp = [
            "SWEET BACKLIGHT: setProperties brightness=1680 mapped_duty=1680 level=1680 has_level=1 fade=131072 rc=0x0 duty0=1680 duty1=1680 fault=0 poison=0",
            "SWEET BACKLIGHT: setProperties brightness=640 mapped_duty=640 level=640 has_level=1 fade=16384 rc=0x0 duty0=640 duty1=640 fault=0 poison=0",
        ]
        st, rd = _write_selftest_pair(
            self.tmp / "st-fade-oob",
            self.tmp / "st-fade-oob-run",
            self.tok_r3,
            set_props_lines=sp,
        )
        rep = suite.verify_v740_live_suite(selftest_dir=st, selftest_run_dir=rd)
        self.assertEqual(rep["verdict"], "FAIL")
        self.assertTrue(any("FadePeriod out of v740 bound" in msg for msg in rep["regressions"]))

    def test_17_selftest_require_fade_nonzero_flag(self) -> None:
        sp_zero = [
            "SWEET BACKLIGHT: setProperties brightness=1680 mapped_duty=1680 level=1680 has_level=1 fade=0 rc=0x0 duty0=1680 duty1=1680 fault=0 poison=0",
            "SWEET BACKLIGHT: setProperties brightness=640 mapped_duty=640 level=640 has_level=1 fade=0 rc=0x0 duty0=640 duty1=640 fault=0 poison=0",
        ]
        st, rd = _write_selftest_pair(
            self.tmp / "st-fade0",
            self.tmp / "st-fade0-run",
            self.tok_r3,
            set_props_lines=sp_zero,
        )
        rep_default = suite.verify_v740_live_suite(selftest_dir=st, selftest_run_dir=rd)
        self.assertEqual(rep_default["verdict"], "PASS", rep_default["regressions"])

        rep_strict = suite.verify_v740_live_suite(
            selftest_dir=st, selftest_run_dir=rd, require_fade_nonzero=True
        )
        self.assertEqual(rep_strict["verdict"], "FAIL")
        self.assertTrue(any("fade" in msg.lower() for msg in rep_strict["regressions"]))

    def test_18_selftest_missing_serial_log_fails(self) -> None:
        st, _ = _write_selftest_pair(self.tmp / "st-nolog", None, self.tok_r3)
        rep = suite.verify_v740_live_suite(selftest_dir=st)
        self.assertEqual(rep["verdict"], "FAIL")
        self.assertTrue(any("missing selftest serial.raw.log" in msg for msg in rep["regressions"]))

    def test_19_duplicate_token_across_rounds_intercepted(self) -> None:
        r1 = self._make_good_r1()
        lines_r2_dup = _base_v740_periph_lines(self.tok_r1) + _ux_turbo_lines() + _four_phase_return_lines(self.tok_r1)
        r2 = _write_trial_dir(self.tmp / "gpu-dup-tok", self.tok_r1, lines_r2_dup)
        rep = suite.verify_v740_live_suite(ramcpu_dir=r1, gpu_dir=r2)
        self.assertEqual(rep["verdict"], "FAIL")
        self.assertTrue(any("duplicate boot token" in msg for msg in rep["regressions"]))

    def test_20_cli_entrypoint_writes_output_and_evidence_draft(self) -> None:
        # Exit code 2 when no directories are passed.
        err_buf = io.StringIO()
        with redirect_stderr(err_buf):
            rc_empty = suite.main([])
        self.assertEqual(rc_empty, 2)

        r1 = self._make_good_r1()
        r2 = self._make_good_r2()
        st_dir, st_run = self._make_good_r3()
        out_json = self.tmp / "out" / "suite-verdict.json"
        draft_json = self.tmp / "out" / "repro-draft.json"

        out_buf = io.StringIO()
        with redirect_stdout(out_buf):
            rc_ok = suite.main([
                "--ramcpu-dir", str(r1),
                "--gpu-dir", str(r2),
                "--selftest-dir", str(st_dir),
                "--selftest-run-dir", str(st_run),
                "--require-ramcpu",
                "--require-gpu",
                "--require-selftest",
                "--output", str(out_json),
                "--evidence-draft", str(draft_json),
                "--date", "2026-12-07",
            ])
        self.assertEqual(rc_ok, 0)
        self.assertTrue(out_json.is_file())
        self.assertTrue(draft_json.is_file())
        parsed_out = json.loads(out_json.read_text(encoding="utf-8"))
        parsed_draft = json.loads(draft_json.read_text(encoding="utf-8"))
        self.assertEqual(parsed_out["verdict"], "PASS")
        self.assertEqual(parsed_draft["overall_verdict"], "PASS")
        self.assertEqual(parsed_draft["report_id"], "v740-live-suite-actual-observation-20261207")


    def _make_good_r4_v741(self, extra_v741: list[str] | None = None) -> Path:
        tok_r4 = "a3a1492689fb277e"
        v741_lines = extra_v741 if extra_v741 is not None else [
            "SWEET FB: display off",
            "SWEET FB BL SYNC: off=1 rc=0 duty=0 sleeps=1 wakes=0 faults=0",
            "SWEET FB: display on",
            "SWEET FB BL SYNC: off=0 rc=0 duty=1024 sleeps=1 wakes=1 faults=0",
            "SWEET HALL V741: lid=1 trans=1 poll_ok=4 cfg=0x00000003 io=0x00000000",
        ]
        lines = (
            _base_v740_periph_lines(tok_r4)
            + _ux_turbo_lines()
            + v741_lines
            + _four_phase_return_lines(tok_r4)
        )
        return _write_trial_dir(self.tmp / "gpu-v741-turbo-r6", tok_r4, lines)

    def test_21_v741_fourth_round_pass_and_repro_draft(self) -> None:
        r1 = self._make_good_r1()
        r2 = self._make_good_r2()
        st_dir, st_run = self._make_good_r3()
        r4 = self._make_good_r4_v741()
        rep = suite.verify_v740_live_suite(
            ramcpu_dir=r1,
            gpu_dir=r2,
            selftest_dir=st_dir,
            selftest_run_dir=st_run,
            v741_gpu_dir=r4,
            require_v741_gpu=True,
            require_v741_sleep_wake=True,
            require_v741_hall_event=True,
        )
        self.assertEqual(rep["verdict"], "PASS", rep["regressions"])
        self.assertEqual(rep["summary"]["rounds_passed"], 4)
        draft = suite.build_reproducibility_draft(rep, date_str="2026-12-08")
        self.assertIn("round_4_gpu_v741_turbo", draft["rounds"])
        r4_m = draft["rounds"]["round_4_gpu_v741_turbo"]["v741_metrics"]
        self.assertTrue(r4_m["display_bl_sync_v741"]["sleep_wake_cycle_verified"])
        self.assertEqual(r4_m["hall_live_poll_v741"]["transition_events"], 1)

    def test_22_v741_f1_fault_intercepted(self) -> None:
        r4 = self._make_good_r4_v741([
            "SWEET FB: display off",
            "SWEET FB BL SYNC: off=1 rc=-3 duty=0 sleeps=0 wakes=0 faults=1",
        ])
        rep = suite.verify_v740_live_suite(v741_gpu_dir=r4)
        self.assertEqual(rep["verdict"], "FAIL")
        self.assertTrue(any("SWEET FB BL SYNC error rc=-3" in msg for msg in rep["regressions"]))

    def test_23_v741_f2_hall_stopped_intercepted(self) -> None:
        r4 = self._make_good_r4_v741([
            "SWEET HALL V741: stopped bad_cfg=0x00000204",
        ])
        rep = suite.verify_v740_live_suite(v741_gpu_dir=r4)
        self.assertEqual(rep["verdict"], "FAIL")
        self.assertTrue(any("fail-closed stopped" in msg for msg in rep["regressions"]))

    def test_24_v741_idle_boot_passes_without_strict_flags(self) -> None:
        r4 = self._make_good_r4_v741([])
        rep = suite.verify_v740_live_suite(v741_gpu_dir=r4)
        self.assertEqual(rep["verdict"], "PASS", rep["regressions"])

    def test_25_v741_require_v741_gpu_fails_when_omitted(self) -> None:
        r1 = self._make_good_r1()
        rep = suite.verify_v740_live_suite(ramcpu_dir=r1, require_v741_gpu=True)
        self.assertEqual(rep["verdict"], "FAIL")
        self.assertTrue(any("required --v741-gpu-dir" in msg for msg in rep["regressions"]))

    def test_26_v741_cli_entrypoint(self) -> None:
        r4 = self._make_good_r4_v741()
        out_buf = io.StringIO()
        with redirect_stdout(out_buf):
            rc = suite.main([
                "--v741-gpu-dir", str(r4),
                "--require-v741-gpu",
                "--require-v741-sleep-wake",
                "--require-v741-hall-event",
            ])
        self.assertEqual(rc, 0)
        parsed = json.loads(out_buf.getvalue())
        self.assertEqual(parsed["verdict"], "PASS")
        self.assertEqual(parsed["summary"]["rounds_total"], 1)


    def _make_good_r5_v742(self, extra_v742: list[str] | None = None) -> Path:
        tok_r5 = "b4b250379a0c388f"
        v742_lines = extra_v742 if extra_v742 is not None else [
            "SWEET FB: display off",
            "SWEET FB BL SYNC: off=1 rc=0 duty=0 sleeps=1 wakes=0 faults=0",
            "SWEET FB: display on",
            "SWEET FB BL SYNC: off=0 rc=0 duty=1024 sleeps=1 wakes=1 faults=0",
            "SWEET HALL V741: lid=1 trans=1 poll_ok=4 cfg=0x00000003 io=0x00000000",
            "SWEET TSENS V742: ok=1 v=20/20 cpu=48.7 gpu=44.2 max=51.3 hw=2.3/2.3 poll=1 inv=0 oob=0",
        ]
        base = [
            (
                "SWEET PERIPH V740: dt_hap=1 hap=1 rgb=1 hall=1 tsens=1"
                if l.startswith("SWEET PERIPH V740:")
                else l
            )
            for l in _base_v740_periph_lines(tok_r5)
        ]
        lines = base + _ux_turbo_lines() + v742_lines + _four_phase_return_lines(tok_r5)
        return _write_trial_dir(self.tmp / "gpu-v742-turbo-r1", tok_r5, lines)

    def test_27_v742_fifth_round_pass_and_repro_draft(self) -> None:
        r5 = self._make_good_r5_v742()
        rep = suite.verify_v740_live_suite(
            v742_gpu_dir=r5,
            require_v742_gpu=True,
            require_v741_sleep_wake=True,
            require_v741_hall_event=True,
            min_v742_tsens_zones=20,
        )
        self.assertEqual(rep["verdict"], "PASS", rep["regressions"])
        self.assertEqual(rep["summary"]["rounds_passed"], 1)
        draft = suite.build_reproducibility_draft(rep, date_str="2026-12-09")
        self.assertIn("round_5_gpu_v742_turbo", draft["rounds"])
        m = draft["rounds"]["round_5_gpu_v742_turbo"]["v742_metrics"]["tsens_v742"]
        self.assertEqual(m["fail_closed"], 0)
        self.assertEqual(m["max_valid_zones_observed"], 20)
        self.assertTrue(m["all_temps_in_window"])

    def test_28_v742_flag_enables_tsens_on_ramcpu_and_gpu_and_intercepts_faults(self) -> None:
        # --v742 on a log without SWEET TSENS V742 must fail cleanly.
        r2_no_tsens = self._make_good_r2()
        rep_miss = suite.verify_v740_live_suite(gpu_dir=r2_no_tsens, enable_v742=True)
        self.assertEqual(rep_miss["verdict"], "FAIL")
        self.assertTrue(any("SWEET TSENS V742" in msg for msg in rep_miss["regressions"]))

        # TSENS fail-closed stopped=1 intercepted.
        r5_stop = self._make_good_r5_v742([
            "SWEET TSENS V742: stopped=1 streak=3 inv=0 oob=3 s0=00201ff9 s1=002007f9",
        ])
        rep_stop = suite.verify_v740_live_suite(v742_gpu_dir=r5_stop)
        self.assertEqual(rep_stop["verdict"], "FAIL")
        self.assertTrue(any("fail-closed stopped" in msg for msg in rep_stop["regressions"]))

        # Bypass with allow_v742_tsens_bypass=True passes cleanly.
        r5_byp = self._make_good_r5_v742([
            "boot-args: sweettsens=0",
            "SWEET TSENS V742: bypassed=1 arg=sweettsens=0",
        ])
        rep_byp_ok = suite.verify_v740_live_suite(
            v742_gpu_dir=r5_byp,
            allow_v742_tsens_bypass=True,
        )
        self.assertEqual(rep_byp_ok["verdict"], "PASS", rep_byp_ok["regressions"])

    def test_29_v742_cli_flag_entrypoint(self) -> None:
        r5 = self._make_good_r5_v742()
        out_buf = io.StringIO()
        with redirect_stdout(out_buf):
            rc = suite.main([
                "--gpu-dir", str(r5),
                "--v742",
                "--require-v741-sleep-wake",
                "--require-v741-hall-event",
                "--min-v742-tsens-zones", "20",
            ])
        self.assertEqual(rc, 0)
        parsed = json.loads(out_buf.getvalue())
        self.assertEqual(parsed["verdict"], "PASS")
        self.assertEqual(parsed["summary"]["rounds_passed"], 1)

    def _make_good_r11_v748(self, extra_lines: list[str] | None = None) -> Path:
        tok_r11 = "b748000000000011"
        v748_lines = extra_lines if extra_lines is not None else [
            "SWEET FB: display off",
            "SWEET FB BL SYNC: off=1 rc=0 duty=0 sleeps=1 wakes=0 faults=0",
            "SWEET FB: display on",
            "SWEET FB BL SYNC: off=0 rc=0 duty=1024 sleeps=1 wakes=1 faults=0",
            "SWEET HALL V741: lid=1 trans=1 poll_ok=3 cfg=0x00000003 io=0x00000000",
            "SWEET TSENS V742: ok=1 v=20/20 cpu=46.1 gpu=41.8 max=48.9 hw=2.3/2.3 poll=1 inv=0 oob=0",
            "SWEET CPUFREQ V743: ok=1 v=2/2 pwr=1900MHz(L=99,d=1) perf=2457MHz(L=128,d=1) lock=3 poll=1 inv=0 oob=0",
            "SWEET PWRTELE V744: ok=1 m=7 pon=0x01/0x00/0x02 smb=05/00/00/01/00/20 u=08 fg=86%/4185mV/-320mA p=1",
            "SWEET PMICRTC V745: ok=1 m=3 rtc=2769138 en=1 drift=+0 stale=0 alm=1/0/2772738 p=1",
            "SWEET VREG V746: ok=1 m=7 ibb=1/1/5500 lab=1/1/5500 s10=1/1 s13=1/1 s1=1/1 p=1 d=0/0/0",
            "SWEET PMICGPIO V747: ok=1 m=3 g5=1/1/0 g6=1/1/0 g20=1/0/1 g21=1/0/0 i1=1/1/0 i5=1/0/1 p=1 d=0/0",
            "SWEET VADC V748: ok=1 m=3 v31=1/01/6000 tm34=1/01/5800 rr245=1/01/4200 p=1 d=0/0",
            "SWEET VADC V748: ok=1 m=3 v31=1/01/6000 tm34=1/01/5800 rr245=1/01/4200 p=7",
        ]
        base = [
            (
                "SWEET PERIPH V740: dt_hap=1 hap=1 rgb=1 hall=1 tsens=1 cpufreq=1 pwr=1 rtc=1 vreg=1 pmicgpio=1 vadc=1"
                if l.startswith("SWEET PERIPH V740:")
                else l
            )
            for l in _base_v740_periph_lines(tok_r11)
        ]
        lines = base + _ux_turbo_lines() + v748_lines + _four_phase_return_lines(tok_r11)
        return _write_trial_dir(self.tmp / "gpu-v748-turbo-r1", tok_r11, lines)

    def test_45_v748_eleventh_round_pass_and_repro_draft(self) -> None:
        r11 = self._make_good_r11_v748()
        rep = suite.verify_v740_live_suite(
            v748_gpu_dir=r11,
            require_v748_gpu=True,
            require_v741_sleep_wake=True,
            require_v741_hall_event=True,
            min_v742_tsens_zones=20,
            min_v743_cpufreq_clusters=2,
            min_v744_pwrtele_domains=3,
            min_v745_pmicrtc_domains=2,
            min_v746_vreg_domains=3,
            min_v747_pmicgpio_domains=2,
            min_v748_vadc_domains=2,
        )
        self.assertEqual(rep["verdict"], "PASS", rep["regressions"])
        draft = suite.build_reproducibility_draft(rep, report_id="v748-r11-test", date_str="2026-12-09")
        self.assertIn("round_11_gpu_v748_turbo", draft["rounds"])
        m = draft["rounds"]["round_11_gpu_v748_turbo"]["v748_metrics"]["vadc_v748"]
        self.assertEqual(m["fail_closed"], 0)
        self.assertEqual(m["inv"], 0)
        self.assertEqual(m["oob"], 0)
        self.assertEqual(m["max_valid_domains_observed"], 2)

    def test_46_v748_flag_intercepts_missing_vadc_stopped(self) -> None:
        r10_no_vadc = self._make_good_r10_v747()
        rep_miss = suite.verify_v740_live_suite(gpu_dir=r10_no_vadc, enable_v748=True)
        self.assertEqual(rep_miss["verdict"], "FAIL")
        self.assertTrue(any("SWEET VADC V748" in msg for msg in rep_miss["regressions"]))

        r11_stop = self._make_good_r11_v748([
            "SWEET TSENS V742: ok=1 v=20/20 cpu=46.1 gpu=41.8 max=48.9 hw=2.3/2.3 poll=1 inv=0 oob=0",
            "SWEET CPUFREQ V743: ok=1 v=2/2 pwr=1900MHz(L=99,d=1) perf=2457MHz(L=128,d=1) lock=3 poll=1 inv=0 oob=0",
            "SWEET PWRTELE V744: ok=1 m=7 pon=0x01/0x00/0x02 smb=05/00/00/01/00/20 u=08 fg=86%/4185mV/-320mA p=1",
            "SWEET PMICRTC V745: ok=1 m=3 rtc=2769138 en=1 drift=+0 stale=0 alm=1/0/2772738 p=1",
            "SWEET VREG V746: ok=1 m=7 ibb=1/1/5500 lab=1/1/5500 s10=1/1 s13=1/1 s1=1/1 p=1 d=0/0/0",
            "SWEET PMICGPIO V747: ok=1 m=3 g5=1/1/0 g6=1/1/0 g20=1/0/1 g21=1/0/0 i1=1/1/0 i5=1/0/1 p=1 d=0/0",
            "SWEET VADC V748: stopped=1 streak=3 inv=3 oob=0 d=1/0",
        ])
        rep_stop = suite.verify_v740_live_suite(v748_gpu_dir=r11_stop)
        self.assertEqual(rep_stop["verdict"], "FAIL")
        self.assertTrue(any("fail-closed stopped" in msg for msg in rep_stop["regressions"]))

    def test_47_v748_cli_flag_entrypoint(self) -> None:
        r11 = self._make_good_r11_v748()
        out_buf = io.StringIO()
        with redirect_stdout(out_buf):
            rc = suite.main([
                "--gpu-dir", str(r11),
                "--v748",
                "--require-v741-sleep-wake",
                "--require-v741-hall-event",
                "--min-v742-tsens-zones", "20",
                "--min-v743-cpufreq-clusters", "2",
                "--min-v744-pwrtele-domains", "3",
                "--min-v745-pmicrtc-domains", "2",
                "--min-v746-vreg-domains", "3",
                "--min-v747-pmicgpio-domains", "2",
                "--min-v748-vadc-domains", "2",
            ])
        self.assertEqual(rc, 0)
        parsed = json.loads(out_buf.getvalue())
        self.assertEqual(parsed["verdict"], "PASS")
        self.assertEqual(parsed["summary"]["rounds_passed"], 1)

    def _make_good_r12_v749(self, extra_lines: list[str] | None = None) -> Path:
        tok_r12 = "b749000000000012"
        v749_lines = extra_lines if extra_lines is not None else [
            "SWEET FB: display off",
            "SWEET FB BL SYNC: off=1 rc=0 duty=0 sleeps=1 wakes=0 faults=0",
            "SWEET FB: display on",
            "SWEET FB BL SYNC: off=0 rc=0 duty=1024 sleeps=1 wakes=1 faults=0",
            "SWEET HALL V741: lid=1 trans=1 poll_ok=3 cfg=0x00000003 io=0x00000000",
            "SWEET TSENS V742: ok=1 v=20/20 cpu=46.1 gpu=41.8 max=48.9 hw=2.3/2.3 poll=1 inv=0 oob=0",
            "SWEET CPUFREQ V743: ok=1 v=2/2 pwr=1900MHz(L=99,d=1) perf=2457MHz(L=128,d=1) lock=3 poll=1 inv=0 oob=0",
            "SWEET PWRTELE V744: ok=1 m=7 pon=0x01/0x00/0x02 smb=05/00/00/01/00/20 u=08 fg=86%/4185mV/-320mA p=1",
            "SWEET PMICRTC V745: ok=1 m=3 rtc=2769138 en=1 drift=+0 stale=0 alm=1/0/2772738 p=1",
            "SWEET VREG V746: ok=1 m=7 ibb=1/1/5500 lab=1/1/5500 s10=1/1 s13=1/1 s1=1/1 p=1 d=0/0/0",
            "SWEET PMICGPIO V747: ok=1 m=3 g5=1/1/0 g6=1/1/0 g20=1/0/1 g21=1/0/0 i1=1/1/0 i5=1/0/1 p=1 d=0/0",
            "SWEET VADC V748: ok=1 m=3 v31=1/01/6000 tm34=1/01/5800 rr245=1/01/4200 p=1 d=0/0",
            "SWEET TEMPALARM V749: ok=1 m=7 pm=1/0/0/105 pmi=1/0/0/115 pm8005=1/0/0/125 p=1 d=0/0/0",
            "SWEET TEMPALARM V749: ok=1 m=7 pm=1/0/0/105 pmi=1/0/0/115 pm8005=1/0/0/125 p=7",
        ]
        base = [
            (
                "SWEET PERIPH V740: dt_hap=1 hap=1 rgb=1 hall=1 tsens=1 cpufreq=1 pwr=1 rtc=1 vreg=1 pmicgpio=1 vadc=1 tempalarm=1"
                if l.startswith("SWEET PERIPH V740:")
                else l
            )
            for l in _base_v740_periph_lines(tok_r12)
        ]
        lines = base + _ux_turbo_lines() + v749_lines + _four_phase_return_lines(tok_r12)
        return _write_trial_dir(self.tmp / "gpu-v749-turbo-r1", tok_r12, lines)

    def test_48_v749_twelfth_round_pass_and_repro_draft(self) -> None:
        r12 = self._make_good_r12_v749()
        rep = suite.verify_v740_live_suite(
            v749_gpu_dir=r12,
            require_v749_gpu=True,
            require_v741_sleep_wake=True,
            require_v741_hall_event=True,
            min_v742_tsens_zones=20,
            min_v743_cpufreq_clusters=2,
            min_v744_pwrtele_domains=3,
            min_v745_pmicrtc_domains=2,
            min_v746_vreg_domains=3,
            min_v747_pmicgpio_domains=2,
            min_v748_vadc_domains=2,
            min_v749_tempalarm_domains=3,
        )
        self.assertEqual(rep["verdict"], "PASS", rep["regressions"])
        draft = suite.build_reproducibility_draft(rep, report_id="v749-r12-test", date_str="2026-12-09")
        self.assertIn("round_12_gpu_v749_turbo", draft["rounds"])
        m = draft["rounds"]["round_12_gpu_v749_turbo"]["v749_metrics"]["tempalarm_v749"]
        self.assertEqual(m["fail_closed"], 0)
        self.assertEqual(m["inv"], 0)
        self.assertEqual(m["oob"], 0)
        self.assertEqual(m["max_valid_domains_observed"], 3)

    def test_49_v749_flag_intercepts_missing_tempalarm_stopped(self) -> None:
        r11_no_ta = self._make_good_r11_v748()
        rep_miss = suite.verify_v740_live_suite(gpu_dir=r11_no_ta, enable_v749=True)
        self.assertEqual(rep_miss["verdict"], "FAIL")
        self.assertTrue(any("SWEET TEMPALARM V749" in msg for msg in rep_miss["regressions"]))

        r12_stop = self._make_good_r12_v749([
            "SWEET TSENS V742: ok=1 v=20/20 cpu=46.1 gpu=41.8 max=48.9 hw=2.3/2.3 poll=1 inv=0 oob=0",
            "SWEET CPUFREQ V743: ok=1 v=2/2 pwr=1900MHz(L=99,d=1) perf=2457MHz(L=128,d=1) lock=3 poll=1 inv=0 oob=0",
            "SWEET PWRTELE V744: ok=1 m=7 pon=0x01/0x00/0x02 smb=05/00/00/01/00/20 u=08 fg=86%/4185mV/-320mA p=1",
            "SWEET PMICRTC V745: ok=1 m=3 rtc=2769138 en=1 drift=+0 stale=0 alm=1/0/2772738 p=1",
            "SWEET VREG V746: ok=1 m=7 ibb=1/1/5500 lab=1/1/5500 s10=1/1 s13=1/1 s1=1/1 p=1 d=0/0/0",
            "SWEET PMICGPIO V747: ok=1 m=3 g5=1/1/0 g6=1/1/0 g20=1/0/1 g21=1/0/0 i1=1/1/0 i5=1/0/1 p=1 d=0/0",
            "SWEET VADC V748: ok=1 m=3 v31=1/01/6000 tm34=1/01/5800 rr245=1/01/4200 p=1 d=0/0",
            "SWEET TEMPALARM V749: stopped=1 streak=3 inv=3 oob=0 d=1/1/1",
        ])
        rep_stop = suite.verify_v740_live_suite(v749_gpu_dir=r12_stop)
        self.assertEqual(rep_stop["verdict"], "FAIL")
        self.assertTrue(any("fail-closed stopped" in msg for msg in rep_stop["regressions"]))

    def test_50_v749_cli_flag_entrypoint(self) -> None:
        r12 = self._make_good_r12_v749()
        out_buf = io.StringIO()
        with redirect_stdout(out_buf):
            rc = suite.main([
                "--gpu-dir", str(r12),
                "--v749",
                "--require-v741-sleep-wake",
                "--require-v741-hall-event",
                "--min-v742-tsens-zones", "20",
                "--min-v743-cpufreq-clusters", "2",
                "--min-v744-pwrtele-domains", "3",
                "--min-v745-pmicrtc-domains", "2",
                "--min-v746-vreg-domains", "3",
                "--min-v747-pmicgpio-domains", "2",
                "--min-v748-vadc-domains", "2",
                "--min-v749-tempalarm-domains", "3",
            ])
        self.assertEqual(rc, 0)
        parsed = json.loads(out_buf.getvalue())
        self.assertEqual(parsed["verdict"], "PASS")
        self.assertEqual(parsed["summary"]["rounds_passed"], 1)

    def _make_good_r6_v743(self, extra_v743: list[str] | None = None) -> Path:
        tok_r6 = "c5c36148ab1d4990"
        v743_lines = extra_v743 if extra_v743 is not None else [
            "SWEET FB: display off",
            "SWEET FB BL SYNC: off=1 rc=0 duty=0 sleeps=1 wakes=0 faults=0",
            "SWEET FB: display on",
            "SWEET FB BL SYNC: off=0 rc=0 duty=1024 sleeps=1 wakes=1 faults=0",
            "SWEET HALL V741: lid=1 trans=1 poll_ok=4 cfg=0x00000003 io=0x00000000",
            "SWEET TSENS V742: ok=1 v=20/20 cpu=46.1 gpu=41.8 max=48.9 hw=2.3/2.3 poll=1 inv=0 oob=0",
            "SWEET CPUFREQ V743: ok=1 v=2/2 pwr=1900MHz(L=99,d=1) perf=2457MHz(L=128,d=1) lock=3 poll=1 inv=0 oob=0",
            "SWEET CPUFREQ V743: ok=1 v=2/2 pwr=1900MHz(L=99,d=1) perf=2361MHz(L=123,d=1) lock=3 poll=7 inv=0 oob=0",
        ]
        base = [
            (
                "SWEET PERIPH V740: dt_hap=1 hap=1 rgb=1 hall=1 tsens=1 cpufreq=1"
                if l.startswith("SWEET PERIPH V740:")
                else l
            )
            for l in _base_v740_periph_lines(tok_r6)
        ]
        lines = base + _ux_turbo_lines() + v743_lines + _four_phase_return_lines(tok_r6)
        return _write_trial_dir(self.tmp / "gpu-v743-turbo-r1", tok_r6, lines)

    def test_30_v743_sixth_round_pass_and_repro_draft(self) -> None:
        r6 = self._make_good_r6_v743()
        rep = suite.verify_v740_live_suite(
            v743_gpu_dir=r6,
            require_v743_gpu=True,
            require_v741_sleep_wake=True,
            require_v741_hall_event=True,
            min_v742_tsens_zones=20,
            min_v743_cpufreq_clusters=2,
        )
        self.assertEqual(rep["verdict"], "PASS", rep["regressions"])
        self.assertEqual(rep["summary"]["rounds_passed"], 1)
        draft = suite.build_reproducibility_draft(rep, date_str="2026-12-09")
        self.assertIn("round_6_gpu_v743_turbo", draft["rounds"])
        m = draft["rounds"]["round_6_gpu_v743_turbo"]["v743_metrics"]["cpufreq_v743"]
        self.assertEqual(m["fail_closed"], 0)
        self.assertEqual(m["max_valid_clusters_observed"], 2)
        self.assertEqual(m["perf_max_mhz"], 2457)
        bl = draft["rounds"]["round_6_gpu_v743_turbo"]["v743_metrics"]["display_bl_sync_v741"]
        self.assertTrue(bl["sleep_wake_cycle_verified"])
        self.assertEqual(bl["max_faults"], 0)

    def test_31_v743_flag_intercepts_missing_cpufreq_stopped_and_blsync_faults(self) -> None:
        r5_no_cf = self._make_good_r5_v742()
        rep_miss = suite.verify_v740_live_suite(gpu_dir=r5_no_cf, enable_v743=True)
        self.assertEqual(rep_miss["verdict"], "FAIL")
        self.assertTrue(any("SWEET CPUFREQ V743" in msg for msg in rep_miss["regressions"]))

        r6_stop = self._make_good_r6_v743([
            "SWEET TSENS V742: ok=1 v=20/20 cpu=46.1 gpu=41.8 max=48.9 hw=2.3/2.3 poll=1 inv=0 oob=0",
            "SWEET CPUFREQ V743: stopped=1 streak=3 inv=0 oob=0 pwr_m=0xffffffff perf_m=0x80000007",
        ])
        rep_stop = suite.verify_v740_live_suite(v743_gpu_dir=r6_stop)
        self.assertEqual(rep_stop["verdict"], "FAIL")
        self.assertTrue(any("fail-closed stopped" in msg for msg in rep_stop["regressions"]))

        r6_bl_fault = self._make_good_r6_v743([
            "SWEET FB: display off",
            "SWEET FB BL SYNC: off=1 rc=-3 duty=0 sleeps=0 wakes=0 faults=1",
            "SWEET FB: display on",
            "SWEET TSENS V742: ok=1 v=20/20 cpu=46.1 gpu=41.8 max=48.9 hw=2.3/2.3 poll=1 inv=0 oob=0",
            "SWEET CPUFREQ V743: ok=1 v=2/2 pwr=1900MHz(L=99,d=1) perf=2457MHz(L=128,d=1) lock=3 poll=1 inv=0 oob=0",
        ])
        rep_bl = suite.verify_v740_live_suite(
            v743_gpu_dir=r6_bl_fault,
            require_v741_sleep_wake=True,
        )
        self.assertEqual(rep_bl["verdict"], "FAIL")
        self.assertTrue(any("SWEET FB BL SYNC error rc=-3" in msg for msg in rep_bl["regressions"]))

    def test_32_v743_cli_flag_entrypoint(self) -> None:
        r6 = self._make_good_r6_v743()
        out_buf = io.StringIO()
        with redirect_stdout(out_buf):
            rc = suite.main([
                "--gpu-dir", str(r6),
                "--v743",
                "--require-v741-sleep-wake",
                "--require-v741-hall-event",
                "--min-v742-tsens-zones", "20",
                "--min-v743-cpufreq-clusters", "2",
            ])
        self.assertEqual(rc, 0)
        parsed = json.loads(out_buf.getvalue())
        self.assertEqual(parsed["verdict"], "PASS")
        self.assertEqual(parsed["summary"]["rounds_passed"], 1)

    def _make_good_r7_v744(self, extra_v744: list[str] | None = None) -> Path:
        tok_r7 = "d7e4a921bc38f012"
        v744_lines = extra_v744 if extra_v744 is not None else [
            "SWEET FB: display off",
            "SWEET FB BL SYNC: off=1 rc=0 duty=0 sleeps=1 wakes=0 faults=0",
            "SWEET FB: display on",
            "SWEET FB BL SYNC: off=0 rc=0 duty=1024 sleeps=1 wakes=1 faults=0",
            "SWEET HALL V741: lid=1 trans=1 poll_ok=4 cfg=0x00000003 io=0x00000000",
            "SWEET TSENS V742: ok=1 v=20/20 cpu=46.1 gpu=41.8 max=48.9 hw=2.3/2.3 poll=1 inv=0 oob=0",
            "SWEET CPUFREQ V743: ok=1 v=2/2 pwr=1900MHz(L=99,d=1) perf=2457MHz(L=128,d=1) lock=3 poll=1 inv=0 oob=0",
            "SWEET PWRTELE V744: ok=1 m=7 pon=0x01/0x00/0x02 smb=05/00/00/01/00/20 u=08 fg=86%/4185mV/-320mA p=1",
            "SWEET PWRTELE V744: ok=1 m=7 pon=0x01/0x00/0x02 smb=05/00/00/01/00/20 u=08 fg=86%/4180mV/-310mA p=7",
        ]
        base = [
            (
                "SWEET PERIPH V740: dt_hap=1 hap=1 rgb=1 hall=1 tsens=1 cpufreq=1 pwr=1"
                if l.startswith("SWEET PERIPH V740:")
                else l
            )
            for l in _base_v740_periph_lines(tok_r7)
        ]
        lines = base + _ux_turbo_lines() + v744_lines + _four_phase_return_lines(tok_r7)
        return _write_trial_dir(self.tmp / "gpu-v744-turbo-r1", tok_r7, lines)

    def test_33_v744_seventh_round_pass_and_repro_draft(self) -> None:
        r7 = self._make_good_r7_v744()
        rep = suite.verify_v740_live_suite(
            v744_gpu_dir=r7,
            require_v744_gpu=True,
            require_v741_sleep_wake=True,
            require_v741_hall_event=True,
            min_v742_tsens_zones=20,
            min_v743_cpufreq_clusters=2,
            min_v744_pwrtele_domains=3,
        )
        self.assertEqual(rep["verdict"], "PASS", rep["regressions"])
        self.assertEqual(rep["summary"]["rounds_passed"], 1)
        draft = suite.build_reproducibility_draft(rep, date_str="2026-12-09")
        self.assertIn("round_7_gpu_v744_turbo", draft["rounds"])
        m = draft["rounds"]["round_7_gpu_v744_turbo"]["v744_metrics"]["pwrtele_v744"]
        self.assertEqual(m["fail_closed"], 0)
        self.assertEqual(m["inv"], 0)
        self.assertEqual(m["oob"], 0)
        self.assertEqual(m["max_valid_domains_observed"], 3)
        self.assertEqual(m["vbat_max_mv"], 4185)

    def test_34_v744_flag_intercepts_missing_pwrtele_stopped_and_oob(self) -> None:
        r6_no_pwr = self._make_good_r6_v743()
        rep_miss = suite.verify_v740_live_suite(gpu_dir=r6_no_pwr, enable_v744=True)
        self.assertEqual(rep_miss["verdict"], "FAIL")
        self.assertTrue(any("SWEET PWRTELE V744" in msg for msg in rep_miss["regressions"]))

        r7_stop = self._make_good_r7_v744([
            "SWEET TSENS V742: ok=1 v=20/20 cpu=46.1 gpu=41.8 max=48.9 hw=2.3/2.3 poll=1 inv=0 oob=0",
            "SWEET CPUFREQ V743: ok=1 v=2/2 pwr=1900MHz(L=99,d=1) perf=2457MHz(L=128,d=1) lock=3 poll=1 inv=0 oob=0",
            "SWEET PWRTELE V744: stopped=1 streak=3 inv=3 oob=0",
        ])
        rep_stop = suite.verify_v740_live_suite(v744_gpu_dir=r7_stop)
        self.assertEqual(rep_stop["verdict"], "FAIL")
        self.assertTrue(any("fail-closed stopped" in msg for msg in rep_stop["regressions"]))

        r7_oob = self._make_good_r7_v744([
            "SWEET TSENS V742: ok=1 v=20/20 cpu=46.1 gpu=41.8 max=48.9 hw=2.3/2.3 poll=1 inv=0 oob=0",
            "SWEET CPUFREQ V743: ok=1 v=2/2 pwr=1900MHz(L=99,d=1) perf=2457MHz(L=128,d=1) lock=3 poll=1 inv=0 oob=0",
            "SWEET PWRTELE V744: ok=1 m=7 pon=0x01/0x00/0x02 smb=05/00/00/01/00/20 u=08 fg=86%/5600mV/-320mA p=1",
        ])
        rep_oob = suite.verify_v740_live_suite(v744_gpu_dir=r7_oob)
        self.assertEqual(rep_oob["verdict"], "FAIL")
        self.assertTrue(any("vbat=5600mV" in msg for msg in rep_oob["regressions"]))

    def test_35_v744_cli_flag_entrypoint(self) -> None:
        r7 = self._make_good_r7_v744()
        out_buf = io.StringIO()
        with redirect_stdout(out_buf):
            rc = suite.main([
                "--gpu-dir", str(r7),
                "--v744",
                "--require-v741-sleep-wake",
                "--require-v741-hall-event",
                "--min-v742-tsens-zones", "20",
                "--min-v743-cpufreq-clusters", "2",
                "--min-v744-pwrtele-domains", "3",
            ])
        self.assertEqual(rc, 0)
        parsed = json.loads(out_buf.getvalue())
        self.assertEqual(parsed["verdict"], "PASS")
        self.assertEqual(parsed["summary"]["rounds_passed"], 1)

    def _make_good_r8_v745(self, extra_v745: list[str] | None = None) -> Path:
        tok_r8 = "8888888888888888"
        v745_lines = extra_v745 if extra_v745 is not None else [
            "SWEET FB: display off",
            "SWEET FB BL SYNC: off=1 rc=0 duty=0 sleeps=1 wakes=0 faults=0",
            "SWEET FB: display on",
            "SWEET FB BL SYNC: off=0 rc=0 duty=1024 sleeps=1 wakes=1 faults=0",
            "SWEET HALL V741: lid=1 trans=1 poll_ok=3 cfg=0x00000003 io=0x00000000",
            "SWEET TSENS V742: ok=1 v=20/20 cpu=46.1 gpu=41.8 max=48.9 hw=2.3/2.3 poll=1 inv=0 oob=0",
            "SWEET CPUFREQ V743: ok=1 v=2/2 pwr=1900MHz(L=99,d=1) perf=2457MHz(L=128,d=1) lock=3 poll=1 inv=0 oob=0",
            "SWEET PWRTELE V744: ok=1 m=7 pon=0x01/0x00/0x02 smb=05/00/00/01/00/20 u=08 fg=86%/4185mV/-320mA p=1",
            "SWEET PMICRTC V745: ok=1 m=3 rtc=2769138 en=1 drift=+0 stale=0 alm=1/0/2772738 p=1",
            "SWEET PMICRTC V745: ok=1 m=3 rtc=2769168 en=1 drift=+0 stale=0 alm=1/0/2772738 p=7",
        ]
        base = [
            (
                "SWEET PERIPH V740: dt_hap=1 hap=1 rgb=1 hall=1 tsens=1 cpufreq=1 pwr=1 rtc=1"
                if l.startswith("SWEET PERIPH V740:")
                else l
            )
            for l in _base_v740_periph_lines(tok_r8)
        ]
        lines = base + _ux_turbo_lines() + v745_lines + _four_phase_return_lines(tok_r8)
        return _write_trial_dir(self.tmp / "gpu-v745-turbo-r1", tok_r8, lines)

    def test_36_v745_eighth_round_pass_and_repro_draft(self) -> None:
        r8 = self._make_good_r8_v745()
        rep = suite.verify_v740_live_suite(
            v745_gpu_dir=r8,
            require_v745_gpu=True,
            require_v741_sleep_wake=True,
            require_v741_hall_event=True,
            min_v742_tsens_zones=20,
            min_v743_cpufreq_clusters=2,
            min_v744_pwrtele_domains=3,
            min_v745_pmicrtc_domains=2,
        )
        self.assertEqual(rep["verdict"], "PASS", rep["regressions"])
        draft = suite.build_reproducibility_draft(rep, report_id="v745-r8-test", date_str="2026-12-09")
        self.assertIn("round_8_gpu_v745_turbo", draft["rounds"])
        m = draft["rounds"]["round_8_gpu_v745_turbo"]["v745_metrics"]["pmicrtc_v745"]
        self.assertEqual(m["fail_closed"], 0)
        self.assertEqual(m["inv"], 0)
        self.assertEqual(m["oob"], 0)
        self.assertEqual(m["max_valid_domains_observed"], 2)
        self.assertEqual(m["rtc_max_sec"], 2769168)

    def test_37_v745_flag_intercepts_missing_pmicrtc_stopped_and_oob(self) -> None:
        r7_no_rtc = self._make_good_r7_v744()
        rep_miss = suite.verify_v740_live_suite(gpu_dir=r7_no_rtc, enable_v745=True)
        self.assertEqual(rep_miss["verdict"], "FAIL")
        self.assertTrue(any("SWEET PMICRTC V745" in msg for msg in rep_miss["regressions"]))

        r8_stop = self._make_good_r8_v745([
            "SWEET TSENS V742: ok=1 v=20/20 cpu=46.1 gpu=41.8 max=48.9 hw=2.3/2.3 poll=1 inv=0 oob=0",
            "SWEET CPUFREQ V743: ok=1 v=2/2 pwr=1900MHz(L=99,d=1) perf=2457MHz(L=128,d=1) lock=3 poll=1 inv=0 oob=0",
            "SWEET PWRTELE V744: ok=1 m=7 pon=0x01/0x00/0x02 smb=05/00/00/01/00/20 u=08 fg=86%/4185mV/-320mA p=1",
            "SWEET PMICRTC V745: stopped=1 streak=3 inv=3 oob=0",
        ])
        rep_stop = suite.verify_v740_live_suite(v745_gpu_dir=r8_stop)
        self.assertEqual(rep_stop["verdict"], "FAIL")
        self.assertTrue(any("fail-closed stopped" in msg for msg in rep_stop["regressions"]))

    def test_38_v745_cli_flag_entrypoint(self) -> None:
        r8 = self._make_good_r8_v745()
        out_buf = io.StringIO()
        with redirect_stdout(out_buf):
            rc = suite.main([
                "--gpu-dir", str(r8),
                "--v745",
                "--require-v741-sleep-wake",
                "--require-v741-hall-event",
                "--min-v742-tsens-zones", "20",
                "--min-v743-cpufreq-clusters", "2",
                "--min-v744-pwrtele-domains", "3",
                "--min-v745-pmicrtc-domains", "2",
            ])
        self.assertEqual(rc, 0)
        parsed = json.loads(out_buf.getvalue())
        self.assertEqual(parsed["verdict"], "PASS")
        self.assertEqual(parsed["summary"]["rounds_passed"], 1)

    def _make_good_r9_v746(self, extra_v746: list[str] | None = None) -> Path:
        tok_r9 = "9999999999999999"
        v746_lines = extra_v746 if extra_v746 is not None else [
            "SWEET FB: display off",
            "SWEET FB BL SYNC: off=1 rc=0 duty=0 sleeps=1 wakes=0 faults=0",
            "SWEET FB: display on",
            "SWEET FB BL SYNC: off=0 rc=0 duty=1024 sleeps=1 wakes=1 faults=0",
            "SWEET HALL V741: lid=1 trans=1 poll_ok=3 cfg=0x00000003 io=0x00000000",
            "SWEET TSENS V742: ok=1 v=20/20 cpu=46.1 gpu=41.8 max=48.9 hw=2.3/2.3 poll=1 inv=0 oob=0",
            "SWEET CPUFREQ V743: ok=1 v=2/2 pwr=1900MHz(L=99,d=1) perf=2457MHz(L=128,d=1) lock=3 poll=1 inv=0 oob=0",
            "SWEET PWRTELE V744: ok=1 m=7 pon=0x01/0x00/0x02 smb=05/00/00/01/00/20 u=08 fg=86%/4185mV/-320mA p=1",
            "SWEET PMICRTC V745: ok=1 m=3 rtc=2769138 en=1 drift=+0 stale=0 alm=1/0/2772738 p=1",
            "SWEET VREG V746: ok=1 m=7 ibb=1/1/5500 lab=1/1/5500 s10=1/1 s13=1/1 s1=1/1 p=1 d=0/0/0",
            "SWEET VREG V746: ok=1 m=7 ibb=1/1/5500 lab=1/1/5500 s10=1/1 s13=1/1 s1=1/1 p=7",
        ]
        base = [
            (
                "SWEET PERIPH V740: dt_hap=1 hap=1 rgb=1 hall=1 tsens=1 cpufreq=1 pwr=1 rtc=1 vreg=1"
                if l.startswith("SWEET PERIPH V740:")
                else l
            )
            for l in _base_v740_periph_lines(tok_r9)
        ]
        lines = base + _ux_turbo_lines() + v746_lines + _four_phase_return_lines(tok_r9)
        return _write_trial_dir(self.tmp / "gpu-v746-turbo-r1", tok_r9, lines)

    def test_39_v746_ninth_round_pass_and_repro_draft(self) -> None:
        r9 = self._make_good_r9_v746()
        rep = suite.verify_v740_live_suite(
            v746_gpu_dir=r9,
            require_v746_gpu=True,
            require_v741_sleep_wake=True,
            require_v741_hall_event=True,
            min_v742_tsens_zones=20,
            min_v743_cpufreq_clusters=2,
            min_v744_pwrtele_domains=3,
            min_v745_pmicrtc_domains=2,
            min_v746_vreg_domains=3,
        )
        self.assertEqual(rep["verdict"], "PASS", rep["regressions"])
        draft = suite.build_reproducibility_draft(rep, report_id="v746-r9-test", date_str="2026-12-09")
        self.assertIn("round_9_gpu_v746_turbo", draft["rounds"])
        m = draft["rounds"]["round_9_gpu_v746_turbo"]["v746_metrics"]["vreg_v746"]
        self.assertEqual(m["fail_closed"], 0)
        self.assertEqual(m["inv"], 0)
        self.assertEqual(m["oob"], 0)
        self.assertEqual(m["max_valid_domains_observed"], 3)
        self.assertEqual(m["ibb_max_mv"], 5500)

    def test_40_v746_flag_intercepts_missing_vreg_stopped_and_oob(self) -> None:
        r8_no_vreg = self._make_good_r8_v745()
        rep_miss = suite.verify_v740_live_suite(gpu_dir=r8_no_vreg, enable_v746=True)
        self.assertEqual(rep_miss["verdict"], "FAIL")
        self.assertTrue(any("SWEET VREG V746" in msg for msg in rep_miss["regressions"]))

        r9_stop = self._make_good_r9_v746([
            "SWEET TSENS V742: ok=1 v=20/20 cpu=46.1 gpu=41.8 max=48.9 hw=2.3/2.3 poll=1 inv=0 oob=0",
            "SWEET CPUFREQ V743: ok=1 v=2/2 pwr=1900MHz(L=99,d=1) perf=2457MHz(L=128,d=1) lock=3 poll=1 inv=0 oob=0",
            "SWEET PWRTELE V744: ok=1 m=7 pon=0x01/0x00/0x02 smb=05/00/00/01/00/20 u=08 fg=86%/4185mV/-320mA p=1",
            "SWEET PMICRTC V745: ok=1 m=3 rtc=2769138 en=1 drift=+0 stale=0 alm=1/0/2772738 p=1",
            "SWEET VREG V746: stopped=1 streak=3 inv=3 oob=0 d=1/0/0",
        ])
        rep_stop = suite.verify_v740_live_suite(v746_gpu_dir=r9_stop)
        self.assertEqual(rep_stop["verdict"], "FAIL")
        self.assertTrue(any("fail-closed stopped" in msg for msg in rep_stop["regressions"]))

    def test_41_v746_cli_flag_entrypoint(self) -> None:
        r9 = self._make_good_r9_v746()
        out_buf = io.StringIO()
        with redirect_stdout(out_buf):
            rc = suite.main([
                "--gpu-dir", str(r9),
                "--v746",
                "--require-v741-sleep-wake",
                "--require-v741-hall-event",
                "--min-v742-tsens-zones", "20",
                "--min-v743-cpufreq-clusters", "2",
                "--min-v744-pwrtele-domains", "3",
                "--min-v745-pmicrtc-domains", "2",
                "--min-v746-vreg-domains", "3",
            ])
        self.assertEqual(rc, 0)
        parsed = json.loads(out_buf.getvalue())
        self.assertEqual(parsed["verdict"], "PASS")
        self.assertEqual(parsed["summary"]["rounds_passed"], 1)

    def _make_good_r10_v747(self, extra_v747: list[str] | None = None) -> Path:
        tok_r10 = "aaaaaaaaaaaaaaaa"
        v747_lines = extra_v747 if extra_v747 is not None else [
            "SWEET FB: display off",
            "SWEET FB BL SYNC: off=1 rc=0 duty=0 sleeps=1 wakes=0 faults=0",
            "SWEET FB: display on",
            "SWEET FB BL SYNC: off=0 rc=0 duty=1024 sleeps=1 wakes=1 faults=0",
            "SWEET HALL V741: lid=1 trans=1 poll_ok=3 cfg=0x00000003 io=0x00000000",
            "SWEET TSENS V742: ok=1 v=20/20 cpu=46.1 gpu=41.8 max=48.9 hw=2.3/2.3 poll=1 inv=0 oob=0",
            "SWEET CPUFREQ V743: ok=1 v=2/2 pwr=1900MHz(L=99,d=1) perf=2457MHz(L=128,d=1) lock=3 poll=1 inv=0 oob=0",
            "SWEET PWRTELE V744: ok=1 m=7 pon=0x01/0x00/0x02 smb=05/00/00/01/00/20 u=08 fg=86%/4185mV/-320mA p=1",
            "SWEET PMICRTC V745: ok=1 m=3 rtc=2769138 en=1 drift=+0 stale=0 alm=1/0/2772738 p=1",
            "SWEET VREG V746: ok=1 m=7 ibb=1/1/5500 lab=1/1/5500 s10=1/1 s13=1/1 s1=1/1 p=1 d=0/0/0",
            "SWEET PMICGPIO V747: ok=1 m=3 g5=1/1/0 g6=1/1/0 g20=1/0/1 g21=1/0/0 i1=1/1/0 i5=1/0/1 p=1 d=0/0",
            "SWEET PMICGPIO V747: ok=1 m=3 g5=1/1/0 g6=1/1/0 g20=1/0/1 g21=1/0/0 i1=1/1/0 i5=1/0/1 p=7",
        ]
        base = [
            (
                "SWEET PERIPH V740: dt_hap=1 hap=1 rgb=1 hall=1 tsens=1 cpufreq=1 pwr=1 rtc=1 vreg=1 pmicgpio=1"
                if l.startswith("SWEET PERIPH V740:")
                else l
            )
            for l in _base_v740_periph_lines(tok_r10)
        ]
        lines = base + _ux_turbo_lines() + v747_lines + _four_phase_return_lines(tok_r10)
        return _write_trial_dir(self.tmp / "gpu-v747-turbo-r1", tok_r10, lines)

    def test_42_v747_tenth_round_pass_and_repro_draft(self) -> None:
        r10 = self._make_good_r10_v747()
        rep = suite.verify_v740_live_suite(
            v747_gpu_dir=r10,
            require_v747_gpu=True,
            require_v741_sleep_wake=True,
            require_v741_hall_event=True,
            min_v742_tsens_zones=20,
            min_v743_cpufreq_clusters=2,
            min_v744_pwrtele_domains=3,
            min_v745_pmicrtc_domains=2,
            min_v746_vreg_domains=3,
            min_v747_pmicgpio_domains=2,
        )
        self.assertEqual(rep["verdict"], "PASS", rep["regressions"])
        draft = suite.build_reproducibility_draft(rep, report_id="v747-r10-test", date_str="2026-12-09")
        self.assertIn("round_10_gpu_v747_turbo", draft["rounds"])
        m = draft["rounds"]["round_10_gpu_v747_turbo"]["v747_metrics"]["pmicgpio_v747"]
        self.assertEqual(m["fail_closed"], 0)
        self.assertEqual(m["inv"], 0)
        self.assertEqual(m["oob"], 0)
        self.assertEqual(m["max_valid_domains_observed"], 2)

    def test_43_v747_flag_intercepts_missing_pmicgpio_stopped_and_oob(self) -> None:
        r9_no_pmicgpio = self._make_good_r9_v746()
        rep_miss = suite.verify_v740_live_suite(gpu_dir=r9_no_pmicgpio, enable_v747=True)
        self.assertEqual(rep_miss["verdict"], "FAIL")
        self.assertTrue(any("SWEET PMICGPIO V747" in msg for msg in rep_miss["regressions"]))

        r10_stop = self._make_good_r10_v747([
            "SWEET TSENS V742: ok=1 v=20/20 cpu=46.1 gpu=41.8 max=48.9 hw=2.3/2.3 poll=1 inv=0 oob=0",
            "SWEET CPUFREQ V743: ok=1 v=2/2 pwr=1900MHz(L=99,d=1) perf=2457MHz(L=128,d=1) lock=3 poll=1 inv=0 oob=0",
            "SWEET PWRTELE V744: ok=1 m=7 pon=0x01/0x00/0x02 smb=05/00/00/01/00/20 u=08 fg=86%/4185mV/-320mA p=1",
            "SWEET PMICRTC V745: ok=1 m=3 rtc=2769138 en=1 drift=+0 stale=0 alm=1/0/2772738 p=1",
            "SWEET VREG V746: ok=1 m=7 ibb=1/1/5500 lab=1/1/5500 s10=1/1 s13=1/1 s1=1/1 p=1 d=0/0/0",
            "SWEET PMICGPIO V747: stopped=1 streak=3 inv=3 oob=0 d=1/0",
        ])
        rep_stop = suite.verify_v740_live_suite(v747_gpu_dir=r10_stop)
        self.assertEqual(rep_stop["verdict"], "FAIL")
        self.assertTrue(any("fail-closed stopped" in msg for msg in rep_stop["regressions"]))

    def test_44_v747_cli_flag_entrypoint(self) -> None:
        r10 = self._make_good_r10_v747()
        out_buf = io.StringIO()
        with redirect_stdout(out_buf):
            rc = suite.main([
                "--gpu-dir", str(r10),
                "--v747",
                "--require-v741-sleep-wake",
                "--require-v741-hall-event",
                "--min-v742-tsens-zones", "20",
                "--min-v743-cpufreq-clusters", "2",
                "--min-v744-pwrtele-domains", "3",
                "--min-v745-pmicrtc-domains", "2",
                "--min-v746-vreg-domains", "3",
                "--min-v747-pmicgpio-domains", "2",
            ])
        self.assertEqual(rc, 0)
        parsed = json.loads(out_buf.getvalue())
        self.assertEqual(parsed["verdict"], "PASS")
        self.assertEqual(parsed["summary"]["rounds_passed"], 1)

    def _make_good_r13_v750(self, extra_v750: list[str] | None = None) -> Path:
        tok_r13 = "a1b2c3d4e5f60718"
        v750_lines = extra_v750 if extra_v750 is not None else [
            "SWEET FB: display off",
            "SWEET FB BL SYNC: off=1 rc=0 duty=0 sleeps=1 wakes=0 faults=0",
            "SWEET FB: display on",
            "SWEET FB BL SYNC: off=0 rc=0 duty=1024 sleeps=1 wakes=1 faults=0",
            "SWEET HALL V741: lid=1 trans=1 poll_ok=4 cfg=0x00000003 io=0x00000000",
            "SWEET TSENS V742: ok=1 v=20/20 cpu=46.1 gpu=41.8 max=48.9 hw=2.3/2.3 poll=1 inv=0 oob=0",
            "SWEET CPUFREQ V743: ok=1 v=2/2 pwr=1900MHz(L=99,d=1) perf=2457MHz(L=128,d=1) lock=3 poll=1 inv=0 oob=0",
            "SWEET PWRTELE V744: ok=1 m=7 pon=0x01/0x00/0x02 smb=05/00/00/01/00/20 u=08 fg=86%/4185mV/-320mA p=1",
            "SWEET PMICRTC V745: ok=1 m=3 rtc=2769138 en=1 drift=+0 stale=0 alm=1/0/2772738 p=1",
            "SWEET VREG V746: ok=1 m=7 ibb=1/1/5500 lab=1/1/5500 s10=1/1 s13=1/1 s1=1/1 p=1 d=0/0/0",
            "SWEET PMICGPIO V747: ok=1 m=3 g5=1/1/0 g6=1/1/0 g20=1/0/1 g21=1/0/0 i1=1/1/0 i5=1/0/1 p=1 d=0/0",
            "SWEET VADC V748: ok=1 m=3 v31=1/01/6000 tm34=1/01/5800 rr245=1/01/4200 p=1 d=0/0",
            "SWEET TEMPALARM V749: ok=1 m=7 pm=1/0/0/105 pmi=1/0/0/115 pm8005=1/0/0/125 p=1 d=0/0/0",
            "SWEET COINCELL V750: ok=1 en=1 rset=2100 vset=3200 ptype=0x1c psub=0x01 p=1 d=0",
        ]
        base = [
            (
                "SWEET PERIPH V740: dt_hap=1 hap=1 rgb=1 hall=1 tsens=1 cpufreq=1 pwr=1 rtc=1 vreg=1 pmicgpio=1 vadc=1 tempalarm=1 coincell=1"
                if l.startswith("SWEET PERIPH V740:")
                else l
            )
            for l in _base_v740_periph_lines(tok_r13)
        ]
        lines = base + _ux_turbo_lines() + v750_lines + _four_phase_return_lines(tok_r13)
        return _write_trial_dir(self.tmp / "gpu-v750-turbo-r1", tok_r13, lines)

    def test_45_v750_cli_flag_and_missing_coincell_fail(self) -> None:
        r13 = self._make_good_r13_v750()
        out_buf = io.StringIO()
        with redirect_stdout(out_buf):
            rc = suite.main(["--gpu-dir", str(r13), "--v750"])
        self.assertEqual(rc, 0)
        parsed = json.loads(out_buf.getvalue())
        self.assertEqual(parsed["verdict"], "PASS")
        self.assertEqual(parsed["summary"]["rounds_passed"], 1)

        r10_no_cc = self._make_good_r10_v747()
        rep_miss = suite.verify_v740_live_suite(gpu_dir=r10_no_cc, enable_v750=True)
        self.assertEqual(rep_miss["verdict"], "FAIL")
        self.assertTrue(any("SWEET COINCELL V750" in msg for msg in rep_miss["regressions"]))

    def _make_good_r14_v751(self, extra_v751: list[str] | None = None) -> Path:
        tok_r14 = "b1c2d3e4f5061728"
        v751_lines = extra_v751 if extra_v751 is not None else [
            "SWEET FB: display off",
            "SWEET FB BL SYNC: off=1 rc=0 duty=0 sleeps=1 wakes=0 faults=0",
            "SWEET FB: display on",
            "SWEET FB BL SYNC: off=0 rc=0 duty=1024 sleeps=1 wakes=1 faults=0",
            "SWEET HALL V741: lid=1 trans=1 poll_ok=4 cfg=0x00000003 io=0x00000000",
            "SWEET TSENS V742: ok=1 v=20/20 cpu=46.1 gpu=41.8 max=48.9 hw=2.3/2.3 poll=1 inv=0 oob=0",
            "SWEET CPUFREQ V743: ok=1 v=2/2 pwr=1900MHz(L=99,d=1) perf=2457MHz(L=128,d=1) lock=3 poll=1 inv=0 oob=0",
            "SWEET PWRTELE V744: ok=1 m=7 pon=0x01/0x00/0x02 smb=05/00/00/01/00/20 u=08 fg=86%/4185mV/-320mA p=1",
            "SWEET PMICRTC V745: ok=1 m=3 rtc=2769138 en=1 drift=+0 stale=0 alm=1/0/2772738 p=1",
            "SWEET VREG V746: ok=1 m=7 ibb=1/1/5500 lab=1/1/5500 s10=1/1 s13=1/1 s1=1/1 p=1 d=0/0/0",
            "SWEET PMICGPIO V747: ok=1 m=3 g5=1/1/0 g6=1/1/0 g20=1/0/1 g21=1/0/0 i1=1/1/0 i5=1/0/1 p=1 d=0/0",
            "SWEET VADC V748: ok=1 m=3 v31=1/01/6000 tm34=1/01/5800 rr245=1/01/4200 p=1 d=0/0",
            "SWEET TEMPALARM V749: ok=1 m=7 pm=1/0/0/105 pmi=1/0/0/115 pm8005=1/0/0/125 p=1 d=0/0/0",
            "SWEET COINCELL V750: ok=1 en=1 rset=2100 vset=3200 ptype=0x1c psub=0x01 p=1 d=0",
            "SWEET REVID V751: ok=1 m=7 pm=2.0/2.0/51:01 pmi=2.0/2.0/51:01 pm8005=1.0/1.0/51:01 p=1 d=0/0/0",
        ]
        base = [
            (
                "SWEET PERIPH V740: dt_hap=1 hap=1 rgb=1 hall=1 tsens=1 cpufreq=1 pwr=1 rtc=1 vreg=1 pmicgpio=1 vadc=1 tempalarm=1 coincell=1 revid=1"
                if l.startswith("SWEET PERIPH V740:")
                else l
            )
            for l in _base_v740_periph_lines(tok_r14)
        ]
        lines = base + _ux_turbo_lines() + v751_lines + _four_phase_return_lines(tok_r14)
        return _write_trial_dir(self.tmp / "gpu-v751-turbo-r1", tok_r14, lines)

    def test_46_v751_cli_flag_and_missing_revid_fail(self) -> None:
        r14 = self._make_good_r14_v751()
        out_buf = io.StringIO()
        with redirect_stdout(out_buf):
            rc = suite.main(["--v751-gpu-dir", str(r14), "--require-v751-gpu", "--v751"])
        self.assertEqual(rc, 0)
        parsed = json.loads(out_buf.getvalue())
        self.assertEqual(parsed["verdict"], "PASS")
        self.assertEqual(parsed["summary"]["rounds_passed"], 1)

        r13_no_rv = self._make_good_r13_v750()
        rep_miss = suite.verify_v740_live_suite(gpu_dir=r13_no_rv, enable_v751=True)
        self.assertEqual(rep_miss["verdict"], "FAIL")
        self.assertTrue(any("SWEET REVID V751" in msg for msg in rep_miss["regressions"]))

    def _make_good_r15_v752(self, extra_v752: list[str] | None = None) -> Path:
        tok_r15 = "c1d2e3f405162738"
        v752_lines = extra_v752 if extra_v752 is not None else [
            "SWEET FB: display off",
            "SWEET FB BL SYNC: off=1 rc=0 duty=0 sleeps=1 wakes=0 faults=0",
            "SWEET FB: display on",
            "SWEET FB BL SYNC: off=0 rc=0 duty=1024 sleeps=1 wakes=1 faults=0",
            "SWEET HALL V741: lid=1 trans=1 poll_ok=4 cfg=0x00000003 io=0x00000000",
            "SWEET TSENS V742: ok=1 v=20/20 cpu=46.1 gpu=41.8 max=48.9 hw=2.3/2.3 poll=1 inv=0 oob=0",
            "SWEET CPUFREQ V743: ok=1 v=2/2 pwr=1900MHz(L=99,d=1) perf=2457MHz(L=128,d=1) lock=3 poll=1 inv=0 oob=0",
            "SWEET PWRTELE V744: ok=1 m=7 pon=0x01/0x00/0x02 smb=05/00/00/01/00/20 u=08 fg=86%/4185mV/-320mA p=1",
            "SWEET PMICRTC V745: ok=1 m=3 rtc=2769138 en=1 drift=+0 stale=0 alm=1/0/2772738 p=1",
            "SWEET VREG V746: ok=1 m=7 ibb=1/1/5500 lab=1/1/5500 s10=1/1 s13=1/1 s1=1/1 p=1 d=0/0/0",
            "SWEET PMICGPIO V747: ok=1 m=3 g5=1/1/0 g6=1/1/0 g20=1/0/1 g21=1/0/0 i1=1/1/0 i5=1/0/1 p=1 d=0/0",
            "SWEET VADC V748: ok=1 m=3 v31=1/01/6000 tm34=1/01/5800 rr245=1/01/4200 p=1 d=0/0",
            "SWEET TEMPALARM V749: ok=1 m=7 pm=1/0/0/105 pmi=1/0/0/115 pm8005=1/0/0/125 p=1 d=0/0/0",
            "SWEET COINCELL V750: ok=1 en=1 rset=2100 vset=3200 ptype=0x1c psub=0x01 p=1 d=0",
            "SWEET REVID V751: ok=1 m=7 pm=2.0/2.0/51:01 pmi=2.0/2.0/51:01 pm8005=1.0/1.0/51:01 p=1 d=0/0/0",
            "SWEET BCL V752: ok=1 en=1 ptype=16 psub=03 sts=01/00 cfg=81 vbat=3900mv ibat=800ma vmin=3705mv imax=1600ma lmh=16:04/00 p=1 d=0/0",
        ]
        base = [
            (
                "SWEET PERIPH V740: dt_hap=1 hap=1 rgb=1 hall=1 tsens=1 cpufreq=1 pwr=1 rtc=1 vreg=1 pmicgpio=1 vadc=1 tempalarm=1 coincell=1 revid=1 bcl=1"
                if l.startswith("SWEET PERIPH V740:")
                else l
            )
            for l in _base_v740_periph_lines(tok_r15)
        ]
        lines = base + _ux_turbo_lines() + v752_lines + _four_phase_return_lines(tok_r15)
        return _write_trial_dir(self.tmp / "gpu-v752-turbo-r1", tok_r15, lines)

    def test_47_v752_cli_flag_and_missing_bcl_fail(self) -> None:
        r15 = self._make_good_r15_v752()
        out_buf = io.StringIO()
        with redirect_stdout(out_buf):
            rc = suite.main(["--v752-gpu-dir", str(r15), "--require-v752-gpu", "--v752"])
        self.assertEqual(rc, 0)
        parsed = json.loads(out_buf.getvalue())
        self.assertEqual(parsed["verdict"], "PASS")
        self.assertEqual(parsed["summary"]["rounds_passed"], 1)

        r14_no_bcl = self._make_good_r14_v751()
        rep_miss = suite.verify_v740_live_suite(gpu_dir=r14_no_bcl, enable_v752=True)
        self.assertEqual(rep_miss["verdict"], "FAIL")
        self.assertTrue(any("SWEET BCL V752" in msg for msg in rep_miss["regressions"]))

    def _make_good_r16_v753(self, extra_v753: list[str] | None = None) -> Path:
        tok_r16 = "d2e3f40516273849"
        v753_lines = extra_v753 if extra_v753 is not None else [
            "SWEET FB: display off",
            "SWEET FB BL SYNC: off=1 rc=0 duty=0 sleeps=1 wakes=0 faults=0",
            "SWEET FB: display on",
            "SWEET FB BL SYNC: off=0 rc=0 duty=1024 sleeps=1 wakes=1 faults=0",
            "SWEET HALL V741: lid=1 trans=1 poll_ok=4 cfg=0x00000003 io=0x00000000",
            "SWEET TSENS V742: ok=1 v=20/20 cpu=46.1 gpu=41.8 max=48.9 hw=2.3/2.3 poll=1 inv=0 oob=0",
            "SWEET CPUFREQ V743: ok=1 v=2/2 pwr=1900MHz(L=99,d=1) perf=2457MHz(L=128,d=1) lock=3 poll=1 inv=0 oob=0",
            "SWEET PWRTELE V744: ok=1 m=7 pon=0x01/0x00/0x02 smb=05/00/00/01/00/20 u=08 fg=86%/4185mV/-320mA p=1",
            "SWEET PMICRTC V745: ok=1 m=3 rtc=2769138 en=1 drift=+0 stale=0 alm=1/0/2772738 p=1",
            "SWEET VREG V746: ok=1 m=7 ibb=1/1/5500 lab=1/1/5500 s10=1/1 s13=1/1 s1=1/1 p=1 d=0/0/0",
            "SWEET PMICGPIO V747: ok=1 m=3 g5=1/1/0 g6=1/1/0 g20=1/0/1 g21=1/0/0 i1=1/1/0 i5=1/0/1 p=1 d=0/0",
            "SWEET VADC V748: ok=1 m=3 v31=1/01/6000 tm34=1/01/5800 rr245=1/01/4200 p=1 d=0/0",
            "SWEET TEMPALARM V749: ok=1 m=7 pm=1/0/0/105 pmi=1/0/0/115 pm8005=1/0/0/125 p=1 d=0/0/0",
            "SWEET COINCELL V750: ok=1 en=1 rset=2100 vset=3200 ptype=0x1c psub=0x01 p=1 d=0",
            "SWEET REVID V751: ok=1 m=7 pm=2.0/2.0/51:01 pmi=2.0/2.0/51:01 pm8005=1.0/1.0/51:01 p=1 d=0/0/0",
            "SWEET BCL V752: ok=1 en=1 ptype=16 psub=03 sts=01/00 cfg=81 vbat=3900mv ibat=800ma vmin=3705mv imax=1600ma lmh=16:04/00 p=1 d=0/0",
            "SWEET TYPEC V753: ok=1 ptype=13 psub=02 rt=10 cc=cc1 mode=ufp_1p5a apsd=dcp usbin=in/1500ma st4=51 iclo=02 p=1 d=0/0",
        ]
        base = [
            (
                "SWEET PERIPH V740: dt_hap=1 hap=1 rgb=1 hall=1 tsens=1 cpufreq=1 pwr=1 rtc=1 vreg=1 pmicgpio=1 vadc=1 tempalarm=1 coincell=1 revid=1 bcl=1 typec=1"
                if l.startswith("SWEET PERIPH V740:")
                else l
            )
            for l in _base_v740_periph_lines(tok_r16)
        ]
        lines = base + _ux_turbo_lines() + v753_lines + _four_phase_return_lines(tok_r16)
        return _write_trial_dir(self.tmp / "gpu-v753-turbo-r1", tok_r16, lines)

    def test_48_v753_cli_flag_and_missing_typec_fail(self) -> None:
        r16 = self._make_good_r16_v753()
        out_buf = io.StringIO()
        with redirect_stdout(out_buf):
            rc = suite.main(["--v753-gpu-dir", str(r16), "--require-v753-gpu", "--v753"])
        self.assertEqual(rc, 0)
        parsed = json.loads(out_buf.getvalue())
        self.assertEqual(parsed["verdict"], "PASS")
        self.assertEqual(parsed["summary"]["rounds_passed"], 1)

        r15_no_typec = self._make_good_r15_v752()
        rep_miss = suite.verify_v740_live_suite(gpu_dir=r15_no_typec, enable_v753=True)
        self.assertEqual(rep_miss["verdict"], "FAIL")
        self.assertTrue(any("SWEET TYPEC V753" in msg for msg in rep_miss["regressions"]))

    def _make_good_r17_v754(self, extra_v754: list[str] | None = None) -> Path:
        tok_r17 = "e3f405162738495a"
        v754_lines = extra_v754 if extra_v754 is not None else [
            "SWEET FB: display off",
            "SWEET FB BL SYNC: off=1 rc=0 duty=0 sleeps=1 wakes=0 faults=0",
            "SWEET FB: display on",
            "SWEET FB BL SYNC: off=0 rc=0 duty=1024 sleeps=1 wakes=1 faults=0",
            "SWEET HALL V741: lid=1 trans=1 poll_ok=4 cfg=0x00000003 io=0x00000000",
            "SWEET TSENS V742: ok=1 v=20/20 cpu=46.1 gpu=41.8 max=48.9 hw=2.3/2.3 poll=1 inv=0 oob=0",
            "SWEET CPUFREQ V743: ok=1 v=2/2 pwr=1900MHz(L=99,d=1) perf=2457MHz(L=128,d=1) lock=3 poll=1 inv=0 oob=0",
            "SWEET PWRTELE V744: ok=1 m=7 pon=0x01/0x00/0x02 smb=05/00/00/01/00/20 u=08 fg=86%/4185mV/-320mA p=1",
            "SWEET PMICRTC V745: ok=1 m=3 rtc=2769138 en=1 drift=+0 stale=0 alm=1/0/2772738 p=1",
            "SWEET VREG V746: ok=1 m=7 ibb=1/1/5500 lab=1/1/5500 s10=1/1 s13=1/1 s1=1/1 p=1 d=0/0/0",
            "SWEET PMICGPIO V747: ok=1 m=3 g5=1/1/0 g6=1/1/0 g20=1/0/1 g21=1/0/0 i1=1/1/0 i5=1/0/1 p=1 d=0/0",
            "SWEET VADC V748: ok=1 m=3 v31=1/01/6000 tm34=1/01/5800 rr245=1/01/4200 p=1 d=0/0",
            "SWEET TEMPALARM V749: ok=1 m=7 pm=1/0/0/105 pmi=1/0/0/115 pm8005=1/0/0/125 p=1 d=0/0/0",
            "SWEET COINCELL V750: ok=1 en=1 rset=2100 vset=3200 ptype=0x1c psub=0x01 p=1 d=0",
            "SWEET REVID V751: ok=1 m=7 pm=2.0/2.0/51:01 pmi=2.0/2.0/51:01 pm8005=1.0/1.0/51:01 p=1 d=0/0/0",
            "SWEET BCL V752: ok=1 en=1 ptype=16 psub=03 sts=01/00 cfg=81 vbat=3900mv ibat=800ma vmin=3705mv imax=1600ma lmh=16:04/00 p=1 d=0/0",
            "SWEET TYPEC V753: ok=1 ptype=13 psub=02 rt=10 cc=cc1 mode=ufp_1p5a apsd=dcp usbin=in/1500ma st4=51 iclo=02 p=1 d=0/0",
            "SWEET FLASH V754: ok=1 ptype=24 psub=01 st=00/00/00 rt=00 mod=0 ch=off flt=ok state=idle ires=00 strb=0/0/0 p=1 d=0",
        ]
        base = [
            (
                "SWEET PERIPH V740: dt_hap=1 hap=1 rgb=1 hall=1 tsens=1 cpufreq=1 pwr=1 rtc=1 vreg=1 pmicgpio=1 vadc=1 tempalarm=1 coincell=1 revid=1 bcl=1 typec=1 flash=1"
                if l.startswith("SWEET PERIPH V740:")
                else l
            )
            for l in _base_v740_periph_lines(tok_r17)
        ]
        lines = base + _ux_turbo_lines() + v754_lines + _four_phase_return_lines(tok_r17)
        return _write_trial_dir(self.tmp / "gpu-v754-turbo-r1", tok_r17, lines)

    def test_49_v754_cli_flag_and_missing_flash_fail(self) -> None:
        r17 = self._make_good_r17_v754()
        out_buf = io.StringIO()
        with redirect_stdout(out_buf):
            rc = suite.main(["--v754-gpu-dir", str(r17), "--require-v754-gpu", "--v754"])
        self.assertEqual(rc, 0)
        parsed = json.loads(out_buf.getvalue())
        self.assertEqual(parsed["verdict"], "PASS")
        self.assertEqual(parsed["summary"]["rounds_passed"], 1)

        r16_no_flash = self._make_good_r16_v753()
        rep_miss = suite.verify_v740_live_suite(gpu_dir=r16_no_flash, enable_v754=True)
        self.assertEqual(rep_miss["verdict"], "FAIL")
        self.assertTrue(any("SWEET FLASH V754" in msg for msg in rep_miss["regressions"]))

    def _make_good_r18_v755(self, extra_v755: list[str] | None = None) -> Path:
        tok_r18 = "f405162738495a6b"
        v755_lines = extra_v755 if extra_v755 is not None else [
            "SWEET FB: display off",
            "SWEET FB BL SYNC: off=1 rc=0 duty=0 sleeps=1 wakes=0 faults=0",
            "SWEET FB: display on",
            "SWEET FB BL SYNC: off=0 rc=0 duty=1024 sleeps=1 wakes=1 faults=0",
            "SWEET HALL V741: lid=1 trans=1 poll_ok=4 cfg=0x00000003 io=0x00000000",
            "SWEET TSENS V742: ok=1 v=20/20 cpu=46.1 gpu=41.8 max=48.9 hw=2.3/2.3 poll=1 inv=0 oob=0",
            "SWEET CPUFREQ V743: ok=1 v=2/2 pwr=1900MHz(L=99,d=1) perf=2457MHz(L=128,d=1) lock=3 poll=1 inv=0 oob=0",
            "SWEET PWRTELE V744: ok=1 m=7 pon=0x01/0x00/0x02 smb=05/00/00/01/00/20 u=08 fg=86%/4185mV/-320mA p=1",
            "SWEET PMICRTC V745: ok=1 m=3 rtc=2769138 en=1 drift=+0 stale=0 alm=1/0/2772738 p=1",
            "SWEET VREG V746: ok=1 m=7 ibb=1/1/5500 lab=1/1/5500 s10=1/1 s13=1/1 s1=1/1 p=1 d=0/0/0",
            "SWEET PMICGPIO V747: ok=1 m=3 g5=1/1/0 g6=1/1/0 g20=1/0/1 g21=1/0/0 i1=1/1/0 i5=1/0/1 p=1 d=0/0",
            "SWEET VADC V748: ok=1 m=3 v31=1/01/6000 tm34=1/01/5800 rr245=1/01/4200 p=1 d=0/0",
            "SWEET TEMPALARM V749: ok=1 m=7 pm=1/0/0/105 pmi=1/0/0/115 pm8005=1/0/0/125 p=1 d=0/0/0",
            "SWEET COINCELL V750: ok=1 en=1 rset=2100 vset=3200 ptype=0x1c psub=0x01 p=1 d=0",
            "SWEET REVID V751: ok=1 m=7 pm=2.0/2.0/51:01 pmi=2.0/2.0/51:01 pm8005=1.0/1.0/51:01 p=1 d=0/0/0",
            "SWEET BCL V752: ok=1 en=1 ptype=16 psub=03 sts=01/00 cfg=81 vbat=3900mv ibat=800ma vmin=3705mv imax=1600ma lmh=16:04/00 p=1 d=0/0",
            "SWEET TYPEC V753: ok=1 ptype=13 psub=02 rt=10 cc=cc1 mode=ufp_1p5a apsd=dcp usbin=in/1500ma st4=51 iclo=02 p=1 d=0/0",
            "SWEET FLASH V754: ok=1 ptype=24 psub=01 st=00/00/00 rt=00 mod=0 ch=off flt=ok state=idle ires=00 strb=0/0/0 p=1 d=0",
            "SWEET BATIF V755: ok=1 ptype=09 psub=02 rt=00 pres=present alrt=ok state=ok ship=0 ocp=1/4 lb=1/a fet=1 msrc=alg+thm malg=5 p=1 d=0",
        ]
        base = [
            (
                "SWEET PERIPH V740: dt_hap=1 hap=1 rgb=1 hall=1 tsens=1 cpufreq=1 pwr=1 rtc=1 vreg=1 pmicgpio=1 vadc=1 tempalarm=1 coincell=1 revid=1 bcl=1 typec=1 flash=1 batif=1"
                if l.startswith("SWEET PERIPH V740:")
                else l
            )
            for l in _base_v740_periph_lines(tok_r18)
        ]
        lines = base + _ux_turbo_lines() + v755_lines + _four_phase_return_lines(tok_r18)
        return _write_trial_dir(self.tmp / "gpu-v755-turbo-r1", tok_r18, lines)

    def test_50_v755_cli_flag_and_missing_batif_fail(self) -> None:
        r18 = self._make_good_r18_v755()
        out_buf = io.StringIO()
        with redirect_stdout(out_buf):
            rc = suite.main(["--v755-gpu-dir", str(r18), "--require-v755-gpu", "--v755"])
        self.assertEqual(rc, 0)
        parsed = json.loads(out_buf.getvalue())
        self.assertEqual(parsed["verdict"], "PASS")
        self.assertEqual(parsed["summary"]["rounds_passed"], 1)

        r17_no_batif = self._make_good_r17_v754()
        rep_miss = suite.verify_v740_live_suite(gpu_dir=r17_no_batif, enable_v755=True)
        self.assertEqual(rep_miss["verdict"], "FAIL")
        self.assertTrue(any("SWEET BATIF V755" in msg for msg in rep_miss["regressions"]))

    def _make_good_r19_v756(self, extra_v756: list[str] | None = None) -> Path:
        tok_r19 = "05162738495a6b7c"
        v756_lines = extra_v756 if extra_v756 is not None else [
            "SWEET FB: display off",
            "SWEET FB BL SYNC: off=1 rc=0 duty=0 sleeps=1 wakes=0 faults=0",
            "SWEET FB: display on",
            "SWEET FB BL SYNC: off=0 rc=0 duty=1024 sleeps=1 wakes=1 faults=0",
            "SWEET HALL V741: lid=1 trans=1 poll_ok=4 cfg=0x00000003 io=0x00000000",
            "SWEET TSENS V742: ok=1 v=20/20 cpu=46.1 gpu=41.8 max=48.9 hw=2.3/2.3 poll=1 inv=0 oob=0",
            "SWEET CPUFREQ V743: ok=1 v=2/2 pwr=1900MHz(L=99,d=1) perf=2457MHz(L=128,d=1) lock=3 poll=1 inv=0 oob=0",
            "SWEET PWRTELE V744: ok=1 m=7 pon=0x01/0x00/0x02 smb=05/00/00/01/00/20 u=08 fg=86%/4185mV/-320mA p=1",
            "SWEET PMICRTC V745: ok=1 m=3 rtc=2769138 en=1 drift=+0 stale=0 alm=1/0/2772738 p=1",
            "SWEET VREG V746: ok=1 m=7 ibb=1/1/5500 lab=1/1/5500 s10=1/1 s13=1/1 s1=1/1 p=1 d=0/0/0",
            "SWEET PMICGPIO V747: ok=1 m=3 g5=1/1/0 g6=1/1/0 g20=1/0/1 g21=1/0/0 i1=1/1/0 i5=1/0/1 p=1 d=0/0",
            "SWEET VADC V748: ok=1 m=3 v31=1/01/6000 tm34=1/01/5800 rr245=1/01/4200 p=1 d=0/0",
            "SWEET TEMPALARM V749: ok=1 m=7 pm=1/0/0/105 pmi=1/0/0/115 pm8005=1/0/0/125 p=1 d=0/0/0",
            "SWEET COINCELL V750: ok=1 en=1 rset=2100 vset=3200 ptype=0x1c psub=0x01 p=1 d=0",
            "SWEET REVID V751: ok=1 m=7 pm=2.0/2.0/51:01 pmi=2.0/2.0/51:01 pm8005=1.0/1.0/51:01 p=1 d=0/0/0",
            "SWEET BCL V752: ok=1 en=1 ptype=16 psub=03 sts=01/00 cfg=81 vbat=3900mv ibat=800ma vmin=3705mv imax=1600ma lmh=16:04/00 p=1 d=0/0",
            "SWEET TYPEC V753: ok=1 ptype=13 psub=02 rt=10 cc=cc1 mode=ufp_1p5a apsd=dcp usbin=in/1500ma st4=51 iclo=02 p=1 d=0/0",
            "SWEET FLASH V754: ok=1 ptype=24 psub=01 st=00/00/00 rt=00 mod=0 ch=off flt=ok state=idle ires=00 strb=0/0/0 p=1 d=0",
            "SWEET BATIF V755: ok=1 ptype=09 psub=02 rt=00 pres=present alrt=ok state=ok ship=0 ocp=1/4 lb=1/a fet=1 msrc=alg+thm malg=5 p=1 d=0",
            "SWEET DCIN V756: ok=1 dcin=26/05 rt=00 in=00/none icl=1500mA aicl=1 otg=26/02 rt=00 st=00/off cmd=0 ilim=500mA p=1 d=0/0",
        ]
        base = [
            (
                "SWEET PERIPH V740: dt_hap=1 hap=1 rgb=1 hall=1 tsens=1 cpufreq=1 pwr=1 rtc=1 vreg=1 pmicgpio=1 vadc=1 tempalarm=1 coincell=1 revid=1 bcl=1 typec=1 flash=1 batif=1 dcin=1"
                if l.startswith("SWEET PERIPH V740:")
                else l
            )
            for l in _base_v740_periph_lines(tok_r19)
        ]
        lines = base + _ux_turbo_lines() + v756_lines + _four_phase_return_lines(tok_r19)
        return _write_trial_dir(self.tmp / "gpu-v756-turbo-r1", tok_r19, lines)

    def test_51_v756_cli_flag_and_missing_dcin_fail(self) -> None:
        r19 = self._make_good_r19_v756()
        out_buf = io.StringIO()
        with redirect_stdout(out_buf):
            rc = suite.main(["--v756-gpu-dir", str(r19), "--require-v756-gpu", "--v756"])
        self.assertEqual(rc, 0)
        parsed = json.loads(out_buf.getvalue())
        self.assertEqual(parsed["verdict"], "PASS")
        self.assertEqual(parsed["summary"]["rounds_passed"], 1)

        r18_no_dcin = self._make_good_r18_v755()
        rep_miss = suite.verify_v740_live_suite(gpu_dir=r18_no_dcin, enable_v756=True)
        self.assertEqual(rep_miss["verdict"], "FAIL")
        self.assertTrue(any("SWEET DCIN V756" in msg for msg in rep_miss["regressions"]))

    def _make_good_r20_v757(self, extra_v757: list[str] | None = None) -> Path:
        tok_r20 = "162738495a6b7c8d"
        v757_lines = extra_v757 if extra_v757 is not None else [
            "SWEET FB: display off",
            "SWEET FB BL SYNC: off=1 rc=0 duty=0 sleeps=1 wakes=0 faults=0",
            "SWEET FB: display on",
            "SWEET FB BL SYNC: off=0 rc=0 duty=1024 sleeps=1 wakes=1 faults=0",
            "SWEET HALL V741: lid=1 trans=1 poll_ok=4 cfg=0x00000003 io=0x00000000",
            "SWEET TSENS V742: ok=1 v=20/20 cpu=46.1 gpu=41.8 max=48.9 hw=2.3/2.3 poll=1 inv=0 oob=0",
            "SWEET CPUFREQ V743: ok=1 v=2/2 pwr=1900MHz(L=99,d=1) perf=2457MHz(L=128,d=1) lock=3 poll=1 inv=0 oob=0",
            "SWEET PWRTELE V744: ok=1 m=7 pon=0x01/0x00/0x02 smb=05/00/00/01/00/20 u=08 fg=86%/4185mV/-320mA p=1",
            "SWEET PMICRTC V745: ok=1 m=3 rtc=2769138 en=1 drift=+0 stale=0 alm=1/0/2772738 p=1",
            "SWEET VREG V746: ok=1 m=7 ibb=1/1/5500 lab=1/1/5500 s10=1/1 s13=1/1 s1=1/1 p=1 d=0/0/0",
            "SWEET PMICGPIO V747: ok=1 m=3 g5=1/1/0 g6=1/1/0 g20=1/0/1 g21=1/0/0 i1=1/1/0 i5=1/0/1 p=1 d=0/0",
            "SWEET VADC V748: ok=1 m=3 v31=1/01/6000 tm34=1/01/5800 rr245=1/01/4200 p=1 d=0/0",
            "SWEET TEMPALARM V749: ok=1 m=7 pm=1/0/0/105 pmi=1/0/0/115 pm8005=1/0/0/125 p=1 d=0/0/0",
            "SWEET COINCELL V750: ok=1 en=1 rset=2100 vset=3200 ptype=0x1c psub=0x01 p=1 d=0",
            "SWEET REVID V751: ok=1 m=7 pm=2.0/2.0/51:01 pmi=2.0/2.0/51:01 pm8005=1.0/1.0/51:01 p=1 d=0/0/0",
            "SWEET BCL V752: ok=1 en=1 ptype=16 psub=03 sts=01/00 cfg=81 vbat=3900mv ibat=800ma vmin=3705mv imax=1600ma lmh=16:04/00 p=1 d=0/0",
            "SWEET TYPEC V753: ok=1 ptype=13 psub=02 rt=10 cc=cc1 mode=ufp_1p5a apsd=dcp usbin=in/1500ma st4=51 iclo=02 p=1 d=0/0",
            "SWEET FLASH V754: ok=1 ptype=24 psub=01 st=00/00/00 rt=00 mod=0 ch=off flt=ok state=idle ires=00 strb=0/0/0 p=1 d=0",
            "SWEET BATIF V755: ok=1 ptype=09 psub=02 rt=00 pres=present alrt=ok state=ok ship=0 ocp=1/4 lb=1/a fet=1 msrc=alg+thm malg=5 p=1 d=0",
            "SWEET DCIN V756: ok=1 dcin=26/05 rt=00 in=00/none icl=1500mA aicl=1 otg=26/02 rt=00 st=00/off cmd=0 ilim=500mA p=1 d=0/0",
            "SWEET CHGR V757: ok=1 ptype=26 psub=01 rt=02 st=02/fast temp=ok err=none en=1 fcc=1500mA fv=4380mV p=1 d=0",
        ]
        base = [
            (
                "SWEET PERIPH V740: dt_hap=1 hap=1 rgb=1 hall=1 tsens=1 cpufreq=1 pwr=1 rtc=1 vreg=1 pmicgpio=1 vadc=1 tempalarm=1 coincell=1 revid=1 bcl=1 typec=1 flash=1 batif=1 dcin=1 chgr=1"
                if l.startswith("SWEET PERIPH V740:")
                else l
            )
            for l in _base_v740_periph_lines(tok_r20)
        ]
        lines = base + _ux_turbo_lines() + v757_lines + _four_phase_return_lines(tok_r20)
        return _write_trial_dir(self.tmp / "gpu-v757-turbo-r1", tok_r20, lines)

    def test_52_v757_cli_flag_and_missing_chgr_fail(self) -> None:
        r20 = self._make_good_r20_v757()
        out_buf = io.StringIO()
        with redirect_stdout(out_buf):
            rc = suite.main(["--v757-gpu-dir", str(r20), "--require-v757-gpu", "--v757"])
        self.assertEqual(rc, 0)
        parsed = json.loads(out_buf.getvalue())
        self.assertEqual(parsed["verdict"], "PASS")
        self.assertEqual(parsed["summary"]["rounds_passed"], 1)

        r19_no_chgr = self._make_good_r19_v756()
        rep_miss = suite.verify_v740_live_suite(gpu_dir=r19_no_chgr, enable_v757=True)
        self.assertEqual(rep_miss["verdict"], "FAIL")
        self.assertTrue(any("SWEET CHGR V757" in msg for msg in rep_miss["regressions"]))

    def _make_good_r21_v758(self, extra_v758: list[str] | None = None) -> Path:
        tok_r21 = "2738495a6b7c8d9e"
        v758_lines = extra_v758 if extra_v758 is not None else [
            "SWEET FB: display off",
            "SWEET FB BL SYNC: off=1 rc=0 duty=0 sleeps=1 wakes=0 faults=0",
            "SWEET FB: display on",
            "SWEET FB BL SYNC: off=0 rc=0 duty=1024 sleeps=1 wakes=1 faults=0",
            "SWEET HALL V741: lid=1 trans=1 poll_ok=4 cfg=0x00000003 io=0x00000000",
            "SWEET TSENS V742: ok=1 v=20/20 cpu=46.1 gpu=41.8 max=48.9 hw=2.3/2.3 poll=1 inv=0 oob=0",
            "SWEET CPUFREQ V743: ok=1 v=2/2 pwr=1900MHz(L=99,d=1) perf=2457MHz(L=128,d=1) lock=3 poll=1 inv=0 oob=0",
            "SWEET PWRTELE V744: ok=1 m=7 pon=0x01/0x00/0x02 smb=05/00/00/01/00/20 u=08 fg=86%/4185mV/-320mA p=1",
            "SWEET PMICRTC V745: ok=1 m=3 rtc=2769138 en=1 drift=+0 stale=0 alm=1/0/2772738 p=1",
            "SWEET VREG V746: ok=1 m=7 ibb=1/1/5500 lab=1/1/5500 s10=1/1 s13=1/1 s1=1/1 p=1 d=0/0/0",
            "SWEET PMICGPIO V747: ok=1 m=3 g5=1/1/0 g6=1/1/0 g20=1/0/1 g21=1/0/0 i1=1/1/0 i5=1/0/1 p=1 d=0/0",
            "SWEET VADC V748: ok=1 m=3 v31=1/01/6000 tm34=1/01/5800 rr245=1/01/4200 p=1 d=0/0",
            "SWEET TEMPALARM V749: ok=1 m=7 pm=1/0/0/105 pmi=1/0/0/115 pm8005=1/0/0/125 p=1 d=0/0/0",
            "SWEET COINCELL V750: ok=1 en=1 rset=2100 vset=3200 ptype=0x1c psub=0x01 p=1 d=0",
            "SWEET REVID V751: ok=1 m=7 pm=2.0/2.0/51:01 pmi=2.0/2.0/51:01 pm8005=1.0/1.0/51:01 p=1 d=0/0/0",
            "SWEET BCL V752: ok=1 en=1 ptype=16 psub=03 sts=01/00 cfg=81 vbat=3900mv ibat=800ma vmin=3705mv imax=1600ma lmh=16:04/00 p=1 d=0/0",
            "SWEET TYPEC V753: ok=1 ptype=13 psub=02 rt=10 cc=cc1 mode=ufp_1p5a apsd=dcp usbin=in/1500ma st4=51 iclo=02 p=1 d=0/0",
            "SWEET FLASH V754: ok=1 ptype=24 psub=01 st=00/00/00 rt=00 mod=0 ch=off flt=ok state=idle ires=00 strb=0/0/0 p=1 d=0",
            "SWEET BATIF V755: ok=1 ptype=09 psub=02 rt=00 pres=present alrt=ok state=ok ship=0 ocp=1/4 lb=1/a fet=1 msrc=alg+thm malg=5 p=1 d=0",
            "SWEET DCIN V756: ok=1 dcin=26/05 rt=00 in=00/none icl=1500mA aicl=1 otg=26/02 rt=00 st=00/off cmd=0 ilim=500mA p=1 d=0/0",
            "SWEET CHGR V757: ok=1 ptype=26 psub=01 rt=02 st=02/fast temp=ok err=none en=1 fcc=1500mA fv=4380mV p=1 d=0",
            "SWEET RRADC V758: ok=1 ptype=1b psub=01 en=80 st=01 rt=00 uv=5000mV ui=1178mA die=254dC chg=381dC skin=251dC p=1 d=0",
        ]
        base = [
            (
                "SWEET PERIPH V740: dt_hap=1 hap=1 rgb=1 hall=1 tsens=1 cpufreq=1 pwr=1 rtc=1 vreg=1 pmicgpio=1 vadc=1 tempalarm=1 coincell=1 revid=1 bcl=1 typec=1 flash=1 batif=1 dcin=1 chgr=1 rradc=1"
                if l.startswith("SWEET PERIPH V740:")
                else l
            )
            for l in _base_v740_periph_lines(tok_r21)
        ]
        lines = base + _ux_turbo_lines() + v758_lines + _four_phase_return_lines(tok_r21)
        return _write_trial_dir(self.tmp / "gpu-v758-turbo-r1", tok_r21, lines)

    def test_53_v758_cli_flag_and_missing_rradc_fail(self) -> None:
        r21 = self._make_good_r21_v758()
        out_buf = io.StringIO()
        with redirect_stdout(out_buf):
            rc = suite.main(["--v758-gpu-dir", str(r21), "--require-v758-gpu", "--v758"])
        self.assertEqual(rc, 0)
        parsed = json.loads(out_buf.getvalue())
        self.assertEqual(parsed["verdict"], "PASS")
        self.assertEqual(parsed["summary"]["rounds_passed"], 1)

        r20_no_rradc = self._make_good_r20_v757()
        rep_miss = suite.verify_v740_live_suite(gpu_dir=r20_no_rradc, enable_v758=True)
        self.assertEqual(rep_miss["verdict"], "FAIL")
        self.assertTrue(any("SWEET RRADC V758" in msg for msg in rep_miss["regressions"]))

    def _make_good_r22_v759(self, extra_v759: list[str] | None = None) -> Path:
        tok_r22 = "38495a6b7c8d9eaf"
        v759_lines = extra_v759 if extra_v759 is not None else [
            "SWEET FB: display off",
            "SWEET FB BL SYNC: off=1 rc=0 duty=0 sleeps=1 wakes=0 faults=0",
            "SWEET FB: display on",
            "SWEET FB BL SYNC: off=0 rc=0 duty=1024 sleeps=1 wakes=1 faults=0",
            "SWEET HALL V741: lid=1 trans=1 poll_ok=4 cfg=0x00000003 io=0x00000000",
            "SWEET TSENS V742: ok=1 v=20/20 cpu=46.1 gpu=41.8 max=48.9 hw=2.3/2.3 poll=1 inv=0 oob=0",
            "SWEET CPUFREQ V743: ok=1 v=2/2 pwr=1900MHz(L=99,d=1) perf=2457MHz(L=128,d=1) lock=3 poll=1 inv=0 oob=0",
            "SWEET PWRTELE V744: ok=1 m=7 pon=0x01/0x00/0x02 smb=05/00/00/01/00/20 u=08 fg=86%/4185mV/-320mA p=1",
            "SWEET PMICRTC V745: ok=1 m=3 rtc=2769138 en=1 drift=+0 stale=0 alm=1/0/2772738 p=1",
            "SWEET VREG V746: ok=1 m=7 ibb=1/1/5500 lab=1/1/5500 s10=1/1 s13=1/1 s1=1/1 p=1 d=0/0/0",
            "SWEET PMICGPIO V747: ok=1 m=3 g5=1/1/0 g6=1/1/0 g20=1/0/1 g21=1/0/0 i1=1/1/0 i5=1/0/1 p=1 d=0/0",
            "SWEET VADC V748: ok=1 m=3 v31=1/01/6000 tm34=1/01/5800 rr245=1/01/4200 p=1 d=0/0",
            "SWEET TEMPALARM V749: ok=1 m=7 pm=1/0/0/105 pmi=1/0/0/115 pm8005=1/0/0/125 p=1 d=0/0/0",
            "SWEET COINCELL V750: ok=1 en=1 rset=2100 vset=3200 ptype=0x1c psub=0x01 p=1 d=0",
            "SWEET REVID V751: ok=1 m=7 pm=2.0/2.0/51:01 pmi=2.0/2.0/51:01 pm8005=1.0/1.0/51:01 p=1 d=0/0/0",
            "SWEET BCL V752: ok=1 en=1 ptype=16 psub=03 sts=01/00 cfg=81 vbat=3900mv ibat=800ma vmin=3705mv imax=1600ma lmh=16:04/00 p=1 d=0/0",
            "SWEET TYPEC V753: ok=1 ptype=13 psub=02 rt=10 cc=cc1 mode=ufp_1p5a apsd=dcp usbin=in/1500ma st4=51 iclo=02 p=1 d=0/0",
            "SWEET FLASH V754: ok=1 ptype=24 psub=01 st=00/00/00 rt=00 mod=0 ch=off flt=ok state=idle ires=00 strb=0/0/0 p=1 d=0",
            "SWEET BATIF V755: ok=1 ptype=09 psub=02 rt=00 pres=present alrt=ok state=ok ship=0 ocp=1/4 lb=1/a fet=1 msrc=alg+thm malg=5 p=1 d=0",
            "SWEET DCIN V756: ok=1 dcin=26/05 rt=00 in=00/none icl=1500mA aicl=1 otg=26/02 rt=00 st=00/off cmd=0 ilim=500mA p=1 d=0/0",
            "SWEET CHGR V757: ok=1 ptype=26 psub=01 rt=02 st=02/fast temp=ok err=none en=1 fcc=1500mA fv=4380mV p=1 d=0",
            "SWEET RRADC V758: ok=1 ptype=1b psub=01 en=80 st=01 rt=00 uv=5000mV ui=1178mA die=254dC chg=381dC skin=251dC p=1 d=0",
            "SWEET PON V759: ok=1 ptype=01 psub=04 rt=00 pon=10 warm=00 poff=02 flt=0000 off=80 keys=none p=1 d=0",
        ]
        base = [
            (
                "SWEET PERIPH V740: dt_hap=1 hap=1 rgb=1 hall=1 tsens=1 cpufreq=1 pwr=1 rtc=1 vreg=1 pmicgpio=1 vadc=1 tempalarm=1 coincell=1 revid=1 bcl=1 typec=1 flash=1 batif=1 dcin=1 chgr=1 rradc=1 pon=1"
                if l.startswith("SWEET PERIPH V740:")
                else l
            )
            for l in _base_v740_periph_lines(tok_r22)
        ]
        lines = base + _ux_turbo_lines() + v759_lines + _four_phase_return_lines(tok_r22)
        return _write_trial_dir(self.tmp / "gpu-v759-turbo-r1", tok_r22, lines)

    def test_54_v759_cli_flag_and_missing_pon_fail(self) -> None:
        r22 = self._make_good_r22_v759()
        out_buf = io.StringIO()
        with redirect_stdout(out_buf):
            rc = suite.main(["--v759-gpu-dir", str(r22), "--require-v759-gpu", "--v759"])
        self.assertEqual(rc, 0)
        parsed = json.loads(out_buf.getvalue())
        self.assertEqual(parsed["verdict"], "PASS")
        self.assertEqual(parsed["summary"]["rounds_passed"], 1)

        r21_no_pon = self._make_good_r21_v758()
        rep_miss = suite.verify_v740_live_suite(gpu_dir=r21_no_pon, enable_v759=True)
        self.assertEqual(rep_miss["verdict"], "FAIL")
        self.assertTrue(any("SWEET PON V759" in msg for msg in rep_miss["regressions"]))


    def _make_good_r23_v760(self, extra_v760: list[str] | None = None) -> Path:
        tok_r23 = "495a6b7c8d9eaf01"
        v760_lines = extra_v760 if extra_v760 is not None else [
            "SWEET FB: display off",
            "SWEET FB BL SYNC: off=1 rc=0 duty=0 sleeps=1 wakes=0 faults=0",
            "SWEET FB: display on",
            "SWEET FB BL SYNC: off=0 rc=0 duty=1024 sleeps=1 wakes=1 faults=0",
            "SWEET HALL V741: lid=1 trans=1 poll_ok=4 cfg=0x00000003 io=0x00000000",
            "SWEET TSENS V742: ok=1 v=20/20 cpu=46.1 gpu=41.8 max=48.9 hw=2.3/2.3 poll=1 inv=0 oob=0",
            "SWEET CPUFREQ V743: ok=1 v=2/2 pwr=1900MHz(L=99,d=1) perf=2457MHz(L=128,d=1) lock=3 poll=1 inv=0 oob=0",
            "SWEET PWRTELE V744: ok=1 m=7 pon=0x01/0x00/0x02 smb=05/00/00/01/00/20 u=08 fg=86%/4185mV/-320mA p=1",
            "SWEET PMICRTC V745: ok=1 m=3 rtc=2769138 en=1 drift=+0 stale=0 alm=1/0/2772738 p=1",
            "SWEET VREG V746: ok=1 m=7 ibb=1/1/5500 lab=1/1/5500 s10=1/1 s13=1/1 s1=1/1 p=1 d=0/0/0",
            "SWEET PMICGPIO V747: ok=1 m=3 g5=1/1/0 g6=1/1/0 g20=1/0/1 g21=1/0/0 i1=1/1/0 i5=1/0/1 p=1 d=0/0",
            "SWEET VADC V748: ok=1 m=3 v31=1/01/6000 tm34=1/01/5800 rr245=1/01/4200 p=1 d=0/0",
            "SWEET TEMPALARM V749: ok=1 m=7 pm=1/0/0/105 pmi=1/0/0/115 pm8005=1/0/0/125 p=1 d=0/0/0",
            "SWEET COINCELL V750: ok=1 en=1 rset=2100 vset=3200 ptype=0x1c psub=0x01 p=1 d=0",
            "SWEET REVID V751: ok=1 m=7 pm=2.0/2.0/51:01 pmi=2.0/2.0/51:01 pm8005=1.0/1.0/51:01 p=1 d=0/0/0",
            "SWEET BCL V752: ok=1 en=1 ptype=16 psub=03 sts=01/00 cfg=81 vbat=3900mv ibat=800ma vmin=3705mv imax=1600ma lmh=16:04/00 p=1 d=0/0",
            "SWEET TYPEC V753: ok=1 ptype=13 psub=02 rt=10 cc=cc1 mode=ufp_1p5a apsd=dcp usbin=in/1500ma st4=51 iclo=02 p=1 d=0/0",
            "SWEET FLASH V754: ok=1 ptype=24 psub=01 st=00/00/00 rt=00 mod=0 ch=off flt=ok state=idle ires=00 strb=0/0/0 p=1 d=0",
            "SWEET BATIF V755: ok=1 ptype=09 psub=02 rt=00 pres=present alrt=ok state=ok ship=0 ocp=1/4 lb=1/a fet=1 msrc=alg+thm malg=5 p=1 d=0",
            "SWEET DCIN V756: ok=1 dcin=26/05 rt=00 in=00/none icl=1500mA aicl=1 otg=26/02 rt=00 st=00/off cmd=0 ilim=500mA p=1 d=0/0",
            "SWEET CHGR V757: ok=1 ptype=26 psub=01 rt=02 st=02/fast temp=ok err=none en=1 fcc=1500mA fv=4380mV p=1 d=0",
            "SWEET RRADC V758: ok=1 ptype=1b psub=01 en=80 st=01 rt=00 uv=5000mV ui=1178mA die=254dC chg=381dC skin=251dC p=1 d=0",
            "SWEET PON V759: ok=1 ptype=01 psub=04 rt=00 pon=10 warm=00 poff=02 flt=0000 off=80 keys=none p=1 d=0",
            "SWEET PDPHY V760: ok=1 ptype=28 psub=01 rt=00 en=0 cfg=02 role=snk/ufp rev=3.0 ff=21 rx=00/0 bist=00 p=1 d=0",
        ]
        base = [
            (
                "SWEET PERIPH V740: dt_hap=1 hap=1 rgb=1 hall=1 tsens=1 cpufreq=1 pwr=1 rtc=1 vreg=1 pmicgpio=1 vadc=1 tempalarm=1 coincell=1 revid=1 bcl=1 typec=1 flash=1 batif=1 dcin=1 chgr=1 rradc=1 pon=1 pdphy=1"
                if l.startswith("SWEET PERIPH V740:")
                else l
            )
            for l in _base_v740_periph_lines(tok_r23)
        ]
        lines = base + _ux_turbo_lines() + v760_lines + _four_phase_return_lines(tok_r23)
        return _write_trial_dir(self.tmp / "gpu-v760-turbo-r1", tok_r23, lines)

    def test_55_v760_cli_flag_and_missing_pdphy_fail(self) -> None:
        r23 = self._make_good_r23_v760()
        out_buf = io.StringIO()
        with redirect_stdout(out_buf):
            rc = suite.main(["--v760-gpu-dir", str(r23), "--require-v760-gpu", "--v760"])
        self.assertEqual(rc, 0)
        parsed = json.loads(out_buf.getvalue())
        self.assertEqual(parsed["verdict"], "PASS")
        self.assertEqual(parsed["summary"]["rounds_passed"], 1)

        r22_no_pdphy = self._make_good_r22_v759()
        rep_miss = suite.verify_v740_live_suite(gpu_dir=r22_no_pdphy, enable_v760=True)
        self.assertEqual(rep_miss["verdict"], "FAIL")
        self.assertTrue(any("SWEET PDPHY V760" in msg for msg in rep_miss["regressions"]))


    def _make_good_r24_v761(self, extra_v761: list[str] | None = None) -> Path:
        tok_r24 = "5a6b7c8d9eaf0112"
        v761_lines = extra_v761 if extra_v761 is not None else [
            "SWEET FB: display off",
            "SWEET FB BL SYNC: off=1 rc=0 duty=0 sleeps=1 wakes=0 faults=0",
            "SWEET FB: display on",
            "SWEET FB BL SYNC: off=0 rc=0 duty=1024 sleeps=1 wakes=1 faults=0",
            "SWEET HALL V741: lid=1 trans=1 poll_ok=4 cfg=0x00000003 io=0x00000000",
            "SWEET TSENS V742: ok=1 v=20/20 cpu=46.1 gpu=41.8 max=48.9 hw=2.3/2.3 poll=1 inv=0 oob=0",
            "SWEET CPUFREQ V743: ok=1 v=2/2 pwr=1900MHz(L=99,d=1) perf=2457MHz(L=128,d=1) lock=3 poll=1 inv=0 oob=0",
            "SWEET PWRTELE V744: ok=1 m=7 pon=0x01/0x00/0x02 smb=05/00/00/01/00/20 u=08 fg=86%/4185mV/-320mA p=1",
            "SWEET PMICRTC V745: ok=1 m=3 rtc=2769138 en=1 drift=+0 stale=0 alm=1/0/2772738 p=1",
            "SWEET VREG V746: ok=1 m=7 ibb=1/1/5500 lab=1/1/5500 s10=1/1 s13=1/1 s1=1/1 p=1 d=0/0/0",
            "SWEET PMICGPIO V747: ok=1 m=3 g5=1/1/0 g6=1/1/0 g20=1/0/1 g21=1/0/0 i1=1/1/0 i5=1/0/1 p=1 d=0/0",
            "SWEET VADC V748: ok=1 m=3 v31=1/01/6000 tm34=1/01/5800 rr245=1/01/4200 p=1 d=0/0",
            "SWEET TEMPALARM V749: ok=1 m=7 pm=1/0/0/105 pmi=1/0/0/115 pm8005=1/0/0/125 p=1 d=0/0/0",
            "SWEET COINCELL V750: ok=1 en=1 rset=2100 vset=3200 ptype=0x1c psub=0x01 p=1 d=0",
            "SWEET REVID V751: ok=1 m=7 pm=2.0/2.0/51:01 pmi=2.0/2.0/51:01 pm8005=1.0/1.0/51:01 p=1 d=0/0/0",
            "SWEET BCL V752: ok=1 en=1 ptype=16 psub=03 sts=01/00 cfg=81 vbat=3900mv ibat=800ma vmin=3705mv imax=1600ma lmh=16:04/00 p=1 d=0/0",
            "SWEET TYPEC V753: ok=1 ptype=13 psub=02 rt=10 cc=cc1 mode=ufp_1p5a apsd=dcp usbin=in/1500ma st4=51 iclo=02 p=1 d=0/0",
            "SWEET FLASH V754: ok=1 ptype=24 psub=01 st=00/00/00 rt=00 mod=0 ch=off flt=ok state=idle ires=00 strb=0/0/0 p=1 d=0",
            "SWEET BATIF V755: ok=1 ptype=09 psub=02 rt=00 pres=present alrt=ok state=ok ship=0 ocp=1/4 lb=1/a fet=1 msrc=alg+thm malg=5 p=1 d=0",
            "SWEET DCIN V756: ok=1 dcin=26/05 rt=00 in=00/none icl=1500mA aicl=1 otg=26/02 rt=00 st=00/off cmd=0 ilim=500mA p=1 d=0/0",
            "SWEET CHGR V757: ok=1 ptype=26 psub=01 rt=02 st=02/fast temp=ok err=none en=1 fcc=1500mA fv=4380mV p=1 d=0",
            "SWEET RRADC V758: ok=1 ptype=1b psub=01 en=80 st=01 rt=00 uv=5000mV ui=1178mA die=254dC chg=381dC skin=251dC p=1 d=0",
            "SWEET PON V759: ok=1 ptype=01 psub=04 rt=00 pon=10 warm=00 poff=02 flt=0000 off=80 keys=none p=1 d=0",
            "SWEET PDPHY V760: ok=1 ptype=28 psub=01 rt=00 en=0 cfg=02 role=snk/ufp rev=3.0 ff=21 rx=00/0 bist=00 p=1 d=0",
            "SWEET WLED V761: ok=1 ctrl=1a/01 sink=1b/01 en=1 flt=00 rt=00 ovp=1 ilim=4 fsw=11 cs=30 b0=2048 b1=2048 p=1 d=0",
        ]
        base = [
            (
                "SWEET PERIPH V740: dt_hap=1 hap=1 rgb=1 hall=1 tsens=1 cpufreq=1 pwr=1 rtc=1 vreg=1 pmicgpio=1 vadc=1 tempalarm=1 coincell=1 revid=1 bcl=1 typec=1 flash=1 batif=1 dcin=1 chgr=1 rradc=1 pon=1 pdphy=1 wled=1"
                if l.startswith("SWEET PERIPH V740:")
                else l
            )
            for l in _base_v740_periph_lines(tok_r24)
        ]
        lines = base + _ux_turbo_lines() + v761_lines + _four_phase_return_lines(tok_r24)
        return _write_trial_dir(self.tmp / "gpu-v761-turbo-r1", tok_r24, lines)

    def test_56_v761_cli_flag_and_missing_wled_fail(self) -> None:
        r24 = self._make_good_r24_v761()
        out_buf = io.StringIO()
        with redirect_stdout(out_buf):
            rc = suite.main(["--v761-gpu-dir", str(r24), "--require-v761-gpu", "--v761"])
        self.assertEqual(rc, 0)
        parsed = json.loads(out_buf.getvalue())
        self.assertEqual(parsed["verdict"], "PASS")
        self.assertEqual(parsed["summary"]["rounds_passed"], 1)

        r23_no_wled = self._make_good_r23_v760()
        rep_miss = suite.verify_v740_live_suite(gpu_dir=r23_no_wled, enable_v761=True)
        self.assertEqual(rep_miss["verdict"], "FAIL")
        self.assertTrue(any("SWEET WLED V761" in msg for msg in rep_miss["regressions"]))


    def _make_good_r25_v762(self, extra_v762: list[str] | None = None) -> Path:
        tok_r25 = "6b7c8d9eaf011223"
        v762_lines = extra_v762 if extra_v762 is not None else [
            "SWEET FB: display off",
            "SWEET FB BL SYNC: off=1 rc=0 duty=0 sleeps=1 wakes=0 faults=0",
            "SWEET FB: display on",
            "SWEET FB BL SYNC: off=0 rc=0 duty=1024 sleeps=1 wakes=1 faults=0",
            "SWEET HALL V741: lid=1 trans=1 poll_ok=4 cfg=0x00000003 io=0x00000000",
            "SWEET TSENS V742: ok=1 v=20/20 cpu=46.1 gpu=41.8 max=48.9 hw=2.3/2.3 poll=1 inv=0 oob=0",
            "SWEET CPUFREQ V743: ok=1 v=2/2 pwr=1900MHz(L=99,d=1) perf=2457MHz(L=128,d=1) lock=3 poll=1 inv=0 oob=0",
            "SWEET PWRTELE V744: ok=1 m=7 pon=0x01/0x00/0x02 smb=05/00/00/01/00/20 u=08 fg=86%/4185mV/-320mA p=1",
            "SWEET PMICRTC V745: ok=1 m=3 rtc=2769138 en=1 drift=+0 stale=0 alm=1/0/2772738 p=1",
            "SWEET VREG V746: ok=1 m=7 ibb=1/1/5500 lab=1/1/5500 s10=1/1 s13=1/1 s1=1/1 p=1 d=0/0/0",
            "SWEET PMICGPIO V747: ok=1 m=3 g5=1/1/0 g6=1/1/0 g20=1/0/1 g21=1/0/0 i1=1/1/0 i5=1/0/1 p=1 d=0/0",
            "SWEET VADC V748: ok=1 m=3 v31=1/01/6000 tm34=1/01/5800 rr245=1/01/4200 p=1 d=0/0",
            "SWEET TEMPALARM V749: ok=1 m=7 pm=1/0/0/105 pmi=1/0/0/115 pm8005=1/0/0/125 p=1 d=0/0/0",
            "SWEET COINCELL V750: ok=1 en=1 rset=2100 vset=3200 ptype=0x1c psub=0x01 p=1 d=0",
            "SWEET REVID V751: ok=1 m=7 pm=2.0/2.0/51:01 pmi=2.0/2.0/51:01 pm8005=1.0/1.0/51:01 p=1 d=0/0/0",
            "SWEET BCL V752: ok=1 en=1 ptype=16 psub=03 sts=01/00 cfg=81 vbat=3900mv ibat=800ma vmin=3705mv imax=1600ma lmh=16:04/00 p=1 d=0/0",
            "SWEET TYPEC V753: ok=1 ptype=13 psub=02 rt=10 cc=cc1 mode=ufp_1p5a apsd=dcp usbin=in/1500ma st4=51 iclo=02 p=1 d=0/0",
            "SWEET FLASH V754: ok=1 ptype=24 psub=01 st=00/00/00 rt=00 mod=0 ch=off flt=ok state=idle ires=00 strb=0/0/0 p=1 d=0",
            "SWEET BATIF V755: ok=1 ptype=09 psub=02 rt=00 pres=present alrt=ok state=ok ship=0 ocp=1/4 lb=1/a fet=1 msrc=alg+thm malg=5 p=1 d=0",
            "SWEET DCIN V756: ok=1 dcin=26/05 rt=00 in=00/none icl=1500mA aicl=1 otg=26/02 rt=00 st=00/off cmd=0 ilim=500mA p=1 d=0/0",
            "SWEET CHGR V757: ok=1 ptype=26 psub=01 rt=02 st=02/fast temp=ok err=none en=1 fcc=1500mA fv=4380mV p=1 d=0",
            "SWEET RRADC V758: ok=1 ptype=1b psub=01 en=80 st=01 rt=00 uv=5000mV ui=1178mA die=254dC chg=381dC skin=251dC p=1 d=0",
            "SWEET PON V759: ok=1 ptype=01 psub=04 rt=00 pon=10 warm=00 poff=02 flt=0000 off=80 keys=none p=1 d=0",
            "SWEET PDPHY V760: ok=1 ptype=28 psub=01 rt=00 en=0 cfg=02 role=snk/ufp rev=3.0 ff=21 rx=00/0 bist=00 p=1 d=0",
            "SWEET WLED V761: ok=1 ctrl=1a/01 sink=1b/01 en=1 flt=00 rt=00 ovp=1 ilim=4 fsw=11 cs=30 b0=2048 b1=2048 p=1 d=0",
            "SWEET LPG V762: ok=1 id=05/02 en=0 src=7 c3=05/00/24/0 c4=05/00/24/0 c5=05/00/24/0 p=1 d=0",
        ]
        base = [
            (
                "SWEET PERIPH V740: dt_hap=1 hap=1 rgb=1 hall=1 tsens=1 cpufreq=1 pwr=1 rtc=1 vreg=1 pmicgpio=1 vadc=1 tempalarm=1 coincell=1 revid=1 bcl=1 typec=1 flash=1 batif=1 dcin=1 chgr=1 rradc=1 pon=1 pdphy=1 wled=1 lpg=1"
                if l.startswith("SWEET PERIPH V740:")
                else l
            )
            for l in _base_v740_periph_lines(tok_r25)
        ]
        lines = base + _ux_turbo_lines() + v762_lines + _four_phase_return_lines(tok_r25)
        return _write_trial_dir(self.tmp / "gpu-v762-turbo-r1", tok_r25, lines)

    def test_57_v762_cli_flag_and_missing_lpg_fail(self) -> None:
        r25 = self._make_good_r25_v762()
        out_buf = io.StringIO()
        with redirect_stdout(out_buf):
            rc = suite.main(["--v762-gpu-dir", str(r25), "--require-v762-gpu", "--v762"])
        self.assertEqual(rc, 0)
        parsed = json.loads(out_buf.getvalue())
        self.assertEqual(parsed["verdict"], "PASS")
        self.assertEqual(parsed["summary"]["rounds_passed"], 1)

        r24_no_lpg = self._make_good_r24_v761()
        rep_miss = suite.verify_v740_live_suite(gpu_dir=r24_no_lpg, enable_v762=True)
        self.assertEqual(rep_miss["verdict"], "FAIL")
        self.assertTrue(any("SWEET LPG V762" in msg for msg in rep_miss["regressions"]))


    def _make_good_r26_v763(self, extra_v763: list[str] | None = None) -> Path:
        tok_r26 = "7c8d9eaf01122334"
        v763_lines = extra_v763 if extra_v763 is not None else [
            "SWEET FB: display off",
            "SWEET FB BL SYNC: off=1 rc=0 duty=0 sleeps=1 wakes=0 faults=0",
            "SWEET FB: display on",
            "SWEET FB BL SYNC: off=0 rc=0 duty=1024 sleeps=1 wakes=1 faults=0",
            "SWEET HALL V741: lid=1 trans=1 poll_ok=4 cfg=0x00000003 io=0x00000000",
            "SWEET TSENS V742: ok=1 v=20/20 cpu=46.1 gpu=41.8 max=48.9 hw=2.3/2.3 poll=1 inv=0 oob=0",
            "SWEET CPUFREQ V743: ok=1 v=2/2 pwr=1900MHz(L=99,d=1) perf=2457MHz(L=128,d=1) lock=3 poll=1 inv=0 oob=0",
            "SWEET PWRTELE V744: ok=1 m=7 pon=0x01/0x00/0x02 smb=05/00/00/01/00/20 u=08 fg=86%/4185mV/-320mA p=1",
            "SWEET PMICRTC V745: ok=1 m=3 rtc=2769138 en=1 drift=+0 stale=0 alm=1/0/2772738 p=1",
            "SWEET VREG V746: ok=1 m=7 ibb=1/1/5500 lab=1/1/5500 s10=1/1 s13=1/1 s1=1/1 p=1 d=0/0/0",
            "SWEET PMICGPIO V747: ok=1 m=3 g5=1/1/0 g6=1/1/0 g20=1/0/1 g21=1/0/0 i1=1/1/0 i5=1/0/1 p=1 d=0/0",
            "SWEET VADC V748: ok=1 m=3 v31=1/01/6000 tm34=1/01/5800 rr245=1/01/4200 p=1 d=0/0",
            "SWEET TEMPALARM V749: ok=1 m=7 pm=1/0/0/105 pmi=1/0/0/115 pm8005=1/0/0/125 p=1 d=0/0/0",
            "SWEET COINCELL V750: ok=1 en=1 rset=2100 vset=3200 ptype=0x1c psub=0x01 p=1 d=0",
            "SWEET REVID V751: ok=1 m=7 pm=2.0/2.0/51:01 pmi=2.0/2.0/51:01 pm8005=1.0/1.0/51:01 p=1 d=0/0/0",
            "SWEET BCL V752: ok=1 en=1 ptype=16 psub=03 sts=01/00 cfg=81 vbat=3900mv ibat=800ma vmin=3705mv imax=1600ma lmh=16:04/00 p=1 d=0",
            "SWEET TYPEC V753: ok=1 ptype=13 psub=02 rt=10 cc=cc1 mode=ufp_1p5a apsd=dcp usbin=in/1500ma st4=51 iclo=02 p=1 d=0/0",
            "SWEET FLASH V754: ok=1 ptype=24 psub=01 st=00/00/00 rt=00 mod=0 ch=off flt=ok state=idle ires=00 strb=0/0/0 p=1 d=0",
            "SWEET BATIF V755: ok=1 ptype=09 psub=02 rt=00 pres=present alrt=ok state=ok ship=0 ocp=1/4 lb=1/a fet=1 msrc=alg+thm malg=5 p=1 d=0",
            "SWEET DCIN V756: ok=1 dcin=26/05 rt=00 in=00/none icl=1500mA aicl=1 otg=26/02 rt=00 st=00/off cmd=0 ilim=500mA p=1 d=0/0",
            "SWEET CHGR V757: ok=1 ptype=26 psub=01 rt=02 st=02/fast temp=ok err=none en=1 fcc=1500mA fv=4380mV p=1 d=0",
            "SWEET RRADC V758: ok=1 ptype=1b psub=01 en=80 st=01 rt=00 uv=5000mV ui=1178mA die=254dC chg=381dC skin=251dC p=1 d=0",
            "SWEET PON V759: ok=1 ptype=01 psub=04 rt=00 pon=10 warm=00 poff=02 flt=0000 off=80 keys=none p=1 d=0",
            "SWEET PDPHY V760: ok=1 ptype=28 psub=01 rt=00 en=0 cfg=02 role=snk/ufp rev=3.0 ff=21 rx=00/0 bist=00 p=1 d=0",
            "SWEET WLED V761: ok=1 ctrl=1a/01 sink=1b/01 en=1 flt=00 rt=00 ovp=1 ilim=4 fsw=11 cs=30 b0=2048 b1=2048 p=1 d=0",
            "SWEET LPG V762: ok=1 id=05/02 en=0 src=7 c3=05/00/24/0 c4=05/00/24/0 c5=05/00/24/0 p=1 d=0",
            "SWEET QNOVO V763: ok=1 id=26/01 rev=1.0 en=0 pt=00 ptt=0 err=00/00 rt=00 pe=00/00 p=1 d=0",
        ]
        base = [
            (
                "SWEET PERIPH V740: dt_hap=1 hap=1 rgb=1 hall=1 tsens=1 cpufreq=1 pwr=1 rtc=1 vreg=1 pmicgpio=1 vadc=1 tempalarm=1 coincell=1 revid=1 bcl=1 typec=1 flash=1 batif=1 dcin=1 chgr=1 rradc=1 pon=1 pdphy=1 wled=1 lpg=1 qnovo=1"
                if l.startswith("SWEET PERIPH V740:")
                else l
            )
            for l in _base_v740_periph_lines(tok_r26)
        ]
        lines = base + _ux_turbo_lines() + v763_lines + _four_phase_return_lines(tok_r26)
        return _write_trial_dir(self.tmp / "gpu-v763-turbo-r1", tok_r26, lines)

    def test_58_v763_cli_flag_and_missing_qnovo_fail(self) -> None:
        r26 = self._make_good_r26_v763()
        out_buf = io.StringIO()
        with redirect_stdout(out_buf):
            rc = suite.main(["--v763-gpu-dir", str(r26), "--require-v763-gpu", "--v763"])
        self.assertEqual(rc, 0)
        parsed = json.loads(out_buf.getvalue())
        self.assertEqual(parsed["verdict"], "PASS")
        self.assertEqual(parsed["summary"]["rounds_passed"], 1)

        r25_no_qnovo = self._make_good_r25_v762()
        rep_miss = suite.verify_v740_live_suite(gpu_dir=r25_no_qnovo, enable_v763=True)
        self.assertEqual(rep_miss["verdict"], "FAIL")
        self.assertTrue(any("SWEET QNOVO V763" in msg for msg in rep_miss["regressions"]))

    def _make_good_r27_v764(self, extra_v764: list[str] | None = None) -> Path:
        tok_r27 = "8d9eaf0112233445"
        v764_lines = extra_v764 if extra_v764 is not None else [
            "SWEET FB: display off",
            "SWEET FB BL SYNC: off=1 rc=0 duty=0 sleeps=1 wakes=0 faults=0",
            "SWEET FB: display on",
            "SWEET FB BL SYNC: off=0 rc=0 duty=1024 sleeps=1 wakes=1 faults=0",
            "SWEET HALL V741: lid=1 trans=1 poll_ok=4 cfg=0x00000003 io=0x00000000",
            "SWEET TSENS V742: ok=1 v=20/20 cpu=46.1 gpu=41.8 max=48.9 hw=2.3/2.3 poll=1 inv=0 oob=0",
            "SWEET CPUFREQ V743: ok=1 v=2/2 pwr=1900MHz(L=99,d=1) perf=2457MHz(L=128,d=1) lock=3 poll=1 inv=0 oob=0",
            "SWEET PWRTELE V744: ok=1 m=7 pon=0x01/0x00/0x02 smb=05/00/00/01/00/20 u=08 fg=86%/4185mV/-320mA p=1",
            "SWEET PMICRTC V745: ok=1 m=3 rtc=2769138 en=1 drift=+0 stale=0 alm=1/0/2772738 p=1",
            "SWEET VREG V746: ok=1 m=7 ibb=1/1/5500 lab=1/1/5500 s10=1/1 s13=1/1 s1=1/1 p=1 d=0/0/0",
            "SWEET PMICGPIO V747: ok=1 m=3 g5=1/1/0 g6=1/1/0 g20=1/0/1 g21=1/0/0 i1=1/1/0 i5=1/0/1 p=1 d=0/0",
            "SWEET VADC V748: ok=1 m=3 v31=1/01/6000 tm34=1/01/5800 rr245=1/01/4200 p=1 d=0/0",
            "SWEET TEMPALARM V749: ok=1 m=7 pm=1/0/0/105 pmi=1/0/0/115 pm8005=1/0/0/125 p=1 d=0/0/0",
            "SWEET COINCELL V750: ok=1 en=1 rset=2100 vset=3200 ptype=0x1c psub=0x01 p=1 d=0",
            "SWEET REVID V751: ok=1 m=7 pm=2.0/2.0/51:01 pmi=2.0/2.0/51:01 pm8005=1.0/1.0/51:01 p=1 d=0/0/0",
            "SWEET BCL V752: ok=1 en=1 ptype=16 psub=03 sts=01/00 cfg=81 vbat=3900mv ibat=800ma vmin=3705mv imax=1600ma lmh=16:04/00 p=1 d=0",
            "SWEET TYPEC V753: ok=1 ptype=13 psub=02 rt=10 cc=cc1 mode=ufp_1p5a apsd=dcp usbin=in/1500ma st4=51 iclo=02 p=1 d=0/0",
            "SWEET FLASH V754: ok=1 ptype=24 psub=01 st=00/00/00 rt=00 mod=0 ch=off flt=ok state=idle ires=00 strb=0/0/0 p=1 d=0",
            "SWEET BATIF V755: ok=1 ptype=09 psub=02 rt=00 pres=present alrt=ok state=ok ship=0 ocp=1/4 lb=1/a fet=1 msrc=alg+thm malg=5 p=1 d=0",
            "SWEET DCIN V756: ok=1 dcin=26/05 rt=00 in=00/none icl=1500mA aicl=1 otg=26/02 rt=00 st=00/off cmd=0 ilim=500mA p=1 d=0/0",
            "SWEET CHGR V757: ok=1 ptype=26 psub=01 rt=02 st=02/fast temp=ok err=none en=1 fcc=1500mA fv=4380mV p=1 d=0",
            "SWEET RRADC V758: ok=1 ptype=1b psub=01 en=80 st=01 rt=00 uv=5000mV ui=1178mA die=254dC chg=381dC skin=251dC p=1 d=0",
            "SWEET PON V759: ok=1 ptype=01 psub=04 rt=00 pon=10 warm=00 poff=02 flt=0000 off=80 keys=none p=1 d=0",
            "SWEET PDPHY V760: ok=1 ptype=28 psub=01 rt=00 en=0 cfg=02 role=snk/ufp rev=3.0 ff=21 rx=00/0 bist=00 p=1 d=0",
            "SWEET WLED V761: ok=1 ctrl=1a/01 sink=1b/01 en=1 flt=00 rt=00 ovp=1 ilim=4 fsw=11 cs=30 b0=2048 b1=2048 p=1 d=0",
            "SWEET LPG V762: ok=1 id=05/02 en=0 src=7 c3=05/00/24/0 c4=05/00/24/0 c5=05/00/24/0 p=1 d=0",
            "SWEET QNOVO V763: ok=1 id=26/01 rev=1.0 en=0 pt=00 ptt=0 err=00/00 rt=00 pe=00/00 p=1 d=0",
            "SWEET MISC V764: ok=1 id=0a/09 dig=2.1 ana=1.0 rt=00 p=1 d=0",
        ]
        base = [
            (
                "SWEET PERIPH V740: dt_hap=1 hap=1 rgb=1 hall=1 tsens=1 cpufreq=1 pwr=1 rtc=1 vreg=1 pmicgpio=1 vadc=1 tempalarm=1 coincell=1 revid=1 bcl=1 typec=1 flash=1 batif=1 dcin=1 chgr=1 rradc=1 pon=1 pdphy=1 wled=1 lpg=1 qnovo=1 misc=1"
                if l.startswith("SWEET PERIPH V740:")
                else l
            )
            for l in _base_v740_periph_lines(tok_r27)
        ]
        lines = base + _ux_turbo_lines() + v764_lines + _four_phase_return_lines(tok_r27)
        return _write_trial_dir(self.tmp / "gpu-v764-turbo-r1", tok_r27, lines)

    def test_59_v764_cli_flag_and_missing_misc_fail(self) -> None:
        r27 = self._make_good_r27_v764()
        out_buf = io.StringIO()
        with redirect_stdout(out_buf):
            rc = suite.main(["--v764-gpu-dir", str(r27), "--require-v764-gpu", "--v764"])
        self.assertEqual(rc, 0)
        parsed = json.loads(out_buf.getvalue())
        self.assertEqual(parsed["verdict"], "PASS")
        self.assertEqual(parsed["summary"]["rounds_passed"], 1)

        r26_no_misc = self._make_good_r26_v763()
        rep_miss = suite.verify_v740_live_suite(gpu_dir=r26_no_misc, enable_v764=True)
        self.assertEqual(rep_miss["verdict"], "FAIL")
        self.assertTrue(any("SWEET MISC V764" in msg for msg in rep_miss["regressions"]))


    def _make_good_r28_v765(self, extra_v765: list[str] | None = None) -> Path:
        tok_r28 = "9eaf011223344556"
        v765_lines = extra_v765 if extra_v765 is not None else [
            "SWEET FB: display off",
            "SWEET FB BL SYNC: off=1 rc=0 duty=0 sleeps=1 wakes=0 faults=0",
            "SWEET FB: display on",
            "SWEET FB BL SYNC: off=0 rc=0 duty=1024 sleeps=1 wakes=1 faults=0",
            "SWEET HALL V741: lid=1 trans=1 poll_ok=4 cfg=0x00000003 io=0x00000000",
            "SWEET TSENS V742: ok=1 v=20/20 cpu=46.1 gpu=41.8 max=48.9 hw=2.3/2.3 poll=1 inv=0 oob=0",
            "SWEET CPUFREQ V743: ok=1 v=2/2 pwr=1900MHz(L=99,d=1) perf=2457MHz(L=128,d=1) lock=3 poll=1 inv=0 oob=0",
            "SWEET PWRTELE V744: ok=1 m=7 pon=0x01/0x00/0x02 smb=05/00/00/01/00/20 u=08 fg=86%/4185mV/-320mA p=1",
            "SWEET PMICRTC V745: ok=1 m=3 rtc=2769138 en=1 drift=+0 stale=0 alm=1/0/2772738 p=1",
            "SWEET VREG V746: ok=1 m=7 ibb=1/1/5500 lab=1/1/5500 s10=1/1 s13=1/1 s1=1/1 p=1 d=0/0/0",
            "SWEET PMICGPIO V747: ok=1 m=3 g5=1/1/0 g6=1/1/0 g20=1/0/1 g21=1/0/0 i1=1/1/0 i5=1/0/1 p=1 d=0/0",
            "SWEET VADC V748: ok=1 m=3 v31=1/01/6000 tm34=1/01/5800 rr245=1/01/4200 p=1 d=0/0",
            "SWEET TEMPALARM V749: ok=1 m=7 pm=1/0/0/105 pmi=1/0/0/115 pm8005=1/0/0/125 p=1 d=0/0/0",
            "SWEET COINCELL V750: ok=1 en=1 rset=2100 vset=3200 ptype=0x1c psub=0x01 p=1 d=0",
            "SWEET REVID V751: ok=1 m=7 pm=2.0/2.0/51:01 pmi=2.0/2.0/51:01 pm8005=1.0/1.0/51:01 p=1 d=0/0/0",
            "SWEET BCL V752: ok=1 en=1 ptype=16 psub=03 sts=01/00 cfg=81 vbat=3900mv ibat=800ma vmin=3705mv imax=1600ma lmh=16:04/00 p=1 d=0",
            "SWEET TYPEC V753: ok=1 ptype=13 psub=02 rt=10 cc=cc1 mode=ufp_1p5a apsd=dcp usbin=in/1500ma st4=51 iclo=02 p=1 d=0/0",
            "SWEET FLASH V754: ok=1 ptype=24 psub=01 st=00/00/00 rt=00 mod=0 ch=off flt=ok state=idle ires=00 strb=0/0/0 p=1 d=0",
            "SWEET BATIF V755: ok=1 ptype=09 psub=02 rt=00 pres=present alrt=ok state=ok ship=0 ocp=1/4 lb=1/a fet=1 msrc=alg+thm malg=5 p=1 d=0",
            "SWEET DCIN V756: ok=1 dcin=26/05 rt=00 in=00/none icl=1500mA aicl=1 otg=26/02 rt=00 st=00/off cmd=0 ilim=500mA p=1 d=0/0",
            "SWEET CHGR V757: ok=1 ptype=26 psub=01 rt=02 st=02/fast temp=ok err=none en=1 fcc=1500mA fv=4380mV p=1 d=0",
            "SWEET RRADC V758: ok=1 ptype=1b psub=01 en=80 st=01 rt=00 uv=5000mV ui=1178mA die=254dC chg=381dC skin=251dC p=1 d=0",
            "SWEET PON V759: ok=1 ptype=01 psub=04 rt=00 pon=10 warm=00 poff=02 flt=0000 off=80 keys=none p=1 d=0",
            "SWEET PDPHY V760: ok=1 ptype=28 psub=01 rt=00 en=0 cfg=02 role=snk/ufp rev=3.0 ff=21 rx=00/0 bist=00 p=1 d=0",
            "SWEET WLED V761: ok=1 ctrl=1a/01 sink=1b/01 en=1 flt=00 rt=00 ovp=1 ilim=4 fsw=11 cs=30 b0=2048 b1=2048 p=1 d=0",
            "SWEET LPG V762: ok=1 id=05/02 en=0 src=7 c3=05/00/24/0 c4=05/00/24/0 c5=05/00/24/0 p=1 d=0",
            "SWEET QNOVO V763: ok=1 id=26/01 rev=1.0 en=0 pt=00 ptt=0 err=00/00 rt=00 pe=00/00 p=1 d=0",
            "SWEET MISC V764: ok=1 id=0a/09 dig=2.1 ana=1.0 rt=00 p=1 d=0",
            "SWEET PMIPON V765: ok=1 id=01/05 g=2 pon=01 warm=00 poff=08 off=04 flt=00/00 s3=01 rt=02 p=1 d=0",
        ]
        base = [
            (
                "SWEET PERIPH V740: dt_hap=1 hap=1 rgb=1 hall=1 tsens=1 cpufreq=1 pwr=1 rtc=1 vreg=1 pmicgpio=1 vadc=1 tempalarm=1 coincell=1 revid=1 bcl=1 typec=1 flash=1 batif=1 dcin=1 chgr=1 rradc=1 pon=1 pdphy=1 wled=1 lpg=1 qnovo=1 misc=1 pmipon=1"
                if l.startswith("SWEET PERIPH V740:")
                else l
            )
            for l in _base_v740_periph_lines(tok_r28)
        ]
        lines = base + _ux_turbo_lines() + v765_lines + _four_phase_return_lines(tok_r28)
        return _write_trial_dir(self.tmp / "gpu-v765-turbo-r1", tok_r28, lines)

    def test_60_v765_cli_flag_and_missing_pmipon_fail(self) -> None:
        r28 = self._make_good_r28_v765()
        out_buf = io.StringIO()
        with redirect_stdout(out_buf):
            rc = suite.main(["--v765-gpu-dir", str(r28), "--require-v765-gpu", "--v765"])
        self.assertEqual(rc, 0)
        parsed = json.loads(out_buf.getvalue())
        self.assertEqual(parsed["verdict"], "PASS")
        self.assertEqual(parsed["summary"]["rounds_passed"], 1)

        r27_no_pmipon = self._make_good_r27_v764()
        rep_miss = suite.verify_v740_live_suite(gpu_dir=r27_no_pmipon, enable_v765=True)
        self.assertEqual(rep_miss["verdict"], "FAIL")
        self.assertTrue(any("SWEET PMIPON V765" in msg for msg in rep_miss["regressions"]))


    def _make_good_r29_v766(self, extra_v766: list[str] | None = None) -> Path:
        tok_r29 = "af01223344556677"
        v766_lines = extra_v766 if extra_v766 is not None else [
            "SWEET FB: display off",
            "SWEET FB BL SYNC: off=1 rc=0 duty=0 sleeps=1 wakes=0 faults=0",
            "SWEET FB: display on",
            "SWEET FB BL SYNC: off=0 rc=0 duty=1024 sleeps=1 wakes=1 faults=0",
            "SWEET HALL V741: lid=1 trans=1 poll_ok=4 cfg=0x00000003 io=0x00000000",
            "SWEET TSENS V742: ok=1 v=20/20 cpu=46.1 gpu=41.8 max=48.9 hw=2.3/2.3 poll=1 inv=0 oob=0",
            "SWEET CPUFREQ V743: ok=1 v=2/2 pwr=1900MHz(L=99,d=1) perf=2457MHz(L=128,d=1) lock=3 poll=1 inv=0 oob=0",
            "SWEET PWRTELE V744: ok=1 m=7 pon=0x01/0x00/0x02 smb=05/00/00/01/00/20 u=08 fg=86%/4185mV/-320mA p=1",
            "SWEET PMICRTC V745: ok=1 m=3 rtc=2769138 en=1 drift=+0 stale=0 alm=1/0/2772738 p=1",
            "SWEET VREG V746: ok=1 m=7 ibb=1/1/5500 lab=1/1/5500 s10=1/1 s13=1/1 s1=1/1 p=1 d=0/0/0",
            "SWEET PMICGPIO V747: ok=1 m=3 g5=1/1/0 g6=1/1/0 g20=1/0/1 g21=1/0/0 i1=1/1/0 i5=1/0/1 p=1 d=0/0",
            "SWEET VADC V748: ok=1 m=3 v31=1/01/6000 tm34=1/01/5800 rr245=1/01/4200 p=1 d=0/0",
            "SWEET TEMPALARM V749: ok=1 m=7 pm=1/0/0/105 pmi=1/0/0/115 pm8005=1/0/0/125 p=1 d=0/0/0",
            "SWEET COINCELL V750: ok=1 en=1 rset=2100 vset=3200 ptype=0x1c psub=0x01 p=1 d=0",
            "SWEET REVID V751: ok=1 m=7 pm=2.0/2.0/51:01 pmi=2.0/2.0/51:01 pm8005=1.0/1.0/51:01 p=1 d=0/0/0",
            "SWEET BCL V752: ok=1 en=1 ptype=16 psub=03 sts=01/00 cfg=81 vbat=3900mv ibat=800ma vmin=3705mv imax=1600ma lmh=16:04/00 p=1 d=0/0",
            "SWEET TYPEC V753: ok=1 ptype=13 psub=02 rt=10 cc=cc1 mode=ufp_1p5a apsd=dcp usbin=in/1500ma st4=51 iclo=02 p=1 d=0/0",
            "SWEET FLASH V754: ok=1 ptype=24 psub=01 st=00/00/00 rt=00 mod=0 ch=off flt=ok state=idle ires=00 strb=0/0/0 p=1 d=0",
            "SWEET BATIF V755: ok=1 ptype=09 psub=02 rt=00 pres=present alrt=ok state=ok ship=0 ocp=1/4 lb=1/a fet=1 msrc=alg+thm malg=5 p=1 d=0",
            "SWEET DCIN V756: ok=1 dcin=26/05 rt=00 in=00/none icl=1500mA aicl=1 otg=26/02 rt=00 st=00/off cmd=0 ilim=500mA p=1 d=0/0",
            "SWEET CHGR V757: ok=1 ptype=26 psub=01 rt=02 st=02/fast temp=ok err=none en=1 fcc=1500mA fv=4380mV p=1 d=0",
            "SWEET RRADC V758: ok=1 ptype=1b psub=01 en=80 st=01 rt=00 uv=5000mV ui=1178mA die=254dC chg=381dC skin=251dC p=1 d=0",
            "SWEET PON V759: ok=1 ptype=01 psub=04 rt=00 pon=10 warm=00 poff=02 flt=0000 off=80 keys=none p=1 d=0",
            "SWEET PDPHY V760: ok=1 ptype=28 psub=01 rt=00 en=0 cfg=02 role=snk/ufp rev=3.0 ff=21 rx=00/0 bist=00 p=1 d=0",
            "SWEET WLED V761: ok=1 ctrl=1a/01 sink=1b/01 en=1 flt=00 rt=00 ovp=1 ilim=4 fsw=11 cs=30 b0=2048 b1=2048 p=1 d=0",
            "SWEET LPG V762: ok=1 id=05/02 en=0 src=7 c3=05/00/24/0 c4=05/00/24/0 c5=05/00/24/0 p=1 d=0",
            "SWEET QNOVO V763: ok=1 id=26/01 rev=1.0 en=0 pt=00 ptt=0 err=00/00 rt=00 pe=00/00 p=1 d=0",
            "SWEET MISC V764: ok=1 id=0a/09 dig=2.1 ana=1.0 rt=00 p=1 d=0",
            "SWEET PMIPON V765: ok=1 id=01/05 g=2 pon=01 warm=00 poff=08 off=04 flt=00/00 s3=01 rt=02 p=1 d=0",
            "SWEET SMBMISC V766: ok=1 id=26/07 tr=04 icl=3c/3c/00 aicl=01 pp=91 wd=00 rt=00 p=1 d=0",
        ]
        base = [
            (
                "SWEET PERIPH V740: dt_hap=1 hap=1 rgb=1 hall=1 tsens=1 cpufreq=1 pwr=1 rtc=1 vreg=1 pmicgpio=1 vadc=1 tempalarm=1 coincell=1 revid=1 bcl=1 typec=1 flash=1 batif=1 dcin=1 chgr=1 rradc=1 pon=1 pdphy=1 wled=1 lpg=1 qnovo=1 misc=1 pmipon=1 smbmisc=1"
                if l.startswith("SWEET PERIPH V740:")
                else l
            )
            for l in _base_v740_periph_lines(tok_r29)
        ]
        lines = base + _ux_turbo_lines() + v766_lines + _four_phase_return_lines(tok_r29)
        return _write_trial_dir(self.tmp / "gpu-v766-turbo-r1", tok_r29, lines)

    def test_61_v766_cli_flag_and_missing_smbmisc_fail(self) -> None:
        r29 = self._make_good_r29_v766()
        out_buf = io.StringIO()
        with redirect_stdout(out_buf):
            rc = suite.main(["--v766-gpu-dir", str(r29), "--require-v766-gpu", "--v766"])
        self.assertEqual(rc, 0)
        parsed = json.loads(out_buf.getvalue())
        self.assertEqual(parsed["verdict"], "PASS")
        self.assertEqual(parsed["summary"]["rounds_passed"], 1)

        r28_no_smbmisc = self._make_good_r28_v765()
        rep_miss = suite.verify_v740_live_suite(gpu_dir=r28_no_smbmisc, enable_v766=True)
        self.assertEqual(rep_miss["verdict"], "FAIL")
        self.assertTrue(any("SWEET SMBMISC V766" in msg for msg in rep_miss["regressions"]))


    def _make_good_r30_v767(self, extra_v767: list[str] | None = None) -> Path:
        tok_r30 = "af01334455667788"
        v767_lines = extra_v767 if extra_v767 is not None else [
            "SWEET FB: display off",
            "SWEET FB BL SYNC: off=1 rc=0 duty=0 sleeps=1 wakes=0 faults=0",
            "SWEET FB: display on",
            "SWEET FB BL SYNC: off=0 rc=0 duty=1024 sleeps=1 wakes=1 faults=0",
            "SWEET HALL V741: lid=1 trans=1 poll_ok=4 cfg=0x00000003 io=0x00000000",
            "SWEET TSENS V742: ok=1 v=20/20 cpu=46.1 gpu=41.8 max=48.9 hw=2.3/2.3 poll=1 inv=0 oob=0",
            "SWEET CPUFREQ V743: ok=1 v=2/2 pwr=1900MHz(L=99,d=1) perf=2457MHz(L=128,d=1) lock=3 poll=1 inv=0 oob=0",
            "SWEET PWRTELE V744: ok=1 m=7 pon=0x01/0x00/0x02 smb=05/00/00/01/00/20 u=08 fg=86%/4185mV/-320mA p=1",
            "SWEET PMICRTC V745: ok=1 m=3 rtc=2769138 en=1 drift=+0 stale=0 alm=1/0/2772738 p=1",
            "SWEET VREG V746: ok=1 m=7 ibb=1/1/5500 lab=1/1/5500 s10=1/1 s13=1/1 s1=1/1 p=1 d=0/0/0",
            "SWEET PMICGPIO V747: ok=1 m=3 g5=1/1/0 g6=1/1/0 g20=1/0/1 g21=1/0/0 i1=1/1/0 i5=1/0/1 p=1 d=0/0",
            "SWEET VADC V748: ok=1 m=3 v31=1/01/6000 tm34=1/01/5800 rr245=1/01/4200 p=1 d=0/0",
            "SWEET TEMPALARM V749: ok=1 m=7 pm=1/0/0/105 pmi=1/0/0/115 pm8005=1/0/0/125 p=1 d=0/0/0",
            "SWEET COINCELL V750: ok=1 en=1 rset=2100 vset=3200 ptype=0x1c psub=0x01 p=1 d=0",
            "SWEET REVID V751: ok=1 m=7 pm=2.0/2.0/51:01 pmi=2.0/2.0/51:01 pm8005=1.0/1.0/51:01 p=1 d=0/0/0",
            "SWEET BCL V752: ok=1 en=1 ptype=16 psub=03 sts=01/00 cfg=81 vbat=3900mv ibat=800ma vmin=3705mv imax=1600ma lmh=16:04/00 p=1 d=0/0",
            "SWEET TYPEC V753: ok=1 ptype=13 psub=02 rt=10 cc=cc1 mode=ufp_1p5a apsd=dcp usbin=in/1500ma st4=51 iclo=02 p=1 d=0/0",
            "SWEET FLASH V754: ok=1 ptype=24 psub=01 st=00/00/00 rt=00 mod=0 ch=off flt=ok state=idle ires=00 strb=0/0/0 p=1 d=0",
            "SWEET BATIF V755: ok=1 ptype=09 psub=02 rt=00 pres=present alrt=ok state=ok ship=0 ocp=1/4 lb=1/a fet=1 msrc=alg+thm malg=5 p=1 d=0",
            "SWEET DCIN V756: ok=1 dcin=26/05 rt=00 in=00/none icl=1500mA aicl=1 otg=26/02 rt=00 st=00/off cmd=0 ilim=500mA p=1 d=0/0",
            "SWEET CHGR V757: ok=1 ptype=26 psub=01 rt=02 st=02/fast temp=ok err=none en=1 fcc=1500mA fv=4380mV p=1 d=0",
            "SWEET RRADC V758: ok=1 ptype=1b psub=01 en=80 st=01 rt=00 uv=5000mV ui=1178mA die=254dC chg=381dC skin=251dC p=1 d=0",
            "SWEET PON V759: ok=1 ptype=01 psub=04 rt=00 pon=10 warm=00 poff=02 flt=0000 off=80 keys=none p=1 d=0",
            "SWEET PDPHY V760: ok=1 ptype=28 psub=01 rt=00 en=0 cfg=02 role=snk/ufp rev=3.0 ff=21 rx=00/0 bist=00 p=1 d=0",
            "SWEET WLED V761: ok=1 ctrl=1a/01 sink=1b/01 en=1 flt=00 rt=00 ovp=1 ilim=4 fsw=11 cs=30 b0=2048 b1=2048 p=1 d=0",
            "SWEET LPG V762: ok=1 id=05/02 en=0 src=7 c3=05/00/24/0 c4=05/00/24/0 c5=05/00/24/0 p=1 d=0",
            "SWEET QNOVO V763: ok=1 id=26/01 rev=1.0 en=0 pt=00 ptt=0 err=00/00 rt=00 pe=00/00 p=1 d=0",
            "SWEET MISC V764: ok=1 id=0a/09 dig=2.1 ana=1.0 rt=00 p=1 d=0",
            "SWEET PMIPON V765: ok=1 id=01/05 g=2 pon=01 warm=00 poff=08 off=04 flt=00/00 s3=01 rt=02 p=1 d=0",
            "SWEET SMBMISC V766: ok=1 id=26/07 tr=04 icl=3c/3c/00 aicl=01 pp=91 wd=00 rt=00 p=1 d=0",
            "SWEET OTG V767: ok=1 id=26/02 rid=40/10/04 st=08 rt=00 p=1 d=0",
        ]
        base = [
            (
                "SWEET PERIPH V740: dt_hap=1 hap=1 rgb=1 hall=1 tsens=1 cpufreq=1 pwr=1 rtc=1 vreg=1 pmicgpio=1 vadc=1 tempalarm=1 coincell=1 revid=1 bcl=1 typec=1 flash=1 batif=1 dcin=1 chgr=1 rradc=1 pon=1 pdphy=1 wled=1 lpg=1 qnovo=1 misc=1 pmipon=1 smbmisc=1 otg=1"
                if l.startswith("SWEET PERIPH V740:")
                else l
            )
            for l in _base_v740_periph_lines(tok_r30)
        ]
        lines = base + _ux_turbo_lines() + v767_lines + _four_phase_return_lines(tok_r30)
        return _write_trial_dir(self.tmp / "gpu-v767-turbo-r1", tok_r30, lines)

    def test_62_v767_cli_flag_and_missing_otg_fail(self) -> None:
        r30 = self._make_good_r30_v767()
        out_buf = io.StringIO()
        with redirect_stdout(out_buf):
            rc = suite.main(["--v767-gpu-dir", str(r30), "--require-v767-gpu", "--v767"])
        self.assertEqual(rc, 0)
        parsed = json.loads(out_buf.getvalue())
        self.assertEqual(parsed["verdict"], "PASS", parsed["regressions"])
        self.assertEqual(parsed["summary"]["rounds_passed"], 1)

        r29_no_otg = self._make_good_r29_v766()
        rep_miss = suite.verify_v740_live_suite(gpu_dir=r29_no_otg, enable_v767=True)
        self.assertEqual(rep_miss["verdict"], "FAIL")
        self.assertTrue(any("SWEET OTG V767" in msg for msg in rep_miss["regressions"]))


    def _make_good_r31_v768(self, extra_v768: list[str] | None = None) -> Path:
        tok_r31 = "bf01445566778899"
        v768_lines = extra_v768 if extra_v768 is not None else [
            "SWEET FB: display off",
            "SWEET FB BL SYNC: off=1 rc=0 duty=0 sleeps=1 wakes=0 faults=0",
            "SWEET FB: display on",
            "SWEET FB BL SYNC: off=0 rc=0 duty=1024 sleeps=1 wakes=1 faults=0",
            "SWEET HALL V741: lid=1 trans=1 poll_ok=4 cfg=0x00000003 io=0x00000000",
            "SWEET TSENS V742: ok=1 v=20/20 cpu=46.1 gpu=41.8 max=48.9 hw=2.3/2.3 poll=1 inv=0 oob=0",
            "SWEET CPUFREQ V743: ok=1 v=2/2 pwr=1900MHz(L=99,d=1) perf=2457MHz(L=128,d=1) lock=3 poll=1 inv=0 oob=0",
            "SWEET PWRTELE V744: ok=1 m=7 pon=0x01/0x00/0x02 smb=05/00/00/01/00/20 u=08 fg=86%/4185mV/-320mA p=1",
            "SWEET PMICRTC V745: ok=1 m=3 rtc=2769138 en=1 drift=+0 stale=0 alm=1/0/2772738 p=1",
            "SWEET VREG V746: ok=1 m=7 ibb=1/1/5500 lab=1/1/5500 s10=1/1 s13=1/1 s1=1/1 p=1 d=0/0/0",
            "SWEET PMICGPIO V747: ok=1 m=3 g5=1/1/0 g6=1/1/0 g20=1/0/1 g21=1/0/0 i1=1/1/0 i5=1/0/1 p=1 d=0/0",
            "SWEET VADC V748: ok=1 m=3 v31=1/01/6000 tm34=1/01/5800 rr245=1/01/4200 p=1 d=0/0",
            "SWEET TEMPALARM V749: ok=1 m=7 pm=1/0/0/105 pmi=1/0/0/115 pm8005=1/0/0/125 p=1 d=0/0/0",
            "SWEET COINCELL V750: ok=1 en=1 rset=2100 vset=3200 ptype=0x1c psub=0x01 p=1 d=0",
            "SWEET REVID V751: ok=1 m=7 pm=2.0/2.0/51:01 pmi=2.0/2.0/51:01 pm8005=1.0/1.0/51:01 p=1 d=0/0/0",
            "SWEET BCL V752: ok=1 en=1 ptype=16 psub=03 sts=01/00 cfg=81 vbat=3900mv ibat=800ma vmin=3705mv imax=1600ma lmh=16:04/00 p=1 d=0/0",
            "SWEET TYPEC V753: ok=1 ptype=13 psub=02 rt=10 cc=cc1 mode=ufp_1p5a apsd=dcp usbin=in/1500ma st4=51 iclo=02 p=1 d=0/0",
            "SWEET FLASH V754: ok=1 ptype=24 psub=01 st=00/00/00 rt=00 mod=0 ch=off flt=ok state=idle ires=00 strb=0/0/0 p=1 d=0",
            "SWEET BATIF V755: ok=1 ptype=09 psub=02 rt=00 pres=present alrt=ok state=ok ship=0 ocp=1/4 lb=1/a fet=1 msrc=alg+thm malg=5 p=1 d=0",
            "SWEET DCIN V756: ok=1 dcin=26/05 rt=00 in=00/none icl=1500mA aicl=1 otg=26/02 rt=00 st=00/off cmd=0 ilim=500mA p=1 d=0/0",
            "SWEET CHGR V757: ok=1 ptype=26 psub=01 rt=02 st=02/fast temp=ok err=none en=1 fcc=1500mA fv=4380mV p=1 d=0",
            "SWEET RRADC V758: ok=1 ptype=1b psub=01 en=80 st=01 rt=00 uv=5000mV ui=1178mA die=254dC chg=381dC skin=251dC p=1 d=0",
            "SWEET PON V759: ok=1 ptype=01 psub=04 rt=00 pon=10 warm=00 poff=02 flt=0000 off=80 keys=none p=1 d=0",
            "SWEET PDPHY V760: ok=1 ptype=28 psub=01 rt=00 en=0 cfg=02 role=snk/ufp rev=3.0 ff=21 rx=00/0 bist=00 p=1 d=0",
            "SWEET WLED V761: ok=1 ctrl=1a/01 sink=1b/01 en=1 flt=00 rt=00 ovp=1 ilim=4 fsw=11 cs=30 b0=2048 b1=2048 p=1 d=0",
            "SWEET LPG V762: ok=1 id=05/02 en=0 src=7 c3=05/00/24/0 c4=05/00/24/0 c5=05/00/24/0 p=1 d=0",
            "SWEET QNOVO V763: ok=1 id=26/01 rev=1.0 en=0 pt=00 ptt=0 err=00/00 rt=00 pe=00/00 p=1 d=0",
            "SWEET MISC V764: ok=1 id=0a/09 dig=2.1 ana=1.0 rt=00 p=1 d=0",
            "SWEET PMIPON V765: ok=1 id=01/05 g=2 pon=01 warm=00 poff=08 off=04 flt=00/00 s3=01 rt=02 p=1 d=0",
            "SWEET SMBMISC V766: ok=1 id=26/07 tr=04 icl=3c/3c/00 aicl=01 pp=91 wd=00 rt=00 p=1 d=0",
            "SWEET OTG V767: ok=1 id=26/02 rid=40/10/04 st=08 rt=00 p=1 d=0",
            "SWEET PM8005GPIO V768: ok=1 id=10/10 g1=01/10/01/05/00/01 g2=00/00/00/05/00/00 p=1 d=0",
        ]
        base = [
            (
                "SWEET PERIPH V740: dt_hap=1 hap=1 rgb=1 hall=1 tsens=1 cpufreq=1 pwr=1 rtc=1 vreg=1 pmicgpio=1 vadc=1 tempalarm=1 coincell=1 revid=1 bcl=1 typec=1 flash=1 batif=1 dcin=1 chgr=1 rradc=1 pon=1 pdphy=1 wled=1 lpg=1 qnovo=1 misc=1 pmipon=1 smbmisc=1 otg=1 pm8005gpio=1"
                if l.startswith("SWEET PERIPH V740:")
                else l
            )
            for l in _base_v740_periph_lines(tok_r31)
        ]
        lines = base + _ux_turbo_lines() + v768_lines + _four_phase_return_lines(tok_r31)
        return _write_trial_dir(self.tmp / "gpu-v768-turbo-r1", tok_r31, lines)

    def test_63_v768_cli_flag_and_missing_pm8005gpio_fail(self) -> None:
        r31 = self._make_good_r31_v768()
        out_buf = io.StringIO()
        with redirect_stdout(out_buf):
            rc = suite.main(["--v768-gpu-dir", str(r31), "--require-v768-gpu", "--v768"])
        self.assertEqual(rc, 0)
        parsed = json.loads(out_buf.getvalue())
        self.assertEqual(parsed["verdict"], "PASS", parsed["regressions"])
        self.assertEqual(parsed["summary"]["rounds_passed"], 1)

        r30_no_pg5 = self._make_good_r30_v767()
        rep_miss = suite.verify_v740_live_suite(gpu_dir=r30_no_pg5, enable_v768=True)
        self.assertEqual(rep_miss["verdict"], "FAIL")
        self.assertTrue(any("SWEET PM8005GPIO V768" in msg for msg in rep_miss["regressions"]))


    def _make_good_r32_v769(self, extra_v769: list[str] | None = None) -> Path:
        tok_r32 = "c001445566778899"
        v769_lines = extra_v769 if extra_v769 is not None else [
            "SWEET FB: display off",
            "SWEET FB BL SYNC: off=1 rc=0 duty=0 sleeps=1 wakes=0 faults=0",
            "SWEET FB: display on",
            "SWEET FB BL SYNC: off=0 rc=0 duty=1024 sleeps=1 wakes=1 faults=0",
            "SWEET HALL V741: lid=1 trans=1 poll_ok=4 cfg=0x00000003 io=0x00000000",
            "SWEET TSENS V742: ok=1 v=20/20 cpu=46.1 gpu=41.8 max=48.9 hw=2.3/2.3 poll=1 inv=0 oob=0",
            "SWEET CPUFREQ V743: ok=1 v=2/2 pwr=1900MHz(L=99,d=1) perf=2457MHz(L=128,d=1) lock=3 poll=1 inv=0 oob=0",
            "SWEET PWRTELE V744: ok=1 m=7 pon=0x01/0x00/0x02 smb=05/00/00/01/00/20 u=08 fg=86%/4185mV/-320mA p=1",
            "SWEET PMICRTC V745: ok=1 m=3 rtc=2769138 en=1 drift=+0 stale=0 alm=1/0/2772738 p=1",
            "SWEET VREG V746: ok=1 m=7 ibb=1/1/5500 lab=1/1/5500 s10=1/1 s13=1/1 s1=1/1 p=1 d=0/0/0",
            "SWEET PMICGPIO V747: ok=1 m=3 g5=1/1/0 g6=1/1/0 g20=1/0/1 g21=1/0/0 i1=1/1/0 i5=1/0/1 p=1 d=0/0",
            "SWEET VADC V748: ok=1 m=3 v31=1/01/6000 tm34=1/01/5800 rr245=1/01/4200 p=1 d=0/0",
            "SWEET TEMPALARM V749: ok=1 m=7 pm=1/0/0/105 pmi=1/0/0/115 pm8005=1/0/0/125 p=1 d=0/0/0",
            "SWEET COINCELL V750: ok=1 en=1 rset=2100 vset=3200 ptype=0x1c psub=0x01 p=1 d=0",
            "SWEET REVID V751: ok=1 m=7 pm=2.0/2.0/51:01 pmi=2.0/2.0/51:01 pm8005=1.0/1.0/51:01 p=1 d=0/0/0",
            "SWEET BCL V752: ok=1 en=1 ptype=16 psub=03 sts=01/00 cfg=81 vbat=3900mv ibat=800ma vmin=3705mv imax=1600ma lmh=16:04/00 p=1 d=0/0",
            "SWEET TYPEC V753: ok=1 ptype=13 psub=02 rt=10 cc=cc1 mode=ufp_1p5a apsd=dcp usbin=in/1500ma st4=51 iclo=02 p=1 d=0/0",
            "SWEET FLASH V754: ok=1 ptype=24 psub=01 st=00/00/00 rt=00 mod=0 ch=off flt=ok state=idle ires=00 strb=0/0/0 p=1 d=0",
            "SWEET BATIF V755: ok=1 ptype=09 psub=02 rt=00 pres=present alrt=ok state=ok ship=0 ocp=1/4 lb=1/a fet=1 msrc=alg+thm malg=5 p=1 d=0",
            "SWEET DCIN V756: ok=1 dcin=26/05 rt=00 in=00/none icl=1500mA aicl=1 otg=26/02 rt=00 st=00/off cmd=0 ilim=500mA p=1 d=0/0",
            "SWEET CHGR V757: ok=1 ptype=26 psub=01 rt=02 st=02/fast temp=ok err=none en=1 fcc=1500mA fv=4380mV p=1 d=0",
            "SWEET RRADC V758: ok=1 ptype=1b psub=01 en=80 st=01 rt=00 uv=5000mV ui=1178mA die=254dC chg=381dC skin=251dC p=1 d=0",
            "SWEET PON V759: ok=1 ptype=01 psub=04 rt=00 pon=10 warm=00 poff=02 flt=0000 off=80 keys=none p=1 d=0",
            "SWEET PDPHY V760: ok=1 ptype=28 psub=01 rt=00 en=0 cfg=02 role=snk/ufp rev=3.0 ff=21 rx=00/0 bist=00 p=1 d=0",
            "SWEET WLED V761: ok=1 ctrl=1a/01 sink=1b/01 en=1 flt=00 rt=00 ovp=1 ilim=4 fsw=11 cs=30 b0=2048 b1=2048 p=1 d=0",
            "SWEET LPG V762: ok=1 id=05/02 en=0 src=7 c3=05/00/24/0 c4=05/00/24/0 c5=05/00/24/0 p=1 d=0",
            "SWEET QNOVO V763: ok=1 id=26/01 rev=1.0 en=0 pt=00 ptt=0 err=00/00 rt=00 pe=00/00 p=1 d=0",
            "SWEET MISC V764: ok=1 id=0a/09 dig=2.1 ana=1.0 rt=00 p=1 d=0",
            "SWEET PMIPON V765: ok=1 id=01/05 g=2 pon=01 warm=00 poff=08 off=04 flt=00/00 s3=01 rt=02 p=1 d=0",
            "SWEET SMBMISC V766: ok=1 id=26/07 tr=04 icl=3c/3c/00 aicl=01 pp=91 wd=00 rt=00 p=1 d=0",
            "SWEET OTG V767: ok=1 id=26/02 rid=40/10/04 st=08 rt=00 p=1 d=0",
            "SWEET PM8005GPIO V768: ok=1 id=10/10 g1=01/10/01/05/00/01 g2=00/00/00/05/00/00 p=1 d=0",
            "SWEET ADCTM V769: ok=1 id=08/10 st=01/00/00 btm=8 cfg=01/00/03/a4 en=80 rt=00 p=1 d=0",
        ]
        base: list[str] = []
        for l in _base_v740_periph_lines(tok_r32):
            if l.startswith("SWEET PERIPH V740:"):
                base.append(
                    "SWEET PERIPH V740: dt_hap=1 hap=1 rgb=1 hall=1 tsens=1 cpufreq=1 pwr=1 rtc=1 vreg=1 pmicgpio=1 vadc=1 tempalarm=1 coincell=1 revid=1 bcl=1 typec=1 flash=1 batif=1 dcin=1 chgr=1 rradc=1 pon=1 pdphy=1 wled=1 lpg=1 qnovo=1 misc=1 pmipon=1 smbmisc=1 otg=1"
                )
                base.append("SWEET PERIPH V740B: pm8005gpio=1 adctm=1")
            else:
                base.append(l)
        lines = base + _ux_turbo_lines() + v769_lines + _four_phase_return_lines(tok_r32)
        return _write_trial_dir(self.tmp / "gpu-v769-turbo-r1", tok_r32, lines)

    def test_64_v769_cli_flag_and_missing_adctm_fail(self) -> None:
        r32 = self._make_good_r32_v769()
        out_buf = io.StringIO()
        with redirect_stdout(out_buf):
            rc = suite.main(["--v769-gpu-dir", str(r32), "--require-v769-gpu", "--v769"])
        self.assertEqual(rc, 0)
        parsed = json.loads(out_buf.getvalue())
        self.assertEqual(parsed["verdict"], "PASS", parsed["regressions"])
        self.assertEqual(parsed["summary"]["rounds_passed"], 1)

        r31_no_adctm = self._make_good_r31_v768()
        rep_miss = suite.verify_v740_live_suite(gpu_dir=r31_no_adctm, enable_v769=True)
        self.assertEqual(rep_miss["verdict"], "FAIL")
        self.assertTrue(any("SWEET ADCTM V769" in msg for msg in rep_miss["regressions"]))

    def _make_good_r33_v770(self, extra_v770: list[str] | None = None) -> Path:
        tok_r33 = "d0015566778899aa"
        v770_lines = extra_v770 if extra_v770 is not None else [
            "SWEET FB: display off",
            "SWEET FB BL SYNC: off=1 rc=0 duty=0 sleeps=1 wakes=0 faults=0",
            "SWEET FB: display on",
            "SWEET FB BL SYNC: off=0 rc=0 duty=1024 sleeps=1 wakes=1 faults=0",
            "SWEET HALL V741: lid=1 trans=1 poll_ok=4 cfg=0x00000003 io=0x00000000",
            "SWEET TSENS V742: ok=1 v=20/20 cpu=46.1 gpu=41.8 max=48.9 hw=2.3/2.3 poll=1 inv=0 oob=0",
            "SWEET CPUFREQ V743: ok=1 v=2/2 pwr=1900MHz(L=99,d=1) perf=2457MHz(L=128,d=1) lock=3 poll=1 inv=0 oob=0",
            "SWEET PWRTELE V744: ok=1 m=7 pon=0x01/0x00/0x02 smb=05/00/00/01/00/20 u=08 fg=86%/4185mV/-320mA p=1",
            "SWEET PMICRTC V745: ok=1 m=3 rtc=2769138 en=1 drift=+0 stale=0 alm=1/0/2772738 p=1",
            "SWEET VREG V746: ok=1 m=7 ibb=1/1/5500 lab=1/1/5500 s10=1/1 s13=1/1 s1=1/1 p=1 d=0/0/0",
            "SWEET PMICGPIO V747: ok=1 m=3 g5=1/1/0 g6=1/1/0 g20=1/0/1 g21=1/0/0 i1=1/1/0 i5=1/0/1 p=1 d=0/0",
            "SWEET VADC V748: ok=1 m=3 v31=1/01/6000 tm34=1/01/5800 rr245=1/01/4200 p=1 d=0/0",
            "SWEET TEMPALARM V749: ok=1 m=7 pm=1/0/0/105 pmi=1/0/0/115 pm8005=1/0/0/125 p=1 d=0/0/0",
            "SWEET COINCELL V750: ok=1 en=1 rset=2100 vset=3200 ptype=0x1c psub=0x01 p=1 d=0",
            "SWEET REVID V751: ok=1 m=7 pm=2.0/2.0/51:01 pmi=2.0/2.0/51:01 pm8005=1.0/1.0/51:01 p=1 d=0/0/0",
            "SWEET BCL V752: ok=1 en=1 ptype=16 psub=03 sts=01/00 cfg=81 vbat=3900mv ibat=800ma vmin=3705mv imax=1600ma lmh=16:04/00 p=1 d=0/0",
            "SWEET TYPEC V753: ok=1 ptype=13 psub=02 rt=10 cc=cc1 mode=ufp_1p5a apsd=dcp usbin=in/1500ma st4=51 iclo=02 p=1 d=0/0",
            "SWEET FLASH V754: ok=1 ptype=24 psub=01 st=00/00/00 rt=00 mod=0 ch=off flt=ok state=idle ires=00 strb=0/0/0 p=1 d=0",
            "SWEET BATIF V755: ok=1 ptype=09 psub=02 rt=00 pres=present alrt=ok state=ok ship=0 ocp=1/4 lb=1/a fet=1 msrc=alg+thm malg=5 p=1 d=0",
            "SWEET DCIN V756: ok=1 dcin=26/05 rt=00 in=00/none icl=1500mA aicl=1 otg=26/02 rt=00 st=00/off cmd=0 ilim=500mA p=1 d=0/0",
            "SWEET CHGR V757: ok=1 ptype=26 psub=01 rt=02 st=02/fast temp=ok err=none en=1 fcc=1500mA fv=4380mV p=1 d=0",
            "SWEET RRADC V758: ok=1 ptype=1b psub=01 en=80 st=01 rt=00 uv=5000mV ui=1178mA die=254dC chg=381dC skin=251dC p=1 d=0",
            "SWEET PON V759: ok=1 ptype=01 psub=04 rt=00 pon=10 warm=00 poff=02 flt=0000 off=80 keys=none p=1 d=0",
            "SWEET PDPHY V760: ok=1 ptype=28 psub=01 rt=00 en=0 cfg=02 role=snk/ufp rev=3.0 ff=21 rx=00/0 bist=00 p=1 d=0",
            "SWEET WLED V761: ok=1 ctrl=1a/01 sink=1b/01 en=1 flt=00 rt=00 ovp=1 ilim=4 fsw=11 cs=30 b0=2048 b1=2048 p=1 d=0",
            "SWEET LPG V762: ok=1 id=05/02 en=0 src=7 c3=05/00/24/0 c4=05/00/24/0 c5=05/00/24/0 p=1 d=0",
            "SWEET QNOVO V763: ok=1 id=26/01 rev=1.0 en=0 pt=00 ptt=0 err=00/00 rt=00 pe=00/00 p=1 d=0",
            "SWEET MISC V764: ok=1 id=0a/09 dig=2.1 ana=1.0 rt=00 p=1 d=0",
            "SWEET PMIPON V765: ok=1 id=01/05 g=2 pon=01 warm=00 poff=08 off=04 flt=00/00 s3=01 rt=02 p=1 d=0",
            "SWEET SMBMISC V766: ok=1 id=26/07 tr=04 icl=3c/3c/00 aicl=01 pp=91 wd=00 rt=00 p=1 d=0",
            "SWEET OTG V767: ok=1 id=26/02 rid=40/10/04 st=08 rt=00 p=1 d=0",
            "SWEET PM8005GPIO V768: ok=1 id=10/10 g1=01/10/01/05/00/01 g2=00/00/00/05/00/00 p=1 d=0",
            "SWEET ADCTM V769: ok=1 id=08/10 st=01/00/00 btm=8 cfg=01/00/03/a4 en=80 rt=00 p=1 d=0",
            "SWEET LPGLUT V770: ok=1 id=05/03 rev=2.1 rt=00 l0=0000 l1=0000 l2=0000 l3=0000 p=1 d=0",
        ]
        base: list[str] = []
        for l in _base_v740_periph_lines(tok_r33):
            if l.startswith("SWEET PERIPH V740:"):
                base.append(
                    "SWEET PERIPH V740: dt_hap=1 hap=1 rgb=1 hall=1 tsens=1 cpufreq=1 pwr=1 rtc=1 vreg=1 pmicgpio=1 vadc=1 tempalarm=1 coincell=1 revid=1 bcl=1 typec=1 flash=1 batif=1 dcin=1 chgr=1 rradc=1 pon=1 pdphy=1 wled=1 lpg=1 qnovo=1 misc=1 pmipon=1 smbmisc=1 otg=1"
                )
                base.append("SWEET PERIPH V740B: pm8005gpio=1 adctm=1 lpglut=1")
            else:
                base.append(l)
        lines = base + _ux_turbo_lines() + v770_lines + _four_phase_return_lines(tok_r33)
        return _write_trial_dir(self.tmp / "gpu-v770-turbo-r1", tok_r33, lines)

    def test_65_v770_cli_flag_and_missing_lpglut_fail(self) -> None:
        r33 = self._make_good_r33_v770()
        out_buf = io.StringIO()
        with redirect_stdout(out_buf):
            rc = suite.main(["--v770-gpu-dir", str(r33), "--require-v770-gpu", "--v770"])
        self.assertEqual(rc, 0)
        parsed = json.loads(out_buf.getvalue())
        self.assertEqual(parsed["verdict"], "PASS", parsed["regressions"])
        self.assertEqual(parsed["summary"]["rounds_passed"], 1)

        r32_no_lpglut = self._make_good_r32_v769()
        rep_miss = suite.verify_v740_live_suite(gpu_dir=r32_no_lpglut, enable_v770=True)
        self.assertEqual(rep_miss["verdict"], "FAIL")
        self.assertTrue(any("SWEET LPGLUT V770" in msg for msg in rep_miss["regressions"]))

    def _make_good_r34_v771(self, extra_v771: list[str] | None = None) -> Path:
        tok_r34 = "e0015566778899aa"
        v771_lines = extra_v771 if extra_v771 is not None else [
            "SWEET FB: display off",
            "SWEET FB BL SYNC: off=1 rc=0 duty=0 sleeps=1 wakes=0 faults=0",
            "SWEET FB: display on",
            "SWEET FB BL SYNC: off=0 rc=0 duty=1024 sleeps=1 wakes=1 faults=0",
            "SWEET HALL V741: lid=1 trans=1 poll_ok=4 cfg=0x00000003 io=0x00000000",
            "SWEET TSENS V742: ok=1 v=20/20 cpu=46.1 gpu=41.8 max=48.9 hw=2.3/2.3 poll=1 inv=0 oob=0",
            "SWEET CPUFREQ V743: ok=1 v=2/2 pwr=1900MHz(L=99,d=1) perf=2457MHz(L=128,d=1) lock=3 poll=1 inv=0 oob=0",
            "SWEET PWRTELE V744: ok=1 m=7 pon=0x01/0x00/0x02 smb=05/00/00/01/00/20 u=08 fg=86%/4185mV/-320mA p=1",
            "SWEET PMICRTC V745: ok=1 m=3 rtc=2769138 en=1 drift=+0 stale=0 alm=1/0/2772738 p=1",
            "SWEET VREG V746: ok=1 m=7 ibb=1/1/5500 lab=1/1/5500 s10=1/1 s13=1/1 s1=1/1 p=1 d=0/0/0",
            "SWEET PMICGPIO V747: ok=1 m=3 g5=1/1/0 g6=1/1/0 g20=1/0/1 g21=1/0/0 i1=1/1/0 i5=1/0/1 p=1 d=0/0",
            "SWEET VADC V748: ok=1 m=3 v31=1/01/6000 tm34=1/01/5800 rr245=1/01/4200 p=1 d=0/0",
            "SWEET TEMPALARM V749: ok=1 m=7 pm=1/0/0/105 pmi=1/0/0/115 pm8005=1/0/0/125 p=1 d=0/0/0",
            "SWEET COINCELL V750: ok=1 en=1 rset=2100 vset=3200 ptype=0x1c psub=0x01 p=1 d=0",
            "SWEET REVID V751: ok=1 m=7 pm=2.0/2.0/51:01 pmi=2.0/2.0/51:01 pm8005=1.0/1.0/51:01 p=1 d=0/0/0",
            "SWEET BCL V752: ok=1 en=1 ptype=16 psub=03 sts=01/00 cfg=81 vbat=3900mv ibat=800ma vmin=3705mv imax=1600ma lmh=16:04/00 p=1 d=0/0",
            "SWEET TYPEC V753: ok=1 ptype=13 psub=02 rt=10 cc=cc1 mode=ufp_1p5a apsd=dcp usbin=in/1500ma st4=51 iclo=02 p=1 d=0/0",
            "SWEET FLASH V754: ok=1 ptype=24 psub=01 st=00/00/00 rt=00 mod=0 ch=off flt=ok state=idle ires=00 strb=0/0/0 p=1 d=0",
            "SWEET BATIF V755: ok=1 ptype=09 psub=02 rt=00 pres=present alrt=ok state=ok ship=0 ocp=1/4 lb=1/a fet=1 msrc=alg+thm malg=5 p=1 d=0",
            "SWEET DCIN V756: ok=1 dcin=26/05 rt=00 in=00/none icl=1500mA aicl=1 otg=26/02 rt=00 st=00/off cmd=0 ilim=500mA p=1 d=0/0",
            "SWEET CHGR V757: ok=1 ptype=26 psub=01 rt=02 st=02/fast temp=ok err=none en=1 fcc=1500mA fv=4380mV p=1 d=0",
            "SWEET RRADC V758: ok=1 ptype=1b psub=01 en=80 st=01 rt=00 uv=5000mV ui=1178mA die=254dC chg=381dC skin=251dC p=1 d=0",
            "SWEET PON V759: ok=1 ptype=01 psub=04 rt=00 pon=10 warm=00 poff=02 flt=0000 off=80 keys=none p=1 d=0",
            "SWEET PDPHY V760: ok=1 ptype=28 psub=01 rt=00 en=0 cfg=02 role=snk/ufp rev=3.0 ff=21 rx=00/0 bist=00 p=1 d=0",
            "SWEET WLED V761: ok=1 ctrl=1a/01 sink=1b/01 en=1 flt=00 rt=00 ovp=1 ilim=4 fsw=11 cs=30 b0=2048 b1=2048 p=1 d=0",
            "SWEET LPG V762: ok=1 id=05/02 en=0 src=7 c3=05/00/24/0 c4=05/00/24/0 c5=05/00/24/0 p=1 d=0",
            "SWEET QNOVO V763: ok=1 id=26/01 rev=1.0 en=0 pt=00 ptt=0 err=00/00 rt=00 pe=00/00 p=1 d=0",
            "SWEET MISC V764: ok=1 id=0a/09 dig=2.1 ana=1.0 rt=00 p=1 d=0",
            "SWEET PMIPON V765: ok=1 id=01/05 g=2 pon=01 warm=00 poff=08 off=04 flt=00/00 s3=01 rt=02 p=1 d=0",
            "SWEET SMBMISC V766: ok=1 id=26/07 tr=04 icl=3c/3c/00 aicl=01 pp=91 wd=00 rt=00 p=1 d=0",
            "SWEET OTG V767: ok=1 id=26/02 rid=40/10/04 st=08 rt=00 p=1 d=0",
            "SWEET PM8005GPIO V768: ok=1 id=10/10 g1=01/10/01/05/00/01 g2=00/00/00/05/00/00 p=1 d=0",
            "SWEET ADCTM V769: ok=1 id=08/10 st=01/00/00 btm=8 cfg=01/00/03/a4 en=80 rt=00 p=1 d=0",
            "SWEET LPGLUT V770: ok=1 id=05/03 rev=2.1 rt=00 l0=0000 l1=0000 l2=0000 l3=0000 p=1 d=0",
            "SWEET FGMEMIF V771: ok=1 id=0d/0d rev=2.1 rt=01 arb=01 cfg=80/00 ima=00/00/00/00 p=1 d=0",
        ]
        base: list[str] = []
        for l in _base_v740_periph_lines(tok_r34):
            if l.startswith("SWEET PERIPH V740:"):
                base.append(
                    "SWEET PERIPH V740: dt_hap=1 hap=1 rgb=1 hall=1 tsens=1 cpufreq=1 pwr=1 rtc=1 vreg=1 pmicgpio=1 vadc=1 tempalarm=1 coincell=1 revid=1 bcl=1 typec=1 flash=1 batif=1 dcin=1 chgr=1 rradc=1 pon=1 pdphy=1 wled=1 lpg=1 qnovo=1 misc=1 pmipon=1 smbmisc=1 otg=1"
                )
                base.append("SWEET PERIPH V740B: pm8005gpio=1 adctm=1 lpglut=1 fgmemif=1")
            else:
                base.append(l)
        lines = base + _ux_turbo_lines() + v771_lines + _four_phase_return_lines(tok_r34)
        return _write_trial_dir(self.tmp / "gpu-v771-turbo-r1", tok_r34, lines)

    def test_66_v771_cli_flag_and_missing_fgmemif_fail(self) -> None:
        r34 = self._make_good_r34_v771()
        out_buf = io.StringIO()
        with redirect_stdout(out_buf):
            rc = suite.main(["--v771-gpu-dir", str(r34), "--require-v771-gpu", "--v771"])
        self.assertEqual(rc, 0)
        parsed = json.loads(out_buf.getvalue())
        self.assertEqual(parsed["verdict"], "PASS", parsed["regressions"])
        self.assertEqual(parsed["summary"]["rounds_passed"], 1)

        r33_no_fgmemif = self._make_good_r33_v770()
        rep_miss = suite.verify_v740_live_suite(gpu_dir=r33_no_fgmemif, enable_v771=True)
        self.assertEqual(rep_miss["verdict"], "FAIL")
        self.assertTrue(any("SWEET FGMEMIF V771" in msg for msg in rep_miss["regressions"]))

    def _make_good_r35_v772(self, extra_v772: list[str] | None = None) -> Path:
        tok_r35 = "f0015566778899aa"
        v772_lines = extra_v772 if extra_v772 is not None else [
            "SWEET FB: display off",
            "SWEET FB BL SYNC: off=1 rc=0 duty=0 sleeps=1 wakes=0 faults=0",
            "SWEET FB: display on",
            "SWEET FB BL SYNC: off=0 rc=0 duty=1024 sleeps=1 wakes=1 faults=0",
            "SWEET HALL V741: lid=1 trans=1 poll_ok=4 cfg=0x00000003 io=0x00000000",
            "SWEET TSENS V742: ok=1 v=20/20 cpu=46.1 gpu=41.8 max=48.9 hw=2.3/2.3 poll=1 inv=0 oob=0",
            "SWEET CPUFREQ V743: ok=1 v=2/2 pwr=1900MHz(L=99,d=1) perf=2457MHz(L=128,d=1) lock=3 poll=1 inv=0 oob=0",
            "SWEET PWRTELE V744: ok=1 m=7 pon=0x01/0x00/0x02 smb=05/00/00/01/00/20 u=08 fg=86%/4185mV/-320mA p=1",
            "SWEET PMICRTC V745: ok=1 m=3 rtc=2769138 en=1 drift=+0 stale=0 alm=1/0/2772738 p=1",
            "SWEET VREG V746: ok=1 m=7 ibb=1/1/5500 lab=1/1/5500 s10=1/1 s13=1/1 s1=1/1 p=1 d=0/0/0",
            "SWEET PMICGPIO V747: ok=1 m=3 g5=1/1/0 g6=1/1/0 g20=1/0/1 g21=1/0/0 i1=1/1/0 i5=1/0/1 p=1 d=0/0",
            "SWEET VADC V748: ok=1 m=3 v31=1/01/6000 tm34=1/01/5800 rr245=1/01/4200 p=1 d=0/0",
            "SWEET TEMPALARM V749: ok=1 m=7 pm=1/0/0/105 pmi=1/0/0/115 pm8005=1/0/0/125 p=1 d=0/0/0",
            "SWEET COINCELL V750: ok=1 en=1 rset=2100 vset=3200 ptype=0x1c psub=0x01 p=1 d=0",
            "SWEET REVID V751: ok=1 m=7 pm=2.0/2.0/51:01 pmi=2.0/2.0/51:01 pm8005=1.0/1.0/51:01 p=1 d=0/0/0",
            "SWEET BCL V752: ok=1 en=1 ptype=16 psub=03 sts=01/00 cfg=81 vbat=3900mv ibat=800ma vmin=3705mv imax=1600ma lmh=16:04/00 p=1 d=0/0",
            "SWEET TYPEC V753: ok=1 ptype=13 psub=02 rt=10 cc=cc1 mode=ufp_1p5a apsd=dcp usbin=in/1500ma st4=51 iclo=02 p=1 d=0/0",
            "SWEET FLASH V754: ok=1 ptype=24 psub=01 st=00/00/00 rt=00 mod=0 ch=off flt=ok state=idle ires=00 strb=0/0/0 p=1 d=0",
            "SWEET BATIF V755: ok=1 ptype=09 psub=02 rt=00 pres=present alrt=ok state=ok ship=0 ocp=1/4 lb=1/a fet=1 msrc=alg+thm malg=5 p=1 d=0",
            "SWEET DCIN V756: ok=1 dcin=26/05 rt=00 in=00/none icl=1500mA aicl=1 otg=26/02 rt=00 st=00/off cmd=0 ilim=500mA p=1 d=0/0",
            "SWEET CHGR V757: ok=1 ptype=26 psub=01 rt=02 st=02/fast temp=ok err=none en=1 fcc=1500mA fv=4380mV p=1 d=0",
            "SWEET RRADC V758: ok=1 ptype=1b psub=01 en=80 st=01 rt=00 uv=5000mV ui=1178mA die=254dC chg=381dC skin=251dC p=1 d=0",
            "SWEET PON V759: ok=1 ptype=01 psub=04 rt=00 pon=10 warm=00 poff=02 flt=0000 off=80 keys=none p=1 d=0",
            "SWEET PDPHY V760: ok=1 ptype=28 psub=01 rt=00 en=0 cfg=02 role=snk/ufp rev=3.0 ff=21 rx=00/0 bist=00 p=1 d=0",
            "SWEET WLED V761: ok=1 ctrl=1a/01 sink=1b/01 en=1 flt=00 rt=00 ovp=1 ilim=4 fsw=11 cs=30 b0=2048 b1=2048 p=1 d=0",
            "SWEET LPG V762: ok=1 id=05/02 en=0 src=7 c3=05/00/24/0 c4=05/00/24/0 c5=05/00/24/0 p=1 d=0",
            "SWEET QNOVO V763: ok=1 id=26/01 rev=1.0 en=0 pt=00 ptt=0 err=00/00 rt=00 pe=00/00 p=1 d=0",
            "SWEET MISC V764: ok=1 id=0a/09 dig=2.1 ana=1.0 rt=00 p=1 d=0",
            "SWEET PMIPON V765: ok=1 id=01/05 g=2 pon=01 warm=00 poff=08 off=04 flt=00/00 s3=01 rt=02 p=1 d=0",
            "SWEET SMBMISC V766: ok=1 id=26/07 tr=04 icl=3c/3c/00 aicl=01 pp=91 wd=00 rt=00 p=1 d=0",
            "SWEET OTG V767: ok=1 id=26/02 rid=40/10/04 st=08 rt=00 p=1 d=0",
            "SWEET PM8005GPIO V768: ok=1 id=10/10 g1=01/10/01/05/00/01 g2=00/00/00/05/00/00 p=1 d=0",
            "SWEET ADCTM V769: ok=1 id=08/10 st=01/00/00 btm=8 cfg=01/00/03/a4 en=80 rt=00 p=1 d=0",
            "SWEET LPGLUT V770: ok=1 id=05/03 rev=2.1 rt=00 l0=0000 l1=0000 l2=0000 l3=0000 p=1 d=0",
            "SWEET FGMEMIF V771: ok=1 id=0d/0d rev=2.1 rt=01 arb=01 cfg=80/00 ima=00/00/00/00 p=1 d=0",
            "SWEET FGBATTSOC V772: ok=1 id=20/09 rev=2.1 rt=01 alg=02/00/00 msoc=dc/dc pct=86 p=1 d=0",
        ]
        base: list[str] = []
        for l in _base_v740_periph_lines(tok_r35):
            if l.startswith("SWEET PERIPH V740:"):
                base.append(
                    "SWEET PERIPH V740: dt_hap=1 hap=1 rgb=1 hall=1 tsens=1 cpufreq=1 pwr=1 rtc=1 vreg=1 pmicgpio=1 vadc=1 tempalarm=1 coincell=1 revid=1 bcl=1 typec=1 flash=1 batif=1 dcin=1 chgr=1 rradc=1 pon=1 pdphy=1 wled=1 lpg=1 qnovo=1 misc=1 pmipon=1 smbmisc=1 otg=1"
                )
                base.append("SWEET PERIPH V740B: pm8005gpio=1 adctm=1 lpglut=1 fgmemif=1 fgbattsoc=1")
            else:
                base.append(l)
        lines = base + _ux_turbo_lines() + v772_lines + _four_phase_return_lines(tok_r35)
        return _write_trial_dir(self.tmp / "gpu-v772-turbo-r1", tok_r35, lines)

    def test_67_v772_cli_flag_and_missing_fgbattsoc_fail(self) -> None:
        r35 = self._make_good_r35_v772()
        out_buf = io.StringIO()
        with redirect_stdout(out_buf):
            rc = suite.main(["--v772-gpu-dir", str(r35), "--require-v772-gpu", "--v772"])
        self.assertEqual(rc, 0)
        parsed = json.loads(out_buf.getvalue())
        self.assertEqual(parsed["verdict"], "PASS", parsed["regressions"])
        self.assertEqual(parsed["summary"]["rounds_passed"], 1)

        r34_no_fgbattsoc = self._make_good_r34_v771()
        rep_miss = suite.verify_v740_live_suite(gpu_dir=r34_no_fgbattsoc, enable_v772=True)
        self.assertEqual(rep_miss["verdict"], "FAIL")
        self.assertTrue(any("SWEET FGBATTSOC V772" in msg for msg in rep_miss["regressions"]))

    def _make_good_r36_v773(self, extra_v773: list[str] | None = None) -> Path:
        tok_r36 = "f00166778899aabb"
        v773_lines = extra_v773 if extra_v773 is not None else [
            "SWEET FB: display off",
            "SWEET FB BL SYNC: off=1 rc=0 duty=0 sleeps=1 wakes=0 faults=0",
            "SWEET FB: display on",
            "SWEET FB BL SYNC: off=0 rc=0 duty=1024 sleeps=1 wakes=1 faults=0",
            "SWEET HALL V741: lid=1 trans=1 poll_ok=4 cfg=0x00000003 io=0x00000000",
            "SWEET TSENS V742: ok=1 v=20/20 cpu=46.1 gpu=41.8 max=48.9 hw=2.3/2.3 poll=1 inv=0 oob=0",
            "SWEET CPUFREQ V743: ok=1 v=2/2 pwr=1900MHz(L=99,d=1) perf=2457MHz(L=128,d=1) lock=3 poll=1 inv=0 oob=0",
            "SWEET PWRTELE V744: ok=1 m=7 pon=0x01/0x00/0x02 smb=05/00/00/01/00/20 u=08 fg=86%/4185mV/-320mA p=1",
            "SWEET PMICRTC V745: ok=1 m=3 rtc=2769138 en=1 drift=+0 stale=0 alm=1/0/2772738 p=1",
            "SWEET VREG V746: ok=1 m=7 ibb=1/1/5500 lab=1/1/5500 s10=1/1 s13=1/1 s1=1/1 p=1 d=0/0/0",
            "SWEET PMICGPIO V747: ok=1 m=3 g5=1/1/0 g6=1/1/0 g20=1/0/1 g21=1/0/0 i1=1/1/0 i5=1/0/1 p=1 d=0/0",
            "SWEET VADC V748: ok=1 m=3 v31=1/01/6000 tm34=1/01/5800 rr245=1/01/4200 p=1 d=0/0",
            "SWEET TEMPALARM V749: ok=1 m=7 pm=1/0/0/105 pmi=1/0/0/115 pm8005=1/0/0/125 p=1 d=0/0/0",
            "SWEET COINCELL V750: ok=1 en=1 rset=2100 vset=3200 ptype=0x1c psub=0x01 p=1 d=0",
            "SWEET REVID V751: ok=1 m=7 pm=2.0/2.0/51:01 pmi=2.0/2.0/51:01 pm8005=1.0/1.0/51:01 p=1 d=0/0/0",
            "SWEET BCL V752: ok=1 en=1 ptype=16 psub=03 sts=01/00 cfg=81 vbat=3900mv ibat=800ma vmin=3705mv imax=1600ma lmh=16:04/00 p=1 d=0/0",
            "SWEET TYPEC V753: ok=1 ptype=13 psub=02 rt=10 cc=cc1 mode=ufp_1p5a apsd=dcp usbin=in/1500ma st4=51 iclo=02 p=1 d=0/0",
            "SWEET FLASH V754: ok=1 ptype=24 psub=01 st=00/00/00 rt=00 mod=0 ch=off flt=ok state=idle ires=00 strb=0/0/0 p=1 d=0",
            "SWEET BATIF V755: ok=1 ptype=09 psub=02 rt=00 pres=present alrt=ok state=ok ship=0 ocp=1/4 lb=1/a fet=1 msrc=alg+thm malg=5 p=1 d=0",
            "SWEET DCIN V756: ok=1 dcin=26/05 rt=00 in=00/none icl=1500mA aicl=1 otg=26/02 rt=00 st=00/off cmd=0 ilim=500mA p=1 d=0/0",
            "SWEET CHGR V757: ok=1 ptype=26 psub=01 rt=02 st=02/fast temp=ok err=none en=1 fcc=1500mA fv=4380mV p=1 d=0",
            "SWEET RRADC V758: ok=1 ptype=1b psub=01 en=80 st=01 rt=00 uv=5000mV ui=1178mA die=254dC chg=381dC skin=251dC p=1 d=0",
            "SWEET PON V759: ok=1 ptype=01 psub=04 rt=00 pon=10 warm=00 poff=02 flt=0000 off=80 keys=none p=1 d=0",
            "SWEET PDPHY V760: ok=1 ptype=28 psub=01 rt=00 en=0 cfg=02 role=snk/ufp rev=3.0 ff=21 rx=00/0 bist=00 p=1 d=0",
            "SWEET WLED V761: ok=1 ctrl=1a/01 sink=1b/01 en=1 flt=00 rt=00 ovp=1 ilim=4 fsw=11 cs=30 b0=2048 b1=2048 p=1 d=0",
            "SWEET LPG V762: ok=1 id=05/02 en=0 src=7 c3=05/00/24/0 c4=05/00/24/0 c5=05/00/24/0 p=1 d=0",
            "SWEET QNOVO V763: ok=1 id=26/01 rev=1.0 en=0 pt=00 ptt=0 err=00/00 rt=00 pe=00/00 p=1 d=0",
            "SWEET MISC V764: ok=1 id=0a/09 dig=2.1 ana=1.0 rt=00 p=1 d=0",
            "SWEET PMIPON V765: ok=1 id=01/05 g=2 pon=01 warm=00 poff=08 off=04 flt=00/00 s3=01 rt=02 p=1 d=0",
            "SWEET SMBMISC V766: ok=1 id=26/07 tr=04 icl=3c/3c/00 aicl=01 pp=91 wd=00 rt=00 p=1 d=0",
            "SWEET OTG V767: ok=1 id=26/02 rid=40/10/04 st=08 rt=00 p=1 d=0",
            "SWEET PM8005GPIO V768: ok=1 id=10/10 g1=01/10/01/05/00/01 g2=00/00/00/05/00/00 p=1 d=0",
            "SWEET ADCTM V769: ok=1 id=08/10 st=01/00/00 btm=8 cfg=01/00/03/a4 en=80 rt=00 p=1 d=0",
            "SWEET LPGLUT V770: ok=1 id=05/03 rev=2.1 rt=00 l0=0000 l1=0000 l2=0000 l3=0000 p=1 d=0",
            "SWEET FGMEMIF V771: ok=1 id=0d/0d rev=2.1 rt=01 arb=01 cfg=80/00 ima=00/00/00/00 p=1 d=0",
            "SWEET FGBATTSOC V772: ok=1 id=20/09 rev=2.1 rt=01 alg=02/00/00 msoc=dc/dc pct=86 p=1 d=0",
            "SWEET FGBATTINFO V773: ok=1 id=0d/11 rev=0.0 sts=01 rt=00 temp=012c esr=0080 vbat=4184mV ibat=-319mA p=1 d=0",
        ]
        base: list[str] = []
        for l in _base_v740_periph_lines(tok_r36):
            if l.startswith("SWEET PERIPH V740:"):
                base.append(
                    "SWEET PERIPH V740: dt_hap=1 hap=1 rgb=1 hall=1 tsens=1 cpufreq=1 pwr=1 rtc=1 vreg=1 pmicgpio=1 vadc=1 tempalarm=1 coincell=1 revid=1 bcl=1 typec=1 flash=1 batif=1 dcin=1 chgr=1 rradc=1 pon=1 pdphy=1 wled=1 lpg=1 qnovo=1 misc=1 pmipon=1 smbmisc=1 otg=1"
                )
                base.append("SWEET PERIPH V740B: pm8005gpio=1 adctm=1 lpglut=1 fgmemif=1 fgbattsoc=1 fgbattinfo=1")
            else:
                base.append(l)
        lines = base + _ux_turbo_lines() + v773_lines + _four_phase_return_lines(tok_r36)
        return _write_trial_dir(self.tmp / "gpu-v773-turbo-r1", tok_r36, lines)

    def test_68_v773_cli_flag_and_missing_fgbattinfo_fail(self) -> None:
        r36 = self._make_good_r36_v773()
        out_buf = io.StringIO()
        with redirect_stdout(out_buf):
            rc = suite.main(["--v773-gpu-dir", str(r36), "--require-v773-gpu", "--v773"])
        self.assertEqual(rc, 0)
        parsed = json.loads(out_buf.getvalue())
        self.assertEqual(parsed["verdict"], "PASS", parsed["regressions"])
        self.assertEqual(parsed["summary"]["rounds_passed"], 1)

        r35_no_fgbattinfo = self._make_good_r35_v772()
        rep_miss = suite.verify_v740_live_suite(gpu_dir=r35_no_fgbattinfo, enable_v773=True)
        self.assertEqual(rep_miss["verdict"], "FAIL")
        self.assertTrue(any("SWEET FGBATTINFO V773" in msg for msg in rep_miss["regressions"]))

    def _make_good_r37_v774(self, extra_v774: list[str] | None = None) -> Path:
        tok_r37 = "f001778899aabbcc"
        v774_lines = extra_v774 if extra_v774 is not None else [
            "SWEET FB: display off",
            "SWEET FB BL SYNC: off=1 rc=0 duty=0 sleeps=1 wakes=0 faults=0",
            "SWEET FB: display on",
            "SWEET FB BL SYNC: off=0 rc=0 duty=1024 sleeps=1 wakes=1 faults=0",
            "SWEET HALL V741: lid=1 trans=1 poll_ok=4 cfg=0x00000003 io=0x00000000",
            "SWEET TSENS V742: ok=1 v=20/20 cpu=46.1 gpu=41.8 max=48.9 hw=2.3/2.3 poll=1 inv=0 oob=0",
            "SWEET CPUFREQ V743: ok=1 v=2/2 pwr=1900MHz(L=99,d=1) perf=2457MHz(L=128,d=1) lock=3 poll=1 inv=0 oob=0",
            "SWEET PWRTELE V744: ok=1 m=7 pon=0x01/0x00/0x02 smb=05/00/00/01/00/20 u=08 fg=86%/4185mV/-320mA p=1",
            "SWEET PMICRTC V745: ok=1 m=3 rtc=2769138 en=1 drift=+0 stale=0 alm=1/0/2772738 p=1",
            "SWEET VREG V746: ok=1 m=7 ibb=1/1/5500 lab=1/1/5500 s10=1/1 s13=1/1 s1=1/1 p=1 d=0/0/0",
            "SWEET PMICGPIO V747: ok=1 m=3 g5=1/1/0 g6=1/1/0 g20=1/0/1 g21=1/0/0 i1=1/1/0 i5=1/0/1 p=1 d=0/0",
            "SWEET VADC V748: ok=1 m=3 v31=1/01/6000 tm34=1/01/5800 rr245=1/01/4200 p=1 d=0/0",
            "SWEET TEMPALARM V749: ok=1 m=7 pm=1/0/0/105 pmi=1/0/0/115 pm8005=1/0/0/125 p=1 d=0/0/0",
            "SWEET COINCELL V750: ok=1 en=1 rset=2100 vset=3200 ptype=0x1c psub=0x01 p=1 d=0",
            "SWEET REVID V751: ok=1 m=7 pm=2.0/2.0/51:01 pmi=2.0/2.0/51:01 pm8005=1.0/1.0/51:01 p=1 d=0/0/0",
            "SWEET BCL V752: ok=1 en=1 ptype=16 psub=03 sts=01/00 cfg=81 vbat=3900mv ibat=800ma vmin=3705mv imax=1600ma lmh=16:04/00 p=1 d=0/0",
            "SWEET TYPEC V753: ok=1 ptype=13 psub=02 rt=10 cc=cc1 mode=ufp_1p5a apsd=dcp usbin=in/1500ma st4=51 iclo=02 p=1 d=0/0",
            "SWEET FLASH V754: ok=1 ptype=24 psub=01 st=00/00/00 rt=00 mod=0 ch=off flt=ok state=idle ires=00 strb=0/0/0 p=1 d=0",
            "SWEET BATIF V755: ok=1 ptype=09 psub=02 rt=00 pres=present alrt=ok state=ok ship=0 ocp=1/4 lb=1/a fet=1 msrc=alg+thm malg=5 p=1 d=0",
            "SWEET DCIN V756: ok=1 dcin=26/05 rt=00 in=00/none icl=1500mA aicl=1 otg=26/02 rt=00 st=00/off cmd=0 ilim=500mA p=1 d=0/0",
            "SWEET CHGR V757: ok=1 ptype=26 psub=01 rt=02 st=02/fast temp=ok err=none en=1 fcc=1500mA fv=4380mV p=1 d=0",
            "SWEET RRADC V758: ok=1 ptype=1b psub=01 en=80 st=01 rt=00 uv=5000mV ui=1178mA die=254dC chg=381dC skin=251dC p=1 d=0",
            "SWEET PON V759: ok=1 ptype=01 psub=04 rt=00 pon=10 warm=00 poff=02 flt=0000 off=80 keys=none p=1 d=0",
            "SWEET PDPHY V760: ok=1 ptype=28 psub=01 rt=00 en=0 cfg=02 role=snk/ufp rev=3.0 ff=21 rx=00/0 bist=00 p=1 d=0",
            "SWEET WLED V761: ok=1 ctrl=1a/01 sink=1b/01 en=1 flt=00 rt=00 ovp=1 ilim=4 fsw=11 cs=30 b0=2048 b1=2048 p=1 d=0",
            "SWEET LPG V762: ok=1 id=05/02 en=0 src=7 c3=05/00/24/0 c4=05/00/24/0 c5=05/00/24/0 p=1 d=0",
            "SWEET QNOVO V763: ok=1 id=26/01 rev=1.0 en=0 pt=00 ptt=0 err=00/00 rt=00 pe=00/00 p=1 d=0",
            "SWEET MISC V764: ok=1 id=0a/09 dig=2.1 ana=1.0 rt=00 p=1 d=0",
            "SWEET PMIPON V765: ok=1 id=01/05 g=2 pon=01 warm=00 poff=08 off=04 flt=00/00 s3=01 rt=02 p=1 d=0",
            "SWEET SMBMISC V766: ok=1 id=26/07 tr=04 icl=3c/3c/00 aicl=01 pp=91 wd=00 rt=00 p=1 d=0",
            "SWEET OTG V767: ok=1 id=26/02 rid=40/10/04 st=08 rt=00 p=1 d=0",
            "SWEET PM8005GPIO V768: ok=1 id=10/10 g1=01/10/01/05/00/01 g2=00/00/00/05/00/00 p=1 d=0",
            "SWEET ADCTM V769: ok=1 id=08/10 st=01/00/00 btm=8 cfg=01/00/03/a4 en=80 rt=00 p=1 d=0",
            "SWEET LPGLUT V770: ok=1 id=05/03 rev=2.1 rt=00 l0=0000 l1=0000 l2=0000 l3=0000 p=1 d=0",
            "SWEET FGMEMIF V771: ok=1 id=0d/0d rev=2.1 rt=01 arb=01 cfg=80/00 ima=00/00/00/00 p=1 d=0",
            "SWEET FGBATTSOC V772: ok=1 id=20/09 rev=2.1 rt=01 alg=02/00/00 msoc=dc/dc pct=86 p=1 d=0",
            "SWEET FGBATTINFO V773: ok=1 id=0d/11 rev=0.0 sts=01 rt=00 temp=012c esr=0080 vbat=4184mV ibat=-319mA p=1 d=0",
            "SWEET PM8005S1 V774: ok=1 id=1c/02 rev=0.0 sts=80 en=1 vok=1 mode=06 vset=752mV p=1 d=0",
        ]
        base: list[str] = []
        for l in _base_v740_periph_lines(tok_r37):
            if l.startswith("SWEET PERIPH V740:"):
                base.append(
                    "SWEET PERIPH V740: dt_hap=1 hap=1 rgb=1 hall=1 tsens=1 cpufreq=1 pwr=1 rtc=1 vreg=1 pmicgpio=1 vadc=1 tempalarm=1 coincell=1 revid=1 bcl=1 typec=1 flash=1 batif=1 dcin=1 chgr=1 rradc=1 pon=1 pdphy=1 wled=1 lpg=1 qnovo=1 misc=1 pmipon=1 smbmisc=1 otg=1"
                )
                base.append("SWEET PERIPH V740B: pm8005gpio=1 adctm=1 lpglut=1 fgmemif=1 fgbattsoc=1 fgbattinfo=1 pm8005s1=1")
            else:
                base.append(l)
        lines = base + _ux_turbo_lines() + v774_lines + _four_phase_return_lines(tok_r37)
        return _write_trial_dir(self.tmp / "gpu-v774-turbo-r1", tok_r37, lines)

    def test_69_v774_cli_flag_and_missing_pm8005s1_fail(self) -> None:
        r37 = self._make_good_r37_v774()
        out_buf = io.StringIO()
        with redirect_stdout(out_buf):
            rc = suite.main(["--v774-gpu-dir", str(r37), "--require-v774-gpu", "--v774"])
        self.assertEqual(rc, 0)
        parsed = json.loads(out_buf.getvalue())
        self.assertEqual(parsed["verdict"], "PASS", parsed["regressions"])
        self.assertEqual(parsed["summary"]["rounds_passed"], 1)

        r36_no_pm8005s1 = self._make_good_r36_v773()
        rep_miss = suite.verify_v740_live_suite(gpu_dir=r36_no_pm8005s1, enable_v774=True)
        self.assertEqual(rep_miss["verdict"], "FAIL")
        self.assertTrue(any("SWEET PM8005S1 V774" in msg for msg in rep_miss["regressions"]))

    def _make_good_r38_v775(self, extra_v775: list[str] | None = None) -> Path:
        tok_r38 = "a3b4c5d6e7f8091a"
        v775_lines = extra_v775 if extra_v775 is not None else [
            "SWEET FB: display off",
            "SWEET FB BL SYNC: off=1 rc=0 duty=0 sleeps=1 wakes=0 faults=0",
            "SWEET FB: display on",
            "SWEET FB BL SYNC: off=0 rc=0 duty=1024 sleeps=1 wakes=1 faults=0",
            "SWEET HALL V741: lid=1 trans=1 poll_ok=4 cfg=0x00000003 io=0x00000000",
            "SWEET TSENS V742: ok=1 v=20/20 cpu=46.1 gpu=41.8 max=48.9 hw=2.3/2.3 poll=1 inv=0 oob=0",
            "SWEET CPUFREQ V743: ok=1 v=2/2 pwr=1900MHz(L=99,d=1) perf=2457MHz(L=128,d=1) lock=3 poll=1 inv=0 oob=0",
            "SWEET PWRTELE V744: ok=1 m=7 pon=0x01/0x00/0x02 smb=05/00/00/01/00/20 u=08 fg=86%/4185mV/-320mA p=1",
            "SWEET PMICRTC V745: ok=1 m=3 rtc=2769138 en=1 drift=+0 stale=0 alm=1/0/2772738 p=1",
            "SWEET VREG V746: ok=1 m=7 ibb=1/1/5500 lab=1/1/5500 s10=1/1 s13=1/1 s1=1/1 p=1 d=0/0/0",
            "SWEET PMICGPIO V747: ok=1 m=3 g5=1/1/0 g6=1/1/0 g20=1/0/1 g21=1/0/0 i1=1/1/0 i5=1/0/1 p=1 d=0/0",
            "SWEET VADC V748: ok=1 m=3 v31=1/01/6000 tm34=1/01/5800 rr245=1/01/4200 p=1 d=0/0",
            "SWEET TEMPALARM V749: ok=1 m=7 pm=1/0/0/105 pmi=1/0/0/115 pm8005=1/0/0/125 p=1 d=0/0/0",
            "SWEET COINCELL V750: ok=1 en=1 rset=2100 vset=3200 ptype=0x1c psub=0x01 p=1 d=0",
            "SWEET REVID V751: ok=1 m=7 pm=2.0/2.0/51:01 pmi=2.0/2.0/51:01 pm8005=1.0/1.0/51:01 p=1 d=0/0/0",
            "SWEET BCL V752: ok=1 en=1 ptype=16 psub=03 sts=01/00 cfg=81 vbat=3900mv ibat=800ma vmin=3705mv imax=1600ma lmh=16:04/00 p=1 d=0/0",
            "SWEET TYPEC V753: ok=1 ptype=13 psub=02 rt=10 cc=cc1 mode=ufp_1p5a apsd=dcp usbin=in/1500ma st4=51 iclo=02 p=1 d=0/0",
            "SWEET FLASH V754: ok=1 ptype=24 psub=01 st=00/00/00 rt=00 mod=0 ch=off flt=ok state=idle ires=00 strb=0/0/0 p=1 d=0",
            "SWEET BATIF V755: ok=1 ptype=09 psub=02 rt=00 pres=present alrt=ok state=ok ship=0 ocp=1/4 lb=1/a fet=1 msrc=alg+thm malg=5 p=1 d=0",
            "SWEET DCIN V756: ok=1 dcin=26/05 rt=00 in=00/none icl=1500mA aicl=1 otg=26/02 rt=00 st=00/off cmd=0 ilim=500mA p=1 d=0/0",
            "SWEET CHGR V757: ok=1 ptype=26 psub=01 rt=02 st=02/fast temp=ok err=none en=1 fcc=1500mA fv=4380mV p=1 d=0",
            "SWEET RRADC V758: ok=1 ptype=1b psub=01 en=80 st=01 rt=00 uv=5000mV ui=1178mA die=254dC chg=381dC skin=251dC p=1 d=0",
            "SWEET PON V759: ok=1 ptype=01 psub=04 rt=00 pon=10 warm=00 poff=02 flt=0000 off=80 keys=none p=1 d=0",
            "SWEET PDPHY V760: ok=1 ptype=28 psub=01 rt=00 en=0 cfg=02 role=snk/ufp rev=3.0 ff=21 rx=00/0 bist=00 p=1 d=0",
            "SWEET WLED V761: ok=1 ctrl=1a/01 sink=1b/01 en=1 flt=00 rt=00 ovp=1 ilim=4 fsw=11 cs=30 b0=2048 b1=2048 p=1 d=0",
            "SWEET LPG V762: ok=1 id=05/02 en=0 src=7 c3=05/00/24/0 c4=05/00/24/0 c5=05/00/24/0 p=1 d=0",
            "SWEET QNOVO V763: ok=1 id=26/01 rev=1.0 en=0 pt=00 ptt=0 err=00/00 rt=00 pe=00/00 p=1 d=0",
            "SWEET MISC V764: ok=1 id=0a/09 dig=2.1 ana=1.0 rt=00 p=1 d=0",
            "SWEET PMIPON V765: ok=1 id=01/05 g=2 pon=01 warm=00 poff=08 off=04 flt=00/00 s3=01 rt=02 p=1 d=0",
            "SWEET SMBMISC V766: ok=1 id=26/07 tr=04 icl=3c/3c/00 aicl=01 pp=91 wd=00 rt=00 p=1 d=0",
            "SWEET OTG V767: ok=1 id=26/02 rid=40/10/04 st=08 rt=00 p=1 d=0",
            "SWEET PM8005GPIO V768: ok=1 id=10/10 g1=01/10/01/05/00/01 g2=00/00/00/05/00/00 p=1 d=0",
            "SWEET ADCTM V769: ok=1 id=08/10 st=01/00/00 btm=8 cfg=01/00/03/a4 en=80 rt=00 p=1 d=0",
            "SWEET LPGLUT V770: ok=1 id=05/03 rev=2.1 rt=00 l0=0000 l1=0000 l2=0000 l3=0000 p=1 d=0",
            "SWEET FGMEMIF V771: ok=1 id=0d/0d rev=2.1 rt=01 arb=01 cfg=80/00 ima=00/00/00/00 p=1 d=0",
            "SWEET FGBATTSOC V772: ok=1 id=20/09 rev=2.1 rt=01 alg=02/00/00 msoc=dc/dc pct=86 p=1 d=0",
            "SWEET FGBATTINFO V773: ok=1 id=0d/11 rev=0.0 sts=01 rt=00 temp=012c esr=0080 vbat=4184mV ibat=-319mA p=1 d=0",
            "SWEET PM8005S1 V774: ok=1 id=1c/02 rev=0.0 sts=80 en=1 vok=1 mode=06 vset=752mV p=1 d=0",
            "SWEET PM8005TA V775: ok=1 id=09/08 rev=1.0 sts=00 rt=00 stg=0 alm=0 en=1 sd=81/00 thr=115C asd=1 p=1 d=0",
        ]
        base: list[str] = []
        for l in _base_v740_periph_lines(tok_r38):
            if l.startswith("SWEET PERIPH V740:"):
                base.append(
                    "SWEET PERIPH V740: dt_hap=1 hap=1 rgb=1 hall=1 tsens=1 cpufreq=1 pwr=1 rtc=1 vreg=1 pmicgpio=1 vadc=1 tempalarm=1 coincell=1 revid=1 bcl=1 typec=1 flash=1 batif=1 dcin=1 chgr=1 rradc=1 pon=1 pdphy=1 wled=1 lpg=1 qnovo=1 misc=1 pmipon=1 smbmisc=1 otg=1"
                )
                base.append("SWEET PERIPH V740B: pm8005gpio=1 adctm=1 lpglut=1 fgmemif=1 fgbattsoc=1 fgbattinfo=1 pm8005s1=1 pm8005ta=1")
            else:
                base.append(l)
        lines = base + _ux_turbo_lines() + v775_lines + _four_phase_return_lines(tok_r38)
        return _write_trial_dir(self.tmp / "gpu-v775-turbo-r1", tok_r38, lines)

    def test_70_v775_cli_flag_and_missing_pm8005ta_fail(self) -> None:
        r38 = self._make_good_r38_v775()
        out_buf = io.StringIO()
        with redirect_stdout(out_buf):
            rc = suite.main(["--v775-gpu-dir", str(r38), "--require-v775-gpu", "--v775"])
        self.assertEqual(rc, 0)
        parsed = json.loads(out_buf.getvalue())
        self.assertEqual(parsed["verdict"], "PASS", parsed["regressions"])
        self.assertEqual(parsed["summary"]["rounds_passed"], 1)

        r37_no_pm8005ta = self._make_good_r37_v774()
        rep_miss = suite.verify_v740_live_suite(gpu_dir=r37_no_pm8005ta, enable_v775=True)
        self.assertEqual(rep_miss["verdict"], "FAIL")
        self.assertTrue(any("SWEET PM8005TA V775" in msg for msg in rep_miss["regressions"]))

    def _make_good_r39_v776(self) -> Path:
        tok_r39 = "9a8b7c6d5e4f3012"
        v776_lines = [
            "SWEET FB: display off",
            "SWEET FB BL SYNC: off=1 rc=0 duty=0 sleeps=1 wakes=0 faults=0",
            "SWEET FB: display on",
            "SWEET FB BL SYNC: off=0 rc=0 duty=1024 sleeps=1 wakes=1 faults=0",
            "SWEET HALL V741: lid=1 trans=1 poll_ok=4 cfg=0x00000003 io=0x00000000",
            "SWEET TSENS V742: ok=1 v=20/20 cpu=46.1 gpu=41.8 max=48.9 hw=2.3/2.3 poll=1 inv=0 oob=0",
            "SWEET CPUFREQ V743: ok=1 v=2/2 pwr=1900MHz(L=99,d=1) perf=2457MHz(L=128,d=1) lock=3 poll=1 inv=0 oob=0",
            "SWEET PWRTELE V744: ok=1 m=7 pon=0x01/0x00/0x02 smb=05/00/00/01/00/20 u=08 fg=86%/4185mV/-320mA p=1",
            "SWEET PMICRTC V745: ok=1 m=3 rtc=2769138 en=1 drift=+0 stale=0 alm=1/0/2772738 p=1",
            "SWEET VREG V746: ok=1 m=7 ibb=1/1/5500 lab=1/1/5500 s10=1/1 s13=1/1 s1=1/1 p=1 d=0/0/0",
            "SWEET PMICGPIO V747: ok=1 m=3 g5=1/1/0 g6=1/1/0 g20=1/0/1 g21=1/0/0 i1=1/1/0 i5=1/0/1 p=1 d=0/0",
            "SWEET VADC V748: ok=1 m=3 v31=1/01/6000 tm34=1/01/5800 rr245=1/01/4200 p=1 d=0/0",
            "SWEET TEMPALARM V749: ok=1 m=7 pm=1/0/0/105 pmi=1/0/0/115 pm8005=1/0/0/125 p=1 d=0/0/0",
            "SWEET COINCELL V750: ok=1 en=1 rset=2100 vset=3200 ptype=0x1c psub=0x01 p=1 d=0",
            "SWEET REVID V751: ok=1 m=7 pm=2.0/2.0/51:01 pmi=2.0/2.0/51:01 pm8005=1.0/1.0/51:01 p=1 d=0/0/0",
            "SWEET BCL V752: ok=1 en=1 ptype=16 psub=03 sts=01/00 cfg=81 vbat=3900mv ibat=800ma vmin=3705mv imax=1600ma lmh=16:04/00 p=1 d=0/0",
            "SWEET TYPEC V753: ok=1 ptype=13 psub=02 rt=10 cc=cc1 mode=ufp_1p5a apsd=dcp usbin=in/1500ma st4=51 iclo=02 p=1 d=0/0",
            "SWEET FLASH V754: ok=1 ptype=24 psub=01 st=00/00/00 rt=00 mod=0 ch=off flt=ok state=idle ires=00 strb=0/0/0 p=1 d=0",
            "SWEET BATIF V755: ok=1 ptype=09 psub=02 rt=00 pres=present alrt=ok state=ok ship=0 ocp=1/4 lb=1/a fet=1 msrc=alg+thm malg=5 p=1 d=0",
            "SWEET DCIN V756: ok=1 dcin=26/05 rt=00 in=00/none icl=1500mA aicl=1 otg=26/02 rt=00 st=00/off cmd=0 ilim=500mA p=1 d=0/0",
            "SWEET CHGR V757: ok=1 ptype=26 psub=01 rt=02 st=02/fast temp=ok err=none en=1 fcc=1500mA fv=4380mV p=1 d=0",
            "SWEET RRADC V758: ok=1 ptype=1b psub=01 en=80 st=01 rt=00 uv=5000mV ui=1178mA die=254dC chg=381dC skin=251dC p=1 d=0",
            "SWEET PON V759: ok=1 ptype=01 psub=04 rt=00 pon=10 warm=00 poff=02 flt=0000 off=80 keys=none p=1 d=0",
            "SWEET PDPHY V760: ok=1 ptype=28 psub=01 rt=00 en=0 cfg=02 role=snk/ufp rev=3.0 ff=21 rx=00/0 bist=00 p=1 d=0",
            "SWEET WLED V761: ok=1 ctrl=1a/01 sink=1b/01 en=1 flt=00 rt=00 ovp=1 ilim=4 fsw=11 cs=30 b0=2048 b1=2048 p=1 d=0",
            "SWEET LPG V762: ok=1 id=05/02 en=0 src=7 c3=05/00/24/0 c4=05/00/24/0 c5=05/00/24/0 p=1 d=0",
            "SWEET QNOVO V763: ok=1 id=26/01 rev=1.0 en=0 pt=00 ptt=0 err=00/00 rt=00 pe=00/00 p=1 d=0",
            "SWEET MISC V764: ok=1 id=0a/09 dig=2.1 ana=1.0 rt=00 p=1 d=0",
            "SWEET PMIPON V765: ok=1 id=01/05 g=2 pon=01 warm=00 poff=08 off=04 flt=00/00 s3=01 rt=02 p=1 d=0",
            "SWEET SMBMISC V766: ok=1 id=26/07 tr=04 icl=3c/3c/00 aicl=01 pp=91 wd=00 rt=00 p=1 d=0",
            "SWEET OTG V767: ok=1 id=26/02 rid=40/10/04 st=08 rt=00 p=1 d=0",
            "SWEET PM8005GPIO V768: ok=1 id=10/10 g1=01/10/01/05/00/01 g2=00/00/00/05/00/00 p=1 d=0",
            "SWEET ADCTM V769: ok=1 id=08/10 st=01/00/00 btm=8 cfg=01/00/03/a4 en=80 rt=00 p=1 d=0",
            "SWEET LPGLUT V770: ok=1 id=05/03 rev=2.1 rt=00 l0=0000 l1=0000 l2=0000 l3=0000 p=1 d=0",
            "SWEET FGMEMIF V771: ok=1 id=0d/0d rev=2.1 rt=01 arb=01 cfg=80/00 ima=00/00/00/00 p=1 d=0",
            "SWEET FGBATTSOC V772: ok=1 id=20/09 rev=2.1 rt=01 alg=02/00/00 msoc=dc/dc pct=86 p=1 d=0",
            "SWEET FGBATTINFO V773: ok=1 id=0d/11 rev=0.0 sts=01 rt=00 temp=012c esr=0080 vbat=4184mV ibat=-319mA p=1 d=0",
            "SWEET PM8005S1 V774: ok=1 id=1c/02 rev=0.0 sts=80 en=1 vok=1 mode=06 vset=752mV p=1 d=0",
            "SWEET PM8005TA V775: ok=1 id=09/08 rev=1.0 sts=00 rt=00 stg=0 alm=0 en=1 sd=81/00 thr=115C asd=1 p=1 d=0",
            "SWEET PMI8998TA V776: ok=1 id=09/08 rev=1.0 sts=00 rt=00 stg=0 alm=0 en=1 sd=81/00 thr=115C asd=1 p=1 d=0",
        ]
        base: list[str] = []
        for l in _base_v740_periph_lines(tok_r39):
            if l.startswith("SWEET PERIPH V740:"):
                base.append(
                    "SWEET PERIPH V740: dt_hap=1 hap=1 rgb=1 hall=1 tsens=1 cpufreq=1 pwr=1 rtc=1 vreg=1 pmicgpio=1 vadc=1 tempalarm=1 coincell=1 revid=1 bcl=1 typec=1 flash=1 batif=1 dcin=1 chgr=1 rradc=1 pon=1 pdphy=1 wled=1 lpg=1 qnovo=1 misc=1 pmipon=1 smbmisc=1 otg=1"
                )
                base.append("SWEET PERIPH V740B: pm8005gpio=1 adctm=1 lpglut=1 fgmemif=1 fgbattsoc=1 fgbattinfo=1 pm8005s1=1 pm8005ta=1 pmi8998ta=1")
            else:
                base.append(l)
        lines = base + _ux_turbo_lines() + v776_lines + _four_phase_return_lines(tok_r39)
        return _write_trial_dir(self.tmp / "gpu-v776-turbo-r1", tok_r39, lines)

    def test_71_v776_cli_flag_and_missing_pmi8998ta_fail(self) -> None:
        r39 = self._make_good_r39_v776()
        out_buf = io.StringIO()
        with redirect_stdout(out_buf):
            rc = suite.main(["--v776-gpu-dir", str(r39), "--require-v776-gpu", "--v776"])
        self.assertEqual(rc, 0)
        parsed = json.loads(out_buf.getvalue())
        self.assertEqual(parsed["verdict"], "PASS", parsed["regressions"])
        self.assertEqual(parsed["summary"]["rounds_passed"], 1)

        r38_no_pmi8998ta = self._make_good_r38_v775()
        rep_miss = suite.verify_v740_live_suite(gpu_dir=r38_no_pmi8998ta, enable_v776=True)
        self.assertEqual(rep_miss["verdict"], "FAIL")
        self.assertTrue(any("SWEET PMI8998TA V776" in msg for msg in rep_miss["regressions"]))


    def _make_good_r40_v777(self) -> Path:
        tok_r40 = "8b7c6d5e4f30129a"
        v777_lines = [
            "SWEET FB: display off",
            "SWEET FB BL SYNC: off=1 rc=0 duty=0 sleeps=1 wakes=0 faults=0",
            "SWEET FB: display on",
            "SWEET FB BL SYNC: off=0 rc=0 duty=1024 sleeps=1 wakes=1 faults=0",
            "SWEET HALL V741: lid=1 trans=1 poll_ok=4 cfg=0x00000003 io=0x00000000",
            "SWEET TSENS V742: ok=1 v=20/20 cpu=46.1 gpu=41.8 max=48.9 hw=2.3/2.3 poll=1 inv=0 oob=0",
            "SWEET CPUFREQ V743: ok=1 v=2/2 pwr=1900MHz(L=99,d=1) perf=2457MHz(L=128,d=1) lock=3 poll=1 inv=0 oob=0",
            "SWEET PWRTELE V744: ok=1 m=7 pon=0x01/0x00/0x02 smb=05/00/00/01/00/20 u=08 fg=86%/4185mV/-320mA p=1",
            "SWEET PMICRTC V745: ok=1 m=3 rtc=2769138 en=1 drift=+0 stale=0 alm=1/0/2772738 p=1",
            "SWEET VREG V746: ok=1 m=7 ibb=1/1/5500 lab=1/1/5500 s10=1/1 s13=1/1 s1=1/1 p=1 d=0/0/0",
            "SWEET PMICGPIO V747: ok=1 m=3 g5=1/1/0 g6=1/1/0 g20=1/0/1 g21=1/0/0 i1=1/1/0 i5=1/0/1 p=1 d=0/0",
            "SWEET VADC V748: ok=1 m=3 v31=1/01/6000 tm34=1/01/5800 rr245=1/01/4200 p=1 d=0/0",
            "SWEET TEMPALARM V749: ok=1 m=7 pm=1/0/0/105 pmi=1/0/0/115 pm8005=1/0/0/125 p=1 d=0/0/0",
            "SWEET COINCELL V750: ok=1 en=1 rset=2100 vset=3200 ptype=0x1c psub=0x01 p=1 d=0",
            "SWEET REVID V751: ok=1 m=7 pm=2.0/2.0/51:01 pmi=2.0/2.0/51:01 pm8005=1.0/1.0/51:01 p=1 d=0/0/0",
            "SWEET BCL V752: ok=1 en=1 ptype=16 psub=03 sts=01/00 cfg=81 vbat=3900mv ibat=800ma vmin=3705mv imax=1600ma lmh=16:04/00 p=1 d=0/0",
            "SWEET TYPEC V753: ok=1 ptype=13 psub=02 rt=10 cc=cc1 mode=ufp_1p5a apsd=dcp usbin=in/1500ma st4=51 iclo=02 p=1 d=0/0",
            "SWEET FLASH V754: ok=1 ptype=24 psub=01 st=00/00/00 rt=00 mod=0 ch=off flt=ok state=idle ires=00 strb=0/0/0 p=1 d=0",
            "SWEET BATIF V755: ok=1 ptype=09 psub=02 rt=00 pres=present alrt=ok state=ok ship=0 ocp=1/4 lb=1/a fet=1 msrc=alg+thm malg=5 p=1 d=0",
            "SWEET DCIN V756: ok=1 dcin=26/05 rt=00 in=00/none icl=1500mA aicl=1 otg=26/02 rt=00 st=00/off cmd=0 ilim=500mA p=1 d=0/0",
            "SWEET CHGR V757: ok=1 ptype=26 psub=01 rt=02 st=02/fast temp=ok err=none en=1 fcc=1500mA fv=4380mV p=1 d=0",
            "SWEET RRADC V758: ok=1 ptype=1b psub=01 en=80 st=01 rt=00 uv=5000mV ui=1178mA die=254dC chg=381dC skin=251dC p=1 d=0",
            "SWEET PON V759: ok=1 ptype=01 psub=04 rt=00 pon=10 warm=00 poff=02 flt=0000 off=80 keys=none p=1 d=0",
            "SWEET PDPHY V760: ok=1 ptype=28 psub=01 rt=00 en=0 cfg=02 role=snk/ufp rev=3.0 ff=21 rx=00/0 bist=00 p=1 d=0",
            "SWEET WLED V761: ok=1 ctrl=1a/01 sink=1b/01 en=1 flt=00 rt=00 ovp=1 ilim=4 fsw=11 cs=30 b0=2048 b1=2048 p=1 d=0",
            "SWEET LPG V762: ok=1 id=05/02 en=0 src=7 c3=05/00/24/0 c4=05/00/24/0 c5=05/00/24/0 p=1 d=0",
            "SWEET QNOVO V763: ok=1 id=26/01 rev=1.0 en=0 pt=00 ptt=0 err=00/00 rt=00 pe=00/00 p=1 d=0",
            "SWEET MISC V764: ok=1 id=0a/09 dig=2.1 ana=1.0 rt=00 p=1 d=0",
            "SWEET PMIPON V765: ok=1 id=01/05 g=2 pon=01 warm=00 poff=08 off=04 flt=00/00 s3=01 rt=02 p=1 d=0",
            "SWEET SMBMISC V766: ok=1 id=26/07 tr=04 icl=3c/3c/00 aicl=01 pp=91 wd=00 rt=00 p=1 d=0",
            "SWEET OTG V767: ok=1 id=26/02 rid=40/10/04 st=08 rt=00 p=1 d=0",
            "SWEET PM8005GPIO V768: ok=1 id=10/10 g1=01/10/01/05/00/01 g2=00/00/00/05/00/00 p=1 d=0",
            "SWEET ADCTM V769: ok=1 id=08/10 st=01/00/00 btm=8 cfg=01/00/03/a4 en=80 rt=00 p=1 d=0",
            "SWEET LPGLUT V770: ok=1 id=05/03 rev=2.1 rt=00 l0=0000 l1=0000 l2=0000 l3=0000 p=1 d=0",
            "SWEET FGMEMIF V771: ok=1 id=0d/0d rev=2.1 rt=01 arb=01 cfg=80/00 ima=00/00/00/00 p=1 d=0",
            "SWEET FGBATTSOC V772: ok=1 id=20/09 rev=2.1 rt=01 alg=02/00/00 msoc=dc/dc pct=86 p=1 d=0",
            "SWEET FGBATTINFO V773: ok=1 id=0d/11 rev=0.0 sts=01 rt=00 temp=012c esr=0080 vbat=4184mV ibat=-319mA p=1 d=0",
            "SWEET PM8005S1 V774: ok=1 id=1c/02 rev=0.0 sts=80 en=1 vok=1 mode=06 vset=752mV p=1 d=0",
            "SWEET PM8005TA V775: ok=1 id=09/08 rev=1.0 sts=00 rt=00 stg=0 alm=0 en=1 sd=81/00 thr=115C asd=1 p=1 d=0",
            "SWEET PMI8998TA V776: ok=1 id=09/08 rev=1.0 sts=00 rt=00 stg=0 alm=0 en=1 sd=81/00 thr=115C asd=1 p=1 d=0",
            "SWEET PM8998TA V777: ok=1 id=09/08 rev=1.0 sts=00 rt=00 stg=0 alm=0 en=1 sd=81/00 thr=115C asd=1 p=1 d=0",
        ]
        base: list[str] = []
        for l in _base_v740_periph_lines(tok_r40):
            if l.startswith("SWEET PERIPH V740:"):
                base.append(
                    "SWEET PERIPH V740: dt_hap=1 hap=1 rgb=1 hall=1 tsens=1 cpufreq=1 pwr=1 rtc=1 vreg=1 pmicgpio=1 vadc=1 tempalarm=1 coincell=1 revid=1 bcl=1 typec=1 flash=1 batif=1 dcin=1 chgr=1 rradc=1 pon=1 pdphy=1 wled=1 lpg=1 qnovo=1 misc=1 pmipon=1 smbmisc=1 otg=1"
                )
                base.append("SWEET PERIPH V740B: pm8005gpio=1 adctm=1 lpglut=1 fgmemif=1 fgbattsoc=1 fgbattinfo=1 pm8005s1=1 pm8005ta=1 pmi8998ta=1 pm8998ta=1")
            else:
                base.append(l)
        lines = base + _ux_turbo_lines() + v777_lines + _four_phase_return_lines(tok_r40)
        return _write_trial_dir(self.tmp / "gpu-v777-turbo-r1", tok_r40, lines)

    def test_72_v777_cli_flag_and_missing_pm8998ta_fail(self) -> None:
        r40 = self._make_good_r40_v777()
        out_buf = io.StringIO()
        with redirect_stdout(out_buf):
            rc = suite.main(["--v777-gpu-dir", str(r40), "--require-v777-gpu", "--v777"])
        self.assertEqual(rc, 0)
        parsed = json.loads(out_buf.getvalue())
        self.assertEqual(parsed["verdict"], "PASS", parsed["regressions"])
        self.assertEqual(parsed["summary"]["rounds_passed"], 1)

        r39_no_pm8998ta = self._make_good_r39_v776()
        rep_miss = suite.verify_v740_live_suite(gpu_dir=r39_no_pm8998ta, enable_v777=True)
        self.assertEqual(rep_miss["verdict"], "FAIL")
        self.assertTrue(any("SWEET PM8998TA V777" in msg for msg in rep_miss["regressions"]))

    def _make_good_r41_v778(self) -> Path:
        tok_r41 = "9c8d7e6f504123ab"
        v778_lines = [
            "SWEET FB: display off",
            "SWEET FB BL SYNC: off=1 rc=0 duty=0 sleeps=1 wakes=0 faults=0",
            "SWEET FB: display on",
            "SWEET FB BL SYNC: off=0 rc=0 duty=1024 sleeps=1 wakes=1 faults=0",
            "SWEET HALL V741: lid=1 trans=1 poll_ok=4 cfg=0x00000003 io=0x00000000",
            "SWEET TSENS V742: ok=1 v=20/20 cpu=46.1 gpu=41.8 max=48.9 hw=2.3/2.3 poll=1 inv=0 oob=0",
            "SWEET CPUFREQ V743: ok=1 v=2/2 pwr=1900MHz(L=99,d=1) perf=2457MHz(L=128,d=1) lock=3 poll=1 inv=0 oob=0",
            "SWEET PWRTELE V744: ok=1 m=7 pon=0x01/0x00/0x02 smb=05/00/00/01/00/20 u=08 fg=86%/4185mV/-320mA p=1",
            "SWEET PMICRTC V745: ok=1 m=3 rtc=2769138 en=1 drift=+0 stale=0 alm=1/0/2772738 p=1",
            "SWEET VREG V746: ok=1 m=7 ibb=1/1/5500 lab=1/1/5500 s10=1/1 s13=1/1 s1=1/1 p=1 d=0/0/0",
            "SWEET PMICGPIO V747: ok=1 m=3 g5=1/1/0 g6=1/1/0 g20=1/0/1 g21=1/0/0 i1=1/1/0 i5=1/0/1 p=1 d=0/0",
            "SWEET VADC V748: ok=1 m=3 v31=1/01/6000 tm34=1/01/5800 rr245=1/01/4200 p=1 d=0/0",
            "SWEET TEMPALARM V749: ok=1 m=7 pm=1/0/0/105 pmi=1/0/0/115 pm8005=1/0/0/125 p=1 d=0/0/0",
            "SWEET COINCELL V750: ok=1 en=1 rset=2100 vset=3200 ptype=0x1c psub=0x01 p=1 d=0",
            "SWEET REVID V751: ok=1 m=7 pm=2.0/2.0/51:01 pmi=2.0/2.0/51:01 pm8005=1.0/1.0/51:01 p=1 d=0/0/0",
            "SWEET BCL V752: ok=1 en=1 ptype=16 psub=03 sts=01/00 cfg=81 vbat=3900mv ibat=800ma vmin=3705mv imax=1600ma lmh=16:04/00 p=1 d=0/0",
            "SWEET TYPEC V753: ok=1 ptype=13 psub=02 rt=10 cc=cc1 mode=ufp_1p5a apsd=dcp usbin=in/1500ma st4=51 iclo=02 p=1 d=0/0",
            "SWEET FLASH V754: ok=1 ptype=24 psub=01 st=00/00/00 rt=00 mod=0 ch=off flt=ok state=idle ires=00 strb=0/0/0 p=1 d=0",
            "SWEET BATIF V755: ok=1 ptype=09 psub=02 rt=00 pres=present alrt=ok state=ok ship=0 ocp=1/4 lb=1/a fet=1 msrc=alg+thm malg=5 p=1 d=0",
            "SWEET DCIN V756: ok=1 dcin=26/05 rt=00 in=00/none icl=1500mA aicl=1 otg=26/02 rt=00 st=00/off cmd=0 ilim=500mA p=1 d=0/0",
            "SWEET CHGR V757: ok=1 ptype=26 psub=01 rt=02 st=02/fast temp=ok err=none en=1 fcc=1500mA fv=4380mV p=1 d=0",
            "SWEET RRADC V758: ok=1 ptype=1b psub=01 en=80 st=01 rt=00 uv=5000mV ui=1178mA die=254dC chg=381dC skin=251dC p=1 d=0",
            "SWEET PON V759: ok=1 ptype=01 psub=04 rt=00 pon=10 warm=00 poff=02 flt=0000 off=80 keys=none p=1 d=0",
            "SWEET PDPHY V760: ok=1 ptype=28 psub=01 rt=00 en=0 cfg=02 role=snk/ufp rev=3.0 ff=21 rx=00/0 bist=00 p=1 d=0",
            "SWEET WLED V761: ok=1 ctrl=1a/01 sink=1b/01 en=1 flt=00 rt=00 ovp=1 ilim=4 fsw=11 cs=30 b0=2048 b1=2048 p=1 d=0",
            "SWEET LPG V762: ok=1 id=05/02 en=0 src=7 c3=05/00/24/0 c4=05/00/24/0 c5=05/00/24/0 p=1 d=0",
            "SWEET QNOVO V763: ok=1 id=26/01 rev=1.0 en=0 pt=00 ptt=0 err=00/00 rt=00 pe=00/00 p=1 d=0",
            "SWEET MISC V764: ok=1 id=0a/09 dig=2.1 ana=1.0 rt=00 p=1 d=0",
            "SWEET PMIPON V765: ok=1 id=01/05 g=2 pon=01 warm=00 poff=08 off=04 flt=00/00 s3=01 rt=02 p=1 d=0",
            "SWEET SMBMISC V766: ok=1 id=26/07 tr=04 icl=3c/3c/00 aicl=01 pp=91 wd=00 rt=00 p=1 d=0",
            "SWEET OTG V767: ok=1 id=26/02 rid=40/10/04 st=08 rt=00 p=1 d=0",
            "SWEET PM8005GPIO V768: ok=1 id=10/10 g1=01/10/01/05/00/01 g2=00/00/00/05/00/00 p=1 d=0",
            "SWEET ADCTM V769: ok=1 id=08/10 st=01/00/00 btm=8 cfg=01/00/03/a4 en=80 rt=00 p=1 d=0",
            "SWEET LPGLUT V770: ok=1 id=05/03 rev=2.1 rt=00 l0=0000 l1=0000 l2=0000 l3=0000 p=1 d=0",
            "SWEET FGMEMIF V771: ok=1 id=0d/0d rev=2.1 rt=01 arb=01 cfg=80/00 ima=00/00/00/00 p=1 d=0",
            "SWEET FGBATTSOC V772: ok=1 id=20/09 rev=2.1 rt=01 alg=02/00/00 msoc=dc/dc pct=86 p=1 d=0",
            "SWEET FGBATTINFO V773: ok=1 id=0d/11 rev=0.0 sts=01 rt=00 temp=012c esr=0080 vbat=4184mV ibat=-319mA p=1 d=0",
            "SWEET PM8005S1 V774: ok=1 id=1c/02 rev=0.0 sts=80 en=1 vok=1 mode=06 vset=752mV p=1 d=0",
            "SWEET PM8005TA V775: ok=1 id=09/08 rev=1.0 sts=00 rt=00 stg=0 alm=0 en=1 sd=81/00 thr=115C asd=1 p=1 d=0",
            "SWEET PMI8998TA V776: ok=1 id=09/08 rev=1.0 sts=00 rt=00 stg=0 alm=0 en=1 sd=81/00 thr=115C asd=1 p=1 d=0",
            "SWEET PM8998TA V777: ok=1 id=09/08 rev=1.0 sts=00 rt=00 stg=0 alm=0 en=1 sd=81/00 thr=115C asd=1 p=1 d=0",
            "SWEET PM8998S10 V778: ok=1 id=1c/0a rev=0.1 sts=84 en=1 vok=1 mode=06 vset=752mV p=1 d=0",
        ]
        base: list[str] = []
        for l in _base_v740_periph_lines(tok_r41):
            if l.startswith("SWEET PERIPH V740:"):
                base.append(
                    "SWEET PERIPH V740: dt_hap=1 hap=1 rgb=1 hall=1 tsens=1 cpufreq=1 pwr=1 rtc=1 vreg=1 pmicgpio=1 vadc=1 tempalarm=1 coincell=1 revid=1 bcl=1 typec=1 flash=1 batif=1 dcin=1 chgr=1 rradc=1 pon=1 pdphy=1 wled=1 lpg=1 qnovo=1 misc=1 pmipon=1 smbmisc=1 otg=1"
                )
                base.append("SWEET PERIPH V740B: pm8005gpio=1 adctm=1 lpglut=1 fgmemif=1 fgbattsoc=1 fgbattinfo=1 pm8005s1=1 pm8005ta=1 pmi8998ta=1 pm8998ta=1 pm8998s10=1")
            else:
                base.append(l)
        lines = base + _ux_turbo_lines() + v778_lines + _four_phase_return_lines(tok_r41)
        return _write_trial_dir(self.tmp / "gpu-v778-turbo-r1", tok_r41, lines)

    def test_73_v778_cli_flag_and_missing_pm8998s10_fail(self) -> None:
        r41 = self._make_good_r41_v778()
        out_buf = io.StringIO()
        with redirect_stdout(out_buf):
            rc = suite.main(["--v778-gpu-dir", str(r41), "--require-v778-gpu", "--v778"])
        self.assertEqual(rc, 0)
        parsed = json.loads(out_buf.getvalue())
        self.assertEqual(parsed["verdict"], "PASS", parsed["regressions"])
        self.assertEqual(parsed["summary"]["rounds_passed"], 1)

        r40_no_pm8998s10 = self._make_good_r40_v777()
        rep_miss = suite.verify_v740_live_suite(gpu_dir=r40_no_pm8998s10, enable_v778=True)
        self.assertEqual(rep_miss["verdict"], "FAIL")
        self.assertTrue(any("SWEET PM8998S10 V778" in msg for msg in rep_miss["regressions"]))

    def _make_good_r42_v779(self) -> Path:
        tok_r42 = "8b7c6d5e413209fa"
        v779_lines = [
            "SWEET FB: display off",
            "SWEET FB BL SYNC: off=1 rc=0 duty=0 sleeps=1 wakes=0 faults=0",
            "SWEET FB: display on",
            "SWEET FB BL SYNC: off=0 rc=0 duty=1024 sleeps=1 wakes=1 faults=0",
            "SWEET HALL V741: lid=1 trans=1 poll_ok=4 cfg=0x00000003 io=0x00000000",
            "SWEET TSENS V742: ok=1 v=20/20 cpu=46.1 gpu=41.8 max=48.9 hw=2.3/2.3 poll=1 inv=0 oob=0",
            "SWEET CPUFREQ V743: ok=1 v=2/2 pwr=1900MHz(L=99,d=1) perf=2457MHz(L=128,d=1) lock=3 poll=1 inv=0 oob=0",
            "SWEET PWRTELE V744: ok=1 m=7 pon=0x01/0x00/0x02 smb=05/00/00/01/00/20 u=08 fg=86%/4185mV/-320mA p=1",
            "SWEET PMICRTC V745: ok=1 m=3 rtc=2769138 en=1 drift=+0 stale=0 alm=1/0/2772738 p=1",
            "SWEET VREG V746: ok=1 m=7 ibb=1/1/5500 lab=1/1/5500 s10=1/1 s13=1/1 s1=1/1 p=1 d=0/0/0",
            "SWEET PMICGPIO V747: ok=1 m=3 g5=1/1/0 g6=1/1/0 g20=1/0/1 g21=1/0/0 i1=1/1/0 i5=1/0/1 p=1 d=0/0",
            "SWEET VADC V748: ok=1 m=3 v31=1/01/6000 tm34=1/01/5800 rr245=1/01/4200 p=1 d=0/0",
            "SWEET TEMPALARM V749: ok=1 m=7 pm=1/0/0/105 pmi=1/0/0/115 pm8005=1/0/0/125 p=1 d=0/0/0",
            "SWEET COINCELL V750: ok=1 en=1 rset=2100 vset=3200 ptype=0x1c psub=0x01 p=1 d=0",
            "SWEET REVID V751: ok=1 m=7 pm=2.0/2.0/51:01 pmi=2.0/2.0/51:01 pm8005=1.0/1.0/51:01 p=1 d=0/0/0",
            "SWEET BCL V752: ok=1 en=1 ptype=16 psub=03 sts=01/00 cfg=81 vbat=3900mv ibat=800ma vmin=3705mv imax=1600ma lmh=16:04/00 p=1 d=0/0",
            "SWEET TYPEC V753: ok=1 ptype=13 psub=02 rt=10 cc=cc1 mode=ufp_1p5a apsd=dcp usbin=in/1500ma st4=51 iclo=02 p=1 d=0/0",
            "SWEET FLASH V754: ok=1 ptype=24 psub=01 st=00/00/00 rt=00 mod=0 ch=off flt=ok state=idle ires=00 strb=0/0/0 p=1 d=0",
            "SWEET BATIF V755: ok=1 ptype=09 psub=02 rt=00 pres=present alrt=ok state=ok ship=0 ocp=1/4 lb=1/a fet=1 msrc=alg+thm malg=5 p=1 d=0",
            "SWEET DCIN V756: ok=1 dcin=26/05 rt=00 in=00/none icl=1500mA aicl=1 otg=26/02 rt=00 st=00/off cmd=0 ilim=500mA p=1 d=0/0",
            "SWEET CHGR V757: ok=1 ptype=26 psub=01 rt=02 st=02/fast temp=ok err=none en=1 fcc=1500mA fv=4380mV p=1 d=0",
            "SWEET RRADC V758: ok=1 ptype=1b psub=01 en=80 st=01 rt=00 uv=5000mV ui=1178mA die=254dC chg=381dC skin=251dC p=1 d=0",
            "SWEET PON V759: ok=1 ptype=01 psub=04 rt=00 pon=10 warm=00 poff=02 flt=0000 off=80 keys=none p=1 d=0",
            "SWEET PDPHY V760: ok=1 ptype=28 psub=01 rt=00 en=0 cfg=02 role=snk/ufp rev=3.0 ff=21 rx=00/0 bist=00 p=1 d=0",
            "SWEET WLED V761: ok=1 ctrl=1a/01 sink=1b/01 en=1 flt=00 rt=00 ovp=1 ilim=4 fsw=11 cs=30 b0=2048 b1=2048 p=1 d=0",
            "SWEET LPG V762: ok=1 id=05/02 en=0 src=7 c3=05/00/24/0 c4=05/00/24/0 c5=05/00/24/0 p=1 d=0",
            "SWEET QNOVO V763: ok=1 id=26/01 rev=1.0 en=0 pt=00 ptt=0 err=00/00 rt=00 pe=00/00 p=1 d=0",
            "SWEET MISC V764: ok=1 id=0a/09 dig=2.1 ana=1.0 rt=00 p=1 d=0",
            "SWEET PMIPON V765: ok=1 id=01/05 g=2 pon=01 warm=00 poff=08 off=04 flt=00/00 s3=01 rt=02 p=1 d=0",
            "SWEET SMBMISC V766: ok=1 id=26/07 tr=04 icl=3c/3c/00 aicl=01 pp=91 wd=00 rt=00 p=1 d=0",
            "SWEET OTG V767: ok=1 id=26/02 rid=40/10/04 st=08 rt=00 p=1 d=0",
            "SWEET PM8005GPIO V768: ok=1 id=10/10 g1=01/10/01/05/00/01 g2=00/00/00/05/00/00 p=1 d=0",
            "SWEET ADCTM V769: ok=1 id=08/10 st=01/00/00 btm=8 cfg=01/00/03/a4 en=80 rt=00 p=1 d=0",
            "SWEET LPGLUT V770: ok=1 id=05/03 rev=2.1 rt=00 l0=0000 l1=0000 l2=0000 l3=0000 p=1 d=0",
            "SWEET FGMEMIF V771: ok=1 id=0d/0d rev=2.1 rt=01 arb=01 cfg=80/00 ima=00/00/00/00 p=1 d=0",
            "SWEET FGBATTSOC V772: ok=1 id=20/09 rev=2.1 rt=01 alg=02/00/00 msoc=dc/dc pct=86 p=1 d=0",
            "SWEET FGBATTINFO V773: ok=1 id=0d/11 rev=0.0 sts=01 rt=00 temp=012c esr=0080 vbat=4184mV ibat=-319mA p=1 d=0",
            "SWEET PM8005S1 V774: ok=1 id=1c/02 rev=0.0 sts=80 en=1 vok=1 mode=06 vset=752mV p=1 d=0",
            "SWEET PM8005TA V775: ok=1 id=09/08 rev=1.0 sts=00 rt=00 stg=0 alm=0 en=1 sd=81/00 thr=115C asd=1 p=1 d=0",
            "SWEET PMI8998TA V776: ok=1 id=09/08 rev=1.0 sts=00 rt=00 stg=0 alm=0 en=1 sd=81/00 thr=115C asd=1 p=1 d=0",
            "SWEET PM8998TA V777: ok=1 id=09/08 rev=1.0 sts=00 rt=00 stg=0 alm=0 en=1 sd=81/00 thr=115C asd=1 p=1 d=0",
            "SWEET PM8998S10 V778: ok=1 id=1c/0a rev=0.1 sts=84 en=1 vok=1 mode=06 vset=752mV p=1 d=0",
            "SWEET PM8998S13 V779: ok=1 id=1c/0a rev=0.1 sts=84 en=1 vok=1 mode=06 vset=828mV p=1 d=0",
        ]
        base: list[str] = []
        for l in _base_v740_periph_lines(tok_r42):
            if l.startswith("SWEET PERIPH V740:"):
                base.append(
                    "SWEET PERIPH V740: dt_hap=1 hap=1 rgb=1 hall=1 tsens=1 cpufreq=1 pwr=1 rtc=1 vreg=1 pmicgpio=1 vadc=1 tempalarm=1 coincell=1 revid=1 bcl=1 typec=1 flash=1 batif=1 dcin=1 chgr=1 rradc=1 pon=1 pdphy=1 wled=1 lpg=1 qnovo=1 misc=1 pmipon=1 smbmisc=1 otg=1"
                )
                base.append("SWEET PERIPH V740B: pm8005gpio=1 adctm=1 lpglut=1 fgmemif=1 fgbattsoc=1 fgbattinfo=1 pm8005s1=1 pm8005ta=1 pmi8998ta=1 pm8998ta=1 pm8998s10=1 pm8998s13=1")
            else:
                base.append(l)
        lines = base + _ux_turbo_lines() + v779_lines + _four_phase_return_lines(tok_r42)
        return _write_trial_dir(self.tmp / "gpu-v779-turbo-r1", tok_r42, lines)

    def test_74_v779_cli_flag_and_missing_pm8998s13_fail(self) -> None:
        r42 = self._make_good_r42_v779()
        out_buf = io.StringIO()
        with redirect_stdout(out_buf):
            rc = suite.main(["--v779-gpu-dir", str(r42), "--require-v779-gpu", "--v779"])
        self.assertEqual(rc, 0)
        parsed = json.loads(out_buf.getvalue())
        self.assertEqual(parsed["verdict"], "PASS", parsed["regressions"])
        self.assertEqual(parsed["summary"]["rounds_passed"], 1)

        r41_no_pm8998s13 = self._make_good_r41_v778()
        rep_miss = suite.verify_v740_live_suite(gpu_dir=r41_no_pm8998s13, enable_v779=True)
        self.assertEqual(rep_miss["verdict"], "FAIL")
        self.assertTrue(any("SWEET PM8998S13 V779" in msg for msg in rep_miss["regressions"]))

    def _make_good_r43_v780(self) -> Path:
        tok_r43 = "9c8d7e6f524310ab"
        v780_lines = [
            "SWEET FB: display off",
            "SWEET FB BL SYNC: off=1 rc=0 duty=0 sleeps=1 wakes=0 faults=0",
            "SWEET FB: display on",
            "SWEET FB BL SYNC: off=0 rc=0 duty=1024 sleeps=1 wakes=1 faults=0",
            "SWEET HALL V741: lid=1 trans=1 poll_ok=4 cfg=0x00000003 io=0x00000000",
            "SWEET TSENS V742: ok=1 v=20/20 cpu=46.1 gpu=41.8 max=48.9 hw=2.3/2.3 poll=1 inv=0 oob=0",
            "SWEET CPUFREQ V743: ok=1 v=2/2 pwr=1900MHz(L=99,d=1) perf=2457MHz(L=128,d=1) lock=3 poll=1 inv=0 oob=0",
            "SWEET PWRTELE V744: ok=1 m=7 pon=0x01/0x00/0x02 smb=05/00/00/01/00/20 u=08 fg=86%/4185mV/-320mA p=1",
            "SWEET PMICRTC V745: ok=1 m=3 rtc=2769138 en=1 drift=+0 stale=0 alm=1/0/2772738 p=1",
            "SWEET VREG V746: ok=1 m=7 ibb=1/1/5500 lab=1/1/5500 s10=1/1 s13=1/1 s1=1/1 p=1 d=0/0/0",
            "SWEET PMICGPIO V747: ok=1 m=3 g5=1/1/0 g6=1/1/0 g20=1/0/1 g21=1/0/0 i1=1/1/0 i5=1/0/1 p=1 d=0/0",
            "SWEET VADC V748: ok=1 m=3 v31=1/01/6000 tm34=1/01/5800 rr245=1/01/4200 p=1 d=0/0",
            "SWEET TEMPALARM V749: ok=1 m=7 pm=1/0/0/105 pmi=1/0/0/115 pm8005=1/0/0/125 p=1 d=0/0/0",
            "SWEET COINCELL V750: ok=1 en=1 rset=2100 vset=3200 ptype=0x1c psub=0x01 p=1 d=0",
            "SWEET REVID V751: ok=1 m=7 pm=2.0/2.0/51:01 pmi=2.0/2.0/51:01 pm8005=1.0/1.0/51:01 p=1 d=0/0/0",
            "SWEET BCL V752: ok=1 en=1 ptype=16 psub=03 sts=01/00 cfg=81 vbat=3900mv ibat=800ma vmin=3705mv imax=1600ma lmh=16:04/00 p=1 d=0/0",
            "SWEET TYPEC V753: ok=1 ptype=13 psub=02 rt=10 cc=cc1 mode=ufp_1p5a apsd=dcp usbin=in/1500ma st4=51 iclo=02 p=1 d=0/0",
            "SWEET FLASH V754: ok=1 ptype=24 psub=01 st=00/00/00 rt=00 mod=0 ch=off flt=ok state=idle ires=00 strb=0/0/0 p=1 d=0",
            "SWEET BATIF V755: ok=1 ptype=09 psub=02 rt=00 pres=present alrt=ok state=ok ship=0 ocp=1/4 lb=1/a fet=1 msrc=alg+thm malg=5 p=1 d=0",
            "SWEET DCIN V756: ok=1 dcin=26/05 rt=00 in=00/none icl=1500mA aicl=1 otg=26/02 rt=00 st=00/off cmd=0 ilim=500mA p=1 d=0/0",
            "SWEET CHGR V757: ok=1 ptype=26 psub=01 rt=02 st=02/fast temp=ok err=none en=1 fcc=1500mA fv=4380mV p=1 d=0",
            "SWEET RRADC V758: ok=1 ptype=1b psub=01 en=80 st=01 rt=00 uv=5000mV ui=1178mA die=254dC chg=381dC skin=251dC p=1 d=0",
            "SWEET PON V759: ok=1 ptype=01 psub=04 rt=00 pon=10 warm=00 poff=02 flt=0000 off=80 keys=none p=1 d=0",
            "SWEET PDPHY V760: ok=1 ptype=28 psub=01 rt=00 en=0 cfg=02 role=snk/ufp rev=3.0 ff=21 rx=00/0 bist=00 p=1 d=0",
            "SWEET WLED V761: ok=1 ctrl=1a/01 sink=1b/01 en=1 flt=00 rt=00 ovp=1 ilim=4 fsw=11 cs=30 b0=2048 b1=2048 p=1 d=0",
            "SWEET LPG V762: ok=1 id=05/02 en=0 src=7 c3=05/00/24/0 c4=05/00/24/0 c5=05/00/24/0 p=1 d=0",
            "SWEET QNOVO V763: ok=1 id=26/01 rev=1.0 en=0 pt=00 ptt=0 err=00/00 rt=00 pe=00/00 p=1 d=0",
            "SWEET MISC V764: ok=1 id=0a/09 dig=2.1 ana=1.0 rt=00 p=1 d=0",
            "SWEET PMIPON V765: ok=1 id=01/05 g=2 pon=01 warm=00 poff=08 off=04 flt=00/00 s3=01 rt=02 p=1 d=0",
            "SWEET SMBMISC V766: ok=1 id=26/07 tr=04 icl=3c/3c/00 aicl=01 pp=91 wd=00 rt=00 p=1 d=0",
            "SWEET OTG V767: ok=1 id=26/02 rid=40/10/04 st=08 rt=00 p=1 d=0",
            "SWEET PM8005GPIO V768: ok=1 id=10/10 g1=01/10/01/05/00/01 g2=00/00/00/05/00/00 p=1 d=0",
            "SWEET ADCTM V769: ok=1 id=08/10 st=01/00/00 btm=8 cfg=01/00/03/a4 en=80 rt=00 p=1 d=0",
            "SWEET LPGLUT V770: ok=1 id=05/03 rev=2.1 rt=00 l0=0000 l1=0000 l2=0000 l3=0000 p=1 d=0",
            "SWEET FGMEMIF V771: ok=1 id=0d/0d rev=2.1 rt=01 arb=01 cfg=80/00 ima=00/00/00/00 p=1 d=0",
            "SWEET FGBATTSOC V772: ok=1 id=20/09 rev=2.1 rt=01 alg=02/00/00 msoc=dc/dc pct=86 p=1 d=0",
            "SWEET FGBATTINFO V773: ok=1 id=0d/11 rev=0.0 sts=01 rt=00 temp=012c esr=0080 vbat=4184mV ibat=-319mA p=1 d=0",
            "SWEET PM8005S1 V774: ok=1 id=1c/02 rev=0.0 sts=80 en=1 vok=1 mode=06 vset=752mV p=1 d=0",
            "SWEET PM8005TA V775: ok=1 id=09/08 rev=1.0 sts=00 rt=00 stg=0 alm=0 en=1 sd=81/00 thr=115C asd=1 p=1 d=0",
            "SWEET PMI8998TA V776: ok=1 id=09/08 rev=1.0 sts=00 rt=00 stg=0 alm=0 en=1 sd=81/00 thr=115C asd=1 p=1 d=0",
            "SWEET PM8998TA V777: ok=1 id=09/08 rev=1.0 sts=00 rt=00 stg=0 alm=0 en=1 sd=81/00 thr=115C asd=1 p=1 d=0",
            "SWEET PM8998S10 V778: ok=1 id=1c/0a rev=0.1 sts=84 en=1 vok=1 mode=06 vset=752mV p=1 d=0",
            "SWEET PM8998S13 V779: ok=1 id=1c/0a rev=0.1 sts=84 en=1 vok=1 mode=06 vset=828mV p=1 d=0",
            "SWEET PMI8998IBB V780: ok=1 id=20/03 rev=1.1 sts=80 en=1 vok=1 sc=0 rdy=1 vset=5600mV p=1 d=0",
        ]
        base: list[str] = []
        for l in _base_v740_periph_lines(tok_r43):
            if l.startswith("SWEET PERIPH V740:"):
                base.append(
                    "SWEET PERIPH V740: dt_hap=1 hap=1 rgb=1 hall=1 tsens=1 cpufreq=1 pwr=1 rtc=1 vreg=1 pmicgpio=1 vadc=1 tempalarm=1 coincell=1 revid=1 bcl=1 typec=1 flash=1 batif=1 dcin=1 chgr=1 rradc=1 pon=1 pdphy=1 wled=1 lpg=1 qnovo=1 misc=1 pmipon=1 smbmisc=1 otg=1"
                )
                base.append("SWEET PERIPH V740B: pm8005gpio=1 adctm=1 lpglut=1 fgmemif=1 fgbattsoc=1 fgbattinfo=1 pm8005s1=1 pm8005ta=1 pmi8998ta=1 pm8998ta=1 pm8998s10=1 pm8998s13=1 pmi8998ibb=1")
            else:
                base.append(l)
        lines = base + _ux_turbo_lines() + v780_lines + _four_phase_return_lines(tok_r43)
        return _write_trial_dir(self.tmp / "gpu-v780-turbo-r1", tok_r43, lines)

    def test_75_v780_cli_flag_and_missing_pmi8998ibb_fail(self) -> None:
        r43 = self._make_good_r43_v780()
        out_buf = io.StringIO()
        with redirect_stdout(out_buf):
            rc = suite.main(["--v780-gpu-dir", str(r43), "--require-v780-gpu", "--v780"])
        self.assertEqual(rc, 0)
        parsed = json.loads(out_buf.getvalue())
        self.assertEqual(parsed["verdict"], "PASS", parsed["regressions"])
        self.assertEqual(parsed["summary"]["rounds_passed"], 1)

        r42_no_pmi8998ibb = self._make_good_r42_v779()
        rep_miss = suite.verify_v740_live_suite(gpu_dir=r42_no_pmi8998ibb, enable_v780=True)
        self.assertEqual(rep_miss["verdict"], "FAIL")
        self.assertTrue(any("SWEET PMI8998IBB V780" in msg for msg in rep_miss["regressions"]))

    def _make_good_r44_v781(self) -> Path:
        tok_r44 = "a1b2c3d4524410ef"
        v781_lines = [
            "SWEET FB: display off",
            "SWEET FB BL SYNC: off=1 rc=0 duty=0 sleeps=1 wakes=0 faults=0",
            "SWEET FB: display on",
            "SWEET FB BL SYNC: off=0 rc=0 duty=1024 sleeps=1 wakes=1 faults=0",
            "SWEET HALL V741: lid=1 trans=1 poll_ok=4 cfg=0x00000003 io=0x00000000",
            "SWEET TSENS V742: ok=1 v=20/20 cpu=46.1 gpu=41.8 max=48.9 hw=2.3/2.3 poll=1 inv=0 oob=0",
            "SWEET CPUFREQ V743: ok=1 v=2/2 pwr=1900MHz(L=99,d=1) perf=2457MHz(L=128,d=1) lock=3 poll=1 inv=0 oob=0",
            "SWEET PWRTELE V744: ok=1 m=7 pon=0x01/0x00/0x02 smb=05/00/00/01/00/20 u=08 fg=86%/4185mV/-320mA p=1",
            "SWEET PMICRTC V745: ok=1 m=3 rtc=2769138 en=1 drift=+0 stale=0 alm=1/0/2772738 p=1",
            "SWEET VREG V746: ok=1 m=7 ibb=1/1/5500 lab=1/1/5500 s10=1/1 s13=1/1 s1=1/1 p=1 d=0/0/0",
            "SWEET PMICGPIO V747: ok=1 m=3 g5=1/1/0 g6=1/1/0 g20=1/0/1 g21=1/0/0 i1=1/1/0 i5=1/0/1 p=1 d=0/0",
            "SWEET VADC V748: ok=1 m=3 v31=1/01/6000 tm34=1/01/5800 rr245=1/01/4200 p=1 d=0/0",
            "SWEET TEMPALARM V749: ok=1 m=7 pm=1/0/0/105 pmi=1/0/0/115 pm8005=1/0/0/125 p=1 d=0/0/0",
            "SWEET COINCELL V750: ok=1 en=1 rset=2100 vset=3200 ptype=0x1c psub=0x01 p=1 d=0",
            "SWEET REVID V751: ok=1 m=7 pm=2.0/2.0/51:01 pmi=2.0/2.0/51:01 pm8005=1.0/1.0/51:01 p=1 d=0/0/0",
            "SWEET BCL V752: ok=1 en=1 ptype=16 psub=03 sts=01/00 cfg=81 vbat=3900mv ibat=800ma vmin=3705mv imax=1600ma lmh=16:04/00 p=1 d=0/0",
            "SWEET TYPEC V753: ok=1 ptype=13 psub=02 rt=10 cc=cc1 mode=ufp_1p5a apsd=dcp usbin=in/1500ma st4=51 iclo=02 p=1 d=0/0",
            "SWEET FLASH V754: ok=1 ptype=24 psub=01 st=00/00/00 rt=00 mod=0 ch=off flt=ok state=idle ires=00 strb=0/0/0 p=1 d=0",
            "SWEET BATIF V755: ok=1 ptype=09 psub=02 rt=00 pres=present alrt=ok state=ok ship=0 ocp=1/4 lb=1/a fet=1 msrc=alg+thm malg=5 p=1 d=0",
            "SWEET DCIN V756: ok=1 dcin=26/05 rt=00 in=00/none icl=1500mA aicl=1 otg=26/02 rt=00 st=00/off cmd=0 ilim=500mA p=1 d=0/0",
            "SWEET CHGR V757: ok=1 ptype=26 psub=01 rt=02 st=02/fast temp=ok err=none en=1 fcc=1500mA fv=4380mV p=1 d=0",
            "SWEET RRADC V758: ok=1 ptype=1b psub=01 en=80 st=01 rt=00 uv=5000mV ui=1178mA die=254dC chg=381dC skin=251dC p=1 d=0",
            "SWEET PON V759: ok=1 ptype=01 psub=04 rt=00 pon=10 warm=00 poff=02 flt=0000 off=80 keys=none p=1 d=0",
            "SWEET PDPHY V760: ok=1 ptype=28 psub=01 rt=00 en=0 cfg=02 role=snk/ufp rev=3.0 ff=21 rx=00/0 bist=00 p=1 d=0",
            "SWEET WLED V761: ok=1 ctrl=1a/01 sink=1b/01 en=1 flt=00 rt=00 ovp=1 ilim=4 fsw=11 cs=30 b0=2048 b1=2048 p=1 d=0",
            "SWEET LPG V762: ok=1 id=05/02 en=0 src=7 c3=05/00/24/0 c4=05/00/24/0 c5=05/00/24/0 p=1 d=0",
            "SWEET QNOVO V763: ok=1 id=26/01 rev=1.0 en=0 pt=00 ptt=0 err=00/00 rt=00 pe=00/00 p=1 d=0",
            "SWEET MISC V764: ok=1 id=0a/09 dig=2.1 ana=1.0 rt=00 p=1 d=0",
            "SWEET PMIPON V765: ok=1 id=01/05 g=2 pon=01 warm=00 poff=08 off=04 flt=00/00 s3=01 rt=02 p=1 d=0",
            "SWEET SMBMISC V766: ok=1 id=26/07 tr=04 icl=3c/3c/00 aicl=01 pp=91 wd=00 rt=00 p=1 d=0",
            "SWEET OTG V767: ok=1 id=26/02 rid=40/10/04 st=08 rt=00 p=1 d=0",
            "SWEET PM8005GPIO V768: ok=1 id=10/10 g1=01/10/01/05/00/01 g2=00/00/00/05/00/00 p=1 d=0",
            "SWEET ADCTM V769: ok=1 id=08/10 st=01/00/00 btm=8 cfg=01/00/03/a4 en=80 rt=00 p=1 d=0",
            "SWEET LPGLUT V770: ok=1 id=05/03 rev=2.1 rt=00 l0=0000 l1=0000 l2=0000 l3=0000 p=1 d=0",
            "SWEET FGMEMIF V771: ok=1 id=0d/0d rev=2.1 rt=01 arb=01 cfg=80/00 ima=00/00/00/00 p=1 d=0",
            "SWEET FGBATTSOC V772: ok=1 id=20/09 rev=2.1 rt=01 alg=02/00/00 msoc=dc/dc pct=86 p=1 d=0",
            "SWEET FGBATTINFO V773: ok=1 id=0d/11 rev=0.0 sts=01 rt=00 temp=012c esr=0080 vbat=4184mV ibat=-319mA p=1 d=0",
            "SWEET PM8005S1 V774: ok=1 id=1c/02 rev=0.0 sts=80 en=1 vok=1 mode=06 vset=752mV p=1 d=0",
            "SWEET PM8005TA V775: ok=1 id=09/08 rev=1.0 sts=00 rt=00 stg=0 alm=0 en=1 sd=81/00 thr=115C asd=1 p=1 d=0",
            "SWEET PMI8998TA V776: ok=1 id=09/08 rev=1.0 sts=00 rt=00 stg=0 alm=0 en=1 sd=81/00 thr=115C asd=1 p=1 d=0",
            "SWEET PM8998TA V777: ok=1 id=09/08 rev=1.0 sts=00 rt=00 stg=0 alm=0 en=1 sd=81/00 thr=115C asd=1 p=1 d=0",
            "SWEET PM8998S10 V778: ok=1 id=1c/0a rev=0.1 sts=84 en=1 vok=1 mode=06 vset=752mV p=1 d=0",
            "SWEET PM8998S13 V779: ok=1 id=1c/0a rev=0.1 sts=84 en=1 vok=1 mode=06 vset=828mV p=1 d=0",
            "SWEET PMI8998IBB V780: ok=1 id=20/03 rev=1.1 sts=80 en=1 vok=1 sc=0 rdy=1 vset=5600mV p=1 d=0",
            "SWEET PMI8998LAB V781: ok=1 id=24/01 rev=1.1 sts=80 en=1 vok=1 sc=0 rdy=1 vset=5500mV p=1 d=0",
        ]
        base: list[str] = []
        for l in _base_v740_periph_lines(tok_r44):
            if l.startswith("SWEET PERIPH V740:"):
                base.append(
                    "SWEET PERIPH V740: dt_hap=1 hap=1 rgb=1 hall=1 tsens=1 cpufreq=1 pwr=1 rtc=1 vreg=1 pmicgpio=1 vadc=1 tempalarm=1 coincell=1 revid=1 bcl=1 typec=1 flash=1 batif=1 dcin=1 chgr=1 rradc=1 pon=1 pdphy=1 wled=1 lpg=1 qnovo=1 misc=1 pmipon=1 smbmisc=1 otg=1"
                )
                base.append("SWEET PERIPH V740B: pm8005gpio=1 adctm=1 lpglut=1 fgmemif=1 fgbattsoc=1 fgbattinfo=1 pm8005s1=1 pm8005ta=1 pmi8998ta=1 pm8998ta=1 pm8998s10=1 pm8998s13=1 pmi8998ibb=1 pmi8998lab=1")
            else:
                base.append(l)
        lines = base + _ux_turbo_lines() + v781_lines + _four_phase_return_lines(tok_r44)
        return _write_trial_dir(self.tmp / "gpu-v781-turbo-r1", tok_r44, lines)

    def test_76_v781_cli_flag_and_missing_pmi8998lab_fail(self) -> None:
        r44 = self._make_good_r44_v781()
        out_buf = io.StringIO()
        with redirect_stdout(out_buf):
            rc = suite.main(["--v781-gpu-dir", str(r44), "--require-v781-gpu", "--v781"])
        self.assertEqual(rc, 0)
        parsed = json.loads(out_buf.getvalue())
        self.assertEqual(parsed["verdict"], "PASS", parsed["regressions"])
        self.assertEqual(parsed["summary"]["rounds_passed"], 1)

        r43_no_pmi8998lab = self._make_good_r43_v780()
        rep_miss = suite.verify_v740_live_suite(gpu_dir=r43_no_pmi8998lab, enable_v781=True)
        self.assertEqual(rep_miss["verdict"], "FAIL")
        self.assertTrue(any("SWEET PMI8998LAB V781" in msg for msg in rep_miss["regressions"]))

    def _make_good_r45_v782(self) -> Path:
        tok_r45 = "a1b2c3d4524510ef"
        v782_lines = [
            "SWEET FB: display off",
            "SWEET FB BL SYNC: off=1 rc=0 duty=0 sleeps=1 wakes=0 faults=0",
            "SWEET FB: display on",
            "SWEET FB BL SYNC: off=0 rc=0 duty=1024 sleeps=1 wakes=1 faults=0",
            "SWEET HALL V741: lid=1 trans=1 poll_ok=4 cfg=0x00000003 io=0x00000000",
            "SWEET TSENS V742: ok=1 v=20/20 cpu=46.1 gpu=41.8 max=48.9 hw=2.3/2.3 poll=1 inv=0 oob=0",
            "SWEET CPUFREQ V743: ok=1 v=2/2 pwr=1900MHz(L=99,d=1) perf=2457MHz(L=128,d=1) lock=3 poll=1 inv=0 oob=0",
            "SWEET PWRTELE V744: ok=1 m=7 pon=0x01/0x00/0x02 smb=05/00/00/01/00/20 u=08 fg=86%/4185mV/-320mA p=1",
            "SWEET PMICRTC V745: ok=1 m=3 rtc=2769138 en=1 drift=+0 stale=0 alm=1/0/2772738 p=1",
            "SWEET VREG V746: ok=1 m=7 ibb=1/1/5500 lab=1/1/5500 s10=1/1 s13=1/1 s1=1/1 p=1 d=0/0/0",
            "SWEET PMICGPIO V747: ok=1 m=3 g5=1/1/0 g6=1/1/0 g20=1/0/1 g21=1/0/0 i1=1/1/0 i5=1/0/1 p=1 d=0/0",
            "SWEET VADC V748: ok=1 m=3 v31=1/01/6000 tm34=1/01/5800 rr245=1/01/4200 p=1 d=0/0",
            "SWEET TEMPALARM V749: ok=1 m=7 pm=1/0/0/105 pmi=1/0/0/115 pm8005=1/0/0/125 p=1 d=0/0/0",
            "SWEET COINCELL V750: ok=1 en=1 rset=2100 vset=3200 ptype=0x1c psub=0x01 p=1 d=0",
            "SWEET REVID V751: ok=1 m=7 pm=2.0/2.0/51:01 pmi=2.0/2.0/51:01 pm8005=1.0/1.0/51:01 p=1 d=0/0/0",
            "SWEET BCL V752: ok=1 en=1 ptype=16 psub=03 sts=01/00 cfg=81 vbat=3900mv ibat=800ma vmin=3705mv imax=1600ma lmh=16:04/00 p=1 d=0/0",
            "SWEET TYPEC V753: ok=1 ptype=13 psub=02 rt=10 cc=cc1 mode=ufp_1p5a apsd=dcp usbin=in/1500ma st4=51 iclo=02 p=1 d=0/0",
            "SWEET FLASH V754: ok=1 ptype=24 psub=01 st=00/00/00 rt=00 mod=0 ch=off flt=ok state=idle ires=00 strb=0/0/0 p=1 d=0",
            "SWEET BATIF V755: ok=1 ptype=09 psub=02 rt=00 pres=present alrt=ok state=ok ship=0 ocp=1/4 lb=1/a fet=1 msrc=alg+thm malg=5 p=1 d=0",
            "SWEET DCIN V756: ok=1 dcin=26/05 rt=00 in=00/none icl=1500mA aicl=1 otg=26/02 rt=00 st=00/off cmd=0 ilim=500mA p=1 d=0/0",
            "SWEET CHGR V757: ok=1 ptype=26 psub=01 rt=02 st=02/fast temp=ok err=none en=1 fcc=1500mA fv=4380mV p=1 d=0",
            "SWEET RRADC V758: ok=1 ptype=1b psub=01 en=80 st=01 rt=00 uv=5000mV ui=1178mA die=254dC chg=381dC skin=251dC p=1 d=0",
            "SWEET PON V759: ok=1 ptype=01 psub=04 rt=00 pon=10 warm=00 poff=02 flt=0000 off=80 keys=none p=1 d=0",
            "SWEET PDPHY V760: ok=1 ptype=28 psub=01 rt=00 en=0 cfg=02 role=snk/ufp rev=3.0 ff=21 rx=00/0 bist=00 p=1 d=0",
            "SWEET WLED V761: ok=1 ctrl=1a/01 sink=1b/01 en=1 flt=00 rt=00 ovp=1 ilim=4 fsw=11 cs=30 b0=2048 b1=2048 p=1 d=0",
            "SWEET LPG V762: ok=1 id=05/02 en=0 src=7 c3=05/00/24/0 c4=05/00/24/0 c5=05/00/24/0 p=1 d=0",
            "SWEET QNOVO V763: ok=1 id=26/01 rev=1.0 en=0 pt=00 ptt=0 err=00/00 rt=00 pe=00/00 p=1 d=0",
            "SWEET MISC V764: ok=1 id=0a/09 dig=2.1 ana=1.0 rt=00 p=1 d=0",
            "SWEET PMIPON V765: ok=1 id=01/05 g=2 pon=01 warm=00 poff=08 off=04 flt=00/00 s3=01 rt=02 p=1 d=0",
            "SWEET SMBMISC V766: ok=1 id=26/07 tr=04 icl=3c/3c/00 aicl=01 pp=91 wd=00 rt=00 p=1 d=0",
            "SWEET OTG V767: ok=1 id=26/02 rid=40/10/04 st=08 rt=00 p=1 d=0",
            "SWEET PM8005GPIO V768: ok=1 id=10/10 g1=01/10/01/05/00/01 g2=00/00/00/05/00/00 p=1 d=0",
            "SWEET ADCTM V769: ok=1 id=08/10 st=01/00/00 btm=8 cfg=01/00/03/a4 en=80 rt=00 p=1 d=0",
            "SWEET LPGLUT V770: ok=1 id=05/03 rev=2.1 rt=00 l0=0000 l1=0000 l2=0000 l3=0000 p=1 d=0",
            "SWEET FGMEMIF V771: ok=1 id=0d/0d rev=2.1 rt=01 arb=01 cfg=80/00 ima=00/00/00/00 p=1 d=0",
            "SWEET FGBATTSOC V772: ok=1 id=20/09 rev=2.1 rt=01 alg=02/00/00 msoc=dc/dc pct=86 p=1 d=0",
            "SWEET FGBATTINFO V773: ok=1 id=0d/11 rev=0.0 sts=01 rt=00 temp=012c esr=0080 vbat=4184mV ibat=-319mA p=1 d=0",
            "SWEET PM8005S1 V774: ok=1 id=1c/02 rev=0.0 sts=80 en=1 vok=1 mode=06 vset=752mV p=1 d=0",
            "SWEET PM8005TA V775: ok=1 id=09/08 rev=1.0 sts=00 rt=00 stg=0 alm=0 en=1 sd=81/00 thr=115C asd=1 p=1 d=0",
            "SWEET PMI8998TA V776: ok=1 id=09/08 rev=1.0 sts=00 rt=00 stg=0 alm=0 en=1 sd=81/00 thr=115C asd=1 p=1 d=0",
            "SWEET PM8998TA V777: ok=1 id=09/08 rev=1.0 sts=00 rt=00 stg=0 alm=0 en=1 sd=81/00 thr=115C asd=1 p=1 d=0",
            "SWEET PM8998S10 V778: ok=1 id=1c/0a rev=0.1 sts=84 en=1 vok=1 mode=06 vset=752mV p=1 d=0",
            "SWEET PM8998S13 V779: ok=1 id=1c/0a rev=0.1 sts=84 en=1 vok=1 mode=06 vset=828mV p=1 d=0",
            "SWEET PMI8998IBB V780: ok=1 id=20/03 rev=1.1 sts=80 en=1 vok=1 sc=0 rdy=1 vset=5600mV p=1 d=0",
            "SWEET PMI8998LAB V781: ok=1 id=24/01 rev=1.1 sts=80 en=1 vok=1 sc=0 rdy=1 vset=5500mV p=1 d=0",
            "SWEET PMI8998TRILED V782: ok=1 id=19/00 rev=2.1 sts=00 src=01 en=00 r=0 g=0 b=0 p=1 d=0",
        ]
        base: list[str] = []
        for l in _base_v740_periph_lines(tok_r45):
            if l.startswith("SWEET PERIPH V740:"):
                base.append(
                    "SWEET PERIPH V740: dt_hap=1 hap=1 rgb=1 hall=1 tsens=1 cpufreq=1 pwr=1 rtc=1 vreg=1 pmicgpio=1 vadc=1 tempalarm=1 coincell=1 revid=1 bcl=1 typec=1 flash=1 batif=1 dcin=1 chgr=1 rradc=1 pon=1 pdphy=1 wled=1 lpg=1 qnovo=1 misc=1 pmipon=1 smbmisc=1 otg=1"
                )
                base.append("SWEET PERIPH V740B: pm8005gpio=1 adctm=1 lpglut=1 fgmemif=1 fgbattsoc=1 fgbattinfo=1 pm8005s1=1 pm8005ta=1 pmi8998ta=1 pm8998ta=1 pm8998s10=1 pm8998s13=1 pmi8998ibb=1 pmi8998lab=1 pmi8998triled=1")
            else:
                base.append(l)
        lines = base + _ux_turbo_lines() + v782_lines + _four_phase_return_lines(tok_r45)
        return _write_trial_dir(self.tmp / "gpu-v782-turbo-r1", tok_r45, lines)

    def test_77_v782_cli_flag_and_missing_pmi8998triled_fail(self) -> None:
        r45 = self._make_good_r45_v782()
        out_buf = io.StringIO()
        with redirect_stdout(out_buf):
            rc = suite.main(["--v782-gpu-dir", str(r45), "--require-v782-gpu", "--v782"])
        self.assertEqual(rc, 0)
        parsed = json.loads(out_buf.getvalue())
        self.assertEqual(parsed["verdict"], "PASS", parsed["regressions"])
        self.assertEqual(parsed["summary"]["rounds_passed"], 1)

        r44_no_pmi8998triled = self._make_good_r44_v781()
        rep_miss = suite.verify_v740_live_suite(gpu_dir=r44_no_pmi8998triled, enable_v782=True)
        self.assertEqual(rep_miss["verdict"], "FAIL")
        self.assertTrue(any("SWEET PMI8998TRILED V782" in msg for msg in rep_miss["regressions"]))

    def _make_good_r46_v783(self) -> Path:
        tok_r46 = "a1b2c3d4524610ef"
        v783_lines = [
            "SWEET FB: display off",
            "SWEET FB BL SYNC: off=1 rc=0 duty=0 sleeps=1 wakes=0 faults=0",
            "SWEET FB: display on",
            "SWEET FB BL SYNC: off=0 rc=0 duty=1024 sleeps=1 wakes=1 faults=0",
            "SWEET HALL V741: lid=1 trans=1 poll_ok=4 cfg=0x00000003 io=0x00000000",
            "SWEET TSENS V742: ok=1 v=20/20 cpu=46.1 gpu=41.8 max=48.9 hw=2.3/2.3 poll=1 inv=0 oob=0",
            "SWEET CPUFREQ V743: ok=1 v=2/2 pwr=1900MHz(L=99,d=1) perf=2457MHz(L=128,d=1) lock=3 poll=1 inv=0 oob=0",
            "SWEET PWRTELE V744: ok=1 m=7 pon=0x01/0x00/0x02 smb=05/00/00/01/00/20 u=08 fg=86%/4185mV/-320mA p=1",
            "SWEET PMICRTC V745: ok=1 m=3 rtc=2769138 en=1 drift=+0 stale=0 alm=1/0/2772738 p=1",
            "SWEET VREG V746: ok=1 m=7 ibb=1/1/5500 lab=1/1/5500 s10=1/1 s13=1/1 s1=1/1 p=1 d=0/0/0",
            "SWEET PMICGPIO V747: ok=1 m=3 g5=1/1/0 g6=1/1/0 g20=1/0/1 g21=1/0/0 i1=1/1/0 i5=1/0/1 p=1 d=0/0",
            "SWEET VADC V748: ok=1 m=3 v31=1/01/6000 tm34=1/01/5800 rr245=1/01/4200 p=1 d=0/0",
            "SWEET TEMPALARM V749: ok=1 m=7 pm=1/0/0/105 pmi=1/0/0/115 pm8005=1/0/0/125 p=1 d=0/0/0",
            "SWEET COINCELL V750: ok=1 en=1 rset=2100 vset=3200 ptype=0x1c psub=0x01 p=1 d=0",
            "SWEET REVID V751: ok=1 m=7 pm=2.0/2.0/51:01 pmi=2.0/2.0/51:01 pm8005=1.0/1.0/51:01 p=1 d=0/0/0",
            "SWEET BCL V752: ok=1 en=1 ptype=16 psub=03 sts=01/00 cfg=81 vbat=3900mv ibat=800ma vmin=3705mv imax=1600ma lmh=16:04/00 p=1 d=0/0",
            "SWEET TYPEC V753: ok=1 ptype=13 psub=02 rt=10 cc=cc1 mode=ufp_1p5a apsd=dcp usbin=in/1500ma st4=51 iclo=02 p=1 d=0/0",
            "SWEET FLASH V754: ok=1 ptype=24 psub=01 st=00/00/00 rt=00 mod=0 ch=off flt=ok state=idle ires=00 strb=0/0/0 p=1 d=0",
            "SWEET BATIF V755: ok=1 ptype=09 psub=02 rt=00 pres=present alrt=ok state=ok ship=0 ocp=1/4 lb=1/a fet=1 msrc=alg+thm malg=5 p=1 d=0",
            "SWEET DCIN V756: ok=1 dcin=26/05 rt=00 in=00/none icl=1500mA aicl=1 otg=26/02 rt=00 st=00/off cmd=0 ilim=500mA p=1 d=0/0",
            "SWEET CHGR V757: ok=1 ptype=26 psub=01 rt=02 st=02/fast temp=ok err=none en=1 fcc=1500mA fv=4380mV p=1 d=0",
            "SWEET RRADC V758: ok=1 ptype=1b psub=01 en=80 st=01 rt=00 uv=5000mV ui=1178mA die=254dC chg=381dC skin=251dC p=1 d=0",
            "SWEET PON V759: ok=1 ptype=01 psub=04 rt=00 pon=10 warm=00 poff=02 flt=0000 off=80 keys=none p=1 d=0",
            "SWEET PDPHY V760: ok=1 ptype=28 psub=01 rt=00 en=0 cfg=02 role=snk/ufp rev=3.0 ff=21 rx=00/0 bist=00 p=1 d=0",
            "SWEET WLED V761: ok=1 ctrl=1a/01 sink=1b/01 en=1 flt=00 rt=00 ovp=1 ilim=4 fsw=11 cs=30 b0=2048 b1=2048 p=1 d=0",
            "SWEET LPG V762: ok=1 id=05/02 en=0 src=7 c3=05/00/24/0 c4=05/00/24/0 c5=05/00/24/0 p=1 d=0",
            "SWEET QNOVO V763: ok=1 id=26/01 rev=1.0 en=0 pt=00 ptt=0 err=00/00 rt=00 pe=00/00 p=1 d=0",
            "SWEET MISC V764: ok=1 id=0a/09 dig=2.1 ana=1.0 rt=00 p=1 d=0",
            "SWEET PMIPON V765: ok=1 id=01/05 g=2 pon=01 warm=00 poff=08 off=04 flt=00/00 s3=01 rt=02 p=1 d=0",
            "SWEET SMBMISC V766: ok=1 id=26/07 tr=04 icl=3c/3c/00 aicl=01 pp=91 wd=00 rt=00 p=1 d=0",
            "SWEET OTG V767: ok=1 id=26/02 rid=40/10/04 st=08 rt=00 p=1 d=0",
            "SWEET PM8005GPIO V768: ok=1 id=10/10 g1=01/10/01/05/00/01 g2=00/00/00/05/00/00 p=1 d=0",
            "SWEET ADCTM V769: ok=1 id=08/10 st=01/00/00 btm=8 cfg=01/00/03/a4 en=80 rt=00 p=1 d=0",
            "SWEET LPGLUT V770: ok=1 id=05/03 rev=2.1 rt=00 l0=0000 l1=0000 l2=0000 l3=0000 p=1 d=0",
            "SWEET FGMEMIF V771: ok=1 id=0d/0d rev=2.1 rt=01 arb=01 cfg=80/00 ima=00/00/00/00 p=1 d=0",
            "SWEET FGBATTSOC V772: ok=1 id=20/09 rev=2.1 rt=01 alg=02/00/00 msoc=dc/dc pct=86 p=1 d=0",
            "SWEET FGBATTINFO V773: ok=1 id=0d/11 rev=0.0 sts=01 rt=00 temp=012c esr=0080 vbat=4184mV ibat=-319mA p=1 d=0",
            "SWEET PM8005S1 V774: ok=1 id=1c/02 rev=0.0 sts=80 en=1 vok=1 mode=06 vset=752mV p=1 d=0",
            "SWEET PM8005TA V775: ok=1 id=09/08 rev=1.0 sts=00 rt=00 stg=0 alm=0 en=1 sd=81/00 thr=115C asd=1 p=1 d=0",
            "SWEET PMI8998TA V776: ok=1 id=09/08 rev=1.0 sts=00 rt=00 stg=0 alm=0 en=1 sd=81/00 thr=115C asd=1 p=1 d=0",
            "SWEET PM8998TA V777: ok=1 id=09/08 rev=1.0 sts=00 rt=00 stg=0 alm=0 en=1 sd=81/00 thr=115C asd=1 p=1 d=0",
            "SWEET PM8998S10 V778: ok=1 id=1c/0a rev=0.1 sts=84 en=1 vok=1 mode=06 vset=752mV p=1 d=0",
            "SWEET PM8998S13 V779: ok=1 id=1c/0a rev=0.1 sts=84 en=1 vok=1 mode=06 vset=828mV p=1 d=0",
            "SWEET PMI8998IBB V780: ok=1 id=20/03 rev=1.1 sts=80 en=1 vok=1 sc=0 rdy=1 vset=5600mV p=1 d=0",
            "SWEET PMI8998LAB V781: ok=1 id=24/01 rev=1.1 sts=80 en=1 vok=1 sc=0 rdy=1 vset=5500mV p=1 d=0",
            "SWEET PMI8998TRILED V782: ok=1 id=19/00 rev=2.1 sts=00 src=01 en=00 r=0 g=0 b=0 p=1 d=0",
            "SWEET PMI8998HAP V783: ok=1 id=1b/01 rev=2.1 sts=00 en=00 act=00 vm=1a il=0f h_en=0 lra=1 p=1 d=0",
        ]
        base: list[str] = []
        for l in _base_v740_periph_lines(tok_r46):
            if l.startswith("SWEET PERIPH V740:"):
                base.append(
                    "SWEET PERIPH V740: dt_hap=1 hap=1 rgb=1 hall=1 tsens=1 cpufreq=1 pwr=1 rtc=1 vreg=1 pmicgpio=1 vadc=1 tempalarm=1 coincell=1 revid=1 bcl=1 typec=1 flash=1 batif=1 dcin=1 chgr=1 rradc=1 pon=1 pdphy=1 wled=1 lpg=1 qnovo=1 misc=1 pmipon=1 smbmisc=1 otg=1"
                )
                base.append("SWEET PERIPH V740B: pm8005gpio=1 adctm=1 lpglut=1 fgmemif=1 fgbattsoc=1 fgbattinfo=1 pm8005s1=1 pm8005ta=1 pmi8998ta=1 pm8998ta=1 pm8998s10=1 pm8998s13=1 pmi8998ibb=1 pmi8998lab=1 pmi8998triled=1 pmi8998hap=1")
            else:
                base.append(l)
        lines = base + _ux_turbo_lines() + v783_lines + _four_phase_return_lines(tok_r46)
        return _write_trial_dir(self.tmp / "gpu-v783-turbo-r1", tok_r46, lines)

    def test_78_v783_cli_flag_and_missing_pmi8998hap_fail(self) -> None:
        r46 = self._make_good_r46_v783()
        out_buf = io.StringIO()
        with redirect_stdout(out_buf):
            rc = suite.main(["--v783-gpu-dir", str(r46), "--require-v783-gpu", "--v783"])
        self.assertEqual(rc, 0)
        parsed = json.loads(out_buf.getvalue())
        self.assertEqual(parsed["verdict"], "PASS", parsed["regressions"])
        self.assertEqual(parsed["summary"]["rounds_passed"], 1)

        r45_no_pmi8998hap = self._make_good_r45_v782()
        rep_miss = suite.verify_v740_live_suite(gpu_dir=r45_no_pmi8998hap, enable_v783=True)
        self.assertEqual(rep_miss["verdict"], "FAIL")
        self.assertTrue(any("SWEET PMI8998HAP V783" in msg for msg in rep_miss["regressions"]))


    def _make_good_r47_v784(self) -> Path:
        tok_r47 = "a1b2c3d4524710ef"
        v784_lines = [
            "SWEET FB: display off",
            "SWEET FB BL SYNC: off=1 rc=0 duty=0 sleeps=1 wakes=0 faults=0",
            "SWEET FB: display on",
            "SWEET FB BL SYNC: off=0 rc=0 duty=1024 sleeps=1 wakes=1 faults=0",
            "SWEET HALL V741: lid=1 trans=1 poll_ok=4 cfg=0x00000003 io=0x00000000",
            "SWEET TSENS V742: ok=1 v=20/20 cpu=46.1 gpu=41.8 max=48.9 hw=2.3/2.3 poll=1 inv=0 oob=0",
            "SWEET CPUFREQ V743: ok=1 v=2/2 pwr=1900MHz(L=99,d=1) perf=2457MHz(L=128,d=1) lock=3 poll=1 inv=0 oob=0",
            "SWEET PWRTELE V744: ok=1 m=7 pon=0x01/0x00/0x02 smb=05/00/00/01/00/20 u=08 fg=86%/4185mV/-320mA p=1",
            "SWEET PMICRTC V745: ok=1 m=3 rtc=2769138 en=1 drift=+0 stale=0 alm=1/0/2772738 p=1",
            "SWEET VREG V746: ok=1 m=7 ibb=1/1/5500 lab=1/1/5500 s10=1/1 s13=1/1 s1=1/1 p=1 d=0/0/0",
            "SWEET PMICGPIO V747: ok=1 m=3 g5=1/1/0 g6=1/1/0 g20=1/0/1 g21=1/0/0 i1=1/1/0 i5=1/0/1 p=1 d=0/0",
            "SWEET VADC V748: ok=1 m=3 v31=1/01/6000 tm34=1/01/5800 rr245=1/01/4200 p=1 d=0/0",
            "SWEET TEMPALARM V749: ok=1 m=7 pm=1/0/0/105 pmi=1/0/0/115 pm8005=1/0/0/125 p=1 d=0/0/0",
            "SWEET COINCELL V750: ok=1 en=1 rset=2100 vset=3200 ptype=0x1c psub=0x01 p=1 d=0",
            "SWEET REVID V751: ok=1 m=7 pm=2.0/2.0/51:01 pmi=2.0/2.0/51:01 pm8005=1.0/1.0/51:01 p=1 d=0/0/0",
            "SWEET BCL V752: ok=1 en=1 ptype=16 psub=03 sts=01/00 cfg=81 vbat=3900mv ibat=800ma vmin=3705mv imax=1600ma lmh=16:04/00 p=1 d=0/0",
            "SWEET TYPEC V753: ok=1 ptype=13 psub=02 rt=10 cc=cc1 mode=ufp_1p5a apsd=dcp usbin=in/1500ma st4=51 iclo=02 p=1 d=0/0",
            "SWEET FLASH V754: ok=1 ptype=24 psub=01 st=00/00/00 rt=00 mod=0 ch=off flt=ok state=idle ires=00 strb=0/0/0 p=1 d=0",
            "SWEET BATIF V755: ok=1 ptype=09 psub=02 rt=00 pres=present alrt=ok state=ok ship=0 ocp=1/4 lb=1/a fet=1 msrc=alg+thm malg=5 p=1 d=0",
            "SWEET DCIN V756: ok=1 dcin=26/05 rt=00 in=00/none icl=1500mA aicl=1 otg=26/02 rt=00 st=00/off cmd=0 ilim=500mA p=1 d=0/0",
            "SWEET CHGR V757: ok=1 ptype=26 psub=01 rt=02 st=02/fast temp=ok err=none en=1 fcc=1500mA fv=4380mV p=1 d=0",
            "SWEET RRADC V758: ok=1 ptype=1b psub=01 en=80 st=01 rt=00 uv=5000mV ui=1178mA die=254dC chg=381dC skin=251dC p=1 d=0",
            "SWEET PON V759: ok=1 ptype=01 psub=04 rt=00 pon=10 warm=00 poff=02 flt=0000 off=80 keys=none p=1 d=0",
            "SWEET PDPHY V760: ok=1 ptype=28 psub=01 rt=00 en=0 cfg=02 role=snk/ufp rev=3.0 ff=21 rx=00/0 bist=00 p=1 d=0",
            "SWEET WLED V761: ok=1 ctrl=1a/01 sink=1b/01 en=1 flt=00 rt=00 ovp=1 ilim=4 fsw=11 cs=30 b0=2048 b1=2048 p=1 d=0",
            "SWEET LPG V762: ok=1 id=05/02 en=0 src=7 c3=05/00/24/0 c4=05/00/24/0 c5=05/00/24/0 p=1 d=0",
            "SWEET QNOVO V763: ok=1 id=26/01 rev=1.0 en=0 pt=00 ptt=0 err=00/00 rt=00 pe=00/00 p=1 d=0",
            "SWEET MISC V764: ok=1 id=0a/09 dig=2.1 ana=1.0 rt=00 p=1 d=0",
            "SWEET PMIPON V765: ok=1 id=01/05 g=2 pon=01 warm=00 poff=08 off=04 flt=00/00 s3=01 rt=02 p=1 d=0",
            "SWEET SMBMISC V766: ok=1 id=26/07 tr=04 icl=3c/3c/00 aicl=01 pp=91 wd=00 rt=00 p=1 d=0",
            "SWEET OTG V767: ok=1 id=26/02 rid=40/10/04 st=08 rt=00 p=1 d=0",
            "SWEET PM8005GPIO V768: ok=1 id=10/10 g1=01/10/01/05/00/01 g2=00/00/00/05/00/00 p=1 d=0",
            "SWEET ADCTM V769: ok=1 id=08/10 st=01/00/00 btm=8 cfg=01/00/03/a4 en=80 rt=00 p=1 d=0",
            "SWEET LPGLUT V770: ok=1 id=05/03 rev=2.1 rt=00 l0=0000 l1=0000 l2=0000 l3=0000 p=1 d=0",
            "SWEET FGMEMIF V771: ok=1 id=0d/0d rev=2.1 rt=01 arb=01 cfg=80/00 ima=00/00/00/00 p=1 d=0",
            "SWEET FGBATTSOC V772: ok=1 id=20/09 rev=2.1 rt=01 alg=02/00/00 msoc=dc/dc pct=86 p=1 d=0",
            "SWEET FGBATTINFO V773: ok=1 id=0d/11 rev=0.0 sts=01 rt=00 temp=012c esr=0080 vbat=4184mV ibat=-319mA p=1 d=0",
            "SWEET PM8005S1 V774: ok=1 id=1c/02 rev=0.0 sts=80 en=1 vok=1 mode=06 vset=752mV p=1 d=0",
            "SWEET PM8005TA V775: ok=1 id=09/08 rev=1.0 sts=00 rt=00 stg=0 alm=0 en=1 sd=81/00 thr=115C asd=1 p=1 d=0",
            "SWEET PMI8998TA V776: ok=1 id=09/08 rev=1.0 sts=00 rt=00 stg=0 alm=0 en=1 sd=81/00 thr=115C asd=1 p=1 d=0",
            "SWEET PM8998TA V777: ok=1 id=09/08 rev=1.0 sts=00 rt=00 stg=0 alm=0 en=1 sd=81/00 thr=115C asd=1 p=1 d=0",
            "SWEET PM8998S10 V778: ok=1 id=1c/0a rev=0.1 sts=84 en=1 vok=1 mode=06 vset=752mV p=1 d=0",
            "SWEET PM8998S13 V779: ok=1 id=1c/0a rev=0.1 sts=84 en=1 vok=1 mode=06 vset=828mV p=1 d=0",
            "SWEET PMI8998IBB V780: ok=1 id=20/03 rev=1.1 sts=80 en=1 vok=1 sc=0 rdy=1 vset=5600mV p=1 d=0",
            "SWEET PMI8998LAB V781: ok=1 id=24/01 rev=1.1 sts=80 en=1 vok=1 sc=0 rdy=1 vset=5500mV p=1 d=0",
            "SWEET PMI8998TRILED V782: ok=1 id=19/00 rev=2.1 sts=00 src=01 en=00 r=0 g=0 b=0 p=1 d=0",
            "SWEET PMI8998HAP V783: ok=1 id=1b/01 rev=2.1 sts=00 en=00 act=00 vm=1a il=0f h_en=0 lra=1 p=1 d=0",
            "SWEET PM8998GPIO2 V784: ok=1 id=10/09 rev=2.1 sts=00 rt=00 mode=00 vin=00 pull=00 en=00 p=1 d=0",
        ]
        base: list[str] = []
        for l in _base_v740_periph_lines(tok_r47):
            if l.startswith("SWEET PERIPH V740:"):
                base.append(
                    "SWEET PERIPH V740: dt_hap=1 hap=1 rgb=1 hall=1 tsens=1 cpufreq=1 pwr=1 rtc=1 vreg=1 pmicgpio=1 vadc=1 tempalarm=1 coincell=1 revid=1 bcl=1 typec=1 flash=1 batif=1 dcin=1 chgr=1 rradc=1 pon=1 pdphy=1 wled=1 lpg=1 qnovo=1 misc=1 pmipon=1 smbmisc=1 otg=1"
                )
                base.append("SWEET PERIPH V740B: pm8005gpio=1 adctm=1 lpglut=1 fgmemif=1 fgbattsoc=1 fgbattinfo=1 pm8005s1=1 pm8005ta=1 pmi8998ta=1 pm8998ta=1 pm8998s10=1 pm8998s13=1 pmi8998ibb=1 pmi8998lab=1 pmi8998triled=1 pmi8998hap=1 pm8998gpio2=1")
            else:
                base.append(l)
        lines = base + _ux_turbo_lines() + v784_lines + _four_phase_return_lines(tok_r47)
        return _write_trial_dir(self.tmp / "gpu-v784-turbo-r1", tok_r47, lines)

    def test_79_v784_cli_flag_and_missing_pm8998gpio2_fail(self) -> None:
        r47 = self._make_good_r47_v784()
        out_buf = io.StringIO()
        with redirect_stdout(out_buf):
            rc = suite.main(["--v784-gpu-dir", str(r47), "--require-v784-gpu", "--v784"])
        self.assertEqual(rc, 0)
        parsed = json.loads(out_buf.getvalue())
        self.assertEqual(parsed["verdict"], "PASS", parsed["regressions"])
        self.assertEqual(parsed["summary"]["rounds_passed"], 1)

        r46_no_pm8998gpio2 = self._make_good_r46_v783()
        rep_miss = suite.verify_v740_live_suite(gpu_dir=r46_no_pm8998gpio2, enable_v784=True)
        self.assertEqual(rep_miss["verdict"], "FAIL")
        self.assertTrue(any("SWEET PM8998GPIO2 V784" in msg for msg in rep_miss["regressions"]))


    def _make_good_r48_v785(self) -> Path:
        tok_r48 = "a1b2c3d4524810ef"
        v785_lines = [
            "SWEET FB: display off",
            "SWEET FB BL SYNC: off=1 rc=0 duty=0 sleeps=1 wakes=0 faults=0",
            "SWEET FB: display on",
            "SWEET FB BL SYNC: off=0 rc=0 duty=1024 sleeps=1 wakes=1 faults=0",
            "SWEET HALL V741: lid=1 trans=1 poll_ok=4 cfg=0x00000003 io=0x00000000",
            "SWEET TSENS V742: ok=1 v=20/20 cpu=46.1 gpu=41.8 max=48.9 hw=2.3/2.3 poll=1 inv=0 oob=0",
            "SWEET CPUFREQ V743: ok=1 v=2/2 pwr=1900MHz(L=99,d=1) perf=2457MHz(L=128,d=1) lock=3 poll=1 inv=0 oob=0",
            "SWEET PWRTELE V744: ok=1 m=7 pon=0x01/0x00/0x02 smb=05/00/00/01/00/20 u=08 fg=86%/4185mV/-320mA p=1",
            "SWEET PMICRTC V745: ok=1 m=3 rtc=2769138 en=1 drift=+0 stale=0 alm=1/0/2772738 p=1",
            "SWEET VREG V746: ok=1 m=7 ibb=1/1/5500 lab=1/1/5500 s10=1/1 s13=1/1 s1=1/1 p=1 d=0/0/0",
            "SWEET PMICGPIO V747: ok=1 m=3 g5=1/1/0 g6=1/1/0 g20=1/0/1 g21=1/0/0 i1=1/1/0 i5=1/0/1 p=1 d=0/0",
            "SWEET VADC V748: ok=1 m=3 v31=1/01/6000 tm34=1/01/5800 rr245=1/01/4200 p=1 d=0/0",
            "SWEET TEMPALARM V749: ok=1 m=7 pm=1/0/0/105 pmi=1/0/0/115 pm8005=1/0/0/125 p=1 d=0/0/0",
            "SWEET COINCELL V750: ok=1 en=1 rset=2100 vset=3200 ptype=0x1c psub=0x01 p=1 d=0",
            "SWEET REVID V751: ok=1 m=7 pm=2.0/2.0/51:01 pmi=2.0/2.0/51:01 pm8005=1.0/1.0/51:01 p=1 d=0/0/0",
            "SWEET BCL V752: ok=1 en=1 ptype=16 psub=03 sts=01/00 cfg=81 vbat=3900mv ibat=800ma vmin=3705mv imax=1600ma lmh=16:04/00 p=1 d=0/0",
            "SWEET TYPEC V753: ok=1 ptype=13 psub=02 rt=10 cc=cc1 mode=ufp_1p5a apsd=dcp usbin=in/1500ma st4=51 iclo=02 p=1 d=0/0",
            "SWEET FLASH V754: ok=1 ptype=24 psub=01 st=00/00/00 rt=00 mod=0 ch=off flt=ok state=idle ires=00 strb=0/0/0 p=1 d=0",
            "SWEET BATIF V755: ok=1 ptype=09 psub=02 rt=00 pres=present alrt=ok state=ok ship=0 ocp=1/4 lb=1/a fet=1 msrc=alg+thm malg=5 p=1 d=0",
            "SWEET DCIN V756: ok=1 dcin=26/05 rt=00 in=00/none icl=1500mA aicl=1 otg=26/02 rt=00 st=00/off cmd=0 ilim=500mA p=1 d=0/0",
            "SWEET CHGR V757: ok=1 ptype=26 psub=01 rt=02 st=02/fast temp=ok err=none en=1 fcc=1500mA fv=4380mV p=1 d=0",
            "SWEET RRADC V758: ok=1 ptype=1b psub=01 en=80 st=01 rt=00 uv=5000mV ui=1178mA die=254dC chg=381dC skin=251dC p=1 d=0",
            "SWEET PON V759: ok=1 ptype=01 psub=04 rt=00 pon=10 warm=00 poff=02 flt=0000 off=80 keys=none p=1 d=0",
            "SWEET PDPHY V760: ok=1 ptype=28 psub=01 rt=00 en=0 cfg=02 role=snk/ufp rev=3.0 ff=21 rx=00/0 bist=00 p=1 d=0",
            "SWEET WLED V761: ok=1 ctrl=1a/01 sink=1b/01 en=1 flt=00 rt=00 ovp=1 ilim=4 fsw=11 cs=30 b0=2048 b1=2048 p=1 d=0",
            "SWEET LPG V762: ok=1 id=05/02 en=0 src=7 c3=05/00/24/0 c4=05/00/24/0 c5=05/00/24/0 p=1 d=0",
            "SWEET QNOVO V763: ok=1 id=26/01 rev=1.0 en=0 pt=00 ptt=0 err=00/00 rt=00 pe=00/00 p=1 d=0",
            "SWEET MISC V764: ok=1 id=0a/09 dig=2.1 ana=1.0 rt=00 p=1 d=0",
            "SWEET PMIPON V765: ok=1 id=01/05 g=2 pon=01 warm=00 poff=08 off=04 flt=00/00 s3=01 rt=02 p=1 d=0",
            "SWEET SMBMISC V766: ok=1 id=26/07 tr=04 icl=3c/3c/00 aicl=01 pp=91 wd=00 rt=00 p=1 d=0",
            "SWEET OTG V767: ok=1 id=26/02 rid=40/10/04 st=08 rt=00 p=1 d=0",
            "SWEET PM8005GPIO V768: ok=1 id=10/10 g1=01/10/01/05/00/01 g2=00/00/00/05/00/00 p=1 d=0",
            "SWEET ADCTM V769: ok=1 id=08/10 st=01/00/00 btm=8 cfg=01/00/03/a4 en=80 rt=00 p=1 d=0",
            "SWEET LPGLUT V770: ok=1 id=05/03 rev=2.1 rt=00 l0=0000 l1=0000 l2=0000 l3=0000 p=1 d=0",
            "SWEET FGMEMIF V771: ok=1 id=0d/0d rev=2.1 rt=01 arb=01 cfg=80/00 ima=00/00/00/00 p=1 d=0",
            "SWEET FGBATTSOC V772: ok=1 id=20/09 rev=2.1 rt=01 alg=02/00/00 msoc=dc/dc pct=86 p=1 d=0",
            "SWEET FGBATTINFO V773: ok=1 id=0d/11 rev=0.0 sts=01 rt=00 temp=012c esr=0080 vbat=4184mV ibat=-319mA p=1 d=0",
            "SWEET PM8005S1 V774: ok=1 id=1c/02 rev=0.0 sts=80 en=1 vok=1 mode=06 vset=752mV p=1 d=0",
            "SWEET PM8005TA V775: ok=1 id=09/08 rev=1.0 sts=00 rt=00 stg=0 alm=0 en=1 sd=81/00 thr=115C asd=1 p=1 d=0",
            "SWEET PMI8998TA V776: ok=1 id=09/08 rev=1.0 sts=00 rt=00 stg=0 alm=0 en=1 sd=81/00 thr=115C asd=1 p=1 d=0",
            "SWEET PM8998TA V777: ok=1 id=09/08 rev=1.0 sts=00 rt=00 stg=0 alm=0 en=1 sd=81/00 thr=115C asd=1 p=1 d=0",
            "SWEET PM8998S10 V778: ok=1 id=1c/0a rev=0.1 sts=84 en=1 vok=1 mode=06 vset=752mV p=1 d=0",
            "SWEET PM8998S13 V779: ok=1 id=1c/0a rev=0.1 sts=84 en=1 vok=1 mode=06 vset=828mV p=1 d=0",
            "SWEET PMI8998IBB V780: ok=1 id=20/03 rev=1.1 sts=80 en=1 vok=1 sc=0 rdy=1 vset=5600mV p=1 d=0",
            "SWEET PMI8998LAB V781: ok=1 id=24/01 rev=1.1 sts=80 en=1 vok=1 sc=0 rdy=1 vset=5500mV p=1 d=0",
            "SWEET PMI8998TRILED V782: ok=1 id=19/00 rev=2.1 sts=00 src=01 en=00 r=0 g=0 b=0 p=1 d=0",
            "SWEET PMI8998HAP V783: ok=1 id=1b/01 rev=2.1 sts=00 en=00 act=00 vm=1a il=0f h_en=0 lra=1 p=1 d=0",
            "SWEET PM8998GPIO2 V784: ok=1 id=10/09 rev=2.1 sts=00 rt=00 mode=00 vin=00 pull=00 en=00 p=1 d=0",
            "SWEET PM8998GPIO7 V785: ok=1 id=10/10 rev=2.1 sts=00 rt=00 mode=00 vin=00 pull=00 en=80 p=1 d=0",
        ]
        base: list[str] = []
        for l in _base_v740_periph_lines(tok_r48):
            if l.startswith("SWEET PERIPH V740:"):
                base.append(
                    "SWEET PERIPH V740: dt_hap=1 hap=1 rgb=1 hall=1 tsens=1 cpufreq=1 pwr=1 rtc=1 vreg=1 pmicgpio=1 vadc=1 tempalarm=1 coincell=1 revid=1 bcl=1 typec=1 flash=1 batif=1 dcin=1 chgr=1 rradc=1 pon=1 pdphy=1 wled=1 lpg=1 qnovo=1 misc=1 pmipon=1 smbmisc=1 otg=1"
                )
                base.append("SWEET PERIPH V740B: pm8005gpio=1 adctm=1 lpglut=1 fgmemif=1 fgbattsoc=1 fgbattinfo=1 pm8005s1=1 pm8005ta=1 pmi8998ta=1 pm8998ta=1 pm8998s10=1 pm8998s13=1 pmi8998ibb=1 pmi8998lab=1 pmi8998triled=1 pmi8998hap=1 pm8998gpio2=1 pm8998gpio7=1")
            else:
                base.append(l)
        lines = base + _ux_turbo_lines() + v785_lines + _four_phase_return_lines(tok_r48)
        return _write_trial_dir(self.tmp / "gpu-v785-turbo-r1", tok_r48, lines)

    def test_80_v785_cli_flag_and_missing_pm8998gpio7_fail(self) -> None:
        r48 = self._make_good_r48_v785()
        out_buf = io.StringIO()
        with redirect_stdout(out_buf):
            rc = suite.main(["--v785-gpu-dir", str(r48), "--require-v785-gpu", "--v785"])
        self.assertEqual(rc, 0)
        parsed = json.loads(out_buf.getvalue())
        self.assertEqual(parsed["verdict"], "PASS", parsed["regressions"])
        self.assertEqual(parsed["summary"]["rounds_passed"], 1)

        r47_no_pm8998gpio7 = self._make_good_r47_v784()
        rep_miss = suite.verify_v740_live_suite(gpu_dir=r47_no_pm8998gpio7, enable_v785=True)
        self.assertEqual(rep_miss["verdict"], "FAIL")
        self.assertTrue(any("SWEET PM8998GPIO7 V785" in msg for msg in rep_miss["regressions"]))


    def _make_good_r49_v786(self) -> Path:
        tok_r49 = "a1b2c3d4524810ef"
        v786_lines = [
            "SWEET FB: display off",
            "SWEET FB BL SYNC: off=1 rc=0 duty=0 sleeps=1 wakes=0 faults=0",
            "SWEET FB: display on",
            "SWEET FB BL SYNC: off=0 rc=0 duty=1024 sleeps=1 wakes=1 faults=0",
            "SWEET HALL V741: lid=1 trans=1 poll_ok=4 cfg=0x00000003 io=0x00000000",
            "SWEET TSENS V742: ok=1 v=20/20 cpu=46.1 gpu=41.8 max=48.9 hw=2.3/2.3 poll=1 inv=0 oob=0",
            "SWEET CPUFREQ V743: ok=1 v=2/2 pwr=1900MHz(L=99,d=1) perf=2457MHz(L=128,d=1) lock=3 poll=1 inv=0 oob=0",
            "SWEET PWRTELE V744: ok=1 m=7 pon=0x01/0x00/0x02 smb=05/00/00/01/00/20 u=08 fg=86%/4185mV/-320mA p=1",
            "SWEET PMICRTC V745: ok=1 m=3 rtc=2769138 en=1 drift=+0 stale=0 alm=1/0/2772738 p=1",
            "SWEET VREG V746: ok=1 m=7 ibb=1/1/5500 lab=1/1/5500 s10=1/1 s13=1/1 s1=1/1 p=1 d=0/0/0",
            "SWEET PMICGPIO V747: ok=1 m=3 g5=1/1/0 g6=1/1/0 g20=1/0/1 g21=1/0/0 i1=1/1/0 i5=1/0/1 p=1 d=0/0",
            "SWEET VADC V748: ok=1 m=3 v31=1/01/6000 tm34=1/01/5800 rr245=1/01/4200 p=1 d=0/0",
            "SWEET TEMPALARM V749: ok=1 m=7 pm=1/0/0/105 pmi=1/0/0/115 pm8005=1/0/0/125 p=1 d=0/0/0",
            "SWEET COINCELL V750: ok=1 en=1 rset=2100 vset=3200 ptype=0x1c psub=0x01 p=1 d=0",
            "SWEET REVID V751: ok=1 m=7 pm=2.0/2.0/51:01 pmi=2.0/2.0/51:01 pm8005=1.0/1.0/51:01 p=1 d=0/0/0",
            "SWEET BCL V752: ok=1 en=1 ptype=16 psub=03 sts=01/00 cfg=81 vbat=3900mv ibat=800ma vmin=3705mv imax=1600ma lmh=16:04/00 p=1 d=0/0",
            "SWEET TYPEC V753: ok=1 ptype=13 psub=02 rt=10 cc=cc1 mode=ufp_1p5a apsd=dcp usbin=in/1500ma st4=51 iclo=02 p=1 d=0/0",
            "SWEET FLASH V754: ok=1 ptype=24 psub=01 st=00/00/00 rt=00 mod=0 ch=off flt=ok state=idle ires=00 strb=0/0/0 p=1 d=0",
            "SWEET BATIF V755: ok=1 ptype=09 psub=02 rt=00 pres=present alrt=ok state=ok ship=0 ocp=1/4 lb=1/a fet=1 msrc=alg+thm malg=5 p=1 d=0",
            "SWEET DCIN V756: ok=1 dcin=26/05 rt=00 in=00/none icl=1500mA aicl=1 otg=26/02 rt=00 st=00/off cmd=0 ilim=500mA p=1 d=0/0",
            "SWEET CHGR V757: ok=1 ptype=26 psub=01 rt=02 st=02/fast temp=ok err=none en=1 fcc=1500mA fv=4380mV p=1 d=0",
            "SWEET RRADC V758: ok=1 ptype=1b psub=01 en=80 st=01 rt=00 uv=5000mV ui=1178mA die=254dC chg=381dC skin=251dC p=1 d=0",
            "SWEET PON V759: ok=1 ptype=01 psub=04 rt=00 pon=10 warm=00 poff=02 flt=0000 off=80 keys=none p=1 d=0",
            "SWEET PDPHY V760: ok=1 ptype=28 psub=01 rt=00 en=0 cfg=02 role=snk/ufp rev=3.0 ff=21 rx=00/0 bist=00 p=1 d=0",
            "SWEET WLED V761: ok=1 ctrl=1a/01 sink=1b/01 en=1 flt=00 rt=00 ovp=1 ilim=4 fsw=11 cs=30 b0=2048 b1=2048 p=1 d=0",
            "SWEET LPG V762: ok=1 id=05/02 en=0 src=7 c3=05/00/24/0 c4=05/00/24/0 c5=05/00/24/0 p=1 d=0",
            "SWEET QNOVO V763: ok=1 id=26/01 rev=1.0 en=0 pt=00 ptt=0 err=00/00 rt=00 pe=00/00 p=1 d=0",
            "SWEET MISC V764: ok=1 id=0a/09 dig=2.1 ana=1.0 rt=00 p=1 d=0",
            "SWEET PMIPON V765: ok=1 id=01/05 g=2 pon=01 warm=00 poff=08 off=04 flt=00/00 s3=01 rt=02 p=1 d=0",
            "SWEET SMBMISC V766: ok=1 id=26/07 tr=04 icl=3c/3c/00 aicl=01 pp=91 wd=00 rt=00 p=1 d=0",
            "SWEET OTG V767: ok=1 id=26/02 rid=40/10/04 st=08 rt=00 p=1 d=0",
            "SWEET PM8005GPIO V768: ok=1 id=10/10 g1=01/10/01/05/00/01 g2=00/00/00/05/00/00 p=1 d=0",
            "SWEET ADCTM V769: ok=1 id=08/10 st=01/00/00 btm=8 cfg=01/00/03/a4 en=80 rt=00 p=1 d=0",
            "SWEET LPGLUT V770: ok=1 id=05/03 rev=2.1 rt=00 l0=0000 l1=0000 l2=0000 l3=0000 p=1 d=0",
            "SWEET FGMEMIF V771: ok=1 id=0d/0d rev=2.1 rt=01 arb=01 cfg=80/00 ima=00/00/00/00 p=1 d=0",
            "SWEET FGBATTSOC V772: ok=1 id=20/09 rev=2.1 rt=01 alg=02/00/00 msoc=dc/dc pct=86 p=1 d=0",
            "SWEET FGBATTINFO V773: ok=1 id=0d/11 rev=0.0 sts=01 rt=00 temp=012c esr=0080 vbat=4184mV ibat=-319mA p=1 d=0",
            "SWEET PM8005S1 V774: ok=1 id=1c/02 rev=0.0 sts=80 en=1 vok=1 mode=06 vset=752mV p=1 d=0",
            "SWEET PM8005TA V775: ok=1 id=09/08 rev=1.0 sts=00 rt=00 stg=0 alm=0 en=1 sd=81/00 thr=115C asd=1 p=1 d=0",
            "SWEET PMI8998TA V776: ok=1 id=09/08 rev=1.0 sts=00 rt=00 stg=0 alm=0 en=1 sd=81/00 thr=115C asd=1 p=1 d=0",
            "SWEET PM8998TA V777: ok=1 id=09/08 rev=1.0 sts=00 rt=00 stg=0 alm=0 en=1 sd=81/00 thr=115C asd=1 p=1 d=0",
            "SWEET PM8998S10 V778: ok=1 id=1c/0a rev=0.1 sts=84 en=1 vok=1 mode=06 vset=752mV p=1 d=0",
            "SWEET PM8998S13 V779: ok=1 id=1c/0a rev=0.1 sts=84 en=1 vok=1 mode=06 vset=828mV p=1 d=0",
            "SWEET PMI8998IBB V780: ok=1 id=20/03 rev=1.1 sts=80 en=1 vok=1 sc=0 rdy=1 vset=5600mV p=1 d=0",
            "SWEET PMI8998LAB V781: ok=1 id=24/01 rev=1.1 sts=80 en=1 vok=1 sc=0 rdy=1 vset=5500mV p=1 d=0",
            "SWEET PMI8998TRILED V782: ok=1 id=19/00 rev=2.1 sts=00 src=01 en=00 r=0 g=0 b=0 p=1 d=0",
            "SWEET PMI8998HAP V783: ok=1 id=1b/01 rev=2.1 sts=00 en=00 act=00 vm=1a il=0f h_en=0 lra=1 p=1 d=0",
            "SWEET PM8998GPIO2 V784: ok=1 id=10/09 rev=2.1 sts=00 rt=00 mode=00 vin=00 pull=00 en=00 p=1 d=0",
            "SWEET PM8998GPIO7 V785: ok=1 id=10/10 rev=2.1 sts=00 rt=00 mode=00 vin=00 pull=00 en=80 p=1 d=0",
            "SWEET PM8998GPIO8 V786: ok=1 id=10/10 rev=2.1 sts=00 rt=00 mode=00 vin=00 pull=00 en=80 p=1 d=0",
        ]
        base: list[str] = []
        for l in _base_v740_periph_lines(tok_r49):
            if l.startswith("SWEET PERIPH V740:"):
                base.append(
                    "SWEET PERIPH V740: dt_hap=1 hap=1 rgb=1 hall=1 tsens=1 cpufreq=1 pwr=1 rtc=1 vreg=1 pmicgpio=1 vadc=1 tempalarm=1 coincell=1 revid=1 bcl=1 typec=1 flash=1 batif=1 dcin=1 chgr=1 rradc=1 pon=1 pdphy=1 wled=1 lpg=1 qnovo=1 misc=1 pmipon=1 smbmisc=1 otg=1"
                )
                base.append("SWEET PERIPH V740B: pm8005gpio=1 adctm=1 lpglut=1 fgmemif=1 fgbattsoc=1 fgbattinfo=1 pm8005s1=1 pm8005ta=1 pmi8998ta=1 pm8998ta=1 pm8998s10=1 pm8998s13=1 pmi8998ibb=1 pmi8998lab=1 pmi8998triled=1 pmi8998hap=1 pm8998gpio2=1 pm8998gpio7=1 pm8998gpio8=1")
            else:
                base.append(l)
        lines = base + _ux_turbo_lines() + v786_lines + _four_phase_return_lines(tok_r49)
        return _write_trial_dir(self.tmp / "gpu-v786-turbo-r1", tok_r49, lines)

    def test_81_v786_cli_flag_and_missing_pm8998gpio8_fail(self) -> None:
        r49 = self._make_good_r49_v786()
        out_buf = io.StringIO()
        with redirect_stdout(out_buf):
            rc = suite.main(["--v786-gpu-dir", str(r49), "--require-v786-gpu", "--v786"])
        self.assertEqual(rc, 0)
        parsed = json.loads(out_buf.getvalue())
        self.assertEqual(parsed["verdict"], "PASS", parsed["regressions"])
        self.assertEqual(parsed["summary"]["rounds_passed"], 1)

        r48_no_pm8998gpio8 = self._make_good_r48_v785()
        rep_miss = suite.verify_v740_live_suite(gpu_dir=r48_no_pm8998gpio8, enable_v786=True)
        self.assertEqual(rep_miss["verdict"], "FAIL")
        self.assertTrue(any("SWEET PM8998GPIO8 V786" in msg for msg in rep_miss["regressions"]))

    def _make_good_r50_v787(self) -> Path:
        tok_r50 = "a1b2c3d4525010ef"
        v787_lines = [
            "SWEET FB: display off",
            "SWEET FB BL SYNC: off=1 rc=0 duty=0 sleeps=1 wakes=0 faults=0",
            "SWEET FB: display on",
            "SWEET FB BL SYNC: off=0 rc=0 duty=1024 sleeps=1 wakes=1 faults=0",
            "SWEET HALL V741: lid=1 trans=1 poll_ok=4 cfg=0x00000003 io=0x00000000",
            "SWEET TSENS V742: ok=1 v=20/20 cpu=46.1 gpu=41.8 max=48.9 hw=2.3/2.3 poll=1 inv=0 oob=0",
            "SWEET CPUFREQ V743: ok=1 v=2/2 pwr=1900MHz(L=99,d=1) perf=2457MHz(L=128,d=1) lock=3 poll=1 inv=0 oob=0",
            "SWEET PWRTELE V744: ok=1 m=7 pon=0x01/0x00/0x02 smb=05/00/00/01/00/20 u=08 fg=86%/4185mV/-320mA p=1",
            "SWEET PMICRTC V745: ok=1 m=3 rtc=2769138 en=1 drift=+0 stale=0 alm=1/0/2772738 p=1",
            "SWEET VREG V746: ok=1 m=7 ibb=1/1/5500 lab=1/1/5500 s10=1/1 s13=1/1 s1=1/1 p=1 d=0/0/0",
            "SWEET PMICGPIO V747: ok=1 m=3 g5=1/1/0 g6=1/1/0 g20=1/0/1 g21=1/0/0 i1=1/1/0 i5=1/0/1 p=1 d=0/0",
            "SWEET VADC V748: ok=1 m=3 v31=1/01/6000 tm34=1/01/5800 rr245=1/01/4200 p=1 d=0/0",
            "SWEET TEMPALARM V749: ok=1 m=7 pm=1/0/0/105 pmi=1/0/0/115 pm8005=1/0/0/125 p=1 d=0/0/0",
            "SWEET COINCELL V750: ok=1 en=1 rset=2100 vset=3200 ptype=0x1c psub=0x01 p=1 d=0",
            "SWEET REVID V751: ok=1 m=7 pm=2.0/2.0/51:01 pmi=2.0/2.0/51:01 pm8005=1.0/1.0/51:01 p=1 d=0/0/0",
            "SWEET BCL V752: ok=1 en=1 ptype=16 psub=03 sts=01/00 cfg=81 vbat=3900mv ibat=800ma vmin=3705mv imax=1600ma lmh=16:04/00 p=1 d=0/0",
            "SWEET TYPEC V753: ok=1 ptype=13 psub=02 rt=10 cc=cc1 mode=ufp_1p5a apsd=dcp usbin=in/1500ma st4=51 iclo=02 p=1 d=0/0",
            "SWEET FLASH V754: ok=1 ptype=24 psub=01 st=00/00/00 rt=00 mod=0 ch=off flt=ok state=idle ires=00 strb=0/0/0 p=1 d=0",
            "SWEET BATIF V755: ok=1 ptype=09 psub=02 rt=00 pres=present alrt=ok state=ok ship=0 ocp=1/4 lb=1/a fet=1 msrc=alg+thm malg=5 p=1 d=0",
            "SWEET DCIN V756: ok=1 dcin=26/05 rt=00 in=00/none icl=1500mA aicl=1 otg=26/02 rt=00 st=00/off cmd=0 ilim=500mA p=1 d=0/0",
            "SWEET CHGR V757: ok=1 ptype=26 psub=01 rt=02 st=02/fast temp=ok err=none en=1 fcc=1500mA fv=4380mV p=1 d=0",
            "SWEET RRADC V758: ok=1 ptype=1b psub=01 en=80 st=01 rt=00 uv=5000mV ui=1178mA die=254dC chg=381dC skin=251dC p=1 d=0",
            "SWEET PON V759: ok=1 ptype=01 psub=04 rt=00 pon=10 warm=00 poff=02 flt=0000 off=80 keys=none p=1 d=0",
            "SWEET PDPHY V760: ok=1 ptype=28 psub=01 rt=00 en=0 cfg=02 role=snk/ufp rev=3.0 ff=21 rx=00/0 bist=00 p=1 d=0",
            "SWEET WLED V761: ok=1 ctrl=1a/01 sink=1b/01 en=1 flt=00 rt=00 ovp=1 ilim=4 fsw=11 cs=30 b0=2048 b1=2048 p=1 d=0",
            "SWEET LPG V762: ok=1 id=05/02 en=0 src=7 c3=05/00/24/0 c4=05/00/24/0 c5=05/00/24/0 p=1 d=0",
            "SWEET QNOVO V763: ok=1 id=26/01 rev=1.0 en=0 pt=00 ptt=0 err=00/00 rt=00 pe=00/00 p=1 d=0",
            "SWEET MISC V764: ok=1 id=0a/09 dig=2.1 ana=1.0 rt=00 p=1 d=0",
            "SWEET PMIPON V765: ok=1 id=01/05 g=2 pon=01 warm=00 poff=08 off=04 flt=00/00 s3=01 rt=02 p=1 d=0",
            "SWEET SMBMISC V766: ok=1 id=26/07 tr=04 icl=3c/3c/00 aicl=01 pp=91 wd=00 rt=00 p=1 d=0",
            "SWEET OTG V767: ok=1 id=26/02 rid=40/10/04 st=08 rt=00 p=1 d=0",
            "SWEET PM8005GPIO V768: ok=1 id=10/10 g1=01/10/01/05/00/01 g2=00/00/00/05/00/00 p=1 d=0",
            "SWEET ADCTM V769: ok=1 id=08/10 st=01/00/00 btm=8 cfg=01/00/03/a4 en=80 rt=00 p=1 d=0",
            "SWEET LPGLUT V770: ok=1 id=05/03 rev=2.1 rt=00 l0=0000 l1=0000 l2=0000 l3=0000 p=1 d=0",
            "SWEET FGMEMIF V771: ok=1 id=0d/0d rev=2.1 rt=01 arb=01 cfg=80/00 ima=00/00/00/00 p=1 d=0",
            "SWEET FGBATTSOC V772: ok=1 id=20/09 rev=2.1 rt=01 alg=02/00/00 msoc=dc/dc pct=86 p=1 d=0",
            "SWEET FGBATTINFO V773: ok=1 id=0d/11 rev=0.0 sts=01 rt=00 temp=012c esr=0080 vbat=4184mV ibat=-319mA p=1 d=0",
            "SWEET PM8005S1 V774: ok=1 id=1c/02 rev=0.0 sts=80 en=1 vok=1 mode=06 vset=752mV p=1 d=0",
            "SWEET PM8005TA V775: ok=1 id=09/08 rev=1.0 sts=00 rt=00 stg=0 alm=0 en=1 sd=81/00 thr=115C asd=1 p=1 d=0",
            "SWEET PMI8998TA V776: ok=1 id=09/08 rev=1.0 sts=00 rt=00 stg=0 alm=0 en=1 sd=81/00 thr=115C asd=1 p=1 d=0",
            "SWEET PM8998TA V777: ok=1 id=09/08 rev=1.0 sts=00 rt=00 stg=0 alm=0 en=1 sd=81/00 thr=115C asd=1 p=1 d=0",
            "SWEET PM8998S10 V778: ok=1 id=1c/0a rev=0.1 sts=84 en=1 vok=1 mode=06 vset=752mV p=1 d=0",
            "SWEET PM8998S13 V779: ok=1 id=1c/0a rev=0.1 sts=84 en=1 vok=1 mode=06 vset=828mV p=1 d=0",
            "SWEET PMI8998IBB V780: ok=1 id=20/03 rev=1.1 sts=80 en=1 vok=1 sc=0 rdy=1 vset=5600mV p=1 d=0",
            "SWEET PMI8998LAB V781: ok=1 id=24/01 rev=1.1 sts=80 en=1 vok=1 sc=0 rdy=1 vset=5500mV p=1 d=0",
            "SWEET PMI8998TRILED V782: ok=1 id=19/00 rev=2.1 sts=00 src=01 en=00 r=0 g=0 b=0 p=1 d=0",
            "SWEET PMI8998HAP V783: ok=1 id=1b/01 rev=2.1 sts=00 en=00 act=00 vm=1a il=0f h_en=0 lra=1 p=1 d=0",
            "SWEET PM8998GPIO2 V784: ok=1 id=10/09 rev=2.1 sts=00 rt=00 mode=00 vin=00 pull=00 en=00 p=1 d=0",
            "SWEET PM8998GPIO7 V785: ok=1 id=10/10 rev=2.1 sts=00 rt=00 mode=00 vin=00 pull=00 en=80 p=1 d=0",
            "SWEET PM8998GPIO8 V786: ok=1 id=10/10 rev=2.1 sts=00 rt=00 mode=00 vin=00 pull=00 en=80 p=1 d=0",
            "SWEET PM8998GPIO9 V787: ok=1 id=10/10 rev=2.1 sts=00 rt=00 mode=00 vin=00 pull=00 en=00 p=1 d=0",
        ]
        base: list[str] = []
        for l in _base_v740_periph_lines(tok_r50):
            if l.startswith("SWEET PERIPH V740:"):
                base.append(
                    "SWEET PERIPH V740: dt_hap=1 hap=1 rgb=1 hall=1 tsens=1 cpufreq=1 pwr=1 rtc=1 vreg=1 pmicgpio=1 vadc=1 tempalarm=1 coincell=1 revid=1 bcl=1 typec=1 flash=1 batif=1 dcin=1 chgr=1 rradc=1 pon=1 pdphy=1 wled=1 lpg=1 qnovo=1 misc=1 pmipon=1 smbmisc=1 otg=1"
                )
                base.append("SWEET PERIPH V740B: pm8005gpio=1 adctm=1 lpglut=1 fgmemif=1 fgbattsoc=1 fgbattinfo=1 pm8005s1=1 pm8005ta=1 pmi8998ta=1 pm8998ta=1 pm8998s10=1 pm8998s13=1 pmi8998ibb=1 pmi8998lab=1 pmi8998triled=1 pmi8998hap=1 pm8998gpio2=1 pm8998gpio7=1 pm8998gpio8=1")
                base.append("SWEET PERIPH V740C: pm8998gpio9=1")
            else:
                base.append(l)
        lines = base + _ux_turbo_lines() + v787_lines + _four_phase_return_lines(tok_r50)
        return _write_trial_dir(self.tmp / "gpu-v787-turbo-r1", tok_r50, lines)

    def test_82_v787_cli_flag_and_missing_pm8998gpio9_fail(self) -> None:
        r50 = self._make_good_r50_v787()
        out_buf = io.StringIO()
        with redirect_stdout(out_buf):
            rc = suite.main(["--v787-gpu-dir", str(r50), "--require-v787-gpu", "--v787"])
        self.assertEqual(rc, 0)
        parsed = json.loads(out_buf.getvalue())
        self.assertEqual(parsed["verdict"], "PASS", parsed["regressions"])
        self.assertEqual(parsed["summary"]["rounds_passed"], 1)

        r49_no_pm8998gpio9 = self._make_good_r49_v786()
        rep_miss = suite.verify_v740_live_suite(gpu_dir=r49_no_pm8998gpio9, enable_v787=True)
        self.assertEqual(rep_miss["verdict"], "FAIL")
        self.assertTrue(any("SWEET PM8998GPIO9 V787" in msg for msg in rep_miss["regressions"]))

if __name__ == "__main__":
    unittest.main(verbosity=2)
