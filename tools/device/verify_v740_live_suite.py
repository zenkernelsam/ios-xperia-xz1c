#!/usr/bin/env python3
"""Offline closed-loop verifier for the next v740 real-silicon wave.

Zero external dependencies (Python 3.12 stdlib only).
Aggregates and cross-verifies up to three v740 real-silicon run directories in one shot:
  1. Round 1: ramcpu-v740-r1  (v740-periph + 0 Gallium leak + dropped=0 + 4-phase return)
  2. Round 2: gpu-v740-turbo-r1 (v740-periph + ux-turbo + dropped=0 + 4-phase return)
  3. Round 3: ui_selftest.py v5 settings-brightness (selftest_report.json + PNG SHA256/IHDR
              integrity + visual diff + real WLED duty0 delta!=0 + sinks=7 + bounded FadePeriod
              + dropped=0 + 4-phase return)

Also emits a reproducibility/-ready actual observation draft JSON populated strictly
from parsed log/report measurements (never fabricating unmeasured fields).
"""

from __future__ import annotations

import argparse
import hashlib
import json
import re
import struct
import sys
from datetime import datetime, timezone
from pathlib import Path
from typing import Any

SCHEMA_VERSION = 1
EXPECTED_SERIAL = "BH905ND69G"
EXPECTED_VID = "0x1209"
EXPECTED_PID = "0x0001"
EXPECTED_PON = "0x06"
PANEL_W = 720
PANEL_H = 1280
MAX_SCANOUT_FRAMES = 4

# Derived verbatim from build/v740-kernel-prep-20261206/patches/0002-v740-backlight-fade-off-wake.patch
V740_BL_MIN_DUTY = 16
V740_BL_VERIFIED_CEILING = 2048
V740_BL_MAX_FADE_MS = 1500
# Q16.16 representation of 1500 ms: (1500 << 16) // 1000 = 98304
V740_BL_MAX_FADE_Q16 = (V740_BL_MAX_FADE_MS << 16) // 1000

TOKEN_RE = re.compile(r"^[0-9a-f]{16}$")
COM_PORT_RE = re.compile(r"^COM(\d+)$", re.IGNORECASE)
PNG_SIG = b"\x89PNG\r\n\x1a\n"

RE_LOOP_LIVE_ANY = re.compile(r"^SWEET LOOP LIVE proto=1 token=([0-9a-f]{16})\b")
RE_GALLIUM_LEAK = re.compile(r"\b(?:SWEET GALLIUM |SWEET METAL M6 RT mode=gallium)\b")
RE_M6_RT_LINE = re.compile(r"SWEET METAL M6 RT\b.*$")
RE_M7_SYS_LINE = re.compile(r"SWEET METAL M7 SYS\b.*$")
RE_M5_COMPUTE_LINE = re.compile(r"SWEET GALLIUM M5 COMPUTE\b.*$")
RE_M5_R3_GFX_LINE = re.compile(r"SWEET GALLIUM M5-R3 GFX\b.*$")
RE_CA_MATRIX_END_LINE = re.compile(r"SWEET CA MATRIX END\b.*$")
RE_GLAYOUT_END_LINE = re.compile(r"SWEET GLAYOUT END\b.*$")


def _find_repo_root(start: Path) -> Path:
    for cand in (start.resolve(), *start.resolve().parents):
        if (cand / "tools" / "device" / "v740_periph_verifier.py").is_file():
            return cand
    raise RuntimeError(f"Cannot locate repo root containing tools/device/v740_periph_verifier.py from {start}")


REPO_ROOT = _find_repo_root(Path(__file__).parent)
_TOOLS_DEVICE = str(REPO_ROOT / "tools" / "device")
if _TOOLS_DEVICE not in sys.path:
    sys.path.insert(0, _TOOLS_DEVICE)

import return_evidence  # noqa: E402
import v740_periph_verifier as v740v  # noqa: E402


def _sha256_bytes(data: bytes) -> str:
    return hashlib.sha256(data).hexdigest()


def _sha256_file(path: Path) -> str:
    return _sha256_bytes(path.read_bytes())


def _fade_q16_to_ms(fade_q16: int) -> int:
    """Exact Python mirror of lilac_bl_v740_fade_q16_to_ms()."""
    if fade_q16 <= 0:
        return 0
    return int((fade_q16 * 1000 + 32768) >> 16)


def _resolve_serial_log(run_dir: Path) -> Path | None:
    candidates = (
        run_dir / "cycle-01" / "serial.raw.log",
        run_dir / "serial.raw.log",
    )
    for cand in candidates:
        if cand.is_file():
            return cand
    return None


def _load_results_row(run_dir: Path) -> tuple[dict[str, Any] | None, list[str]]:
    results_path = run_dir / "results.json"
    if not results_path.is_file():
        return None, []
    try:
        data = json.loads(results_path.read_text(encoding="utf-8"))
    except (OSError, ValueError) as exc:
        return None, [f"invalid results.json ({results_path}): {exc}"]
    if isinstance(data, list) and len(data) == 1 and isinstance(data[0], dict):
        return data[0], []
    if isinstance(data, dict):
        return data, []
    return None, [f"unexpected results.json structure in {results_path}"]


def _extract_token_from_results(row: dict[str, Any] | None) -> str | None:
    if not isinstance(row, dict):
        return None
    for cand in (
        row.get("artifact", {}).get("token") if isinstance(row.get("artifact"), dict) else None,
        row.get("token"),
    ):
        if isinstance(cand, str) and TOKEN_RE.fullmatch(cand):
            return cand
    return None


def _extract_unique_live_token(raw_bytes: bytes) -> tuple[str | None, list[str]]:
    found: list[str] = []
    for raw_line in raw_bytes.splitlines():
        text = raw_line.rstrip(b"\r").decode("utf-8", errors="replace")
        m = RE_LOOP_LIVE_ANY.match(text)
        if m:
            found.append(m.group(1))
    unique = sorted(set(found))
    if len(unique) == 1:
        return unique[0], []
    if not unique:
        return None, ["missing 'SWEET LOOP LIVE proto=1 token=<16hex>' marker in serial.raw.log"]
    return None, [f"multiple distinct LIVE tokens found in serial.raw.log: {unique}"]


def _find_live_checkpoint_bytes(raw_bytes: bytes, token: str) -> int | None:
    needle = f"SWEET LOOP LIVE proto=1 token={token} ".encode("ascii")
    offset = 0
    for line in raw_bytes.splitlines(keepends=True):
        if line.startswith(needle):
            return offset + len(line)
        offset += len(line)
    return None


def _verify_four_phase_return(
    raw_bytes: bytes,
    token: str | None,
    results_row: dict[str, Any] | None = None,
) -> dict[str, Any]:
    regressions: list[str] = []
    if not token or not TOKEN_RE.fullmatch(token):
        return {
            "status": "FAIL",
            "complete": False,
            "reason": "MISSING_OR_INVALID_TOKEN",
            "current_token": token,
            "marker_positions": None,
            "final_reset_marker_seen": False,
            "regressions": ["cannot verify 4-phase return without valid 16-hex boot token"],
        }

    checkpoint = _find_live_checkpoint_bytes(raw_bytes, token)
    if checkpoint is None:
        return {
            "status": "FAIL",
            "complete": False,
            "reason": "PRE_RESET_LIVE_MISSING",
            "current_token": token,
            "marker_positions": None,
            "final_reset_marker_seen": False,
            "regressions": [f"missing pre-reset LIVE line for token {token}"],
        }

    inspected = return_evidence.inspect_return(raw_bytes, token, checkpoint, require_drain=True)
    if not inspected["complete"] or inspected["reason"] != "COMPLETE_CURRENT_BOOT_RETURN":
        regressions.append(
            f"4-phase return incomplete: reason={inspected['reason']} "
            f"positions={inspected['marker_positions']}"
        )

    if isinstance(results_row, dict):
        row_res = results_row.get("result")
        if row_res is not None and row_res != "PASS":
            regressions.append(f"results.json reported result={row_res!r} (expected 'PASS')")
        row_ret = results_row.get("return_evidence")
        if isinstance(row_ret, dict):
            if row_ret.get("complete") is not True or row_ret.get("reason") != "COMPLETE_CURRENT_BOOT_RETURN":
                regressions.append(
                    f"results.json return_evidence mismatch: complete={row_ret.get('complete')} "
                    f"reason={row_ret.get('reason')}"
                )
            row_tok = row_ret.get("current_token")
            if row_tok is not None and row_tok != token:
                regressions.append(
                    f"results.json return_evidence token {row_tok!r} != log token {token!r}"
                )

    return {
        "status": "PASS" if not regressions else "FAIL",
        "complete": bool(inspected["complete"]),
        "reason": inspected["reason"],
        "current_token": inspected["current_token"],
        "checkpoint_bytes": inspected["checkpoint_bytes"],
        "require_final_drain": inspected["require_final_drain"],
        "marker_positions": inspected["marker_positions"],
        "final_reset_marker_seen": bool(inspected["final_reset_marker_seen"]),
        "regressions": regressions,
    }


def _extract_last_line_matching(raw_bytes: bytes, pattern: re.Pattern[str]) -> str | None:
    matched: str | None = None
    for raw_line in raw_bytes.splitlines():
        text = raw_line.rstrip(b"\r").decode("utf-8", errors="replace")
        if pattern.search(text):
            matched = text
    return matched


def _extract_dropped_line(periph_report: dict[str, Any]) -> str | None:
    serial_chk = periph_report.get("checks", {}).get("serial_integrity", {})
    ev = serial_chk.get("evidence") or []
    for item in reversed(ev):
        txt = item.get("text", "")
        if "VERMEER DEBUG: K70DBG004 " in txt:
            return txt
    return None


def _verify_png_header_and_hash(png_path: Path) -> tuple[dict[str, Any] | None, list[str]]:
    if not png_path.is_file():
        return None, [f"missing PNG frame file: {png_path}"]
    raw = png_path.read_bytes()
    if len(raw) < 24 or raw[:8] != PNG_SIG or raw[12:16] != b"IHDR":
        return None, [f"invalid PNG header in {png_path.name}"]
    width, height = struct.unpack(">II", raw[16:24])
    errors: list[str] = []
    if (width, height) != (PANEL_W, PANEL_H):
        errors.append(f"PNG {png_path.name} dimensions {width}x{height} != {PANEL_W}x{PANEL_H}")
    return {
        "file": png_path.name,
        "bytes": len(raw),
        "sha256": _sha256_bytes(raw),
        "width": width,
        "height": height,
    }, errors


def verify_ramcpu_round(
    run_dir: Path,
    *,
    explicit_token: str | None = None,
    allow_idle_skip_off: bool = False,
    enable_v741: bool = False,
    require_v741_sleep_wake: bool = False,
    require_v741_hall_event: bool = False,
    enable_v742: bool = False,
    allow_v742_tsens_bypass: bool = False,
    min_v742_tsens_zones: int = 1,
    enable_v743: bool = False,
    allow_v743_cpufreq_bypass: bool = False,
    min_v743_cpufreq_clusters: int = 1,
    enable_v744: bool = False,
    allow_v744_pwrtele_bypass: bool = False,
    min_v744_pwrtele_domains: int = 1,
    enable_v745: bool = False,
    allow_v745_pmicrtc_bypass: bool = False,
    min_v745_pmicrtc_domains: int = 1,
    enable_v746: bool = False,
    allow_v746_vreg_bypass: bool = False,
    min_v746_vreg_domains: int = 1,
    enable_v747: bool = False,
    allow_v747_pmicgpio_bypass: bool = False,
    min_v747_pmicgpio_domains: int = 1,
    enable_v748: bool = False,
    allow_v748_vadc_bypass: bool = False,
    min_v748_vadc_domains: int = 1,
    enable_v749: bool = False,
    allow_v749_tempalarm_bypass: bool = False,
    min_v749_tempalarm_domains: int = 1,
    enable_v750: bool = False,
    allow_v750_coincell_bypass: bool = False,
    enable_v751: bool = False,
    allow_v751_revid_bypass: bool = False,
    min_v751_revid_domains: int = 1,
    enable_v752: bool = False,
    allow_v752_bcl_bypass: bool = False,
    enable_v753: bool = False,
    allow_v753_typec_bypass: bool = False,
    enable_v754: bool = False,
    allow_v754_flash_bypass: bool = False,
    enable_v755: bool = False,
    allow_v755_batif_bypass: bool = False,
    enable_v756: bool = False,
    allow_v756_dcin_bypass: bool = False,
    enable_v757: bool = False,
    allow_v757_chgr_bypass: bool = False,
    enable_v758: bool = False,
    allow_v758_rradc_bypass: bool = False,
    enable_v759: bool = False,
    allow_v759_pon_bypass: bool = False,
    enable_v760: bool = False,
    allow_v760_pdphy_bypass: bool = False,
    enable_v761: bool = False,
    allow_v761_wled_bypass: bool = False,
    enable_v762: bool = False,
    allow_v762_lpg_bypass: bool = False,
    enable_v763: bool = False,
    allow_v763_qnovo_bypass: bool = False,
    enable_v764: bool = False,
    allow_v764_misc_bypass: bool = False,
    enable_v765: bool = False,
    allow_v765_pmipon_bypass: bool = False,
    enable_v766: bool = False,
    allow_v766_smbmisc_bypass: bool = False,
    enable_v767: bool = False,
    allow_v767_otg_bypass: bool = False,
    enable_v768: bool = False,
    allow_v768_pm8005gpio_bypass: bool = False,
    enable_v769: bool = False,
    allow_v769_adctm_bypass: bool = False,
    enable_v770: bool = False,
    allow_v770_lpglut_bypass: bool = False,
    enable_v771: bool = False,
    allow_v771_fgmemif_bypass: bool = False,
    enable_v772: bool = False,
    allow_v772_fgbattsoc_bypass: bool = False,
    enable_v773: bool = False,
    allow_v773_fgbattinfo_bypass: bool = False,
    enable_v774: bool = False,
    allow_v774_pm8005s1_bypass: bool = False,
    enable_v775: bool = False,
    allow_v775_pm8005ta_bypass: bool = False,
    enable_v776: bool = False,
    allow_v776_pmi8998ta_bypass: bool = False,
    enable_v777: bool = False,
    allow_v777_pm8998ta_bypass: bool = False,
    enable_v778: bool = False,
    allow_v778_pm8998s10_bypass: bool = False,
    enable_v779: bool = False,
    allow_v779_pm8998s13_bypass: bool = False,
    enable_v780: bool = False,
    allow_v780_pmi8998ibb_bypass: bool = False,
    enable_v781: bool = False,
    allow_v781_pmi8998lab_bypass: bool = False,
    enable_v782: bool = False,
    allow_v782_pmi8998triled_bypass: bool = False,
    enable_v783: bool = False,
    allow_v783_pmi8998hap_bypass: bool = False,
    enable_v784: bool = False,
    allow_v784_pm8998gpio2_bypass: bool = False,
    enable_v785: bool = False,
    allow_v785_pm8998gpio7_bypass: bool = False,
    enable_v786: bool = False,
    allow_v786_pm8998gpio8_bypass: bool = False,
    enable_v787: bool = False,
    allow_v787_pm8998gpio9_bypass: bool = False,
) -> dict[str, Any]:
    run_dir = run_dir.resolve()
    regressions: list[str] = []
    if not run_dir.is_dir():
        return {
            "round": "ramcpu_v740",
            "verdict": "FAIL",
            "run_dir": str(run_dir),
            "regressions": [f"ramcpu run directory not found: {run_dir}"],
        }

    results_row, res_errs = _load_results_row(run_dir)
    regressions.extend(res_errs)
    log_path = _resolve_serial_log(run_dir)
    if log_path is None:
        regressions.append(f"serial.raw.log not found under {run_dir}")
        return {
            "round": "ramcpu_v740",
            "verdict": "FAIL",
            "run_dir": str(run_dir),
            "regressions": regressions,
        }

    raw_bytes = log_path.read_bytes()
    log_token, tok_errs = _extract_unique_live_token(raw_bytes)
    res_token = _extract_token_from_results(results_row)
    token = explicit_token or res_token or log_token
    if explicit_token and log_token and explicit_token != log_token:
        regressions.append(f"explicit token {explicit_token} != log LIVE token {log_token}")
    if res_token and log_token and res_token != log_token:
        regressions.append(f"results.json token {res_token} != log LIVE token {log_token}")
    if token is None:
        regressions.extend(tok_errs)

    r1_modes_list = ["v740-periph"]
    if enable_v741 or enable_v742 or enable_v743 or enable_v744 or enable_v745 or enable_v746 or enable_v747 or enable_v748 or enable_v749 or enable_v750 or enable_v751 or enable_v752 or enable_v753 or enable_v754 or enable_v755 or enable_v756 or enable_v757 or enable_v758 or enable_v759 or enable_v760 or enable_v761 or enable_v762 or enable_v763 or enable_v764 or enable_v765 or enable_v766 or enable_v767 or enable_v768 or enable_v769 or enable_v770 or enable_v771 or enable_v772 or enable_v773 or enable_v774 or enable_v775 or enable_v776 or enable_v777 or enable_v778 or enable_v779 or enable_v780 or enable_v781 or enable_v782 or enable_v783 or enable_v784 or enable_v785 or enable_v786 or enable_v787:
        r1_modes_list.append("v741")
    if enable_v742 or enable_v743 or enable_v744 or enable_v745 or enable_v746 or enable_v747 or enable_v748 or enable_v749 or enable_v750 or enable_v751 or enable_v752 or enable_v753 or enable_v754 or enable_v755 or enable_v756 or enable_v757 or enable_v758 or enable_v759 or enable_v760 or enable_v761 or enable_v762 or enable_v763 or enable_v764 or enable_v765 or enable_v766 or enable_v767 or enable_v768 or enable_v769 or enable_v770 or enable_v771 or enable_v772 or enable_v773 or enable_v774 or enable_v775 or enable_v776 or enable_v777 or enable_v778 or enable_v779 or enable_v780 or enable_v781 or enable_v782 or enable_v783 or enable_v784 or enable_v785 or enable_v786 or enable_v787:
        r1_modes_list.append("v742-tsens")
    if enable_v743 or enable_v744 or enable_v745 or enable_v746 or enable_v747 or enable_v748 or enable_v749 or enable_v750 or enable_v751 or enable_v752 or enable_v753 or enable_v754 or enable_v755 or enable_v756 or enable_v757 or enable_v758 or enable_v759 or enable_v760 or enable_v761 or enable_v762 or enable_v763 or enable_v764 or enable_v765 or enable_v766 or enable_v767 or enable_v768 or enable_v769 or enable_v770 or enable_v771 or enable_v772 or enable_v773 or enable_v774 or enable_v775 or enable_v776 or enable_v777 or enable_v778 or enable_v779 or enable_v780 or enable_v781 or enable_v782 or enable_v783 or enable_v784 or enable_v785 or enable_v786 or enable_v787:
        r1_modes_list.append("v743-cpufreq")
    if enable_v744 or enable_v745 or enable_v746 or enable_v747 or enable_v748 or enable_v749 or enable_v750 or enable_v751 or enable_v752 or enable_v753 or enable_v754 or enable_v755 or enable_v756 or enable_v757 or enable_v758 or enable_v759 or enable_v760 or enable_v761 or enable_v762 or enable_v763 or enable_v764 or enable_v765 or enable_v766 or enable_v767 or enable_v768 or enable_v769 or enable_v770 or enable_v771 or enable_v772 or enable_v773 or enable_v774 or enable_v775 or enable_v776 or enable_v777 or enable_v778 or enable_v779 or enable_v780 or enable_v781 or enable_v782 or enable_v783 or enable_v784 or enable_v785 or enable_v786 or enable_v787:
        r1_modes_list.append("v744-pwrtele")
    if enable_v745 or enable_v746 or enable_v747 or enable_v748 or enable_v749 or enable_v750 or enable_v751 or enable_v752 or enable_v753 or enable_v754 or enable_v755 or enable_v756 or enable_v757 or enable_v758 or enable_v759 or enable_v760 or enable_v761 or enable_v762 or enable_v763 or enable_v764 or enable_v765 or enable_v766 or enable_v767 or enable_v768 or enable_v769 or enable_v770 or enable_v771 or enable_v772 or enable_v773 or enable_v774 or enable_v775 or enable_v776 or enable_v777 or enable_v778 or enable_v779 or enable_v780 or enable_v781 or enable_v782 or enable_v783 or enable_v784 or enable_v785 or enable_v786 or enable_v787:
        r1_modes_list.append("v745-pmicrtc")
    if enable_v746 or enable_v747 or enable_v748 or enable_v749 or enable_v750 or enable_v751 or enable_v752 or enable_v753 or enable_v754 or enable_v755 or enable_v756 or enable_v757 or enable_v758 or enable_v759 or enable_v760 or enable_v761 or enable_v762 or enable_v763 or enable_v764 or enable_v765 or enable_v766 or enable_v767 or enable_v768 or enable_v769 or enable_v770 or enable_v771 or enable_v772 or enable_v773 or enable_v774 or enable_v775 or enable_v776 or enable_v777 or enable_v778 or enable_v779 or enable_v780 or enable_v781 or enable_v782 or enable_v783 or enable_v784 or enable_v785 or enable_v786 or enable_v787:
        r1_modes_list.append("v746-vreg")
    if enable_v747 or enable_v748 or enable_v749 or enable_v750 or enable_v751 or enable_v752 or enable_v753 or enable_v754 or enable_v755 or enable_v756 or enable_v757 or enable_v758 or enable_v759 or enable_v760 or enable_v761 or enable_v762 or enable_v763 or enable_v764 or enable_v765 or enable_v766 or enable_v767 or enable_v768 or enable_v769 or enable_v770 or enable_v771 or enable_v772 or enable_v773 or enable_v774 or enable_v775 or enable_v776 or enable_v777 or enable_v778 or enable_v779 or enable_v780 or enable_v781 or enable_v782 or enable_v783 or enable_v784 or enable_v785 or enable_v786 or enable_v787:
        r1_modes_list.append("v747-pmicgpio")
    if enable_v748 or enable_v749 or enable_v750 or enable_v751 or enable_v752 or enable_v753 or enable_v754 or enable_v755 or enable_v756 or enable_v757 or enable_v758 or enable_v759 or enable_v760 or enable_v761 or enable_v762 or enable_v763 or enable_v764 or enable_v765 or enable_v766 or enable_v767 or enable_v768 or enable_v769 or enable_v770 or enable_v771 or enable_v772 or enable_v773 or enable_v774 or enable_v775 or enable_v776 or enable_v777 or enable_v778 or enable_v779 or enable_v780 or enable_v781 or enable_v782 or enable_v783 or enable_v784 or enable_v785 or enable_v786 or enable_v787:
        r1_modes_list.append("v748-vadc")
    if enable_v749 or enable_v750 or enable_v751 or enable_v752 or enable_v753 or enable_v754 or enable_v755 or enable_v756 or enable_v757 or enable_v758 or enable_v759 or enable_v760 or enable_v761 or enable_v762 or enable_v763 or enable_v764 or enable_v765 or enable_v766 or enable_v767 or enable_v768 or enable_v769 or enable_v770 or enable_v771 or enable_v772 or enable_v773 or enable_v774 or enable_v775 or enable_v776 or enable_v777 or enable_v778 or enable_v779 or enable_v780 or enable_v781 or enable_v782 or enable_v783 or enable_v784 or enable_v785 or enable_v786 or enable_v787:
        r1_modes_list.append("v749-tempalarm")
    if enable_v750 or enable_v751 or enable_v752 or enable_v753 or enable_v754 or enable_v755 or enable_v756 or enable_v757 or enable_v758 or enable_v759 or enable_v760 or enable_v761 or enable_v762 or enable_v763 or enable_v764 or enable_v765 or enable_v766 or enable_v767 or enable_v768 or enable_v769 or enable_v770 or enable_v771 or enable_v772 or enable_v773 or enable_v774 or enable_v775 or enable_v776 or enable_v777 or enable_v778 or enable_v779 or enable_v780 or enable_v781 or enable_v782 or enable_v783 or enable_v784 or enable_v785 or enable_v786 or enable_v787:
        r1_modes_list.append("v750-coincell")
    if enable_v751 or enable_v752 or enable_v753 or enable_v754 or enable_v755 or enable_v756 or enable_v757 or enable_v758 or enable_v759 or enable_v760 or enable_v761 or enable_v762 or enable_v763 or enable_v764 or enable_v765 or enable_v766 or enable_v767 or enable_v768 or enable_v769 or enable_v770 or enable_v771 or enable_v772 or enable_v773 or enable_v774 or enable_v775 or enable_v776 or enable_v777 or enable_v778 or enable_v779 or enable_v780 or enable_v781 or enable_v782 or enable_v783 or enable_v784 or enable_v785 or enable_v786 or enable_v787:
        r1_modes_list.append("v751-revid")
    if enable_v752 or enable_v753 or enable_v754 or enable_v755 or enable_v756 or enable_v757 or enable_v758 or enable_v759 or enable_v760 or enable_v761 or enable_v762 or enable_v763 or enable_v764 or enable_v765 or enable_v766 or enable_v767 or enable_v768 or enable_v769 or enable_v770 or enable_v771 or enable_v772 or enable_v773 or enable_v774 or enable_v775 or enable_v776 or enable_v777 or enable_v778 or enable_v779 or enable_v780 or enable_v781 or enable_v782 or enable_v783 or enable_v784 or enable_v785 or enable_v786 or enable_v787:
        r1_modes_list.append("v752-bcl")
    if enable_v753 or enable_v754 or enable_v755 or enable_v756 or enable_v757 or enable_v758 or enable_v759 or enable_v760 or enable_v761 or enable_v762 or enable_v763 or enable_v764 or enable_v765 or enable_v766 or enable_v767 or enable_v768 or enable_v769 or enable_v770 or enable_v771 or enable_v772 or enable_v773 or enable_v774 or enable_v775 or enable_v776 or enable_v777 or enable_v778 or enable_v779 or enable_v780 or enable_v781 or enable_v782 or enable_v783 or enable_v784 or enable_v785 or enable_v786 or enable_v787:
        r1_modes_list.append("v753-typec")
    if enable_v754 or enable_v755 or enable_v756 or enable_v757 or enable_v758 or enable_v759 or enable_v760 or enable_v761 or enable_v762 or enable_v763 or enable_v764 or enable_v765 or enable_v766 or enable_v767 or enable_v768 or enable_v769 or enable_v770 or enable_v771 or enable_v772 or enable_v773 or enable_v774 or enable_v775 or enable_v776 or enable_v777 or enable_v778 or enable_v779 or enable_v780 or enable_v781 or enable_v782 or enable_v783 or enable_v784 or enable_v785 or enable_v786 or enable_v787:
        r1_modes_list.append("v754-flash")
    if enable_v755 or enable_v756 or enable_v757 or enable_v758 or enable_v759 or enable_v760 or enable_v761 or enable_v762 or enable_v763 or enable_v764 or enable_v765 or enable_v766 or enable_v767 or enable_v768 or enable_v769 or enable_v770 or enable_v771 or enable_v772 or enable_v773 or enable_v774 or enable_v775 or enable_v776 or enable_v777 or enable_v778 or enable_v779 or enable_v780 or enable_v781 or enable_v782 or enable_v783 or enable_v784 or enable_v785 or enable_v786 or enable_v787:
        r1_modes_list.append("v755-batif")
    if enable_v756 or enable_v757 or enable_v758 or enable_v759 or enable_v760 or enable_v761 or enable_v762 or enable_v763 or enable_v764 or enable_v765 or enable_v766 or enable_v767 or enable_v768 or enable_v769 or enable_v770 or enable_v771 or enable_v772 or enable_v773 or enable_v774 or enable_v775 or enable_v776 or enable_v777 or enable_v778 or enable_v779 or enable_v780 or enable_v781 or enable_v782 or enable_v783 or enable_v784 or enable_v785 or enable_v786 or enable_v787:
        r1_modes_list.append("v756-dcin")
    if enable_v757 or enable_v758 or enable_v759 or enable_v760 or enable_v761 or enable_v762 or enable_v763 or enable_v764 or enable_v765 or enable_v766 or enable_v767 or enable_v768 or enable_v769 or enable_v770 or enable_v771 or enable_v772 or enable_v773 or enable_v774 or enable_v775 or enable_v776 or enable_v777 or enable_v778 or enable_v779 or enable_v780 or enable_v781 or enable_v782 or enable_v783 or enable_v784 or enable_v785 or enable_v786 or enable_v787:
        r1_modes_list.append("v757-chgr")
    if enable_v758 or enable_v759 or enable_v760 or enable_v761 or enable_v762 or enable_v763 or enable_v764 or enable_v765 or enable_v766 or enable_v767 or enable_v768 or enable_v769 or enable_v770 or enable_v771 or enable_v772 or enable_v773 or enable_v774 or enable_v775 or enable_v776 or enable_v777 or enable_v778 or enable_v779 or enable_v780 or enable_v781 or enable_v782 or enable_v783 or enable_v784 or enable_v785 or enable_v786 or enable_v787:
        r1_modes_list.append("v758-rradc")
    if enable_v759 or enable_v760 or enable_v761 or enable_v762 or enable_v763 or enable_v764 or enable_v765 or enable_v766 or enable_v767 or enable_v768 or enable_v769 or enable_v770 or enable_v771 or enable_v772 or enable_v773 or enable_v774 or enable_v775 or enable_v776 or enable_v777 or enable_v778 or enable_v779 or enable_v780 or enable_v781 or enable_v782 or enable_v783 or enable_v784 or enable_v785 or enable_v786 or enable_v787:
        r1_modes_list.append("v759-pon")
    if enable_v760 or enable_v761 or enable_v762 or enable_v763 or enable_v764 or enable_v765 or enable_v766 or enable_v767 or enable_v768 or enable_v769 or enable_v770 or enable_v771 or enable_v772 or enable_v773 or enable_v774 or enable_v775 or enable_v776 or enable_v777 or enable_v778 or enable_v779 or enable_v780 or enable_v781 or enable_v782 or enable_v783 or enable_v784 or enable_v785 or enable_v786 or enable_v787:
        r1_modes_list.append("v760-pdphy")
    if enable_v761 or enable_v762 or enable_v763 or enable_v764 or enable_v765 or enable_v766 or enable_v767 or enable_v768 or enable_v769 or enable_v770 or enable_v771 or enable_v772 or enable_v773 or enable_v774 or enable_v775 or enable_v776 or enable_v777 or enable_v778 or enable_v779 or enable_v780 or enable_v781 or enable_v782 or enable_v783 or enable_v784 or enable_v785 or enable_v786 or enable_v787:
        r1_modes_list.append("v761-wled")
    if enable_v762 or enable_v763 or enable_v764 or enable_v765 or enable_v766 or enable_v767 or enable_v768 or enable_v769 or enable_v770 or enable_v771 or enable_v772 or enable_v773 or enable_v774 or enable_v775 or enable_v776 or enable_v777 or enable_v778 or enable_v779 or enable_v780 or enable_v781 or enable_v782 or enable_v783 or enable_v784 or enable_v785 or enable_v786 or enable_v787:
        r1_modes_list.append("v762-lpg")
    if enable_v763 or enable_v764 or enable_v765 or enable_v766 or enable_v767 or enable_v768 or enable_v769 or enable_v770 or enable_v771 or enable_v772 or enable_v773 or enable_v774 or enable_v775 or enable_v776 or enable_v777 or enable_v778 or enable_v779 or enable_v780 or enable_v781 or enable_v782 or enable_v783 or enable_v784 or enable_v785 or enable_v786 or enable_v787:
        r1_modes_list.append("v763-qnovo")
    if enable_v764 or enable_v765 or enable_v766 or enable_v767 or enable_v768 or enable_v769 or enable_v770 or enable_v771 or enable_v772 or enable_v773 or enable_v774 or enable_v775 or enable_v776 or enable_v777 or enable_v778 or enable_v779 or enable_v780 or enable_v781 or enable_v782 or enable_v783 or enable_v784 or enable_v785 or enable_v786 or enable_v787:
        r1_modes_list.append("v764-misc")
    if enable_v765 or enable_v766 or enable_v767 or enable_v768 or enable_v769 or enable_v770 or enable_v771 or enable_v772 or enable_v773 or enable_v774 or enable_v775 or enable_v776 or enable_v777 or enable_v778 or enable_v779 or enable_v780 or enable_v781 or enable_v782 or enable_v783 or enable_v784 or enable_v785 or enable_v786 or enable_v787:
        r1_modes_list.append("v765-pmipon")
    if enable_v766 or enable_v767 or enable_v768 or enable_v769 or enable_v770 or enable_v771 or enable_v772 or enable_v773 or enable_v774 or enable_v775 or enable_v776 or enable_v777 or enable_v778 or enable_v779 or enable_v780 or enable_v781 or enable_v782 or enable_v783 or enable_v784 or enable_v785 or enable_v786 or enable_v787:
        r1_modes_list.append("v766-smbmisc")
    if enable_v767 or enable_v768 or enable_v769 or enable_v770 or enable_v771 or enable_v772 or enable_v773 or enable_v774 or enable_v775 or enable_v776 or enable_v777 or enable_v778 or enable_v779 or enable_v780 or enable_v781 or enable_v782 or enable_v783 or enable_v784 or enable_v785 or enable_v786 or enable_v787:
        r1_modes_list.append("v767-otg")
    if enable_v768 or enable_v769 or enable_v770 or enable_v771 or enable_v772 or enable_v773 or enable_v774 or enable_v775 or enable_v776 or enable_v777 or enable_v778 or enable_v779 or enable_v780 or enable_v781 or enable_v782 or enable_v783 or enable_v784 or enable_v785 or enable_v786 or enable_v787:
        r1_modes_list.append("v768-pm8005gpio")
    if enable_v769 or enable_v770 or enable_v771 or enable_v772 or enable_v773 or enable_v774 or enable_v775 or enable_v776 or enable_v777 or enable_v778 or enable_v779 or enable_v780 or enable_v781 or enable_v782 or enable_v783 or enable_v784 or enable_v785 or enable_v786 or enable_v787:
        r1_modes_list.append("v769-adctm")
    if enable_v770 or enable_v771 or enable_v772 or enable_v773 or enable_v774 or enable_v775 or enable_v776 or enable_v777 or enable_v778 or enable_v779 or enable_v780 or enable_v781 or enable_v782 or enable_v783 or enable_v784 or enable_v785 or enable_v786 or enable_v787:
        r1_modes_list.append("v770-lpglut")
    if enable_v771 or enable_v772 or enable_v773 or enable_v774 or enable_v775 or enable_v776 or enable_v777 or enable_v778 or enable_v779 or enable_v780 or enable_v781 or enable_v782 or enable_v783 or enable_v784 or enable_v785 or enable_v786 or enable_v787:
        r1_modes_list.append("v771-fgmemif")
    if enable_v772 or enable_v773 or enable_v774 or enable_v775 or enable_v776 or enable_v777 or enable_v778 or enable_v779 or enable_v780 or enable_v781 or enable_v782 or enable_v783 or enable_v784 or enable_v785 or enable_v786 or enable_v787:
        r1_modes_list.append("v772-fgbattsoc")
    if enable_v773 or enable_v774 or enable_v775 or enable_v776 or enable_v777 or enable_v778 or enable_v779 or enable_v780 or enable_v781 or enable_v782 or enable_v783 or enable_v784 or enable_v785 or enable_v786 or enable_v787:
        r1_modes_list.append("v773-fgbattinfo")
    if enable_v774 or enable_v775 or enable_v776 or enable_v777 or enable_v778 or enable_v779 or enable_v780 or enable_v781 or enable_v782 or enable_v783 or enable_v784 or enable_v785 or enable_v786 or enable_v787:
        r1_modes_list.append("v774-pm8005s1")
    if enable_v775 or enable_v776 or enable_v777 or enable_v778 or enable_v779 or enable_v780 or enable_v781 or enable_v782 or enable_v783 or enable_v784 or enable_v785 or enable_v786 or enable_v787:
        r1_modes_list.append("v775-pm8005ta")
    if enable_v776 or enable_v777 or enable_v778 or enable_v779 or enable_v780 or enable_v781 or enable_v782 or enable_v783 or enable_v784 or enable_v785 or enable_v786 or enable_v787:
        r1_modes_list.append("v776-pmi8998ta")
    if enable_v777 or enable_v778 or enable_v779 or enable_v780 or enable_v781 or enable_v782 or enable_v783 or enable_v784 or enable_v785 or enable_v786 or enable_v787:
        r1_modes_list.append("v777-pm8998ta")
    if enable_v778 or enable_v779 or enable_v780 or enable_v781 or enable_v782 or enable_v783 or enable_v784 or enable_v785 or enable_v786 or enable_v787:
        r1_modes_list.append("v778-pm8998s10")
    if enable_v779 or enable_v780 or enable_v781 or enable_v782 or enable_v783 or enable_v784 or enable_v785 or enable_v786 or enable_v787:
        r1_modes_list.append("v779-pm8998s13")
    if enable_v780 or enable_v781 or enable_v782 or enable_v783 or enable_v784 or enable_v785 or enable_v786 or enable_v787:
        r1_modes_list.append("v780-pmi8998ibb")
    if enable_v781 or enable_v782 or enable_v783 or enable_v784 or enable_v785 or enable_v786 or enable_v787:
        r1_modes_list.append("v781-pmi8998lab")
    if enable_v782 or enable_v783 or enable_v784 or enable_v785 or enable_v786 or enable_v787:
        r1_modes_list.append("v782-pmi8998triled")
    if enable_v783 or enable_v784 or enable_v785 or enable_v786 or enable_v787:
        r1_modes_list.append("v783-pmi8998hap")
    if enable_v784 or enable_v785 or enable_v786 or enable_v787:
        r1_modes_list.append("v784-pm8998gpio2")
    if enable_v785 or enable_v786 or enable_v787:
        r1_modes_list.append("v785-pm8998gpio7")
    if enable_v786 or enable_v787:
        r1_modes_list.append("v786-pm8998gpio8")
    if enable_v787:
        r1_modes_list.append("v787-pm8998gpio9")
    r1_modes = tuple(r1_modes_list)
    periph_report = v740v.verify_log_bytes(
        raw_bytes,
        log_label=str(log_path),
        modes=r1_modes,
        token=token,
        allow_idle_skip_off=allow_idle_skip_off,
        require_v741_sleep_wake=require_v741_sleep_wake,
        require_v741_hall_event=require_v741_hall_event,
        allow_v742_tsens_bypass=allow_v742_tsens_bypass,
        min_v742_tsens_zones=min_v742_tsens_zones,
        allow_v743_cpufreq_bypass=allow_v743_cpufreq_bypass,
        min_v743_cpufreq_clusters=min_v743_cpufreq_clusters,
        allow_v744_pwrtele_bypass=allow_v744_pwrtele_bypass,
        min_v744_pwrtele_domains=min_v744_pwrtele_domains,
        allow_v745_pmicrtc_bypass=allow_v745_pmicrtc_bypass,
        min_v745_pmicrtc_domains=min_v745_pmicrtc_domains,
        allow_v746_vreg_bypass=allow_v746_vreg_bypass,
        min_v746_vreg_domains=min_v746_vreg_domains,
        allow_v747_pmicgpio_bypass=allow_v747_pmicgpio_bypass,
        min_v747_pmicgpio_domains=min_v747_pmicgpio_domains,
        allow_v748_vadc_bypass=allow_v748_vadc_bypass,
        min_v748_vadc_domains=min_v748_vadc_domains,
        allow_v749_tempalarm_bypass=allow_v749_tempalarm_bypass,
        min_v749_tempalarm_domains=min_v749_tempalarm_domains,
        allow_v750_coincell_bypass=allow_v750_coincell_bypass,
        allow_v751_revid_bypass=allow_v751_revid_bypass,
        min_v751_revid_domains=min_v751_revid_domains,
        allow_v752_bcl_bypass=allow_v752_bcl_bypass,
        allow_v753_typec_bypass=allow_v753_typec_bypass,
        allow_v754_flash_bypass=allow_v754_flash_bypass,
        allow_v755_batif_bypass=allow_v755_batif_bypass,
        allow_v756_dcin_bypass=allow_v756_dcin_bypass,
        allow_v757_chgr_bypass=allow_v757_chgr_bypass,
        allow_v758_rradc_bypass=allow_v758_rradc_bypass,
        allow_v759_pon_bypass=allow_v759_pon_bypass,
        allow_v760_pdphy_bypass=allow_v760_pdphy_bypass,
        allow_v761_wled_bypass=allow_v761_wled_bypass,
        allow_v762_lpg_bypass=allow_v762_lpg_bypass,
        allow_v763_qnovo_bypass=allow_v763_qnovo_bypass,
        allow_v764_misc_bypass=allow_v764_misc_bypass,
        allow_v765_pmipon_bypass=allow_v765_pmipon_bypass,
        allow_v766_smbmisc_bypass=allow_v766_smbmisc_bypass,
        allow_v767_otg_bypass=allow_v767_otg_bypass,
            allow_v768_pm8005gpio_bypass=allow_v768_pm8005gpio_bypass,
            allow_v769_adctm_bypass=allow_v769_adctm_bypass,
            allow_v770_lpglut_bypass=allow_v770_lpglut_bypass,
            allow_v771_fgmemif_bypass=allow_v771_fgmemif_bypass,
            allow_v772_fgbattsoc_bypass=allow_v772_fgbattsoc_bypass,
            allow_v773_fgbattinfo_bypass=allow_v773_fgbattinfo_bypass,
            allow_v774_pm8005s1_bypass=allow_v774_pm8005s1_bypass,
        allow_v775_pm8005ta_bypass=allow_v775_pm8005ta_bypass,
        allow_v776_pmi8998ta_bypass=allow_v776_pmi8998ta_bypass,
        allow_v777_pm8998ta_bypass=allow_v777_pm8998ta_bypass,
        allow_v778_pm8998s10_bypass=allow_v778_pm8998s10_bypass,
        allow_v779_pm8998s13_bypass=allow_v779_pm8998s13_bypass,
        allow_v780_pmi8998ibb_bypass=allow_v780_pmi8998ibb_bypass,
        allow_v781_pmi8998lab_bypass=allow_v781_pmi8998lab_bypass,
        allow_v782_pmi8998triled_bypass=allow_v782_pmi8998triled_bypass,
        allow_v783_pmi8998hap_bypass=allow_v783_pmi8998hap_bypass,
        allow_v784_pm8998gpio2_bypass=allow_v784_pm8998gpio2_bypass,
        allow_v785_pm8998gpio7_bypass=allow_v785_pm8998gpio7_bypass,
        allow_v786_pm8998gpio8_bypass=allow_v786_pm8998gpio8_bypass,
        allow_v787_pm8998gpio9_bypass=allow_v787_pm8998gpio9_bypass,
    )
    if periph_report["verdict"] != "PASS":
        regressions.extend(f"[v740-periph] {msg}" for msg in periph_report["regressions"])

    # Round 1 ramcpu (default gles) must have 0 Gallium lines.
    gallium_lines = 0
    for raw_line in raw_bytes.splitlines():
        text = raw_line.rstrip(b"\r").decode("utf-8", errors="replace")
        if RE_GALLIUM_LEAK.search(text):
            gallium_lines += 1
    if gallium_lines != 0:
        regressions.append(f"ramcpu default gles path leaked {gallium_lines} Gallium line(s) (expected 0)")

    ret_check = _verify_four_phase_return(raw_bytes, token, results_row)
    regressions.extend(f"[return] {msg}" for msg in ret_check["regressions"])

    return {
        "round": "ramcpu_v740",
        "verdict": "PASS" if not regressions else "FAIL",
        "run_dir": str(run_dir),
        "log_path": str(log_path),
        "log_bytes": len(raw_bytes),
        "log_sha256": _sha256_bytes(raw_bytes),
        "token": token,
        "results_result": results_row.get("result") if isinstance(results_row, dict) else None,
        "results_reason": results_row.get("reason") if isinstance(results_row, dict) else None,
        "final_state": results_row.get("final_state") if isinstance(results_row, dict) else None,
        "gallium_lines": gallium_lines,
        "dropped_zero": periph_report["checks"]["serial_integrity"]["metrics"]["dropped_zero"],
        "dropped_line": _extract_dropped_line(periph_report),
        "v740_periph_report": periph_report,
        "return_evidence": ret_check,
        "regressions": regressions,
    }


def verify_gpu_turbo_round(
    run_dir: Path,
    *,
    explicit_token: str | None = None,
    allow_idle_skip_off: bool = False,
    expect_safearea: str = "auto",
    require_glayout: bool = False,
    max_touch_delay_s: int = 15,
    max_reportcrash_exec: int = 5,
    max_reportcrash_aks: int = 50,
    enable_v741: bool = False,
    require_v741_sleep_wake: bool = False,
    require_v741_hall_event: bool = False,
    enable_v742: bool = False,
    allow_v742_tsens_bypass: bool = False,
    min_v742_tsens_zones: int = 1,
    enable_v743: bool = False,
    allow_v743_cpufreq_bypass: bool = False,
    min_v743_cpufreq_clusters: int = 1,
    enable_v744: bool = False,
    allow_v744_pwrtele_bypass: bool = False,
    min_v744_pwrtele_domains: int = 1,
    enable_v745: bool = False,
    allow_v745_pmicrtc_bypass: bool = False,
    min_v745_pmicrtc_domains: int = 1,
    enable_v746: bool = False,
    allow_v746_vreg_bypass: bool = False,
    min_v746_vreg_domains: int = 1,
    enable_v747: bool = False,
    allow_v747_pmicgpio_bypass: bool = False,
    min_v747_pmicgpio_domains: int = 1,
    enable_v748: bool = False,
    allow_v748_vadc_bypass: bool = False,
    min_v748_vadc_domains: int = 1,
    enable_v749: bool = False,
    allow_v749_tempalarm_bypass: bool = False,
    min_v749_tempalarm_domains: int = 1,
    enable_v750: bool = False,
    allow_v750_coincell_bypass: bool = False,
    enable_v751: bool = False,
    allow_v751_revid_bypass: bool = False,
    min_v751_revid_domains: int = 1,
    enable_v752: bool = False,
    allow_v752_bcl_bypass: bool = False,
    enable_v753: bool = False,
    allow_v753_typec_bypass: bool = False,
    enable_v754: bool = False,
    allow_v754_flash_bypass: bool = False,
    enable_v755: bool = False,
    allow_v755_batif_bypass: bool = False,
    enable_v756: bool = False,
    allow_v756_dcin_bypass: bool = False,
    enable_v757: bool = False,
    allow_v757_chgr_bypass: bool = False,
    enable_v758: bool = False,
    allow_v758_rradc_bypass: bool = False,
    enable_v759: bool = False,
    allow_v759_pon_bypass: bool = False,
    enable_v760: bool = False,
    allow_v760_pdphy_bypass: bool = False,
    enable_v761: bool = False,
    allow_v761_wled_bypass: bool = False,
    enable_v762: bool = False,
    allow_v762_lpg_bypass: bool = False,
    enable_v763: bool = False,
    allow_v763_qnovo_bypass: bool = False,
    enable_v764: bool = False,
    allow_v764_misc_bypass: bool = False,
    enable_v765: bool = False,
    allow_v765_pmipon_bypass: bool = False,
    enable_v766: bool = False,
    allow_v766_smbmisc_bypass: bool = False,
    enable_v767: bool = False,
    allow_v767_otg_bypass: bool = False,
    enable_v768: bool = False,
    allow_v768_pm8005gpio_bypass: bool = False,
    enable_v769: bool = False,
    allow_v769_adctm_bypass: bool = False,
    enable_v770: bool = False,
    allow_v770_lpglut_bypass: bool = False,
    enable_v771: bool = False,
    allow_v771_fgmemif_bypass: bool = False,
    enable_v772: bool = False,
    allow_v772_fgbattsoc_bypass: bool = False,
    enable_v773: bool = False,
    allow_v773_fgbattinfo_bypass: bool = False,
    enable_v774: bool = False,
    allow_v774_pm8005s1_bypass: bool = False,
    enable_v775: bool = False,
    allow_v775_pm8005ta_bypass: bool = False,
    enable_v776: bool = False,
    allow_v776_pmi8998ta_bypass: bool = False,
    enable_v777: bool = False,
    allow_v777_pm8998ta_bypass: bool = False,
    enable_v778: bool = False,
    allow_v778_pm8998s10_bypass: bool = False,
    enable_v779: bool = False,
    allow_v779_pm8998s13_bypass: bool = False,
    enable_v780: bool = False,
    allow_v780_pmi8998ibb_bypass: bool = False,
    enable_v781: bool = False,
    allow_v781_pmi8998lab_bypass: bool = False,
    enable_v782: bool = False,
    allow_v782_pmi8998triled_bypass: bool = False,
    enable_v783: bool = False,
    allow_v783_pmi8998hap_bypass: bool = False,
    enable_v784: bool = False,
    allow_v784_pm8998gpio2_bypass: bool = False,
    enable_v785: bool = False,
    allow_v785_pm8998gpio7_bypass: bool = False,
    enable_v786: bool = False,
    allow_v786_pm8998gpio8_bypass: bool = False,
    enable_v787: bool = False,
    allow_v787_pm8998gpio9_bypass: bool = False,
    round_name: str = "gpu_v740_turbo",
) -> dict[str, Any]:
    run_dir = run_dir.resolve()
    regressions: list[str] = []
    if not run_dir.is_dir():
        return {
            "round": round_name,
            "verdict": "FAIL",
            "run_dir": str(run_dir),
            "regressions": [f"gpu run directory not found: {run_dir}"],
        }

    results_row, res_errs = _load_results_row(run_dir)
    regressions.extend(res_errs)
    log_path = _resolve_serial_log(run_dir)
    if log_path is None:
        regressions.append(f"serial.raw.log not found under {run_dir}")
        return {
            "round": round_name,
            "verdict": "FAIL",
            "run_dir": str(run_dir),
            "regressions": regressions,
        }

    raw_bytes = log_path.read_bytes()
    log_token, tok_errs = _extract_unique_live_token(raw_bytes)
    res_token = _extract_token_from_results(results_row)
    token = explicit_token or res_token or log_token
    if explicit_token and log_token and explicit_token != log_token:
        regressions.append(f"explicit token {explicit_token} != log LIVE token {log_token}")
    if res_token and log_token and res_token != log_token:
        regressions.append(f"results.json token {res_token} != log LIVE token {log_token}")
    if token is None:
        regressions.extend(tok_errs)

    gpu_modes_list = ["v740-periph", "ux-turbo"]
    if enable_v741 or enable_v742 or enable_v743 or enable_v744 or enable_v745 or enable_v746 or enable_v747 or enable_v748 or enable_v749 or enable_v750 or enable_v751 or enable_v752 or enable_v753 or enable_v754 or enable_v755 or enable_v756 or enable_v757 or enable_v758 or enable_v759 or enable_v760 or enable_v761 or enable_v762 or enable_v763 or enable_v764 or enable_v765 or enable_v766 or enable_v767 or enable_v768 or enable_v769 or enable_v770 or enable_v771 or enable_v772 or enable_v773 or enable_v774 or enable_v775 or enable_v776 or enable_v777 or enable_v778 or enable_v779 or enable_v780 or enable_v781 or enable_v782 or enable_v783 or enable_v784 or enable_v785 or enable_v786 or enable_v787:
        gpu_modes_list.append("v741")
    if enable_v742 or enable_v743 or enable_v744 or enable_v745 or enable_v746 or enable_v747 or enable_v748 or enable_v749 or enable_v750 or enable_v751 or enable_v752 or enable_v753 or enable_v754 or enable_v755 or enable_v756 or enable_v757 or enable_v758 or enable_v759 or enable_v760 or enable_v761 or enable_v762 or enable_v763 or enable_v764 or enable_v765 or enable_v766 or enable_v767 or enable_v768 or enable_v769 or enable_v770 or enable_v771 or enable_v772 or enable_v773 or enable_v774 or enable_v775 or enable_v776 or enable_v777 or enable_v778 or enable_v779 or enable_v780 or enable_v781 or enable_v782 or enable_v783 or enable_v784 or enable_v785 or enable_v786 or enable_v787:
        gpu_modes_list.append("v742-tsens")
    if enable_v743 or enable_v744 or enable_v745 or enable_v746 or enable_v747 or enable_v748 or enable_v749 or enable_v750 or enable_v751 or enable_v752 or enable_v753 or enable_v754 or enable_v755 or enable_v756 or enable_v757 or enable_v758 or enable_v759 or enable_v760 or enable_v761 or enable_v762 or enable_v763 or enable_v764 or enable_v765 or enable_v766 or enable_v767 or enable_v768 or enable_v769 or enable_v770 or enable_v771 or enable_v772 or enable_v773 or enable_v774 or enable_v775 or enable_v776 or enable_v777 or enable_v778 or enable_v779 or enable_v780 or enable_v781 or enable_v782 or enable_v783 or enable_v784 or enable_v785 or enable_v786 or enable_v787:
        gpu_modes_list.append("v743-cpufreq")
    if enable_v744 or enable_v745 or enable_v746 or enable_v747 or enable_v748 or enable_v749 or enable_v750 or enable_v751 or enable_v752 or enable_v753 or enable_v754 or enable_v755 or enable_v756 or enable_v757 or enable_v758 or enable_v759 or enable_v760 or enable_v761 or enable_v762 or enable_v763 or enable_v764 or enable_v765 or enable_v766 or enable_v767 or enable_v768 or enable_v769 or enable_v770 or enable_v771 or enable_v772 or enable_v773 or enable_v774 or enable_v775 or enable_v776 or enable_v777 or enable_v778 or enable_v779 or enable_v780 or enable_v781 or enable_v782 or enable_v783 or enable_v784 or enable_v785 or enable_v786 or enable_v787:
        gpu_modes_list.append("v744-pwrtele")
    if enable_v745 or enable_v746 or enable_v747 or enable_v748 or enable_v749 or enable_v750 or enable_v751 or enable_v752 or enable_v753 or enable_v754 or enable_v755 or enable_v756 or enable_v757 or enable_v758 or enable_v759 or enable_v760 or enable_v761 or enable_v762 or enable_v763 or enable_v764 or enable_v765 or enable_v766 or enable_v767 or enable_v768 or enable_v769 or enable_v770 or enable_v771 or enable_v772 or enable_v773 or enable_v774 or enable_v775 or enable_v776 or enable_v777 or enable_v778 or enable_v779 or enable_v780 or enable_v781 or enable_v782 or enable_v783 or enable_v784 or enable_v785 or enable_v786 or enable_v787:
        gpu_modes_list.append("v745-pmicrtc")
    if enable_v746 or enable_v747 or enable_v748 or enable_v749 or enable_v750 or enable_v751 or enable_v752 or enable_v753 or enable_v754 or enable_v755 or enable_v756 or enable_v757 or enable_v758 or enable_v759 or enable_v760 or enable_v761 or enable_v762 or enable_v763 or enable_v764 or enable_v765 or enable_v766 or enable_v767 or enable_v768 or enable_v769 or enable_v770 or enable_v771 or enable_v772 or enable_v773 or enable_v774 or enable_v775 or enable_v776 or enable_v777 or enable_v778 or enable_v779 or enable_v780 or enable_v781 or enable_v782 or enable_v783 or enable_v784 or enable_v785 or enable_v786 or enable_v787:
        gpu_modes_list.append("v746-vreg")
    if enable_v747 or enable_v748 or enable_v749 or enable_v750 or enable_v751 or enable_v752 or enable_v753 or enable_v754 or enable_v755 or enable_v756 or enable_v757 or enable_v758 or enable_v759 or enable_v760 or enable_v761 or enable_v762 or enable_v763 or enable_v764 or enable_v765 or enable_v766 or enable_v767 or enable_v768 or enable_v769 or enable_v770 or enable_v771 or enable_v772 or enable_v773 or enable_v774 or enable_v775 or enable_v776 or enable_v777 or enable_v778 or enable_v779 or enable_v780 or enable_v781 or enable_v782 or enable_v783 or enable_v784 or enable_v785 or enable_v786 or enable_v787:
        gpu_modes_list.append("v747-pmicgpio")
    if enable_v748 or enable_v749 or enable_v750 or enable_v751 or enable_v752 or enable_v753 or enable_v754 or enable_v755 or enable_v756 or enable_v757 or enable_v758 or enable_v759 or enable_v760 or enable_v761 or enable_v762 or enable_v763 or enable_v764 or enable_v765 or enable_v766 or enable_v767 or enable_v768 or enable_v769 or enable_v770 or enable_v771 or enable_v772 or enable_v773 or enable_v774 or enable_v775 or enable_v776 or enable_v777 or enable_v778 or enable_v779 or enable_v780 or enable_v781 or enable_v782 or enable_v783 or enable_v784 or enable_v785 or enable_v786 or enable_v787:
        gpu_modes_list.append("v748-vadc")
    if enable_v749 or enable_v750 or enable_v751 or enable_v752 or enable_v753 or enable_v754 or enable_v755 or enable_v756 or enable_v757 or enable_v758 or enable_v759 or enable_v760 or enable_v761 or enable_v762 or enable_v763 or enable_v764 or enable_v765 or enable_v766 or enable_v767 or enable_v768 or enable_v769 or enable_v770 or enable_v771 or enable_v772 or enable_v773 or enable_v774 or enable_v775 or enable_v776 or enable_v777 or enable_v778 or enable_v779 or enable_v780 or enable_v781 or enable_v782 or enable_v783 or enable_v784 or enable_v785 or enable_v786 or enable_v787:
        gpu_modes_list.append("v749-tempalarm")
    if enable_v750 or enable_v751 or enable_v752 or enable_v753 or enable_v754 or enable_v755 or enable_v756 or enable_v757 or enable_v758 or enable_v759 or enable_v760 or enable_v761 or enable_v762 or enable_v763 or enable_v764 or enable_v765 or enable_v766 or enable_v767 or enable_v768 or enable_v769 or enable_v770 or enable_v771 or enable_v772 or enable_v773 or enable_v774 or enable_v775 or enable_v776 or enable_v777 or enable_v778 or enable_v779 or enable_v780 or enable_v781 or enable_v782 or enable_v783 or enable_v784 or enable_v785 or enable_v786 or enable_v787:
        gpu_modes_list.append("v750-coincell")
    if enable_v751 or enable_v752 or enable_v753 or enable_v754 or enable_v755 or enable_v756 or enable_v757 or enable_v758 or enable_v759 or enable_v760 or enable_v761 or enable_v762 or enable_v763 or enable_v764 or enable_v765 or enable_v766 or enable_v767 or enable_v768 or enable_v769 or enable_v770 or enable_v771 or enable_v772 or enable_v773 or enable_v774 or enable_v775 or enable_v776 or enable_v777 or enable_v778 or enable_v779 or enable_v780 or enable_v781 or enable_v782 or enable_v783 or enable_v784 or enable_v785 or enable_v786 or enable_v787:
        gpu_modes_list.append("v751-revid")
    if enable_v752 or enable_v753 or enable_v754 or enable_v755 or enable_v756 or enable_v757 or enable_v758 or enable_v759 or enable_v760 or enable_v761 or enable_v762 or enable_v763 or enable_v764 or enable_v765 or enable_v766 or enable_v767 or enable_v768 or enable_v769 or enable_v770 or enable_v771 or enable_v772 or enable_v773 or enable_v774 or enable_v775 or enable_v776 or enable_v777 or enable_v778 or enable_v779 or enable_v780 or enable_v781 or enable_v782 or enable_v783 or enable_v784 or enable_v785 or enable_v786 or enable_v787:
        gpu_modes_list.append("v752-bcl")
    if enable_v753 or enable_v754 or enable_v755 or enable_v756 or enable_v757 or enable_v758 or enable_v759 or enable_v760 or enable_v761 or enable_v762 or enable_v763 or enable_v764 or enable_v765 or enable_v766 or enable_v767 or enable_v768 or enable_v769 or enable_v770 or enable_v771 or enable_v772 or enable_v773 or enable_v774 or enable_v775 or enable_v776 or enable_v777 or enable_v778 or enable_v779 or enable_v780 or enable_v781 or enable_v782 or enable_v783 or enable_v784 or enable_v785 or enable_v786 or enable_v787:
        gpu_modes_list.append("v753-typec")
    if enable_v754 or enable_v755 or enable_v756 or enable_v757 or enable_v758 or enable_v759 or enable_v760 or enable_v761 or enable_v762 or enable_v763 or enable_v764 or enable_v765 or enable_v766 or enable_v767 or enable_v768 or enable_v769 or enable_v770 or enable_v771 or enable_v772 or enable_v773 or enable_v774 or enable_v775 or enable_v776 or enable_v777 or enable_v778 or enable_v779 or enable_v780 or enable_v781 or enable_v782 or enable_v783 or enable_v784 or enable_v785 or enable_v786 or enable_v787:
        gpu_modes_list.append("v754-flash")
    if enable_v755 or enable_v756 or enable_v757 or enable_v758 or enable_v759 or enable_v760 or enable_v761 or enable_v762 or enable_v763 or enable_v764 or enable_v765 or enable_v766 or enable_v767 or enable_v768 or enable_v769 or enable_v770 or enable_v771 or enable_v772 or enable_v773 or enable_v774 or enable_v775 or enable_v776 or enable_v777 or enable_v778 or enable_v779 or enable_v780 or enable_v781 or enable_v782 or enable_v783 or enable_v784 or enable_v785 or enable_v786 or enable_v787:
        gpu_modes_list.append("v755-batif")
    if enable_v756 or enable_v757 or enable_v758 or enable_v759 or enable_v760 or enable_v761 or enable_v762 or enable_v763 or enable_v764 or enable_v765 or enable_v766 or enable_v767 or enable_v768 or enable_v769 or enable_v770 or enable_v771 or enable_v772 or enable_v773 or enable_v774 or enable_v775 or enable_v776 or enable_v777 or enable_v778 or enable_v779 or enable_v780 or enable_v781 or enable_v782 or enable_v783 or enable_v784 or enable_v785 or enable_v786 or enable_v787:
        gpu_modes_list.append("v756-dcin")
    if enable_v757 or enable_v758 or enable_v759 or enable_v760 or enable_v761 or enable_v762 or enable_v763 or enable_v764 or enable_v765 or enable_v766 or enable_v767 or enable_v768 or enable_v769 or enable_v770 or enable_v771 or enable_v772 or enable_v773 or enable_v774 or enable_v775 or enable_v776 or enable_v777 or enable_v778 or enable_v779 or enable_v780 or enable_v781 or enable_v782 or enable_v783 or enable_v784 or enable_v785 or enable_v786 or enable_v787:
        gpu_modes_list.append("v757-chgr")
    if enable_v758 or enable_v759 or enable_v760 or enable_v761 or enable_v762 or enable_v763 or enable_v764 or enable_v765 or enable_v766 or enable_v767 or enable_v768 or enable_v769 or enable_v770 or enable_v771 or enable_v772 or enable_v773 or enable_v774 or enable_v775 or enable_v776 or enable_v777 or enable_v778 or enable_v779 or enable_v780 or enable_v781 or enable_v782 or enable_v783 or enable_v784 or enable_v785 or enable_v786 or enable_v787:
        gpu_modes_list.append("v758-rradc")
    if enable_v759 or enable_v760 or enable_v761 or enable_v762 or enable_v763 or enable_v764 or enable_v765 or enable_v766 or enable_v767 or enable_v768 or enable_v769 or enable_v770 or enable_v771 or enable_v772 or enable_v773 or enable_v774 or enable_v775 or enable_v776 or enable_v777 or enable_v778 or enable_v779 or enable_v780 or enable_v781 or enable_v782 or enable_v783 or enable_v784 or enable_v785 or enable_v786 or enable_v787:
        gpu_modes_list.append("v759-pon")
    if enable_v760 or enable_v761 or enable_v762 or enable_v763 or enable_v764 or enable_v765 or enable_v766 or enable_v767 or enable_v768 or enable_v769 or enable_v770 or enable_v771 or enable_v772 or enable_v773 or enable_v774 or enable_v775 or enable_v776 or enable_v777 or enable_v778 or enable_v779 or enable_v780 or enable_v781 or enable_v782 or enable_v783 or enable_v784 or enable_v785 or enable_v786 or enable_v787:
        gpu_modes_list.append("v760-pdphy")
    if enable_v761 or enable_v762 or enable_v763 or enable_v764 or enable_v765 or enable_v766 or enable_v767 or enable_v768 or enable_v769 or enable_v770 or enable_v771 or enable_v772 or enable_v773 or enable_v774 or enable_v775 or enable_v776 or enable_v777 or enable_v778 or enable_v779 or enable_v780 or enable_v781 or enable_v782 or enable_v783 or enable_v784 or enable_v785 or enable_v786 or enable_v787:
        gpu_modes_list.append("v761-wled")
    if enable_v762 or enable_v763 or enable_v764 or enable_v765 or enable_v766 or enable_v767 or enable_v768 or enable_v769 or enable_v770 or enable_v771 or enable_v772 or enable_v773 or enable_v774 or enable_v775 or enable_v776 or enable_v777 or enable_v778 or enable_v779 or enable_v780 or enable_v781 or enable_v782 or enable_v783 or enable_v784 or enable_v785 or enable_v786 or enable_v787:
        gpu_modes_list.append("v762-lpg")
    if enable_v763 or enable_v764 or enable_v765 or enable_v766 or enable_v767 or enable_v768 or enable_v769 or enable_v770 or enable_v771 or enable_v772 or enable_v773 or enable_v774 or enable_v775 or enable_v776 or enable_v777 or enable_v778 or enable_v779 or enable_v780 or enable_v781 or enable_v782 or enable_v783 or enable_v784 or enable_v785 or enable_v786 or enable_v787:
        gpu_modes_list.append("v763-qnovo")
    if enable_v764 or enable_v765 or enable_v766 or enable_v767 or enable_v768 or enable_v769 or enable_v770 or enable_v771 or enable_v772 or enable_v773 or enable_v774 or enable_v775 or enable_v776 or enable_v777 or enable_v778 or enable_v779 or enable_v780 or enable_v781 or enable_v782 or enable_v783 or enable_v784 or enable_v785 or enable_v786 or enable_v787:
        gpu_modes_list.append("v764-misc")
    if enable_v765 or enable_v766 or enable_v767 or enable_v768 or enable_v769 or enable_v770 or enable_v771 or enable_v772 or enable_v773 or enable_v774 or enable_v775 or enable_v776 or enable_v777 or enable_v778 or enable_v779 or enable_v780 or enable_v781 or enable_v782 or enable_v783 or enable_v784 or enable_v785 or enable_v786 or enable_v787:
        gpu_modes_list.append("v765-pmipon")
    if enable_v766 or enable_v767 or enable_v768 or enable_v769 or enable_v770 or enable_v771 or enable_v772 or enable_v773 or enable_v774 or enable_v775 or enable_v776 or enable_v777 or enable_v778 or enable_v779 or enable_v780 or enable_v781 or enable_v782 or enable_v783 or enable_v784 or enable_v785 or enable_v786 or enable_v787:
        gpu_modes_list.append("v766-smbmisc")
    if enable_v767 or enable_v768 or enable_v769 or enable_v770 or enable_v771 or enable_v772 or enable_v773 or enable_v774 or enable_v775 or enable_v776 or enable_v777 or enable_v778 or enable_v779 or enable_v780 or enable_v781 or enable_v782 or enable_v783 or enable_v784 or enable_v785 or enable_v786 or enable_v787:
        gpu_modes_list.append("v767-otg")
    if enable_v768 or enable_v769 or enable_v770 or enable_v771 or enable_v772 or enable_v773 or enable_v774 or enable_v775 or enable_v776 or enable_v777 or enable_v778 or enable_v779 or enable_v780 or enable_v781 or enable_v782 or enable_v783 or enable_v784 or enable_v785 or enable_v786 or enable_v787:
        gpu_modes_list.append("v768-pm8005gpio")
    if enable_v769 or enable_v770 or enable_v771 or enable_v772 or enable_v773 or enable_v774 or enable_v775 or enable_v776 or enable_v777 or enable_v778 or enable_v779 or enable_v780 or enable_v781 or enable_v782 or enable_v783 or enable_v784 or enable_v785 or enable_v786 or enable_v787:
        gpu_modes_list.append("v769-adctm")
    if enable_v770 or enable_v771 or enable_v772 or enable_v773 or enable_v774 or enable_v775 or enable_v776 or enable_v777 or enable_v778 or enable_v779 or enable_v780 or enable_v781 or enable_v782 or enable_v783 or enable_v784 or enable_v785 or enable_v786 or enable_v787:
        gpu_modes_list.append("v770-lpglut")
    if enable_v771 or enable_v772 or enable_v773 or enable_v774 or enable_v775 or enable_v776 or enable_v777 or enable_v778 or enable_v779 or enable_v780 or enable_v781 or enable_v782 or enable_v783 or enable_v784 or enable_v785 or enable_v786 or enable_v787:
        gpu_modes_list.append("v771-fgmemif")
    if enable_v772 or enable_v773 or enable_v774 or enable_v775 or enable_v776 or enable_v777 or enable_v778 or enable_v779 or enable_v780 or enable_v781 or enable_v782 or enable_v783 or enable_v784 or enable_v785 or enable_v786 or enable_v787:
        gpu_modes_list.append("v772-fgbattsoc")
    if enable_v773 or enable_v774 or enable_v775 or enable_v776 or enable_v777 or enable_v778 or enable_v779 or enable_v780 or enable_v781 or enable_v782 or enable_v783 or enable_v784 or enable_v785 or enable_v786 or enable_v787:
        gpu_modes_list.append("v773-fgbattinfo")
    if enable_v774 or enable_v775 or enable_v776 or enable_v777 or enable_v778 or enable_v779 or enable_v780 or enable_v781 or enable_v782 or enable_v783 or enable_v784 or enable_v785 or enable_v786 or enable_v787:
        gpu_modes_list.append("v774-pm8005s1")
    if enable_v775 or enable_v776 or enable_v777 or enable_v778 or enable_v779 or enable_v780 or enable_v781 or enable_v782 or enable_v783 or enable_v784 or enable_v785 or enable_v786 or enable_v787:
        gpu_modes_list.append("v775-pm8005ta")
    if enable_v776 or enable_v777 or enable_v778 or enable_v779 or enable_v780 or enable_v781 or enable_v782 or enable_v783 or enable_v784 or enable_v785 or enable_v786 or enable_v787:
        gpu_modes_list.append("v776-pmi8998ta")
    if enable_v777 or enable_v778 or enable_v779 or enable_v780 or enable_v781 or enable_v782 or enable_v783 or enable_v784 or enable_v785 or enable_v786 or enable_v787:
        gpu_modes_list.append("v777-pm8998ta")
    if enable_v778 or enable_v779 or enable_v780 or enable_v781 or enable_v782 or enable_v783 or enable_v784 or enable_v785 or enable_v786 or enable_v787:
        gpu_modes_list.append("v778-pm8998s10")
    if enable_v779 or enable_v780 or enable_v781 or enable_v782 or enable_v783 or enable_v784 or enable_v785 or enable_v786 or enable_v787:
        gpu_modes_list.append("v779-pm8998s13")
    if enable_v780 or enable_v781 or enable_v782 or enable_v783 or enable_v784 or enable_v785 or enable_v786 or enable_v787:
        gpu_modes_list.append("v780-pmi8998ibb")
    if enable_v781 or enable_v782 or enable_v783 or enable_v784 or enable_v785 or enable_v786 or enable_v787:
        gpu_modes_list.append("v781-pmi8998lab")
    if enable_v782 or enable_v783 or enable_v784 or enable_v785 or enable_v786 or enable_v787:
        gpu_modes_list.append("v782-pmi8998triled")
    if enable_v783 or enable_v784 or enable_v785 or enable_v786 or enable_v787:
        gpu_modes_list.append("v783-pmi8998hap")
    if enable_v784 or enable_v785 or enable_v786 or enable_v787:
        gpu_modes_list.append("v784-pm8998gpio2")
    if enable_v785 or enable_v786 or enable_v787:
        gpu_modes_list.append("v785-pm8998gpio7")
    if enable_v786 or enable_v787:
        gpu_modes_list.append("v786-pm8998gpio8")
    if enable_v787:
        gpu_modes_list.append("v787-pm8998gpio9")
    gpu_modes = tuple(gpu_modes_list)
    both_report = v740v.verify_log_bytes(
        raw_bytes,
        log_label=str(log_path),
        modes=gpu_modes,
        token=token,
        allow_idle_skip_off=allow_idle_skip_off,
        expect_safearea=expect_safearea,
        require_glayout=require_glayout,
        max_touch_delay_s=max_touch_delay_s,
        max_reportcrash_exec=max_reportcrash_exec,
        max_reportcrash_aks=max_reportcrash_aks,
        require_v741_sleep_wake=require_v741_sleep_wake,
        require_v741_hall_event=require_v741_hall_event,
        allow_v742_tsens_bypass=allow_v742_tsens_bypass,
        min_v742_tsens_zones=min_v742_tsens_zones,
        allow_v743_cpufreq_bypass=allow_v743_cpufreq_bypass,
        min_v743_cpufreq_clusters=min_v743_cpufreq_clusters,
        allow_v744_pwrtele_bypass=allow_v744_pwrtele_bypass,
        min_v744_pwrtele_domains=min_v744_pwrtele_domains,
        allow_v745_pmicrtc_bypass=allow_v745_pmicrtc_bypass,
        min_v745_pmicrtc_domains=min_v745_pmicrtc_domains,
        allow_v746_vreg_bypass=allow_v746_vreg_bypass,
        min_v746_vreg_domains=min_v746_vreg_domains,
        allow_v747_pmicgpio_bypass=allow_v747_pmicgpio_bypass,
        min_v747_pmicgpio_domains=min_v747_pmicgpio_domains,
        allow_v748_vadc_bypass=allow_v748_vadc_bypass,
        min_v748_vadc_domains=min_v748_vadc_domains,
        allow_v749_tempalarm_bypass=allow_v749_tempalarm_bypass,
        min_v749_tempalarm_domains=min_v749_tempalarm_domains,
        allow_v750_coincell_bypass=allow_v750_coincell_bypass,
        allow_v751_revid_bypass=allow_v751_revid_bypass,
        min_v751_revid_domains=min_v751_revid_domains,
        allow_v752_bcl_bypass=allow_v752_bcl_bypass,
        allow_v753_typec_bypass=allow_v753_typec_bypass,
        allow_v754_flash_bypass=allow_v754_flash_bypass,
        allow_v755_batif_bypass=allow_v755_batif_bypass,
        allow_v756_dcin_bypass=allow_v756_dcin_bypass,
        allow_v757_chgr_bypass=allow_v757_chgr_bypass,
        allow_v758_rradc_bypass=allow_v758_rradc_bypass,
        allow_v759_pon_bypass=allow_v759_pon_bypass,
        allow_v760_pdphy_bypass=allow_v760_pdphy_bypass,
        allow_v761_wled_bypass=allow_v761_wled_bypass,
        allow_v762_lpg_bypass=allow_v762_lpg_bypass,
        allow_v763_qnovo_bypass=allow_v763_qnovo_bypass,
        allow_v764_misc_bypass=allow_v764_misc_bypass,
        allow_v765_pmipon_bypass=allow_v765_pmipon_bypass,
        allow_v766_smbmisc_bypass=allow_v766_smbmisc_bypass,
        allow_v767_otg_bypass=allow_v767_otg_bypass,
            allow_v768_pm8005gpio_bypass=allow_v768_pm8005gpio_bypass,
            allow_v769_adctm_bypass=allow_v769_adctm_bypass,
            allow_v770_lpglut_bypass=allow_v770_lpglut_bypass,
            allow_v771_fgmemif_bypass=allow_v771_fgmemif_bypass,
            allow_v772_fgbattsoc_bypass=allow_v772_fgbattsoc_bypass,
            allow_v773_fgbattinfo_bypass=allow_v773_fgbattinfo_bypass,
            allow_v774_pm8005s1_bypass=allow_v774_pm8005s1_bypass,
        allow_v775_pm8005ta_bypass=allow_v775_pm8005ta_bypass,
        allow_v776_pmi8998ta_bypass=allow_v776_pmi8998ta_bypass,
        allow_v777_pm8998ta_bypass=allow_v777_pm8998ta_bypass,
        allow_v778_pm8998s10_bypass=allow_v778_pm8998s10_bypass,
        allow_v779_pm8998s13_bypass=allow_v779_pm8998s13_bypass,
        allow_v780_pmi8998ibb_bypass=allow_v780_pmi8998ibb_bypass,
        allow_v781_pmi8998lab_bypass=allow_v781_pmi8998lab_bypass,
        allow_v782_pmi8998triled_bypass=allow_v782_pmi8998triled_bypass,
        allow_v783_pmi8998hap_bypass=allow_v783_pmi8998hap_bypass,
        allow_v784_pm8998gpio2_bypass=allow_v784_pm8998gpio2_bypass,
        allow_v785_pm8998gpio7_bypass=allow_v785_pm8998gpio7_bypass,
        allow_v786_pm8998gpio8_bypass=allow_v786_pm8998gpio8_bypass,
        allow_v787_pm8998gpio9_bypass=allow_v787_pm8998gpio9_bypass,
    )
    if both_report["verdict"] != "PASS":
        regressions.extend(f"[v740+ux-turbo] {msg}" for msg in both_report["regressions"])

    ret_check = _verify_four_phase_return(raw_bytes, token, results_row)
    regressions.extend(f"[return] {msg}" for msg in ret_check["regressions"])

    gpu_telemetry = {
        "m6_rt_line": _extract_last_line_matching(raw_bytes, RE_M6_RT_LINE),
        "m7_sys_line": _extract_last_line_matching(raw_bytes, RE_M7_SYS_LINE),
        "m5_compute_line": _extract_last_line_matching(raw_bytes, RE_M5_COMPUTE_LINE),
        "m5_r3_gfx_line": _extract_last_line_matching(raw_bytes, RE_M5_R3_GFX_LINE),
        "ca_matrix_end_line": _extract_last_line_matching(raw_bytes, RE_CA_MATRIX_END_LINE),
        "glayout_end_line": _extract_last_line_matching(raw_bytes, RE_GLAYOUT_END_LINE),
    }

    return {
        "round": round_name,
        "verdict": "PASS" if not regressions else "FAIL",
        "run_dir": str(run_dir),
        "log_path": str(log_path),
        "log_bytes": len(raw_bytes),
        "log_sha256": _sha256_bytes(raw_bytes),
        "token": token,
        "results_result": results_row.get("result") if isinstance(results_row, dict) else None,
        "results_reason": results_row.get("reason") if isinstance(results_row, dict) else None,
        "final_state": results_row.get("final_state") if isinstance(results_row, dict) else None,
        "dropped_zero": both_report["checks"]["serial_integrity"]["metrics"]["dropped_zero"],
        "dropped_line": _extract_dropped_line(both_report),
        "gpu_telemetry": gpu_telemetry,
        "v740_periph_ux_turbo_report": both_report,
        "return_evidence": ret_check,
        "regressions": regressions,
    }


def _analyze_v740_brightness_serial(
    raw_bytes: bytes,
    *,
    require_fade_nonzero: bool = False,
) -> dict[str, Any]:
    """Parse raw serial.raw.log for v740 AppleARMBacklight settings-brightness contracts."""
    regressions: list[str] = []
    lines = v740v._extract_lines(raw_bytes)
    registered: dict[str, Any] | None = None
    observed_sinks: list[int] = []
    set_props: list[dict[str, Any]] = []
    nonzero_duty_seq: list[int] = []
    duty_transitions: list[dict[str, Any]] = []
    last_nonzero: int | None = None
    evidence: list[dict[str, Any]] = []
    fault_count = 0
    poison_count = 0

    for line_no, text, _ in lines:
        m_reg = v740v.RE_BL_REGISTERED.match(text)
        if m_reg:
            registered = {
                "line": line_no,
                "range_min": int(m_reg.group(2)),
                "range_max": int(m_reg.group(3)),
                "value": int(m_reg.group(4)),
                "ceiling": int(m_reg.group(5)),
                "min_duty": int(m_reg.group(6)),
                "epoch": int(m_reg.group(7)),
            }
            evidence.append({"line": line_no, "text": text})
            continue

        if v740v.RE_BL_PREPARE_REFUSED.match(text):
            regressions.append(f"backlight prepare refused at line {line_no}")
            evidence.append({"line": line_no, "text": text})
            continue

        if v740v.RE_BL_SELFTEST_FAILED.match(text):
            regressions.append(f"backlight selftest failed at line {line_no}")
            evidence.append({"line": line_no, "text": text})
            continue

        m_st = v740v.RE_BL_SELFTEST_STEP.match(text)
        if m_st:
            sinks = int(m_st.group(8))
            d0, d1 = int(m_st.group(4)), int(m_st.group(5))
            fault, poison = int(m_st.group(6)), int(m_st.group(10))
            observed_sinks.append(sinks)
            if fault != 0:
                fault_count += 1
            if poison != 0:
                poison_count += 1
            if d0 > 0:
                nonzero_duty_seq.append(d0)
                last_nonzero = d0
            evidence.append({"line": line_no, "text": text})
            continue

        m_wled = v740v.RE_WLED_SAMPLE.match(text)
        if m_wled:
            sinks = int(m_wled.group(6))
            d0, d1 = int(m_wled.group(8)), int(m_wled.group(9))
            fault = int(m_wled.group(4))
            observed_sinks.append(sinks)
            if fault != 0:
                fault_count += 1
            if d0 != d1:
                regressions.append(f"WLED sample duty mismatch {d0}!={d1} at line {line_no}")
            if d0 > 0:
                nonzero_duty_seq.append(d0)
                if last_nonzero is not None and d0 != last_nonzero:
                    duty_transitions.append({
                        "line": line_no,
                        "kind": "sample",
                        "from": last_nonzero,
                        "to": d0,
                        "delta": d0 - last_nonzero,
                    })
                last_nonzero = d0
            evidence.append({"line": line_no, "text": text})
            continue

        m_sp = v740v.RE_BL_SET_PROPS.match(text)
        if m_sp:
            brightness = int(m_sp.group(1))
            mapped_duty = int(m_sp.group(2))
            fade_q16 = int(m_sp.group(5))
            fade_ms = _fade_q16_to_ms(fade_q16)
            rc = int(m_sp.group(6), 16)
            d0 = int(m_sp.group(7))
            d1 = int(m_sp.group(8))
            fault = int(m_sp.group(9))
            poison = int(m_sp.group(10))
            rec = {
                "line": line_no,
                "brightness": brightness,
                "mapped_duty": mapped_duty,
                "fade_q16": fade_q16,
                "fade_ms": fade_ms,
                "rc": f"0x{rc:x}",
                "duty0": d0,
                "duty1": d1,
                "fault": fault,
                "poison": poison,
            }
            set_props.append(rec)
            evidence.append({"line": line_no, "text": text})

            if rc != 0 or fault != 0 or poison != 0:
                if fault != 0:
                    fault_count += 1
                if poison != 0:
                    poison_count += 1
                regressions.append(
                    f"setProperties error rc=0x{rc:x} fault={fault} poison={poison} at line {line_no}"
                )
            if d0 != d1:
                regressions.append(f"setProperties duty mismatch duty0={d0} != duty1={d1} at line {line_no}")
            if d0 > 0 and not (V740_BL_MIN_DUTY <= d0 <= V740_BL_VERIFIED_CEILING):
                regressions.append(
                    f"setProperties duty0={d0} out of v740 verified range "
                    f"[{V740_BL_MIN_DUTY}, {V740_BL_VERIFIED_CEILING}] at line {line_no}"
                )
            if fade_q16 < 0 or fade_q16 > V740_BL_MAX_FADE_Q16 or fade_ms > V740_BL_MAX_FADE_MS:
                regressions.append(
                    f"FadePeriod out of v740 bound: fade_q16={fade_q16} ({fade_ms} ms > {V740_BL_MAX_FADE_MS} ms) "
                    f"at line {line_no}"
                )
            if d0 > 0:
                nonzero_duty_seq.append(d0)
                if last_nonzero is not None and d0 != last_nonzero:
                    duty_transitions.append({
                        "line": line_no,
                        "kind": "setProperties",
                        "from": last_nonzero,
                        "to": d0,
                        "delta": d0 - last_nonzero,
                    })
                last_nonzero = d0

    if registered is None:
        regressions.append("missing 'SWEET BACKLIGHT: AppleARMBacklight registered' line")
    if 7 not in observed_sinks:
        regressions.append(f"v740 real-silicon sinks=7 not observed (observed_sinks={sorted(set(observed_sinks))})")
    if not set_props:
        regressions.append("missing 'SWEET BACKLIGHT: setProperties ...' dynamic slider writeback lines")

    set_props_transitions = [t for t in duty_transitions if t["kind"] == "setProperties" and t["delta"] != 0]
    nonzero_deltas = [t["delta"] for t in duty_transitions if t["delta"] != 0]
    if not nonzero_deltas or not set_props_transitions:
        regressions.append(
            f"no real non-zero WLED duty0 change from setProperties "
            f"(distinct_nonzero_duty0={sorted(set(nonzero_duty_seq))})"
        )

    fade_values_q16 = [r["fade_q16"] for r in set_props]
    fade_nonzero_count = sum(1 for v in fade_values_q16 if v > 0)
    max_fade_q16 = max(fade_values_q16) if fade_values_q16 else None
    max_fade_ms = max((r["fade_ms"] for r in set_props), default=None)
    fade_bounded = bool(set_props) and all(
        0 <= r["fade_q16"] <= V740_BL_MAX_FADE_Q16 and r["fade_ms"] <= V740_BL_MAX_FADE_MS
        for r in set_props
    )
    if require_fade_nonzero and fade_nonzero_count < 1:
        regressions.append("require_fade_nonzero enabled but all setProperties lines had fade=0")

    return {
        "status": "PASS" if not regressions else "FAIL",
        "registered": registered,
        "observed_sinks": sorted(set(observed_sinks)),
        "sinks7_confirmed": 7 in observed_sinks,
        "set_properties_count": len(set_props),
        "distinct_nonzero_duty0": sorted(set(nonzero_duty_seq)),
        "duty0_transitions": duty_transitions,
        "set_properties_nonzero_transitions": len(set_props_transitions),
        "max_abs_duty0_delta": max((abs(d) for d in nonzero_deltas), default=0),
        "fade_bounded": fade_bounded,
        "fade_nonzero_count": fade_nonzero_count,
        "max_fade_q16": max_fade_q16,
        "max_fade_ms": max_fade_ms,
        "fault_count": fault_count,
        "poison_count": poison_count,
        "evidence": evidence,
        "regressions": regressions,
    }


def verify_selftest_brightness_round(
    selftest_dir: Path,
    *,
    selftest_run_dir: Path | None = None,
    explicit_token: str | None = None,
    selftest_modes: tuple[str, ...] = ("v740-periph",),
    require_fade_nonzero: bool = False,
    allow_idle_skip_off: bool = False,
    enable_v741: bool = False,
    require_v741_sleep_wake: bool = False,
    require_v741_hall_event: bool = False,
    enable_v742: bool = False,
    allow_v742_tsens_bypass: bool = False,
    min_v742_tsens_zones: int = 1,
    enable_v743: bool = False,
    allow_v743_cpufreq_bypass: bool = False,
    min_v743_cpufreq_clusters: int = 1,
    enable_v744: bool = False,
    allow_v744_pwrtele_bypass: bool = False,
    min_v744_pwrtele_domains: int = 1,
    enable_v745: bool = False,
    allow_v745_pmicrtc_bypass: bool = False,
    min_v745_pmicrtc_domains: int = 1,
    enable_v746: bool = False,
    allow_v746_vreg_bypass: bool = False,
    min_v746_vreg_domains: int = 1,
    enable_v747: bool = False,
    allow_v747_pmicgpio_bypass: bool = False,
    min_v747_pmicgpio_domains: int = 1,
    enable_v748: bool = False,
    allow_v748_vadc_bypass: bool = False,
    min_v748_vadc_domains: int = 1,
    enable_v749: bool = False,
    allow_v749_tempalarm_bypass: bool = False,
    min_v749_tempalarm_domains: int = 1,
    enable_v750: bool = False,
    allow_v750_coincell_bypass: bool = False,
    enable_v751: bool = False,
    allow_v751_revid_bypass: bool = False,
    min_v751_revid_domains: int = 1,
    enable_v752: bool = False,
    allow_v752_bcl_bypass: bool = False,
    enable_v753: bool = False,
    allow_v753_typec_bypass: bool = False,
    enable_v754: bool = False,
    allow_v754_flash_bypass: bool = False,
    enable_v755: bool = False,
    allow_v755_batif_bypass: bool = False,
    enable_v756: bool = False,
    allow_v756_dcin_bypass: bool = False,
    enable_v757: bool = False,
    allow_v757_chgr_bypass: bool = False,
    enable_v758: bool = False,
    allow_v758_rradc_bypass: bool = False,
    enable_v759: bool = False,
    allow_v759_pon_bypass: bool = False,
    enable_v760: bool = False,
    allow_v760_pdphy_bypass: bool = False,
    enable_v761: bool = False,
    allow_v761_wled_bypass: bool = False,
    enable_v762: bool = False,
    allow_v762_lpg_bypass: bool = False,
    enable_v763: bool = False,
    allow_v763_qnovo_bypass: bool = False,
    enable_v764: bool = False,
    allow_v764_misc_bypass: bool = False,
    enable_v765: bool = False,
    allow_v765_pmipon_bypass: bool = False,
    enable_v766: bool = False,
    allow_v766_smbmisc_bypass: bool = False,
    enable_v767: bool = False,
    allow_v767_otg_bypass: bool = False,
    enable_v768: bool = False,
    allow_v768_pm8005gpio_bypass: bool = False,
    enable_v769: bool = False,
    allow_v769_adctm_bypass: bool = False,
    enable_v770: bool = False,
    allow_v770_lpglut_bypass: bool = False,
    enable_v771: bool = False,
    allow_v771_fgmemif_bypass: bool = False,
    enable_v772: bool = False,
    allow_v772_fgbattsoc_bypass: bool = False,
    enable_v773: bool = False,
    allow_v773_fgbattinfo_bypass: bool = False,
    enable_v774: bool = False,
    allow_v774_pm8005s1_bypass: bool = False,
    enable_v775: bool = False,
    allow_v775_pm8005ta_bypass: bool = False,
    enable_v776: bool = False,
    allow_v776_pmi8998ta_bypass: bool = False,
    enable_v777: bool = False,
    allow_v777_pm8998ta_bypass: bool = False,
    enable_v778: bool = False,
    allow_v778_pm8998s10_bypass: bool = False,
    enable_v779: bool = False,
    allow_v779_pm8998s13_bypass: bool = False,
    enable_v780: bool = False,
    allow_v780_pmi8998ibb_bypass: bool = False,
    enable_v781: bool = False,
    allow_v781_pmi8998lab_bypass: bool = False,
    enable_v782: bool = False,
    allow_v782_pmi8998triled_bypass: bool = False,
    enable_v783: bool = False,
    allow_v783_pmi8998hap_bypass: bool = False,
    enable_v784: bool = False,
    allow_v784_pm8998gpio2_bypass: bool = False,
    enable_v785: bool = False,
    allow_v785_pm8998gpio7_bypass: bool = False,
    enable_v786: bool = False,
    allow_v786_pm8998gpio8_bypass: bool = False,
    enable_v787: bool = False,
    allow_v787_pm8998gpio9_bypass: bool = False,
) -> dict[str, Any]:
    selftest_dir = selftest_dir.resolve()
    regressions: list[str] = []
    if not selftest_dir.is_dir():
        return {
            "round": "ui_selftest_settings_brightness",
            "verdict": "FAIL",
            "selftest_dir": str(selftest_dir),
            "regressions": [f"selftest directory not found: {selftest_dir}"],
        }

    report_path = selftest_dir / "selftest_report.json"
    if not report_path.is_file():
        return {
            "round": "ui_selftest_settings_brightness",
            "verdict": "FAIL",
            "selftest_dir": str(selftest_dir),
            "regressions": [f"missing selftest_report.json in {selftest_dir}"],
        }

    try:
        report_raw = report_path.read_bytes()
        st_report = json.loads(report_raw.decode("utf-8"))
    except (OSError, ValueError) as exc:
        return {
            "round": "ui_selftest_settings_brightness",
            "verdict": "FAIL",
            "selftest_dir": str(selftest_dir),
            "regressions": [f"invalid selftest_report.json: {exc}"],
        }

    if not isinstance(st_report, dict):
        return {
            "round": "ui_selftest_settings_brightness",
            "verdict": "FAIL",
            "selftest_dir": str(selftest_dir),
            "regressions": ["selftest_report.json root must be a JSON object"],
        }

    # 1. Report verdict, version, scenario, and device binding checks.
    if st_report.get("verdict") != "PASS":
        regressions.append(f"selftest_report.json verdict={st_report.get('verdict')!r} (expected 'PASS')")
    st_failures = st_report.get("failures")
    if not isinstance(st_failures, list) or len(st_failures) != 0:
        regressions.append(f"selftest_report.json has non-empty failures: {st_failures!r}")
    hv = st_report.get("harness_version")
    if not isinstance(hv, int) or hv < 5:
        regressions.append(f"selftest_report.json harness_version={hv!r} (expected >= 5)")
    playbook_name = str(st_report.get("playbook") or "")
    if "brightness" not in playbook_name.lower():
        regressions.append(
            f"selftest_report.json playbook={playbook_name!r} is not settings-brightness scenario"
        )

    binding = st_report.get("device_binding")
    if not isinstance(binding, dict):
        regressions.append("selftest_report.json missing device_binding object")
    else:
        if binding.get("serial") != EXPECTED_SERIAL:
            regressions.append(f"device_binding.serial={binding.get('serial')!r} (expected {EXPECTED_SERIAL!r})")
        m_com = COM_PORT_RE.fullmatch(str(binding.get("com_port") or ""))
        if not m_com or int(m_com.group(1)) < 10:
            regressions.append(f"device_binding.com_port={binding.get('com_port')!r} (expected COM>=10)")
        if str(binding.get("vid") or "").lower() != EXPECTED_VID:
            regressions.append(f"device_binding.vid={binding.get('vid')!r} (expected {EXPECTED_VID!r})")
        if str(binding.get("pid") or "").lower() != EXPECTED_PID:
            regressions.append(f"device_binding.pid={binding.get('pid')!r} (expected {EXPECTED_PID!r})")
        if binding.get("max_cycles") != 1:
            regressions.append(f"device_binding.max_cycles={binding.get('max_cycles')!r} (expected 1)")
        if str(binding.get("expected_pon") or "").lower() != EXPECTED_PON:
            regressions.append(f"device_binding.expected_pon={binding.get('expected_pon')!r} (expected {EXPECTED_PON!r})")

    # 2. Visual diff & anti-forgery PNG integrity checks.
    visual_checks = st_report.get("visual_checks")
    if not isinstance(visual_checks, dict) or not visual_checks:
        regressions.append("selftest_report.json missing visual_checks")
    else:
        diff_keys = [k for k in visual_checks if k.endswith("_diff_pct") and not k.endswith("_min_diff_pct")]
        if not diff_keys:
            regressions.append("selftest_report.json missing before/after screen pixel diff metric")
        else:
            any_positive_diff = False
            for dk in diff_keys:
                val = visual_checks.get(dk)
                base = dk[: -len("_diff_pct")]
                min_val = visual_checks.get(f"{base}_min_diff_pct")
                if not isinstance(val, (int, float)) or isinstance(val, bool):
                    regressions.append(f"visual_checks.{dk} is non-numeric: {val!r}")
                    continue
                if min_val is not None:
                    if val < float(min_val):
                        regressions.append(f"visual_checks.{dk}={val}% < min {min_val}%")
                    if val > 0.0:
                        any_positive_diff = True
                elif val > 0.0:
                    any_positive_diff = True
            if not any_positive_diff:
                regressions.append("no positive screen pixel diff observed in visual_checks")

        sim_keys = [
            k for k in visual_checks if k.endswith("_similarity_pct") and not k.endswith("_min_similarity_pct")
        ]
        for sk in sim_keys:
            val = visual_checks.get(sk)
            base = sk[: -len("_similarity_pct")]
            min_val = visual_checks.get(f"{base}_min_similarity_pct")
            if not isinstance(val, (int, float)) or isinstance(val, bool):
                regressions.append(f"visual_checks.{sk} is non-numeric: {val!r}")
            elif min_val is not None and val < float(min_val):
                regressions.append(f"visual_checks.{sk}={val}% < min {min_val}%")

    frames = st_report.get("frames")
    verified_frames: dict[str, dict[str, Any]] = {}
    if not isinstance(frames, dict) or not frames:
        regressions.append("selftest_report.json missing frames metadata")
    else:
        if len(frames) > MAX_SCANOUT_FRAMES:
            regressions.append(f"selftest_report.json frames count {len(frames)} > limit {MAX_SCANOUT_FRAMES}")
        for label, meta in frames.items():
            if not isinstance(meta, dict) or not meta.get("file"):
                regressions.append(f"frames.{label} malformed metadata")
                continue
            png_path = selftest_dir / str(meta["file"])
            png_info, png_errs = _verify_png_header_and_hash(png_path)
            regressions.extend(png_errs)
            if png_info is not None:
                verified_frames[label] = png_info
                if meta.get("sha256") and png_info["sha256"] != meta.get("sha256"):
                    regressions.append(
                        f"PNG {png_info['file']} sha256 mismatch (disk={png_info['sha256']} != "
                        f"report={meta.get('sha256')}) — possible forged report"
                    )
                if meta.get("bytes") is not None and png_info["bytes"] != meta.get("bytes"):
                    regressions.append(
                        f"PNG {png_info['file']} size mismatch (disk={png_info['bytes']} != "
                        f"report={meta.get('bytes')})"
                    )
        if "home_before" in verified_frames and "settings_brightness" in verified_frames:
            if verified_frames["home_before"]["sha256"] == verified_frames["settings_brightness"]["sha256"]:
                regressions.append(
                    "home_before and settings_brightness PNGs have identical SHA256 (0% real screen change)"
                )
        else:
            regressions.append(
                "settings-brightness report must include both 'home_before' and 'settings_brightness' PNG frames"
            )

    # 3. Report-level WLED check sanity.
    rep_wled = st_report.get("wled_checks")
    if not isinstance(rep_wled, dict):
        regressions.append("selftest_report.json missing wled_checks block")
    else:
        if rep_wled.get("has_nonzero_duty0_change") is not True:
            regressions.append("selftest_report.json wled_checks.has_nonzero_duty0_change is not true")
        trans = rep_wled.get("duty0_transitions")
        if not isinstance(trans, list) or not trans:
            regressions.append("selftest_report.json wled_checks.duty0_transitions is empty")
        else:
            valid_nonzero = [
                t for t in trans
                if isinstance(t, dict)
                and isinstance(t.get("from"), int)
                and isinstance(t.get("to"), int)
                and isinstance(t.get("delta"), int)
                and t["delta"] != 0
                and (t["to"] - t["from"] == t["delta"])
            ]
            if not valid_nonzero:
                regressions.append("selftest_report.json wled_checks.duty0_transitions has no valid non-zero delta")
        if rep_wled.get("fault_events", 0) != 0 or rep_wled.get("poison_events", 0) != 0:
            regressions.append(
                f"selftest_report.json wled_checks fault={rep_wled.get('fault_events')} "
                f"poison={rep_wled.get('poison_events')} (expected 0/0)"
            )

    # 4. Raw serial.raw.log cross-verification (mandatory to block forged JSON reports).
    search_root = selftest_run_dir.resolve() if selftest_run_dir is not None else selftest_dir
    log_path = _resolve_serial_log(search_root)
    if log_path is None and selftest_run_dir is None:
        # Also check sibling run_dir if selftest_dir was nested inside a trial dir.
        log_path = _resolve_serial_log(selftest_dir.parent)

    report_token = st_report.get("token") if isinstance(st_report.get("token"), str) else None
    token = explicit_token or report_token
    if report_token and not TOKEN_RE.fullmatch(report_token):
        regressions.append(f"selftest_report.json invalid token: {report_token!r}")
    if explicit_token and report_token and explicit_token != report_token:
        regressions.append(f"explicit selftest token {explicit_token} != report token {report_token}")

    serial_wled_check: dict[str, Any] | None = None
    periph_report: dict[str, Any] | None = None
    ret_check: dict[str, Any] | None = None
    log_bytes_len: int | None = None
    log_sha256: str | None = None
    dropped_zero = False
    dropped_line: str | None = None

    if log_path is None:
        regressions.append(
            "missing selftest serial.raw.log (pass --selftest-run-dir) for raw WLED duty0/sinks=7/"
            "FadePeriod/dropped=0/4-phase return verification"
        )
    else:
        raw_bytes = log_path.read_bytes()
        log_bytes_len = len(raw_bytes)
        log_sha256 = _sha256_bytes(raw_bytes)
        results_row, res_errs = _load_results_row(search_root)
        regressions.extend(res_errs)

        log_token, tok_errs = _extract_unique_live_token(raw_bytes)
        if token is None:
            token = log_token
        if token is None:
            regressions.extend(tok_errs)
        elif log_token and token != log_token:
            regressions.append(f"selftest token {token} != serial.raw.log LIVE token {log_token}")

        eff_selftest_modes_list = list(selftest_modes)
        if (enable_v741 or enable_v742 or enable_v743 or enable_v744 or enable_v745 or enable_v746 or enable_v747 or enable_v748 or enable_v749 or enable_v750 or enable_v751 or enable_v752 or enable_v753 or enable_v754 or enable_v755 or enable_v756 or enable_v757 or enable_v758 or enable_v759 or enable_v760 or enable_v761 or enable_v762 or enable_v763 or enable_v764 or enable_v765 or enable_v766 or enable_v767 or enable_v768 or enable_v769 or enable_v770 or enable_v771 or enable_v772 or enable_v773 or enable_v774 or enable_v775 or enable_v776 or enable_v777 or enable_v778 or enable_v779 or enable_v780 or enable_v781 or enable_v782 or enable_v783) and "v741" not in eff_selftest_modes_list:
            eff_selftest_modes_list.append("v741")
        if (enable_v742 or enable_v743 or enable_v744 or enable_v745 or enable_v746 or enable_v747 or enable_v748 or enable_v749 or enable_v750 or enable_v751 or enable_v752 or enable_v753 or enable_v754 or enable_v755 or enable_v756 or enable_v757 or enable_v758 or enable_v759 or enable_v760 or enable_v761 or enable_v762 or enable_v763 or enable_v764 or enable_v765 or enable_v766 or enable_v767 or enable_v768 or enable_v769 or enable_v770 or enable_v771 or enable_v772 or enable_v773 or enable_v774 or enable_v775 or enable_v776 or enable_v777 or enable_v778 or enable_v779 or enable_v780 or enable_v781 or enable_v782 or enable_v783) and "v742-tsens" not in eff_selftest_modes_list:
            eff_selftest_modes_list.append("v742-tsens")
        if (enable_v743 or enable_v744 or enable_v745 or enable_v746 or enable_v747 or enable_v748 or enable_v749 or enable_v750 or enable_v751 or enable_v752 or enable_v753 or enable_v754 or enable_v755 or enable_v756 or enable_v757 or enable_v758 or enable_v759 or enable_v760 or enable_v761 or enable_v762 or enable_v763 or enable_v764 or enable_v765 or enable_v766 or enable_v767 or enable_v768 or enable_v769 or enable_v770 or enable_v771 or enable_v772 or enable_v773 or enable_v774 or enable_v775 or enable_v776 or enable_v777 or enable_v778 or enable_v779 or enable_v780 or enable_v781 or enable_v782 or enable_v783) and "v743-cpufreq" not in eff_selftest_modes_list:
            eff_selftest_modes_list.append("v743-cpufreq")
        if (enable_v744 or enable_v745 or enable_v746 or enable_v747 or enable_v748 or enable_v749 or enable_v750 or enable_v751 or enable_v752 or enable_v753 or enable_v754 or enable_v755 or enable_v756 or enable_v757 or enable_v758 or enable_v759 or enable_v760 or enable_v761 or enable_v762 or enable_v763 or enable_v764 or enable_v765 or enable_v766 or enable_v767 or enable_v768 or enable_v769 or enable_v770 or enable_v771 or enable_v772 or enable_v773 or enable_v774 or enable_v775 or enable_v776 or enable_v777 or enable_v778 or enable_v779 or enable_v780 or enable_v781 or enable_v782 or enable_v783) and "v744-pwrtele" not in eff_selftest_modes_list:
            eff_selftest_modes_list.append("v744-pwrtele")
        if (enable_v745 or enable_v746 or enable_v747 or enable_v748 or enable_v749 or enable_v750 or enable_v751 or enable_v752 or enable_v753 or enable_v754 or enable_v755 or enable_v756 or enable_v757 or enable_v758 or enable_v759 or enable_v760 or enable_v761 or enable_v762 or enable_v763 or enable_v764 or enable_v765 or enable_v766 or enable_v767 or enable_v768 or enable_v769 or enable_v770 or enable_v771 or enable_v772 or enable_v773 or enable_v774 or enable_v775 or enable_v776 or enable_v777 or enable_v778 or enable_v779 or enable_v780 or enable_v781 or enable_v782 or enable_v783) and "v745-pmicrtc" not in eff_selftest_modes_list:
            eff_selftest_modes_list.append("v745-pmicrtc")
        if (enable_v746 or enable_v747 or enable_v748 or enable_v749 or enable_v750 or enable_v751 or enable_v752 or enable_v753 or enable_v754 or enable_v755 or enable_v756 or enable_v757 or enable_v758 or enable_v759 or enable_v760 or enable_v761 or enable_v762 or enable_v763 or enable_v764 or enable_v765 or enable_v766 or enable_v767 or enable_v768 or enable_v769 or enable_v770 or enable_v771 or enable_v772 or enable_v773 or enable_v774 or enable_v775 or enable_v776 or enable_v777 or enable_v778 or enable_v779 or enable_v780 or enable_v781 or enable_v782 or enable_v783) and "v746-vreg" not in eff_selftest_modes_list:
            eff_selftest_modes_list.append("v746-vreg")
        if (enable_v747 or enable_v748 or enable_v749 or enable_v750 or enable_v751 or enable_v752 or enable_v753 or enable_v754 or enable_v755 or enable_v756 or enable_v757 or enable_v758 or enable_v759 or enable_v760 or enable_v761 or enable_v762 or enable_v763 or enable_v764 or enable_v765 or enable_v766 or enable_v767 or enable_v768 or enable_v769 or enable_v770 or enable_v771 or enable_v772 or enable_v773 or enable_v774 or enable_v775 or enable_v776 or enable_v777 or enable_v778 or enable_v779 or enable_v780 or enable_v781 or enable_v782 or enable_v783) and "v747-pmicgpio" not in eff_selftest_modes_list:
            eff_selftest_modes_list.append("v747-pmicgpio")
        if (enable_v748 or enable_v749 or enable_v750 or enable_v751 or enable_v752 or enable_v753 or enable_v754 or enable_v755 or enable_v756 or enable_v757 or enable_v758 or enable_v759 or enable_v760 or enable_v761 or enable_v762 or enable_v763 or enable_v764 or enable_v765 or enable_v766 or enable_v767 or enable_v768 or enable_v769 or enable_v770 or enable_v771 or enable_v772 or enable_v773 or enable_v774 or enable_v775 or enable_v776 or enable_v777 or enable_v778 or enable_v779 or enable_v780 or enable_v781 or enable_v782 or enable_v783) and "v748-vadc" not in eff_selftest_modes_list:
            eff_selftest_modes_list.append("v748-vadc")
        if (enable_v749 or enable_v750 or enable_v751 or enable_v752 or enable_v753 or enable_v754 or enable_v755 or enable_v756 or enable_v757 or enable_v758 or enable_v759 or enable_v760 or enable_v761 or enable_v762 or enable_v763 or enable_v764 or enable_v765 or enable_v766 or enable_v767 or enable_v768 or enable_v769 or enable_v770 or enable_v771 or enable_v772 or enable_v773 or enable_v774 or enable_v775 or enable_v776 or enable_v777 or enable_v778 or enable_v779 or enable_v780 or enable_v781 or enable_v782 or enable_v783) and "v749-tempalarm" not in eff_selftest_modes_list:
            eff_selftest_modes_list.append("v749-tempalarm")
        if (enable_v750 or enable_v751 or enable_v752 or enable_v753 or enable_v754 or enable_v755 or enable_v756 or enable_v757 or enable_v758 or enable_v759 or enable_v760 or enable_v761 or enable_v762 or enable_v763 or enable_v764 or enable_v765 or enable_v766 or enable_v767 or enable_v768 or enable_v769 or enable_v770 or enable_v771 or enable_v772 or enable_v773 or enable_v774 or enable_v775 or enable_v776 or enable_v777 or enable_v778 or enable_v779 or enable_v780 or enable_v781 or enable_v782 or enable_v783) and "v750-coincell" not in eff_selftest_modes_list:
            eff_selftest_modes_list.append("v750-coincell")
        if (enable_v751 or enable_v752 or enable_v753 or enable_v754 or enable_v755 or enable_v756 or enable_v757 or enable_v758 or enable_v759 or enable_v760 or enable_v761 or enable_v762 or enable_v763 or enable_v764 or enable_v765 or enable_v766 or enable_v767 or enable_v768 or enable_v769 or enable_v770 or enable_v771 or enable_v772 or enable_v773 or enable_v774 or enable_v775 or enable_v776 or enable_v777 or enable_v778 or enable_v779 or enable_v780 or enable_v781 or enable_v782 or enable_v783) and "v751-revid" not in eff_selftest_modes_list:
            eff_selftest_modes_list.append("v751-revid")
        if (enable_v752 or enable_v753 or enable_v754 or enable_v755 or enable_v756 or enable_v757 or enable_v758 or enable_v759 or enable_v760 or enable_v761 or enable_v762 or enable_v763 or enable_v764 or enable_v765 or enable_v766 or enable_v767 or enable_v768 or enable_v769 or enable_v770 or enable_v771 or enable_v772 or enable_v773 or enable_v774 or enable_v775 or enable_v776 or enable_v777 or enable_v778 or enable_v779 or enable_v780 or enable_v781 or enable_v782 or enable_v783) and "v752-bcl" not in eff_selftest_modes_list:
            eff_selftest_modes_list.append("v752-bcl")
        if (enable_v753 or enable_v754 or enable_v755 or enable_v756 or enable_v757 or enable_v758 or enable_v759 or enable_v760 or enable_v761 or enable_v762 or enable_v763 or enable_v764 or enable_v765 or enable_v766 or enable_v767 or enable_v768 or enable_v769 or enable_v770 or enable_v771 or enable_v772 or enable_v773 or enable_v774 or enable_v775 or enable_v776 or enable_v777 or enable_v778 or enable_v779 or enable_v780 or enable_v781 or enable_v782 or enable_v783) and "v753-typec" not in eff_selftest_modes_list:
            eff_selftest_modes_list.append("v753-typec")
        if (enable_v754 or enable_v755 or enable_v756 or enable_v757 or enable_v758 or enable_v759 or enable_v760 or enable_v761 or enable_v762 or enable_v763 or enable_v764 or enable_v765 or enable_v766 or enable_v767 or enable_v768 or enable_v769 or enable_v770 or enable_v771 or enable_v772 or enable_v773 or enable_v774 or enable_v775 or enable_v776 or enable_v777 or enable_v778 or enable_v779 or enable_v780 or enable_v781 or enable_v782 or enable_v783) and "v754-flash" not in eff_selftest_modes_list:
            eff_selftest_modes_list.append("v754-flash")
        if (enable_v755 or enable_v756 or enable_v757 or enable_v758 or enable_v759 or enable_v760 or enable_v761 or enable_v762 or enable_v763 or enable_v764 or enable_v765 or enable_v766 or enable_v767 or enable_v768 or enable_v769 or enable_v770 or enable_v771 or enable_v772 or enable_v773 or enable_v774 or enable_v775 or enable_v776 or enable_v777 or enable_v778 or enable_v779 or enable_v780 or enable_v781 or enable_v782 or enable_v783) and "v755-batif" not in eff_selftest_modes_list:
            eff_selftest_modes_list.append("v755-batif")
        if (enable_v756 or enable_v757 or enable_v758 or enable_v759 or enable_v760 or enable_v761 or enable_v762 or enable_v763 or enable_v764 or enable_v765 or enable_v766 or enable_v767 or enable_v768 or enable_v769 or enable_v770 or enable_v771 or enable_v772 or enable_v773 or enable_v774 or enable_v775 or enable_v776 or enable_v777 or enable_v778 or enable_v779 or enable_v780 or enable_v781 or enable_v782 or enable_v783) and "v756-dcin" not in eff_selftest_modes_list:
            eff_selftest_modes_list.append("v756-dcin")
        if (enable_v757 or enable_v758 or enable_v759 or enable_v760 or enable_v761 or enable_v762 or enable_v763 or enable_v764 or enable_v765 or enable_v766 or enable_v767 or enable_v768 or enable_v769 or enable_v770 or enable_v771 or enable_v772 or enable_v773 or enable_v774 or enable_v775 or enable_v776 or enable_v777 or enable_v778 or enable_v779 or enable_v780 or enable_v781 or enable_v782 or enable_v783) and "v757-chgr" not in eff_selftest_modes_list:
            eff_selftest_modes_list.append("v757-chgr")
        if (enable_v758 or enable_v759 or enable_v760 or enable_v761 or enable_v762 or enable_v763 or enable_v764 or enable_v765 or enable_v766 or enable_v767 or enable_v768 or enable_v769 or enable_v770 or enable_v771 or enable_v772 or enable_v773 or enable_v774 or enable_v775 or enable_v776 or enable_v777 or enable_v778 or enable_v779 or enable_v780 or enable_v781 or enable_v782 or enable_v783) and "v758-rradc" not in eff_selftest_modes_list:
            eff_selftest_modes_list.append("v758-rradc")
        if (enable_v759 or enable_v760 or enable_v761 or enable_v762 or enable_v763 or enable_v764 or enable_v765 or enable_v766 or enable_v767 or enable_v768 or enable_v769 or enable_v770 or enable_v771 or enable_v772 or enable_v773 or enable_v774 or enable_v775 or enable_v776 or enable_v777 or enable_v778 or enable_v779 or enable_v780 or enable_v781 or enable_v782 or enable_v783) and "v759-pon" not in eff_selftest_modes_list:
            eff_selftest_modes_list.append("v759-pon")
        if (enable_v760 or enable_v761 or enable_v762 or enable_v763 or enable_v764 or enable_v765 or enable_v766 or enable_v767 or enable_v768 or enable_v769 or enable_v770 or enable_v771 or enable_v772 or enable_v773 or enable_v774 or enable_v775 or enable_v776 or enable_v777 or enable_v778 or enable_v779 or enable_v780 or enable_v781 or enable_v782 or enable_v783) and "v760-pdphy" not in eff_selftest_modes_list:
            eff_selftest_modes_list.append("v760-pdphy")
        if (enable_v761 or enable_v762 or enable_v763 or enable_v764 or enable_v765 or enable_v766 or enable_v767 or enable_v768 or enable_v769 or enable_v770 or enable_v771 or enable_v772 or enable_v773 or enable_v774 or enable_v775 or enable_v776 or enable_v777 or enable_v778 or enable_v779 or enable_v780 or enable_v781 or enable_v782 or enable_v783) and "v761-wled" not in eff_selftest_modes_list:
            eff_selftest_modes_list.append("v761-wled")
        if (enable_v762 or enable_v763 or enable_v764 or enable_v765 or enable_v766 or enable_v767 or enable_v768 or enable_v769 or enable_v770 or enable_v771 or enable_v772 or enable_v773 or enable_v774 or enable_v775 or enable_v776 or enable_v777 or enable_v778 or enable_v779 or enable_v780 or enable_v781 or enable_v782 or enable_v783) and "v762-lpg" not in eff_selftest_modes_list:
            eff_selftest_modes_list.append("v762-lpg")
        if (enable_v763 or enable_v764 or enable_v765 or enable_v766 or enable_v767 or enable_v768 or enable_v769 or enable_v770 or enable_v771 or enable_v772 or enable_v773 or enable_v774 or enable_v775 or enable_v776 or enable_v777 or enable_v778 or enable_v779 or enable_v780 or enable_v781 or enable_v782 or enable_v783) and "v763-qnovo" not in eff_selftest_modes_list:
            eff_selftest_modes_list.append("v763-qnovo")
        if (enable_v764 or enable_v765 or enable_v766 or enable_v767 or enable_v768 or enable_v769 or enable_v770 or enable_v771 or enable_v772 or enable_v773 or enable_v774 or enable_v775 or enable_v776 or enable_v777 or enable_v778 or enable_v779 or enable_v780 or enable_v781 or enable_v782 or enable_v783) and "v764-misc" not in eff_selftest_modes_list:
            eff_selftest_modes_list.append("v764-misc")
        if (enable_v765 or enable_v766 or enable_v767 or enable_v768 or enable_v769 or enable_v770 or enable_v771 or enable_v772 or enable_v773 or enable_v774 or enable_v775 or enable_v776 or enable_v777 or enable_v778 or enable_v779 or enable_v780 or enable_v781 or enable_v782 or enable_v783) and "v765-pmipon" not in eff_selftest_modes_list:
            eff_selftest_modes_list.append("v765-pmipon")
        if (enable_v766 or enable_v767 or enable_v768 or enable_v769 or enable_v770 or enable_v771 or enable_v772 or enable_v773 or enable_v774 or enable_v775 or enable_v776 or enable_v777 or enable_v778 or enable_v779 or enable_v780 or enable_v781 or enable_v782 or enable_v783) and "v766-smbmisc" not in eff_selftest_modes_list:
            eff_selftest_modes_list.append("v766-smbmisc")
        if (enable_v767 or enable_v768 or enable_v769 or enable_v770 or enable_v771 or enable_v772 or enable_v773 or enable_v774 or enable_v775 or enable_v776 or enable_v777 or enable_v778 or enable_v779 or enable_v780 or enable_v781 or enable_v782 or enable_v783) and "v767-otg" not in eff_selftest_modes_list:
            eff_selftest_modes_list.append("v767-otg")
        if (enable_v768 or enable_v769 or enable_v770 or enable_v771 or enable_v772 or enable_v773 or enable_v774 or enable_v775 or enable_v776 or enable_v777 or enable_v778 or enable_v779 or enable_v780 or enable_v781 or enable_v782 or enable_v783) and "v768-pm8005gpio" not in eff_selftest_modes_list:
            eff_selftest_modes_list.append("v768-pm8005gpio")
        if (enable_v769 or enable_v770 or enable_v771 or enable_v772 or enable_v773 or enable_v774 or enable_v775 or enable_v776 or enable_v777 or enable_v778 or enable_v779 or enable_v780 or enable_v781 or enable_v782 or enable_v783) and "v769-adctm" not in eff_selftest_modes_list:
            eff_selftest_modes_list.append("v769-adctm")
        if (enable_v770 or enable_v771 or enable_v772 or enable_v773 or enable_v774 or enable_v775 or enable_v776 or enable_v777 or enable_v778 or enable_v779 or enable_v780 or enable_v781 or enable_v782 or enable_v783) and "v770-lpglut" not in eff_selftest_modes_list:
            eff_selftest_modes_list.append("v770-lpglut")
        if (enable_v771 or enable_v772 or enable_v773 or enable_v774 or enable_v775 or enable_v776 or enable_v777 or enable_v778 or enable_v779 or enable_v780 or enable_v781 or enable_v782 or enable_v783) and "v771-fgmemif" not in eff_selftest_modes_list:
            eff_selftest_modes_list.append("v771-fgmemif")
        if (enable_v772 or enable_v773 or enable_v774 or enable_v775 or enable_v776 or enable_v777 or enable_v778 or enable_v779 or enable_v780 or enable_v781 or enable_v782 or enable_v783) and "v772-fgbattsoc" not in eff_selftest_modes_list:
            eff_selftest_modes_list.append("v772-fgbattsoc")
        if (enable_v773 or enable_v774 or enable_v775 or enable_v776 or enable_v777 or enable_v778 or enable_v779 or enable_v780 or enable_v781 or enable_v782 or enable_v783) and "v773-fgbattinfo" not in eff_selftest_modes_list:
            eff_selftest_modes_list.append("v773-fgbattinfo")
        if (enable_v774 or enable_v775 or enable_v776 or enable_v777 or enable_v778 or enable_v779 or enable_v780 or enable_v781 or enable_v782 or enable_v783) and "v774-pm8005s1" not in eff_selftest_modes_list:
            eff_selftest_modes_list.append("v774-pm8005s1")
        if (enable_v775 or enable_v776 or enable_v777 or enable_v778 or enable_v779 or enable_v780 or enable_v781 or enable_v782 or enable_v783) and "v775-pm8005ta" not in eff_selftest_modes_list:
            eff_selftest_modes_list.append("v775-pm8005ta")
        if (enable_v776 or enable_v777 or enable_v778 or enable_v779 or enable_v780 or enable_v781 or enable_v782 or enable_v783) and "v776-pmi8998ta" not in eff_selftest_modes_list:
            eff_selftest_modes_list.append("v776-pmi8998ta")
        if (enable_v777 or enable_v778 or enable_v779 or enable_v780 or enable_v781 or enable_v782 or enable_v783) and "v777-pm8998ta" not in eff_selftest_modes_list:
            eff_selftest_modes_list.append("v777-pm8998ta")
        if (enable_v778 or enable_v779 or enable_v780 or enable_v781 or enable_v782 or enable_v783) and "v778-pm8998s10" not in eff_selftest_modes_list:
            eff_selftest_modes_list.append("v778-pm8998s10")
        if (enable_v779 or enable_v780 or enable_v781 or enable_v782 or enable_v783) and "v779-pm8998s13" not in eff_selftest_modes_list:
            eff_selftest_modes_list.append("v779-pm8998s13")
        if (enable_v780 or enable_v781 or enable_v782 or enable_v783) and "v780-pmi8998ibb" not in eff_selftest_modes_list:
            eff_selftest_modes_list.append("v780-pmi8998ibb")
        if (enable_v781 or enable_v782 or enable_v783) and "v781-pmi8998lab" not in eff_selftest_modes_list:
            eff_selftest_modes_list.append("v781-pmi8998lab")
        if (enable_v782 or enable_v783) and "v782-pmi8998triled" not in eff_selftest_modes_list:
            eff_selftest_modes_list.append("v782-pmi8998triled")
        if (enable_v783 or enable_v784) and "v783-pmi8998hap" not in eff_selftest_modes_list:
            eff_selftest_modes_list.append("v783-pmi8998hap")
        if (enable_v784 or enable_v785) and "v784-pm8998gpio2" not in eff_selftest_modes_list:
            eff_selftest_modes_list.append("v784-pm8998gpio2")
        if (enable_v785 or enable_v786) and "v785-pm8998gpio7" not in eff_selftest_modes_list:
            eff_selftest_modes_list.append("v785-pm8998gpio7")
        if (enable_v786 or enable_v787) and "v786-pm8998gpio8" not in eff_selftest_modes_list:
            eff_selftest_modes_list.append("v786-pm8998gpio8")
        if enable_v787 and "v787-pm8998gpio9" not in eff_selftest_modes_list:
            eff_selftest_modes_list.append("v787-pm8998gpio9")
        eff_selftest_modes = tuple(eff_selftest_modes_list)
        periph_report = v740v.verify_log_bytes(
            raw_bytes,
            log_label=str(log_path),
            modes=eff_selftest_modes,
            token=token,
            allow_idle_skip_off=allow_idle_skip_off,
            require_backlight_fade=require_fade_nonzero,
            require_v741_sleep_wake=require_v741_sleep_wake,
            require_v741_hall_event=require_v741_hall_event,
            allow_v742_tsens_bypass=allow_v742_tsens_bypass,
            min_v742_tsens_zones=min_v742_tsens_zones,
            allow_v743_cpufreq_bypass=allow_v743_cpufreq_bypass,
            min_v743_cpufreq_clusters=min_v743_cpufreq_clusters,
            allow_v744_pwrtele_bypass=allow_v744_pwrtele_bypass,
            min_v744_pwrtele_domains=min_v744_pwrtele_domains,
            allow_v745_pmicrtc_bypass=allow_v745_pmicrtc_bypass,
            min_v745_pmicrtc_domains=min_v745_pmicrtc_domains,
            allow_v746_vreg_bypass=allow_v746_vreg_bypass,
            min_v746_vreg_domains=min_v746_vreg_domains,
            allow_v747_pmicgpio_bypass=allow_v747_pmicgpio_bypass,
            min_v747_pmicgpio_domains=min_v747_pmicgpio_domains,
            allow_v748_vadc_bypass=allow_v748_vadc_bypass,
            min_v748_vadc_domains=min_v748_vadc_domains,
            allow_v749_tempalarm_bypass=allow_v749_tempalarm_bypass,
            min_v749_tempalarm_domains=min_v749_tempalarm_domains,
            allow_v750_coincell_bypass=allow_v750_coincell_bypass,
            allow_v751_revid_bypass=allow_v751_revid_bypass,
            min_v751_revid_domains=min_v751_revid_domains,
            allow_v752_bcl_bypass=allow_v752_bcl_bypass,
            allow_v753_typec_bypass=allow_v753_typec_bypass,
            allow_v754_flash_bypass=allow_v754_flash_bypass,
            allow_v755_batif_bypass=allow_v755_batif_bypass,
            allow_v756_dcin_bypass=allow_v756_dcin_bypass,
            allow_v757_chgr_bypass=allow_v757_chgr_bypass,
            allow_v758_rradc_bypass=allow_v758_rradc_bypass,
            allow_v759_pon_bypass=allow_v759_pon_bypass,
            allow_v760_pdphy_bypass=allow_v760_pdphy_bypass,
            allow_v761_wled_bypass=allow_v761_wled_bypass,
            allow_v762_lpg_bypass=allow_v762_lpg_bypass,
            allow_v763_qnovo_bypass=allow_v763_qnovo_bypass,
            allow_v764_misc_bypass=allow_v764_misc_bypass,
        allow_v765_pmipon_bypass=allow_v765_pmipon_bypass,
        allow_v766_smbmisc_bypass=allow_v766_smbmisc_bypass,
        allow_v767_otg_bypass=allow_v767_otg_bypass,
            allow_v768_pm8005gpio_bypass=allow_v768_pm8005gpio_bypass,
            allow_v769_adctm_bypass=allow_v769_adctm_bypass,
            allow_v770_lpglut_bypass=allow_v770_lpglut_bypass,
            allow_v771_fgmemif_bypass=allow_v771_fgmemif_bypass,
            allow_v772_fgbattsoc_bypass=allow_v772_fgbattsoc_bypass,
            allow_v773_fgbattinfo_bypass=allow_v773_fgbattinfo_bypass,
            allow_v774_pm8005s1_bypass=allow_v774_pm8005s1_bypass,
        allow_v775_pm8005ta_bypass=allow_v775_pm8005ta_bypass,
        allow_v776_pmi8998ta_bypass=allow_v776_pmi8998ta_bypass,
        allow_v777_pm8998ta_bypass=allow_v777_pm8998ta_bypass,
        allow_v778_pm8998s10_bypass=allow_v778_pm8998s10_bypass,
        allow_v779_pm8998s13_bypass=allow_v779_pm8998s13_bypass,
        allow_v780_pmi8998ibb_bypass=allow_v780_pmi8998ibb_bypass,
        allow_v781_pmi8998lab_bypass=allow_v781_pmi8998lab_bypass,
        allow_v782_pmi8998triled_bypass=allow_v782_pmi8998triled_bypass,
        allow_v783_pmi8998hap_bypass=allow_v783_pmi8998hap_bypass,
        allow_v784_pm8998gpio2_bypass=allow_v784_pm8998gpio2_bypass,
        allow_v785_pm8998gpio7_bypass=allow_v785_pm8998gpio7_bypass,
        allow_v786_pm8998gpio8_bypass=allow_v786_pm8998gpio8_bypass,
        allow_v787_pm8998gpio9_bypass=allow_v787_pm8998gpio9_bypass,
        )
        if periph_report["verdict"] != "PASS":
            regressions.extend(f"[selftest-periph] {msg}" for msg in periph_report["regressions"])
        dropped_zero = bool(periph_report["checks"]["serial_integrity"]["metrics"]["dropped_zero"])
        dropped_line = _extract_dropped_line(periph_report)

        serial_wled_check = _analyze_v740_brightness_serial(
            raw_bytes,
            require_fade_nonzero=require_fade_nonzero,
        )
        regressions.extend(f"[selftest-wled] {msg}" for msg in serial_wled_check["regressions"])

        # Cross-check report distinct_nonzero_duty0 against raw serial log to catch forgery.
        if isinstance(rep_wled, dict):
            rep_distinct = set(rep_wled.get("distinct_nonzero_duty0") or [])
            raw_distinct = set(serial_wled_check["distinct_nonzero_duty0"])
            if rep_distinct and not rep_distinct.issubset(raw_distinct):
                regressions.append(
                    f"forged wled_checks detected: report distinct_nonzero_duty0={sorted(rep_distinct)} "
                    f"not subset of raw serial log values={sorted(raw_distinct)}"
                )

        ret_check = _verify_four_phase_return(raw_bytes, token, results_row)
        regressions.extend(f"[selftest-return] {msg}" for msg in ret_check["regressions"])

    return {
        "round": "ui_selftest_settings_brightness",
        "verdict": "PASS" if not regressions else "FAIL",
        "selftest_dir": str(selftest_dir),
        "selftest_report_path": str(report_path),
        "selftest_report_sha256": _sha256_bytes(report_raw),
        "selftest_run_dir": str(search_root) if log_path is not None else None,
        "log_path": str(log_path) if log_path is not None else None,
        "log_bytes": log_bytes_len,
        "log_sha256": log_sha256,
        "token": token,
        "playbook": playbook_name,
        "harness_version": hv,
        "visual_checks": visual_checks if isinstance(visual_checks, dict) else None,
        "verified_frames": verified_frames,
        "report_wled_checks": rep_wled if isinstance(rep_wled, dict) else None,
        "serial_wled_v740": serial_wled_check,
        "dropped_zero": dropped_zero,
        "dropped_line": dropped_line,
        "v740_periph_report": periph_report,
        "return_evidence": ret_check,
        "regressions": regressions,
    }


def build_reproducibility_draft(
    suite_report: dict[str, Any],
    *,
    report_id: str | None = None,
    date_str: str | None = None,
) -> dict[str, Any]:
    """Build a reproducibility/-ready JSON draft strictly from parsed measurements."""
    today = date_str or datetime.now(timezone.utc).strftime("%Y-%m-%d")
    rid = report_id or f"v740-live-suite-actual-observation-{today.replace('-', '')}"
    rounds = suite_report.get("rounds", {})

    draft: dict[str, Any] = {
        "report_id": rid,
        "draft_status": "AUTO_GENERATED_FROM_LOGS_ONLY",
        "date": today,
        "overall_verdict": suite_report["verdict"],
        "verifier": "verify_v740_live_suite.py",
        "schema_version": SCHEMA_VERSION,
        "device": {
            "model": "Sony Xperia XZ1 Compact (lilac / SO-02K)",
            "serial": EXPECTED_SERIAL,
            "vid": EXPECTED_VID,
            "pid": EXPECTED_PID,
            "max_cycles": 1,
            "expected_pon": EXPECTED_PON,
        },
        "rounds": {},
        "regressions": list(suite_report.get("regressions", [])),
    }

    if "ramcpu_v740" in rounds:
        r1 = rounds["ramcpu_v740"]
        p_chk = (r1.get("v740_periph_report") or {}).get("checks", {})
        draft["rounds"]["round_1_ramcpu_v740"] = {
            "verdict": r1.get("verdict"),
            "run_dir": r1.get("run_dir"),
            "token": r1.get("token"),
            "log_bytes": r1.get("log_bytes"),
            "log_sha256": r1.get("log_sha256"),
            "results_result": r1.get("results_result"),
            "results_reason": r1.get("results_reason"),
            "final_state": r1.get("final_state"),
            "gallium_lines": r1.get("gallium_lines"),
            "dropped_zero": r1.get("dropped_zero"),
            "dropped_line": r1.get("dropped_line"),
            "v740_periph_metrics": {k: v.get("metrics") for k, v in p_chk.items()},
            "return_evidence": {
                "complete": (r1.get("return_evidence") or {}).get("complete"),
                "reason": (r1.get("return_evidence") or {}).get("reason"),
                "marker_positions": (r1.get("return_evidence") or {}).get("marker_positions"),
                "final_reset_marker_seen": (r1.get("return_evidence") or {}).get("final_reset_marker_seen"),
            },
        }

    if "gpu_v740_turbo" in rounds:
        r2 = rounds["gpu_v740_turbo"]
        b_chk = (r2.get("v740_periph_ux_turbo_report") or {}).get("checks", {})
        draft["rounds"]["round_2_gpu_v740_turbo"] = {
            "verdict": r2.get("verdict"),
            "run_dir": r2.get("run_dir"),
            "token": r2.get("token"),
            "log_bytes": r2.get("log_bytes"),
            "log_sha256": r2.get("log_sha256"),
            "results_result": r2.get("results_result"),
            "results_reason": r2.get("results_reason"),
            "final_state": r2.get("final_state"),
            "dropped_zero": r2.get("dropped_zero"),
            "dropped_line": r2.get("dropped_line"),
            "gpu_telemetry": r2.get("gpu_telemetry"),
            "v740_periph_ux_turbo_metrics": {k: v.get("metrics") for k, v in b_chk.items()},
            "return_evidence": {
                "complete": (r2.get("return_evidence") or {}).get("complete"),
                "reason": (r2.get("return_evidence") or {}).get("reason"),
                "marker_positions": (r2.get("return_evidence") or {}).get("marker_positions"),
                "final_reset_marker_seen": (r2.get("return_evidence") or {}).get("final_reset_marker_seen"),
            },
        }

    if "ui_selftest_settings_brightness" in rounds:
        r3 = rounds["ui_selftest_settings_brightness"]
        sw = r3.get("serial_wled_v740") or {}
        draft["rounds"]["round_3_ui_selftest_settings_brightness"] = {
            "verdict": r3.get("verdict"),
            "selftest_dir": r3.get("selftest_dir"),
            "selftest_report_sha256": r3.get("selftest_report_sha256"),
            "selftest_run_dir": r3.get("selftest_run_dir"),
            "token": r3.get("token"),
            "playbook": r3.get("playbook"),
            "harness_version": r3.get("harness_version"),
            "log_bytes": r3.get("log_bytes"),
            "log_sha256": r3.get("log_sha256"),
            "dropped_zero": r3.get("dropped_zero"),
            "dropped_line": r3.get("dropped_line"),
            "visual_checks": r3.get("visual_checks"),
            "verified_frames": r3.get("verified_frames"),
            "wled_v740_serial": {
                "observed_sinks": sw.get("observed_sinks"),
                "sinks7_confirmed": sw.get("sinks7_confirmed"),
                "set_properties_count": sw.get("set_properties_count"),
                "distinct_nonzero_duty0": sw.get("distinct_nonzero_duty0"),
                "duty0_transitions": sw.get("duty0_transitions"),
                "max_abs_duty0_delta": sw.get("max_abs_duty0_delta"),
                "fade_bounded": sw.get("fade_bounded"),
                "fade_nonzero_count": sw.get("fade_nonzero_count"),
                "max_fade_q16": sw.get("max_fade_q16"),
                "max_fade_ms": sw.get("max_fade_ms"),
                "fault_count": sw.get("fault_count"),
                "poison_count": sw.get("poison_count"),
            },
            "return_evidence": {
                "complete": (r3.get("return_evidence") or {}).get("complete"),
                "reason": (r3.get("return_evidence") or {}).get("reason"),
                "marker_positions": (r3.get("return_evidence") or {}).get("marker_positions"),
                "final_reset_marker_seen": (r3.get("return_evidence") or {}).get("final_reset_marker_seen"),
            },
        }

    if "gpu_v741_turbo" in rounds:
        r4 = rounds["gpu_v741_turbo"]
        b4_chk = (r4.get("v740_periph_ux_turbo_report") or {}).get("checks", {})
        draft["rounds"]["round_4_gpu_v741_turbo"] = {
            "verdict": r4.get("verdict"),
            "run_dir": r4.get("run_dir"),
            "token": r4.get("token"),
            "log_bytes": r4.get("log_bytes"),
            "log_sha256": r4.get("log_sha256"),
            "results_result": r4.get("results_result"),
            "results_reason": r4.get("results_reason"),
            "final_state": r4.get("final_state"),
            "dropped_zero": r4.get("dropped_zero"),
            "dropped_line": r4.get("dropped_line"),
            "gpu_telemetry": r4.get("gpu_telemetry"),
            "v741_metrics": {k: v.get("metrics") for k, v in b4_chk.items()},
            "return_evidence": {
                "complete": (r4.get("return_evidence") or {}).get("complete"),
                "reason": (r4.get("return_evidence") or {}).get("reason"),
                "marker_positions": (r4.get("return_evidence") or {}).get("marker_positions"),
                "final_reset_marker_seen": (r4.get("return_evidence") or {}).get("final_reset_marker_seen"),
            },
        }

    if "gpu_v742_turbo" in rounds:
        r5 = rounds["gpu_v742_turbo"]
        b5_chk = (r5.get("v740_periph_ux_turbo_report") or {}).get("checks", {})
        draft["rounds"]["round_5_gpu_v742_turbo"] = {
            "verdict": r5.get("verdict"),
            "run_dir": r5.get("run_dir"),
            "token": r5.get("token"),
            "log_bytes": r5.get("log_bytes"),
            "log_sha256": r5.get("log_sha256"),
            "results_result": r5.get("results_result"),
            "results_reason": r5.get("results_reason"),
            "final_state": r5.get("final_state"),
            "dropped_zero": r5.get("dropped_zero"),
            "dropped_line": r5.get("dropped_line"),
            "gpu_telemetry": r5.get("gpu_telemetry"),
            "v742_metrics": {k: v.get("metrics") for k, v in b5_chk.items()},
            "return_evidence": {
                "complete": (r5.get("return_evidence") or {}).get("complete"),
                "reason": (r5.get("return_evidence") or {}).get("reason"),
                "marker_positions": (r5.get("return_evidence") or {}).get("marker_positions"),
                "final_reset_marker_seen": (r5.get("return_evidence") or {}).get("final_reset_marker_seen"),
            },
        }

    if "gpu_v743_turbo" in rounds:
        r6 = rounds["gpu_v743_turbo"]
        b6_chk = (r6.get("v740_periph_ux_turbo_report") or {}).get("checks", {})
        draft["rounds"]["round_6_gpu_v743_turbo"] = {
            "verdict": r6.get("verdict"),
            "run_dir": r6.get("run_dir"),
            "token": r6.get("token"),
            "log_bytes": r6.get("log_bytes"),
            "log_sha256": r6.get("log_sha256"),
            "results_result": r6.get("results_result"),
            "results_reason": r6.get("results_reason"),
            "final_state": r6.get("final_state"),
            "dropped_zero": r6.get("dropped_zero"),
            "dropped_line": r6.get("dropped_line"),
            "gpu_telemetry": r6.get("gpu_telemetry"),
            "v743_metrics": {k: v.get("metrics") for k, v in b6_chk.items()},
            "return_evidence": {
                "complete": (r6.get("return_evidence") or {}).get("complete"),
                "reason": (r6.get("return_evidence") or {}).get("reason"),
                "marker_positions": (r6.get("return_evidence") or {}).get("marker_positions"),
                "final_reset_marker_seen": (r6.get("return_evidence") or {}).get("final_reset_marker_seen"),
            },
        }

    if "gpu_v744_turbo" in rounds:
        r7 = rounds["gpu_v744_turbo"]
        b7_chk = (r7.get("v740_periph_ux_turbo_report") or {}).get("checks", {})
        draft["rounds"]["round_7_gpu_v744_turbo"] = {
            "verdict": r7.get("verdict"),
            "run_dir": r7.get("run_dir"),
            "token": r7.get("token"),
            "log_bytes": r7.get("log_bytes"),
            "log_sha256": r7.get("log_sha256"),
            "results_result": r7.get("results_result"),
            "results_reason": r7.get("results_reason"),
            "final_state": r7.get("final_state"),
            "dropped_zero": r7.get("dropped_zero"),
            "dropped_line": r7.get("dropped_line"),
            "gpu_telemetry": r7.get("gpu_telemetry"),
            "v744_metrics": {k: v.get("metrics") for k, v in b7_chk.items()},
            "return_evidence": {
                "complete": (r7.get("return_evidence") or {}).get("complete"),
                "reason": (r7.get("return_evidence") or {}).get("reason"),
                "marker_positions": (r7.get("return_evidence") or {}).get("marker_positions"),
                "final_reset_marker_seen": (r7.get("return_evidence") or {}).get("final_reset_marker_seen"),
            },
        }

    if "gpu_v745_turbo" in rounds:
        r8 = rounds["gpu_v745_turbo"]
        b8_chk = (r8.get("v740_periph_ux_turbo_report") or {}).get("checks", {})
        draft["rounds"]["round_8_gpu_v745_turbo"] = {
            "verdict": r8.get("verdict"),
            "run_dir": r8.get("run_dir"),
            "token": r8.get("token"),
            "log_bytes": r8.get("log_bytes"),
            "log_sha256": r8.get("log_sha256"),
            "results_result": r8.get("results_result"),
            "results_reason": r8.get("results_reason"),
            "final_state": r8.get("final_state"),
            "dropped_zero": r8.get("dropped_zero"),
            "dropped_line": r8.get("dropped_line"),
            "gpu_telemetry": r8.get("gpu_telemetry"),
            "v745_metrics": {k: v.get("metrics") for k, v in b8_chk.items()},
            "return_evidence": {
                "complete": (r8.get("return_evidence") or {}).get("complete"),
                "reason": (r8.get("return_evidence") or {}).get("reason"),
                "marker_positions": (r8.get("return_evidence") or {}).get("marker_positions"),
                "final_reset_marker_seen": (r8.get("return_evidence") or {}).get("final_reset_marker_seen"),
            },
        }

    if "gpu_v746_turbo" in rounds:
        r9 = rounds["gpu_v746_turbo"]
        b9_chk = (r9.get("v740_periph_ux_turbo_report") or {}).get("checks", {})
        draft["rounds"]["round_9_gpu_v746_turbo"] = {
            "verdict": r9.get("verdict"),
            "run_dir": r9.get("run_dir"),
            "token": r9.get("token"),
            "log_bytes": r9.get("log_bytes"),
            "log_sha256": r9.get("log_sha256"),
            "results_result": r9.get("results_result"),
            "results_reason": r9.get("results_reason"),
            "final_state": r9.get("final_state"),
            "dropped_zero": r9.get("dropped_zero"),
            "dropped_line": r9.get("dropped_line"),
            "gpu_telemetry": r9.get("gpu_telemetry"),
            "v746_metrics": {k: v.get("metrics") for k, v in b9_chk.items()},
            "return_evidence": {
                "complete": (r9.get("return_evidence") or {}).get("complete"),
                "reason": (r9.get("return_evidence") or {}).get("reason"),
                "marker_positions": (r9.get("return_evidence") or {}).get("marker_positions"),
                "final_reset_marker_seen": (r9.get("return_evidence") or {}).get("final_reset_marker_seen"),
            },
        }

    if "gpu_v747_turbo" in rounds:
        r10 = rounds["gpu_v747_turbo"]
        b10_chk = (r10.get("v740_periph_ux_turbo_report") or {}).get("checks", {})
        draft["rounds"]["round_10_gpu_v747_turbo"] = {
            "verdict": r10.get("verdict"),
            "run_dir": r10.get("run_dir"),
            "token": r10.get("token"),
            "log_bytes": r10.get("log_bytes"),
            "log_sha256": r10.get("log_sha256"),
            "results_result": r10.get("results_result"),
            "results_reason": r10.get("results_reason"),
            "final_state": r10.get("final_state"),
            "dropped_zero": r10.get("dropped_zero"),
            "dropped_line": r10.get("dropped_line"),
            "gpu_telemetry": r10.get("gpu_telemetry"),
            "v747_metrics": {k: v.get("metrics") for k, v in b10_chk.items()},
            "return_evidence": {
                "complete": (r10.get("return_evidence") or {}).get("complete"),
                "reason": (r10.get("return_evidence") or {}).get("reason"),
                "marker_positions": (r10.get("return_evidence") or {}).get("marker_positions"),
                "final_reset_marker_seen": (r10.get("return_evidence") or {}).get("final_reset_marker_seen"),
            },
        }

    if "gpu_v748_turbo" in rounds:
        r11 = rounds["gpu_v748_turbo"]
        b11_chk = (r11.get("v740_periph_ux_turbo_report") or {}).get("checks", {})
        draft["rounds"]["round_11_gpu_v748_turbo"] = {
            "verdict": r11.get("verdict"),
            "run_dir": r11.get("run_dir"),
            "token": r11.get("token"),
            "log_bytes": r11.get("log_bytes"),
            "log_sha256": r11.get("log_sha256"),
            "results_result": r11.get("results_result"),
            "results_reason": r11.get("results_reason"),
            "final_state": r11.get("final_state"),
            "dropped_zero": r11.get("dropped_zero"),
            "dropped_line": r11.get("dropped_line"),
            "gpu_telemetry": r11.get("gpu_telemetry"),
            "v748_metrics": {k: v.get("metrics") for k, v in b11_chk.items()},
            "return_evidence": {
                "complete": (r11.get("return_evidence") or {}).get("complete"),
                "reason": (r11.get("return_evidence") or {}).get("reason"),
                "marker_positions": (r11.get("return_evidence") or {}).get("marker_positions"),
                "final_reset_marker_seen": (r11.get("return_evidence") or {}).get("final_reset_marker_seen"),
            },
        }

    if "gpu_v749_turbo" in rounds:
        r12 = rounds["gpu_v749_turbo"]
        b12_chk = (r12.get("v740_periph_ux_turbo_report") or {}).get("checks", {})
        draft["rounds"]["round_12_gpu_v749_turbo"] = {
            "verdict": r12.get("verdict"),
            "run_dir": r12.get("run_dir"),
            "token": r12.get("token"),
            "log_bytes": r12.get("log_bytes"),
            "log_sha256": r12.get("log_sha256"),
            "results_result": r12.get("results_result"),
            "results_reason": r12.get("results_reason"),
            "final_state": r12.get("final_state"),
            "dropped_zero": r12.get("dropped_zero"),
            "dropped_line": r12.get("dropped_line"),
            "gpu_telemetry": r12.get("gpu_telemetry"),
            "v749_metrics": {k: v.get("metrics") for k, v in b12_chk.items()},
            "return_evidence": {
                "complete": (r12.get("return_evidence") or {}).get("complete"),
                "reason": (r12.get("return_evidence") or {}).get("reason"),
                "marker_positions": (r12.get("return_evidence") or {}).get("marker_positions"),
                "final_reset_marker_seen": (r12.get("return_evidence") or {}).get("final_reset_marker_seen"),
            },
        }

    return draft


def verify_v740_live_suite(
    *,
    ramcpu_dir: Path | None = None,
    gpu_dir: Path | None = None,
    selftest_dir: Path | None = None,
    selftest_run_dir: Path | None = None,
    ramcpu_token: str | None = None,
    gpu_token: str | None = None,
    selftest_token: str | None = None,
    require_ramcpu: bool = False,
    require_gpu: bool = False,
    require_selftest: bool = False,
    selftest_modes: tuple[str, ...] = ("v740-periph",),
    require_fade_nonzero: bool = False,
    allow_idle_skip_off: bool = False,
    expect_safearea: str = "auto",
    require_glayout: bool = False,
    v741_gpu_dir: Path | None = None,
    v741_gpu_token: str | None = None,
    require_v741_gpu: bool = False,
    enable_v741: bool = False,
    require_v741_sleep_wake: bool = False,
    require_v741_hall_event: bool = False,
    v742_gpu_dir: Path | None = None,
    v742_gpu_token: str | None = None,
    require_v742_gpu: bool = False,
    enable_v742: bool = False,
    allow_v742_tsens_bypass: bool = False,
    min_v742_tsens_zones: int = 1,
    v743_gpu_dir: Path | None = None,
    v743_gpu_token: str | None = None,
    require_v743_gpu: bool = False,
    enable_v743: bool = False,
    allow_v743_cpufreq_bypass: bool = False,
    min_v743_cpufreq_clusters: int = 1,
    v744_gpu_dir: Path | None = None,
    v744_gpu_token: str | None = None,
    require_v744_gpu: bool = False,
    enable_v744: bool = False,
    allow_v744_pwrtele_bypass: bool = False,
    min_v744_pwrtele_domains: int = 1,
    v745_gpu_dir: Path | None = None,
    v745_gpu_token: str | None = None,
    require_v745_gpu: bool = False,
    enable_v745: bool = False,
    allow_v745_pmicrtc_bypass: bool = False,
    min_v745_pmicrtc_domains: int = 1,
    v746_gpu_dir: Path | None = None,
    v746_gpu_token: str | None = None,
    require_v746_gpu: bool = False,
    enable_v746: bool = False,
    allow_v746_vreg_bypass: bool = False,
    min_v746_vreg_domains: int = 1,
    v747_gpu_dir: Path | None = None,
    v747_gpu_token: str | None = None,
    require_v747_gpu: bool = False,
    enable_v747: bool = False,
    allow_v747_pmicgpio_bypass: bool = False,
    min_v747_pmicgpio_domains: int = 1,
    v748_gpu_dir: Path | None = None,
    v748_gpu_token: str | None = None,
    require_v748_gpu: bool = False,
    enable_v748: bool = False,
    allow_v748_vadc_bypass: bool = False,
    min_v748_vadc_domains: int = 1,
    v749_gpu_dir: Path | None = None,
    v749_gpu_token: str | None = None,
    require_v749_gpu: bool = False,
    enable_v749: bool = False,
    allow_v749_tempalarm_bypass: bool = False,
    min_v749_tempalarm_domains: int = 1,
    v750_gpu_dir: Path | None = None,
    v750_gpu_token: str | None = None,
    require_v750_gpu: bool = False,
    enable_v750: bool = False,
    allow_v750_coincell_bypass: bool = False,
    v751_gpu_dir: Path | None = None,
    v751_gpu_token: str | None = None,
    require_v751_gpu: bool = False,
    enable_v751: bool = False,
    allow_v751_revid_bypass: bool = False,
    min_v751_revid_domains: int = 1,
    v752_gpu_dir: Path | None = None,
    v752_gpu_token: str | None = None,
    require_v752_gpu: bool = False,
    enable_v752: bool = False,
    allow_v752_bcl_bypass: bool = False,
    v753_gpu_dir: Path | None = None,
    v753_gpu_token: str | None = None,
    require_v753_gpu: bool = False,
    enable_v753: bool = False,
    allow_v753_typec_bypass: bool = False,
    v754_gpu_dir: Path | None = None,
    v754_gpu_token: str | None = None,
    require_v754_gpu: bool = False,
    enable_v754: bool = False,
    allow_v754_flash_bypass: bool = False,
    v755_gpu_dir: Path | None = None,
    v755_gpu_token: str | None = None,
    require_v755_gpu: bool = False,
    enable_v755: bool = False,
    allow_v755_batif_bypass: bool = False,
    v756_gpu_dir: Path | None = None,
    v756_gpu_token: str | None = None,
    require_v756_gpu: bool = False,
    enable_v756: bool = False,
    allow_v756_dcin_bypass: bool = False,
    v757_gpu_dir: Path | None = None,
    v757_gpu_token: str | None = None,
    require_v757_gpu: bool = False,
    enable_v757: bool = False,
    allow_v757_chgr_bypass: bool = False,
    v758_gpu_dir: Path | None = None,
    v758_gpu_token: str | None = None,
    require_v758_gpu: bool = False,
    enable_v758: bool = False,
    allow_v758_rradc_bypass: bool = False,
    v759_gpu_dir: Path | None = None,
    v759_gpu_token: str | None = None,
    require_v759_gpu: bool = False,
    enable_v759: bool = False,
    allow_v759_pon_bypass: bool = False,
    v760_gpu_dir: Path | None = None,
    v760_gpu_token: str | None = None,
    require_v760_gpu: bool = False,
    enable_v760: bool = False,
    allow_v760_pdphy_bypass: bool = False,
    v761_gpu_dir: Path | None = None,
    v761_gpu_token: str | None = None,
    require_v761_gpu: bool = False,
    enable_v761: bool = False,
    allow_v761_wled_bypass: bool = False,
    v762_gpu_dir: Path | None = None,
    v762_gpu_token: str | None = None,
    require_v762_gpu: bool = False,
    enable_v762: bool = False,
    allow_v762_lpg_bypass: bool = False,
    v763_gpu_dir: Path | None = None,
    v763_gpu_token: str | None = None,
    require_v763_gpu: bool = False,
    v764_gpu_dir: Path | None = None,
    v764_gpu_token: str | None = None,
    require_v764_gpu: bool = False,
    v765_gpu_dir: Path | None = None,
    v765_gpu_token: str | None = None,
    require_v765_gpu: bool = False,
    v766_gpu_dir: Path | None = None,
    v766_gpu_token: str | None = None,
    require_v766_gpu: bool = False,
    v767_gpu_dir: Path | None = None,
    v767_gpu_token: str | None = None,
    require_v767_gpu: bool = False,
    v768_gpu_dir: Path | None = None,
    v768_gpu_token: str | None = None,
    require_v768_gpu: bool = False,
    v769_gpu_dir: Path | None = None,
    v769_gpu_token: str | None = None,
    require_v769_gpu: bool = False,
    v770_gpu_dir: Path | None = None,
    v770_gpu_token: str | None = None,
    require_v770_gpu: bool = False,
    v771_gpu_dir: Path | None = None,
    v771_gpu_token: str | None = None,
    require_v771_gpu: bool = False,
    v772_gpu_dir: Path | None = None,
    v772_gpu_token: str | None = None,
    require_v772_gpu: bool = False,
    v773_gpu_dir: Path | None = None,
    v773_gpu_token: str | None = None,
    require_v773_gpu: bool = False,
    v774_gpu_dir: Path | None = None,
    v774_gpu_token: str | None = None,
    require_v774_gpu: bool = False,
    v775_gpu_dir: Path | None = None,
    v775_gpu_token: str | None = None,
    require_v775_gpu: bool = False,
    v776_gpu_dir: Path | None = None,
    v776_gpu_token: str | None = None,
    require_v776_gpu: bool = False,
    v777_gpu_dir: Path | None = None,
    v777_gpu_token: str | None = None,
    require_v777_gpu: bool = False,
    v778_gpu_dir: Path | None = None,
    v778_gpu_token: str | None = None,
    require_v778_gpu: bool = False,
    v779_gpu_dir: Path | None = None,
    v779_gpu_token: str | None = None,
    require_v779_gpu: bool = False,
    v780_gpu_dir: Path | None = None,
    v780_gpu_token: str | None = None,
    require_v780_gpu: bool = False,
    v781_gpu_dir: Path | None = None,
    v781_gpu_token: str | None = None,
    require_v781_gpu: bool = False,
    v782_gpu_dir: Path | None = None,
    v782_gpu_token: str | None = None,
    require_v782_gpu: bool = False,
    v783_gpu_dir: Path | None = None,
    v783_gpu_token: str | None = None,
    require_v783_gpu: bool = False,
    v784_gpu_dir: Path | None = None,
    v784_gpu_token: str | None = None,
    require_v784_gpu: bool = False,
    v785_gpu_dir: Path | None = None,
    v785_gpu_token: str | None = None,
    require_v785_gpu: bool = False,
    v786_gpu_dir: Path | None = None,
    v786_gpu_token: str | None = None,
    require_v786_gpu: bool = False,
    v787_gpu_dir: Path | None = None,
    v787_gpu_token: str | None = None,
    require_v787_gpu: bool = False,
    enable_v763: bool = False,
    allow_v763_qnovo_bypass: bool = False,
    enable_v764: bool = False,
    allow_v764_misc_bypass: bool = False,
    enable_v765: bool = False,
    allow_v765_pmipon_bypass: bool = False,
    enable_v766: bool = False,
    allow_v766_smbmisc_bypass: bool = False,
    enable_v767: bool = False,
    allow_v767_otg_bypass: bool = False,
    enable_v768: bool = False,
    allow_v768_pm8005gpio_bypass: bool = False,
    enable_v769: bool = False,
    allow_v769_adctm_bypass: bool = False,
    enable_v770: bool = False,
    allow_v770_lpglut_bypass: bool = False,
    enable_v771: bool = False,
    allow_v771_fgmemif_bypass: bool = False,
    enable_v772: bool = False,
    allow_v772_fgbattsoc_bypass: bool = False,
    enable_v773: bool = False,
    allow_v773_fgbattinfo_bypass: bool = False,
    enable_v774: bool = False,
    allow_v774_pm8005s1_bypass: bool = False,
    enable_v775: bool = False,
    allow_v775_pm8005ta_bypass: bool = False,
    enable_v776: bool = False,
    allow_v776_pmi8998ta_bypass: bool = False,
    enable_v777: bool = False,
    allow_v777_pm8998ta_bypass: bool = False,
    enable_v778: bool = False,
    allow_v778_pm8998s10_bypass: bool = False,
    enable_v779: bool = False,
    allow_v779_pm8998s13_bypass: bool = False,
    enable_v780: bool = False,
    allow_v780_pmi8998ibb_bypass: bool = False,
    enable_v781: bool = False,
    allow_v781_pmi8998lab_bypass: bool = False,
    enable_v782: bool = False,
    allow_v782_pmi8998triled_bypass: bool = False,
    enable_v783: bool = False,
    allow_v783_pmi8998hap_bypass: bool = False,
    enable_v784: bool = False,
    allow_v784_pm8998gpio2_bypass: bool = False,
    enable_v785: bool = False,
    allow_v785_pm8998gpio7_bypass: bool = False,
    enable_v786: bool = False,
    allow_v786_pm8998gpio8_bypass: bool = False,
    enable_v787: bool = False,
    allow_v787_pm8998gpio9_bypass: bool = False,
) -> dict[str, Any]:
    rounds: dict[str, dict[str, Any]] = {}
    regressions: list[str] = []

    if ramcpu_dir is not None:
        r1 = verify_ramcpu_round(
            ramcpu_dir,
            explicit_token=ramcpu_token,
            allow_idle_skip_off=allow_idle_skip_off,
            enable_v741=enable_v741,
            require_v741_sleep_wake=require_v741_sleep_wake,
            require_v741_hall_event=require_v741_hall_event,
            enable_v742=enable_v742,
            allow_v742_tsens_bypass=allow_v742_tsens_bypass,
            min_v742_tsens_zones=min_v742_tsens_zones,
            enable_v743=enable_v743,
            allow_v743_cpufreq_bypass=allow_v743_cpufreq_bypass,
            min_v743_cpufreq_clusters=min_v743_cpufreq_clusters,
            enable_v744=enable_v744,
            allow_v744_pwrtele_bypass=allow_v744_pwrtele_bypass,
            min_v744_pwrtele_domains=min_v744_pwrtele_domains,
            enable_v745=enable_v745,
            allow_v745_pmicrtc_bypass=allow_v745_pmicrtc_bypass,
            min_v745_pmicrtc_domains=min_v745_pmicrtc_domains,
            enable_v746=enable_v746,
            allow_v746_vreg_bypass=allow_v746_vreg_bypass,
            min_v746_vreg_domains=min_v746_vreg_domains,
            enable_v747=enable_v747,
            allow_v747_pmicgpio_bypass=allow_v747_pmicgpio_bypass,
            min_v747_pmicgpio_domains=min_v747_pmicgpio_domains,
            enable_v748=enable_v748,
            allow_v748_vadc_bypass=allow_v748_vadc_bypass,
            min_v748_vadc_domains=min_v748_vadc_domains,
            enable_v749=enable_v749,
            allow_v749_tempalarm_bypass=allow_v749_tempalarm_bypass,
            min_v749_tempalarm_domains=min_v749_tempalarm_domains,
            enable_v750=enable_v750,
            allow_v750_coincell_bypass=allow_v750_coincell_bypass,
            enable_v751=enable_v751,
            allow_v751_revid_bypass=allow_v751_revid_bypass,
            min_v751_revid_domains=min_v751_revid_domains,
            enable_v752=enable_v752,
            allow_v752_bcl_bypass=allow_v752_bcl_bypass,
            enable_v753=enable_v753,
            allow_v753_typec_bypass=allow_v753_typec_bypass,
            enable_v754=enable_v754,
            allow_v754_flash_bypass=allow_v754_flash_bypass,
            enable_v755=enable_v755,
            allow_v755_batif_bypass=allow_v755_batif_bypass,
            enable_v756=enable_v756,
            allow_v756_dcin_bypass=allow_v756_dcin_bypass,
            enable_v757=enable_v757,
            allow_v757_chgr_bypass=allow_v757_chgr_bypass,
            enable_v758=enable_v758,
            allow_v758_rradc_bypass=allow_v758_rradc_bypass,
            enable_v759=enable_v759,
            allow_v759_pon_bypass=allow_v759_pon_bypass,
            enable_v760=enable_v760,
            allow_v760_pdphy_bypass=allow_v760_pdphy_bypass,
            enable_v761=enable_v761,
            allow_v761_wled_bypass=allow_v761_wled_bypass,
            enable_v762=enable_v762,
            allow_v762_lpg_bypass=allow_v762_lpg_bypass,
            enable_v763=enable_v763,
            enable_v764=enable_v764,
            enable_v765=enable_v765,
            enable_v766=enable_v766,
            enable_v767=enable_v767,
            enable_v768=enable_v768,
            enable_v769=enable_v769,
            enable_v770=enable_v770,
            enable_v771=enable_v771,
            enable_v772=enable_v772,
            enable_v773=enable_v773,
            enable_v774=enable_v774,
            enable_v775=enable_v775,
            enable_v776=enable_v776,
            enable_v777=enable_v777,
            enable_v778=enable_v778,
            enable_v779=enable_v779,
            enable_v780=enable_v780,
            enable_v781=enable_v781,
            enable_v782=enable_v782,
            enable_v783=enable_v783,
            enable_v784=enable_v784,
            enable_v785=enable_v785,
            enable_v786=enable_v786,
            enable_v787=enable_v787,
            allow_v763_qnovo_bypass=allow_v763_qnovo_bypass,
            allow_v764_misc_bypass=allow_v764_misc_bypass,
        allow_v765_pmipon_bypass=allow_v765_pmipon_bypass,
        allow_v766_smbmisc_bypass=allow_v766_smbmisc_bypass,
        allow_v767_otg_bypass=allow_v767_otg_bypass,
            allow_v768_pm8005gpio_bypass=allow_v768_pm8005gpio_bypass,
            allow_v769_adctm_bypass=allow_v769_adctm_bypass,
            allow_v770_lpglut_bypass=allow_v770_lpglut_bypass,
            allow_v771_fgmemif_bypass=allow_v771_fgmemif_bypass,
            allow_v772_fgbattsoc_bypass=allow_v772_fgbattsoc_bypass,
            allow_v773_fgbattinfo_bypass=allow_v773_fgbattinfo_bypass,
            allow_v774_pm8005s1_bypass=allow_v774_pm8005s1_bypass,
        allow_v775_pm8005ta_bypass=allow_v775_pm8005ta_bypass,
        allow_v776_pmi8998ta_bypass=allow_v776_pmi8998ta_bypass,
        allow_v777_pm8998ta_bypass=allow_v777_pm8998ta_bypass,
        allow_v778_pm8998s10_bypass=allow_v778_pm8998s10_bypass,
        allow_v779_pm8998s13_bypass=allow_v779_pm8998s13_bypass,
        allow_v780_pmi8998ibb_bypass=allow_v780_pmi8998ibb_bypass,
        allow_v781_pmi8998lab_bypass=allow_v781_pmi8998lab_bypass,
        allow_v782_pmi8998triled_bypass=allow_v782_pmi8998triled_bypass,
        allow_v783_pmi8998hap_bypass=allow_v783_pmi8998hap_bypass,
        allow_v784_pm8998gpio2_bypass=allow_v784_pm8998gpio2_bypass,
        allow_v785_pm8998gpio7_bypass=allow_v785_pm8998gpio7_bypass,
        allow_v786_pm8998gpio8_bypass=allow_v786_pm8998gpio8_bypass,
        allow_v787_pm8998gpio9_bypass=allow_v787_pm8998gpio9_bypass,
        )
        rounds["ramcpu_v740"] = r1
        regressions.extend(f"[ramcpu_v740] {msg}" for msg in r1["regressions"])
    elif require_ramcpu:
        regressions.append("[ramcpu_v740] required --ramcpu-dir not provided")

    if gpu_dir is not None:
        r2 = verify_gpu_turbo_round(
            gpu_dir,
            explicit_token=gpu_token,
            allow_idle_skip_off=allow_idle_skip_off,
            expect_safearea=expect_safearea,
            require_glayout=require_glayout,
            enable_v741=enable_v741,
            require_v741_sleep_wake=require_v741_sleep_wake,
            require_v741_hall_event=require_v741_hall_event,
            enable_v742=enable_v742,
            allow_v742_tsens_bypass=allow_v742_tsens_bypass,
            min_v742_tsens_zones=min_v742_tsens_zones,
            enable_v743=enable_v743,
            allow_v743_cpufreq_bypass=allow_v743_cpufreq_bypass,
            min_v743_cpufreq_clusters=min_v743_cpufreq_clusters,
            enable_v744=enable_v744,
            allow_v744_pwrtele_bypass=allow_v744_pwrtele_bypass,
            min_v744_pwrtele_domains=min_v744_pwrtele_domains,
            enable_v745=enable_v745,
            allow_v745_pmicrtc_bypass=allow_v745_pmicrtc_bypass,
            min_v745_pmicrtc_domains=min_v745_pmicrtc_domains,
            enable_v746=enable_v746,
            allow_v746_vreg_bypass=allow_v746_vreg_bypass,
            min_v746_vreg_domains=min_v746_vreg_domains,
            enable_v747=enable_v747,
            allow_v747_pmicgpio_bypass=allow_v747_pmicgpio_bypass,
            min_v747_pmicgpio_domains=min_v747_pmicgpio_domains,
            enable_v748=enable_v748,
            allow_v748_vadc_bypass=allow_v748_vadc_bypass,
            min_v748_vadc_domains=min_v748_vadc_domains,
            enable_v749=enable_v749,
            allow_v749_tempalarm_bypass=allow_v749_tempalarm_bypass,
            min_v749_tempalarm_domains=min_v749_tempalarm_domains,
            enable_v750=enable_v750,
            allow_v750_coincell_bypass=allow_v750_coincell_bypass,
            enable_v751=enable_v751,
            allow_v751_revid_bypass=allow_v751_revid_bypass,
            min_v751_revid_domains=min_v751_revid_domains,
            enable_v752=enable_v752,
            allow_v752_bcl_bypass=allow_v752_bcl_bypass,
            enable_v753=enable_v753,
            allow_v753_typec_bypass=allow_v753_typec_bypass,
            enable_v754=enable_v754,
            allow_v754_flash_bypass=allow_v754_flash_bypass,
            enable_v755=enable_v755,
            allow_v755_batif_bypass=allow_v755_batif_bypass,
            enable_v756=enable_v756,
            allow_v756_dcin_bypass=allow_v756_dcin_bypass,
            enable_v757=enable_v757,
            allow_v757_chgr_bypass=allow_v757_chgr_bypass,
            enable_v758=enable_v758,
            allow_v758_rradc_bypass=allow_v758_rradc_bypass,
            enable_v759=enable_v759,
            allow_v759_pon_bypass=allow_v759_pon_bypass,
            enable_v760=enable_v760,
            allow_v760_pdphy_bypass=allow_v760_pdphy_bypass,
            enable_v761=enable_v761,
            allow_v761_wled_bypass=allow_v761_wled_bypass,
            enable_v762=enable_v762,
            allow_v762_lpg_bypass=allow_v762_lpg_bypass,
            enable_v763=enable_v763,
            enable_v764=enable_v764,
            enable_v765=enable_v765,
            enable_v766=enable_v766,
            enable_v767=enable_v767,
            enable_v768=enable_v768,
            enable_v769=enable_v769,
            enable_v770=enable_v770,
            enable_v771=enable_v771,
            enable_v772=enable_v772,
            enable_v773=enable_v773,
            enable_v774=enable_v774,
            enable_v775=enable_v775,
            enable_v776=enable_v776,
            enable_v777=enable_v777,
            enable_v778=enable_v778,
            enable_v779=enable_v779,
            enable_v780=enable_v780,
            enable_v781=enable_v781,
            enable_v782=enable_v782,
            enable_v783=enable_v783,
            enable_v784=enable_v784,
            enable_v785=enable_v785,
            enable_v786=enable_v786,
            enable_v787=enable_v787,
            allow_v763_qnovo_bypass=allow_v763_qnovo_bypass,
            allow_v764_misc_bypass=allow_v764_misc_bypass,
        allow_v765_pmipon_bypass=allow_v765_pmipon_bypass,
        allow_v766_smbmisc_bypass=allow_v766_smbmisc_bypass,
        allow_v767_otg_bypass=allow_v767_otg_bypass,
            allow_v768_pm8005gpio_bypass=allow_v768_pm8005gpio_bypass,
            allow_v769_adctm_bypass=allow_v769_adctm_bypass,
            allow_v770_lpglut_bypass=allow_v770_lpglut_bypass,
            allow_v771_fgmemif_bypass=allow_v771_fgmemif_bypass,
            allow_v772_fgbattsoc_bypass=allow_v772_fgbattsoc_bypass,
            allow_v773_fgbattinfo_bypass=allow_v773_fgbattinfo_bypass,
            allow_v774_pm8005s1_bypass=allow_v774_pm8005s1_bypass,
        allow_v775_pm8005ta_bypass=allow_v775_pm8005ta_bypass,
        allow_v776_pmi8998ta_bypass=allow_v776_pmi8998ta_bypass,
        allow_v777_pm8998ta_bypass=allow_v777_pm8998ta_bypass,
        allow_v778_pm8998s10_bypass=allow_v778_pm8998s10_bypass,
        allow_v779_pm8998s13_bypass=allow_v779_pm8998s13_bypass,
        allow_v780_pmi8998ibb_bypass=allow_v780_pmi8998ibb_bypass,
        allow_v781_pmi8998lab_bypass=allow_v781_pmi8998lab_bypass,
        allow_v782_pmi8998triled_bypass=allow_v782_pmi8998triled_bypass,
        allow_v783_pmi8998hap_bypass=allow_v783_pmi8998hap_bypass,
        allow_v784_pm8998gpio2_bypass=allow_v784_pm8998gpio2_bypass,
        allow_v785_pm8998gpio7_bypass=allow_v785_pm8998gpio7_bypass,
        allow_v786_pm8998gpio8_bypass=allow_v786_pm8998gpio8_bypass,
        allow_v787_pm8998gpio9_bypass=allow_v787_pm8998gpio9_bypass,
        )
        rounds["gpu_v740_turbo"] = r2
        regressions.extend(f"[gpu_v740_turbo] {msg}" for msg in r2["regressions"])
    elif require_gpu:
        regressions.append("[gpu_v740_turbo] required --gpu-dir not provided")

    if selftest_dir is not None:
        r3 = verify_selftest_brightness_round(
            selftest_dir,
            selftest_run_dir=selftest_run_dir,
            explicit_token=selftest_token,
            selftest_modes=selftest_modes,
            require_fade_nonzero=require_fade_nonzero,
            allow_idle_skip_off=allow_idle_skip_off,
            enable_v741=enable_v741,
            require_v741_sleep_wake=require_v741_sleep_wake,
            require_v741_hall_event=require_v741_hall_event,
            enable_v742=enable_v742,
            allow_v742_tsens_bypass=allow_v742_tsens_bypass,
            min_v742_tsens_zones=min_v742_tsens_zones,
            enable_v743=enable_v743,
            allow_v743_cpufreq_bypass=allow_v743_cpufreq_bypass,
            min_v743_cpufreq_clusters=min_v743_cpufreq_clusters,
            enable_v744=enable_v744,
            allow_v744_pwrtele_bypass=allow_v744_pwrtele_bypass,
            min_v744_pwrtele_domains=min_v744_pwrtele_domains,
            enable_v745=enable_v745,
            allow_v745_pmicrtc_bypass=allow_v745_pmicrtc_bypass,
            min_v745_pmicrtc_domains=min_v745_pmicrtc_domains,
            enable_v746=enable_v746,
            allow_v746_vreg_bypass=allow_v746_vreg_bypass,
            min_v746_vreg_domains=min_v746_vreg_domains,
            enable_v747=enable_v747,
            allow_v747_pmicgpio_bypass=allow_v747_pmicgpio_bypass,
            min_v747_pmicgpio_domains=min_v747_pmicgpio_domains,
            enable_v748=enable_v748,
            allow_v748_vadc_bypass=allow_v748_vadc_bypass,
            min_v748_vadc_domains=min_v748_vadc_domains,
            enable_v749=enable_v749,
            allow_v749_tempalarm_bypass=allow_v749_tempalarm_bypass,
            min_v749_tempalarm_domains=min_v749_tempalarm_domains,
            enable_v750=enable_v750,
            allow_v750_coincell_bypass=allow_v750_coincell_bypass,
            enable_v751=enable_v751,
            allow_v751_revid_bypass=allow_v751_revid_bypass,
            min_v751_revid_domains=min_v751_revid_domains,
            enable_v752=enable_v752,
            allow_v752_bcl_bypass=allow_v752_bcl_bypass,
            enable_v753=enable_v753,
            allow_v753_typec_bypass=allow_v753_typec_bypass,
            enable_v754=enable_v754,
            allow_v754_flash_bypass=allow_v754_flash_bypass,
            enable_v755=enable_v755,
            allow_v755_batif_bypass=allow_v755_batif_bypass,
            enable_v756=enable_v756,
            allow_v756_dcin_bypass=allow_v756_dcin_bypass,
            enable_v757=enable_v757,
            allow_v757_chgr_bypass=allow_v757_chgr_bypass,
            enable_v758=enable_v758,
            allow_v758_rradc_bypass=allow_v758_rradc_bypass,
            enable_v759=enable_v759,
            allow_v759_pon_bypass=allow_v759_pon_bypass,
            enable_v760=enable_v760,
            allow_v760_pdphy_bypass=allow_v760_pdphy_bypass,
            enable_v761=enable_v761,
            allow_v761_wled_bypass=allow_v761_wled_bypass,
            enable_v762=enable_v762,
            allow_v762_lpg_bypass=allow_v762_lpg_bypass,
            enable_v763=enable_v763,
            enable_v764=enable_v764,
            enable_v765=enable_v765,
            enable_v766=enable_v766,
            enable_v767=enable_v767,
            enable_v768=enable_v768,
            enable_v769=enable_v769,
            enable_v770=enable_v770,
            enable_v771=enable_v771,
            enable_v772=enable_v772,
            enable_v773=enable_v773,
            enable_v774=enable_v774,
            enable_v775=enable_v775,
            enable_v776=enable_v776,
            enable_v777=enable_v777,
            enable_v778=enable_v778,
            enable_v779=enable_v779,
            enable_v780=enable_v780,
            enable_v781=enable_v781,
            enable_v782=enable_v782,
            enable_v783=enable_v783,
            enable_v784=enable_v784,
            enable_v785=enable_v785,
            enable_v786=enable_v786,
            allow_v763_qnovo_bypass=allow_v763_qnovo_bypass,
            allow_v764_misc_bypass=allow_v764_misc_bypass,
        allow_v765_pmipon_bypass=allow_v765_pmipon_bypass,
        allow_v766_smbmisc_bypass=allow_v766_smbmisc_bypass,
        allow_v767_otg_bypass=allow_v767_otg_bypass,
            allow_v768_pm8005gpio_bypass=allow_v768_pm8005gpio_bypass,
            allow_v769_adctm_bypass=allow_v769_adctm_bypass,
            allow_v770_lpglut_bypass=allow_v770_lpglut_bypass,
            allow_v771_fgmemif_bypass=allow_v771_fgmemif_bypass,
            allow_v772_fgbattsoc_bypass=allow_v772_fgbattsoc_bypass,
            allow_v773_fgbattinfo_bypass=allow_v773_fgbattinfo_bypass,
            allow_v774_pm8005s1_bypass=allow_v774_pm8005s1_bypass,
        allow_v775_pm8005ta_bypass=allow_v775_pm8005ta_bypass,
        allow_v776_pmi8998ta_bypass=allow_v776_pmi8998ta_bypass,
        allow_v777_pm8998ta_bypass=allow_v777_pm8998ta_bypass,
        allow_v778_pm8998s10_bypass=allow_v778_pm8998s10_bypass,
        allow_v779_pm8998s13_bypass=allow_v779_pm8998s13_bypass,
        allow_v780_pmi8998ibb_bypass=allow_v780_pmi8998ibb_bypass,
        allow_v781_pmi8998lab_bypass=allow_v781_pmi8998lab_bypass,
        allow_v782_pmi8998triled_bypass=allow_v782_pmi8998triled_bypass,
        allow_v783_pmi8998hap_bypass=allow_v783_pmi8998hap_bypass,
        allow_v784_pm8998gpio2_bypass=allow_v784_pm8998gpio2_bypass,
        allow_v785_pm8998gpio7_bypass=allow_v785_pm8998gpio7_bypass,
        allow_v786_pm8998gpio8_bypass=allow_v786_pm8998gpio8_bypass,
        allow_v787_pm8998gpio9_bypass=allow_v787_pm8998gpio9_bypass,
        )
        rounds["ui_selftest_settings_brightness"] = r3
        regressions.extend(f"[ui_selftest_settings_brightness] {msg}" for msg in r3["regressions"])
    elif require_selftest:
        regressions.append("[ui_selftest_settings_brightness] required --selftest-dir not provided")

    if v741_gpu_dir is not None:
        r4 = verify_gpu_turbo_round(
            v741_gpu_dir,
            explicit_token=v741_gpu_token,
            allow_idle_skip_off=allow_idle_skip_off,
            expect_safearea=expect_safearea,
            require_glayout=require_glayout,
            enable_v741=True,
            require_v741_sleep_wake=require_v741_sleep_wake,
            require_v741_hall_event=require_v741_hall_event,
            round_name="gpu_v741_turbo",
        )
        rounds["gpu_v741_turbo"] = r4
        regressions.extend(f"[gpu_v741_turbo] {msg}" for msg in r4["regressions"])
    elif require_v741_gpu:
        regressions.append("[gpu_v741_turbo] required --v741-gpu-dir not provided")

    if v742_gpu_dir is not None:
        r5 = verify_gpu_turbo_round(
            v742_gpu_dir,
            explicit_token=v742_gpu_token,
            allow_idle_skip_off=allow_idle_skip_off,
            expect_safearea=expect_safearea,
            require_glayout=require_glayout,
            enable_v741=True,
            require_v741_sleep_wake=require_v741_sleep_wake,
            require_v741_hall_event=require_v741_hall_event,
            enable_v742=True,
            allow_v742_tsens_bypass=allow_v742_tsens_bypass,
            min_v742_tsens_zones=min_v742_tsens_zones,
            round_name="gpu_v742_turbo",
        )
        rounds["gpu_v742_turbo"] = r5
        regressions.extend(f"[gpu_v742_turbo] {msg}" for msg in r5["regressions"])
    elif require_v742_gpu:
        regressions.append("[gpu_v742_turbo] required --v742-gpu-dir not provided")

    if v743_gpu_dir is not None:
        r6 = verify_gpu_turbo_round(
            v743_gpu_dir,
            explicit_token=v743_gpu_token,
            allow_idle_skip_off=allow_idle_skip_off,
            expect_safearea=expect_safearea,
            require_glayout=require_glayout,
            enable_v741=True,
            require_v741_sleep_wake=require_v741_sleep_wake,
            require_v741_hall_event=require_v741_hall_event,
            enable_v742=True,
            allow_v742_tsens_bypass=allow_v742_tsens_bypass,
            min_v742_tsens_zones=min_v742_tsens_zones,
            enable_v743=True,
            allow_v743_cpufreq_bypass=allow_v743_cpufreq_bypass,
            min_v743_cpufreq_clusters=min_v743_cpufreq_clusters,
            round_name="gpu_v743_turbo",
        )
        rounds["gpu_v743_turbo"] = r6
        regressions.extend(f"[gpu_v743_turbo] {msg}" for msg in r6["regressions"])
    elif require_v743_gpu:
        regressions.append("[gpu_v743_turbo] required --v743-gpu-dir not provided")

    if v744_gpu_dir is not None:
        r7 = verify_gpu_turbo_round(
            v744_gpu_dir,
            explicit_token=v744_gpu_token,
            allow_idle_skip_off=allow_idle_skip_off,
            expect_safearea=expect_safearea,
            require_glayout=require_glayout,
            enable_v741=True,
            require_v741_sleep_wake=require_v741_sleep_wake,
            require_v741_hall_event=require_v741_hall_event,
            enable_v742=True,
            allow_v742_tsens_bypass=allow_v742_tsens_bypass,
            min_v742_tsens_zones=min_v742_tsens_zones,
            enable_v743=True,
            allow_v743_cpufreq_bypass=allow_v743_cpufreq_bypass,
            min_v743_cpufreq_clusters=min_v743_cpufreq_clusters,
            enable_v744=True,
            allow_v744_pwrtele_bypass=allow_v744_pwrtele_bypass,
            min_v744_pwrtele_domains=min_v744_pwrtele_domains,
            round_name="gpu_v744_turbo",
        )
        rounds["gpu_v744_turbo"] = r7
        regressions.extend(f"[gpu_v744_turbo] {msg}" for msg in r7["regressions"])
    elif require_v744_gpu:
        regressions.append("[gpu_v744_turbo] required --v744-gpu-dir not provided")

    if v745_gpu_dir is not None:
        r8 = verify_gpu_turbo_round(
            v745_gpu_dir,
            explicit_token=v745_gpu_token,
            allow_idle_skip_off=allow_idle_skip_off,
            expect_safearea=expect_safearea,
            require_glayout=require_glayout,
            enable_v741=True,
            require_v741_sleep_wake=require_v741_sleep_wake,
            require_v741_hall_event=require_v741_hall_event,
            enable_v742=True,
            allow_v742_tsens_bypass=allow_v742_tsens_bypass,
            min_v742_tsens_zones=min_v742_tsens_zones,
            enable_v743=True,
            allow_v743_cpufreq_bypass=allow_v743_cpufreq_bypass,
            min_v743_cpufreq_clusters=min_v743_cpufreq_clusters,
            enable_v744=True,
            allow_v744_pwrtele_bypass=allow_v744_pwrtele_bypass,
            min_v744_pwrtele_domains=min_v744_pwrtele_domains,
            enable_v745=True,
            allow_v745_pmicrtc_bypass=allow_v745_pmicrtc_bypass,
            min_v745_pmicrtc_domains=min_v745_pmicrtc_domains,
            round_name="gpu_v745_turbo",
        )
        rounds["gpu_v745_turbo"] = r8
        regressions.extend(f"[gpu_v745_turbo] {msg}" for msg in r8["regressions"])
    elif require_v745_gpu:
        regressions.append("[gpu_v745_turbo] required --v745-gpu-dir not provided")

    if v746_gpu_dir is not None:
        r9 = verify_gpu_turbo_round(
            v746_gpu_dir,
            explicit_token=v746_gpu_token,
            allow_idle_skip_off=allow_idle_skip_off,
            expect_safearea=expect_safearea,
            require_glayout=require_glayout,
            enable_v741=True,
            require_v741_sleep_wake=require_v741_sleep_wake,
            require_v741_hall_event=require_v741_hall_event,
            enable_v742=True,
            allow_v742_tsens_bypass=allow_v742_tsens_bypass,
            min_v742_tsens_zones=min_v742_tsens_zones,
            enable_v743=True,
            allow_v743_cpufreq_bypass=allow_v743_cpufreq_bypass,
            min_v743_cpufreq_clusters=min_v743_cpufreq_clusters,
            enable_v744=True,
            allow_v744_pwrtele_bypass=allow_v744_pwrtele_bypass,
            min_v744_pwrtele_domains=min_v744_pwrtele_domains,
            enable_v745=True,
            allow_v745_pmicrtc_bypass=allow_v745_pmicrtc_bypass,
            min_v745_pmicrtc_domains=min_v745_pmicrtc_domains,
            enable_v746=True,
            allow_v746_vreg_bypass=allow_v746_vreg_bypass,
            min_v746_vreg_domains=min_v746_vreg_domains,
            round_name="gpu_v746_turbo",
        )
        rounds["gpu_v746_turbo"] = r9
        regressions.extend(f"[gpu_v746_turbo] {msg}" for msg in r9["regressions"])
    elif require_v746_gpu:
        regressions.append("[gpu_v746_turbo] required --v746-gpu-dir not provided")

    if v747_gpu_dir is not None:
        r10 = verify_gpu_turbo_round(
            v747_gpu_dir,
            explicit_token=v747_gpu_token,
            allow_idle_skip_off=allow_idle_skip_off,
            expect_safearea=expect_safearea,
            require_glayout=require_glayout,
            enable_v741=True,
            require_v741_sleep_wake=require_v741_sleep_wake,
            require_v741_hall_event=require_v741_hall_event,
            enable_v742=True,
            allow_v742_tsens_bypass=allow_v742_tsens_bypass,
            min_v742_tsens_zones=min_v742_tsens_zones,
            enable_v743=True,
            allow_v743_cpufreq_bypass=allow_v743_cpufreq_bypass,
            min_v743_cpufreq_clusters=min_v743_cpufreq_clusters,
            enable_v744=True,
            allow_v744_pwrtele_bypass=allow_v744_pwrtele_bypass,
            min_v744_pwrtele_domains=min_v744_pwrtele_domains,
            enable_v745=True,
            allow_v745_pmicrtc_bypass=allow_v745_pmicrtc_bypass,
            min_v745_pmicrtc_domains=min_v745_pmicrtc_domains,
            enable_v746=True,
            allow_v746_vreg_bypass=allow_v746_vreg_bypass,
            min_v746_vreg_domains=min_v746_vreg_domains,
            enable_v747=True,
            allow_v747_pmicgpio_bypass=allow_v747_pmicgpio_bypass,
            min_v747_pmicgpio_domains=min_v747_pmicgpio_domains,
            round_name="gpu_v747_turbo",
        )
        rounds["gpu_v747_turbo"] = r10
        regressions.extend(f"[gpu_v747_turbo] {msg}" for msg in r10["regressions"])
    elif require_v747_gpu:
        regressions.append("[gpu_v747_turbo] required --v747-gpu-dir not provided")

    if v748_gpu_dir is not None:
        r11 = verify_gpu_turbo_round(
            v748_gpu_dir,
            explicit_token=v748_gpu_token,
            allow_idle_skip_off=allow_idle_skip_off,
            expect_safearea=expect_safearea,
            require_glayout=require_glayout,
            enable_v741=True,
            require_v741_sleep_wake=require_v741_sleep_wake,
            require_v741_hall_event=require_v741_hall_event,
            enable_v742=True,
            allow_v742_tsens_bypass=allow_v742_tsens_bypass,
            min_v742_tsens_zones=min_v742_tsens_zones,
            enable_v743=True,
            allow_v743_cpufreq_bypass=allow_v743_cpufreq_bypass,
            min_v743_cpufreq_clusters=min_v743_cpufreq_clusters,
            enable_v744=True,
            allow_v744_pwrtele_bypass=allow_v744_pwrtele_bypass,
            min_v744_pwrtele_domains=min_v744_pwrtele_domains,
            enable_v745=True,
            allow_v745_pmicrtc_bypass=allow_v745_pmicrtc_bypass,
            min_v745_pmicrtc_domains=min_v745_pmicrtc_domains,
            enable_v746=True,
            allow_v746_vreg_bypass=allow_v746_vreg_bypass,
            min_v746_vreg_domains=min_v746_vreg_domains,
            enable_v747=True,
            allow_v747_pmicgpio_bypass=allow_v747_pmicgpio_bypass,
            min_v747_pmicgpio_domains=min_v747_pmicgpio_domains,
            enable_v748=True,
            allow_v748_vadc_bypass=allow_v748_vadc_bypass,
            min_v748_vadc_domains=min_v748_vadc_domains,
            round_name="gpu_v748_turbo",
        )
        rounds["gpu_v748_turbo"] = r11
        regressions.extend(f"[gpu_v748_turbo] {msg}" for msg in r11["regressions"])
    elif require_v748_gpu:
        regressions.append("[gpu_v748_turbo] required --v748-gpu-dir not provided")

    if v749_gpu_dir is not None:
        r12 = verify_gpu_turbo_round(
            v749_gpu_dir,
            explicit_token=v749_gpu_token,
            allow_idle_skip_off=allow_idle_skip_off,
            expect_safearea=expect_safearea,
            require_glayout=require_glayout,
            enable_v741=True,
            require_v741_sleep_wake=require_v741_sleep_wake,
            require_v741_hall_event=require_v741_hall_event,
            enable_v742=True,
            allow_v742_tsens_bypass=allow_v742_tsens_bypass,
            min_v742_tsens_zones=min_v742_tsens_zones,
            enable_v743=True,
            allow_v743_cpufreq_bypass=allow_v743_cpufreq_bypass,
            min_v743_cpufreq_clusters=min_v743_cpufreq_clusters,
            enable_v744=True,
            allow_v744_pwrtele_bypass=allow_v744_pwrtele_bypass,
            min_v744_pwrtele_domains=min_v744_pwrtele_domains,
            enable_v745=True,
            allow_v745_pmicrtc_bypass=allow_v745_pmicrtc_bypass,
            min_v745_pmicrtc_domains=min_v745_pmicrtc_domains,
            enable_v746=True,
            allow_v746_vreg_bypass=allow_v746_vreg_bypass,
            min_v746_vreg_domains=min_v746_vreg_domains,
            enable_v747=True,
            allow_v747_pmicgpio_bypass=allow_v747_pmicgpio_bypass,
            min_v747_pmicgpio_domains=min_v747_pmicgpio_domains,
            enable_v748=True,
            allow_v748_vadc_bypass=allow_v748_vadc_bypass,
            min_v748_vadc_domains=min_v748_vadc_domains,
            enable_v749=True,
            allow_v749_tempalarm_bypass=allow_v749_tempalarm_bypass,
            min_v749_tempalarm_domains=min_v749_tempalarm_domains,
            round_name="gpu_v749_turbo",
        )
        rounds["gpu_v749_turbo"] = r12
        regressions.extend(f"[gpu_v749_turbo] {msg}" for msg in r12["regressions"])
    elif require_v749_gpu:
        regressions.append("[gpu_v749_turbo] required --v749-gpu-dir not provided")

    if v750_gpu_dir is not None:
        r13 = verify_gpu_turbo_round(
            v750_gpu_dir,
            explicit_token=v750_gpu_token,
            allow_idle_skip_off=allow_idle_skip_off,
            expect_safearea=expect_safearea,
            require_glayout=require_glayout,
            enable_v741=True,
            require_v741_sleep_wake=require_v741_sleep_wake,
            require_v741_hall_event=require_v741_hall_event,
            enable_v742=True,
            allow_v742_tsens_bypass=allow_v742_tsens_bypass,
            min_v742_tsens_zones=min_v742_tsens_zones,
            enable_v743=True,
            allow_v743_cpufreq_bypass=allow_v743_cpufreq_bypass,
            min_v743_cpufreq_clusters=min_v743_cpufreq_clusters,
            enable_v744=True,
            allow_v744_pwrtele_bypass=allow_v744_pwrtele_bypass,
            min_v744_pwrtele_domains=min_v744_pwrtele_domains,
            enable_v745=True,
            allow_v745_pmicrtc_bypass=allow_v745_pmicrtc_bypass,
            min_v745_pmicrtc_domains=min_v745_pmicrtc_domains,
            enable_v746=True,
            allow_v746_vreg_bypass=allow_v746_vreg_bypass,
            min_v746_vreg_domains=min_v746_vreg_domains,
            enable_v747=True,
            allow_v747_pmicgpio_bypass=allow_v747_pmicgpio_bypass,
            min_v747_pmicgpio_domains=min_v747_pmicgpio_domains,
            enable_v748=True,
            allow_v748_vadc_bypass=allow_v748_vadc_bypass,
            min_v748_vadc_domains=min_v748_vadc_domains,
            enable_v749=True,
            allow_v749_tempalarm_bypass=allow_v749_tempalarm_bypass,
            min_v749_tempalarm_domains=min_v749_tempalarm_domains,
            enable_v750=True,
            allow_v750_coincell_bypass=allow_v750_coincell_bypass,
            round_name="gpu_v750_turbo",
        )
        rounds["gpu_v750_turbo"] = r13
        regressions.extend(f"[gpu_v750_turbo] {msg}" for msg in r13["regressions"])
    elif require_v750_gpu:
        regressions.append("[gpu_v750_turbo] required --v750-gpu-dir not provided")

    if v751_gpu_dir is not None:
        r14 = verify_gpu_turbo_round(
            v751_gpu_dir,
            explicit_token=v751_gpu_token,
            allow_idle_skip_off=allow_idle_skip_off,
            expect_safearea=expect_safearea,
            require_glayout=require_glayout,
            enable_v741=True,
            require_v741_sleep_wake=require_v741_sleep_wake,
            require_v741_hall_event=require_v741_hall_event,
            enable_v742=True,
            allow_v742_tsens_bypass=allow_v742_tsens_bypass,
            min_v742_tsens_zones=min_v742_tsens_zones,
            enable_v743=True,
            allow_v743_cpufreq_bypass=allow_v743_cpufreq_bypass,
            min_v743_cpufreq_clusters=min_v743_cpufreq_clusters,
            enable_v744=True,
            allow_v744_pwrtele_bypass=allow_v744_pwrtele_bypass,
            min_v744_pwrtele_domains=min_v744_pwrtele_domains,
            enable_v745=True,
            allow_v745_pmicrtc_bypass=allow_v745_pmicrtc_bypass,
            min_v745_pmicrtc_domains=min_v745_pmicrtc_domains,
            enable_v746=True,
            allow_v746_vreg_bypass=allow_v746_vreg_bypass,
            min_v746_vreg_domains=min_v746_vreg_domains,
            enable_v747=True,
            allow_v747_pmicgpio_bypass=allow_v747_pmicgpio_bypass,
            min_v747_pmicgpio_domains=min_v747_pmicgpio_domains,
            enable_v748=True,
            allow_v748_vadc_bypass=allow_v748_vadc_bypass,
            min_v748_vadc_domains=min_v748_vadc_domains,
            enable_v749=True,
            allow_v749_tempalarm_bypass=allow_v749_tempalarm_bypass,
            min_v749_tempalarm_domains=min_v749_tempalarm_domains,
            enable_v750=True,
            allow_v750_coincell_bypass=allow_v750_coincell_bypass,
            enable_v751=True,
            allow_v751_revid_bypass=allow_v751_revid_bypass,
            min_v751_revid_domains=min_v751_revid_domains,
            round_name="gpu_v751_turbo",
        )
        rounds["gpu_v751_turbo"] = r14
        regressions.extend(f"[gpu_v751_turbo] {msg}" for msg in r14["regressions"])
    elif require_v751_gpu:
        regressions.append("[gpu_v751_turbo] required --v751-gpu-dir not provided")

    if v752_gpu_dir is not None:
        r15 = verify_gpu_turbo_round(
            v752_gpu_dir,
            explicit_token=v752_gpu_token,
            allow_idle_skip_off=allow_idle_skip_off,
            expect_safearea=expect_safearea,
            require_glayout=require_glayout,
            enable_v741=True,
            require_v741_sleep_wake=require_v741_sleep_wake,
            require_v741_hall_event=require_v741_hall_event,
            enable_v742=True,
            allow_v742_tsens_bypass=allow_v742_tsens_bypass,
            min_v742_tsens_zones=min_v742_tsens_zones,
            enable_v743=True,
            allow_v743_cpufreq_bypass=allow_v743_cpufreq_bypass,
            min_v743_cpufreq_clusters=min_v743_cpufreq_clusters,
            enable_v744=True,
            allow_v744_pwrtele_bypass=allow_v744_pwrtele_bypass,
            min_v744_pwrtele_domains=min_v744_pwrtele_domains,
            enable_v745=True,
            allow_v745_pmicrtc_bypass=allow_v745_pmicrtc_bypass,
            min_v745_pmicrtc_domains=min_v745_pmicrtc_domains,
            enable_v746=True,
            allow_v746_vreg_bypass=allow_v746_vreg_bypass,
            min_v746_vreg_domains=min_v746_vreg_domains,
            enable_v747=True,
            allow_v747_pmicgpio_bypass=allow_v747_pmicgpio_bypass,
            min_v747_pmicgpio_domains=min_v747_pmicgpio_domains,
            enable_v748=True,
            allow_v748_vadc_bypass=allow_v748_vadc_bypass,
            min_v748_vadc_domains=min_v748_vadc_domains,
            enable_v749=True,
            allow_v749_tempalarm_bypass=allow_v749_tempalarm_bypass,
            min_v749_tempalarm_domains=min_v749_tempalarm_domains,
            enable_v750=True,
            allow_v750_coincell_bypass=allow_v750_coincell_bypass,
            enable_v751=True,
            allow_v751_revid_bypass=allow_v751_revid_bypass,
            min_v751_revid_domains=min_v751_revid_domains,
            enable_v752=True,
            allow_v752_bcl_bypass=allow_v752_bcl_bypass,
            round_name="gpu_v752_turbo",
        )
        rounds["gpu_v752_turbo"] = r15
        regressions.extend(f"[gpu_v752_turbo] {msg}" for msg in r15["regressions"])
    elif require_v752_gpu:
        regressions.append("[gpu_v752_turbo] required --v752-gpu-dir not provided")

    if v753_gpu_dir is not None:
        r16 = verify_gpu_turbo_round(
            v753_gpu_dir,
            explicit_token=v753_gpu_token,
            allow_idle_skip_off=allow_idle_skip_off,
            expect_safearea=expect_safearea,
            require_glayout=require_glayout,
            enable_v741=True,
            require_v741_sleep_wake=require_v741_sleep_wake,
            require_v741_hall_event=require_v741_hall_event,
            enable_v742=True,
            allow_v742_tsens_bypass=allow_v742_tsens_bypass,
            min_v742_tsens_zones=min_v742_tsens_zones,
            enable_v743=True,
            allow_v743_cpufreq_bypass=allow_v743_cpufreq_bypass,
            min_v743_cpufreq_clusters=min_v743_cpufreq_clusters,
            enable_v744=True,
            allow_v744_pwrtele_bypass=allow_v744_pwrtele_bypass,
            min_v744_pwrtele_domains=min_v744_pwrtele_domains,
            enable_v745=True,
            allow_v745_pmicrtc_bypass=allow_v745_pmicrtc_bypass,
            min_v745_pmicrtc_domains=min_v745_pmicrtc_domains,
            enable_v746=True,
            allow_v746_vreg_bypass=allow_v746_vreg_bypass,
            min_v746_vreg_domains=min_v746_vreg_domains,
            enable_v747=True,
            allow_v747_pmicgpio_bypass=allow_v747_pmicgpio_bypass,
            min_v747_pmicgpio_domains=min_v747_pmicgpio_domains,
            enable_v748=True,
            allow_v748_vadc_bypass=allow_v748_vadc_bypass,
            min_v748_vadc_domains=min_v748_vadc_domains,
            enable_v749=True,
            allow_v749_tempalarm_bypass=allow_v749_tempalarm_bypass,
            min_v749_tempalarm_domains=min_v749_tempalarm_domains,
            enable_v750=True,
            allow_v750_coincell_bypass=allow_v750_coincell_bypass,
            enable_v751=True,
            allow_v751_revid_bypass=allow_v751_revid_bypass,
            min_v751_revid_domains=min_v751_revid_domains,
            enable_v752=True,
            allow_v752_bcl_bypass=allow_v752_bcl_bypass,
            enable_v753=True,
            allow_v753_typec_bypass=allow_v753_typec_bypass,
            round_name="gpu_v753_turbo",
        )
        rounds["gpu_v753_turbo"] = r16
        regressions.extend(f"[gpu_v753_turbo] {msg}" for msg in r16["regressions"])
    elif require_v753_gpu:
        regressions.append("[gpu_v753_turbo] required --v753-gpu-dir not provided")

    if v754_gpu_dir is not None:
        r17 = verify_gpu_turbo_round(
            v754_gpu_dir,
            explicit_token=v754_gpu_token,
            allow_idle_skip_off=allow_idle_skip_off,
            expect_safearea=expect_safearea,
            require_glayout=require_glayout,
            enable_v741=True,
            require_v741_sleep_wake=require_v741_sleep_wake,
            require_v741_hall_event=require_v741_hall_event,
            enable_v742=True,
            allow_v742_tsens_bypass=allow_v742_tsens_bypass,
            min_v742_tsens_zones=min_v742_tsens_zones,
            enable_v743=True,
            allow_v743_cpufreq_bypass=allow_v743_cpufreq_bypass,
            min_v743_cpufreq_clusters=min_v743_cpufreq_clusters,
            enable_v744=True,
            allow_v744_pwrtele_bypass=allow_v744_pwrtele_bypass,
            min_v744_pwrtele_domains=min_v744_pwrtele_domains,
            enable_v745=True,
            allow_v745_pmicrtc_bypass=allow_v745_pmicrtc_bypass,
            min_v745_pmicrtc_domains=min_v745_pmicrtc_domains,
            enable_v746=True,
            allow_v746_vreg_bypass=allow_v746_vreg_bypass,
            min_v746_vreg_domains=min_v746_vreg_domains,
            enable_v747=True,
            allow_v747_pmicgpio_bypass=allow_v747_pmicgpio_bypass,
            min_v747_pmicgpio_domains=min_v747_pmicgpio_domains,
            enable_v748=True,
            allow_v748_vadc_bypass=allow_v748_vadc_bypass,
            min_v748_vadc_domains=min_v748_vadc_domains,
            enable_v749=True,
            allow_v749_tempalarm_bypass=allow_v749_tempalarm_bypass,
            min_v749_tempalarm_domains=min_v749_tempalarm_domains,
            enable_v750=True,
            allow_v750_coincell_bypass=allow_v750_coincell_bypass,
            enable_v751=True,
            allow_v751_revid_bypass=allow_v751_revid_bypass,
            min_v751_revid_domains=min_v751_revid_domains,
            enable_v752=True,
            allow_v752_bcl_bypass=allow_v752_bcl_bypass,
            enable_v753=True,
            allow_v753_typec_bypass=allow_v753_typec_bypass,
            enable_v754=True,
            allow_v754_flash_bypass=allow_v754_flash_bypass,
            round_name="gpu_v754_turbo",
        )
        rounds["gpu_v754_turbo"] = r17
        regressions.extend(f"[gpu_v754_turbo] {msg}" for msg in r17["regressions"])
    elif require_v754_gpu:
        regressions.append("[gpu_v754_turbo] required --v754-gpu-dir not provided")

    if v755_gpu_dir is not None:
        r18 = verify_gpu_turbo_round(
            v755_gpu_dir,
            explicit_token=v755_gpu_token,
            allow_idle_skip_off=allow_idle_skip_off,
            expect_safearea=expect_safearea,
            require_glayout=require_glayout,
            enable_v741=True,
            require_v741_sleep_wake=require_v741_sleep_wake,
            require_v741_hall_event=require_v741_hall_event,
            enable_v742=True,
            allow_v742_tsens_bypass=allow_v742_tsens_bypass,
            min_v742_tsens_zones=min_v742_tsens_zones,
            enable_v743=True,
            allow_v743_cpufreq_bypass=allow_v743_cpufreq_bypass,
            min_v743_cpufreq_clusters=min_v743_cpufreq_clusters,
            enable_v744=True,
            allow_v744_pwrtele_bypass=allow_v744_pwrtele_bypass,
            min_v744_pwrtele_domains=min_v744_pwrtele_domains,
            enable_v745=True,
            allow_v745_pmicrtc_bypass=allow_v745_pmicrtc_bypass,
            min_v745_pmicrtc_domains=min_v745_pmicrtc_domains,
            enable_v746=True,
            allow_v746_vreg_bypass=allow_v746_vreg_bypass,
            min_v746_vreg_domains=min_v746_vreg_domains,
            enable_v747=True,
            allow_v747_pmicgpio_bypass=allow_v747_pmicgpio_bypass,
            min_v747_pmicgpio_domains=min_v747_pmicgpio_domains,
            enable_v748=True,
            allow_v748_vadc_bypass=allow_v748_vadc_bypass,
            min_v748_vadc_domains=min_v748_vadc_domains,
            enable_v749=True,
            allow_v749_tempalarm_bypass=allow_v749_tempalarm_bypass,
            min_v749_tempalarm_domains=min_v749_tempalarm_domains,
            enable_v750=True,
            allow_v750_coincell_bypass=allow_v750_coincell_bypass,
            enable_v751=True,
            allow_v751_revid_bypass=allow_v751_revid_bypass,
            min_v751_revid_domains=min_v751_revid_domains,
            enable_v752=True,
            allow_v752_bcl_bypass=allow_v752_bcl_bypass,
            enable_v753=True,
            allow_v753_typec_bypass=allow_v753_typec_bypass,
            enable_v754=True,
            allow_v754_flash_bypass=allow_v754_flash_bypass,
            enable_v755=True,
            allow_v755_batif_bypass=allow_v755_batif_bypass,
            round_name="gpu_v755_turbo",
        )
        rounds["gpu_v755_turbo"] = r18
        regressions.extend(f"[gpu_v755_turbo] {msg}" for msg in r18["regressions"])
    elif require_v755_gpu:
        regressions.append("[gpu_v755_turbo] required --v755-gpu-dir not provided")

    if v756_gpu_dir is not None:
        r19 = verify_gpu_turbo_round(
            v756_gpu_dir,
            explicit_token=v756_gpu_token,
            allow_idle_skip_off=allow_idle_skip_off,
            expect_safearea=expect_safearea,
            require_glayout=require_glayout,
            enable_v741=True,
            require_v741_sleep_wake=require_v741_sleep_wake,
            require_v741_hall_event=require_v741_hall_event,
            enable_v742=True,
            allow_v742_tsens_bypass=allow_v742_tsens_bypass,
            min_v742_tsens_zones=min_v742_tsens_zones,
            enable_v743=True,
            allow_v743_cpufreq_bypass=allow_v743_cpufreq_bypass,
            min_v743_cpufreq_clusters=min_v743_cpufreq_clusters,
            enable_v744=True,
            allow_v744_pwrtele_bypass=allow_v744_pwrtele_bypass,
            min_v744_pwrtele_domains=min_v744_pwrtele_domains,
            enable_v745=True,
            allow_v745_pmicrtc_bypass=allow_v745_pmicrtc_bypass,
            min_v745_pmicrtc_domains=min_v745_pmicrtc_domains,
            enable_v746=True,
            allow_v746_vreg_bypass=allow_v746_vreg_bypass,
            min_v746_vreg_domains=min_v746_vreg_domains,
            enable_v747=True,
            allow_v747_pmicgpio_bypass=allow_v747_pmicgpio_bypass,
            min_v747_pmicgpio_domains=min_v747_pmicgpio_domains,
            enable_v748=True,
            allow_v748_vadc_bypass=allow_v748_vadc_bypass,
            min_v748_vadc_domains=min_v748_vadc_domains,
            enable_v749=True,
            allow_v749_tempalarm_bypass=allow_v749_tempalarm_bypass,
            min_v749_tempalarm_domains=min_v749_tempalarm_domains,
            enable_v750=True,
            allow_v750_coincell_bypass=allow_v750_coincell_bypass,
            enable_v751=True,
            allow_v751_revid_bypass=allow_v751_revid_bypass,
            min_v751_revid_domains=min_v751_revid_domains,
            enable_v752=True,
            allow_v752_bcl_bypass=allow_v752_bcl_bypass,
            enable_v753=True,
            allow_v753_typec_bypass=allow_v753_typec_bypass,
            enable_v754=True,
            allow_v754_flash_bypass=allow_v754_flash_bypass,
            enable_v755=True,
            allow_v755_batif_bypass=allow_v755_batif_bypass,
            enable_v756=True,
            allow_v756_dcin_bypass=allow_v756_dcin_bypass,
            round_name="gpu_v756_turbo",
        )
        rounds["gpu_v756_turbo"] = r19
        regressions.extend(f"[gpu_v756_turbo] {msg}" for msg in r19["regressions"])
    elif require_v756_gpu:
        regressions.append("[gpu_v756_turbo] required --v756-gpu-dir not provided")

    if v757_gpu_dir is not None:
        r20 = verify_gpu_turbo_round(
            v757_gpu_dir,
            explicit_token=v757_gpu_token,
            allow_idle_skip_off=allow_idle_skip_off,
            expect_safearea=expect_safearea,
            require_glayout=require_glayout,
            enable_v741=True,
            require_v741_sleep_wake=require_v741_sleep_wake,
            require_v741_hall_event=require_v741_hall_event,
            enable_v742=True,
            allow_v742_tsens_bypass=allow_v742_tsens_bypass,
            min_v742_tsens_zones=min_v742_tsens_zones,
            enable_v743=True,
            allow_v743_cpufreq_bypass=allow_v743_cpufreq_bypass,
            min_v743_cpufreq_clusters=min_v743_cpufreq_clusters,
            enable_v744=True,
            allow_v744_pwrtele_bypass=allow_v744_pwrtele_bypass,
            min_v744_pwrtele_domains=min_v744_pwrtele_domains,
            enable_v745=True,
            allow_v745_pmicrtc_bypass=allow_v745_pmicrtc_bypass,
            min_v745_pmicrtc_domains=min_v745_pmicrtc_domains,
            enable_v746=True,
            allow_v746_vreg_bypass=allow_v746_vreg_bypass,
            min_v746_vreg_domains=min_v746_vreg_domains,
            enable_v747=True,
            allow_v747_pmicgpio_bypass=allow_v747_pmicgpio_bypass,
            min_v747_pmicgpio_domains=min_v747_pmicgpio_domains,
            enable_v748=True,
            allow_v748_vadc_bypass=allow_v748_vadc_bypass,
            min_v748_vadc_domains=min_v748_vadc_domains,
            enable_v749=True,
            allow_v749_tempalarm_bypass=allow_v749_tempalarm_bypass,
            min_v749_tempalarm_domains=min_v749_tempalarm_domains,
            enable_v750=True,
            allow_v750_coincell_bypass=allow_v750_coincell_bypass,
            enable_v751=True,
            allow_v751_revid_bypass=allow_v751_revid_bypass,
            min_v751_revid_domains=min_v751_revid_domains,
            enable_v752=True,
            allow_v752_bcl_bypass=allow_v752_bcl_bypass,
            enable_v753=True,
            allow_v753_typec_bypass=allow_v753_typec_bypass,
            enable_v754=True,
            allow_v754_flash_bypass=allow_v754_flash_bypass,
            enable_v755=True,
            allow_v755_batif_bypass=allow_v755_batif_bypass,
            enable_v756=True,
            allow_v756_dcin_bypass=allow_v756_dcin_bypass,
            enable_v757=True,
            allow_v757_chgr_bypass=allow_v757_chgr_bypass,
            round_name="gpu_v757_turbo",
        )
        rounds["gpu_v757_turbo"] = r20
        regressions.extend(f"[gpu_v757_turbo] {msg}" for msg in r20["regressions"])
    elif require_v757_gpu:
        regressions.append("[gpu_v757_turbo] required --v757-gpu-dir not provided")

    if v758_gpu_dir is not None:
        r21 = verify_gpu_turbo_round(
            v758_gpu_dir,
            explicit_token=v758_gpu_token,
            allow_idle_skip_off=allow_idle_skip_off,
            expect_safearea=expect_safearea,
            require_glayout=require_glayout,
            enable_v741=True,
            require_v741_sleep_wake=require_v741_sleep_wake,
            require_v741_hall_event=require_v741_hall_event,
            enable_v742=True,
            allow_v742_tsens_bypass=allow_v742_tsens_bypass,
            min_v742_tsens_zones=min_v742_tsens_zones,
            enable_v743=True,
            allow_v743_cpufreq_bypass=allow_v743_cpufreq_bypass,
            min_v743_cpufreq_clusters=min_v743_cpufreq_clusters,
            enable_v744=True,
            allow_v744_pwrtele_bypass=allow_v744_pwrtele_bypass,
            min_v744_pwrtele_domains=min_v744_pwrtele_domains,
            enable_v745=True,
            allow_v745_pmicrtc_bypass=allow_v745_pmicrtc_bypass,
            min_v745_pmicrtc_domains=min_v745_pmicrtc_domains,
            enable_v746=True,
            allow_v746_vreg_bypass=allow_v746_vreg_bypass,
            min_v746_vreg_domains=min_v746_vreg_domains,
            enable_v747=True,
            allow_v747_pmicgpio_bypass=allow_v747_pmicgpio_bypass,
            min_v747_pmicgpio_domains=min_v747_pmicgpio_domains,
            enable_v748=True,
            allow_v748_vadc_bypass=allow_v748_vadc_bypass,
            min_v748_vadc_domains=min_v748_vadc_domains,
            enable_v749=True,
            allow_v749_tempalarm_bypass=allow_v749_tempalarm_bypass,
            min_v749_tempalarm_domains=min_v749_tempalarm_domains,
            enable_v750=True,
            allow_v750_coincell_bypass=allow_v750_coincell_bypass,
            enable_v751=True,
            allow_v751_revid_bypass=allow_v751_revid_bypass,
            min_v751_revid_domains=min_v751_revid_domains,
            enable_v752=True,
            allow_v752_bcl_bypass=allow_v752_bcl_bypass,
            enable_v753=True,
            allow_v753_typec_bypass=allow_v753_typec_bypass,
            enable_v754=True,
            allow_v754_flash_bypass=allow_v754_flash_bypass,
            enable_v755=True,
            allow_v755_batif_bypass=allow_v755_batif_bypass,
            enable_v756=True,
            allow_v756_dcin_bypass=allow_v756_dcin_bypass,
            enable_v757=True,
            allow_v757_chgr_bypass=allow_v757_chgr_bypass,
            enable_v758=True,
            allow_v758_rradc_bypass=allow_v758_rradc_bypass,
            round_name="gpu_v758_turbo",
        )
        rounds["gpu_v758_turbo"] = r21
        regressions.extend(f"[gpu_v758_turbo] {msg}" for msg in r21["regressions"])
    elif require_v758_gpu:
        regressions.append("[gpu_v758_turbo] required --v758-gpu-dir not provided")

    if v759_gpu_dir is not None:
        r22 = verify_gpu_turbo_round(
            v759_gpu_dir,
            explicit_token=v759_gpu_token,
            allow_idle_skip_off=allow_idle_skip_off,
            expect_safearea=expect_safearea,
            require_glayout=require_glayout,
            enable_v741=True,
            require_v741_sleep_wake=require_v741_sleep_wake,
            require_v741_hall_event=require_v741_hall_event,
            enable_v742=True,
            allow_v742_tsens_bypass=allow_v742_tsens_bypass,
            min_v742_tsens_zones=min_v742_tsens_zones,
            enable_v743=True,
            allow_v743_cpufreq_bypass=allow_v743_cpufreq_bypass,
            min_v743_cpufreq_clusters=min_v743_cpufreq_clusters,
            enable_v744=True,
            allow_v744_pwrtele_bypass=allow_v744_pwrtele_bypass,
            min_v744_pwrtele_domains=min_v744_pwrtele_domains,
            enable_v745=True,
            allow_v745_pmicrtc_bypass=allow_v745_pmicrtc_bypass,
            min_v745_pmicrtc_domains=min_v745_pmicrtc_domains,
            enable_v746=True,
            allow_v746_vreg_bypass=allow_v746_vreg_bypass,
            min_v746_vreg_domains=min_v746_vreg_domains,
            enable_v747=True,
            allow_v747_pmicgpio_bypass=allow_v747_pmicgpio_bypass,
            min_v747_pmicgpio_domains=min_v747_pmicgpio_domains,
            enable_v748=True,
            allow_v748_vadc_bypass=allow_v748_vadc_bypass,
            min_v748_vadc_domains=min_v748_vadc_domains,
            enable_v749=True,
            allow_v749_tempalarm_bypass=allow_v749_tempalarm_bypass,
            min_v749_tempalarm_domains=min_v749_tempalarm_domains,
            enable_v750=True,
            allow_v750_coincell_bypass=allow_v750_coincell_bypass,
            enable_v751=True,
            allow_v751_revid_bypass=allow_v751_revid_bypass,
            min_v751_revid_domains=min_v751_revid_domains,
            enable_v752=True,
            allow_v752_bcl_bypass=allow_v752_bcl_bypass,
            enable_v753=True,
            allow_v753_typec_bypass=allow_v753_typec_bypass,
            enable_v754=True,
            allow_v754_flash_bypass=allow_v754_flash_bypass,
            enable_v755=True,
            allow_v755_batif_bypass=allow_v755_batif_bypass,
            enable_v756=True,
            allow_v756_dcin_bypass=allow_v756_dcin_bypass,
            enable_v757=True,
            allow_v757_chgr_bypass=allow_v757_chgr_bypass,
            enable_v758=True,
            allow_v758_rradc_bypass=allow_v758_rradc_bypass,
            enable_v759=True,
            allow_v759_pon_bypass=allow_v759_pon_bypass,
            round_name="gpu_v759_turbo",
        )
        rounds["gpu_v759_turbo"] = r22
        regressions.extend(f"[gpu_v759_turbo] {msg}" for msg in r22["regressions"])
    elif require_v759_gpu:
        regressions.append("[gpu_v759_turbo] required --v759-gpu-dir not provided")

    if v760_gpu_dir is not None:
        r23 = verify_gpu_turbo_round(
            v760_gpu_dir,
            explicit_token=v760_gpu_token,
            allow_idle_skip_off=allow_idle_skip_off,
            expect_safearea=expect_safearea,
            require_glayout=require_glayout,
            enable_v741=True,
            require_v741_sleep_wake=require_v741_sleep_wake,
            require_v741_hall_event=require_v741_hall_event,
            enable_v742=True,
            allow_v742_tsens_bypass=allow_v742_tsens_bypass,
            min_v742_tsens_zones=min_v742_tsens_zones,
            enable_v743=True,
            allow_v743_cpufreq_bypass=allow_v743_cpufreq_bypass,
            min_v743_cpufreq_clusters=min_v743_cpufreq_clusters,
            enable_v744=True,
            allow_v744_pwrtele_bypass=allow_v744_pwrtele_bypass,
            min_v744_pwrtele_domains=min_v744_pwrtele_domains,
            enable_v745=True,
            allow_v745_pmicrtc_bypass=allow_v745_pmicrtc_bypass,
            min_v745_pmicrtc_domains=min_v745_pmicrtc_domains,
            enable_v746=True,
            allow_v746_vreg_bypass=allow_v746_vreg_bypass,
            min_v746_vreg_domains=min_v746_vreg_domains,
            enable_v747=True,
            allow_v747_pmicgpio_bypass=allow_v747_pmicgpio_bypass,
            min_v747_pmicgpio_domains=min_v747_pmicgpio_domains,
            enable_v748=True,
            allow_v748_vadc_bypass=allow_v748_vadc_bypass,
            min_v748_vadc_domains=min_v748_vadc_domains,
            enable_v749=True,
            allow_v749_tempalarm_bypass=allow_v749_tempalarm_bypass,
            min_v749_tempalarm_domains=min_v749_tempalarm_domains,
            enable_v750=True,
            allow_v750_coincell_bypass=allow_v750_coincell_bypass,
            enable_v751=True,
            allow_v751_revid_bypass=allow_v751_revid_bypass,
            min_v751_revid_domains=min_v751_revid_domains,
            enable_v752=True,
            allow_v752_bcl_bypass=allow_v752_bcl_bypass,
            enable_v753=True,
            allow_v753_typec_bypass=allow_v753_typec_bypass,
            enable_v754=True,
            allow_v754_flash_bypass=allow_v754_flash_bypass,
            enable_v755=True,
            allow_v755_batif_bypass=allow_v755_batif_bypass,
            enable_v756=True,
            allow_v756_dcin_bypass=allow_v756_dcin_bypass,
            enable_v757=True,
            allow_v757_chgr_bypass=allow_v757_chgr_bypass,
            enable_v758=True,
            allow_v758_rradc_bypass=allow_v758_rradc_bypass,
            enable_v759=True,
            allow_v759_pon_bypass=allow_v759_pon_bypass,
            enable_v760=True,
            allow_v760_pdphy_bypass=allow_v760_pdphy_bypass,
            round_name="gpu_v760_turbo",
        )
        rounds["gpu_v760_turbo"] = r23
        regressions.extend(f"[gpu_v760_turbo] {msg}" for msg in r23["regressions"])
    elif require_v760_gpu:
        regressions.append("[gpu_v760_turbo] required --v760-gpu-dir not provided")

    if v761_gpu_dir is not None:
        r24 = verify_gpu_turbo_round(
            v761_gpu_dir,
            explicit_token=v761_gpu_token,
            allow_idle_skip_off=allow_idle_skip_off,
            expect_safearea=expect_safearea,
            require_glayout=require_glayout,
            enable_v741=True,
            require_v741_sleep_wake=require_v741_sleep_wake,
            require_v741_hall_event=require_v741_hall_event,
            enable_v742=True,
            allow_v742_tsens_bypass=allow_v742_tsens_bypass,
            min_v742_tsens_zones=min_v742_tsens_zones,
            enable_v743=True,
            allow_v743_cpufreq_bypass=allow_v743_cpufreq_bypass,
            min_v743_cpufreq_clusters=min_v743_cpufreq_clusters,
            enable_v744=True,
            allow_v744_pwrtele_bypass=allow_v744_pwrtele_bypass,
            min_v744_pwrtele_domains=min_v744_pwrtele_domains,
            enable_v745=True,
            allow_v745_pmicrtc_bypass=allow_v745_pmicrtc_bypass,
            min_v745_pmicrtc_domains=min_v745_pmicrtc_domains,
            enable_v746=True,
            allow_v746_vreg_bypass=allow_v746_vreg_bypass,
            min_v746_vreg_domains=min_v746_vreg_domains,
            enable_v747=True,
            allow_v747_pmicgpio_bypass=allow_v747_pmicgpio_bypass,
            min_v747_pmicgpio_domains=min_v747_pmicgpio_domains,
            enable_v748=True,
            allow_v748_vadc_bypass=allow_v748_vadc_bypass,
            min_v748_vadc_domains=min_v748_vadc_domains,
            enable_v749=True,
            allow_v749_tempalarm_bypass=allow_v749_tempalarm_bypass,
            min_v749_tempalarm_domains=min_v749_tempalarm_domains,
            enable_v750=True,
            allow_v750_coincell_bypass=allow_v750_coincell_bypass,
            enable_v751=True,
            allow_v751_revid_bypass=allow_v751_revid_bypass,
            min_v751_revid_domains=min_v751_revid_domains,
            enable_v752=True,
            allow_v752_bcl_bypass=allow_v752_bcl_bypass,
            enable_v753=True,
            allow_v753_typec_bypass=allow_v753_typec_bypass,
            enable_v754=True,
            allow_v754_flash_bypass=allow_v754_flash_bypass,
            enable_v755=True,
            allow_v755_batif_bypass=allow_v755_batif_bypass,
            enable_v756=True,
            allow_v756_dcin_bypass=allow_v756_dcin_bypass,
            enable_v757=True,
            allow_v757_chgr_bypass=allow_v757_chgr_bypass,
            enable_v758=True,
            allow_v758_rradc_bypass=allow_v758_rradc_bypass,
            enable_v759=True,
            allow_v759_pon_bypass=allow_v759_pon_bypass,
            enable_v760=True,
            allow_v760_pdphy_bypass=allow_v760_pdphy_bypass,
            enable_v761=True,
            allow_v761_wled_bypass=allow_v761_wled_bypass,
            round_name="gpu_v761_turbo",
        )
        rounds["gpu_v761_turbo"] = r24
        regressions.extend(f"[gpu_v761_turbo] {msg}" for msg in r24["regressions"])
    elif require_v761_gpu:
        regressions.append("[gpu_v761_turbo] required --v761-gpu-dir not provided")

    if v762_gpu_dir is not None:
        r25 = verify_gpu_turbo_round(
            v762_gpu_dir,
            explicit_token=v762_gpu_token,
            allow_idle_skip_off=allow_idle_skip_off,
            expect_safearea=expect_safearea,
            require_glayout=require_glayout,
            enable_v741=True,
            require_v741_sleep_wake=require_v741_sleep_wake,
            require_v741_hall_event=require_v741_hall_event,
            enable_v742=True,
            allow_v742_tsens_bypass=allow_v742_tsens_bypass,
            min_v742_tsens_zones=min_v742_tsens_zones,
            enable_v743=True,
            allow_v743_cpufreq_bypass=allow_v743_cpufreq_bypass,
            min_v743_cpufreq_clusters=min_v743_cpufreq_clusters,
            enable_v744=True,
            allow_v744_pwrtele_bypass=allow_v744_pwrtele_bypass,
            min_v744_pwrtele_domains=min_v744_pwrtele_domains,
            enable_v745=True,
            allow_v745_pmicrtc_bypass=allow_v745_pmicrtc_bypass,
            min_v745_pmicrtc_domains=min_v745_pmicrtc_domains,
            enable_v746=True,
            allow_v746_vreg_bypass=allow_v746_vreg_bypass,
            min_v746_vreg_domains=min_v746_vreg_domains,
            enable_v747=True,
            allow_v747_pmicgpio_bypass=allow_v747_pmicgpio_bypass,
            min_v747_pmicgpio_domains=min_v747_pmicgpio_domains,
            enable_v748=True,
            allow_v748_vadc_bypass=allow_v748_vadc_bypass,
            min_v748_vadc_domains=min_v748_vadc_domains,
            enable_v749=True,
            allow_v749_tempalarm_bypass=allow_v749_tempalarm_bypass,
            min_v749_tempalarm_domains=min_v749_tempalarm_domains,
            enable_v750=True,
            allow_v750_coincell_bypass=allow_v750_coincell_bypass,
            enable_v751=True,
            allow_v751_revid_bypass=allow_v751_revid_bypass,
            min_v751_revid_domains=min_v751_revid_domains,
            enable_v752=True,
            allow_v752_bcl_bypass=allow_v752_bcl_bypass,
            enable_v753=True,
            allow_v753_typec_bypass=allow_v753_typec_bypass,
            enable_v754=True,
            allow_v754_flash_bypass=allow_v754_flash_bypass,
            enable_v755=True,
            allow_v755_batif_bypass=allow_v755_batif_bypass,
            enable_v756=True,
            allow_v756_dcin_bypass=allow_v756_dcin_bypass,
            enable_v757=True,
            allow_v757_chgr_bypass=allow_v757_chgr_bypass,
            enable_v758=True,
            allow_v758_rradc_bypass=allow_v758_rradc_bypass,
            enable_v759=True,
            allow_v759_pon_bypass=allow_v759_pon_bypass,
            enable_v760=True,
            allow_v760_pdphy_bypass=allow_v760_pdphy_bypass,
            enable_v761=True,
            allow_v761_wled_bypass=allow_v761_wled_bypass,
            enable_v762=True,
            allow_v762_lpg_bypass=allow_v762_lpg_bypass,
            round_name="gpu_v762_turbo",
        )
        rounds["gpu_v762_turbo"] = r25
        regressions.extend(f"[gpu_v762_turbo] {msg}" for msg in r25["regressions"])
    elif require_v762_gpu:
        regressions.append("[gpu_v762_turbo] required --v762-gpu-dir not provided")

    if v763_gpu_dir is not None:
        r26 = verify_gpu_turbo_round(
            v763_gpu_dir,
            explicit_token=v763_gpu_token,
            allow_idle_skip_off=allow_idle_skip_off,
            expect_safearea=expect_safearea,
            require_glayout=require_glayout,
            enable_v741=True,
            require_v741_sleep_wake=require_v741_sleep_wake,
            require_v741_hall_event=require_v741_hall_event,
            enable_v742=True,
            allow_v742_tsens_bypass=allow_v742_tsens_bypass,
            min_v742_tsens_zones=min_v742_tsens_zones,
            enable_v743=True,
            allow_v743_cpufreq_bypass=allow_v743_cpufreq_bypass,
            min_v743_cpufreq_clusters=min_v743_cpufreq_clusters,
            enable_v744=True,
            allow_v744_pwrtele_bypass=allow_v744_pwrtele_bypass,
            min_v744_pwrtele_domains=min_v744_pwrtele_domains,
            enable_v745=True,
            allow_v745_pmicrtc_bypass=allow_v745_pmicrtc_bypass,
            min_v745_pmicrtc_domains=min_v745_pmicrtc_domains,
            enable_v746=True,
            allow_v746_vreg_bypass=allow_v746_vreg_bypass,
            min_v746_vreg_domains=min_v746_vreg_domains,
            enable_v747=True,
            allow_v747_pmicgpio_bypass=allow_v747_pmicgpio_bypass,
            min_v747_pmicgpio_domains=min_v747_pmicgpio_domains,
            enable_v748=True,
            allow_v748_vadc_bypass=allow_v748_vadc_bypass,
            min_v748_vadc_domains=min_v748_vadc_domains,
            enable_v749=True,
            allow_v749_tempalarm_bypass=allow_v749_tempalarm_bypass,
            min_v749_tempalarm_domains=min_v749_tempalarm_domains,
            enable_v750=True,
            allow_v750_coincell_bypass=allow_v750_coincell_bypass,
            enable_v751=True,
            allow_v751_revid_bypass=allow_v751_revid_bypass,
            min_v751_revid_domains=min_v751_revid_domains,
            enable_v752=True,
            allow_v752_bcl_bypass=allow_v752_bcl_bypass,
            enable_v753=True,
            allow_v753_typec_bypass=allow_v753_typec_bypass,
            enable_v754=True,
            allow_v754_flash_bypass=allow_v754_flash_bypass,
            enable_v755=True,
            allow_v755_batif_bypass=allow_v755_batif_bypass,
            enable_v756=True,
            allow_v756_dcin_bypass=allow_v756_dcin_bypass,
            enable_v757=True,
            allow_v757_chgr_bypass=allow_v757_chgr_bypass,
            enable_v758=True,
            allow_v758_rradc_bypass=allow_v758_rradc_bypass,
            enable_v759=True,
            allow_v759_pon_bypass=allow_v759_pon_bypass,
            enable_v760=True,
            allow_v760_pdphy_bypass=allow_v760_pdphy_bypass,
            enable_v761=True,
            allow_v761_wled_bypass=allow_v761_wled_bypass,
            enable_v762=True,
            allow_v762_lpg_bypass=allow_v762_lpg_bypass,
            enable_v763=True,
            allow_v763_qnovo_bypass=allow_v763_qnovo_bypass,
            allow_v764_misc_bypass=allow_v764_misc_bypass,
        allow_v765_pmipon_bypass=allow_v765_pmipon_bypass,
        allow_v766_smbmisc_bypass=allow_v766_smbmisc_bypass,
        allow_v767_otg_bypass=allow_v767_otg_bypass,
            allow_v768_pm8005gpio_bypass=allow_v768_pm8005gpio_bypass,
            allow_v769_adctm_bypass=allow_v769_adctm_bypass,
            allow_v770_lpglut_bypass=allow_v770_lpglut_bypass,
            allow_v771_fgmemif_bypass=allow_v771_fgmemif_bypass,
            allow_v772_fgbattsoc_bypass=allow_v772_fgbattsoc_bypass,
            allow_v773_fgbattinfo_bypass=allow_v773_fgbattinfo_bypass,
            allow_v774_pm8005s1_bypass=allow_v774_pm8005s1_bypass,
        allow_v775_pm8005ta_bypass=allow_v775_pm8005ta_bypass,
        allow_v776_pmi8998ta_bypass=allow_v776_pmi8998ta_bypass,
        allow_v777_pm8998ta_bypass=allow_v777_pm8998ta_bypass,
            round_name="gpu_v763_turbo",
        )
        rounds["gpu_v763_turbo"] = r26
        regressions.extend(f"[gpu_v763_turbo] {msg}" for msg in r26["regressions"])
    elif require_v763_gpu:
        regressions.append("[gpu_v763_turbo] required --v763-gpu-dir not provided")

    if v764_gpu_dir is not None:
        r27 = verify_gpu_turbo_round(
            v764_gpu_dir,
            explicit_token=v764_gpu_token,
            allow_idle_skip_off=allow_idle_skip_off,
            expect_safearea=expect_safearea,
            require_glayout=require_glayout,
            enable_v741=True,
            require_v741_sleep_wake=require_v741_sleep_wake,
            require_v741_hall_event=require_v741_hall_event,
            enable_v742=True,
            allow_v742_tsens_bypass=allow_v742_tsens_bypass,
            min_v742_tsens_zones=min_v742_tsens_zones,
            enable_v743=True,
            allow_v743_cpufreq_bypass=allow_v743_cpufreq_bypass,
            min_v743_cpufreq_clusters=min_v743_cpufreq_clusters,
            enable_v744=True,
            allow_v744_pwrtele_bypass=allow_v744_pwrtele_bypass,
            min_v744_pwrtele_domains=min_v744_pwrtele_domains,
            enable_v745=True,
            allow_v745_pmicrtc_bypass=allow_v745_pmicrtc_bypass,
            min_v745_pmicrtc_domains=min_v745_pmicrtc_domains,
            enable_v746=True,
            allow_v746_vreg_bypass=allow_v746_vreg_bypass,
            min_v746_vreg_domains=min_v746_vreg_domains,
            enable_v747=True,
            allow_v747_pmicgpio_bypass=allow_v747_pmicgpio_bypass,
            min_v747_pmicgpio_domains=min_v747_pmicgpio_domains,
            enable_v748=True,
            allow_v748_vadc_bypass=allow_v748_vadc_bypass,
            min_v748_vadc_domains=min_v748_vadc_domains,
            enable_v749=True,
            allow_v749_tempalarm_bypass=allow_v749_tempalarm_bypass,
            min_v749_tempalarm_domains=min_v749_tempalarm_domains,
            enable_v750=True,
            allow_v750_coincell_bypass=allow_v750_coincell_bypass,
            enable_v751=True,
            allow_v751_revid_bypass=allow_v751_revid_bypass,
            min_v751_revid_domains=min_v751_revid_domains,
            enable_v752=True,
            allow_v752_bcl_bypass=allow_v752_bcl_bypass,
            enable_v753=True,
            allow_v753_typec_bypass=allow_v753_typec_bypass,
            enable_v754=True,
            allow_v754_flash_bypass=allow_v754_flash_bypass,
            enable_v755=True,
            allow_v755_batif_bypass=allow_v755_batif_bypass,
            enable_v756=True,
            allow_v756_dcin_bypass=allow_v756_dcin_bypass,
            enable_v757=True,
            allow_v757_chgr_bypass=allow_v757_chgr_bypass,
            enable_v758=True,
            allow_v758_rradc_bypass=allow_v758_rradc_bypass,
            enable_v759=True,
            allow_v759_pon_bypass=allow_v759_pon_bypass,
            enable_v760=True,
            allow_v760_pdphy_bypass=allow_v760_pdphy_bypass,
            enable_v761=True,
            allow_v761_wled_bypass=allow_v761_wled_bypass,
            enable_v762=True,
            allow_v762_lpg_bypass=allow_v762_lpg_bypass,
            enable_v763=True,
            allow_v763_qnovo_bypass=allow_v763_qnovo_bypass,
            enable_v764=True,
            allow_v764_misc_bypass=allow_v764_misc_bypass,
        allow_v765_pmipon_bypass=allow_v765_pmipon_bypass,
        allow_v766_smbmisc_bypass=allow_v766_smbmisc_bypass,
        allow_v767_otg_bypass=allow_v767_otg_bypass,
            allow_v768_pm8005gpio_bypass=allow_v768_pm8005gpio_bypass,
            allow_v769_adctm_bypass=allow_v769_adctm_bypass,
            allow_v770_lpglut_bypass=allow_v770_lpglut_bypass,
            allow_v771_fgmemif_bypass=allow_v771_fgmemif_bypass,
            allow_v772_fgbattsoc_bypass=allow_v772_fgbattsoc_bypass,
            allow_v773_fgbattinfo_bypass=allow_v773_fgbattinfo_bypass,
            allow_v774_pm8005s1_bypass=allow_v774_pm8005s1_bypass,
        allow_v775_pm8005ta_bypass=allow_v775_pm8005ta_bypass,
        allow_v776_pmi8998ta_bypass=allow_v776_pmi8998ta_bypass,
        allow_v777_pm8998ta_bypass=allow_v777_pm8998ta_bypass,
            round_name="gpu_v764_turbo",
        )
        rounds["gpu_v764_turbo"] = r27
        regressions.extend(f"[gpu_v764_turbo] {msg}" for msg in r27["regressions"])
    elif require_v764_gpu:
        regressions.append("[gpu_v764_turbo] required --v764-gpu-dir not provided")

    if v765_gpu_dir is not None:
        r28 = verify_gpu_turbo_round(
            v765_gpu_dir,
            explicit_token=v765_gpu_token,
            allow_idle_skip_off=allow_idle_skip_off,
            expect_safearea=expect_safearea,
            require_glayout=require_glayout,
            enable_v741=True,
            require_v741_sleep_wake=require_v741_sleep_wake,
            require_v741_hall_event=require_v741_hall_event,
            enable_v742=True,
            allow_v742_tsens_bypass=allow_v742_tsens_bypass,
            min_v742_tsens_zones=min_v742_tsens_zones,
            enable_v743=True,
            allow_v743_cpufreq_bypass=allow_v743_cpufreq_bypass,
            min_v743_cpufreq_clusters=min_v743_cpufreq_clusters,
            enable_v744=True,
            allow_v744_pwrtele_bypass=allow_v744_pwrtele_bypass,
            min_v744_pwrtele_domains=min_v744_pwrtele_domains,
            enable_v745=True,
            allow_v745_pmicrtc_bypass=allow_v745_pmicrtc_bypass,
            min_v745_pmicrtc_domains=min_v745_pmicrtc_domains,
            enable_v746=True,
            allow_v746_vreg_bypass=allow_v746_vreg_bypass,
            min_v746_vreg_domains=min_v746_vreg_domains,
            enable_v747=True,
            allow_v747_pmicgpio_bypass=allow_v747_pmicgpio_bypass,
            min_v747_pmicgpio_domains=min_v747_pmicgpio_domains,
            enable_v748=True,
            allow_v748_vadc_bypass=allow_v748_vadc_bypass,
            min_v748_vadc_domains=min_v748_vadc_domains,
            enable_v749=True,
            allow_v749_tempalarm_bypass=allow_v749_tempalarm_bypass,
            min_v749_tempalarm_domains=min_v749_tempalarm_domains,
            enable_v750=True,
            allow_v750_coincell_bypass=allow_v750_coincell_bypass,
            enable_v751=True,
            allow_v751_revid_bypass=allow_v751_revid_bypass,
            min_v751_revid_domains=min_v751_revid_domains,
            enable_v752=True,
            allow_v752_bcl_bypass=allow_v752_bcl_bypass,
            enable_v753=True,
            allow_v753_typec_bypass=allow_v753_typec_bypass,
            enable_v754=True,
            allow_v754_flash_bypass=allow_v754_flash_bypass,
            enable_v755=True,
            allow_v755_batif_bypass=allow_v755_batif_bypass,
            enable_v756=True,
            allow_v756_dcin_bypass=allow_v756_dcin_bypass,
            enable_v757=True,
            allow_v757_chgr_bypass=allow_v757_chgr_bypass,
            enable_v758=True,
            allow_v758_rradc_bypass=allow_v758_rradc_bypass,
            enable_v759=True,
            allow_v759_pon_bypass=allow_v759_pon_bypass,
            enable_v760=True,
            allow_v760_pdphy_bypass=allow_v760_pdphy_bypass,
            enable_v761=True,
            allow_v761_wled_bypass=allow_v761_wled_bypass,
            enable_v762=True,
            allow_v762_lpg_bypass=allow_v762_lpg_bypass,
            enable_v763=True,
            allow_v763_qnovo_bypass=allow_v763_qnovo_bypass,
            enable_v764=True,
            allow_v764_misc_bypass=allow_v764_misc_bypass,
            enable_v765=True,
            allow_v765_pmipon_bypass=allow_v765_pmipon_bypass,
            allow_v766_smbmisc_bypass=allow_v766_smbmisc_bypass,
            allow_v767_otg_bypass=allow_v767_otg_bypass,
            allow_v768_pm8005gpio_bypass=allow_v768_pm8005gpio_bypass,
            allow_v769_adctm_bypass=allow_v769_adctm_bypass,
            allow_v770_lpglut_bypass=allow_v770_lpglut_bypass,
            allow_v771_fgmemif_bypass=allow_v771_fgmemif_bypass,
            allow_v772_fgbattsoc_bypass=allow_v772_fgbattsoc_bypass,
            allow_v773_fgbattinfo_bypass=allow_v773_fgbattinfo_bypass,
            allow_v774_pm8005s1_bypass=allow_v774_pm8005s1_bypass,
        allow_v775_pm8005ta_bypass=allow_v775_pm8005ta_bypass,
        allow_v776_pmi8998ta_bypass=allow_v776_pmi8998ta_bypass,
        allow_v777_pm8998ta_bypass=allow_v777_pm8998ta_bypass,
            round_name="gpu_v765_turbo",
        )
        rounds["gpu_v765_turbo"] = r28
        regressions.extend(f"[gpu_v765_turbo] {msg}" for msg in r28["regressions"])
    elif require_v765_gpu:
        regressions.append("[gpu_v765_turbo] required --v765-gpu-dir not provided")

    if v766_gpu_dir is not None:
        r29 = verify_gpu_turbo_round(
            v766_gpu_dir,
            explicit_token=v766_gpu_token,
            allow_idle_skip_off=allow_idle_skip_off,
            expect_safearea=expect_safearea,
            require_glayout=require_glayout,
            enable_v741=True,
            require_v741_sleep_wake=require_v741_sleep_wake,
            require_v741_hall_event=require_v741_hall_event,
            enable_v742=True,
            allow_v742_tsens_bypass=allow_v742_tsens_bypass,
            min_v742_tsens_zones=min_v742_tsens_zones,
            enable_v743=True,
            allow_v743_cpufreq_bypass=allow_v743_cpufreq_bypass,
            min_v743_cpufreq_clusters=min_v743_cpufreq_clusters,
            enable_v744=True,
            allow_v744_pwrtele_bypass=allow_v744_pwrtele_bypass,
            min_v744_pwrtele_domains=min_v744_pwrtele_domains,
            enable_v745=True,
            allow_v745_pmicrtc_bypass=allow_v745_pmicrtc_bypass,
            min_v745_pmicrtc_domains=min_v745_pmicrtc_domains,
            enable_v746=True,
            allow_v746_vreg_bypass=allow_v746_vreg_bypass,
            min_v746_vreg_domains=min_v746_vreg_domains,
            enable_v747=True,
            allow_v747_pmicgpio_bypass=allow_v747_pmicgpio_bypass,
            min_v747_pmicgpio_domains=min_v747_pmicgpio_domains,
            enable_v748=True,
            allow_v748_vadc_bypass=allow_v748_vadc_bypass,
            min_v748_vadc_domains=min_v748_vadc_domains,
            enable_v749=True,
            allow_v749_tempalarm_bypass=allow_v749_tempalarm_bypass,
            min_v749_tempalarm_domains=min_v749_tempalarm_domains,
            enable_v750=True,
            allow_v750_coincell_bypass=allow_v750_coincell_bypass,
            enable_v751=True,
            allow_v751_revid_bypass=allow_v751_revid_bypass,
            min_v751_revid_domains=min_v751_revid_domains,
            enable_v752=True,
            allow_v752_bcl_bypass=allow_v752_bcl_bypass,
            enable_v753=True,
            allow_v753_typec_bypass=allow_v753_typec_bypass,
            enable_v754=True,
            allow_v754_flash_bypass=allow_v754_flash_bypass,
            enable_v755=True,
            allow_v755_batif_bypass=allow_v755_batif_bypass,
            enable_v756=True,
            allow_v756_dcin_bypass=allow_v756_dcin_bypass,
            enable_v757=True,
            allow_v757_chgr_bypass=allow_v757_chgr_bypass,
            enable_v758=True,
            allow_v758_rradc_bypass=allow_v758_rradc_bypass,
            enable_v759=True,
            allow_v759_pon_bypass=allow_v759_pon_bypass,
            enable_v760=True,
            allow_v760_pdphy_bypass=allow_v760_pdphy_bypass,
            enable_v761=True,
            allow_v761_wled_bypass=allow_v761_wled_bypass,
            enable_v762=True,
            allow_v762_lpg_bypass=allow_v762_lpg_bypass,
            enable_v763=True,
            allow_v763_qnovo_bypass=allow_v763_qnovo_bypass,
            enable_v764=True,
            allow_v764_misc_bypass=allow_v764_misc_bypass,
            enable_v765=True,
            allow_v765_pmipon_bypass=allow_v765_pmipon_bypass,
            enable_v766=True,
            allow_v766_smbmisc_bypass=allow_v766_smbmisc_bypass,
            allow_v767_otg_bypass=allow_v767_otg_bypass,
            allow_v768_pm8005gpio_bypass=allow_v768_pm8005gpio_bypass,
            allow_v769_adctm_bypass=allow_v769_adctm_bypass,
            allow_v770_lpglut_bypass=allow_v770_lpglut_bypass,
            allow_v771_fgmemif_bypass=allow_v771_fgmemif_bypass,
            allow_v772_fgbattsoc_bypass=allow_v772_fgbattsoc_bypass,
            allow_v773_fgbattinfo_bypass=allow_v773_fgbattinfo_bypass,
            allow_v774_pm8005s1_bypass=allow_v774_pm8005s1_bypass,
        allow_v775_pm8005ta_bypass=allow_v775_pm8005ta_bypass,
        allow_v776_pmi8998ta_bypass=allow_v776_pmi8998ta_bypass,
        allow_v777_pm8998ta_bypass=allow_v777_pm8998ta_bypass,
            round_name="gpu_v766_turbo",
        )
        rounds["gpu_v766_turbo"] = r29
        regressions.extend(f"[gpu_v766_turbo] {msg}" for msg in r29["regressions"])
    elif require_v766_gpu:
        regressions.append("[gpu_v766_turbo] required --v766-gpu-dir not provided")

    if v767_gpu_dir is not None:
        r30 = verify_gpu_turbo_round(
            v767_gpu_dir,
            explicit_token=v767_gpu_token,
            allow_idle_skip_off=allow_idle_skip_off,
            expect_safearea=expect_safearea,
            require_glayout=require_glayout,
            enable_v741=True,
            require_v741_sleep_wake=require_v741_sleep_wake,
            require_v741_hall_event=require_v741_hall_event,
            enable_v742=True,
            allow_v742_tsens_bypass=allow_v742_tsens_bypass,
            min_v742_tsens_zones=min_v742_tsens_zones,
            enable_v743=True,
            allow_v743_cpufreq_bypass=allow_v743_cpufreq_bypass,
            min_v743_cpufreq_clusters=min_v743_cpufreq_clusters,
            enable_v744=True,
            allow_v744_pwrtele_bypass=allow_v744_pwrtele_bypass,
            min_v744_pwrtele_domains=min_v744_pwrtele_domains,
            enable_v745=True,
            allow_v745_pmicrtc_bypass=allow_v745_pmicrtc_bypass,
            min_v745_pmicrtc_domains=min_v745_pmicrtc_domains,
            enable_v746=True,
            allow_v746_vreg_bypass=allow_v746_vreg_bypass,
            min_v746_vreg_domains=min_v746_vreg_domains,
            enable_v747=True,
            allow_v747_pmicgpio_bypass=allow_v747_pmicgpio_bypass,
            min_v747_pmicgpio_domains=min_v747_pmicgpio_domains,
            enable_v748=True,
            allow_v748_vadc_bypass=allow_v748_vadc_bypass,
            min_v748_vadc_domains=min_v748_vadc_domains,
            enable_v749=True,
            allow_v749_tempalarm_bypass=allow_v749_tempalarm_bypass,
            min_v749_tempalarm_domains=min_v749_tempalarm_domains,
            enable_v750=True,
            allow_v750_coincell_bypass=allow_v750_coincell_bypass,
            enable_v751=True,
            allow_v751_revid_bypass=allow_v751_revid_bypass,
            min_v751_revid_domains=min_v751_revid_domains,
            enable_v752=True,
            allow_v752_bcl_bypass=allow_v752_bcl_bypass,
            enable_v753=True,
            allow_v753_typec_bypass=allow_v753_typec_bypass,
            enable_v754=True,
            allow_v754_flash_bypass=allow_v754_flash_bypass,
            enable_v755=True,
            allow_v755_batif_bypass=allow_v755_batif_bypass,
            enable_v756=True,
            allow_v756_dcin_bypass=allow_v756_dcin_bypass,
            enable_v757=True,
            allow_v757_chgr_bypass=allow_v757_chgr_bypass,
            enable_v758=True,
            allow_v758_rradc_bypass=allow_v758_rradc_bypass,
            enable_v759=True,
            allow_v759_pon_bypass=allow_v759_pon_bypass,
            enable_v760=True,
            allow_v760_pdphy_bypass=allow_v760_pdphy_bypass,
            enable_v761=True,
            allow_v761_wled_bypass=allow_v761_wled_bypass,
            enable_v762=True,
            allow_v762_lpg_bypass=allow_v762_lpg_bypass,
            enable_v763=True,
            allow_v763_qnovo_bypass=allow_v763_qnovo_bypass,
            enable_v764=True,
            allow_v764_misc_bypass=allow_v764_misc_bypass,
            enable_v765=True,
            allow_v765_pmipon_bypass=allow_v765_pmipon_bypass,
            enable_v766=True,
            allow_v766_smbmisc_bypass=allow_v766_smbmisc_bypass,
            enable_v767=True,
            allow_v767_otg_bypass=allow_v767_otg_bypass,
            allow_v768_pm8005gpio_bypass=allow_v768_pm8005gpio_bypass,
            allow_v769_adctm_bypass=allow_v769_adctm_bypass,
            allow_v770_lpglut_bypass=allow_v770_lpglut_bypass,
            allow_v771_fgmemif_bypass=allow_v771_fgmemif_bypass,
            allow_v772_fgbattsoc_bypass=allow_v772_fgbattsoc_bypass,
            allow_v773_fgbattinfo_bypass=allow_v773_fgbattinfo_bypass,
            allow_v774_pm8005s1_bypass=allow_v774_pm8005s1_bypass,
        allow_v775_pm8005ta_bypass=allow_v775_pm8005ta_bypass,
        allow_v776_pmi8998ta_bypass=allow_v776_pmi8998ta_bypass,
        allow_v777_pm8998ta_bypass=allow_v777_pm8998ta_bypass,
            round_name="gpu_v767_turbo",
        )
        rounds["gpu_v767_turbo"] = r30
        regressions.extend(f"[gpu_v767_turbo] {msg}" for msg in r30["regressions"])
    elif require_v767_gpu:
        regressions.append("[gpu_v767_turbo] required --v767-gpu-dir not provided")

    if v768_gpu_dir is not None:
        r31 = verify_gpu_turbo_round(
            v768_gpu_dir,
            explicit_token=v768_gpu_token,
            allow_idle_skip_off=allow_idle_skip_off,
            expect_safearea=expect_safearea,
            require_glayout=require_glayout,
            enable_v741=True,
            require_v741_sleep_wake=require_v741_sleep_wake,
            require_v741_hall_event=require_v741_hall_event,
            enable_v742=True,
            allow_v742_tsens_bypass=allow_v742_tsens_bypass,
            min_v742_tsens_zones=min_v742_tsens_zones,
            enable_v743=True,
            allow_v743_cpufreq_bypass=allow_v743_cpufreq_bypass,
            min_v743_cpufreq_clusters=min_v743_cpufreq_clusters,
            enable_v744=True,
            allow_v744_pwrtele_bypass=allow_v744_pwrtele_bypass,
            min_v744_pwrtele_domains=min_v744_pwrtele_domains,
            enable_v745=True,
            allow_v745_pmicrtc_bypass=allow_v745_pmicrtc_bypass,
            min_v745_pmicrtc_domains=min_v745_pmicrtc_domains,
            enable_v746=True,
            allow_v746_vreg_bypass=allow_v746_vreg_bypass,
            min_v746_vreg_domains=min_v746_vreg_domains,
            enable_v747=True,
            allow_v747_pmicgpio_bypass=allow_v747_pmicgpio_bypass,
            min_v747_pmicgpio_domains=min_v747_pmicgpio_domains,
            enable_v748=True,
            allow_v748_vadc_bypass=allow_v748_vadc_bypass,
            min_v748_vadc_domains=min_v748_vadc_domains,
            enable_v749=True,
            allow_v749_tempalarm_bypass=allow_v749_tempalarm_bypass,
            min_v749_tempalarm_domains=min_v749_tempalarm_domains,
            enable_v750=True,
            allow_v750_coincell_bypass=allow_v750_coincell_bypass,
            enable_v751=True,
            allow_v751_revid_bypass=allow_v751_revid_bypass,
            min_v751_revid_domains=min_v751_revid_domains,
            enable_v752=True,
            allow_v752_bcl_bypass=allow_v752_bcl_bypass,
            enable_v753=True,
            allow_v753_typec_bypass=allow_v753_typec_bypass,
            enable_v754=True,
            allow_v754_flash_bypass=allow_v754_flash_bypass,
            enable_v755=True,
            allow_v755_batif_bypass=allow_v755_batif_bypass,
            enable_v756=True,
            allow_v756_dcin_bypass=allow_v756_dcin_bypass,
            enable_v757=True,
            allow_v757_chgr_bypass=allow_v757_chgr_bypass,
            enable_v758=True,
            allow_v758_rradc_bypass=allow_v758_rradc_bypass,
            enable_v759=True,
            allow_v759_pon_bypass=allow_v759_pon_bypass,
            enable_v760=True,
            allow_v760_pdphy_bypass=allow_v760_pdphy_bypass,
            enable_v761=True,
            allow_v761_wled_bypass=allow_v761_wled_bypass,
            enable_v762=True,
            allow_v762_lpg_bypass=allow_v762_lpg_bypass,
            enable_v763=True,
            allow_v763_qnovo_bypass=allow_v763_qnovo_bypass,
            enable_v764=True,
            allow_v764_misc_bypass=allow_v764_misc_bypass,
            enable_v765=True,
            allow_v765_pmipon_bypass=allow_v765_pmipon_bypass,
            enable_v766=True,
            allow_v766_smbmisc_bypass=allow_v766_smbmisc_bypass,
            enable_v767=True,
            allow_v767_otg_bypass=allow_v767_otg_bypass,
            enable_v768=True,
            allow_v768_pm8005gpio_bypass=allow_v768_pm8005gpio_bypass,
            allow_v769_adctm_bypass=allow_v769_adctm_bypass,
            allow_v770_lpglut_bypass=allow_v770_lpglut_bypass,
            allow_v771_fgmemif_bypass=allow_v771_fgmemif_bypass,
            allow_v772_fgbattsoc_bypass=allow_v772_fgbattsoc_bypass,
            allow_v773_fgbattinfo_bypass=allow_v773_fgbattinfo_bypass,
            allow_v774_pm8005s1_bypass=allow_v774_pm8005s1_bypass,
        allow_v775_pm8005ta_bypass=allow_v775_pm8005ta_bypass,
        allow_v776_pmi8998ta_bypass=allow_v776_pmi8998ta_bypass,
        allow_v777_pm8998ta_bypass=allow_v777_pm8998ta_bypass,
            round_name="gpu_v768_turbo",
        )
        rounds["gpu_v768_turbo"] = r31
        regressions.extend(f"[gpu_v768_turbo] {msg}" for msg in r31["regressions"])
    elif require_v768_gpu:
        regressions.append("[gpu_v768_turbo] required --v768-gpu-dir not provided")

    if v769_gpu_dir is not None:
        r32 = verify_gpu_turbo_round(
            v769_gpu_dir,
            explicit_token=v769_gpu_token,
            allow_idle_skip_off=allow_idle_skip_off,
            expect_safearea=expect_safearea,
            require_glayout=require_glayout,
            enable_v741=True,
            require_v741_sleep_wake=require_v741_sleep_wake,
            require_v741_hall_event=require_v741_hall_event,
            enable_v742=True,
            allow_v742_tsens_bypass=allow_v742_tsens_bypass,
            min_v742_tsens_zones=min_v742_tsens_zones,
            enable_v743=True,
            allow_v743_cpufreq_bypass=allow_v743_cpufreq_bypass,
            min_v743_cpufreq_clusters=min_v743_cpufreq_clusters,
            enable_v744=True,
            allow_v744_pwrtele_bypass=allow_v744_pwrtele_bypass,
            min_v744_pwrtele_domains=min_v744_pwrtele_domains,
            enable_v745=True,
            allow_v745_pmicrtc_bypass=allow_v745_pmicrtc_bypass,
            min_v745_pmicrtc_domains=min_v745_pmicrtc_domains,
            enable_v746=True,
            allow_v746_vreg_bypass=allow_v746_vreg_bypass,
            min_v746_vreg_domains=min_v746_vreg_domains,
            enable_v747=True,
            allow_v747_pmicgpio_bypass=allow_v747_pmicgpio_bypass,
            min_v747_pmicgpio_domains=min_v747_pmicgpio_domains,
            enable_v748=True,
            allow_v748_vadc_bypass=allow_v748_vadc_bypass,
            min_v748_vadc_domains=min_v748_vadc_domains,
            enable_v749=True,
            allow_v749_tempalarm_bypass=allow_v749_tempalarm_bypass,
            min_v749_tempalarm_domains=min_v749_tempalarm_domains,
            enable_v750=True,
            allow_v750_coincell_bypass=allow_v750_coincell_bypass,
            enable_v751=True,
            allow_v751_revid_bypass=allow_v751_revid_bypass,
            min_v751_revid_domains=min_v751_revid_domains,
            enable_v752=True,
            allow_v752_bcl_bypass=allow_v752_bcl_bypass,
            enable_v753=True,
            allow_v753_typec_bypass=allow_v753_typec_bypass,
            enable_v754=True,
            allow_v754_flash_bypass=allow_v754_flash_bypass,
            enable_v755=True,
            allow_v755_batif_bypass=allow_v755_batif_bypass,
            enable_v756=True,
            allow_v756_dcin_bypass=allow_v756_dcin_bypass,
            enable_v757=True,
            allow_v757_chgr_bypass=allow_v757_chgr_bypass,
            enable_v758=True,
            allow_v758_rradc_bypass=allow_v758_rradc_bypass,
            enable_v759=True,
            allow_v759_pon_bypass=allow_v759_pon_bypass,
            enable_v760=True,
            allow_v760_pdphy_bypass=allow_v760_pdphy_bypass,
            enable_v761=True,
            allow_v761_wled_bypass=allow_v761_wled_bypass,
            enable_v762=True,
            allow_v762_lpg_bypass=allow_v762_lpg_bypass,
            enable_v763=True,
            allow_v763_qnovo_bypass=allow_v763_qnovo_bypass,
            enable_v764=True,
            allow_v764_misc_bypass=allow_v764_misc_bypass,
            enable_v765=True,
            allow_v765_pmipon_bypass=allow_v765_pmipon_bypass,
            enable_v766=True,
            allow_v766_smbmisc_bypass=allow_v766_smbmisc_bypass,
            enable_v767=True,
            allow_v767_otg_bypass=allow_v767_otg_bypass,
            enable_v768=True,
            allow_v768_pm8005gpio_bypass=allow_v768_pm8005gpio_bypass,
            enable_v769=True,
            allow_v769_adctm_bypass=allow_v769_adctm_bypass,
            allow_v770_lpglut_bypass=allow_v770_lpglut_bypass,
            allow_v771_fgmemif_bypass=allow_v771_fgmemif_bypass,
            allow_v772_fgbattsoc_bypass=allow_v772_fgbattsoc_bypass,
            allow_v773_fgbattinfo_bypass=allow_v773_fgbattinfo_bypass,
            allow_v774_pm8005s1_bypass=allow_v774_pm8005s1_bypass,
        allow_v775_pm8005ta_bypass=allow_v775_pm8005ta_bypass,
        allow_v776_pmi8998ta_bypass=allow_v776_pmi8998ta_bypass,
        allow_v777_pm8998ta_bypass=allow_v777_pm8998ta_bypass,
            round_name="gpu_v769_turbo",
        )
        rounds["gpu_v769_turbo"] = r32
        regressions.extend(f"[gpu_v769_turbo] {msg}" for msg in r32["regressions"])
    elif require_v769_gpu:
        regressions.append("[gpu_v769_turbo] required --v769-gpu-dir not provided")

    if v770_gpu_dir is not None:
        r33 = verify_gpu_turbo_round(
            v770_gpu_dir,
            explicit_token=v770_gpu_token,
            allow_idle_skip_off=allow_idle_skip_off,
            expect_safearea=expect_safearea,
            require_glayout=require_glayout,
            enable_v741=True,
            require_v741_sleep_wake=require_v741_sleep_wake,
            require_v741_hall_event=require_v741_hall_event,
            enable_v742=True,
            allow_v742_tsens_bypass=allow_v742_tsens_bypass,
            min_v742_tsens_zones=min_v742_tsens_zones,
            enable_v743=True,
            allow_v743_cpufreq_bypass=allow_v743_cpufreq_bypass,
            min_v743_cpufreq_clusters=min_v743_cpufreq_clusters,
            enable_v744=True,
            allow_v744_pwrtele_bypass=allow_v744_pwrtele_bypass,
            min_v744_pwrtele_domains=min_v744_pwrtele_domains,
            enable_v745=True,
            allow_v745_pmicrtc_bypass=allow_v745_pmicrtc_bypass,
            min_v745_pmicrtc_domains=min_v745_pmicrtc_domains,
            enable_v746=True,
            allow_v746_vreg_bypass=allow_v746_vreg_bypass,
            min_v746_vreg_domains=min_v746_vreg_domains,
            enable_v747=True,
            allow_v747_pmicgpio_bypass=allow_v747_pmicgpio_bypass,
            min_v747_pmicgpio_domains=min_v747_pmicgpio_domains,
            enable_v748=True,
            allow_v748_vadc_bypass=allow_v748_vadc_bypass,
            min_v748_vadc_domains=min_v748_vadc_domains,
            enable_v749=True,
            allow_v749_tempalarm_bypass=allow_v749_tempalarm_bypass,
            min_v749_tempalarm_domains=min_v749_tempalarm_domains,
            enable_v750=True,
            allow_v750_coincell_bypass=allow_v750_coincell_bypass,
            enable_v751=True,
            allow_v751_revid_bypass=allow_v751_revid_bypass,
            min_v751_revid_domains=min_v751_revid_domains,
            enable_v752=True,
            allow_v752_bcl_bypass=allow_v752_bcl_bypass,
            enable_v753=True,
            allow_v753_typec_bypass=allow_v753_typec_bypass,
            enable_v754=True,
            allow_v754_flash_bypass=allow_v754_flash_bypass,
            enable_v755=True,
            allow_v755_batif_bypass=allow_v755_batif_bypass,
            enable_v756=True,
            allow_v756_dcin_bypass=allow_v756_dcin_bypass,
            enable_v757=True,
            allow_v757_chgr_bypass=allow_v757_chgr_bypass,
            enable_v758=True,
            allow_v758_rradc_bypass=allow_v758_rradc_bypass,
            enable_v759=True,
            allow_v759_pon_bypass=allow_v759_pon_bypass,
            enable_v760=True,
            allow_v760_pdphy_bypass=allow_v760_pdphy_bypass,
            enable_v761=True,
            allow_v761_wled_bypass=allow_v761_wled_bypass,
            enable_v762=True,
            allow_v762_lpg_bypass=allow_v762_lpg_bypass,
            enable_v763=True,
            allow_v763_qnovo_bypass=allow_v763_qnovo_bypass,
            enable_v764=True,
            allow_v764_misc_bypass=allow_v764_misc_bypass,
            enable_v765=True,
            allow_v765_pmipon_bypass=allow_v765_pmipon_bypass,
            enable_v766=True,
            allow_v766_smbmisc_bypass=allow_v766_smbmisc_bypass,
            enable_v767=True,
            allow_v767_otg_bypass=allow_v767_otg_bypass,
            enable_v768=True,
            allow_v768_pm8005gpio_bypass=allow_v768_pm8005gpio_bypass,
            enable_v769=True,
            allow_v769_adctm_bypass=allow_v769_adctm_bypass,
            enable_v770=True,
            allow_v770_lpglut_bypass=allow_v770_lpglut_bypass,
            allow_v771_fgmemif_bypass=allow_v771_fgmemif_bypass,
            allow_v772_fgbattsoc_bypass=allow_v772_fgbattsoc_bypass,
            allow_v773_fgbattinfo_bypass=allow_v773_fgbattinfo_bypass,
            allow_v774_pm8005s1_bypass=allow_v774_pm8005s1_bypass,
        allow_v775_pm8005ta_bypass=allow_v775_pm8005ta_bypass,
        allow_v776_pmi8998ta_bypass=allow_v776_pmi8998ta_bypass,
        allow_v777_pm8998ta_bypass=allow_v777_pm8998ta_bypass,
            round_name="gpu_v770_turbo",
        )
        rounds["gpu_v770_turbo"] = r33
        regressions.extend(f"[gpu_v770_turbo] {msg}" for msg in r33["regressions"])
    elif require_v770_gpu:
        regressions.append("[gpu_v770_turbo] required --v770-gpu-dir not provided")

    if v771_gpu_dir is not None:
        r34 = verify_gpu_turbo_round(
            v771_gpu_dir,
            explicit_token=v771_gpu_token,
            allow_idle_skip_off=allow_idle_skip_off,
            expect_safearea=expect_safearea,
            require_glayout=require_glayout,
            enable_v741=True,
            require_v741_sleep_wake=require_v741_sleep_wake,
            require_v741_hall_event=require_v741_hall_event,
            enable_v742=True,
            allow_v742_tsens_bypass=allow_v742_tsens_bypass,
            min_v742_tsens_zones=min_v742_tsens_zones,
            enable_v743=True,
            allow_v743_cpufreq_bypass=allow_v743_cpufreq_bypass,
            min_v743_cpufreq_clusters=min_v743_cpufreq_clusters,
            enable_v744=True,
            allow_v744_pwrtele_bypass=allow_v744_pwrtele_bypass,
            min_v744_pwrtele_domains=min_v744_pwrtele_domains,
            enable_v745=True,
            allow_v745_pmicrtc_bypass=allow_v745_pmicrtc_bypass,
            min_v745_pmicrtc_domains=min_v745_pmicrtc_domains,
            enable_v746=True,
            allow_v746_vreg_bypass=allow_v746_vreg_bypass,
            min_v746_vreg_domains=min_v746_vreg_domains,
            enable_v747=True,
            allow_v747_pmicgpio_bypass=allow_v747_pmicgpio_bypass,
            min_v747_pmicgpio_domains=min_v747_pmicgpio_domains,
            enable_v748=True,
            allow_v748_vadc_bypass=allow_v748_vadc_bypass,
            min_v748_vadc_domains=min_v748_vadc_domains,
            enable_v749=True,
            allow_v749_tempalarm_bypass=allow_v749_tempalarm_bypass,
            min_v749_tempalarm_domains=min_v749_tempalarm_domains,
            enable_v750=True,
            allow_v750_coincell_bypass=allow_v750_coincell_bypass,
            enable_v751=True,
            allow_v751_revid_bypass=allow_v751_revid_bypass,
            min_v751_revid_domains=min_v751_revid_domains,
            enable_v752=True,
            allow_v752_bcl_bypass=allow_v752_bcl_bypass,
            enable_v753=True,
            allow_v753_typec_bypass=allow_v753_typec_bypass,
            enable_v754=True,
            allow_v754_flash_bypass=allow_v754_flash_bypass,
            enable_v755=True,
            allow_v755_batif_bypass=allow_v755_batif_bypass,
            enable_v756=True,
            allow_v756_dcin_bypass=allow_v756_dcin_bypass,
            enable_v757=True,
            allow_v757_chgr_bypass=allow_v757_chgr_bypass,
            enable_v758=True,
            allow_v758_rradc_bypass=allow_v758_rradc_bypass,
            enable_v759=True,
            allow_v759_pon_bypass=allow_v759_pon_bypass,
            enable_v760=True,
            allow_v760_pdphy_bypass=allow_v760_pdphy_bypass,
            enable_v761=True,
            allow_v761_wled_bypass=allow_v761_wled_bypass,
            enable_v762=True,
            allow_v762_lpg_bypass=allow_v762_lpg_bypass,
            enable_v763=True,
            allow_v763_qnovo_bypass=allow_v763_qnovo_bypass,
            enable_v764=True,
            allow_v764_misc_bypass=allow_v764_misc_bypass,
            enable_v765=True,
            allow_v765_pmipon_bypass=allow_v765_pmipon_bypass,
            enable_v766=True,
            allow_v766_smbmisc_bypass=allow_v766_smbmisc_bypass,
            enable_v767=True,
            allow_v767_otg_bypass=allow_v767_otg_bypass,
            enable_v768=True,
            allow_v768_pm8005gpio_bypass=allow_v768_pm8005gpio_bypass,
            enable_v769=True,
            allow_v769_adctm_bypass=allow_v769_adctm_bypass,
            enable_v770=True,
            allow_v770_lpglut_bypass=allow_v770_lpglut_bypass,
            enable_v771=True,
            allow_v771_fgmemif_bypass=allow_v771_fgmemif_bypass,
            round_name="gpu_v771_turbo",
        )
        rounds["gpu_v771_turbo"] = r34
        regressions.extend(f"[gpu_v771_turbo] {msg}" for msg in r34["regressions"])
    elif require_v771_gpu:
        regressions.append("[gpu_v771_turbo] required --v771-gpu-dir not provided")

    if v772_gpu_dir is not None:
        r35 = verify_gpu_turbo_round(
            v772_gpu_dir,
            explicit_token=v772_gpu_token,
            allow_idle_skip_off=allow_idle_skip_off,
            expect_safearea=expect_safearea,
            require_glayout=require_glayout,
            enable_v741=True,
            require_v741_sleep_wake=require_v741_sleep_wake,
            require_v741_hall_event=require_v741_hall_event,
            enable_v742=True,
            allow_v742_tsens_bypass=allow_v742_tsens_bypass,
            min_v742_tsens_zones=min_v742_tsens_zones,
            enable_v743=True,
            allow_v743_cpufreq_bypass=allow_v743_cpufreq_bypass,
            min_v743_cpufreq_clusters=min_v743_cpufreq_clusters,
            enable_v744=True,
            allow_v744_pwrtele_bypass=allow_v744_pwrtele_bypass,
            min_v744_pwrtele_domains=min_v744_pwrtele_domains,
            enable_v745=True,
            allow_v745_pmicrtc_bypass=allow_v745_pmicrtc_bypass,
            min_v745_pmicrtc_domains=min_v745_pmicrtc_domains,
            enable_v746=True,
            allow_v746_vreg_bypass=allow_v746_vreg_bypass,
            min_v746_vreg_domains=min_v746_vreg_domains,
            enable_v747=True,
            allow_v747_pmicgpio_bypass=allow_v747_pmicgpio_bypass,
            min_v747_pmicgpio_domains=min_v747_pmicgpio_domains,
            enable_v748=True,
            allow_v748_vadc_bypass=allow_v748_vadc_bypass,
            min_v748_vadc_domains=min_v748_vadc_domains,
            enable_v749=True,
            allow_v749_tempalarm_bypass=allow_v749_tempalarm_bypass,
            min_v749_tempalarm_domains=min_v749_tempalarm_domains,
            enable_v750=True,
            allow_v750_coincell_bypass=allow_v750_coincell_bypass,
            enable_v751=True,
            allow_v751_revid_bypass=allow_v751_revid_bypass,
            min_v751_revid_domains=min_v751_revid_domains,
            enable_v752=True,
            allow_v752_bcl_bypass=allow_v752_bcl_bypass,
            enable_v753=True,
            allow_v753_typec_bypass=allow_v753_typec_bypass,
            enable_v754=True,
            allow_v754_flash_bypass=allow_v754_flash_bypass,
            enable_v755=True,
            allow_v755_batif_bypass=allow_v755_batif_bypass,
            enable_v756=True,
            allow_v756_dcin_bypass=allow_v756_dcin_bypass,
            enable_v757=True,
            allow_v757_chgr_bypass=allow_v757_chgr_bypass,
            enable_v758=True,
            allow_v758_rradc_bypass=allow_v758_rradc_bypass,
            enable_v759=True,
            allow_v759_pon_bypass=allow_v759_pon_bypass,
            enable_v760=True,
            allow_v760_pdphy_bypass=allow_v760_pdphy_bypass,
            enable_v761=True,
            allow_v761_wled_bypass=allow_v761_wled_bypass,
            enable_v762=True,
            allow_v762_lpg_bypass=allow_v762_lpg_bypass,
            enable_v763=True,
            allow_v763_qnovo_bypass=allow_v763_qnovo_bypass,
            enable_v764=True,
            allow_v764_misc_bypass=allow_v764_misc_bypass,
            enable_v765=True,
            allow_v765_pmipon_bypass=allow_v765_pmipon_bypass,
            enable_v766=True,
            allow_v766_smbmisc_bypass=allow_v766_smbmisc_bypass,
            enable_v767=True,
            allow_v767_otg_bypass=allow_v767_otg_bypass,
            enable_v768=True,
            allow_v768_pm8005gpio_bypass=allow_v768_pm8005gpio_bypass,
            enable_v769=True,
            allow_v769_adctm_bypass=allow_v769_adctm_bypass,
            enable_v770=True,
            allow_v770_lpglut_bypass=allow_v770_lpglut_bypass,
            enable_v771=True,
            allow_v771_fgmemif_bypass=allow_v771_fgmemif_bypass,
            enable_v772=True,
            allow_v772_fgbattsoc_bypass=allow_v772_fgbattsoc_bypass,
            allow_v773_fgbattinfo_bypass=allow_v773_fgbattinfo_bypass,
            allow_v774_pm8005s1_bypass=allow_v774_pm8005s1_bypass,
        allow_v775_pm8005ta_bypass=allow_v775_pm8005ta_bypass,
        allow_v776_pmi8998ta_bypass=allow_v776_pmi8998ta_bypass,
        allow_v777_pm8998ta_bypass=allow_v777_pm8998ta_bypass,
            round_name="gpu_v772_turbo",
        )
        rounds["gpu_v772_turbo"] = r35
        regressions.extend(f"[gpu_v772_turbo] {msg}" for msg in r35["regressions"])
    elif require_v772_gpu:
        regressions.append("[gpu_v772_turbo] required --v772-gpu-dir not provided")

    if v773_gpu_dir is not None:
        r36 = verify_gpu_turbo_round(
            v773_gpu_dir,
            explicit_token=v773_gpu_token,
            allow_idle_skip_off=allow_idle_skip_off,
            expect_safearea=expect_safearea,
            require_glayout=require_glayout,
            enable_v741=True,
            require_v741_sleep_wake=require_v741_sleep_wake,
            require_v741_hall_event=require_v741_hall_event,
            enable_v742=True,
            allow_v742_tsens_bypass=allow_v742_tsens_bypass,
            min_v742_tsens_zones=min_v742_tsens_zones,
            enable_v743=True,
            allow_v743_cpufreq_bypass=allow_v743_cpufreq_bypass,
            min_v743_cpufreq_clusters=min_v743_cpufreq_clusters,
            enable_v744=True,
            allow_v744_pwrtele_bypass=allow_v744_pwrtele_bypass,
            min_v744_pwrtele_domains=min_v744_pwrtele_domains,
            enable_v745=True,
            allow_v745_pmicrtc_bypass=allow_v745_pmicrtc_bypass,
            min_v745_pmicrtc_domains=min_v745_pmicrtc_domains,
            enable_v746=True,
            allow_v746_vreg_bypass=allow_v746_vreg_bypass,
            min_v746_vreg_domains=min_v746_vreg_domains,
            enable_v747=True,
            allow_v747_pmicgpio_bypass=allow_v747_pmicgpio_bypass,
            min_v747_pmicgpio_domains=min_v747_pmicgpio_domains,
            enable_v748=True,
            allow_v748_vadc_bypass=allow_v748_vadc_bypass,
            min_v748_vadc_domains=min_v748_vadc_domains,
            enable_v749=True,
            allow_v749_tempalarm_bypass=allow_v749_tempalarm_bypass,
            min_v749_tempalarm_domains=min_v749_tempalarm_domains,
            enable_v750=True,
            allow_v750_coincell_bypass=allow_v750_coincell_bypass,
            enable_v751=True,
            allow_v751_revid_bypass=allow_v751_revid_bypass,
            min_v751_revid_domains=min_v751_revid_domains,
            enable_v752=True,
            allow_v752_bcl_bypass=allow_v752_bcl_bypass,
            enable_v753=True,
            allow_v753_typec_bypass=allow_v753_typec_bypass,
            enable_v754=True,
            allow_v754_flash_bypass=allow_v754_flash_bypass,
            enable_v755=True,
            allow_v755_batif_bypass=allow_v755_batif_bypass,
            enable_v756=True,
            allow_v756_dcin_bypass=allow_v756_dcin_bypass,
            enable_v757=True,
            allow_v757_chgr_bypass=allow_v757_chgr_bypass,
            enable_v758=True,
            allow_v758_rradc_bypass=allow_v758_rradc_bypass,
            enable_v759=True,
            allow_v759_pon_bypass=allow_v759_pon_bypass,
            enable_v760=True,
            allow_v760_pdphy_bypass=allow_v760_pdphy_bypass,
            enable_v761=True,
            allow_v761_wled_bypass=allow_v761_wled_bypass,
            enable_v762=True,
            allow_v762_lpg_bypass=allow_v762_lpg_bypass,
            enable_v763=True,
            allow_v763_qnovo_bypass=allow_v763_qnovo_bypass,
            enable_v764=True,
            allow_v764_misc_bypass=allow_v764_misc_bypass,
            enable_v765=True,
            allow_v765_pmipon_bypass=allow_v765_pmipon_bypass,
            enable_v766=True,
            allow_v766_smbmisc_bypass=allow_v766_smbmisc_bypass,
            enable_v767=True,
            allow_v767_otg_bypass=allow_v767_otg_bypass,
            enable_v768=True,
            allow_v768_pm8005gpio_bypass=allow_v768_pm8005gpio_bypass,
            enable_v769=True,
            allow_v769_adctm_bypass=allow_v769_adctm_bypass,
            enable_v770=True,
            allow_v770_lpglut_bypass=allow_v770_lpglut_bypass,
            enable_v771=True,
            allow_v771_fgmemif_bypass=allow_v771_fgmemif_bypass,
            enable_v772=True,
            allow_v772_fgbattsoc_bypass=allow_v772_fgbattsoc_bypass,
            enable_v773=True,
            allow_v773_fgbattinfo_bypass=allow_v773_fgbattinfo_bypass,
            allow_v774_pm8005s1_bypass=allow_v774_pm8005s1_bypass,
        allow_v775_pm8005ta_bypass=allow_v775_pm8005ta_bypass,
        allow_v776_pmi8998ta_bypass=allow_v776_pmi8998ta_bypass,
        allow_v777_pm8998ta_bypass=allow_v777_pm8998ta_bypass,
            round_name="gpu_v773_turbo",
        )
        rounds["gpu_v773_turbo"] = r36
        regressions.extend(f"[gpu_v773_turbo] {msg}" for msg in r36["regressions"])
    elif require_v773_gpu:
        regressions.append("[gpu_v773_turbo] required --v773-gpu-dir not provided")

    if v774_gpu_dir is not None:
        r37 = verify_gpu_turbo_round(
            v774_gpu_dir,
            explicit_token=v774_gpu_token,
            allow_idle_skip_off=allow_idle_skip_off,
            expect_safearea=expect_safearea,
            require_glayout=require_glayout,
            enable_v741=True,
            require_v741_sleep_wake=require_v741_sleep_wake,
            require_v741_hall_event=require_v741_hall_event,
            enable_v742=True,
            allow_v742_tsens_bypass=allow_v742_tsens_bypass,
            min_v742_tsens_zones=min_v742_tsens_zones,
            enable_v743=True,
            allow_v743_cpufreq_bypass=allow_v743_cpufreq_bypass,
            min_v743_cpufreq_clusters=min_v743_cpufreq_clusters,
            enable_v744=True,
            allow_v744_pwrtele_bypass=allow_v744_pwrtele_bypass,
            min_v744_pwrtele_domains=min_v744_pwrtele_domains,
            enable_v745=True,
            allow_v745_pmicrtc_bypass=allow_v745_pmicrtc_bypass,
            min_v745_pmicrtc_domains=min_v745_pmicrtc_domains,
            enable_v746=True,
            allow_v746_vreg_bypass=allow_v746_vreg_bypass,
            min_v746_vreg_domains=min_v746_vreg_domains,
            enable_v747=True,
            allow_v747_pmicgpio_bypass=allow_v747_pmicgpio_bypass,
            min_v747_pmicgpio_domains=min_v747_pmicgpio_domains,
            enable_v748=True,
            allow_v748_vadc_bypass=allow_v748_vadc_bypass,
            min_v748_vadc_domains=min_v748_vadc_domains,
            enable_v749=True,
            allow_v749_tempalarm_bypass=allow_v749_tempalarm_bypass,
            min_v749_tempalarm_domains=min_v749_tempalarm_domains,
            enable_v750=True,
            allow_v750_coincell_bypass=allow_v750_coincell_bypass,
            enable_v751=True,
            allow_v751_revid_bypass=allow_v751_revid_bypass,
            min_v751_revid_domains=min_v751_revid_domains,
            enable_v752=True,
            allow_v752_bcl_bypass=allow_v752_bcl_bypass,
            enable_v753=True,
            allow_v753_typec_bypass=allow_v753_typec_bypass,
            enable_v754=True,
            allow_v754_flash_bypass=allow_v754_flash_bypass,
            enable_v755=True,
            allow_v755_batif_bypass=allow_v755_batif_bypass,
            enable_v756=True,
            allow_v756_dcin_bypass=allow_v756_dcin_bypass,
            enable_v757=True,
            allow_v757_chgr_bypass=allow_v757_chgr_bypass,
            enable_v758=True,
            allow_v758_rradc_bypass=allow_v758_rradc_bypass,
            enable_v759=True,
            allow_v759_pon_bypass=allow_v759_pon_bypass,
            enable_v760=True,
            allow_v760_pdphy_bypass=allow_v760_pdphy_bypass,
            enable_v761=True,
            allow_v761_wled_bypass=allow_v761_wled_bypass,
            enable_v762=True,
            allow_v762_lpg_bypass=allow_v762_lpg_bypass,
            enable_v763=True,
            allow_v763_qnovo_bypass=allow_v763_qnovo_bypass,
            enable_v764=True,
            allow_v764_misc_bypass=allow_v764_misc_bypass,
            enable_v765=True,
            allow_v765_pmipon_bypass=allow_v765_pmipon_bypass,
            enable_v766=True,
            allow_v766_smbmisc_bypass=allow_v766_smbmisc_bypass,
            enable_v767=True,
            allow_v767_otg_bypass=allow_v767_otg_bypass,
            enable_v768=True,
            allow_v768_pm8005gpio_bypass=allow_v768_pm8005gpio_bypass,
            enable_v769=True,
            allow_v769_adctm_bypass=allow_v769_adctm_bypass,
            enable_v770=True,
            allow_v770_lpglut_bypass=allow_v770_lpglut_bypass,
            enable_v771=True,
            allow_v771_fgmemif_bypass=allow_v771_fgmemif_bypass,
            enable_v772=True,
            allow_v772_fgbattsoc_bypass=allow_v772_fgbattsoc_bypass,
            enable_v773=True,
            allow_v773_fgbattinfo_bypass=allow_v773_fgbattinfo_bypass,
            enable_v774=True,
            allow_v774_pm8005s1_bypass=allow_v774_pm8005s1_bypass,
        allow_v775_pm8005ta_bypass=allow_v775_pm8005ta_bypass,
        allow_v776_pmi8998ta_bypass=allow_v776_pmi8998ta_bypass,
        allow_v777_pm8998ta_bypass=allow_v777_pm8998ta_bypass,
            round_name="gpu_v774_turbo",
        )
        rounds["gpu_v774_turbo"] = r37
        regressions.extend(f"[gpu_v774_turbo] {msg}" for msg in r37["regressions"])
    elif require_v774_gpu:
        regressions.append("[gpu_v774_turbo] required --v774-gpu-dir not provided")

    if v775_gpu_dir is not None:
        r38 = verify_gpu_turbo_round(
            v775_gpu_dir,
            explicit_token=v775_gpu_token,
            allow_idle_skip_off=allow_idle_skip_off,
            expect_safearea=expect_safearea,
            require_glayout=require_glayout,
            enable_v741=True,
            require_v741_sleep_wake=require_v741_sleep_wake,
            require_v741_hall_event=require_v741_hall_event,
            enable_v742=True,
            allow_v742_tsens_bypass=allow_v742_tsens_bypass,
            min_v742_tsens_zones=min_v742_tsens_zones,
            enable_v743=True,
            allow_v743_cpufreq_bypass=allow_v743_cpufreq_bypass,
            min_v743_cpufreq_clusters=min_v743_cpufreq_clusters,
            enable_v744=True,
            allow_v744_pwrtele_bypass=allow_v744_pwrtele_bypass,
            min_v744_pwrtele_domains=min_v744_pwrtele_domains,
            enable_v745=True,
            allow_v745_pmicrtc_bypass=allow_v745_pmicrtc_bypass,
            min_v745_pmicrtc_domains=min_v745_pmicrtc_domains,
            enable_v746=True,
            allow_v746_vreg_bypass=allow_v746_vreg_bypass,
            min_v746_vreg_domains=min_v746_vreg_domains,
            enable_v747=True,
            allow_v747_pmicgpio_bypass=allow_v747_pmicgpio_bypass,
            min_v747_pmicgpio_domains=min_v747_pmicgpio_domains,
            enable_v748=True,
            allow_v748_vadc_bypass=allow_v748_vadc_bypass,
            min_v748_vadc_domains=min_v748_vadc_domains,
            enable_v749=True,
            allow_v749_tempalarm_bypass=allow_v749_tempalarm_bypass,
            min_v749_tempalarm_domains=min_v749_tempalarm_domains,
            enable_v750=True,
            allow_v750_coincell_bypass=allow_v750_coincell_bypass,
            enable_v751=True,
            allow_v751_revid_bypass=allow_v751_revid_bypass,
            min_v751_revid_domains=min_v751_revid_domains,
            enable_v752=True,
            allow_v752_bcl_bypass=allow_v752_bcl_bypass,
            enable_v753=True,
            allow_v753_typec_bypass=allow_v753_typec_bypass,
            enable_v754=True,
            allow_v754_flash_bypass=allow_v754_flash_bypass,
            enable_v755=True,
            allow_v755_batif_bypass=allow_v755_batif_bypass,
            enable_v756=True,
            allow_v756_dcin_bypass=allow_v756_dcin_bypass,
            enable_v757=True,
            allow_v757_chgr_bypass=allow_v757_chgr_bypass,
            enable_v758=True,
            allow_v758_rradc_bypass=allow_v758_rradc_bypass,
            enable_v759=True,
            allow_v759_pon_bypass=allow_v759_pon_bypass,
            enable_v760=True,
            allow_v760_pdphy_bypass=allow_v760_pdphy_bypass,
            enable_v761=True,
            allow_v761_wled_bypass=allow_v761_wled_bypass,
            enable_v762=True,
            allow_v762_lpg_bypass=allow_v762_lpg_bypass,
            enable_v763=True,
            allow_v763_qnovo_bypass=allow_v763_qnovo_bypass,
            enable_v764=True,
            allow_v764_misc_bypass=allow_v764_misc_bypass,
            enable_v765=True,
            allow_v765_pmipon_bypass=allow_v765_pmipon_bypass,
            enable_v766=True,
            allow_v766_smbmisc_bypass=allow_v766_smbmisc_bypass,
            enable_v767=True,
            allow_v767_otg_bypass=allow_v767_otg_bypass,
            enable_v768=True,
            allow_v768_pm8005gpio_bypass=allow_v768_pm8005gpio_bypass,
            enable_v769=True,
            allow_v769_adctm_bypass=allow_v769_adctm_bypass,
            enable_v770=True,
            allow_v770_lpglut_bypass=allow_v770_lpglut_bypass,
            enable_v771=True,
            allow_v771_fgmemif_bypass=allow_v771_fgmemif_bypass,
            enable_v772=True,
            allow_v772_fgbattsoc_bypass=allow_v772_fgbattsoc_bypass,
            enable_v773=True,
            allow_v773_fgbattinfo_bypass=allow_v773_fgbattinfo_bypass,
            enable_v774=True,
            allow_v774_pm8005s1_bypass=allow_v774_pm8005s1_bypass,
            enable_v775=True,
            allow_v775_pm8005ta_bypass=allow_v775_pm8005ta_bypass,
            round_name="gpu_v775_turbo",
        )
        rounds["gpu_v775_turbo"] = r38
        regressions.extend(f"[gpu_v775_turbo] {msg}" for msg in r38["regressions"])
    elif require_v775_gpu:
        regressions.append("[gpu_v775_turbo] required --v775-gpu-dir not provided")

    if v776_gpu_dir is not None:
        r39 = verify_gpu_turbo_round(
            v776_gpu_dir,
            explicit_token=v776_gpu_token,
            allow_idle_skip_off=allow_idle_skip_off,
            expect_safearea=expect_safearea,
            require_glayout=require_glayout,
            enable_v741=True,
            require_v741_sleep_wake=require_v741_sleep_wake,
            require_v741_hall_event=require_v741_hall_event,
            enable_v742=True,
            allow_v742_tsens_bypass=allow_v742_tsens_bypass,
            min_v742_tsens_zones=min_v742_tsens_zones,
            enable_v743=True,
            allow_v743_cpufreq_bypass=allow_v743_cpufreq_bypass,
            min_v743_cpufreq_clusters=min_v743_cpufreq_clusters,
            enable_v744=True,
            allow_v744_pwrtele_bypass=allow_v744_pwrtele_bypass,
            min_v744_pwrtele_domains=min_v744_pwrtele_domains,
            enable_v745=True,
            allow_v745_pmicrtc_bypass=allow_v745_pmicrtc_bypass,
            min_v745_pmicrtc_domains=min_v745_pmicrtc_domains,
            enable_v746=True,
            allow_v746_vreg_bypass=allow_v746_vreg_bypass,
            min_v746_vreg_domains=min_v746_vreg_domains,
            enable_v747=True,
            allow_v747_pmicgpio_bypass=allow_v747_pmicgpio_bypass,
            min_v747_pmicgpio_domains=min_v747_pmicgpio_domains,
            enable_v748=True,
            allow_v748_vadc_bypass=allow_v748_vadc_bypass,
            min_v748_vadc_domains=min_v748_vadc_domains,
            enable_v749=True,
            allow_v749_tempalarm_bypass=allow_v749_tempalarm_bypass,
            min_v749_tempalarm_domains=min_v749_tempalarm_domains,
            enable_v750=True,
            allow_v750_coincell_bypass=allow_v750_coincell_bypass,
            enable_v751=True,
            allow_v751_revid_bypass=allow_v751_revid_bypass,
            min_v751_revid_domains=min_v751_revid_domains,
            enable_v752=True,
            allow_v752_bcl_bypass=allow_v752_bcl_bypass,
            enable_v753=True,
            allow_v753_typec_bypass=allow_v753_typec_bypass,
            enable_v754=True,
            allow_v754_flash_bypass=allow_v754_flash_bypass,
            enable_v755=True,
            allow_v755_batif_bypass=allow_v755_batif_bypass,
            enable_v756=True,
            allow_v756_dcin_bypass=allow_v756_dcin_bypass,
            enable_v757=True,
            allow_v757_chgr_bypass=allow_v757_chgr_bypass,
            enable_v758=True,
            allow_v758_rradc_bypass=allow_v758_rradc_bypass,
            enable_v759=True,
            allow_v759_pon_bypass=allow_v759_pon_bypass,
            enable_v760=True,
            allow_v760_pdphy_bypass=allow_v760_pdphy_bypass,
            enable_v761=True,
            allow_v761_wled_bypass=allow_v761_wled_bypass,
            enable_v762=True,
            allow_v762_lpg_bypass=allow_v762_lpg_bypass,
            enable_v763=True,
            allow_v763_qnovo_bypass=allow_v763_qnovo_bypass,
            enable_v764=True,
            allow_v764_misc_bypass=allow_v764_misc_bypass,
            enable_v765=True,
            allow_v765_pmipon_bypass=allow_v765_pmipon_bypass,
            enable_v766=True,
            allow_v766_smbmisc_bypass=allow_v766_smbmisc_bypass,
            enable_v767=True,
            allow_v767_otg_bypass=allow_v767_otg_bypass,
            enable_v768=True,
            allow_v768_pm8005gpio_bypass=allow_v768_pm8005gpio_bypass,
            enable_v769=True,
            allow_v769_adctm_bypass=allow_v769_adctm_bypass,
            enable_v770=True,
            allow_v770_lpglut_bypass=allow_v770_lpglut_bypass,
            enable_v771=True,
            allow_v771_fgmemif_bypass=allow_v771_fgmemif_bypass,
            enable_v772=True,
            allow_v772_fgbattsoc_bypass=allow_v772_fgbattsoc_bypass,
            enable_v773=True,
            allow_v773_fgbattinfo_bypass=allow_v773_fgbattinfo_bypass,
            enable_v774=True,
            allow_v774_pm8005s1_bypass=allow_v774_pm8005s1_bypass,
            enable_v775=True,
            allow_v775_pm8005ta_bypass=allow_v775_pm8005ta_bypass,
            enable_v776=True,
            allow_v776_pmi8998ta_bypass=allow_v776_pmi8998ta_bypass,
            round_name="gpu_v776_turbo",
        )
        rounds["gpu_v776_turbo"] = r39
        regressions.extend(f"[gpu_v776_turbo] {msg}" for msg in r39["regressions"])
    elif require_v776_gpu:
        regressions.append("[gpu_v776_turbo] required --v776-gpu-dir not provided")

    if v777_gpu_dir is not None:
        r40 = verify_gpu_turbo_round(
            v777_gpu_dir,
            explicit_token=v777_gpu_token,
            allow_idle_skip_off=allow_idle_skip_off,
            expect_safearea=expect_safearea,
            require_glayout=require_glayout,
            enable_v741=True,
            require_v741_sleep_wake=require_v741_sleep_wake,
            require_v741_hall_event=require_v741_hall_event,
            enable_v742=True,
            allow_v742_tsens_bypass=allow_v742_tsens_bypass,
            min_v742_tsens_zones=min_v742_tsens_zones,
            enable_v743=True,
            allow_v743_cpufreq_bypass=allow_v743_cpufreq_bypass,
            min_v743_cpufreq_clusters=min_v743_cpufreq_clusters,
            enable_v744=True,
            allow_v744_pwrtele_bypass=allow_v744_pwrtele_bypass,
            min_v744_pwrtele_domains=min_v744_pwrtele_domains,
            enable_v745=True,
            allow_v745_pmicrtc_bypass=allow_v745_pmicrtc_bypass,
            min_v745_pmicrtc_domains=min_v745_pmicrtc_domains,
            enable_v746=True,
            allow_v746_vreg_bypass=allow_v746_vreg_bypass,
            min_v746_vreg_domains=min_v746_vreg_domains,
            enable_v747=True,
            allow_v747_pmicgpio_bypass=allow_v747_pmicgpio_bypass,
            min_v747_pmicgpio_domains=min_v747_pmicgpio_domains,
            enable_v748=True,
            allow_v748_vadc_bypass=allow_v748_vadc_bypass,
            min_v748_vadc_domains=min_v748_vadc_domains,
            enable_v749=True,
            allow_v749_tempalarm_bypass=allow_v749_tempalarm_bypass,
            min_v749_tempalarm_domains=min_v749_tempalarm_domains,
            enable_v750=True,
            allow_v750_coincell_bypass=allow_v750_coincell_bypass,
            enable_v751=True,
            allow_v751_revid_bypass=allow_v751_revid_bypass,
            min_v751_revid_domains=min_v751_revid_domains,
            enable_v752=True,
            allow_v752_bcl_bypass=allow_v752_bcl_bypass,
            enable_v753=True,
            allow_v753_typec_bypass=allow_v753_typec_bypass,
            enable_v754=True,
            allow_v754_flash_bypass=allow_v754_flash_bypass,
            enable_v755=True,
            allow_v755_batif_bypass=allow_v755_batif_bypass,
            enable_v756=True,
            allow_v756_dcin_bypass=allow_v756_dcin_bypass,
            enable_v757=True,
            allow_v757_chgr_bypass=allow_v757_chgr_bypass,
            enable_v758=True,
            allow_v758_rradc_bypass=allow_v758_rradc_bypass,
            enable_v759=True,
            allow_v759_pon_bypass=allow_v759_pon_bypass,
            enable_v760=True,
            allow_v760_pdphy_bypass=allow_v760_pdphy_bypass,
            enable_v761=True,
            allow_v761_wled_bypass=allow_v761_wled_bypass,
            enable_v762=True,
            allow_v762_lpg_bypass=allow_v762_lpg_bypass,
            enable_v763=True,
            allow_v763_qnovo_bypass=allow_v763_qnovo_bypass,
            enable_v764=True,
            allow_v764_misc_bypass=allow_v764_misc_bypass,
            enable_v765=True,
            allow_v765_pmipon_bypass=allow_v765_pmipon_bypass,
            enable_v766=True,
            allow_v766_smbmisc_bypass=allow_v766_smbmisc_bypass,
            enable_v767=True,
            allow_v767_otg_bypass=allow_v767_otg_bypass,
            enable_v768=True,
            allow_v768_pm8005gpio_bypass=allow_v768_pm8005gpio_bypass,
            enable_v769=True,
            allow_v769_adctm_bypass=allow_v769_adctm_bypass,
            enable_v770=True,
            allow_v770_lpglut_bypass=allow_v770_lpglut_bypass,
            enable_v771=True,
            allow_v771_fgmemif_bypass=allow_v771_fgmemif_bypass,
            enable_v772=True,
            allow_v772_fgbattsoc_bypass=allow_v772_fgbattsoc_bypass,
            enable_v773=True,
            allow_v773_fgbattinfo_bypass=allow_v773_fgbattinfo_bypass,
            enable_v774=True,
            allow_v774_pm8005s1_bypass=allow_v774_pm8005s1_bypass,
            enable_v775=True,
            allow_v775_pm8005ta_bypass=allow_v775_pm8005ta_bypass,
            enable_v776=True,
            allow_v776_pmi8998ta_bypass=allow_v776_pmi8998ta_bypass,
            enable_v777=True,
            allow_v777_pm8998ta_bypass=allow_v777_pm8998ta_bypass,
            round_name="gpu_v777_turbo",
        )
        rounds["gpu_v777_turbo"] = r40
        regressions.extend(f"[gpu_v777_turbo] {msg}" for msg in r40["regressions"])
    elif require_v777_gpu:
        regressions.append("[gpu_v777_turbo] required --v777-gpu-dir not provided")

    if v778_gpu_dir is not None:
        r41 = verify_gpu_turbo_round(
            v778_gpu_dir,
            explicit_token=v778_gpu_token,
            allow_idle_skip_off=allow_idle_skip_off,
            expect_safearea=expect_safearea,
            require_glayout=require_glayout,
            enable_v741=True,
            require_v741_sleep_wake=require_v741_sleep_wake,
            require_v741_hall_event=require_v741_hall_event,
            enable_v742=True,
            allow_v742_tsens_bypass=allow_v742_tsens_bypass,
            min_v742_tsens_zones=min_v742_tsens_zones,
            enable_v743=True,
            allow_v743_cpufreq_bypass=allow_v743_cpufreq_bypass,
            min_v743_cpufreq_clusters=min_v743_cpufreq_clusters,
            enable_v744=True,
            allow_v744_pwrtele_bypass=allow_v744_pwrtele_bypass,
            min_v744_pwrtele_domains=min_v744_pwrtele_domains,
            enable_v745=True,
            allow_v745_pmicrtc_bypass=allow_v745_pmicrtc_bypass,
            min_v745_pmicrtc_domains=min_v745_pmicrtc_domains,
            enable_v746=True,
            allow_v746_vreg_bypass=allow_v746_vreg_bypass,
            min_v746_vreg_domains=min_v746_vreg_domains,
            enable_v747=True,
            allow_v747_pmicgpio_bypass=allow_v747_pmicgpio_bypass,
            min_v747_pmicgpio_domains=min_v747_pmicgpio_domains,
            enable_v748=True,
            allow_v748_vadc_bypass=allow_v748_vadc_bypass,
            min_v748_vadc_domains=min_v748_vadc_domains,
            enable_v749=True,
            allow_v749_tempalarm_bypass=allow_v749_tempalarm_bypass,
            min_v749_tempalarm_domains=min_v749_tempalarm_domains,
            enable_v750=True,
            allow_v750_coincell_bypass=allow_v750_coincell_bypass,
            enable_v751=True,
            allow_v751_revid_bypass=allow_v751_revid_bypass,
            min_v751_revid_domains=min_v751_revid_domains,
            enable_v752=True,
            allow_v752_bcl_bypass=allow_v752_bcl_bypass,
            enable_v753=True,
            allow_v753_typec_bypass=allow_v753_typec_bypass,
            enable_v754=True,
            allow_v754_flash_bypass=allow_v754_flash_bypass,
            enable_v755=True,
            allow_v755_batif_bypass=allow_v755_batif_bypass,
            enable_v756=True,
            allow_v756_dcin_bypass=allow_v756_dcin_bypass,
            enable_v757=True,
            allow_v757_chgr_bypass=allow_v757_chgr_bypass,
            enable_v758=True,
            allow_v758_rradc_bypass=allow_v758_rradc_bypass,
            enable_v759=True,
            allow_v759_pon_bypass=allow_v759_pon_bypass,
            enable_v760=True,
            allow_v760_pdphy_bypass=allow_v760_pdphy_bypass,
            enable_v761=True,
            allow_v761_wled_bypass=allow_v761_wled_bypass,
            enable_v762=True,
            allow_v762_lpg_bypass=allow_v762_lpg_bypass,
            enable_v763=True,
            allow_v763_qnovo_bypass=allow_v763_qnovo_bypass,
            enable_v764=True,
            allow_v764_misc_bypass=allow_v764_misc_bypass,
            enable_v765=True,
            allow_v765_pmipon_bypass=allow_v765_pmipon_bypass,
            enable_v766=True,
            allow_v766_smbmisc_bypass=allow_v766_smbmisc_bypass,
            enable_v767=True,
            allow_v767_otg_bypass=allow_v767_otg_bypass,
            enable_v768=True,
            allow_v768_pm8005gpio_bypass=allow_v768_pm8005gpio_bypass,
            enable_v769=True,
            allow_v769_adctm_bypass=allow_v769_adctm_bypass,
            enable_v770=True,
            allow_v770_lpglut_bypass=allow_v770_lpglut_bypass,
            enable_v771=True,
            allow_v771_fgmemif_bypass=allow_v771_fgmemif_bypass,
            enable_v772=True,
            allow_v772_fgbattsoc_bypass=allow_v772_fgbattsoc_bypass,
            enable_v773=True,
            allow_v773_fgbattinfo_bypass=allow_v773_fgbattinfo_bypass,
            enable_v774=True,
            allow_v774_pm8005s1_bypass=allow_v774_pm8005s1_bypass,
            enable_v775=True,
            allow_v775_pm8005ta_bypass=allow_v775_pm8005ta_bypass,
            enable_v776=True,
            allow_v776_pmi8998ta_bypass=allow_v776_pmi8998ta_bypass,
            enable_v777=True,
            allow_v777_pm8998ta_bypass=allow_v777_pm8998ta_bypass,
            enable_v778=True,
            allow_v778_pm8998s10_bypass=allow_v778_pm8998s10_bypass,
            allow_v779_pm8998s13_bypass=allow_v779_pm8998s13_bypass,
            allow_v780_pmi8998ibb_bypass=allow_v780_pmi8998ibb_bypass,
            allow_v781_pmi8998lab_bypass=allow_v781_pmi8998lab_bypass,
            round_name="gpu_v778_turbo",
        )
        rounds["gpu_v778_turbo"] = r41
        regressions.extend(f"[gpu_v778_turbo] {msg}" for msg in r41["regressions"])
    elif require_v778_gpu:
        regressions.append("[gpu_v778_turbo] required --v778-gpu-dir not provided")

    if v779_gpu_dir is not None:
        r42 = verify_gpu_turbo_round(
            v779_gpu_dir,
            explicit_token=v779_gpu_token,
            allow_idle_skip_off=allow_idle_skip_off,
            expect_safearea=expect_safearea,
            require_glayout=require_glayout,
            enable_v741=True,
            require_v741_sleep_wake=require_v741_sleep_wake,
            require_v741_hall_event=require_v741_hall_event,
            enable_v742=True,
            allow_v742_tsens_bypass=allow_v742_tsens_bypass,
            min_v742_tsens_zones=min_v742_tsens_zones,
            enable_v743=True,
            allow_v743_cpufreq_bypass=allow_v743_cpufreq_bypass,
            min_v743_cpufreq_clusters=min_v743_cpufreq_clusters,
            enable_v744=True,
            allow_v744_pwrtele_bypass=allow_v744_pwrtele_bypass,
            min_v744_pwrtele_domains=min_v744_pwrtele_domains,
            enable_v745=True,
            allow_v745_pmicrtc_bypass=allow_v745_pmicrtc_bypass,
            min_v745_pmicrtc_domains=min_v745_pmicrtc_domains,
            enable_v746=True,
            allow_v746_vreg_bypass=allow_v746_vreg_bypass,
            min_v746_vreg_domains=min_v746_vreg_domains,
            enable_v747=True,
            allow_v747_pmicgpio_bypass=allow_v747_pmicgpio_bypass,
            min_v747_pmicgpio_domains=min_v747_pmicgpio_domains,
            enable_v748=True,
            allow_v748_vadc_bypass=allow_v748_vadc_bypass,
            min_v748_vadc_domains=min_v748_vadc_domains,
            enable_v749=True,
            allow_v749_tempalarm_bypass=allow_v749_tempalarm_bypass,
            min_v749_tempalarm_domains=min_v749_tempalarm_domains,
            enable_v750=True,
            allow_v750_coincell_bypass=allow_v750_coincell_bypass,
            enable_v751=True,
            allow_v751_revid_bypass=allow_v751_revid_bypass,
            min_v751_revid_domains=min_v751_revid_domains,
            enable_v752=True,
            allow_v752_bcl_bypass=allow_v752_bcl_bypass,
            enable_v753=True,
            allow_v753_typec_bypass=allow_v753_typec_bypass,
            enable_v754=True,
            allow_v754_flash_bypass=allow_v754_flash_bypass,
            enable_v755=True,
            allow_v755_batif_bypass=allow_v755_batif_bypass,
            enable_v756=True,
            allow_v756_dcin_bypass=allow_v756_dcin_bypass,
            enable_v757=True,
            allow_v757_chgr_bypass=allow_v757_chgr_bypass,
            enable_v758=True,
            allow_v758_rradc_bypass=allow_v758_rradc_bypass,
            enable_v759=True,
            allow_v759_pon_bypass=allow_v759_pon_bypass,
            enable_v760=True,
            allow_v760_pdphy_bypass=allow_v760_pdphy_bypass,
            enable_v761=True,
            allow_v761_wled_bypass=allow_v761_wled_bypass,
            enable_v762=True,
            allow_v762_lpg_bypass=allow_v762_lpg_bypass,
            enable_v763=True,
            allow_v763_qnovo_bypass=allow_v763_qnovo_bypass,
            enable_v764=True,
            allow_v764_misc_bypass=allow_v764_misc_bypass,
            enable_v765=True,
            allow_v765_pmipon_bypass=allow_v765_pmipon_bypass,
            enable_v766=True,
            allow_v766_smbmisc_bypass=allow_v766_smbmisc_bypass,
            enable_v767=True,
            allow_v767_otg_bypass=allow_v767_otg_bypass,
            enable_v768=True,
            allow_v768_pm8005gpio_bypass=allow_v768_pm8005gpio_bypass,
            enable_v769=True,
            allow_v769_adctm_bypass=allow_v769_adctm_bypass,
            enable_v770=True,
            allow_v770_lpglut_bypass=allow_v770_lpglut_bypass,
            enable_v771=True,
            allow_v771_fgmemif_bypass=allow_v771_fgmemif_bypass,
            enable_v772=True,
            allow_v772_fgbattsoc_bypass=allow_v772_fgbattsoc_bypass,
            enable_v773=True,
            allow_v773_fgbattinfo_bypass=allow_v773_fgbattinfo_bypass,
            enable_v774=True,
            allow_v774_pm8005s1_bypass=allow_v774_pm8005s1_bypass,
            enable_v775=True,
            allow_v775_pm8005ta_bypass=allow_v775_pm8005ta_bypass,
            enable_v776=True,
            allow_v776_pmi8998ta_bypass=allow_v776_pmi8998ta_bypass,
            enable_v777=True,
            allow_v777_pm8998ta_bypass=allow_v777_pm8998ta_bypass,
            enable_v778=True,
            allow_v778_pm8998s10_bypass=allow_v778_pm8998s10_bypass,
            enable_v779=True,
            allow_v779_pm8998s13_bypass=allow_v779_pm8998s13_bypass,
            allow_v780_pmi8998ibb_bypass=allow_v780_pmi8998ibb_bypass,
            allow_v781_pmi8998lab_bypass=allow_v781_pmi8998lab_bypass,
            round_name="gpu_v779_turbo",
        )
        rounds["gpu_v779_turbo"] = r42
        regressions.extend(f"[gpu_v779_turbo] {msg}" for msg in r42["regressions"])
    elif require_v779_gpu:
        regressions.append("[gpu_v779_turbo] required --v779-gpu-dir not provided")
    if v780_gpu_dir is not None:
        r43 = verify_gpu_turbo_round(
            v780_gpu_dir,
            explicit_token=v780_gpu_token,
            allow_idle_skip_off=allow_idle_skip_off,
            expect_safearea=expect_safearea,
            require_glayout=require_glayout,
            enable_v741=True,
            require_v741_sleep_wake=require_v741_sleep_wake,
            require_v741_hall_event=require_v741_hall_event,
            enable_v742=True,
            allow_v742_tsens_bypass=allow_v742_tsens_bypass,
            min_v742_tsens_zones=min_v742_tsens_zones,
            enable_v743=True,
            allow_v743_cpufreq_bypass=allow_v743_cpufreq_bypass,
            min_v743_cpufreq_clusters=min_v743_cpufreq_clusters,
            enable_v744=True,
            allow_v744_pwrtele_bypass=allow_v744_pwrtele_bypass,
            min_v744_pwrtele_domains=min_v744_pwrtele_domains,
            enable_v745=True,
            allow_v745_pmicrtc_bypass=allow_v745_pmicrtc_bypass,
            min_v745_pmicrtc_domains=min_v745_pmicrtc_domains,
            enable_v746=True,
            allow_v746_vreg_bypass=allow_v746_vreg_bypass,
            min_v746_vreg_domains=min_v746_vreg_domains,
            enable_v747=True,
            allow_v747_pmicgpio_bypass=allow_v747_pmicgpio_bypass,
            min_v747_pmicgpio_domains=min_v747_pmicgpio_domains,
            enable_v748=True,
            allow_v748_vadc_bypass=allow_v748_vadc_bypass,
            min_v748_vadc_domains=min_v748_vadc_domains,
            enable_v749=True,
            allow_v749_tempalarm_bypass=allow_v749_tempalarm_bypass,
            min_v749_tempalarm_domains=min_v749_tempalarm_domains,
            enable_v750=True,
            allow_v750_coincell_bypass=allow_v750_coincell_bypass,
            enable_v751=True,
            allow_v751_revid_bypass=allow_v751_revid_bypass,
            min_v751_revid_domains=min_v751_revid_domains,
            enable_v752=True,
            allow_v752_bcl_bypass=allow_v752_bcl_bypass,
            enable_v753=True,
            allow_v753_typec_bypass=allow_v753_typec_bypass,
            enable_v754=True,
            allow_v754_flash_bypass=allow_v754_flash_bypass,
            enable_v755=True,
            allow_v755_batif_bypass=allow_v755_batif_bypass,
            enable_v756=True,
            allow_v756_dcin_bypass=allow_v756_dcin_bypass,
            enable_v757=True,
            allow_v757_chgr_bypass=allow_v757_chgr_bypass,
            enable_v758=True,
            allow_v758_rradc_bypass=allow_v758_rradc_bypass,
            enable_v759=True,
            allow_v759_pon_bypass=allow_v759_pon_bypass,
            enable_v760=True,
            allow_v760_pdphy_bypass=allow_v760_pdphy_bypass,
            enable_v761=True,
            allow_v761_wled_bypass=allow_v761_wled_bypass,
            enable_v762=True,
            allow_v762_lpg_bypass=allow_v762_lpg_bypass,
            enable_v763=True,
            allow_v763_qnovo_bypass=allow_v763_qnovo_bypass,
            enable_v764=True,
            allow_v764_misc_bypass=allow_v764_misc_bypass,
            enable_v765=True,
            allow_v765_pmipon_bypass=allow_v765_pmipon_bypass,
            enable_v766=True,
            allow_v766_smbmisc_bypass=allow_v766_smbmisc_bypass,
            enable_v767=True,
            allow_v767_otg_bypass=allow_v767_otg_bypass,
            enable_v768=True,
            allow_v768_pm8005gpio_bypass=allow_v768_pm8005gpio_bypass,
            enable_v769=True,
            allow_v769_adctm_bypass=allow_v769_adctm_bypass,
            enable_v770=True,
            allow_v770_lpglut_bypass=allow_v770_lpglut_bypass,
            enable_v771=True,
            allow_v771_fgmemif_bypass=allow_v771_fgmemif_bypass,
            enable_v772=True,
            allow_v772_fgbattsoc_bypass=allow_v772_fgbattsoc_bypass,
            enable_v773=True,
            allow_v773_fgbattinfo_bypass=allow_v773_fgbattinfo_bypass,
            enable_v774=True,
            allow_v774_pm8005s1_bypass=allow_v774_pm8005s1_bypass,
            enable_v775=True,
            allow_v775_pm8005ta_bypass=allow_v775_pm8005ta_bypass,
            enable_v776=True,
            allow_v776_pmi8998ta_bypass=allow_v776_pmi8998ta_bypass,
            enable_v777=True,
            allow_v777_pm8998ta_bypass=allow_v777_pm8998ta_bypass,
            enable_v778=True,
            allow_v778_pm8998s10_bypass=allow_v778_pm8998s10_bypass,
            enable_v779=True,
            allow_v779_pm8998s13_bypass=allow_v779_pm8998s13_bypass,
            enable_v780=True,
            allow_v780_pmi8998ibb_bypass=allow_v780_pmi8998ibb_bypass,
            allow_v781_pmi8998lab_bypass=allow_v781_pmi8998lab_bypass,
            round_name="gpu_v780_turbo",
        )
        rounds["gpu_v780_turbo"] = r43
        regressions.extend(f"[gpu_v780_turbo] {msg}" for msg in r43["regressions"])
    elif require_v780_gpu:
        regressions.append("[gpu_v780_turbo] required --v780-gpu-dir not provided")
    if v781_gpu_dir is not None:
        r44 = verify_gpu_turbo_round(
            v781_gpu_dir,
            explicit_token=v781_gpu_token,
            allow_idle_skip_off=allow_idle_skip_off,
            expect_safearea=expect_safearea,
            require_glayout=require_glayout,
            enable_v741=True,
            require_v741_sleep_wake=require_v741_sleep_wake,
            require_v741_hall_event=require_v741_hall_event,
            enable_v742=True,
            allow_v742_tsens_bypass=allow_v742_tsens_bypass,
            min_v742_tsens_zones=min_v742_tsens_zones,
            enable_v743=True,
            allow_v743_cpufreq_bypass=allow_v743_cpufreq_bypass,
            min_v743_cpufreq_clusters=min_v743_cpufreq_clusters,
            enable_v744=True,
            allow_v744_pwrtele_bypass=allow_v744_pwrtele_bypass,
            min_v744_pwrtele_domains=min_v744_pwrtele_domains,
            enable_v745=True,
            allow_v745_pmicrtc_bypass=allow_v745_pmicrtc_bypass,
            min_v745_pmicrtc_domains=min_v745_pmicrtc_domains,
            enable_v746=True,
            allow_v746_vreg_bypass=allow_v746_vreg_bypass,
            min_v746_vreg_domains=min_v746_vreg_domains,
            enable_v747=True,
            allow_v747_pmicgpio_bypass=allow_v747_pmicgpio_bypass,
            min_v747_pmicgpio_domains=min_v747_pmicgpio_domains,
            enable_v748=True,
            allow_v748_vadc_bypass=allow_v748_vadc_bypass,
            min_v748_vadc_domains=min_v748_vadc_domains,
            enable_v749=True,
            allow_v749_tempalarm_bypass=allow_v749_tempalarm_bypass,
            min_v749_tempalarm_domains=min_v749_tempalarm_domains,
            enable_v750=True,
            allow_v750_coincell_bypass=allow_v750_coincell_bypass,
            enable_v751=True,
            allow_v751_revid_bypass=allow_v751_revid_bypass,
            min_v751_revid_domains=min_v751_revid_domains,
            enable_v752=True,
            allow_v752_bcl_bypass=allow_v752_bcl_bypass,
            enable_v753=True,
            allow_v753_typec_bypass=allow_v753_typec_bypass,
            enable_v754=True,
            allow_v754_flash_bypass=allow_v754_flash_bypass,
            enable_v755=True,
            allow_v755_batif_bypass=allow_v755_batif_bypass,
            enable_v756=True,
            allow_v756_dcin_bypass=allow_v756_dcin_bypass,
            enable_v757=True,
            allow_v757_chgr_bypass=allow_v757_chgr_bypass,
            enable_v758=True,
            allow_v758_rradc_bypass=allow_v758_rradc_bypass,
            enable_v759=True,
            allow_v759_pon_bypass=allow_v759_pon_bypass,
            enable_v760=True,
            allow_v760_pdphy_bypass=allow_v760_pdphy_bypass,
            enable_v761=True,
            allow_v761_wled_bypass=allow_v761_wled_bypass,
            enable_v762=True,
            allow_v762_lpg_bypass=allow_v762_lpg_bypass,
            enable_v763=True,
            allow_v763_qnovo_bypass=allow_v763_qnovo_bypass,
            enable_v764=True,
            allow_v764_misc_bypass=allow_v764_misc_bypass,
            enable_v765=True,
            allow_v765_pmipon_bypass=allow_v765_pmipon_bypass,
            enable_v766=True,
            allow_v766_smbmisc_bypass=allow_v766_smbmisc_bypass,
            enable_v767=True,
            allow_v767_otg_bypass=allow_v767_otg_bypass,
            enable_v768=True,
            allow_v768_pm8005gpio_bypass=allow_v768_pm8005gpio_bypass,
            enable_v769=True,
            allow_v769_adctm_bypass=allow_v769_adctm_bypass,
            enable_v770=True,
            allow_v770_lpglut_bypass=allow_v770_lpglut_bypass,
            enable_v771=True,
            allow_v771_fgmemif_bypass=allow_v771_fgmemif_bypass,
            enable_v772=True,
            allow_v772_fgbattsoc_bypass=allow_v772_fgbattsoc_bypass,
            enable_v773=True,
            allow_v773_fgbattinfo_bypass=allow_v773_fgbattinfo_bypass,
            enable_v774=True,
            allow_v774_pm8005s1_bypass=allow_v774_pm8005s1_bypass,
            enable_v775=True,
            allow_v775_pm8005ta_bypass=allow_v775_pm8005ta_bypass,
            enable_v776=True,
            allow_v776_pmi8998ta_bypass=allow_v776_pmi8998ta_bypass,
            enable_v777=True,
            allow_v777_pm8998ta_bypass=allow_v777_pm8998ta_bypass,
            enable_v778=True,
            allow_v778_pm8998s10_bypass=allow_v778_pm8998s10_bypass,
            enable_v779=True,
            allow_v779_pm8998s13_bypass=allow_v779_pm8998s13_bypass,
            enable_v780=True,
            allow_v780_pmi8998ibb_bypass=allow_v780_pmi8998ibb_bypass,
            enable_v781=True,
            allow_v781_pmi8998lab_bypass=allow_v781_pmi8998lab_bypass,
            round_name="gpu_v781_turbo",
        )
        rounds["gpu_v781_turbo"] = r44
        regressions.extend(f"[gpu_v781_turbo] {msg}" for msg in r44["regressions"])
    elif require_v781_gpu:
        regressions.append("[gpu_v781_turbo] required --v781-gpu-dir not provided")
    if v782_gpu_dir is not None:
        r45 = verify_gpu_turbo_round(
            v782_gpu_dir,
            explicit_token=v782_gpu_token,
            allow_idle_skip_off=allow_idle_skip_off,
            expect_safearea=expect_safearea,
            require_glayout=require_glayout,
            enable_v741=True,
            require_v741_sleep_wake=require_v741_sleep_wake,
            require_v741_hall_event=require_v741_hall_event,
            enable_v742=True,
            allow_v742_tsens_bypass=allow_v742_tsens_bypass,
            min_v742_tsens_zones=min_v742_tsens_zones,
            enable_v743=True,
            allow_v743_cpufreq_bypass=allow_v743_cpufreq_bypass,
            min_v743_cpufreq_clusters=min_v743_cpufreq_clusters,
            enable_v744=True,
            allow_v744_pwrtele_bypass=allow_v744_pwrtele_bypass,
            min_v744_pwrtele_domains=min_v744_pwrtele_domains,
            enable_v745=True,
            allow_v745_pmicrtc_bypass=allow_v745_pmicrtc_bypass,
            min_v745_pmicrtc_domains=min_v745_pmicrtc_domains,
            enable_v746=True,
            allow_v746_vreg_bypass=allow_v746_vreg_bypass,
            min_v746_vreg_domains=min_v746_vreg_domains,
            enable_v747=True,
            allow_v747_pmicgpio_bypass=allow_v747_pmicgpio_bypass,
            min_v747_pmicgpio_domains=min_v747_pmicgpio_domains,
            enable_v748=True,
            allow_v748_vadc_bypass=allow_v748_vadc_bypass,
            min_v748_vadc_domains=min_v748_vadc_domains,
            enable_v749=True,
            allow_v749_tempalarm_bypass=allow_v749_tempalarm_bypass,
            min_v749_tempalarm_domains=min_v749_tempalarm_domains,
            enable_v750=True,
            allow_v750_coincell_bypass=allow_v750_coincell_bypass,
            enable_v751=True,
            allow_v751_revid_bypass=allow_v751_revid_bypass,
            min_v751_revid_domains=min_v751_revid_domains,
            enable_v752=True,
            allow_v752_bcl_bypass=allow_v752_bcl_bypass,
            enable_v753=True,
            allow_v753_typec_bypass=allow_v753_typec_bypass,
            enable_v754=True,
            allow_v754_flash_bypass=allow_v754_flash_bypass,
            enable_v755=True,
            allow_v755_batif_bypass=allow_v755_batif_bypass,
            enable_v756=True,
            allow_v756_dcin_bypass=allow_v756_dcin_bypass,
            enable_v757=True,
            allow_v757_chgr_bypass=allow_v757_chgr_bypass,
            enable_v758=True,
            allow_v758_rradc_bypass=allow_v758_rradc_bypass,
            enable_v759=True,
            allow_v759_pon_bypass=allow_v759_pon_bypass,
            enable_v760=True,
            allow_v760_pdphy_bypass=allow_v760_pdphy_bypass,
            enable_v761=True,
            allow_v761_wled_bypass=allow_v761_wled_bypass,
            enable_v762=True,
            allow_v762_lpg_bypass=allow_v762_lpg_bypass,
            enable_v763=True,
            allow_v763_qnovo_bypass=allow_v763_qnovo_bypass,
            enable_v764=True,
            allow_v764_misc_bypass=allow_v764_misc_bypass,
            enable_v765=True,
            allow_v765_pmipon_bypass=allow_v765_pmipon_bypass,
            enable_v766=True,
            allow_v766_smbmisc_bypass=allow_v766_smbmisc_bypass,
            enable_v767=True,
            allow_v767_otg_bypass=allow_v767_otg_bypass,
            enable_v768=True,
            allow_v768_pm8005gpio_bypass=allow_v768_pm8005gpio_bypass,
            enable_v769=True,
            allow_v769_adctm_bypass=allow_v769_adctm_bypass,
            enable_v770=True,
            allow_v770_lpglut_bypass=allow_v770_lpglut_bypass,
            enable_v771=True,
            allow_v771_fgmemif_bypass=allow_v771_fgmemif_bypass,
            enable_v772=True,
            allow_v772_fgbattsoc_bypass=allow_v772_fgbattsoc_bypass,
            enable_v773=True,
            allow_v773_fgbattinfo_bypass=allow_v773_fgbattinfo_bypass,
            enable_v774=True,
            allow_v774_pm8005s1_bypass=allow_v774_pm8005s1_bypass,
            enable_v775=True,
            allow_v775_pm8005ta_bypass=allow_v775_pm8005ta_bypass,
            enable_v776=True,
            allow_v776_pmi8998ta_bypass=allow_v776_pmi8998ta_bypass,
            enable_v777=True,
            allow_v777_pm8998ta_bypass=allow_v777_pm8998ta_bypass,
            enable_v778=True,
            allow_v778_pm8998s10_bypass=allow_v778_pm8998s10_bypass,
            enable_v779=True,
            allow_v779_pm8998s13_bypass=allow_v779_pm8998s13_bypass,
            enable_v780=True,
            allow_v780_pmi8998ibb_bypass=allow_v780_pmi8998ibb_bypass,
            enable_v781=True,
            allow_v781_pmi8998lab_bypass=allow_v781_pmi8998lab_bypass,
            enable_v782=True,
            allow_v782_pmi8998triled_bypass=allow_v782_pmi8998triled_bypass,
            round_name="gpu_v782_turbo",
        )
        rounds["gpu_v782_turbo"] = r45
        regressions.extend(f"[gpu_v782_turbo] {msg}" for msg in r45["regressions"])
    elif require_v782_gpu:
        regressions.append("[gpu_v782_turbo] required --v782-gpu-dir not provided")
    if v783_gpu_dir is not None:
        r46 = verify_gpu_turbo_round(
            v783_gpu_dir,
            explicit_token=v783_gpu_token,
            allow_idle_skip_off=allow_idle_skip_off,
            expect_safearea=expect_safearea,
            require_glayout=require_glayout,
            enable_v741=True,
            require_v741_sleep_wake=require_v741_sleep_wake,
            require_v741_hall_event=require_v741_hall_event,
            enable_v742=True,
            allow_v742_tsens_bypass=allow_v742_tsens_bypass,
            min_v742_tsens_zones=min_v742_tsens_zones,
            enable_v743=True,
            allow_v743_cpufreq_bypass=allow_v743_cpufreq_bypass,
            min_v743_cpufreq_clusters=min_v743_cpufreq_clusters,
            enable_v744=True,
            allow_v744_pwrtele_bypass=allow_v744_pwrtele_bypass,
            min_v744_pwrtele_domains=min_v744_pwrtele_domains,
            enable_v745=True,
            allow_v745_pmicrtc_bypass=allow_v745_pmicrtc_bypass,
            min_v745_pmicrtc_domains=min_v745_pmicrtc_domains,
            enable_v746=True,
            allow_v746_vreg_bypass=allow_v746_vreg_bypass,
            min_v746_vreg_domains=min_v746_vreg_domains,
            enable_v747=True,
            allow_v747_pmicgpio_bypass=allow_v747_pmicgpio_bypass,
            min_v747_pmicgpio_domains=min_v747_pmicgpio_domains,
            enable_v748=True,
            allow_v748_vadc_bypass=allow_v748_vadc_bypass,
            min_v748_vadc_domains=min_v748_vadc_domains,
            enable_v749=True,
            allow_v749_tempalarm_bypass=allow_v749_tempalarm_bypass,
            min_v749_tempalarm_domains=min_v749_tempalarm_domains,
            enable_v750=True,
            allow_v750_coincell_bypass=allow_v750_coincell_bypass,
            enable_v751=True,
            allow_v751_revid_bypass=allow_v751_revid_bypass,
            min_v751_revid_domains=min_v751_revid_domains,
            enable_v752=True,
            allow_v752_bcl_bypass=allow_v752_bcl_bypass,
            enable_v753=True,
            allow_v753_typec_bypass=allow_v753_typec_bypass,
            enable_v754=True,
            allow_v754_flash_bypass=allow_v754_flash_bypass,
            enable_v755=True,
            allow_v755_batif_bypass=allow_v755_batif_bypass,
            enable_v756=True,
            allow_v756_dcin_bypass=allow_v756_dcin_bypass,
            enable_v757=True,
            allow_v757_chgr_bypass=allow_v757_chgr_bypass,
            enable_v758=True,
            allow_v758_rradc_bypass=allow_v758_rradc_bypass,
            enable_v759=True,
            allow_v759_pon_bypass=allow_v759_pon_bypass,
            enable_v760=True,
            allow_v760_pdphy_bypass=allow_v760_pdphy_bypass,
            enable_v761=True,
            allow_v761_wled_bypass=allow_v761_wled_bypass,
            enable_v762=True,
            allow_v762_lpg_bypass=allow_v762_lpg_bypass,
            enable_v763=True,
            allow_v763_qnovo_bypass=allow_v763_qnovo_bypass,
            enable_v764=True,
            allow_v764_misc_bypass=allow_v764_misc_bypass,
            enable_v765=True,
            allow_v765_pmipon_bypass=allow_v765_pmipon_bypass,
            enable_v766=True,
            allow_v766_smbmisc_bypass=allow_v766_smbmisc_bypass,
            enable_v767=True,
            allow_v767_otg_bypass=allow_v767_otg_bypass,
            enable_v768=True,
            allow_v768_pm8005gpio_bypass=allow_v768_pm8005gpio_bypass,
            enable_v769=True,
            allow_v769_adctm_bypass=allow_v769_adctm_bypass,
            enable_v770=True,
            allow_v770_lpglut_bypass=allow_v770_lpglut_bypass,
            enable_v771=True,
            allow_v771_fgmemif_bypass=allow_v771_fgmemif_bypass,
            enable_v772=True,
            allow_v772_fgbattsoc_bypass=allow_v772_fgbattsoc_bypass,
            enable_v773=True,
            allow_v773_fgbattinfo_bypass=allow_v773_fgbattinfo_bypass,
            enable_v774=True,
            allow_v774_pm8005s1_bypass=allow_v774_pm8005s1_bypass,
            enable_v775=True,
            allow_v775_pm8005ta_bypass=allow_v775_pm8005ta_bypass,
            enable_v776=True,
            allow_v776_pmi8998ta_bypass=allow_v776_pmi8998ta_bypass,
            enable_v777=True,
            allow_v777_pm8998ta_bypass=allow_v777_pm8998ta_bypass,
            enable_v778=True,
            allow_v778_pm8998s10_bypass=allow_v778_pm8998s10_bypass,
            enable_v779=True,
            allow_v779_pm8998s13_bypass=allow_v779_pm8998s13_bypass,
            enable_v780=True,
            allow_v780_pmi8998ibb_bypass=allow_v780_pmi8998ibb_bypass,
            enable_v781=True,
            allow_v781_pmi8998lab_bypass=allow_v781_pmi8998lab_bypass,
            enable_v782=True,
            allow_v782_pmi8998triled_bypass=allow_v782_pmi8998triled_bypass,
            enable_v783=True,
            allow_v783_pmi8998hap_bypass=allow_v783_pmi8998hap_bypass,
        allow_v784_pm8998gpio2_bypass=allow_v784_pm8998gpio2_bypass,
        allow_v785_pm8998gpio7_bypass=allow_v785_pm8998gpio7_bypass,
        allow_v786_pm8998gpio8_bypass=allow_v786_pm8998gpio8_bypass,
        allow_v787_pm8998gpio9_bypass=allow_v787_pm8998gpio9_bypass,
            round_name="gpu_v783_turbo",
        )
        rounds["gpu_v783_turbo"] = r46
        regressions.extend(f"[gpu_v783_turbo] {msg}" for msg in r46["regressions"])
    elif require_v783_gpu:
        regressions.append("[gpu_v783_turbo] required --v783-gpu-dir not provided")
    if v784_gpu_dir is not None:
        r47 = verify_gpu_turbo_round(
            v784_gpu_dir,
            explicit_token=v784_gpu_token,
            allow_idle_skip_off=allow_idle_skip_off,
            expect_safearea=expect_safearea,
            require_glayout=require_glayout,
            enable_v741=True,
            require_v741_sleep_wake=require_v741_sleep_wake,
            require_v741_hall_event=require_v741_hall_event,
            enable_v742=True,
            allow_v742_tsens_bypass=allow_v742_tsens_bypass,
            min_v742_tsens_zones=min_v742_tsens_zones,
            enable_v743=True,
            allow_v743_cpufreq_bypass=allow_v743_cpufreq_bypass,
            min_v743_cpufreq_clusters=min_v743_cpufreq_clusters,
            enable_v744=True,
            allow_v744_pwrtele_bypass=allow_v744_pwrtele_bypass,
            min_v744_pwrtele_domains=min_v744_pwrtele_domains,
            enable_v745=True,
            allow_v745_pmicrtc_bypass=allow_v745_pmicrtc_bypass,
            min_v745_pmicrtc_domains=min_v745_pmicrtc_domains,
            enable_v746=True,
            allow_v746_vreg_bypass=allow_v746_vreg_bypass,
            min_v746_vreg_domains=min_v746_vreg_domains,
            enable_v747=True,
            allow_v747_pmicgpio_bypass=allow_v747_pmicgpio_bypass,
            min_v747_pmicgpio_domains=min_v747_pmicgpio_domains,
            enable_v748=True,
            allow_v748_vadc_bypass=allow_v748_vadc_bypass,
            min_v748_vadc_domains=min_v748_vadc_domains,
            enable_v749=True,
            allow_v749_tempalarm_bypass=allow_v749_tempalarm_bypass,
            min_v749_tempalarm_domains=min_v749_tempalarm_domains,
            enable_v750=True,
            allow_v750_coincell_bypass=allow_v750_coincell_bypass,
            enable_v751=True,
            allow_v751_revid_bypass=allow_v751_revid_bypass,
            min_v751_revid_domains=min_v751_revid_domains,
            enable_v752=True,
            allow_v752_bcl_bypass=allow_v752_bcl_bypass,
            enable_v753=True,
            allow_v753_typec_bypass=allow_v753_typec_bypass,
            enable_v754=True,
            allow_v754_flash_bypass=allow_v754_flash_bypass,
            enable_v755=True,
            allow_v755_batif_bypass=allow_v755_batif_bypass,
            enable_v756=True,
            allow_v756_dcin_bypass=allow_v756_dcin_bypass,
            enable_v757=True,
            allow_v757_chgr_bypass=allow_v757_chgr_bypass,
            enable_v758=True,
            allow_v758_rradc_bypass=allow_v758_rradc_bypass,
            enable_v759=True,
            allow_v759_pon_bypass=allow_v759_pon_bypass,
            enable_v760=True,
            allow_v760_pdphy_bypass=allow_v760_pdphy_bypass,
            enable_v761=True,
            allow_v761_wled_bypass=allow_v761_wled_bypass,
            enable_v762=True,
            allow_v762_lpg_bypass=allow_v762_lpg_bypass,
            enable_v763=True,
            allow_v763_qnovo_bypass=allow_v763_qnovo_bypass,
            enable_v764=True,
            allow_v764_misc_bypass=allow_v764_misc_bypass,
            enable_v765=True,
            allow_v765_pmipon_bypass=allow_v765_pmipon_bypass,
            enable_v766=True,
            allow_v766_smbmisc_bypass=allow_v766_smbmisc_bypass,
            enable_v767=True,
            allow_v767_otg_bypass=allow_v767_otg_bypass,
            enable_v768=True,
            allow_v768_pm8005gpio_bypass=allow_v768_pm8005gpio_bypass,
            enable_v769=True,
            allow_v769_adctm_bypass=allow_v769_adctm_bypass,
            enable_v770=True,
            allow_v770_lpglut_bypass=allow_v770_lpglut_bypass,
            enable_v771=True,
            allow_v771_fgmemif_bypass=allow_v771_fgmemif_bypass,
            enable_v772=True,
            allow_v772_fgbattsoc_bypass=allow_v772_fgbattsoc_bypass,
            enable_v773=True,
            allow_v773_fgbattinfo_bypass=allow_v773_fgbattinfo_bypass,
            enable_v774=True,
            allow_v774_pm8005s1_bypass=allow_v774_pm8005s1_bypass,
            enable_v775=True,
            allow_v775_pm8005ta_bypass=allow_v775_pm8005ta_bypass,
            enable_v776=True,
            allow_v776_pmi8998ta_bypass=allow_v776_pmi8998ta_bypass,
            enable_v777=True,
            allow_v777_pm8998ta_bypass=allow_v777_pm8998ta_bypass,
            enable_v778=True,
            allow_v778_pm8998s10_bypass=allow_v778_pm8998s10_bypass,
            enable_v779=True,
            allow_v779_pm8998s13_bypass=allow_v779_pm8998s13_bypass,
            enable_v780=True,
            allow_v780_pmi8998ibb_bypass=allow_v780_pmi8998ibb_bypass,
            enable_v781=True,
            allow_v781_pmi8998lab_bypass=allow_v781_pmi8998lab_bypass,
            enable_v782=True,
            allow_v782_pmi8998triled_bypass=allow_v782_pmi8998triled_bypass,
            enable_v783=True,
            allow_v783_pmi8998hap_bypass=allow_v783_pmi8998hap_bypass,
            enable_v784=True,
            allow_v784_pm8998gpio2_bypass=allow_v784_pm8998gpio2_bypass,
        allow_v785_pm8998gpio7_bypass=allow_v785_pm8998gpio7_bypass,
        allow_v786_pm8998gpio8_bypass=allow_v786_pm8998gpio8_bypass,
        allow_v787_pm8998gpio9_bypass=allow_v787_pm8998gpio9_bypass,
            round_name="gpu_v784_turbo",
        )
        rounds["gpu_v784_turbo"] = r47
        regressions.extend(f"[gpu_v784_turbo] {msg}" for msg in r47["regressions"])
    elif require_v784_gpu:
        regressions.append("[gpu_v784_turbo] required --v784-gpu-dir not provided")
    if v785_gpu_dir is not None:
        r48 = verify_gpu_turbo_round(
            v785_gpu_dir,
            explicit_token=v785_gpu_token,
            allow_idle_skip_off=allow_idle_skip_off,
            expect_safearea=expect_safearea,
            require_glayout=require_glayout,
            enable_v741=True,
            require_v741_sleep_wake=require_v741_sleep_wake,
            require_v741_hall_event=require_v741_hall_event,
            enable_v742=True,
            allow_v742_tsens_bypass=allow_v742_tsens_bypass,
            min_v742_tsens_zones=min_v742_tsens_zones,
            enable_v743=True,
            allow_v743_cpufreq_bypass=allow_v743_cpufreq_bypass,
            min_v743_cpufreq_clusters=min_v743_cpufreq_clusters,
            enable_v744=True,
            allow_v744_pwrtele_bypass=allow_v744_pwrtele_bypass,
            min_v744_pwrtele_domains=min_v744_pwrtele_domains,
            enable_v745=True,
            allow_v745_pmicrtc_bypass=allow_v745_pmicrtc_bypass,
            min_v745_pmicrtc_domains=min_v745_pmicrtc_domains,
            enable_v746=True,
            allow_v746_vreg_bypass=allow_v746_vreg_bypass,
            min_v746_vreg_domains=min_v746_vreg_domains,
            enable_v747=True,
            allow_v747_pmicgpio_bypass=allow_v747_pmicgpio_bypass,
            min_v747_pmicgpio_domains=min_v747_pmicgpio_domains,
            enable_v748=True,
            allow_v748_vadc_bypass=allow_v748_vadc_bypass,
            min_v748_vadc_domains=min_v748_vadc_domains,
            enable_v749=True,
            allow_v749_tempalarm_bypass=allow_v749_tempalarm_bypass,
            min_v749_tempalarm_domains=min_v749_tempalarm_domains,
            enable_v750=True,
            allow_v750_coincell_bypass=allow_v750_coincell_bypass,
            enable_v751=True,
            allow_v751_revid_bypass=allow_v751_revid_bypass,
            min_v751_revid_domains=min_v751_revid_domains,
            enable_v752=True,
            allow_v752_bcl_bypass=allow_v752_bcl_bypass,
            enable_v753=True,
            allow_v753_typec_bypass=allow_v753_typec_bypass,
            enable_v754=True,
            allow_v754_flash_bypass=allow_v754_flash_bypass,
            enable_v755=True,
            allow_v755_batif_bypass=allow_v755_batif_bypass,
            enable_v756=True,
            allow_v756_dcin_bypass=allow_v756_dcin_bypass,
            enable_v757=True,
            allow_v757_chgr_bypass=allow_v757_chgr_bypass,
            enable_v758=True,
            allow_v758_rradc_bypass=allow_v758_rradc_bypass,
            enable_v759=True,
            allow_v759_pon_bypass=allow_v759_pon_bypass,
            enable_v760=True,
            allow_v760_pdphy_bypass=allow_v760_pdphy_bypass,
            enable_v761=True,
            allow_v761_wled_bypass=allow_v761_wled_bypass,
            enable_v762=True,
            allow_v762_lpg_bypass=allow_v762_lpg_bypass,
            enable_v763=True,
            allow_v763_qnovo_bypass=allow_v763_qnovo_bypass,
            enable_v764=True,
            allow_v764_misc_bypass=allow_v764_misc_bypass,
            enable_v765=True,
            allow_v765_pmipon_bypass=allow_v765_pmipon_bypass,
            enable_v766=True,
            allow_v766_smbmisc_bypass=allow_v766_smbmisc_bypass,
            enable_v767=True,
            allow_v767_otg_bypass=allow_v767_otg_bypass,
            enable_v768=True,
            allow_v768_pm8005gpio_bypass=allow_v768_pm8005gpio_bypass,
            enable_v769=True,
            allow_v769_adctm_bypass=allow_v769_adctm_bypass,
            enable_v770=True,
            allow_v770_lpglut_bypass=allow_v770_lpglut_bypass,
            enable_v771=True,
            allow_v771_fgmemif_bypass=allow_v771_fgmemif_bypass,
            enable_v772=True,
            allow_v772_fgbattsoc_bypass=allow_v772_fgbattsoc_bypass,
            enable_v773=True,
            allow_v773_fgbattinfo_bypass=allow_v773_fgbattinfo_bypass,
            enable_v774=True,
            allow_v774_pm8005s1_bypass=allow_v774_pm8005s1_bypass,
            enable_v775=True,
            allow_v775_pm8005ta_bypass=allow_v775_pm8005ta_bypass,
            enable_v776=True,
            allow_v776_pmi8998ta_bypass=allow_v776_pmi8998ta_bypass,
            enable_v777=True,
            allow_v777_pm8998ta_bypass=allow_v777_pm8998ta_bypass,
            enable_v778=True,
            allow_v778_pm8998s10_bypass=allow_v778_pm8998s10_bypass,
            enable_v779=True,
            allow_v779_pm8998s13_bypass=allow_v779_pm8998s13_bypass,
            enable_v780=True,
            allow_v780_pmi8998ibb_bypass=allow_v780_pmi8998ibb_bypass,
            enable_v781=True,
            allow_v781_pmi8998lab_bypass=allow_v781_pmi8998lab_bypass,
            enable_v782=True,
            allow_v782_pmi8998triled_bypass=allow_v782_pmi8998triled_bypass,
            enable_v783=True,
            allow_v783_pmi8998hap_bypass=allow_v783_pmi8998hap_bypass,
            enable_v784=True,
            allow_v784_pm8998gpio2_bypass=allow_v784_pm8998gpio2_bypass,
            enable_v785=True,
            allow_v785_pm8998gpio7_bypass=allow_v785_pm8998gpio7_bypass,
        allow_v786_pm8998gpio8_bypass=allow_v786_pm8998gpio8_bypass,
        allow_v787_pm8998gpio9_bypass=allow_v787_pm8998gpio9_bypass,
            round_name="gpu_v785_turbo",
        )
        rounds["gpu_v785_turbo"] = r48
        regressions.extend(f"[gpu_v785_turbo] {msg}" for msg in r48["regressions"])
    elif require_v785_gpu:
        regressions.append("[gpu_v785_turbo] required --v785-gpu-dir not provided")
    if v786_gpu_dir is not None:
        r49 = verify_gpu_turbo_round(
            v786_gpu_dir,
            explicit_token=v786_gpu_token,
            allow_idle_skip_off=allow_idle_skip_off,
            expect_safearea=expect_safearea,
            require_glayout=require_glayout,
            enable_v741=True,
            require_v741_sleep_wake=require_v741_sleep_wake,
            require_v741_hall_event=require_v741_hall_event,
            enable_v742=True,
            allow_v742_tsens_bypass=allow_v742_tsens_bypass,
            min_v742_tsens_zones=min_v742_tsens_zones,
            enable_v743=True,
            allow_v743_cpufreq_bypass=allow_v743_cpufreq_bypass,
            min_v743_cpufreq_clusters=min_v743_cpufreq_clusters,
            enable_v744=True,
            allow_v744_pwrtele_bypass=allow_v744_pwrtele_bypass,
            min_v744_pwrtele_domains=min_v744_pwrtele_domains,
            enable_v745=True,
            allow_v745_pmicrtc_bypass=allow_v745_pmicrtc_bypass,
            min_v745_pmicrtc_domains=min_v745_pmicrtc_domains,
            enable_v746=True,
            allow_v746_vreg_bypass=allow_v746_vreg_bypass,
            min_v746_vreg_domains=min_v746_vreg_domains,
            enable_v747=True,
            allow_v747_pmicgpio_bypass=allow_v747_pmicgpio_bypass,
            min_v747_pmicgpio_domains=min_v747_pmicgpio_domains,
            enable_v748=True,
            allow_v748_vadc_bypass=allow_v748_vadc_bypass,
            min_v748_vadc_domains=min_v748_vadc_domains,
            enable_v749=True,
            allow_v749_tempalarm_bypass=allow_v749_tempalarm_bypass,
            min_v749_tempalarm_domains=min_v749_tempalarm_domains,
            enable_v750=True,
            allow_v750_coincell_bypass=allow_v750_coincell_bypass,
            enable_v751=True,
            allow_v751_revid_bypass=allow_v751_revid_bypass,
            min_v751_revid_domains=min_v751_revid_domains,
            enable_v752=True,
            allow_v752_bcl_bypass=allow_v752_bcl_bypass,
            enable_v753=True,
            allow_v753_typec_bypass=allow_v753_typec_bypass,
            enable_v754=True,
            allow_v754_flash_bypass=allow_v754_flash_bypass,
            enable_v755=True,
            allow_v755_batif_bypass=allow_v755_batif_bypass,
            enable_v756=True,
            allow_v756_dcin_bypass=allow_v756_dcin_bypass,
            enable_v757=True,
            allow_v757_chgr_bypass=allow_v757_chgr_bypass,
            enable_v758=True,
            allow_v758_rradc_bypass=allow_v758_rradc_bypass,
            enable_v759=True,
            allow_v759_pon_bypass=allow_v759_pon_bypass,
            enable_v760=True,
            allow_v760_pdphy_bypass=allow_v760_pdphy_bypass,
            enable_v761=True,
            allow_v761_wled_bypass=allow_v761_wled_bypass,
            enable_v762=True,
            allow_v762_lpg_bypass=allow_v762_lpg_bypass,
            enable_v763=True,
            allow_v763_qnovo_bypass=allow_v763_qnovo_bypass,
            enable_v764=True,
            allow_v764_misc_bypass=allow_v764_misc_bypass,
            enable_v765=True,
            allow_v765_pmipon_bypass=allow_v765_pmipon_bypass,
            enable_v766=True,
            allow_v766_smbmisc_bypass=allow_v766_smbmisc_bypass,
            enable_v767=True,
            allow_v767_otg_bypass=allow_v767_otg_bypass,
            enable_v768=True,
            allow_v768_pm8005gpio_bypass=allow_v768_pm8005gpio_bypass,
            enable_v769=True,
            allow_v769_adctm_bypass=allow_v769_adctm_bypass,
            enable_v770=True,
            allow_v770_lpglut_bypass=allow_v770_lpglut_bypass,
            enable_v771=True,
            allow_v771_fgmemif_bypass=allow_v771_fgmemif_bypass,
            enable_v772=True,
            allow_v772_fgbattsoc_bypass=allow_v772_fgbattsoc_bypass,
            enable_v773=True,
            allow_v773_fgbattinfo_bypass=allow_v773_fgbattinfo_bypass,
            enable_v774=True,
            allow_v774_pm8005s1_bypass=allow_v774_pm8005s1_bypass,
            enable_v775=True,
            allow_v775_pm8005ta_bypass=allow_v775_pm8005ta_bypass,
            enable_v776=True,
            allow_v776_pmi8998ta_bypass=allow_v776_pmi8998ta_bypass,
            enable_v777=True,
            allow_v777_pm8998ta_bypass=allow_v777_pm8998ta_bypass,
            enable_v778=True,
            allow_v778_pm8998s10_bypass=allow_v778_pm8998s10_bypass,
            enable_v779=True,
            allow_v779_pm8998s13_bypass=allow_v779_pm8998s13_bypass,
            enable_v780=True,
            allow_v780_pmi8998ibb_bypass=allow_v780_pmi8998ibb_bypass,
            enable_v781=True,
            allow_v781_pmi8998lab_bypass=allow_v781_pmi8998lab_bypass,
            enable_v782=True,
            allow_v782_pmi8998triled_bypass=allow_v782_pmi8998triled_bypass,
            enable_v783=True,
            allow_v783_pmi8998hap_bypass=allow_v783_pmi8998hap_bypass,
            enable_v784=True,
            allow_v784_pm8998gpio2_bypass=allow_v784_pm8998gpio2_bypass,
            enable_v785=True,
            allow_v785_pm8998gpio7_bypass=allow_v785_pm8998gpio7_bypass,
            enable_v786=True,
            allow_v786_pm8998gpio8_bypass=allow_v786_pm8998gpio8_bypass,
        allow_v787_pm8998gpio9_bypass=allow_v787_pm8998gpio9_bypass,
            round_name="gpu_v786_turbo",
        )
        rounds["gpu_v786_turbo"] = r49
        regressions.extend(f"[gpu_v786_turbo] {msg}" for msg in r49["regressions"])
    elif require_v786_gpu:
        regressions.append("[gpu_v786_turbo] required --v786-gpu-dir not provided")
    if v787_gpu_dir is not None:
        r50 = verify_gpu_turbo_round(
            v787_gpu_dir,
            explicit_token=v787_gpu_token,
            allow_idle_skip_off=allow_idle_skip_off,
            expect_safearea=expect_safearea,
            require_glayout=require_glayout,
            enable_v741=True,
            require_v741_sleep_wake=require_v741_sleep_wake,
            require_v741_hall_event=require_v741_hall_event,
            enable_v742=True,
            allow_v742_tsens_bypass=allow_v742_tsens_bypass,
            min_v742_tsens_zones=min_v742_tsens_zones,
            enable_v743=True,
            allow_v743_cpufreq_bypass=allow_v743_cpufreq_bypass,
            min_v743_cpufreq_clusters=min_v743_cpufreq_clusters,
            enable_v744=True,
            allow_v744_pwrtele_bypass=allow_v744_pwrtele_bypass,
            min_v744_pwrtele_domains=min_v744_pwrtele_domains,
            enable_v745=True,
            allow_v745_pmicrtc_bypass=allow_v745_pmicrtc_bypass,
            min_v745_pmicrtc_domains=min_v745_pmicrtc_domains,
            enable_v746=True,
            allow_v746_vreg_bypass=allow_v746_vreg_bypass,
            min_v746_vreg_domains=min_v746_vreg_domains,
            enable_v747=True,
            allow_v747_pmicgpio_bypass=allow_v747_pmicgpio_bypass,
            min_v747_pmicgpio_domains=min_v747_pmicgpio_domains,
            enable_v748=True,
            allow_v748_vadc_bypass=allow_v748_vadc_bypass,
            min_v748_vadc_domains=min_v748_vadc_domains,
            enable_v749=True,
            allow_v749_tempalarm_bypass=allow_v749_tempalarm_bypass,
            min_v749_tempalarm_domains=min_v749_tempalarm_domains,
            enable_v750=True,
            allow_v750_coincell_bypass=allow_v750_coincell_bypass,
            enable_v751=True,
            allow_v751_revid_bypass=allow_v751_revid_bypass,
            min_v751_revid_domains=min_v751_revid_domains,
            enable_v752=True,
            allow_v752_bcl_bypass=allow_v752_bcl_bypass,
            enable_v753=True,
            allow_v753_typec_bypass=allow_v753_typec_bypass,
            enable_v754=True,
            allow_v754_flash_bypass=allow_v754_flash_bypass,
            enable_v755=True,
            allow_v755_batif_bypass=allow_v755_batif_bypass,
            enable_v756=True,
            allow_v756_dcin_bypass=allow_v756_dcin_bypass,
            enable_v757=True,
            allow_v757_chgr_bypass=allow_v757_chgr_bypass,
            enable_v758=True,
            allow_v758_rradc_bypass=allow_v758_rradc_bypass,
            enable_v759=True,
            allow_v759_pon_bypass=allow_v759_pon_bypass,
            enable_v760=True,
            allow_v760_pdphy_bypass=allow_v760_pdphy_bypass,
            enable_v761=True,
            allow_v761_wled_bypass=allow_v761_wled_bypass,
            enable_v762=True,
            allow_v762_lpg_bypass=allow_v762_lpg_bypass,
            enable_v763=True,
            allow_v763_qnovo_bypass=allow_v763_qnovo_bypass,
            enable_v764=True,
            allow_v764_misc_bypass=allow_v764_misc_bypass,
            enable_v765=True,
            allow_v765_pmipon_bypass=allow_v765_pmipon_bypass,
            enable_v766=True,
            allow_v766_smbmisc_bypass=allow_v766_smbmisc_bypass,
            enable_v767=True,
            allow_v767_otg_bypass=allow_v767_otg_bypass,
            enable_v768=True,
            allow_v768_pm8005gpio_bypass=allow_v768_pm8005gpio_bypass,
            enable_v769=True,
            allow_v769_adctm_bypass=allow_v769_adctm_bypass,
            enable_v770=True,
            allow_v770_lpglut_bypass=allow_v770_lpglut_bypass,
            enable_v771=True,
            allow_v771_fgmemif_bypass=allow_v771_fgmemif_bypass,
            enable_v772=True,
            allow_v772_fgbattsoc_bypass=allow_v772_fgbattsoc_bypass,
            enable_v773=True,
            allow_v773_fgbattinfo_bypass=allow_v773_fgbattinfo_bypass,
            enable_v774=True,
            allow_v774_pm8005s1_bypass=allow_v774_pm8005s1_bypass,
            enable_v775=True,
            allow_v775_pm8005ta_bypass=allow_v775_pm8005ta_bypass,
            enable_v776=True,
            allow_v776_pmi8998ta_bypass=allow_v776_pmi8998ta_bypass,
            enable_v777=True,
            allow_v777_pm8998ta_bypass=allow_v777_pm8998ta_bypass,
            enable_v778=True,
            allow_v778_pm8998s10_bypass=allow_v778_pm8998s10_bypass,
            enable_v779=True,
            allow_v779_pm8998s13_bypass=allow_v779_pm8998s13_bypass,
            enable_v780=True,
            allow_v780_pmi8998ibb_bypass=allow_v780_pmi8998ibb_bypass,
            enable_v781=True,
            allow_v781_pmi8998lab_bypass=allow_v781_pmi8998lab_bypass,
            enable_v782=True,
            allow_v782_pmi8998triled_bypass=allow_v782_pmi8998triled_bypass,
            enable_v783=True,
            allow_v783_pmi8998hap_bypass=allow_v783_pmi8998hap_bypass,
            enable_v784=True,
            allow_v784_pm8998gpio2_bypass=allow_v784_pm8998gpio2_bypass,
            enable_v785=True,
            allow_v785_pm8998gpio7_bypass=allow_v785_pm8998gpio7_bypass,
            enable_v786=True,
            allow_v786_pm8998gpio8_bypass=allow_v786_pm8998gpio8_bypass,
            enable_v787=True,
            allow_v787_pm8998gpio9_bypass=allow_v787_pm8998gpio9_bypass,
            round_name="gpu_v787_turbo",
        )
        rounds["gpu_v787_turbo"] = r50
        regressions.extend(f"[gpu_v787_turbo] {msg}" for msg in r50["regressions"])
    elif require_v787_gpu:
        regressions.append("[gpu_v787_turbo] required --v787-gpu-dir not provided")

    if not rounds:
        regressions.append("no round directories provided (specify --ramcpu-dir, --gpu-dir, and/or --selftest-dir)")

    # Cross-round distinct token check (prevent accidentally passing the same boot dir twice).
    seen_tokens: dict[str, str] = {}
    for rname, rdata in rounds.items():
        tok = rdata.get("token")
        if isinstance(tok, str) and TOKEN_RE.fullmatch(tok):
            if tok in seen_tokens:
                regressions.append(
                    f"duplicate boot token {tok} shared across {seen_tokens[tok]} and {rname}"
                )
            else:
                seen_tokens[tok] = rname

    passed = sum(1 for r in rounds.values() if r.get("verdict") == "PASS")
    failed = sum(1 for r in rounds.values() if r.get("verdict") != "PASS")
    verdict = "PASS" if (rounds and failed == 0 and not regressions) else "FAIL"

    return {
        "verifier": "verify_v740_live_suite.py",
        "schema_version": SCHEMA_VERSION,
        "verdict": verdict,
        "summary": {
            "rounds_passed": passed,
            "rounds_failed": failed,
            "rounds_total": len(rounds),
        },
        "rounds": rounds,
        "regressions": regressions,
        "device_operations": 0,
    }


def build_arg_parser() -> argparse.ArgumentParser:
    p = argparse.ArgumentParser(
        description="One-shot offline closed-loop verifier for v740 dual/triple real-silicon runs."
    )
    p.add_argument("--ramcpu-dir", type=Path, help="Round 1 ramcpu-v740-r1 run directory")
    p.add_argument("--gpu-dir", type=Path, help="Round 2 gpu-v740-turbo-r1 run directory")
    p.add_argument("--selftest-dir", type=Path, help="Round 3 ui_selftest.py settings-brightness output directory")
    p.add_argument(
        "--selftest-run-dir",
        type=Path,
        help="Round 3 run_trial directory containing cycle-01/serial.raw.log (if separate from --selftest-dir)",
    )
    p.add_argument("--ramcpu-token", help="Optional 16-hex token for Round 1")
    p.add_argument("--gpu-token", help="Optional 16-hex token for Round 2")
    p.add_argument("--selftest-token", help="Optional 16-hex token for Round 3")
    p.add_argument("--require-ramcpu", action="store_true", help="Fail if --ramcpu-dir is omitted")
    p.add_argument("--require-gpu", action="store_true", help="Fail if --gpu-dir is omitted")
    p.add_argument("--require-selftest", action="store_true", help="Fail if --selftest-dir is omitted")
    p.add_argument(
        "--selftest-modes",
        choices=("v740-periph", "both"),
        default="v740-periph",
        help="v740_periph_verifier modes to run on selftest serial.raw.log (default: v740-periph)",
    )
    p.add_argument(
        "--require-fade-nonzero",
        action="store_true",
        help="Require at least one setProperties line with fade > 0 (still bounded <= 1500 ms)",
    )
    p.add_argument("--allow-idle-skip-off", action="store_true")
    p.add_argument("--expect-safearea", choices=("auto", "on", "off"), default="auto")
    p.add_argument("--require-glayout", action="store_true")
    p.add_argument("--output", type=Path, help="Write full verification report JSON to this path")
    p.add_argument(
        "--evidence-draft",
        type=Path,
        help="Write reproducibility/-ready actual observation draft JSON to this path",
    )
    p.add_argument("--report-id", help="Optional report_id for --evidence-draft")
    p.add_argument("--date", help="Optional YYYY-MM-DD date override for --evidence-draft")
    p.add_argument("--v741-gpu-dir", type=Path, help="Optional Round 4 gpu-v741-turbo run directory")
    p.add_argument("--v741-gpu-token", help="Optional 16-hex token for Round 4 v741 GPU")
    p.add_argument("--require-v741-gpu", action="store_true", help="Fail if --v741-gpu-dir is omitted")
    p.add_argument("--v741", action="store_true", help="Enable v741 F1/F2 checks on all rounds")
    p.add_argument("--require-v741-sleep-wake", action="store_true")
    p.add_argument("--require-v741-hall-event", action="store_true")
    p.add_argument("--v742-gpu-dir", type=Path, help="Optional Round 5 gpu-v742-turbo run directory")
    p.add_argument("--v742-gpu-token", help="Optional 16-hex token for Round 5 v742 GPU")
    p.add_argument("--require-v742-gpu", action="store_true", help="Fail if --v742-gpu-dir is omitted")
    p.add_argument("--v742", action="store_true", help="Enable v742 F1 TSENS (and v741 F1/F2) checks on all rounds")
    p.add_argument("--allow-v742-tsens-bypass", action="store_true")
    p.add_argument("--min-v742-tsens-zones", type=int, default=1)
    p.add_argument("--v743-gpu-dir", type=Path, help="Optional Round 6 gpu-v743-turbo run directory")
    p.add_argument("--v743-gpu-token", help="Optional 16-hex token for Round 6 v743 GPU")
    p.add_argument("--require-v743-gpu", action="store_true", help="Fail if --v743-gpu-dir is omitted")
    p.add_argument(
        "--v743",
        action="store_true",
        help="Enable v743 F1 Kryo 280 CPUFREQ + v742 TSENS + v741 WLED/Hall checks on all rounds",
    )
    p.add_argument("--allow-v743-cpufreq-bypass", action="store_true")
    p.add_argument("--min-v743-cpufreq-clusters", type=int, default=1)
    p.add_argument("--v744-gpu-dir", type=Path, help="Optional Round 7 gpu-v744-turbo run directory")
    p.add_argument("--v744-gpu-token", help="Optional 16-hex token for Round 7 v744 GPU")
    p.add_argument("--require-v744-gpu", action="store_true", help="Fail if --v744-gpu-dir is omitted")
    p.add_argument(
        "--v744",
        action="store_true",
        help="Enable v744 F1 PM8998 PON + PMI8998 SMB2/FG3 PWRTELE + v743..v741 checks on all rounds",
    )
    p.add_argument("--allow-v744-pwrtele-bypass", action="store_true")
    p.add_argument("--min-v744-pwrtele-domains", type=int, default=1)
    p.add_argument("--v745-gpu-dir", type=Path, help="Optional Round 8 gpu-v745-turbo run directory")
    p.add_argument("--v745-gpu-token", help="Optional 16-hex token for Round 8 v745 GPU")
    p.add_argument("--require-v745-gpu", action="store_true", help="Fail if --v745-gpu-dir is omitted")
    p.add_argument(
        "--v745",
        action="store_true",
        help="Enable v745 F1 PM8998 RTC + Alarm + Uptime Drift + v744..v741 checks on all rounds",
    )
    p.add_argument("--allow-v745-pmicrtc-bypass", action="store_true")
    p.add_argument("--min-v745-pmicrtc-domains", type=int, default=1)
    p.add_argument("--v746-gpu-dir", type=Path, help="Optional Round 9 gpu-v746-turbo run directory")
    p.add_argument("--v746-gpu-token", help="Optional 16-hex token for Round 9 v746 GPU")
    p.add_argument("--require-v746-gpu", action="store_true", help="Fail if --v746-gpu-dir is omitted")
    p.add_argument(
        "--v746",
        action="store_true",
        help="Enable v746 F1 PMI8998 IBB/LAB + PM8998 S10/S13 + PM8005 S1 + v745..v741 checks on all rounds",
    )
    p.add_argument("--allow-v746-vreg-bypass", action="store_true")
    p.add_argument("--min-v746-vreg-domains", type=int, default=1)
    p.add_argument("--v747-gpu-dir", type=Path, help="Optional Round 10 gpu-v747-turbo run directory")
    p.add_argument("--v747-gpu-token", help="Optional 16-hex token for Round 10 v747 GPU")
    p.add_argument("--require-v747-gpu", action="store_true", help="Fail if --v747-gpu-dir is omitted")
    p.add_argument(
        "--v747",
        action="store_true",
        help="Enable v747 F1 PM8998 GPIO 5/6/20/21 + PMI8998 GPIO 1/5 + v746..v741 checks on all rounds",
    )
    p.add_argument("--allow-v747-pmicgpio-bypass", action="store_true")
    p.add_argument("--min-v747-pmicgpio-domains", type=int, default=1)
    p.add_argument("--v748-gpu-dir", type=Path, help="Optional Round 11 gpu-v748-turbo run directory")
    p.add_argument("--v748-gpu-token", help="Optional 16-hex token for Round 11 v748 GPU")
    p.add_argument("--require-v748-gpu", action="store_true", help="Fail if --v748-gpu-dir is omitted")
    p.add_argument(
        "--v748",
        action="store_true",
        help="Enable v748 F1 PM8998 VADC/ADC-TM + PMI8998 RRADC + v747..v741 checks on all rounds",
    )
    p.add_argument("--allow-v748-vadc-bypass", action="store_true")
    p.add_argument("--min-v748-vadc-domains", type=int, default=1)
    p.add_argument("--v749-gpu-dir", type=Path, help="Optional Round 12 gpu-v749-turbo run directory")
    p.add_argument("--v749-gpu-token", help="Optional 16-hex token for Round 12 v749 GPU")
    p.add_argument("--require-v749-gpu", action="store_true", help="Fail if --v749-gpu-dir is omitted")
    p.add_argument(
        "--v749",
        action="store_true",
        help="Enable v749 F1 PM8998/PMI8998/PM8005 Temp-Alarm + v748..v741 checks on all rounds",
    )
    p.add_argument("--allow-v749-tempalarm-bypass", action="store_true")
    p.add_argument("--min-v749-tempalarm-domains", type=int, default=1)
    p.add_argument("--v750-gpu-dir", type=Path, help="Optional Round 13 gpu-v750-turbo run directory")
    p.add_argument("--v750-gpu-token", help="Optional 16-hex token for Round 13 v750 GPU")
    p.add_argument("--require-v750-gpu", action="store_true", help="Fail if --v750-gpu-dir is omitted")
    p.add_argument(
        "--v750",
        action="store_true",
        help="Enable v750 F1 PM8998 Coincell + v749..v741 checks on all rounds",
    )
    p.add_argument("--allow-v750-coincell-bypass", action="store_true")
    p.add_argument("--v751-gpu-dir", type=Path, help="Optional Round 14 gpu-v751-turbo run directory")
    p.add_argument("--v751-gpu-token", help="Optional 16-hex token for Round 14 v751 GPU")
    p.add_argument("--require-v751-gpu", action="store_true", help="Fail if --v751-gpu-dir is omitted")
    p.add_argument(
        "--v751",
        action="store_true",
        help="Enable v751 F1 PM8998/PMI8998/PM8005 REVID + v750..v741 checks on all rounds",
    )
    p.add_argument("--allow-v751-revid-bypass", action="store_true")
    p.add_argument("--min-v751-revid-domains", type=int, default=1)
    p.add_argument("--v752-gpu-dir", type=Path, help="Optional Round 15 gpu-v752-turbo run directory")
    p.add_argument("--v752-gpu-token", help="Optional 16-hex token for Round 15 v752 GPU")
    p.add_argument("--require-v752-gpu", action="store_true", help="Fail if --v752-gpu-dir is omitted")
    p.add_argument(
        "--v752",
        action="store_true",
        help="Enable v752 F1 PMI8998 BCL + LMH + v751..v741 checks on all rounds",
    )
    p.add_argument("--allow-v752-bcl-bypass", action="store_true")
    p.add_argument("--v753-gpu-dir", type=Path, help="Optional Round 16 gpu-v753-turbo run directory")
    p.add_argument("--v753-gpu-token", help="Optional 16-hex token for Round 16 v753 GPU")
    p.add_argument("--require-v753-gpu", action="store_true", help="Fail if --v753-gpu-dir is omitted")
    p.add_argument(
        "--v753",
        action="store_true",
        help="Enable v753 F1 PMI8998 SMB2 USBIN / Type-C + v752..v741 checks on all rounds",
    )
    p.add_argument("--allow-v753-typec-bypass", action="store_true")
    p.add_argument("--v754-gpu-dir", type=Path, help="Optional Round 17 gpu-v754-turbo run directory")
    p.add_argument("--v754-gpu-token", help="Optional 16-hex token for Round 17 v754 GPU")
    p.add_argument("--require-v754-gpu", action="store_true", help="Fail if --v754-gpu-dir is omitted")
    p.add_argument(
        "--v754",
        action="store_true",
        help="Enable v754 F1 PMI8998 Camera Flash LED + v753..v741 checks on all rounds",
    )
    p.add_argument("--allow-v754-flash-bypass", action="store_true")
    p.add_argument("--v755-gpu-dir", type=Path, help="Optional Round 18 gpu-v755-turbo run directory")
    p.add_argument("--v755-gpu-token", help="Optional 16-hex token for Round 18 v755 GPU")
    p.add_argument("--require-v755-gpu", action="store_true", help="Fail if --v755-gpu-dir is omitted")
    p.add_argument(
        "--v755",
        action="store_true",
        help="Enable v755 F1 PMI8998 SMB2 Battery-IF + v754..v741 checks on all rounds",
    )
    p.add_argument("--allow-v755-batif-bypass", action="store_true")
    p.add_argument("--v756-gpu-dir", type=Path, help="Optional Round 19 gpu-v756-turbo run directory")
    p.add_argument("--v756-gpu-token", help="Optional 16-hex token for Round 19 v756 GPU")
    p.add_argument("--require-v756-gpu", action="store_true", help="Fail if --v756-gpu-dir is omitted")
    p.add_argument(
        "--v756",
        action="store_true",
        help="Enable v756 F1 PMI8998 SMB2 DCIN+OTG + v755..v741 checks on all rounds",
    )
    p.add_argument("--allow-v756-dcin-bypass", action="store_true")
    p.add_argument("--v757-gpu-dir", type=Path, help="Optional Round 20 gpu-v757-turbo run directory")
    p.add_argument("--v757-gpu-token", help="Optional 16-hex token for Round 20 v757 GPU")
    p.add_argument("--require-v757-gpu", action="store_true", help="Fail if --v757-gpu-dir is omitted")
    p.add_argument(
        "--v757",
        action="store_true",
        help="Enable v757 F1 PMI8998 SMB2 CHGR + v756..v741 checks on all rounds",
    )
    p.add_argument("--allow-v757-chgr-bypass", action="store_true")
    p.add_argument("--v758-gpu-dir", type=Path, help="Optional Round 21 gpu-v758-turbo run directory")
    p.add_argument("--v758-gpu-token", help="Optional 16-hex token for Round 21 v758 GPU")
    p.add_argument("--require-v758-gpu", action="store_true", help="Fail if --v758-gpu-dir is omitted")
    p.add_argument(
        "--v758",
        action="store_true",
        help="Enable v758 F1 PMI8998 RR-ADC + v757..v741 checks on all rounds",
    )
    p.add_argument("--allow-v758-rradc-bypass", action="store_true")
    p.add_argument("--v759-gpu-dir", type=Path, help="Optional Round 22 gpu-v759-turbo run directory")
    p.add_argument("--v759-gpu-token", help="Optional 16-hex token for Round 22 v759 GPU")
    p.add_argument("--require-v759-gpu", action="store_true", help="Fail if --v759-gpu-dir is omitted")
    p.add_argument(
        "--v759",
        action="store_true",
        help="Enable v759 F1 PM8998 PON + v758..v741 checks on all rounds",
    )
    p.add_argument("--allow-v759-pon-bypass", action="store_true")
    p.add_argument("--v760-gpu-dir", type=Path, help="Optional Round 23 gpu-v760-turbo run directory")
    p.add_argument("--v760-gpu-token", help="Optional 16-hex token for Round 23 v760 GPU")
    p.add_argument("--require-v760-gpu", action="store_true", help="Fail if --v760-gpu-dir is omitted")
    p.add_argument(
        "--v760",
        action="store_true",
        help="Enable v760 F1 PMI8998 USB-PD PHY + v759..v741 checks on all rounds",
    )
    p.add_argument("--allow-v760-pdphy-bypass", action="store_true")
    p.add_argument("--v761-gpu-dir", type=Path, help="Optional Round 24 gpu-v761-turbo run directory")
    p.add_argument("--v761-gpu-token", help="Optional 16-hex token for Round 24 v761 GPU")
    p.add_argument("--require-v761-gpu", action="store_true", help="Fail if --v761-gpu-dir is omitted")
    p.add_argument(
        "--v761",
        action="store_true",
        help="Enable v761 F1 PMI8998 WLED4 + v760..v741 checks on all rounds",
    )
    p.add_argument("--allow-v761-wled-bypass", action="store_true")
    p.add_argument("--v762-gpu-dir", type=Path, help="Optional Round 25 gpu-v762-turbo run directory")
    p.add_argument("--v762-gpu-token", help="Optional 16-hex token for Round 25 v762 GPU")
    p.add_argument("--require-v762-gpu", action="store_true", help="Fail if --v762-gpu-dir is omitted")
    p.add_argument(
        "--v762",
        action="store_true",
        help="Enable v762 F1 PMI8998 LPG/PWM + v761..v741 checks on all rounds",
    )
    p.add_argument("--allow-v762-lpg-bypass", action="store_true")
    p.add_argument("--v763-gpu-dir", type=Path, help="Optional Round 26 gpu-v763-turbo run directory")
    p.add_argument("--v763-gpu-token", help="Optional 16-hex token for Round 26 v763 GPU")
    p.add_argument("--require-v763-gpu", action="store_true", help="Fail if --v763-gpu-dir is omitted")
    p.add_argument(
        "--v763",
        action="store_true",
        help="Enable v763 F1 PMI8998 Qnovo pulse engine + v762..v741 checks on all rounds",
    )
    p.add_argument("--v764-gpu-dir", type=Path, help="Optional Round 27 gpu-v764-turbo run directory")
    p.add_argument("--v764-gpu-token", help="Optional 16-hex token for Round 27 v764 GPU")
    p.add_argument("--require-v764-gpu", action="store_true", help="Fail if --v764-gpu-dir is omitted")
    p.add_argument(
        "--v764",
        action="store_true",
        help="Enable v764 F1 PMI8998 MISC peripheral + v763..v741 checks on all rounds",
    )
    p.add_argument("--allow-v763-qnovo-bypass", action="store_true")
    p.add_argument("--v765-gpu-dir", type=Path, help="Optional Round 28 gpu-v765-turbo run directory")
    p.add_argument("--v765-gpu-token", help="Optional 16-hex token for Round 28 v765 GPU")
    p.add_argument("--require-v765-gpu", action="store_true", help="Fail if --v765-gpu-dir is omitted")
    p.add_argument(
        "--v765",
        action="store_true",
        help="Enable v765 F1 PMI8998 Secondary PON peripheral + v764..v741 checks on all rounds",
    )
    p.add_argument("--allow-v764-misc-bypass", action="store_true")
    p.add_argument("--allow-v765-pmipon-bypass", action="store_true")
    p.add_argument("--v766-gpu-dir", type=Path, help="Optional Round 29 gpu-v766-turbo run directory")
    p.add_argument("--v766-gpu-token", help="Optional 16-hex token for Round 29 v766 GPU")
    p.add_argument("--require-v766-gpu", action="store_true", help="Fail if --v766-gpu-dir is omitted")
    p.add_argument(
        "--v766",
        action="store_true",
        help="Enable v766 F1 PMI8998 SMB2 Charger MISC peripheral + v765..v741 checks on all rounds",
    )
    p.add_argument("--allow-v766-smbmisc-bypass", action="store_true")
    p.add_argument("--v767-gpu-dir", type=Path, help="Optional Round 30 gpu-v767-turbo run directory")
    p.add_argument("--v767-gpu-token", help="Optional 16-hex token for Round 30 v767 GPU")
    p.add_argument("--require-v767-gpu", action="store_true", help="Fail if --v767-gpu-dir is omitted")
    p.add_argument(
        "--v767",
        action="store_true",
        help="Enable v767 F1 PMI8998 SMB2 OTG peripheral + v766..v741 checks on all rounds",
    )
    p.add_argument("--allow-v767-otg-bypass", action="store_true")
    p.add_argument("--v768-gpu-dir", type=Path, help="Optional Round 31 gpu-v768-turbo run directory")
    p.add_argument("--v768-gpu-token", help="Optional 16-hex token for Round 31 v768 GPU")
    p.add_argument("--require-v768-gpu", action="store_true", help="Fail if --v768-gpu-dir is omitted")
    p.add_argument(
        "--v768",
        action="store_true",
        help="Enable v768 F1 PM8005 GPIO peripheral + v767..v741 checks on all rounds",
    )
    p.add_argument("--allow-v768-pm8005gpio-bypass", action="store_true")
    p.add_argument("--v769-gpu-dir", type=Path, help="Optional Round 32 gpu-v769-turbo run directory")
    p.add_argument("--v769-gpu-token", help="Optional 16-hex token for Round 32 v769 GPU")
    p.add_argument("--require-v769-gpu", action="store_true", help="Fail if --v769-gpu-dir is omitted")
    p.add_argument(
        "--v769",
        action="store_true",
        help="Enable v769 F1 PM8998 ADC_TM HC peripheral + v768..v741 checks on all rounds",
    )
    p.add_argument("--allow-v769-adctm-bypass", action="store_true")
    p.add_argument("--v770-gpu-dir", type=Path, help="Optional Round 33 gpu-v770-turbo run directory")
    p.add_argument("--v770-gpu-token", help="Optional 16-hex token for Round 33 v770 GPU")
    p.add_argument("--require-v770-gpu", action="store_true", help="Fail if --v770-gpu-dir is omitted")
    p.add_argument(
        "--v770",
        action="store_true",
        help="Enable v770 F1 PMI8998 LPG Shared LUT peripheral + v769..v741 checks on all rounds",
    )
    p.add_argument("--allow-v770-lpglut-bypass", action="store_true")
    p.add_argument("--v771-gpu-dir", type=Path, help="Optional Round 34 gpu-v771-turbo run directory")
    p.add_argument("--v771-gpu-token", help="Optional 16-hex token for Round 34 v771 GPU")
    p.add_argument("--require-v771-gpu", action="store_true", help="Fail if --v771-gpu-dir is omitted")
    p.add_argument(
        "--v771",
        action="store_true",
        help="Enable v771 F1 PMI8998 FG Gen3 MEMIF peripheral + v770..v741 checks on all rounds",
    )
    p.add_argument("--allow-v771-fgmemif-bypass", action="store_true")
    p.add_argument("--v772-gpu-dir", type=Path, help="Optional Round 35 gpu-v772-turbo run directory")
    p.add_argument("--v772-gpu-token", help="Optional 16-hex token for Round 35 v772 GPU")
    p.add_argument("--require-v772-gpu", action="store_true", help="Fail if --v772-gpu-dir is omitted")
    p.add_argument(
        "--v772",
        action="store_true",
        help="Enable v772 F1 PMI8998 FG Gen3 Batt SoC peripheral + v771..v741 checks on all rounds",
    )
    p.add_argument("--allow-v772-fgbattsoc-bypass", action="store_true")
    p.add_argument("--v773-gpu-dir", type=Path, help="Optional Round 36 gpu-v773-turbo run directory")
    p.add_argument("--v773-gpu-token", help="Optional 16-hex token for Round 36 v773 GPU")
    p.add_argument("--require-v773-gpu", action="store_true", help="Fail if --v773-gpu-dir is omitted")
    p.add_argument(
        "--v773",
        action="store_true",
        help="Enable v773 F1 PMI8998 FG Gen3 Batt Info peripheral + v772..v741 checks on all rounds",
    )
    p.add_argument("--allow-v773-fgbattinfo-bypass", action="store_true")
    p.add_argument("--v774-gpu-dir", type=Path, help="Optional Round 37 gpu-v774-turbo run directory")
    p.add_argument("--v774-gpu-token", help="Optional 16-hex token for Round 37 v774 GPU")
    p.add_argument("--require-v774-gpu", action="store_true", help="Fail if --v774-gpu-dir is omitted")
    p.add_argument(
        "--v774",
        action="store_true",
        help="Enable v774 F1 PM8005 S1 regulator@1400 (PPID 0x514) peripheral + v773..v741 checks on all rounds",
    )
    p.add_argument("--allow-v774-pm8005s1-bypass", action="store_true")
    p.add_argument("--v775-gpu-dir", type=Path, help="Optional Round 38 gpu-v775-turbo run directory")
    p.add_argument("--v775-gpu-token", help="Optional 16-hex token for Round 38 v775 GPU")
    p.add_argument("--require-v775-gpu", action="store_true", help="Fail if --v775-gpu-dir is omitted")
    p.add_argument(
        "--v775",
        action="store_true",
        help="Enable v775 F1 PM8005 temp-alarm@2400 (PPID 0x424) peripheral + v774..v741 checks on all rounds",
    )
    p.add_argument("--allow-v775-pm8005ta-bypass", action="store_true")
    p.add_argument("--v776-gpu-dir", type=Path, help="Optional Round 39 gpu-v776-turbo run directory")
    p.add_argument("--v776-gpu-token", help="Optional 16-hex token for Round 39 v776 GPU")
    p.add_argument("--require-v776-gpu", action="store_true", help="Fail if --v776-gpu-dir is omitted")
    p.add_argument(
        "--v776",
        action="store_true",
        help="Enable v776 F1 PMI8998 temp-alarm@2400 (PPID 0x224) peripheral + v775..v741 checks on all rounds",
    )
    p.add_argument("--allow-v776-pmi8998ta-bypass", action="store_true")
    p.add_argument("--v777-gpu-dir", type=Path, help="Optional Round 40 gpu-v777-turbo run directory")
    p.add_argument("--v777-gpu-token", help="Optional 16-hex token for Round 40 v777 GPU")
    p.add_argument("--require-v777-gpu", action="store_true", help="Fail if --v777-gpu-dir is omitted")
    p.add_argument(
        "--v777",
        action="store_true",
        help="Enable v777 F1 PM8998 temp-alarm@2400 (PPID 0x024) peripheral + v776..v741 checks on all rounds",
    )
    p.add_argument("--allow-v777-pm8998ta-bypass", action="store_true")
    p.add_argument("--v778-gpu-dir", type=Path, help="Optional Round 41 gpu-v778-turbo run directory")
    p.add_argument("--v778-gpu-token", help="Optional 16-hex token for Round 41 v778 GPU")
    p.add_argument("--require-v778-gpu", action="store_true", help="Fail if --v778-gpu-dir is omitted")
    p.add_argument(
        "--v778",
        action="store_true",
        help="Enable v778 F1 PM8998 S10 regulator@2f00 (PPID 0x12F) peripheral + v777..v741 checks on all rounds",
    )
    p.add_argument("--allow-v778-pm8998s10-bypass", action="store_true")
    p.add_argument("--v779-gpu-dir", type=Path, help="Optional Round 42 gpu-v779-turbo run directory")
    p.add_argument("--v779-gpu-token", help="Optional 16-hex token for Round 42 v779 GPU")
    p.add_argument("--require-v779-gpu", action="store_true", help="Fail if --v779-gpu-dir is omitted")
    p.add_argument(
        "--v779",
        action="store_true",
        help="Enable v779 F1 PM8998 S13 regulator@3800 (PPID 0x138) peripheral + v778..v741 checks on all rounds",
    )
    p.add_argument("--allow-v779-pm8998s13-bypass", action="store_true")
    p.add_argument("--v780-gpu-dir", type=Path, help="Optional Round 43 gpu-v780-turbo run directory")
    p.add_argument("--v780-gpu-token", help="Optional 16-hex token for Round 43 v780 GPU")
    p.add_argument("--require-v780-gpu", action="store_true", help="Fail if --v780-gpu-dir is omitted")
    p.add_argument(
        "--v780",
        action="store_true",
        help="Enable v780 F1 PMI8998 IBB qcom,ibb@dc00 (PPID 0x3DC) peripheral + v779..v741 checks on all rounds",
    )
    p.add_argument("--allow-v780-pmi8998ibb-bypass", action="store_true")
    p.add_argument("--v781-gpu-dir", type=Path, help="Optional Round 44 gpu-v781-turbo run directory")
    p.add_argument("--v781-gpu-token", help="Optional 16-hex token for Round 44 v781 GPU")
    p.add_argument("--require-v781-gpu", action="store_true", help="Fail if --v781-gpu-dir is omitted")
    p.add_argument(
        "--v781",
        action="store_true",
        help="Enable v781 F1 PMI8998 LAB qcom,lab@de00 (PPID 0x3DE) peripheral + v780..v741 checks on all rounds",
    )
    p.add_argument("--allow-v781-pmi8998lab-bypass", action="store_true")
    p.add_argument("--v782-gpu-dir", type=Path, help="Optional Round 45 gpu-v782-turbo run directory")
    p.add_argument("--v782-gpu-token", help="Optional 16-hex token for Round 45 v782 GPU")
    p.add_argument("--require-v782-gpu", action="store_true", help="Fail if --v782-gpu-dir is omitted")
    p.add_argument(
        "--v782",
        action="store_true",
        help="Enable v782 F1 PMI8998 TRI-LED qcom,leds@d000 (PPID 0x3D0) peripheral + v781..v741 checks on all rounds",
    )
    p.add_argument("--allow-v782-pmi8998triled-bypass", action="store_true")
    p.add_argument("--v783-gpu-dir", type=Path, help="Optional Round 46 gpu-v783-turbo run directory")
    p.add_argument("--v783-gpu-token", help="Optional 16-hex token for Round 46 v783 GPU")
    p.add_argument("--require-v783-gpu", action="store_true", help="Fail if --v783-gpu-dir is omitted")
    p.add_argument(
        "--v783",
        action="store_true",
        help="Enable v783 F1 PMI8998 Haptics qcom,haptic@c000 (PPID 0x3C0) peripheral + v782..v741 checks on all rounds",
    )
    p.add_argument("--allow-v783-pmi8998hap-bypass", action="store_true")
    p.add_argument("--v784-gpu-dir", type=Path, help="Optional Round 47 gpu-v784-turbo run directory")
    p.add_argument("--v784-gpu-token", help="Optional 16-hex token for Round 47 v784 GPU")
    p.add_argument("--require-v784-gpu", action="store_true", help="Fail if --v784-gpu-dir is omitted")
    p.add_argument(
        "--v784",
        action="store_true",
        help="Enable v784 F1 PM8998 GPIO 2 gpio@c100 (PPID 0x0C1) peripheral + v783..v741 checks on all rounds",
    )
    p.add_argument("--allow-v784-pm8998gpio2-bypass", action="store_true")
    p.add_argument("--v785-gpu-dir", type=Path, help="Optional Round 48 gpu-v785-turbo run directory")
    p.add_argument("--v785-gpu-token", help="Optional 16-hex token for Round 48 v785 GPU")
    p.add_argument("--require-v785-gpu", action="store_true", help="Fail if --v785-gpu-dir is omitted")
    p.add_argument(
        "--v785",
        action="store_true",
        help="Enable v785 F1 PM8998 GPIO 7 gpio@c600 (PPID 0x0C6) peripheral + v784..v741 checks on all rounds",
    )
    p.add_argument("--allow-v785-pm8998gpio7-bypass", action="store_true")
    p.add_argument("--v786-gpu-dir", type=Path, help="Optional Round 49 gpu-v786-turbo run directory")
    p.add_argument("--v786-gpu-token", help="Optional 16-hex token for Round 49 v786 GPU")
    p.add_argument("--require-v786-gpu", action="store_true", help="Fail if --v786-gpu-dir is omitted")
    p.add_argument(
        "--v786",
        action="store_true",
        help="Enable v786 F1 PM8998 GPIO 8 gpio@c700 (PPID 0x0C7) peripheral + v785..v741 checks on all rounds",
    )
    p.add_argument("--allow-v786-pm8998gpio8-bypass", action="store_true")
    p.add_argument("--v787-gpu-dir", type=Path, help="Optional Round 50 gpu-v787-turbo run directory")
    p.add_argument("--v787-gpu-token", help="Optional 16-hex token for Round 50 v787 GPU")
    p.add_argument("--require-v787-gpu", action="store_true", help="Fail if --v787-gpu-dir is omitted")
    p.add_argument(
        "--v787",
        action="store_true",
        help="Enable v787 F1 PM8998 GPIO 9 gpio@c800 (PPID 0x0C8) peripheral + v785..v741 checks on all rounds",
    )
    p.add_argument("--allow-v787-pm8998gpio9-bypass", action="store_true")
    return p


def main(argv: list[str] | None = None) -> int:
    args = build_arg_parser().parse_args(argv)
    if (
        args.ramcpu_dir is None
        and args.gpu_dir is None
        and args.selftest_dir is None
        and args.v741_gpu_dir is None
        and args.v742_gpu_dir is None
        and args.v743_gpu_dir is None
        and args.v744_gpu_dir is None
        and args.v745_gpu_dir is None
        and args.v746_gpu_dir is None
        and args.v747_gpu_dir is None
        and args.v748_gpu_dir is None
        and args.v749_gpu_dir is None
        and args.v750_gpu_dir is None
        and args.v751_gpu_dir is None
        and args.v752_gpu_dir is None
        and args.v753_gpu_dir is None
        and args.v754_gpu_dir is None
        and args.v755_gpu_dir is None
        and args.v756_gpu_dir is None
        and args.v757_gpu_dir is None
        and args.v758_gpu_dir is None
        and args.v759_gpu_dir is None
        and args.v760_gpu_dir is None
        and args.v761_gpu_dir is None
        and args.v762_gpu_dir is None
        and args.v763_gpu_dir is None
        and args.v764_gpu_dir is None
        and args.v765_gpu_dir is None
        and args.v766_gpu_dir is None
        and args.v767_gpu_dir is None
        and args.v768_gpu_dir is None
        and args.v769_gpu_dir is None
        and args.v770_gpu_dir is None
        and args.v771_gpu_dir is None
        and args.v772_gpu_dir is None
        and args.v773_gpu_dir is None
        and args.v774_gpu_dir is None
        and args.v775_gpu_dir is None
        and args.v776_gpu_dir is None
        and args.v777_gpu_dir is None
        and args.v778_gpu_dir is None
        and args.v779_gpu_dir is None
        and args.v780_gpu_dir is None
        and args.v781_gpu_dir is None
        and args.v782_gpu_dir is None
        and args.v783_gpu_dir is None
        and args.v784_gpu_dir is None
        and args.v785_gpu_dir is None
        and args.v786_gpu_dir is None
        and args.v787_gpu_dir is None
    ):
        print(
            json.dumps({"verdict": "FAIL", "error": "Provide at least one of --ramcpu-dir, --gpu-dir, --selftest-dir"}),
            file=sys.stderr,
        )
        return 2

    st_modes = ("v740-periph", "ux-turbo") if args.selftest_modes == "both" else ("v740-periph",)
    report = verify_v740_live_suite(
        ramcpu_dir=args.ramcpu_dir,
        gpu_dir=args.gpu_dir,
        selftest_dir=args.selftest_dir,
        selftest_run_dir=args.selftest_run_dir,
        ramcpu_token=args.ramcpu_token,
        gpu_token=args.gpu_token,
        selftest_token=args.selftest_token,
        require_ramcpu=args.require_ramcpu,
        require_gpu=args.require_gpu,
        require_selftest=args.require_selftest,
        selftest_modes=st_modes,
        require_fade_nonzero=args.require_fade_nonzero,
        allow_idle_skip_off=args.allow_idle_skip_off,
        expect_safearea=args.expect_safearea,
        require_glayout=args.require_glayout,
        v741_gpu_dir=args.v741_gpu_dir,
        v741_gpu_token=args.v741_gpu_token,
        require_v741_gpu=args.require_v741_gpu,
        enable_v741=args.v741,
        require_v741_sleep_wake=args.require_v741_sleep_wake,
        require_v741_hall_event=args.require_v741_hall_event,
        v742_gpu_dir=args.v742_gpu_dir,
        v742_gpu_token=args.v742_gpu_token,
        require_v742_gpu=args.require_v742_gpu,
        enable_v742=args.v742,
        allow_v742_tsens_bypass=args.allow_v742_tsens_bypass,
        min_v742_tsens_zones=args.min_v742_tsens_zones,
        v743_gpu_dir=args.v743_gpu_dir,
        v743_gpu_token=args.v743_gpu_token,
        require_v743_gpu=args.require_v743_gpu,
        enable_v743=args.v743,
        allow_v743_cpufreq_bypass=args.allow_v743_cpufreq_bypass,
        min_v743_cpufreq_clusters=args.min_v743_cpufreq_clusters,
        v744_gpu_dir=args.v744_gpu_dir,
        v744_gpu_token=args.v744_gpu_token,
        require_v744_gpu=args.require_v744_gpu,
        enable_v744=args.v744,
        allow_v744_pwrtele_bypass=args.allow_v744_pwrtele_bypass,
        min_v744_pwrtele_domains=args.min_v744_pwrtele_domains,
        v745_gpu_dir=args.v745_gpu_dir,
        v745_gpu_token=args.v745_gpu_token,
        require_v745_gpu=args.require_v745_gpu,
        enable_v745=args.v745,
        allow_v745_pmicrtc_bypass=args.allow_v745_pmicrtc_bypass,
        min_v745_pmicrtc_domains=args.min_v745_pmicrtc_domains,
        v746_gpu_dir=args.v746_gpu_dir,
        v746_gpu_token=args.v746_gpu_token,
        require_v746_gpu=args.require_v746_gpu,
        enable_v746=args.v746,
        allow_v746_vreg_bypass=args.allow_v746_vreg_bypass,
        min_v746_vreg_domains=args.min_v746_vreg_domains,
        v747_gpu_dir=args.v747_gpu_dir,
        v747_gpu_token=args.v747_gpu_token,
        require_v747_gpu=args.require_v747_gpu,
        enable_v747=args.v747,
        allow_v747_pmicgpio_bypass=args.allow_v747_pmicgpio_bypass,
        min_v747_pmicgpio_domains=args.min_v747_pmicgpio_domains,
        v748_gpu_dir=args.v748_gpu_dir,
        v748_gpu_token=args.v748_gpu_token,
        require_v748_gpu=args.require_v748_gpu,
        enable_v748=args.v748,
        allow_v748_vadc_bypass=args.allow_v748_vadc_bypass,
        min_v748_vadc_domains=args.min_v748_vadc_domains,
        v749_gpu_dir=args.v749_gpu_dir,
        v749_gpu_token=args.v749_gpu_token,
        require_v749_gpu=args.require_v749_gpu,
        enable_v749=args.v749,
        allow_v749_tempalarm_bypass=args.allow_v749_tempalarm_bypass,
        min_v749_tempalarm_domains=args.min_v749_tempalarm_domains,
        v750_gpu_dir=args.v750_gpu_dir,
        v750_gpu_token=args.v750_gpu_token,
        require_v750_gpu=args.require_v750_gpu,
        enable_v750=args.v750,
        allow_v750_coincell_bypass=args.allow_v750_coincell_bypass,
        v751_gpu_dir=args.v751_gpu_dir,
        v751_gpu_token=args.v751_gpu_token,
        require_v751_gpu=args.require_v751_gpu,
        enable_v751=args.v751,
        allow_v751_revid_bypass=args.allow_v751_revid_bypass,
        min_v751_revid_domains=args.min_v751_revid_domains,
        v752_gpu_dir=args.v752_gpu_dir,
        v752_gpu_token=args.v752_gpu_token,
        require_v752_gpu=args.require_v752_gpu,
        enable_v752=args.v752,
        allow_v752_bcl_bypass=args.allow_v752_bcl_bypass,
        v753_gpu_dir=args.v753_gpu_dir,
        v753_gpu_token=args.v753_gpu_token,
        require_v753_gpu=args.require_v753_gpu,
        enable_v753=args.v753,
        allow_v753_typec_bypass=args.allow_v753_typec_bypass,
        v754_gpu_dir=args.v754_gpu_dir,
        v754_gpu_token=args.v754_gpu_token,
        require_v754_gpu=args.require_v754_gpu,
        enable_v754=args.v754,
        allow_v754_flash_bypass=args.allow_v754_flash_bypass,
        v755_gpu_dir=args.v755_gpu_dir,
        v755_gpu_token=args.v755_gpu_token,
        require_v755_gpu=args.require_v755_gpu,
        enable_v755=args.v755,
        allow_v755_batif_bypass=args.allow_v755_batif_bypass,
        v756_gpu_dir=args.v756_gpu_dir,
        v756_gpu_token=args.v756_gpu_token,
        require_v756_gpu=args.require_v756_gpu,
        enable_v756=args.v756,
        allow_v756_dcin_bypass=args.allow_v756_dcin_bypass,
        v757_gpu_dir=args.v757_gpu_dir,
        v757_gpu_token=args.v757_gpu_token,
        require_v757_gpu=args.require_v757_gpu,
        enable_v757=args.v757,
        allow_v757_chgr_bypass=args.allow_v757_chgr_bypass,
        v758_gpu_dir=args.v758_gpu_dir,
        v758_gpu_token=args.v758_gpu_token,
        require_v758_gpu=args.require_v758_gpu,
        enable_v758=args.v758,
        allow_v758_rradc_bypass=args.allow_v758_rradc_bypass,
        v759_gpu_dir=args.v759_gpu_dir,
        v759_gpu_token=args.v759_gpu_token,
        require_v759_gpu=args.require_v759_gpu,
        enable_v759=args.v759,
        allow_v759_pon_bypass=args.allow_v759_pon_bypass,
        v760_gpu_dir=args.v760_gpu_dir,
        v760_gpu_token=args.v760_gpu_token,
        require_v760_gpu=args.require_v760_gpu,
        enable_v760=args.v760,
        allow_v760_pdphy_bypass=args.allow_v760_pdphy_bypass,
        v761_gpu_dir=args.v761_gpu_dir,
        v761_gpu_token=args.v761_gpu_token,
        require_v761_gpu=args.require_v761_gpu,
        enable_v761=args.v761,
        allow_v761_wled_bypass=args.allow_v761_wled_bypass,
        v762_gpu_dir=args.v762_gpu_dir,
        v762_gpu_token=args.v762_gpu_token,
        require_v762_gpu=args.require_v762_gpu,
        enable_v762=args.v762,
        allow_v762_lpg_bypass=args.allow_v762_lpg_bypass,
        v763_gpu_dir=args.v763_gpu_dir,
        v763_gpu_token=args.v763_gpu_token,
        require_v763_gpu=args.require_v763_gpu,
        enable_v763=args.v763,
        allow_v763_qnovo_bypass=args.allow_v763_qnovo_bypass,
        v764_gpu_dir=args.v764_gpu_dir,
        v764_gpu_token=args.v764_gpu_token,
        require_v764_gpu=args.require_v764_gpu,
        enable_v764=args.v764,
        allow_v764_misc_bypass=args.allow_v764_misc_bypass,
        v765_gpu_dir=args.v765_gpu_dir,
        v765_gpu_token=args.v765_gpu_token,
        require_v765_gpu=args.require_v765_gpu,
        enable_v765=args.v765,
        allow_v765_pmipon_bypass=args.allow_v765_pmipon_bypass,
        v766_gpu_dir=args.v766_gpu_dir,
        v766_gpu_token=args.v766_gpu_token,
        require_v766_gpu=args.require_v766_gpu,
        enable_v766=args.v766,
        allow_v766_smbmisc_bypass=args.allow_v766_smbmisc_bypass,
        v767_gpu_dir=args.v767_gpu_dir,
        v767_gpu_token=args.v767_gpu_token,
        require_v767_gpu=args.require_v767_gpu,
        enable_v767=args.v767,
        allow_v767_otg_bypass=args.allow_v767_otg_bypass,
        v768_gpu_dir=args.v768_gpu_dir,
        v768_gpu_token=args.v768_gpu_token,
        require_v768_gpu=args.require_v768_gpu,
        enable_v768=args.v768,
        allow_v768_pm8005gpio_bypass=args.allow_v768_pm8005gpio_bypass,
        v769_gpu_dir=args.v769_gpu_dir,
        v769_gpu_token=args.v769_gpu_token,
        require_v769_gpu=args.require_v769_gpu,
        enable_v769=args.v769,
        allow_v769_adctm_bypass=args.allow_v769_adctm_bypass,
        v770_gpu_dir=args.v770_gpu_dir,
        v770_gpu_token=args.v770_gpu_token,
        require_v770_gpu=args.require_v770_gpu,
        enable_v770=args.v770,
        allow_v770_lpglut_bypass=args.allow_v770_lpglut_bypass,
        v771_gpu_dir=args.v771_gpu_dir,
        v771_gpu_token=args.v771_gpu_token,
        require_v771_gpu=args.require_v771_gpu,
        enable_v771=args.v771,
        allow_v771_fgmemif_bypass=args.allow_v771_fgmemif_bypass,
        v772_gpu_dir=args.v772_gpu_dir,
        v772_gpu_token=args.v772_gpu_token,
        require_v772_gpu=args.require_v772_gpu,
        enable_v772=args.v772,
        allow_v772_fgbattsoc_bypass=args.allow_v772_fgbattsoc_bypass,
        v773_gpu_dir=args.v773_gpu_dir,
        v773_gpu_token=args.v773_gpu_token,
        require_v773_gpu=args.require_v773_gpu,
        enable_v773=args.v773,
        allow_v773_fgbattinfo_bypass=args.allow_v773_fgbattinfo_bypass,
        v774_gpu_dir=args.v774_gpu_dir,
        v774_gpu_token=args.v774_gpu_token,
        require_v774_gpu=args.require_v774_gpu,
        enable_v774=args.v774,
        allow_v774_pm8005s1_bypass=args.allow_v774_pm8005s1_bypass,
        v775_gpu_dir=args.v775_gpu_dir,
        v775_gpu_token=args.v775_gpu_token,
        require_v775_gpu=args.require_v775_gpu,
        enable_v775=args.v775,
        allow_v775_pm8005ta_bypass=args.allow_v775_pm8005ta_bypass,
        v776_gpu_dir=args.v776_gpu_dir,
        v776_gpu_token=args.v776_gpu_token,
        require_v776_gpu=args.require_v776_gpu,
        enable_v776=args.v776,
        allow_v776_pmi8998ta_bypass=args.allow_v776_pmi8998ta_bypass,
        v777_gpu_dir=args.v777_gpu_dir,
        v777_gpu_token=args.v777_gpu_token,
        require_v777_gpu=args.require_v777_gpu,
        enable_v777=args.v777,
        allow_v777_pm8998ta_bypass=args.allow_v777_pm8998ta_bypass,
        v778_gpu_dir=args.v778_gpu_dir,
        v778_gpu_token=args.v778_gpu_token,
        require_v778_gpu=args.require_v778_gpu,
        enable_v778=args.v778,
        allow_v778_pm8998s10_bypass=args.allow_v778_pm8998s10_bypass,
        v779_gpu_dir=args.v779_gpu_dir,
        v779_gpu_token=args.v779_gpu_token,
        require_v779_gpu=args.require_v779_gpu,
        enable_v779=args.v779,
        allow_v779_pm8998s13_bypass=args.allow_v779_pm8998s13_bypass,
        v780_gpu_dir=args.v780_gpu_dir,
        v780_gpu_token=args.v780_gpu_token,
        require_v780_gpu=args.require_v780_gpu,
        enable_v780=args.v780,
        allow_v780_pmi8998ibb_bypass=args.allow_v780_pmi8998ibb_bypass,
        v781_gpu_dir=args.v781_gpu_dir,
        v781_gpu_token=args.v781_gpu_token,
        require_v781_gpu=args.require_v781_gpu,
        enable_v781=args.v781,
        allow_v781_pmi8998lab_bypass=args.allow_v781_pmi8998lab_bypass,
        v782_gpu_dir=args.v782_gpu_dir,
        v782_gpu_token=args.v782_gpu_token,
        require_v782_gpu=args.require_v782_gpu,
        enable_v782=args.v782,
        allow_v782_pmi8998triled_bypass=args.allow_v782_pmi8998triled_bypass,
        v783_gpu_dir=args.v783_gpu_dir,
        v783_gpu_token=args.v783_gpu_token,
        require_v783_gpu=args.require_v783_gpu,
        enable_v783=args.v783,
        allow_v783_pmi8998hap_bypass=args.allow_v783_pmi8998hap_bypass,
        v784_gpu_dir=args.v784_gpu_dir,
        v784_gpu_token=args.v784_gpu_token,
        require_v784_gpu=args.require_v784_gpu,
        enable_v784=args.v784,
        allow_v784_pm8998gpio2_bypass=args.allow_v784_pm8998gpio2_bypass,
        v785_gpu_dir=args.v785_gpu_dir,
        v785_gpu_token=args.v785_gpu_token,
        require_v785_gpu=args.require_v785_gpu,
        enable_v785=args.v785,
        allow_v785_pm8998gpio7_bypass=args.allow_v785_pm8998gpio7_bypass,
        v786_gpu_dir=args.v786_gpu_dir,
        v786_gpu_token=args.v786_gpu_token,
        require_v786_gpu=args.require_v786_gpu,
        v787_gpu_dir=args.v787_gpu_dir,
        v787_gpu_token=args.v787_gpu_token,
        require_v787_gpu=args.require_v787_gpu,
        enable_v786=args.v786 or args.v787,
        enable_v787=args.v787,
        allow_v786_pm8998gpio8_bypass=args.allow_v786_pm8998gpio8_bypass,
        allow_v787_pm8998gpio9_bypass=args.allow_v787_pm8998gpio9_bypass,
    )

    encoded = json.dumps(report, ensure_ascii=False, indent=2) + "\n"
    if args.output is not None:
        args.output.parent.mkdir(parents=True, exist_ok=True)
        args.output.write_text(encoded, encoding="utf-8", newline="\n")

    if args.evidence_draft is not None:
        draft = build_reproducibility_draft(report, report_id=args.report_id, date_str=args.date)
        args.evidence_draft.parent.mkdir(parents=True, exist_ok=True)
        args.evidence_draft.write_text(
            json.dumps(draft, ensure_ascii=False, indent=2) + "\n",
            encoding="utf-8",
            newline="\n",
        )

    sys.stdout.write(encoded)
    return 0 if report["verdict"] == "PASS" else 1


if __name__ == "__main__":
    raise SystemExit(main())
