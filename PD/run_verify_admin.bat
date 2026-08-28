@echo off
setlocal EnableExtensions
title Wujie14X GUI 基础验证 (自提权)

rem ============================================================
rem  用法: run_verify_admin.bat            只读审计
rem        run_verify_admin.bat --test8    加 0x07CC 写探针
rem        run_verify_admin.bat --test8 --exp  再加 EXP 上限路线判决实验
rem ============================================================

rem ---- 参数透传 ----
set "ARGS=%*"

rem ---- 自提权: 非管理员则经 PowerShell 弹 UAC 重启自身 (与项目 run_*_admin.ps1 同思路) ----
net session >nul 2>&1
if %errorlevel% neq 0 (
    echo [.] 请求管理员权限 ^(UAC 弹窗请点是^)...
    powershell -NoProfile -Command "Start-Process -FilePath '%~f0' -ArgumentList '%ARGS%' -Verb RunAs"
    exit /b
)

cd /d "%~dp0"
echo ============================================================
echo  以管理员运行: verify_gui_foundation.py %ARGS%
echo  输出: verify_result.txt (结束时自动打开)
echo ============================================================
python "%~dp0verify_gui_foundation.py" %ARGS%
set RC=%errorlevel%

if exist "%~dp0verify_result.txt" start "" notepad "%~dp0verify_result.txt"

if not "%RC%"=="0" (
    echo.
    echo [错误] 运行失败 rc=%RC%
    pause
)
exit /b %RC%
