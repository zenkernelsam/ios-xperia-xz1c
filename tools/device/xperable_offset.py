"""Dynamic -s offset calculation and drift telemetry for fastboot ABL patching."""
import os
import re

DEFAULT_DISTANCE = 0x00F45000
LINUXLOADER_CODE_OFFSET = 0x4880
DEFAULT_OFFSET = DEFAULT_DISTANCE + LINUXLOADER_CODE_OFFSET  # 0xf49880

MIN_DISTANCE = 0x00100000
MAX_DISTANCE = 0x10000000
PAGE_ALIGN = 0x1000

_RE_PATCHED = re.compile(
    r"LinuxLoader\s*@\s*0x([0-9a-fA-F]+)\s+patched\s+successfully\s*"
    r"\(usb\s+buff\s*@\s*0x([0-9a-fA-F]+),\s*distance\s*=\s*0x([0-9a-fA-F]+)\)"
)
_RE_BASE = re.compile(
    r"Got\s+LinuxLoader\s+base\s+addr\s+0x([0-9a-fA-F]+)\s*\(0x([0-9a-fA-F]+)\)"
)
_RE_TEST2 = re.compile(
    r"test2\s+succeeded:\s*distance\s*=\s*0x([0-9a-fA-F]+)\s*\+\s*0x([0-9a-fA-F]+)"
    r"(?:\s*\(offset\s+was\s+0x([0-9a-fA-F]+)\))?"
)
_RE_TEST3 = re.compile(
    r"test3\s+succeeded:\s*distance\s*=\s*0x([0-9a-fA-F]+),\s*hit\s+from\s+0x([0-9a-fA-F]+),"
    r"\s*base\s*=\s*0x([0-9a-fA-F]+)"
)
_RE_KV_LOADER = re.compile(r"LinuxLoader\s*=\s*0x([0-9a-fA-F]+)")
_RE_KV_USB_BUFF = re.compile(r"usb_buff\s*=\s*0x([0-9a-fA-F]+)")


def validate_distance(distance):
    if type(distance) is not int:
        raise ValueError("Distance must be an integer")
    if distance < MIN_DISTANCE or distance > MAX_DISTANCE:
        raise ValueError(
            f"Distance 0x{distance:x} outside safe bounds [0x{MIN_DISTANCE:x}, 0x{MAX_DISTANCE:x}]"
        )
    if distance % PAGE_ALIGN != 0:
        raise ValueError(f"Distance 0x{distance:x} is not 4KB aligned")
    return distance


def compute_patch_offset(linux_loader, usb_buff, code_offset=LINUXLOADER_CODE_OFFSET):
    if type(linux_loader) is not int or type(usb_buff) is not int or type(code_offset) is not int:
        raise ValueError("Addresses and code_offset must be integers")
    if linux_loader <= usb_buff:
        raise ValueError(
            f"LinuxLoader 0x{linux_loader:x} must be greater than usb_buff 0x{usb_buff:x}"
        )
    if code_offset < 0 or code_offset >= 0x100000:
        raise ValueError(f"code_offset 0x{code_offset:x} out of range")
    distance = validate_distance(linux_loader - usb_buff)
    if distance == DEFAULT_DISTANCE and code_offset == LINUXLOADER_CODE_OFFSET:
        return DEFAULT_OFFSET
    return distance + code_offset


def offset_from_distance(distance, code_offset=LINUXLOADER_CODE_OFFSET):
    validate_distance(distance)
    if type(code_offset) is not int or code_offset < 0 or code_offset >= 0x100000:
        raise ValueError(f"code_offset 0x{code_offset:x} out of range")
    if distance == DEFAULT_DISTANCE and code_offset == LINUXLOADER_CODE_OFFSET:
        return DEFAULT_OFFSET
    return distance + code_offset


