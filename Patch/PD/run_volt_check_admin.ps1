# run_volt_check_admin.ps1
$dir = 'D:\Desktop\Patch\Patch\PD'
$out = & python "$dir\_volt_check.py" 2>&1
$out | Out-File "$dir\_volt_check.txt" -Encoding utf8
