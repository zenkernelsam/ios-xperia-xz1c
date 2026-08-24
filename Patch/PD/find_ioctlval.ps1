# find_ioctlval.ps1 - 反射找 IOCTL_OLS_READ_MEMORY 常量的数值
$dll = 'C:\Program Files (x86)\FanControl\LibreHardwareMonitorLib.dll'
$asm = [System.Reflection.Assembly]::LoadFrom($dll)
$types = $null
try { $types = $asm.GetTypes() }
catch [System.Reflection.ReflectionTypeLoadException] { $types = $_.Exception.Types | Where-Object { $_ } }

foreach ($t in $types) {
    if (-not $t) { continue }
    try {
        foreach ($f in $t.GetFields([System.Reflection.BindingFlags]'Public,NonPublic,Static,Literal')) {
            if ($f.Name -match 'READ_MEMORY|READ_IO_PORT_BYTE') {
                $v = $f.GetRawConstantValue()
                Write-Host ("{0} = 0x{1:X8} ({1})" -f $f.Name, $v)
            }
        }
        foreach ($p in $t.GetProperties([System.Reflection.BindingFlags]'Public,NonPublic,Static')) {
            if ($p.Name -match 'READ_MEMORY') {
                try { Write-Host ("PROP {0} = 0x{1:X8}" -f $p.Name, $p.GetValue($null)) } catch {}
            }
        }
    } catch {}
}
Write-Host "---scan done---"
