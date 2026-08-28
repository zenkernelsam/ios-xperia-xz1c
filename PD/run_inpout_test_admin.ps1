# run_inpout_test_admin.ps1
$dir = 'D:\Desktop\Patch\PD'
$out = & python "$dir\_inpout_test.py" 2>&1
$out | Out-File "$dir\_inpout_test.txt" -Encoding utf8
