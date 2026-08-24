import re, os

BINS = [
    (r"D:\Desktop\Patch\PLECS\work_blockset_win\plecs.mexw64.orig", "MEX"),
    (r"D:\Desktop\Patch\PLECS\work_blockset_win\plecsrsim.dll.orig", "RSIM"),
    (r"D:\Desktop\Patch\PLECS\work_blockset_win\PLEBS.exe.orig", "EXE"),
]
KWS = ("operations are", "are disabled", "No %1", "No %2", "%1 found", "license %",
       "viewer mode", "Viewer mode", "full license", "full PLECS")

for path, tag in BINS:
    d = open(path, "rb").read()
    runs = re.findall(rb"[\x20-\x7e]{6,}", d)
    print("=" * 70)
    print(tag)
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
            for s in out[:15]:
                print("   " + s)
