import hashlib

orig = open(r"D:\Desktop\Patch\PLECS\work_blockset_win\PLEBS.exe.orig", "rb").read()
fin  = open(r"D:\Desktop\Patch\PLECS\work_blockset_win\zip_extract\bin\win64\PLECS.windowsvista.uipatched.exe", "rb").read()
assert len(orig) == len(fin), "size mismatch"
diffs = [i for i in range(len(orig)) if orig[i] != fin[i]]
runs = []
if diffs:
    s = p = diffs[0]
    for d in diffs[1:]:
        if d != p + 1:
            runs.append((s, p)); s = d
        p = d
    runs.append((s, p))
print(f"total diff bytes: {len(diffs)}, runs: {len(runs)}")
for s, e in runs:
    print(f"  run 0x{s:X}-0x{e:X} ({e-s+1}B): {orig[s:e+1].hex(' ')} -> {fin[s:e+1].hex(' ')}")
print("final sha256:", hashlib.sha256(fin).hexdigest())
