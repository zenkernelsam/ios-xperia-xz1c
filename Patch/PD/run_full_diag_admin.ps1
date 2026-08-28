# run_full_diag_admin.ps1
$dir = 'D:\Desktop\Patch\Patch\PD'
$out = & python "$dir\_full_diag.py" 2>&1
$out | Out-File "$dir\_full_diag.txt" -Encoding utf8
