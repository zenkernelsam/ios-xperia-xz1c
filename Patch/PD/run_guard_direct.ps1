# run_guard_elevated.ps1 - standalone elevated guard launcher (no UAC wait)
$dir = 'D:\Desktop\Patch\Patch\PD'

$guardArgs = "`"$dir\charge_power_guard_win2.py`" --limit-watts 45 --interval 0.5"
Start-Process -FilePath "python" -ArgumentList $guardArgs -WorkingDirectory $dir `
    -RedirectStandardOutput "$dir\_g_stream.txt" `
    -RedirectStandardError "$dir\_g_err.txt" `
    -WindowStyle Hidden

Start-Sleep 3
# Check if alive
$p = Get-Process python -ErrorAction SilentlyContinue
if ($p) { Write-Host "GUARD_ALIVE pid=$($p.Id)" } else { Write-Host "GUARD_DEAD" }
