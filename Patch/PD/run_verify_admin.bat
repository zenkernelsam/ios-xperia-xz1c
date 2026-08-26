@echo off
title Wujie14X GUI 基础验证 (管理员)
cd /d "%~dp0"

echo ============================================================
echo  本脚本将请求管理员权限运行 verify_gui_foundation.py
echo  - 全程只读审计, 约2分钟
echo  - 结果保存在 verify_result.txt
echo  - 如需额外启用 TEST8 写探针(0x07CC可写性), 请编辑本脚本
echo    把下面的 "VERIFY_ARGS=" 改为 "VERIFY_ARGS=--test8"
echo ============================================================
set VERIFY_ARGS=
echo.

python "%~dp0verify_gui_foundation.py" %VERIFY_ARGS%
if errorlevel 1 (
  echo.
  echo [错误] 运行失败. 请确认:
  echo   1. python 已在 PATH 中
  echo   2. 已授予管理员权限
  pause
  exit /b 1
)

echo.
echo 运行完毕, 正在打开结果...
notepad "%~dp0verify_result.txt"
pause
