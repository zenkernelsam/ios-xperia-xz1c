# install_winring0.ps1 - install & load WinRing0 driver (output to log file)
$sys = 'D:\Desktop\Patch\Patch\PD\winring0\WinRing0x64.sys'
$svc = 'WinRing0_1_2_0'
$log = 'D:\Desktop\Patch\Patch\PD\_wr_install.txt'
$out = @()

sc.exe stop $svc 2>$null | Out-Null
sc.exe delete $svc 2>$null | Out-Null
Start-Sleep -Milliseconds 500

$out += (sc.exe create $svc type= kernel binPath= $sys 2>&1)
Start-Sleep -Milliseconds 500
$out += (sc.exe start $svc 2>&1)
Start-Sleep -Milliseconds 500

$svcObj = Get-Service $svc -ErrorAction SilentlyContinue
if ($svcObj) {
    $out += "Service: $svc -> $($svcObj.Status)"
    if ($svcObj.Status -eq 'Running') { $out += 'DRIVER_LOADED_OK' }
    else { $out += 'DRIVER_LOAD_FAILED' }
} else {
    $out += 'Service not found - create failed'
}
$out | Out-File $log -Encoding utf8
