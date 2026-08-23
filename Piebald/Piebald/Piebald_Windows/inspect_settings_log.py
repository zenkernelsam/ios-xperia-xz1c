#!/usr/bin/env python3
"""Dump settings table keys + scan today's log for subscription activity."""
import sqlite3, re

DB = r"C:\Users\Cisco He\AppData\Roaming\piebald\app.db"
LOG = r"C:\Users\Cisco He\AppData\Roaming\piebald\logs\2026-08-22.log"

con = sqlite3.connect(f"file:{DB.replace(chr(92), '/')}?mode=ro", uri=True)
cur = con.cursor()
cols = [c[1] for c in cur.execute("PRAGMA table_info(settings)").fetchall()]
print("settings cols:", cols)
print("\n=== all settings rows ===")
for r in cur.execute("SELECT * FROM settings"):
    line = str(r)
    print(" ", line[:160])
con.close()

print("\n=== log: subscription-related lines ===")
pat = re.compile(r"subscri|plan|workos|session", re.I)
n = 0
with open(LOG, encoding="utf-8", errors="replace") as f:
    for line in f:
        if pat.search(line):
            n += 1
            if n <= 40:
                print(" ", line.rstrip()[:180])
print(f"(total {n} matching lines)")
