@echo off
REM Run as Administrator: right-click -> Run as administrator
cd /d D:\Desktop\Patch\Patch\PD
echo Sending SET_POWER_LEVEL 45W to connector 2 ...
python pd_ucsi_tool.py set45 2 45
echo.
pause
