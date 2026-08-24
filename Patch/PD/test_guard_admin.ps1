# test_guard_admin.ps1 - 守护器全链路自检
$py = 'D:\Desktop\Patch\Patch\PD\pd40_guard.py'
$log = 'D:\Desktop\Patch\Patch\PD\_guard_test_out.txt'
$out = @()

$out += '===== 初始状态 ====='
$out += (& python $py status 2>&1)

$out += '===== apply 75% ====='
$out += (& python $py apply --throttle 75 2>&1)
$out += (& python $py status 2>&1)

$out += '===== restore ====='
$out += (& python $py restore 2>&1)
$out += (& python $py status 2>&1)

$out | Out-File -FilePath $log -Encoding utf8
