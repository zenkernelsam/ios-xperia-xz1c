#!/usr/bin/env python3
"""Scripted touch (tap/swipe/key) + multi-frame scanout + pixel-diff visual
and serial-telemetry (WLED Stage 3 / Metal M7 SYS) self-test harness for
Sony Xperia XZ1 Compact (lilac / SO-02K).

v5 extends v3/v4 (100% backward compatible) with three built-in scenarios:
- settings-brightness: unlock -> Settings (GLAYOUT rev=4 Page 2 R4C2) ->
  Display & Brightness -> slider drag -> WLED non-zero duty0 change check -> Home return
- springboard-swipe: unlock -> Page 1 -> swipe Page 2 (diff >= 5%) ->
  swipe Page 1 (similarity >= 85%)
- metal-consumer-probe: deterministic trigger of iOS Metal/UI consumers
  (Lock Screen Wallpaper Switcher long-press or built-in app) +
  SWEET METAL M7 SYS telemetry parsing (p=<proc>, sc_g, sr_g, fb)

v6 extends v5 (100% backward compatible) with Stage 4 multi-app Metal smoke:
- stage4-app-smoke: unlock -> home_before -> open Settings (Preferences,
  GLAYOUT rev=4 Page 2 R4C2) -> settings_opened (non-black & diff >= 5%) ->
  Home return -> home_after (similarity >= 85%) + optional M7 SYS telemetry

v7 extends v6 (100% backward compatible) with two hardware acceptance scenarios:
- display-sleep-wake: unlock -> home_before -> Power short press (<=500ms) ->
  observe WLED off + 100ms idle VSync downclock logs -> Power short press wake ->
  after_wake non-black & home_before vs after_wake similarity (>= 85%)
- stage5-multi-app-smoke: unlock -> home_before -> open multiple Stage 5 built-in
  apps (e.g. Calendar + Preferences) -> Home return -> home_after (4 frames <= 4),
  verifying pixel changes, inter-app diff, Home similarity, and 0 crashes

Aligns strictly with tools/device/serial_worker.py (v737) and tools/device/policy.py:
- Never modifies or weakens existing run_trial.py / serial_worker.py gates.
- Enforces hard safety guardrails:
  * device serial == BH905ND69G
  * CDC serial port COM>=10, VID 0x1209 / PID 0x0001
  * max_cycles == 1, expected_pon == "0x06"
  * key 0 (Power) duration <= 500 ms (SWEET_KEY_POWER_MAX_MS)
  * coordinates strictly inside 0<=x<720, 0<=y<1280
  * total scanout captures <= 4 per boot
  * every wire command validated by serial_worker.is_allowed_command()
"""
from __future__ import annotations

import argparse
from dataclasses import dataclass
import hashlib
import json
import os
from pathlib import Path
import re
import time
from typing import Any, Callable, Dict, List, Optional, Tuple

from PIL import Image, ImageDraw

from policy import PID, SERIAL, VID
from serial_worker import is_allowed_command

HARNESS_VERSION = 8
DESKTOP_READY_MARKER = "SWEET GLAYOUT END rev=4"
DEFAULT_GLAYOUT_TIMEOUT_S = 120.0
DEFAULT_POST_GLAYOUT_SETTLE_S = 8.0
DEFAULT_MAX_BACKGROUND_REPORTCRASH_EXEC = 6
FATAL_CRASH_SIGNALS = frozenset({4, 6, 10, 11})
PANEL_W = 720
PANEL_H = 1280
POWER_KEY_MAX_MS = 500
NON_POWER_KEY_MAX_MS = 2000
MAX_SCANOUT_FRAMES = 4
EXPECTED_PON = "0x06"
SELFTEST_DONE_FILENAME = "selftest-done.json"
COM_PORT_RE = re.compile(r"^COM(\d+)$", re.IGNORECASE)
TOKEN_RE = re.compile(r"^[0-9a-f]{16}$")

# Verified 5x4 SpringBoard grid geometry from GLAYOUT rev=4 (720x1280@2x) and
# historical scanout-01-home_before.png (v739 ui-selftest-v4 PASS baseline).
GLAYOUT_REV4_COLS_PX: Tuple[int, int, int, int] = (94, 271, 448, 626)
GLAYOUT_REV4_ROWS_PX: Tuple[int, int, int, int, int] = (170, 356, 542, 727, 914)
GLAYOUT_REV4_APPS: Dict[str, Dict[str, Any]] = {
    # Page 1 (model 178, below 2x2 top widgets)
    "FaceTime": {"bundle_id": "com.apple.facetime", "page": 1, "row": 3, "col": 1, "x": 94, "y": 542},
    "Calendar": {"bundle_id": "com.apple.mobilecal", "page": 1, "row": 3, "col": 2, "x": 271, "y": 542},
    "Photos": {"bundle_id": "com.apple.mobileslideshow", "page": 1, "row": 3, "col": 3, "x": 448, "y": 542},
    "Clock": {"bundle_id": "com.apple.mobiletimer", "page": 1, "row": 4, "col": 3, "x": 448, "y": 727},
    "News": {"bundle_id": "com.apple.news", "page": 1, "row": 4, "col": 4, "x": 626, "y": 727},
    "TV": {"bundle_id": "com.apple.tv", "page": 1, "row": 5, "col": 1, "x": 94, "y": 914},
    "Podcasts": {"bundle_id": "com.apple.podcasts", "page": 1, "row": 5, "col": 2, "x": 271, "y": 914},
    "Maps": {"bundle_id": "com.apple.Maps", "page": 1, "row": 5, "col": 4, "x": 626, "y": 914},
    # Page 2 (model 179, 5x4 full grid, silicon-verified GLAYOUT rev=4 n=170)
    "Weather": {"bundle_id": "com.apple.weather", "page": 2, "row": 1, "col": 1, "x": 94, "y": 170},
    "FindMy": {"bundle_id": "com.apple.findmy", "page": 2, "row": 1, "col": 3, "x": 448, "y": 170},
    "Home": {"bundle_id": "com.apple.Home", "page": 2, "row": 1, "col": 4, "x": 626, "y": 170},
    "MobileStore": {"bundle_id": "com.apple.MobileStore", "page": 2, "row": 2, "col": 2, "x": 271, "y": 356},
    "Fitness": {"bundle_id": "com.apple.Fitness", "page": 2, "row": 2, "col": 3, "x": 448, "y": 356},
    "Bridge": {"bundle_id": "com.apple.Bridge", "page": 2, "row": 2, "col": 4, "x": 626, "y": 356},
    "Translate": {"bundle_id": "com.apple.Translate", "page": 2, "row": 3, "col": 2, "x": 271, "y": 542},
    "Files": {"bundle_id": "com.apple.DocumentsApp", "page": 2, "row": 3, "col": 3, "x": 448, "y": 542},
    "Shortcuts": {"bundle_id": "com.apple.shortcuts", "page": 2, "row": 3, "col": 4, "x": 626, "y": 542},
    "Wallet": {"bundle_id": "com.apple.Passbook", "page": 2, "row": 4, "col": 1, "x": 94, "y": 727},
    "Settings": {"bundle_id": "com.apple.Preferences", "page": 2, "row": 4, "col": 2, "x": 271, "y": 727},
    "Freeform": {"bundle_id": "com.apple.freeform", "page": 2, "row": 5, "col": 1, "x": 94, "y": 914},
    # Dock (silicon-verified GLAYOUT rev=4 n=174 screen=0,553,360,80 @2x -> y=1186)
    "Phone": {"bundle_id": "com.apple.mobilephone", "page": 1, "row": 6, "col": 1, "x": 94, "y": 1186},
}

# Serial telemetry line patterns matching xnu/support/AppleARMBacklight.cpp,
# xnu/support/LilacWledScreenProbe.h, and gpu/metal/MetalGalliumRuntime.h.
_WLED_LINE_RE = re.compile(r"SWEET (?:WLED|BACKLIGHT)\b.*?\bduty0=(\d+)\b")
_KV_INT_RE = re.compile(r"\b(duty0|duty1|brightness|mapped_duty|level|fault|poison|state|enabled)=(\d+)\b")
_RC_HEX_RE = re.compile(r"\brc=(0x[0-9a-fA-F]+)\b")
_METAL_M7_SYS_RE = re.compile(
    r"SWEET METAL M7 SYS\s+"
    r"mode=(?P<mode>\S+)"
    r"(?:\s+p=(?P<proc>\S+))?"
    r"\s+sc_g=(?P<sc_g>\d+)"
    r"\s+sc_fb=(?P<sc_fb>\d+)"
    r"\s+sr_g=(?P<sr_g>\d+)"
    r"\s+sr_fb=(?P<sr_fb>\d+)"
    r"\s+fb=(?P<fb>\S+)"
)
_FB_DISPLAY_POWER_RE = re.compile(r"SWEET FB: display (off|on)\b")
_FB_BL_SYNC_RE = re.compile(
    r"SWEET FB BL SYNC: off=(\d+) rc=(-?\d+) duty=(\d+) "
    r"sleeps=(\d+) wakes=(\d+) faults=(\d+)\b"
)
_VSYNC_DOWNCLOCK_RE = re.compile(
    r"SWEET FB:.*(?:100\s*ms|vsync.*(?:100|10\s*Hz|sleep|idle|slow)|sleep.*vsync|idle.*100\s*ms)",
    re.IGNORECASE,
)
_PANIC_RE = re.compile(r"(?:panic\(cpu\s+\d+|Kernel Panic)", re.IGNORECASE)
_FATAL_SIGNAL_RE = re.compile(
    r"\b(?:SIGSEGV|SIGBUS|SIGABRT|SIGILL|EXC_BAD_ACCESS|EXC_CRASH)\b"
)
_XNU_CRASH_SIG_RE = re.compile(
    r"\bCRASH\s+([A-Za-z0-9._-]+)\[(\d+)\]\s+sig\s+(\d+)\b"
)
_REPORTCRASH_EXEC_RE = re.compile(r"\bexec ReportCrash\b")
_REPORTCRASH_AKS_RE = re.compile(r"SWEET AKS: ReportCrash\b")
_LOOP_ACK_RE = re.compile(r"SWEET LOOP ACK\b")
V741_BL_MIN_DUTY = 16
V741_BL_MAX_CEILING = 2048
STAGE5_GALLIUM_PROCS: Tuple[str, ...] = (
    "AegirPoster", "PosterBoard", "CollectionsPoster", "PaperBoard",
    "SpringBoard", "Preferences", "MobileSafari", "MobileSlideShow", "Camera",
    "MobileSMS", "MobileMail", "MobileCal", "MobileNotes", "MobileTimer",
    "Calculator", "Contacts", "Weather", "Maps", "Files", "Tips", "Reminders",
    "Stocks", "Compass", "VoiceMemos", "Health", "Books", "Music", "AppStore",
)
STAGE6_GALLIUM_PROCS: Tuple[str, ...] = STAGE5_GALLIUM_PROCS + (
    "MobilePhone", "Freeform", "Passbook", "Shortcuts",
)
STAGE7_GALLIUM_PROCS: Tuple[str, ...] = STAGE6_GALLIUM_PROCS + (
    "FaceTime", "News", "TV", "Podcasts", "FindMy", "Home",
    "MobileStore", "Fitness", "Bridge", "Translate", "Measure", "Magnifier",
    "WeatherPoster", "GradientPosterExtension", "PhotosPosterProvider",
    "CalendarWidgetExtension",
)
UI_CORE_PROCS = frozenset(STAGE7_GALLIUM_PROCS) | frozenset({"backboardd"})


