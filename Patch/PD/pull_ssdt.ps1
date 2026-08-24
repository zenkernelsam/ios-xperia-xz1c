# pull_ssdt.ps1 - 从注册表提取所有 SSDT 表
$base = 'HKLM:\HARDWARE\ACPI'
$outdir = 'D:\Desktop\Patch\Patch\PD'
Get-ChildItem $base | ForEach-Object {
    $type = $_.PSChildName          # DSDT / SSDT1 / SSDT2 ...
    Get-ChildItem $_.PSPath | ForEach-Object {
        $oem = $_.PSChildName       # ALASKA 等
        foreach ($vname in $_.GetValueNames()) {
            $bytes = $_.GetValue($vname)
            if ($bytes -is [byte[]] -and $bytes.Length -gt 100) {
                $f = Join-Path $outdir "$type.aml"
                [IO.File]::WriteAllBytes($f, $bytes)
                Write-Host "$type ($oem, ${($bytes.Length)}B) -> $f"
            }
        }
    }
}
