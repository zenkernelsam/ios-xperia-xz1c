"""Build and verify a self-contained HFS image for a future RAM-only trial."""
import hashlib, json, shutil, struct, subprocess, sys
from pathlib import Path

here = Path(__file__).resolve().parent
out = here / "sources/out"
folder = here / "ramfs"
assert (here / "build.rc").read_text().strip() == "0"
if sys.argv[1:] == ["--retry"] and folder.exists():
    index = 1
    while (here / ("ramfs-attempt" + str(index))).exists():
        index += 1
    archive = here / ("ramfs-attempt" + str(index))
    assert folder.resolve().parent == here.resolve() and archive.resolve().parent == here.resolve()
    assert not archive.exists()
    folder.rename(archive)
assert not folder.exists(), "Preserve existing image candidates"
folder.mkdir()
def run(argv, timeout=60):
    result = subprocess.run(argv, capture_output=True, text=True, timeout=timeout)
    if result.returncode:
        print(result.stdout, result.stderr, flush=True)
        raise SystemExit(result.returncode)
    return result.stdout
def text_hash(path):
    raw = path.read_bytes()
    assert raw[:4] == b"\xcf\xfa\xed\xfe"
    commands = struct.unpack_from("<I", raw, 16)[0]
    at = 32
    for _ in range(commands):
        command, size = struct.unpack_from("<II", raw, at)
        assert size >= 8
        if command == 0x19:
            count = struct.unpack_from("<I", raw, at + 64)[0]
            for i in range(count):
                section = at + 72 + i * 80
                if raw[section:section + 16].split(b"\0", 1)[0] == b"__text":
                    length = struct.unpack_from("<Q", raw, section + 40)[0]
                    offset = struct.unpack_from("<I", raw, section + 48)[0]
                    return hashlib.sha256(raw[offset:offset + length]).hexdigest()
        at += size
    raise AssertionError("Missing __text")
library = folder / "sweetgl.dylib"
api = folder / "libglapi.0.dylib"
shutil.copy2(out / library.name, library)
shutil.copy2(out / api.name, api)
original_text = text_hash(library)
run(["install_name_tool", "-id", "/dev/sglram/sweetgl.dylib",
     "-change", "/usr/lib/libglapi.0.dylib", "/dev/sglram/libglapi.0.dylib", str(library)])
run(["install_name_tool", "-id", "/dev/sglram/libglapi.0.dylib", str(api)])
for path in (library, api):
    run(["codesign", "-f", "-s", "-", str(path)])
    run(["codesign", "--verify", str(path)])
assert text_hash(library) == original_text, "Loader path edits changed executable code"
image = folder / "glram.dmg"
mount = folder / "mount"
mount.mkdir()
run(["hdiutil", "create", "-size", "32m", "-fs", "HFS+", "-volname", "SGL681",
     "-layout", "NONE", str(image)])
run(["hdiutil", "attach", "-nobrowse", "-mountpoint", str(mount), str(image)])
try:
    for path in (library, api):
        shutil.copy2(path, mount / path.name)
        assert hashlib.sha256((mount / path.name).read_bytes()).digest() == hashlib.sha256(path.read_bytes()).digest()
    (mount / "manifest.json").write_text(json.dumps({
        path.name: {"bytes": path.stat().st_size, "sha256": hashlib.sha256(path.read_bytes()).hexdigest()}
        for path in (library, api)}, indent=2) + "\n")
    run(["sync"])
finally:
    run(["hdiutil", "detach", str(mount)])
raw = image.read_bytes()[:32 << 20]
assert len(raw) == 32 << 20 and raw[1024:1026] == b"H+"
block_size, blocks = struct.unpack_from(">II", raw, 1024 + 40)
assert block_size * blocks == len(raw)
path = folder / "glram.raw"
path.write_bytes(raw)
run(["hdiutil", "attach", "-imagekey", "diskimage-class=CRawDiskImage",
     "-readonly", "-nobrowse", "-mountpoint", str(mount), str(path)])
try:
    assert hashlib.sha256((mount / library.name).read_bytes()).digest() == hashlib.sha256(library.read_bytes()).digest()
    assert hashlib.sha256((mount / api.name).read_bytes()).digest() == hashlib.sha256(api.read_bytes()).digest()
finally:
    run(["hdiutil", "detach", str(mount)])
def fnv(path):
    value = 14695981039346656037
    for byte in path.read_bytes():
        value = ((value ^ byte) * 1099511628211) & 0xffffffffffffffff
    return f"{value:016x}"
record = {"image_bytes": len(raw), "image_sha256": hashlib.sha256(raw).hexdigest(),
          "hfs_block_size": block_size, "hfs_blocks": blocks, "readonly_host_verified": True,
          "library_sha256": hashlib.sha256(library.read_bytes()).hexdigest(),
          "library_bytes": library.stat().st_size, "library_fnv64": fnv(library),
          "api_sha256": hashlib.sha256(api.read_bytes()).hexdigest(),
          "text_section_sha256_unchanged": original_text,
          "future_mount_path": "/dev/sglram"}
(folder / "manifest.json").write_text(json.dumps(record, indent=2) + "\n")
print(json.dumps(record), flush=True)