class GuardrailError(ValueError):
    """Raised when a playbook or device binding violates XZ1C safety guardrails."""


@dataclass(frozen=True)
class DeviceSafetyBinding:
    serial: str = SERIAL
    com_port: str = "COM12"
    vid: int = VID
    pid: int = PID
    max_cycles: int = 1
    expected_pon: str = EXPECTED_PON


def validate_device_binding(binding: DeviceSafetyBinding) -> None:
    if binding.serial != SERIAL:
        raise GuardrailError(f"Refusing non-target serial {binding.serial!r} (required {SERIAL!r})")
    m = COM_PORT_RE.fullmatch(binding.com_port or "")
    if not m or int(m.group(1)) < 10:
        raise GuardrailError(f"Refusing serial port {binding.com_port!r} (required COM>=10)")
    if binding.vid != VID or binding.pid != PID:
        raise GuardrailError(
            f"Refusing USB VID/PID {binding.vid:#06x}/{binding.pid:#06x} "
            f"(required {VID:#06x}/{PID:#06x})"
        )
    if binding.max_cycles != 1:
        raise GuardrailError(f"Refusing max_cycles={binding.max_cycles} (required 1)")
    if str(binding.expected_pon).lower() != EXPECTED_PON:
        raise GuardrailError(f"Refusing expected_pon={binding.expected_pon!r} (required {EXPECTED_PON!r})")


def _check_xy(x: int, y: int, label: str) -> None:
    if not (isinstance(x, int) and isinstance(y, int)) or isinstance(x, bool) or isinstance(y, bool):
        raise GuardrailError(f"{label} coordinates must be integers: ({x!r}, {y!r})")
    if not (0 <= x < PANEL_W and 0 <= y < PANEL_H):
        raise GuardrailError(f"{label} out of bounds [0..719, 0..1279]: ({x}, {y})")


def step_to_wire_command(step: Dict[str, Any], token: str) -> Optional[str]:
    action = step.get("action")
    if action == "tap":
        x, y = step.get("x"), step.get("y")
        ms = step.get("ms", 60)
        _check_xy(x, y, "tap")
        if not isinstance(ms, int) or isinstance(ms, bool) or not (20 <= ms <= 2000):
            raise GuardrailError(f"tap ms out of range [20..2000]: {ms!r}")
        cmd = f"tap {x} {y} {ms}"
    elif action == "swipe":
        x1, y1 = step.get("x1"), step.get("y1")
        x2, y2 = step.get("x2"), step.get("y2")
        ms = step.get("ms", 432)
        _check_xy(x1, y1, "swipe start")
        _check_xy(x2, y2, "swipe end")
        if not isinstance(ms, int) or isinstance(ms, bool) or not (50 <= ms <= 3000):
            raise GuardrailError(f"swipe ms out of range [50..3000]: {ms!r}")
        cmd = f"swipe {x1} {y1} {x2} {y2} {ms}"
    elif action == "key":
        key_id = step.get("key")
        ms = step.get("ms", 80)
        if not isinstance(key_id, int) or isinstance(key_id, bool) or key_id not in (0, 1, 2, 3):
            raise GuardrailError(f"key id must be 0..3: {key_id!r}")
        max_ms = POWER_KEY_MAX_MS if key_id == 0 else NON_POWER_KEY_MAX_MS
        if not isinstance(ms, int) or isinstance(ms, bool) or not (20 <= ms <= max_ms):
            raise GuardrailError(f"key {key_id} ms={ms!r} violates [20..{max_ms}]")
        cmd = f"key {key_id} {ms}"
    elif action == "scanout":
        cmd = "frame"
    elif action in ("wait_boot_ready", "wait_desktop_ready", "sleep"):
        return None
    else:
        raise GuardrailError(f"Unsupported playbook action: {action!r}")

    if not is_allowed_command(cmd, token):
        raise GuardrailError(f"Wire command rejected by serial_worker policy: {cmd!r}")
    return cmd


def validate_playbook(playbook: Dict[str, Any], token: str, binding: DeviceSafetyBinding) -> None:
    if not TOKEN_RE.fullmatch(token or ""):
        raise GuardrailError(f"Invalid 16-hex boot token: {token!r}")
    validate_device_binding(binding)
    steps = playbook.get("steps")
    if not isinstance(steps, list) or not steps:
        raise GuardrailError("Playbook must contain a non-empty 'steps' list")
    scanout_count = 0
    labels = set()
    for idx, step in enumerate(steps):
        if not isinstance(step, dict):
            raise GuardrailError(f"Step {idx} must be a JSON object")
        action = step.get("action")
        if action == "scanout":
            scanout_count += 1
            lbl = step.get("label") or f"frame_{scanout_count}"
            if lbl in labels:
                raise GuardrailError(f"Duplicate scanout label: {lbl!r}")
            labels.add(lbl)
        elif action == "sleep":
            secs = step.get("seconds", 0)
            if not isinstance(secs, (int, float)) or isinstance(secs, bool) or not (0 <= secs <= 30):
                raise GuardrailError(f"sleep seconds out of range [0..30]: {secs!r}")
        elif action == "wait_desktop_ready":
            t_s = step.get("timeout_s", DEFAULT_GLAYOUT_TIMEOUT_S)
            if not isinstance(t_s, (int, float)) or isinstance(t_s, bool) or not (1.0 <= t_s <= 300.0):
                raise GuardrailError(f"wait_desktop_ready timeout_s out of range [1..300]: {t_s!r}")
            marker = step.get("marker", DESKTOP_READY_MARKER)
            if not isinstance(marker, str) or not marker.strip():
                raise GuardrailError(f"wait_desktop_ready marker must be a non-empty string: {marker!r}")
        step_to_wire_command(step, token)
    if scanout_count > MAX_SCANOUT_FRAMES:
        raise GuardrailError(
            f"Playbook requests {scanout_count} scanouts, exceeding limit {MAX_SCANOUT_FRAMES}"
        )

    comparisons = playbook.get("visual_comparisons")
    if comparisons is not None:
        if not isinstance(comparisons, list):
            raise GuardrailError("'visual_comparisons' must be a list")
        for idx, comp in enumerate(comparisons):
            if not isinstance(comp, dict):
                raise GuardrailError(f"visual_comparisons[{idx}] must be an object")
            kind = comp.get("kind")
            if kind not in ("diff", "similarity"):
                raise GuardrailError(f"visual_comparisons[{idx}] invalid kind: {kind!r}")
            lbl_a, lbl_b = comp.get("a"), comp.get("b")
            if lbl_a not in labels or lbl_b not in labels:
                raise GuardrailError(
                    f"visual_comparisons[{idx}] references unknown scanout label(s): ({lbl_a!r}, {lbl_b!r})"
                )
            min_pct = comp.get("min_pct", 0.0)
            if not isinstance(min_pct, (int, float)) or isinstance(min_pct, bool) or not (0.0 <= min_pct <= 100.0):
                raise GuardrailError(f"visual_comparisons[{idx}] min_pct out of range [0..100]: {min_pct!r}")

    nonblack_checks = playbook.get("nonblack_checks")
    if nonblack_checks is not None:
        if not isinstance(nonblack_checks, list):
            raise GuardrailError("'nonblack_checks' must be a list")
        for idx, nb in enumerate(nonblack_checks):
            if not isinstance(nb, dict):
                raise GuardrailError(f"nonblack_checks[{idx}] must be an object")
            lbl = nb.get("label")
            if lbl not in labels:
                raise GuardrailError(
                    f"nonblack_checks[{idx}] references unknown scanout label: {lbl!r}"
                )
            min_pct = nb.get("min_pct", 5.0)
            if not isinstance(min_pct, (int, float)) or isinstance(min_pct, bool) or not (0.0 <= min_pct <= 100.0):
                raise GuardrailError(f"nonblack_checks[{idx}] min_pct out of range [0..100]: {min_pct!r}")

    log_checks = playbook.get("log_checks")
    if log_checks is not None and not isinstance(log_checks, dict):
        raise GuardrailError("'log_checks' must be a JSON object")


def _unlock_prefix_steps(settle_s: float = 45.0) -> List[Dict[str, Any]]:
    """v4-proven Lock Screen settle + double Home key unlock sequence."""
    steps: List[Dict[str, Any]] = [{"action": "wait_boot_ready", "timeout_s": 120}]
    rem = float(settle_s)
    while rem > 0.0:
        chunk = min(25.0, rem)
        steps.append({"action": "sleep", "seconds": round(chunk, 3)})
        rem = round(rem - chunk, 3)
    steps.extend([
        {"action": "key", "key": 3, "ms": 80, "target": "UnlockLockScreen1"},
        {"action": "sleep", "seconds": 3.0},
        {"action": "key", "key": 3, "ms": 80, "target": "UnlockLockScreen2"},
        {"action": "sleep", "seconds": 4.0},
    ])
    return steps


def _desktop_ready_unlock_steps(
    settle_s: float = 45.0,
    glayout_timeout_s: float = DEFAULT_GLAYOUT_TIMEOUT_S,
    post_glayout_settle_s: float = DEFAULT_POST_GLAYOUT_SETTLE_S,
    marker: str = DESKTOP_READY_MARKER,
) -> List[Dict[str, Any]]:
    """v8.1 desktop-ready unlock prefix: waits for boot settle + SWEET GLAYOUT END rev=4
    + post-layout settle BEFORE issuing double Home-key unlock, guaranteeing home_before
    captures the unlocked Home Screen symmetrically with after_wake."""
    steps: List[Dict[str, Any]] = [{"action": "wait_boot_ready", "timeout_s": 120}]
    rem = float(settle_s)
    while rem > 0.0:
        chunk = min(25.0, rem)
        steps.append({"action": "sleep", "seconds": round(chunk, 3)})
        rem = round(rem - chunk, 3)
    steps.append({
        "action": "wait_desktop_ready",
        "marker": str(marker),
        "timeout_s": round(float(glayout_timeout_s), 3),
    })
    rem_post = float(post_glayout_settle_s)
    while rem_post > 0.0:
        chunk = min(25.0, rem_post)
        steps.append({"action": "sleep", "seconds": round(chunk, 3)})
        rem_post = round(rem_post - chunk, 3)
    steps.extend([
        {"action": "key", "key": 3, "ms": 80, "target": "UnlockLockScreen1"},
        {"action": "sleep", "seconds": 3.0},
        {"action": "key", "key": 3, "ms": 80, "target": "UnlockLockScreen2"},
        {"action": "sleep", "seconds": 4.0},
    ])
    return steps


def default_selftest_playbook(icon_x: int = 271, icon_y: int = 542, icon_name: str = "Calendar") -> Dict[str, Any]:
    return {
        "name": f"springboard_open_{icon_name.lower()}_and_return_home",
        "min_open_diff_pct": 5.0,
        "min_return_similarity_pct": 85.0,
        "channel_threshold": 8,
        "steps": [
            {"action": "wait_boot_ready", "timeout_s": 120},
            {"action": "scanout", "label": "home_before"},
            {"action": "tap", "x": icon_x, "y": icon_y, "ms": 60, "target": icon_name},
            {"action": "sleep", "seconds": 4.0},
            {"action": "scanout", "label": "app_opened"},
            {"action": "key", "key": 3, "ms": 80, "target": "Home"},
            {"action": "sleep", "seconds": 3.0},
            {"action": "scanout", "label": "home_after"},
        ],
    }


