#!/usr/bin/env python3
"""Package ram-r20-stage7/glram.zblob on Mac preserving all r19 sidecars."""
import hashlib
import json
import pathlib
import shutil
import subprocess
import sys

ROOT = pathlib.Path(__file__).resolve().parents[2]
B = ROOT / "build"
FE = B / "gallium-m18-r20-stage7-20261219/frontend-r20d"
FE_R19 = B / "gallium-m17-r19-stage7-20261218/frontend-r19"
RAM_R19 = B / "gallium-m17-r19-stage7-20261218/ram-r19-stage7"
OUT = B / "gallium-m18-r20-stage7-20261219/ram-r20-stage7"


def sha(path: pathlib.Path) -> str:
    return hashlib.sha256(path.read_bytes()).hexdigest()


def main() -> None:
    assert sys.platform == "darwin"
    assert not OUT.exists(), f"{OUT} already exists"

    bb = json.loads((FE_R19 / "build-binding.json").read_text())
    bb["library_sha256"] = sha(FE / "sweetgl.dylib")
    bb["phase_c2_safe_gmem_overlay"] = json.loads(
        (B / "mesa-safe-gmem-r20b-20261219/manifest.json").read_text()
    )
    (FE / "build-binding.json").write_text(json.dumps(bb, indent=2) + "\n")
    subprocess.check_call(["codesign", "-f", "-s", "-", str(FE / "libglapi.0.dylib")])

    qstub_dir = next(
        p.parent
        for p in sorted(B.glob("**/quiet_stub.dylib"))
        if (p.parent / "manifest.json").exists()
        and "ram-" not in p.parent.name
        and sha(p) == "5f3eec9894333a770c7c29987ea587fc809aa1cb76cd5d7b210be7f639cc7a14"
    )
    wall_dir = B / "wallpaper-shim-r1-20261205/shim"
    geo_dir = B / "gallium-m16-r18-stage7-20261216/geocompat-pkg"
    mres_r19 = B / "gallium-m17-r19-stage7-20261218/metal-library-r19"
    mres_dir = B / "gallium-m18-r20-stage7-20261219/metal-library-r20"
    if not mres_dir.exists():
        shutil.copytree(mres_r19, mres_dir)
    mm = json.loads((mres_dir / "manifest.json").read_text())
    mm["gles_library_sha256_r19"] = mm["gles_library_sha256"]
    mm["gles_library_sha256"] = bb["library_sha256"]
    mm["r19_metal_resources_reused_unchanged"] = True
    (mres_dir / "manifest.json").write_text(json.dumps(mm, indent=2) + "\n")

    cmd = [
        sys.executable,
        str(ROOT / "tools/build/package_glram.py"),
        "--output", str(OUT),
        "--frontend", str(FE),
        "--presigned",
        "--geocompat-package", str(geo_dir),
        "--metal-resources-gallium", str(mres_dir),
        "--wallpaper-shim", str(wall_dir),
        "--gallium-cfg", str(RAM_R19 / "gallium.cfg"),
        "--quiet-stub", str(qstub_dir),
        "--quiet-cfg", str(RAM_R19 / "quiet.cfg"),
    ]
    res = subprocess.run(cmd, cwd=str(ROOT), capture_output=True, text=True)
    print(res.stdout)
    if res.returncode != 0:
        print(res.stderr, file=sys.stderr)
        sys.exit(res.returncode)

    zblob = OUT / "glram.zblob"
    assert zblob.exists() and zblob.stat().st_size <= 8 * 1024 * 1024
    manifest = json.loads((OUT / "manifest.json").read_text())
    wall_sha = sha(OUT / "wallpaper_shim.dylib")
    assert wall_sha == "f2052303ee01458647c5ad6b3238930d70d992a676930ffeec4c15ca8d2fb7d7", wall_sha
    print(json.dumps({
        "status": "OK",
        "zblob_bytes": zblob.stat().st_size,
        "zblob_sha256": sha(zblob),
        "sweetgl_bytes": (OUT / "sweetgl.dylib").stat().st_size,
        "sweetgl_sha256": sha(OUT / "sweetgl.dylib"),
        "georead_bytes": (OUT / "georead.dylib").stat().st_size,
        "georead_sha256": sha(OUT / "georead.dylib"),
        "wallpaper_shim_bytes": (OUT / "wallpaper_shim.dylib").stat().st_size,
        "wallpaper_shim_sha256": wall_sha,
        "read_only_verified": manifest.get("read_only_verified"),
        "aliases_m_g_verified": manifest.get("aliases_m_g_verified"),
        "wallpaper_shim_alias_w_verified": manifest.get("wallpaper_shim_alias_w_verified"),
        "quiet_stub_alias_q_verified": manifest.get("quiet_stub_alias_q_verified"),
    }))


if __name__ == "__main__":
    main()
