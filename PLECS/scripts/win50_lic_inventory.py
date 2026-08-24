import re
p = r"D:\Desktop\Patch\PLECS\work_blockset_win\plecs.mexw64.orig"
d = open(p, "rb").read()
# extract all ASCII runs >= 6 chars containing 'license' (case-insensitive)
runs = re.findall(rb"[\x20-\x7e]{6,}", d)
seen = set()
print(f"total ascii runs: {len(runs)}")
hits = 0
for r in runs:
    s = r.decode()
    if "license" in s.lower():
        key = s[:60]
        if key in seen:
            continue
        seen.add(key)
        hits += 1
        print("  " + s[:120])
print(f"unique license-strings: {hits}")
