import re, os

BINS = [
    (r"D:\Desktop\Patch\PLECS\work_blockset_win\plecs.mexw64.orig", "MEX"),
    (r"D:\Desktop\Patch\PLECS\work_blockset_win\plecsrsim.dll.orig", "RSIM"),
    (r"D:\Desktop\Patch\PLECS\work_blockset_win\PLEBS.exe.orig", "EXE"),
]
KWS = ("editing", "edit", "disabl", "valid", "No valid", "operation", "found")

for path, tag in BINS:
    d = open(path, "rb").read()
    runs = re.findall(rb"[\x20-\x7e]{6,}", d)
    print("=" * 70)
    print(tag, path.split("\\")[-1])
    for kw in KWS:
        seen = set()
        out = []
        for r in runs:
            s = r.decode()
            if kw.lower() in s.lower():
                key = s[:60]
                if key not in seen:
                    seen.add(key)
                    out.append(s[:140])
        if out:
            print(f"--- '{kw}' x{len(out)} ---")
            for s in out[:20]:
                print("   " + s)
