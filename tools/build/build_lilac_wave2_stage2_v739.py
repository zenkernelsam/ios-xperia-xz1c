"""Isolate-compile 8 non-frozen objects (v738 + PMI8998 RGB Tri-LED & QPNP Haptics Stage 2) and relink v732 -> v739."""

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
PATCHED_WLED_PROBE_SHA = "66b6dba0e3bd783e0ae6438949ee75e3f47df295c12d5424ee2524277802c668"
V729_LOG_SHA = "deab7db0f6253ed1ea1c584b6cd6314446d91b93d8214c620c8423d630b5bb59"
LINK_OBJECTS = ("version.o", "lastkerneldataconst.o", "lastkernelconstructor.o", "nonlto.o")

LANE_MARKER = b"SWEET WLED LANES BEGIN token="
WLED_MARKER = b"SWEET WLED SAMPLE token="
STAGE2_MARKER = b"SWEET BACKLIGHT: AppleARMBacklight registered"
SYNC_INIT_MARKER = b"sync_init=0x"
STAGE3_SETPROP_MARKER = b"mapped_duty=%u level=%llu has_level=%u fade=%llu rc=0x%x duty0=%u duty1=%u fault=%u poison=%u"
STAGE3_SELFTEST_MARKER = b"selftest reject zero=%d over=%d accept fade=%d level=%d"
BATTERY_DIAG_MARKER = b"usb=0x%02x st1=0x%02x st2=0x%02x rev=%u ibat_raw=0x%04x"
TOUCH_USB_MARKER = b"VERMEER DEBUG: tap queued x=%d y=%d ms=%u edge=%d"
TOUCH_RMI_MARKER = b"SWEET RMI4: key id=%u ms=%u injected"
CAM_KEY_MARKER = b"SWEET KEYS: cam initial snap=%#x focus=%#x"
SPMI_W2_HAP_MARKER = b"SWEET SPMI W2 HAP ppid=3c0"
SPMI_W2_RGB_MARKER = b"SWEET SPMI W2 RGB ppid=3d0"
SPMI_W2_LPG_MARKER = b"SWEET SPMI W2 LPG ppid=%03x"
HALL_W2_MARKER = b"SWEET HALL W2 gpio=124"
RGB_S2_BOOT_MARKER = b"SWEET RGB S2 BOOT ok=%d chg=%d rest=%d"
RGB_S2_USB_MARKER = b"VERMEER DEBUG: led r=%u g=%u b=%u rc=%d"
HAP_S2_BOOT_MARKER = b"SWEET HAP S2 %s ok=%d lra=%d cfg1=%02x"
HAP_S2_USB_MARKER = b"VERMEER DEBUG: buzz ms=%u rc=%d"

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
    orig_bat_src = xnu / "iokit/Kernel/arm/SweetBattery.cpp"
    orig_pe_src = xnu / "iokit/Kernel/arm/SweetPlatformExpert.cpp"
    orig_pmic_hdr = xnu / "bsd/dev/LilacPMICUtils.h"
    orig_usb_src = xnu / "bsd/dev/vermeer_usb_debug.c"
    orig_rmi_src = xnu / "bsd/dev/sweet_touch_rmi4.c"
    orig_keys_src = xnu / "bsd/dev/sweet_keys.c"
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
    orig_bat_obj = objroot / "iokit/DEVELOPMENT/SweetBattery.cpo"
    orig_usb_obj = objroot / "bsd/DEVELOPMENT/vermeer_usb_debug.o"
    orig_rmi_obj = objroot / "bsd/DEVELOPMENT/sweet_touch_rmi4.o"
    orig_keys_obj = objroot / "bsd/DEVELOPMENT/sweet_keys.o"
    orig_pe_obj = objroot / "iokit/DEVELOPMENT/SweetPlatformExpert.cpo"
    for obj in (orig_spmi_obj, orig_fb_obj, orig_bat_obj, orig_usb_obj, orig_rmi_obj, orig_keys_obj, orig_pe_obj):
        require(v732_filelist.count(str(obj)) == 1, f"Expected exactly one {obj.name} in v732 filelist")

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
    bsd_dir = overlay / "bsd/dev"
    iokit_dir = overlay / "iokit/Kernel/arm"
    bsd_dir.mkdir(parents=True)
    iokit_dir.mkdir(parents=True)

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

    # 2. Apply all 8 isolated patches inside a temporary shadow directory
    with tempfile.TemporaryDirectory(prefix="lilac-v739-patch-") as tmp:
        shadow = Path(tmp)
        (shadow / "bsd/dev").mkdir(parents=True)
        (shadow / "iokit/Kernel/arm").mkdir(parents=True)
        (shadow / "bsd/dev/sweet_spmi.c").write_bytes(orig_spmi_src.read_bytes())
        (shadow / "bsd/dev/LilacPMICUtils.h").write_bytes(orig_pmic_hdr.read_bytes())
        (shadow / "bsd/dev/vermeer_usb_debug.c").write_bytes(orig_usb_src.read_bytes())
        (shadow / "bsd/dev/sweet_touch_rmi4.c").write_bytes(orig_rmi_src.read_bytes())
        (shadow / "bsd/dev/sweet_keys.c").write_bytes(orig_keys_src.read_bytes())
        (shadow / "iokit/Kernel/arm/SweetFramebuffer.cpp").write_bytes(orig_fb_src.read_bytes())
        (shadow / "iokit/Kernel/arm/SweetBattery.cpp").write_bytes(orig_bat_src.read_bytes())
        (shadow / "iokit/Kernel/arm/SweetPlatformExpert.cpp").write_bytes(orig_pe_src.read_bytes())
        (shadow / "iokit/Kernel/arm/LilacWledScreenProbe.h").write_bytes(
            (ROOT / "xnu/support/LilacWledScreenProbe.h").read_bytes()
        )

        for stage, patch_name, ignore_ws in (
            ("apply-spmi-patch", "lilac-spmi-lane-observer.patch", False),
            ("apply-spmi-w2-patch", "lilac-haptics-rgb-readonly-probe.patch", True),
            ("apply-wled-lane-patch", "lilac-wled-lane-screen.patch", False),
            ("apply-fb-stage2-patch", "lilac-wled-backlight-stage2.patch", False),
            ("apply-sweetbattery-patch", "lilac-sweetbattery-antitear-smb2-mask.patch", True),
            ("apply-touch-rx-patch", "lilac-touch-serial-rx-tap-swipe-key.patch", True),
            ("apply-cam-key-patch", "lilac-camera-shutter-home-key.patch", True),
            ("apply-hall-gpio124-patch", "lilac-hall-gpio124-readonly-probe.patch", True),
            ("apply-rgb-stage2-patch", "lilac-pmi8998-rgb-led-stage2.patch", True),
            ("apply-hap-stage2-patch", "lilac-pmi8998-haptics-stage2.patch", True),
        ):
            extra = ["--ignore-whitespace"] if ignore_ws else []
            run(
                ["git", "-c", "core.autocrlf=false", "-c", "core.eol=lf", "apply", *extra, str(ROOT / "xnu" / patch_name)],
                shadow,
                stage,
            )

        for rel in (
            "bsd/dev/sweet_spmi.c",
            "bsd/dev/LilacPMICUtils.h",
            "bsd/dev/SweetTouchSerialCmd.h",
            "bsd/dev/LilacRgbLedStage2.h",
            "bsd/dev/LilacHapticsStage2.h",
            "bsd/dev/vermeer_usb_debug.c",
            "bsd/dev/sweet_touch_rmi4.c",
            "bsd/dev/sweet_keys.c",
            "iokit/Kernel/arm/SweetFramebuffer.cpp",
            "iokit/Kernel/arm/SweetBattery.cpp",
            "iokit/Kernel/arm/SweetPlatformExpert.cpp",
            "iokit/Kernel/arm/LilacWledScreenProbe.h",
        ):
            (overlay / rel).write_bytes((shadow / rel).read_bytes())

    require(sha(iokit_dir / "LilacWledScreenProbe.h") == PATCHED_WLED_PROBE_SHA, "Patched LilacWledScreenProbe.h SHA mismatch")

    for name in ("LilacSpmiLaneSnapshot.h", "LilacSpmiLaneSnapshot.inc"):
        (bsd_dir / name).write_bytes((ROOT / "xnu/support" / name).read_bytes())
    for name in ("SweetFramebufferScreenRuntime.h", "LilacWledSnapshot.h"):
        (iokit_dir / name).write_bytes((v731_dir / name).read_bytes())
    for name in BACKLIGHT_HEADERS:
        (iokit_dir / name).write_bytes((ROOT / "xnu/support" / name).read_bytes())
    (iokit_dir / "AppleARMBacklight.cpp").write_bytes((ROOT / "xnu/support/AppleARMBacklight.cpp").read_bytes())

    # 3. Compile 4 BSD C objects: sweet_spmi, vermeer_usb_debug, sweet_touch_rmi4, sweet_keys
    v729_log = ROOT / "build/surface-diag-v729/build.log"
    require(sha(v729_log) == V729_LOG_SHA, "v729 build.log SHA mismatch")
    bsd_lines = [
        line for line in v729_log.read_text(encoding="utf-8", errors="replace").splitlines()
        if line.startswith("/Applications/") and "vermeer_debug.c" in line
    ]
    require(len(bsd_lines) == 1, "Expected one exact BSD C compile recipe")
    base_bsd_argv = shlex.split(bsd_lines[0])

    def compile_bsd(src_name: str, obj_name: str, dep_name: str, stage: str) -> tuple[Path, Path]:
        argv = base_bsd_argv.copy()
        obj = out / obj_name
        dep = out / dep_name
        argv[argv.index("-MF") + 1] = str(dep)
        argv[-1:] = ["-iquote", str(bsd_dir), "-iquote", str(orig_spmi_src.parent), str(bsd_dir / src_name)]
        argv += ["-o", str(obj)]
        run(argv, objroot / "bsd/DEVELOPMENT", stage)
        require("Mach-O 64-bit object arm64" in subprocess.check_output(["file", str(obj)], text=True), f"Bad arch: {obj_name}")
        return obj, dep

    spmi_obj, _ = compile_bsd("sweet_spmi.c", "sweet_spmi.arm64.o", "sweet_spmi.d", "compile-sweet-spmi")
    new_spmi_undef = sorted(
        line.split()[-1]
        for line in subprocess.check_output(["nm", "-u", str(spmi_obj)], text=True).splitlines()
        if line.strip()
    )
    allowed_extra_spmi = {"_snprintf", "___stack_chk_guard", "___stack_chk_fail", "_IOLockLock", "_IOLockUnlock"}
    require(
        set(new_spmi_undef) <= (set(orig_spmi_undef) | allowed_extra_spmi),
        f"Unexpected new imports in sweet_spmi.o: {set(new_spmi_undef) - set(orig_spmi_undef)}",
    )
    spmi_defs = subprocess.check_output(["nm", "-g", str(spmi_obj)], text=True)
    require("_sweet_lilac_wled_lane_snapshot" in spmi_defs and "_sweet_spmi_write_ppid" in spmi_defs and "_sweet_lilac_rgb_set_cmd" in spmi_defs and "_sweet_lilac_hap_buzz_cmd" in spmi_defs, "Missing expected v739 SPMI exports")

    usb_obj, usb_dep = compile_bsd("vermeer_usb_debug.c", "vermeer_usb_debug.arm64.o", "vermeer_usb_debug.d", "compile-vermeer-usb-debug")
    require(str(bsd_dir / "SweetTouchSerialCmd.h") in usb_dep.read_text(), "vermeer_usb_debug did not consume isolated SweetTouchSerialCmd.h")

    rmi_obj, rmi_dep = compile_bsd("sweet_touch_rmi4.c", "sweet_touch_rmi4.arm64.o", "sweet_touch_rmi4.d", "compile-sweet-touch-rmi4")
    require(str(bsd_dir / "SweetTouchSerialCmd.h") in rmi_dep.read_text(), "sweet_touch_rmi4 did not consume isolated SweetTouchSerialCmd.h")

    keys_obj, keys_dep = compile_bsd("sweet_keys.c", "sweet_keys.arm64.o", "sweet_keys.d", "compile-sweet-keys")
    require(str(bsd_dir / "LilacPMICUtils.h") in keys_dep.read_text(), "sweet_keys did not consume isolated LilacPMICUtils.h")

    # 4. Compile 4 IOKit C++ objects: SweetFramebuffer, AppleARMBacklight, SweetBattery, SweetPlatformExpert
    base_iokit_argv = json.loads((v731_dir / "wled-compile.argv.json").read_bytes())

    fb_argv = base_iokit_argv.copy()
    fb_obj = out / "SweetFramebuffer.arm64.cpo"
    fb_dep = out / "SweetFramebuffer.cpd"
    fb_argv[fb_argv.index("-o") + 1] = str(fb_obj)
    fb_argv[fb_argv.index("-MF") + 1] = str(fb_dep)
    fb_argv[-1] = str(iokit_dir / "SweetFramebuffer.cpp")
    run(fb_argv, objroot / "iokit/DEVELOPMENT", "compile-sweet-fb")
    require("Mach-O 64-bit object arm64" in subprocess.check_output(["file", str(fb_obj)], text=True), "Bad fb arch")
    fb_dep_text = fb_dep.read_text()
    for name in ("LilacBacklightOwnerXnu.h", "LilacBacklightOwner.h", "LilacBacklightDutyBackend.h", "LilacWledDutyTransaction.h"):
        require(str(iokit_dir / name) in fb_dep_text, f"SweetFramebuffer did not consume isolated {name}")

    def compile_iokit_simple(src_name: str, obj_name: str, dep_name: str, stage: str) -> tuple[Path, Path]:
        argv = base_iokit_argv.copy()
        obj = out / obj_name
        dep = out / dep_name
        argv[argv.index("-o") + 1] = str(obj)
        argv[argv.index("-MF") + 1] = str(dep)
        argv[-3:] = [str(iokit_dir / src_name)]
        run(argv, objroot / "iokit/DEVELOPMENT", stage)
        require("Mach-O 64-bit object arm64" in subprocess.check_output(["file", str(obj)], text=True), f"Bad arch: {obj_name}")
        return obj, dep

    bl_obj, bl_dep = compile_iokit_simple("AppleARMBacklight.cpp", "AppleARMBacklight.arm64.cpo", "AppleARMBacklight.cpd", "compile-apple-arm-backlight")
    bl_dep_text = bl_dep.read_text()
    for name in ("LilacBacklightService.h", "LilacBacklightProperties.h", "LilacBacklightDutyBackend.h"):
        require(str(iokit_dir / name) in bl_dep_text, f"AppleARMBacklight did not consume isolated {name}")

    bat_obj, bat_dep = compile_iokit_simple("SweetBattery.cpp", "SweetBattery.arm64.cpo", "SweetBattery.cpd", "compile-sweet-battery")
    bat_dep_text = bat_dep.read_text()
    require("LilacPMICUtils.h" in bat_dep_text and str(out) in bat_dep_text, "SweetBattery did not consume isolated LilacPMICUtils.h")

    pe_obj, _ = compile_iokit_simple("SweetPlatformExpert.cpp", "SweetPlatformExpert.arm64.cpo", "SweetPlatformExpert.cpd", "compile-sweet-platform-expert")

    # 5. Link v738 replacing ONLY the 7 non-frozen objects and appending AppleARMBacklight.arm64.cpo
    replacements = {
        str(orig_spmi_obj): str(spmi_obj),
        str(orig_fb_obj): str(fb_obj),
        str(orig_bat_obj): str(bat_obj),
        str(orig_usb_obj): str(usb_obj),
        str(orig_rmi_obj): str(rmi_obj),
        str(orig_keys_obj): str(keys_obj),
        str(orig_pe_obj): str(pe_obj),
    }
    new_filelist = out / "wave2.link.filelist"
    replaced = [replacements.get(entry, entry) for entry in v732_filelist]
    replaced.append(str(bl_obj))
    new_filelist.write_text("\n".join(replaced) + "\n", encoding="utf-8")

    kernel = out / "kernel.wave2-stage2.macho"
    link_argv = v732_link_argv.copy()
    link_argv[link_argv.index("-filelist") + 1] = str(new_filelist)
    link_argv[link_argv.index("-o") + 1] = str(kernel)
    run(link_argv, objroot, "link-v739")

    symbols = subprocess.check_output(["xcrun", "nm", str(kernel)], text=True, timeout=30)
    require(
        "__ZN17AppleARMBacklight13setPropertiesEP8OSObject" in symbols
        and "lilac_backlight_create_service_with_duty_backend" in symbols
        and "_sweet_touch_queue_serial_cmd" in symbols
        and "_sweet_lilac_rgb_set_cmd" in symbols
        and "_sweet_lilac_hap_buzz_cmd" in symbols,
        "Expected v739 symbols missing from linked kernel",
    )
    kernel_bytes = kernel.read_bytes()
    for marker in (
        STAGE2_MARKER, SYNC_INIT_MARKER, STAGE3_SELFTEST_MARKER, STAGE3_SETPROP_MARKER,
        LANE_MARKER, WLED_MARKER, BATTERY_DIAG_MARKER, TOUCH_USB_MARKER, TOUCH_RMI_MARKER,
        CAM_KEY_MARKER, SPMI_W2_HAP_MARKER, SPMI_W2_RGB_MARKER, SPMI_W2_LPG_MARKER, HALL_W2_MARKER,
        RGB_S2_BOOT_MARKER, RGB_S2_USB_MARKER, HAP_S2_BOOT_MARKER, HAP_S2_USB_MARKER,
    ):
        require(marker in kernel_bytes, f"Marker missing in v739 kernel: {marker!r}")
    for marker in (
        STAGE2_MARKER, BATTERY_DIAG_MARKER, TOUCH_USB_MARKER, TOUCH_RMI_MARKER,
        CAM_KEY_MARKER, SPMI_W2_HAP_MARKER, HALL_W2_MARKER,
    ):
        require(marker not in replay_bytes, f"v738 marker unexpectedly present in v732 baseline: {marker!r}")

    # 6. Post-build immutability audit
    require(sha(sweetgpu) == SWEETGPU_SHA, "SweetGPU.cpp changed!")
    for name in v732_filelist:
        require(sha(Path(name)) == v732_hashes[name], f"Original v732 link input changed: {name}")
    for tail in LINK_OBJECTS:
        p = objroot / tail
        require(sha(p) == v732_hashes[str(p)], f"Tail object changed: {p}")
    require(audit(LOG_VERSION, LOG_KERNEL_SHA) == before_audit, "v732 audit changed during build")

    source_overrides = {
        "bsd/dev/sweet_spmi.c": sha(bsd_dir / "sweet_spmi.c"),
        "bsd/dev/LilacSpmiLaneSnapshot.h": sha(bsd_dir / "LilacSpmiLaneSnapshot.h"),
        "bsd/dev/LilacSpmiLaneSnapshot.inc": sha(bsd_dir / "LilacSpmiLaneSnapshot.inc"),
        "bsd/dev/LilacPMICUtils.h": sha(bsd_dir / "LilacPMICUtils.h"),
        "bsd/dev/SweetTouchSerialCmd.h": sha(bsd_dir / "SweetTouchSerialCmd.h"),
        "bsd/dev/LilacRgbLedStage2.h": sha(bsd_dir / "LilacRgbLedStage2.h"),
        "bsd/dev/LilacHapticsStage2.h": sha(bsd_dir / "LilacHapticsStage2.h"),
        "bsd/dev/vermeer_usb_debug.c": sha(bsd_dir / "vermeer_usb_debug.c"),
        "bsd/dev/sweet_touch_rmi4.c": sha(bsd_dir / "sweet_touch_rmi4.c"),
        "bsd/dev/sweet_keys.c": sha(bsd_dir / "sweet_keys.c"),
        "iokit/Kernel/arm/SweetFramebuffer.cpp": sha(iokit_dir / "SweetFramebuffer.cpp"),
        "iokit/Kernel/arm/AppleARMBacklight.cpp": sha(iokit_dir / "AppleARMBacklight.cpp"),
        "iokit/Kernel/arm/SweetBattery.cpp": sha(iokit_dir / "SweetBattery.cpp"),
        "iokit/Kernel/arm/SweetPlatformExpert.cpp": sha(iokit_dir / "SweetPlatformExpert.cpp"),
        "iokit/Kernel/arm/LilacWledScreenProbe.h": sha(iokit_dir / "LilacWledScreenProbe.h"),
    }
    for name in BACKLIGHT_HEADERS:
        source_overrides[f"iokit/Kernel/arm/{name}"] = sha(iokit_dir / name)

    report = {
        "version": 739,
        "base_version": LOG_VERSION,
        "base_kernel_sha256": LOG_KERNEL_SHA,
        "baseline_relink_sha256": sha(baseline),
        "baseline_exact_except_UUID": True,
        "sweetgpu_sha256": SWEETGPU_SHA,
        "replaced_objects": [
            str(orig_spmi_obj),
            str(orig_fb_obj),
            str(orig_bat_obj),
            str(orig_usb_obj),
            str(orig_rmi_obj),
            str(orig_keys_obj),
            str(orig_pe_obj),
        ],
        "appended_objects": [str(bl_obj)],
        "new_spmi_object_sha256": sha(spmi_obj),
        "new_spmi_undefined_symbols": new_spmi_undef,
        "new_fb_object_sha256": sha(fb_obj),
        "new_backlight_object_sha256": sha(bl_obj),
        "new_battery_object_sha256": sha(bat_obj),
        "new_usb_debug_object_sha256": sha(usb_obj),
        "new_touch_rmi4_object_sha256": sha(rmi_obj),
        "new_keys_object_sha256": sha(keys_obj),
        "new_platform_expert_object_sha256": sha(pe_obj),
        "source_overrides": source_overrides,
        "candidate_kernel_sha256": sha(kernel),
        "candidate_kernel_bytes": kernel.stat().st_size,
        "wled_stage2_conservative_dimming": True,
        "wled_stage3_level_fade_controlled_pass": True,
        "sync_preclear_qpnp_wled_toggle": True,
        "sweetbattery_antitear_smb2_mask": True,
        "touch_serial_rx_tap_swipe_key": True,
        "wave2_camera_shutter_home_key": True,
        "wave2_pmi8998_haptics_rgb_lpg_readonly": True,
        "wave2_hall_gpio124_readonly": True,
        "wave2_pmi8998_rgb_led_stage2": True,
        "wave2_pmi8998_haptics_stage2": True,
        "verified_ceiling": 2048,
        "min_duty": 16,
        "frozen_sources_and_objects_preserved": True,
        "device_operations": 0,
    }
    (out / "manifest.json").write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
    print(json.dumps(report, indent=2), flush=True)


if __name__ == "__main__":
    main()
