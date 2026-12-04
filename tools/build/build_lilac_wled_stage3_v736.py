"""Isolate-compile sweet_spmi.o + SweetFramebuffer.cpo + AppleARMBacklight.cpo and relink v732 -> v736 WLED Stage 3."""

import argparse
import hashlib
import json
import shlex
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools"))
sys.path.insert(0, str(Path(__file__).parent))
from diagnostic_candidate import LOG_BUILD, LOG_KERNEL_SHA, LOG_VERSION, WLED_BUILD, audit
from link_lilac_wled_candidate import uuid_bounds

SWEETGPU_SHA = "aa2c36792a2298b060aa858eabdc039522fcdde3cfdbafd453c5fc6c0683c157"
BASE_SPMI_SHA = "78e81f5826347e3589691e3cedfa71d78dab716ca66753f0830c35def74ce334"
PATCHED_SPMI_SHA = "a09fbbeb8d8fbc6de5666309b048dc2a2998e731606b82c805a5e7ec00c1197f"
PATCHED_WLED_PROBE_SHA = "66b6dba0e3bd783e0ae6438949ee75e3f47df295c12d5424ee2524277802c668"
V729_LOG_SHA = "deab7db0f6253ed1ea1c584b6cd6314446d91b93d8214c620c8423d630b5bb59"
LINK_OBJECTS = ("version.o", "lastkerneldataconst.o", "lastkernelconstructor.o", "nonlto.o")
LANE_MARKER = b"SWEET WLED LANES BEGIN token="
WLED_MARKER = b"SWEET WLED SAMPLE token="
STAGE2_MARKER = b"SWEET BACKLIGHT: AppleARMBacklight registered"
SYNC_INIT_MARKER = b"sync_init=0x"
STAGE3_SETPROP_MARKER = b"mapped_duty=%u level=%llu has_level=%u fade=%llu rc=0x%x duty0=%u duty1=%u fault=%u poison=%u"
STAGE3_SELFTEST_MARKER = b"selftest reject zero=%d over=%d accept fade=%d level=%d"

BACKLIGHT_HEADERS = (
    "LilacBacklightOwnerXnu.h",
    "LilacBacklightOwner.h",
    "LilacBacklightService.h",
    "LilacBacklightProperties.h",
    "LilacBacklightDutyBackend.h",
    "LilacWledDutyTransaction.h",
    "LilacWledDutyPlan.h",
    "LilacWledLaneScreenProbe.h",
    "LilacSpmiLaneSnapshot.h",
)


def sha(path: Path) -> str:
    h = hashlib.sha256()
    with path.open("rb") as f:
        for chunk in iter(lambda: f.read(1 << 20), b""):
            h.update(chunk)
    return h.hexdigest()


def require(cond: bool, msg: str) -> None:
    if not cond:
        raise ValueError(msg)


