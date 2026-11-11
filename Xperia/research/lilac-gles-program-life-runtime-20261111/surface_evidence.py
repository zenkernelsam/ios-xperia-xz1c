"""Independent real-boot Surface proof, bounded to data and normal return."""
import argparse
import hashlib
import importlib.util
import json
import re
from pathlib import Path
here = Path(__file__).resolve().parent
spec = importlib.util.spec_from_file_location("surface_actual_package", here / "package.py")
package = importlib.util.module_from_spec(spec); spec.loader.exec_module(package)

def only(pattern, text):
    found = list(re.finditer(pattern, text)); assert len(found) == 1, pattern
    return found[0]

def expected_writer_hash():
    h = 14695981039346656037
    colours = ((0, 0, 255, 255), (0, 255, 0, 255), (255, 0, 0, 255), (255, 255, 255, 255))
    for y in range(1624):
        for x in range(750):
            for value in colours[(y >= 812) * 2 + (x >= 375)]: h = ((h ^ value) * 1099511628211) & 0xffffffffffffffff
    return f"{h:016x}"

def verify(directory):
    root = Path(directory); row = json.loads((root / "results.json").read_text(encoding="utf-8"))[-1]
    record = row["artifact"]
    assert not row["simulated"] and row["result"] == "PASS" and record["version"] == 724
    assert record["surface_probe_schema"] == 3 and record["ram_trial_mode"] in ("cpu", "gpu")
    assert row["boot_dispatches"] == row["reset_requests"] == 1
    assert row["reset_ack"] and row["fastboot_returned"] and row["return_log_complete"]
    wire = row["boot_wire"]
    assert wire["serial"] == "BH905ND69G" and wire["retries"] == 0
    assert wire["download_command_attempts"] == wire["boot_command_attempts"] == 1
    image = package.verify(record)
    raw = (root / "cycle-01/serial.raw.log").read_bytes()
    assert hashlib.sha256(raw).hexdigest() == row["log_sha256"]
    returned = package.native.inspect_return(raw, record["token"], row["checkpoint_log_bytes"], require_drain=True)
    assert returned["complete"]
    text = raw.decode("ascii", "replace")
    live = only(r"SWEET LOOP LIVE proto=1 token=" + record["token"], text)
    report = {"source": str(root), "kernel_sha256": record["kernel_sha256"], "image_sha256": record["sha256"],
        "token": record["token"], "log_sha256": row["log_sha256"], "library_sha256": record["ram_library_sha256"],
        "mode": record["ram_trial_mode"], "image": image, "return": returned,
        "return_seconds_with_health": row["reset_to_fastboot_seconds"],
        "panel_ui_colour_touch_fps_not_verified": True, "sound_wireless_not_verified": True}
    if record["ram_trial_mode"] == "cpu":
        package.completed(root, "ramcpu")
        assert re.search(r"SWEET VM RO END snap=2 valid=1 .*writes=0 complete=1", text)
        assert "SWEET RMI4: F12 page=" in text
        assert "SWEET SCATTER READY BEGIN" not in text
        report["actual_new_ram_library_delivery_vm_f12_and_normal_return"] = True
        report["gpu_started"] = False
        return report
    prerequisites = json.loads((root / "runtime-artifact/prerequisites.json").read_text(encoding="utf-8"))
    for name, mode in (("private", "private"), ("ready", "ready"), ("ramcpu", "ramcpu")):
        package.completed(prerequisites[name]["source"], mode)
    ready = only(r"SWEET SCATTER READY END result=0 context=1 identity=1 idle=1 input_bits=36 output_bits=36 native_probe=0", text)
    triangle = only(r"full triangle width=750 height=1624 bytes=4872000 checked=1215626 mismatches=0 fbo=8cd5 linked=1 err=0 hash=e170cd3c625c4a45", text)
    texture = only(r"full texture width=750 height=1624 bytes=4872000 checked=1218000 mismatches=0 linked=1 err=0 hash=ed689397267e7cf5", text)
    sampler = only(r"full surface sampler id=(\d+) handle=(\d+) width=750 height=1624 pitch=3072 bytes=4988928 checked=1218000 mismatches=0 fbo=8cd5 linked=1 err=0 hash=ed689397267e7cf5", text)
    writer = only(r"full surface writer id=(\d+) handle=(\d+) width=750 height=1624 pitch=3072 checked=1218000 mismatches=0 fbo=8cd5 err=0 sync=0 lock=0 hash=([0-9a-f]{16})", text)
    end = only(r"full surface selftest -> PASS phase=writer", text)
    assert live.start() < ready.start() < triangle.start() < texture.start() < sampler.start() < writer.start() < end.start()
    assert sampler.group(1, 2) == writer.group(1, 2)  # identical real IOSurface ID and GEM handle
    assert writer[3] == expected_writer_hash()
    imported = only(r"actual surface import id=" + sampler[1] + r" kr=0 count=3 handle=" + sampler[2] +
        r" gpu=(0x[0-9a-f]+) bytes=4988928 ret=0", text)
    assert ready.start() < imported.start() < sampler.start()
    assert 0x40000000 <= int(imported[1], 0) < 0x80000000 and int(imported[1], 0) % 16384 == 0
    checkpoint = raw[:row["checkpoint_log_bytes"]].decode("ascii", "replace")
    assert "SWEET GPU: scatter timeout " not in checkpoint and "SWEET SCATTER ORPHAN " not in checkpoint
    address = only(r"address probe width=64 height=64 pitch=256 requested=(0x[0-9a-f]+) returned=(0x[0-9a-f]+) id=(\d+) lock=0 layout=1 checked=4096 mismatches=(\d+) hash=([0-9a-f]{16}) retained_caller=1", text)
    assert int(address[4]) == 0 and address[1] != address[2]
    initial = only(r"surface initial copy id="+address[3]+r" width=64 height=64 bpe=4 pitch=256 bytes=16384 source_nonzero=(\d+) read=0 write=0 lock=0 unlock=0 attempted=f result=0 hash=([0-9a-f]{16}) snapshot=1",text)
    assert int(initial[1]) > 0 and initial[2] == address[5] and live.start() < initial.start() < address.start()
    props = [m.group(0) for m in re.finditer(r"sweetgl: surface props via=.*forwarded=1", checkpoint)]
    copies = [m.group(0) for m in re.finditer(r"sweetgl: surface initial copy id=.*snapshot=1",checkpoint)]
    gate = only(r"surface copy gate id=" + address[3] + r" seed=0 planes=0 elements=1x1 new=1", text)
    assert gate.start() < initial.start()
    table_copies = list(re.finditer(r"surface initial copy id=(\d+) width=256 height=1 bpe=2 pitch=672 bytes=512 source_nonzero=512 read=0 write=0 lock=0 unlock=0 attempted=f result=0 hash=([0-9a-f]{16}) snapshot=1", checkpoint))
    assert table_copies
    for item in table_copies:
        assert re.search(r"texImageIOSurface surf " + item[1] + r" tex \d+ 256x1 pitch 672 .*copied \(seed 2, 256 of 256 last bytes set, 512 bytes set,.*err 0", checkpoint)
    glyph_copies = list(re.finditer(r"surface initial copy id=(\d+) width=60 height=60 bpe=4 pitch=240 bytes=14400 source_nonzero=(\d+) read=0 write=0 lock=0 unlock=0 attempted=f result=0 hash=([0-9a-f]{16}) snapshot=1", checkpoint))
    assert glyph_copies and all(int(item[2]) > 0 for item in glyph_copies)
    for item in glyph_copies:
        assert re.search(r"attachImage surf " + item[1] + r" tex \d+ 60x60 pitch 240 .*copied \(seed 2, .* " + item[2] + r" bytes set,.*err 0", checkpoint)
    report["actual_ui_lut_snapshot_and_gpu_texture_upload_restored"] = True
    report["actual_ui_small_bitmap_snapshot_and_gpu_texture_upload_restored"] = True
    report["actual_ui_colour_table_ids"] = [int(item[1]) for item in table_copies]
    report["actual_ui_small_bitmap_ids"] = [int(item[1]) for item in glyph_copies]
    report["actual_initial_snapshot_control_pixels_correct"] = True
    report["initial_copy_events"] = copies
    report["full_later_shared_updates_and_caller_memory_alias_not_verified"] = True
    report.update({"actual_gles_renderer": "FD540/Mesa24.3.4/GLES3.1", "full_canvas": [750, 1624],
        "actual_iosurface_id": int(sampler[1]), "actual_gem_handle": int(sampler[2]), "actual_gpu_alias": imported[1],
        "cpu_seed_to_gpu_sampler_checked": 1218000, "gpu_writer_to_cpu_checked": 1218000,
        "sampler_mismatches": 0, "writer_mismatches": 0, "sampler_hash": "ed689397267e7cf5",
        "writer_bgra_hash": writer[3], "actual_surface_import_bidirectional_pixel_coherence": True,
        "creator_address_probe": {"requested": address[1], "returned": address[2], "id": int(address[3]),
            "checked": 4096, "mismatches": int(address[4]), "hash": address[5],
            "caller_buffer_retained": True, "cpu_only_observation": True},
        "actual_creation_metadata": props, "return_phase_retained_orphans": text[row["checkpoint_log_bytes"]:].count("SWEET SCATTER ORPHAN "),
        "return_phase_all_resources_not_claimed_released": True})
    return report

if __name__ == "__main__":
    p = argparse.ArgumentParser(); p.add_argument("directory"); p.add_argument("--output"); args = p.parse_args()
    result = verify(args.directory)
    if args.output: Path(args.output).write_text(json.dumps(result, indent=2) + "\n", encoding="utf-8")
    print(json.dumps({key: value for key, value in result.items() if key not in ("image", "return", "actual_creation_metadata")}, indent=2))
