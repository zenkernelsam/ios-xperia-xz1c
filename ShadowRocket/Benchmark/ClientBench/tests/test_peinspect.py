"""PE import inspection + runtime-DLL suggestion — offline."""

from __future__ import annotations

import sys
from pathlib import Path

from clientbench.peinspect import (pe_imported_dlls, pe_machine,
                                   suggest_runtime_dirs, unresolved_imports,
                                   _arch_ok)


def test_pe_imported_dlls_python_exe():
    names = pe_imported_dlls(Path(sys.executable))
    assert any("python" in n.lower() for n in names)
    assert any(n.lower() == "kernel32.dll" for n in names)


def test_pe_machine():
    assert pe_machine(Path(sys.executable)) == 0x8664
    assert pe_machine(Path("nonexistent.exe")) is None


def test_unresolved_imports_python_exe():
    # pythonXY.dll sits next to the exe — nothing should be missing
    assert unresolved_imports(Path(sys.executable)) == []


def test_unresolved_imports_not_a_pe(tmp_path):
    f = tmp_path / "fake.exe"
    f.write_bytes(b"not a pe file")
    assert unresolved_imports(f) == []


def test_arch_ok_x64():
    assert _arch_ok(r"C:\t\llvm-mingw-ucrt-x86_64\x86_64-w64-mingw32\bin",
                    0x8664)
    assert _arch_ok(r"C:\t\llvm-mingw-ucrt-x86_64\bin", 0x8664)
    assert not _arch_ok(r"C:\t\llvm-mingw\aarch64-w64-mingw32\bin", 0x8664)
    assert not _arch_ok(r"C:\t\llvm-mingw\armv7-w64-mingw32\bin", 0x8664)
    assert not _arch_ok(r"C:\t\llvm-mingw\i686-w64-mingw32\bin", 0x8664)


def test_arch_ok_x86_rejects_x64():
    # the substring trap: "x86" is inside "x86_64" — still foreign for x86
    assert not _arch_ok(r"C:\t\x86_64-w64-mingw32\bin", 0x14C)
    assert _arch_ok(r"C:\t\i686-w64-mingw32\bin", 0x14C)


def test_suggest_runtime_dirs_prefers_arch(tmp_path):
    tools = tmp_path / ".tools"
    for sub in ("aarch64-w64-mingw32/bin", "x86_64-w64-mingw32/bin",
                "armv7-w64-mingw32/bin"):
        d = tools / "mingw" / sub
        d.mkdir(parents=True)
        (d / "need.dll").write_bytes(b"x")
    exe = tmp_path / "core" / "app.exe"
    exe.parent.mkdir()
    exe.write_bytes(b"\0" * 128)  # machine unknown -> all acceptable
    hits = suggest_runtime_dirs(exe, ["need.dll"], roots=[tools])
    assert hits["need.dll"]

    # a real x86_64 PE must pick the x86_64 dir, never aarch64/armv7
    import shutil
    real = tmp_path / "core" / "real.exe"
    shutil.copy(sys.executable, real)
    hits = suggest_runtime_dirs(real, ["need.dll"], roots=[tools])
    assert "x86_64" in hits["need.dll"]


def test_suggest_runtime_dirs_empty_when_present(tmp_path):
    assert suggest_runtime_dirs(tmp_path / "x.exe", ["zzz.dll"],
                                roots=[tmp_path]) == {}
