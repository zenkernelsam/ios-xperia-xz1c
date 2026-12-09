#!/usr/bin/env python3
"""Unit tests for compare_stage5_flights.py (100% offline, zero device contact)."""

from __future__ import annotations

import json
import sys
import tempfile
import unittest
from pathlib import Path

THIS_DIR = Path(__file__).resolve().parent
REPO_ROOT = THIS_DIR.parent.parent
if str(THIS_DIR) not in sys.path:
    sys.path.insert(0, str(THIS_DIR))

import compare_stage5_flights as cmp_mod


SAMPLE_BASELINE_SERIAL = """\
|backboardd| SWEET GALLIUM M5 COMPUTE pol=1(gallium) ready=0 drv=FD540 comp=0 alloc=0 disp=0 match=64/64 guard=16/16 out=107,108,109,170 seq=379 cus=18100 dus=5252 probe=1 fb=1
|backboardd| SWEET GALLIUM M5-R3 GFX gfx_rc=0 vs_us=4968 fs_us=4827 px_match=5/5 center_rgba=129,126,127,255 drv=FD540
|backboardd| SWEET METAL M6 RT mode=gallium cg=18 ce=0 cfb=0 rg=48 re=0 rfb=0 rdfb=0 c_ok=18/18 r_px=77/77 blit=21/21 fsn=1 fb=air:0,blend:0,depth:0,msaa:0,cull:0
|backboardd| SWEET METAL M7 SYS mode=gallium p=backboardd sc_g=0 sc_fb=0 sr_g=0 sr_fb=0 fb=air:0,vdesc:0,fmt:0,mrt:0,msaa:0,sten:0,inst:0,other:0
|SpringBoard| SWEET GALLIUM CFG proc=SpringBoard dlopen_mr=1 dlsym=1 reg_dev=1
|SpringBoard| SWEET IR3 CACHE stored key=0353be6b7442b3a84ec6dd59b7285398c476edcd5e43545ac08e936fec7839f7 bytes=3384 original_payload_checked=1 immutable=1
|SpringBoard| SWEET IR3 CACHE accepted bytes=2984 original_payload_checked=1 compiler_skipped=1
|SpringBoard| SWEET IR3 CACHE accepted bytes=4680 original_payload_checked=1 compiler_skipped=1
|SpringBoard| SWEET METAL M7 SYS mode=gallium p=SpringBoard sc_g=0 sc_fb=0 sr_g=0 sr_fb=1 fb=air:1,vdesc:0,fmt:0,mrt:0,msaa:0,sten:0,inst:0,other:0
|Preferences| SWEET GALLIUM CFG proc=Preferences dlopen_mr=1 dlsym=1 reg_dev=1
SWEET QUIET STUB proc=bluetoothd pid=84 action=pause
SWEET QUIET STUB proc=assetsd pid=236 action=pause
SWEET TSENS V742: ok=1 v=20/20 cpu=46.5 gpu=42.0 max=48.1 hw=2.3/2.3 poll=1 inv=0 oob=0
SWEET TSENS V742: ok=1 v=20/20 cpu=49.5 gpu=45.0 max=52.3 hw=2.3/2.3 poll=2 inv=0 oob=0
VERMEER DEBUG: K70DBG004 events=13671 tx=7976925 rx=131 log=7981646 dropped=0
SWEET LOOP ACK FASTBOOT token=aaaa1111bbbb2222
CRASH backboardd[56] sig 11 code 0x100000001 sub 0x1c slide 0x35ae8000 mh 0x100c5c000
"""


