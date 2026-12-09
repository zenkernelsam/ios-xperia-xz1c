#!/usr/bin/env python3
"""Stage 5 multi-dimensional offline flight regression comparator for Xperia XZ1C (lilac / FD540).

Compares any two flight evidence sources (live run_dir, standalone serial.raw.log, or
reproducibility/*.json observation reports) across:
  - Controller & ui_selftest verdicts, fastboot health, return completeness
  - VERMEER serial dropped count
  - M6 RT (Gallium vs GLES compute/render/blit & fallback counters)
  - M7 SYS (per-process system Metal Gallium/fallback telemetry)
  - M7 FB (per-pipeline fallback diagnostics: proc, stage, gcr, vs, fs, err)
  - IR3 CACHE (accepted/stored counts, per-process breakdown, payload bytes, log-cap saturation)
  - SWEET METAL missing selectors
  - SWEET QUIET STUB hits & per-process breakdown
  - ReportCrash total & AKS counts
  - v742 TSENS 20-zone thermal telemetry (zones, cpu/gpu/max min/avg/max, inv/oob/fail-closed)
  - Per-process alive & pre-ACK / post-ACK crash counts (Stage 3/4/5 apps)
  - ui_selftest multi-frame nz% & inter-frame visual diff checks

Outputs a Markdown comparison report (with red regression badges) and a structured JSON summary.
100% offline, read-only on inputs, zero device/fastboot/serial contact.
"""

from __future__ import annotations

import argparse
import json
import math
import re
import statistics
import sys
from dataclasses import dataclass, field
from pathlib import Path
from typing import Any, Dict, List, Optional, Sequence, Tuple

# ---------------------------------------------------------------------------
# Regex patterns grounded in gpu/metal/, gpu/sweetgl/, tools/device/
# ---------------------------------------------------------------------------

RE_VERMEER = re.compile(
    r"VERMEER DEBUG: K70DBG004 events=(\d+) tx=(\d+) rx=(\d+) log=(\d+) dropped=(\d+)"
)

RE_M6_RT = re.compile(
    r"SWEET METAL M6 RT mode=(\S+)\s+"
    r"cg=(\d+)\s+ce=(\d+)\s+cfb=(\d+)\s+"
    r"rg=(\d+)\s+re=(\d+)\s+rfb=(\d+)\s+rdfb=(\d+)\s+"
    r"c_ok=(\d+)/(\d+)\s+r_px=(\d+)/(\d+)"
    r"(?:\s+blit=(\d+)/(\d+))?\s+"
    r"fsn=(\d+)\s+"
    r"fb=air:(\d+),blend:(\d+),depth:(\d+),msaa:(\d+),cull:(\d+)"
)

RE_M7_SYS = re.compile(
    r"SWEET METAL M7 SYS mode=(\S+)\s+"
    r"(?:p=([A-Za-z0-9._-]+)\s+)?"
    r"sc_g=(\d+)\s+sc_fb=(\d+)\s+sr_g=(\d+)\s+sr_fb=(\d+)\s+"
    r"fb=air:(\d+),vdesc:(\d+),fmt:(\d+),mrt:(\d+),msaa:(\d+),sten:(\d+),inst:(\d+),other:(\d+)"
)

RE_M7_FB = re.compile(
    r"SWEET METAL M7 FB p=([^\s]+)\s+st=([CR])\s+gcr=(-?\d+)\s+"
    r"(?:fmt=(-?\d+)\s+)?vs=([^\s]+)\s+fs=([^\s]+)\s+err=(.*)$"
)
FATAL_CRASH_SIGNALS = frozenset({4, 6, 10, 11})
UI_CORE_PROCS = frozenset({
    "backboardd", "SpringBoard", "PosterBoard", "CollectionsPoster",
    "PaperBoard", "AegirPoster", "Preferences", "MobileSafari",
    "MobileSlideShow", "Camera", "MobileSMS", "MobileMail",
    "MobileCal", "MobileNotes", "Maps", "Weather", "Stocks", "Tips",
    "Contacts", "MobilePhone", "MobileTimer", "Calculator", "Compass",
    "VoiceMemos", "Books", "AppStore", "Files", "Health", "Reminders",
    "Music", "TV", "Podcasts", "Passbook", "Home", "Shortcuts",
    "Measure", "Magnifier", "Freeform", "News", "Translate",
})

RE_IR3_ACCEPTED = re.compile(
    r"(?:\|([^|]+)\|\s*)?SWEET IR3 CACHE accepted bytes=(\d+)"
)
RE_IR3_STORED = re.compile(
    r"(?:\|([^|]+)\|\s*)?SWEET IR3 CACHE stored key=([0-9a-fA-F]+)\s+bytes=(\d+)"
)
RE_IR3_SUMMARY = re.compile(
    r"(?:\|([^|]+)\|\s*)?SWEET IR3 CACHE SUMMARY "
    r"t=(\d+)\s+miss=(\d+)\s+acc=(\d+)\s+st=(\d+)\s+rej=(\d+)\s+rb=(\d+)\s+wb=(\d+)"
)

RE_METAL_MISSING = re.compile(
    r"(?:\|([^|]+)\|\s*)?SWEET METAL missing class=([^\s]+)\s+selector=([^\s]+)"
)

RE_QUIET_STUB = re.compile(
    r"SWEET QUIET STUB proc=([A-Za-z0-9._-]+)\s+pid=(\d+)\s+action=([A-Za-z0-9._-]+)"
)

RE_TSENS_OK = re.compile(
    r"SWEET TSENS V742: ok=1 v=(\d+)/(\d+)\s+"
    r"cpu=(-?\d+\.\d+)\s+gpu=(-?\d+\.\d+)\s+max=(-?\d+\.\d+)\s+"
    r"hw=(\d+\.\d+)/(\d+\.\d+)\s+"
    r"poll=(\d+)\s+inv=(\d+)\s+oob=(\d+)"
)
RE_TSENS_STOPPED = re.compile(
    r"SWEET TSENS V742: stopped=1 streak=(\d+)\s+inv=(\d+)\s+oob=(\d+)\s+"
    r"s0=([0-9a-fA-F]{8})\s+s1=([0-9a-fA-F]{8})"
)
RE_TSENS_ERR = re.compile(r"SWEET TSENS V742: ok=0 err=([^\s]+)")
RE_TSENS_BYPASSED = re.compile(r"SWEET TSENS V742: bypassed=1 arg=sweettsens=0")

RE_CRASH_LINE = re.compile(
    r"CRASH\s+([A-Za-z0-9._-]+)\[(\d+)\]\s+sig\s+(\d+)"
)
RE_PROC_PREFIX = re.compile(r"^\|([A-Za-z0-9._-]+)\|")
RE_EXEC_PROC = re.compile(r"\bexec\s+([A-Za-z0-9._-]+)\b")
RE_GALLIUM_CFG = re.compile(r"SWEET GALLIUM CFG proc=([A-Za-z0-9._-]+)")
RE_ACK_FASTBOOT = re.compile(r"SWEET LOOP ACK FASTBOOT\b")
RE_M5_COMPUTE = re.compile(
    r"SWEET GALLIUM M5 COMPUTE .*?match=(\d+)/(\d+).*?cus=(\d+)\s+dus=(\d+)"
)
RE_M5_R3_GFX = re.compile(
    r"SWEET GALLIUM M5-R3 GFX .*?vs_us=(\d+)\s+fs_us=(\d+)\s+px_match=(\d+)/(\d+)"
)

TRACKED_PROCESSES: Tuple[str, ...] = (
    "backboardd",
    "SpringBoard",
    "PosterBoard",
    "CollectionsPoster",
    "PaperBoard",
    "AegirPoster",
    "Preferences",
    "MobileSafari",
    "MobileSlideShow",
    "Camera",
    "MobileSMS",
    "MobileMail",
    "MobileCal",
    "MobileNotes",
    "MobileTimer",
    "Calculator",
    "Contacts",
    "Weather",
    "Maps",
    "Files",
    "Tips",
    "Reminders",
    "Stocks",
    "Compass",
    "VoiceMemos",
    "Health",
    "Books",
    "Music",
    "AppStore",
)

GOOD_VERDICTS = {"PASS", "GOALS_STABLE"}


# ---------------------------------------------------------------------------
# Helpers for parsing raw serial logs
# ---------------------------------------------------------------------------

def _parse_m6_line(line: str) -> Optional[Dict[str, Any]]:
    m = RE_M6_RT.search(line)
    if not m:
        return None
    return {
        "mode": m.group(1),
        "cg": int(m.group(2)),
        "ce": int(m.group(3)),
        "cfb": int(m.group(4)),
        "rg": int(m.group(5)),
        "re": int(m.group(6)),
        "rfb": int(m.group(7)),
        "rdfb": int(m.group(8)),
        "c_ok": int(m.group(9)),
        "c_total": int(m.group(10)),
        "r_px": int(m.group(11)),
        "r_px_total": int(m.group(12)),
        "blit_ok": int(m.group(13)) if m.group(13) is not None else None,
        "blit_total": int(m.group(14)) if m.group(14) is not None else None,
        "fsn": int(m.group(15)),
        "fb": {
            "air": int(m.group(16)),
            "blend": int(m.group(17)),
            "depth": int(m.group(18)),
            "msaa": int(m.group(19)),
            "cull": int(m.group(20)),
        },
        "raw": line.strip(),
    }


