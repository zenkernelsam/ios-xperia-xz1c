# install_winring0_retry2.ps1 - 强力循环清理 StopPending 残留并重建 WinRing0 服务 (管理员运行)
$sys = 'D:\Desktop\Patch\PD\winring0\WinRing0x64.sys'
$svc = 'WinRing0_1_2_0'
$log = 'D:\Desktop\Patch\PD\_wr_install.txt'
$out = @()

# 阶段1: 清残留 - 反复 stop/delete 直到服务对象消失
for ($i = 0; $i -lt 10; $i++) {
    sc.exe stop $svc 2>$null | Out-Null
    sc.exe delete $svc 2>$null | Out-Null
    Start-Sleep -Seconds 2
    $svcObj = Get-Service $svc -ErrorAction SilentlyContinue
    if (-not $svcObj) { $out += "cleanup: service removed at attempt $i"; break }
    $out += "cleanup: attempt $i still $($svcObj.Status)"
}

# 阶段2: 循环 create+start (1072 标记清除后会自动成功)
$loaded = $false
for ($i = 0; $i -lt 20; $i++) {
    $create = sc.exe create $svc type= kernel binPath= $sys 2>&1
    Start-Sleep -Milliseconds 800
    $start = sc.exe start $svc 2>&1
    Start-Sleep -Milliseconds 800
    $svcObj = Get-Service $svc -ErrorAction SilentlyContinue
    if ($svcObj -and $svcObj.Status -eq 'Running') {
        $out += "SUCCESS at attempt $i: CREATE=$create START=$start"
        $loaded = $true
        break
    }
    if ($i -eq 0) { $out += "attempt0: CREATE=$create START=$start STATUS=$($svcObj.Status)" }
    if ($i -eq 0) {
        # 第二次 delete 反复，制造干净条件
        sc.exe delete $svc 2>$null | Out-Null
        Start-Sleep -Seconds 3
    }
}

# 阶段3: 最终验证
$svcObj = Get-Service $svc -ErrorAction SilentlyContinue
if ($svcObj) {
    $out += "Final: Service $svc -> $($svcObj.Status)"
    if ($svcObj.Status -eq 'Running') { $out += 'DRIVER_LOADED_OK' }
    else { $out += 'DRIVER_LOAD_FAILED' }
} else {
    $out += 'Service not found'
}
$out | Out-File $log -Encoding utf8
