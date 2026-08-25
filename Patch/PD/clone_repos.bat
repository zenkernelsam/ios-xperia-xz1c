@echo off
set GIT="C:\Users\Cisco He\AppData\Local\GitHubDesktop\app-3.6.4\resources\app\git\cmd\git.exe"
cd /d "D:\Desktop\Patch\Patch\PD"
if not exist src mkdir src
cd src
echo === clone mech-forza-control ===
%GIT% clone --depth 1 https://github.com/minortex/mech-forza-control.git 2>&1
echo === clone wujie14X-Linux-Driver ===
%GIT% clone --depth 1 https://github.com/LongSang01/wujie14X-Linux-Driver.git 2>&1
echo === done ===
dir /b
