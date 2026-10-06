"""Minimal PE import-table inspection — no third-party deps.

Used by adapter preflight to explain *why* a binary cannot launch:
when the OS loader fails (exit >= 0xC0000000, e.g. 0xC0000135
STATUS_DLL_NOT_FOUND) we list the imported DLLs that cannot be
resolved from the exe directory, the augmented PATH, or System32.
"""

from __future__ import annotations

import os
import struct
from pathlib import Path


def pe_imported_dlls(path: Path) -> list[str]:
    """Return the DLL names in the PE import descriptor table."""
    data = Path(path).read_bytes()
    if len(data) < 0x40 or data[:2] != b"MZ":
        return []
    pe = struct.unpack_from("<I", data, 0x3C)[0]
    if data[pe:pe + 4] != b"PE\0\0":
        return []
    coff = pe + 4
    nsec = struct.unpack_from("<H", data, coff + 2)[0]
    opt_size = struct.unpack_from("<H", data, coff + 16)[0]
    opt = coff + 20
    magic = struct.unpack_from("<H", data, opt)[0]
    dd = opt + (112 if magic == 0x20B else 96)      # PE32+ / PE32
    imp_rva, _ = struct.unpack_from("<II", data, dd + 8)   # dir[1] = import
    if not imp_rva:
        return []
    secs = []
    soff = opt + opt_size
    for i in range(nsec):
        o = soff + i * 40
        vsize, vaddr, _rsize, rptr = struct.unpack_from("<IIII", data, o + 8)
        secs.append((vaddr, vsize, rptr))

    def rva2off(rva: int) -> int | None:
        for va, vs, rp in secs:
            if va <= rva < va + vs:
                return rp + (rva - va)
        return None

    out: list[str] = []
    o = rva2off(imp_rva)
    if o is None:
        return out
    while True:
        ilt, _ts, _fc, name_rva, _iat = struct.unpack_from("<IIIII", data, o)
        if ilt == 0 and name_rva == 0:
            break
        no = rva2off(name_rva)
        if no is not None:
            end = data.index(b"\0", no)
            out.append(data[no:end].decode("ascii", "replace"))
        o += 20
    return out


def _search_dirs(exe: Path, extra_path: list[str] | None) -> list[Path]:
    dirs = [exe.parent]
    dirs += [Path(p) for p in (extra_path or [])]
    dirs += [Path(p) for p in os.environ.get("PATH", "").split(os.pathsep)
             if p]
    sysroot = os.environ.get("SystemRoot", r"C:\Windows")
    dirs += [Path(sysroot) / "System32", Path(sysroot) / "SysWOW64"]
    return dirs


def unresolved_imports(exe: Path,
                       extra_path: list[str] | None = None) -> list[str]:
    """Imported DLLs not findable in the exe dir, extra_path, PATH or
    System32. `api-ms-win-*` names resolve through the UCRT/Windows
    contract even when no literal file is enumerated, so an empty
    result means "imports satisfiable", not a guarantee of launch."""
    names = pe_imported_dlls(exe)
    if not names:
        return []
    dirs = _search_dirs(Path(exe), extra_path)
    missing = []
    for name in names:
        probe = name.lower()
        found = any((d / name).exists() or (d / probe).exists()
                    for d in dirs)
        if not found:
            missing.append(name)
    return missing


def pe_machine(path: Path) -> int | None:
    """COFF machine field: 0x8664=x64, 0xAA64=arm64, 0x14C=x86."""
    try:
        data = Path(path).read_bytes()[:0x10000]
        pe = struct.unpack_from("<I", data, 0x3C)[0]
        if data[pe:pe + 4] != b"PE\0\0":
            return None
        return struct.unpack_from("<H", data, pe + 4)[0]
    except Exception:
        return None


_ARCH_HINTS = {
    0x8664: ("x86_64", "x64", "amd64", "x86-64"),
    0xAA64: ("aarch64", "arm64"),
    0x14C:  ("i686", "x86", "i386", "win32"),
}

# extra arch tokens that are never wanted — a dir containing one is
# foreign to every machine above (e.g. armv7/mips/riscv target runtimes
# inside a host x86_64 toolchain tree)
_FOREIGN_EXTRA = ("armv7", "armv6", "arm32", "aarch32", "armhf",
                  "mips", "riscv", "ppc", "powerpc", "i586", "i486")


def _arch_ok(dirpath: str, machine: int | None) -> bool:
    """True when the dir looks compatible with the exe's machine.

    Substring trap: "x86" is inside "x86_64". A foreign token only
    disqualifies a dir when it is NOT contained in a wanted token that
    already matched — so x64 exes accept `x86_64-mingw32\\bin` while
    x86 exes reject it, and every arch rejects `aarch64`."""
    if machine is None:
        return True
    p = dirpath.replace("/", "\\").lower()
    wanted = _ARCH_HINTS.get(machine)
    if not wanted:
        return True
    foreign = ({t for m, ts in _ARCH_HINTS.items() if m != machine
                for t in ts}
               | {t for t in _FOREIGN_EXTRA if t not in wanted})
    matched = [w for w in wanted if w in p]
    foreign_hits = [f for f in foreign
                    if f in p and not any(f in w for w in matched)]
    if foreign_hits:
        return False
    return bool(matched) or not foreign


def suggest_runtime_dirs(exe: Path, names: list[str],
                         roots: list[Path] | None = None) -> dict[str, str]:
    """Search plausible toolchain dirs for missing DLL names.

    Looks at `<each ancestor of exe>/.tools` — the project-local tools
    convention — and returns {dll_name: dir_containing_it}. When a DLL
    exists in several dirs (per-arch toolchain layouts), the dir whose
    path matches the exe's machine architecture wins."""
    targets = {n.lower(): n for n in names}
    cand: dict[str, list[str]] = {}
    exe = Path(exe)
    machine = pe_machine(exe)
    if roots is None:
        roots = [a / ".tools" for a in exe.parents]
    for root in roots:
        if not Path(root).is_dir():
            continue
        for dp, _dn, fn in os.walk(root):
            for f in fn:
                k = f.lower()
                if k in targets:
                    cand.setdefault(targets[k], []).append(str(Path(dp)))
    hits: dict[str, str] = {}
    for name, dirs in cand.items():
        ok = [d for d in sorted(set(dirs)) if _arch_ok(d, machine)]
        hits[name] = ok[0] if ok else sorted(set(dirs))[0]
    return hits