def _parse_m7_sys_line(line: str) -> Optional[Dict[str, Any]]:
    m = RE_M7_SYS.search(line)
    if not m:
        return None
    proc = m.group(2)
    if not proc:
        pm = RE_PROC_PREFIX.search(line)
        proc = pm.group(1) if pm else "unknown"
    return {
        "mode": m.group(1),
        "proc": proc,
        "sc_g": int(m.group(3)),
        "sc_fb": int(m.group(4)),
        "sr_g": int(m.group(5)),
        "sr_fb": int(m.group(6)),
        "fb": {
            "air": int(m.group(7)),
            "vdesc": int(m.group(8)),
            "fmt": int(m.group(9)),
            "mrt": int(m.group(10)),
            "msaa": int(m.group(11)),
            "sten": int(m.group(12)),
            "inst": int(m.group(13)),
            "other": int(m.group(14)),
        },
    }


def _empty_metrics(label: str, source_kind: str, source_path: str) -> Dict[str, Any]:
    return {
        "label": label,
        "source_kind": source_kind,
        "source_path": source_path,
        "token": None,
        "verdict": {
            "controller": None,
            "controller_reason": None,
            "selftest": None,
            "fastboot_healthy": None,
            "return_complete": None,
            "getvar_total": None,
        },
        "serial": {
            "log_bytes": None,
            "vermeer_samples": 0,
            "max_dropped": None,
            "dropped_zero": None,
        },
        "m6_rt": None,
        "m5_timing": {
            "compute_cus": None,
            "compute_dus": None,
            "gfx_vs_us": None,
            "gfx_fs_us": None,
        },
        "m7_sys": {
            "total_lines": 0,
            "per_process": {},
            "total_gallium": 0,
            "total_fallback": 0,
        },
        "m7_fb": {
            "count": 0,
            "entries": [],
        },
        "ir3_cache": {
            "total_events": 0,
            "accepted": 0,
            "stored": 0,
            "hit_rate_pct": None,
            "per_process": {},
            "bytes_total": 0,
            "bytes_median": None,
            "summary_procs": [],
            "log_cap_saturated_procs": [],
        },
        "metal_missing": {
            "count": 0,
            "selectors": [],
        },
        "quiet_stub": {
            "count": 0,
            "per_process": {},
        },
        "reportcrash": {
            "total": 0,
            "aks": 0,
        },
        "tsens": {
            "present": False,
            "bypassed": False,
            "sample_count": 0,
            "min_valid_zones": None,
            "max_valid_zones": None,
            "total_zones": 20,
            "cpu_min_c": None,
            "cpu_avg_c": None,
            "cpu_max_c": None,
            "gpu_min_c": None,
            "gpu_avg_c": None,
            "gpu_max_c": None,
            "max_temp_peak_c": None,
            "inv_max": 0,
            "oob_max": 0,
            "fail_closed_count": 0,
            "err_count": 0,
        },
        "processes": {},
        "ui_selftest": {
            "present": False,
            "playbook": None,
            "verdict": None,
            "frames": [],
            "visual_checks": {},
            "failures": [],
        },
    }


