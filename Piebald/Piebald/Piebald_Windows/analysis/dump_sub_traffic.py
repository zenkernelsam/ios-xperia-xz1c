#!/usr/bin/env python3
"""Dump subscription-related HTTP traffic recorded by Piebald itself."""
import sqlite3

DB = r"C:\Users\Cisco He\AppData\Roaming\piebald\app.db"
con = sqlite3.connect(f"file:{DB.replace(chr(92), '/')}?mode=ro", uri=True)
con.text_factory = lambda b: b.decode("utf-8", errors="replace")
cur = con.cursor()

cols_req = [c[1] for c in cur.execute("PRAGMA table_info(http_requests)").fetchall()]
cols_res = [c[1] for c in cur.execute("PRAGMA table_info(http_responses)").fetchall()]
print("http_requests cols:", cols_req)
print("http_responses cols:", cols_res)
print()

# find subscription-related requests
rows = cur.execute("""
    SELECT id, url, method, created_at FROM http_requests
    WHERE url LIKE '%subscription%' OR url LIKE '%workos%' OR url LIKE '%entitle%'
    ORDER BY id DESC LIMIT 10
""").fetchall()
print(f"subscription-ish requests: {len(rows)}")
req_ids = []
for r in rows:
    print(" ", r)
    req_ids.append(r[0])

if req_ids:
    print("\n=== latest subscription response ===")
    rid = req_ids[0]
    res = cur.execute(f"SELECT * FROM http_responses WHERE request_id={rid}").fetchall() \
        if "request_id" in cols_res else []
    if not res:
        # try to discover the FK column name
        for c in cols_res:
            if "request" in c:
                res = cur.execute(f"SELECT * FROM http_responses WHERE {c}={rid}").fetchall()
                break
    for row in res[:1]:
        for cname, val in zip(cols_res, row):
            v = str(val)
            print(f"  {cname}: {v[:600]}")
