# restart_guard_optimized.ps1 - kill old guard, start optimized one
$old = Get-CimInstance Win32_Process | Where-Object { $_.CommandLine -match 'charge_power_guard' }
foreach ($p in $old) {
    Write-Host ("killing PID=" + $p.ProcessId)
    Stop-Process -Id $p.ProcessId -Force -ErrorAction SilentlyContinue
}
Start-Sleep -Seconds 3

Write-Host "starting optimized guard (interval 0.25s, hysteresis 2W)"
Set-Location "D:\Desktop\Patch\Patch\PD"
python charge_power_guard_win2.py --limit-watts 45 --hysteresis 2 --interval 0.25
Write-Host ""
Write-Host "guard started - keep this window open!"
