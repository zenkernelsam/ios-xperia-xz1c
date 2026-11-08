@echo off
setlocal
title AnyRouter Proxy (0.0.0.0:18180)
cd /d "%~dp0"

set PY=python3.13.exe
where %PY% >nul 2>&1 || set PY=python

echo ============================================================
echo   AnyRouter proxy  --mode proxy --bind 0.0.0.0 :18180
echo   provider=any   redeem-key=any(先用买的一次性key)   router=on
echo   (API key 自动从 .env 读取；模型分流规则也在 .env 里配)
echo ============================================================
echo.

%PY% .\anyroute_squeeze.py --mode proxy --provider any --redeem-key any --router true --verbose --interval 0.1 --jitter 0.05 --buffer-stream --bind 0.0.0.0

echo.
echo Proxy exited (exit code %errorlevel%). Press any key to close.
pause >nul
