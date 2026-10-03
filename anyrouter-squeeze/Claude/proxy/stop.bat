@echo off
rem AnyRouter 1m proxy - stop
cd /d "%~dp0"

set FOUND=0
for /f "tokens=5" %%p in ('netstat -ano ^| findstr ":18123.*LISTENING"') do (
    taskkill /f /pid %%p >nul 2>&1
    set FOUND=1
)

if %FOUND%==1 (
    echo [OK] Proxy stopped.
) else (
    echo [INFO] Proxy not running.
)
