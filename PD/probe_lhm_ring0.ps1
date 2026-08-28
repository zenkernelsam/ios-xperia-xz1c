# probe_lhm_ring0.ps1 - 用 AssemblyLoadContext 手动加载依赖后再反射
$dllDir = 'C:\Program Files (x86)\FanControl'
$asm = [System.Reflection.Assembly]::LoadFrom((Join-Path $dllDir 'LibreHardwareMonitorLib.dll'))

# LHM 依赖注入: 递归找 Ring0
function Find-Ring0($asm, $depth) {
    if ($depth -gt 2) { return }
    $types = $null
    try { $types = $asm.GetTypes() } catch { $types = $_.Exception.Types | Where-Object { $_ } }
    foreach ($t in $types) {
        if ($t.Name -match 'Ring0') {
            Write-Host "FOUND: $($t.FullName)"
            foreach ($m in $t.GetMethods([System.Reflection.BindingFlags]'Public,NonPublic,Static')) {
                if ($m.Name -match 'Memory|Read|Open|Close') {
                    $params = ($m.GetParameters() | ForEach-Object { "$($_.ParameterType.Name) $($_.Name)" }) -join ', '
                    Write-Host ("  {0}({1}) : {2}" -f $m.Name, $params, $m.ReturnType.Name)
                }
            }
        }
    }
}
Find-Ring0 $asm 0
