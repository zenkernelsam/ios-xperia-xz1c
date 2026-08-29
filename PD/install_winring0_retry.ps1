# install_winring0_retry.ps1 - 清理 StopPending 残留后重新安装并启动 WinRing0 (管理员运行)
$sys = 'D:\Desktop\Patch\PD\winring0\WinRing0x64.sys'
$svc = 'WinRing0_1_2_0'
$log = 'D:\Desktop\Patch\PD\_wr_install.txt'
$out = @()

# 1) 停止并删除现有服务（含 StopPending 残留）
sc.exe stop $svc 2>$null | Out-Null
for ($i = 0; $i -lt 15; $i++) {
    $svcObj = Get-Service $svc -ErrorAction SilentlyContinue
    if (-not $svcObj -or $svcObj.Status -ne 'StopPending') { break }
    Start-Sleep -Seconds 2
    $out += "waiting StopPending... ($i)"
}
sc.exe delete $svc 2>$null | Out-Null
Start-Sleep -Seconds 2
sc.exe delete $svc 2>$null | Out-Null
Start-Sleep -Seconds 2

# 2) 重建服务（指向正确路径）并启动
$create = sc.exe create $svc type= kernel binPath= $sys 2>&1
$out += "CREATE: $create"
Start-Sleep -Milliseconds 800
$start = sc.exe start $svc 2>&1
$out += "START: $start"
Start-Sleep -Milliseconds 800

# 3) 验证
$svcObj = Get-Service $svc -ErrorAction SilentlyContinue
if ($svcObj) {
    $out += "Service: $svc -> $($svcObj.Status)"
    if ($svcObj.Status -eq 'Running') { $out += 'DRIVER_LOADED_OK' }
    else { $out += 'DRIVER_LOAD_FAILED' }
} else {
    $out += 'Service not found - create failed'
}
$out | Out-File $log -Encoding utf8
