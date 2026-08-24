import re
p = r"D:\Desktop\Patch\PLECS\work_blockset_win\plecs.mexw64.orig"
d = open(p, "rb").read()
runs = re.findall(rb"[\x20-\x7e]{6,}", d)
for kw in ("disabled", "valid", "operations", "found", "No valid", "editor"):
    print(f"=== ascii strings containing '{kw}' ===")
    seen = set()
    for r in runs:
        s = r.decode()
        if kw.lower() in s.lower():
            if s[:50] in seen:
                continue
            seen.add(s[:50])
            print("  " + s[:130])
    print()