def parse_serial_text(text: str, metrics: Dict[str, Any]) -> Dict[str, Any]:
    """Populate flight metrics from raw serial log text."""
    lines = text.splitlines()
    metrics["serial"]["log_bytes"] = len(text.encode("utf-8", errors="replace"))

    vermeer_drops: List[int] = []
    m7_per_proc: Dict[str, Dict[str, Any]] = {}
    m7_fb_entries: List[Dict[str, Any]] = []
    ir3_per_proc: Dict[str, Dict[str, int]] = {}
    ir3_summary_per_proc: Dict[str, Dict[str, int]] = {}
    ir3_bytes: List[int] = []
    missing_selectors: List[str] = []
    quiet_per_proc: Dict[str, int] = {}
    rc_total = 0
    rc_aks = 0

    tsens_valid: List[int] = []
    tsens_cpu: List[float] = []
    tsens_gpu: List[float] = []
    tsens_max: List[float] = []
    tsens_inv_max = 0
    tsens_oob_max = 0
    tsens_fail_closed = 0
    tsens_err = 0
    tsens_bypassed = False
    tsens_total_zones = 20

    proc_state: Dict[str, Dict[str, int]] = {}
    ack_seen = False

    def _ensure_proc(name: str) -> Dict[str, int]:
        if name not in proc_state:
            proc_state[name] = {
                "seen_lines": 0,
                "gallium_cfg_hits": 0,
                "pre_ack_crashes": 0,
                "post_ack_crashes": 0,
            }
        return proc_state[name]

    for line in lines:
        if RE_ACK_FASTBOOT.search(line):
            ack_seen = True

        # VERMEER dropped
        mv = RE_VERMEER.search(line)
        if mv:
            vermeer_drops.append(int(mv.group(5)))

        # M6 RT
        if "SWEET METAL M6 RT" in line:
            parsed_m6 = _parse_m6_line(line)
            if parsed_m6:
                metrics["m6_rt"] = parsed_m6

        # M5 compute / M5-R3 gfx compile & dispatch timings
        if "SWEET GALLIUM M5 COMPUTE" in line:
            mm5 = RE_M5_COMPUTE.search(line)
            if mm5:
                metrics["m5_timing"]["compute_cus"] = int(mm5.group(3))
                metrics["m5_timing"]["compute_dus"] = int(mm5.group(4))
        if "SWEET GALLIUM M5-R3 GFX" in line:
            mm5g = RE_M5_R3_GFX.search(line)
            if mm5g:
                metrics["m5_timing"]["gfx_vs_us"] = int(mm5g.group(1))
                metrics["m5_timing"]["gfx_fs_us"] = int(mm5g.group(2))

        # M7 SYS
        if "SWEET METAL M7 SYS" in line:
            parsed_m7 = _parse_m7_sys_line(line)
            if parsed_m7:
                metrics["m7_sys"]["total_lines"] += 1
                proc = parsed_m7["proc"]
                # Keep highest cumulative snapshot per process
                prev = m7_per_proc.get(proc)
                cur_sum = (
                    parsed_m7["sc_g"]
                    + parsed_m7["sc_fb"]
                    + parsed_m7["sr_g"]
                    + parsed_m7["sr_fb"]
                )
                prev_sum = (
                    (prev["sc_g"] + prev["sc_fb"] + prev["sr_g"] + prev["sr_fb"])
                    if prev
                    else -1
                )
                if cur_sum >= prev_sum:
                    m7_per_proc[proc] = {
                        "sc_g": parsed_m7["sc_g"],
                        "sc_fb": parsed_m7["sc_fb"],
                        "sr_g": parsed_m7["sr_g"],
                        "sr_fb": parsed_m7["sr_fb"],
                        "fb": parsed_m7["fb"],
                        "lines": (prev["lines"] + 1) if prev else 1,
                    }
                else:
                    prev["lines"] += 1

        # M7 FB
        if "SWEET METAL M7 FB" in line:
            mfb = RE_M7_FB.search(line)
            if mfb:
                entry = {
                    "proc": mfb.group(1),
                    "stage": mfb.group(2),
                    "gcr": int(mfb.group(3)),
                    "vs": mfb.group(5),
                    "fs": mfb.group(6),
                    "err": mfb.group(7).strip(),
                }
                if mfb.group(4) is not None:
                    entry["fmt"] = int(mfb.group(4))
                m7_fb_entries.append(entry)

        # IR3 CACHE
        if "SWEET IR3 CACHE " in line:
            ma = RE_IR3_ACCEPTED.search(line)
            if ma:
                proc = ma.group(1) or "unknown"
                nbytes = int(ma.group(2))
                ir3_bytes.append(nbytes)
                rec = ir3_per_proc.setdefault(proc, {"accepted": 0, "stored": 0, "bytes": 0})
                rec["accepted"] += 1
                rec["bytes"] += nbytes
            else:
                ms = RE_IR3_STORED.search(line)
                if ms:
                    proc = ms.group(1) or "unknown"
                    nbytes = int(ms.group(3))
                    ir3_bytes.append(nbytes)
                    rec = ir3_per_proc.setdefault(proc, {"accepted": 0, "stored": 0, "bytes": 0})
                    rec["stored"] += 1
                    rec["bytes"] += nbytes
                else:
                    msum = RE_IR3_SUMMARY.search(line)
                    if msum:
                        proc = msum.group(1) or "unknown"
                        srec = ir3_summary_per_proc.setdefault(
                            proc, {"t": 0, "miss": 0, "acc": 0, "st": 0, "rej": 0, "rb": 0, "wb": 0}
                        )
                        t_val = int(msum.group(2))
                        if t_val >= srec["t"]:
                            srec["t"] = t_val
                            srec["miss"] = int(msum.group(3))
                            srec["acc"] = int(msum.group(4))
                            srec["st"] = int(msum.group(5))
                            srec["rej"] = int(msum.group(6))
                            srec["rb"] = int(msum.group(7))
                            srec["wb"] = int(msum.group(8))

        # SWEET METAL missing
        if "SWEET METAL missing" in line:
            mm = RE_METAL_MISSING.search(line)
            if mm:
                sig = f"{mm.group(2)}:{mm.group(3)}"
                missing_selectors.append(sig)
            else:
                missing_selectors.append(line.strip()[:120])

        # SWEET QUIET STUB
        if "SWEET QUIET STUB" in line:
            mq = RE_QUIET_STUB.search(line)
            if mq:
                quiet_per_proc[mq.group(1)] = quiet_per_proc.get(mq.group(1), 0) + 1

        # ReportCrash & AKS
        if "ReportCrash" in line:
            rc_total += 1
            if "AKS" in line or "aks" in line.lower():
                rc_aks += 1

        # TSENS V742
        if "SWEET TSENS V742:" in line:
            mt = RE_TSENS_OK.search(line)
            if mt:
                tsens_valid.append(int(mt.group(1)))
                tsens_total_zones = int(mt.group(2))
                tsens_cpu.append(float(mt.group(3)))
                tsens_gpu.append(float(mt.group(4)))
                tsens_max.append(float(mt.group(5)))
                tsens_inv_max = max(tsens_inv_max, int(mt.group(9)))
                tsens_oob_max = max(tsens_oob_max, int(mt.group(10)))
            elif RE_TSENS_STOPPED.search(line):
                tsens_fail_closed += 1
                ms2 = RE_TSENS_STOPPED.search(line)
                if ms2:
                    tsens_inv_max = max(tsens_inv_max, int(ms2.group(2)))
                    tsens_oob_max = max(tsens_oob_max, int(ms2.group(3)))
            elif RE_TSENS_ERR.search(line):
                tsens_err += 1
            elif RE_TSENS_BYPASSED.search(line):
                tsens_bypassed = True

        # Process presence & crashes
        mp = RE_PROC_PREFIX.match(line)
        if mp:
            pname = mp.group(1)
            if pname in TRACKED_PROCESSES:
                _ensure_proc(pname)["seen_lines"] += 1
        me = RE_EXEC_PROC.search(line)
        if me and me.group(1) in TRACKED_PROCESSES:
            _ensure_proc(me.group(1))["seen_lines"] += 1
        mgc = RE_GALLIUM_CFG.search(line)
        if mgc:
            _ensure_proc(mgc.group(1))["gallium_cfg_hits"] += 1
        mc = RE_CRASH_LINE.search(line)
        if mc:
            cproc = mc.group(1)
            sig_num = int(mc.group(3))
            rec = _ensure_proc(cproc)
            if ack_seen:
                rec["post_ack_crashes"] += 1
            elif sig_num == 9 and cproc not in UI_CORE_PROCS:
                # Non-UI background QUIET STUB sig 9 termination (v8.1 parity with ui_selftest.py)
                rec["non_ui_sig9"] = rec.get("non_ui_sig9", 0) + 1
            elif cproc in UI_CORE_PROCS or sig_num in FATAL_CRASH_SIGNALS:
                rec["pre_ack_crashes"] += 1
            else:
                rec["non_ui_other_sig"] = rec.get("non_ui_other_sig", 0) + 1

    # Finalize serial stats
    if vermeer_drops:
        metrics["serial"]["vermeer_samples"] = len(vermeer_drops)
        metrics["serial"]["max_dropped"] = max(vermeer_drops)
        metrics["serial"]["dropped_zero"] = max(vermeer_drops) == 0

    # Finalize M7 SYS
    metrics["m7_sys"]["per_process"] = m7_per_proc
    metrics["m7_sys"]["total_gallium"] = sum(
        v["sc_g"] + v["sr_g"] for v in m7_per_proc.values()
    )
    metrics["m7_sys"]["total_fallback"] = sum(
        v["sc_fb"] + v["sr_fb"] for v in m7_per_proc.values()
    )

    # Finalize M7 FB
    metrics["m7_fb"]["count"] = len(m7_fb_entries)
    metrics["m7_fb"]["entries"] = m7_fb_entries

    # Finalize IR3 CACHE (prefer cumulative SWEET IR3 CACHE SUMMARY when present)
    for proc, srec in ir3_summary_per_proc.items():
        rec = ir3_per_proc.setdefault(proc, {"accepted": 0, "stored": 0, "bytes": 0})
        rec["accepted"] = max(rec["accepted"], srec["acc"])
        rec["stored"] = max(rec["stored"], srec["st"])
        rec["bytes"] = max(rec["bytes"], srec["rb"] + srec["wb"])
        rec["summary_t"] = srec["t"]
        rec["summary_miss"] = srec["miss"]
        rec["summary_rej"] = srec["rej"]
    acc_total = sum(v["accepted"] for v in ir3_per_proc.values())
    sto_total = sum(v["stored"] for v in ir3_per_proc.values())
    ev_total = acc_total + sto_total
    metrics["ir3_cache"]["accepted"] = acc_total
    metrics["ir3_cache"]["stored"] = sto_total
    metrics["ir3_cache"]["total_events"] = ev_total
    metrics["ir3_cache"]["hit_rate_pct"] = (
        round(acc_total * 100.0 / ev_total, 2) if ev_total > 0 else None
    )
    metrics["ir3_cache"]["per_process"] = ir3_per_proc
    metrics["ir3_cache"]["bytes_total"] = max(
        sum(ir3_bytes), sum(v["bytes"] for v in ir3_per_proc.values())
    )
    metrics["ir3_cache"]["bytes_median"] = (
        int(statistics.median(ir3_bytes)) if ir3_bytes else None
    )
    metrics["ir3_cache"]["summary_procs"] = sorted(ir3_summary_per_proc.keys())
    saturated = [
        p
        for p, v in ir3_per_proc.items()
        if p not in ir3_summary_per_proc
        and (v["accepted"] >= 128 or (v["accepted"] + v["stored"]) >= 256)
    ]
    metrics["ir3_cache"]["log_cap_saturated_procs"] = sorted(saturated)

    # Finalize missing & quiet stub & reportcrash
    metrics["metal_missing"]["count"] = len(missing_selectors)
    metrics["metal_missing"]["selectors"] = sorted(set(missing_selectors))
    metrics["quiet_stub"]["count"] = sum(quiet_per_proc.values())
    metrics["quiet_stub"]["per_process"] = quiet_per_proc
    metrics["reportcrash"]["total"] = rc_total
    metrics["reportcrash"]["aks"] = rc_aks

    # Finalize TSENS
    if tsens_valid or tsens_fail_closed or tsens_err or tsens_bypassed:
        metrics["tsens"]["present"] = True
        metrics["tsens"]["bypassed"] = tsens_bypassed
        metrics["tsens"]["sample_count"] = len(tsens_valid)
        metrics["tsens"]["total_zones"] = tsens_total_zones
        if tsens_valid:
            metrics["tsens"]["min_valid_zones"] = min(tsens_valid)
            metrics["tsens"]["max_valid_zones"] = max(tsens_valid)
            metrics["tsens"]["cpu_min_c"] = round(min(tsens_cpu), 2)
            metrics["tsens"]["cpu_avg_c"] = round(statistics.mean(tsens_cpu), 2)
            metrics["tsens"]["cpu_max_c"] = round(max(tsens_cpu), 2)
            metrics["tsens"]["gpu_min_c"] = round(min(tsens_gpu), 2)
            metrics["tsens"]["gpu_avg_c"] = round(statistics.mean(tsens_gpu), 2)
            metrics["tsens"]["gpu_max_c"] = round(max(tsens_gpu), 2)
            metrics["tsens"]["max_temp_peak_c"] = round(max(tsens_max), 2)
        metrics["tsens"]["inv_max"] = tsens_inv_max
        metrics["tsens"]["oob_max"] = tsens_oob_max
        metrics["tsens"]["fail_closed_count"] = tsens_fail_closed
        metrics["tsens"]["err_count"] = tsens_err

    # Finalize processes
    metrics["processes"] = proc_state
    return metrics


# ---------------------------------------------------------------------------
# Loaders: run_dir, selftest_out_dir, reproducibility JSON
# ---------------------------------------------------------------------------

def _load_selftest_dir(selftest_dir: Path, metrics: Dict[str, Any]) -> None:
    rep_p = selftest_dir / "selftest_report.json"
    if not rep_p.exists():
        return
    rep = json.loads(rep_p.read_text(encoding="utf-8"))
    ui = metrics["ui_selftest"]
    ui["present"] = True
    ui["playbook"] = rep.get("playbook")
    ui["verdict"] = rep.get("verdict")
    metrics["verdict"]["selftest"] = rep.get("verdict")
    ui["visual_checks"] = rep.get("visual_checks") or {}
    ui["failures"] = list(rep.get("failures") or [])

    raw_frames = rep.get("frames")
    parsed_frames: List[Dict[str, Any]] = []
    if isinstance(raw_frames, dict):
        for label, info in raw_frames.items():
            if isinstance(info, dict):
                nz_pct = info.get("nz_pct")
                if nz_pct is None and info.get("nonblack_pct") is not None:
                    nz_pct = info.get("nonblack_pct")
                parsed_frames.append(
                    {
                        "label": label,
                        "file": info.get("file") or info.get("png"),
                        "bytes": info.get("bytes"),
                        "nz_pct": float(nz_pct) if nz_pct is not None else None,
                        "sha256": info.get("sha256"),
                    }
                )
    elif isinstance(raw_frames, list):
        for info in raw_frames:
            if isinstance(info, dict):
                nz_pct = info.get("nz_pct")
                if nz_pct is None and info.get("nonblack_pct") is not None:
                    nz_pct = info.get("nonblack_pct")
                parsed_frames.append(
                    {
                        "label": info.get("label") or info.get("file") or "frame",
                        "file": info.get("file"),
                        "bytes": info.get("bytes"),
                        "nz_pct": float(nz_pct) if nz_pct is not None else None,
                        "sha256": info.get("sha256"),
                    }
                )
    ui["frames"] = parsed_frames


