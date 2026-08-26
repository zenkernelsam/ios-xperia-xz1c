# run_inpout3_admin.ps1
$dir = 'D:\Desktop\Patch\Patch\PD'
$out = & python "$dir\_inpout_test3.py" 2>&1
$out | Out-File "$dir\_inpout3_result.txt" -Encoding utf8
