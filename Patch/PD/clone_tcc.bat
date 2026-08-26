@echo off
set GIT="C:\Users\Cisco He\AppData\Local\GitHubDesktop\app-3.6.4\resources\app\git\cmd\git.exe"
cd /d "D:\Desktop\Patch\Patch\PD\src"
%GIT% clone --depth 1 https://github.com/tuxedocomputers/tuxedo-control-center.git 2>&1
echo done
