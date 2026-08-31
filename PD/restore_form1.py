# -*- coding: utf-8 -*-
"""从 git 历史恢复 Form1.cs（回滚误提交 95816e3，取 00625a6 的版本）。"""
import subprocess

GIT = r"C:\Users\Cisco He\AppData\Local\GitHubDesktop\app-3.6.4\resources\app\git\cmd\git.exe"
TOP = r"D:\Desktop\Patch"
FILE = "PD/GUI/winform/Form1.cs"


def git(*args):
    r = subprocess.run([GIT, *args], cwd=TOP, capture_output=True)
    out = r.stdout.decode("utf-8", errors="replace")
    err = r.stderr.decode("utf-8", errors="replace")
    print(f"$ git {' '.join(args)}\n{out}{err}")
    return r.returncode


# 1. 确认历史
git("log", "--oneline", "-3")

# 2. 从 00625a6 取出 Form1.cs（写入工作区 + 暂存区）
rc = git("checkout", "00625a6", "--", FILE)
print("checkout rc =", rc)

# 3. reset 会把暂存区里误提交的空文件覆盖回正确内容（工作区+index 都指向 00625a6 版本）
import os
size = os.path.getsize(os.path.join(TOP, FILE.replace("/", "\\")))
print("恢复后文件大小 =", size, "bytes")
assert size > 50000, "文件恢复异常！"
print("Form1.cs 已恢复")
