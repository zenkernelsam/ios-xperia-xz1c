"""Build permanent minimal zero-log wallpaper_shim.dylib and run Host ASan/UBSan tests."""
import argparse, hashlib, json, subprocess
from pathlib import Path

root = Path(__file__).resolve().parents[2]
p = argparse.ArgumentParser()
p.add_argument('--output', required=True)
a = p.parse_args()

out = Path(a.output).absolute()
assert out.is_relative_to(root / 'build') and not out.exists()
out.mkdir(parents=True)

source = root / 'gpu/compat/WallpaperScreenClassShim.m'
test_source = root / 'tools/build/test_wallpaper_screenclass_shim.m'
builder_source = root / 'tools/build/build_wallpaper_shim.py'
before = source.read_bytes()

def sha(data):
    return hashlib.sha256(data).hexdigest()

def run(argv, name):
    result = subprocess.run(list(map(str, argv)), capture_output=True, text=True)
    (out / (name + '.log')).write_text(result.stdout + result.stderr, encoding='utf-8')
    assert result.returncode == 0, result.stdout + result.stderr
    return result.stdout

# 1. Host ASan/UBSan unit test
run([
    'clang', '-fobjc-exceptions', '-O1', '-g', '-Wall', '-Wextra', '-Werror',
    '-fsanitize=address,undefined', '-fno-sanitize-recover=all',
    test_source, '-framework', 'Foundation', '-lobjc',
    '-o', out / 'test_wallpaper_screenclass_shim',
], 'host-compile')
host_out = run([out / 'test_wallpaper_screenclass_shim'], 'host-test')
assert 'WallpaperScreenClassShim host ASan/UBSan PASS:' in host_out

# 2. ARM64 iOS dylib (minimal, zero-log, adhoc signed)
library = out / 'wallpaper_shim.dylib'
run([
    'xcrun', '--sdk', 'iphoneos', 'clang', '-arch', 'arm64', '-miphoneos-version-min=16.0',
    '-fobjc-exceptions', '-Os', '-Wall', '-Wextra', '-Werror', '-dynamiclib',
    '-Wl,-dead_strip', '-Wl,-not_for_dyld_shared_cache',
    '-install_name', '/dev/sglram/w',
    source, '-framework', 'Foundation', '-lobjc',
    '-o', library,
], 'ios-compile')
run(['codesign', '-f', '-s', '-', library], 'codesign')
run(['codesign', '--verify', library], 'verify-signature')
assert source.read_bytes() == before

manifest = {
    'revision': 1,
    'target_process': 'CollectionsPoster',
    'selector': '+[WKWallpaperBundle shouldLoadWallpaperBundleAtURL:]',
    'target_logical_screen_class': '375w-812h@3x~iphone',
    'preserves_display_geometry': True,
    'zero_log': True,
    'host_asan_ubsan_passed': True,
    'library_sha256': sha(library.read_bytes()),
    'library_bytes': library.stat().st_size,
    'source_files': {
        'gpu/compat/WallpaperScreenClassShim.m': sha(before),
        'tools/build/test_wallpaper_screenclass_shim.m': sha(test_source.read_bytes()),
        'tools/build/build_wallpaper_shim.py': sha(builder_source.read_bytes()),
    },
    'device_operations': 0,
}
(out / 'manifest.json').write_text(json.dumps(manifest, indent=2) + '\n', encoding='utf-8')
print(json.dumps(manifest, indent=2))
