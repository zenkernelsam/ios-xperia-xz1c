#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
git_commit.py - 安全的 git commit（UTF-8 编码，不会乱码）
==========================================================
用法: python git_commit.py "commit message"
之后: python git_commit.py --push  （如需推送）
"""
import subprocess
import sys
import os

GIT = r"C:\Users\Cisco He\AppData\Local\GitHubDesktop\app-3.6.4\resources\app\git\cmd\git.exe"
TOP = r"D:\Desktop\Patch"

def git(*args):
    r = subprocess.run([GIT, *args], cwd=TOP, capture_output=True)
    out = r.stdout.decode("utf-8", errors="replace")
    err = r.stderr.decode("utf-8", errors="replace")
    return r.returncode, out, err

def main():
    if len(sys.argv) < 2:
        print("用法: python git_commit.py \"message\" [--push]")
        sys.exit(1)

    msg = sys.argv[1]
    push = "--push" in sys.argv

    rc, out, err = git("add", "-A")
    if rc != 0:
        print("add failed:", err); sys.exit(1)

    rc, out, err = git("commit", "-m", msg)
    if rc != 0:
        print("commit failed:", err); sys.exit(1)
    print(out)

    if push:
        rc, out, err = git("push", "--force-with-lease")
        if rc != 0:
            print("push failed:", err); sys.exit(1)
        print("pushed")

if __name__ == "__main__":
    main()
