# kill_guards.ps1
Get-CimInstance Win32_Process | Where-Object { $_.CommandLine -match 'charge_power_guard' } | ForEach-Object {
    Write-Host ("killed " + $_.ProcessId)
    Stop-Process -Id $_.ProcessId -Force -ErrorAction SilentlyContinue
}
Write-Host "cleanup done"
