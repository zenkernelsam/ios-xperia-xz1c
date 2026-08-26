# run_force_stop_admin.ps1
$dir = 'D:\Desktop\Patch\Patch\PD'
$out = & python "$dir\force_charge_stop.py" 2>&1
$out | Out-File "$dir\_force_stop_result.txt" -Encoding utf8
