# run_probe_admin.ps1
$dir = 'D:\Desktop\Patch\Patch\PD'
$out = & python "$dir\winring0_probe.py" 2>&1
$out | Out-File "$dir\_probe_result.txt" -Encoding utf8
