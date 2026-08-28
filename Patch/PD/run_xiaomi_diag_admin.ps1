# run_xiaomi_diag_admin.ps1
$dir = 'D:\Desktop\Patch\Patch\PD'
$out = & python "$dir\_xiaomi_diag.py" 2>&1
$out | Out-File "$dir\_xiaomi_diag.txt" -Encoding utf8
