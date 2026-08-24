@echo off
cd /d "D:\Desktop\Patch\Patch\PD"
if not exist ssdt_src mkdir ssdt_src
for %%f in (SSDT_*.aml) do (
    iasl.exe -p "ssdt_src\%%~nf" "%%f" >nul 2>&1 && echo OK %%f || echo FAIL %%f
)
dir /b ssdt_src\*.dsl 2>nul | find /c ".dsl"