def main() -> None:
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--output", type=Path, required=True)
    args = ap.parse_args()
    require(sys.platform == "darwin", "Must run on Mac build host")
    require((Path.home() / "xnu-autobuild.pause").is_file(), "Keep ~/xnu-autobuild.pause intact")
    out = args.output.resolve()
    require(out.is_relative_to(ROOT / "build") and not out.exists(), "Output must be a fresh directory under build/")

    before_audit = audit(LOG_VERSION, LOG_KERNEL_SHA)
    xnu = ROOT / "build/dxb/xnu"
    objroot = ROOT / "build/dxb/build/xnu.obj/DEVELOPMENT_ARM64_SWEET"
    sweetgpu = xnu / "iokit/Kernel/arm/SweetGPU.cpp"
    orig_spmi_src = xnu / "bsd/dev/sweet_spmi.c"
    orig_fb_src = xnu / "iokit/Kernel/arm/SweetFramebuffer.cpp"
    require(sha(sweetgpu) == SWEETGPU_SHA, "Frozen SweetGPU.cpp SHA mismatch")
    require(sha(orig_spmi_src) == BASE_SPMI_SHA, "Original sweet_spmi.c SHA mismatch")

    v732_link_dir = ROOT / LOG_BUILD
    v731_dir = ROOT / WLED_BUILD
    v732_manifest = json.loads((v732_link_dir / "manifest.json").read_bytes())
    v732_link_argv = json.loads((v732_link_dir / "candidate-link.argv.json").read_bytes())
    v732_filelist = (v732_link_dir / "logger.link.filelist").read_text().splitlines()
    require(len(v732_filelist) == len(set(v732_filelist)), "Duplicate entries in v732 filelist")

    orig_spmi_obj = objroot / "bsd/DEVELOPMENT/sweet_spmi.o"
    orig_fb_obj = v731_dir / "SweetFramebuffer.cpo"
    require(v732_filelist.count(str(orig_spmi_obj)) == 1, "Expected exactly one sweet_spmi.o in v732 filelist")
    require(v732_filelist.count(str(orig_fb_obj)) == 1, "Expected exactly one v731 SweetFramebuffer.cpo in v732 filelist")

    v732_hashes = dict(v732_manifest["original_link_inputs_sha256"])
    v732_logger_obj = ROOT / "build/log-tickets-r1-20261127/logger.arm64.o"
    v732_hashes[str(v732_logger_obj)] = v732_manifest["new_logger_object_sha256"]
    for name in v732_filelist:
        require(sha(Path(name)) == v732_hashes[name], f"v732 link input changed: {name}")
    for tail in LINK_OBJECTS:
        p = objroot / tail
        require(sha(p) == v732_hashes[str(p)], f"v732 tail object changed: {p}")

    orig_spmi_undef = sorted(
        line.split()[-1]
        for line in subprocess.check_output(["nm", "-u", str(orig_spmi_obj)], text=True).splitlines()
        if line.strip()
    )

    out.mkdir(parents=True)
    overlay = out / "overlay"
    spmi_dir = overlay / "bsd/dev"
    fb_dir = overlay / "iokit/Kernel/arm"
    spmi_dir.mkdir(parents=True)
    fb_dir.mkdir(parents=True)

    def run(argv, cwd, stage):
        (out / f"{stage}.argv.json").write_text(json.dumps(argv, indent=2) + "\n", encoding="utf-8")
        with (out / f"{stage}.log").open("xb") as logf:
            subprocess.run(argv, cwd=cwd, stdout=logf, stderr=subprocess.STDOUT, timeout=300, check=True)

    # 1. Baseline v732 relink proof
    baseline = out / "baseline-v732.macho"
    base_argv = v732_link_argv.copy()
    base_argv[base_argv.index("-o") + 1] = str(baseline)
    run(base_argv, objroot, "baseline-v732-link")
    v732_bytes = (v732_link_dir / "kernel.log-tickets.macho").read_bytes()
    replay_bytes = baseline.read_bytes()
    u0, u1 = uuid_bounds(v732_bytes)
    require(
        uuid_bounds(replay_bytes) == (u0, u1)
        and v732_bytes[:u0] == replay_bytes[:u0]
        and v732_bytes[u1:] == replay_bytes[u1:],
        "v732 baseline relink differs outside LC_UUID",
    )
    print("Baseline v732 relink matches every byte outside LC_UUID", flush=True)

    # 2. Apply patches inside a temporary shadow directory
    with tempfile.TemporaryDirectory(prefix="lilac-v736-patch-") as tmp:
        shadow = Path(tmp)
        (shadow / "bsd/dev").mkdir(parents=True)
        (shadow / "iokit/Kernel/arm").mkdir(parents=True)
        (shadow / "bsd/dev/sweet_spmi.c").write_bytes(orig_spmi_src.read_bytes())
        run(
            ["git", "-c", "core.autocrlf=false", "-c", "core.eol=lf", "apply", str(ROOT / "xnu/lilac-spmi-lane-observer.patch")],
            shadow,
            "apply-spmi-patch",
        )
        (spmi_dir / "sweet_spmi.c").write_bytes((shadow / "bsd/dev/sweet_spmi.c").read_bytes())
        require(sha(spmi_dir / "sweet_spmi.c") == PATCHED_SPMI_SHA, "Patched sweet_spmi.c SHA mismatch")

        (shadow / "iokit/Kernel/arm/LilacWledScreenProbe.h").write_bytes(
            (ROOT / "xnu/support/LilacWledScreenProbe.h").read_bytes()
        )
        run(
            ["git", "-c", "core.autocrlf=false", "-c", "core.eol=lf", "apply", str(ROOT / "xnu/lilac-wled-lane-screen.patch")],
            shadow,
            "apply-wled-lane-patch",
        )
        (fb_dir / "LilacWledScreenProbe.h").write_bytes((shadow / "iokit/Kernel/arm/LilacWledScreenProbe.h").read_bytes())
        require(sha(fb_dir / "LilacWledScreenProbe.h") == PATCHED_WLED_PROBE_SHA, "Patched LilacWledScreenProbe.h SHA mismatch")

        (shadow / "iokit/Kernel/arm/SweetFramebuffer.cpp").write_bytes(orig_fb_src.read_bytes())
        run(
            ["git", "-c", "core.autocrlf=false", "-c", "core.eol=lf", "apply", str(ROOT / "xnu/lilac-wled-backlight-stage2.patch")],
            shadow,
            "apply-fb-stage2-patch",
        )
        (fb_dir / "SweetFramebuffer.cpp").write_bytes((shadow / "iokit/Kernel/arm/SweetFramebuffer.cpp").read_bytes())

    for name in ("LilacSpmiLaneSnapshot.h", "LilacSpmiLaneSnapshot.inc"):
        (spmi_dir / name).write_bytes((ROOT / "xnu/support" / name).read_bytes())
    for name in ("SweetFramebufferScreenRuntime.h", "LilacWledSnapshot.h"):
        (fb_dir / name).write_bytes((v731_dir / name).read_bytes())
    for name in BACKLIGHT_HEADERS:
        (fb_dir / name).write_bytes((ROOT / "xnu/support" / name).read_bytes())
    (fb_dir / "AppleARMBacklight.cpp").write_bytes((ROOT / "xnu/support/AppleARMBacklight.cpp").read_bytes())

    # 3. Compile sweet_spmi.arm64.o
    v729_log = ROOT / "build/surface-diag-v729/build.log"
    require(sha(v729_log) == V729_LOG_SHA, "v729 build.log SHA mismatch")
    bsd_lines = [
        line for line in v729_log.read_text(encoding="utf-8", errors="replace").splitlines()
        if line.startswith("/Applications/") and "vermeer_debug.c" in line
    ]
    require(len(bsd_lines) == 1, "Expected one exact BSD C compile recipe")
    spmi_argv = shlex.split(bsd_lines[0])
    spmi_obj = out / "sweet_spmi.arm64.o"
    spmi_dep = out / "sweet_spmi.d"
    spmi_argv[spmi_argv.index("-MF") + 1] = str(spmi_dep)
    spmi_argv[-1:] = ["-iquote", str(orig_spmi_src.parent), str(spmi_dir / "sweet_spmi.c")]
    spmi_argv += ["-o", str(spmi_obj)]
    run(spmi_argv, objroot / "bsd/DEVELOPMENT", "compile-sweet-spmi")
    require("Mach-O 64-bit object arm64" in subprocess.check_output(["file", str(spmi_obj)], text=True), "Bad spmi arch")
    new_spmi_undef = sorted(
        line.split()[-1]
        for line in subprocess.check_output(["nm", "-u", str(spmi_obj)], text=True).splitlines()
        if line.strip()
    )
    require(set(new_spmi_undef) <= set(orig_spmi_undef), f"Unexpected new imports in sweet_spmi.o: {set(new_spmi_undef) - set(orig_spmi_undef)}")
    spmi_defs = subprocess.check_output(["nm", "-g", str(spmi_obj)], text=True)
    require("_sweet_lilac_wled_lane_snapshot" in spmi_defs and "_sweet_spmi_write_ppid" in spmi_defs, "Missing expected SPMI exports")

    # 4. Compile SweetFramebuffer.arm64.cpo
    fb_argv = json.loads((v731_dir / "wled-compile.argv.json").read_bytes())
    fb_obj = out / "SweetFramebuffer.arm64.cpo"
    fb_dep = out / "SweetFramebuffer.cpd"
    fb_argv[fb_argv.index("-o") + 1] = str(fb_obj)
    fb_argv[fb_argv.index("-MF") + 1] = str(fb_dep)
    fb_argv[-1] = str(fb_dir / "SweetFramebuffer.cpp")
    run(fb_argv, objroot / "iokit/DEVELOPMENT", "compile-sweet-fb")
    require("Mach-O 64-bit object arm64" in subprocess.check_output(["file", str(fb_obj)], text=True), "Bad fb arch")
    fb_dep_text = fb_dep.read_text()
    for name in ("LilacBacklightOwnerXnu.h", "LilacBacklightOwner.h", "LilacBacklightDutyBackend.h", "LilacWledDutyTransaction.h"):
        require(str(fb_dir / name) in fb_dep_text, f"SweetFramebuffer compiler did not consume isolated {name}")

    # 5. Compile AppleARMBacklight.arm64.cpo
    bl_argv = json.loads((v731_dir / "wled-compile.argv.json").read_bytes())
    bl_obj = out / "AppleARMBacklight.arm64.cpo"
    bl_dep = out / "AppleARMBacklight.cpd"
    bl_argv[bl_argv.index("-o") + 1] = str(bl_obj)
    bl_argv[bl_argv.index("-MF") + 1] = str(bl_dep)
    bl_argv[-3:] = [str(fb_dir / "AppleARMBacklight.cpp")]
    run(bl_argv, objroot / "iokit/DEVELOPMENT", "compile-apple-arm-backlight")
    require("Mach-O 64-bit object arm64" in subprocess.check_output(["file", str(bl_obj)], text=True), "Bad backlight arch")
    bl_dep_text = bl_dep.read_text()
    for name in ("LilacBacklightService.h", "LilacBacklightProperties.h", "LilacBacklightDutyBackend.h"):
        require(str(fb_dir / name) in bl_dep_text, f"AppleARMBacklight compiler did not consume isolated {name}")

    # 6. Link v736 replacing ONLY sweet_spmi.o and SweetFramebuffer.cpo and appending AppleARMBacklight.cpo
    new_filelist = out / "wled-stage3.link.filelist"
    replaced = []
    for entry in v732_filelist:
        if entry == str(orig_spmi_obj):
            replaced.append(str(spmi_obj))
        elif entry == str(orig_fb_obj):
            replaced.append(str(fb_obj))
        else:
            replaced.append(entry)
    replaced.append(str(bl_obj))
    new_filelist.write_text("\n".join(replaced) + "\n", encoding="utf-8")

    kernel = out / "kernel.wled-stage2.macho"
    link_argv = v732_link_argv.copy()
    link_argv[link_argv.index("-filelist") + 1] = str(new_filelist)
    link_argv[link_argv.index("-o") + 1] = str(kernel)
    run(link_argv, objroot, "link-v736")

    symbols = subprocess.check_output(["xcrun", "nm", str(kernel)], text=True, timeout=30)
    require(
        "__ZN17AppleARMBacklight13setPropertiesEP8OSObject" in symbols
        and "lilac_backlight_create_service_with_duty_backend" in symbols,
        "AppleARMBacklight symbols missing from linked v736 kernel",
    )
    fb_bytes = fb_obj.read_bytes()
    bl_bytes = bl_obj.read_bytes()
    kernel_bytes = kernel.read_bytes()
    require(
        STAGE2_MARKER in fb_bytes
        and SYNC_INIT_MARKER in fb_bytes
        and STAGE3_SELFTEST_MARKER in fb_bytes
        and STAGE3_SETPROP_MARKER in bl_bytes
        and STAGE2_MARKER in kernel_bytes
        and SYNC_INIT_MARKER in kernel_bytes
        and STAGE3_SELFTEST_MARKER in kernel_bytes
        and STAGE3_SETPROP_MARKER in kernel_bytes
        and STAGE2_MARKER not in replay_bytes
        and LANE_MARKER in kernel_bytes
        and WLED_MARKER in kernel_bytes,
        "Stage 3 / sync_init / Lane / WLED markers not uniquely linked into v736",
    )

    # 7. Post-build immutability audit
    require(sha(sweetgpu) == SWEETGPU_SHA, "SweetGPU.cpp changed!")
    for name in v732_filelist:
        require(sha(Path(name)) == v732_hashes[name], f"Original v732 link input changed: {name}")
    for tail in LINK_OBJECTS:
        p = objroot / tail
        require(sha(p) == v732_hashes[str(p)], f"Tail object changed: {p}")
    require(audit(LOG_VERSION, LOG_KERNEL_SHA) == before_audit, "v732 audit changed during build")

    source_overrides = {
        "bsd/dev/sweet_spmi.c": sha(spmi_dir / "sweet_spmi.c"),
        "bsd/dev/LilacSpmiLaneSnapshot.h": sha(spmi_dir / "LilacSpmiLaneSnapshot.h"),
        "bsd/dev/LilacSpmiLaneSnapshot.inc": sha(spmi_dir / "LilacSpmiLaneSnapshot.inc"),
        "iokit/Kernel/arm/SweetFramebuffer.cpp": sha(fb_dir / "SweetFramebuffer.cpp"),
        "iokit/Kernel/arm/AppleARMBacklight.cpp": sha(fb_dir / "AppleARMBacklight.cpp"),
        "iokit/Kernel/arm/LilacWledScreenProbe.h": sha(fb_dir / "LilacWledScreenProbe.h"),
    }
    for name in BACKLIGHT_HEADERS:
        source_overrides[f"iokit/Kernel/arm/{name}"] = sha(fb_dir / name)

    report = {
        "version": 736,
        "base_version": LOG_VERSION,
        "base_kernel_sha256": LOG_KERNEL_SHA,
        "baseline_relink_sha256": sha(baseline),
        "baseline_exact_except_UUID": True,
        "sweetgpu_sha256": SWEETGPU_SHA,
        "replaced_objects": [str(orig_spmi_obj), str(orig_fb_obj)],
        "appended_objects": [str(bl_obj)],
        "new_spmi_object_sha256": sha(spmi_obj),
        "new_spmi_undefined_symbols": new_spmi_undef,
        "new_fb_object_sha256": sha(fb_obj),
        "new_backlight_object_sha256": sha(bl_obj),
        "source_overrides": source_overrides,
        "candidate_kernel_sha256": sha(kernel),
        "candidate_kernel_bytes": kernel.stat().st_size,
        "wled_stage2_conservative_dimming": True,
        "wled_stage3_level_fade_controlled_pass": True,
        "sync_preclear_qpnp_wled_toggle": True,
        "verified_ceiling": 2048,
        "min_duty": 16,
        "frozen_sources_and_objects_preserved": True,
        "device_operations": 0,
    }
    (out / "manifest.json").write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
    print(json.dumps(report, indent=2), flush=True)


if __name__ == "__main__":
    main()
