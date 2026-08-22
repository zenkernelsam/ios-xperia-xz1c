from pathlib import Path

# 4.9 Linux 包对照：PLECS.bin 里有没有 Fusion / WindowsVista 候选列表
data = Path(r"D:\Desktop\Patch\PLECS\archive\linux_patched_v2").parent
import subprocess, sys
# 先解包 4.9
out = Path(r"D:\Desktop\Patch\PLECS\archive\linux_extract_49")
if not out.exists():
    import tarfile
    out.mkdir(parents=True)
    with tarfile.open(r"D:\Desktop\Patch\PLECS\archive\linux_patched_v2\PLECS_4.9.10_linux64_patched_v2.tar.gz", "r:gz") as tf:
        tf.extractall(out)

bin49 = out / "plecs" / "PLECS.bin"
d = bin49.read_bytes()
print(f"4.9 PLECS.bin size: {len(d):,}")
for pat in (b"WindowsVista", b"Fusion"):
    cnt = d.count(pat)
    print(f"{pat.decode()}: x{cnt}")
    i = d.find(pat)
    shown = 0
    while i != -1 and shown < 6:
        ctx = d[max(0,i-48):i+56]
        asc = "".join(chr(c) if 32 <= c < 127 else "." for c in ctx)
        if not any(x in asc for x in ("llvm", "Loop", "loop", "Macro", "N12_")):
            print(f"  @{hex(i)}: {asc!r}")
            shown += 1
        i = d.find(pat, i + 1)
