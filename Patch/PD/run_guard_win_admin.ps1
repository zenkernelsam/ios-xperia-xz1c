# run_guard_win_admin.ps1 - Windows charge power guard 15min
$dir = 'D:\Desktop\Patch\Patch\PD'
$log = Join-Path $dir '_guard_win.txt'
"=== guard session $(Get-Date -Format 'HH:mm:ss') ===" | Out-File $log -Encoding utf8

$out = & python "$dir\charge_power_guard_win.py" --limit-watts 45 --interval 0.5 2>&1
$out | Out-File (Join-Path $dir '_guard_win_stream.txt') -Encoding utf8
"=== done $(Get-Date -Format 'HH:mm:ss') ===" | Out-File $log -Append -Encoding utf8
