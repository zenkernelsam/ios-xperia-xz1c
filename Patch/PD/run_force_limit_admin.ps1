# run_force_limit_admin.ps1
$dir = 'D:\Desktop\Patch\Patch\PD'
$out = & python "$dir\force_limit_enable.py" 2>&1
$out | Out-File "$dir\_force_lim.txt" -Encoding utf8
