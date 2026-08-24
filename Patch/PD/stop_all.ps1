# stop_all.ps1 - stop v6 and reminder
Get-CimInstance Win32_Process | Where-Object { $_.CommandLine -match 'unplug_reminder|ucsi_sniffer_v6' } | ForEach-Object { Stop-Process -Id $_.ProcessId -Force -ErrorAction SilentlyContinue }
Write-Host "stopped"
