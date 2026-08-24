# reflect_lhm.ps1 - 反射 LibreHardwareMonitorLib 找 Ring0/内存读取接口
$dll = 'C:\Program Files (x86)\FanControl\LibreHardwareMonitorLib.dll'
$asm = [System.Reflection.Assembly]::LoadFrom($dll)
Write-Host "=== 类型 ==="
$asm.GetTypes() | Where-Object { $_.Name -match 'Ring0|Memory|Physical|IoPort|Read' } | Select-Object -First 30 -ExpandProperty FullName

Write-Host ""
Write-Host "=== Ring0 类方法 ==="
$ring0 = $asm.GetTypes() | Where-Object { $_.Name -eq 'Ring0' }
if ($ring0) {
    $ring0.GetMethods() | Where-Object { $_.IsStatic } | Select-Object -ExpandProperty Name -Unique
}

Write-Host ""
Write-Host "=== 可能含驱动的资源 ==="
$asm.GetManifestResourceNames() | Where-Object { $_ -match 'sys|ring|win' }
