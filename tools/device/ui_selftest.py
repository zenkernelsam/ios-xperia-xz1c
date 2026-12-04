#!/usr/bin/env python3
"""Scripted touch (tap/swipe/key) + multi-frame scanout + pixel-diff visual
self-test harness for Sony Xperia XZ1 Compact (lilac / SO-02K).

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
from pathlib import Path
import re
import time
from typing import Any, Callable, Dict, List, Optional, Tuple

from PIL import Image, ImageDraw

from policy import PID, SERIAL, VID
from serial_worker import is_allowed_command

PANEL_W = 720
PANEL_H = 1280
POWER_KEY_MAX_MS = 500
NON_POWER_KEY_MAX_MS = 2000
MAX_SCANOUT_FRAMES = 4
EXPECTED_PON = "0x06"
COM_PORT_RE = re.compile(r"^COM(\d+)$", re.IGNORECASE)
TOKEN_RE = re.compile(r"^[0-9a-f]{16}$")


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
    elif action in ("wait_boot_ready", "sleep"):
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
        step_to_wire_command(step, token)
    if scanout_count > MAX_SCANOUT_FRAMES:
        raise GuardrailError(
            f"Playbook requests {scanout_count} scanouts, exceeding limit {MAX_SCANOUT_FRAMES}"
        )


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

    def send_command(self, cmd: str) -> None:
        raise NotImplementedError

    def capture_scanout(self, frame_index: int, label: str, out_png: Path) -> Path:
        raise NotImplementedError


class SerialWorkerQueueTransport(BaseSelftestTransport):
    """Live transport routing strictly through serial_worker.py JSONL queue & raw log."""

    def __init__(self, run_dir: Path, token: str, scanout_timeout_s: float = 135.0, require_rmi4: bool = True):
        self.run_dir = Path(run_dir)
        self.token = token
        self.command_file = self.run_dir / "serial-commands.jsonl"
        self.raw_log = self.run_dir / "serial.raw.log"
        self.scanout_timeout_s = float(scanout_timeout_s)
        self.require_rmi4 = bool(require_rmi4)

    def wait_boot_ready(self, timeout_s: float) -> bool:
        deadline = time.monotonic() + timeout_s
        marker = f"SWEET LOOP LIVE proto=1 token={self.token}".encode("ascii")
        rmi4_marker = b"SWEET RMI4: F12 page="
        while time.monotonic() < deadline:
            if self.raw_log.is_file():
                raw = self.raw_log.read_bytes()
                if marker in raw and (not self.require_rmi4 or rmi4_marker in raw):
                    return True
            time.sleep(0.5)
        return False

    def send_command(self, cmd: str) -> None:
        if not is_allowed_command(cmd, self.token):
            raise GuardrailError(f"Disallowed command: {cmd!r}")
        with self.command_file.open("a", encoding="utf-8") as f:
            f.write(json.dumps({"command": cmd}) + "\n")
            f.flush()

    def capture_scanout(self, frame_index: int, label: str, out_png: Path) -> Path:
        import scanout_snapshot as sc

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


def run_selftest(
    playbook: Dict[str, Any],
    token: str,
    binding: DeviceSafetyBinding,
    transport: BaseSelftestTransport,
    out_dir: Path,
    sleep_fn: Callable[[float], None] = time.sleep,
) -> Dict[str, Any]:
    validate_playbook(playbook, token, binding)
    out_dir = Path(out_dir)
    out_dir.mkdir(parents=True, exist_ok=True)

    commands_sent: List[str] = []
    captured: Dict[str, Path] = {}
    captured_order: List[Tuple[str, Path]] = []
    frame_meta: Dict[str, Dict[str, Any]] = {}
    frame_idx = 0

    for step in playbook["steps"]:
        action = step["action"]
        if action == "wait_boot_ready":
            if not transport.wait_boot_ready(float(step.get("timeout_s", 120))):
                raise TimeoutError("Device did not reach SWEET LOOP LIVE within timeout")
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

    verdict = "PASS" if not failures else "FAIL"
    banner = (
        f"open_diff={checks.get('home_before_vs_app_opened_diff_pct', 'n/a')}% "
        f"home_sim={checks.get('home_before_vs_home_after_similarity_pct', 'n/a')}% "
        f"frames={len(captured_order)}"
    )
    sheet_path = out_dir / "selftest_contact_sheet.png"
    if captured_order:
        build_contact_sheet(captured_order, sheet_path, banner, verdict)

    report = {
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
    (out_dir / "selftest_report.json").write_text(
        json.dumps(report, indent=2, ensure_ascii=False) + "\n", encoding="utf-8"
    )
    return report


def main(argv: Optional[List[str]] = None) -> int:
    ap = argparse.ArgumentParser(description="XZ1C scripted touch + multi-frame visual self-test")
    ap.add_argument("--run-dir", type=Path, required=True)
    ap.add_argument("--out-dir", type=Path, required=True)
    ap.add_argument("--token", required=True)
    ap.add_argument("--playbook", type=Path)
    ap.add_argument("--com-port", default="COM12")
    args = ap.parse_args(argv)
    pb = json.loads(args.playbook.read_text(encoding="utf-8")) if args.playbook else default_selftest_playbook()
    binding = DeviceSafetyBinding(com_port=args.com_port)
    transport = SerialWorkerQueueTransport(args.run_dir, args.token)
    report = run_selftest(pb, args.token, binding, transport, args.out_dir)
    print(json.dumps(report, indent=2, ensure_ascii=False))
    return 0 if report["verdict"] == "PASS" else 1


if __name__ == "__main__":
    raise SystemExit(main())
