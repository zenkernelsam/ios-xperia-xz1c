# run_mem2_admin.ps1
$dir = 'D:\Desktop\Patch\Patch\PD'
$out = & python "$dir\winring0_mem2.py" 2>&1
$out | Out-File "$dir\_mem2_result.txt" -Encoding utf8
