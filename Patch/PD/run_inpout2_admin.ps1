# run_inpout2_admin.ps1
$dir = 'D:\Desktop\Patch\Patch\PD'
$out = & python "$dir\_inpout_test2.py" 2>&1
$out | Out-File "$dir\_inpout2_result.txt" -Encoding utf8
