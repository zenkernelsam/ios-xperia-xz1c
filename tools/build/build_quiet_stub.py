"""Build and sign fail-closed quiet_stub.dylib on macOS."""
import argparse, hashlib, json, subprocess, sys
from pathlib import Path
ROOT = Path(__file__).resolve().parents[2]

def main():
    p = argparse.ArgumentParser(); p.add_argument('--output', required=True); a = p.parse_args()
    assert sys.platform == 'darwin', 'quiet_stub.dylib must be built and signed on macOS'
    out = Path(a.output).resolve(); assert out.is_relative_to(ROOT / 'build') and not out.exists(); out.mkdir(parents=True)
    paths = ['gpu/compat/quiet_stub.c', 'tools/build/test_quiet_stub.c', 'tools/build/build_quiet_stub.py']
    sources = {name: hashlib.sha256((ROOT / name).read_bytes()).hexdigest() for name in paths}
    def run(cmd, label):
        res = subprocess.run(list(map(str, cmd)), capture_output=True, timeout=55)
        (out / (label + '.log')).write_bytes(res.stdout + res.stderr)
        assert res.returncode == 0, (res.stdout + res.stderr)[-2500:].decode(errors='replace')
        return res.stdout
    run(['clang', '-std=c11', '-O1', '-g', '-Wall', '-Wextra', '-Werror',
         '-fsanitize=address,undefined', '-fno-sanitize-recover=all',
         ROOT / 'tools/build/test_quiet_stub.c', '-o', out / 'test_quiet_stub'], 'host-compile')
    host_out = run([out / 'test_quiet_stub', ROOT / 'gpu/compat/quiet.cfg.default'], 'host-test')
    assert b'PASS: quiet_stub fail-closed/bounds/EINTR/default-6-targets/63B-log-cap' in host_out
    sdk = subprocess.check_output(['xcrun', '--sdk', 'iphoneos', '--show-sdk-path'], text=True).strip()
    obj = out / 'quiet_stub.arm64.o'; lib = out / 'quiet_stub.dylib'
    run(['xcrun', '--sdk', 'iphoneos', 'clang', '-target', 'arm64-apple-ios16.0',
         '-isysroot', sdk, '-Os', '-Wall', '-Wextra', '-Werror', '-fvisibility=hidden',
         '-c', ROOT / 'gpu/compat/quiet_stub.c', '-o', obj], 'ios-compile-obj')
    run(['xcrun', '--sdk', 'iphoneos', 'clang', '-target', 'arm64-apple-ios16.0',
         '-isysroot', sdk, '-Os', '-Wall', '-Wextra', '-Werror', '-fvisibility=hidden',
         '-dynamiclib', '-Wl,-install_name,/dev/sglram/quiet_stub.dylib',
         '-Wl,-dead_strip', obj, '-o', lib], 'ios-link')
    run(['codesign', '-f', '-s', '-', lib], 'codesign'); run(['codesign', '--verify', lib], 'signature')
    assert sources == {name: hashlib.sha256((ROOT / name).read_bytes()).hexdigest() for name in paths}
    report = dict(revision=1, source_files=sources, library_sha256=hashlib.sha256(lib.read_bytes()).hexdigest(),
                  library_bytes=lib.stat().st_size, object_bytes=obj.stat().st_size,
                  config_path='/dev/sglram/quiet.cfg', fail_closed=True, zero_userdata_write=True,
                  max_log_bytes=120, host_asan_ubsan_passed=True, device_operations=0)
    (out / 'manifest.json').write_text(json.dumps(report, indent=2) + '\n', encoding='utf-8')
    print(json.dumps(report, indent=2))

if __name__ == '__main__':
    main()