def load_run_dir(
    run_dir: Path,
    label: Optional[str] = None,
    selftest_dir: Optional[Path] = None,
) -> Dict[str, Any]:
    metrics = _empty_metrics(label or run_dir.name, "run_dir", str(run_dir))

    res_p = run_dir / "result.json"
    if res_p.exists():
        res = json.loads(res_p.read_text(encoding="utf-8"))
        metrics["token"] = res.get("token")
        metrics["verdict"]["controller"] = res.get("result") or res.get("verdict")
        metrics["verdict"]["controller_reason"] = res.get("reason")

    ev_p = run_dir / "events.jsonl"
    if ev_p.exists():
        events = []
        for line in ev_p.read_text(encoding="utf-8", errors="replace").splitlines():
            try:
                events.append(json.loads(line))
            except json.JSONDecodeError:
                continue
        metrics["verdict"]["getvar_total"] = sum(
            1
            for e in events
            if e.get("state") == "health" and "getvar" in (e.get("argv") or [])
        )
        metrics["verdict"]["fastboot_healthy"] = any(
            e.get("state") == "FASTBOOT_HEALTHY" for e in events
        )
        ret_evs = [e for e in events if e.get("state") == "RETURN_LOG_EVIDENCE"]
        if ret_evs:
            metrics["verdict"]["return_complete"] = bool(ret_evs[-1].get("complete"))

    done_p = run_dir / "selftest-done.json"
    if done_p.exists():
        done = json.loads(done_p.read_text(encoding="utf-8"))
        metrics["token"] = metrics["token"] or done.get("token")
        metrics["verdict"]["selftest"] = done.get("verdict")
        if selftest_dir is None and done.get("out_dir"):
            cand = Path(done["out_dir"])
            if cand.exists():
                selftest_dir = cand

    # Serial log (cycle-01/serial.raw.log or direct serial.raw.log)
    raw_candidates = [
        run_dir / "cycle-01" / "serial.raw.log",
        run_dir / "serial.raw.log",
    ]
    for rp in raw_candidates:
        if rp.exists():
            raw_text = rp.read_bytes().decode("utf-8", errors="replace")
            parse_serial_text(raw_text, metrics)
            break

    if selftest_dir is None and (run_dir / "selftest_report.json").exists():
        selftest_dir = run_dir
    if selftest_dir is not None and selftest_dir.exists():
        _load_selftest_dir(selftest_dir, metrics)

    return metrics


def _select_json_flight_node(
    data: Dict[str, Any], flight_key: Optional[str]
) -> Tuple[str, Dict[str, Any]]:
    """Resolve the flight sub-dict inside a reproducibility/*.json report."""
    if flight_key:
        node: Any = data
        for part in flight_key.split("."):
            if isinstance(node, dict) and part in node:
                node = node[part]
            else:
                raise KeyError(f"Flight key '{flight_key}' not found in JSON")
        if not isinstance(node, dict):
            raise ValueError(f"Flight key '{flight_key}' did not resolve to a dict")
        return flight_key, node

    # Auto-detect common schemas
    for candidate in (
        "flight_a_stage4_app_smoke",
        "flight_a_stage3",
        "flight_b_stage4_smoke",
        "round_2_gpu_gallium_r1",
    ):
        if candidate in data and isinstance(data[candidate], dict):
            return candidate, data[candidate]
    if "rounds" in data and isinstance(data["rounds"], dict):
        # Prefer gpu round if present
        for rk, rv in data["rounds"].items():
            if "gpu" in rk and isinstance(rv, dict):
                return f"rounds.{rk}", rv
        first_k = next(iter(data["rounds"]))
        return f"rounds.{first_k}", data["rounds"][first_k]
    if "summary" in data and isinstance(data["summary"], dict):
        return "summary", data
    return "root", data


