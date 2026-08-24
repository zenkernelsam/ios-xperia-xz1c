# pull_all_aml.ps1 - 抽取全部 ACPI 表
$base = 'HKLM:\HARDWARE\ACPI'
$outdir = 'D:\Desktop\Patch\Patch\PD'
$n = 0
Get-ChildItem -Recurse $base | ForEach-Object {
    $key = $_
    foreach ($vname in @('') + @($key.GetValueNames() | Where-Object { $_ -ne '' })) {
        try { $bytes = $key.GetValue($vname) } catch { continue }
        if ($bytes -is [byte[]] -and $bytes.Length -gt 1000) {
            # 读表签名(前4字节)
            $sig = -join ($bytes[0..3] | ForEach-Object { [char]$_ })
            $n++
            $f = Join-Path $outdir ("{0}_{1:D2}_{2}.aml" -f $sig, $n, $key.PSChildName)
            [IO.File]::WriteAllBytes($f, $bytes)
            Write-Host ("{0}  <- {1} ({2}B)" -f (Split-Path $f -Leaf), $key.Name.Split('\')[-3..-1] -join '\', $bytes.Length)
        }
    }
}
Write-Host "total: $n tables"
