# find_ns.ps1 - 在 LHM DLL 二进制里搜 Ring0 相关字符串
$dll = 'C:\Program Files (x86)\FanControl\LibreHardwareMonitorLib.dll'
$bytes = [System.IO.File]::ReadAllBytes($dll)
$text = [System.Text.Encoding]::ASCII.GetString($bytes)

$patterns = @('ReadMemoryPhysical', 'Ring0', 'IOControlCode', 'IOCTL_OLS_READ_MEMORY')
foreach ($p in $patterns) {
    $idx = $text.IndexOf($p)
    if ($idx -ge 0) {
        # 打印周围可打印字符
        $start = [Math]::Max(0, $idx - 60)
        $len = [Math]::Min(160, $text.Length - $start)
        $ctx = $text.Substring($start, $len)
        $clean = ($ctx.ToCharArray() | ForEach-Object { if ([int]$_ -ge 32 -and [int]$_ -le 126) { $_ } else { '.' } }) -join ''
        Write-Host "--- $p @ $idx ---"
        Write-Host $clean
        Write-Host ""
    } else {
        Write-Host "NOT FOUND: $p"
    }
}