def _make_run_dir(
    root: Path,
    name: str,
    serial_text: str,
    *,
    controller_verdict: str = "PASS",
    controller_reason: str = "GOALS_STABLE",
    fastboot_healthy: bool = True,
    return_complete: bool = True,
    selftest_report: dict | None = None,
) -> tuple[Path, Path | None]:
    run_dir = root / f"live-{name}"
    c1 = run_dir / "cycle-01"
    c1.mkdir(parents=True, exist_ok=True)
    (c1 / "serial.raw.log").write_text(serial_text, encoding="utf-8")
    (run_dir / "result.json").write_text(
        json.dumps(
            {
                "token": f"tok-{name}",
                "result": controller_verdict,
                "reason": controller_reason,
            }
        ),
        encoding="utf-8",
    )
    events = [
        {"state": "health", "argv": ["fastboot", "getvar", "product"]},
        {"state": "health", "argv": ["fastboot", "getvar", "product"]},
        {"state": "RETURN_LOG_EVIDENCE", "complete": return_complete},
    ]
    if fastboot_healthy:
        events.append({"state": "FASTBOOT_HEALTHY"})
    (run_dir / "events.jsonl").write_text(
        "\n".join(json.dumps(e) for e in events) + "\n", encoding="utf-8"
    )

    out_dir = None
    if selftest_report is not None:
        out_dir = root / f"selftest-{name}"
        out_dir.mkdir(parents=True, exist_ok=True)
        (out_dir / "selftest_report.json").write_text(
            json.dumps(selftest_report), encoding="utf-8"
        )
        (run_dir / "selftest-done.json").write_text(
            json.dumps(
                {
                    "token": f"tok-{name}",
                    "verdict": selftest_report.get("verdict"),
                    "out_dir": str(out_dir),
                }
            ),
            encoding="utf-8",
        )
    return run_dir, out_dir