def load_repro_json(
    json_path: Path,
    flight_key: Optional[str] = None,
    label: Optional[str] = None,
) -> Dict[str, Any]:
    """Load flight metrics from a committed reproducibility/*.json observation file."""
    data = json.loads(json_path.read_text(encoding="utf-8"))
    resolved_key, node = _select_json_flight_node(data, flight_key)
    disp_label = label or f"{json_path.stem}:{resolved_key}"
    metrics = _empty_metrics(disp_label, "repro_json", f"{json_path}#{resolved_key}")

    summary = node.get("summary") if isinstance(node.get("summary"), dict) else node
    diag = (
        node.get("stage3_diagnostics")
        if isinstance(node.get("stage3_diagnostics"), dict)
        else data.get("stage3_diagnostics", {})
    )
    gpu_tel = summary.get("gpu_telemetry") if isinstance(summary.get("gpu_telemetry"), dict) else {}

    metrics["token"] = summary.get("token") or node.get("token")
    metrics["verdict"]["controller"] = (
        summary.get("controller_verdict")
        or summary.get("controller_result")
        or summary.get("results_result")
        or summary.get("result")
        or summary.get("verdict")
    )
    metrics["verdict"]["controller_reason"] = (
        summary.get("controller_reason")
        or summary.get("results_reason")
        or summary.get("reason")
    )
    metrics["verdict"]["selftest"] = summary.get("selftest_verdict")
    metrics["verdict"]["fastboot_healthy"] = summary.get("fastboot_healthy")
    metrics["verdict"]["return_complete"] = summary.get("return_complete")
    metrics["verdict"]["getvar_total"] = (
        summary.get("getvar_total")
        if summary.get("getvar_total") is not None
        else summary.get("total_getvar")
    )

    # Serial / VERMEER
    metrics["serial"]["log_bytes"] = summary.get("serial_raw_bytes") or summary.get("log_bytes")
    vermeer_line = summary.get("vermeer_last") or summary.get("dropped_line")
    if isinstance(vermeer_line, str):
        mv = RE_VERMEER.search(vermeer_line)
        if mv:
            d = int(mv.group(5))
            metrics["serial"]["vermeer_samples"] = 1
            metrics["serial"]["max_dropped"] = d
            metrics["serial"]["dropped_zero"] = d == 0
    elif summary.get("dropped_zero") is not None:
        metrics["serial"]["dropped_zero"] = bool(summary["dropped_zero"])
        metrics["serial"]["max_dropped"] = 0 if summary["dropped_zero"] else 1

    # M6 RT
    m6_line = summary.get("m6_rt") or gpu_tel.get("m6_rt_line")
    if isinstance(m6_line, str):
        metrics["m6_rt"] = _parse_m6_line(m6_line)

    # M5 timing
    m5c = summary.get("m5_compute") or gpu_tel.get("m5_compute_line")
    if isinstance(m5c, str):
        mm5 = RE_M5_COMPUTE.search(m5c)
        if mm5:
            metrics["m5_timing"]["compute_cus"] = int(mm5.group(3))
            metrics["m5_timing"]["compute_dus"] = int(mm5.group(4))
    m5g = summary.get("m5_r3_gfx") or gpu_tel.get("m5_r3_gfx_line")
    if isinstance(m5g, str):
        mm5g = RE_M5_R3_GFX.search(m5g)
        if mm5g:
            metrics["m5_timing"]["gfx_vs_us"] = int(mm5g.group(1))
            metrics["m5_timing"]["gfx_fs_us"] = int(mm5g.group(2))

    # M7 SYS
    m7_lines: List[str] = []
    if isinstance(summary.get("m7_sys_lines"), list):
        m7_lines.extend(x for x in summary["m7_sys_lines"] if isinstance(x, str))
    for k in ("m7_sys_backboardd", "m7_sys_springboard_sample", "m7_sys"):
        if isinstance(summary.get(k), str):
            m7_lines.append(summary[k])
    if isinstance(gpu_tel.get("m7_sys_line"), str):
        m7_lines.append(gpu_tel["m7_sys_line"])

    m7_per_proc: Dict[str, Dict[str, Any]] = {}
    for ln in m7_lines:
        p7 = _parse_m7_sys_line(ln)
        if not p7:
            continue
        proc = p7["proc"]
        prev = m7_per_proc.get(proc)
        m7_per_proc[proc] = {
            "sc_g": p7["sc_g"],
            "sc_fb": p7["sc_fb"],
            "sr_g": p7["sr_g"],
            "sr_fb": p7["sr_fb"],
            "fb": p7["fb"],
            "lines": (prev["lines"] + 1) if prev else 1,
        }
    m7_count = summary.get("m7_sys_count")
    if m7_count is None:
        sb_cnt = summary.get("m7_sys_springboard_count")
        if sb_cnt is not None:
            m7_count = int(sb_cnt) + (1 if summary.get("m7_sys_backboardd") else 0)
        else:
            m7_count = len(m7_lines)
    metrics["m7_sys"]["total_lines"] = int(m7_count)
    metrics["m7_sys"]["per_process"] = m7_per_proc
    metrics["m7_sys"]["total_gallium"] = sum(v["sc_g"] + v["sr_g"] for v in m7_per_proc.values())
    metrics["m7_sys"]["total_fallback"] = sum(v["sc_fb"] + v["sr_fb"] for v in m7_per_proc.values())

    # Processes (five_process_stage3 / nine_process_stage4 / stage4_processes)
    proc_map: Dict[str, Dict[str, int]] = {}
    ir3_per_proc: Dict[str, Dict[str, int]] = {}
    for pkey in ("five_process_stage3", "nine_process_stage4", "stage4_processes"):
        pm = summary.get(pkey)
        if isinstance(pm, dict):
            for pname, pinfo in pm.items():
                if not isinstance(pinfo, dict):
                    continue
                seen = int(
                    pinfo.get("lines")
                    or pinfo.get("gallium_env_hits")
                    or pinfo.get("gallium_metal_hits")
                    or 0
                )
                proc_map[pname] = {
                    "seen_lines": seen,
                    "gallium_cfg_hits": int(pinfo.get("gallium_cfg_hits", 0)),
                    "pre_ack_crashes": int(pinfo.get("pre_ack_crashes", 0)),
                    "post_ack_crashes": int(pinfo.get("post_ack_shutdown_sig11", 0)),
                }
                if pinfo.get("ir3_cache_hits") is not None:
                    hits = int(pinfo["ir3_cache_hits"])
                    ir3_per_proc[pname] = {"accepted": hits, "stored": 0, "bytes": 0}
    if diag:
        sb_crashes = int(diag.get("springboard_sig11_count", 0)) + int(
            diag.get("springboard_sig6_count", 0)
        )
        if sb_crashes > 0 or diag.get("springboard_gallium_cfg_hits"):
            proc_map["SpringBoard"] = {
                "seen_lines": max(
                    proc_map.get("SpringBoard", {}).get("seen_lines", 0),
                    int(diag.get("springboard_gallium_cfg_hits", 0)),
                ),
                "gallium_cfg_hits": int(diag.get("springboard_gallium_cfg_hits", 0)),
                "pre_ack_crashes": sb_crashes,
                "post_ack_crashes": 0,
            }
        if diag.get("springboard_ir3_cache_hits") is not None:
            ir3_per_proc["SpringBoard"] = {
                "accepted": int(diag["springboard_ir3_cache_hits"]),
                "stored": 0,
                "bytes": 0,
            }
    metrics["processes"] = proc_map

    # IR3 CACHE
    ir3_total = summary.get("ir3_cache_total")
    if ir3_total is None and ir3_per_proc:
        ir3_total = sum(v["accepted"] + v["stored"] for v in ir3_per_proc.values())
    if ir3_total is not None:
        metrics["ir3_cache"]["total_events"] = int(ir3_total)
        metrics["ir3_cache"]["accepted"] = sum(v["accepted"] for v in ir3_per_proc.values())
        metrics["ir3_cache"]["stored"] = sum(v["stored"] for v in ir3_per_proc.values())
        metrics["ir3_cache"]["per_process"] = ir3_per_proc
        metrics["ir3_cache"]["log_cap_saturated_procs"] = sorted(
            p for p, v in ir3_per_proc.items() if v["accepted"] >= 128
        )

    # SWEET METAL missing
    miss_cnt = summary.get("sweet_metal_missing_count")
    if miss_cnt is None:
        miss_cnt = summary.get("metal_missing_count")
    if miss_cnt is None and diag.get("missing_metal_selector_verbatim"):
        miss_cnt = len(diag["missing_metal_selector_verbatim"])
    metrics["metal_missing"]["count"] = int(miss_cnt or 0)
    if isinstance(diag.get("missing_metal_selector_verbatim"), list):
        sels = []
        for s in diag["missing_metal_selector_verbatim"]:
            mm = RE_METAL_MISSING.search(s)
            if mm:
                sels.append(f"{mm.group(2)}:{mm.group(3)}")
        metrics["metal_missing"]["selectors"] = sorted(set(sels))

    # QUIET STUB & ReportCrash
    qs_hits = summary.get("quiet_stub_hits")
    v741m = summary.get("v741_metrics") or summary.get("v740_periph_ux_turbo_metrics") or {}
    qsrc = v741m.get("quiet_stub_and_reportcrash") if isinstance(v741m, dict) else {}
    if qs_hits is None and isinstance(qsrc, dict):
        qs_hits = qsrc.get("quiet_stub_total_hits")
    metrics["quiet_stub"]["count"] = int(qs_hits or 0)

    rc_tot = summary.get("reportcrash_total")
    if rc_tot is None and isinstance(qsrc, dict):
        rc_tot = qsrc.get("reportcrash_exec_count")
    rc_aks = summary.get("reportcrash_aks")
    if rc_aks is None and isinstance(qsrc, dict):
        rc_aks = qsrc.get("reportcrash_aks_count")
    metrics["reportcrash"]["total"] = int(rc_tot or 0)
    metrics["reportcrash"]["aks"] = int(rc_aks or 0)

    # Frames / ui_selftest / scanout
    if isinstance(summary.get("frames"), list) and summary["frames"]:
        ui = metrics["ui_selftest"]
        ui["present"] = True
        ui["playbook"] = summary.get("selftest_playbook")
        ui["verdict"] = summary.get("selftest_verdict")
        ui["visual_checks"] = summary.get("visual_checks") or {}
        ui["failures"] = list((summary.get("visual_checks") or {}).get("failures") or [])
        ui["frames"] = [
            {
                "label": f.get("label") or f.get("file") or "frame",
                "file": f.get("file"),
                "bytes": f.get("bytes"),
                "nz_pct": float(f["nz_pct"]) if f.get("nz_pct") is not None else None,
                "sha256": f.get("sha256"),
            }
            for f in summary["frames"]
            if isinstance(f, dict)
        ]
    else:
        scan = summary.get("scanout_150s") or summary.get("scanout")
        if isinstance(scan, dict) and scan.get("nz_pct") is not None:
            ui = metrics["ui_selftest"]
            ui["present"] = True
            ui["playbook"] = "scanout_150s"
            ui["verdict"] = "PASS" if scan.get("verified") else "FAIL"
            ui["frames"] = [
                {
                    "label": "scanout_150s",
                    "file": "scanout_150s.png",
                    "bytes": scan.get("png_bytes"),
                    "nz_pct": float(scan["nz_pct"]),
                    "sha256": scan.get("png_sha256"),
                }
            ]

    return metrics


def load_flight(
    path: Path,
    flight_key: Optional[str] = None,
    label: Optional[str] = None,
    selftest_dir: Optional[Path] = None,
) -> Dict[str, Any]:
    if path.is_dir():
        return load_run_dir(path, label=label, selftest_dir=selftest_dir)
    if path.suffix.lower() == ".json":
        return load_repro_json(path, flight_key=flight_key, label=label)
    # Treat as raw serial log file
    metrics = _empty_metrics(label or path.name, "serial_log", str(path))
    text = path.read_bytes().decode("utf-8", errors="replace")
    parse_serial_text(text, metrics)
    if selftest_dir is not None and selftest_dir.exists():
        _load_selftest_dir(selftest_dir, metrics)
    return metrics


# ---------------------------------------------------------------------------
# Comparison & Regression Detection
# ---------------------------------------------------------------------------

@dataclass
class RegressionItem:
    severity: str  # "CRITICAL" or "WARNING"
    metric: str
    baseline: Any
    candidate: Any
    detail: str

    def to_dict(self) -> Dict[str, Any]:
        return {
            "severity": self.severity,
            "metric": self.metric,
            "baseline": self.baseline,
            "candidate": self.candidate,
            "detail": self.detail,
        }


