#!/usr/bin/env python3
"""hash_linux_v2_compare.py - 本地 archive\linux_patched_v2 vs Nextcloud v2 的
两个 Linux tar.gz 做 MD5 对比。结果落盘供下个会话删除审批引用。"""
import hashlib
import os

LOCAL = r"D:\Desktop\Patch\PLECS\archive\linux_patched_v2"
NC_ROOT = r"D:\Nextcloud"


def md5_big(p):
    h = hashlib.md5()
    with open(p, "rb") as f:
        for chunk in iter(lambda: f.read(1 << 22), b""):
            h.update(chunk)
    return h.hexdigest()


def sha256_big(p):
    h = hashlib.sha256()
    with open(p, "rb") as f:
        for chunk in iter(lambda: f.read(1 << 22), b""):
            h.update(chunk)
    return h.hexdigest()


# 定位 Nextcloud 的 v2 目录（2 字符工具目录名，绕编码）
nc_v2 = None
for d in os.listdir(NC_ROOT):
    full = os.path.join(NC_ROOT, d)
    if os.path.isdir(full) and len(d) == 2 and d != "PCB":
        cand = os.path.join(full, "PLECS_Patched", "v2")
        if os.path.isdir(cand):
            nc_v2 = cand
            break
assert nc_v2, "Nextcloud v2 not found"
print("Nextcloud v2:", nc_v2)
print()

results = {}
for name in ("PLECS_4.9.10_linux64_patched_v2.tar.gz",
             "PLECS_5.0.6_linux64_patched_v2.tar.gz"):
    lp = os.path.join(LOCAL, name)
    np = os.path.join(nc_v2, name)
    print(f"== {name}")
    if not os.path.exists(lp):
        print("   LOCAL MISSING")
        continue
    if not os.path.exists(np):
        print("   NEXTCLOUD MISSING")
        continue
    ls, ns = os.path.getsize(lp), os.path.getsize(np)
    print(f"   size local={ls:,}  nc={ns:,}  {'SAME' if ls==ns else 'DIFF'}")
    lm, nm = md5_big(lp), md5_big(np)
    print(f"   md5  local={lm}")
    print(f"   md5  nc    ={nm}")
    same = lm == nm
    print(f"   MATCH: {same}")
    if not same:
        print(f"   sha256 local={sha256_big(lp)}")
        print(f"   sha256 nc    ={sha256_big(np)}")
    results[name] = same
    print()

print("=== SUMMARY ===")
for k, v in results.items():
    print(f"  {k}: {'IDENTICAL -> local deletable' if v else 'DIFFERENT -> keep both, need triage'}")
