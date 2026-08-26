# run_quick_mon_admin.ps1
$dir = 'D:\Desktop\Patch\Patch\PD'
$out = & python "$dir\_quick_monitor.py" 2>&1
$out | Out-File "$dir\_quick_mon.txt" -Encoding utf8