def compare_flights(
    base: Dict[str, Any],
    cand: Dict[str, Any],
    *,
    nz_drop_threshold_pct: float = 5.0,
    tsens_peak_warn_c: float = 85.0,
    tsens_peak_crit_c: float = 95.0,
) -> Dict[str, Any]:
    regressions: List[RegressionItem] = []
    improvements: List[str] = []

    # 1. Verdict & return health
    bv, cv = base["verdict"]["controller"], cand["verdict"]["controller"]
    if bv in GOOD_VERDICTS and cv not in GOOD_VERDICTS and cv is not None:
        regressions.append(
            RegressionItem(
                "CRITICAL",
                "verdict.controller",
                bv,
                cv,
                f"Controller verdict regressed from {bv} to {cv} ({cand['verdict'].get('controller_reason')})",
            )
        )
    elif bv not in GOOD_VERDICTS and cv in GOOD_VERDICTS:
        improvements.append(f"Controller verdict improved: {bv} -> {cv}")

    if base["verdict"]["selftest"] == "PASS" and cand["verdict"]["selftest"] not in (None, "PASS"):
        regressions.append(
            RegressionItem(
                "CRITICAL",
                "verdict.selftest",
                base["verdict"]["selftest"],
                cand["verdict"]["selftest"],
                f"ui_selftest verdict regressed to {cand['verdict']['selftest']}",
            )
        )
    if base["verdict"]["fastboot_healthy"] is True and cand["verdict"]["fastboot_healthy"] is False:
        regressions.append(
            RegressionItem(
                "CRITICAL",
                "verdict.fastboot_healthy",
                True,
                False,
                "Fastboot return health check failed",
            )
        )
    if base["verdict"]["return_complete"] is True and cand["verdict"]["return_complete"] is False:
        regressions.append(
            RegressionItem(
                "CRITICAL",
                "verdict.return_complete",
                True,
                False,
                "4-phase return log evidence incomplete",
            )
        )

    # 2. VERMEER dropped
    bd, cd = base["serial"]["max_dropped"], cand["serial"]["max_dropped"]
    if cd is not None and cd > 0:
        regressions.append(
            RegressionItem(
                "CRITICAL",
                "serial.max_dropped",
                bd,
                cd,
                f"VERMEER serial dropped={cd} (> 0)",
            )
        )

    # 3. M6 RT
    bm6, cm6 = base["m6_rt"], cand["m6_rt"]
    if bm6 and cm6:
        for field_name in ("ce", "cfb", "re", "rfb", "rdfb"):
            if cm6[field_name] > bm6[field_name]:
                regressions.append(
                    RegressionItem(
                        "CRITICAL",
                        f"m6_rt.{field_name}",
                        bm6[field_name],
                        cm6[field_name],
                        f"M6 RT {field_name} increased ({bm6[field_name]} -> {cm6[field_name]})",
                    )
                )
        if cm6["c_ok"] < bm6["c_ok"] or cm6["r_px"] < bm6["r_px"]:
            regressions.append(
                RegressionItem(
                    "CRITICAL",
                    "m6_rt.pass_counts",
                    f"c_ok={bm6['c_ok']},r_px={bm6['r_px']}",
                    f"c_ok={cm6['c_ok']},r_px={cm6['r_px']}",
                    "M6 RT passing compute/render pixel count decreased",
                )
            )
        if (
            bm6.get("blit_ok") is not None
            and cm6.get("blit_ok") is not None
            and cm6["blit_ok"] < bm6["blit_ok"]
        ):
            regressions.append(
                RegressionItem(
                    "CRITICAL",
                    "m6_rt.blit_ok",
                    bm6["blit_ok"],
                    cm6["blit_ok"],
                    "M6 RT blit pass count decreased",
                )
            )
    elif bm6 and not cm6:
        regressions.append(
            RegressionItem(
                "CRITICAL",
                "m6_rt",
                "present",
                "missing",
                "M6 RT summary line missing in candidate flight",
            )
        )

    # 4. M7 SYS & M7 FB
    b_m7fb = base["m7_sys"]["total_fallback"]
    c_m7fb = cand["m7_sys"]["total_fallback"]
    if c_m7fb > b_m7fb:
        regressions.append(
            RegressionItem(
                "WARNING",
                "m7_sys.total_fallback",
                b_m7fb,
                c_m7fb,
                f"System Metal M7 SYS fallbacks increased ({b_m7fb} -> {c_m7fb})",
            )
        )
    if cand["m7_fb"]["count"] > base["m7_fb"]["count"]:
        regressions.append(
            RegressionItem(
                "WARNING",
                "m7_fb.count",
                base["m7_fb"]["count"],
                cand["m7_fb"]["count"],
                f"New M7 FB fallback diagnostic records emitted ({cand['m7_fb']['count']})",
            )
        )

    # 5. SWEET METAL missing
    bmiss, cmiss = base["metal_missing"]["count"], cand["metal_missing"]["count"]
    if cmiss > bmiss or (cmiss > 0 and bmiss == 0):
        regressions.append(
            RegressionItem(
                "CRITICAL",
                "metal_missing.count",
                bmiss,
                cmiss,
                f"SWEET METAL missing selectors increased ({bmiss} -> {cmiss}): {cand['metal_missing']['selectors']}",
            )
        )
    elif bmiss > 0 and cmiss == 0:
        improvements.append(f"SWEET METAL missing eliminated: {bmiss} -> 0")

    # 6. ReportCrash AKS
    baks, caks = base["reportcrash"]["aks"], cand["reportcrash"]["aks"]
    if caks > baks or (caks > 0 and baks == 0):
        regressions.append(
            RegressionItem(
                "CRITICAL",
                "reportcrash.aks",
                baks,
                caks,
                f"ReportCrash AKS count regressed ({baks} -> {caks})",
            )
        )

    # 7. Per-process pre-ACK crashes
    all_procs = sorted(set(base["processes"].keys()) | set(cand["processes"].keys()))
    proc_diffs: Dict[str, Dict[str, Any]] = {}
    for p in all_procs:
        bp = base["processes"].get(p, {})
        cp = cand["processes"].get(p, {})
        bc = int(bp.get("pre_ack_crashes", 0))
        cc = int(cp.get("pre_ack_crashes", 0))
        proc_diffs[p] = {
            "base_seen": int(bp.get("seen_lines", 0)),
            "cand_seen": int(cp.get("seen_lines", 0)),
            "base_pre_ack_crashes": bc,
            "cand_pre_ack_crashes": cc,
            "delta_pre_ack_crashes": cc - bc,
            "cand_post_ack_crashes": int(cp.get("post_ack_crashes", 0)),
        }
        if cc > bc:
            regressions.append(
                RegressionItem(
                    "CRITICAL",
                    f"process.{p}.pre_ack_crashes",
                    bc,
                    cc,
                    f"Process {p} pre-ACK crashes increased ({bc} -> {cc})",
                )
            )
        elif bc > 0 and cc == 0:
            improvements.append(f"Process {p} pre-ACK crashes eliminated: {bc} -> 0")

    # 8. TSENS 20-zone thermal checks
    bt, ct = base["tsens"], cand["tsens"]
    if ct["present"]:
        if ct["fail_closed_count"] > 0 or ct["err_count"] > 0:
            regressions.append(
                RegressionItem(
                    "CRITICAL",
                    "tsens.fail_closed",
                    bt["fail_closed_count"],
                    ct["fail_closed_count"] + ct["err_count"],
                    f"TSENS fail-closed/error detected (stopped={ct['fail_closed_count']}, err={ct['err_count']})",
                )
            )
        if ct["oob_max"] > 0:
            regressions.append(
                RegressionItem(
                    "CRITICAL",
                    "tsens.oob_max",
                    bt["oob_max"],
                    ct["oob_max"],
                    f"TSENS out-of-bounds temperature sensor count oob={ct['oob_max']}",
                )
            )
        if ct["min_valid_zones"] is not None and ct["min_valid_zones"] < ct["total_zones"]:
            regressions.append(
                RegressionItem(
                    "WARNING",
                    "tsens.min_valid_zones",
                    bt["min_valid_zones"],
                    ct["min_valid_zones"],
                    f"TSENS valid zones dipped to {ct['min_valid_zones']}/{ct['total_zones']}",
                )
            )
        if ct["max_temp_peak_c"] is not None:
            if ct["max_temp_peak_c"] >= tsens_peak_crit_c:
                regressions.append(
                    RegressionItem(
                        "CRITICAL",
                        "tsens.max_temp_peak_c",
                        bt["max_temp_peak_c"],
                        ct["max_temp_peak_c"],
                        f"TSENS peak temperature {ct['max_temp_peak_c']}C >= {tsens_peak_crit_c}C",
                    )
                )
            elif ct["max_temp_peak_c"] >= tsens_peak_warn_c:
                regressions.append(
                    RegressionItem(
                        "WARNING",
                        "tsens.max_temp_peak_c",
                        bt["max_temp_peak_c"],
                        ct["max_temp_peak_c"],
                        f"TSENS peak temperature {ct['max_temp_peak_c']}C >= {tsens_peak_warn_c}C",
                    )
                )

    # 9. ui_selftest frames nz% & inter-frame diff
    b_frames = {f["label"]: f for f in base["ui_selftest"]["frames"] if f.get("nz_pct") is not None}
    c_frames = {f["label"]: f for f in cand["ui_selftest"]["frames"] if f.get("nz_pct") is not None}
    frame_diffs: List[Dict[str, Any]] = []
    all_frame_labels = list(dict.fromkeys(list(b_frames.keys()) + list(c_frames.keys())))
    for fl in all_frame_labels:
        bf = b_frames.get(fl)
        cf = c_frames.get(fl)
        bnz = bf["nz_pct"] if bf else None
        cnz = cf["nz_pct"] if cf else None
        delta = round(cnz - bnz, 4) if (bnz is not None and cnz is not None) else None
        frame_diffs.append(
            {
                "label": fl,
                "base_nz_pct": bnz,
                "cand_nz_pct": cnz,
                "delta_nz_pct": delta,
            }
        )
        # Ignore intentionally dark/sleep frames
        is_sleep_frame = any(k in fl.lower() for k in ("sleep", "off", "blank", "dark"))
        if delta is not None and delta <= -nz_drop_threshold_pct and not is_sleep_frame:
            regressions.append(
                RegressionItem(
                    "CRITICAL",
                    f"ui_selftest.frame.{fl}.nz_pct",
                    bnz,
                    cnz,
                    f"Frame '{fl}' nz% dropped sharply by {delta:.2f}% ({bnz:.2f}% -> {cnz:.2f}%)",
                )
            )
        elif delta is not None and delta >= nz_drop_threshold_pct and not is_sleep_frame:
            improvements.append(f"Frame '{fl}' nz% improved: {bnz:.2f}% -> {cnz:.2f}%")

    # Also compare aggregate max nz% if frame labels differ (e.g. scanout_150s vs home_before)
    if b_frames and c_frames and not (set(b_frames.keys()) & set(c_frames.keys())):
        b_max_nz = max(f["nz_pct"] for f in b_frames.values())
        c_max_nz = max(f["nz_pct"] for f in c_frames.values())
        delta_max = round(c_max_nz - b_max_nz, 4)
        if delta_max <= -nz_drop_threshold_pct:
            regressions.append(
                RegressionItem(
                    "CRITICAL",
                    "ui_selftest.max_nz_pct",
                    b_max_nz,
                    c_max_nz,
                    f"Peak frame nz% dropped by {delta_max:.2f}% ({b_max_nz:.2f}% -> {c_max_nz:.2f}%)",
                )
            )
        elif delta_max >= nz_drop_threshold_pct:
            improvements.append(f"Peak frame nz% improved: {b_max_nz:.2f}% -> {c_max_nz:.2f}%")

    # Inter-frame visual diff & round-trip similarity check
    c_vchecks = cand["ui_selftest"].get("visual_checks") or {}
    b_vchecks = base["ui_selftest"].get("visual_checks") or {}
    _ROUNDTRIP_SIMILARITY_STEMS = (
        "home_before_vs_home_after",
        "home_before_vs_after_wake",
        "page1_vs_page1_after",
    )
    for k, cv_val in c_vchecks.items():
        if not isinstance(cv_val, (int, float)) or isinstance(cv_val, bool):
            continue
        if k.endswith("_min_diff_pct") or not k.endswith("_diff_pct"):
            continue
        stem = k[: -len("_diff_pct")]
        sim_key = f"{stem}_similarity_pct"
        min_sim_key = f"{stem}_min_similarity_pct"
        is_similarity_check = (
            sim_key in c_vchecks
            or min_sim_key in c_vchecks
            or sim_key in b_vchecks
            or stem in _ROUNDTRIP_SIMILARITY_STEMS
        )
        if is_similarity_check:
            # For round-trip Home/wake return checks, low diff_pct (e.g. 0.56% -> 99.44% similar)
            # is EXCELLENT consistency, NOT a regression. Gate on similarity_pct >= min_sim instead.
            sim_val = c_vchecks.get(sim_key)
            if not isinstance(sim_val, (int, float)) or isinstance(sim_val, bool):
                sim_val = round(100.0 - float(cv_val), 2)
            min_sim = c_vchecks.get(min_sim_key, 85.0)
            if not isinstance(min_sim, (int, float)) or isinstance(min_sim, bool):
                min_sim = 85.0
            b_sim = b_vchecks.get(sim_key)
            if sim_val < min_sim:
                regressions.append(
                    RegressionItem(
                        "CRITICAL",
                        f"ui_selftest.visual_checks.{sim_key}",
                        b_sim,
                        sim_val,
                        f"Round-trip similarity '{sim_key}' dropped to {sim_val}% (< {min_sim}%)",
                    )
                )
            continue

        bv_val = b_vchecks.get(k)
        if cv_val < 5.0 and (bv_val is None or bv_val >= 10.0):
            regressions.append(
                RegressionItem(
                    "CRITICAL",
                    f"ui_selftest.visual_checks.{k}",
                    bv_val,
                    cv_val,
                    f"Inter-frame diff '{k}' collapsed to {cv_val}% (< 5.0%)",
                )
            )

    # 10. IR3 cache log-cap saturation advisory
    if cand["ir3_cache"]["log_cap_saturated_procs"]:
        regressions.append(
            RegressionItem(
                "WARNING",
                "ir3_cache.log_cap_saturated",
                base["ir3_cache"]["log_cap_saturated_procs"],
                cand["ir3_cache"]["log_cap_saturated_procs"],
                f"IR3 CACHE log_count cap (>=128) saturated in: {', '.join(cand['ir3_cache']['log_cap_saturated_procs'])}",
            )
        )

    crit_count = sum(1 for r in regressions if r.severity == "CRITICAL")
    warn_count = sum(1 for r in regressions if r.severity == "WARNING")
    overall_status = (
        "REGRESSION_CRITICAL"
        if crit_count > 0
        else ("REGRESSION_WARNING" if warn_count > 0 else "CLEAN_PASS")
    )

    return {
        "overall_status": overall_status,
        "critical_regressions": crit_count,
        "warnings": warn_count,
        "regressions": [r.to_dict() for r in regressions],
        "improvements": improvements,
        "baseline": base,
        "candidate": cand,
        "process_diffs": proc_diffs,
        "frame_diffs": frame_diffs,
    }


