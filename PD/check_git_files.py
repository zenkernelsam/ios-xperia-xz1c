# -*- coding: utf-8 -*-
"""检查 git 索引中是否有上次 commit 误生成的怪文件名（ActionTop')。"""
import subprocess

GIT = r"C:\Users\Cisco He\AppData\Local\GitHubDesktop\app-3.6.4\resources\app\git\cmd\git.exe"
r = subprocess.run([GIT, "ls-files"], cwd=r"D:\Desktop\Patch", capture_output=True)
lines = r.stdout.decode(errors="replace").splitlines()
bad = [l for l in lines if "ActionTop'" in l or l.endswith("'")]
print("异常文件名:", bad if bad else "无")

# 列出 winform 目录的 git 文件
wf = [l for l in lines if "winform/" in l]
print("\nwinform/ 下的文件:")
for l in wf:
    print(" ", l)
