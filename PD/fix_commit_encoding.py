#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""amend_commit_msg.py - 修正最新 commit 的乱码消息"""
import ctypes, os, struct, subprocess, sys

GIT = r"C:\Users\Cisco He\AppData\Local\GitHubDesktop\app-3.6.4\resources\app\git\cmd\git.exe"
TOP = r"D:\Desktop\Patch"

MSG = (
    "docs(PD): 0x07C3副作用警告 - 写0x04会切断AC标志导致PD断联\n\n"
    "- 写0x07C3=0x04会切断EC的AC-present标志(bit0)\n"
    "- EC停止向充电IC发送SMBus指令 -> 充电IC无负载 -> 小米IP2726掉回5V safe mode\n"
    "- Windows同时显示不在充电+未接通电源(ACPI层面PowerOnline=False)\n"
    "- 换联想充电头正常协商20V确认硬件无损\n"
    "- 修复: 恢复0x07C3=0x07 + 物理拔插充电头 -> PD冷启动协商恢复正常\n"
    "- 教训: 不要在机器运行时写0x07C3=0x04, 正确流程是先拔头再写再插回"
)

env = dict(os.environ)
env["GIT_EDITOR"] = "true"  # 不打开编辑器

r = subprocess.run(
    [GIT, "commit", "--amend", "-m", MSG],
    cwd=TOP, capture_output=True, env=env,
)
if r.returncode != 0:
    print(r.stderr.decode("utf-8", errors="replace"))
    sys.exit(1)

print(r.stdout.decode("utf-8", errors="replace"))

# 验证
v = subprocess.run(
    [GIT, "log", "-1", "--pretty=%s"],
    cwd=TOP, capture_output=True,
)
print("verify:", v.stdout.decode("utf-8"))
