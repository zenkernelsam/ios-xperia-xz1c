# run_guard_probe_admin.ps1
$dir = 'D:\Desktop\Patch\Patch\PD'
$log = Join-Path $dir '_guard_probe.txt'
$out = & python "$dir\charge_power_guard_win.py" --probe 2>&1
$out | Out-File $log -Encoding utf8
