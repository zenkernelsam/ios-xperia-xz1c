#!/usr/bin/env python3
"""Inspect Piebald local storage: app.db schema + subscription-related rows."""
import sqlite3, json, sys

DB = r"C:\Users\Cisco He\AppData\Roaming\piebald\app.db"
con = sqlite3.connect(f"file:{DB.replace(chr(92), '/')}?mode=ro", uri=True)
con.text_factory = lambda b: b.decode("utf-8", errors="replace")
cur = con.cursor()

tables = [r[0] for r in cur.execute("SELECT name FROM sqlite_master WHERE type='table' ORDER BY name")]
print(f"tables ({len(tables)}):")
for t in tables:
    try:
        cnt = cur.execute(f"SELECT COUNT(*) FROM [{t}]").fetchone()[0]
    except Exception as e:
        cnt = f"err:{e}"
    print(f"  {t:40s} rows={cnt}")

print("\n=== subscription/auth/account related schemas ===")
KEYS = ("sub", "auth", "account", "user", "plan", "billing", "workos", "session", "token")
for t in tables:
    if any(k in t.lower() for k in KEYS):
        print(f"\n-- {t}")
        cols = cur.execute(f"PRAGMA table_info([{t}])").fetchall()
        print("   cols:", ", ".join(c[1] for c in cols))
        try:
            rows = cur.execute(f"SELECT * FROM [{t}] LIMIT 3").fetchall()
            for r in rows:
                # redact long values (tokens)
                safe = [(str(v)[:48] + "…" if isinstance(v, (str, bytes)) and len(str(v)) > 48 else v) for v in r]
                print("   row:", safe)
        except Exception as e:
            print("   read err:", e)
con.close()