def playbook_settings_brightness(
    settings_x: int = 271,
    settings_y: int = 727,
    settings_on_page2: bool = True,
    display_row_x: int = 360,
    display_row_y: int = 560,
    slider_y: int = 640,
    settle_s: float = 45.0,
) -> Dict[str, Any]:
    """Scene A (settings-brightness): Unlock -> home_before -> Settings (GLAYOUT rev=4
    Page 2 R4C2) -> Display & Brightness -> brightness slider drag (WLED Stage 3
    dynamic duty0 writeback) -> settings_brightness -> Home -> home_after (3 frames <= 4)."""
    steps = _unlock_prefix_steps(settle_s=settle_s)
    steps.append({"action": "scanout", "label": "home_before"})
    if settings_on_page2:
        steps.extend([
            {"action": "swipe", "x1": 620, "y1": 640, "x2": 100, "y2": 640, "ms": 400, "target": "SwipeToPage2"},
            {"action": "sleep", "seconds": 2.5},
        ])
    steps.extend([
        {"action": "tap", "x": settings_x, "y": settings_y, "ms": 80, "target": "Settings"},
        {"action": "sleep", "seconds": 4.5},
        {"action": "swipe", "x1": 360, "y1": 900, "x2": 360, "y2": 360, "ms": 450, "target": "ScrollSettingsList"},
        {"action": "sleep", "seconds": 2.0},
        {"action": "tap", "x": display_row_x, "y": display_row_y, "ms": 80, "target": "DisplayAndBrightness"},
        {"action": "sleep", "seconds": 2.5},
        # Bidirectional slider drag guarantees a non-zero duty0 transition regardless of initial brightness.
        {"action": "swipe", "x1": 360, "y1": slider_y, "x2": 560, "y2": slider_y, "ms": 450, "target": "BrightnessSliderUp"},
        {"action": "sleep", "seconds": 1.5},
        {"action": "swipe", "x1": 560, "y1": slider_y, "x2": 200, "y2": slider_y, "ms": 450, "target": "BrightnessSliderDown"},
        {"action": "sleep", "seconds": 2.0},
        {"action": "scanout", "label": "settings_brightness"},
        {"action": "key", "key": 3, "ms": 80, "target": "HomeFromSettings"},
        {"action": "sleep", "seconds": 2.5},
    ])
    if settings_on_page2:
        steps.extend([
            {"action": "key", "key": 3, "ms": 80, "target": "HomeToPage1"},
            {"action": "sleep", "seconds": 3.5},
        ])
    else:
        steps.append({"action": "sleep", "seconds": 1.5})
    steps.append({"action": "scanout", "label": "home_after"})
    return {
        "name": "v5_settings_brightness_wled_stage3",
        "scenario": "settings-brightness",
        "channel_threshold": 8,
        "visual_comparisons": [
            {
                "name": "home_before_vs_settings_brightness",
                "kind": "diff",
                "a": "home_before",
                "b": "settings_brightness",
                "min_pct": 5.0,
            },
            {
                "name": "home_before_vs_home_after",
                "kind": "similarity",
                "a": "home_before",
                "b": "home_after",
                "min_pct": 85.0,
            },
        ],
        "log_checks": {
            "wled_duty0_change": True,
            "wled_zero_fault": True,
        },
        "steps": steps,
    }


def playbook_springboard_swipe(
    swipe_y: int = 640,
    left_x: int = 100,
    right_x: int = 620,
    swipe_ms: int = 400,
    settle_s: float = 45.0,
) -> Dict[str, Any]:
    """Scene B (springboard-swipe): Unlock -> page1 -> swipe left to Page 2 ->
    page2 (diff >= 5%) -> swipe right to Page 1 -> page1_after (similarity >= 85%)."""
    steps = _unlock_prefix_steps(settle_s=settle_s)
    steps.extend([
        {"action": "scanout", "label": "page1"},
        {"action": "swipe", "x1": right_x, "y1": swipe_y, "x2": left_x, "y2": swipe_y, "ms": swipe_ms, "target": "SwipePage1ToPage2"},
        {"action": "sleep", "seconds": 3.0},
        {"action": "scanout", "label": "page2"},
        {"action": "swipe", "x1": left_x, "y1": swipe_y, "x2": right_x, "y2": swipe_y, "ms": swipe_ms, "target": "SwipePage2ToPage1"},
        {"action": "sleep", "seconds": 3.0},
        {"action": "scanout", "label": "page1_after"},
    ])
    return {
        "name": "v5_springboard_swipe_page1_page2_roundtrip",
        "scenario": "springboard-swipe",
        "channel_threshold": 8,
        "visual_comparisons": [
            {
                "name": "page1_vs_page2",
                "kind": "diff",
                "a": "page1",
                "b": "page2",
                "min_pct": 5.0,
            },
            {
                "name": "page1_vs_page1_after",
                "kind": "similarity",
                "a": "page1",
                "b": "page1_after",
                "min_pct": 85.0,
            },
        ],
        "steps": steps,
    }


def playbook_metal_consumer_probe(
    probe_mode: str = "lockscreen-poster",
    app_x: int = 626,
    app_y: int = 914,
    app_name: str = "Maps",
    settle_s: float = 45.0,
    require_m7_sys_lines: bool = True,
    require_gallium_activity: bool = False,
    max_fallback_total: Optional[int] = None,
) -> Dict[str, Any]:
    """Scene C (metal-consumer-probe): Deterministically trigger built-in iOS Metal/UI
    consumers for /dev/sglram/gallium.cfg runs and parse SWEET METAL M7 SYS telemetry
    (p=<proc>, sc_g, sr_g, fb). Strictly <= 3 scanout frames, 0 Power keys, max_cycles=1."""
    if probe_mode not in ("lockscreen-poster", "builtin-app"):
        raise GuardrailError(f"Unsupported metal-consumer-probe mode: {probe_mode!r}")

    if probe_mode == "lockscreen-poster":
        steps: List[Dict[str, Any]] = [{"action": "wait_boot_ready", "timeout_s": 120}]
        rem = float(settle_s)
        while rem > 0.0:
            chunk = min(25.0, rem)
            steps.append({"action": "sleep", "seconds": round(chunk, 3)})
            rem = round(rem - chunk, 3)
        steps.extend([
            {"action": "scanout", "label": "lockscreen_before"},
            # Long-press Lock Screen wallpaper to invoke iOS 16 PosterBoard / Wallpaper Switcher.
            {"action": "tap", "x": 360, "y": 640, "ms": 1200, "target": "LockScreenWallpaperLongPress"},
            {"action": "sleep", "seconds": 4.0},
            {"action": "swipe", "x1": 560, "y1": 640, "x2": 160, "y2": 640, "ms": 420, "target": "WallpaperGallerySwipe"},
            {"action": "sleep", "seconds": 3.0},
            {"action": "scanout", "label": "metal_consumer_active"},
            {"action": "key", "key": 3, "ms": 80, "target": "ExitWallpaperSwitcher"},
            {"action": "sleep", "seconds": 3.0},
            {"action": "key", "key": 3, "ms": 80, "target": "UnlockToHome"},
            {"action": "sleep", "seconds": 4.0},
            {"action": "scanout", "label": "home_after"},
        ])
        comparisons = [
            {
                "name": "lockscreen_before_vs_metal_consumer_active",
                "kind": "diff",
                "a": "lockscreen_before",
                "b": "metal_consumer_active",
                "min_pct": 5.0,
            },
        ]
    else:
        steps = _unlock_prefix_steps(settle_s=settle_s)
        steps.extend([
            {"action": "scanout", "label": "home_before"},
            {"action": "tap", "x": app_x, "y": app_y, "ms": 80, "target": app_name},
            {"action": "sleep", "seconds": 6.0},
            {"action": "swipe", "x1": 360, "y1": 760, "x2": 360, "y2": 420, "ms": 400, "target": f"{app_name}Interact"},
            {"action": "sleep", "seconds": 3.0},
            {"action": "scanout", "label": "metal_consumer_active"},
            {"action": "key", "key": 3, "ms": 80, "target": "Home"},
            {"action": "sleep", "seconds": 4.0},
            {"action": "scanout", "label": "home_after"},
        ])
        comparisons = [
            {
                "name": "home_before_vs_metal_consumer_active",
                "kind": "diff",
                "a": "home_before",
                "b": "metal_consumer_active",
                "min_pct": 5.0,
            },
            {
                "name": "home_before_vs_home_after",
                "kind": "similarity",
                "a": "home_before",
                "b": "home_after",
                "min_pct": 85.0,
            },
        ]

    return {
        "name": f"v5_metal_consumer_probe_{probe_mode.replace('-', '_')}",
        "scenario": "metal-consumer-probe",
        "probe_mode": probe_mode,
        "channel_threshold": 8,
        "visual_comparisons": comparisons,
        "log_checks": {
            "metal_m7_sys": True,
            "require_metal_m7_sys_lines": bool(require_m7_sys_lines),
            "require_metal_gallium_activity": bool(require_gallium_activity),
            "max_metal_fallback_total": max_fallback_total,
        },
        "steps": steps,
    }


def playbook_stage4_app_smoke(
    settings_x: int = 271,
    settings_y: int = 727,
    settings_on_page2: bool = True,
    settle_s: float = 45.0,
    glayout_timeout_s: float = DEFAULT_GLAYOUT_TIMEOUT_S,
    post_glayout_settle_s: float = DEFAULT_POST_GLAYOUT_SETTLE_S,
    min_open_diff_pct: float = 5.0,
    min_return_similarity_pct: float = 85.0,
    min_nonblack_pct: float = 5.0,
    require_m7_sys_lines: bool = False,
    require_gallium_activity: bool = False,
    max_fallback_total: Optional[int] = None,
) -> Dict[str, Any]:
    """Scene D (stage4-app-smoke): Unlock -> wait SWEET GLAYOUT END rev=4 + settle ->
    home_before -> open Settings (Preferences, GLAYOUT rev=4 Page 2 R4C2) ->
    settings_opened -> Home return -> home_after. Strictly 3 scanout frames <= 4."""
    steps = _desktop_ready_unlock_steps(
        settle_s=settle_s,
        glayout_timeout_s=glayout_timeout_s,
        post_glayout_settle_s=post_glayout_settle_s,
    )
    steps.append({"action": "scanout", "label": "home_before"})
    if settings_on_page2:
        steps.extend([
            {"action": "swipe", "x1": 620, "y1": 640, "x2": 100, "y2": 640, "ms": 400, "target": "SwipeToPage2"},
            {"action": "sleep", "seconds": 2.5},
        ])
    steps.extend([
        {"action": "tap", "x": settings_x, "y": settings_y, "ms": 80, "target": "Preferences"},
        {"action": "sleep", "seconds": 5.0},
        {"action": "scanout", "label": "settings_opened"},
        {"action": "key", "key": 3, "ms": 80, "target": "HomeFromPreferences"},
        {"action": "sleep", "seconds": 2.5},
    ])
    if settings_on_page2:
        steps.extend([
            {"action": "key", "key": 3, "ms": 80, "target": "HomeToPage1"},
            {"action": "sleep", "seconds": 3.5},
        ])
    else:
        steps.append({"action": "sleep", "seconds": 1.5})
    steps.append({"action": "scanout", "label": "home_after"})
    return {
        "name": "v6_stage4_app_smoke_preferences",
        "scenario": "stage4-app-smoke",
        "target_process": "Preferences",
        "channel_threshold": 8,
        "visual_comparisons": [
            {
                "name": "home_before_vs_settings_opened",
                "kind": "diff",
                "a": "home_before",
                "b": "settings_opened",
                "min_pct": float(min_open_diff_pct),
            },
            {
                "name": "home_before_vs_home_after",
                "kind": "similarity",
                "a": "home_before",
                "b": "home_after",
                "min_pct": float(min_return_similarity_pct),
            },
        ],
        "nonblack_checks": [
            {
                "label": "settings_opened",
                "min_pct": float(min_nonblack_pct),
            },
        ],
        "log_checks": {
            "metal_m7_sys": True,
            "require_metal_m7_sys_lines": bool(require_m7_sys_lines),
            "require_metal_gallium_activity": bool(require_gallium_activity),
            "max_metal_fallback_total": max_fallback_total,
        },
        "steps": steps,
    }



