#!/usr/bin/env python3
"""Unit tests for v740_periph_verifier.py (Python 3.12 stdlib only, 100% offline)."""

from __future__ import annotations

import io
import json
import sys
import tempfile
import unittest
from contextlib import redirect_stdout
from pathlib import Path

HERE = Path(__file__).resolve().parent
REPO_ROOT = HERE.parent.parent
if str(HERE) not in sys.path:
    sys.path.insert(0, str(HERE))

import v740_periph_verifier as verifier

TOKEN = "a1b2c3d4e5f60718"
REAL_HIST_LOG = (
    REPO_ROOT
    / "archive"
    / "evidence"
    / "metal-queue-20261113"
    / "lilac-v729-r7-gpu-20261113"
    / "cycle-01"
    / "serial.raw.log"
)


def make_golden_v740_lines() -> list[str]:
    return [
        "Darwin Kernel Version 22.0.0: v740",
        f"SWEET LOOP READY proto=1 token={TOKEN} mode=graceful pon=0x06",
        "SWEET PERIPH V740: dt_hap=1 hap=1 rgb=1 hall=1",
        "SWEET BACKLIGHT: selftest dim target=1024 res=0 duty0=1024 duty1=1024 fault=0 enabled=1 sinks=7 modulators=3 poison=0",
        "SWEET BACKLIGHT: selftest restore target=2048 res=0 duty0=2048 duty1=2048 fault=0 enabled=1 sinks=7 modulators=3 poison=0",
        "SWEET BACKLIGHT: AppleARMBacklight registered service=0xffffff8001234560 range=0..2048 value=2048 ceiling=2048 min=16 epoch=1",
        "SWEET FB: present cadence 30 Hz",
        "SWEET RMI4: starting in 10 s",
        "SWEET BATTERY: static fallback, 100% 4200mV 0mA current-valid=0 temperature=2500 temp-valid=0 external=1 charging=0 full=0 usb=0x00 st1=0x07 st2=0x00 rev=0 ibat_raw=0x0000",
        f"SWEET LOOP LIVE proto=1 token={TOKEN} mode=graceful pon=0x06",
        "VERMEER DEBUG: K70DBG004 events=142 tx=18000 rx=24 log=14000 dropped=0",
        "SWEET RMI4: fast-boot sweep skipped (sweetrmi4dbg=0)",
        "SWEET RMI4: PDT entries=4",
        "SWEET RMI4: F12 page=0 max=720x1280 obj=10 bytes=8",
        "SWEET RMI4: v740 poll_ms=8 idle_skip=1 hb_skip=12",
        "SWEET BATTERY: PMI8998 FG3 / measured MSOC, 100% 4312mV -12mA current-valid=1 temperature=3210 temp-valid=1 external=1 charging=0 full=1 usb=0x10 st1=0x46 st2=0x00 rev=2 ibat_raw=0x0018",
        "SWEET BATTERY SMB2: st3=0x01 st4=0x00 st7=0x08 cfg2=0x04",
        "SWEET HAP SVC: ms=40 vm=0x14 rc=0 total=1 rl=0",
        "SWEET RGB SVC: rgb=16,32,0 rc=0 upd=1",
        "SWEET BACKLIGHT: setProperties brightness=0 mapped_duty=0 level=0 has_level=0 fade=16384 rc=0x0 duty0=0 duty1=0 fault=0 poison=0",
        "SWEET BACKLIGHT: setProperties brightness=1024 mapped_duty=1024 level=0 has_level=0 fade=16384 rc=0x0 duty0=1024 duty1=1024 fault=0 poison=0",
        f"SWEET WLED SAMPLE token={TOKEN} id=1 state=4 fault=0 enabled=1 sinks=7 modulators=3 duty0=1024 duty1=1024 read_only=1 wire_crc=deadbeef",
        f"SWEET LOOP ACK FASTBOOT token={TOKEN} mode=graceful pon=0x06",
    ]


def make_golden_ux_turbo_lines() -> list[str]:
    return [
        "Darwin Kernel Version 22.0.0: v739",
        "boot-args: sweetrmi4delay=10 sweetenv=SpringBoard:GEO_FIX=1,GEO_GRID=1,GEO_SAFEAREA=1",
        f"SWEET LOOP READY proto=1 token={TOKEN} mode=graceful pon=0x06",
        "SWEET FB: present cadence 30 Hz",
        "SWEET RMI4: starting in 10 s",
        f"SWEET LOOP LIVE proto=1 token={TOKEN} mode=graceful pon=0x06",
        "VERMEER DEBUG: K70DBG004 events=120 tx=15000 rx=20 log=11000 dropped=0",
        "SWEET QUIET STUB proc=fairplayd.H2 pid=112 action=pause",
        "SWEET QUIET STUB proc=bluetoothd pid=118 action=pause",
        "SWEET QUIET STUB proc=assetsd pid=144 action=pause",
        "SWEET QUIET STUB proc=KonaSynthesizer pid=201 action=pause",
        "exec ReportCrash",
        "SWEET AKS: ReportCrash sel 17 arg0 0 in 1/0 out 0/4096 -> 0x0",
        "SWEET GEOSAFEAREA MODE enabled=1 window_hook=1 corner_hook=1",
        "SWEET GEO: window=0 safe_area=20,0,0,0 ABI=UIEdgeInsets64",
        "SWEET GLAYOUT BEGIN rev=4 after_ctor=120 points=360,640 pixels=720,1280 scale=2 grid=1",
        "SWEET GLAYOUT GRID n=12 rows=5 cols=4 spacing=16,17.5 list=360,520 valid=1",
        "SWEET GLAYOUT END rev=4 visited=128 recorded=48 grids=1 refused=0 truncated=0 write_failures=0 tree_nodes=48 owners=16",
        f"SWEET LOOP ACK FASTBOOT token={TOKEN} mode=graceful pon=0x06",
    ]


def make_golden_combined_lines() -> list[str]:
    v740 = make_golden_v740_lines()[:-1]  # drop ACK
    ux_extra = [
        "SWEET QUIET STUB proc=fairplayd.H2 pid=112 action=pause",
        "SWEET QUIET STUB proc=assetsd pid=144 action=pause",
        "SWEET QUIET STUB proc=SiriTTSSynthesizerAU pid=209 action=pause",
        "exec ReportCrash",
        "SWEET GEOSAFEAREA MODE enabled=1 window_hook=1 corner_hook=1",
        "SWEET GEO: window=0 safe_area=20,0,0,0 ABI=UIEdgeInsets64",
        "SWEET GLAYOUT BEGIN rev=4 after_ctor=120 points=360,640 pixels=720,1280 scale=2 grid=1",
        "SWEET GLAYOUT GRID n=12 rows=5 cols=4 spacing=16,17.5 list=360,520 valid=1",
        "SWEET GLAYOUT END rev=4 visited=128 recorded=48 grids=1 refused=0 truncated=0 write_failures=0 tree_nodes=48 owners=16",
        f"SWEET LOOP ACK FASTBOOT token={TOKEN} mode=graceful pon=0x06",
    ]
    return v740 + ux_extra


def to_bytes(lines: list[str]) -> bytes:
    return ("\n".join(lines) + "\n").encode("utf-8")


class TestV740PeriphVerifier(unittest.TestCase):
    # ---- 1..3: Golden positive paths ----
    def test_01_golden_v740_periph_pass(self) -> None:
        report = verifier.verify_log_bytes(
            to_bytes(make_golden_v740_lines()),
            modes=("v740-periph",),
            require_backlight_off_wake=True,
            require_backlight_fade=True,
        )
        self.assertEqual(report["verdict"], "PASS")
        self.assertEqual(report["summary"]["passed"], 5)
        self.assertEqual(report["summary"]["failed"], 0)
        self.assertEqual(report["window"]["mode"], "live_to_ack")
        self.assertEqual(report["window"]["token"], TOKEN)
        self.assertTrue(report["checks"]["backlight_v740"]["metrics"]["sinks7_accepted"])
        self.assertTrue(report["checks"]["sweet_battery_v740"]["metrics"]["inhibit_charge_full1_verified"])
        self.assertEqual(report["checks"]["touch_rmi4_v740"]["metrics"]["poll_ms"], 8)
        self.assertAlmostEqual(report["checks"]["touch_rmi4_v740"]["metrics"]["estimated_active_hz"], 102.0)
        self.assertTrue(report["checks"]["serial_integrity"]["metrics"]["dropped_zero"])
        # Verify 1-based line numbers are recorded
        ev = report["checks"]["periph_iokit_services"]["evidence"]
        self.assertEqual(ev[0]["line"], 3)
        self.assertIn("SWEET PERIPH V740:", ev[0]["text"])

    def test_02_golden_ux_turbo_pass(self) -> None:
        report = verifier.verify_log_bytes(
            to_bytes(make_golden_ux_turbo_lines()),
            modes=("ux-turbo",),
        )
        self.assertEqual(report["verdict"], "PASS")
        self.assertEqual(report["summary"]["passed"], 5)
        self.assertEqual(report["summary"]["failed"], 0)
        self.assertTrue(report["checks"]["fb_refresh_30hz"]["metrics"]["target_30hz_confirmed"])
        self.assertEqual(report["checks"]["touch_fast_delay"]["metrics"]["observed_delay_s"], [10])
        q = report["checks"]["quiet_stub_and_reportcrash"]["metrics"]
        self.assertEqual(q["quiet_stub_total_hits"], 4)
        self.assertEqual(q["reportcrash_exec_count"], 1)
        self.assertEqual(q["reportcrash_aks_count"], 1)
        self.assertGreater(q["reportcrash_aks_reduction_pct"], 95.0)
        g = report["checks"]["geo_safearea_and_glayout"]["metrics"]
        self.assertTrue(g["safearea_narrowed_20_0_0_0"])
        self.assertTrue(g["glayout_rows5_valid"])

    def test_03_golden_combined_both_modes_pass(self) -> None:
        report = verifier.verify_log_bytes(
            to_bytes(make_golden_combined_lines()),
            modes=("v740-periph", "ux-turbo"),
        )
        self.assertEqual(report["verdict"], "PASS")
        self.assertEqual(report["summary"]["total"], 9)
        self.assertEqual(report["summary"]["passed"], 9)
        self.assertEqual(report["regressions"], [])

    # ---- 4..6: Real historical silicon serial log (read-only) ----
    def test_04_real_historical_log_v740_detects_missing_v740_features(self) -> None:
        self.assertTrue(REAL_HIST_LOG.is_file(), f"Missing real sample: {REAL_HIST_LOG}")
        raw = REAL_HIST_LOG.read_bytes()
        report = verifier.verify_log_bytes(raw, log_label=str(REAL_HIST_LOG), modes=("v740-periph",))
        self.assertEqual(report["verdict"], "FAIL")
        self.assertEqual(report["window"]["mode"], "live_to_ack")
        self.assertEqual(report["window"]["token"], "157b08fd979f8c9f")
        # Serial integrity on real v729 log must PASS (dropped=0 and <=180B)
        self.assertEqual(report["checks"]["serial_integrity"]["status"], "PASS")
        self.assertTrue(report["checks"]["serial_integrity"]["metrics"]["dropped_zero"])
        # Missing v740 features must FAIL
        self.assertEqual(report["checks"]["periph_iokit_services"]["status"], "FAIL")
        self.assertEqual(report["checks"]["touch_rmi4_v740"]["status"], "FAIL")
        self.assertEqual(report["checks"]["sweet_battery_v740"]["status"], "FAIL")

    def test_05_real_historical_log_ux_turbo_detects_legacy_10hz_60s_and_storm(self) -> None:
        raw = REAL_HIST_LOG.read_bytes()
        report = verifier.verify_log_bytes(raw, log_label=str(REAL_HIST_LOG), modes=("ux-turbo",))
        self.assertEqual(report["verdict"], "FAIL")
        self.assertEqual(report["checks"]["fb_refresh_30hz"]["status"], "FAIL")
        self.assertEqual(report["checks"]["fb_refresh_30hz"]["metrics"]["observed_hz"], [10])
        self.assertEqual(report["checks"]["touch_fast_delay"]["status"], "FAIL")
        self.assertEqual(report["checks"]["touch_fast_delay"]["metrics"]["observed_delay_s"], [60])
        self.assertEqual(report["checks"]["quiet_stub_and_reportcrash"]["status"], "FAIL")
        self.assertGreater(
            report["checks"]["quiet_stub_and_reportcrash"]["metrics"]["reportcrash_aks_count"], 10
        )

    def test_06_cli_with_real_historical_baseline_log(self) -> None:
        with tempfile.TemporaryDirectory() as td:
            td_path = Path(td)
            turbo_log = td_path / "turbo.raw.log"
            out_json = td_path / "report.json"
            turbo_log.write_bytes(to_bytes(make_golden_ux_turbo_lines()))
            buf = io.StringIO()
            with redirect_stdout(buf):
                rc = verifier.main([
                    "--log", str(turbo_log),
                    "--mode", "ux-turbo",
                    "--baseline-log", str(REAL_HIST_LOG),
                    "--output", str(out_json),
                ])
            self.assertEqual(rc, 0)
            data = json.loads(out_json.read_text(encoding="utf-8"))
            self.assertEqual(data["verdict"], "PASS")
            self.assertGreater(
                data["checks"]["quiet_stub_and_reportcrash"]["metrics"]["baseline_reportcrash_aks"], 10
            )

    # ---- 7..16: v740-periph negative & boundary cases ----
    def test_07_periph_missing_registration_line_fails(self) -> None:
        lines = [l for l in make_golden_v740_lines() if not l.startswith("SWEET PERIPH V740:")]
        report = verifier.verify_log_bytes(to_bytes(lines), modes=("v740-periph",))
        self.assertEqual(report["verdict"], "FAIL")
        self.assertEqual(report["checks"]["periph_iokit_services"]["status"], "FAIL")

    def test_08_periph_partial_service_registration_fails(self) -> None:
        lines = [
            l.replace("hall=1", "hall=0") if l.startswith("SWEET PERIPH V740:") else l
            for l in make_golden_v740_lines()
        ]
        report = verifier.verify_log_bytes(to_bytes(lines), modes=("v740-periph",))
        self.assertEqual(report["verdict"], "FAIL")
        self.assertTrue(
            any("hall=0" in r for r in report["checks"]["periph_iokit_services"]["regressions"])
        )

    def test_09_periph_dt_haptics_miss_regression_fails(self) -> None:
        lines = make_golden_v740_lines()
        lines.insert(11, "IOK backboardd: path IODeviceTree:/product/haptics -> none")
        report = verifier.verify_log_bytes(to_bytes(lines), modes=("v740-periph",))
        self.assertEqual(report["verdict"], "FAIL")
        self.assertEqual(report["checks"]["periph_iokit_services"]["metrics"]["dt_haptics_miss_count"], 1)

    def test_10_periph_rate_limit_rc_allowed_but_hw_fault_fails(self) -> None:
        # Rate-limit rc=-3 (hap) and rc=-2 (rgb) are expected guardrails -> PASS
        lines_rl = [
            l.replace("rc=0 total=1 rl=0", "rc=-3 total=1 rl=1").replace("rc=0 upd=1", "rc=-2 upd=1")
            for l in make_golden_v740_lines()
        ]
        rep_ok = verifier.verify_log_bytes(to_bytes(lines_rl), modes=("v740-periph",))
        self.assertEqual(rep_ok["verdict"], "PASS")
        # Lane fault rc=-5 -> FAIL
        lines_fault = [
            l.replace("rc=0 total=1 rl=0", "rc=-5 total=1 rl=0")
            for l in make_golden_v740_lines()
        ]
        rep_fail = verifier.verify_log_bytes(to_bytes(lines_fault), modes=("v740-periph",))
        self.assertEqual(rep_fail["verdict"], "FAIL")
        self.assertEqual(rep_fail["checks"]["periph_iokit_services"]["status"], "FAIL")

    def test_11_backlight_sinks_invalid_fails_and_sinks3_passes(self) -> None:
        lines_bad = [l.replace("sinks=7", "sinks=5") for l in make_golden_v740_lines()]
        rep_bad = verifier.verify_log_bytes(to_bytes(lines_bad), modes=("v740-periph",))
        self.assertEqual(rep_bad["verdict"], "FAIL")
        self.assertEqual(rep_bad["checks"]["backlight_v740"]["status"], "FAIL")
        self.assertTrue(any("sinks=5" in r for r in rep_bad["checks"]["backlight_v740"]["regressions"]))

        lines_s3 = [l.replace("sinks=7", "sinks=3") for l in make_golden_v740_lines()]
        rep_s3 = verifier.verify_log_bytes(to_bytes(lines_s3), modes=("v740-periph",))
        self.assertEqual(rep_s3["verdict"], "PASS")

    def test_12_backlight_prepare_refused_or_setproperties_error_fails(self) -> None:
        lines = make_golden_v740_lines()
        lines.insert(4, "SWEET BACKLIGHT: prepare refused state=4 fault=0 en=1 sinks=7 mod=3 duty0=2048 duty1=2048")
        rep = verifier.verify_log_bytes(to_bytes(lines), modes=("v740-periph",))
        self.assertEqual(rep["verdict"], "FAIL")
        self.assertEqual(rep["checks"]["backlight_v740"]["status"], "FAIL")

        lines2 = [
            l.replace("rc=0x0 duty0=0", "rc=0xe00002bc duty0=0")
            for l in make_golden_v740_lines()
        ]
        rep2 = verifier.verify_log_bytes(to_bytes(lines2), modes=("v740-periph",))
        self.assertEqual(rep2["verdict"], "FAIL")
        self.assertEqual(rep2["checks"]["backlight_v740"]["status"], "FAIL")

    def test_13_battery_inhibit_charge_full0_regression_fails(self) -> None:
        lines = [
            l.replace("full=1 usb=0x10 st1=0x46", "full=0 usb=0x10 st1=0x46")
            for l in make_golden_v740_lines()
        ]
        rep = verifier.verify_log_bytes(to_bytes(lines), modes=("v740-periph",))
        self.assertEqual(rep["verdict"], "FAIL")
        self.assertEqual(rep["checks"]["sweet_battery_v740"]["status"], "FAIL")
        self.assertTrue(
            any("INHIBIT_CHARGE regression" in r for r in rep["checks"]["sweet_battery_v740"]["regressions"])
        )

    def test_14_battery_hard_error_suppresses_full_and_missing_smb2_fails(self) -> None:
        # Hard error st2=0x20 (BAT_OV) with full=0 is valid per LILAC_SMB2_HARD_ERROR_MASK=0x73
        lines_err = [
            l.replace("full=1 usb=0x10 st1=0x46 st2=0x00", "full=0 usb=0x10 st1=0x46 st2=0x20")
            for l in make_golden_v740_lines()
        ]
        rep_ok = verifier.verify_log_bytes(to_bytes(lines_err), modes=("v740-periph",))
        self.assertEqual(rep_ok["verdict"], "PASS")

        # Missing 4-reg SMB2 line -> FAIL
        lines_no_smb2 = [l for l in make_golden_v740_lines() if not l.startswith("SWEET BATTERY SMB2:")]
        rep_fail = verifier.verify_log_bytes(to_bytes(lines_no_smb2), modes=("v740-periph",))
        self.assertEqual(rep_fail["verdict"], "FAIL")
        self.assertEqual(rep_fail["checks"]["sweet_battery_v740"]["status"], "FAIL")

    def test_15_touch_rmi4_debug_sweep_present_fails(self) -> None:
        lines = make_golden_v740_lines()
        lines.insert(12, "SWEET RMI4: P0 0x00=0x12")
        lines.insert(13, "SWEET RMI4: PG0 0x00: 01 02 03 04 05 06 07 08")
        rep = verifier.verify_log_bytes(to_bytes(lines), modes=("v740-periph",))
        self.assertEqual(rep["verdict"], "FAIL")
        self.assertEqual(rep["checks"]["touch_rmi4_v740"]["status"], "FAIL")
        self.assertEqual(rep["checks"]["touch_rmi4_v740"]["metrics"]["debug_sweep_line_count"], 2)

    def test_16_touch_rmi4_idle_skip_off_and_poll_ms_bounds(self) -> None:
        lines_off = [l.replace("idle_skip=1", "idle_skip=0") for l in make_golden_v740_lines()]
        rep_fail = verifier.verify_log_bytes(to_bytes(lines_off), modes=("v740-periph",))
        self.assertEqual(rep_fail["verdict"], "FAIL")
        rep_allow = verifier.verify_log_bytes(
            to_bytes(lines_off), modes=("v740-periph",), allow_idle_skip_off=True
        )
        self.assertEqual(rep_allow["verdict"], "PASS")

        lines_slow = [l.replace("poll_ms=8", "poll_ms=25") for l in make_golden_v740_lines()]
        rep_slow = verifier.verify_log_bytes(to_bytes(lines_slow), modes=("v740-periph",))
        self.assertEqual(rep_slow["verdict"], "FAIL")

    # ---- 17..19: Serial completeness & 180B line-length gate ----
    def test_17_serial_dropped_nonzero_fails(self) -> None:
        lines = [l.replace("dropped=0", "dropped=3") for l in make_golden_v740_lines()]
        rep = verifier.verify_log_bytes(to_bytes(lines), modes=("v740-periph",))
        self.assertEqual(rep["verdict"], "FAIL")
        self.assertEqual(rep["checks"]["serial_integrity"]["status"], "FAIL")
        self.assertEqual(rep["checks"]["serial_integrity"]["metrics"]["max_dropped"], 3)

    def test_18_serial_line_length_gate_180b_boundary(self) -> None:
        # Exactly 180 B -> PASS
        prefix = "SWEET RMI4: "
        line_180 = prefix + ("x" * (180 - len(prefix)))
        self.assertEqual(len(line_180.encode("utf-8")), 180)
        lines_180 = make_golden_v740_lines()
        lines_180.insert(14, line_180)
        rep_ok = verifier.verify_log_bytes(to_bytes(lines_180), modes=("v740-periph",))
        self.assertEqual(rep_ok["verdict"], "PASS")
        self.assertEqual(rep_ok["checks"]["serial_integrity"]["metrics"]["scoped_max_line_bytes"], 180)

        # 181 B -> FAIL
        line_181 = prefix + ("x" * (181 - len(prefix)))
        lines_181 = make_golden_v740_lines()
        lines_181.insert(14, line_181)
        rep_fail = verifier.verify_log_bytes(to_bytes(lines_181), modes=("v740-periph",))
        self.assertEqual(rep_fail["verdict"], "FAIL")
        self.assertEqual(rep_fail["checks"]["serial_integrity"]["metrics"]["over_limit_count"], 1)

    def test_19_window_token_mismatch_and_out_of_order_fails(self) -> None:
        rep_bad_tok = verifier.verify_log_bytes(
            to_bytes(make_golden_v740_lines()),
            modes=("v740-periph",),
            token="0000000000000000",
        )
        self.assertEqual(rep_bad_tok["verdict"], "FAIL")

        # Swap LIVE and ACK order
        lines = make_golden_v740_lines()
        live_i = next(i for i, l in enumerate(lines) if "SWEET LOOP LIVE" in l)
        ack_i = next(i for i, l in enumerate(lines) if "SWEET LOOP ACK" in l)
        lines[live_i], lines[ack_i] = lines[ack_i], lines[live_i]
        rep_ooo = verifier.verify_log_bytes(to_bytes(lines), modes=("v740-periph",), token=TOKEN)
        self.assertEqual(rep_ooo["verdict"], "FAIL")

    # ---- 20..26: UX Turbo negative & boundary cases ----
    def test_20_ux_turbo_fb_10hz_and_cmdline_throttle_fails(self) -> None:
        lines_10 = [l.replace("present cadence 30 Hz", "present cadence 10 Hz") for l in make_golden_ux_turbo_lines()]
        rep = verifier.verify_log_bytes(to_bytes(lines_10), modes=("ux-turbo",))
        self.assertEqual(rep["verdict"], "FAIL")
        self.assertEqual(rep["checks"]["fb_refresh_30hz"]["status"], "FAIL")

        lines_arg = make_golden_ux_turbo_lines()
        lines_arg.insert(1, "boot-args: sweetfb_hz=10 sweetrmi4delay=10")
        rep2 = verifier.verify_log_bytes(to_bytes(lines_arg), modes=("ux-turbo",))
        self.assertEqual(rep2["verdict"], "FAIL")
        self.assertTrue(rep2["checks"]["fb_refresh_30hz"]["metrics"]["sweetfb_hz10_present"])

    def test_21_ux_turbo_touch_delay_boundaries(self) -> None:
        for ok_delay in (5, 10, 15):
            lines = [
                l.replace("starting in 10 s", f"starting in {ok_delay} s").replace(
                    "sweetrmi4delay=10", f"sweetrmi4delay={ok_delay}"
                )
                for l in make_golden_ux_turbo_lines()
            ]
            rep = verifier.verify_log_bytes(to_bytes(lines), modes=("ux-turbo",))
            self.assertEqual(rep["verdict"], "PASS", f"delay={ok_delay} should pass")

        lines_slow = [
            l.replace("starting in 10 s", "starting in 45 s").replace("sweetrmi4delay=10", "sweetrmi4delay=45")
            for l in make_golden_ux_turbo_lines()
        ]
        rep_slow = verifier.verify_log_bytes(to_bytes(lines_slow), modes=("ux-turbo",))
        self.assertEqual(rep_slow["verdict"], "FAIL")
        self.assertEqual(rep_slow["checks"]["touch_fast_delay"]["status"], "FAIL")

    def test_22_ux_turbo_quiet_stub_missing_or_bad_action_fails(self) -> None:
        lines_no_q = [l for l in make_golden_ux_turbo_lines() if not l.startswith("SWEET QUIET STUB ")]
        rep = verifier.verify_log_bytes(to_bytes(lines_no_q), modes=("ux-turbo",))
        self.assertEqual(rep["verdict"], "FAIL")
        self.assertEqual(rep["checks"]["quiet_stub_and_reportcrash"]["status"], "FAIL")

        lines_bad_act = [
            l.replace("action=pause", "action=exit", 1) if "fairplayd.H2" in l else l
            for l in make_golden_ux_turbo_lines()
        ]
        rep2 = verifier.verify_log_bytes(to_bytes(lines_bad_act), modes=("ux-turbo",))
        self.assertEqual(rep2["verdict"], "FAIL")

    def test_23_ux_turbo_reportcrash_storm_exceeds_threshold_fails(self) -> None:
        lines = make_golden_ux_turbo_lines()
        for _ in range(60):
            lines.insert(12, "SWEET AKS: ReportCrash sel 17 arg0 0 in 1/0 out 0/4096 -> 0x0")
        rep = verifier.verify_log_bytes(to_bytes(lines), modes=("ux-turbo",))
        self.assertEqual(rep["verdict"], "FAIL")
        self.assertEqual(rep["checks"]["quiet_stub_and_reportcrash"]["status"], "FAIL")
        self.assertEqual(rep["checks"]["quiet_stub_and_reportcrash"]["metrics"]["reportcrash_aks_count"], 61)

    def test_24_ux_turbo_geo_safearea_not_narrowed_fails(self) -> None:
        lines = [
            l.replace("safe_area=20,0,0,0", "safe_area=38,0,29,0")
            for l in make_golden_ux_turbo_lines()
        ]
        rep = verifier.verify_log_bytes(to_bytes(lines), modes=("ux-turbo",))
        self.assertEqual(rep["verdict"], "FAIL")
        self.assertEqual(rep["checks"]["geo_safearea_and_glayout"]["status"], "FAIL")

    def test_25_ux_turbo_geo_safearea_custom_bottom_floor_passes(self) -> None:
        lines = [
            l.replace("safe_area=20,0,0,0", "safe_area=20,0,12,0")
            for l in make_golden_ux_turbo_lines()
        ]
        rep = verifier.verify_log_bytes(
            to_bytes(lines), modes=("ux-turbo",), safearea_bottom=12.0
        )
        self.assertEqual(rep["verdict"], "PASS")
        self.assertTrue(rep["checks"]["geo_safearea_and_glayout"]["metrics"]["safearea_narrowed_20_0_0_0"])

    def test_26_ux_turbo_glayout_rows4_or_truncated_regression_fails(self) -> None:
        lines_r4 = [l.replace("rows=5", "rows=4") for l in make_golden_ux_turbo_lines()]
        rep1 = verifier.verify_log_bytes(to_bytes(lines_r4), modes=("ux-turbo",))
        self.assertEqual(rep1["verdict"], "FAIL")
        self.assertEqual(rep1["checks"]["geo_safearea_and_glayout"]["status"], "FAIL")

        lines_trunc = [l.replace("truncated=0", "truncated=1") for l in make_golden_ux_turbo_lines()]
        rep2 = verifier.verify_log_bytes(to_bytes(lines_trunc), modes=("ux-turbo",))
        self.assertEqual(rep2["verdict"], "FAIL")
        self.assertEqual(rep2["checks"]["geo_safearea_and_glayout"]["status"], "FAIL")

    def test_27_ux_turbo_safearea_off_skips_safearea_cleanly(self) -> None:
        lines = [
            l for l in make_golden_ux_turbo_lines()
            if "GEO_SAFEAREA" not in l and "SWEET GEOSAFEAREA" not in l
            and "SWEET GEO:" not in l and "SWEET GLAYOUT" not in l
        ]
        rep = verifier.verify_log_bytes(
            to_bytes(lines), modes=("ux-turbo",), expect_safearea="off"
        )
        self.assertEqual(rep["verdict"], "PASS")
        self.assertEqual(rep["checks"]["geo_safearea_and_glayout"]["status"], "SKIP")

    def test_28_cli_run_dir_auto_token_and_exit_codes(self) -> None:
        with tempfile.TemporaryDirectory() as td:
            run_dir = Path(td) / "trial-run"
            (run_dir / "cycle-01").mkdir(parents=True)
            (run_dir / "cycle-01" / "serial.raw.log").write_bytes(
                to_bytes(make_golden_combined_lines())
            )
            (run_dir / "results.json").write_text(
                json.dumps([{"artifact": {"token": TOKEN}}]), encoding="utf-8"
            )
            buf = io.StringIO()
            with redirect_stdout(buf):
                rc = verifier.main(["--run-dir", str(run_dir), "--mode", "both"])
            self.assertEqual(rc, 0)
            parsed = json.loads(buf.getvalue())
            self.assertEqual(parsed["verdict"], "PASS")
            self.assertEqual(parsed["device_operations"], 0)
            self.assertEqual(parsed["window"]["token"], TOKEN)

            # Corrupt dropped=0 -> exit code 1
            bad_log = to_bytes(
                [l.replace("dropped=0", "dropped=2") for l in make_golden_combined_lines()]
            )
            (run_dir / "cycle-01" / "serial.raw.log").write_bytes(bad_log)
            buf2 = io.StringIO()
            with redirect_stdout(buf2):
                rc2 = verifier.main(["--run-dir", str(run_dir), "--mode", "both"])
            self.assertEqual(rc2, 1)
            self.assertEqual(json.loads(buf2.getvalue())["verdict"], "FAIL")

    # ---- 29..31: Real v740 libignition concatenated serial line & sinks=3 ----
    def test_29_libignition_concat_backlight_registered_and_sinks3_passes(self) -> None:
        lines = []
        for l in make_golden_v740_lines():
            if l.startswith("SWEET BACKLIGHT: AppleARMBacklight registered "):
                l = "libignition: waiting for launchd/mach_init... " + l
            elif "sinks=7" in l:
                l = l.replace("sinks=7", "sinks=3")
            lines.append(l)
        rep = verifier.verify_log_bytes(to_bytes(lines), modes=("v740-periph",))
        self.assertEqual(rep["verdict"], "PASS")
        bl = rep["checks"]["backlight_v740"]["metrics"]
        self.assertTrue(bl["registered"])
        self.assertEqual(bl["observed_sinks"], [3])
        self.assertTrue(bl["sinks_accepted"])
        self.assertFalse(bl["sinks7_accepted"])
        self.assertEqual(rep["checks"]["serial_integrity"]["status"], "PASS")

    def test_30_libignition_concat_selftest_and_quiet_stub_passes(self) -> None:
        lines = []
        for l in make_golden_combined_lines():
            if l.startswith("SWEET BACKLIGHT: selftest dim "):
                l = "libignition[1]: boot-stage=2 " + l
            elif l.startswith("SWEET QUIET STUB proc=fairplayd.H2"):
                l = "libignition: starting daemon " + l
            elif l.startswith("SWEET PERIPH V740:"):
                l = "|kernel| " + l
            lines.append(l.replace("sinks=7", "sinks=3"))
        rep = verifier.verify_log_bytes(to_bytes(lines), modes=("v740-periph", "ux-turbo"))
        self.assertEqual(rep["verdict"], "PASS")
        self.assertEqual(rep["checks"]["backlight_v740"]["metrics"]["selftest_steps"], 2)
        self.assertEqual(rep["checks"]["quiet_stub_and_reportcrash"]["metrics"]["quiet_stub_total_hits"], 3)

    def test_31_libignition_concat_invalid_sinks5_still_fails(self) -> None:
        lines = [
            ("libignition: boot " + l if l.startswith("SWEET BACKLIGHT: AppleARMBacklight registered ") else l).replace("sinks=7", "sinks=5")
            for l in make_golden_v740_lines()
        ]
        rep = verifier.verify_log_bytes(to_bytes(lines), modes=("v740-periph",))
        self.assertEqual(rep["verdict"], "FAIL")
        self.assertFalse(rep["checks"]["backlight_v740"]["metrics"]["sinks_accepted"])
        self.assertTrue(any("sinks=5" in r for r in rep["checks"]["backlight_v740"]["regressions"]))


    # ---- 32..45: v741 F1 Display-WLED Sync & F2 Hall GPIO124 Live Poll ----
    def test_32_v741_idle_boot_zero_sleep_zero_hall_passes(self) -> None:
        rep = verifier.verify_log_bytes(
            to_bytes(make_golden_v740_lines()),
            modes=("v740-periph", "v741"),
        )
        self.assertEqual(rep["verdict"], "PASS", rep["regressions"])
        self.assertEqual(rep["summary"]["total"], 7)
        self.assertEqual(rep["checks"]["display_bl_sync_v741"]["status"], "PASS")
        self.assertEqual(rep["checks"]["hall_live_poll_v741"]["status"], "PASS")
        self.assertTrue(rep["checks"]["hall_live_poll_v741"]["metrics"]["hall_registered"])

    def test_33_v741_f1_sleep_wake_full_cycle_passes(self) -> None:
        lines = make_golden_v740_lines()[:-1] + [
            "SWEET FB: display off",
            "SWEET FB BL SYNC: off=1 rc=0 duty=0 sleeps=1 wakes=0 faults=0",
            "SWEET FB: display on",
            "SWEET FB BL SYNC: off=0 rc=0 duty=1024 sleeps=1 wakes=1 faults=0",
            make_golden_v740_lines()[-1],
        ]
        rep = verifier.verify_log_bytes(
            to_bytes(lines),
            modes=("v740-periph", "v741"),
            require_v741_sleep_wake=True,
        )
        self.assertEqual(rep["verdict"], "PASS", rep["regressions"])
        m = rep["checks"]["display_bl_sync_v741"]["metrics"]
        self.assertTrue(m["sleep_wake_cycle_verified"])
        self.assertEqual(m["sleep_sync_ok"], 1)
        self.assertEqual(m["wake_sync_ok"], 1)
        self.assertEqual(m["max_faults"], 0)

    def test_34_v741_f1_uncertain_rc_or_faults_fails(self) -> None:
        lines = make_golden_v740_lines()[:-1] + [
            "SWEET FB: display off",
            "SWEET FB BL SYNC: off=1 rc=-3 duty=0 sleeps=0 wakes=0 faults=1",
            make_golden_v740_lines()[-1],
        ]
        rep = verifier.verify_log_bytes(to_bytes(lines), modes=("v740-periph", "v741"))
        self.assertEqual(rep["verdict"], "FAIL")
        self.assertEqual(rep["checks"]["display_bl_sync_v741"]["metrics"]["uncertain_events"], 1)
        self.assertEqual(rep["checks"]["display_bl_sync_v741"]["metrics"]["max_faults"], 1)

    def test_35_v741_f1_sleep_nonzero_duty_fails(self) -> None:
        lines = make_golden_v740_lines()[:-1] + [
            "SWEET FB: display off",
            "SWEET FB BL SYNC: off=1 rc=0 duty=128 sleeps=1 wakes=0 faults=0",
            make_golden_v740_lines()[-1],
        ]
        rep = verifier.verify_log_bytes(to_bytes(lines), modes=("v740-periph", "v741"))
        self.assertEqual(rep["verdict"], "FAIL")
        self.assertTrue(any("Tier-A duty=0" in r for r in rep["regressions"]))

    def test_36_v741_f1_wake_duty_out_of_range_fails(self) -> None:
        lines = make_golden_v740_lines()[:-1] + [
            "SWEET FB: display on",
            "SWEET FB BL SYNC: off=0 rc=0 duty=4095 sleeps=1 wakes=1 faults=0",
            make_golden_v740_lines()[-1],
        ]
        rep = verifier.verify_log_bytes(to_bytes(lines), modes=("v740-periph", "v741"))
        self.assertEqual(rep["verdict"], "FAIL")
        self.assertTrue(any("wake duty=4095 out of" in r for r in rep["regressions"]))

    def test_37_v741_f1_blsync_bypass_flag_gated(self) -> None:
        lines = make_golden_v740_lines()
        lines.insert(1, "boot-args: sweetblsync=0")
        rep_fail = verifier.verify_log_bytes(to_bytes(lines), modes=("v740-periph", "v741"))
        self.assertEqual(rep_fail["verdict"], "FAIL")
        self.assertTrue(rep_fail["checks"]["display_bl_sync_v741"]["metrics"]["blsync_bypassed"])

        rep_ok = verifier.verify_log_bytes(
            to_bytes(lines),
            modes=("v740-periph", "v741"),
            allow_v741_blsync_bypass=True,
        )
        self.assertEqual(rep_ok["verdict"], "PASS", rep_ok["regressions"])

    def test_38_v741_f1_require_cycle_missing_fails(self) -> None:
        rep = verifier.verify_log_bytes(
            to_bytes(make_golden_v740_lines()),
            modes=("v740-periph", "v741"),
            require_v741_sleep_wake=True,
        )
        self.assertEqual(rep["verdict"], "FAIL")
        self.assertTrue(any("sleep/wake WLED sync cycle incomplete" in r for r in rep["regressions"]))

    def test_39_v741_f2_hall_transitions_active_low_passes(self) -> None:
        lines = make_golden_v740_lines()[:-1] + [
            "SWEET HALL V741: lid=1 trans=1 poll_ok=3 cfg=0x00000003 io=0x00000000",
            "SWEET HALL V741: lid=0 trans=2 poll_ok=6 cfg=0x00000003 io=0x00000001",
            make_golden_v740_lines()[-1],
        ]
        rep = verifier.verify_log_bytes(
            to_bytes(lines),
            modes=("v740-periph", "v741"),
            require_v741_hall_event=True,
        )
        self.assertEqual(rep["verdict"], "PASS", rep["regressions"])
        m = rep["checks"]["hall_live_poll_v741"]["metrics"]
        self.assertEqual(m["transition_events"], 2)
        self.assertEqual(m["max_transitions"], 2)
        self.assertFalse(m["latest_lid_closed"])

    def test_40_v741_f2_hall_fail_closed_stopped_fails(self) -> None:
        lines = make_golden_v740_lines()[:-1] + [
            "SWEET HALL V741: stopped bad_cfg=0x00000204",
            make_golden_v740_lines()[-1],
        ]
        rep = verifier.verify_log_bytes(to_bytes(lines), modes=("v740-periph", "v741"))
        self.assertEqual(rep["verdict"], "FAIL")
        m = rep["checks"]["hall_live_poll_v741"]["metrics"]
        self.assertEqual(m["stopped_events"], 1)
        self.assertEqual(m["bad_cfg_values"], ["0x00000204"])

    def test_41_v741_f2_hall_bad_mux_cfg_fails(self) -> None:
        lines = make_golden_v740_lines()[:-1] + [
            "SWEET HALL V741: lid=1 trans=1 poll_ok=3 cfg=0x00000200 io=0x00000000",
            make_golden_v740_lines()[-1],
        ]
        rep = verifier.verify_log_bytes(to_bytes(lines), modes=("v740-periph", "v741"))
        self.assertEqual(rep["verdict"], "FAIL")
        self.assertTrue(any("invalid GPIO124 mux" in r for r in rep["regressions"]))

    def test_42_v741_f2_hall_polarity_mismatch_fails(self) -> None:
        lines = make_golden_v740_lines()[:-1] + [
            "SWEET HALL V741: lid=1 trans=1 poll_ok=3 cfg=0x00000003 io=0x00000001",
            make_golden_v740_lines()[-1],
        ]
        rep = verifier.verify_log_bytes(to_bytes(lines), modes=("v740-periph", "v741"))
        self.assertEqual(rep["verdict"], "FAIL")
        self.assertTrue(any("active-low polarity mismatch" in r for r in rep["regressions"]))

    def test_43_v741_f2_hall_non_increasing_trans_and_require_event(self) -> None:
        lines = make_golden_v740_lines()[:-1] + [
            "SWEET HALL V741: lid=1 trans=1 poll_ok=3 cfg=0x00000003 io=0x00000000",
            "SWEET HALL V741: lid=0 trans=1 poll_ok=5 cfg=0x00000003 io=0x00000001",
            make_golden_v740_lines()[-1],
        ]
        rep = verifier.verify_log_bytes(to_bytes(lines), modes=("v740-periph", "v741"))
        self.assertEqual(rep["verdict"], "FAIL")
        self.assertTrue(any("non-increasing trans" in r for r in rep["regressions"]))

        rep_req = verifier.verify_log_bytes(
            to_bytes(make_golden_v740_lines()),
            modes=("v740-periph", "v741"),
            require_v741_hall_event=True,
        )
        self.assertEqual(rep_req["verdict"], "FAIL")

    def test_44_v741_line_length_180b_gate_covers_v741_prefixes(self) -> None:
        prefix = "SWEET HALL V741: "
        long_line = prefix + ("z" * (181 - len(prefix)))
        lines = make_golden_v740_lines()[:-1] + [long_line, make_golden_v740_lines()[-1]]
        rep = verifier.verify_log_bytes(to_bytes(lines), modes=("v740-periph", "v741"))
        self.assertEqual(rep["verdict"], "FAIL")
        self.assertEqual(rep["checks"]["serial_integrity"]["metrics"]["over_limit_count"], 1)

    def test_45_v741_cli_modes_v741_and_v741_both(self) -> None:
        lines = make_golden_combined_lines()[:-1] + [
            "SWEET FB: display off",
            "SWEET FB BL SYNC: off=1 rc=0 duty=0 sleeps=1 wakes=0 faults=0",
            "SWEET FB: display on",
            "SWEET FB BL SYNC: off=0 rc=0 duty=1024 sleeps=1 wakes=1 faults=0",
            "SWEET HALL V741: lid=1 trans=1 poll_ok=4 cfg=0x00000003 io=0x00000000",
            make_golden_combined_lines()[-1],
        ]
        with tempfile.TemporaryDirectory() as td:
            log_p = Path(td) / "v741.raw.log"
            log_p.write_bytes(to_bytes(lines))
            buf = io.StringIO()
            with redirect_stdout(buf):
                rc = verifier.main([
                    "--log", str(log_p),
                    "--mode", "v741-both",
                    "--require-v741-sleep-wake",
                    "--require-v741-hall-event",
                ])
            self.assertEqual(rc, 0)
            parsed = json.loads(buf.getvalue())
            self.assertEqual(parsed["verdict"], "PASS")
            self.assertEqual(parsed["summary"]["total"], 11)


    # ---- 46..55: v742 F1 MSM8998 TSENS Read-Only Telemetry ----
    def test_46_v742_tsens_nominal_20_zones_and_negative_boundary_passes(self) -> None:
        lines = make_golden_v740_lines()[:-1] + [
            "SWEET TSENS V742: ok=1 v=20/20 cpu=48.7 gpu=44.2 max=51.3 hw=2.3/2.3 poll=1 inv=0 oob=0",
            "SWEET TSENS V742: ok=1 v=19/20 cpu=-5.5 gpu=12.0 max=15.3 hw=2.3/2.3 poll=2 inv=1 oob=0",
            "SWEET TSENS V742: ok=1 v=20/20 cpu=-20.0 gpu=135.0 max=135.0 hw=2.3/2.3 poll=3 inv=1 oob=0",
            make_golden_v740_lines()[-1],
        ]
        rep = verifier.verify_log_bytes(to_bytes(lines), modes=("v742-tsens",))
        self.assertEqual(rep["verdict"], "PASS", rep["regressions"])
        self.assertEqual(rep["summary"]["total"], 2)
        m = rep["checks"]["tsens_v742"]["metrics"]
        self.assertEqual(m["sample_count"], 3)
        self.assertEqual(m["fail_closed"], 0)
        self.assertTrue(m["tsens0_ready"])
        self.assertTrue(m["tsens1_ready"])
        self.assertEqual(m["min_valid_zones_observed"], 19)
        self.assertEqual(m["max_valid_zones_observed"], 20)
        self.assertTrue(m["all_temps_in_window"])
        self.assertEqual(m["min_temp_c_observed"], -20.0)
        self.assertEqual(m["max_temp_c_observed"], 135.0)
        self.assertEqual(m["over_limit_lines"], 0)

    def test_47_v742_tsens_oob_high_and_low_temperature_fails(self) -> None:
        for bad_line, desc in (
            (
                "SWEET TSENS V742: ok=1 v=20/20 cpu=45.0 gpu=135.1 max=135.1 hw=2.3/2.3 poll=1 inv=0 oob=0",
                "high > +135.0C",
            ),
            (
                "SWEET TSENS V742: ok=1 v=20/20 cpu=-20.1 gpu=35.0 max=35.0 hw=2.3/2.3 poll=1 inv=0 oob=0",
                "low < -20.0C",
            ),
            (
                "SWEET TSENS V742: ok=1 v=20/20 cpu=45.0 gpu=44.0 max=50.0 hw=2.3/2.3 poll=1 inv=0 oob=1",
                "nonzero oob counter",
            ),
        ):
            with self.subTest(desc=desc):
                lines = make_golden_v740_lines()[:-1] + [bad_line, make_golden_v740_lines()[-1]]
                rep = verifier.verify_log_bytes(to_bytes(lines), modes=("v742-tsens",))
                self.assertEqual(rep["verdict"], "FAIL")

    def test_48_v742_tsens_fail_closed_stopped_and_err_fails(self) -> None:
        for bad_line in (
            "SWEET TSENS V742: stopped=1 streak=3 inv=5 oob=3 s0=00201ff9 s1=002007f9",
            "SWEET TSENS V742: ok=0 err=null",
        ):
            with self.subTest(line=bad_line):
                lines = make_golden_v740_lines()[:-1] + [bad_line, make_golden_v740_lines()[-1]]
                rep = verifier.verify_log_bytes(to_bytes(lines), modes=("v742-tsens",))
                self.assertEqual(rep["verdict"], "FAIL")
                self.assertEqual(rep["checks"]["tsens_v742"]["metrics"]["fail_closed"], 1)

    def test_49_v742_tsens_sweettsens_zero_bypass_semantics(self) -> None:
        # Clean bypass: fails by default, passes with allow_v742_tsens_bypass=True.
        lines = make_golden_v740_lines()[:-1] + [
            "boot-args: sweettsens=0",
            "SWEET TSENS V742: bypassed=1 arg=sweettsens=0",
            make_golden_v740_lines()[-1],
        ]
        rep_default = verifier.verify_log_bytes(to_bytes(lines), modes=("v742-tsens",))
        self.assertEqual(rep_default["verdict"], "FAIL")
        self.assertTrue(rep_default["checks"]["tsens_v742"]["metrics"]["tsens_bypassed"])

        rep_allowed = verifier.verify_log_bytes(
            to_bytes(lines),
            modes=("v742-tsens",),
            allow_v742_tsens_bypass=True,
        )
        self.assertEqual(rep_allowed["verdict"], "PASS", rep_allowed["regressions"])
        self.assertEqual(rep_allowed["checks"]["tsens_v742"]["metrics"]["fail_closed"], 0)
        self.assertEqual(rep_allowed["checks"]["tsens_v742"]["metrics"]["sample_count"], 0)

        # Bypass violation: ok=1 emitted while sweettsens=0 active MUST fail even if allow_bypass=True.
        bad_lines = lines[:-1] + [
            "SWEET TSENS V742: ok=1 v=20/20 cpu=42.0 gpu=41.0 max=44.0 hw=2.3/2.3 poll=1 inv=0 oob=0",
            lines[-1],
        ]
        rep_violated = verifier.verify_log_bytes(
            to_bytes(bad_lines),
            modes=("v742-tsens",),
            allow_v742_tsens_bypass=True,
        )
        self.assertEqual(rep_violated["verdict"], "FAIL")
        self.assertTrue(any("bypass violated" in r for r in rep_violated["regressions"]))

    def test_50_v742_tsens_min_zones_and_hw_version_checks(self) -> None:
        lines = make_golden_v740_lines()[:-1] + [
            "SWEET TSENS V742: ok=1 v=8/20 cpu=41.0 gpu=40.0 max=42.0 hw=2.3/2.3 poll=1 inv=0 oob=0",
            make_golden_v740_lines()[-1],
        ]
        rep_fail = verifier.verify_log_bytes(
            to_bytes(lines), modes=("v742-tsens",), min_v742_tsens_zones=12
        )
        self.assertEqual(rep_fail["verdict"], "FAIL")
        self.assertTrue(any("below min_valid_zones=12" in r for r in rep_fail["regressions"]))

        bad_hw_lines = make_golden_v740_lines()[:-1] + [
            "SWEET TSENS V742: ok=1 v=20/20 cpu=41.0 gpu=40.0 max=42.0 hw=1.0/15.0 poll=1 inv=0 oob=0",
            make_golden_v740_lines()[-1],
        ]
        rep_hw = verifier.verify_log_bytes(to_bytes(bad_hw_lines), modes=("v742-tsens",))
        self.assertEqual(rep_hw["verdict"], "FAIL")
        self.assertTrue(any("invalid controller hw versions" in r for r in rep_hw["regressions"]))

    def test_51_v742_tsens_line_length_180b_gate(self) -> None:
        prefix = "SWEET TSENS V742: ok=1 v=20/20 cpu=42.0 gpu=41.0 max=44.0 hw=2.3/2.3 poll=1 inv=0 oob=0 "
        long_line = prefix + ("x" * (181 - len(prefix)))
        lines = make_golden_v740_lines()[:-1] + [long_line, make_golden_v740_lines()[-1]]
        rep = verifier.verify_log_bytes(to_bytes(lines), modes=("v742-tsens",))
        self.assertEqual(rep["verdict"], "FAIL")
        self.assertEqual(rep["checks"]["tsens_v742"]["metrics"]["over_limit_lines"], 1)
        self.assertEqual(rep["checks"]["serial_integrity"]["metrics"]["over_limit_count"], 1)

    def test_52_v742_cli_modes_v742_tsens_and_v742_all(self) -> None:
        base = [
            (
                "SWEET PERIPH V740: dt_hap=1 hap=1 rgb=1 hall=1 tsens=1"
                if l.startswith("SWEET PERIPH V740:")
                else l
            )
            for l in make_golden_combined_lines()
        ]
        lines = base[:-1] + [
            "SWEET FB: display off",
            "SWEET FB BL SYNC: off=1 rc=0 duty=0 sleeps=1 wakes=0 faults=0",
            "SWEET FB: display on",
            "SWEET FB BL SYNC: off=0 rc=0 duty=1024 sleeps=1 wakes=1 faults=0",
            "SWEET HALL V741: lid=1 trans=1 poll_ok=4 cfg=0x00000003 io=0x00000000",
            "SWEET TSENS V742: ok=1 v=20/20 cpu=48.7 gpu=44.2 max=51.3 hw=2.3/2.3 poll=1 inv=0 oob=0",
            base[-1],
        ]
        with tempfile.TemporaryDirectory() as td:
            log_p = Path(td) / "v742.raw.log"
            log_p.write_bytes(to_bytes(lines))
            buf1 = io.StringIO()
            with redirect_stdout(buf1):
                rc1 = verifier.main(["--log", str(log_p), "--mode", "v742-tsens", "--min-v742-tsens-zones", "20"])
            self.assertEqual(rc1, 0)
            p1 = json.loads(buf1.getvalue())
            self.assertEqual(p1["verdict"], "PASS")
            self.assertEqual(p1["summary"]["total"], 2)

            buf2 = io.StringIO()
            with redirect_stdout(buf2):
                rc2 = verifier.main([
                    "--log", str(log_p),
                    "--mode", "v742-all",
                    "--require-v741-sleep-wake",
                    "--require-v741-hall-event",
                    "--min-v742-tsens-zones", "20",
                ])
            self.assertEqual(rc2, 0)
            p2 = json.loads(buf2.getvalue())
            self.assertEqual(p2["verdict"], "PASS")
            self.assertEqual(p2["summary"]["total"], 12)
            self.assertTrue(p2["checks"]["tsens_v742"]["metrics"]["tsens_registered"])


    def test_53_v743_cpufreq_nominal_and_partial_cluster_pass(self) -> None:
        base = [
            (
                "SWEET PERIPH V740: dt_hap=1 hap=1 rgb=1 hall=1 tsens=1 cpufreq=1"
                if l.startswith("SWEET PERIPH V740:")
                else l
            )
            for l in make_golden_v740_lines()
        ]
        lines = base[:-1] + [
            "SWEET CPUFREQ V743: ok=1 v=2/2 pwr=1900MHz(L=99,d=1) perf=2457MHz(L=128,d=1) lock=3 poll=1 inv=0 oob=0",
            "SWEET CPUFREQ V743: ok=1 v=2/2 pwr=1900MHz(L=99,d=1) perf=2361MHz(L=123,d=1) lock=3 poll=7 inv=0 oob=0",
            base[-1],
        ]
        rep = verifier.verify_log_bytes(to_bytes(lines), modes=("v743-cpufreq",), min_v743_cpufreq_clusters=2)
        self.assertEqual(rep["verdict"], "PASS", rep["regressions"])
        m = rep["checks"]["cpufreq_v743"]["metrics"]
        self.assertTrue(m["cpufreq_registered"])
        self.assertEqual(m["sample_count"], 2)
        self.assertEqual(m["pwr_max_mhz"], 1900)
        self.assertEqual(m["perf_min_mhz"], 2361)
        self.assertEqual(m["perf_max_mhz"], 2457)
        self.assertEqual(m["max_poll"], 7)

        # Partial cluster (1/2) passes with default min_valid_clusters=1, fails with min=2.
        partial = make_golden_v740_lines()[:-1] + [
            "SWEET CPUFREQ V743: ok=1 v=1/2 pwr=595MHz(L=31,d=1) perf=na lock=1 poll=1 inv=1 oob=0",
            make_golden_v740_lines()[-1],
        ]
        self.assertEqual(
            verifier.verify_log_bytes(to_bytes(partial), modes=("v743-cpufreq",))["verdict"], "PASS"
        )
        self.assertEqual(
            verifier.verify_log_bytes(
                to_bytes(partial), modes=("v743-cpufreq",), min_v743_cpufreq_clusters=2
            )["verdict"],
            "FAIL",
        )

    def test_54_v743_cpufreq_faults_oob_nonmonotonic_bypass_and_line_limit(self) -> None:
        for desc, bad_lines in (
            ("stopped", ["SWEET CPUFREQ V743: stopped=1 streak=3 inv=0 oob=0 pwr_m=0xffffffff perf_m=0x80000007"]),
            ("err", ["SWEET CPUFREQ V743: ok=0 err=null"]),
            ("oob_mhz", ["SWEET CPUFREQ V743: ok=1 v=2/2 pwr=3500MHz(L=182,d=1) perf=2457MHz(L=128,d=1) lock=3 poll=1 inv=0 oob=0"]),
            ("bad_div", ["SWEET CPUFREQ V743: ok=1 v=2/2 pwr=1900MHz(L=99,d=3) perf=2457MHz(L=128,d=1) lock=3 poll=1 inv=0 oob=0"]),
            ("nonzero_oob", ["SWEET CPUFREQ V743: ok=1 v=2/2 pwr=1900MHz(L=99,d=1) perf=2457MHz(L=128,d=1) lock=3 poll=1 inv=0 oob=1"]),
            (
                "non_monotonic_poll",
                [
                    "SWEET CPUFREQ V743: ok=1 v=2/2 pwr=1900MHz(L=99,d=1) perf=2457MHz(L=128,d=1) lock=3 poll=5 inv=0 oob=0",
                    "SWEET CPUFREQ V743: ok=1 v=2/2 pwr=1900MHz(L=99,d=1) perf=2457MHz(L=128,d=1) lock=3 poll=5 inv=0 oob=0",
                ],
            ),
            (
                "over_180b",
                [
                    "SWEET CPUFREQ V743: ok=1 v=2/2 pwr=1900MHz(L=99,d=1) perf=2457MHz(L=128,d=1) lock=3 poll=1 inv=0 oob=0 "
                    + ("x" * 100)
                ],
            ),
        ):
            with self.subTest(desc=desc):
                lines = make_golden_v740_lines()[:-1] + bad_lines + [make_golden_v740_lines()[-1]]
                rep = verifier.verify_log_bytes(to_bytes(lines), modes=("v743-cpufreq",))
                self.assertEqual(rep["verdict"], "FAIL")

        # Bypass semantics
        byp = make_golden_v740_lines()[:-1] + [
            "boot-args: sweetcpufreq=0",
            "SWEET CPUFREQ V743: bypassed=1 arg=sweetcpufreq=0",
            make_golden_v740_lines()[-1],
        ]
        self.assertEqual(
            verifier.verify_log_bytes(to_bytes(byp), modes=("v743-cpufreq",))["verdict"], "FAIL"
        )
        self.assertEqual(
            verifier.verify_log_bytes(
                to_bytes(byp), modes=("v743-cpufreq",), allow_v743_cpufreq_bypass=True
            )["verdict"],
            "PASS",
        )

    def test_55_v743_cli_modes_v743_cpufreq_and_v743_all(self) -> None:
        base = [
            (
                "SWEET PERIPH V740: dt_hap=1 hap=1 rgb=1 hall=1 tsens=1 cpufreq=1"
                if l.startswith("SWEET PERIPH V740:")
                else l
            )
            for l in make_golden_combined_lines()
        ]
        lines = base[:-1] + [
            "SWEET FB: display off",
            "SWEET FB BL SYNC: off=1 rc=0 duty=0 sleeps=1 wakes=0 faults=0",
            "SWEET FB: display on",
            "SWEET FB BL SYNC: off=0 rc=0 duty=1024 sleeps=1 wakes=1 faults=0",
            "SWEET HALL V741: lid=1 trans=1 poll_ok=4 cfg=0x00000003 io=0x00000000",
            "SWEET TSENS V742: ok=1 v=20/20 cpu=48.7 gpu=44.2 max=51.3 hw=2.3/2.3 poll=1 inv=0 oob=0",
            "SWEET CPUFREQ V743: ok=1 v=2/2 pwr=1900MHz(L=99,d=1) perf=2457MHz(L=128,d=1) lock=3 poll=1 inv=0 oob=0",
            base[-1],
        ]
        with tempfile.TemporaryDirectory() as td:
            log_p = Path(td) / "v743.raw.log"
            log_p.write_bytes(to_bytes(lines))
            buf1 = io.StringIO()
            with redirect_stdout(buf1):
                rc1 = verifier.main(["--log", str(log_p), "--mode", "v743-cpufreq", "--min-v743-cpufreq-clusters", "2"])
            self.assertEqual(rc1, 0)
            p1 = json.loads(buf1.getvalue())
            self.assertEqual(p1["verdict"], "PASS")
            self.assertEqual(p1["summary"]["total"], 2)

            buf2 = io.StringIO()
            with redirect_stdout(buf2):
                rc2 = verifier.main([
                    "--log", str(log_p),
                    "--mode", "v743-all",
                    "--require-v741-sleep-wake",
                    "--require-v741-hall-event",
                    "--min-v742-tsens-zones", "20",
                    "--min-v743-cpufreq-clusters", "2",
                ])
            self.assertEqual(rc2, 0)
            p2 = json.loads(buf2.getvalue())
            self.assertEqual(p2["verdict"], "PASS")
            self.assertEqual(p2["summary"]["total"], 13)
            self.assertTrue(p2["checks"]["cpufreq_v743"]["metrics"]["cpufreq_registered"])

    def test_56_v744_pwrtele_nominal_and_partial_domains_pass(self) -> None:
        base = [
            (
                "SWEET PERIPH V740: dt_hap=1 hap=1 rgb=1 hall=1 tsens=1 cpufreq=1 pwr=1"
                if l.startswith("SWEET PERIPH V740:")
                else l
            )
            for l in make_golden_v740_lines()
        ]
        lines = base[:-1] + [
            "SWEET PWRTELE V744: ok=1 m=7 pon=0x01/0x00/0x02 smb=05/00/00/01/00/20 u=08 fg=86%/4185mV/-320mA p=1",
            "SWEET PWRTELE V744: ok=1 m=7 pon=0x01/0x00/0x02 smb=05/00/00/01/00/20 u=08 fg=86%/4178mV/-290mA p=7",
            base[-1],
        ]
        rep = verifier.verify_log_bytes(
            to_bytes(lines), modes=("v744-pwrtele",), min_v744_pwrtele_domains=3
        )
        self.assertEqual(rep["verdict"], "PASS", rep["regressions"])
        m = rep["checks"]["pwrtele_v744"]["metrics"]
        self.assertTrue(m["pwr_registered"])
        self.assertEqual(m["sample_count"], 2)
        self.assertEqual(m["inv"], 0)
        self.assertEqual(m["oob"], 0)
        self.assertEqual(m["pon_samples"], 2)
        self.assertEqual(m["smb_samples"], 2)
        self.assertEqual(m["fg_samples"], 2)
        self.assertEqual(m["vbat_min_mv"], 4178)
        self.assertEqual(m["vbat_max_mv"], 4185)
        self.assertEqual(m["max_poll"], 7)

        # Partial domains (m=5 -> PON + FG3, SMB2 na) passes default min=1, fails min=3.
        partial = make_golden_v740_lines()[:-1] + [
            "SWEET PWRTELE V744: ok=1 m=5 pon=0x01/0x00/0x02 smb=na fg=82%/4120mV/na p=1",
            make_golden_v740_lines()[-1],
        ]
        self.assertEqual(
            verifier.verify_log_bytes(to_bytes(partial), modes=("v744-pwrtele",))["verdict"], "PASS"
        )
        self.assertEqual(
            verifier.verify_log_bytes(
                to_bytes(partial), modes=("v744-pwrtele",), min_v744_pwrtele_domains=3
            )["verdict"],
            "FAIL",
        )

    def test_57_v744_pwrtele_faults_oob_mask_smb2_bypass_and_line_limit(self) -> None:
        for desc, bad_lines in (
            ("stopped", ["SWEET PWRTELE V744: stopped=1 streak=3 inv=3 oob=0"]),
            ("err", ["SWEET PWRTELE V744: ok=0 err=no_valid_domain"]),
            ("bad_mask", ["SWEET PWRTELE V744: ok=1 m=3 pon=0x01/0x00/0x02 smb=05/00/00/01/00/20 u=08 fg=86%/4185mV/-320mA p=1"]),
            ("dead_pon", ["SWEET PWRTELE V744: ok=1 m=7 pon=0xff/0xff/0xff smb=05/00/00/01/00/20 u=08 fg=86%/4185mV/-320mA p=1"]),
            ("smb2_hard_err", ["SWEET PWRTELE V744: ok=1 m=7 pon=0x01/0x00/0x02 smb=05/01/00/01/00/20 u=08 fg=86%/4185mV/-320mA p=1"]),
            ("oob_vbat", ["SWEET PWRTELE V744: ok=1 m=7 pon=0x01/0x00/0x02 smb=05/00/00/01/00/20 u=08 fg=86%/5500mV/-320mA p=1"]),
            ("oob_soc", ["SWEET PWRTELE V744: ok=1 m=7 pon=0x01/0x00/0x02 smb=05/00/00/01/00/20 u=08 fg=105%/4185mV/-320mA p=1"]),
            (
                "non_monotonic_poll",
                [
                    "SWEET PWRTELE V744: ok=1 m=7 pon=0x01/0x00/0x02 smb=05/00/00/01/00/20 u=08 fg=86%/4185mV/-320mA p=4",
                    "SWEET PWRTELE V744: ok=1 m=7 pon=0x01/0x00/0x02 smb=05/00/00/01/00/20 u=08 fg=86%/4185mV/-320mA p=4",
                ],
            ),
            (
                "over_180b",
                [
                    "SWEET PWRTELE V744: ok=1 m=7 pon=0x01/0x00/0x02 smb=05/00/00/01/00/20 u=08 fg=86%/4185mV/-320mA p=1 "
                    + ("x" * 100)
                ],
            ),
        ):
            with self.subTest(desc=desc):
                lines = make_golden_v740_lines()[:-1] + bad_lines + [make_golden_v740_lines()[-1]]
                rep = verifier.verify_log_bytes(to_bytes(lines), modes=("v744-pwrtele",))
                self.assertEqual(rep["verdict"], "FAIL")

        # Bypass semantics
        byp = make_golden_v740_lines()[:-1] + [
            "boot-args: sweetpwrtele=0",
            "SWEET PWRTELE V744: bypassed=1 arg=sweetpwrtele=0",
            make_golden_v740_lines()[-1],
        ]
        self.assertEqual(
            verifier.verify_log_bytes(to_bytes(byp), modes=("v744-pwrtele",))["verdict"], "FAIL"
        )
        self.assertEqual(
            verifier.verify_log_bytes(
                to_bytes(byp), modes=("v744-pwrtele",), allow_v744_pwrtele_bypass=True
            )["verdict"],
            "PASS",
        )

    def test_57b_v744_pwrtele_smb2_sft_exp_nonfatal_and_fatal_masks(self) -> None:
        # 1) st2=0xc0 (ICL_LIM | SFT_EXPIRE) corroborated by CHGR V757 err=sft_exp temp=ok -> PASS with non-fatal warning
        lines_corr = make_golden_v740_lines()[:-1] + [
            "SWEET PWRTELE V744: ok=1 m=3 pon=0x03/0x00/0x06 smb=47/c0/00/00/00/c3 u=10 fg=na p=1",
            "SWEET CHGR V757: ok=1 ptype=02 psub=61 rt=01 st=47/disable temp=ok err=sft_exp en=0 fcc=800mA fv=4350mV p=1 d=0",
            make_golden_v740_lines()[-1],
        ]
        rep_corr = verifier.verify_log_bytes(to_bytes(lines_corr), modes=("v744-pwrtele",))
        self.assertEqual(rep_corr["verdict"], "PASS", rep_corr["regressions"])
        chk_corr = rep_corr["checks"]["pwrtele_v744"]
        self.assertEqual(chk_corr["metrics"]["smb2_sft_exp_warnings"], 1)
        self.assertTrue(chk_corr["metrics"]["smb2_sft_exp_corroborated"])
        self.assertEqual(len(chk_corr["warnings"]), 1)
        self.assertIn("non-fatal SFT_EXPIRE st2=0xc0", chk_corr["warnings"][0])

        # 2) st2=0xc0 alone (standard overnight USB charge-safety-timer expiry mask, no CHGR V757 lines) -> PASS with warning
        lines_c0 = make_golden_v740_lines()[:-1] + [
            "SWEET PWRTELE V744: ok=1 m=3 pon=0x03/0x00/0x06 smb=47/c0/00/00/00/c3 u=10 fg=na p=1",
            make_golden_v740_lines()[-1],
        ]
        rep_c0 = verifier.verify_log_bytes(to_bytes(lines_c0), modes=("v744-pwrtele",))
        self.assertEqual(rep_c0["verdict"], "PASS", rep_c0["regressions"])
        chk_c0 = rep_c0["checks"]["pwrtele_v744"]
        self.assertEqual(chk_c0["metrics"]["smb2_sft_exp_warnings"], 1)
        self.assertFalse(chk_c0["metrics"]["smb2_sft_exp_corroborated"])

        # 3) st2=0x40 (SFT_EXPIRE only) corroborated by CHGR V757 err=sft_exp temp=ok -> PASS with warning
        lines_40_corr = make_golden_v740_lines()[:-1] + [
            "SWEET PWRTELE V744: ok=1 m=3 pon=0x03/0x00/0x06 smb=47/40/00/00/00/c3 u=10 fg=na p=1",
            "SWEET CHGR V757: ok=1 ptype=02 psub=61 rt=01 st=47/disable temp=ok err=sft_exp en=0 fcc=800mA fv=4350mV p=1 d=0",
            make_golden_v740_lines()[-1],
        ]
        rep_40_corr = verifier.verify_log_bytes(to_bytes(lines_40_corr), modes=("v744-pwrtele",))
        self.assertEqual(rep_40_corr["verdict"], "PASS", rep_40_corr["regressions"])
        self.assertEqual(rep_40_corr["checks"]["pwrtele_v744"]["metrics"]["smb2_sft_exp_warnings"], 1)

        # 4) st2=0xc0 when CHGR V757 reports thermal fault (temp=hot) or fatal err (bat_ov) -> MUST FAIL
        for desc, chgr_line in (
            ("temp_hot", "SWEET CHGR V757: ok=1 ptype=02 psub=61 rt=01 st=47/disable temp=hot err=sft_exp en=0 fcc=800mA fv=4350mV p=1 d=0"),
            ("err_bat_ov", "SWEET CHGR V757: ok=1 ptype=02 psub=61 rt=01 st=47/disable temp=ok err=bat_ov en=0 fcc=800mA fv=4350mV p=1 d=0"),
        ):
            with self.subTest(desc=desc):
                lines_bad_chgr = make_golden_v740_lines()[:-1] + [
                    "SWEET PWRTELE V744: ok=1 m=3 pon=0x03/0x00/0x06 smb=47/c0/00/00/00/c3 u=10 fg=na p=1",
                    chgr_line,
                    make_golden_v740_lines()[-1],
                ]
                rep_bad = verifier.verify_log_bytes(to_bytes(lines_bad_chgr), modes=("v744-pwrtele",))
                self.assertEqual(rep_bad["verdict"], "FAIL")

        # 5) Fatal SMB2 error masks (TOO_COLD 0x01, TOO_HOT 0x02, TERM_MISSING 0x10, BAT_OV 0x20, or combined with 0xc0) -> MUST FAIL
        for st2_hex in ("01", "02", "10", "20", "c1", "c2", "d0", "e0", "73"):
            with self.subTest(st2=st2_hex):
                lines_fatal = make_golden_v740_lines()[:-1] + [
                    f"SWEET PWRTELE V744: ok=1 m=3 pon=0x03/0x00/0x06 smb=47/{st2_hex}/00/00/00/c3 u=10 fg=na p=1",
                    "SWEET CHGR V757: ok=1 ptype=02 psub=61 rt=01 st=47/disable temp=ok err=sft_exp en=0 fcc=800mA fv=4350mV p=1 d=0",
                    make_golden_v740_lines()[-1],
                ]
                rep_fatal = verifier.verify_log_bytes(to_bytes(lines_fatal), modes=("v744-pwrtele",))
                self.assertEqual(rep_fatal["verdict"], "FAIL")
                self.assertTrue(
                    any(f"SMB2 hard error st2=0x{st2_hex}" in r for r in rep_fatal["regressions"]),
                    rep_fatal["regressions"],
                )

    def test_58_v744_cli_modes_and_v744_shorthand(self) -> None:
        base = [
            (
                "SWEET PERIPH V740: dt_hap=1 hap=1 rgb=1 hall=1 tsens=1 cpufreq=1 pwr=1"
                if l.startswith("SWEET PERIPH V740:")
                else l
            )
            for l in make_golden_combined_lines()
        ]
        lines = base[:-1] + [
            "SWEET FB: display off",
            "SWEET FB BL SYNC: off=1 rc=0 duty=0 sleeps=1 wakes=0 faults=0",
            "SWEET FB: display on",
            "SWEET FB BL SYNC: off=0 rc=0 duty=1024 sleeps=1 wakes=1 faults=0",
            "SWEET HALL V741: lid=1 trans=1 poll_ok=4 cfg=0x00000003 io=0x00000000",
            "SWEET TSENS V742: ok=1 v=20/20 cpu=48.7 gpu=44.2 max=51.3 hw=2.3/2.3 poll=1 inv=0 oob=0",
            "SWEET CPUFREQ V743: ok=1 v=2/2 pwr=1900MHz(L=99,d=1) perf=2457MHz(L=128,d=1) lock=3 poll=1 inv=0 oob=0",
            "SWEET PWRTELE V744: ok=1 m=7 pon=0x01/0x00/0x02 smb=05/00/00/01/00/20 u=08 fg=86%/4185mV/-320mA p=1",
            base[-1],
        ]
        with tempfile.TemporaryDirectory() as td:
            log_p = Path(td) / "v744.raw.log"
            log_p.write_bytes(to_bytes(lines))
            buf1 = io.StringIO()
            with redirect_stdout(buf1):
                rc1 = verifier.main(["--log", str(log_p), "--mode", "v744-pwrtele", "--min-v744-pwrtele-domains", "3"])
            self.assertEqual(rc1, 0)
            p1 = json.loads(buf1.getvalue())
            self.assertEqual(p1["verdict"], "PASS")
            self.assertEqual(p1["summary"]["total"], 2)

            buf2 = io.StringIO()
            with redirect_stdout(buf2):
                rc2 = verifier.main([
                    "--log", str(log_p),
                    "--v744",
                    "--require-v741-sleep-wake",
                    "--require-v741-hall-event",
                    "--min-v742-tsens-zones", "20",
                    "--min-v743-cpufreq-clusters", "2",
                    "--min-v744-pwrtele-domains", "3",
                ])
            self.assertEqual(rc2, 0)
            p2 = json.loads(buf2.getvalue())
            self.assertEqual(p2["verdict"], "PASS")
            self.assertEqual(p2["summary"]["total"], 14)
            self.assertTrue(p2["checks"]["pwrtele_v744"]["metrics"]["pwr_registered"])

    def test_59_v745_pmicrtc_nominal_and_partial_domains_pass(self) -> None:
        lines = [
            f"SWEET LOOP LIVE proto=1 token={TOKEN}",
            "SWEET PERIPH V740: dt_hap=1 hap=1 rgb=1 hall=1 tsens=1 cpufreq=1 pwr=1 rtc=1",
            "SWEET PMICRTC V745: ok=1 m=3 rtc=2769138 en=1 drift=+0 stale=0 alm=1/0/2772738 p=1",
            "SWEET PMICRTC V745: ok=1 m=3 rtc=2769168 en=1 drift=+0 stale=0 alm=1/0/2772738 p=7",
            "VERMEER DEBUG: K70DBG004 events=100 tx=1000 rx=10 log=1000 dropped=0",
            f"SWEET LOOP ACK FASTBOOT token={TOKEN}",
        ]
        rep = verifier.verify_log_bytes(
            to_bytes(lines), modes=("v745-pmicrtc",), min_v745_pmicrtc_domains=2
        )
        self.assertEqual(rep["verdict"], "PASS", rep["regressions"])
        m = rep["checks"]["pmicrtc_v745"]["metrics"]
        self.assertTrue(m["rtc_registered"])
        self.assertEqual(m["sample_count"], 2)
        self.assertEqual(m["inv"], 0)
        self.assertEqual(m["oob"], 0)
        self.assertEqual(m["min_valid_domains_observed"], 2)
        self.assertEqual(m["rtc_min_sec"], 2769138)
        self.assertEqual(m["rtc_max_sec"], 2769168)
        self.assertEqual(m["drift_max_s"], 0)
        self.assertEqual(m["stalled_samples"], 0)

        partial = [
            f"SWEET LOOP LIVE proto=1 token={TOKEN}",
            "SWEET PMICRTC V745: ok=1 m=1 rtc=2769138 en=1 drift=-1 stale=0 alm=na p=1",
            "VERMEER DEBUG: K70DBG004 events=100 tx=1000 rx=10 log=1000 dropped=0",
            f"SWEET LOOP ACK FASTBOOT token={TOKEN}",
        ]
        self.assertEqual(
            verifier.verify_log_bytes(to_bytes(partial), modes=("v745-pmicrtc",))["verdict"], "PASS"
        )
        self.assertEqual(
            verifier.verify_log_bytes(
                to_bytes(partial), modes=("v745-pmicrtc",), min_v745_pmicrtc_domains=2
            )["verdict"],
            "FAIL",
        )

    def test_60_v745_pmicrtc_faults_oob_backwards_stalled_bypass_and_line_limit(self) -> None:
        cases = [
            ("stopped", ["SWEET PMICRTC V745: stopped=1 streak=3 inv=3 oob=0"]),
            ("err", ["SWEET PMICRTC V745: ok=0 err=no_valid_domain"]),
            ("bad_mask", ["SWEET PMICRTC V745: ok=1 m=1 rtc=2769138 en=1 drift=+0 stale=0 alm=1/0/2772738 p=1"]),
            ("dead_rtc", ["SWEET PMICRTC V745: ok=1 m=3 rtc=4294967295 en=1 drift=+0 stale=0 alm=1/0/2772738 p=1"]),
            ("dead_alm", ["SWEET PMICRTC V745: ok=1 m=3 rtc=2769138 en=1 drift=+0 stale=0 alm=1/0/4294967295 p=1"]),
            ("oob_drift", ["SWEET PMICRTC V745: ok=1 m=3 rtc=2769138 en=1 drift=+121 stale=0 alm=1/0/2772738 p=1"]),
            ("stalled", ["SWEET PMICRTC V745: ok=1 m=3 rtc=2769138 en=1 drift=+0 stale=1 alm=1/0/2772738 p=1"]),
            (
                "backwards_rtc",
                [
                    "SWEET PMICRTC V745: ok=1 m=3 rtc=2769150 en=1 drift=+0 stale=0 alm=1/0/2772738 p=1",
                    "SWEET PMICRTC V745: ok=1 m=3 rtc=2769149 en=1 drift=+0 stale=0 alm=1/0/2772738 p=2",
                ],
            ),
            (
                "non_mono_poll",
                [
                    "SWEET PMICRTC V745: ok=1 m=3 rtc=2769138 en=1 drift=+0 stale=0 alm=1/0/2772738 p=4",
                    "SWEET PMICRTC V745: ok=1 m=3 rtc=2769148 en=1 drift=+0 stale=0 alm=1/0/2772738 p=4",
                ],
            ),
            (
                "over_180b",
                [
                    "SWEET PMICRTC V745: ok=1 m=3 rtc=2769138 en=1 drift=+0 stale=0 alm=1/0/2772738 p=1 "
                    + ("x" * 120),
                ],
            ),
        ]
        for label, payload in cases:
            with self.subTest(case=label):
                lines = [f"SWEET LOOP LIVE proto=1 token={TOKEN}"] + payload + [
                    "VERMEER DEBUG: K70DBG004 events=100 tx=1000 rx=10 log=1000 dropped=0",
                    f"SWEET LOOP ACK FASTBOOT token={TOKEN}",
                ]
                rep = verifier.verify_log_bytes(to_bytes(lines), modes=("v745-pmicrtc",))
                self.assertEqual(rep["verdict"], "FAIL", label)

        byp = [
            f"SWEET LOOP LIVE proto=1 token={TOKEN}",
            "SWEET PMICRTC V745: bypassed=1 arg=sweetpmicrtc=0",
            "VERMEER DEBUG: K70DBG004 events=100 tx=1000 rx=10 log=1000 dropped=0",
            f"SWEET LOOP ACK FASTBOOT token={TOKEN}",
        ]
        self.assertEqual(
            verifier.verify_log_bytes(to_bytes(byp), modes=("v745-pmicrtc",))["verdict"], "FAIL"
        )
        self.assertEqual(
            verifier.verify_log_bytes(
                to_bytes(byp), modes=("v745-pmicrtc",), allow_v745_pmicrtc_bypass=True
            )["verdict"],
            "PASS",
        )

    def test_61_v745_cli_modes_and_v745_shorthand(self) -> None:
        base = [
            (
                "SWEET PERIPH V740: dt_hap=1 hap=1 rgb=1 hall=1 tsens=1 cpufreq=1 pwr=1 rtc=1"
                if l.startswith("SWEET PERIPH V740:")
                else l
            )
            for l in make_golden_combined_lines()
        ]
        lines = base[:-1] + [
            "SWEET FB: display off",
            "SWEET FB BL SYNC: off=1 rc=0 duty=0 sleeps=1 wakes=0 faults=0",
            "SWEET FB: display on",
            "SWEET FB BL SYNC: off=0 rc=0 duty=1024 sleeps=1 wakes=1 faults=0",
            "SWEET HALL V741: lid=1 trans=1 poll_ok=4 cfg=0x00000003 io=0x00000000",
            "SWEET TSENS V742: ok=1 v=20/20 cpu=48.7 gpu=44.2 max=51.3 hw=2.3/2.3 poll=1 inv=0 oob=0",
            "SWEET CPUFREQ V743: ok=1 v=2/2 pwr=1900MHz(L=99,d=1) perf=2457MHz(L=128,d=1) lock=3 poll=1 inv=0 oob=0",
            "SWEET PWRTELE V744: ok=1 m=7 pon=0x01/0x00/0x02 smb=05/00/00/01/00/20 u=08 fg=86%/4185mV/-320mA p=1",
            "SWEET PMICRTC V745: ok=1 m=3 rtc=2769138 en=1 drift=+0 stale=0 alm=1/0/2772738 p=1",
            base[-1],
        ]
        with tempfile.TemporaryDirectory() as td:
            log_p = Path(td) / "v745.raw.log"
            log_p.write_bytes(to_bytes(lines))
            buf1 = io.StringIO()
            with redirect_stdout(buf1):
                rc1 = verifier.main(["--log", str(log_p), "--mode", "v745-pmicrtc", "--min-v745-pmicrtc-domains", "2"])
            self.assertEqual(rc1, 0)
            p1 = json.loads(buf1.getvalue())
            self.assertEqual(p1["verdict"], "PASS")
            self.assertEqual(p1["summary"]["total"], 2)

            buf2 = io.StringIO()
            with redirect_stdout(buf2):
                rc2 = verifier.main([
                    "--log", str(log_p),
                    "--v745",
                    "--require-v741-sleep-wake",
                    "--require-v741-hall-event",
                    "--min-v742-tsens-zones", "20",
                    "--min-v743-cpufreq-clusters", "2",
                    "--min-v744-pwrtele-domains", "3",
                    "--min-v745-pmicrtc-domains", "2",
                ])
            self.assertEqual(rc2, 0)
            p2 = json.loads(buf2.getvalue())
            self.assertEqual(p2["verdict"], "PASS")
            self.assertEqual(p2["summary"]["total"], 15)
            self.assertTrue(p2["checks"]["pmicrtc_v745"]["metrics"]["rtc_registered"])

    def test_62_v746_vreg_nominal_and_partial_domains_pass(self) -> None:
        lines = make_golden_combined_lines()[:-1] + [
            "SWEET PERIPH V740: dt_hap=1 hap=1 rgb=1 hall=1 tsens=1 cpufreq=1 pwr=1 rtc=1 vreg=1",
            "SWEET VREG V746: ok=1 m=7 ibb=1/1/5500 lab=1/1/5500 s10=1/1 s13=1/1 s1=1/1 p=1 d=0/0/0",
            "SWEET VREG V746: ok=1 m=7 ibb=1/1/5500 lab=1/1/5500 s10=1/1 s13=1/1 s1=1/1 p=7",
            make_golden_combined_lines()[-1],
        ]
        rep = verifier.verify_log_bytes(
            to_bytes(lines), modes=("v746-vreg",), min_v746_vreg_domains=3
        )
        self.assertEqual(rep["verdict"], "PASS", rep["regressions"])
        m = rep["checks"]["vreg_v746"]["metrics"]
        self.assertTrue(m["vreg_registered"])
        self.assertFalse(m["vreg_bypassed"])
        self.assertEqual(m["sample_count"], 2)
        self.assertEqual(m["fail_closed"], 0)
        self.assertEqual(m["inv"], 0)
        self.assertEqual(m["oob"], 0)
        self.assertEqual(m["min_valid_domains_observed"], 3)
        self.assertEqual(m["max_valid_domains_observed"], 3)
        self.assertEqual(m["ibb_min_mv"], 5500)
        self.assertEqual(m["lab_max_mv"], 5500)
        self.assertEqual(m["max_poll"], 7)

        partial = make_golden_combined_lines()[:-1] + [
            "SWEET VREG V746: ok=1 m=1 ibb=1/1/5500 lab=na s10=na s13=na s1=na p=1 d=0/1/1",
            make_golden_combined_lines()[-1],
        ]
        self.assertEqual(
            verifier.verify_log_bytes(to_bytes(partial), modes=("v746-vreg",))["verdict"], "PASS"
        )
        self.assertEqual(
            verifier.verify_log_bytes(
                to_bytes(partial), modes=("v746-vreg",), min_v746_vreg_domains=2
            )["verdict"],
            "FAIL",
        )

    def test_63_v746_vreg_faults_oob_bypass_and_line_limit(self) -> None:
        cases = [
            ("stopped", ["SWEET VREG V746: stopped=1 streak=3 inv=3 oob=0 d=1/0/0"]),
            ("err", ["SWEET VREG V746: ok=0 err=no_valid_domain d=1/1/1"]),
            ("bad_mask", ["SWEET VREG V746: ok=1 m=1 ibb=1/1/5500 lab=1/1/5500 s10=1/1 s13=1/1 s1=1/1 p=1"]),
            ("oob_ibb", ["SWEET VREG V746: ok=1 m=7 ibb=1/1/900 lab=1/1/5500 s10=1/1 s13=1/1 s1=1/1 p=1"]),
            ("oob_lab", ["SWEET VREG V746: ok=1 m=7 ibb=1/1/5500 lab=1/1/6200 s10=1/1 s13=1/1 s1=1/1 p=1"]),
            (
                "non_mono_poll",
                [
                    "SWEET VREG V746: ok=1 m=7 ibb=1/1/5500 lab=1/1/5500 s10=1/1 s13=1/1 s1=1/1 p=4",
                    "SWEET VREG V746: ok=1 m=7 ibb=1/1/5500 lab=1/1/5500 s10=1/1 s13=1/1 s1=1/1 p=4",
                ],
            ),
            (
                "line_too_long",
                [
                    "SWEET VREG V746: ok=1 m=7 ibb=1/1/5500 lab=1/1/5500 s10=1/1 s13=1/1 s1=1/1 p=1 "
                    + ("x" * 120)
                ],
            ),
        ]
        base = make_golden_combined_lines()
        for label, extra in cases:
            with self.subTest(label=label):
                lines = base[:-1] + extra + [base[-1]]
                rep = verifier.verify_log_bytes(to_bytes(lines), modes=("v746-vreg",))
                self.assertEqual(rep["verdict"], "FAIL", label)

        byp = base[:-1] + [
            "Kernel command line: serial=3 sweetvreg=0",
            "SWEET VREG V746: bypassed=1 arg=sweetvreg=0",
            base[-1],
        ]
        self.assertEqual(
            verifier.verify_log_bytes(to_bytes(byp), modes=("v746-vreg",))["verdict"], "FAIL"
        )
        self.assertEqual(
            verifier.verify_log_bytes(
                to_bytes(byp), modes=("v746-vreg",), allow_v746_vreg_bypass=True
            )["verdict"],
            "PASS",
        )

    def test_64_v746_cli_modes_and_v746_shorthand(self) -> None:
        base = [
            (
                "SWEET PERIPH V740: dt_hap=1 hap=1 rgb=1 hall=1 tsens=1 cpufreq=1 pwr=1 rtc=1 vreg=1"
                if l.startswith("SWEET PERIPH V740:")
                else l
            )
            for l in make_golden_combined_lines()
        ]
        lines = base[:-1] + [
            "SWEET FB: display off",
            "SWEET FB BL SYNC: off=1 rc=0 duty=0 sleeps=1 wakes=0 faults=0",
            "SWEET FB: display on",
            "SWEET FB BL SYNC: off=0 rc=0 duty=1024 sleeps=1 wakes=1 faults=0",
            "SWEET HALL V741: lid=1 trans=1 poll_ok=4 cfg=0x00000003 io=0x00000000",
            "SWEET TSENS V742: ok=1 v=20/20 cpu=48.7 gpu=44.2 max=51.3 hw=2.3/2.3 poll=1 inv=0 oob=0",
            "SWEET CPUFREQ V743: ok=1 v=2/2 pwr=1900MHz(L=99,d=1) perf=2457MHz(L=128,d=1) lock=3 poll=1 inv=0 oob=0",
            "SWEET PWRTELE V744: ok=1 m=7 pon=0x01/0x00/0x02 smb=05/00/00/01/00/20 u=08 fg=86%/4185mV/-320mA p=1",
            "SWEET PMICRTC V745: ok=1 m=3 rtc=2769138 en=1 drift=+0 stale=0 alm=1/0/2772738 p=1",
            "SWEET VREG V746: ok=1 m=7 ibb=1/1/5500 lab=1/1/5500 s10=1/1 s13=1/1 s1=1/1 p=1 d=0/0/0",
            base[-1],
        ]
        with tempfile.TemporaryDirectory() as td:
            log_p = Path(td) / "v746.raw.log"
            log_p.write_bytes(to_bytes(lines))
            buf1 = io.StringIO()
            with redirect_stdout(buf1):
                rc1 = verifier.main(["--log", str(log_p), "--mode", "v746-vreg", "--min-v746-vreg-domains", "3"])
            self.assertEqual(rc1, 0)
            p1 = json.loads(buf1.getvalue())
            self.assertEqual(p1["verdict"], "PASS")
            self.assertEqual(p1["summary"]["total"], 2)

            buf2 = io.StringIO()
            with redirect_stdout(buf2):
                rc2 = verifier.main([
                    "--log", str(log_p),
                    "--v746",
                    "--require-v741-sleep-wake",
                    "--require-v741-hall-event",
                    "--min-v742-tsens-zones", "20",
                    "--min-v743-cpufreq-clusters", "2",
                    "--min-v744-pwrtele-domains", "3",
                    "--min-v745-pmicrtc-domains", "2",
                    "--min-v746-vreg-domains", "3",
                ])
            self.assertEqual(rc2, 0)
            p2 = json.loads(buf2.getvalue())
            self.assertEqual(p2["verdict"], "PASS")
            self.assertEqual(p2["summary"]["total"], 16)
            self.assertTrue(p2["checks"]["vreg_v746"]["metrics"]["vreg_registered"])


    def test_65_v747_pmicgpio_nominal_and_partial_domains_pass(self) -> None:
        lines = make_golden_combined_lines()[:-1] + [
            "SWEET PERIPH V740: dt_hap=1 hap=1 rgb=1 hall=1 tsens=1 cpufreq=1 pwr=1 rtc=1 vreg=1 pmicgpio=1",
            "SWEET PMICGPIO V747: ok=1 m=3 g5=1/1/0 g6=1/1/0 g20=1/0/1 g21=1/0/0 i1=1/1/0 i5=1/0/1 p=1 d=0/0",
            "SWEET PMICGPIO V747: ok=1 m=3 g5=1/1/0 g6=1/1/0 g20=1/0/1 g21=1/0/0 i1=1/1/0 i5=1/0/1 p=7",
            make_golden_combined_lines()[-1],
        ]
        rep = verifier.verify_log_bytes(
            to_bytes(lines), modes=("v747-pmicgpio",), min_v747_pmicgpio_domains=2
        )
        self.assertEqual(rep["verdict"], "PASS", rep["regressions"])
        m = rep["checks"]["pmicgpio_v747"]["metrics"]
        self.assertTrue(m["pmicgpio_registered"])
        self.assertFalse(m["pmicgpio_bypassed"])
        self.assertEqual(m["sample_count"], 2)
        self.assertEqual(m["fail_closed"], 0)
        self.assertEqual(m["inv"], 0)
        self.assertEqual(m["oob"], 0)
        self.assertEqual(m["min_valid_domains_observed"], 2)
        self.assertEqual(m["max_valid_domains_observed"], 2)
        self.assertEqual(m["max_poll"], 7)

        partial = make_golden_combined_lines()[:-1] + [
            "SWEET PMICGPIO V747: ok=1 m=1 g5=1/1/0 g6=1/1/0 g20=1/0/1 g21=1/0/0 i1=na i5=na p=1 d=0/1",
            make_golden_combined_lines()[-1],
        ]
        self.assertEqual(
            verifier.verify_log_bytes(to_bytes(partial), modes=("v747-pmicgpio",))["verdict"], "PASS"
        )
        self.assertEqual(
            verifier.verify_log_bytes(
                to_bytes(partial), modes=("v747-pmicgpio",), min_v747_pmicgpio_domains=2
            )["verdict"],
            "FAIL",
        )

    def test_66_v747_pmicgpio_faults_oob_bypass_and_line_limit(self) -> None:
        cases = [
            ("stopped", ["SWEET PMICGPIO V747: stopped=1 streak=3 inv=3 oob=0 d=1/0"]),
            ("err", ["SWEET PMICGPIO V747: ok=0 err=no_valid_domain d=1/1"]),
            ("bad_mask", ["SWEET PMICGPIO V747: ok=1 m=1 g5=1/1/0 g6=1/1/0 g20=1/0/1 g21=1/0/0 i1=1/1/0 i5=1/0/1 p=1"]),
            ("oob_pin", ["SWEET PMICGPIO V747: ok=1 m=3 g5=1/8/0 g6=1/1/0 g20=1/0/1 g21=1/0/0 i1=1/1/0 i5=1/0/1 p=1"]),
            (
                "non_mono_poll",
                [
                    "SWEET PMICGPIO V747: ok=1 m=3 g5=1/1/0 g6=1/1/0 g20=1/0/1 g21=1/0/0 i1=1/1/0 i5=1/0/1 p=4",
                    "SWEET PMICGPIO V747: ok=1 m=3 g5=1/1/0 g6=1/1/0 g20=1/0/1 g21=1/0/0 i1=1/1/0 i5=1/0/1 p=4",
                ],
            ),
            (
                "line_too_long",
                [
                    "SWEET PMICGPIO V747: ok=1 m=3 g5=1/1/0 g6=1/1/0 g20=1/0/1 g21=1/0/0 i1=1/1/0 i5=1/0/1 p=1 "
                    + ("x" * 120)
                ],
            ),
        ]
        base = make_golden_combined_lines()
        for label, extra in cases:
            with self.subTest(label=label):
                lines = base[:-1] + extra + [base[-1]]
                rep = verifier.verify_log_bytes(to_bytes(lines), modes=("v747-pmicgpio",))
                self.assertEqual(rep["verdict"], "FAIL", label)

        byp = base[:-1] + [
            "Kernel command line: serial=3 sweetpmicgpio=0",
            "SWEET PMICGPIO V747: bypassed=1 arg=sweetpmicgpio=0",
            base[-1],
        ]
        self.assertEqual(
            verifier.verify_log_bytes(to_bytes(byp), modes=("v747-pmicgpio",))["verdict"], "FAIL"
        )
        self.assertEqual(
            verifier.verify_log_bytes(
                to_bytes(byp), modes=("v747-pmicgpio",), allow_v747_pmicgpio_bypass=True
            )["verdict"],
            "PASS",
        )

    def test_67_v747_cli_modes_and_v747_shorthand(self) -> None:
        base = [
            (
                "SWEET PERIPH V740: dt_hap=1 hap=1 rgb=1 hall=1 tsens=1 cpufreq=1 pwr=1 rtc=1 vreg=1 pmicgpio=1"
                if l.startswith("SWEET PERIPH V740:")
                else l
            )
            for l in make_golden_combined_lines()
        ]
        lines = base[:-1] + [
            "SWEET FB: display off",
            "SWEET FB BL SYNC: off=1 rc=0 duty=0 sleeps=1 wakes=0 faults=0",
            "SWEET FB: display on",
            "SWEET FB BL SYNC: off=0 rc=0 duty=1024 sleeps=1 wakes=1 faults=0",
            "SWEET HALL V741: lid=1 trans=1 poll_ok=4 cfg=0x00000003 io=0x00000000",
            "SWEET TSENS V742: ok=1 v=20/20 cpu=48.7 gpu=44.2 max=51.3 hw=2.3/2.3 poll=1 inv=0 oob=0",
            "SWEET CPUFREQ V743: ok=1 v=2/2 pwr=1900MHz(L=99,d=1) perf=2457MHz(L=128,d=1) lock=3 poll=1 inv=0 oob=0",
            "SWEET PWRTELE V744: ok=1 m=7 pon=0x01/0x00/0x02 smb=05/00/00/01/00/20 u=08 fg=86%/4185mV/-320mA p=1",
            "SWEET PMICRTC V745: ok=1 m=3 rtc=2769138 en=1 drift=+0 stale=0 alm=1/0/2772738 p=1",
            "SWEET VREG V746: ok=1 m=7 ibb=1/1/5500 lab=1/1/5500 s10=1/1 s13=1/1 s1=1/1 p=1 d=0/0/0",
            "SWEET PMICGPIO V747: ok=1 m=3 g5=1/1/0 g6=1/1/0 g20=1/0/1 g21=1/0/0 i1=1/1/0 i5=1/0/1 p=1 d=0/0",
            base[-1],
        ]
        with tempfile.TemporaryDirectory() as td:
            log_p = Path(td) / "v747.raw.log"
            log_p.write_bytes(to_bytes(lines))
            buf1 = io.StringIO()
            with redirect_stdout(buf1):
                rc1 = verifier.main(["--log", str(log_p), "--mode", "v747-pmicgpio", "--min-v747-pmicgpio-domains", "2"])
            self.assertEqual(rc1, 0)
            p1 = json.loads(buf1.getvalue())
            self.assertEqual(p1["verdict"], "PASS")
            self.assertEqual(p1["summary"]["total"], 2)

            buf2 = io.StringIO()
            with redirect_stdout(buf2):
                rc2 = verifier.main([
                    "--log", str(log_p),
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
            self.assertEqual(rc2, 0)
            p2 = json.loads(buf2.getvalue())
            self.assertEqual(p2["verdict"], "PASS")
            self.assertEqual(p2["summary"]["total"], 17)
            self.assertTrue(p2["checks"]["pmicgpio_v747"]["metrics"]["pmicgpio_registered"])

    def test_68_interleaved_iok_prefix_before_sweet_v74x_passes_under_180b(self) -> None:
        # Wave 6 F2 line 3636 (343 B): concurrent IOK kernel log concatenated before SWEET TSENS V742:
        tsens_sub = "SWEET TSENS V742: ok=1 v=20/20 cpu=48.7 gpu=44.2 max=51.3 hw=2.3/2.3 poll=1 inv=0 oob=0"
        self.assertLessEqual(len(tsens_sub.encode("utf-8")), 180)
        iok_prefix = "IOK SpringBoard: " + ("lookup_service_property=0x12345678 " * 7)
        interleaved_tsens = iok_prefix + tsens_sub
        self.assertGreater(len(interleaved_tsens.encode("utf-8")), 300)

        base = make_golden_combined_lines()
        lines_ok = base[:-1] + [interleaved_tsens, base[-1]]
        rep_ok = verifier.verify_log_bytes(to_bytes(lines_ok), modes=("v742-tsens",))
        self.assertEqual(rep_ok["verdict"], "PASS", rep_ok["regressions"])
        self.assertEqual(rep_ok["checks"]["tsens_v742"]["status"], "PASS")
        self.assertEqual(rep_ok["checks"]["serial_integrity"]["status"], "PASS")
        self.assertLessEqual(
            rep_ok["checks"]["tsens_v742"]["metrics"]["max_line_bytes"], 180
        )
        self.assertLessEqual(
            rep_ok["checks"]["serial_integrity"]["metrics"]["scoped_max_line_bytes"], 180
        )

        # If the SWEET TSENS V742 substring itself exceeds 180 B, it must still FAIL
        oversized_tsens = iok_prefix + tsens_sub + " " + ("x" * 100)
        lines_fail = base[:-1] + [oversized_tsens, base[-1]]
        rep_fail = verifier.verify_log_bytes(to_bytes(lines_fail), modes=("v742-tsens",))
        self.assertEqual(rep_fail["verdict"], "FAIL")
        self.assertEqual(rep_fail["checks"]["tsens_v742"]["status"], "FAIL")
        self.assertEqual(rep_fail["checks"]["serial_integrity"]["status"], "FAIL")
        self.assertGreater(
            rep_fail["checks"]["tsens_v742"]["metrics"]["over_limit_lines"], 0
        )

    def test_69_v748_vadc_nominal_and_partial_domains_pass(self) -> None:
        lines = make_golden_combined_lines()[:-1] + [
            "SWEET PERIPH V740: dt_hap=1 hap=1 rgb=1 hall=1 tsens=1 cpufreq=1 pwr=1 rtc=1 vreg=1 pmicgpio=1 vadc=1",
            "SWEET VADC V748: ok=1 m=3 v31=1/01/6000 tm34=1/01/5800 rr245=1/01/4200 p=1 d=0/0",
            "SWEET VADC V748: ok=1 m=3 v31=1/01/6000 tm34=1/01/5800 rr245=1/01/4200 p=7",
            make_golden_combined_lines()[-1],
        ]
        rep = verifier.verify_log_bytes(
            to_bytes(lines), modes=("v748-vadc",), min_v748_vadc_domains=2
        )
        self.assertEqual(rep["verdict"], "PASS", rep["regressions"])
        m = rep["checks"]["vadc_v748"]["metrics"]
        self.assertTrue(m["vadc_registered"])
        self.assertFalse(m["vadc_bypassed"])
        self.assertEqual(m["sample_count"], 2)
        self.assertEqual(m["fail_closed"], 0)
        self.assertEqual(m["inv"], 0)
        self.assertEqual(m["oob"], 0)
        self.assertEqual(m["min_valid_domains_observed"], 2)
        self.assertEqual(m["max_valid_domains_observed"], 2)
        self.assertEqual(m["max_poll"], 7)

        partial = make_golden_combined_lines()[:-1] + [
            "SWEET VADC V748: ok=1 m=1 v31=1/01/6000 tm34=1/01/5800 rr245=na p=1 d=0/1",
            make_golden_combined_lines()[-1],
        ]
        self.assertEqual(
            verifier.verify_log_bytes(to_bytes(partial), modes=("v748-vadc",))["verdict"], "PASS"
        )
        self.assertEqual(
            verifier.verify_log_bytes(
                to_bytes(partial), modes=("v748-vadc",), min_v748_vadc_domains=2
            )["verdict"],
            "FAIL",
        )

    def test_70_v748_vadc_faults_bypass_and_line_limit(self) -> None:
        cases = [
            ("stopped", ["SWEET VADC V748: stopped=1 streak=3 inv=3 oob=0 d=1/0"]),
            ("err", ["SWEET VADC V748: ok=0 err=no_valid_domain d=1/1"]),
            ("bad_mask", ["SWEET VADC V748: ok=1 m=1 v31=1/01/6000 tm34=1/01/5800 rr245=1/01/4200 p=1"]),
            ("malformed_en", ["SWEET VADC V748: ok=1 m=3 v31=2/01/6000 tm34=1/01/5800 rr245=1/01/4200 p=1"]),
            (
                "non_mono_poll",
                [
                    "SWEET VADC V748: ok=1 m=3 v31=1/01/6000 tm34=1/01/5800 rr245=1/01/4200 p=4",
                    "SWEET VADC V748: ok=1 m=3 v31=1/01/6000 tm34=1/01/5800 rr245=1/01/4200 p=4",
                ],
            ),
            (
                "line_too_long",
                [
                    "SWEET VADC V748: ok=1 m=3 v31=1/01/6000 tm34=1/01/5800 rr245=1/01/4200 p=1 "
                    + ("x" * 120)
                ],
            ),
        ]
        base = make_golden_combined_lines()
        for label, extra in cases:
            with self.subTest(label=label):
                lines = base[:-1] + extra + [base[-1]]
                rep = verifier.verify_log_bytes(to_bytes(lines), modes=("v748-vadc",))
                self.assertEqual(rep["verdict"], "FAIL", label)

        byp = base[:-1] + [
            "Kernel command line: serial=3 sweetvadc=0",
            "SWEET VADC V748: bypassed=1 arg=sweetvadc=0",
            base[-1],
        ]
        self.assertEqual(
            verifier.verify_log_bytes(to_bytes(byp), modes=("v748-vadc",))["verdict"], "FAIL"
        )
        self.assertEqual(
            verifier.verify_log_bytes(
                to_bytes(byp), modes=("v748-vadc",), allow_v748_vadc_bypass=True
            )["verdict"],
            "PASS",
        )

    def test_71_v748_cli_modes_and_v748_shorthand(self) -> None:
        base = [
            (
                "SWEET PERIPH V740: dt_hap=1 hap=1 rgb=1 hall=1 tsens=1 cpufreq=1 pwr=1 rtc=1 vreg=1 pmicgpio=1 vadc=1"
                if l.startswith("SWEET PERIPH V740:")
                else l
            )
            for l in make_golden_combined_lines()
        ]
        lines = base[:-1] + [
            "SWEET FB: display off",
            "SWEET FB BL SYNC: off=1 rc=0 duty=0 sleeps=1 wakes=0 faults=0",
            "SWEET FB: display on",
            "SWEET FB BL SYNC: off=0 rc=0 duty=1024 sleeps=1 wakes=1 faults=0",
            "SWEET HALL V741: lid=1 trans=1 poll_ok=4 cfg=0x00000003 io=0x00000000",
            "SWEET TSENS V742: ok=1 v=20/20 cpu=48.7 gpu=44.2 max=51.3 hw=2.3/2.3 poll=1 inv=0 oob=0",
            "SWEET CPUFREQ V743: ok=1 v=2/2 pwr=1900MHz(L=99,d=1) perf=2457MHz(L=128,d=1) lock=3 poll=1 inv=0 oob=0",
            "SWEET PWRTELE V744: ok=1 m=7 pon=0x01/0x00/0x02 smb=05/00/00/01/00/20 u=08 fg=86%/4185mV/-320mA p=1",
            "SWEET PMICRTC V745: ok=1 m=3 rtc=2769138 en=1 drift=+0 stale=0 alm=1/0/2772738 p=1",
            "SWEET VREG V746: ok=1 m=7 ibb=1/1/5500 lab=1/1/5500 s10=1/1 s13=1/1 s1=1/1 p=1 d=0/0/0",
            "SWEET PMICGPIO V747: ok=1 m=3 g5=1/1/0 g6=1/1/0 g20=1/0/1 g21=1/0/0 i1=1/1/0 i5=1/0/1 p=1 d=0/0",
            "SWEET VADC V748: ok=1 m=3 v31=1/01/6000 tm34=1/01/5800 rr245=1/01/4200 p=1 d=0/0",
            base[-1],
        ]
        with tempfile.TemporaryDirectory() as td:
            log_p = Path(td) / "v748.raw.log"
            log_p.write_bytes(to_bytes(lines))
            buf1 = io.StringIO()
            with redirect_stdout(buf1):
                rc1 = verifier.main(["--log", str(log_p), "--mode", "v748-vadc", "--min-v748-vadc-domains", "2"])
            self.assertEqual(rc1, 0)
            p1 = json.loads(buf1.getvalue())
            self.assertEqual(p1["verdict"], "PASS")
            self.assertEqual(p1["summary"]["total"], 2)

            buf2 = io.StringIO()
            with redirect_stdout(buf2):
                rc2 = verifier.main([
                    "--log", str(log_p),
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
            self.assertEqual(rc2, 0)
            p2 = json.loads(buf2.getvalue())
            self.assertEqual(p2["verdict"], "PASS")
            self.assertEqual(p2["summary"]["total"], 18)
            self.assertTrue(p2["checks"]["vadc_v748"]["metrics"]["vadc_registered"])

    def test_72_v749_tempalarm_nominal_and_partial_domains_pass(self) -> None:
        lines = [
            "SWEET PERIPH V740: dt_hap=1 hap=1 rgb=1 hall=1 tsens=1 cpufreq=1 pwr=1 rtc=1 vreg=1 pmicgpio=1 vadc=1 tempalarm=1",
            "SWEET TEMPALARM V749: ok=1 m=7 pm=1/0/0/105 pmi=1/0/0/115 pm8005=1/0/0/125 p=1 d=0/0/0",
            "SWEET TEMPALARM V749: ok=1 m=7 pm=1/0/0/105 pmi=1/0/0/115 pm8005=1/0/0/125 p=7",
            "VERMEER DEBUG: K70DBG004 events=10 tx=10 rx=0 log=10 dropped=0",
        ]
        rep = verifier.verify_log_bytes(
            to_bytes(lines), modes=("v749-tempalarm",), min_v749_tempalarm_domains=3
        )
        self.assertEqual(rep["verdict"], "PASS", rep["regressions"])
        m = rep["checks"]["tempalarm_v749"]["metrics"]
        self.assertTrue(m["tempalarm_registered"])
        self.assertEqual(m["sample_count"], 2)
        self.assertEqual(m["pm_samples"], 2)
        self.assertEqual(m["pmi_samples"], 2)
        self.assertEqual(m["pm8005_samples"], 2)
        self.assertEqual(m["min_valid_domains_observed"], 3)
        self.assertEqual(m["max_valid_domains_observed"], 3)
        self.assertEqual(m["max_poll"], 7)
        self.assertEqual(m["inv"], 0)
        self.assertEqual(m["oob"], 0)

        partial = [
            "SWEET TEMPALARM V749: ok=1 m=3 pm=1/0/0/105 pmi=1/0/0/115 pm8005=na p=1 d=0/0/1",
            "VERMEER DEBUG: K70DBG004 events=10 tx=10 rx=0 log=10 dropped=0",
        ]
        self.assertEqual(
            verifier.verify_log_bytes(to_bytes(partial), modes=("v749-tempalarm",))["verdict"], "PASS"
        )
        self.assertEqual(
            verifier.verify_log_bytes(
                to_bytes(partial), modes=("v749-tempalarm",), min_v749_tempalarm_domains=3
            )["verdict"],
            "FAIL",
        )

    def test_73_v749_tempalarm_faults_bypass_and_line_limit(self) -> None:
        for _label, bad in [
            ("stopped", ["SWEET TEMPALARM V749: stopped=1 streak=3 inv=3 oob=0 d=1/1/1"]),
            ("err", ["SWEET TEMPALARM V749: ok=0 err=no_valid_domain d=1/1/1"]),
            ("bad_mask", ["SWEET TEMPALARM V749: ok=1 m=3 pm=1/0/0/105 pmi=1/0/0/115 pm8005=1/0/0/125 p=1"]),
            ("malformed_en", ["SWEET TEMPALARM V749: ok=1 m=7 pm=2/0/0/105 pmi=1/0/0/115 pm8005=1/0/0/125 p=1"]),
            (
                "non_mono",
                [
                    "SWEET TEMPALARM V749: ok=1 m=7 pm=1/0/0/105 pmi=1/0/0/115 pm8005=1/0/0/125 p=4",
                    "SWEET TEMPALARM V749: ok=1 m=7 pm=1/0/0/105 pmi=1/0/0/115 pm8005=1/0/0/125 p=4",
                ],
            ),
            (
                "over_180b",
                [
                    "SWEET TEMPALARM V749: ok=1 m=7 pm=1/0/0/105 pmi=1/0/0/115 pm8005=1/0/0/125 p=1 "
                    + ("x" * 130)
                ],
            ),
        ]:
            lines = [
                "SWEET LOOP LIVE proto=1 token=a011223344556677",
                *bad,
                "SWEET LOOP ACK FASTBOOT token=a011223344556677",
            ]
            rep = verifier.verify_log_bytes(to_bytes(lines), modes=("v749-tempalarm",))
            self.assertEqual(rep["verdict"], "FAIL")

        byp = [
            "Kernel command line: sweettempalarm=0",
            "SWEET TEMPALARM V749: bypassed=1 arg=sweettempalarm=0",
            "VERMEER DEBUG: K70DBG004 events=10 tx=10 rx=0 log=10 dropped=0",
        ]
        self.assertEqual(
            verifier.verify_log_bytes(to_bytes(byp), modes=("v749-tempalarm",))["verdict"], "FAIL"
        )
        self.assertEqual(
            verifier.verify_log_bytes(
                to_bytes(byp), modes=("v749-tempalarm",), allow_v749_tempalarm_bypass=True
            )["verdict"],
            "PASS",
        )

    def test_74_v749_cli_modes_and_v749_shorthand(self) -> None:
        base = [
            (
                "SWEET PERIPH V740: dt_hap=1 hap=1 rgb=1 hall=1 tsens=1 cpufreq=1 pwr=1 rtc=1 vreg=1 pmicgpio=1 vadc=1 tempalarm=1"
                if l.startswith("SWEET PERIPH V740:")
                else l
            )
            for l in make_golden_combined_lines()
        ]
        lines = base[:-1] + [
            "SWEET FB: display off",
            "SWEET FB BL SYNC: off=1 rc=0 duty=0 sleeps=1 wakes=0 faults=0",
            "SWEET FB: display on",
            "SWEET FB BL SYNC: off=0 rc=0 duty=1024 sleeps=1 wakes=1 faults=0",
            "SWEET HALL V741: lid=1 trans=1 poll_ok=4 cfg=0x00000003 io=0x00000000",
            "SWEET TSENS V742: ok=1 v=20/20 cpu=48.7 gpu=44.2 max=51.3 hw=2.3/2.3 poll=1 inv=0 oob=0",
            "SWEET CPUFREQ V743: ok=1 v=2/2 pwr=1900MHz(L=99,d=1) perf=2457MHz(L=128,d=1) lock=3 poll=1 inv=0 oob=0",
            "SWEET PWRTELE V744: ok=1 m=7 pon=0x01/0x00/0x02 smb=05/00/00/01/00/20 u=08 fg=86%/4185mV/-320mA p=1",
            "SWEET PMICRTC V745: ok=1 m=3 rtc=2769138 en=1 drift=+0 stale=0 alm=1/0/2772738 p=1",
            "SWEET VREG V746: ok=1 m=7 ibb=1/1/5500 lab=1/1/5500 s10=1/1 s13=1/1 s1=1/1 p=1 d=0/0/0",
            "SWEET PMICGPIO V747: ok=1 m=3 g5=1/1/0 g6=1/1/0 g20=1/0/1 g21=1/0/0 i1=1/1/0 i5=1/0/1 p=1 d=0/0",
            "SWEET VADC V748: ok=1 m=3 v31=1/01/6000 tm34=1/01/5800 rr245=1/01/4200 p=1 d=0/0",
            "SWEET TEMPALARM V749: ok=1 m=7 pm=1/0/0/105 pmi=1/0/0/115 pm8005=1/0/0/125 p=1 d=0/0/0",
            base[-1],
        ]
        with tempfile.TemporaryDirectory() as td:
            log_p = Path(td) / "v749.raw.log"
            log_p.write_bytes(to_bytes(lines))
            buf1 = io.StringIO()
            with redirect_stdout(buf1):
                rc1 = verifier.main(["--log", str(log_p), "--mode", "v749-tempalarm", "--min-v749-tempalarm-domains", "3"])
            self.assertEqual(rc1, 0)
            p1 = json.loads(buf1.getvalue())
            self.assertEqual(p1["verdict"], "PASS")
            self.assertEqual(p1["summary"]["total"], 2)

            buf2 = io.StringIO()
            with redirect_stdout(buf2):
                rc2 = verifier.main([
                    "--log", str(log_p),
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
            self.assertEqual(rc2, 0)
            p2 = json.loads(buf2.getvalue())
            self.assertEqual(p2["verdict"], "PASS")
            self.assertEqual(p2["summary"]["total"], 19)
            self.assertTrue(p2["checks"]["tempalarm_v749"]["metrics"]["tempalarm_registered"])

    def test_75_v750_coincell_nominal_and_faults(self) -> None:
        lines = [
            f"SWEET LOOP LIVE proto=1 token={TOKEN}",
            "SWEET PERIPH V740: dt_hap=1 hap=1 rgb=1 hall=1 tsens=1 cpufreq=1 pwr=1 rtc=1 vreg=1 pmicgpio=1 vadc=1 tempalarm=1 coincell=1",
            "SWEET COINCELL V750: ok=1 en=1 rset=2100 vset=3200 ptype=0x1c psub=0x01 p=1 d=0",
            "SWEET COINCELL V750: ok=1 en=1 rset=2100 vset=3200 ptype=0x1c psub=0x01 p=7",
            "VERMEER DEBUG: K70DBG004 events=100 tx=1000 rx=10 log=1000 dropped=0",
            f"SWEET LOOP ACK FASTBOOT token={TOKEN}",
        ]
        rep = verifier.verify_log_bytes(to_bytes(lines), modes=("v750-coincell",))
        self.assertEqual(rep["verdict"], "PASS", rep["regressions"])
        m = rep["checks"]["coincell_v750"]["metrics"]
        self.assertTrue(m["coincell_registered"])
        self.assertEqual(m["sample_count"], 2)
        self.assertEqual(m["inv"], 0)
        self.assertEqual(m["oob"], 0)
        self.assertEqual(m["max_poll"], 7)

        for desc, bad_lines in (
            ("stopped", ["SWEET COINCELL V750: stopped=1 streak=3 inv=3 oob=0 d=5"]),
            ("err", ["SWEET COINCELL V750: ok=0 err=bad_hw d=1"]),
            ("bad_rset", ["SWEET COINCELL V750: ok=1 en=1 rset=999 vset=3200 ptype=0x1c psub=0x01 p=1"]),
            ("bad_vset", ["SWEET COINCELL V750: ok=1 en=1 rset=2100 vset=9999 ptype=0x1c psub=0x01 p=1"]),
            ("bad_ptype", ["SWEET COINCELL V750: ok=1 en=1 rset=2100 vset=3200 ptype=0xff psub=0x01 p=1"]),
            (
                "non_monotonic",
                [
                    "SWEET COINCELL V750: ok=1 en=1 rset=2100 vset=3200 ptype=0x1c psub=0x01 p=2",
                    "SWEET COINCELL V750: ok=1 en=1 rset=2100 vset=3200 ptype=0x1c psub=0x01 p=2",
                ],
            ),
        ):
            with self.subTest(desc=desc):
                bad = make_golden_v740_lines()[:-1] + bad_lines + [make_golden_v740_lines()[-1]]
                self.assertEqual(
                    verifier.verify_log_bytes(to_bytes(bad), modes=("v750-coincell",))["verdict"],
                    "FAIL",
                )

        byp = make_golden_v740_lines()[:-1] + [
            "boot-args: sweetcoincell=0",
            "SWEET COINCELL V750: bypassed=1 arg=sweetcoincell=0",
            make_golden_v740_lines()[-1],
        ]
        self.assertEqual(
            verifier.verify_log_bytes(to_bytes(byp), modes=("v750-coincell",))["verdict"], "FAIL"
        )
        self.assertEqual(
            verifier.verify_log_bytes(
                to_bytes(byp), modes=("v750-coincell",), allow_v750_coincell_bypass=True
            )["verdict"],
            "PASS",
        )

    def test_76_v750_cli_modes_and_v750_shorthand(self) -> None:
        base = [
            (
                "SWEET PERIPH V740: dt_hap=1 hap=1 rgb=1 hall=1 tsens=1 cpufreq=1 pwr=1 rtc=1 vreg=1 pmicgpio=1 vadc=1 tempalarm=1 coincell=1"
                if l.startswith("SWEET PERIPH V740:")
                else l
            )
            for l in make_golden_combined_lines()
        ]
        lines = base[:-1] + [
            "SWEET FB: display off",
            "SWEET FB BL SYNC: off=1 rc=0 duty=0 sleeps=1 wakes=0 faults=0",
            "SWEET FB: display on",
            "SWEET FB BL SYNC: off=0 rc=0 duty=1024 sleeps=1 wakes=1 faults=0",
            "SWEET HALL V741: lid=1 trans=1 poll_ok=4 cfg=0x00000003 io=0x00000000",
            "SWEET TSENS V742: ok=1 v=20/20 cpu=48.7 gpu=44.2 max=51.3 hw=2.3/2.3 poll=1 inv=0 oob=0",
            "SWEET CPUFREQ V743: ok=1 v=2/2 pwr=1900MHz(L=99,d=1) perf=2457MHz(L=128,d=1) lock=3 poll=1 inv=0 oob=0",
            "SWEET PWRTELE V744: ok=1 m=7 pon=0x01/0x00/0x02 smb=05/00/00/01/00/20 u=08 fg=86%/4185mV/-320mA p=1",
            "SWEET PMICRTC V745: ok=1 m=3 rtc=2769138 en=1 drift=+0 stale=0 alm=1/0/2772738 p=1",
            "SWEET VREG V746: ok=1 m=7 ibb=1/1/5500 lab=1/1/5500 s10=1/1 s13=1/1 s1=1/1 p=1 d=0/0/0",
            "SWEET PMICGPIO V747: ok=1 m=3 g5=1/1/0 g6=1/1/0 g20=1/0/1 g21=1/0/0 i1=1/1/0 i5=1/0/1 p=1 d=0/0",
            "SWEET VADC V748: ok=1 m=3 v31=1/01/6000 tm34=1/01/5800 rr245=1/01/4200 p=1 d=0/0",
            "SWEET TEMPALARM V749: ok=1 m=7 pm=1/0/0/105 pmi=1/0/0/115 pm8005=1/0/0/125 p=1 d=0/0/0",
            "SWEET COINCELL V750: ok=1 en=1 rset=2100 vset=3200 ptype=0x1c psub=0x01 p=1 d=0",
            base[-1],
        ]
        with tempfile.TemporaryDirectory() as td:
            log_p = Path(td) / "v750.raw.log"
            log_p.write_bytes(to_bytes(lines))
            buf = io.StringIO()
            with redirect_stdout(buf):
                rc = verifier.main(["--log", str(log_p), "--v750"])
            self.assertEqual(rc, 0)
            p = json.loads(buf.getvalue())
            self.assertEqual(p["verdict"], "PASS")
            self.assertEqual(p["summary"]["total"], 20)
            self.assertTrue(p["checks"]["coincell_v750"]["metrics"]["coincell_registered"])

    def test_77_v751_revid_nominal_and_faults(self) -> None:
        lines = [
            f"SWEET LOOP LIVE proto=1 token={TOKEN}",
            "SWEET PERIPH V740: dt_hap=1 hap=1 rgb=1 hall=1 tsens=1 cpufreq=1 pwr=1 rtc=1 vreg=1 pmicgpio=1 vadc=1 tempalarm=1 coincell=1 revid=1",
            "SWEET REVID V751: ok=1 m=7 pm=2.0/2.0/51:01 pmi=2.0/2.0/51:01 pm8005=1.0/1.0/51:01 p=1 d=0/0/0",
            "SWEET REVID V751: ok=1 m=7 pm=2.0/2.0/51:01 pmi=2.0/2.0/51:01 pm8005=1.0/1.0/51:01 p=7",
            "VERMEER DEBUG: K70DBG004 events=100 tx=1000 rx=10 log=1000 dropped=0",
            f"SWEET LOOP ACK FASTBOOT token={TOKEN}",
        ]
        rep = verifier.verify_log_bytes(to_bytes(lines), modes=("v751-revid",))
        self.assertEqual(rep["verdict"], "PASS", rep["regressions"])
        m = rep["checks"]["revid_v751"]["metrics"]
        self.assertTrue(m["revid_registered"])
        self.assertEqual(m["sample_count"], 2)
        self.assertEqual(m["inv"], 0)
        self.assertEqual(m["oob"], 0)
        self.assertEqual(m["max_domains_seen"], 3)
        self.assertEqual(m["domains_seen_mask"], 7)
        self.assertEqual(m["max_poll"], 7)

        for desc, bad_lines in (
            ("stopped", ["SWEET REVID V751: stopped=1 streak=3 inv=3 oob=0 d=1/1/1"]),
            ("err", ["SWEET REVID V751: ok=0 err=no_valid_domain d=1/1/1"]),
            ("bad_mask", ["SWEET REVID V751: ok=1 m=0 pm=na pmi=na pm8005=na p=1"]),
            ("bad_field", ["SWEET REVID V751: ok=1 m=7 pm=bad pmi=2.0/2.0/51:01 pm8005=1.0/1.0/51:01 p=1"]),
            ("bad_ptype", ["SWEET REVID V751: ok=1 m=7 pm=2.0/2.0/ff:01 pmi=2.0/2.0/51:01 pm8005=1.0/1.0/51:01 p=1"]),
            ("malformed", ["SWEET REVID V751: garbage"]),
            (
                "non_monotonic",
                [
                    "SWEET REVID V751: ok=1 m=7 pm=2.0/2.0/51:01 pmi=2.0/2.0/51:01 pm8005=1.0/1.0/51:01 p=2",
                    "SWEET REVID V751: ok=1 m=7 pm=2.0/2.0/51:01 pmi=2.0/2.0/51:01 pm8005=1.0/1.0/51:01 p=2",
                ],
            ),
        ):
            with self.subTest(desc=desc):
                bad = make_golden_v740_lines()[:-1] + bad_lines + [make_golden_v740_lines()[-1]]
                self.assertEqual(
                    verifier.verify_log_bytes(to_bytes(bad), modes=("v751-revid",))["verdict"],
                    "FAIL",
                )

        byp = make_golden_v740_lines()[:-1] + [
            "boot-args: sweetrevid=0",
            "SWEET REVID V751: bypassed=1 arg=sweetrevid=0",
            make_golden_v740_lines()[-1],
        ]
        self.assertEqual(
            verifier.verify_log_bytes(to_bytes(byp), modes=("v751-revid",))["verdict"], "FAIL"
        )
        self.assertEqual(
            verifier.verify_log_bytes(
                to_bytes(byp), modes=("v751-revid",), allow_v751_revid_bypass=True
            )["verdict"],
            "PASS",
        )

    def test_78_v751_cli_modes_and_v751_shorthand(self) -> None:
        base = [
            (
                "SWEET PERIPH V740: dt_hap=1 hap=1 rgb=1 hall=1 tsens=1 cpufreq=1 pwr=1 rtc=1 vreg=1 pmicgpio=1 vadc=1 tempalarm=1 coincell=1 revid=1"
                if l.startswith("SWEET PERIPH V740:")
                else l
            )
            for l in make_golden_combined_lines()
        ]
        lines = base[:-1] + [
            "SWEET FB: display off",
            "SWEET FB BL SYNC: off=1 rc=0 duty=0 sleeps=1 wakes=0 faults=0",
            "SWEET FB: display on",
            "SWEET FB BL SYNC: off=0 rc=0 duty=1024 sleeps=1 wakes=1 faults=0",
            "SWEET HALL V741: lid=1 trans=1 poll_ok=4 cfg=0x00000003 io=0x00000000",
            "SWEET TSENS V742: ok=1 v=20/20 cpu=48.7 gpu=44.2 max=51.3 hw=2.3/2.3 poll=1 inv=0 oob=0",
            "SWEET CPUFREQ V743: ok=1 v=2/2 pwr=1900MHz(L=99,d=1) perf=2457MHz(L=128,d=1) lock=3 poll=1 inv=0 oob=0",
            "SWEET PWRTELE V744: ok=1 m=7 pon=0x01/0x00/0x02 smb=05/00/00/01/00/20 u=08 fg=86%/4185mV/-320mA p=1",
            "SWEET PMICRTC V745: ok=1 m=3 rtc=2769138 en=1 drift=+0 stale=0 alm=1/0/2772738 p=1",
            "SWEET VREG V746: ok=1 m=7 ibb=1/1/5500 lab=1/1/5500 s10=1/1 s13=1/1 s1=1/1 p=1 d=0/0/0",
            "SWEET PMICGPIO V747: ok=1 m=3 g5=1/1/0 g6=1/1/0 g20=1/0/1 g21=1/0/0 i1=1/1/0 i5=1/0/1 p=1 d=0/0",
            "SWEET VADC V748: ok=1 m=3 v31=1/01/6000 tm34=1/01/5800 rr245=1/01/4200 p=1 d=0/0",
            "SWEET TEMPALARM V749: ok=1 m=7 pm=1/0/0/105 pmi=1/0/0/115 pm8005=1/0/0/125 p=1 d=0/0/0",
            "SWEET COINCELL V750: ok=1 en=1 rset=2100 vset=3200 ptype=0x1c psub=0x01 p=1 d=0",
            "SWEET REVID V751: ok=1 m=7 pm=2.0/2.0/51:01 pmi=2.0/2.0/51:01 pm8005=1.0/1.0/51:01 p=1 d=0/0/0",
            base[-1],
        ]
        with tempfile.TemporaryDirectory() as td:
            log_p = Path(td) / "v751.raw.log"
            log_p.write_bytes(to_bytes(lines))
            buf = io.StringIO()
            with redirect_stdout(buf):
                rc = verifier.main(["--log", str(log_p), "--v751"])
            self.assertEqual(rc, 0)
            p = json.loads(buf.getvalue())
            self.assertEqual(p["verdict"], "PASS")
            self.assertEqual(p["summary"]["total"], 21)
            self.assertTrue(p["checks"]["revid_v751"]["metrics"]["revid_registered"])

    def test_79_v752_bcl_nominal_and_faults(self) -> None:
        lines = [
            f"SWEET LOOP LIVE proto=1 token={TOKEN}",
            "SWEET PERIPH V740: dt_hap=1 hap=1 rgb=1 hall=1 tsens=1 cpufreq=1 pwr=1 rtc=1 vreg=1 pmicgpio=1 vadc=1 tempalarm=1 coincell=1 revid=1 bcl=1",
            "SWEET BCL V752: ok=1 en=1 ptype=16 psub=03 sts=01/00 cfg=81 vbat=3900mv ibat=800ma vmin=3705mv imax=1600ma lmh=16:04/00 p=1 d=0/0",
            "SWEET BCL V752: ok=1 en=1 ptype=16 psub=03 sts=01/00 cfg=81 vbat=na ibat=0ma vmin=na imax=0ma lmh=na p=7 d=0/3",
            "VERMEER DEBUG: K70DBG004 events=100 tx=1000 rx=10 log=1000 dropped=0",
            f"SWEET LOOP ACK FASTBOOT token={TOKEN}",
        ]
        rep = verifier.verify_log_bytes(to_bytes(lines), modes=("v752-bcl",))
        self.assertEqual(rep["verdict"], "PASS", rep["regressions"])
        m = rep["checks"]["bcl_v752"]["metrics"]
        self.assertTrue(m["bcl_registered"])
        self.assertEqual(m["sample_count"], 2)
        self.assertEqual(m["lmh_seen_count"], 1)
        self.assertEqual(m["inv"], 0)
        self.assertEqual(m["oob"], 0)
        self.assertEqual(m["max_poll"], 7)

        for desc, bad_lines in (
            ("stopped", ["SWEET BCL V752: stopped=1 streak=3 inv=3 oob=0 d=1/0"]),
            ("err", ["SWEET BCL V752: ok=0 err=no_valid_bcl d=1/0"]),
            ("bad_ptype", ["SWEET BCL V752: ok=1 en=1 ptype=ff psub=03 sts=01/00 cfg=81 vbat=3900mv ibat=800ma vmin=3705mv imax=1600ma lmh=16:04/00 p=1 d=0/0"]),
            ("bad_vbat", ["SWEET BCL V752: ok=1 en=1 ptype=16 psub=03 sts=01/00 cfg=81 vbat=bad ibat=800ma vmin=3705mv imax=1600ma lmh=16:04/00 p=1 d=0/0"]),
            ("bad_lmh", ["SWEET BCL V752: ok=1 en=1 ptype=16 psub=03 sts=01/00 cfg=81 vbat=3900mv ibat=800ma vmin=3705mv imax=1600ma lmh=bad p=1 d=0/0"]),
            ("malformed", ["SWEET BCL V752: garbage"]),
            (
                "non_monotonic",
                [
                    "SWEET BCL V752: ok=1 en=1 ptype=16 psub=03 sts=01/00 cfg=81 vbat=3900mv ibat=800ma vmin=3705mv imax=1600ma lmh=16:04/00 p=2 d=0/0",
                    "SWEET BCL V752: ok=1 en=1 ptype=16 psub=03 sts=01/00 cfg=81 vbat=3900mv ibat=800ma vmin=3705mv imax=1600ma lmh=16:04/00 p=2 d=0/0",
                ],
            ),
        ):
            with self.subTest(desc=desc):
                bad = make_golden_v740_lines()[:-1] + bad_lines + [make_golden_v740_lines()[-1]]
                self.assertEqual(
                    verifier.verify_log_bytes(to_bytes(bad), modes=("v752-bcl",))["verdict"],
                    "FAIL",
                )

        byp = make_golden_v740_lines()[:-1] + [
            "boot-args: sweetbcl=0",
            "SWEET BCL V752: bypassed=1 arg=sweetbcl=0",
            make_golden_v740_lines()[-1],
        ]
        self.assertEqual(
            verifier.verify_log_bytes(to_bytes(byp), modes=("v752-bcl",))["verdict"], "FAIL"
        )
        self.assertEqual(
            verifier.verify_log_bytes(
                to_bytes(byp), modes=("v752-bcl",), allow_v752_bcl_bypass=True
            )["verdict"],
            "PASS",
        )

    def test_80_v752_cli_modes_and_v752_shorthand(self) -> None:
        base = [
            (
                "SWEET PERIPH V740: dt_hap=1 hap=1 rgb=1 hall=1 tsens=1 cpufreq=1 pwr=1 rtc=1 vreg=1 pmicgpio=1 vadc=1 tempalarm=1 coincell=1 revid=1 bcl=1"
                if l.startswith("SWEET PERIPH V740:")
                else l
            )
            for l in make_golden_combined_lines()
        ]
        lines = base[:-1] + [
            "SWEET FB: display off",
            "SWEET FB BL SYNC: off=1 rc=0 duty=0 sleeps=1 wakes=0 faults=0",
            "SWEET FB: display on",
            "SWEET FB BL SYNC: off=0 rc=0 duty=1024 sleeps=1 wakes=1 faults=0",
            "SWEET HALL V741: lid=1 trans=1 poll_ok=4 cfg=0x00000003 io=0x00000000",
            "SWEET TSENS V742: ok=1 v=20/20 cpu=48.7 gpu=44.2 max=51.3 hw=2.3/2.3 poll=1 inv=0 oob=0",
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
            base[-1],
        ]
        with tempfile.TemporaryDirectory() as td:
            log_p = Path(td) / "v752.raw.log"
            log_p.write_bytes(to_bytes(lines))
            buf = io.StringIO()
            with redirect_stdout(buf):
                rc = verifier.main(["--log", str(log_p), "--v752"])
            self.assertEqual(rc, 0)
            p = json.loads(buf.getvalue())
            self.assertEqual(p["verdict"], "PASS")
            self.assertEqual(p["summary"]["total"], 22)
            self.assertTrue(p["checks"]["bcl_v752"]["metrics"]["bcl_registered"])

    def test_81_v753_typec_nominal_and_faults(self) -> None:
        lines = [
            f"SWEET LOOP LIVE proto=1 token={TOKEN}",
            "SWEET PERIPH V740: dt_hap=1 hap=1 rgb=1 hall=1 tsens=1 cpufreq=1 pwr=1 rtc=1 vreg=1 pmicgpio=1 vadc=1 tempalarm=1 coincell=1 revid=1 bcl=1 typec=1",
            "SWEET TYPEC V753: ok=1 ptype=13 psub=02 rt=10 cc=cc1 mode=ufp_1p5a apsd=dcp usbin=in/1500ma st4=51 iclo=02 p=1 d=0/0",
            "SWEET TYPEC V753: ok=1 ptype=13 psub=02 rt=00 cc=open mode=none apsd=none usbin=off/na st4=00 iclo=02 p=7 d=0/3",
            "VERMEER DEBUG: K70DBG004 events=100 tx=1000 rx=10 log=1000 dropped=0",
            f"SWEET LOOP ACK FASTBOOT token={TOKEN}",
        ]
        rep = verifier.verify_log_bytes(to_bytes(lines), modes=("v753-typec",))
        self.assertEqual(rep["verdict"], "PASS", rep["regressions"])
        m = rep["checks"]["typec_v753"]["metrics"]
        self.assertTrue(m["typec_registered"])
        self.assertEqual(m["sample_count"], 2)
        self.assertEqual(m["misc_seen_count"], 1)
        self.assertEqual(m["inv"], 0)
        self.assertEqual(m["oob"], 0)
        self.assertEqual(m["max_poll"], 7)

        for desc, bad_lines in (
            ("stopped", ["SWEET TYPEC V753: stopped=1 streak=3 inv=3 oob=0 d=1/0"]),
            ("err", ["SWEET TYPEC V753: ok=0 err=no_valid_typec d=1/0"]),
            ("bad_ptype", ["SWEET TYPEC V753: ok=1 ptype=ff psub=02 rt=10 cc=cc1 mode=ufp_1p5a apsd=dcp usbin=in/1500ma st4=51 iclo=02 p=1 d=0/0"]),
            ("bad_cc", ["SWEET TYPEC V753: ok=1 ptype=13 psub=02 rt=10 cc=cc9 mode=ufp_1p5a apsd=dcp usbin=in/1500ma st4=51 iclo=02 p=1 d=0/0"]),
            ("bad_mode", ["SWEET TYPEC V753: ok=1 ptype=13 psub=02 rt=10 cc=cc1 mode=weird apsd=dcp usbin=in/1500ma st4=51 iclo=02 p=1 d=0/0"]),
            ("bad_apsd", ["SWEET TYPEC V753: ok=1 ptype=13 psub=02 rt=10 cc=cc1 mode=ufp_1p5a apsd=weird usbin=in/1500ma st4=51 iclo=02 p=1 d=0/0"]),
            ("bad_usbin", ["SWEET TYPEC V753: ok=1 ptype=13 psub=02 rt=10 cc=cc1 mode=ufp_1p5a apsd=dcp usbin=weird/1500ma st4=51 iclo=02 p=1 d=0/0"]),
            ("bad_icl", ["SWEET TYPEC V753: ok=1 ptype=13 psub=02 rt=10 cc=cc1 mode=ufp_1p5a apsd=dcp usbin=in/bad st4=51 iclo=02 p=1 d=0/0"]),
            ("malformed", ["SWEET TYPEC V753: garbage"]),
            (
                "non_monotonic",
                [
                    "SWEET TYPEC V753: ok=1 ptype=13 psub=02 rt=10 cc=cc1 mode=ufp_1p5a apsd=dcp usbin=in/1500ma st4=51 iclo=02 p=2 d=0/0",
                    "SWEET TYPEC V753: ok=1 ptype=13 psub=02 rt=10 cc=cc1 mode=ufp_1p5a apsd=dcp usbin=in/1500ma st4=51 iclo=02 p=2 d=0/0",
                ],
            ),
        ):
            with self.subTest(desc=desc):
                bad = make_golden_v740_lines()[:-1] + bad_lines + [make_golden_v740_lines()[-1]]
                self.assertEqual(
                    verifier.verify_log_bytes(to_bytes(bad), modes=("v753-typec",))["verdict"],
                    "FAIL",
                )

        byp = make_golden_v740_lines()[:-1] + [
            "boot-args: sweettypec=0",
            "SWEET TYPEC V753: bypassed=1 arg=sweettypec=0",
            make_golden_v740_lines()[-1],
        ]
        self.assertEqual(
            verifier.verify_log_bytes(to_bytes(byp), modes=("v753-typec",))["verdict"], "FAIL"
        )
        self.assertEqual(
            verifier.verify_log_bytes(
                to_bytes(byp), modes=("v753-typec",), allow_v753_typec_bypass=True
            )["verdict"],
            "PASS",
        )

    def test_82_v753_cli_modes_and_v753_shorthand(self) -> None:
        base = [
            (
                "SWEET PERIPH V740: dt_hap=1 hap=1 rgb=1 hall=1 tsens=1 cpufreq=1 pwr=1 rtc=1 vreg=1 pmicgpio=1 vadc=1 tempalarm=1 coincell=1 revid=1 bcl=1 typec=1"
                if l.startswith("SWEET PERIPH V740:")
                else l
            )
            for l in make_golden_combined_lines()
        ]
        lines = base[:-1] + [
            "SWEET FB: display off",
            "SWEET FB BL SYNC: off=1 rc=0 duty=0 sleeps=1 wakes=0 faults=0",
            "SWEET FB: display on",
            "SWEET FB BL SYNC: off=0 rc=0 duty=1024 sleeps=1 wakes=1 faults=0",
            "SWEET HALL V741: lid=1 trans=1 poll_ok=4 cfg=0x00000003 io=0x00000000",
            "SWEET TSENS V742: ok=1 v=20/20 cpu=48.7 gpu=44.2 max=51.3 hw=2.3/2.3 poll=1 inv=0 oob=0",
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
            base[-1],
        ]
        with tempfile.TemporaryDirectory() as td:
            log_p = Path(td) / "v753.raw.log"
            log_p.write_bytes(to_bytes(lines))
            buf = io.StringIO()
            with redirect_stdout(buf):
                rc = verifier.main(["--log", str(log_p), "--v753"])
            self.assertEqual(rc, 0)
            p = json.loads(buf.getvalue())
            self.assertEqual(p["verdict"], "PASS")
            self.assertEqual(p["summary"]["total"], 23)
            self.assertTrue(p["checks"]["typec_v753"]["metrics"]["typec_registered"])

    def test_83_v754_flash_nominal_and_faults(self) -> None:
        lines = [
            f"SWEET LOOP LIVE proto=1 token={TOKEN}",
            "SWEET PERIPH V740: dt_hap=1 hap=1 rgb=1 hall=1 tsens=1 cpufreq=1 pwr=1 rtc=1 vreg=1 pmicgpio=1 vadc=1 tempalarm=1 coincell=1 revid=1 bcl=1 typec=1 flash=1",
            "SWEET FLASH V754: ok=1 ptype=24 psub=01 st=00/00/00 rt=00 mod=0 ch=off flt=ok state=idle ires=00 strb=0/0/0 p=1 d=0",
            "SWEET FLASH V754: ok=1 ptype=24 psub=01 st=01/00/00 rt=00 mod=1 ch=ch0 flt=ok state=active ires=07 strb=2/0/0 p=7 d=0",
            "VERMEER DEBUG: K70DBG004 events=100 tx=1000 rx=1000 log=1000 dropped=0",
            f"SWEET LOOP ACK FASTBOOT token={TOKEN}",
        ]
        rep = verifier.verify_log_bytes(to_bytes(lines), modes=("v754-flash",))
        self.assertEqual(rep["verdict"], "PASS", rep["regressions"])
        m = rep["checks"]["flash_v754"]["metrics"]
        self.assertTrue(m["flash_registered"])
        self.assertEqual(m["sample_count"], 2)
        self.assertEqual(m["inv"], 0)
        self.assertEqual(m["oob"], 0)
        self.assertEqual(m["max_poll"], 7)

        for desc, bad_lines in (
            ("stopped", ["SWEET FLASH V754: stopped=1 streak=3 inv=3 oob=0 d=1"]),
            ("err", ["SWEET FLASH V754: ok=0 err=no_valid_flash d=1"]),
            ("bad_ptype", ["SWEET FLASH V754: ok=1 ptype=ff psub=01 st=00/00/00 rt=00 mod=0 ch=off flt=ok state=idle ires=00 strb=0/0/0 p=1 d=0"]),
            ("bad_mod", ["SWEET FLASH V754: ok=1 ptype=24 psub=01 st=00/00/00 rt=00 mod=2 ch=off flt=ok state=idle ires=00 strb=0/0/0 p=1 d=0"]),
            ("bad_ch", ["SWEET FLASH V754: ok=1 ptype=24 psub=01 st=00/00/00 rt=00 mod=0 ch=ch9 flt=ok state=idle ires=00 strb=0/0/0 p=1 d=0"]),
            ("bad_flt", ["SWEET FLASH V754: ok=1 ptype=24 psub=01 st=00/00/00 rt=00 mod=0 ch=off flt=weird state=idle ires=00 strb=0/0/0 p=1 d=0"]),
            ("bad_state", ["SWEET FLASH V754: ok=1 ptype=24 psub=01 st=00/00/00 rt=00 mod=0 ch=off flt=ok state=weird ires=00 strb=0/0/0 p=1 d=0"]),
            ("bad_strb", ["SWEET FLASH V754: ok=1 ptype=24 psub=01 st=00/00/00 rt=00 mod=0 ch=off flt=ok state=idle ires=00 strb=10/0/0 p=1 d=0"]),
            ("malformed", ["SWEET FLASH V754: garbage"]),
            (
                "non_monotonic",
                [
                    "SWEET FLASH V754: ok=1 ptype=24 psub=01 st=00/00/00 rt=00 mod=0 ch=off flt=ok state=idle ires=00 strb=0/0/0 p=2 d=0",
                    "SWEET FLASH V754: ok=1 ptype=24 psub=01 st=00/00/00 rt=00 mod=0 ch=off flt=ok state=idle ires=00 strb=0/0/0 p=2 d=0",
                ],
            ),
        ):
            with self.subTest(desc=desc):
                bad = make_golden_v740_lines()[:-1] + bad_lines + [make_golden_v740_lines()[-1]]
                self.assertEqual(
                    verifier.verify_log_bytes(to_bytes(bad), modes=("v754-flash",))["verdict"],
                    "FAIL",
                )

        byp = make_golden_v740_lines()[:-1] + [
            "boot-args: sweetflash=0",
            "SWEET FLASH V754: bypassed=1 arg=sweetflash=0",
            make_golden_v740_lines()[-1],
        ]
        self.assertEqual(
            verifier.verify_log_bytes(to_bytes(byp), modes=("v754-flash",))["verdict"], "FAIL"
        )
        self.assertEqual(
            verifier.verify_log_bytes(
                to_bytes(byp), modes=("v754-flash",), allow_v754_flash_bypass=True
            )["verdict"],
            "PASS",
        )

    def test_84_v754_cli_modes_and_v754_shorthand(self) -> None:
        base = [
            (
                "SWEET PERIPH V740: dt_hap=1 hap=1 rgb=1 hall=1 tsens=1 cpufreq=1 pwr=1 rtc=1 vreg=1 pmicgpio=1 vadc=1 tempalarm=1 coincell=1 revid=1 bcl=1 typec=1 flash=1"
                if l.startswith("SWEET PERIPH V740:")
                else l
            )
            for l in make_golden_combined_lines()
        ]
        lines = base[:-1] + [
            "SWEET FB: display off",
            "SWEET FB BL SYNC: off=1 rc=0 duty=0 sleeps=1 wakes=0 faults=0",
            "SWEET FB: display on",
            "SWEET FB BL SYNC: off=0 rc=0 duty=1024 sleeps=1 wakes=1 faults=0",
            "SWEET HALL V741: lid=1 trans=1 poll_ok=4 cfg=0x00000003 io=0x00000000",
            "SWEET TSENS V742: ok=1 v=20/20 cpu=48.7 gpu=44.2 max=51.3 hw=2.3/2.3 poll=1 inv=0 oob=0",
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
            base[-1],
        ]
        with tempfile.TemporaryDirectory() as td:
            log_p = Path(td) / "v754.raw.log"
            log_p.write_bytes(to_bytes(lines))
            buf = io.StringIO()
            with redirect_stdout(buf):
                rc = verifier.main(["--log", str(log_p), "--v754"])
            self.assertEqual(rc, 0)
            p = json.loads(buf.getvalue())
            self.assertEqual(p["verdict"], "PASS")
            self.assertEqual(p["summary"]["total"], 24)
            self.assertTrue(p["checks"]["flash_v754"]["metrics"]["flash_registered"])

    def test_85_v755_batif_nominal_and_faults(self) -> None:
        lines = [
            f"SWEET LOOP LIVE proto=1 token={TOKEN}",
            "SWEET PERIPH V740: dt_hap=1 hap=1 rgb=1 hall=1 tsens=1 cpufreq=1 pwr=1 rtc=1 vreg=1 pmicgpio=1 vadc=1 tempalarm=1 coincell=1 revid=1 bcl=1 typec=1 flash=1 batif=1",
            "SWEET BATIF V755: ok=1 ptype=09 psub=02 rt=00 pres=present alrt=ok state=ok ship=0 ocp=1/4 lb=1/a fet=1 msrc=alg+thm malg=5 p=1 d=0",
            "SWEET BATIF V755: ok=1 ptype=09 psub=02 rt=08 pres=present alrt=low state=low ship=0 ocp=1/4 lb=1/a fet=1 msrc=alg+thm malg=5 p=7 d=0",
            "VERMEER DEBUG: K70DBG004 events=100 tx=1000 rx=1000 log=1000 dropped=0",
            f"SWEET LOOP ACK FASTBOOT token={TOKEN}",
        ]
        rep = verifier.verify_log_bytes(to_bytes(lines), modes=("v755-batif",))
        self.assertEqual(rep["verdict"], "PASS", rep["regressions"])
        m = rep["checks"]["batif_v755"]["metrics"]
        self.assertTrue(m["batif_registered"])
        self.assertEqual(m["sample_count"], 2)
        self.assertEqual(m["inv"], 0)
        self.assertEqual(m["oob"], 0)
        self.assertEqual(m["max_poll"], 7)

        for desc, bad_lines in (
            ("stopped", ["SWEET BATIF V755: stopped=1 streak=3 inv=3 oob=0 d=1"]),
            ("err", ["SWEET BATIF V755: ok=0 err=no_valid_batif d=1"]),
            ("bad_ptype", ["SWEET BATIF V755: ok=1 ptype=ff psub=02 rt=00 pres=present alrt=ok state=ok ship=0 ocp=1/4 lb=1/a fet=1 msrc=alg+thm malg=5 p=1 d=0"]),
            ("bad_pres", ["SWEET BATIF V755: ok=1 ptype=09 psub=02 rt=00 pres=weird alrt=ok state=ok ship=0 ocp=1/4 lb=1/a fet=1 msrc=alg+thm malg=5 p=1 d=0"]),
            ("bad_alrt", ["SWEET BATIF V755: ok=1 ptype=09 psub=02 rt=00 pres=present alrt=weird state=ok ship=0 ocp=1/4 lb=1/a fet=1 msrc=alg+thm malg=5 p=1 d=0"]),
            ("bad_state", ["SWEET BATIF V755: ok=1 ptype=09 psub=02 rt=00 pres=present alrt=ok state=weird ship=0 ocp=1/4 lb=1/a fet=1 msrc=alg+thm malg=5 p=1 d=0"]),
            ("bad_ship", ["SWEET BATIF V755: ok=1 ptype=09 psub=02 rt=00 pres=present alrt=ok state=ok ship=2 ocp=1/4 lb=1/a fet=1 msrc=alg+thm malg=5 p=1 d=0"]),
            ("bad_ocp", ["SWEET BATIF V755: ok=1 ptype=09 psub=02 rt=00 pres=present alrt=ok state=ok ship=0 ocp=1/8 lb=1/a fet=1 msrc=alg+thm malg=5 p=1 d=0"]),
            ("bad_lb", ["SWEET BATIF V755: ok=1 ptype=09 psub=02 rt=00 pres=present alrt=ok state=ok ship=0 ocp=1/4 lb=1/10 fet=1 msrc=alg+thm malg=5 p=1 d=0"]),
            ("bad_fet", ["SWEET BATIF V755: ok=1 ptype=09 psub=02 rt=00 pres=present alrt=ok state=ok ship=0 ocp=1/4 lb=1/a fet=2 msrc=alg+thm malg=5 p=1 d=0"]),
            ("bad_msrc", ["SWEET BATIF V755: ok=1 ptype=09 psub=02 rt=00 pres=present alrt=ok state=ok ship=0 ocp=1/4 lb=1/a fet=1 msrc=weird malg=5 p=1 d=0"]),
            ("bad_malg", ["SWEET BATIF V755: ok=1 ptype=09 psub=02 rt=00 pres=present alrt=ok state=ok ship=0 ocp=1/4 lb=1/a fet=1 msrc=alg+thm malg=8 p=1 d=0"]),
            ("malformed", ["SWEET BATIF V755: garbage"]),
            (
                "non_monotonic",
                [
                    "SWEET BATIF V755: ok=1 ptype=09 psub=02 rt=00 pres=present alrt=ok state=ok ship=0 ocp=1/4 lb=1/a fet=1 msrc=alg+thm malg=5 p=2 d=0",
                    "SWEET BATIF V755: ok=1 ptype=09 psub=02 rt=00 pres=present alrt=ok state=ok ship=0 ocp=1/4 lb=1/a fet=1 msrc=alg+thm malg=5 p=2 d=0",
                ],
            ),
        ):
            with self.subTest(desc=desc):
                bad = make_golden_v740_lines()[:-1] + bad_lines + [make_golden_v740_lines()[-1]]
                self.assertEqual(
                    verifier.verify_log_bytes(to_bytes(bad), modes=("v755-batif",))["verdict"],
                    "FAIL",
                )

        byp = make_golden_v740_lines()[:-1] + [
            "boot-args: sweetbatif=0",
            "SWEET BATIF V755: bypassed=1 arg=sweetbatif=0",
            make_golden_v740_lines()[-1],
        ]
        self.assertEqual(
            verifier.verify_log_bytes(to_bytes(byp), modes=("v755-batif",))["verdict"], "FAIL"
        )
        self.assertEqual(
            verifier.verify_log_bytes(
                to_bytes(byp), modes=("v755-batif",), allow_v755_batif_bypass=True
            )["verdict"],
            "PASS",
        )

    def test_86_v755_cli_modes_and_v755_shorthand(self) -> None:
        base = [
            (
                "SWEET PERIPH V740: dt_hap=1 hap=1 rgb=1 hall=1 tsens=1 cpufreq=1 pwr=1 rtc=1 vreg=1 pmicgpio=1 vadc=1 tempalarm=1 coincell=1 revid=1 bcl=1 typec=1 flash=1 batif=1"
                if l.startswith("SWEET PERIPH V740:")
                else l
            )
            for l in make_golden_combined_lines()
        ]
        lines = base[:-1] + [
            "SWEET FB: display off",
            "SWEET FB BL SYNC: off=1 rc=0 duty=0 sleeps=1 wakes=0 faults=0",
            "SWEET FB: display on",
            "SWEET FB BL SYNC: off=0 rc=0 duty=1024 sleeps=1 wakes=1 faults=0",
            "SWEET HALL V741: lid=1 trans=1 poll_ok=4 cfg=0x00000003 io=0x00000000",
            "SWEET TSENS V742: ok=1 v=20/20 cpu=48.7 gpu=44.2 max=51.3 hw=2.3/2.3 poll=1 inv=0 oob=0",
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
            base[-1],
        ]
        with tempfile.TemporaryDirectory() as td:
            log_p = Path(td) / "v755.raw.log"
            log_p.write_bytes(to_bytes(lines))
            buf = io.StringIO()
            with redirect_stdout(buf):
                rc = verifier.main(["--log", str(log_p), "--v755"])
            self.assertEqual(rc, 0)
            p = json.loads(buf.getvalue())
            self.assertEqual(p["verdict"], "PASS")
            self.assertEqual(p["summary"]["total"], 25)
            self.assertTrue(p["checks"]["batif_v755"]["metrics"]["batif_registered"])

    def test_87_v756_dcin_nominal_and_faults(self) -> None:
        lines = [
            f"SWEET LOOP LIVE proto=1 token={TOKEN}",
            "SWEET PERIPH V740: dt_hap=1 hap=1 rgb=1 hall=1 tsens=1 cpufreq=1 pwr=1 rtc=1 vreg=1 pmicgpio=1 vadc=1 tempalarm=1 coincell=1 revid=1 bcl=1 typec=1 flash=1 batif=1 dcin=1",
            "SWEET DCIN V756: ok=1 dcin=26/05 rt=00 in=00/none icl=1500mA aicl=1 otg=26/02 rt=00 st=00/off cmd=0 ilim=500mA p=1 d=0/0",
            "SWEET DCIN V756: ok=1 dcin=26/05 rt=10 in=01/5v icl=1500mA aicl=1 otg=na p=7 d=0/3",
            "VERMEER DEBUG: K70DBG004 events=100 tx=1000 rx=1000 log=1000 dropped=0",
            f"SWEET LOOP ACK FASTBOOT token={TOKEN}",
        ]
        rep = verifier.verify_log_bytes(to_bytes(lines), modes=("v756-dcin",))
        self.assertEqual(rep["verdict"], "PASS", rep["regressions"])
        m = rep["checks"]["dcin_v756"]["metrics"]
        self.assertTrue(m["dcin_registered"])
        self.assertEqual(m["sample_count"], 2)
        self.assertEqual(m["inv"], 0)
        self.assertEqual(m["oob"], 0)
        self.assertEqual(m["max_poll"], 7)

        for desc, bad_lines in (
            ("stopped", ["SWEET DCIN V756: stopped=1 streak=3 inv=3 oob=0 d=3/0"]),
            ("err", ["SWEET DCIN V756: ok=0 err=no_valid_dcin d=1/0"]),
            ("bad_dcin_ptype", ["SWEET DCIN V756: ok=1 dcin=ff/05 rt=00 in=00/none icl=1500mA aicl=1 otg=26/02 rt=00 st=00/off cmd=0 ilim=500mA p=1 d=0/0"]),
            ("bad_in_state", ["SWEET DCIN V756: ok=1 dcin=26/05 rt=00 in=00/weird icl=1500mA aicl=1 otg=26/02 rt=00 st=00/off cmd=0 ilim=500mA p=1 d=0/0"]),
            ("bad_icl", ["SWEET DCIN V756: ok=1 dcin=26/05 rt=00 in=00/none icl=6025mA aicl=1 otg=26/02 rt=00 st=00/off cmd=0 ilim=500mA p=1 d=0/0"]),
            ("bad_aicl", ["SWEET DCIN V756: ok=1 dcin=26/05 rt=00 in=00/none icl=1500mA aicl=2 otg=26/02 rt=00 st=00/off cmd=0 ilim=500mA p=1 d=0/0"]),
            ("bad_otg_ptype", ["SWEET DCIN V756: ok=1 dcin=26/05 rt=00 in=00/none icl=1500mA aicl=1 otg=00/02 rt=00 st=00/off cmd=0 ilim=500mA p=1 d=0/0"]),
            ("bad_otg_st", ["SWEET DCIN V756: ok=1 dcin=26/05 rt=00 in=00/none icl=1500mA aicl=1 otg=26/02 rt=00 st=00/weird cmd=0 ilim=500mA p=1 d=0/0"]),
            ("bad_otg_cmd", ["SWEET DCIN V756: ok=1 dcin=26/05 rt=00 in=00/none icl=1500mA aicl=1 otg=26/02 rt=00 st=00/off cmd=2 ilim=500mA p=1 d=0/0"]),
            ("bad_otg_ilim", ["SWEET DCIN V756: ok=1 dcin=26/05 rt=00 in=00/none icl=1500mA aicl=1 otg=26/02 rt=00 st=00/off cmd=0 ilim=2250mA p=1 d=0/0"]),
            ("malformed", ["SWEET DCIN V756: garbage"]),
            (
                "non_monotonic",
                [
                    "SWEET DCIN V756: ok=1 dcin=26/05 rt=00 in=00/none icl=1500mA aicl=1 otg=26/02 rt=00 st=00/off cmd=0 ilim=500mA p=2 d=0/0",
                    "SWEET DCIN V756: ok=1 dcin=26/05 rt=00 in=00/none icl=1500mA aicl=1 otg=26/02 rt=00 st=00/off cmd=0 ilim=500mA p=2 d=0/0",
                ],
            ),
        ):
            with self.subTest(desc=desc):
                bad = make_golden_v740_lines()[:-1] + bad_lines + [make_golden_v740_lines()[-1]]
                self.assertEqual(
                    verifier.verify_log_bytes(to_bytes(bad), modes=("v756-dcin",))["verdict"],
                    "FAIL",
                )

        byp = make_golden_v740_lines()[:-1] + [
            "boot-args: sweetdcin=0",
            "SWEET DCIN V756: bypassed=1 arg=sweetdcin=0",
            make_golden_v740_lines()[-1],
        ]
        self.assertEqual(
            verifier.verify_log_bytes(to_bytes(byp), modes=("v756-dcin",))["verdict"], "FAIL"
        )
        self.assertEqual(
            verifier.verify_log_bytes(
                to_bytes(byp), modes=("v756-dcin",), allow_v756_dcin_bypass=True
            )["verdict"],
            "PASS",
        )

    def test_88_v756_cli_modes_and_v756_shorthand(self) -> None:
        base = [
            (
                "SWEET PERIPH V740: dt_hap=1 hap=1 rgb=1 hall=1 tsens=1 cpufreq=1 pwr=1 rtc=1 vreg=1 pmicgpio=1 vadc=1 tempalarm=1 coincell=1 revid=1 bcl=1 typec=1 flash=1 batif=1 dcin=1"
                if l.startswith("SWEET PERIPH V740:")
                else l
            )
            for l in make_golden_combined_lines()
        ]
        lines = base[:-1] + [
            "SWEET FB: display off",
            "SWEET FB BL SYNC: off=1 rc=0 duty=0 sleeps=1 wakes=0 faults=0",
            "SWEET FB: display on",
            "SWEET FB BL SYNC: off=0 rc=0 duty=1024 sleeps=1 wakes=1 faults=0",
            "SWEET HALL V741: lid=1 trans=1 poll_ok=4 cfg=0x00000003 io=0x00000000",
            "SWEET TSENS V742: ok=1 v=20/20 cpu=48.7 gpu=44.2 max=51.3 hw=2.3/2.3 poll=1 inv=0 oob=0",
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
            base[-1],
        ]
        with tempfile.TemporaryDirectory() as td:
            log_p = Path(td) / "v756.raw.log"
            log_p.write_bytes(to_bytes(lines))
            buf = io.StringIO()
            with redirect_stdout(buf):
                rc = verifier.main(["--log", str(log_p), "--v756"])
            self.assertEqual(rc, 0)
            p = json.loads(buf.getvalue())
            self.assertEqual(p["verdict"], "PASS")
            self.assertEqual(p["summary"]["total"], 26)
            self.assertTrue(p["checks"]["dcin_v756"]["metrics"]["dcin_registered"])

    def test_89_v757_chgr_nominal_and_faults(self) -> None:
        lines = [
            f"SWEET LOOP LIVE proto=1 token={TOKEN}",
            "SWEET PERIPH V740: dt_hap=1 hap=1 rgb=1 hall=1 tsens=1 cpufreq=1 pwr=1 rtc=1 vreg=1 pmicgpio=1 vadc=1 tempalarm=1 coincell=1 revid=1 bcl=1 typec=1 flash=1 batif=1 dcin=1 chgr=1",
            "SWEET CHGR V757: ok=1 ptype=26 psub=01 rt=02 st=02/fast temp=ok err=none en=1 fcc=1500mA fv=4380mV p=1 d=0",
            "SWEET CHGR V757: ok=1 ptype=26 psub=01 rt=00 st=04/taper temp=ok err=icl_lim en=1 fcc=1500mA fv=4380mV p=7 d=0",
            "VERMEER DEBUG: K70DBG004 events=100 tx=1000 rx=1000 log=1000 dropped=0",
            f"SWEET LOOP ACK FASTBOOT token={TOKEN}",
        ]
        rep = verifier.verify_log_bytes(to_bytes(lines), modes=("v757-chgr",))
        self.assertEqual(rep["verdict"], "PASS", rep["regressions"])
        m = rep["checks"]["chgr_v757"]["metrics"]
        self.assertTrue(m["chgr_registered"])
        self.assertEqual(m["sample_count"], 2)
        self.assertEqual(m["inv"], 0)
        self.assertEqual(m["oob"], 0)
        self.assertEqual(m["max_poll"], 7)

        for desc, bad_lines in (
            ("stopped", ["SWEET CHGR V757: stopped=1 streak=3 inv=3 oob=0 d=3"]),
            ("err", ["SWEET CHGR V757: ok=0 err=no_valid_chgr d=1"]),
            ("bad_ptype", ["SWEET CHGR V757: ok=1 ptype=ff psub=01 rt=02 st=02/fast temp=ok err=none en=1 fcc=1500mA fv=4380mV p=1 d=0"]),
            ("bad_st", ["SWEET CHGR V757: ok=1 ptype=26 psub=01 rt=02 st=02/weird temp=ok err=none en=1 fcc=1500mA fv=4380mV p=1 d=0"]),
            ("bad_temp", ["SWEET CHGR V757: ok=1 ptype=26 psub=01 rt=02 st=02/fast temp=weird err=none en=1 fcc=1500mA fv=4380mV p=1 d=0"]),
            ("bad_err", ["SWEET CHGR V757: ok=1 ptype=26 psub=01 rt=02 st=02/fast temp=ok err=weird en=1 fcc=1500mA fv=4380mV p=1 d=0"]),
            ("bad_en", ["SWEET CHGR V757: ok=1 ptype=26 psub=01 rt=02 st=02/fast temp=ok err=none en=2 fcc=1500mA fv=4380mV p=1 d=0"]),
            ("bad_fcc", ["SWEET CHGR V757: ok=1 ptype=26 psub=01 rt=02 st=02/fast temp=ok err=none en=1 fcc=4525mA fv=4380mV p=1 d=0"]),
            ("bad_fv_low", ["SWEET CHGR V757: ok=1 ptype=26 psub=01 rt=02 st=02/fast temp=ok err=none en=1 fcc=1500mA fv=3400mV p=1 d=0"]),
            ("bad_fv_high", ["SWEET CHGR V757: ok=1 ptype=26 psub=01 rt=02 st=02/fast temp=ok err=none en=1 fcc=1500mA fv=4950mV p=1 d=0"]),
            ("malformed", ["SWEET CHGR V757: garbage"]),
            (
                "non_monotonic",
                [
                    "SWEET CHGR V757: ok=1 ptype=26 psub=01 rt=02 st=02/fast temp=ok err=none en=1 fcc=1500mA fv=4380mV p=2 d=0",
                    "SWEET CHGR V757: ok=1 ptype=26 psub=01 rt=02 st=02/fast temp=ok err=none en=1 fcc=1500mA fv=4380mV p=2 d=0",
                ],
            ),
        ):
            with self.subTest(desc=desc):
                bad = make_golden_v740_lines()[:-1] + bad_lines + [make_golden_v740_lines()[-1]]
                self.assertEqual(
                    verifier.verify_log_bytes(to_bytes(bad), modes=("v757-chgr",))["verdict"],
                    "FAIL",
                )

        byp = make_golden_v740_lines()[:-1] + [
            "boot-args: sweetchgr=0",
            "SWEET CHGR V757: bypassed=1 arg=sweetchgr=0",
            make_golden_v740_lines()[-1],
        ]
        self.assertEqual(
            verifier.verify_log_bytes(to_bytes(byp), modes=("v757-chgr",))["verdict"], "FAIL"
        )
        self.assertEqual(
            verifier.verify_log_bytes(
                to_bytes(byp), modes=("v757-chgr",), allow_v757_chgr_bypass=True
            )["verdict"],
            "PASS",
        )

    def test_90_v757_cli_modes_and_v757_shorthand(self) -> None:
        base = [
            (
                "SWEET PERIPH V740: dt_hap=1 hap=1 rgb=1 hall=1 tsens=1 cpufreq=1 pwr=1 rtc=1 vreg=1 pmicgpio=1 vadc=1 tempalarm=1 coincell=1 revid=1 bcl=1 typec=1 flash=1 batif=1 dcin=1 chgr=1"
                if l.startswith("SWEET PERIPH V740:")
                else l
            )
            for l in make_golden_combined_lines()
        ]
        lines = base[:-1] + [
            "SWEET FB: display off",
            "SWEET FB BL SYNC: off=1 rc=0 duty=0 sleeps=1 wakes=0 faults=0",
            "SWEET FB: display on",
            "SWEET FB BL SYNC: off=0 rc=0 duty=1024 sleeps=1 wakes=1 faults=0",
            "SWEET HALL V741: lid=1 trans=1 poll_ok=4 cfg=0x00000003 io=0x00000000",
            "SWEET TSENS V742: ok=1 v=20/20 cpu=48.7 gpu=44.2 max=51.3 hw=2.3/2.3 poll=1 inv=0 oob=0",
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
            base[-1],
        ]
        with tempfile.TemporaryDirectory() as td:
            log_p = Path(td) / "v757.raw.log"
            log_p.write_bytes(to_bytes(lines))
            buf = io.StringIO()
            with redirect_stdout(buf):
                rc = verifier.main(["--log", str(log_p), "--v757"])
            self.assertEqual(rc, 0)
            p = json.loads(buf.getvalue())
            self.assertEqual(p["verdict"], "PASS")
            self.assertEqual(p["summary"]["total"], 27)
            self.assertTrue(p["checks"]["chgr_v757"]["metrics"]["chgr_registered"])

    def test_91_v758_rradc_nominal_na_and_faults(self) -> None:
        lines = [
            f"SWEET LOOP LIVE proto=1 token={TOKEN}",
            "SWEET PERIPH V740: dt_hap=1 hap=1 rgb=1 hall=1 tsens=1 cpufreq=1 pwr=1 rtc=1 vreg=1 pmicgpio=1 vadc=1 tempalarm=1 coincell=1 revid=1 bcl=1 typec=1 flash=1 batif=1 dcin=1 chgr=1 rradc=1",
            "SWEET RRADC V758: ok=1 ptype=1b psub=01 en=80 st=01 rt=00 uv=5000mV ui=1178mA die=254dC chg=381dC skin=251dC p=1 d=0",
            "SWEET RRADC V758: ok=1 ptype=1b psub=01 en=80 st=01 rt=00 uv=na ui=na die=260dC chg=na skin=na p=7 d=0",
            "VERMEER DEBUG: K70DBG004 events=100 tx=1000 rx=1000 log=1000 dropped=0",
            f"SWEET LOOP ACK FASTBOOT token={TOKEN}",
        ]
        rep = verifier.verify_log_bytes(to_bytes(lines), modes=("v758-rradc",))
        self.assertEqual(rep["verdict"], "PASS", rep["regressions"])
        m = rep["checks"]["rradc_v758"]["metrics"]
        self.assertTrue(m["rradc_registered"])
        self.assertEqual(m["sample_count"], 2)
        self.assertEqual(m["inv"], 0)
        self.assertEqual(m["oob"], 0)
        self.assertEqual(m["max_poll"], 7)
        self.assertIsNone(m["last_sample"]["uv_mv"])
        self.assertEqual(m["last_sample"]["die_dc"], 260)

        for desc, bad_lines in (
            ("stopped", ["SWEET RRADC V758: stopped=1 streak=3 inv=3 oob=0 d=3"]),
            ("err", ["SWEET RRADC V758: ok=0 err=no_valid_rradc d=1"]),
            ("bad_ptype", ["SWEET RRADC V758: ok=1 ptype=ff psub=01 en=80 st=01 rt=00 uv=5000mV ui=1178mA die=254dC chg=381dC skin=251dC p=1 d=0"]),
            ("bad_uv", ["SWEET RRADC V758: ok=1 ptype=1b psub=01 en=80 st=01 rt=00 uv=25000mV ui=1178mA die=254dC chg=381dC skin=251dC p=1 d=0"]),
            ("bad_ui", ["SWEET RRADC V758: ok=1 ptype=1b psub=01 en=80 st=01 rt=00 uv=5000mV ui=6000mA die=254dC chg=381dC skin=251dC p=1 d=0"]),
            ("bad_die", ["SWEET RRADC V758: ok=1 ptype=1b psub=01 en=80 st=01 rt=00 uv=5000mV ui=1178mA die=2000dC chg=381dC skin=251dC p=1 d=0"]),
            ("bad_chg", ["SWEET RRADC V758: ok=1 ptype=1b psub=01 en=80 st=01 rt=00 uv=5000mV ui=1178mA die=254dC chg=-600dC skin=251dC p=1 d=0"]),
            ("bad_skin", ["SWEET RRADC V758: ok=1 ptype=1b psub=01 en=80 st=01 rt=00 uv=5000mV ui=1178mA die=254dC chg=381dC skin=1700dC p=1 d=0"]),
            ("malformed", ["SWEET RRADC V758: garbage"]),
            (
                "non_monotonic",
                [
                    "SWEET RRADC V758: ok=1 ptype=1b psub=01 en=80 st=01 rt=00 uv=5000mV ui=1178mA die=254dC chg=381dC skin=251dC p=2 d=0",
                    "SWEET RRADC V758: ok=1 ptype=1b psub=01 en=80 st=01 rt=00 uv=5000mV ui=1178mA die=254dC chg=381dC skin=251dC p=2 d=0",
                ],
            ),
        ):
            with self.subTest(desc=desc):
                bad = make_golden_v740_lines()[:-1] + bad_lines + [make_golden_v740_lines()[-1]]
                self.assertEqual(
                    verifier.verify_log_bytes(to_bytes(bad), modes=("v758-rradc",))["verdict"],
                    "FAIL",
                )

        byp = make_golden_v740_lines()[:-1] + [
            "boot-args: sweetrradc=0",
            "SWEET RRADC V758: bypassed=1 arg=sweetrradc=0",
            make_golden_v740_lines()[-1],
        ]
        self.assertEqual(
            verifier.verify_log_bytes(to_bytes(byp), modes=("v758-rradc",))["verdict"], "FAIL"
        )
        self.assertEqual(
            verifier.verify_log_bytes(
                to_bytes(byp), modes=("v758-rradc",), allow_v758_rradc_bypass=True
            )["verdict"],
            "PASS",
        )

    def test_92_v758_cli_modes_and_v758_shorthand(self) -> None:
        base = [
            (
                "SWEET PERIPH V740: dt_hap=1 hap=1 rgb=1 hall=1 tsens=1 cpufreq=1 pwr=1 rtc=1 vreg=1 pmicgpio=1 vadc=1 tempalarm=1 coincell=1 revid=1 bcl=1 typec=1 flash=1 batif=1 dcin=1 chgr=1 rradc=1"
                if l.startswith("SWEET PERIPH V740:")
                else l
            )
            for l in make_golden_combined_lines()
        ]
        lines = base[:-1] + [
            "SWEET FB: display off",
            "SWEET FB BL SYNC: off=1 rc=0 duty=0 sleeps=1 wakes=0 faults=0",
            "SWEET FB: display on",
            "SWEET FB BL SYNC: off=0 rc=0 duty=1024 sleeps=1 wakes=1 faults=0",
            "SWEET HALL V741: lid=1 trans=1 poll_ok=4 cfg=0x00000003 io=0x00000000",
            "SWEET TSENS V742: ok=1 v=20/20 cpu=48.7 gpu=44.2 max=51.3 hw=2.3/2.3 poll=1 inv=0 oob=0",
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
            base[-1],
        ]
        with tempfile.TemporaryDirectory() as td:
            log_p = Path(td) / "v758.raw.log"
            log_p.write_bytes(to_bytes(lines))
            buf = io.StringIO()
            with redirect_stdout(buf):
                rc = verifier.main(["--log", str(log_p), "--v758"])
            self.assertEqual(rc, 0)
            p = json.loads(buf.getvalue())
            self.assertEqual(p["verdict"], "PASS")
            self.assertEqual(p["summary"]["total"], 28)
            self.assertTrue(p["checks"]["rradc_v758"]["metrics"]["rradc_registered"])

    def test_93_v759_pon_nominal_keys_and_faults(self) -> None:
        lines = [
            f"SWEET LOOP LIVE proto=1 token={TOKEN}",
            "SWEET PERIPH V740: dt_hap=1 hap=1 rgb=1 hall=1 tsens=1 cpufreq=1 pwr=1 rtc=1 vreg=1 pmicgpio=1 vadc=1 tempalarm=1 coincell=1 revid=1 bcl=1 typec=1 flash=1 batif=1 dcin=1 chgr=1 rradc=1 pon=1",
            "SWEET PON V759: ok=1 ptype=01 psub=04 rt=00 pon=10 warm=00 poff=02 flt=0000 off=80 keys=none p=1 d=0",
            "SWEET PON V759: ok=1 ptype=01 psub=04 rt=03 pon=80 warm=02 poff=02 flt=3412 off=c0 keys=pwr+vol p=8 d=0",
            "VERMEER DEBUG: K70DBG004 events=100 tx=1000 rx=1000 log=1000 dropped=0",
            f"SWEET LOOP ACK FASTBOOT token={TOKEN}",
        ]
        rep = verifier.verify_log_bytes(to_bytes(lines), modes=("v759-pon",))
        self.assertEqual(rep["verdict"], "PASS", rep["regressions"])
        m = rep["checks"]["pon_v759"]["metrics"]
        self.assertTrue(m["pon_registered"])
        self.assertEqual(m["sample_count"], 2)
        self.assertEqual(m["inv"], 0)
        self.assertEqual(m["oob"], 0)
        self.assertEqual(m["max_poll"], 8)
        self.assertEqual(m["last_sample"]["keys"], "pwr+vol")
        self.assertEqual(m["last_sample"]["flt"], "3412")

        for desc, bad_lines in (
            ("stopped", ["SWEET PON V759: stopped=1 streak=3 inv=3 oob=0 d=3"]),
            ("err", ["SWEET PON V759: ok=0 err=no_valid_pon d=1"]),
            ("bad_ptype", ["SWEET PON V759: ok=1 ptype=ff psub=04 rt=00 pon=10 warm=00 poff=02 flt=0000 off=80 keys=none p=1 d=0"]),
            ("bad_psub", ["SWEET PON V759: ok=1 ptype=01 psub=00 rt=00 pon=10 warm=00 poff=02 flt=0000 off=80 keys=none p=1 d=0"]),
            ("bad_keys", ["SWEET PON V759: ok=1 ptype=01 psub=04 rt=00 pon=10 warm=00 poff=02 flt=0000 off=80 keys=bogus p=1 d=0"]),
            ("dup_keys", ["SWEET PON V759: ok=1 ptype=01 psub=04 rt=00 pon=10 warm=00 poff=02 flt=0000 off=80 keys=pwr+pwr p=1 d=0"]),
            ("malformed", ["SWEET PON V759: garbage"]),
            (
                "non_monotonic",
                [
                    "SWEET PON V759: ok=1 ptype=01 psub=04 rt=00 pon=10 warm=00 poff=02 flt=0000 off=80 keys=none p=2 d=0",
                    "SWEET PON V759: ok=1 ptype=01 psub=04 rt=00 pon=10 warm=00 poff=02 flt=0000 off=80 keys=none p=2 d=0",
                ],
            ),
        ):
            with self.subTest(desc=desc):
                bad = make_golden_v740_lines()[:-1] + bad_lines + [make_golden_v740_lines()[-1]]
                self.assertEqual(
                    verifier.verify_log_bytes(to_bytes(bad), modes=("v759-pon",))["verdict"],
                    "FAIL",
                )

        byp = make_golden_v740_lines()[:-1] + [
            "boot-args: sweetpon=0",
            "SWEET PON V759: bypassed=1 arg=sweetpon=0",
            make_golden_v740_lines()[-1],
        ]
        self.assertEqual(
            verifier.verify_log_bytes(to_bytes(byp), modes=("v759-pon",))["verdict"], "FAIL"
        )
        self.assertEqual(
            verifier.verify_log_bytes(
                to_bytes(byp), modes=("v759-pon",), allow_v759_pon_bypass=True
            )["verdict"],
            "PASS",
        )

    def test_94_v759_cli_modes_and_v759_shorthand(self) -> None:
        base = [
            (
                "SWEET PERIPH V740: dt_hap=1 hap=1 rgb=1 hall=1 tsens=1 cpufreq=1 pwr=1 rtc=1 vreg=1 pmicgpio=1 vadc=1 tempalarm=1 coincell=1 revid=1 bcl=1 typec=1 flash=1 batif=1 dcin=1 chgr=1 rradc=1 pon=1"
                if l.startswith("SWEET PERIPH V740:")
                else l
            )
            for l in make_golden_combined_lines()
        ]
        lines = base[:-1] + [
            "SWEET FB: display off",
            "SWEET FB BL SYNC: off=1 rc=0 duty=0 sleeps=1 wakes=0 faults=0",
            "SWEET FB: display on",
            "SWEET FB BL SYNC: off=0 rc=0 duty=1024 sleeps=1 wakes=1 faults=0",
            "SWEET HALL V741: lid=1 trans=1 poll_ok=4 cfg=0x00000003 io=0x00000000",
            "SWEET TSENS V742: ok=1 v=20/20 cpu=48.7 gpu=44.2 max=51.3 hw=2.3/2.3 poll=1 inv=0 oob=0",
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
            base[-1],
        ]
        with tempfile.TemporaryDirectory() as td:
            log_p = Path(td) / "v759.raw.log"
            log_p.write_bytes(to_bytes(lines))
            buf = io.StringIO()
            with redirect_stdout(buf):
                rc = verifier.main(["--log", str(log_p), "--v759"])
            self.assertEqual(rc, 0)
            p = json.loads(buf.getvalue())
            self.assertEqual(p["verdict"], "PASS")
            self.assertEqual(p["summary"]["total"], 29)
            self.assertTrue(p["checks"]["pon_v759"]["metrics"]["pon_registered"])


    def test_95_v760_pdphy_nominal_roles_and_faults(self) -> None:
        lines = [
            f"SWEET LOOP LIVE proto=1 token={TOKEN}",
            "SWEET PERIPH V740: dt_hap=1 hap=1 rgb=1 hall=1 tsens=1 cpufreq=1 pwr=1 rtc=1 vreg=1 pmicgpio=1 vadc=1 tempalarm=1 coincell=1 revid=1 bcl=1 typec=1 flash=1 batif=1 dcin=1 chgr=1 rradc=1 pon=1 pdphy=1",
            "SWEET PDPHY V760: ok=1 ptype=28 psub=01 rt=00 en=0 cfg=02 role=snk/ufp rev=3.0 ff=21 rx=00/0 bist=00 p=1 d=0",
            "SWEET PDPHY V760: ok=1 ptype=28 psub=01 rt=04 en=1 cfg=0e role=src/dfp rev=3.0 ff=21 rx=01/18 bist=00 p=8 d=0",
            "VERMEER DEBUG: K70DBG004 events=100 tx=1000 rx=1000 log=1000 dropped=0",
            f"SWEET LOOP ACK FASTBOOT token={TOKEN}",
        ]
        rep = verifier.verify_log_bytes(to_bytes(lines), modes=("v760-pdphy",))
        self.assertEqual(rep["verdict"], "PASS", rep["regressions"])
        m = rep["checks"]["pdphy_v760"]["metrics"]
        self.assertTrue(m["pdphy_registered"])
        self.assertEqual(m["sample_count"], 2)
        self.assertEqual(m["inv"], 0)
        self.assertEqual(m["oob"], 0)
        self.assertEqual(m["max_poll"], 8)
        self.assertEqual(m["last_sample"]["role"], "src/dfp")
        self.assertEqual(m["last_sample"]["rx_size"], 18)

        for desc, bad_lines in (
            ("stopped", ["SWEET PDPHY V760: stopped=1 streak=3 inv=3 oob=0 d=3"]),
            ("err", ["SWEET PDPHY V760: ok=0 err=no_valid_pdphy d=1"]),
            ("bad_ptype", ["SWEET PDPHY V760: ok=1 ptype=ff psub=01 rt=00 en=0 cfg=02 role=snk/ufp rev=3.0 ff=21 rx=00/0 bist=00 p=1 d=0"]),
            ("bad_psub", ["SWEET PDPHY V760: ok=1 ptype=28 psub=00 rt=00 en=0 cfg=02 role=snk/ufp rev=3.0 ff=21 rx=00/0 bist=00 p=1 d=0"]),
            ("bad_rx_frame", ["SWEET PDPHY V760: ok=1 ptype=28 psub=01 rt=00 en=0 cfg=02 role=snk/ufp rev=3.0 ff=21 rx=08/0 bist=00 p=1 d=0"]),
            ("bad_rx_size", ["SWEET PDPHY V760: ok=1 ptype=28 psub=01 rt=00 en=0 cfg=02 role=snk/ufp rev=3.0 ff=21 rx=00/256 bist=00 p=1 d=0"]),
            ("malformed", ["SWEET PDPHY V760: garbage"]),
            (
                "non_monotonic",
                [
                    "SWEET PDPHY V760: ok=1 ptype=28 psub=01 rt=00 en=0 cfg=02 role=snk/ufp rev=3.0 ff=21 rx=00/0 bist=00 p=2 d=0",
                    "SWEET PDPHY V760: ok=1 ptype=28 psub=01 rt=00 en=0 cfg=02 role=snk/ufp rev=3.0 ff=21 rx=00/0 bist=00 p=2 d=0",
                ],
            ),
        ):
            with self.subTest(desc=desc):
                bad = make_golden_v740_lines()[:-1] + bad_lines + [make_golden_v740_lines()[-1]]
                self.assertEqual(
                    verifier.verify_log_bytes(to_bytes(bad), modes=("v760-pdphy",))["verdict"],
                    "FAIL",
                )

        byp = make_golden_v740_lines()[:-1] + [
            "boot-args: sweetpdphy=0",
            "SWEET PDPHY V760: bypassed=1 arg=sweetpdphy=0",
            make_golden_v740_lines()[-1],
        ]
        self.assertEqual(
            verifier.verify_log_bytes(to_bytes(byp), modes=("v760-pdphy",))["verdict"], "FAIL"
        )
        self.assertEqual(
            verifier.verify_log_bytes(
                to_bytes(byp), modes=("v760-pdphy",), allow_v760_pdphy_bypass=True
            )["verdict"],
            "PASS",
        )

    def test_96_v760_cli_modes_and_v760_shorthand(self) -> None:
        base = [
            (
                "SWEET PERIPH V740: dt_hap=1 hap=1 rgb=1 hall=1 tsens=1 cpufreq=1 pwr=1 rtc=1 vreg=1 pmicgpio=1 vadc=1 tempalarm=1 coincell=1 revid=1 bcl=1 typec=1 flash=1 batif=1 dcin=1 chgr=1 rradc=1 pon=1 pdphy=1"
                if l.startswith("SWEET PERIPH V740:")
                else l
            )
            for l in make_golden_combined_lines()
        ]
        lines = base[:-1] + [
            "SWEET FB: display off",
            "SWEET FB BL SYNC: off=1 rc=0 duty=0 sleeps=1 wakes=0 faults=0",
            "SWEET FB: display on",
            "SWEET FB BL SYNC: off=0 rc=0 duty=1024 sleeps=1 wakes=1 faults=0",
            "SWEET HALL V741: lid=1 trans=1 poll_ok=4 cfg=0x00000003 io=0x00000000",
            "SWEET TSENS V742: ok=1 v=20/20 cpu=48.7 gpu=44.2 max=51.3 hw=2.3/2.3 poll=1 inv=0 oob=0",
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
            base[-1],
        ]
        with tempfile.TemporaryDirectory() as td:
            log_p = Path(td) / "v760.raw.log"
            log_p.write_bytes(to_bytes(lines))
            buf = io.StringIO()
            with redirect_stdout(buf):
                rc = verifier.main(["--log", str(log_p), "--v760"])
            self.assertEqual(rc, 0)
            p = json.loads(buf.getvalue())
            self.assertEqual(p["verdict"], "PASS")
            self.assertEqual(p["summary"]["total"], 30)
            self.assertTrue(p["checks"]["pdphy_v760"]["metrics"]["pdphy_registered"])


    def test_97_v761_wled_nominal_states_and_faults(self) -> None:
        lines = [
            f"SWEET LOOP LIVE proto=1 token={TOKEN}",
            "SWEET PERIPH V740: dt_hap=1 hap=1 rgb=1 hall=1 tsens=1 cpufreq=1 pwr=1 rtc=1 vreg=1 pmicgpio=1 vadc=1 tempalarm=1 coincell=1 revid=1 bcl=1 typec=1 flash=1 batif=1 dcin=1 chgr=1 rradc=1 pon=1 pdphy=1 wled=1",
            "SWEET WLED V761: ok=1 ctrl=1a/01 sink=1b/01 en=1 flt=00 rt=00 ovp=1 ilim=4 fsw=11 cs=30 b0=2048 b1=2048 p=1 d=0",
            "SWEET WLED V761: ok=1 ctrl=1a/01 sink=1b/01 en=1 flt=00 rt=00 ovp=1 ilim=4 fsw=11 cs=30 b0=4095 b1=4095 p=7 d=0",
            "VERMEER DEBUG: K70DBG004 events=100 tx=1000 rx=1000 log=1000 dropped=0",
            f"SWEET LOOP ACK FASTBOOT token={TOKEN}",
        ]
        rep = verifier.verify_log_bytes(to_bytes(lines), modes=("v761-wled",))
        self.assertEqual(rep["verdict"], "PASS", rep["regressions"])
        m = rep["checks"]["wled_v761"]["metrics"]
        self.assertTrue(m["wled_registered"])
        self.assertEqual(m["sample_count"], 2)
        self.assertEqual(m["inv"], 0)
        self.assertEqual(m["oob"], 0)
        self.assertEqual(m["max_poll"], 7)
        self.assertEqual(m["last_sample"]["b0"], 4095)
        self.assertEqual(m["last_sample"]["b1"], 4095)

        for desc, bad_lines in (
            ("stopped", ["SWEET WLED V761: stopped=1 streak=3 inv=3 oob=0 d=3"]),
            ("err", ["SWEET WLED V761: ok=0 err=no_valid_wled d=1"]),
            ("bad_ctrl_ptype", ["SWEET WLED V761: ok=1 ctrl=ff/01 sink=1b/01 en=1 flt=00 rt=00 ovp=1 ilim=4 fsw=11 cs=30 b0=2048 b1=2048 p=1 d=0"]),
            ("bad_sink_psub", ["SWEET WLED V761: ok=1 ctrl=1a/01 sink=1b/00 en=1 flt=00 rt=00 ovp=1 ilim=4 fsw=11 cs=30 b0=2048 b1=2048 p=1 d=0"]),
            ("bad_ovp", ["SWEET WLED V761: ok=1 ctrl=1a/01 sink=1b/01 en=1 flt=00 rt=00 ovp=4 ilim=4 fsw=11 cs=30 b0=2048 b1=2048 p=1 d=0"]),
            ("bad_bright", ["SWEET WLED V761: ok=1 ctrl=1a/01 sink=1b/01 en=1 flt=00 rt=00 ovp=1 ilim=4 fsw=11 cs=30 b0=4096 b1=2048 p=1 d=0"]),
            ("malformed", ["SWEET WLED V761: garbage"]),
            (
                "non_monotonic",
                [
                    "SWEET WLED V761: ok=1 ctrl=1a/01 sink=1b/01 en=1 flt=00 rt=00 ovp=1 ilim=4 fsw=11 cs=30 b0=2048 b1=2048 p=2 d=0",
                    "SWEET WLED V761: ok=1 ctrl=1a/01 sink=1b/01 en=1 flt=00 rt=00 ovp=1 ilim=4 fsw=11 cs=30 b0=2048 b1=2048 p=2 d=0",
                ],
            ),
        ):
            with self.subTest(desc=desc):
                bad = make_golden_v740_lines()[:-1] + bad_lines + [make_golden_v740_lines()[-1]]
                self.assertEqual(
                    verifier.verify_log_bytes(to_bytes(bad), modes=("v761-wled",))["verdict"],
                    "FAIL",
                )

        byp = make_golden_v740_lines()[:-1] + [
            "boot-args: sweetwled=0",
            "SWEET WLED V761: bypassed=1 arg=sweetwled=0",
            make_golden_v740_lines()[-1],
        ]
        self.assertEqual(
            verifier.verify_log_bytes(to_bytes(byp), modes=("v761-wled",))["verdict"], "FAIL"
        )
        self.assertEqual(
            verifier.verify_log_bytes(
                to_bytes(byp), modes=("v761-wled",), allow_v761_wled_bypass=True
            )["verdict"],
            "PASS",
        )

    def test_98_v761_cli_modes_and_v761_shorthand(self) -> None:
        base = [
            (
                "SWEET PERIPH V740: dt_hap=1 hap=1 rgb=1 hall=1 tsens=1 cpufreq=1 pwr=1 rtc=1 vreg=1 pmicgpio=1 vadc=1 tempalarm=1 coincell=1 revid=1 bcl=1 typec=1 flash=1 batif=1 dcin=1 chgr=1 rradc=1 pon=1 pdphy=1 wled=1"
                if l.startswith("SWEET PERIPH V740:")
                else l
            )
            for l in make_golden_combined_lines()
        ]
        lines = base[:-1] + [
            "SWEET FB: display off",
            "SWEET FB BL SYNC: off=1 rc=0 duty=0 sleeps=1 wakes=0 faults=0",
            "SWEET FB: display on",
            "SWEET FB BL SYNC: off=0 rc=0 duty=1024 sleeps=1 wakes=1 faults=0",
            "SWEET HALL V741: lid=1 trans=1 poll_ok=4 cfg=0x00000003 io=0x00000000",
            "SWEET TSENS V742: ok=1 v=20/20 cpu=48.7 gpu=44.2 max=51.3 hw=2.3/2.3 poll=1 inv=0 oob=0",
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
            base[-1],
        ]
        with tempfile.TemporaryDirectory() as td:
            log_p = Path(td) / "v761.raw.log"
            log_p.write_bytes(to_bytes(lines))
            buf = io.StringIO()
            with redirect_stdout(buf):
                rc = verifier.main(["--log", str(log_p), "--v761"])
            self.assertEqual(rc, 0)
            p = json.loads(buf.getvalue())
            self.assertEqual(p["verdict"], "PASS")
            self.assertEqual(p["summary"]["total"], 31)
            self.assertTrue(p["checks"]["wled_v761"]["metrics"]["wled_registered"])


    def test_99_v762_lpg_nominal_states_and_faults(self) -> None:
        lines = [
            f"SWEET LOOP LIVE proto=1 token={TOKEN}",
            "SWEET PERIPH V740: dt_hap=1 hap=1 rgb=1 hall=1 tsens=1 cpufreq=1 pwr=1 rtc=1 vreg=1 pmicgpio=1 vadc=1 tempalarm=1 coincell=1 revid=1 bcl=1 typec=1 flash=1 batif=1 dcin=1 chgr=1 rradc=1 pon=1 pdphy=1 wled=1 lpg=1",
            "SWEET LPG V762: ok=1 id=05/02 en=0 src=7 c3=05/00/24/0 c4=05/00/24/0 c5=05/00/24/0 p=1 d=0",
            "SWEET LPG V762: ok=1 id=05/02 en=5 src=5 c3=05/00/a4/511 c4=05/65/22/0 c5=05/00/a4/384 p=7 d=0",
            "VERMEER DEBUG: K70DBG004 events=100 tx=1000 rx=1000 log=1000 dropped=0",
            f"SWEET LOOP ACK FASTBOOT token={TOKEN}",
        ]
        rep = verifier.verify_log_bytes(to_bytes(lines), modes=("v762-lpg",))
        self.assertEqual(rep["verdict"], "PASS", rep["regressions"])
        m = rep["checks"]["lpg_v762"]["metrics"]
        self.assertTrue(m["lpg_registered"])
        self.assertEqual(m["sample_count"], 2)
        self.assertEqual(m["inv"], 0)
        self.assertEqual(m["oob"], 0)
        self.assertEqual(m["max_poll"], 7)
        self.assertEqual(m["last_sample"]["c3_pwm"], 511)
        self.assertEqual(m["last_sample"]["c5_pwm"], 384)

        for desc, bad_lines in (
            ("stopped", ["SWEET LPG V762: stopped=1 streak=3 inv=3 oob=0 d=2"]),
            ("err", ["SWEET LPG V762: ok=0 err=no_valid_lpg d=1"]),
            ("bad_ptype", ["SWEET LPG V762: ok=1 id=ff/02 en=0 src=7 c3=05/00/24/0 c4=05/00/24/0 c5=05/00/24/0 p=1 d=0"]),
            ("bad_psub", ["SWEET LPG V762: ok=1 id=05/00 en=0 src=7 c3=05/00/24/0 c4=05/00/24/0 c5=05/00/24/0 p=1 d=0"]),
            ("bad_en", ["SWEET LPG V762: ok=1 id=05/02 en=8 src=7 c3=05/00/24/0 c4=05/00/24/0 c5=05/00/24/0 p=1 d=0"]),
            ("bad_pwm", ["SWEET LPG V762: ok=1 id=05/02 en=0 src=7 c3=05/00/24/512 c4=05/00/24/0 c5=05/00/24/0 p=1 d=0"]),
            ("malformed", ["SWEET LPG V762: garbage"]),
            (
                "non_monotonic",
                [
                    "SWEET LPG V762: ok=1 id=05/02 en=0 src=7 c3=05/00/24/0 c4=05/00/24/0 c5=05/00/24/0 p=2 d=0",
                    "SWEET LPG V762: ok=1 id=05/02 en=0 src=7 c3=05/00/24/0 c4=05/00/24/0 c5=05/00/24/0 p=2 d=0",
                ],
            ),
        ):
            with self.subTest(desc=desc):
                bad = make_golden_v740_lines()[:-1] + bad_lines + [make_golden_v740_lines()[-1]]
                self.assertEqual(
                    verifier.verify_log_bytes(to_bytes(bad), modes=("v762-lpg",))["verdict"],
                    "FAIL",
                )

        byp = make_golden_v740_lines()[:-1] + [
            "boot-args: sweetlpg=0",
            "SWEET LPG V762: bypassed=1 arg=sweetlpg=0",
            make_golden_v740_lines()[-1],
        ]
        self.assertEqual(
            verifier.verify_log_bytes(to_bytes(byp), modes=("v762-lpg",))["verdict"], "FAIL"
        )
        self.assertEqual(
            verifier.verify_log_bytes(
                to_bytes(byp), modes=("v762-lpg",), allow_v762_lpg_bypass=True
            )["verdict"],
            "PASS",
        )

    def test_100_v762_cli_modes_and_v762_shorthand(self) -> None:
        base = [
            (
                "SWEET PERIPH V740: dt_hap=1 hap=1 rgb=1 hall=1 tsens=1 cpufreq=1 pwr=1 rtc=1 vreg=1 pmicgpio=1 vadc=1 tempalarm=1 coincell=1 revid=1 bcl=1 typec=1 flash=1 batif=1 dcin=1 chgr=1 rradc=1 pon=1 pdphy=1 wled=1 lpg=1"
                if l.startswith("SWEET PERIPH V740:")
                else l
            )
            for l in make_golden_combined_lines()
        ]
        lines = base[:-1] + [
            "SWEET FB: display off",
            "SWEET FB BL SYNC: off=1 rc=0 duty=0 sleeps=1 wakes=0 faults=0",
            "SWEET FB: display on",
            "SWEET FB BL SYNC: off=0 rc=0 duty=1024 sleeps=1 wakes=1 faults=0",
            "SWEET HALL V741: lid=1 trans=1 poll_ok=4 cfg=0x00000003 io=0x00000000",
            "SWEET TSENS V742: ok=1 v=20/20 cpu=48.7 gpu=44.2 max=51.3 hw=2.3/2.3 poll=1 inv=0 oob=0",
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
            base[-1],
        ]
        with tempfile.TemporaryDirectory() as td:
            log_p = Path(td) / "v762.raw.log"
            log_p.write_bytes(to_bytes(lines))
            buf = io.StringIO()
            with redirect_stdout(buf):
                rc = verifier.main(["--log", str(log_p), "--v762"])
            self.assertEqual(rc, 0)
            p = json.loads(buf.getvalue())
            self.assertEqual(p["verdict"], "PASS")
            self.assertEqual(p["summary"]["total"], 32)
            self.assertTrue(p["checks"]["lpg_v762"]["metrics"]["lpg_registered"])


    def test_101_v763_qnovo_nominal_states_and_faults(self) -> None:
        lines = [
            f"SWEET LOOP LIVE proto=1 token={TOKEN}",
            "SWEET PERIPH V740: dt_hap=1 hap=1 rgb=1 hall=1 tsens=1 cpufreq=1 pwr=1 rtc=1 vreg=1 pmicgpio=1 vadc=1 tempalarm=1 coincell=1 revid=1 bcl=1 typec=1 flash=1 batif=1 dcin=1 chgr=1 rradc=1 pon=1 pdphy=1 wled=1 lpg=1 qnovo=1",
            "SWEET QNOVO V763: ok=1 id=26/01 rev=1.0 en=0 pt=00 ptt=0 err=00/00 rt=00 pe=00/00 p=1 d=0",
            "SWEET QNOVO V763: ok=1 id=26/01 rev=1.2 en=1 pt=05 ptt=42 err=01/12 rt=01 pe=3a/07 p=7 d=0",
            "VERMEER DEBUG: K70DBG004 events=100 tx=1000 rx=1000 log=1000 dropped=0",
            f"SWEET LOOP ACK FASTBOOT token={TOKEN}",
        ]
        rep = verifier.verify_log_bytes(to_bytes(lines), modes=("v763-qnovo",))
        self.assertEqual(rep["verdict"], "PASS", rep["regressions"])
        m = rep["checks"]["qnovo_v763"]["metrics"]
        self.assertTrue(m["qnovo_registered"])
        self.assertEqual(m["sample_count"], 2)
        self.assertEqual(m["inv"], 0)
        self.assertEqual(m["oob"], 0)
        self.assertEqual(m["max_poll"], 7)
        self.assertEqual(m["last_sample"]["rev"], "1.2")
        self.assertEqual(m["last_sample"]["en"], 1)
        self.assertEqual(m["last_sample"]["ptt"], 42)

        for desc, bad_lines in (
            ("stopped", ["SWEET QNOVO V763: stopped=1 streak=3 inv=3 oob=0 d=2"]),
            ("err", ["SWEET QNOVO V763: ok=0 err=no_valid_qnovo d=1"]),
            ("bad_ptype", ["SWEET QNOVO V763: ok=1 id=ff/01 rev=1.0 en=0 pt=00 ptt=0 err=00/00 rt=00 pe=00/00 p=1 d=0"]),
            ("bad_psub", ["SWEET QNOVO V763: ok=1 id=26/00 rev=1.0 en=0 pt=00 ptt=0 err=00/00 rt=00 pe=00/00 p=1 d=0"]),
            ("bad_en", ["SWEET QNOVO V763: ok=1 id=26/01 rev=1.0 en=2 pt=00 ptt=0 err=00/00 rt=00 pe=00/00 p=1 d=0"]),
            ("bad_ptt", ["SWEET QNOVO V763: ok=1 id=26/01 rev=1.0 en=0 pt=00 ptt=256 err=00/00 rt=00 pe=00/00 p=1 d=0"]),
            ("bad_rev", ["SWEET QNOVO V763: ok=1 id=26/01 rev=256.0 en=0 pt=00 ptt=0 err=00/00 rt=00 pe=00/00 p=1 d=0"]),
            ("malformed", ["SWEET QNOVO V763: garbage"]),
            (
                "non_monotonic",
                [
                    "SWEET QNOVO V763: ok=1 id=26/01 rev=1.0 en=0 pt=00 ptt=0 err=00/00 rt=00 pe=00/00 p=2 d=0",
                    "SWEET QNOVO V763: ok=1 id=26/01 rev=1.0 en=0 pt=00 ptt=0 err=00/00 rt=00 pe=00/00 p=2 d=0",
                ],
            ),
        ):
            with self.subTest(desc=desc):
                bad = make_golden_v740_lines()[:-1] + bad_lines + [make_golden_v740_lines()[-1]]
                self.assertEqual(
                    verifier.verify_log_bytes(to_bytes(bad), modes=("v763-qnovo",))["verdict"],
                    "FAIL",
                )

        byp = make_golden_v740_lines()[:-1] + [
            "boot-args: sweetqnovo=0",
            "SWEET QNOVO V763: bypassed=1 arg=sweetqnovo=0",
            make_golden_v740_lines()[-1],
        ]
        self.assertEqual(
            verifier.verify_log_bytes(to_bytes(byp), modes=("v763-qnovo",))["verdict"], "FAIL"
        )
        self.assertEqual(
            verifier.verify_log_bytes(
                to_bytes(byp), modes=("v763-qnovo",), allow_v763_qnovo_bypass=True
            )["verdict"],
            "PASS",
        )

    def test_102_v763_cli_modes_and_v763_shorthand(self) -> None:
        base = [
            (
                "SWEET PERIPH V740: dt_hap=1 hap=1 rgb=1 hall=1 tsens=1 cpufreq=1 pwr=1 rtc=1 vreg=1 pmicgpio=1 vadc=1 tempalarm=1 coincell=1 revid=1 bcl=1 typec=1 flash=1 batif=1 dcin=1 chgr=1 rradc=1 pon=1 pdphy=1 wled=1 lpg=1 qnovo=1"
                if l.startswith("SWEET PERIPH V740:")
                else l
            )
            for l in make_golden_combined_lines()
        ]
        lines = base[:-1] + [
            "SWEET FB: display off",
            "SWEET FB BL SYNC: off=1 rc=0 duty=0 sleeps=1 wakes=0 faults=0",
            "SWEET FB: display on",
            "SWEET FB BL SYNC: off=0 rc=0 duty=1024 sleeps=1 wakes=1 faults=0",
            "SWEET HALL V741: lid=1 trans=1 poll_ok=4 cfg=0x00000003 io=0x00000000",
            "SWEET TSENS V742: ok=1 v=20/20 cpu=48.7 gpu=44.2 max=51.3 hw=2.3/2.3 poll=1 inv=0 oob=0",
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
            base[-1],
        ]
        with tempfile.TemporaryDirectory() as td:
            log_p = Path(td) / "v763.raw.log"
            log_p.write_bytes(to_bytes(lines))
            buf = io.StringIO()
            with redirect_stdout(buf):
                rc = verifier.main(["--log", str(log_p), "--v763"])
            self.assertEqual(rc, 0)
            p = json.loads(buf.getvalue())
            self.assertEqual(p["verdict"], "PASS")
            self.assertEqual(p["summary"]["total"], 33)
            self.assertTrue(p["checks"]["qnovo_v763"]["metrics"]["qnovo_registered"])

    def test_103_v764_misc_nominal_states_and_faults(self) -> None:
        lines = [
            f"SWEET LOOP LIVE proto=1 token={TOKEN}",
            "SWEET PERIPH V740: dt_hap=1 hap=1 rgb=1 hall=1 tsens=1 cpufreq=1 pwr=1 rtc=1 vreg=1 pmicgpio=1 vadc=1 tempalarm=1 coincell=1 revid=1 bcl=1 typec=1 flash=1 batif=1 dcin=1 chgr=1 rradc=1 pon=1 pdphy=1 wled=1 lpg=1 qnovo=1 misc=1",
            "SWEET MISC V764: ok=1 id=0a/09 dig=2.1 ana=1.0 rt=00 p=1 d=0",
            "SWEET MISC V764: ok=1 id=0a/09 dig=2.1 ana=1.0 rt=05 p=7 d=0",
            "VERMEER DEBUG: K70DBG004 events=100 tx=1000 rx=1000 log=1000 dropped=0",
            f"SWEET LOOP ACK FASTBOOT token={TOKEN}",
        ]
        rep = verifier.verify_log_bytes(to_bytes(lines), modes=("v764-misc",))
        self.assertEqual(rep["verdict"], "PASS", rep["regressions"])
        m = rep["checks"]["misc_v764"]["metrics"]
        self.assertTrue(m["misc_registered"])
        self.assertEqual(m["sample_count"], 2)
        self.assertEqual(m["inv"], 0)
        self.assertEqual(m["oob"], 0)
        self.assertEqual(m["max_poll"], 7)
        self.assertEqual(m["last_sample"]["rt"], "05")

        for desc, bad_lines in (
            ("stopped", ["SWEET MISC V764: stopped=1 streak=3 inv=3 oob=0 d=2"]),
            ("err", ["SWEET MISC V764: ok=0 err=no_valid_misc d=1"]),
            ("bad_ptype", ["SWEET MISC V764: ok=1 id=ff/09 dig=2.1 ana=1.0 rt=00 p=1 d=0"]),
            ("bad_psub", ["SWEET MISC V764: ok=1 id=0a/00 dig=2.1 ana=1.0 rt=00 p=1 d=0"]),
            ("bad_dig", ["SWEET MISC V764: ok=1 id=0a/09 dig=256.1 ana=1.0 rt=00 p=1 d=0"]),
            ("bad_ana", ["SWEET MISC V764: ok=1 id=0a/09 dig=2.1 ana=1.256 rt=00 p=1 d=0"]),
            ("malformed", ["SWEET MISC V764: garbage"]),
            (
                "non_monotonic",
                [
                    "SWEET MISC V764: ok=1 id=0a/09 dig=2.1 ana=1.0 rt=00 p=2 d=0",
                    "SWEET MISC V764: ok=1 id=0a/09 dig=2.1 ana=1.0 rt=00 p=2 d=0",
                ],
            ),
        ):
            with self.subTest(desc=desc):
                bad = make_golden_v740_lines()[:-1] + bad_lines + [make_golden_v740_lines()[-1]]
                self.assertEqual(
                    verifier.verify_log_bytes(to_bytes(bad), modes=("v764-misc",))["verdict"],
                    "FAIL",
                )

        byp = make_golden_v740_lines()[:-1] + [
            "boot-args: sweetmisc=0",
            "SWEET MISC V764: bypassed=1 arg=sweetmisc=0",
            make_golden_v740_lines()[-1],
        ]
        self.assertEqual(
            verifier.verify_log_bytes(to_bytes(byp), modes=("v764-misc",))["verdict"], "FAIL"
        )
        self.assertEqual(
            verifier.verify_log_bytes(
                to_bytes(byp), modes=("v764-misc",), allow_v764_misc_bypass=True
            )["verdict"],
            "PASS",
        )

    def test_104_v764_cli_modes_and_v764_shorthand(self) -> None:
        base = [
            (
                "SWEET PERIPH V740: dt_hap=1 hap=1 rgb=1 hall=1 tsens=1 cpufreq=1 pwr=1 rtc=1 vreg=1 pmicgpio=1 vadc=1 tempalarm=1 coincell=1 revid=1 bcl=1 typec=1 flash=1 batif=1 dcin=1 chgr=1 rradc=1 pon=1 pdphy=1 wled=1 lpg=1 qnovo=1 misc=1"
                if l.startswith("SWEET PERIPH V740:")
                else l
            )
            for l in make_golden_combined_lines()
        ]
        lines = base[:-1] + [
            "SWEET FB: display off",
            "SWEET FB BL SYNC: off=1 rc=0 duty=0 sleeps=1 wakes=0 faults=0",
            "SWEET FB: display on",
            "SWEET FB BL SYNC: off=0 rc=0 duty=1024 sleeps=1 wakes=1 faults=0",
            "SWEET HALL V741: lid=1 trans=1 poll_ok=4 cfg=0x00000003 io=0x00000000",
            "SWEET TSENS V742: ok=1 v=20/20 cpu=48.7 gpu=44.2 max=51.3 hw=2.3/2.3 poll=1 inv=0 oob=0",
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
            base[-1],
        ]
        with tempfile.TemporaryDirectory() as td:
            log_p = Path(td) / "v764.raw.log"
            log_p.write_bytes(to_bytes(lines))
            buf = io.StringIO()
            with redirect_stdout(buf):
                rc = verifier.main(["--log", str(log_p), "--v764"])
            self.assertEqual(rc, 0)
            p = json.loads(buf.getvalue())
            self.assertEqual(p["verdict"], "PASS")
            self.assertEqual(p["summary"]["total"], 34)
            self.assertTrue(p["checks"]["misc_v764"]["metrics"]["misc_registered"])


    def test_105_v765_pmipon_nominal_states_and_faults(self) -> None:
        lines = [
            f"SWEET LOOP LIVE proto=1 token={TOKEN}",
            "SWEET PERIPH V740: dt_hap=1 hap=1 rgb=1 hall=1 tsens=1 cpufreq=1 pwr=1 rtc=1 vreg=1 pmicgpio=1 vadc=1 tempalarm=1 coincell=1 revid=1 bcl=1 typec=1 flash=1 batif=1 dcin=1 chgr=1 rradc=1 pon=1 pdphy=1 wled=1 lpg=1 qnovo=1 misc=1 pmipon=1",
            "SWEET PMIPON V765: ok=1 id=01/05 g=2 pon=01 warm=00 poff=08 off=04 flt=00/00 s3=01 rt=02 p=1 d=0",
            "SWEET PMIPON V765: ok=1 id=01/05 g=2 pon=01 warm=00 poff=08 off=04 flt=00/00 s3=01 rt=06 p=7 d=0",
            "VERMEER DEBUG: K70DBG004 events=100 tx=1000 rx=1000 log=1000 dropped=0",
            f"SWEET LOOP ACK FASTBOOT token={TOKEN}",
        ]
        rep = verifier.verify_log_bytes(to_bytes(lines), modes=("v765-pmipon",))
        self.assertEqual(rep["verdict"], "PASS", rep["regressions"])
        m = rep["checks"]["pmipon_v765"]["metrics"]
        self.assertTrue(m["pmipon_registered"])
        self.assertEqual(m["sample_count"], 2)
        self.assertEqual(m["inv"], 0)
        self.assertEqual(m["oob"], 0)
        self.assertEqual(m["max_poll"], 7)
        self.assertEqual(m["last_sample"]["rt"], "06")
        self.assertEqual(m["last_sample"]["gen"], 2)

        for desc, bad_lines in (
            ("stopped", ["SWEET PMIPON V765: stopped=1 streak=3 inv=3 oob=0 d=2"]),
            ("err", ["SWEET PMIPON V765: ok=0 err=no_valid_pmipon d=1"]),
            ("bad_ptype", ["SWEET PMIPON V765: ok=1 id=ff/05 g=2 pon=01 warm=00 poff=08 off=04 flt=00/00 s3=01 rt=02 p=1 d=0"]),
            ("bad_psub", ["SWEET PMIPON V765: ok=1 id=01/00 g=2 pon=01 warm=00 poff=08 off=04 flt=00/00 s3=01 rt=02 p=1 d=0"]),
            ("bad_gen", ["SWEET PMIPON V765: ok=1 id=01/05 g=3 pon=01 warm=00 poff=08 off=04 flt=00/00 s3=01 rt=02 p=1 d=0"]),
            ("malformed", ["SWEET PMIPON V765: garbage"]),
            (
                "non_monotonic",
                [
                    "SWEET PMIPON V765: ok=1 id=01/05 g=2 pon=01 warm=00 poff=08 off=04 flt=00/00 s3=01 rt=02 p=2 d=0",
                    "SWEET PMIPON V765: ok=1 id=01/05 g=2 pon=01 warm=00 poff=08 off=04 flt=00/00 s3=01 rt=02 p=2 d=0",
                ],
            ),
        ):
            with self.subTest(desc=desc):
                bad = make_golden_v740_lines()[:-1] + bad_lines + [make_golden_v740_lines()[-1]]
                self.assertEqual(
                    verifier.verify_log_bytes(to_bytes(bad), modes=("v765-pmipon",))["verdict"],
                    "FAIL",
                )

        byp = make_golden_v740_lines()[:-1] + [
            "boot-args: sweetpmipon=0",
            "SWEET PMIPON V765: bypassed=1 arg=sweetpmipon=0",
            make_golden_v740_lines()[-1],
        ]
        self.assertEqual(
            verifier.verify_log_bytes(to_bytes(byp), modes=("v765-pmipon",))["verdict"], "FAIL"
        )
        self.assertEqual(
            verifier.verify_log_bytes(
                to_bytes(byp), modes=("v765-pmipon",), allow_v765_pmipon_bypass=True
            )["verdict"],
            "PASS",
        )

    def test_106_v765_cli_modes_and_v765_shorthand(self) -> None:
        base = [
            (
                "SWEET PERIPH V740: dt_hap=1 hap=1 rgb=1 hall=1 tsens=1 cpufreq=1 pwr=1 rtc=1 vreg=1 pmicgpio=1 vadc=1 tempalarm=1 coincell=1 revid=1 bcl=1 typec=1 flash=1 batif=1 dcin=1 chgr=1 rradc=1 pon=1 pdphy=1 wled=1 lpg=1 qnovo=1 misc=1 pmipon=1"
                if l.startswith("SWEET PERIPH V740:")
                else l
            )
            for l in make_golden_combined_lines()
        ]
        lines = base[:-1] + [
            "SWEET FB: display off",
            "SWEET FB BL SYNC: off=1 rc=0 duty=0 sleeps=1 wakes=0 faults=0",
            "SWEET FB: display on",
            "SWEET FB BL SYNC: off=0 rc=0 duty=1024 sleeps=1 wakes=1 faults=0",
            "SWEET HALL V741: lid=1 trans=1 poll_ok=4 cfg=0x00000003 io=0x00000000",
            "SWEET TSENS V742: ok=1 v=20/20 cpu=48.7 gpu=44.2 max=51.3 hw=2.3/2.3 poll=1 inv=0 oob=0",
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
            base[-1],
        ]
        with tempfile.TemporaryDirectory() as td:
            log_p = Path(td) / "v765.raw.log"
            log_p.write_bytes(to_bytes(lines))
            buf = io.StringIO()
            with redirect_stdout(buf):
                rc = verifier.main(["--log", str(log_p), "--v765"])
            self.assertEqual(rc, 0)
            p = json.loads(buf.getvalue())
            self.assertEqual(p["verdict"], "PASS")
            self.assertEqual(p["summary"]["total"], 35)
            self.assertTrue(p["checks"]["pmipon_v765"]["metrics"]["pmipon_registered"])


    def test_107_v766_smbmisc_nominal_states_and_faults(self) -> None:
        lines = [
            f"SWEET LOOP LIVE proto=1 token={TOKEN}",
            "SWEET PERIPH V740: dt_hap=1 hap=1 rgb=1 hall=1 tsens=1 cpufreq=1 pwr=1 rtc=1 vreg=1 pmicgpio=1 vadc=1 tempalarm=1 coincell=1 revid=1 bcl=1 typec=1 flash=1 batif=1 dcin=1 chgr=1 rradc=1 pon=1 pdphy=1 wled=1 lpg=1 qnovo=1 misc=1 pmipon=1 smbmisc=1",
            "SWEET SMBMISC V766: ok=1 id=26/07 tr=04 icl=3c/3c/00 aicl=01 pp=91 wd=00 rt=00 p=1 d=0",
            "SWEET SMBMISC V766: ok=1 id=26/07 tr=04 icl=3c/3c/00 aicl=01 pp=91 wd=00 rt=02 p=4 d=0",
            "SWEET SMBMISC V766: ok=1 id=02/65 tr=02 icl=0f/00/00 aicl=41 pp=95 wd=01 rt=a8 p=7 d=0",
            "VERMEER DEBUG: K70DBG004 events=100 tx=1000 rx=1000 log=1000 dropped=0",
            f"SWEET LOOP ACK FASTBOOT token={TOKEN}",
        ]
        rep = verifier.verify_log_bytes(to_bytes(lines), modes=("v766-smbmisc",))
        self.assertEqual(rep["verdict"], "PASS", rep["regressions"])
        m = rep["checks"]["smbmisc_v766"]["metrics"]
        self.assertTrue(m["smbmisc_registered"])
        self.assertEqual(m["sample_count"], 3)
        self.assertEqual(m["inv"], 0)
        self.assertEqual(m["oob"], 0)
        self.assertEqual(m["max_poll"], 7)
        self.assertEqual(m["last_sample"]["ptype"], "02")
        self.assertEqual(m["last_sample"]["psub"], "65")
        self.assertEqual(m["last_sample"]["pp"], "95")
        self.assertEqual(m["last_sample"]["rt"], "a8")

        for desc, bad_lines in (
            ("stopped", ["SWEET SMBMISC V766: stopped=1 streak=3 inv=3 oob=0 d=2"]),
            ("err", ["SWEET SMBMISC V766: ok=0 err=no_valid_smbmisc d=1"]),
            ("bad_ptype", ["SWEET SMBMISC V766: ok=1 id=ff/07 tr=04 icl=3c/3c/00 aicl=01 pp=91 wd=00 rt=00 p=1 d=0"]),
            ("bad_psub", ["SWEET SMBMISC V766: ok=1 id=26/00 tr=04 icl=3c/3c/00 aicl=01 pp=91 wd=00 rt=00 p=1 d=0"]),
            ("malformed", ["SWEET SMBMISC V766: garbage"]),
            (
                "non_monotonic",
                [
                    "SWEET SMBMISC V766: ok=1 id=26/07 tr=04 icl=3c/3c/00 aicl=01 pp=91 wd=00 rt=00 p=2 d=0",
                    "SWEET SMBMISC V766: ok=1 id=26/07 tr=04 icl=3c/3c/00 aicl=01 pp=91 wd=00 rt=00 p=2 d=0",
                ],
            ),
        ):
            with self.subTest(desc=desc):
                bad = make_golden_v740_lines()[:-1] + bad_lines + [make_golden_v740_lines()[-1]]
                self.assertEqual(
                    verifier.verify_log_bytes(to_bytes(bad), modes=("v766-smbmisc",))["verdict"],
                    "FAIL",
                )

        byp = make_golden_v740_lines()[:-1] + [
            "boot-args: sweetsmbmisc=0",
            "SWEET SMBMISC V766: bypassed=1 arg=sweetsmbmisc=0",
            make_golden_v740_lines()[-1],
        ]
        self.assertEqual(
            verifier.verify_log_bytes(to_bytes(byp), modes=("v766-smbmisc",))["verdict"], "FAIL"
        )
        self.assertEqual(
            verifier.verify_log_bytes(
                to_bytes(byp), modes=("v766-smbmisc",), allow_v766_smbmisc_bypass=True
            )["verdict"],
            "PASS",
        )

    def test_108_v766_cli_modes_and_v766_shorthand(self) -> None:
        base = [
            (
                "SWEET PERIPH V740: dt_hap=1 hap=1 rgb=1 hall=1 tsens=1 cpufreq=1 pwr=1 rtc=1 vreg=1 pmicgpio=1 vadc=1 tempalarm=1 coincell=1 revid=1 bcl=1 typec=1 flash=1 batif=1 dcin=1 chgr=1 rradc=1 pon=1 pdphy=1 wled=1 lpg=1 qnovo=1 misc=1 pmipon=1 smbmisc=1"
                if l.startswith("SWEET PERIPH V740:")
                else l
            )
            for l in make_golden_combined_lines()
        ]
        lines = base[:-1] + [
            "SWEET FB: display off",
            "SWEET FB BL SYNC: off=1 rc=0 duty=0 sleeps=1 wakes=0 faults=0",
            "SWEET FB: display on",
            "SWEET FB BL SYNC: off=0 rc=0 duty=1024 sleeps=1 wakes=1 faults=0",
            "SWEET HALL V741: lid=1 trans=1 poll_ok=4 cfg=0x00000003 io=0x00000000",
            "SWEET TSENS V742: ok=1 v=20/20 cpu=48.7 gpu=44.2 max=51.3 hw=2.3/2.3 poll=1 inv=0 oob=0",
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
            base[-1],
        ]
        with tempfile.TemporaryDirectory() as td:
            log_p = Path(td) / "v766.raw.log"
            log_p.write_bytes(to_bytes(lines))
            buf = io.StringIO()
            with redirect_stdout(buf):
                rc = verifier.main(["--log", str(log_p), "--v766"])
            self.assertEqual(rc, 0)
            p = json.loads(buf.getvalue())
            self.assertEqual(p["verdict"], "PASS")
            self.assertEqual(p["summary"]["total"], 36)
            self.assertTrue(p["checks"]["smbmisc_v766"]["metrics"]["smbmisc_registered"])


    def test_109_v767_otg_nominal_states_and_faults(self) -> None:
        lines = [
            f"SWEET LOOP LIVE proto=1 token={TOKEN}",
            "SWEET PERIPH V740: dt_hap=1 hap=1 rgb=1 hall=1 tsens=1 cpufreq=1 pwr=1 rtc=1 vreg=1 pmicgpio=1 vadc=1 tempalarm=1 coincell=1 revid=1 bcl=1 typec=1 flash=1 batif=1 dcin=1 chgr=1 rradc=1 pon=1 pdphy=1 wled=1 lpg=1 qnovo=1 misc=1 pmipon=1 smbmisc=1 otg=1",
            "SWEET OTG V767: ok=1 id=26/02 rid=40/10/04 st=08 rt=00 p=1 d=0",
            "SWEET OTG V767: ok=1 id=12/04 rid=40/10/04 st=09 rt=02 p=4 d=0",
            "VERMEER DEBUG: K70DBG004 events=100 tx=1000 rx=1000 log=1000 dropped=0",
            f"SWEET LOOP ACK FASTBOOT token={TOKEN}",
        ]
        rep = verifier.verify_log_bytes(to_bytes(lines), modes=("v767-otg",))
        self.assertEqual(rep["verdict"], "PASS", rep["regressions"])
        m = rep["checks"]["otg_v767"]["metrics"]
        self.assertTrue(m["otg_registered"])
        self.assertEqual(m["sample_count"], 2)
        self.assertEqual(m["inv"], 0)
        self.assertEqual(m["oob"], 0)
        self.assertEqual(m["max_poll"], 4)
        self.assertEqual(m["last_sample"]["ptype"], "12")
        self.assertEqual(m["last_sample"]["st"], "09")
        self.assertEqual(m["last_sample"]["rt"], "02")

        for desc, bad_lines in (
            ("stopped", ["SWEET OTG V767: stopped=1 streak=3 inv=3 oob=0 d=2"]),
            ("err", ["SWEET OTG V767: ok=0 err=no_valid_otg d=1"]),
            ("bad_ptype_ff", ["SWEET OTG V767: ok=1 id=ff/02 rid=40/10/04 st=08 rt=00 p=1 d=0"]),
            ("bad_ptype_00", ["SWEET OTG V767: ok=1 id=00/02 rid=40/10/04 st=08 rt=00 p=1 d=0"]),
            ("bad_psub_00", ["SWEET OTG V767: ok=1 id=26/00 rid=40/10/04 st=08 rt=00 p=1 d=0"]),
            ("malformed", ["SWEET OTG V767: garbage"]),
            (
                "non_monotonic",
                [
                    "SWEET OTG V767: ok=1 id=26/02 rid=40/10/04 st=08 rt=00 p=2 d=0",
                    "SWEET OTG V767: ok=1 id=26/02 rid=40/10/04 st=08 rt=00 p=2 d=0",
                ],
            ),
        ):
            with self.subTest(desc=desc):
                bad = make_golden_v740_lines()[:-1] + bad_lines + [make_golden_v740_lines()[-1]]
                self.assertEqual(
                    verifier.verify_log_bytes(to_bytes(bad), modes=("v767-otg",))["verdict"],
                    "FAIL",
                )

        byp = make_golden_v740_lines()[:-1] + [
            "boot-args: sweetotg=0",
            "SWEET OTG V767: bypassed=1 arg=sweetotg=0",
            make_golden_v740_lines()[-1],
        ]
        self.assertEqual(
            verifier.verify_log_bytes(to_bytes(byp), modes=("v767-otg",))["verdict"], "FAIL"
        )
        self.assertEqual(
            verifier.verify_log_bytes(
                to_bytes(byp), modes=("v767-otg",), allow_v767_otg_bypass=True
            )["verdict"],
            "PASS",
        )

    def test_110_v767_cli_modes_and_v767_shorthand(self) -> None:
        base = [
            (
                "SWEET PERIPH V740: dt_hap=1 hap=1 rgb=1 hall=1 tsens=1 cpufreq=1 pwr=1 rtc=1 vreg=1 pmicgpio=1 vadc=1 tempalarm=1 coincell=1 revid=1 bcl=1 typec=1 flash=1 batif=1 dcin=1 chgr=1 rradc=1 pon=1 pdphy=1 wled=1 lpg=1 qnovo=1 misc=1 pmipon=1 smbmisc=1 otg=1"
                if l.startswith("SWEET PERIPH V740:")
                else l
            )
            for l in make_golden_combined_lines()
        ]
        lines = base[:-1] + [
            "SWEET FB: display off",
            "SWEET FB BL SYNC: off=1 rc=0 duty=0 sleeps=1 wakes=0 faults=0",
            "SWEET FB: display on",
            "SWEET FB BL SYNC: off=0 rc=0 duty=1024 sleeps=1 wakes=1 faults=0",
            "SWEET HALL V741: lid=1 trans=1 poll_ok=4 cfg=0x00000003 io=0x00000000",
            "SWEET TSENS V742: ok=1 v=20/20 cpu=48.7 gpu=44.2 max=51.3 hw=2.3/2.3 poll=1 inv=0 oob=0",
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
            base[-1],
        ]
        with tempfile.TemporaryDirectory() as td:
            log_p = Path(td) / "v767.raw.log"
            log_p.write_bytes(to_bytes(lines))
            buf = io.StringIO()
            with redirect_stdout(buf):
                rc = verifier.main(["--log", str(log_p), "--v767"])
            self.assertEqual(rc, 0)
            p = json.loads(buf.getvalue())
            self.assertEqual(p["verdict"], "PASS", p["regressions"])
            self.assertEqual(p["summary"]["total"], 37)
            self.assertTrue(p["checks"]["otg_v767"]["metrics"]["otg_registered"])


    def test_111_v768_pm8005gpio_nominal_states_and_faults(self) -> None:
        lines = [
            f"SWEET LOOP LIVE proto=1 token={TOKEN}",
            "SWEET PERIPH V740: dt_hap=1 hap=1 rgb=1 hall=1 tsens=1 cpufreq=1 pwr=1 rtc=1 vreg=1 pmicgpio=1 vadc=1 tempalarm=1 coincell=1 revid=1 bcl=1 typec=1 flash=1 batif=1 dcin=1 chgr=1 rradc=1 pon=1 pdphy=1 wled=1 lpg=1 qnovo=1 misc=1 pmipon=1 smbmisc=1 otg=1 pm8005gpio=1",
            "SWEET PM8005GPIO V768: ok=1 id=10/10 g1=01/10/01/05/00/01 g2=00/00/00/05/00/00 p=1 d=0",
            "SWEET PM8005GPIO V768: ok=1 id=10/0d g1=01/10/01/05/00/01 g2=00/00/00/05/80/00 p=4 d=0",
            "VERMEER DEBUG: K70DBG004 events=100 tx=1000 rx=1000 log=1000 dropped=0",
            f"SWEET LOOP ACK FASTBOOT token={TOKEN}",
        ]
        rep = verifier.verify_log_bytes(to_bytes(lines), modes=("v768-pm8005gpio",))
        self.assertEqual(rep["verdict"], "PASS", rep["regressions"])
        m = rep["checks"]["pm8005gpio_v768"]["metrics"]
        self.assertTrue(m["pm8005gpio_registered"])
        self.assertEqual(m["sample_count"], 2)
        self.assertEqual(m["inv"], 0)
        self.assertEqual(m["oob"], 0)
        self.assertEqual(m["max_poll"], 4)
        self.assertEqual(m["last_sample"]["ptype"], "10")
        self.assertEqual(m["last_sample"]["psub"], "0d")
        self.assertEqual(m["last_sample"]["g2"], "00/00/00/05/80/00")

        for desc, bad_lines in (
            ("stopped", ["SWEET PM8005GPIO V768: stopped=1 streak=3 inv=3 oob=0 d=9"]),
            ("err", ["SWEET PM8005GPIO V768: ok=0 err=no_valid_pm8005gpio d=2"]),
            ("bad_ptype_ff", ["SWEET PM8005GPIO V768: ok=1 id=ff/10 g1=01/10/01/05/00/01 g2=00/00/00/05/00/00 p=1 d=0"]),
            ("bad_ptype_00", ["SWEET PM8005GPIO V768: ok=1 id=00/10 g1=01/10/01/05/00/01 g2=00/00/00/05/00/00 p=1 d=0"]),
            ("bad_psub_00", ["SWEET PM8005GPIO V768: ok=1 id=10/00 g1=01/10/01/05/00/01 g2=00/00/00/05/00/00 p=1 d=0"]),
            ("malformed", ["SWEET PM8005GPIO V768: garbage"]),
            (
                "non_monotonic",
                [
                    "SWEET PM8005GPIO V768: ok=1 id=10/10 g1=01/10/01/05/00/01 g2=00/00/00/05/00/00 p=2 d=0",
                    "SWEET PM8005GPIO V768: ok=1 id=10/10 g1=01/10/01/05/00/01 g2=00/00/00/05/00/00 p=2 d=0",
                ],
            ),
        ):
            with self.subTest(desc=desc):
                bad = make_golden_v740_lines()[:-1] + bad_lines + [make_golden_v740_lines()[-1]]
                self.assertEqual(
                    verifier.verify_log_bytes(to_bytes(bad), modes=("v768-pm8005gpio",))["verdict"],
                    "FAIL",
                )

        byp = make_golden_v740_lines()[:-1] + [
            "boot-args: sweetpm8005gpio=0",
            "SWEET PM8005GPIO V768: bypassed=1 arg=sweetpm8005gpio=0",
            make_golden_v740_lines()[-1],
        ]
        self.assertEqual(
            verifier.verify_log_bytes(to_bytes(byp), modes=("v768-pm8005gpio",))["verdict"], "FAIL"
        )
        self.assertEqual(
            verifier.verify_log_bytes(
                to_bytes(byp), modes=("v768-pm8005gpio",), allow_v768_pm8005gpio_bypass=True
            )["verdict"],
            "PASS",
        )

    def test_112_v768_cli_modes_and_v768_shorthand(self) -> None:
        base = [
            (
                "SWEET PERIPH V740: dt_hap=1 hap=1 rgb=1 hall=1 tsens=1 cpufreq=1 pwr=1 rtc=1 vreg=1 pmicgpio=1 vadc=1 tempalarm=1 coincell=1 revid=1 bcl=1 typec=1 flash=1 batif=1 dcin=1 chgr=1 rradc=1 pon=1 pdphy=1 wled=1 lpg=1 qnovo=1 misc=1 pmipon=1 smbmisc=1 otg=1 pm8005gpio=1"
                if l.startswith("SWEET PERIPH V740:")
                else l
            )
            for l in make_golden_combined_lines()
        ]
        lines = base[:-1] + [
            "SWEET FB: display off",
            "SWEET FB BL SYNC: off=1 rc=0 duty=0 sleeps=1 wakes=0 faults=0",
            "SWEET FB: display on",
            "SWEET FB BL SYNC: off=0 rc=0 duty=1024 sleeps=1 wakes=1 faults=0",
            "SWEET HALL V741: lid=1 trans=1 poll_ok=4 cfg=0x00000003 io=0x00000000",
            "SWEET TSENS V742: ok=1 v=20/20 cpu=48.7 gpu=44.2 max=51.3 hw=2.3/2.3 poll=1 inv=0 oob=0",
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
            base[-1],
        ]
        with tempfile.TemporaryDirectory() as td:
            log_p = Path(td) / "v768.raw.log"
            log_p.write_bytes(to_bytes(lines))
            buf = io.StringIO()
            with redirect_stdout(buf):
                rc = verifier.main(["--log", str(log_p), "--v768"])
            self.assertEqual(rc, 0)
            p = json.loads(buf.getvalue())
            self.assertEqual(p["verdict"], "PASS", p["regressions"])
            self.assertEqual(p["summary"]["total"], 38)
            self.assertTrue(p["checks"]["pm8005gpio_v768"]["metrics"]["pm8005gpio_registered"])


    def test_113_v769_adctm_nominal_states_and_faults(self) -> None:
        lines = [
            f"SWEET LOOP LIVE proto=1 token={TOKEN}",
            "SWEET PERIPH V740: dt_hap=1 hap=1 rgb=1 hall=1 tsens=1 cpufreq=1 pwr=1 rtc=1 vreg=1 pmicgpio=1 vadc=1 tempalarm=1 coincell=1 revid=1 bcl=1 typec=1 flash=1 batif=1 dcin=1 chgr=1 rradc=1 pon=1 pdphy=1 wled=1 lpg=1 qnovo=1 misc=1 pmipon=1 smbmisc=1 otg=1",
            "SWEET PERIPH V740B: pm8005gpio=1 adctm=1",
            "SWEET ADCTM V769: ok=1 id=08/10 st=01/00/00 btm=8 cfg=01/00/03/a4 en=80 rt=00 p=1 d=0",
            "SWEET ADCTM V769: ok=1 id=08/22 st=01/00/04 btm=8 cfg=01/00/03/a4 en=80 rt=00 p=4 d=0",
            "VERMEER DEBUG: K70DBG004 events=100 tx=1000 rx=1000 log=1000 dropped=0",
            f"SWEET LOOP ACK FASTBOOT token={TOKEN}",
        ]
        rep = verifier.verify_log_bytes(to_bytes(lines), modes=("v769-adctm",))
        self.assertEqual(rep["verdict"], "PASS", rep["regressions"])
        m = rep["checks"]["adctm_v769"]["metrics"]
        self.assertTrue(m["adctm_registered"])
        self.assertEqual(m["sample_count"], 2)
        self.assertEqual(m["inv"], 0)
        self.assertEqual(m["oob"], 0)
        self.assertEqual(m["max_poll"], 4)
        self.assertEqual(m["last_sample"]["ptype"], "08")
        self.assertEqual(m["last_sample"]["psub"], "22")
        self.assertEqual(m["last_sample"]["st"], "01/00/04")
        self.assertEqual(m["last_sample"]["btm"], 8)
        self.assertEqual(m["last_sample"]["cfg"], "01/00/03/a4")
        self.assertEqual(m["last_sample"]["en"], "80")

        # Also verify V740B pm8005gpio=1 works with v768-pm8005gpio check
        lines_pg5 = lines[:-2] + [
            "SWEET PM8005GPIO V768: ok=1 id=10/10 g1=01/10/01/05/00/01 g2=00/00/00/05/00/00 p=1 d=0",
        ] + lines[-2:]
        rep_pg5 = verifier.verify_log_bytes(to_bytes(lines_pg5), modes=("v768-pm8005gpio",))
        self.assertEqual(rep_pg5["verdict"], "PASS", rep_pg5["regressions"])
        self.assertTrue(rep_pg5["checks"]["pm8005gpio_v768"]["metrics"]["pm8005gpio_registered"])

        for desc, bad_lines in (
            ("stopped", ["SWEET ADCTM V769: stopped=1 streak=3 inv=3 oob=0 d=4"]),
            ("err", ["SWEET ADCTM V769: ok=0 err=no_valid_adctm d=2"]),
            ("bad_ptype_ff", ["SWEET ADCTM V769: ok=1 id=ff/10 st=01/00/00 btm=8 cfg=01/00/03/a4 en=80 rt=00 p=1 d=0"]),
            ("bad_ptype_00", ["SWEET ADCTM V769: ok=1 id=00/10 st=01/00/00 btm=8 cfg=01/00/03/a4 en=80 rt=00 p=1 d=0"]),
            ("bad_psub_00", ["SWEET ADCTM V769: ok=1 id=08/00 st=01/00/00 btm=8 cfg=01/00/03/a4 en=80 rt=00 p=1 d=0"]),
            ("bad_psub_ff", ["SWEET ADCTM V769: ok=1 id=08/ff st=01/00/00 btm=8 cfg=01/00/03/a4 en=80 rt=00 p=1 d=0"]),
            ("malformed", ["SWEET ADCTM V769: garbage"]),
            ("reg_zero", ["SWEET PERIPH V740B: pm8005gpio=1 adctm=0", "SWEET ADCTM V769: ok=1 id=08/10 st=01/00/00 btm=8 cfg=01/00/03/a4 en=80 rt=00 p=1 d=0"]),
            (
                "non_monotonic",
                [
                    "SWEET ADCTM V769: ok=1 id=08/10 st=01/00/00 btm=8 cfg=01/00/03/a4 en=80 rt=00 p=2 d=0",
                    "SWEET ADCTM V769: ok=1 id=08/10 st=01/00/00 btm=8 cfg=01/00/03/a4 en=80 rt=00 p=2 d=0",
                ],
            ),
        ):
            with self.subTest(desc=desc):
                bad = make_golden_v740_lines()[:-1] + bad_lines + [make_golden_v740_lines()[-1]]
                self.assertEqual(
                    verifier.verify_log_bytes(to_bytes(bad), modes=("v769-adctm",))["verdict"],
                    "FAIL",
                )

        byp = make_golden_v740_lines()[:-1] + [
            "boot-args: sweetadctm=0",
            "SWEET ADCTM V769: bypassed=1 arg=sweetadctm=0",
            make_golden_v740_lines()[-1],
        ]
        self.assertEqual(
            verifier.verify_log_bytes(to_bytes(byp), modes=("v769-adctm",))["verdict"], "FAIL"
        )
        self.assertEqual(
            verifier.verify_log_bytes(
                to_bytes(byp), modes=("v769-adctm",), allow_v769_adctm_bypass=True
            )["verdict"],
            "PASS",
        )

    def test_114_v769_cli_modes_and_v769_shorthand(self) -> None:
        base: list[str] = []
        for l in make_golden_combined_lines():
            if l.startswith("SWEET PERIPH V740:"):
                base.append(
                    "SWEET PERIPH V740: dt_hap=1 hap=1 rgb=1 hall=1 tsens=1 cpufreq=1 pwr=1 rtc=1 vreg=1 pmicgpio=1 vadc=1 tempalarm=1 coincell=1 revid=1 bcl=1 typec=1 flash=1 batif=1 dcin=1 chgr=1 rradc=1 pon=1 pdphy=1 wled=1 lpg=1 qnovo=1 misc=1 pmipon=1 smbmisc=1 otg=1"
                )
                base.append("SWEET PERIPH V740B: pm8005gpio=1 adctm=1")
            else:
                base.append(l)
        lines = base[:-1] + [
            "SWEET FB: display off",
            "SWEET FB BL SYNC: off=1 rc=0 duty=0 sleeps=1 wakes=0 faults=0",
            "SWEET FB: display on",
            "SWEET FB BL SYNC: off=0 rc=0 duty=1024 sleeps=1 wakes=1 faults=0",
            "SWEET HALL V741: lid=1 trans=1 poll_ok=4 cfg=0x00000003 io=0x00000000",
            "SWEET TSENS V742: ok=1 v=20/20 cpu=48.7 gpu=44.2 max=51.3 hw=2.3/2.3 poll=1 inv=0 oob=0",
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
            base[-1],
        ]
        with tempfile.TemporaryDirectory() as td:
            log_p = Path(td) / "v769.raw.log"
            log_p.write_bytes(to_bytes(lines))
            buf = io.StringIO()
            with redirect_stdout(buf):
                rc = verifier.main(["--log", str(log_p), "--v769"])
            self.assertEqual(rc, 0)
            p = json.loads(buf.getvalue())
            self.assertEqual(p["verdict"], "PASS", p["regressions"])
            self.assertEqual(p["summary"]["total"], 39)
            self.assertTrue(p["checks"]["pm8005gpio_v768"]["metrics"]["pm8005gpio_registered"])
            self.assertTrue(p["checks"]["adctm_v769"]["metrics"]["adctm_registered"])
            reg = p["checks"]["periph_iokit_services"]["metrics"]["registration"]
            self.assertEqual(reg.get("pm8005gpio"), 1)
            self.assertEqual(reg.get("adctm"), 1)

    def test_115_v770_lpglut_nominal_states_and_faults(self) -> None:
        lines = [
            f"SWEET LOOP LIVE proto=1 token={TOKEN}",
            "SWEET PERIPH V740: dt_hap=1 hap=1 rgb=1 hall=1 tsens=1 cpufreq=1 pwr=1 rtc=1 vreg=1 pmicgpio=1 vadc=1 tempalarm=1 coincell=1 revid=1 bcl=1 typec=1 flash=1 batif=1 dcin=1 chgr=1 rradc=1 pon=1 pdphy=1 wled=1 lpg=1 qnovo=1 misc=1 pmipon=1 smbmisc=1 otg=1",
            "SWEET PERIPH V740B: pm8005gpio=1 adctm=1 lpglut=1",
            "SWEET LPGLUT V770: ok=1 id=05/03 rev=2.1 rt=00 l0=0000 l1=0000 l2=0000 l3=0000 p=1 d=0",
            "SWEET LPGLUT V770: ok=1 id=05/03 rev=2.1 rt=00 l0=0100 l1=0200 l2=0000 l3=0000 p=4 d=0",
            "VERMEER DEBUG: K70DBG004 events=100 tx=1000 rx=1000 log=1000 dropped=0",
            f"SWEET LOOP ACK FASTBOOT token={TOKEN}",
        ]
        rep = verifier.verify_log_bytes(to_bytes(lines), modes=("v770-lpglut",))
        self.assertEqual(rep["verdict"], "PASS", rep["regressions"])
        m = rep["checks"]["lpglut_v770"]["metrics"]
        self.assertTrue(m["lpglut_registered"])
        self.assertEqual(m["sample_count"], 2)
        self.assertEqual(m["inv"], 0)
        self.assertEqual(m["oob"], 0)
        self.assertEqual(m["max_poll"], 4)
        self.assertEqual(m["last_sample"]["ptype"], "05")
        self.assertEqual(m["last_sample"]["psub"], "03")
        self.assertEqual(m["last_sample"]["rev"], "2.1")
        self.assertEqual(m["last_sample"]["rt"], "00")
        self.assertEqual(m["last_sample"]["l0"], "0100")
        self.assertEqual(m["last_sample"]["l1"], "0200")

        for desc, bad_lines in (
            ("stopped", ["SWEET LPGLUT V770: stopped=1 streak=3 inv=3 oob=0 d=4"]),
            ("err", ["SWEET LPGLUT V770: ok=0 err=no_valid_lpglut d=2"]),
            ("bad_ptype_ff", ["SWEET LPGLUT V770: ok=1 id=ff/03 rev=2.1 rt=00 l0=0000 l1=0000 l2=0000 l3=0000 p=1 d=0"]),
            ("bad_ptype_00", ["SWEET LPGLUT V770: ok=1 id=00/03 rev=2.1 rt=00 l0=0000 l1=0000 l2=0000 l3=0000 p=1 d=0"]),
            ("bad_psub_00", ["SWEET LPGLUT V770: ok=1 id=05/00 rev=2.1 rt=00 l0=0000 l1=0000 l2=0000 l3=0000 p=1 d=0"]),
            ("bad_psub_ff", ["SWEET LPGLUT V770: ok=1 id=05/ff rev=2.1 rt=00 l0=0000 l1=0000 l2=0000 l3=0000 p=1 d=0"]),
            ("bus_stuck_high", ["SWEET LPGLUT V770: ok=1 id=05/03 rev=2.1 rt=ff l0=ffff l1=ffff l2=ffff l3=ffff p=1 d=0"]),
            ("malformed", ["SWEET LPGLUT V770: garbage"]),
            ("reg_zero", ["SWEET PERIPH V740B: pm8005gpio=1 adctm=1 lpglut=0", "SWEET LPGLUT V770: ok=1 id=05/03 rev=2.1 rt=00 l0=0000 l1=0000 l2=0000 l3=0000 p=1 d=0"]),
            (
                "non_monotonic",
                [
                    "SWEET LPGLUT V770: ok=1 id=05/03 rev=2.1 rt=00 l0=0000 l1=0000 l2=0000 l3=0000 p=2 d=0",
                    "SWEET LPGLUT V770: ok=1 id=05/03 rev=2.1 rt=00 l0=0000 l1=0000 l2=0000 l3=0000 p=2 d=0",
                ],
            ),
        ):
            with self.subTest(desc=desc):
                bad = make_golden_v740_lines()[:-1] + bad_lines + [make_golden_v740_lines()[-1]]
                self.assertEqual(
                    verifier.verify_log_bytes(to_bytes(bad), modes=("v770-lpglut",))["verdict"],
                    "FAIL",
                )

        byp = make_golden_v740_lines()[:-1] + [
            "boot-args: sweetlpglut=0",
            "SWEET LPGLUT V770: bypassed=1 arg=sweetlpglut=0",
            make_golden_v740_lines()[-1],
        ]
        self.assertEqual(
            verifier.verify_log_bytes(to_bytes(byp), modes=("v770-lpglut",))["verdict"], "FAIL"
        )
        self.assertEqual(
            verifier.verify_log_bytes(
                to_bytes(byp), modes=("v770-lpglut",), allow_v770_lpglut_bypass=True
            )["verdict"],
            "PASS",
        )

    def test_116_v770_cli_modes_and_v770_shorthand(self) -> None:
        base: list[str] = []
        for l in make_golden_combined_lines():
            if l.startswith("SWEET PERIPH V740:"):
                base.append(
                    "SWEET PERIPH V740: dt_hap=1 hap=1 rgb=1 hall=1 tsens=1 cpufreq=1 pwr=1 rtc=1 vreg=1 pmicgpio=1 vadc=1 tempalarm=1 coincell=1 revid=1 bcl=1 typec=1 flash=1 batif=1 dcin=1 chgr=1 rradc=1 pon=1 pdphy=1 wled=1 lpg=1 qnovo=1 misc=1 pmipon=1 smbmisc=1 otg=1"
                )
                base.append("SWEET PERIPH V740B: pm8005gpio=1 adctm=1 lpglut=1")
            else:
                base.append(l)
        lines = base[:-1] + [
            "SWEET FB: display off",
            "SWEET FB BL SYNC: off=1 rc=0 duty=0 sleeps=1 wakes=0 faults=0",
            "SWEET FB: display on",
            "SWEET FB BL SYNC: off=0 rc=0 duty=1024 sleeps=1 wakes=1 faults=0",
            "SWEET HALL V741: lid=1 trans=1 poll_ok=4 cfg=0x00000003 io=0x00000000",
            "SWEET TSENS V742: ok=1 v=20/20 cpu=48.7 gpu=44.2 max=51.3 hw=2.3/2.3 poll=1 inv=0 oob=0",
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
            base[-1],
        ]
        with tempfile.TemporaryDirectory() as td:
            log_p = Path(td) / "v770.raw.log"
            log_p.write_bytes(to_bytes(lines))
            buf = io.StringIO()
            with redirect_stdout(buf):
                rc = verifier.main(["--log", str(log_p), "--v770"])
            self.assertEqual(rc, 0)
            p = json.loads(buf.getvalue())
            self.assertEqual(p["verdict"], "PASS", p["regressions"])
            self.assertEqual(p["summary"]["total"], 40)
            self.assertTrue(p["checks"]["pm8005gpio_v768"]["metrics"]["pm8005gpio_registered"])
            self.assertTrue(p["checks"]["adctm_v769"]["metrics"]["adctm_registered"])
            self.assertTrue(p["checks"]["lpglut_v770"]["metrics"]["lpglut_registered"])
            reg = p["checks"]["periph_iokit_services"]["metrics"]["registration"]
            self.assertEqual(reg.get("pm8005gpio"), 1)
            self.assertEqual(reg.get("adctm"), 1)
            self.assertEqual(reg.get("lpglut"), 1)

    def test_117_v771_fgmemif_nominal_states_and_faults(self) -> None:
        lines = [
            f"SWEET LOOP LIVE proto=1 token={TOKEN}",
            "SWEET PERIPH V740: dt_hap=1 hap=1 rgb=1 hall=1 tsens=1 cpufreq=1 pwr=1 rtc=1 vreg=1 pmicgpio=1 vadc=1 tempalarm=1 coincell=1 revid=1 bcl=1 typec=1 flash=1 batif=1 dcin=1 chgr=1 rradc=1 pon=1 pdphy=1 wled=1 lpg=1 qnovo=1 misc=1 pmipon=1 smbmisc=1 otg=1",
            "SWEET PERIPH V740B: pm8005gpio=1 adctm=1 lpglut=1 fgmemif=1",
            "SWEET FGMEMIF V771: ok=1 id=0d/0d rev=2.1 rt=01 arb=01 cfg=80/00 ima=00/00/00/00 p=1 d=0",
            "SWEET FGMEMIF V771: ok=1 id=0d/0d rev=2.1 rt=01 arb=01 cfg=80/10 ima=01/00/00/00 p=4 d=0",
            "VERMEER DEBUG: K70DBG004 events=100 tx=1000 rx=1000 log=1000 dropped=0",
            f"SWEET LOOP ACK FASTBOOT token={TOKEN}",
        ]
        rep = verifier.verify_log_bytes(to_bytes(lines), modes=("v771-fgmemif",))
        self.assertEqual(rep["verdict"], "PASS", rep["regressions"])
        m = rep["checks"]["fgmemif_v771"]["metrics"]
        self.assertTrue(m["fgmemif_registered"])
        self.assertEqual(m["sample_count"], 2)
        self.assertEqual(m["inv"], 0)
        self.assertEqual(m["oob"], 0)
        self.assertEqual(m["max_poll"], 4)
        self.assertEqual(m["last_sample"]["ptype"], "0d")
        self.assertEqual(m["last_sample"]["psub"], "0d")
        self.assertEqual(m["last_sample"]["rev"], "2.1")
        self.assertEqual(m["last_sample"]["rt"], "01")
        self.assertEqual(m["last_sample"]["arb"], "01")
        self.assertEqual(m["last_sample"]["intf_cfg"], "80")
        self.assertEqual(m["last_sample"]["ima_cfg"], "10")
        self.assertEqual(m["last_sample"]["ima_opr"], "01")

        for desc, bad_lines in (
            ("stopped", ["SWEET FGMEMIF V771: stopped=1 streak=3 inv=3 oob=0 d=4"]),
            ("err", ["SWEET FGMEMIF V771: ok=0 err=no_valid_fgmemif d=2"]),
            ("bad_ptype_ff", ["SWEET FGMEMIF V771: ok=1 id=ff/0d rev=2.1 rt=01 arb=01 cfg=80/00 ima=00/00/00/00 p=1 d=0"]),
            ("bad_ptype_00", ["SWEET FGMEMIF V771: ok=1 id=00/0d rev=2.1 rt=01 arb=01 cfg=80/00 ima=00/00/00/00 p=1 d=0"]),
            ("bad_psub_00", ["SWEET FGMEMIF V771: ok=1 id=0d/00 rev=2.1 rt=01 arb=01 cfg=80/00 ima=00/00/00/00 p=1 d=0"]),
            ("bad_psub_ff", ["SWEET FGMEMIF V771: ok=1 id=0d/ff rev=2.1 rt=01 arb=01 cfg=80/00 ima=00/00/00/00 p=1 d=0"]),
            ("bus_stuck_high", ["SWEET FGMEMIF V771: ok=1 id=0d/0d rev=2.1 rt=ff arb=ff cfg=ff/ff ima=ff/ff/ff/ff p=1 d=0"]),
            ("malformed", ["SWEET FGMEMIF V771: garbage"]),
            ("reg_zero", ["SWEET PERIPH V740B: pm8005gpio=1 adctm=1 lpglut=1 fgmemif=0", "SWEET FGMEMIF V771: ok=1 id=0d/0d rev=2.1 rt=01 arb=01 cfg=80/00 ima=00/00/00/00 p=1 d=0"]),
            (
                "non_monotonic",
                [
                    "SWEET FGMEMIF V771: ok=1 id=0d/0d rev=2.1 rt=01 arb=01 cfg=80/00 ima=00/00/00/00 p=2 d=0",
                    "SWEET FGMEMIF V771: ok=1 id=0d/0d rev=2.1 rt=01 arb=01 cfg=80/00 ima=00/00/00/00 p=2 d=0",
                ],
            ),
        ):
            with self.subTest(desc=desc):
                bad = make_golden_v740_lines()[:-1] + bad_lines + [make_golden_v740_lines()[-1]]
                self.assertEqual(
                    verifier.verify_log_bytes(to_bytes(bad), modes=("v771-fgmemif",))["verdict"],
                    "FAIL",
                )

        byp = make_golden_v740_lines()[:-1] + [
            "boot-args: sweetfgmemif=0",
            "SWEET FGMEMIF V771: bypassed=1 arg=sweetfgmemif=0",
            make_golden_v740_lines()[-1],
        ]
        self.assertEqual(
            verifier.verify_log_bytes(to_bytes(byp), modes=("v771-fgmemif",))["verdict"], "FAIL"
        )
        self.assertEqual(
            verifier.verify_log_bytes(
                to_bytes(byp), modes=("v771-fgmemif",), allow_v771_fgmemif_bypass=True
            )["verdict"],
            "PASS",
        )

    def test_118_v771_cli_modes_and_v771_shorthand(self) -> None:
        base: list[str] = []
        for l in make_golden_combined_lines():
            if l.startswith("SWEET PERIPH V740:"):
                base.append(
                    "SWEET PERIPH V740: dt_hap=1 hap=1 rgb=1 hall=1 tsens=1 cpufreq=1 pwr=1 rtc=1 vreg=1 pmicgpio=1 vadc=1 tempalarm=1 coincell=1 revid=1 bcl=1 typec=1 flash=1 batif=1 dcin=1 chgr=1 rradc=1 pon=1 pdphy=1 wled=1 lpg=1 qnovo=1 misc=1 pmipon=1 smbmisc=1 otg=1"
                )
                base.append("SWEET PERIPH V740B: pm8005gpio=1 adctm=1 lpglut=1 fgmemif=1")
            else:
                base.append(l)
        lines = base[:-1] + [
            "SWEET FB: display off",
            "SWEET FB BL SYNC: off=1 rc=0 duty=0 sleeps=1 wakes=0 faults=0",
            "SWEET FB: display on",
            "SWEET FB BL SYNC: off=0 rc=0 duty=1024 sleeps=1 wakes=1 faults=0",
            "SWEET HALL V741: lid=1 trans=1 poll_ok=4 cfg=0x00000003 io=0x00000000",
            "SWEET TSENS V742: ok=1 v=20/20 cpu=48.7 gpu=44.2 max=51.3 hw=2.3/2.3 poll=1 inv=0 oob=0",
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
            base[-1],
        ]
        with tempfile.TemporaryDirectory() as td:
            log_p = Path(td) / "v771.raw.log"
            log_p.write_bytes(to_bytes(lines))
            buf = io.StringIO()
            with redirect_stdout(buf):
                rc = verifier.main(["--log", str(log_p), "--v771"])
            self.assertEqual(rc, 0)
            p = json.loads(buf.getvalue())
            self.assertEqual(p["verdict"], "PASS", p["regressions"])
            self.assertEqual(p["summary"]["total"], 41)
            self.assertTrue(p["checks"]["pm8005gpio_v768"]["metrics"]["pm8005gpio_registered"])
            self.assertTrue(p["checks"]["adctm_v769"]["metrics"]["adctm_registered"])
            self.assertTrue(p["checks"]["lpglut_v770"]["metrics"]["lpglut_registered"])
            self.assertTrue(p["checks"]["fgmemif_v771"]["metrics"]["fgmemif_registered"])
            reg = p["checks"]["periph_iokit_services"]["metrics"]["registration"]
            self.assertEqual(reg.get("pm8005gpio"), 1)
            self.assertEqual(reg.get("adctm"), 1)
            self.assertEqual(reg.get("lpglut"), 1)
            self.assertEqual(reg.get("fgmemif"), 1)

    def test_119_v772_fgbattsoc_nominal_states_and_faults(self) -> None:
        lines = [
            f"SWEET LOOP LIVE proto=1 token={TOKEN}",
            "SWEET PERIPH V740: dt_hap=1 hap=1 rgb=1 hall=1 tsens=1 cpufreq=1 pwr=1 rtc=1 vreg=1 pmicgpio=1 vadc=1 tempalarm=1 coincell=1 revid=1 bcl=1 typec=1 flash=1 batif=1 dcin=1 chgr=1 rradc=1 pon=1 pdphy=1 wled=1 lpg=1 qnovo=1 misc=1 pmipon=1 smbmisc=1 otg=1",
            "SWEET PERIPH V740B: pm8005gpio=1 adctm=1 lpglut=1 fgmemif=1 fgbattsoc=1",
            "SWEET FGBATTSOC V772: ok=1 id=20/09 rev=2.1 rt=01 alg=02/00/00 msoc=dc/dc pct=86 p=1 d=0",
            "SWEET FGBATTSOC V772: ok=1 id=20/09 rev=2.1 rt=01 alg=02/01/00 msoc=dd/dd pct=87 p=4 d=0",
            "VERMEER DEBUG: K70DBG004 events=100 tx=1000 rx=1000 log=1000 dropped=0",
            f"SWEET LOOP ACK FASTBOOT token={TOKEN}",
        ]
        rep = verifier.verify_log_bytes(to_bytes(lines), modes=("v772-fgbattsoc",))
        self.assertEqual(rep["verdict"], "PASS", rep["regressions"])
        m = rep["checks"]["fgbattsoc_v772"]["metrics"]
        self.assertTrue(m["fgbattsoc_registered"])
        self.assertEqual(m["sample_count"], 2)
        self.assertEqual(m["inv"], 0)
        self.assertEqual(m["oob"], 0)
        self.assertEqual(m["max_poll"], 4)
        self.assertEqual(m["last_sample"]["ptype"], "20")
        self.assertEqual(m["last_sample"]["psub"], "09")
        self.assertEqual(m["last_sample"]["rev"], "2.1")
        self.assertEqual(m["last_sample"]["rt"], "01")
        self.assertEqual(m["last_sample"]["alg_sts"], "02")
        self.assertEqual(m["last_sample"]["alg_aux"], "01")
        self.assertEqual(m["last_sample"]["sleep_sts"], "00")
        self.assertEqual(m["last_sample"]["msoc"], "dd")
        self.assertEqual(m["last_sample"]["msoc_cp"], "dd")
        self.assertEqual(m["last_sample"]["pct"], 87)

        for desc, bad_lines in (
            ("stopped", ["SWEET FGBATTSOC V772: stopped=1 streak=3 inv=3 oob=0 d=4"]),
            ("err", ["SWEET FGBATTSOC V772: ok=0 err=no_valid_fgbattsoc d=2"]),
            ("bad_ptype_ff", ["SWEET FGBATTSOC V772: ok=1 id=ff/09 rev=2.1 rt=01 alg=02/00/00 msoc=dc/dc pct=86 p=1 d=0"]),
            ("bad_ptype_00", ["SWEET FGBATTSOC V772: ok=1 id=00/09 rev=2.1 rt=01 alg=02/00/00 msoc=dc/dc pct=86 p=1 d=0"]),
            ("bad_psub_00", ["SWEET FGBATTSOC V772: ok=1 id=20/00 rev=2.1 rt=01 alg=02/00/00 msoc=dc/dc pct=86 p=1 d=0"]),
            ("bad_psub_ff", ["SWEET FGBATTSOC V772: ok=1 id=20/ff rev=2.1 rt=01 alg=02/00/00 msoc=dc/dc pct=86 p=1 d=0"]),
            ("bus_stuck_high", ["SWEET FGBATTSOC V772: ok=1 id=20/09 rev=2.1 rt=ff alg=ff/ff/ff msoc=ff/ff pct=100 p=1 d=0"]),
            ("pct_oob", ["SWEET FGBATTSOC V772: ok=1 id=20/09 rev=2.1 rt=01 alg=02/00/00 msoc=dc/dc pct=101 p=1 d=0"]),
            ("malformed", ["SWEET FGBATTSOC V772: garbage"]),
            ("reg_zero", ["SWEET PERIPH V740B: pm8005gpio=1 adctm=1 lpglut=1 fgmemif=1 fgbattsoc=0", "SWEET FGBATTSOC V772: ok=1 id=20/09 rev=2.1 rt=01 alg=02/00/00 msoc=dc/dc pct=86 p=1 d=0"]),
            (
                "non_monotonic",
                [
                    "SWEET FGBATTSOC V772: ok=1 id=20/09 rev=2.1 rt=01 alg=02/00/00 msoc=dc/dc pct=86 p=2 d=0",
                    "SWEET FGBATTSOC V772: ok=1 id=20/09 rev=2.1 rt=01 alg=02/00/00 msoc=dc/dc pct=86 p=2 d=0",
                ],
            ),
        ):
            with self.subTest(desc=desc):
                bad = make_golden_v740_lines()[:-1] + bad_lines + [make_golden_v740_lines()[-1]]
                self.assertEqual(
                    verifier.verify_log_bytes(to_bytes(bad), modes=("v772-fgbattsoc",))["verdict"],
                    "FAIL",
                )

        byp = make_golden_v740_lines()[:-1] + [
            "boot-args: sweetfgbattsoc=0",
            "SWEET FGBATTSOC V772: bypassed=1 arg=sweetfgbattsoc=0",
            make_golden_v740_lines()[-1],
        ]
        self.assertEqual(
            verifier.verify_log_bytes(to_bytes(byp), modes=("v772-fgbattsoc",))["verdict"], "FAIL"
        )
        self.assertEqual(
            verifier.verify_log_bytes(
                to_bytes(byp), modes=("v772-fgbattsoc",), allow_v772_fgbattsoc_bypass=True
            )["verdict"],
            "PASS",
        )

    def test_120_v772_cli_modes_and_v772_shorthand(self) -> None:
        base: list[str] = []
        for l in make_golden_combined_lines():
            if l.startswith("SWEET PERIPH V740:"):
                base.append(
                    "SWEET PERIPH V740: dt_hap=1 hap=1 rgb=1 hall=1 tsens=1 cpufreq=1 pwr=1 rtc=1 vreg=1 pmicgpio=1 vadc=1 tempalarm=1 coincell=1 revid=1 bcl=1 typec=1 flash=1 batif=1 dcin=1 chgr=1 rradc=1 pon=1 pdphy=1 wled=1 lpg=1 qnovo=1 misc=1 pmipon=1 smbmisc=1 otg=1"
                )
                base.append("SWEET PERIPH V740B: pm8005gpio=1 adctm=1 lpglut=1 fgmemif=1 fgbattsoc=1")
            else:
                base.append(l)
        lines = base[:-1] + [
            "SWEET FB: display off",
            "SWEET FB BL SYNC: off=1 rc=0 duty=0 sleeps=1 wakes=0 faults=0",
            "SWEET FB: display on",
            "SWEET FB BL SYNC: off=0 rc=0 duty=1024 sleeps=1 wakes=1 faults=0",
            "SWEET HALL V741: lid=1 trans=1 poll_ok=4 cfg=0x00000003 io=0x00000000",
            "SWEET TSENS V742: ok=1 v=20/20 cpu=48.7 gpu=44.2 max=51.3 hw=2.3/2.3 poll=1 inv=0 oob=0",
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
            base[-1],
        ]
        with tempfile.TemporaryDirectory() as td:
            log_p = Path(td) / "v772.raw.log"
            log_p.write_bytes(to_bytes(lines))
            buf = io.StringIO()
            with redirect_stdout(buf):
                rc = verifier.main(["--log", str(log_p), "--v772"])
            self.assertEqual(rc, 0)
            p = json.loads(buf.getvalue())
            self.assertEqual(p["verdict"], "PASS", p["regressions"])
            self.assertEqual(p["summary"]["total"], 42)
            self.assertTrue(p["checks"]["pm8005gpio_v768"]["metrics"]["pm8005gpio_registered"])
            self.assertTrue(p["checks"]["adctm_v769"]["metrics"]["adctm_registered"])
            self.assertTrue(p["checks"]["lpglut_v770"]["metrics"]["lpglut_registered"])
            self.assertTrue(p["checks"]["fgmemif_v771"]["metrics"]["fgmemif_registered"])
            self.assertTrue(p["checks"]["fgbattsoc_v772"]["metrics"]["fgbattsoc_registered"])
            reg = p["checks"]["periph_iokit_services"]["metrics"]["registration"]
            self.assertEqual(reg.get("pm8005gpio"), 1)
            self.assertEqual(reg.get("adctm"), 1)
            self.assertEqual(reg.get("lpglut"), 1)
            self.assertEqual(reg.get("fgmemif"), 1)
            self.assertEqual(reg.get("fgbattsoc"), 1)


    def test_121_v773_fgbattinfo_nominal_states_and_faults(self) -> None:
        lines = [
            f"SWEET LOOP LIVE proto=1 token={TOKEN}",
            "SWEET PERIPH V740: dt_hap=1 hap=1 rgb=1 hall=1 tsens=1 cpufreq=1 pwr=1 rtc=1 vreg=1 pmicgpio=1 vadc=1 tempalarm=1 coincell=1 revid=1 bcl=1 typec=1 flash=1 batif=1 dcin=1 chgr=1 rradc=1 pon=1 pdphy=1 wled=1 lpg=1 qnovo=1 misc=1 pmipon=1 smbmisc=1 otg=1",
            "SWEET PERIPH V740B: pm8005gpio=1 adctm=1 lpglut=1 fgmemif=1 fgbattsoc=1 fgbattinfo=1",
            "SWEET FGBATTINFO V773: ok=1 id=0d/11 rev=0.0 sts=01 rt=00 temp=012c esr=0080 vbat=4184mV ibat=-319mA p=1 d=0",
            "SWEET FGBATTINFO V773: ok=1 id=0d/11 rev=0.0 sts=01 rt=00 temp=012e esr=0082 vbat=4180mV ibat=-310mA p=4 d=0",
            "VERMEER DEBUG: K70DBG004 events=100 tx=1000 rx=1000 log=1000 dropped=0",
            f"SWEET LOOP ACK FASTBOOT token={TOKEN}",
        ]
        rep = verifier.verify_log_bytes(to_bytes(lines), modes=("v773-fgbattinfo",))
        self.assertEqual(rep["verdict"], "PASS", rep["regressions"])
        m = rep["checks"]["fgbattinfo_v773"]["metrics"]
        self.assertTrue(m["fgbattinfo_registered"])
        self.assertEqual(m["sample_count"], 2)
        self.assertEqual(m["inv"], 0)
        self.assertEqual(m["oob"], 0)
        self.assertEqual(m["max_poll"], 4)
        self.assertEqual(m["last_sample"]["ptype"], "0d")
        self.assertEqual(m["last_sample"]["psub"], "11")
        self.assertEqual(m["last_sample"]["rev"], "0.0")
        self.assertEqual(m["last_sample"]["vbat_mv"], 4180)
        self.assertEqual(m["last_sample"]["ibat_ma"], -310)

        for desc, bad_lines in (
            ("stopped", ["SWEET FGBATTINFO V773: stopped=1 streak=3 inv=2 oob=1 d=5"]),
            ("err", ["SWEET FGBATTINFO V773: ok=0 err=no_valid_fgbattinfo d=2"]),
            ("bad_ptype_ff", ["SWEET FGBATTINFO V773: ok=1 id=ff/11 rev=0.0 sts=01 rt=00 temp=012c esr=0080 vbat=4184mV ibat=-319mA p=1 d=0"]),
            ("bad_psub_00", ["SWEET FGBATTINFO V773: ok=1 id=0d/00 rev=0.0 sts=01 rt=00 temp=012c esr=0080 vbat=4184mV ibat=-319mA p=1 d=0"]),
            ("bus_stuck_high", ["SWEET FGBATTINFO V773: ok=1 id=0d/11 rev=0.0 sts=ff rt=ff temp=ffff esr=ffff vbat=4184mV ibat=-319mA p=1 d=0"]),
            ("vbat_oob", ["SWEET FGBATTINFO V773: ok=1 id=0d/11 rev=0.0 sts=01 rt=00 temp=012c esr=0080 vbat=4999mV ibat=-319mA p=1 d=0"]),
            ("ibat_oob", ["SWEET FGBATTINFO V773: ok=1 id=0d/11 rev=0.0 sts=01 rt=00 temp=012c esr=0080 vbat=4184mV ibat=15000mA p=1 d=0"]),
            ("malformed", ["SWEET FGBATTINFO V773: garbage"]),
            ("reg_zero", ["SWEET PERIPH V740B: pm8005gpio=1 adctm=1 lpglut=1 fgmemif=1 fgbattsoc=1 fgbattinfo=0", "SWEET FGBATTINFO V773: ok=1 id=0d/11 rev=0.0 sts=01 rt=00 temp=012c esr=0080 vbat=4184mV ibat=-319mA p=1 d=0"]),
            ("non_monotonic", [
                "SWEET FGBATTINFO V773: ok=1 id=0d/11 rev=0.0 sts=01 rt=00 temp=012c esr=0080 vbat=4184mV ibat=-319mA p=2 d=0",
                "SWEET FGBATTINFO V773: ok=1 id=0d/11 rev=0.0 sts=01 rt=00 temp=012c esr=0080 vbat=4184mV ibat=-319mA p=2 d=0",
            ]),
        ):
            with self.subTest(desc=desc):
                bad = make_golden_v740_lines()[:-1] + bad_lines + [make_golden_v740_lines()[-1]]
                self.assertEqual(
                    verifier.verify_log_bytes(to_bytes(bad), modes=("v773-fgbattinfo",))["verdict"],
                    "FAIL",
                )

        byp = make_golden_v740_lines()[:-1] + [
            "boot-args: sweetfgbattinfo=0",
            "SWEET FGBATTINFO V773: bypassed=1 arg=sweetfgbattinfo=0",
            make_golden_v740_lines()[-1],
        ]
        self.assertEqual(
            verifier.verify_log_bytes(to_bytes(byp), modes=("v773-fgbattinfo",))["verdict"], "FAIL"
        )
        self.assertEqual(
            verifier.verify_log_bytes(
                to_bytes(byp), modes=("v773-fgbattinfo",), allow_v773_fgbattinfo_bypass=True
            )["verdict"],
            "PASS",
        )

    def test_122_v773_cli_modes_and_v773_shorthand(self) -> None:
        base: list[str] = []
        for l in make_golden_combined_lines():
            if l.startswith("SWEET PERIPH V740:"):
                base.append(
                    "SWEET PERIPH V740: dt_hap=1 hap=1 rgb=1 hall=1 tsens=1 cpufreq=1 pwr=1 rtc=1 vreg=1 pmicgpio=1 vadc=1 tempalarm=1 coincell=1 revid=1 bcl=1 typec=1 flash=1 batif=1 dcin=1 chgr=1 rradc=1 pon=1 pdphy=1 wled=1 lpg=1 qnovo=1 misc=1 pmipon=1 smbmisc=1 otg=1"
                )
                base.append("SWEET PERIPH V740B: pm8005gpio=1 adctm=1 lpglut=1 fgmemif=1 fgbattsoc=1 fgbattinfo=1")
            else:
                base.append(l)
        lines = base[:-1] + [
            "SWEET FB: display off",
            "SWEET FB BL SYNC: off=1 rc=0 duty=0 sleeps=1 wakes=0 faults=0",
            "SWEET FB: display on",
            "SWEET FB BL SYNC: off=0 rc=0 duty=1024 sleeps=1 wakes=1 faults=0",
            "SWEET HALL V741: lid=1 trans=1 poll_ok=4 cfg=0x00000003 io=0x00000000",
            "SWEET TSENS V742: ok=1 v=20/20 cpu=48.7 gpu=44.2 max=51.3 hw=2.3/2.3 poll=1 inv=0 oob=0",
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
            base[-1],
        ]
        with tempfile.TemporaryDirectory() as td:
            log_p = Path(td) / "v773.raw.log"
            log_p.write_bytes(to_bytes(lines))
            buf = io.StringIO()
            with redirect_stdout(buf):
                rc = verifier.main(["--log", str(log_p), "--v773"])
            self.assertEqual(rc, 0)
            p = json.loads(buf.getvalue())
            self.assertEqual(p["verdict"], "PASS", p["regressions"])
            self.assertEqual(p["summary"]["total"], 43)
            self.assertTrue(p["checks"]["fgbattinfo_v773"]["metrics"]["fgbattinfo_registered"])
            reg = p["checks"]["periph_iokit_services"]["metrics"]["registration"]
            self.assertEqual(reg.get("fgbattinfo"), 1)

    def test_123_v774_pm8005s1_nominal_states_and_faults(self) -> None:
        lines = [
            f"SWEET LOOP LIVE proto=1 token={TOKEN}",
            "SWEET PERIPH V740: dt_hap=1 hap=1 rgb=1 hall=1 tsens=1 cpufreq=1 pwr=1 rtc=1 vreg=1 pmicgpio=1 vadc=1 tempalarm=1 coincell=1 revid=1 bcl=1 typec=1 flash=1 batif=1 dcin=1 chgr=1 rradc=1 pon=1 pdphy=1 wled=1 lpg=1 qnovo=1 misc=1 pmipon=1 smbmisc=1 otg=1",
            "SWEET PERIPH V740B: pm8005gpio=1 adctm=1 lpglut=1 fgmemif=1 fgbattsoc=1 fgbattinfo=1 pm8005s1=1",
            "SWEET PM8005S1 V774: ok=1 id=1c/02 rev=0.0 sts=80 en=1 vok=1 mode=06 vset=752mV p=1 d=0",
            "SWEET PM8005S1 V774: ok=1 id=1c/02 rev=0.0 sts=80 en=1 vok=1 mode=06 vset=900mV p=4 d=0",
            "VERMEER DEBUG: K70DBG004 events=100 tx=1000 rx=1000 log=1000 dropped=0",
            f"SWEET LOOP ACK FASTBOOT token={TOKEN}",
        ]
        rep = verifier.verify_log_bytes(to_bytes(lines), modes=("v774-pm8005s1",))
        self.assertEqual(rep["verdict"], "PASS", rep["regressions"])
        m = rep["checks"]["pm8005s1_v774"]["metrics"]
        self.assertTrue(m["pm8005s1_registered"])
        self.assertEqual(m["sample_count"], 2)
        self.assertEqual(m["inv"], 0)
        self.assertEqual(m["oob"], 0)
        self.assertEqual(m["max_poll"], 4)
        self.assertEqual(m["last_sample"]["ptype"], "1c")
        self.assertEqual(m["last_sample"]["psub"], "02")
        self.assertEqual(m["last_sample"]["vset_mv"], 900)
        self.assertEqual(m["last_sample"]["en"], 1)
        self.assertEqual(m["last_sample"]["vok"], 1)

        for desc, bad_lines in (
            ("stopped", ["SWEET PM8005S1 V774: stopped=1 streak=3 inv=2 oob=1 d=4"]),
            ("err", ["SWEET PM8005S1 V774: ok=0 err=no_valid_pm8005s1 d=2"]),
            ("bad_ptype", ["SWEET PM8005S1 V774: ok=1 id=21/02 rev=0.0 sts=80 en=1 vok=1 mode=06 vset=752mV p=1 d=0"]),
            ("bad_psub_00", ["SWEET PM8005S1 V774: ok=1 id=1c/00 rev=0.0 sts=80 en=1 vok=1 mode=06 vset=752mV p=1 d=0"]),
            ("bus_stuck_high", ["SWEET PM8005S1 V774: ok=1 id=1c/02 rev=0.0 sts=ff en=1 vok=1 mode=ff vset=752mV p=1 d=0"]),
            ("vset_low", ["SWEET PM8005S1 V774: ok=1 id=1c/02 rev=0.0 sts=80 en=1 vok=1 mode=06 vset=400mV p=1 d=0"]),
            ("vset_high", ["SWEET PM8005S1 V774: ok=1 id=1c/02 rev=0.0 sts=80 en=1 vok=1 mode=06 vset=1500mV p=1 d=0"]),
            ("malformed", ["SWEET PM8005S1 V774: garbage"]),
            ("reg_zero", ["SWEET PERIPH V740B: pm8005gpio=1 adctm=1 lpglut=1 fgmemif=1 fgbattsoc=1 fgbattinfo=1 pm8005s1=0", "SWEET PM8005S1 V774: ok=1 id=1c/02 rev=0.0 sts=80 en=1 vok=1 mode=06 vset=752mV p=1 d=0"]),
            ("non_monotonic", [
                "SWEET PM8005S1 V774: ok=1 id=1c/02 rev=0.0 sts=80 en=1 vok=1 mode=06 vset=752mV p=2 d=0",
                "SWEET PM8005S1 V774: ok=1 id=1c/02 rev=0.0 sts=80 en=1 vok=1 mode=06 vset=752mV p=2 d=0",
            ]),
        ):
            with self.subTest(desc=desc):
                bad = make_golden_v740_lines()[:-1] + bad_lines + [make_golden_v740_lines()[-1]]
                self.assertEqual(
                    verifier.verify_log_bytes(to_bytes(bad), modes=("v774-pm8005s1",))["verdict"],
                    "FAIL",
                )

        byp = make_golden_v740_lines()[:-1] + [
            "boot-args: sweetpm8005s1=0",
            "SWEET PM8005S1 V774: bypassed=1 arg=sweetpm8005s1=0",
            make_golden_v740_lines()[-1],
        ]
        self.assertEqual(
            verifier.verify_log_bytes(to_bytes(byp), modes=("v774-pm8005s1",))["verdict"], "FAIL"
        )
        self.assertEqual(
            verifier.verify_log_bytes(
                to_bytes(byp), modes=("v774-pm8005s1",), allow_v774_pm8005s1_bypass=True
            )["verdict"],
            "PASS",
        )

    def test_124_v774_cli_modes_and_v774_shorthand(self) -> None:
        base: list[str] = []
        for l in make_golden_combined_lines():
            if l.startswith("SWEET PERIPH V740:"):
                base.append(
                    "SWEET PERIPH V740: dt_hap=1 hap=1 rgb=1 hall=1 tsens=1 cpufreq=1 pwr=1 rtc=1 vreg=1 pmicgpio=1 vadc=1 tempalarm=1 coincell=1 revid=1 bcl=1 typec=1 flash=1 batif=1 dcin=1 chgr=1 rradc=1 pon=1 pdphy=1 wled=1 lpg=1 qnovo=1 misc=1 pmipon=1 smbmisc=1 otg=1"
                )
                base.append("SWEET PERIPH V740B: pm8005gpio=1 adctm=1 lpglut=1 fgmemif=1 fgbattsoc=1 fgbattinfo=1 pm8005s1=1")
            else:
                base.append(l)
        lines = base[:-1] + [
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
            base[-1],
        ]
        with tempfile.TemporaryDirectory() as td:
            logp = Path(td) / "serial.raw.log"
            logp.write_bytes(to_bytes(lines))
            out = io.StringIO()
            with redirect_stdout(out):
                rc = verifier.main(["--log", str(logp), "--v774"])
            self.assertEqual(rc, 0)
            rep = json.loads(out.getvalue())
            self.assertEqual(rep["verdict"], "PASS", rep["regressions"])
            self.assertEqual(rep["summary"]["total"], 44)
            self.assertIn("pm8005s1_v774", rep["checks"])
            self.assertTrue(rep["checks"]["pm8005s1_v774"]["metrics"]["pm8005s1_registered"])
            reg = rep["checks"]["periph_iokit_services"]["metrics"]["registration"]
            self.assertEqual(reg.get("pm8005s1"), 1)


    def test_125_v775_pm8005ta_nominal_states_and_faults(self) -> None:
        lines = [
            f"SWEET LOOP LIVE proto=1 token={TOKEN}",
            "SWEET PERIPH V740: dt_hap=1 hap=1 rgb=1 hall=1 tsens=1 cpufreq=1 pwr=1 rtc=1 vreg=1 pmicgpio=1 vadc=1 tempalarm=1 coincell=1 revid=1 bcl=1 typec=1 flash=1 batif=1 dcin=1 chgr=1 rradc=1 pon=1 pdphy=1 wled=1 lpg=1 qnovo=1 misc=1 pmipon=1 smbmisc=1 otg=1",
            "SWEET PERIPH V740B: pm8005gpio=1 adctm=1 lpglut=1 fgmemif=1 fgbattsoc=1 fgbattinfo=1 pm8005s1=1 pm8005ta=1",
            "SWEET PM8005TA V775: ok=1 id=09/08 rev=1.0 sts=00 rt=00 stg=0 alm=0 en=1 sd=81/00 thr=115C asd=1 p=1 d=0",
            "SWEET PM8005TA V775: ok=1 id=09/09 rev=1.0 sts=01 rt=01 stg=1 alm=1 en=1 sd=02/00 thr=125C asd=0 p=4 d=0",
            "VERMEER DEBUG: K70DBG004 events=10 tx=500 rx=0 log=500 dropped=0",
            f"SWEET LOOP RETURN END token={TOKEN}",
        ]
        rep = verifier.verify_log_bytes(to_bytes(lines), modes=("v775-pm8005ta",))
        self.assertEqual(rep["verdict"], "PASS", rep["regressions"])
        m = rep["checks"]["pm8005ta_v775"]["metrics"]
        self.assertTrue(m["pm8005ta_registered"])
        self.assertEqual(m["sample_count"], 2)
        self.assertEqual(m["inv"], 0)
        self.assertEqual(m["oob"], 0)
        self.assertEqual(m["max_poll"], 4)
        self.assertEqual(m["last_sample"]["thr_c"], 125)
        self.assertEqual(m["last_sample"]["stg"], 1)

        fault_cases = [
            ("missing", [f"SWEET LOOP LIVE proto=1 token={TOKEN}", f"SWEET LOOP RETURN END token={TOKEN}"]),
            ("stopped", ["SWEET PM8005TA V775: stopped=1 streak=3 inv=3 oob=0 d=4"]),
            ("err", ["SWEET PM8005TA V775: ok=0 err=no_valid_pm8005ta d=2"]),
            ("bad_ptype_01", ["SWEET PM8005TA V775: ok=1 id=01/08 rev=1.0 sts=00 rt=00 stg=0 alm=0 en=1 sd=81/00 thr=115C asd=1 p=1 d=0"]),
            ("bad_ptype", ["SWEET PM8005TA V775: ok=1 id=1c/08 rev=1.0 sts=00 rt=00 stg=0 alm=0 en=1 sd=81/00 thr=115C asd=1 p=1 d=0"]),
            ("bad_psub_00", ["SWEET PM8005TA V775: ok=1 id=09/00 rev=1.0 sts=00 rt=00 stg=0 alm=0 en=1 sd=81/00 thr=115C asd=1 p=1 d=0"]),
            ("bus_stuck_high", ["SWEET PM8005TA V775: ok=1 id=09/08 rev=1.0 sts=ff rt=ff stg=3 alm=1 en=1 sd=ff/ff thr=135C asd=1 p=1 d=0"]),
            ("stg_oob", ["SWEET PM8005TA V775: ok=1 id=09/08 rev=1.0 sts=00 rt=00 stg=4 alm=0 en=1 sd=81/00 thr=115C asd=1 p=1 d=0"]),
            ("thr_oob", ["SWEET PM8005TA V775: ok=1 id=09/08 rev=1.0 sts=00 rt=00 stg=0 alm=0 en=1 sd=81/00 thr=95C asd=1 p=1 d=0"]),
            ("malformed", ["SWEET PM8005TA V775: garbage"]),
            ("reg_zero", ["SWEET PERIPH V740B: pm8005gpio=1 adctm=1 lpglut=1 fgmemif=1 fgbattsoc=1 fgbattinfo=1 pm8005s1=1 pm8005ta=0", "SWEET PM8005TA V775: ok=1 id=09/08 rev=1.0 sts=00 rt=00 stg=0 alm=0 en=1 sd=81/00 thr=115C asd=1 p=1 d=0"]),
            ("non_monotonic", [
                "SWEET PM8005TA V775: ok=1 id=09/08 rev=1.0 sts=00 rt=00 stg=0 alm=0 en=1 sd=81/00 thr=115C asd=1 p=2 d=0",
                "SWEET PM8005TA V775: ok=1 id=09/08 rev=1.0 sts=00 rt=00 stg=0 alm=0 en=1 sd=81/00 thr=115C asd=1 p=2 d=0",
            ]),
        ]
        for label, bad in fault_cases:
            with self.subTest(fault=label):
                self.assertEqual(
                    verifier.verify_log_bytes(to_bytes(bad), modes=("v775-pm8005ta",))["verdict"],
                    "FAIL",
                )

        byp = [
            f"SWEET LOOP LIVE proto=1 token={TOKEN} sweetpm8005ta=0",
            "SWEET PM8005TA V775: bypassed=1 arg=sweetpm8005ta=0",
            "VERMEER DEBUG: K70DBG004 events=10 tx=500 rx=0 log=500 dropped=0",
            f"SWEET LOOP RETURN END token={TOKEN}",
        ]
        self.assertEqual(
            verifier.verify_log_bytes(to_bytes(byp), modes=("v775-pm8005ta",))["verdict"], "FAIL"
        )
        self.assertEqual(
            verifier.verify_log_bytes(
                to_bytes(byp), modes=("v775-pm8005ta",), allow_v775_pm8005ta_bypass=True
            )["verdict"],
            "PASS",
        )


    def test_126_v775_cli_modes_and_v775_shorthand(self) -> None:
        base: list[str] = []
        for l in make_golden_combined_lines():
            if l.startswith("SWEET PERIPH V740:"):
                base.append(
                    "SWEET PERIPH V740: dt_hap=1 hap=1 rgb=1 hall=1 tsens=1 cpufreq=1 pwr=1 rtc=1 vreg=1 pmicgpio=1 vadc=1 tempalarm=1 coincell=1 revid=1 bcl=1 typec=1 flash=1 batif=1 dcin=1 chgr=1 rradc=1 pon=1 pdphy=1 wled=1 lpg=1 qnovo=1 misc=1 pmipon=1 smbmisc=1 otg=1"
                )
                base.append("SWEET PERIPH V740B: pm8005gpio=1 adctm=1 lpglut=1 fgmemif=1 fgbattsoc=1 fgbattinfo=1 pm8005s1=1 pm8005ta=1")
            else:
                base.append(l)
        lines = base[:-1] + [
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
            base[-1],
        ]
        with tempfile.TemporaryDirectory() as td:
            logp = Path(td) / "serial.raw.log"
            logp.write_bytes(to_bytes(lines))
            out = io.StringIO()
            with redirect_stdout(out):
                rc = verifier.main(["--log", str(logp), "--v775"])
            self.assertEqual(rc, 0)
            rep = json.loads(out.getvalue())
            self.assertEqual(rep["verdict"], "PASS", rep["regressions"])
            self.assertEqual(rep["summary"]["total"], 45)
            self.assertIn("pm8005ta_v775", rep["checks"])
            self.assertTrue(rep["checks"]["pm8005ta_v775"]["metrics"]["pm8005ta_registered"])
            reg = rep["checks"]["periph_iokit_services"]["metrics"]["registration"]
            self.assertEqual(reg.get("pm8005s1"), 1)
            self.assertEqual(reg.get("pm8005ta"), 1)

    def test_127_v776_pmi8998ta_nominal_states_and_faults(self) -> None:
        lines = [
            f"SWEET LOOP LIVE proto=1 token={TOKEN}",
            "SWEET PERIPH V740: dt_hap=1 hap=1 rgb=1 hall=1 tsens=1 cpufreq=1 pwr=1 rtc=1 vreg=1 pmicgpio=1 vadc=1 tempalarm=1 coincell=1 revid=1 bcl=1 typec=1 flash=1 batif=1 dcin=1 chgr=1 rradc=1 pon=1 pdphy=1 wled=1 lpg=1 qnovo=1 misc=1 pmipon=1 smbmisc=1 otg=1",
            "SWEET PERIPH V740B: pm8005gpio=1 adctm=1 lpglut=1 fgmemif=1 fgbattsoc=1 fgbattinfo=1 pm8005s1=1 pm8005ta=1 pmi8998ta=1",
            "SWEET PMI8998TA V776: ok=1 id=09/08 rev=1.0 sts=00 rt=00 stg=0 alm=0 en=1 sd=81/00 thr=115C asd=1 p=1 d=0",
            "SWEET PMI8998TA V776: ok=1 id=09/09 rev=1.0 sts=01 rt=01 stg=1 alm=1 en=1 sd=02/00 thr=125C asd=0 p=4 d=0",
            "VERMEER DEBUG: K70DBG004 events=10 tx=500 rx=0 log=500 dropped=0",
            f"SWEET LOOP RETURN END token={TOKEN}",
        ]
        rep = verifier.verify_log_bytes(to_bytes(lines), modes=("v776-pmi8998ta",))
        self.assertEqual(rep["verdict"], "PASS", rep["regressions"])
        m = rep["checks"]["pmi8998ta_v776"]["metrics"]
        self.assertTrue(m["pmi8998ta_registered"])
        self.assertEqual(m["sample_count"], 2)
        self.assertEqual(m["inv"], 0)
        self.assertEqual(m["oob"], 0)
        self.assertEqual(m["max_poll"], 4)
        self.assertEqual(m["last_sample"]["thr_c"], 125)
        self.assertEqual(m["last_sample"]["stg"], 1)

        fault_cases = [
            ("missing", [f"SWEET LOOP LIVE proto=1 token={TOKEN}", f"SWEET LOOP RETURN END token={TOKEN}"]),
            ("stopped", ["SWEET PMI8998TA V776: stopped=1 streak=3 inv=3 oob=0 d=4"]),
            ("err", ["SWEET PMI8998TA V776: ok=0 err=no_valid_pmi8998ta d=2"]),
            ("bad_ptype_01", ["SWEET PMI8998TA V776: ok=1 id=01/08 rev=1.0 sts=00 rt=00 stg=0 alm=0 en=1 sd=81/00 thr=115C asd=1 p=1 d=0"]),
            ("bad_ptype", ["SWEET PMI8998TA V776: ok=1 id=1c/08 rev=1.0 sts=00 rt=00 stg=0 alm=0 en=1 sd=81/00 thr=115C asd=1 p=1 d=0"]),
            ("bad_psub_00", ["SWEET PMI8998TA V776: ok=1 id=09/00 rev=1.0 sts=00 rt=00 stg=0 alm=0 en=1 sd=81/00 thr=115C asd=1 p=1 d=0"]),
            ("bus_stuck_high", ["SWEET PMI8998TA V776: ok=1 id=09/08 rev=1.0 sts=ff rt=ff stg=3 alm=1 en=1 sd=ff/ff thr=135C asd=1 p=1 d=0"]),
            ("stg_oob", ["SWEET PMI8998TA V776: ok=1 id=09/08 rev=1.0 sts=00 rt=00 stg=4 alm=0 en=1 sd=81/00 thr=115C asd=1 p=1 d=0"]),
            ("thr_oob", ["SWEET PMI8998TA V776: ok=1 id=09/08 rev=1.0 sts=00 rt=00 stg=0 alm=0 en=1 sd=81/00 thr=95C asd=1 p=1 d=0"]),
            ("malformed", ["SWEET PMI8998TA V776: garbage"]),
            ("reg_zero", ["SWEET PERIPH V740B: pm8005gpio=1 adctm=1 lpglut=1 fgmemif=1 fgbattsoc=1 fgbattinfo=1 pm8005s1=1 pm8005ta=1 pmi8998ta=0", "SWEET PMI8998TA V776: ok=1 id=09/08 rev=1.0 sts=00 rt=00 stg=0 alm=0 en=1 sd=81/00 thr=115C asd=1 p=1 d=0"]),
            ("non_monotonic", [
                "SWEET PMI8998TA V776: ok=1 id=09/08 rev=1.0 sts=00 rt=00 stg=0 alm=0 en=1 sd=81/00 thr=115C asd=1 p=2 d=0",
                "SWEET PMI8998TA V776: ok=1 id=09/08 rev=1.0 sts=00 rt=00 stg=0 alm=0 en=1 sd=81/00 thr=115C asd=1 p=2 d=0",
            ]),
        ]
        for label, bad in fault_cases:
            with self.subTest(fault=label):
                self.assertEqual(
                    verifier.verify_log_bytes(to_bytes(bad), modes=("v776-pmi8998ta",))["verdict"],
                    "FAIL",
                )

        byp = [
            f"SWEET LOOP LIVE proto=1 token={TOKEN} sweetpmi8998ta=0",
            "SWEET PMI8998TA V776: bypassed=1 arg=sweetpmi8998ta=0",
            "VERMEER DEBUG: K70DBG004 events=10 tx=500 rx=0 log=500 dropped=0",
            f"SWEET LOOP RETURN END token={TOKEN}",
        ]
        self.assertEqual(
            verifier.verify_log_bytes(to_bytes(byp), modes=("v776-pmi8998ta",))["verdict"], "FAIL"
        )
        self.assertEqual(
            verifier.verify_log_bytes(
                to_bytes(byp), modes=("v776-pmi8998ta",), allow_v776_pmi8998ta_bypass=True
            )["verdict"],
            "PASS",
        )

    def test_128_v776_cli_modes_and_v776_shorthand(self) -> None:
        base: list[str] = []
        for l in make_golden_combined_lines():
            if l.startswith("SWEET PERIPH V740:"):
                base.append(
                    "SWEET PERIPH V740: dt_hap=1 hap=1 rgb=1 hall=1 tsens=1 cpufreq=1 pwr=1 rtc=1 vreg=1 pmicgpio=1 vadc=1 tempalarm=1 coincell=1 revid=1 bcl=1 typec=1 flash=1 batif=1 dcin=1 chgr=1 rradc=1 pon=1 pdphy=1 wled=1 lpg=1 qnovo=1 misc=1 pmipon=1 smbmisc=1 otg=1"
                )
                base.append("SWEET PERIPH V740B: pm8005gpio=1 adctm=1 lpglut=1 fgmemif=1 fgbattsoc=1 fgbattinfo=1 pm8005s1=1 pm8005ta=1 pmi8998ta=1")
            else:
                base.append(l)
        lines = base[:-1] + [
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
            base[-1],
        ]
        with tempfile.TemporaryDirectory() as td:
            logp = Path(td) / "serial.raw.log"
            logp.write_bytes(to_bytes(lines))
            out = io.StringIO()
            with redirect_stdout(out):
                rc = verifier.main(["--log", str(logp), "--v776"])
            self.assertEqual(rc, 0)
            rep = json.loads(out.getvalue())
            self.assertEqual(rep["verdict"], "PASS", rep["regressions"])
            self.assertEqual(rep["summary"]["total"], 46)
            self.assertIn("pmi8998ta_v776", rep["checks"])
            self.assertTrue(rep["checks"]["pmi8998ta_v776"]["metrics"]["pmi8998ta_registered"])
            reg = rep["checks"]["periph_iokit_services"]["metrics"]["registration"]
            self.assertEqual(reg.get("pm8005s1"), 1)
            self.assertEqual(reg.get("pm8005ta"), 1)
            self.assertEqual(reg.get("pmi8998ta"), 1)


    def test_129_v777_pm8998ta_nominal_states_and_faults(self) -> None:
        lines = [
            f"SWEET LOOP LIVE proto=1 token={TOKEN}",
            "SWEET PERIPH V740: dt_hap=1 hap=1 rgb=1 hall=1 tsens=1 cpufreq=1 pwr=1 rtc=1 vreg=1 pmicgpio=1 vadc=1 tempalarm=1 coincell=1 revid=1 bcl=1 typec=1 flash=1 batif=1 dcin=1 chgr=1 rradc=1 pon=1 pdphy=1 wled=1 lpg=1 qnovo=1 misc=1 pmipon=1 smbmisc=1 otg=1",
            "SWEET PERIPH V740B: pm8005gpio=1 adctm=1 lpglut=1 fgmemif=1 fgbattsoc=1 fgbattinfo=1 pm8005s1=1 pm8005ta=1 pmi8998ta=1 pm8998ta=1",
            "SWEET PM8998TA V777: ok=1 id=09/08 rev=1.0 sts=00 rt=00 stg=0 alm=0 en=1 sd=81/00 thr=115C asd=1 p=1 d=0",
            "SWEET PM8998TA V777: ok=1 id=09/09 rev=1.0 sts=01 rt=01 stg=1 alm=1 en=1 sd=02/00 thr=125C asd=0 p=4 d=0",
            "VERMEER DEBUG: K70DBG004 events=10 tx=500 rx=0 log=500 dropped=0",
            f"SWEET LOOP RETURN END token={TOKEN}",
        ]
        rep = verifier.verify_log_bytes(to_bytes(lines), modes=("v777-pm8998ta",))
        self.assertEqual(rep["verdict"], "PASS", rep["regressions"])
        m = rep["checks"]["pm8998ta_v777"]["metrics"]
        self.assertTrue(m["pm8998ta_registered"])
        self.assertEqual(m["sample_count"], 2)
        self.assertEqual(m["inv"], 0)
        self.assertEqual(m["oob"], 0)
        self.assertEqual(m["max_poll"], 4)
        self.assertEqual(m["last_sample"]["thr_c"], 125)
        self.assertEqual(m["last_sample"]["stg"], 1)

        fault_cases = [
            ("missing", [f"SWEET LOOP LIVE proto=1 token={TOKEN}", f"SWEET LOOP RETURN END token={TOKEN}"]),
            ("stopped", ["SWEET PM8998TA V777: stopped=1 streak=3 inv=3 oob=0 d=4"]),
            ("err", ["SWEET PM8998TA V777: ok=0 err=no_valid_pm8998ta d=2"]),
            ("bad_ptype_01", ["SWEET PM8998TA V777: ok=1 id=01/08 rev=1.0 sts=00 rt=00 stg=0 alm=0 en=1 sd=81/00 thr=115C asd=1 p=1 d=0"]),
            ("bad_ptype", ["SWEET PM8998TA V777: ok=1 id=1c/08 rev=1.0 sts=00 rt=00 stg=0 alm=0 en=1 sd=81/00 thr=115C asd=1 p=1 d=0"]),
            ("bad_psub_00", ["SWEET PM8998TA V777: ok=1 id=09/00 rev=1.0 sts=00 rt=00 stg=0 alm=0 en=1 sd=81/00 thr=115C asd=1 p=1 d=0"]),
            ("bus_stuck_high", ["SWEET PM8998TA V777: ok=1 id=09/08 rev=1.0 sts=ff rt=ff stg=3 alm=1 en=1 sd=ff/ff thr=135C asd=1 p=1 d=0"]),
            ("stg_oob", ["SWEET PM8998TA V777: ok=1 id=09/08 rev=1.0 sts=00 rt=00 stg=4 alm=0 en=1 sd=81/00 thr=115C asd=1 p=1 d=0"]),
            ("thr_oob", ["SWEET PM8998TA V777: ok=1 id=09/08 rev=1.0 sts=00 rt=00 stg=0 alm=0 en=1 sd=81/00 thr=95C asd=1 p=1 d=0"]),
            ("malformed", ["SWEET PM8998TA V777: garbage"]),
            ("reg_zero", ["SWEET PERIPH V740B: pm8005gpio=1 adctm=1 lpglut=1 fgmemif=1 fgbattsoc=1 fgbattinfo=1 pm8005s1=1 pm8005ta=1 pmi8998ta=1 pm8998ta=0", "SWEET PM8998TA V777: ok=1 id=09/08 rev=1.0 sts=00 rt=00 stg=0 alm=0 en=1 sd=81/00 thr=115C asd=1 p=1 d=0"]),
            ("non_monotonic", [
                "SWEET PM8998TA V777: ok=1 id=09/08 rev=1.0 sts=00 rt=00 stg=0 alm=0 en=1 sd=81/00 thr=115C asd=1 p=2 d=0",
                "SWEET PM8998TA V777: ok=1 id=09/08 rev=1.0 sts=00 rt=00 stg=0 alm=0 en=1 sd=81/00 thr=115C asd=1 p=2 d=0",
            ]),
        ]
        for label, bad in fault_cases:
            with self.subTest(fault=label):
                self.assertEqual(
                    verifier.verify_log_bytes(to_bytes(bad), modes=("v777-pm8998ta",))["verdict"],
                    "FAIL",
                )

        byp = [
            f"SWEET LOOP LIVE proto=1 token={TOKEN} sweetpm8998ta=0",
            "SWEET PM8998TA V777: bypassed=1 arg=sweetpm8998ta=0",
            "VERMEER DEBUG: K70DBG004 events=10 tx=500 rx=0 log=500 dropped=0",
            f"SWEET LOOP RETURN END token={TOKEN}",
        ]
        self.assertEqual(
            verifier.verify_log_bytes(to_bytes(byp), modes=("v777-pm8998ta",))["verdict"], "FAIL"
        )
        self.assertEqual(
            verifier.verify_log_bytes(
                to_bytes(byp), modes=("v777-pm8998ta",), allow_v777_pm8998ta_bypass=True
            )["verdict"],
            "PASS",
        )

    def test_130_v777_cli_modes_and_v777_shorthand(self) -> None:
        base: list[str] = []
        for l in make_golden_combined_lines():
            if l.startswith("SWEET PERIPH V740:"):
                base.append(
                    "SWEET PERIPH V740: dt_hap=1 hap=1 rgb=1 hall=1 tsens=1 cpufreq=1 pwr=1 rtc=1 vreg=1 pmicgpio=1 vadc=1 tempalarm=1 coincell=1 revid=1 bcl=1 typec=1 flash=1 batif=1 dcin=1 chgr=1 rradc=1 pon=1 pdphy=1 wled=1 lpg=1 qnovo=1 misc=1 pmipon=1 smbmisc=1 otg=1"
                )
                base.append("SWEET PERIPH V740B: pm8005gpio=1 adctm=1 lpglut=1 fgmemif=1 fgbattsoc=1 fgbattinfo=1 pm8005s1=1 pm8005ta=1 pmi8998ta=1 pm8998ta=1")
            else:
                base.append(l)
        lines = base[:-1] + [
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
            base[-1],
        ]
        with tempfile.TemporaryDirectory() as td:
            logp = Path(td) / "serial.raw.log"
            logp.write_bytes(to_bytes(lines))
            out = io.StringIO()
            with redirect_stdout(out):
                rc = verifier.main(["--log", str(logp), "--v777"])
            self.assertEqual(rc, 0)
            rep = json.loads(out.getvalue())
            self.assertEqual(rep["verdict"], "PASS", rep["regressions"])
            self.assertEqual(rep["summary"]["total"], 47)
            self.assertIn("pm8998ta_v777", rep["checks"])
            self.assertTrue(rep["checks"]["pm8998ta_v777"]["metrics"]["pm8998ta_registered"])
            reg = rep["checks"]["periph_iokit_services"]["metrics"]["registration"]
            self.assertEqual(reg.get("pm8005s1"), 1)
            self.assertEqual(reg.get("pm8005ta"), 1)
            self.assertEqual(reg.get("pmi8998ta"), 1)
            self.assertEqual(reg.get("pm8998ta"), 1)

    def test_131_v778_pm8998s10_nominal_states_and_faults(self) -> None:
        lines = [
            f"SWEET LOOP LIVE proto=1 token={TOKEN}",
            "SWEET PERIPH V740: dt_hap=1 hap=1 rgb=1 hall=1 tsens=1 cpufreq=1 pwr=1 rtc=1 vreg=1 pmicgpio=1 vadc=1 tempalarm=1 coincell=1 revid=1 bcl=1 typec=1 flash=1 batif=1 dcin=1 chgr=1 rradc=1 pon=1 pdphy=1 wled=1 lpg=1 qnovo=1 misc=1 pmipon=1 smbmisc=1 otg=1",
            "SWEET PERIPH V740B: pm8005gpio=1 adctm=1 lpglut=1 fgmemif=1 fgbattsoc=1 fgbattinfo=1 pm8005s1=1 pm8005ta=1 pmi8998ta=1 pm8998ta=1 pm8998s10=1",
            "SWEET PM8998S10 V778: ok=1 id=1c/0a rev=0.1 sts=84 en=1 vok=1 mode=06 vset=752mV p=1 d=0",
            "SWEET PM8998S10 V778: ok=1 id=03/01 rev=1.0 sts=80 en=1 vok=1 mode=07 vset=912mV p=4 d=0",
            "VERMEER DEBUG: K70DBG004 events=10 tx=500 rx=0 log=500 dropped=0",
            f"SWEET LOOP RETURN END token={TOKEN}",
        ]
        rep = verifier.verify_log_bytes(to_bytes(lines), modes=("v778-pm8998s10",))
        self.assertEqual(rep["verdict"], "PASS", rep["regressions"])
        m = rep["checks"]["pm8998s10_v778"]["metrics"]
        self.assertTrue(m["pm8998s10_registered"])
        self.assertEqual(m["sample_count"], 2)
        self.assertEqual(m["inv"], 0)
        self.assertEqual(m["oob"], 0)
        self.assertEqual(m["max_poll"], 4)
        self.assertEqual(m["last_sample"]["vset_mv"], 912)
        self.assertEqual(m["last_sample"]["mode"], "07")

        fault_cases = [
            ("missing", [f"SWEET LOOP LIVE proto=1 token={TOKEN}", f"SWEET LOOP RETURN END token={TOKEN}"]),
            ("stopped", ["SWEET PM8998S10 V778: stopped=1 streak=3 inv=3 oob=0 d=4"]),
            ("err", ["SWEET PM8998S10 V778: ok=0 err=no_valid_pm8998s10 d=2"]),
            ("bad_ptype_09", ["SWEET PM8998S10 V778: ok=1 id=09/0a rev=0.1 sts=84 en=1 vok=1 mode=06 vset=752mV p=1 d=0"]),
            ("bad_psub_00", ["SWEET PM8998S10 V778: ok=1 id=1c/00 rev=0.1 sts=84 en=1 vok=1 mode=06 vset=752mV p=1 d=0"]),
            ("bus_stuck_high", ["SWEET PM8998S10 V778: ok=1 id=1c/0a rev=0.1 sts=ff en=1 vok=1 mode=ff vset=752mV p=1 d=0"]),
            ("vset_low_oob", ["SWEET PM8998S10 V778: ok=1 id=1c/0a rev=0.1 sts=84 en=1 vok=1 mode=06 vset=499mV p=1 d=0"]),
            ("vset_high_oob", ["SWEET PM8998S10 V778: ok=1 id=1c/0a rev=0.1 sts=84 en=1 vok=1 mode=06 vset=1201mV p=1 d=0"]),
            ("malformed", ["SWEET PM8998S10 V778: garbage"]),
            ("reg_zero", ["SWEET PERIPH V740B: pm8005gpio=1 adctm=1 lpglut=1 fgmemif=1 fgbattsoc=1 fgbattinfo=1 pm8005s1=1 pm8005ta=1 pmi8998ta=1 pm8998ta=1 pm8998s10=0", "SWEET PM8998S10 V778: ok=1 id=1c/0a rev=0.1 sts=84 en=1 vok=1 mode=06 vset=752mV p=1 d=0"]),
            ("non_monotonic", [
                "SWEET PM8998S10 V778: ok=1 id=1c/0a rev=0.1 sts=84 en=1 vok=1 mode=06 vset=752mV p=2 d=0",
                "SWEET PM8998S10 V778: ok=1 id=1c/0a rev=0.1 sts=84 en=1 vok=1 mode=06 vset=752mV p=2 d=0",
            ]),
        ]
        for label, bad in fault_cases:
            with self.subTest(fault=label):
                self.assertEqual(
                    verifier.verify_log_bytes(to_bytes(bad), modes=("v778-pm8998s10",))["verdict"],
                    "FAIL",
                )

        byp = [
            f"SWEET LOOP LIVE proto=1 token={TOKEN} sweetpm8998s10=0",
            "SWEET PM8998S10 V778: bypassed=1 arg=sweetpm8998s10=0",
            "VERMEER DEBUG: K70DBG004 events=10 tx=500 rx=0 log=500 dropped=0",
            f"SWEET LOOP RETURN END token={TOKEN}",
        ]
        self.assertEqual(
            verifier.verify_log_bytes(to_bytes(byp), modes=("v778-pm8998s10",))["verdict"], "FAIL"
        )
        self.assertEqual(
            verifier.verify_log_bytes(
                to_bytes(byp), modes=("v778-pm8998s10",), allow_v778_pm8998s10_bypass=True
            )["verdict"],
            "PASS",
        )

    def test_132_v778_cli_modes_and_v778_shorthand(self) -> None:
        base: list[str] = []
        for l in make_golden_combined_lines():
            if l.startswith("SWEET PERIPH V740:"):
                base.append(
                    "SWEET PERIPH V740: dt_hap=1 hap=1 rgb=1 hall=1 tsens=1 cpufreq=1 pwr=1 rtc=1 vreg=1 pmicgpio=1 vadc=1 tempalarm=1 coincell=1 revid=1 bcl=1 typec=1 flash=1 batif=1 dcin=1 chgr=1 rradc=1 pon=1 pdphy=1 wled=1 lpg=1 qnovo=1 misc=1 pmipon=1 smbmisc=1 otg=1"
                )
                base.append("SWEET PERIPH V740B: pm8005gpio=1 adctm=1 lpglut=1 fgmemif=1 fgbattsoc=1 fgbattinfo=1 pm8005s1=1 pm8005ta=1 pmi8998ta=1 pm8998ta=1 pm8998s10=1")
            else:
                base.append(l)
        lines = base[:-1] + [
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
            base[-1],
        ]
        with tempfile.TemporaryDirectory() as td:
            logp = Path(td) / "serial.raw.log"
            logp.write_bytes(to_bytes(lines))
            out = io.StringIO()
            with redirect_stdout(out):
                rc = verifier.main(["--log", str(logp), "--v778"])
            self.assertEqual(rc, 0)
            rep = json.loads(out.getvalue())
            self.assertEqual(rep["verdict"], "PASS", rep["regressions"])
            self.assertEqual(rep["summary"]["total"], 48)
            self.assertIn("pm8998s10_v778", rep["checks"])
            self.assertTrue(rep["checks"]["pm8998s10_v778"]["metrics"]["pm8998s10_registered"])
            reg = rep["checks"]["periph_iokit_services"]["metrics"]["registration"]
            self.assertEqual(reg.get("pm8005s1"), 1)
            self.assertEqual(reg.get("pm8005ta"), 1)
            self.assertEqual(reg.get("pmi8998ta"), 1)
            self.assertEqual(reg.get("pm8998ta"), 1)
            self.assertEqual(reg.get("pm8998s10"), 1)

    def test_133_v779_pm8998s13_nominal_states_and_faults(self) -> None:
        lines = [
            f"SWEET LOOP LIVE proto=1 token={TOKEN}",
            "SWEET PERIPH V740: dt_hap=1 hap=1 rgb=1 hall=1 tsens=1 cpufreq=1 pwr=1 rtc=1 vreg=1 pmicgpio=1 vadc=1 tempalarm=1 coincell=1 revid=1 bcl=1 typec=1 flash=1 batif=1 dcin=1 chgr=1 rradc=1 pon=1 pdphy=1 wled=1 lpg=1 qnovo=1 misc=1 pmipon=1 smbmisc=1 otg=1",
            "SWEET PERIPH V740B: pm8005gpio=1 adctm=1 lpglut=1 fgmemif=1 fgbattsoc=1 fgbattinfo=1 pm8005s1=1 pm8005ta=1 pmi8998ta=1 pm8998ta=1 pm8998s10=1 pm8998s13=1",
            "SWEET PM8998S13 V779: ok=1 id=1c/0a rev=0.1 sts=84 en=1 vok=1 mode=06 vset=752mV p=1 d=0",
            "SWEET PM8998S13 V779: ok=1 id=03/01 rev=1.0 sts=80 en=1 vok=1 mode=07 vset=912mV p=4 d=0",
            "VERMEER DEBUG: K70DBG004 events=10 tx=500 rx=0 log=500 dropped=0",
            f"SWEET LOOP RETURN END token={TOKEN}",
        ]
        rep = verifier.verify_log_bytes(to_bytes(lines), modes=("v779-pm8998s13",))
        self.assertEqual(rep["verdict"], "PASS", rep["regressions"])
        m = rep["checks"]["pm8998s13_v779"]["metrics"]
        self.assertTrue(m["pm8998s13_registered"])
        self.assertEqual(m["sample_count"], 2)
        self.assertEqual(m["inv"], 0)
        self.assertEqual(m["oob"], 0)
        self.assertEqual(m["max_poll"], 4)
        self.assertEqual(m["last_sample"]["vset_mv"], 912)
        self.assertEqual(m["last_sample"]["mode"], "07")

        fault_cases = [
            ("missing", [f"SWEET LOOP LIVE proto=1 token={TOKEN}", f"SWEET LOOP RETURN END token={TOKEN}"]),
            ("stopped", ["SWEET PM8998S13 V779: stopped=1 streak=3 inv=3 oob=0 d=4"]),
            ("err", ["SWEET PM8998S13 V779: ok=0 err=no_valid_pm8998s13 d=2"]),
            ("bad_ptype_09", ["SWEET PM8998S13 V779: ok=1 id=09/0a rev=0.1 sts=84 en=1 vok=1 mode=06 vset=752mV p=1 d=0"]),
            ("bad_psub_00", ["SWEET PM8998S13 V779: ok=1 id=1c/00 rev=0.1 sts=84 en=1 vok=1 mode=06 vset=752mV p=1 d=0"]),
            ("bus_stuck_high", ["SWEET PM8998S13 V779: ok=1 id=1c/0a rev=0.1 sts=ff en=1 vok=1 mode=ff vset=752mV p=1 d=0"]),
            ("vset_low_oob", ["SWEET PM8998S13 V779: ok=1 id=1c/0a rev=0.1 sts=84 en=1 vok=1 mode=06 vset=499mV p=1 d=0"]),
            ("vset_high_oob", ["SWEET PM8998S13 V779: ok=1 id=1c/0a rev=0.1 sts=84 en=1 vok=1 mode=06 vset=1301mV p=1 d=0"]),
            ("malformed", ["SWEET PM8998S13 V779: garbage"]),
            ("reg_zero", ["SWEET PERIPH V740B: pm8005gpio=1 adctm=1 lpglut=1 fgmemif=1 fgbattsoc=1 fgbattinfo=1 pm8005s1=1 pm8005ta=1 pmi8998ta=1 pm8998ta=1 pm8998s10=1 pm8998s13=0", "SWEET PM8998S13 V779: ok=1 id=1c/0a rev=0.1 sts=84 en=1 vok=1 mode=06 vset=752mV p=1 d=0"]),
            ("non_monotonic", [
                "SWEET PM8998S13 V779: ok=1 id=1c/0a rev=0.1 sts=84 en=1 vok=1 mode=06 vset=752mV p=2 d=0",
                "SWEET PM8998S13 V779: ok=1 id=1c/0a rev=0.1 sts=84 en=1 vok=1 mode=06 vset=752mV p=2 d=0",
            ]),
        ]
        for label, bad in fault_cases:
            with self.subTest(fault=label):
                self.assertEqual(
                    verifier.verify_log_bytes(to_bytes(bad), modes=("v779-pm8998s13",))["verdict"],
                    "FAIL",
                )

        byp = [
            f"SWEET LOOP LIVE proto=1 token={TOKEN} sweetpm8998s13=0",
            "SWEET PM8998S13 V779: bypassed=1 arg=sweetpm8998s13=0",
            "VERMEER DEBUG: K70DBG004 events=10 tx=500 rx=0 log=500 dropped=0",
            f"SWEET LOOP RETURN END token={TOKEN}",
        ]
        self.assertEqual(
            verifier.verify_log_bytes(to_bytes(byp), modes=("v779-pm8998s13",))["verdict"], "FAIL"
        )
        self.assertEqual(
            verifier.verify_log_bytes(
                to_bytes(byp), modes=("v779-pm8998s13",), allow_v779_pm8998s13_bypass=True
            )["verdict"],
            "PASS",
        )

    def test_134_v779_cli_modes_and_v779_shorthand(self) -> None:
        base: list[str] = []
        for l in make_golden_combined_lines():
            if l.startswith("SWEET PERIPH V740:"):
                base.append(
                    "SWEET PERIPH V740: dt_hap=1 hap=1 rgb=1 hall=1 tsens=1 cpufreq=1 pwr=1 rtc=1 vreg=1 pmicgpio=1 vadc=1 tempalarm=1 coincell=1 revid=1 bcl=1 typec=1 flash=1 batif=1 dcin=1 chgr=1 rradc=1 pon=1 pdphy=1 wled=1 lpg=1 qnovo=1 misc=1 pmipon=1 smbmisc=1 otg=1"
                )
                base.append("SWEET PERIPH V740B: pm8005gpio=1 adctm=1 lpglut=1 fgmemif=1 fgbattsoc=1 fgbattinfo=1 pm8005s1=1 pm8005ta=1 pmi8998ta=1 pm8998ta=1 pm8998s10=1 pm8998s13=1")
            else:
                base.append(l)
        lines = base[:-1] + [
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
            base[-1],
        ]
        with tempfile.TemporaryDirectory() as td:
            logp = Path(td) / "serial.raw.log"
            logp.write_bytes(to_bytes(lines))
            out = io.StringIO()
            with redirect_stdout(out):
                rc = verifier.main(["--log", str(logp), "--v779"])
            self.assertEqual(rc, 0)
            rep = json.loads(out.getvalue())
            self.assertEqual(rep["verdict"], "PASS", rep["regressions"])
            self.assertEqual(rep["summary"]["total"], 49)
            self.assertIn("pm8998s13_v779", rep["checks"])
            self.assertTrue(rep["checks"]["pm8998s13_v779"]["metrics"]["pm8998s13_registered"])
            reg = rep["checks"]["periph_iokit_services"]["metrics"]["registration"]
            self.assertEqual(reg.get("pm8005s1"), 1)
            self.assertEqual(reg.get("pm8005ta"), 1)
            self.assertEqual(reg.get("pmi8998ta"), 1)
            self.assertEqual(reg.get("pm8998ta"), 1)
            self.assertEqual(reg.get("pm8998s10"), 1)
            self.assertEqual(reg.get("pm8998s13"), 1)


    def test_135_v780_pmi8998ibb_nominal_states_and_faults(self) -> None:
        lines = [
            f"SWEET LOOP LIVE proto=1 token={TOKEN}",
            "SWEET PERIPH V740: dt_hap=1 hap=1 rgb=1 hall=1 tsens=1 cpufreq=1 pwr=1 rtc=1 vreg=1 pmicgpio=1 vadc=1 tempalarm=1 coincell=1 revid=1 bcl=1 typec=1 flash=1 batif=1 dcin=1 chgr=1 rradc=1 pon=1 pdphy=1 wled=1 lpg=1 qnovo=1 misc=1 pmipon=1 smbmisc=1 otg=1",
            "SWEET PERIPH V740B: pm8005gpio=1 adctm=1 lpglut=1 fgmemif=1 fgbattsoc=1 fgbattinfo=1 pm8005s1=1 pm8005ta=1 pmi8998ta=1 pm8998ta=1 pm8998s10=1 pm8998s13=1 pmi8998ibb=1",
            "SWEET PMI8998IBB V780: ok=1 id=20/03 rev=1.1 sts=80 en=1 vok=1 sc=0 rdy=1 vset=5600mV p=1 d=0",
            "SWEET PMI8998IBB V780: ok=1 id=20/03 rev=1.1 sts=00 en=0 vok=0 sc=0 rdy=1 vset=5500mV p=4 d=0",
            "VERMEER DEBUG: K70DBG004 events=10 tx=500 rx=0 log=500 dropped=0",
            f"SWEET LOOP RETURN END token={TOKEN}",
        ]
        rep = verifier.verify_log_bytes(to_bytes(lines), modes=("v780-pmi8998ibb",))
        self.assertEqual(rep["verdict"], "PASS", rep["regressions"])
        m = rep["checks"]["pmi8998ibb_v780"]["metrics"]
        self.assertTrue(m["pmi8998ibb_registered"])
        self.assertEqual(m["sample_count"], 2)
        self.assertEqual(m["inv"], 0)
        self.assertEqual(m["oob"], 0)
        self.assertEqual(m["max_poll"], 4)
        self.assertEqual(m["last_sample"]["vset_mv"], 5500)
        self.assertEqual(m["last_sample"]["sc"], 0)

        fault_cases = [
            ("missing", [f"SWEET LOOP LIVE proto=1 token={TOKEN}", f"SWEET LOOP RETURN END token={TOKEN}"]),
            ("stopped", ["SWEET PMI8998IBB V780: stopped=1 streak=3 inv=3 oob=0 d=4"]),
            ("err", ["SWEET PMI8998IBB V780: ok=0 err=no_valid_pmi8998ibb d=2"]),
            ("bad_ptype_00", ["SWEET PMI8998IBB V780: ok=1 id=00/03 rev=1.1 sts=80 en=1 vok=1 sc=0 rdy=1 vset=5600mV p=1 d=0"]),
            ("bad_psub_ff", ["SWEET PMI8998IBB V780: ok=1 id=20/ff rev=1.1 sts=80 en=1 vok=1 sc=0 rdy=1 vset=5600mV p=1 d=0"]),
            ("short_circuit", ["SWEET PMI8998IBB V780: ok=1 id=20/03 rev=1.1 sts=c0 en=1 vok=1 sc=1 rdy=1 vset=5600mV p=1 d=0"]),
            ("bus_stuck_high", ["SWEET PMI8998IBB V780: ok=1 id=20/03 rev=1.1 sts=ff en=1 vok=1 sc=1 rdy=1 vset=5600mV p=1 d=0"]),
            ("vset_low_oob", ["SWEET PMI8998IBB V780: ok=1 id=20/03 rev=1.1 sts=80 en=1 vok=1 sc=0 rdy=1 vset=1300mV p=1 d=0"]),
            ("vset_high_oob", ["SWEET PMI8998IBB V780: ok=1 id=20/03 rev=1.1 sts=80 en=1 vok=1 sc=0 rdy=1 vset=7800mV p=1 d=0"]),
            ("malformed", ["SWEET PMI8998IBB V780: garbage"]),
            ("reg_zero", ["SWEET PERIPH V740B: pm8005gpio=1 adctm=1 lpglut=1 fgmemif=1 fgbattsoc=1 fgbattinfo=1 pm8005s1=1 pm8005ta=1 pmi8998ta=1 pm8998ta=1 pm8998s10=1 pm8998s13=1 pmi8998ibb=0", "SWEET PMI8998IBB V780: ok=1 id=20/03 rev=1.1 sts=80 en=1 vok=1 sc=0 rdy=1 vset=5600mV p=1 d=0"]),
            ("non_monotonic", [
                "SWEET PMI8998IBB V780: ok=1 id=20/03 rev=1.1 sts=80 en=1 vok=1 sc=0 rdy=1 vset=5600mV p=2 d=0",
                "SWEET PMI8998IBB V780: ok=1 id=20/03 rev=1.1 sts=80 en=1 vok=1 sc=0 rdy=1 vset=5600mV p=2 d=0",
            ]),
        ]
        for label, bad in fault_cases:
            with self.subTest(fault=label):
                self.assertEqual(
                    verifier.verify_log_bytes(to_bytes(bad), modes=("v780-pmi8998ibb",))["verdict"],
                    "FAIL",
                )

        byp = [
            f"SWEET LOOP LIVE proto=1 token={TOKEN} sweetpmi8998ibb=0",
            "SWEET PMI8998IBB V780: bypassed=1 arg=sweetpmi8998ibb=0",
            "VERMEER DEBUG: K70DBG004 events=10 tx=500 rx=0 log=500 dropped=0",
            f"SWEET LOOP RETURN END token={TOKEN}",
        ]
        self.assertEqual(
            verifier.verify_log_bytes(to_bytes(byp), modes=("v780-pmi8998ibb",))["verdict"], "FAIL"
        )
        self.assertEqual(
            verifier.verify_log_bytes(
                to_bytes(byp), modes=("v780-pmi8998ibb",), allow_v780_pmi8998ibb_bypass=True
            )["verdict"],
            "PASS",
        )

    def test_136_v780_cli_modes_and_v780_shorthand(self) -> None:
        base: list[str] = []
        for l in make_golden_combined_lines():
            if l.startswith("SWEET PERIPH V740:"):
                base.append(
                    "SWEET PERIPH V740: dt_hap=1 hap=1 rgb=1 hall=1 tsens=1 cpufreq=1 pwr=1 rtc=1 vreg=1 pmicgpio=1 vadc=1 tempalarm=1 coincell=1 revid=1 bcl=1 typec=1 flash=1 batif=1 dcin=1 chgr=1 rradc=1 pon=1 pdphy=1 wled=1 lpg=1 qnovo=1 misc=1 pmipon=1 smbmisc=1 otg=1"
                )
                base.append("SWEET PERIPH V740B: pm8005gpio=1 adctm=1 lpglut=1 fgmemif=1 fgbattsoc=1 fgbattinfo=1 pm8005s1=1 pm8005ta=1 pmi8998ta=1 pm8998ta=1 pm8998s10=1 pm8998s13=1 pmi8998ibb=1")
            else:
                base.append(l)
        lines = base[:-1] + [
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
            base[-1],
        ]
        with tempfile.TemporaryDirectory() as td:
            logp = Path(td) / "serial.raw.log"
            logp.write_bytes(to_bytes(lines))
            out = io.StringIO()
            with redirect_stdout(out):
                rc = verifier.main(["--log", str(logp), "--v780"])
            self.assertEqual(rc, 0)
            rep = json.loads(out.getvalue())
            self.assertEqual(rep["verdict"], "PASS", rep["regressions"])
            self.assertEqual(rep["summary"]["total"], 50)
            self.assertIn("pmi8998ibb_v780", rep["checks"])
            self.assertTrue(rep["checks"]["pmi8998ibb_v780"]["metrics"]["pmi8998ibb_registered"])
            reg = rep["checks"]["periph_iokit_services"]["metrics"]["registration"]
            self.assertEqual(reg.get("pm8998s13"), 1)
            self.assertEqual(reg.get("pmi8998ibb"), 1)


    def test_137_v781_pmi8998lab_nominal_states_and_faults(self) -> None:
        lines = [
            f"SWEET LOOP LIVE proto=1 token={TOKEN}",
            "SWEET PERIPH V740: dt_hap=1 hap=1 rgb=1 hall=1 tsens=1 cpufreq=1 pwr=1 rtc=1 vreg=1 pmicgpio=1 vadc=1 tempalarm=1 coincell=1 revid=1 bcl=1 typec=1 flash=1 batif=1 dcin=1 chgr=1 rradc=1 pon=1 pdphy=1 wled=1 lpg=1 qnovo=1 misc=1 pmipon=1 smbmisc=1 otg=1",
            "SWEET PERIPH V740B: pm8005gpio=1 adctm=1 lpglut=1 fgmemif=1 fgbattsoc=1 fgbattinfo=1 pm8005s1=1 pm8005ta=1 pmi8998ta=1 pm8998ta=1 pm8998s10=1 pm8998s13=1 pmi8998ibb=1 pmi8998lab=1",
            "SWEET PMI8998LAB V781: ok=1 id=24/01 rev=1.1 sts=80 en=1 vok=1 sc=0 rdy=1 vset=5500mV p=1 d=0",
            "SWEET PMI8998LAB V781: ok=1 id=24/01 rev=1.1 sts=00 en=0 vok=0 sc=0 rdy=1 vset=5600mV p=4 d=0",
            "VERMEER DEBUG: K70DBG004 events=10 tx=500 rx=0 log=500 dropped=0",
            f"SWEET LOOP RETURN END token={TOKEN}",
        ]
        rep = verifier.verify_log_bytes(to_bytes(lines), modes=("v781-pmi8998lab",))
        self.assertEqual(rep["verdict"], "PASS", rep["regressions"])
        m = rep["checks"]["pmi8998lab_v781"]["metrics"]
        self.assertTrue(m["pmi8998lab_registered"])
        self.assertEqual(m["sample_count"], 2)
        self.assertEqual(m["inv"], 0)
        self.assertEqual(m["oob"], 0)
        self.assertEqual(m["max_poll"], 4)
        self.assertEqual(m["last_sample"]["vset_mv"], 5600)
        self.assertEqual(m["last_sample"]["sc"], 0)

        fault_cases = [
            ("missing", [f"SWEET LOOP LIVE proto=1 token={TOKEN}", f"SWEET LOOP RETURN END token={TOKEN}"]),
            ("stopped", ["SWEET PMI8998LAB V781: stopped=1 streak=3 inv=3 oob=0 d=4"]),
            ("err", ["SWEET PMI8998LAB V781: ok=0 err=no_valid_pmi8998lab d=2"]),
            ("bad_ptype_00", ["SWEET PMI8998LAB V781: ok=1 id=00/01 rev=1.1 sts=80 en=1 vok=1 sc=0 rdy=1 vset=5500mV p=1 d=0"]),
            ("bad_psub_ff", ["SWEET PMI8998LAB V781: ok=1 id=24/ff rev=1.1 sts=80 en=1 vok=1 sc=0 rdy=1 vset=5500mV p=1 d=0"]),
            ("short_circuit", ["SWEET PMI8998LAB V781: ok=1 id=24/01 rev=1.1 sts=c0 en=1 vok=1 sc=1 rdy=1 vset=5500mV p=1 d=0"]),
            ("bus_stuck_high", ["SWEET PMI8998LAB V781: ok=1 id=24/01 rev=1.1 sts=ff en=1 vok=1 sc=1 rdy=1 vset=5500mV p=1 d=0"]),
            ("vset_low_oob", ["SWEET PMI8998LAB V781: ok=1 id=24/01 rev=1.1 sts=80 en=1 vok=1 sc=0 rdy=1 vset=4500mV p=1 d=0"]),
            ("vset_high_oob", ["SWEET PMI8998LAB V781: ok=1 id=24/01 rev=1.1 sts=80 en=1 vok=1 sc=0 rdy=1 vset=6200mV p=1 d=0"]),
            ("malformed", ["SWEET PMI8998LAB V781: garbage"]),
            ("reg_zero", ["SWEET PERIPH V740B: pm8005gpio=1 adctm=1 lpglut=1 fgmemif=1 fgbattsoc=1 fgbattinfo=1 pm8005s1=1 pm8005ta=1 pmi8998ta=1 pm8998ta=1 pm8998s10=1 pm8998s13=1 pmi8998ibb=1 pmi8998lab=0", "SWEET PMI8998LAB V781: ok=1 id=24/01 rev=1.1 sts=80 en=1 vok=1 sc=0 rdy=1 vset=5500mV p=1 d=0"]),
            ("non_monotonic", [
                "SWEET PMI8998LAB V781: ok=1 id=24/01 rev=1.1 sts=80 en=1 vok=1 sc=0 rdy=1 vset=5500mV p=2 d=0",
                "SWEET PMI8998LAB V781: ok=1 id=24/01 rev=1.1 sts=80 en=1 vok=1 sc=0 rdy=1 vset=5500mV p=2 d=0",
            ]),
        ]
        for label, bad in fault_cases:
            with self.subTest(fault=label):
                self.assertEqual(
                    verifier.verify_log_bytes(to_bytes(bad), modes=("v781-pmi8998lab",))["verdict"],
                    "FAIL",
                )

        byp = [
            f"SWEET LOOP LIVE proto=1 token={TOKEN} sweetpmi8998lab=0",
            "SWEET PMI8998LAB V781: bypassed=1 arg=sweetpmi8998lab=0",
            "VERMEER DEBUG: K70DBG004 events=10 tx=500 rx=0 log=500 dropped=0",
            f"SWEET LOOP RETURN END token={TOKEN}",
        ]
        self.assertEqual(
            verifier.verify_log_bytes(to_bytes(byp), modes=("v781-pmi8998lab",))["verdict"], "FAIL"
        )
        self.assertEqual(
            verifier.verify_log_bytes(
                to_bytes(byp), modes=("v781-pmi8998lab",), allow_v781_pmi8998lab_bypass=True
            )["verdict"],
            "PASS",
        )

    def test_138_v781_cli_modes_and_v781_shorthand(self) -> None:
        base: list[str] = []
        for l in make_golden_combined_lines():
            if l.startswith("SWEET PERIPH V740:"):
                base.append(
                    "SWEET PERIPH V740: dt_hap=1 hap=1 rgb=1 hall=1 tsens=1 cpufreq=1 pwr=1 rtc=1 vreg=1 pmicgpio=1 vadc=1 tempalarm=1 coincell=1 revid=1 bcl=1 typec=1 flash=1 batif=1 dcin=1 chgr=1 rradc=1 pon=1 pdphy=1 wled=1 lpg=1 qnovo=1 misc=1 pmipon=1 smbmisc=1 otg=1"
                )
                base.append("SWEET PERIPH V740B: pm8005gpio=1 adctm=1 lpglut=1 fgmemif=1 fgbattsoc=1 fgbattinfo=1 pm8005s1=1 pm8005ta=1 pmi8998ta=1 pm8998ta=1 pm8998s10=1 pm8998s13=1 pmi8998ibb=1 pmi8998lab=1")
            else:
                base.append(l)
        lines = base[:-1] + [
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
            base[-1],
        ]
        with tempfile.TemporaryDirectory() as td:
            logp = Path(td) / "serial.raw.log"
            logp.write_bytes(to_bytes(lines))
            out = io.StringIO()
            with redirect_stdout(out):
                rc = verifier.main(["--log", str(logp), "--v781"])
            self.assertEqual(rc, 0)
            rep = json.loads(out.getvalue())
            self.assertEqual(rep["verdict"], "PASS", rep["regressions"])
            self.assertEqual(rep["summary"]["total"], 51)
            self.assertIn("pmi8998lab_v781", rep["checks"])
            self.assertTrue(rep["checks"]["pmi8998lab_v781"]["metrics"]["pmi8998lab_registered"])
            reg = rep["checks"]["periph_iokit_services"]["metrics"]["registration"]
            self.assertEqual(reg.get("pmi8998ibb"), 1)
            self.assertEqual(reg.get("pmi8998lab"), 1)


    def test_139_v782_pmi8998triled_nominal_states_and_faults(self) -> None:
        lines = [
            f"SWEET LOOP LIVE proto=1 token={TOKEN}",
            "SWEET PERIPH V740: dt_hap=1 hap=1 rgb=1 hall=1 tsens=1 cpufreq=1 pwr=1 rtc=1 vreg=1 pmicgpio=1 vadc=1 tempalarm=1 coincell=1 revid=1 bcl=1 typec=1 flash=1 batif=1 dcin=1 chgr=1 rradc=1 pon=1 pdphy=1 wled=1 lpg=1 qnovo=1 misc=1 pmipon=1 smbmisc=1 otg=1",
            "SWEET PERIPH V740B: pm8005gpio=1 adctm=1 lpglut=1 fgmemif=1 fgbattsoc=1 fgbattinfo=1 pm8005s1=1 pm8005ta=1 pmi8998ta=1 pm8998ta=1 pm8998s10=1 pm8998s13=1 pmi8998ibb=1 pmi8998lab=1 pmi8998triled=1",
            "SWEET PMI8998TRILED V782: ok=1 id=19/00 rev=2.1 sts=00 src=01 en=00 r=0 g=0 b=0 p=1 d=0",
            "SWEET PMI8998TRILED V782: ok=1 id=19/00 rev=2.1 sts=00 src=01 en=a0 r=1 g=0 b=1 p=4 d=0",
            "VERMEER DEBUG: K70DBG004 events=10 tx=500 rx=0 log=500 dropped=0",
            f"SWEET LOOP RETURN END token={TOKEN}",
        ]
        rep = verifier.verify_log_bytes(to_bytes(lines), modes=("v782-pmi8998triled",))
        self.assertEqual(rep["verdict"], "PASS", rep["regressions"])
        m = rep["checks"]["pmi8998triled_v782"]["metrics"]
        self.assertTrue(m["pmi8998triled_registered"])
        self.assertEqual(m["sample_count"], 2)
        self.assertEqual(m["inv"], 0)
        self.assertEqual(m["oob"], 0)
        self.assertEqual(m["max_poll"], 4)
        self.assertEqual(m["last_sample"]["r"], 1)
        self.assertEqual(m["last_sample"]["g"], 0)
        self.assertEqual(m["last_sample"]["b"], 1)

        fault_cases = [
            ("missing", [f"SWEET LOOP LIVE proto=1 token={TOKEN}", f"SWEET LOOP RETURN END token={TOKEN}"]),
            ("stopped", ["SWEET PMI8998TRILED V782: stopped=1 streak=3 inv=3 oob=0 d=4"]),
            ("err", ["SWEET PMI8998TRILED V782: ok=0 err=no_valid_pmi8998triled d=2"]),
            ("bad_ptype_00", ["SWEET PMI8998TRILED V782: ok=1 id=00/00 rev=2.1 sts=00 src=01 en=00 r=0 g=0 b=0 p=1 d=0"]),
            ("bad_psub_ff", ["SWEET PMI8998TRILED V782: ok=1 id=19/ff rev=2.1 sts=00 src=01 en=00 r=0 g=0 b=0 p=1 d=0"]),
            ("bus_stuck_high", ["SWEET PMI8998TRILED V782: ok=1 id=19/00 rev=2.1 sts=ff src=ff en=ff r=1 g=1 b=1 p=1 d=0"]),
            ("rev_oob", ["SWEET PMI8998TRILED V782: ok=1 id=19/00 rev=16.1 sts=00 src=01 en=00 r=0 g=0 b=0 p=1 d=0"]),
            ("malformed", ["SWEET PMI8998TRILED V782: garbage"]),
            ("reg_zero", ["SWEET PERIPH V740B: pm8005gpio=1 adctm=1 lpglut=1 fgmemif=1 fgbattsoc=1 fgbattinfo=1 pm8005s1=1 pm8005ta=1 pmi8998ta=1 pm8998ta=1 pm8998s10=1 pm8998s13=1 pmi8998ibb=1 pmi8998lab=1 pmi8998triled=0", "SWEET PMI8998TRILED V782: ok=1 id=19/00 rev=2.1 sts=00 src=01 en=00 r=0 g=0 b=0 p=1 d=0"]),
            ("non_monotonic", [
                "SWEET PMI8998TRILED V782: ok=1 id=19/00 rev=2.1 sts=00 src=01 en=00 r=0 g=0 b=0 p=2 d=0",
                "SWEET PMI8998TRILED V782: ok=1 id=19/00 rev=2.1 sts=00 src=01 en=00 r=0 g=0 b=0 p=2 d=0",
            ]),
        ]
        for label, bad in fault_cases:
            with self.subTest(fault=label):
                self.assertEqual(
                    verifier.verify_log_bytes(to_bytes(bad), modes=("v782-pmi8998triled",))["verdict"],
                    "FAIL",
                )

        byp = [
            f"SWEET LOOP LIVE proto=1 token={TOKEN} sweetpmi8998triled=0",
            "SWEET PMI8998TRILED V782: bypassed=1 arg=sweetpmi8998triled=0",
            "VERMEER DEBUG: K70DBG004 events=10 tx=500 rx=0 log=500 dropped=0",
            f"SWEET LOOP RETURN END token={TOKEN}",
        ]
        self.assertEqual(
            verifier.verify_log_bytes(to_bytes(byp), modes=("v782-pmi8998triled",))["verdict"], "FAIL"
        )
        self.assertEqual(
            verifier.verify_log_bytes(
                to_bytes(byp), modes=("v782-pmi8998triled",), allow_v782_pmi8998triled_bypass=True
            )["verdict"],
            "PASS",
        )

    def test_140_v782_cli_modes_and_v782_shorthand(self) -> None:
        base: list[str] = []
        for l in make_golden_combined_lines():
            if l.startswith("SWEET PERIPH V740:"):
                base.append(
                    "SWEET PERIPH V740: dt_hap=1 hap=1 rgb=1 hall=1 tsens=1 cpufreq=1 pwr=1 rtc=1 vreg=1 pmicgpio=1 vadc=1 tempalarm=1 coincell=1 revid=1 bcl=1 typec=1 flash=1 batif=1 dcin=1 chgr=1 rradc=1 pon=1 pdphy=1 wled=1 lpg=1 qnovo=1 misc=1 pmipon=1 smbmisc=1 otg=1"
                )
                base.append("SWEET PERIPH V740B: pm8005gpio=1 adctm=1 lpglut=1 fgmemif=1 fgbattsoc=1 fgbattinfo=1 pm8005s1=1 pm8005ta=1 pmi8998ta=1 pm8998ta=1 pm8998s10=1 pm8998s13=1 pmi8998ibb=1 pmi8998lab=1 pmi8998triled=1")
            else:
                base.append(l)
        lines = base[:-1] + [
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
            base[-1],
        ]
        with tempfile.TemporaryDirectory() as td:
            logp = Path(td) / "serial.raw.log"
            logp.write_bytes(to_bytes(lines))
            out = io.StringIO()
            with redirect_stdout(out):
                rc = verifier.main(["--log", str(logp), "--v782"])
            self.assertEqual(rc, 0)
            rep = json.loads(out.getvalue())
            self.assertEqual(rep["verdict"], "PASS", rep["regressions"])
            self.assertEqual(rep["summary"]["total"], 52)
            self.assertIn("pmi8998triled_v782", rep["checks"])
            self.assertTrue(rep["checks"]["pmi8998triled_v782"]["metrics"]["pmi8998triled_registered"])
            reg = rep["checks"]["periph_iokit_services"]["metrics"]["registration"]
            self.assertEqual(reg.get("pmi8998lab"), 1)
            self.assertEqual(reg.get("pmi8998triled"), 1)


    def test_141_v783_pmi8998hap_nominal_states_and_faults(self) -> None:
        lines = [
            f"SWEET LOOP LIVE proto=1 token={TOKEN}",
            "SWEET PERIPH V740: dt_hap=1 hap=1 rgb=1 hall=1 tsens=1 cpufreq=1 pwr=1 rtc=1 vreg=1 pmicgpio=1 vadc=1 tempalarm=1 coincell=1 revid=1 bcl=1 typec=1 flash=1 batif=1 dcin=1 chgr=1 rradc=1 pon=1 pdphy=1 wled=1 lpg=1 qnovo=1 misc=1 pmipon=1 smbmisc=1 otg=1",
            "SWEET PERIPH V740B: pm8005gpio=1 adctm=1 lpglut=1 fgmemif=1 fgbattsoc=1 fgbattinfo=1 pm8005s1=1 pm8005ta=1 pmi8998ta=1 pm8998ta=1 pm8998s10=1 pm8998s13=1 pmi8998ibb=1 pmi8998lab=1 pmi8998triled=1 pmi8998hap=1",
            "SWEET PMI8998HAP V783: ok=1 id=1b/01 rev=2.1 sts=00 en=00 act=00 vm=1a il=0f h_en=0 lra=1 p=1 d=0",
            "SWEET PMI8998HAP V783: ok=1 id=1b/01 rev=2.1 sts=02 en=80 act=00 vm=1a il=0f h_en=1 lra=1 p=4 d=0",
            "VERMEER DEBUG: K70DBG004 events=10 tx=500 rx=0 log=500 dropped=0",
            f"SWEET LOOP RETURN END token={TOKEN}",
        ]
        rep = verifier.verify_log_bytes(to_bytes(lines), modes=("v783-pmi8998hap",))
        self.assertEqual(rep["verdict"], "PASS", rep["regressions"])
        m = rep["checks"]["pmi8998hap_v783"]["metrics"]
        self.assertTrue(m["pmi8998hap_registered"])
        self.assertEqual(m["sample_count"], 2)
        self.assertEqual(m["inv"], 0)
        self.assertEqual(m["oob"], 0)
        self.assertEqual(m["max_poll"], 4)
        self.assertEqual(m["last_sample"]["h_en"], 1)
        self.assertEqual(m["last_sample"]["lra"], 1)

        fault_cases = [
            ("missing", [f"SWEET LOOP LIVE proto=1 token={TOKEN}", f"SWEET LOOP RETURN END token={TOKEN}"]),
            ("stopped", ["SWEET PMI8998HAP V783: stopped=1 streak=3 inv=3 oob=0 d=4"]),
            ("err", ["SWEET PMI8998HAP V783: ok=0 err=no_valid_pmi8998hap d=2"]),
            ("bad_ptype_00", ["SWEET PMI8998HAP V783: ok=1 id=00/01 rev=2.1 sts=00 en=00 act=00 vm=1a il=0f h_en=0 lra=1 p=1 d=0"]),
            ("bad_psub_ff", ["SWEET PMI8998HAP V783: ok=1 id=1b/ff rev=2.1 sts=00 en=00 act=00 vm=1a il=0f h_en=0 lra=1 p=1 d=0"]),
            ("bus_stuck_high", ["SWEET PMI8998HAP V783: ok=1 id=1b/01 rev=2.1 sts=ff en=ff act=ff vm=ff il=ff h_en=1 lra=0 p=1 d=0"]),
            ("rev_oob", ["SWEET PMI8998HAP V783: ok=1 id=1b/01 rev=16.1 sts=00 en=00 act=00 vm=1a il=0f h_en=0 lra=1 p=1 d=0"]),
            ("malformed", ["SWEET PMI8998HAP V783: garbage"]),
            ("reg_zero", ["SWEET PERIPH V740B: pm8005gpio=1 adctm=1 lpglut=1 fgmemif=1 fgbattsoc=1 fgbattinfo=1 pm8005s1=1 pm8005ta=1 pmi8998ta=1 pm8998ta=1 pm8998s10=1 pm8998s13=1 pmi8998ibb=1 pmi8998lab=1 pmi8998triled=1 pmi8998hap=0", "SWEET PMI8998HAP V783: ok=1 id=1b/01 rev=2.1 sts=00 en=00 act=00 vm=1a il=0f h_en=0 lra=1 p=1 d=0"]),
            ("non_monotonic", [
                "SWEET PMI8998HAP V783: ok=1 id=1b/01 rev=2.1 sts=00 en=00 act=00 vm=1a il=0f h_en=0 lra=1 p=2 d=0",
                "SWEET PMI8998HAP V783: ok=1 id=1b/01 rev=2.1 sts=00 en=00 act=00 vm=1a il=0f h_en=0 lra=1 p=2 d=0",
            ]),
        ]
        for label, bad in fault_cases:
            with self.subTest(fault=label):
                self.assertEqual(
                    verifier.verify_log_bytes(to_bytes(bad), modes=("v783-pmi8998hap",))["verdict"],
                    "FAIL",
                )

        byp = [
            f"SWEET LOOP LIVE proto=1 token={TOKEN} sweetpmi8998hap=0",
            "SWEET PMI8998HAP V783: bypassed=1 arg=sweetpmi8998hap=0",
            "VERMEER DEBUG: K70DBG004 events=10 tx=500 rx=0 log=500 dropped=0",
            f"SWEET LOOP RETURN END token={TOKEN}",
        ]
        self.assertEqual(
            verifier.verify_log_bytes(to_bytes(byp), modes=("v783-pmi8998hap",))["verdict"], "FAIL"
        )
        self.assertEqual(
            verifier.verify_log_bytes(
                to_bytes(byp), modes=("v783-pmi8998hap",), allow_v783_pmi8998hap_bypass=True
            )["verdict"],
            "PASS",
        )

    def test_142_v783_cli_modes_and_v783_shorthand(self) -> None:
        base: list[str] = []
        for l in make_golden_combined_lines():
            if l.startswith("SWEET PERIPH V740:"):
                base.append(
                    "SWEET PERIPH V740: dt_hap=1 hap=1 rgb=1 hall=1 tsens=1 cpufreq=1 pwr=1 rtc=1 vreg=1 pmicgpio=1 vadc=1 tempalarm=1 coincell=1 revid=1 bcl=1 typec=1 flash=1 batif=1 dcin=1 chgr=1 rradc=1 pon=1 pdphy=1 wled=1 lpg=1 qnovo=1 misc=1 pmipon=1 smbmisc=1 otg=1"
                )
                base.append("SWEET PERIPH V740B: pm8005gpio=1 adctm=1 lpglut=1 fgmemif=1 fgbattsoc=1 fgbattinfo=1 pm8005s1=1 pm8005ta=1 pmi8998ta=1 pm8998ta=1 pm8998s10=1 pm8998s13=1 pmi8998ibb=1 pmi8998lab=1 pmi8998triled=1 pmi8998hap=1")
            else:
                base.append(l)
        lines = base[:-1] + [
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
            base[-1],
        ]
        with tempfile.TemporaryDirectory() as td:
            logp = Path(td) / "serial.raw.log"
            logp.write_bytes(to_bytes(lines))
            out = io.StringIO()
            with redirect_stdout(out):
                rc = verifier.main(["--log", str(logp), "--v783"])
            self.assertEqual(rc, 0)
            rep = json.loads(out.getvalue())
            self.assertEqual(rep["verdict"], "PASS", rep["regressions"])
            self.assertEqual(rep["summary"]["total"], 53)
            self.assertIn("pmi8998hap_v783", rep["checks"])
            self.assertTrue(rep["checks"]["pmi8998hap_v783"]["metrics"]["pmi8998hap_registered"])
            reg = rep["checks"]["periph_iokit_services"]["metrics"]["registration"]
            self.assertEqual(reg.get("pmi8998triled"), 1)
            self.assertEqual(reg.get("pmi8998hap"), 1)



    def test_143_v784_pm8998gpio2_nominal_states_and_faults(self) -> None:
        lines = [
            f"SWEET LOOP LIVE proto=1 token={TOKEN}",
            "SWEET PERIPH V740: dt_hap=1 hap=1 rgb=1 hall=1 tsens=1 cpufreq=1 pwr=1 rtc=1 vreg=1 pmicgpio=1 vadc=1 tempalarm=1 coincell=1 revid=1 bcl=1 typec=1 flash=1 batif=1 dcin=1 chgr=1 rradc=1 pon=1 pdphy=1 wled=1 lpg=1 qnovo=1 misc=1 pmipon=1 smbmisc=1 otg=1",
            "SWEET PERIPH V740B: pm8005gpio=1 adctm=1 lpglut=1 fgmemif=1 fgbattsoc=1 fgbattinfo=1 pm8005s1=1 pm8005ta=1 pmi8998ta=1 pm8998ta=1 pm8998s10=1 pm8998s13=1 pmi8998ibb=1 pmi8998lab=1 pmi8998triled=1 pmi8998hap=1 pm8998gpio2=1",
            "SWEET PM8998GPIO2 V784: ok=1 id=10/09 rev=2.1 sts=00 rt=00 mode=00 vin=00 pull=00 en=00 p=1 d=0",
            "SWEET PM8998GPIO2 V784: ok=1 id=10/09 rev=2.1 sts=01 rt=01 mode=10 vin=00 pull=00 en=80 p=4 d=0",
            "VERMEER DEBUG: K70DBG004 events=10 tx=500 rx=0 log=500 dropped=0",
            f"SWEET LOOP RETURN END token={TOKEN}",
        ]
        rep = verifier.verify_log_bytes(to_bytes(lines), modes=("v784-pm8998gpio2",))
        self.assertEqual(rep["verdict"], "PASS", rep["regressions"])
        m = rep["checks"]["pm8998gpio2_v784"]["metrics"]
        self.assertTrue(m["pm8998gpio2_registered"])
        self.assertEqual(m["sample_count"], 2)
        self.assertEqual(m["inv"], 0)
        self.assertEqual(m["oob"], 0)
        self.assertEqual(m["max_poll"], 4)
        self.assertEqual(m["last_sample"]["sts"], "01")
        self.assertEqual(m["last_sample"]["en"], "80")

        fault_cases = [
            ("missing", [f"SWEET LOOP LIVE proto=1 token={TOKEN}", f"SWEET LOOP RETURN END token={TOKEN}"]),
            ("stopped", ["SWEET PM8998GPIO2 V784: stopped=1 streak=3 inv=3 oob=0 d=4"]),
            ("err", ["SWEET PM8998GPIO2 V784: ok=0 err=no_valid_pm8998gpio2 d=2"]),
            ("bad_ptype_00", ["SWEET PM8998GPIO2 V784: ok=1 id=00/09 rev=2.1 sts=00 rt=00 mode=00 vin=00 pull=00 en=00 p=1 d=0"]),
            ("bad_psub_ff", ["SWEET PM8998GPIO2 V784: ok=1 id=10/ff rev=2.1 sts=00 rt=00 mode=00 vin=00 pull=00 en=00 p=1 d=0"]),
            ("bus_stuck_high", ["SWEET PM8998GPIO2 V784: ok=1 id=10/09 rev=2.1 sts=ff rt=ff mode=ff vin=ff pull=ff en=ff p=1 d=0"]),
            ("rev_oob", ["SWEET PM8998GPIO2 V784: ok=1 id=10/09 rev=16.1 sts=00 rt=00 mode=00 vin=00 pull=00 en=00 p=1 d=0"]),
            ("malformed", ["SWEET PM8998GPIO2 V784: garbage"]),
            ("reg_zero", ["SWEET PERIPH V740B: pm8005gpio=1 adctm=1 lpglut=1 fgmemif=1 fgbattsoc=1 fgbattinfo=1 pm8005s1=1 pm8005ta=1 pmi8998ta=1 pm8998ta=1 pm8998s10=1 pm8998s13=1 pmi8998ibb=1 pmi8998lab=1 pmi8998triled=1 pmi8998hap=1 pm8998gpio2=0", "SWEET PM8998GPIO2 V784: ok=1 id=10/09 rev=2.1 sts=00 rt=00 mode=00 vin=00 pull=00 en=00 p=1 d=0"]),
            ("non_monotonic", [
                "SWEET PM8998GPIO2 V784: ok=1 id=10/09 rev=2.1 sts=00 rt=00 mode=00 vin=00 pull=00 en=00 p=2 d=0",
                "SWEET PM8998GPIO2 V784: ok=1 id=10/09 rev=2.1 sts=00 rt=00 mode=00 vin=00 pull=00 en=00 p=2 d=0",
            ]),
        ]
        for label, bad in fault_cases:
            with self.subTest(fault=label):
                self.assertEqual(
                    verifier.verify_log_bytes(to_bytes(bad), modes=("v784-pm8998gpio2",))["verdict"],
                    "FAIL",
                )

        byp = [
            f"SWEET LOOP LIVE proto=1 token={TOKEN} sweetpm8998gpio2=0",
            "SWEET PM8998GPIO2 V784: bypassed=1 arg=sweetpm8998gpio2=0",
            "VERMEER DEBUG: K70DBG004 events=10 tx=500 rx=0 log=500 dropped=0",
            f"SWEET LOOP RETURN END token={TOKEN}",
        ]
        self.assertEqual(
            verifier.verify_log_bytes(to_bytes(byp), modes=("v784-pm8998gpio2",))["verdict"], "FAIL"
        )
        self.assertEqual(
            verifier.verify_log_bytes(
                to_bytes(byp), modes=("v784-pm8998gpio2",), allow_v784_pm8998gpio2_bypass=True
            )["verdict"],
            "PASS",
        )

    def test_144_v784_cli_modes_and_v784_shorthand(self) -> None:
        base: list[str] = []
        for l in make_golden_combined_lines():
            if l.startswith("SWEET PERIPH V740:"):
                base.append(
                    "SWEET PERIPH V740: dt_hap=1 hap=1 rgb=1 hall=1 tsens=1 cpufreq=1 pwr=1 rtc=1 vreg=1 pmicgpio=1 vadc=1 tempalarm=1 coincell=1 revid=1 bcl=1 typec=1 flash=1 batif=1 dcin=1 chgr=1 rradc=1 pon=1 pdphy=1 wled=1 lpg=1 qnovo=1 misc=1 pmipon=1 smbmisc=1 otg=1"
                )
                base.append("SWEET PERIPH V740B: pm8005gpio=1 adctm=1 lpglut=1 fgmemif=1 fgbattsoc=1 fgbattinfo=1 pm8005s1=1 pm8005ta=1 pmi8998ta=1 pm8998ta=1 pm8998s10=1 pm8998s13=1 pmi8998ibb=1 pmi8998lab=1 pmi8998triled=1 pmi8998hap=1 pm8998gpio2=1")
            else:
                base.append(l)
        lines = base[:-1] + [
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
            base[-1],
        ]
        with tempfile.TemporaryDirectory() as td:
            logp = Path(td) / "serial.raw.log"
            logp.write_bytes(to_bytes(lines))
            out = io.StringIO()
            with redirect_stdout(out):
                rc = verifier.main(["--log", str(logp), "--v784"])
            self.assertEqual(rc, 0)
            rep = json.loads(out.getvalue())
            self.assertEqual(rep["verdict"], "PASS", rep["regressions"])
            self.assertEqual(rep["summary"]["total"], 54)
            self.assertIn("pm8998gpio2_v784", rep["checks"])
            self.assertTrue(rep["checks"]["pm8998gpio2_v784"]["metrics"]["pm8998gpio2_registered"])
            reg = rep["checks"]["periph_iokit_services"]["metrics"]["registration"]
            self.assertEqual(reg.get("pmi8998hap"), 1)
            self.assertEqual(reg.get("pm8998gpio2"), 1)


    def test_145_v785_pm8998gpio7_nominal_states_and_faults(self) -> None:
        lines = [
            f"SWEET LOOP LIVE proto=1 token={TOKEN}",
            "SWEET PERIPH V740: dt_hap=1 hap=1 rgb=1 hall=1 tsens=1 cpufreq=1 pwr=1 rtc=1 vreg=1 pmicgpio=1 vadc=1 tempalarm=1 coincell=1 revid=1 bcl=1 typec=1 flash=1 batif=1 dcin=1 chgr=1 rradc=1 pon=1 pdphy=1 wled=1 lpg=1 qnovo=1 misc=1 pmipon=1 smbmisc=1 otg=1",
            "SWEET PERIPH V740B: pm8005gpio=1 adctm=1 lpglut=1 fgmemif=1 fgbattsoc=1 fgbattinfo=1 pm8005s1=1 pm8005ta=1 pmi8998ta=1 pm8998ta=1 pm8998s10=1 pm8998s13=1 pmi8998ibb=1 pmi8998lab=1 pmi8998triled=1 pmi8998hap=1 pm8998gpio2=1 pm8998gpio7=1",
            "SWEET PM8998GPIO7 V785: ok=1 id=10/10 rev=2.1 sts=00 rt=00 mode=00 vin=00 pull=00 en=80 p=1 d=0",
            "SWEET PM8998GPIO7 V785: ok=1 id=10/10 rev=2.1 sts=01 rt=01 mode=10 vin=00 pull=00 en=00 p=4 d=0",
            "VERMEER DEBUG: K70DBG004 events=10 tx=500 rx=0 log=500 dropped=0",
            f"SWEET LOOP RETURN END token={TOKEN}",
        ]
        rep = verifier.verify_log_bytes(to_bytes(lines), modes=("v785-pm8998gpio7",))
        self.assertEqual(rep["verdict"], "PASS", rep["regressions"])
        m = rep["checks"]["pm8998gpio7_v785"]["metrics"]
        self.assertTrue(m["pm8998gpio7_registered"])
        self.assertEqual(m["sample_count"], 2)
        self.assertEqual(m["inv"], 0)
        self.assertEqual(m["oob"], 0)
        self.assertEqual(m["max_poll"], 4)
        self.assertEqual(m["last_sample"]["sts"], "01")
        self.assertEqual(m["last_sample"]["en"], "00")

        fault_cases = [
            ("missing", [f"SWEET LOOP LIVE proto=1 token={TOKEN}", f"SWEET LOOP RETURN END token={TOKEN}"]),
            ("stopped", ["SWEET PM8998GPIO7 V785: stopped=1 streak=3 inv=3 oob=0 d=4"]),
            ("err", ["SWEET PM8998GPIO7 V785: ok=0 err=no_valid_pm8998gpio7 d=2"]),
            ("bad_ptype_00", ["SWEET PM8998GPIO7 V785: ok=1 id=00/10 rev=2.1 sts=00 rt=00 mode=00 vin=00 pull=00 en=80 p=1 d=0"]),
            ("bad_psub_ff", ["SWEET PM8998GPIO7 V785: ok=1 id=10/ff rev=2.1 sts=00 rt=00 mode=00 vin=00 pull=00 en=80 p=1 d=0"]),
            ("bus_stuck_high", ["SWEET PM8998GPIO7 V785: ok=1 id=10/10 rev=2.1 sts=ff rt=ff mode=ff vin=ff pull=ff en=ff p=1 d=0"]),
            ("rev_oob", ["SWEET PM8998GPIO7 V785: ok=1 id=10/10 rev=16.1 sts=00 rt=00 mode=00 vin=00 pull=00 en=80 p=1 d=0"]),
            ("malformed", ["SWEET PM8998GPIO7 V785: garbage"]),
            ("reg_zero", ["SWEET PERIPH V740B: pm8005gpio=1 adctm=1 lpglut=1 fgmemif=1 fgbattsoc=1 fgbattinfo=1 pm8005s1=1 pm8005ta=1 pmi8998ta=1 pm8998ta=1 pm8998s10=1 pm8998s13=1 pmi8998ibb=1 pmi8998lab=1 pmi8998triled=1 pmi8998hap=1 pm8998gpio2=1 pm8998gpio7=0", "SWEET PM8998GPIO7 V785: ok=1 id=10/10 rev=2.1 sts=00 rt=00 mode=00 vin=00 pull=00 en=80 p=1 d=0"]),
            ("non_monotonic", [
                "SWEET PM8998GPIO7 V785: ok=1 id=10/10 rev=2.1 sts=00 rt=00 mode=00 vin=00 pull=00 en=80 p=2 d=0",
                "SWEET PM8998GPIO7 V785: ok=1 id=10/10 rev=2.1 sts=00 rt=00 mode=00 vin=00 pull=00 en=80 p=2 d=0",
            ]),
        ]
        for label, bad in fault_cases:
            with self.subTest(fault=label):
                self.assertEqual(
                    verifier.verify_log_bytes(to_bytes(bad), modes=("v785-pm8998gpio7",))["verdict"],
                    "FAIL",
                )

        byp = [
            f"SWEET LOOP LIVE proto=1 token={TOKEN} sweetpm8998gpio7=0",
            "SWEET PM8998GPIO7 V785: bypassed=1 arg=sweetpm8998gpio7=0",
            "VERMEER DEBUG: K70DBG004 events=10 tx=500 rx=0 log=500 dropped=0",
            f"SWEET LOOP RETURN END token={TOKEN}",
        ]
        self.assertEqual(
            verifier.verify_log_bytes(to_bytes(byp), modes=("v785-pm8998gpio7",))["verdict"], "FAIL"
        )
        self.assertEqual(
            verifier.verify_log_bytes(
                to_bytes(byp), modes=("v785-pm8998gpio7",), allow_v785_pm8998gpio7_bypass=True
            )["verdict"],
            "PASS",
        )

    def test_146_v785_cli_modes_and_v785_shorthand(self) -> None:
        base: list[str] = []
        for l in make_golden_combined_lines():
            if l.startswith("SWEET PERIPH V740:"):
                base.append(
                    "SWEET PERIPH V740: dt_hap=1 hap=1 rgb=1 hall=1 tsens=1 cpufreq=1 pwr=1 rtc=1 vreg=1 pmicgpio=1 vadc=1 tempalarm=1 coincell=1 revid=1 bcl=1 typec=1 flash=1 batif=1 dcin=1 chgr=1 rradc=1 pon=1 pdphy=1 wled=1 lpg=1 qnovo=1 misc=1 pmipon=1 smbmisc=1 otg=1"
                )
                base.append("SWEET PERIPH V740B: pm8005gpio=1 adctm=1 lpglut=1 fgmemif=1 fgbattsoc=1 fgbattinfo=1 pm8005s1=1 pm8005ta=1 pmi8998ta=1 pm8998ta=1 pm8998s10=1 pm8998s13=1 pmi8998ibb=1 pmi8998lab=1 pmi8998triled=1 pmi8998hap=1 pm8998gpio2=1 pm8998gpio7=1")
            else:
                base.append(l)
        lines = base[:-1] + [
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
            base[-1],
        ]
        with tempfile.TemporaryDirectory() as td:
            logp = Path(td) / "serial.raw.log"
            logp.write_bytes(to_bytes(lines))
            out = io.StringIO()
            with redirect_stdout(out):
                rc = verifier.main(["--log", str(logp), "--v785"])
            self.assertEqual(rc, 0)
            rep = json.loads(out.getvalue())
            self.assertEqual(rep["verdict"], "PASS", rep["regressions"])
            self.assertEqual(rep["summary"]["total"], 55)
            self.assertIn("pm8998gpio7_v785", rep["checks"])
            self.assertTrue(rep["checks"]["pm8998gpio7_v785"]["metrics"]["pm8998gpio7_registered"])
            reg = rep["checks"]["periph_iokit_services"]["metrics"]["registration"]
            self.assertEqual(reg.get("pm8998gpio2"), 1)
            self.assertEqual(reg.get("pm8998gpio7"), 1)


    def test_146_v786_pm8998gpio8_nominal_states_and_faults(self) -> None:
        lines = [
            f"SWEET LOOP LIVE proto=1 token={TOKEN}",
            "SWEET PERIPH V740: dt_hap=1 hap=1 rgb=1 hall=1 tsens=1 cpufreq=1 pwr=1 rtc=1 vreg=1 pmicgpio=1 vadc=1 tempalarm=1 coincell=1 revid=1 bcl=1 typec=1 flash=1 batif=1 dcin=1 chgr=1 rradc=1 pon=1 pdphy=1 wled=1 lpg=1 qnovo=1 misc=1 pmipon=1 smbmisc=1 otg=1",
            "SWEET PERIPH V740B: pm8005gpio=1 adctm=1 lpglut=1 fgmemif=1 fgbattsoc=1 fgbattinfo=1 pm8005s1=1 pm8005ta=1 pmi8998ta=1 pm8998ta=1 pm8998s10=1 pm8998s13=1 pmi8998ibb=1 pmi8998lab=1 pmi8998triled=1 pmi8998hap=1 pm8998gpio2=1 pm8998gpio7=1 pm8998gpio8=1",
            "SWEET PM8998GPIO8 V786: ok=1 id=10/10 rev=2.1 sts=00 rt=00 mode=00 vin=00 pull=00 en=80 p=1 d=0",
            "SWEET PM8998GPIO8 V786: ok=1 id=10/10 rev=2.1 sts=01 rt=01 mode=10 vin=00 pull=00 en=00 p=4 d=0",
            "VERMEER DEBUG: K70DBG004 events=10 tx=500 rx=0 log=500 dropped=0",
            f"SWEET LOOP RETURN END token={TOKEN}",
        ]
        rep = verifier.verify_log_bytes(to_bytes(lines), modes=("v786-pm8998gpio8",))
        self.assertEqual(rep["verdict"], "PASS", rep["regressions"])
        m = rep["checks"]["pm8998gpio8_v786"]["metrics"]
        self.assertTrue(m["pm8998gpio8_registered"])
        self.assertEqual(m["sample_count"], 2)
        self.assertEqual(m["inv"], 0)
        self.assertEqual(m["oob"], 0)
        self.assertEqual(m["max_poll"], 4)
        self.assertEqual(m["last_sample"]["sts"], "01")
        self.assertEqual(m["last_sample"]["en"], "00")

        fault_cases = [
            ("missing", [f"SWEET LOOP LIVE proto=1 token={TOKEN}", f"SWEET LOOP RETURN END token={TOKEN}"]),
            ("stopped", ["SWEET PM8998GPIO8 V786: stopped=1 streak=3 inv=3 oob=0 d=4"]),
            ("err", ["SWEET PM8998GPIO8 V786: ok=0 err=no_valid_pm8998gpio8 d=2"]),
            ("bad_ptype_00", ["SWEET PM8998GPIO8 V786: ok=1 id=00/10 rev=2.1 sts=00 rt=00 mode=00 vin=00 pull=00 en=80 p=1 d=0"]),
            ("bad_psub_ff", ["SWEET PM8998GPIO8 V786: ok=1 id=10/ff rev=2.1 sts=00 rt=00 mode=00 vin=00 pull=00 en=80 p=1 d=0"]),
            ("bus_stuck_high", ["SWEET PM8998GPIO8 V786: ok=1 id=10/10 rev=2.1 sts=ff rt=ff mode=ff vin=ff pull=ff en=ff p=1 d=0"]),
            ("rev_oob", ["SWEET PM8998GPIO8 V786: ok=1 id=10/10 rev=16.1 sts=00 rt=00 mode=00 vin=00 pull=00 en=80 p=1 d=0"]),
            ("malformed", ["SWEET PM8998GPIO8 V786: garbage"]),
            ("reg_zero", ["SWEET PERIPH V740B: pm8005gpio=1 adctm=1 lpglut=1 fgmemif=1 fgbattsoc=1 fgbattinfo=1 pm8005s1=1 pm8005ta=1 pmi8998ta=1 pm8998ta=1 pm8998s10=1 pm8998s13=1 pmi8998ibb=1 pmi8998lab=1 pmi8998triled=1 pmi8998hap=1 pm8998gpio2=1 pm8998gpio8=0", "SWEET PM8998GPIO8 V786: ok=1 id=10/10 rev=2.1 sts=00 rt=00 mode=00 vin=00 pull=00 en=80 p=1 d=0"]),
            ("non_monotonic", [
                "SWEET PM8998GPIO8 V786: ok=1 id=10/10 rev=2.1 sts=00 rt=00 mode=00 vin=00 pull=00 en=80 p=2 d=0",
                "SWEET PM8998GPIO8 V786: ok=1 id=10/10 rev=2.1 sts=00 rt=00 mode=00 vin=00 pull=00 en=80 p=2 d=0",
            ]),
        ]
        for label, bad in fault_cases:
            with self.subTest(fault=label):
                self.assertEqual(
                    verifier.verify_log_bytes(to_bytes(bad), modes=("v786-pm8998gpio8",))["verdict"],
                    "FAIL",
                )

        byp = [
            f"SWEET LOOP LIVE proto=1 token={TOKEN} sweetpm8998gpio8=0",
            "SWEET PM8998GPIO8 V786: bypassed=1 arg=sweetpm8998gpio8=0",
            "VERMEER DEBUG: K70DBG004 events=10 tx=500 rx=0 log=500 dropped=0",
            f"SWEET LOOP RETURN END token={TOKEN}",
        ]
        self.assertEqual(
            verifier.verify_log_bytes(to_bytes(byp), modes=("v786-pm8998gpio8",))["verdict"], "FAIL"
        )
        self.assertEqual(
            verifier.verify_log_bytes(
                to_bytes(byp), modes=("v786-pm8998gpio8",), allow_v786_pm8998gpio8_bypass=True
            )["verdict"],
            "PASS",
        )

    def test_146_v786_cli_modes_and_v786_shorthand(self) -> None:
        base: list[str] = []
        for l in make_golden_combined_lines():
            if l.startswith("SWEET PERIPH V740:"):
                base.append(
                    "SWEET PERIPH V740: dt_hap=1 hap=1 rgb=1 hall=1 tsens=1 cpufreq=1 pwr=1 rtc=1 vreg=1 pmicgpio=1 vadc=1 tempalarm=1 coincell=1 revid=1 bcl=1 typec=1 flash=1 batif=1 dcin=1 chgr=1 rradc=1 pon=1 pdphy=1 wled=1 lpg=1 qnovo=1 misc=1 pmipon=1 smbmisc=1 otg=1"
                )
                base.append("SWEET PERIPH V740B: pm8005gpio=1 adctm=1 lpglut=1 fgmemif=1 fgbattsoc=1 fgbattinfo=1 pm8005s1=1 pm8005ta=1 pmi8998ta=1 pm8998ta=1 pm8998s10=1 pm8998s13=1 pmi8998ibb=1 pmi8998lab=1 pmi8998triled=1 pmi8998hap=1 pm8998gpio2=1 pm8998gpio7=1 pm8998gpio8=1")
            else:
                base.append(l)
        lines = base[:-1] + [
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
            base[-1],
        ]
        with tempfile.TemporaryDirectory() as td:
            logp = Path(td) / "serial.raw.log"
            logp.write_bytes(to_bytes(lines))
            out = io.StringIO()
            with redirect_stdout(out):
                rc = verifier.main(["--log", str(logp), "--v786"])
            self.assertEqual(rc, 0)
            rep = json.loads(out.getvalue())
            self.assertEqual(rep["verdict"], "PASS", rep["regressions"])
            self.assertEqual(rep["summary"]["total"], 56)
            self.assertIn("pm8998gpio8_v786", rep["checks"])
            self.assertTrue(rep["checks"]["pm8998gpio8_v786"]["metrics"]["pm8998gpio8_registered"])
            reg = rep["checks"]["periph_iokit_services"]["metrics"]["registration"]
            self.assertEqual(reg.get("pm8998gpio2"), 1)
            self.assertEqual(reg.get("pm8998gpio8"), 1)

    def test_147_v787_pm8998gpio9_nominal_states_and_faults(self) -> None:
        lines = [
            f"SWEET LOOP LIVE proto=1 token={TOKEN}",
            "SWEET PERIPH V740: dt_hap=1 hap=1 rgb=1 hall=1 tsens=1 cpufreq=1 pwr=1 rtc=1 vreg=1 pmicgpio=1 vadc=1 tempalarm=1 coincell=1 revid=1 bcl=1 typec=1 flash=1 batif=1 dcin=1 chgr=1 rradc=1 pon=1 pdphy=1 wled=1 lpg=1 qnovo=1 misc=1 pmipon=1 smbmisc=1 otg=1",
            "SWEET PERIPH V740B: pm8005gpio=1 adctm=1 lpglut=1 fgmemif=1 fgbattsoc=1 fgbattinfo=1 pm8005s1=1 pm8005ta=1 pmi8998ta=1 pm8998ta=1 pm8998s10=1 pm8998s13=1 pmi8998ibb=1 pmi8998lab=1 pmi8998triled=1 pmi8998hap=1 pm8998gpio2=1 pm8998gpio7=1 pm8998gpio8=1",
            "SWEET PERIPH V740C: pm8998gpio9=1",
            "SWEET PM8998GPIO9 V787: ok=1 id=10/10 rev=2.1 sts=00 rt=00 mode=00 vin=00 pull=00 en=80 p=1 d=0",
            "SWEET PM8998GPIO9 V787: ok=1 id=10/10 rev=2.1 sts=01 rt=01 mode=10 vin=00 pull=00 en=00 p=4 d=0",
            "VERMEER DEBUG: K70DBG004 events=10 tx=500 rx=0 log=500 dropped=0",
            f"SWEET LOOP RETURN END token={TOKEN}",
        ]
        rep = verifier.verify_log_bytes(to_bytes(lines), modes=("v787-pm8998gpio9",))
        self.assertEqual(rep["verdict"], "PASS", rep["regressions"])
        m = rep["checks"]["pm8998gpio9_v787"]["metrics"]
        self.assertTrue(m["pm8998gpio9_registered"])
        self.assertEqual(m["sample_count"], 2)
        self.assertEqual(m["inv"], 0)
        self.assertEqual(m["oob"], 0)
        self.assertEqual(m["max_poll"], 4)
        self.assertEqual(m["last_sample"]["sts"], "01")
        self.assertEqual(m["last_sample"]["en"], "00")

        fault_cases = [
            ("missing", [f"SWEET LOOP LIVE proto=1 token={TOKEN}", f"SWEET LOOP RETURN END token={TOKEN}"]),
            ("stopped", ["SWEET PM8998GPIO9 V787: stopped=1 streak=3 inv=3 oob=0 d=4"]),
            ("err", ["SWEET PM8998GPIO9 V787: ok=0 err=no_valid_pm8998gpio9 d=2"]),
            ("bad_ptype_00", ["SWEET PM8998GPIO9 V787: ok=1 id=00/10 rev=2.1 sts=00 rt=00 mode=00 vin=00 pull=00 en=80 p=1 d=0"]),
            ("bad_psub_ff", ["SWEET PM8998GPIO9 V787: ok=1 id=10/ff rev=2.1 sts=00 rt=00 mode=00 vin=00 pull=00 en=80 p=1 d=0"]),
            ("bus_stuck_high", ["SWEET PM8998GPIO9 V787: ok=1 id=10/10 rev=2.1 sts=ff rt=ff mode=ff vin=ff pull=ff en=ff p=1 d=0"]),
            ("rev_oob", ["SWEET PM8998GPIO9 V787: ok=1 id=10/10 rev=16.1 sts=00 rt=00 mode=00 vin=00 pull=00 en=80 p=1 d=0"]),
            ("malformed", ["SWEET PM8998GPIO9 V787: garbage"]),
            ("reg_zero", ["SWEET PERIPH V740C: pm8998gpio9=0", "SWEET PM8998GPIO9 V787: ok=1 id=10/10 rev=2.1 sts=00 rt=00 mode=00 vin=00 pull=00 en=80 p=1 d=0"]),
            ("non_monotonic", [
                "SWEET PM8998GPIO9 V787: ok=1 id=10/10 rev=2.1 sts=00 rt=00 mode=00 vin=00 pull=00 en=80 p=2 d=0",
                "SWEET PM8998GPIO9 V787: ok=1 id=10/10 rev=2.1 sts=00 rt=00 mode=00 vin=00 pull=00 en=80 p=2 d=0",
            ]),
        ]
        for label, bad in fault_cases:
            with self.subTest(fault=label):
                self.assertEqual(
                    verifier.verify_log_bytes(to_bytes(bad), modes=("v787-pm8998gpio9",))["verdict"],
                    "FAIL",
                )

        byp = [
            f"SWEET LOOP LIVE proto=1 token={TOKEN} sweetpm8998gpio9=0",
            "SWEET PM8998GPIO9 V787: bypassed=1 arg=sweetpm8998gpio9=0",
            "VERMEER DEBUG: K70DBG004 events=10 tx=500 rx=0 log=500 dropped=0",
            f"SWEET LOOP RETURN END token={TOKEN}",
        ]
        self.assertEqual(
            verifier.verify_log_bytes(to_bytes(byp), modes=("v787-pm8998gpio9",))["verdict"], "FAIL"
        )
        self.assertEqual(
            verifier.verify_log_bytes(
                to_bytes(byp), modes=("v787-pm8998gpio9",), allow_v787_pm8998gpio9_bypass=True
            )["verdict"],
            "PASS",
        )

    def test_147_v787_cli_modes_and_v787_shorthand(self) -> None:
        base: list[str] = []
        for l in make_golden_combined_lines():
            if l.startswith("SWEET PERIPH V740:"):
                base.append(
                    "SWEET PERIPH V740: dt_hap=1 hap=1 rgb=1 hall=1 tsens=1 cpufreq=1 pwr=1 rtc=1 vreg=1 pmicgpio=1 vadc=1 tempalarm=1 coincell=1 revid=1 bcl=1 typec=1 flash=1 batif=1 dcin=1 chgr=1 rradc=1 pon=1 pdphy=1 wled=1 lpg=1 qnovo=1 misc=1 pmipon=1 smbmisc=1 otg=1"
                )
                base.append("SWEET PERIPH V740B: pm8005gpio=1 adctm=1 lpglut=1 fgmemif=1 fgbattsoc=1 fgbattinfo=1 pm8005s1=1 pm8005ta=1 pmi8998ta=1 pm8998ta=1 pm8998s10=1 pm8998s13=1 pmi8998ibb=1 pmi8998lab=1 pmi8998triled=1 pmi8998hap=1 pm8998gpio2=1 pm8998gpio7=1 pm8998gpio8=1")
                base.append("SWEET PERIPH V740C: pm8998gpio9=1")
            else:
                base.append(l)
        lines = base[:-1] + [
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
            base[-1],
        ]
        with tempfile.TemporaryDirectory() as td:
            logp = Path(td) / "serial.raw.log"
            logp.write_bytes(to_bytes(lines))
            out = io.StringIO()
            with redirect_stdout(out):
                rc = verifier.main(["--log", str(logp), "--v787"])
            self.assertEqual(rc, 0)
            rep = json.loads(out.getvalue())
            self.assertEqual(rep["verdict"], "PASS", rep["regressions"])
            self.assertEqual(rep["summary"]["total"], 57)
            self.assertIn("pm8998gpio9_v787", rep["checks"])
            self.assertTrue(rep["checks"]["pm8998gpio9_v787"]["metrics"]["pm8998gpio9_registered"])
            reg = rep["checks"]["periph_iokit_services"]["metrics"]["registration"]
            self.assertEqual(reg.get("pm8998gpio2"), 1)
            self.assertEqual(reg.get("pm8998gpio9"), 1)

if __name__ == "__main__":
    unittest.main(verbosity=2)
