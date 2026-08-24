# reflect_ioctl.ps1 - 反射 LHM 的 IOControlCode 常量 (找出 READ_MEMORY 的确切IOCTL)
$dll = 'C:\Program Files (x86)\FanControl\LibreHardwareMonitorLib.dll'
$asm = [System.Reflection.Assembly]::LoadFrom($dll)
$types = $null
try { $types = $asm.GetTypes() }
catch [System.Reflection.ReflectionTypeLoadException] { $types = $_.Exception.Types | Where-Object { $_ } }

foreach ($t in $types) {
    if ($t.FullName -match 'Kernel32' -and $t.Name -match 'IOControl|Control') {
        Write-Host "=== $($t.FullName) ==="
        try {
            foreach ($f in $t.GetFields([System.Reflection.BindingFlags]'Public,Static,Literal')) {
                $val = $f.GetRawConstantValue()
                Write-Host ("  {0} = 0x{1:X8}" -f $f.Name, $val)
            }
        } catch {}
    }
}
