#!/usr/bin/env python3
"""Offline EL0 userspace fault parser and structured crash triager for lilac serial logs.

Zero external dependencies (Python 3.12 stdlib only).
Extracts structured fault signatures from `serial.raw.log`:
  - LILAC_FAULT_EXIT / ELDEN_FAULT_EXIT (+ _REASON / _THROW companions)
  - ARM64 ESR_EL1 / FAR_EL1 / PC / LR register dumps
  - SWEET EXCEPTION ObjC observer & SWEET METAL missing selector records
  - CRASH <proc> / OSReason / XPC extension check-in timeout lines
  - dyld library/symbol/mach-o load errors
  - memorystatus / Jetsam kills & AMFI / CS_KILL code-signing terminations
  - Mach EXC_* & POSIX SIG* crash lines
"""
from __future__ import annotations

import argparse
import json
import re
import sys
from collections import Counter
from pathlib import Path
from typing import Any

SCHEMA_VERSION = 1
NULL_PAGE_CEILING = 0x10000

ESR_EC_NAMES: dict[int, str] = {
    0x00: "UNKNOWN_OR_ILLEGAL",
    0x0E: "ILLEGAL_EXECUTION_STATE",
    0x15: "SVC64",
    0x20: "INSN_ABORT_EL0",
    0x21: "INSN_ABORT_EL1",
    0x22: "PC_ALIGNMENT_FAULT",
    0x24: "DATA_ABORT_EL0",
    0x25: "DATA_ABORT_EL1",
    0x26: "SP_ALIGNMENT_FAULT",
    0x2C: "FP_TRAP_AARCH64",
    0x30: "BREAKPOINT_EL0",
    0x32: "SOFTWARE_STEP_EL0",
    0x34: "WATCHPOINT_EL0",
    0x3C: "BRK_INSN_AARCH64",
}

FSC_NAMES: dict[int, str] = {
    0x00: "ADDR_SIZE_L0",
    0x01: "ADDR_SIZE_L1",
    0x02: "ADDR_SIZE_L2",
    0x03: "ADDR_SIZE_L3",
    0x04: "TRANSLATION_L0",
    0x05: "TRANSLATION_L1",
    0x06: "TRANSLATION_L2",
    0x07: "TRANSLATION_L3",
    0x09: "ACCESS_FLAG_L1",
    0x0A: "ACCESS_FLAG_L2",
    0x0B: "ACCESS_FLAG_L3",
    0x0D: "PERMISSION_L1",
    0x0E: "PERMISSION_L2",
    0x0F: "PERMISSION_L3",
    0x10: "SYNC_EXTERNAL_ABORT",
    0x21: "ALIGNMENT_FAULT",
}

SIGNAL_NAMES: dict[int, str] = {
    4: "SIGILL",
    5: "SIGTRAP",
    6: "SIGABRT",
    7: "SIGEMT",
    8: "SIGFPE",
    9: "SIGKILL",
    10: "SIGBUS",
    11: "SIGSEGV",
    12: "SIGSYS",
}