def playbook_display_sleep_wake(
    power_key_ms: int = 80,
    sleep_observe_s: float = 6.0,
    wake_settle_s: float = 3.0,
    unlock_after_wake: bool = True,
    settle_s: float = 45.0,
    glayout_timeout_s: float = DEFAULT_GLAYOUT_TIMEOUT_S,
    post_glayout_settle_s: float = DEFAULT_POST_GLAYOUT_SETTLE_S,
    min_wake_similarity_pct: float = 85.0,
    min_nonblack_pct: float = 5.0,
    require_display_off_on: bool = True,
    require_wled_bl_sync: bool = True,
    require_vsync_downclock: bool = False,
    require_zero_crash: bool = True,
    max_reportcrash_exec: int = DEFAULT_MAX_BACKGROUND_REPORTCRASH_EXEC,
    max_reportcrash_aks: int = 0,
) -> Dict[str, Any]:
    """Scene E (display-sleep-wake): Verifies v741/v742/v743 F1 Display Sleep/Wake WLED+FB
    coordinated sync and 100ms idle VSync downclocking.

    Flow: Unlock -> wait SWEET GLAYOUT END rev=4 + post-layout settle -> home_before ->
    short Power key (<=500ms) sleep -> observe WLED off & idle VSync downclock logs ->
    short Power key wake -> optional Home unlock -> after_wake non-black check &
    home_before vs after_wake similarity (>= 85%).
    Strictly 2 scanouts <= 4; compatible with --hold-for-selftest & selftest-done.json.
    """
    if not isinstance(power_key_ms, int) or isinstance(power_key_ms, bool) or not (20 <= power_key_ms <= POWER_KEY_MAX_MS):
        raise GuardrailError(f"display-sleep-wake power_key_ms={power_key_ms!r} violates [20..{POWER_KEY_MAX_MS}]")
    if not isinstance(sleep_observe_s, (int, float)) or isinstance(sleep_observe_s, bool) or not (1.0 <= sleep_observe_s <= 30.0):
        raise GuardrailError(f"display-sleep-wake sleep_observe_s={sleep_observe_s!r} violates [1..30]")
    if not isinstance(wake_settle_s, (int, float)) or isinstance(wake_settle_s, bool) or not (1.0 <= wake_settle_s <= 30.0):
        raise GuardrailError(f"display-sleep-wake wake_settle_s={wake_settle_s!r} violates [1..30]")

    steps = _desktop_ready_unlock_steps(
        settle_s=settle_s,
        glayout_timeout_s=glayout_timeout_s,
        post_glayout_settle_s=post_glayout_settle_s,
    )
    steps.extend([
        {"action": "scanout", "label": "home_before"},
        {"action": "key", "key": 0, "ms": int(power_key_ms), "target": "PowerKeySleep"},
        {"action": "sleep", "seconds": round(float(sleep_observe_s), 3)},
        {"action": "key", "key": 0, "ms": int(power_key_ms), "target": "PowerKeyWake"},
        {"action": "sleep", "seconds": round(float(wake_settle_s), 3)},
    ])
    if unlock_after_wake:
        steps.extend([
            {"action": "key", "key": 3, "ms": 80, "target": "UnlockAfterWake1"},
            {"action": "sleep", "seconds": 2.0},
            {"action": "key", "key": 3, "ms": 80, "target": "UnlockAfterWake2"},
            {"action": "sleep", "seconds": 3.0},
        ])
    steps.append({"action": "scanout", "label": "after_wake"})

    return {
        "name": "v7_display_sleep_wake_wled_vsync",
        "scenario": "display-sleep-wake",
        "channel_threshold": 8,
        "visual_comparisons": [
            {
                "name": "home_before_vs_after_wake",
                "kind": "similarity",
                "a": "home_before",
                "b": "after_wake",
                "min_pct": float(min_wake_similarity_pct),
            },
        ],
        "nonblack_checks": [
            {"label": "home_before", "min_pct": float(min_nonblack_pct)},
            {"label": "after_wake", "min_pct": float(min_nonblack_pct)},
        ],
        "log_checks": {
            "display_sleep_wake": True,
            "require_display_off_on": bool(require_display_off_on),
            "require_wled_bl_sync": bool(require_wled_bl_sync),
            "require_vsync_downclock": bool(require_vsync_downclock),
            "zero_crash": bool(require_zero_crash),
            "max_ui_fatal_crashes": 0,
            "max_reportcrash_aks": int(max_reportcrash_aks),
            "max_reportcrash_exec": int(max_reportcrash_exec),
        },
        "steps": steps,
    }


def playbook_stage5_multi_app_smoke(
    first_app: str = "Calendar",
    second_app: str = "Settings",
    settle_s: float = 45.0,
    glayout_timeout_s: float = DEFAULT_GLAYOUT_TIMEOUT_S,
    post_glayout_settle_s: float = DEFAULT_POST_GLAYOUT_SETTLE_S,
    app_launch_wait_s: float = 5.0,
    min_open_diff_pct: float = 5.0,
    min_app_diff_pct: float = 5.0,
    min_return_similarity_pct: float = 85.0,
    min_nonblack_pct: float = 5.0,
    require_zero_crash: bool = True,
    max_reportcrash_exec: int = DEFAULT_MAX_BACKGROUND_REPORTCRASH_EXEC,
    max_reportcrash_aks: int = 0,
    require_m7_sys_lines: bool = False,
    require_gallium_activity: bool = False,
    max_fallback_total: Optional[int] = None,
) -> Dict[str, Any]:
    """Scene F (stage5-multi-app-smoke): Verifies Stage 5 (28-proc) multi-app switching.

    Flow: Unlock -> home_before -> open first_app (default Calendar / MobileCal on Page 1)
    -> app1_opened -> Home -> open second_app (default Settings / Preferences on Page 2)
    -> app2_opened -> Home -> home_after.
    Verifies non-black rendering, pixel changes vs Home, inter-app pixel diff, Home return
    similarity (>= 85%), M7 SYS telemetry, and 0 crashes. Strictly 4 scanouts <= 4,
    0 Power keys, compatible with --hold-for-selftest & selftest-done.json.
    """
    if first_app not in GLAYOUT_REV4_APPS:
        raise GuardrailError(f"Unknown first_app {first_app!r}; valid: {sorted(GLAYOUT_REV4_APPS)}")
    if second_app not in GLAYOUT_REV4_APPS:
        raise GuardrailError(f"Unknown second_app {second_app!r}; valid: {sorted(GLAYOUT_REV4_APPS)}")
    if first_app == second_app:
        raise GuardrailError(f"stage5-multi-app-smoke requires two distinct apps, got {first_app!r}")
    if not isinstance(app_launch_wait_s, (int, float)) or isinstance(app_launch_wait_s, bool) or not (1.0 <= app_launch_wait_s <= 30.0):
        raise GuardrailError(f"app_launch_wait_s={app_launch_wait_s!r} violates [1..30]")

    a1 = GLAYOUT_REV4_APPS[first_app]
    a2 = GLAYOUT_REV4_APPS[second_app]
    steps = _desktop_ready_unlock_steps(
        settle_s=settle_s,
        glayout_timeout_s=glayout_timeout_s,
        post_glayout_settle_s=post_glayout_settle_s,
    )
    steps.append({"action": "scanout", "label": "home_before"})

    for idx, (app_name, info, frame_label) in enumerate(
        ((first_app, a1, "app1_opened"), (second_app, a2, "app2_opened")),
        start=1,
    ):
        if info["page"] == 2:
            steps.extend([
                {"action": "swipe", "x1": 620, "y1": 640, "x2": 100, "y2": 640, "ms": 400, "target": f"SwipeToPage2For{app_name}"},
                {"action": "sleep", "seconds": 2.5},
            ])
        steps.extend([
            {"action": "tap", "x": info["x"], "y": info["y"], "ms": 80, "target": app_name},
            {"action": "sleep", "seconds": round(float(app_launch_wait_s), 3)},
            {"action": "scanout", "label": frame_label},
            {"action": "key", "key": 3, "ms": 80, "target": f"HomeFrom{app_name}"},
            {"action": "sleep", "seconds": 2.5},
        ])
        if info["page"] == 2:
            steps.extend([
                {"action": "key", "key": 3, "ms": 80, "target": f"HomeToPage1After{app_name}"},
                {"action": "sleep", "seconds": 3.0},
            ])
        elif idx == 2:
            steps.append({"action": "sleep", "seconds": 1.5})

    steps.append({"action": "scanout", "label": "home_after"})

    return {
        "name": f"v7_stage5_multi_app_smoke_{first_app.lower()}_{second_app.lower()}",
        "scenario": "stage5-multi-app-smoke",
        "target_apps": [first_app, second_app],
        "target_bundle_ids": [a1["bundle_id"], a2["bundle_id"]],
        "channel_threshold": 8,
        "visual_comparisons": [
            {
                "name": "home_before_vs_app1_opened",
                "kind": "diff",
                "a": "home_before",
                "b": "app1_opened",
                "min_pct": float(min_open_diff_pct),
            },
            {
                "name": "home_before_vs_app2_opened",
                "kind": "diff",
                "a": "home_before",
                "b": "app2_opened",
                "min_pct": float(min_open_diff_pct),
            },
            {
                "name": "app1_opened_vs_app2_opened",
                "kind": "diff",
                "a": "app1_opened",
                "b": "app2_opened",
                "min_pct": float(min_app_diff_pct),
            },
            {
                "name": "home_before_vs_home_after",
                "kind": "similarity",
                "a": "home_before",
                "b": "home_after",
                "min_pct": float(min_return_similarity_pct),
            },
        ],
        "nonblack_checks": [
            {"label": "home_before", "min_pct": float(min_nonblack_pct)},
            {"label": "app1_opened", "min_pct": float(min_nonblack_pct)},
            {"label": "app2_opened", "min_pct": float(min_nonblack_pct)},
            {"label": "home_after", "min_pct": float(min_nonblack_pct)},
        ],
        "log_checks": {
            "metal_m7_sys": True,
            "require_metal_m7_sys_lines": bool(require_m7_sys_lines),
            "require_metal_gallium_activity": bool(require_gallium_activity),
            "max_metal_fallback_total": max_fallback_total,
            "zero_crash": bool(require_zero_crash),
            "max_ui_fatal_crashes": 0,
            "max_reportcrash_aks": int(max_reportcrash_aks),
            "max_reportcrash_exec": int(max_reportcrash_exec),
        },
        "steps": steps,
    }

