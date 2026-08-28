# run_recover2_admin.ps1
$dir = 'D:\Desktop\Patch\Patch\PD'
$out = & python "$dir\recover_pd_v2.py" 2>&1
$out | Out-File "$dir\_recover2_result.txt" -Encoding utf8
