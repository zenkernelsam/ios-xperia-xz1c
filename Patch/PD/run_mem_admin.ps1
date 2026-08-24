# run_mem_admin.ps1 - elevated run of winring0_mem.py
$dir = 'D:\Desktop\Patch\Patch\PD'
$out = & python "$dir\winring0_mem.py" 2>&1
$out | Out-File "$dir\_mem_result.txt" -Encoding utf8