RE_FAULT_EXIT = re.compile(
    r"(?P<prefix>LILAC|ELDEN)_FAULT_EXIT\s+p(?P<pid>\d+)\s+(?P<proc>\S+)\s+sig(?P<sig>\d+)\s+"
    r"PC(?P<pc>[0-9a-fA-F]+)\s+LR(?P<lr>[0-9a-fA-F]+)\s+"
    r"E(?P<esr>[0-9a-fA-F]+)\s+F(?P<far>[0-9a-fA-F]+)\s+"
    r"\+(?P<slide>[0-9a-fA-F]+)\s+bt(?P<bt>.*)"
)
RE_FAULT_REASON = re.compile(r"(?P<prefix>LILAC|ELDEN)_FAULT_REASON\s+p(?P<pid>\d+)\s+(?P<text>.+)")
RE_FAULT_THROW = re.compile(r"(?P<prefix>LILAC|ELDEN)_FAULT_THROW\s+p(?P<pid>\d+)\s+(?P<text>.+)")
RE_SWEET_EXC_BEGIN = re.compile(
    r'SWEET EXCEPTION begin call=(\d+) class=(\S+) name="([^"]*)"(?: reason="([^"]*)")?'
)
RE_SWEET_EXC_DETAIL = re.compile(r'SWEET EXCEPTION detail call=(\d+) reason="([^"]*)"')
RE_SWEET_METAL_MISSING = re.compile(
    r"SWEET METAL missing class=(\S+) selector=(\S+) original_exception=1"
)
RE_CRASH_LINE = re.compile(
    r"\bCRASH\s+(?P<proc>[A-Za-z0-9._-]+)(?:\[(?P<pid>\d+)\])?\s+(?P<detail>.+)"
)
RE_DYLD_ERR = re.compile(
    r"\bdyld(?:\[(?P<pid>\d+)\])?:\s*(?P<detail>(?:Library not loaded|Symbol not found|missing symbol|malformed mach-o|image not found|could not load).+)",
    re.IGNORECASE,
)
RE_JETSAM = re.compile(
    r"(?:memorystatus:\s*killing_\S+\s+pid\s+(?P<pid>\d+)\s+\[(?P<proc>[^\]]+)\]|jetsam.*pid[= ]+(?P<pid2>\d+))",
    re.IGNORECASE,
)
RE_AMFI_CS = re.compile(
    r"(?:AMFI|CS_KILL|CODE_SIGNING)[^\r\n]*?(?:pid[=: ]+(?P<pid>\d+))?[^\r\n]*?(?P<proc>[A-Za-z0-9._-]+\[\d+\])?",
    re.IGNORECASE,
)
RE_REG_DUMP = re.compile(
    r"(?:ESR_EL1|esr)[=:\s]+0x(?P<esr>[0-9a-fA-F]+).*?(?:FAR_EL1|far)[=:\s]+0x(?P<far>[0-9a-fA-F]+)"
    r"(?:.*?(?:PC|pc)[=:\s]+0x(?P<pc>[0-9a-fA-F]+))?(?:.*?(?:LR|lr)[=:\s]+0x(?P<lr>[0-9a-fA-F]+))?"
)
RE_POSIX_MACH = re.compile(
    r"(?P<proc>[A-Za-z0-9._-]+)\[(?P<pid>\d+)\][^\r\n]*?"
    r"(?P<kind>EXC_BAD_ACCESS|EXC_CRASH|EXC_BREAKPOINT|EXC_BAD_INSTRUCTION|EXC_GUARD|EXC_RESOURCE|SIGSEGV|SIGBUS|SIGABRT|SIGILL|SIGTRAP|SIGKILL)"
)


def decode_esr_el1(esr: int) -> dict[str, Any]:
    ec = (esr >> 26) & 0x3F
    il = (esr >> 25) & 0x1
    iss = esr & 0x1FFFFFF
    info: dict[str, Any] = {
        "raw": f"0x{esr:08x}",
        "ec": f"0x{ec:02x}",
        "ec_name": ESR_EC_NAMES.get(ec, f"EC_0x{ec:02x}"),
        "il32": bool(il),
        "iss": f"0x{iss:07x}",
    }
    if ec in (0x20, 0x21, 0x24, 0x25):
        fsc = iss & 0x3F
        info["fsc"] = f"0x{fsc:02x}"
        info["fsc_name"] = FSC_NAMES.get(fsc, f"FSC_0x{fsc:02x}")
        if ec in (0x24, 0x25):
            info["write_not_read"] = bool((iss >> 6) & 0x1)
    return info


def slice_live_scope(text: str, token: str | None) -> tuple[str, int, bool]:
    if not token:
        return text, 1, False
    start_marker = f"SWEET LOOP LIVE proto=1 token={token}"
    end_marker = f"SWEET LOOP ACK FASTBOOT token={token}"
    start_idx = text.find(start_marker)
    if start_idx < 0:
        return "", 1, False
    end_idx = text.find(end_marker, start_idx)
    scoped = text[start_idx:end_idx] if end_idx >= 0 else text[start_idx:]
    base_line = text[:start_idx].count("\n") + 1
    return scoped, base_line, True


def classify_el0_trap(esr: int, far: int, sig: int, reason: str = "") -> str:
    ec = (esr >> 26) & 0x3F
    if "unrecognized selector" in reason.lower():
        return "objc_unrecognized_selector"
    if ec == 0x24:
        return "el0_null_deref" if far < NULL_PAGE_CEILING else "el0_data_abort"
    if ec == 0x20:
        return "el0_null_deref" if far < NULL_PAGE_CEILING else "el0_insn_abort"
    if ec == 0x3C or sig == 5:
        return "el0_brk_trap"
    if sig == 6 or "uncaught exception" in reason.lower():
        return "objc_uncaught_exception"
    if sig == 9:
        return "jetsam_memory_kill"
    return "posix_signal_crash"