def playbook_stage6_multi_app_smoke(
    first_app: str = "Calendar",
    second_app: str = "Shortcuts",
    app_launch_wait_s: float = 8.0,
    **kwargs: Any,
) -> Dict[str, Any]:
    """Scene G (stage6-multi-app-smoke): Verifies newly admitted Stage 6 (32-proc) apps.

    Defaults to Calendar (Page 1 R3C2, MobileCal — silicon-proven rich UI) +
    Shortcuts (Page 2 R3C4, newly admitted Stage 6 app) with app_launch_wait_s=8.0
    so both screens render genuinely distinct real UIs (diff >= 5%), avoiding the
    Wave 4 Phone + Freeform identical pure-white 9,848 B LaunchScreen splash tie.
    Phone, Freeform, Wallet, and Shortcuts all remain selectable and covered by
    STAGE6_GALLIUM_PROCS (32/32). Strictly 4 scanouts <= 4, 0 Power keys,
    compatible with --hold-for-selftest & selftest-done.json.
    """
    pb = playbook_stage5_multi_app_smoke(
        first_app=first_app,
        second_app=second_app,
        app_launch_wait_s=app_launch_wait_s,
        **kwargs,
    )
    pb["name"] = f"v8_stage6_multi_app_smoke_{first_app.lower()}_{second_app.lower()}"
    pb["scenario"] = "stage6-multi-app-smoke"
    return pb


def playbook_stage7_multi_app_smoke(
    first_app: str = "Calendar",
    second_app: str = "Translate",
    app_launch_wait_s: float = 8.0,
    **kwargs: Any,
) -> Dict[str, Any]:
    """Scene H (stage7-multi-app-smoke): Verifies newly admitted Stage 7A (48-proc) apps.

    Defaults to Calendar (Page 1 R3C2, MobileCal — silicon-proven rich UI) +
    Translate (Page 2 R3C2, newly admitted Stage 7A offline-safe app) with
    app_launch_wait_s=8.0 so both screens render genuinely distinct real UIs
    (app1 vs app2 >= 5%, sim >= 85%, 0 crashes). Other Stage 7A apps (FaceTime,
    News, TV, Podcasts, FindMy, Home, MobileStore, Fitness, Bridge) and Files
    are also registered in GLAYOUT_REV4_APPS and covered by STAGE7_GALLIUM_PROCS
    (48/48). Strictly 4 scanouts <= 4, 0 Power keys, compatible with
    --hold-for-selftest & selftest-done.json.
    """
    pb = playbook_stage5_multi_app_smoke(
        first_app=first_app,
        second_app=second_app,
        app_launch_wait_s=app_launch_wait_s,
        **kwargs,
    )
    pb["name"] = f"v8_stage7_multi_app_smoke_{first_app.lower()}_{second_app.lower()}"
    pb["scenario"] = "stage7-multi-app-smoke"
    return pb


def playbook_stage7_apps_round2(
    first_app: str = "Bridge",
    second_app: str = "Files",
    app_launch_wait_s: float = 8.0,
    **kwargs: Any,
) -> Dict[str, Any]:
    """Scene I (stage7-apps-round2): Second verified Stage 7A (48-proc) non-white app pair.

    Defaults to Bridge (Page 2 R2C4, com.apple.Bridge, x=626 y=356) +
    Files (Page 2 R3C3, com.apple.DocumentsApp, x=448 y=542), both verified in
    GLAYOUT_REV4_APPS, native-full-model-r19-original-baseline-20261122.json (model 179),
    and STAGE7_GALLIUM_PROCS (48/48), with starkly distinct offline-safe UIs (dark Watch
    pairing screen vs light Files browser, diff >= 5%). Replaces Wave 7 f2-r4 Weather
    default, which showed a centered modal alert blocking Home key 3 return.
    """
    pb = playbook_stage5_multi_app_smoke(
        first_app=first_app,
        second_app=second_app,
        app_launch_wait_s=app_launch_wait_s,
        **kwargs,
    )
    pb["name"] = f"v8_stage7_apps_round2_{first_app.lower()}_{second_app.lower()}"
    pb["scenario"] = "stage7-apps-round2"
    return pb


def get_scenario_playbook(scenario: str, **kwargs: Any) -> Dict[str, Any]:
    if scenario == "default":
        return default_selftest_playbook(**kwargs)
    if scenario == "settings-brightness":
        return playbook_settings_brightness(**kwargs)
    if scenario == "springboard-swipe":
        return playbook_springboard_swipe(**kwargs)
    if scenario == "metal-consumer-probe":
        return playbook_metal_consumer_probe(**kwargs)
    if scenario == "stage4-app-smoke":
        return playbook_stage4_app_smoke(**kwargs)
    if scenario == "display-sleep-wake":
        return playbook_display_sleep_wake(**kwargs)
    if scenario == "stage5-multi-app-smoke":
        return playbook_stage5_multi_app_smoke(**kwargs)
    if scenario == "stage6-multi-app-smoke":
        return playbook_stage6_multi_app_smoke(**kwargs)
    if scenario == "stage7-multi-app-smoke":
        return playbook_stage7_multi_app_smoke(**kwargs)
    if scenario == "stage7-apps-round2":
        return playbook_stage7_apps_round2(**kwargs)
    raise GuardrailError(f"Unknown built-in scenario: {scenario!r}")


def parse_wled_events(raw_log_text: str) -> Dict[str, Any]:
    """Parse SWEET WLED / SWEET BACKLIGHT lines for Stage 3 non-zero duty0 transitions."""
    events: List[Dict[str, Any]] = []
    nonzero_duty0_values: List[int] = []
    duty0_transitions: List[Dict[str, Any]] = []
    set_properties_count = 0
    sample_count = 0
    fault_events = 0
    poison_events = 0
    last_nonzero_duty0: Optional[int] = None

    for line in (raw_log_text or "").splitlines():
        if not _WLED_LINE_RE.search(line):
            continue
        kv = {m.group(1): int(m.group(2)) for m in _KV_INT_RE.finditer(line)}
        if "duty0" not in kv:
            continue
        if "setProperties" in line:
            kind = "setProperties"
            set_properties_count += 1
        elif "SWEET WLED SAMPLE" in line:
            kind = "sample"
            sample_count += 1
        elif "selftest" in line:
            kind = "selftest"
        elif "prepare" in line:
            kind = "prepare"
        else:
            kind = "other"

        rc_match = _RC_HEX_RE.search(line)
        entry: Dict[str, Any] = {
            "kind": kind,
            "duty0": kv["duty0"],
            "duty1": kv.get("duty1"),
            "brightness": kv.get("brightness"),
            "mapped_duty": kv.get("mapped_duty"),
            "fault": kv.get("fault", 0),
            "poison": kv.get("poison", 0),
            "rc": rc_match.group(1) if rc_match else None,
        }
        if entry["fault"]:
            fault_events += 1
        if entry["poison"]:
            poison_events += 1
        events.append(entry)

        d0 = kv["duty0"]
        if d0 > 0:
            nonzero_duty0_values.append(d0)
            if last_nonzero_duty0 is not None and d0 != last_nonzero_duty0:
                duty0_transitions.append({
                    "from": last_nonzero_duty0,
                    "to": d0,
                    "delta": d0 - last_nonzero_duty0,
                    "kind": kind,
                })
            last_nonzero_duty0 = d0

    return {
        "event_count": len(events),
        "set_properties_count": set_properties_count,
        "sample_count": sample_count,
        "nonzero_duty0_values": nonzero_duty0_values,
        "distinct_nonzero_duty0": sorted(set(nonzero_duty0_values)),
        "duty0_transitions": duty0_transitions,
        "has_nonzero_duty0_change": len(duty0_transitions) >= 1,
        "fault_events": fault_events,
        "poison_events": poison_events,
        "events": events,
    }


def parse_metal_m7_sys(raw_log_text: str) -> Dict[str, Any]:
    """Parse SWEET METAL M7 SYS telemetry lines (both M7-r1 and M7-r2+ p=<proc>)."""
    records: List[Dict[str, Any]] = []
    by_process: Dict[str, Dict[str, Any]] = {}
    modes_seen = set()

    for line in (raw_log_text or "").splitlines():
        m = _METAL_M7_SYS_RE.search(line)
        if not m:
            continue
        mode = m.group("mode")
        proc = m.group("proc") or "unknown"
        sc_g = int(m.group("sc_g"))
        sc_fb = int(m.group("sc_fb"))
        sr_g = int(m.group("sr_g"))
        sr_fb = int(m.group("sr_fb"))
        fb_map: Dict[str, int] = {}
        for pair in m.group("fb").split(","):
            if ":" in pair:
                k, v = pair.split(":", 1)
                try:
                    fb_map[k] = int(v)
                except ValueError:
                    pass
        fb_total = sum(fb_map.values())
        modes_seen.add(mode)
        rec = {
            "mode": mode,
            "proc": proc,
            "sc_g": sc_g,
            "sc_fb": sc_fb,
            "sr_g": sr_g,
            "sr_fb": sr_fb,
            "fb": fb_map,
            "fb_total": fb_total,
        }
        records.append(rec)
        prev_samples = by_process[proc]["samples"] if proc in by_process else 0
        by_process[proc] = {
            "mode": mode,
            "sc_g": sc_g,
            "sc_fb": sc_fb,
            "sr_g": sr_g,
            "sr_fb": sr_fb,
            "fb": fb_map,
            "fb_total": fb_total,
            "samples": prev_samples + 1,
        }

    total_sc_g = sum(p["sc_g"] for p in by_process.values())
    total_sc_fb = sum(p["sc_fb"] for p in by_process.values())
    total_sr_g = sum(p["sr_g"] for p in by_process.values())
    total_sr_fb = sum(p["sr_fb"] for p in by_process.values())
    total_fb_sum = sum(p["fb_total"] for p in by_process.values())
    active_procs = sorted(p for p, st in by_process.items() if st["sc_g"] > 0 or st["sr_g"] > 0)

    return {
        "line_count": len(records),
        "modes_seen": sorted(modes_seen),
        "processes": sorted(by_process.keys()),
        "active_gallium_processes": active_procs,
        "total_sc_g": total_sc_g,
        "total_sc_fb": total_sc_fb,
        "total_sr_g": total_sr_g,
        "total_sr_fb": total_sr_fb,
        "total_fb_sum": total_fb_sum,
        "by_process": by_process,
        "records": records,
    }



def parse_display_sleep_wake_events(raw_log_text: str) -> Dict[str, Any]:
    """Parse v741/v742 F1 display power, WLED BL SYNC, and 100ms idle VSync downclock logs."""
    display_off_count = 0
    display_on_count = 0
    sync_events: List[Dict[str, Any]] = []
    sleep_sync_ok = 0
    wake_sync_ok = 0
    sync_faults = 0
    vsync_downclock_lines: List[str] = []

    for line in (raw_log_text or "").splitlines():
        m_dp = _FB_DISPLAY_POWER_RE.search(line)
        if m_dp:
            if m_dp.group(1) == "off":
                display_off_count += 1
            else:
                display_on_count += 1

        m_sync = _FB_BL_SYNC_RE.search(line)
        if m_sync:
            rec = {
                "off": int(m_sync.group(1)),
                "rc": int(m_sync.group(2)),
                "duty": int(m_sync.group(3)),
                "sleeps": int(m_sync.group(4)),
                "wakes": int(m_sync.group(5)),
                "faults": int(m_sync.group(6)),
            }
            sync_events.append(rec)
            if rec["rc"] != 0 or rec["faults"] != 0:
                sync_faults += 1
            elif rec["off"] == 1:
                if rec["duty"] == 0 and rec["sleeps"] >= 1:
                    sleep_sync_ok += 1
                else:
                    sync_faults += 1
            elif rec["off"] == 0:
                if V741_BL_MIN_DUTY <= rec["duty"] <= V741_BL_MAX_CEILING and rec["wakes"] >= 1:
                    wake_sync_ok += 1
                else:
                    sync_faults += 1
            else:
                sync_faults += 1

        if _VSYNC_DOWNCLOCK_RE.search(line):
            vsync_downclock_lines.append(line.strip())

    return {
        "display_off_count": display_off_count,
        "display_on_count": display_on_count,
        "sync_event_count": len(sync_events),
        "sleep_sync_ok": sleep_sync_ok,
        "wake_sync_ok": wake_sync_ok,
        "sync_faults": sync_faults,
        "wled_off_and_wake_verified": sleep_sync_ok >= 1 and wake_sync_ok >= 1 and sync_faults == 0,
        "vsync_downclock_observed": len(vsync_downclock_lines) >= 1,
        "vsync_downclock_lines": vsync_downclock_lines,
        "sync_events": sync_events,
    }