class TestCompareStage5Flights(unittest.TestCase):
    def test_01_serial_parser_extracts_all_dimensions(self) -> None:
        m = cmp_mod._empty_metrics("base", "serial_log", "mem")
        cmp_mod.parse_serial_text(SAMPLE_BASELINE_SERIAL, m)

        self.assertEqual(m["serial"]["max_dropped"], 0)
        self.assertTrue(m["serial"]["dropped_zero"])
        self.assertEqual(m["m6_rt"]["cg"], 18)
        self.assertEqual(m["m6_rt"]["rg"], 48)
        self.assertEqual(m["m6_rt"]["r_px"], 77)
        self.assertEqual(m["m6_rt"]["blit_ok"], 21)
        self.assertEqual(sum(m["m6_rt"]["fb"].values()), 0)

        self.assertEqual(m["m5_timing"]["compute_cus"], 18100)
        self.assertEqual(m["m5_timing"]["gfx_vs_us"], 4968)

        self.assertEqual(m["m7_sys"]["total_lines"], 2)
        self.assertEqual(m["m7_sys"]["total_fallback"], 1)
        self.assertEqual(m["m7_sys"]["per_process"]["SpringBoard"]["sr_fb"], 1)

        self.assertEqual(m["ir3_cache"]["accepted"], 2)
        self.assertEqual(m["ir3_cache"]["stored"], 1)
        self.assertEqual(m["ir3_cache"]["total_events"], 3)
        self.assertAlmostEqual(m["ir3_cache"]["hit_rate_pct"], 66.67, places=2)
        self.assertEqual(m["ir3_cache"]["bytes_median"], 3384)

        self.assertEqual(m["quiet_stub"]["count"], 2)
        self.assertEqual(m["reportcrash"]["aks"], 0)

        self.assertTrue(m["tsens"]["present"])
        self.assertEqual(m["tsens"]["sample_count"], 2)
        self.assertEqual(m["tsens"]["min_valid_zones"], 20)
        self.assertEqual(m["tsens"]["cpu_avg_c"], 48.0)
        self.assertEqual(m["tsens"]["gpu_max_c"], 45.0)
        self.assertEqual(m["tsens"]["max_temp_peak_c"], 52.3)

        # Post-ACK backboardd sig 11 must NOT count as pre_ack_crashes
        self.assertEqual(m["processes"]["backboardd"]["pre_ack_crashes"], 0)
        self.assertEqual(m["processes"]["backboardd"]["post_ack_crashes"], 1)
        self.assertEqual(m["processes"]["SpringBoard"]["pre_ack_crashes"], 0)

    def test_02_clean_comparison_passes_with_zero_regressions(self) -> None:
        selftest_ok = {
            "playbook": "v7_stage5_multi_app_smoke",
            "verdict": "PASS",
            "frames": {
                "home_before": {"file": "scanout-01.png", "nz_pct": 99.95},
                "settings_opened": {"file": "scanout-02.png", "nz_pct": 98.75},
                "home_after": {"file": "scanout-03.png", "nz_pct": 99.95},
            },
            "visual_checks": {
                "home_before_vs_settings_opened_diff_pct": 90.66,
                "home_before_vs_home_after_similarity_pct": 99.89,
            },
            "failures": [],
        }
        with tempfile.TemporaryDirectory() as td:
            root = Path(td)
            r_a, _ = _make_run_dir(root, "a", SAMPLE_BASELINE_SERIAL, selftest_report=selftest_ok)
            r_b, _ = _make_run_dir(root, "b", SAMPLE_BASELINE_SERIAL, selftest_report=selftest_ok)
            base = cmp_mod.load_flight(r_a)
            cand = cmp_mod.load_flight(r_b)
            comp = cmp_mod.compare_flights(base, cand)
            self.assertEqual(comp["overall_status"], "CLEAN_PASS")
            self.assertEqual(comp["critical_regressions"], 0)
            self.assertEqual(comp["warnings"], 0)
            md = cmp_mod.render_markdown(comp)
            self.assertIn("CLEAN_PASS", md)
            self.assertIn("TSENS 20-zone Thermal", md)

    def test_03_detects_dropped_crash_missing_m6_aks_regressions(self) -> None:
        bad_serial = (
            "|backboardd| SWEET METAL M6 RT mode=gallium cg=18 ce=0 cfb=0 rg=47 re=0 rfb=1 rdfb=0 c_ok=18/18 r_px=75/77 blit=20/21 fsn=1 fb=air:1,blend:0,depth:0,msaa:0,cull:0\n"
            "|SpringBoard| SWEET METAL missing class=device selector=newFooBar: original_exception=1\n"
            "|SpringBoard| SWEET METAL M7 FB p=SpringBoard st=R gcr=1 vs=vs_main fs=fs_blur err=unsupported_air_op\n"
            "|AegirPoster| CRASH AegirPoster[314] sig 6 code 0x0 sub 0x0\n"
            "CRASH AegirPoster[314] sig 6 code 0x0 sub 0x0\n"
            "ReportCrash[99]: AKS entitlement missing\n"
            "VERMEER DEBUG: K70DBG004 events=5000 tx=100000 rx=20 log=100000 dropped=7\n"
        )
        with tempfile.TemporaryDirectory() as td:
            root = Path(td)
            r_a, _ = _make_run_dir(root, "base", SAMPLE_BASELINE_SERIAL)
            r_b, _ = _make_run_dir(
                root,
                "bad",
                bad_serial,
                controller_verdict="REVISE",
                controller_reason="METAL_API_UNIMPLEMENTED",
            )
            comp = cmp_mod.compare_flights(cmp_mod.load_flight(r_a), cmp_mod.load_flight(r_b))
            self.assertEqual(comp["overall_status"], "REGRESSION_CRITICAL")
            metrics_hit = {r["metric"] for r in comp["regressions"]}
            self.assertIn("verdict.controller", metrics_hit)
            self.assertIn("serial.max_dropped", metrics_hit)
            self.assertIn("m6_rt.rfb", metrics_hit)
            self.assertIn("m6_rt.pass_counts", metrics_hit)
            self.assertIn("m6_rt.blit_ok", metrics_hit)
            self.assertIn("metal_missing.count", metrics_hit)
            self.assertIn("reportcrash.aks", metrics_hit)
            self.assertIn("process.AegirPoster.pre_ack_crashes", metrics_hit)
            self.assertIn("m7_fb.count", metrics_hit)
            md = cmp_mod.render_markdown(comp)
            self.assertIn("🔴 CRITICAL", md)
            self.assertIn("`vs_main`", md)

    def test_04_detects_tsens_fail_closed_oob_and_thermal_spike(self) -> None:
        hot_serial = (
            SAMPLE_BASELINE_SERIAL
            + "SWEET TSENS V742: ok=1 v=18/20 cpu=92.5 gpu=96.0 max=96.4 hw=2.3/2.3 poll=3 inv=2 oob=1\n"
            + "SWEET TSENS V742: stopped=1 streak=3 inv=5 oob=3 s0=00201ff9 s1=002007f9\n"
        )
        m_base = cmp_mod.parse_serial_text(
            SAMPLE_BASELINE_SERIAL, cmp_mod._empty_metrics("a", "serial_log", "a")
        )
        m_cand = cmp_mod.parse_serial_text(
            hot_serial, cmp_mod._empty_metrics("b", "serial_log", "b")
        )
        comp = cmp_mod.compare_flights(m_base, m_cand)
        metrics_hit = {r["metric"]: r["severity"] for r in comp["regressions"]}
        self.assertEqual(metrics_hit.get("tsens.fail_closed"), "CRITICAL")
        self.assertEqual(metrics_hit.get("tsens.oob_max"), "CRITICAL")
        self.assertEqual(metrics_hit.get("tsens.max_temp_peak_c"), "CRITICAL")
        self.assertEqual(metrics_hit.get("tsens.min_valid_zones"), "WARNING")

    def test_05_detects_nz_drop_and_ignores_sleep_frame(self) -> None:
        st_base = {
            "playbook": "v7_display_sleep_wake",
            "verdict": "PASS",
            "frames": {
                "home_before": {"nz_pct": 99.95},
                "display_sleep": {"nz_pct": 0.0},
                "home_after": {"nz_pct": 99.95},
            },
            "visual_checks": {"home_before_vs_app_opened_diff_pct": 85.0},
            "failures": [],
        }
        st_cand = {
            "playbook": "v7_display_sleep_wake",
            "verdict": "FAIL",
            "frames": {
                "home_before": {"nz_pct": 99.95},
                "display_sleep": {"nz_pct": 0.0},
                "home_after": {"nz_pct": 12.30},
            },
            "visual_checks": {"home_before_vs_app_opened_diff_pct": 1.2},
            "failures": ["home_after_dark"],
        }
        with tempfile.TemporaryDirectory() as td:
            root = Path(td)
            r_a, _ = _make_run_dir(root, "a", SAMPLE_BASELINE_SERIAL, selftest_report=st_base)
            r_b, _ = _make_run_dir(root, "b", SAMPLE_BASELINE_SERIAL, selftest_report=st_cand)
            comp = cmp_mod.compare_flights(cmp_mod.load_flight(r_a), cmp_mod.load_flight(r_b))
            metrics_hit = {r["metric"] for r in comp["regressions"]}
            self.assertIn("verdict.selftest", metrics_hit)
            self.assertIn("ui_selftest.frame.home_after.nz_pct", metrics_hit)
            self.assertIn("ui_selftest.visual_checks.home_before_vs_app_opened_diff_pct", metrics_hit)
            self.assertNotIn("ui_selftest.frame.display_sleep.nz_pct", metrics_hit)

    def test_06_ir3_cache_log_cap_saturation_warning(self) -> None:
        many_ir3 = SAMPLE_BASELINE_SERIAL + "".join(
            "|backboardd| SWEET IR3 CACHE accepted bytes=2048 original_payload_checked=1 compiler_skipped=1\n"
            for _ in range(128)
        )
        m_base = cmp_mod.parse_serial_text(
            SAMPLE_BASELINE_SERIAL, cmp_mod._empty_metrics("a", "serial_log", "a")
        )
        m_cand = cmp_mod.parse_serial_text(
            many_ir3, cmp_mod._empty_metrics("b", "serial_log", "b")
        )
        self.assertIn("backboardd", m_cand["ir3_cache"]["log_cap_saturated_procs"])
        comp = cmp_mod.compare_flights(m_base, m_cand)
        self.assertEqual(comp["overall_status"], "REGRESSION_WARNING")
        self.assertTrue(
            any(r["metric"] == "ir3_cache.log_cap_saturated" for r in comp["regressions"])
        )

    def test_07_cli_outputs_files_and_fail_on_regression_exit_code(self) -> None:
        with tempfile.TemporaryDirectory() as td:
            root = Path(td)
            r_a, _ = _make_run_dir(root, "a", SAMPLE_BASELINE_SERIAL)
            r_b, _ = _make_run_dir(
                root,
                "b",
                SAMPLE_BASELINE_SERIAL.replace("dropped=0", "dropped=3"),
            )
            md_out = root / "out.md"
            json_out = root / "out.json"
            rc_fail = cmp_mod.main(
                [
                    str(r_a),
                    str(r_b),
                    "--md-out",
                    str(md_out),
                    "--json-out",
                    str(json_out),
                    "--fail-on-regression",
                ]
            )
            self.assertEqual(rc_fail, 2)
            self.assertTrue(md_out.exists())
            self.assertTrue(json_out.exists())
            payload = json.loads(json_out.read_text(encoding="utf-8"))
            self.assertEqual(payload["critical_regressions"], 1)

            rc_ok = cmp_mod.main([str(r_a), str(r_a), "--md-out", str(md_out), "--fail-on-regression"])
            self.assertEqual(rc_ok, 0)

    def test_08_real_reproducibility_json_end_to_end(self) -> None:
        r9 = REPO_ROOT / "reproducibility" / "v741-ram-r9-stage3-actual-observation-20261208.json"
        r11 = REPO_ROOT / "reproducibility" / "v741-ram-r11-stage3-stage4-evening-actual-observation-20261208.json"
        r12 = REPO_ROOT / "reproducibility" / "v741-ram-r12-stage4-selftest-actual-observation-20261208.json"
        if not (r9.exists() and r11.exists() and r12.exists()):
            self.skipTest("reproducibility JSON fixtures not present")

        # r9 (41 SpringBoard crashes, 1.42% nz) -> r11 Stage 3 (PASS, 0 crashes, 99.95% nz)
        m_r9 = cmp_mod.load_flight(r9, label="v741+ram-r9-stage3")
        m_r11a = cmp_mod.load_flight(r11, flight_key="flight_a_stage3", label="v741+ram-r11-stage3")
        comp_9_11 = cmp_mod.compare_flights(m_r9, m_r11a)
        self.assertEqual(comp_9_11["critical_regressions"], 0)
        self.assertTrue(any("SpringBoard" in s for s in comp_9_11["improvements"]))
        self.assertTrue(any("nz%" in s for s in comp_9_11["improvements"]))

        # r12 Stage 4 (PASS, 0 crashes) -> r11 Flight B (AegirPoster sig 6 crash): catches regression
        m_r12a = cmp_mod.load_flight(r12, flight_key="flight_a_stage4_app_smoke", label="v741+ram-r12-stage4")
        m_r11b = cmp_mod.load_flight(r11, flight_key="flight_b_stage4_smoke", label="v741+ram-r11-stage4")
        comp_12_11b = cmp_mod.compare_flights(m_r12a, m_r11b)
        self.assertEqual(comp_12_11b["overall_status"], "REGRESSION_CRITICAL")
        self.assertTrue(
            any(r["metric"] == "process.AegirPoster.pre_ack_crashes" for r in comp_12_11b["regressions"])
        )

        # r11 Stage 3 -> r12 Stage 4: clean PASS (0 critical regressions)
        comp_11a_12a = cmp_mod.compare_flights(m_r11a, m_r12a)
        self.assertEqual(comp_11a_12a["critical_regressions"], 0)



    def test_09_home_return_low_diff_is_not_false_positive_regression(self) -> None:
        """home_before_vs_home_after_diff_pct=0.56% (99.44% similar) is excellent return
        consistency, NOT a collapsed inter-frame diff regression."""
        with tempfile.TemporaryDirectory() as td:
            root = Path(td)
            r_base, o_base = _make_run_dir(
                root,
                "base",
                SAMPLE_BASELINE_SERIAL,
                selftest_report={
                    "verdict": "PASS",
                    "playbook": "v6_stage4_app_smoke_preferences",
                    "frames": {
                        "home_before": {"file": "scanout-01-home_before.png", "bytes": 318000, "nonblack_pct": 99.95},
                        "home_after": {"file": "scanout-03-home_after.png", "bytes": 319000, "nonblack_pct": 99.95},
                    },
                    "visual_checks": {
                        "home_before_vs_settings_opened_diff_pct": 90.66,
                        "home_before_vs_home_after_similarity_pct": 99.89,
                    },
                    "failures": [],
                },
            )
            r_cand, o_cand = _make_run_dir(
                root,
                "cand",
                SAMPLE_BASELINE_SERIAL,
                selftest_report={
                    "verdict": "PASS",
                    "playbook": "v7_stage5_multi_app_smoke_calendar_settings",
                    "frames": {
                        "home_before": {"file": "scanout-01-home_before.png", "bytes": 311715, "nonblack_pct": 100.0},
                        "home_after": {"file": "scanout-04-home_after.png", "bytes": 319225, "nonblack_pct": 99.95},
                    },
                    "visual_checks": {
                        "home_before_vs_app1_opened_diff_pct": 85.17,
                        "home_before_vs_app1_opened_min_diff_pct": 5.0,
                        "home_before_vs_app2_opened_diff_pct": 90.52,
                        "app1_opened_vs_app2_opened_diff_pct": 57.36,
                        "home_before_vs_home_after_diff_pct": 0.56,
                        "home_before_vs_home_after_similarity_pct": 99.44,
                        "home_before_vs_home_after_min_similarity_pct": 85.0,
                    },
                    "failures": [],
                },
            )
            m_base = cmp_mod.load_flight(r_base, selftest_dir=o_base, label="base")
            m_cand = cmp_mod.load_flight(r_cand, selftest_dir=o_cand, label="cand")
            comp = cmp_mod.compare_flights(m_base, m_cand)
            self.assertEqual(comp["critical_regressions"], 0, comp["regressions"])
            self.assertFalse(
                any("home_before_vs_home_after" in r["metric"] for r in comp["regressions"])
            )

            # Conversely, if home return similarity actually collapses (diff=40%, sim=60% < 85%),
            # it MUST still trigger a CRITICAL similarity regression.
            r_bad, o_bad = _make_run_dir(
                root,
                "bad",
                SAMPLE_BASELINE_SERIAL,
                selftest_report={
                    "verdict": "FAIL",
                    "playbook": "v7_stage5_multi_app_smoke_calendar_settings",
                    "frames": {},
                    "visual_checks": {
                        "home_before_vs_home_after_diff_pct": 40.0,
                        "home_before_vs_home_after_similarity_pct": 60.0,
                        "home_before_vs_home_after_min_similarity_pct": 85.0,
                    },
                    "failures": ["home_before_vs_home_after_similarity_below_threshold"],
                },
            )
            m_bad = cmp_mod.load_flight(r_bad, selftest_dir=o_bad, label="bad")
            comp_bad = cmp_mod.compare_flights(m_base, m_bad)
            self.assertTrue(
                any(
                    r["metric"] == "ui_selftest.visual_checks.home_before_vs_home_after_similarity_pct"
                    and r["severity"] == "CRITICAL"
                    for r in comp_bad["regressions"]
                ),
                comp_bad["regressions"],
            )




