# probe_public.ps1 - 检查 LHM 公开类型/方法 (只枚举 public)
$dll = 'C:\Program Files (x86)\FanControl\LibreHardwareMonitorLib.dll'
$asm = [System.Reflection.Assembly]::LoadFrom($dll)
$types = $null
try { $types = $asm.GetExportedTypes() } catch { Write-Host "exported failed: $($_.Exception.Message)"; $types = @() }
Write-Host "exported types: $($types.Count)"
foreach ($t in $types) {
    if ($t.FullName -match 'Ring0|Kernel32|Interop') {
        Write-Host "TYPE: $($t.FullName)"
        foreach ($m in $t.GetMethods([System.Reflection.BindingFlags]'Public,Static')) {
            Write-Host ("  {0}" -f $m.Name)
        }
    }
}