def parse_crash_events(
    raw_log_text: str,
    target_processes: Optional[Tuple[str, ...]] = None,
) -> Dict[str, Any]:
    """Scan serial log (pre-ACK live window) for kernel panics, fatal user-space signals,
    UI/target process fatal XNU crashes (sig 4/6/10/11), ReportCrash AKS storms, and
    background ReportCrash execs. Post-ACK shutdown teardown crashes are counted separately."""
    ui_procs = set(UI_CORE_PROCS)
    if target_processes:
        ui_procs.update(str(p) for p in target_processes if p)

    panic_lines: List[str] = []
    fatal_signal_lines: List[str] = []
    ui_fatal_crash_lines: List[str] = []
    ui_fatal_crash_procs: List[str] = []
    non_ui_fatal_crash_lines: List[str] = []
    non_ui_sig9_count = 0
    post_ack_crash_lines: List[str] = []
    reportcrash_exec_lines: List[str] = []
    reportcrash_aks_lines: List[str] = []

    after_ack = False
    for line in (raw_log_text or "").splitlines():
        stripped = line.strip()
        if not after_ack and _LOOP_ACK_RE.search(line):
            after_ack = True
            continue

        if _PANIC_RE.search(line):
            panic_lines.append(stripped)

        if after_ack:
            if _XNU_CRASH_SIG_RE.search(line) or _FATAL_SIGNAL_RE.search(line):
                post_ack_crash_lines.append(stripped)
            continue

        if _FATAL_SIGNAL_RE.search(line):
            fatal_signal_lines.append(stripped)

        m_crash = _XNU_CRASH_SIG_RE.search(line)
        if m_crash:
            proc_name = m_crash.group(1)
            sig_num = int(m_crash.group(3))
            if sig_num in FATAL_CRASH_SIGNALS:
                if proc_name in ui_procs:
                    ui_fatal_crash_lines.append(stripped)
                    if proc_name not in ui_fatal_crash_procs:
                        ui_fatal_crash_procs.append(proc_name)
                else:
                    non_ui_fatal_crash_lines.append(stripped)
            elif sig_num == 9 and proc_name not in ui_procs:
                non_ui_sig9_count += 1

        if _REPORTCRASH_EXEC_RE.search(line):
            reportcrash_exec_lines.append(stripped)
        if _REPORTCRASH_AKS_RE.search(line):
            reportcrash_aks_lines.append(stripped)

    return {
        "panic_count": len(panic_lines),
        "fatal_signal_count": len(fatal_signal_lines),
        "ui_fatal_crash_count": len(ui_fatal_crash_lines),
        "ui_fatal_crash_procs": ui_fatal_crash_procs,
        "non_ui_fatal_crash_count": len(non_ui_fatal_crash_lines),
        "non_ui_sig9_count": non_ui_sig9_count,
        "post_ack_crash_count": len(post_ack_crash_lines),
        "reportcrash_exec_count": len(reportcrash_exec_lines),
        "reportcrash_aks_count": len(reportcrash_aks_lines),
        "total_crashes": len(panic_lines) + len(fatal_signal_lines) + len(ui_fatal_crash_lines),
        "panic_lines": panic_lines[:10],
        "fatal_signal_lines": fatal_signal_lines[:10],
        "ui_fatal_crash_lines": ui_fatal_crash_lines[:10],
        "non_ui_fatal_crash_lines": non_ui_fatal_crash_lines[:10],
        "post_ack_crash_lines": post_ack_crash_lines[:10],
        "reportcrash_exec_lines": reportcrash_exec_lines[:10],
        "reportcrash_aks_lines": reportcrash_aks_lines[:10],
    }

def verify_png_frame(png_path: Path) -> Dict[str, Any]:
    if not png_path.is_file():
        raise ValueError(f"Missing PNG frame: {png_path}")
    raw = png_path.read_bytes()
    with Image.open(png_path) as im:
        im.verify()
    with Image.open(png_path) as im:
        w, h = im.size
        mode = im.mode
    if (w, h) != (PANEL_W, PANEL_H):
        raise ValueError(f"PNG {png_path.name} has size {w}x{h}, expected {PANEL_W}x{PANEL_H}")
    return {
        "file": png_path.name,
        "bytes": len(raw),
        "sha256": hashlib.sha256(raw).hexdigest(),
        "width": w,
        "height": h,
        "mode": mode,
        "valid": True,
    }


def compute_pixel_diff_pct(png_a: Path, png_b: Path, channel_threshold: int = 8) -> float:
    with Image.open(png_a) as ia, Image.open(png_b) as ib:
        ra = ia.convert("RGB").tobytes()
        rb = ib.convert("RGB").tobytes()
    if len(ra) != len(rb) or len(ra) != PANEL_W * PANEL_H * 3:
        raise ValueError("Both PNGs must be 720x1280 RGB")
    total = PANEL_W * PANEL_H
    changed = 0
    mv_a, mv_b = memoryview(ra), memoryview(rb)
    for idx in range(0, len(ra), 3):
        if (
            abs(mv_a[idx] - mv_b[idx]) >= channel_threshold
            or abs(mv_a[idx + 1] - mv_b[idx + 1]) >= channel_threshold
            or abs(mv_a[idx + 2] - mv_b[idx + 2]) >= channel_threshold
        ):
            changed += 1
    return round(changed * 100.0 / total, 2)


def compute_nonblack_pct(png_path: Path, channel_threshold: int = 8) -> float:
    with Image.open(png_path) as im:
        raw = im.convert("RGB").tobytes()
    if len(raw) != PANEL_W * PANEL_H * 3:
        raise ValueError("PNG must be 720x1280 RGB")
    total = PANEL_W * PANEL_H
    nonblack = 0
    mv = memoryview(raw)
    for idx in range(0, len(raw), 3):
        if (
            mv[idx] >= channel_threshold
            or mv[idx + 1] >= channel_threshold
            or mv[idx + 2] >= channel_threshold
        ):
            nonblack += 1
    return round(nonblack * 100.0 / total, 2)


def build_contact_sheet(
    frames: List[Tuple[str, Path]],
    out_png: Path,
    summary_banner: str,
    verdict: str,
) -> Path:
    if not frames:
        raise ValueError("No frames to render contact sheet")
    thumb_w, thumb_h = 360, 640
    pad = 16
    header_h = 64
    label_h = 28
    canvas_w = pad + len(frames) * (thumb_w + pad)
    canvas_h = header_h + label_h + thumb_h + pad
    sheet = Image.new("RGB", (canvas_w, canvas_h), (24, 26, 32))
    draw = ImageDraw.Draw(sheet)
    badge_color = (46, 204, 113) if verdict == "PASS" else (231, 76, 60)
    draw.rectangle([0, 0, canvas_w, header_h], fill=(16, 18, 22))
    draw.rectangle([pad, 14, pad + 96, 48], fill=badge_color)
    draw.text((pad + 22, 24), verdict, fill=(0, 0, 0))
    draw.text((pad + 112, 24), summary_banner, fill=(240, 240, 240))
    for i, (label, path) in enumerate(frames):
        x = pad + i * (thumb_w + pad)
        y = header_h + label_h
        draw.text((x, header_h + 6), f"#{i + 1} {label}", fill=(200, 220, 255))
        with Image.open(path) as im:
            thumb = im.convert("RGB").resize((thumb_w, thumb_h), Image.Resampling.BILINEAR)
            sheet.paste(thumb, (x, y))
        draw.rectangle([x, y, x + thumb_w - 1, y + thumb_h - 1], outline=(90, 96, 110), width=1)
    sheet.save(out_png, format="PNG")
    return out_png


class BaseSelftestTransport:
    def wait_boot_ready(self, timeout_s: float) -> bool:
        raise NotImplementedError

    def wait_desktop_ready(
        self, timeout_s: float, marker: str = DESKTOP_READY_MARKER
    ) -> bool:
        return True

    def send_command(self, cmd: str) -> None:
        raise NotImplementedError

    def capture_scanout(self, frame_index: int, label: str, out_png: Path) -> Path:
        raise NotImplementedError

    def read_serial_log(self) -> str:
        """Optional hook returning accumulated serial log text for WLED/M7 SYS telemetry checks."""
        return ""


def resolve_cycle_run_dir(run_dir: Path) -> Path:
    """Resolve parent run directory to its active cycle-01 directory when present."""
    p = Path(run_dir)
    if (
        p.name.startswith("cycle-")
        or (p / "serial.raw.log").is_file()
        or (p / "serial-commands.jsonl").is_file()
        or (p / "serial-events.jsonl").is_file()
    ):
        return p
    cycle01 = p / "cycle-01"
    if cycle01.is_dir():
        return cycle01
    return p


def resolve_parent_run_dir(run_dir: Path) -> Path:
    """Resolve cycle-NN child directory back to parent run directory when present."""
    p = Path(run_dir)
    if p.name.startswith("cycle-") and (
        (p.parent / "stage-inputs.json").is_file()
        or (p.parent / "events.jsonl").is_file()
        or (p.parent / "owner.json").is_file()
    ):
        return p.parent
    return p


def write_selftest_done_marker(run_dir: Path, payload: Dict[str, Any]) -> Path:
    """Atomically write selftest-done.json into the trial run directory to release --hold-for-selftest."""
    target_dir = resolve_parent_run_dir(Path(run_dir))
    target_dir.mkdir(parents=True, exist_ok=True)
    path = target_dir / SELFTEST_DONE_FILENAME
    pending = path.with_name(path.name + ".new")
    with pending.open("w", encoding="utf-8") as f:
        json.dump(payload, f, indent=2, ensure_ascii=False)
        f.write("\n")
        f.flush()
        os.fsync(f.fileno())
    pending.replace(path)
    return path


