# -*- coding: utf-8 -*-
"""清理 shell 重定向失败产生的怪文件名。"""
import subprocess
import os

GIT = r"C:\Users\Cisco He\AppData\Local\GitHubDesktop\app-3.6.4\resources\app\git\cmd\git.exe"
TOP = r"D:\Desktop\Patch"
DIR = os.path.join(TOP, r"PD\GUI\tools\Snapshot")

bad_names = ["action'", "mode'", "slider'", "status", "status'"]

for name in bad_names:
    full = os.path.join(DIR, name)
    if os.path.exists(full):
        with open(full, "rb") as f:
            print(f"{name!r}: {f.read()[:80]}")
        os.remove(full)
        print(f"  已删除磁盘文件")
        r = subprocess.run([GIT, "rm", "--cached", f"PD/GUI/tools/Snapshot/{name}"],
                           cwd=TOP, capture_output=True)
        print("  git rm:", r.stdout.decode(errors="replace").strip() or r.stderr.decode(errors="replace").strip())

r = subprocess.run([GIT, "commit", "-m", "chore: remove stray redirect files"],
                   cwd=TOP, capture_output=True)
print(r.stdout.decode(errors="replace")[:200])