class CompareStage5V81FixesTests(unittest.TestCase):
    def test_v81_non_ui_quiet_stub_sig9_not_critical_and_m7_fb_fmt_parsed(self):
        base_log = (
            "|backboardd| SWEET METAL M6 RT mode=gallium cg=18 ce=0 cfb=0 rg=48 re=0 rfb=0 rdfb=0 c_ok=18/18 r_px=77/77 blit=21/21 fsn=1 fb=air:0,blend:0,depth:0,msaa:0,cull:0\n"
            "|SpringBoard| SWEET METAL M7 FB p=SpringBoard st=R gcr=1 vs=compSphereVert fs=compositeSphere err=Contract-7 fallback: framebuffer fetch\n"
            "CRASH KonaSynthesizer[101] sig 9\n"
            "CRASH MacinTalkAUSP[102] sig 9\n"
            "VERMEER DEBUG: K70DBG004 events=100 tx=1000 rx=10 log=1000 dropped=0\n"
            "SWEET LOOP ACK FASTBOOT\n"
        )
        cand_log = (
            "|backboardd| SWEET METAL M6 RT mode=gallium cg=18 ce=0 cfb=0 rg=48 re=0 rfb=0 rdfb=0 c_ok=18/18 r_px=77/77 blit=21/21 fsn=1 fb=air:0,blend:0,depth:0,msaa:0,cull:0\n"
            "|SpringBoard| SWEET METAL M7 FB p=SpringBoard st=R gcr=1 fmt=80 vs=compSphereVert fs=compositeSphere err=Contract-7 fallback: framebuffer fetch\n"
            "CRASH KonaSynthesizer[201] sig 9\n"
            "CRASH KonaSynthesizer[202] sig 9\n"
            "CRASH MacinTalkAUSP[203] sig 9\n"
            "CRASH SiriTTSSynthesiz[204] sig 9\n"
            "CRASH com.apple.mobile[205] sig 9\n"
            "VERMEER DEBUG: K70DBG004 events=100 tx=1000 rx=10 log=1000 dropped=0\n"
            "SWEET LOOP ACK FASTBOOT\n"
        )
        with tempfile.TemporaryDirectory() as td:
            root = Path(td)
            r_base, o_base = _make_run_dir(root, "base", base_log)
            r_cand, o_cand = _make_run_dir(root, "cand", cand_log)
            cand_m = cmp_mod.load_flight(r_cand, selftest_dir=o_cand, label="cand")
            self.assertEqual(cand_m["m7_fb"]["count"], 1)
            self.assertEqual(cand_m["m7_fb"]["entries"][0]["fmt"], 80)
            self.assertEqual(cand_m["processes"]["KonaSynthesizer"]["pre_ack_crashes"], 0)
            self.assertEqual(cand_m["processes"]["KonaSynthesizer"]["non_ui_sig9"], 2)
            base_f = cmp_mod.load_flight(r_base, selftest_dir=o_base, label="base")
            cand_f = cmp_mod.load_flight(r_cand, selftest_dir=o_cand, label="cand")
            rep = cmp_mod.compare_flights(base_f, cand_f)
            self.assertEqual(rep["critical_regressions"], 0, rep["regressions"])

    def test_v81_ui_core_sig9_and_fatal_sig11_still_critical(self):
        base_log = "VERMEER DEBUG: K70DBG004 events=10 tx=100 rx=1 log=100 dropped=0\nSWEET LOOP ACK FASTBOOT\n"
        cand_log = (
            "CRASH SpringBoard[26] sig 9\n"
            "CRASH driverkitd[42] sig 11\n"
            "VERMEER DEBUG: K70DBG004 events=10 tx=100 rx=1 log=100 dropped=0\n"
            "SWEET LOOP ACK FASTBOOT\n"
        )
        with tempfile.TemporaryDirectory() as td:
            root = Path(td)
            r_base, o_base = _make_run_dir(root, "base", base_log)
            r_cand, o_cand = _make_run_dir(root, "cand", cand_log)
            base_f = cmp_mod.load_flight(r_base, selftest_dir=o_base, label="base")
            cand_f = cmp_mod.load_flight(r_cand, selftest_dir=o_cand, label="cand")
            rep = cmp_mod.compare_flights(base_f, cand_f)
            self.assertEqual(rep["critical_regressions"], 2, rep["regressions"])


    def test_v82_ir3_cache_summary_clears_log_cap_saturation_warning(self) -> None:
        with_summary = (
            SAMPLE_BASELINE_SERIAL
            + "".join(
                "|backboardd| SWEET IR3 CACHE accepted bytes=2048 original_payload_checked=1 compiler_skipped=1\n"
                for _ in range(128)
            )
            + "|backboardd| SWEET IR3 CACHE SUMMARY t=256 miss=0 acc=256 st=0 rej=0 rb=981440 wb=0\n"
        )
        m_base = cmp_mod.parse_serial_text(
            with_summary, cmp_mod._empty_metrics("a", "serial_log", "a")
        )
        m_cand = cmp_mod.parse_serial_text(
            with_summary, cmp_mod._empty_metrics("b", "serial_log", "b")
        )
        self.assertEqual(m_cand["ir3_cache"]["per_process"]["backboardd"]["accepted"], 256)
        self.assertEqual(m_cand["ir3_cache"]["summary_procs"], ["backboardd"])
        self.assertEqual(m_cand["ir3_cache"]["log_cap_saturated_procs"], [])
        comp = cmp_mod.compare_flights(m_base, m_cand)
        self.assertEqual(comp["overall_status"], "CLEAN_PASS")
        self.assertEqual(comp["warnings"], 0)


if __name__ == "__main__":
    unittest.main(verbosity=2)