def validate_no_screen_collision(run_dir: Path, bundle_dir: Optional[Path] = None) -> None:
    """Reject ui_selftest runs when run_trial.py periodic auto-screen is active."""
    p = Path(run_dir)
    candidates = [p]
    if p.name.startswith("cycle-"):
        candidates.append(p.parent)
    elif (p / "cycle-01").is_dir():
        candidates.append(p / "cycle-01")

    disable_auto = False
    discovered_bundle: Optional[Path] = Path(bundle_dir) if bundle_dir else None
    for cand in candidates:
        stage_inputs_path = cand / "stage-inputs.json"
        if stage_inputs_path.is_file():
            stage_inputs = json.loads(stage_inputs_path.read_text(encoding="utf-8"))
            if stage_inputs.get("disable_auto_screen") is True:
                disable_auto = True
            if discovered_bundle is None and stage_inputs.get("bundle"):
                discovered_bundle = Path(stage_inputs["bundle"])

    if disable_auto:
        return

    if discovered_bundle is not None and discovered_bundle.is_dir():
        art_path = discovered_bundle / "artifacts.json"
        if art_path.is_file():
            arts = json.loads(art_path.read_text(encoding="utf-8")).get("artifacts", [])
            if arts:
                cap = arts[0].get("screen_capture_after_seconds")
                if isinstance(cap, (int, float)) and not isinstance(cap, bool) and cap > 0:
                    raise GuardrailError(
                        f"Refusing ui_selftest: bundle enables periodic auto-screen "
                        f"(screen_capture_after_seconds={cap}), which collides with ui_selftest "
                        f"serial scanout commands. Pass --disable-auto-screen to run_trial.py "
                        f"or package without --screen-evidence/--screen-after."
                    )
        plan_path = discovered_bundle / "plan.json"
        if plan_path.is_file():
            plan = json.loads(plan_path.read_text(encoding="utf-8"))
            cap = plan.get("screen_capture_after_seconds")
            if isinstance(cap, (int, float)) and not isinstance(cap, bool) and cap > 0:
                raise GuardrailError(
                    f"Refusing ui_selftest: plan enables periodic auto-screen "
                    f"(screen_capture_after_seconds={cap}), which collides with ui_selftest "
                    f"serial scanout commands. Pass --disable-auto-screen to run_trial.py."
                )


class SerialWorkerQueueTransport(BaseSelftestTransport):
    """Live transport routing strictly through serial_worker.py JSONL queue & raw log."""

    def __init__(self, run_dir: Path, token: str, scanout_timeout_s: float = 135.0, require_rmi4: bool = True):
        self.base_run_dir = Path(run_dir)
        self.run_dir = resolve_cycle_run_dir(self.base_run_dir)
        self.token = token
        self.command_file = self.run_dir / "serial-commands.jsonl"
        self.raw_log = self.run_dir / "serial.raw.log"
        self.scanout_timeout_s = float(scanout_timeout_s)
        self.require_rmi4 = bool(require_rmi4)

    def _refresh_cycle_dir(self) -> None:
        resolved = resolve_cycle_run_dir(self.base_run_dir)
        if resolved != self.run_dir:
            self.run_dir = resolved
            self.command_file = self.run_dir / "serial-commands.jsonl"
            self.raw_log = self.run_dir / "serial.raw.log"

    def wait_boot_ready(self, timeout_s: float) -> bool:
        self._refresh_cycle_dir()
        deadline = time.monotonic() + timeout_s
        marker = f"SWEET LOOP LIVE proto=1 token={self.token}".encode("ascii")
        rmi4_marker = b"SWEET RMI4: F12 page="
        while time.monotonic() < deadline:
            self._refresh_cycle_dir()
            if self.raw_log.is_file():
                raw = self.raw_log.read_bytes()
                if marker in raw and (not self.require_rmi4 or rmi4_marker in raw):
                    return True
            time.sleep(0.5)
        return False

    def wait_desktop_ready(
        self, timeout_s: float, marker: str = DESKTOP_READY_MARKER
    ) -> bool:
        self._refresh_cycle_dir()
        deadline = time.monotonic() + float(timeout_s)
        marker_bytes = marker.encode("ascii", errors="ignore")
        while time.monotonic() < deadline:
            self._refresh_cycle_dir()
            if self.raw_log.is_file():
                raw = self.raw_log.read_bytes()
                if marker_bytes in raw:
                    return True
            time.sleep(0.5)
        return False

    def send_command(self, cmd: str) -> None:
        self._refresh_cycle_dir()
        if not is_allowed_command(cmd, self.token):
            raise GuardrailError(f"Disallowed command: {cmd!r}")
        with self.command_file.open("a", encoding="utf-8") as f:
            f.write(json.dumps({"command": cmd}) + "\n")
            f.flush()

    def capture_scanout(self, frame_index: int, label: str, out_png: Path) -> Path:
        import scanout_snapshot as sc

        self._refresh_cycle_dir()
        self.send_command("frame")
        deadline = time.monotonic() + self.scanout_timeout_s
        end_marker = f"SWEET SCREEN END token={self.token} id={frame_index} ".encode("ascii")
        while time.monotonic() < deadline:
            if self.raw_log.is_file():
                raw = self.raw_log.read_bytes()
                if end_marker in raw:
                    frames = sc.inspect(raw, self.token)
                    by_id = {f["id"]: f for f in frames}
                    if frame_index in by_id:
                        out_png.write_bytes(sc.png_bgr(by_id[frame_index]["pixels"]))
                        return out_png
            time.sleep(0.5)
        raise TimeoutError(f"Timed out waiting for scanout frame #{frame_index} ({label})")

    def read_serial_log(self) -> str:
        self._refresh_cycle_dir()
        if not self.raw_log.is_file():
            return ""
        return self.raw_log.read_bytes().decode("utf-8", errors="replace")


def run_selftest(
    playbook: Dict[str, Any],
    token: str,
    binding: DeviceSafetyBinding,
    transport: BaseSelftestTransport,
    out_dir: Path,
    sleep_fn: Callable[[float], None] = time.sleep,
    done_marker_dir: Optional[Path] = None,
) -> Dict[str, Any]:
    validate_playbook(playbook, token, binding)
    out_dir = Path(out_dir)
    out_dir.mkdir(parents=True, exist_ok=True)

    commands_sent: List[str] = []
    captured: Dict[str, Path] = {}
    captured_order: List[Tuple[str, Path]] = []
    frame_meta: Dict[str, Dict[str, Any]] = {}
    frame_idx = 0
    try:
        return _run_selftest_body(
            playbook=playbook,
            token=token,
            binding=binding,
            transport=transport,
            out_dir=out_dir,
            sleep_fn=sleep_fn,
            commands_sent=commands_sent,
            captured=captured,
            captured_order=captured_order,
            frame_meta=frame_meta,
            frame_idx=frame_idx,
            done_marker_dir=done_marker_dir,
        )
    except BaseException as exc:
        if done_marker_dir is not None:
            try:
                write_selftest_done_marker(
                    done_marker_dir,
                    {
                        "harness_version": HARNESS_VERSION,
                        "token": token,
                        "scenario": playbook.get("scenario"),
                        "playbook": playbook.get("name", "unnamed"),
                        "verdict": "ERROR",
                        "error": f"{type(exc).__name__}: {exc}",
                        "frames": list(captured.keys()),
                        "out_dir": str(out_dir.resolve()),
                        "finished_at": time.time(),
                    },
                )
            except OSError:
                pass
        raise


