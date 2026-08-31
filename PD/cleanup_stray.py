# -*- coding: utf-8 -*-
"""删除误生成的怪文件名 ActionTop')。"""
import subprocess
import os

GIT = r"C:\Users\Cisco He\AppData\Local\GitHubDesktop\app-3.6.4\resources\app\git\cmd\git.exe"
TOP = r"D:\Desktop\Patch"
BAD = os.path.join(TOP, r"PD\GUI\winform", "ActionTop')")

# 先看磁盘上是否存在
if os.path.exists(BAD):
    print("磁盘存在，内容前 100 字节：")
    with open(BAD, "rb") as f:
        print(f.read(100))
    os.remove(BAD)
    print("已从磁盘删除")

# 从 git 索引移除
r = subprocess.run([GIT, "rm", "--cached", "PD/GUI/winform/ActionTop')"],
                   cwd=TOP, capture_output=True)
print(r.stdout.decode(errors="replace"))
print(r.stderr.decode(errors="replace"))

# 提交清理
r = subprocess.run([GIT, "commit", "-m", "chore: remove stray file from bad patch rename"],
                   cwd=TOP, capture_output=True)
print(r.stdout.decode(errors="replace"))
