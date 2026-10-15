@echo off
setlocal
title AnyRouter Proxy (0.0.0.0:18180)
cd /d "%~dp0"

set PY=python3.13.exe
where %PY% >nul 2>&1 || set PY=python

echo ============================================================
echo   AnyRouter proxy  --mode proxy --bind 0.0.0.0 :18180
echo   (API key is auto-loaded from .env; no --key needed)
echo ============================================================
echo.

%PY% .\anyroute_squeeze.py --mode proxy --verbose --interval 0.1 --jitter 0.05 --buffer-stream --bind 0.0.0.0

echo.
echo Proxy exited (exit code %errorlevel%). Press any key to close.
pause >nul