def _run_selftest_body(
    playbook: Dict[str, Any],
    token: str,
    binding: DeviceSafetyBinding,
    transport: BaseSelftestTransport,
    out_dir: Path,
    sleep_fn: Callable[[float], None],
    commands_sent: List[str],
    captured: Dict[str, Path],
    captured_order: List[Tuple[str, Path]],
    frame_meta: Dict[str, Dict[str, Any]],
    frame_idx: int,
    done_marker_dir: Optional[Path],
) -> Dict[str, Any]:

    for step in playbook["steps"]:
        action = step["action"]
        if action == "wait_boot_ready":
            if not transport.wait_boot_ready(float(step.get("timeout_s", 120))):
                raise TimeoutError("Device did not reach SWEET LOOP LIVE within timeout")
        elif action == "wait_desktop_ready":
            marker = str(step.get("marker", DESKTOP_READY_MARKER))
            if not transport.wait_desktop_ready(
                float(step.get("timeout_s", DEFAULT_GLAYOUT_TIMEOUT_S)),
                marker=marker,
            ):
                raise TimeoutError(f"Desktop did not reach {marker!r} within timeout")
        elif action == "sleep":
            sleep_fn(float(step.get("seconds", 0)))
        elif action == "scanout":
            frame_idx += 1
            label = step.get("label") or f"frame_{frame_idx}"
            out_png = out_dir / f"scanout-{frame_idx:02d}-{label}.png"
            commands_sent.append("frame")
            transport.capture_scanout(frame_idx, label, out_png)
            frame_meta[label] = verify_png_frame(out_png)
            captured[label] = out_png
            captured_order.append((label, out_png))
        else:
            cmd = step_to_wire_command(step, token)
            assert cmd is not None
            transport.send_command(cmd)
            commands_sent.append(cmd)

    thresh = int(playbook.get("channel_threshold", 8))
    min_open_diff = float(playbook.get("min_open_diff_pct", 5.0))
    min_return_sim = float(playbook.get("min_return_similarity_pct", 85.0))

    checks: Dict[str, Any] = {}
    failures: List[str] = []
    banner_parts: List[str] = []

    comparisons = playbook.get("visual_comparisons")
    if comparisons:
        for comp in comparisons:
            name = comp.get("name") or f"{comp['a']}_vs_{comp['b']}"
            kind = comp["kind"]
            min_pct = float(comp.get("min_pct", 5.0 if kind == "diff" else 85.0))
            diff_pct = compute_pixel_diff_pct(captured[comp["a"]], captured[comp["b"]], thresh)
            checks[f"{name}_diff_pct"] = diff_pct
            if kind == "diff":
                checks[f"{name}_min_diff_pct"] = min_pct
                banner_parts.append(f"{name}={diff_pct}%")
                if diff_pct < min_pct:
                    failures.append(f"{name}_diff_below_threshold ({diff_pct}% < {min_pct}%)")
            else:
                sim_pct = round(100.0 - diff_pct, 2)
                checks[f"{name}_similarity_pct"] = sim_pct
                checks[f"{name}_min_similarity_pct"] = min_pct
                banner_parts.append(f"{name}_sim={sim_pct}%")
                if sim_pct < min_pct:
                    failures.append(f"{name}_similarity_below_threshold ({sim_pct}% < {min_pct}%)")
    else:
        # Legacy v3/v4 implicit comparisons (100% backward compatible).
        if "home_before" in captured and "app_opened" in captured:
            open_diff = compute_pixel_diff_pct(captured["home_before"], captured["app_opened"], thresh)
            checks["home_before_vs_app_opened_diff_pct"] = open_diff
            checks["min_open_diff_pct"] = min_open_diff
            if open_diff < min_open_diff:
                failures.append(f"open_diff_below_threshold ({open_diff}% < {min_open_diff}%)")
        if "home_before" in captured and "home_after" in captured:
            return_diff = compute_pixel_diff_pct(captured["home_before"], captured["home_after"], thresh)
            return_sim = round(100.0 - return_diff, 2)
            checks["home_before_vs_home_after_diff_pct"] = return_diff
            checks["home_before_vs_home_after_similarity_pct"] = return_sim
            checks["min_return_similarity_pct"] = min_return_sim
            if return_sim < min_return_sim:
                failures.append(f"return_similarity_below_threshold ({return_sim}% < {min_return_sim}%)")

    nonblack_checks = playbook.get("nonblack_checks")
    if nonblack_checks:
        for nb in nonblack_checks:
            lbl = nb["label"]
            min_pct = float(nb.get("min_pct", 5.0))
            nb_pct = compute_nonblack_pct(captured[lbl], thresh)
            checks[f"{lbl}_nonblack_pct"] = nb_pct
            checks[f"{lbl}_min_nonblack_pct"] = min_pct
            banner_parts.append(f"{lbl}_nb={nb_pct}%")
            if nb_pct < min_pct:
                failures.append(f"{lbl}_nonblack_below_threshold ({nb_pct}% < {min_pct}%)")

    # v5 Serial telemetry checks (WLED Stage 3 duty0 & Metal M7 SYS).
    log_checks = playbook.get("log_checks") or {}
    serial_text = transport.read_serial_log() if hasattr(transport, "read_serial_log") else ""
    wled_summary: Optional[Dict[str, Any]] = None
    metal_m7_summary: Optional[Dict[str, Any]] = None
    sleep_wake_summary: Optional[Dict[str, Any]] = None
    crash_summary: Optional[Dict[str, Any]] = None

    if log_checks.get("wled_duty0_change") or log_checks.get("wled_zero_fault"):
        wled_summary = parse_wled_events(serial_text)
        if log_checks.get("wled_duty0_change") and not wled_summary["has_nonzero_duty0_change"]:
            failures.append(
                f"wled_no_nonzero_duty0_change (distinct={wled_summary['distinct_nonzero_duty0']})"
            )
        if log_checks.get("wled_zero_fault") and (wled_summary["fault_events"] > 0 or wled_summary["poison_events"] > 0):
            failures.append(
                f"wled_fault_or_poison_detected (fault={wled_summary['fault_events']}, poison={wled_summary['poison_events']})"
            )
        banner_parts.append(f"wled_chg={len(wled_summary['duty0_transitions'])}")

    if log_checks.get("metal_m7_sys"):
        metal_m7_summary = parse_metal_m7_sys(serial_text)
        if log_checks.get("require_metal_m7_sys_lines") and metal_m7_summary["line_count"] == 0:
            failures.append("metal_m7_sys_missing (0 SWEET METAL M7 SYS lines)")
        if log_checks.get("require_metal_gallium_activity") and (
            metal_m7_summary["total_sc_g"] + metal_m7_summary["total_sr_g"] == 0
        ):
            failures.append("metal_m7_sys_zero_gallium_activity (sc_g+sr_g == 0)")
        max_fb = log_checks.get("max_metal_fallback_total")
        if max_fb is not None and metal_m7_summary["total_fb_sum"] > int(max_fb):
            failures.append(
                f"metal_m7_sys_fallback_exceeded ({metal_m7_summary['total_fb_sum']} > {int(max_fb)})"
            )
        banner_parts.append(
            f"m7_sys=sc:{metal_m7_summary['total_sc_g']},sr:{metal_m7_summary['total_sr_g']},fb:{metal_m7_summary['total_fb_sum']}"
        )

    if log_checks.get("display_sleep_wake"):
        sleep_wake_summary = parse_display_sleep_wake_events(serial_text)
        if log_checks.get("require_display_off_on") and (
            sleep_wake_summary["display_off_count"] < 1 or sleep_wake_summary["display_on_count"] < 1
        ):
            failures.append(
                f"display_sleep_wake_missing_power_cycle (off={sleep_wake_summary['display_off_count']}, "
                f"on={sleep_wake_summary['display_on_count']})"
            )
        if log_checks.get("require_wled_bl_sync") and not sleep_wake_summary["wled_off_and_wake_verified"]:
            failures.append(
                f"display_sleep_wake_wled_sync_incomplete (sleep_ok={sleep_wake_summary['sleep_sync_ok']}, "
                f"wake_ok={sleep_wake_summary['wake_sync_ok']}, faults={sleep_wake_summary['sync_faults']})"
            )
        if log_checks.get("require_vsync_downclock") and not sleep_wake_summary["vsync_downclock_observed"]:
            failures.append("display_sleep_wake_vsync_downclock_missing")
        banner_parts.append(
            f"sw=off:{sleep_wake_summary['sleep_sync_ok']},on:{sleep_wake_summary['wake_sync_ok']},"
            f"vsync:{int(sleep_wake_summary['vsync_downclock_observed'])}"
        )

    if log_checks.get("zero_crash"):
        target_procs: List[str] = []
        tp = playbook.get("target_process")
        if isinstance(tp, str) and tp:
            target_procs.append(tp)
        for key in ("target_processes", "target_apps"):
            vals = playbook.get(key)
            if isinstance(vals, list):
                target_procs.extend(str(v) for v in vals if v)
        crash_summary = parse_crash_events(
            serial_text,
            target_processes=tuple(target_procs) if target_procs else None,
        )
        max_ui_fatal = int(log_checks.get("max_ui_fatal_crashes", 0))
        max_aks = int(log_checks.get("max_reportcrash_aks", 0))
        max_rc = int(log_checks.get("max_reportcrash_exec", DEFAULT_MAX_BACKGROUND_REPORTCRASH_EXEC))
        if crash_summary["panic_count"] > 0:
            failures.append(f"kernel_panic_detected (count={crash_summary['panic_count']})")
        if crash_summary["fatal_signal_count"] > 0:
            failures.append(f"fatal_signal_crash_detected (count={crash_summary['fatal_signal_count']})")
        if crash_summary["ui_fatal_crash_count"] > max_ui_fatal:
            failures.append(
                f"ui_fatal_crash_detected (count={crash_summary['ui_fatal_crash_count']} > {max_ui_fatal}, "
                f"procs={','.join(crash_summary['ui_fatal_crash_procs'])})"
            )
        if crash_summary["reportcrash_aks_count"] > max_aks:
            failures.append(
                f"reportcrash_aks_exceeded ({crash_summary['reportcrash_aks_count']} > {max_aks})"
            )
        if crash_summary["reportcrash_exec_count"] > max_rc:
            failures.append(
                f"reportcrash_exec_exceeded ({crash_summary['reportcrash_exec_count']} > {max_rc})"
            )
        banner_parts.append(f"crash={crash_summary['total_crashes']}")

    verdict = "PASS" if not failures else "FAIL"
    if banner_parts:
        banner = " ".join(banner_parts) + f" frames={len(captured_order)}"
    else:
        banner = (
            f"open_diff={checks.get('home_before_vs_app_opened_diff_pct', 'n/a')}% "
            f"home_sim={checks.get('home_before_vs_home_after_similarity_pct', 'n/a')}% "
            f"frames={len(captured_order)}"
        )
    sheet_path = out_dir / "selftest_contact_sheet.png"
    if captured_order:
        build_contact_sheet(captured_order, sheet_path, banner, verdict)

    report: Dict[str, Any] = {
        "harness_version": HARNESS_VERSION,
        "playbook": playbook.get("name", "unnamed"),
        "token": token,
        "device_binding": {
            "serial": binding.serial,
            "com_port": binding.com_port,
            "vid": f"{binding.vid:#06x}",
            "pid": f"{binding.pid:#06x}",
            "max_cycles": binding.max_cycles,
            "expected_pon": binding.expected_pon,
        },
        "commands_sent": commands_sent,
        "frames": frame_meta,
        "visual_checks": checks,
        "failures": failures,
        "contact_sheet": sheet_path.name if captured_order else None,
        "verdict": verdict,
    }
    if wled_summary is not None:
        report["wled_checks"] = wled_summary
    if metal_m7_summary is not None:
        report["metal_m7_sys"] = metal_m7_summary
    if sleep_wake_summary is not None:
        report["display_sleep_wake"] = sleep_wake_summary
    if crash_summary is not None:
        report["crash_checks"] = crash_summary

    report_path = out_dir / "selftest_report.json"
    report_path.write_text(
        json.dumps(report, indent=2, ensure_ascii=False) + "\n", encoding="utf-8"
    )
    if done_marker_dir is not None:
        write_selftest_done_marker(
            done_marker_dir,
            {
                "harness_version": HARNESS_VERSION,
                "token": token,
                "scenario": playbook.get("scenario"),
                "playbook": report.get("playbook"),
                "verdict": report.get("verdict"),
                "frames": list(frame_meta.keys()),
                "out_dir": str(out_dir.resolve()),
                "report_path": str(report_path.resolve()),
                "finished_at": time.time(),
            },
        )
    return report


def main(argv: Optional[List[str]] = None) -> int:
    ap = argparse.ArgumentParser(description="XZ1C scripted touch + multi-frame visual/telemetry self-test (v8)")
    ap.add_argument("--run-dir", type=Path)
    ap.add_argument("--out-dir", type=Path)
    ap.add_argument("--token")
    ap.add_argument("--playbook", type=Path)
    ap.add_argument(
        "--scenario",
        choices=(
            "default",
            "settings-brightness",
            "springboard-swipe",
            "metal-consumer-probe",
            "stage4-app-smoke",
            "display-sleep-wake",
            "stage5-multi-app-smoke",
            "stage6-multi-app-smoke",
            "stage7-multi-app-smoke",
            "stage7-apps-round2",
        ),
        default="default",
        help="Built-in v5/v6/v7 scenario playbook (ignored if --playbook is provided)",
    )
    ap.add_argument("--app1", help="Optional first_app override for multi-app scenarios")
    ap.add_argument("--app2", help="Optional second_app override for multi-app scenarios")
    ap.add_argument(
        "--probe-mode",
        choices=("lockscreen-poster", "builtin-app"),
        default="lockscreen-poster",
        help="Trigger mode for --scenario metal-consumer-probe",
    )
    ap.add_argument(
        "--scanout-timeout",
        type=float,
        default=135.0,
        help="Per-frame serial scanout timeout in seconds [10..600] (default 135.0; e.g. 240 for heavy 4-scanout apps)",
    )
    ap.add_argument("--bundle", type=Path, help="Optional trial bundle directory to check for screen_capture_after_seconds collisions")
    ap.add_argument("--com-port", default="COM12")
    ap.add_argument(
        "--dump-playbook",
        action="store_true",
        help="Print resolved playbook JSON to stdout and exit without touching any device",
    )
    args = ap.parse_args(argv)

    if args.playbook:
        pb = json.loads(args.playbook.read_text(encoding="utf-8"))
    elif args.scenario == "metal-consumer-probe":
        pb = playbook_metal_consumer_probe(probe_mode=args.probe_mode)
    else:
        sc_kwargs: Dict[str, Any] = {}
        if args.scenario in (
            "stage5-multi-app-smoke",
            "stage6-multi-app-smoke",
            "stage7-multi-app-smoke",
            "stage7-apps-round2",
        ):
            if args.app1:
                sc_kwargs["first_app"] = args.app1
            if args.app2:
                sc_kwargs["second_app"] = args.app2
        pb = get_scenario_playbook(args.scenario, **sc_kwargs)

    if args.dump_playbook:
        print(json.dumps(pb, indent=2, ensure_ascii=False))
        return 0

    if not (args.run_dir and args.out_dir and args.token):
        ap.error("--run-dir, --out-dir, and --token are required unless --dump-playbook is set")

    if not (10.0 <= args.scanout_timeout <= 600.0):
        raise GuardrailError(f"scanout_timeout out of range [10..600]: {args.scanout_timeout!r}")
    validate_no_screen_collision(args.run_dir, bundle_dir=args.bundle)
    binding = DeviceSafetyBinding(com_port=args.com_port)
    transport = SerialWorkerQueueTransport(args.run_dir, args.token, scanout_timeout_s=args.scanout_timeout)
    report = run_selftest(pb, args.token, binding, transport, args.out_dir, done_marker_dir=args.run_dir)
    print(json.dumps(report, indent=2, ensure_ascii=False))
    return 0 if report["verdict"] == "PASS" else 1


if __name__ == "__main__":
    raise SystemExit(main())
