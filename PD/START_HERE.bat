@echo off
rem ============ PD监控会话一键启动器 ============
rem 双击运行 -> UAC点是 -> 自动开始70分钟双通道监控
rem 回来后看同目录 UNATTENDED_REPORT.txt
cd /d "%~dp0"
powershell -NoProfile -Command "Start-Process powershell -Verb RunAs -ArgumentList '-NoProfile','-ExecutionPolicy','Bypass','-WindowStyle','Hidden','-File','%~dp0unattended_session.ps1'"
echo 已发起管理员启动请求(请在UAC弹窗点"是")
echo 监控将在后台静默运行70分钟
echo 完成后本目录生成 UNATTENDED_REPORT.txt
timeout /t 5 >nul
