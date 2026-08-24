# run_probe2_admin.ps1 - 深度探测: 扩展EC区 + 电池厂商信息 + 注册表线索
$log = 'D:\Desktop\Patch\Patch\PD\_probe2_console.txt'
$py = 'D:\Desktop\Patch\Patch\PD\ec_hexdump.py'
$out = @()

# 1) 未探索的扩展区 (只读)
$out += '=== EC 0x0800-0x087F ==='
$out += & python $py 0x0800 0x087F 2>&1
$out += ''
$out += '=== EC 0x04C0-0x04FF ==='
$out += & python $py 0x04C0 0x04FF 2>&1

# 2) 电池静态数据 (制造商等)
$out += ''
$out += '=== BatteryStaticData ==='
try {
    $b = Get-WmiObject -Namespace root/wmi -Class BatteryStaticData | Select-Object -First 1
    $out += ($b | Format-List * -Force | Out-String)
} catch { $out += $_.Exception.Message }

# 3) INOU0000 设备属性里的线索
$out += '=== INOU0000 PnP 属性 ==='
try {
    $p = Get-PnpDeviceProperty -InstanceId 'ACPI\INOU0000\0' |
         Where-Object { $_.Data -and "$($_.KeyName)" -match 'BusReportedDeviceDesc|DeviceDesc|FriendlyName|LocationPath|ContainerID' }
    $out += ($p | Format-Table KeyName,Data -AutoSize | Out-String)
} catch { $out += $_.Exception.Message }

$out | Out-File -FilePath $log -Encoding utf8
