# reflect_ring0.ps1 - 反射 Ring0 方法 (容错 GetTypes)
$dll = 'C:\Program Files (x86)\FanControl\LibreHardwareMonitorLib.dll'
$asm = [System.Reflection.Assembly]::LoadFrom($dll)

$types = $null
try { $types = $asm.GetTypes() }
catch [System.Reflection.ReflectionTypeLoadException] {
    $types = $_.Exception.Types | Where-Object { $_ -ne $null }
}
Write-Host "types loaded: $($types.Count)"

foreach ($t in $types) {
    if ($t.Name -match 'Ring0') {
        Write-Host "=== $($t.FullName) ==="
        try {
            foreach ($m in $t.GetMethods([System.Reflection.BindingFlags]'Public,NonPublic,Static')) {
                $params = ($m.GetParameters() | ForEach-Object { "$($_.ParameterType.Name) $($_.Name)" }) -join ', '
                Write-Host ("  {0}({1}) : {2}" -f $m.Name, $params, $m.ReturnType.Name)
            }
        } catch { Write-Host "  (method reflect failed: $($_.Exception.Message))" }
        Write-Host ""
    }
}
