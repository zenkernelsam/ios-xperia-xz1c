@echo off
setlocal enabledelayedexpansion
title Allow AnyRouter Proxy Port 18180

if "%~1"=="__ELEVATED__" goto run

net session >nul 2>&1
if not "%errorlevel%"=="0" (
  echo Requesting administrator privileges, please click "Yes" on the UAC prompt...
  powershell -NoProfile -Command "Start-Process -FilePath '%~f0' -ArgumentList '__ELEVATED__' -Verb RunAs"
  exit /b
)

:run
echo ============================================================
echo   Allow inbound TCP port 18180 (AnyRouter proxy / LAN)
echo ============================================================
echo.

netsh advfirewall firewall show rule name="AnyRouter Proxy 18180" >nul 2>&1
if "%errorlevel%"=="0" (
  echo [OK] Rule already exists. Nothing to do.
) else (
  netsh advfirewall firewall add rule name="AnyRouter Proxy 18180" dir=in action=allow protocol=TCP localport=18180 profile=private
  if "!errorlevel!"=="0" (
    echo [OK] Port 18180 allowed on the Private profile.
  ) else (
    echo [FAIL] Could not add the rule. Need administrator rights.
  )
)

echo.
echo ---- Current rule ----
netsh advfirewall firewall show rule name="AnyRouter Proxy 18180"
echo.
echo Done. Press any key to close.
pause >nul
