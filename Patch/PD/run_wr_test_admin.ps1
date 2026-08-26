# run_wr_test_admin.ps1
$dir = 'D:\Desktop\Patch\Patch\PD'
$out = & python "$dir\_winring0_i2ec_test.py" 2>&1
$out | Out-File "$dir\_wr_test.txt" -Encoding utf8
