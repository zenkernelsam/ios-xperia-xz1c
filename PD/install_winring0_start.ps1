# install_winring0_start.ps1 - 干净环境下重建并启动 WinRing0 服务 (管理员运行)
$sys = 'D:\Desktop\Patch\PD\winring0\WinRing0x64.sys'
$svc = 'WinRing0_1_2_0'
$log = 'D:\Desktop\Patch\PD\_wr_install2.txt'
$out = @()

$create = sc.exe create $svc type= kernel binPath= $sys 2>&1
$out += "CREATE: $create"
Start-Sleep -Milliseconds 800
$start = sc.exe start $svc 2>&1
$out += "START: $start"
Start-Sleep -Milliseconds 800

$svcObj = Get-Service $svc -ErrorAction SilentlyContinue
if ($svcObj) {
    $out += "Service: $svc -> $($svcObj.Status)"
    if ($svcObj.Status -eq 'Running') { $out += 'DRIVER_LOADED_OK' }
    else { $out += 'DRIVER_LOAD_FAILED' }
} else {
    $out += 'Service not found - create failed'
}
$out | Out-File $log -Encoding utf8
