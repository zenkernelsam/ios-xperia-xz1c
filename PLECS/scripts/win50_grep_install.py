#!/usr/bin/env python3
"""Grep all text files in the Blockset install for the gate message / license logic."""
import os

ROOT = r"C:\Program Files\Plexim\PLECS Blockset 5.0 (64 bit)"
NEEDLES = ["No valid license", "valid license", "license found", "editing operations",
           "editing", "disabled", "license"]

# only files where grep makes sense
EXTS = {".m", ".p", ".tlc", ".txt", ".xml", ".html", ".md", ".lic"}

print("=== .m / .tlc / .txt / .xml files mentioning license-ish words ===")
hits = 0
for root, dirs, files in os.walk(ROOT):
    # skip huge/irrelevant trees
    if any(s in root for s in ("demos", "examples", "onlinehelp", "fonts")):
        continue
    for f in files:
        ext = os.path.splitext(f)[1].lower()
        if ext not in EXTS:
            continue
        p = os.path.join(root, f)
        try:
            raw = open(p, "rb").read()
        except Exception:
            continue
        text = raw.decode("utf-8", errors="ignore")
        for n in NEEDLES:
            if n.lower() in text.lower():
                print(f"[{n}] {p}  ({len(raw)}B)")
                hits += 1
print(f"total hits: {hits}")

print()
print("=== private/ dir listing ===")
PRIV = os.path.join(ROOT, "private")
if os.path.isdir(PRIV):
    for f in sorted(os.listdir(PRIV)):
        p = os.path.join(PRIV, f)
        print(f"  {f}  ({os.path.getsize(p)}B)")
