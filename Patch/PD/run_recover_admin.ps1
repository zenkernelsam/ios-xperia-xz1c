# run_recover_admin.ps1
$dir = 'D:\Desktop\Patch\Patch\PD'
$out = & python "$dir\recover_pd.py" 2>&1
$out | Out-File "$dir\_recover_result.txt" -Encoding utf8
