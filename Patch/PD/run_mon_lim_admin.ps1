# run_mon_lim_admin.ps1
$dir = 'D:\Desktop\Patch\Patch\PD'
$out = & python "$dir\_monitor_limit.py" 2>&1
$out | Out-File "$dir\_mon_lim.txt" -Encoding utf8
