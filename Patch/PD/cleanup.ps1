# cleanup.ps1 - 提权清理残留python + 旧日志
Stop-Process -Name python -Force -ErrorAction SilentlyContinue
Stop-Process -Name python3.12 -Force -ErrorAction SilentlyContinue
Remove-Item "D:\Desktop\Patch\Patch\PD\v6_capture.csv","D:\Desktop\Patch\Patch\PD\_v6_stream.txt","D:\Desktop\Patch\Patch\PD\_v6_err.txt","D:\Desktop\Patch\Patch\PD\_reminder_log.csv" -Force -ErrorAction SilentlyContinue
Write-Host "cleaned by elevated"
