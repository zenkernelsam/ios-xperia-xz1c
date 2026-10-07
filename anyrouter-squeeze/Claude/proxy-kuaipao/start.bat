@echo off
rem kuaipao 1m proxy - start
cd /d "%~dp0"

netstat -ano | findstr ":18123.*LISTENING" >nul 2>&1
if %errorlevel%==0 (
    echo [INFO] Port 18123 already in use (maybe another proxy is running), skip.
    exit /b 0
)

where pythonw >nul 2>&1
if %errorlevel%==0 (
    start "" /b pythonw kuaipao_1m_proxy.py
) else (
    start "" /b "%LOCALAPPDATA%\Programs\Python\Python312\pythonw.exe" kuaipao_1m_proxy.py
)

echo [OK] Proxy started: http://127.0.0.1:18123  (log: logs\proxy.log)