# ---------------------------------------------------------------------------
# Markdown Renderer
# ---------------------------------------------------------------------------

def _fmt(val: Any) -> str:
    if val is None:
        return "—"
    if isinstance(val, bool):
        return "true" if val else "false"
    return str(val)


def _m6_summary_str(m6: Optional[Dict[str, Any]]) -> str:
    if not m6:
        return "—"
    blit = (
        f"blit={m6['blit_ok']}/{m6['blit_total']}"
        if m6.get("blit_ok") is not None
        else "blit=—"
    )
    fb = m6["fb"]
    fb_sum = sum(fb.values())
    return (
        f"cg={m6['cg']} ce={m6['ce']} cfb={m6['cfb']} "
        f"rg={m6['rg']} re={m6['re']} rfb={m6['rfb']} "
        f"c_ok={m6['c_ok']}/{m6['c_total']} r_px={m6['r_px']}/{m6['r_px_total']} "
        f"{blit} fb_sum={fb_sum}"
    )


def _tsens_summary_str(t: Dict[str, Any]) -> str:
    if not t.get("present"):
        return "— (pre-v742)"
    if t.get("bypassed"):
        return "bypassed (sweettsens=0)"
    return (
        f"n={t['sample_count']} v={t['min_valid_zones']}..{t['max_valid_zones']}/{t['total_zones']} "
        f"cpu={t['cpu_min_c']}/{t['cpu_avg_c']}/{t['cpu_max_c']}C "
        f"gpu={t['gpu_min_c']}/{t['gpu_avg_c']}/{t['gpu_max_c']}C "
        f"peak={t['max_temp_peak_c']}C inv={t['inv_max']} oob={t['oob_max']} "
        f"fc={t['fail_closed_count']}"
    )


