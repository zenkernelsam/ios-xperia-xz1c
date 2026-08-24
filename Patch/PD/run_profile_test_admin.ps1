# run_profile_test_admin.ps1 - 提权跑三档充电策略功率实测
$log = 'D:\Desktop\Patch\Patch\PD\profile_power_result.txt'
$out = & python 'D:\Desktop\Patch\Patch\PD\profile_power_test.py' 2>&1
$out | Out-File -FilePath 'D:\Desktop\Patch\Patch\PD\_profile_console.txt' -Encoding utf8
