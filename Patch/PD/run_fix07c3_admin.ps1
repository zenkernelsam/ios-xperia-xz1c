# run_fix07c3_admin.ps1
$dir = 'D:\Desktop\Patch\Patch\PD'
$out = & python "$dir\_fix_07c3.py" 2>&1
$out | Out-File "$dir\_fix_result.txt" -Encoding utf8