def render_markdown(comp: Dict[str, Any]) -> str:
    base = comp["baseline"]
    cand = comp["candidate"]
    reg_metrics = {r["metric"]: r["severity"] for r in comp["regressions"]}

    def badge(metric_prefix: str) -> str:
        for m, sev in reg_metrics.items():
            if m == metric_prefix or m.startswith(metric_prefix + "."):
                return "🔴 CRITICAL" if sev == "CRITICAL" else "🟠 WARN"
        return "✅ OK"

    lines: List[str] = []
    status_icon = (
        "🔴"
        if comp["critical_regressions"] > 0
        else ("🟠" if comp["warnings"] > 0 else "✅")
    )
    lines.append(
        f"# Stage 5 Flight Regression Comparison: `{base['label']}` vs `{cand['label']}`"
    )
    lines.append("")
    lines.append(
        f"- **Overall Status**: {status_icon} **{comp['overall_status']}** "
        f"(critical={comp['critical_regressions']}, warnings={comp['warnings']})"
    )
    lines.append(f"- **Baseline**: `{base['label']}` (token=`{_fmt(base['token'])}`, source=`{base['source_path']}`)")
    lines.append(f"- **Candidate**: `{cand['label']}` (token=`{_fmt(cand['token'])}`, source=`{cand['source_path']}`)")
    lines.append("")

    if comp["regressions"]:
        lines.append("## 🚨 Detected Regressions & Advisories")
        lines.append("")
        for r in comp["regressions"]:
            icon = "🔴" if r["severity"] == "CRITICAL" else "🟠"
            lines.append(
                f"- {icon} **[{r['severity']}] `{r['metric']}`**: {r['detail']} "
                f"(baseline=`{_fmt(r['baseline'])}` → candidate=`{_fmt(r['candidate'])}`)"
            )
        lines.append("")

    if comp["improvements"]:
        lines.append("## 📈 Improvements")
        lines.append("")
        for imp in comp["improvements"]:
            lines.append(f"- ✅ {imp}")
        lines.append("")

    lines.append("## 1. Core Telemetry Summary")
    lines.append("")
    lines.append("| Dimension | Baseline | Candidate | Status |")
    lines.append("| --- | --- | --- | --- |")
    rows = [
        (
            "Controller Verdict",
            f"{_fmt(base['verdict']['controller'])} ({_fmt(base['verdict']['controller_reason'])})",
            f"{_fmt(cand['verdict']['controller'])} ({_fmt(cand['verdict']['controller_reason'])})",
            badge("verdict.controller"),
        ),
        (
            "Selftest Verdict",
            _fmt(base["verdict"]["selftest"]),
            _fmt(cand["verdict"]["selftest"]),
            badge("verdict.selftest"),
        ),
        (
            "Return / Fastboot Healthy",
            f"ret={_fmt(base['verdict']['return_complete'])}, fb={_fmt(base['verdict']['fastboot_healthy'])}, getvar={_fmt(base['verdict']['getvar_total'])}",
            f"ret={_fmt(cand['verdict']['return_complete'])}, fb={_fmt(cand['verdict']['fastboot_healthy'])}, getvar={_fmt(cand['verdict']['getvar_total'])}",
            badge("verdict.fastboot_healthy")
            if "verdict.fastboot_healthy" in reg_metrics
            else badge("verdict.return_complete"),
        ),
        (
            "VERMEER Serial dropped",
            _fmt(base["serial"]["max_dropped"]),
            _fmt(cand["serial"]["max_dropped"]),
            badge("serial.max_dropped"),
        ),
        (
            "M6 RT (FD540)",
            _m6_summary_str(base["m6_rt"]),
            _m6_summary_str(cand["m6_rt"]),
            badge("m6_rt"),
        ),
        (
            "M7 SYS (lines / G / FB)",
            f"{base['m7_sys']['total_lines']} / g={base['m7_sys']['total_gallium']} / fb={base['m7_sys']['total_fallback']}",
            f"{cand['m7_sys']['total_lines']} / g={cand['m7_sys']['total_gallium']} / fb={cand['m7_sys']['total_fallback']}",
            badge("m7_sys"),
        ),
        (
            "M7 FB Diagnostics",
            str(base["m7_fb"]["count"]),
            str(cand["m7_fb"]["count"]),
            badge("m7_fb"),
        ),
        (
            "IR3 CACHE (total / acc / sto)",
            f"{base['ir3_cache']['total_events']} ({base['ir3_cache']['accepted']}/{base['ir3_cache']['stored']})",
            f"{cand['ir3_cache']['total_events']} ({cand['ir3_cache']['accepted']}/{cand['ir3_cache']['stored']})",
            badge("ir3_cache"),
        ),
        (
            "SWEET METAL missing",
            str(base["metal_missing"]["count"]),
            str(cand["metal_missing"]["count"]),
            badge("metal_missing"),
        ),
        (
            "SWEET QUIET STUB hits",
            str(base["quiet_stub"]["count"]),
            str(cand["quiet_stub"]["count"]),
            "✅ OK",
        ),
        (
            "ReportCrash (total / AKS)",
            f"{base['reportcrash']['total']} / AKS={base['reportcrash']['aks']}",
            f"{cand['reportcrash']['total']} / AKS={cand['reportcrash']['aks']}",
            badge("reportcrash"),
        ),
        (
            "TSENS 20-zone Thermal",
            _tsens_summary_str(base["tsens"]),
            _tsens_summary_str(cand["tsens"]),
            badge("tsens"),
        ),
    ]
    for dim, bstr, cstr, st in rows:
        lines.append(f"| {dim} | {bstr} | {cstr} | {st} |")
    lines.append("")

    # Section 2: Process survival & crashes
    if comp["process_diffs"]:
        lines.append("## 2. Process Liveness & Crash Comparison")
        lines.append("")
        lines.append("| Process | Base Seen | Cand Seen | Base Pre-ACK Crash | Cand Pre-ACK Crash | Cand Post-ACK | Status |")
        lines.append("| --- | ---: | ---: | ---: | ---: | ---: | --- |")
        for p, pd in comp["process_diffs"].items():
            st = badge(f"process.{p}.pre_ack_crashes")
            lines.append(
                f"| `{p}` | {pd['base_seen']} | {pd['cand_seen']} | "
                f"{pd['base_pre_ack_crashes']} | {pd['cand_pre_ack_crashes']} | "
                f"{pd['cand_post_ack_crashes']} | {st} |"
            )
        lines.append("")

    # Section 3: ui_selftest frames & visual diffs
    if comp["frame_diffs"] or cand["ui_selftest"].get("visual_checks"):
        lines.append("## 3. UI Selftest Frames & Inter-Frame Visual Diffs")
        lines.append("")
        if comp["frame_diffs"]:
            lines.append("| Frame Label | Baseline nz% | Candidate nz% | Delta nz% | Status |")
            lines.append("| --- | ---: | ---: | ---: | --- |")
            for fd in comp["frame_diffs"]:
                bnz = f"{fd['base_nz_pct']:.2f}%" if fd["base_nz_pct"] is not None else "—"
                cnz = f"{fd['cand_nz_pct']:.2f}%" if fd["cand_nz_pct"] is not None else "—"
                dnz = f"{fd['delta_nz_pct']:+.2f}%" if fd["delta_nz_pct"] is not None else "—"
                st = badge(f"ui_selftest.frame.{fd['label']}.nz_pct")
                lines.append(f"| `{fd['label']}` | {bnz} | {cnz} | {dnz} | {st} |")
            lines.append("")
        bvc = base["ui_selftest"].get("visual_checks") or {}
        cvc = cand["ui_selftest"].get("visual_checks") or {}
        vc_keys = sorted(set(bvc.keys()) | set(cvc.keys()))
        vc_keys = [k for k in vc_keys if k != "failures"]
        if vc_keys:
            lines.append("| Visual Check | Baseline | Candidate | Status |")
            lines.append("| --- | ---: | ---: | --- |")
            for k in vc_keys:
                lines.append(
                    f"| `{k}` | {_fmt(bvc.get(k))} | {_fmt(cvc.get(k))} | "
                    f"{badge(f'ui_selftest.visual_checks.{k}')} |"
                )
            lines.append("")

    # Section 4: M7 FB details if any
    if cand["m7_fb"]["entries"]:
        lines.append("## 4. Candidate `M7 FB` Fallback Diagnostics")
        lines.append("")
        lines.append("| Process | Stage | gcr | VS | FS | Error |")
        lines.append("| --- | --- | ---: | --- | --- | --- |")
        for e in cand["m7_fb"]["entries"][:20]:
            lines.append(
                f"| `{e['proc']}` | `{e['stage']}` | {e['gcr']} | `{e['vs']}` | `{e['fs']}` | `{e['err']}` |"
            )
        lines.append("")

    return "\n".join(lines) + "\n"


# ---------------------------------------------------------------------------
# CLI
# ---------------------------------------------------------------------------

def build_arg_parser() -> argparse.ArgumentParser:
    ap = argparse.ArgumentParser(
        description="Offline Stage 5 multi-dimensional flight regression comparator for Xperia XZ1C (lilac / FD540)."
    )
    ap.add_argument("baseline", type=Path, help="Baseline flight run_dir, serial.raw.log, or reproducibility JSON")
    ap.add_argument("candidate", type=Path, help="Candidate flight run_dir, serial.raw.log, or reproducibility JSON")
    ap.add_argument("--flight-a", default=None, help="Optional JSON key path inside baseline reproducibility JSON")
    ap.add_argument("--flight-b", default=None, help="Optional JSON key path inside candidate reproducibility JSON")
    ap.add_argument("--label-a", default=None, help="Custom display label for baseline")
    ap.add_argument("--label-b", default=None, help="Custom display label for candidate")
    ap.add_argument("--selftest-a", type=Path, default=None, help="Optional ui_selftest output dir for baseline")
    ap.add_argument("--selftest-b", type=Path, default=None, help="Optional ui_selftest output dir for candidate")
    ap.add_argument("--md-out", type=Path, default=None, help="Write Markdown comparison report to path")
    ap.add_argument("--json-out", type=Path, default=None, help="Write JSON comparison summary to path")
    ap.add_argument("--nz-drop-threshold", type=float, default=5.0, help="Flag nz%% drop >= threshold (default: 5.0)")
    ap.add_argument("--fail-on-regression", action="store_true", help="Exit 2 if any CRITICAL regression is detected")
    return ap


def main(argv: Optional[Sequence[str]] = None) -> int:
    args = build_arg_parser().parse_args(argv)
    base = load_flight(args.baseline, flight_key=args.flight_a, label=args.label_a, selftest_dir=args.selftest_a)
    cand = load_flight(args.candidate, flight_key=args.flight_b, label=args.label_b, selftest_dir=args.selftest_b)
    comp = compare_flights(base, cand, nz_drop_threshold_pct=args.nz_drop_threshold)
    md = render_markdown(comp)

    if args.md_out:
        args.md_out.parent.mkdir(parents=True, exist_ok=True)
        args.md_out.write_text(md, encoding="utf-8")
    else:
        sys.stdout.write(md)

    if args.json_out:
        args.json_out.parent.mkdir(parents=True, exist_ok=True)
        args.json_out.write_text(
            json.dumps(comp, indent=2, ensure_ascii=False) + "\n", encoding="utf-8"
        )

    if args.fail_on_regression and comp["critical_regressions"] > 0:
        return 2
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