def triage_log(text: str, token: str | None = None) -> dict[str, Any]:
    scoped, base_line, scoped_ok = slice_live_scope(text, token)
    lines = scoped.splitlines() if scoped else []
    events: list[dict[str, Any]] = []
    last_exit_by_pid: dict[int, dict[str, Any]] = {}
    last_sweet_exc_by_call: dict[int, dict[str, Any]] = {}

    for offset, raw in enumerate(lines):
        line_no = base_line + offset
        line = raw.strip()
        if not line:
            continue

        m_exit = RE_FAULT_EXIT.search(line)
        if m_exit:
            pid = int(m_exit.group("pid"))
            sig = int(m_exit.group("sig"))
            pc = int(m_exit.group("pc"), 16)
            lr = int(m_exit.group("lr"), 16)
            esr = int(m_exit.group("esr"), 16)
            far = int(m_exit.group("far"), 16)
            slide = int(m_exit.group("slide"), 16)
            bt = [f"0x{int(tok, 16):x}" for tok in m_exit.group("bt").split() if re.fullmatch(r"[0-9a-fA-F]+", tok)]
            esr_dec = decode_esr_el1(esr)
            bucket = classify_el0_trap(esr, far, sig)
            ev: dict[str, Any] = {
                "line_no": line_no,
                "source_kind": f"{m_exit.group('prefix').lower()}_fault_exit",
                "bucket": bucket,
                "procname": m_exit.group("proc"),
                "pid": pid,
                "signal": sig,
                "signal_name": SIGNAL_NAMES.get(sig, f"SIG{sig}"),
                "mach_exception": None,
                "esr": f"0x{esr:08x}",
                "esr_decoded": esr_dec,
                "far": f"0x{far:x}",
                "pc": f"0x{pc:x}",
                "lr": f"0x{lr:x}",
                "slide": f"0x{slide:x}",
                "backtrace": bt,
                "reason": None,
                "throw_text": None,
                "raw_line": line,
            }
            events.append(ev)
            last_exit_by_pid[pid] = ev
            continue

        m_reason = RE_FAULT_REASON.search(line)
        if m_reason:
            pid = int(m_reason.group("pid"))
            reason_txt = m_reason.group("text").strip()
            if pid in last_exit_by_pid:
                ev = last_exit_by_pid[pid]
                ev["reason"] = reason_txt
                ev["bucket"] = classify_el0_trap(
                    int(ev["esr"], 16), int(ev["far"], 16), ev["signal"], reason_txt
                )
            continue

        m_throw = RE_FAULT_THROW.search(line)
        if m_throw:
            pid = int(m_throw.group("pid"))
            if pid in last_exit_by_pid:
                last_exit_by_pid[pid]["throw_text"] = m_throw.group("text").strip()
            continue

        m_metal = RE_SWEET_METAL_MISSING.search(line)
        if m_metal:
            events.append(
                {
                    "line_no": line_no,
                    "source_kind": "sweet_metal_missing",
                    "bucket": "objc_unrecognized_selector",
                    "procname": "unknown",
                    "pid": None,
                    "signal": None,
                    "signal_name": None,
                    "mach_exception": "NSInvalidArgumentException",
                    "esr": None,
                    "esr_decoded": None,
                    "far": None,
                    "pc": None,
                    "lr": None,
                    "slide": None,
                    "backtrace": [],
                    "reason": f"-[{m_metal.group(1)} {m_metal.group(2)}]",
                    "throw_text": None,
                    "raw_line": line,
                }
            )
            continue

        m_exc = RE_SWEET_EXC_BEGIN.search(line)
        if m_exc:
            call = int(m_exc.group(1))
            reason_txt = m_exc.group(4) or ""
            bucket = (
                "objc_unrecognized_selector"
                if "unrecognized selector" in reason_txt.lower()
                else "objc_uncaught_exception"
            )
            ev = {
                "line_no": line_no,
                "source_kind": "sweet_exception",
                "bucket": bucket,
                "procname": "AegirPoster" if "|AegirPoster|" in line else "unknown",
                "pid": None,
                "signal": 6,
                "signal_name": "SIGABRT",
                "mach_exception": m_exc.group(3),
                "esr": None,
                "esr_decoded": None,
                "far": None,
                "pc": None,
                "lr": None,
                "slide": None,
                "backtrace": [],
                "reason": reason_txt or None,
                "throw_text": None,
                "raw_line": line,
            }
            events.append(ev)
            last_sweet_exc_by_call[call] = ev
            continue

        m_exc_det = RE_SWEET_EXC_DETAIL.search(line)
        if m_exc_det:
            call = int(m_exc_det.group(1))
            reason_txt = m_exc_det.group(2)
            if call in last_sweet_exc_by_call:
                ev = last_sweet_exc_by_call[call]
                ev["reason"] = reason_txt
                if "unrecognized selector" in reason_txt.lower():
                    ev["bucket"] = "objc_unrecognized_selector"
            continue

        m_crash = RE_CRASH_LINE.search(line)
        if m_crash:
            detail = m_crash.group("detail").strip()
            lower = detail.lower()
            if "extension check-in timeout" in lower or "reason ns 7 code 0x3" in lower:
                bucket = "xpc_extension_timeout"
            elif "code signing" in lower or "cs_kill" in lower:
                bucket = "codesign_amfi_kill"
            else:
                bucket = "posix_signal_crash"
            events.append(
                {
                    "line_no": line_no,
                    "source_kind": "crash_summary",
                    "bucket": bucket,
                    "procname": m_crash.group("proc"),
                    "pid": int(m_crash.group("pid")) if m_crash.group("pid") else None,
                    "signal": None,
                    "signal_name": None,
                    "mach_exception": None,
                    "esr": None,
                    "esr_decoded": None,
                    "far": None,
                    "pc": None,
                    "lr": None,
                    "slide": None,
                    "backtrace": [],
                    "reason": detail,
                    "throw_text": None,
                    "raw_line": line,
                }
            )
            continue

        m_dyld = RE_DYLD_ERR.search(line)
        if m_dyld:
            events.append(
                {
                    "line_no": line_no,
                    "source_kind": "dyld_error",
                    "bucket": "dyld_link_failure",
                    "procname": "dyld",
                    "pid": int(m_dyld.group("pid")) if m_dyld.group("pid") else None,
                    "signal": 6,
                    "signal_name": "SIGABRT",
                    "mach_exception": "EXC_CRASH",
                    "esr": None,
                    "esr_decoded": None,
                    "far": None,
                    "pc": None,
                    "lr": None,
                    "slide": None,
                    "backtrace": [],
                    "reason": m_dyld.group("detail").strip(),
                    "throw_text": None,
                    "raw_line": line,
                }
            )
            continue

        m_jet = RE_JETSAM.search(line)
        if m_jet:
            pid_str = m_jet.group("pid") or m_jet.group("pid2")
            events.append(
                {
                    "line_no": line_no,
                    "source_kind": "jetsam",
                    "bucket": "jetsam_memory_kill",
                    "procname": m_jet.group("proc") or "unknown",
                    "pid": int(pid_str) if pid_str else None,
                    "signal": 9,
                    "signal_name": "SIGKILL",
                    "mach_exception": "EXC_RESOURCE",
                    "esr": None,
                    "esr_decoded": None,
                    "far": None,
                    "pc": None,
                    "lr": None,
                    "slide": None,
                    "backtrace": [],
                    "reason": line,
                    "throw_text": None,
                    "raw_line": line,
                }
            )
            continue

        m_amfi = RE_AMFI_CS.search(line)
        if m_amfi and any(tok in line.upper() for tok in ("CS_KILL", "CODE_SIGNING", "AMFI: KILL", "AMFI: DENY")):
            proc_field = m_amfi.group("proc") or "unknown"
            proc_name = proc_field.split("[", 1)[0]
            pid_val = int(m_amfi.group("pid")) if m_amfi.group("pid") else None
            if pid_val is None and "[" in proc_field and proc_field.endswith("]"):
                pid_val = int(proc_field.split("[", 1)[1][:-1])
            events.append(
                {
                    "line_no": line_no,
                    "source_kind": "codesign_amfi",
                    "bucket": "codesign_amfi_kill",
                    "procname": proc_name,
                    "pid": pid_val,
                    "signal": 9,
                    "signal_name": "SIGKILL",
                    "mach_exception": "EXC_CRASH",
                    "esr": None,
                    "esr_decoded": None,
                    "far": None,
                    "pc": None,
                    "lr": None,
                    "slide": None,
                    "backtrace": [],
                    "reason": line,
                    "throw_text": None,
                    "raw_line": line,
                }
            )
            continue

        m_reg = RE_REG_DUMP.search(line)
        if m_reg:
            esr = int(m_reg.group("esr"), 16)
            far = int(m_reg.group("far"), 16)
            pc = int(m_reg.group("pc"), 16) if m_reg.group("pc") else None
            lr = int(m_reg.group("lr"), 16) if m_reg.group("lr") else None
            events.append(
                {
                    "line_no": line_no,
                    "source_kind": "arm64_reg_dump",
                    "bucket": classify_el0_trap(esr, far, 11),
                    "procname": "unknown",
                    "pid": None,
                    "signal": 11,
                    "signal_name": "SIGSEGV",
                    "mach_exception": "EXC_BAD_ACCESS",
                    "esr": f"0x{esr:08x}",
                    "esr_decoded": decode_esr_el1(esr),
                    "far": f"0x{far:x}",
                    "pc": f"0x{pc:x}" if pc is not None else None,
                    "lr": f"0x{lr:x}" if lr is not None else None,
                    "slide": None,
                    "backtrace": [],
                    "reason": None,
                    "throw_text": None,
                    "raw_line": line,
                }
            )
            continue

        m_pm = RE_POSIX_MACH.search(line)
        if m_pm:
            kind = m_pm.group("kind")
            if kind in ("EXC_BREAKPOINT", "SIGTRAP"):
                bucket = "el0_brk_trap"
            elif kind in ("EXC_RESOURCE", "SIGKILL"):
                bucket = "jetsam_memory_kill"
            elif kind == "SIGABRT":
                bucket = "objc_uncaught_exception"
            else:
                bucket = "posix_signal_crash"
            events.append(
                {
                    "line_no": line_no,
                    "source_kind": "posix_mach_crash",
                    "bucket": bucket,
                    "procname": m_pm.group("proc"),
                    "pid": int(m_pm.group("pid")),
                    "signal": None,
                    "signal_name": kind if kind.startswith("SIG") else None,
                    "mach_exception": kind if kind.startswith("EXC_") else None,
                    "esr": None,
                    "esr_decoded": None,
                    "far": None,
                    "pc": None,
                    "lr": None,
                    "slide": None,
                    "backtrace": [],
                    "reason": line,
                    "throw_text": None,
                    "raw_line": line,
                }
            )

    bucket_counts = Counter(ev["bucket"] for ev in events)
    process_counts = Counter(ev["procname"] for ev in events)
    grouped: dict[tuple[str, str, str], dict[str, Any]] = {}
    for ev in events:
        sig_key = (
            f"{ev['esr_decoded']['ec_name']}:{ev['far']}"
            if ev["esr_decoded"]
            else (ev["reason"] or ev["mach_exception"] or ev["signal_name"] or ev["bucket"])[:80]
        )
        key = (ev["bucket"], ev["procname"], sig_key)
        if key not in grouped:
            grouped[key] = {
                "bucket": ev["bucket"],
                "procname": ev["procname"],
                "signature": sig_key,
                "count": 0,
                "first_line_no": ev["line_no"],
                "sample_pc": ev["pc"],
                "sample_lr": ev["lr"],
                "sample_far": ev["far"],
                "sample_esr": ev["esr"],
                "sample_reason": ev["reason"],
            }
        grouped[key]["count"] += 1

    return {
        "schema_version": SCHEMA_VERSION,
        "scoped_by_token": scoped_ok,
        "token": token,
        "total_events": len(events),
        "bucket_counts": dict(sorted(bucket_counts.items())),
        "process_counts": dict(sorted(process_counts.items())),
        "signature_groups": sorted(
            grouped.values(), key=lambda row: (-row["count"], row["first_line_no"])
        ),
        "events": events,
    }


def main(argv: list[str] | None = None) -> int:
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--log", type=Path, required=True, help="Path to serial.raw.log")
    ap.add_argument("--token", type=str, default=None, help="Optional 16-hex flight token to scope LIVE..ACK")
    ap.add_argument("--output", type=Path, default=None, help="Optional JSON output path")
    args = ap.parse_args(argv)

    text = args.log.read_text(encoding="ascii", errors="replace")
    report = triage_log(text, token=args.token)
    payload = json.dumps(report, indent=2) + "\n"
    if args.output:
        args.output.write_text(payload, encoding="utf-8")
    else:
        sys.stdout.write(payload)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
