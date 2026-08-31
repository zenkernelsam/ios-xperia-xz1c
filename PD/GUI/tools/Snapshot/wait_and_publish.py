# -*- coding: utf-8 -*-
"""等待 winform.exe 退出后执行正式构建+发布（轮询最多 120 秒）。"""
import subprocess
import time
import os

GIT = r"C:\Users\Cisco He\AppData\Local\GitHubDesktop\app-3.6.4\resources\app\git\cmd\git.exe"
TASKLIST = "tasklist"


def winform_running():
    r = subprocess.run(["tasklist", "/FI", "IMAGENAME eq winform.exe"],
                       capture_output=True, text=True)
    return "winform.exe" in r.stdout


print("检查 winform.exe 是否运行…")
for i in range(24):
    if not winform_running():
        print("已退出，开始构建+发布")
        break
    print(f"  仍在运行，等待 5 秒 ({i + 1}/24)…")
    time.sleep(5)
else:
    raise SystemExit("winform.exe 仍未退出——请手动关闭后重试")

os.chdir(r"D:\Desktop\Patch\PD\GUI\winform")
r = subprocess.run(["dotnet", "build", "winform.csproj", "-c", "Release"], capture_output=True, text=True)
tail = "\n".join(r.stdout.splitlines()[-3:])
print(tail)
if "已成功" not in r.stdout and "error" in r.stdout.lower():
    raise SystemExit("构建失败")

r = subprocess.run([
    "dotnet", "publish", "winform.csproj", "-c", "Release", "-r", "win-x64",
    "--self-contained", "true", "-p:PublishAot=false", "-p:Trimming=false",
    "-o", r"..\publish",
], capture_output=True, text=True)
print("\n".join(r.stdout.splitlines()[-3:]))
print("publish done:", "已成功" in r.stdout or "成功" in r.stdout)
