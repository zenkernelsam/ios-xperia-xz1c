@echo off
rem ============================================================
rem  Toggle UASPStor service  (UAS  <-->  BOT)
rem  Use: double-click this file. It self-elevates (UAC).
rem  Effect: disabling UAS forces USB-NVMe enclosures to run in
rem          BOT mode, which some MP/量产 tools need.
rem  Run AGAIN to restore. REBOOT required after each change.
rem ============================================================

net session >nul 2>&1
if %errorlevel% neq 0 (
  powershell -NoProfile -Command "Start-Process -FilePath '%~f0' -Verb RunAs"
  exit /b
)

setlocal
set "K=HKLM\SYSTEM\CurrentControlSet\Services\UASPStor"

echo ==================================================
echo    UASPStor toggle   (UAS  ^<--^>  BOT)
echo ==================================================
echo.
echo Current value:
reg query "%K%" /v Start
echo.

for /f "tokens=3" %%a in ('reg query "%K%" /v Start ^| findstr /i Start') do set "CUR=%%a"
set "NEW="
if "%CUR%"=="0x3" set "NEW=4"
if "%CUR%"=="0x4" set "NEW=3"

if not defined NEW (
  echo [!] Unexpected Start value "%CUR%". No change made.
  echo     Tell the assistant this value.
  pause
  exit /b
)

reg add "%K%" /v Start /t REG_DWORD /d %NEW% /f >nul

echo.
if "%NEW%"=="4" echo [OK] UASPStor DISABLED  ^(Start=4^).  ==^> REBOOT NOW
if "%NEW%"=="4" echo      UAS disks will fall back to BOT. Double-click again to restore.
if "%NEW%"=="3" echo [OK] UASPStor RESTORED  ^(Start=3^).  ==^> REBOOT to re-enable UAS.
echo.
echo Done. REBOOT, then run the MP Tool and Refresh.
echo.
pause