def parse_xperable_output(text):
    """Parse LinuxLoader/usb_buff/distance telemetry from xperable.exe stdout."""
    text = text or ""
    info = {
        "linux_loader": None,
        "usb_buff": None,
        "distance": None,
        "computed_offset": None,
        "drifted": False,
        "drift_bytes": 0,
        "source": None,
    }

    m = _RE_PATCHED.search(text)
    if m:
        ll = int(m.group(1), 16)
        ub = int(m.group(2), 16)
        dist = int(m.group(3), 16)
        info.update(
            linux_loader=f"0x{ll:08x}",
            usb_buff=f"0x{ub:08x}",
            distance=f"0x{dist:08x}",
            drifted=(dist != DEFAULT_DISTANCE),
            drift_bytes=dist - DEFAULT_DISTANCE,
            source="test4_patched",
        )
        try:
            info["computed_offset"] = f"0x{compute_patch_offset(ll, ub):x}"
        except ValueError as exc:
            info["bounds_error"] = str(exc)
        return info

    m_ll = _RE_KV_LOADER.search(text)
    m_ub = _RE_KV_USB_BUFF.search(text)
    if m_ll and m_ub:
        ll = int(m_ll.group(1), 16)
        ub = int(m_ub.group(1), 16)
        dist = ll - ub
        info.update(
            linux_loader=f"0x{ll:08x}",
            usb_buff=f"0x{ub:08x}",
            distance=f"0x{dist:08x}" if dist >= 0 else f"-0x{-dist:x}",
            drifted=(dist != DEFAULT_DISTANCE),
            drift_bytes=dist - DEFAULT_DISTANCE,
            source="kv_addresses",
        )
        try:
            info["computed_offset"] = f"0x{compute_patch_offset(ll, ub):x}"
        except ValueError as exc:
            info["bounds_error"] = str(exc)
        return info

    m2 = _RE_TEST2.search(text)
    if m2:
        base_dist = int(m2.group(1), 16)
        extra = int(m2.group(2), 16)
        raw_dist = base_dist + extra
        aligned_dist = raw_dist & ~(PAGE_ALIGN - 1)
        info.update(
            distance=f"0x{aligned_dist:08x}",
            raw_probe_distance=f"0x{raw_dist:08x}",
            drifted=(aligned_dist != DEFAULT_DISTANCE),
            drift_bytes=aligned_dist - DEFAULT_DISTANCE,
            source="test2_probe",
        )
        try:
            info["computed_offset"] = f"0x{offset_from_distance(aligned_dist):x}"
        except ValueError as exc:
            info["bounds_error"] = str(exc)
        return info

    m3 = _RE_TEST3.search(text)
    if m3:
        raw_dist = int(m3.group(1), 16)
        aligned_dist = raw_dist & ~(PAGE_ALIGN - 1)
        info.update(
            distance=f"0x{aligned_dist:08x}",
            raw_probe_distance=f"0x{raw_dist:08x}",
            drifted=(aligned_dist != DEFAULT_DISTANCE),
            drift_bytes=aligned_dist - DEFAULT_DISTANCE,
            source="test3_probe",
        )
        try:
            info["computed_offset"] = f"0x{offset_from_distance(aligned_dist):x}"
        except ValueError as exc:
            info["bounds_error"] = str(exc)
        return info

    mb = _RE_BASE.search(text)
    if mb:
        info["linux_loader"] = f"0x{int(mb.group(1), 16):08x}"
        info["source"] = "linuxloader_base_only"
    return info


def resolve_patch_offset(override_hex=None, probe_text=None, env=None):
    """Resolve validated -s hex offset from override, probe output, or default."""
    env_map = os.environ if env is None else env
    raw_override = override_hex if override_hex is not None else env_map.get("LILAC_XPERABLE_OFFSET")
    if raw_override is not None and str(raw_override).strip():
        text = str(raw_override).strip()
        if not re.fullmatch(r"0x[0-9a-fA-F]+", text):
            raise ValueError(f"Invalid hex offset override: {text!r}")
        value = int(text, 16)
        distance = value - LINUXLOADER_CODE_OFFSET
        validate_distance(distance)
        return f"0x{value:x}", {
            "mode": "override",
            "offset": f"0x{value:x}",
            "distance": f"0x{distance:08x}",
            "drifted": distance != DEFAULT_DISTANCE,
            "drift_bytes": distance - DEFAULT_DISTANCE,
        }

    if probe_text:
        parsed = parse_xperable_output(probe_text)
        if parsed.get("computed_offset"):
            return parsed["computed_offset"], {
                "mode": "dynamic_probe",
                "offset": parsed["computed_offset"],
                **parsed,
            }
        if parsed.get("bounds_error"):
            raise ValueError(parsed["bounds_error"])

    return f"0x{DEFAULT_OFFSET:x}", {
        "mode": "default",
        "offset": f"0x{DEFAULT_OFFSET:x}",
        "distance": f"0x{DEFAULT_DISTANCE:08x}",
        "drifted": False,
        "drift_bytes": 0,
    }
