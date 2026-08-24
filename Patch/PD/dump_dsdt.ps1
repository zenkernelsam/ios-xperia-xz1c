# dump_dsdt.ps1 - 从注册表提取 DSDT 表并保存
$base = 'HKLM:\HARDWARE\ACPI\DSDT'
$outFile = 'D:\Desktop\Patch\Patch\PD\dsdt.aml'
$found = $false

Get-ChildItem -Recurse $base | ForEach-Object {
    foreach ($v in $_.GetValueNames()) {
        $bytes = $_.GetValue($v)
        if ($bytes -is [byte[]] -and $bytes.Length -gt 10000) {
            [IO.File]::WriteAllBytes($outFile, $bytes)
            Write-Host ("saved: {0} ({1} bytes) key={2}\\{3}" -f $outFile, $bytes.Length, $_.Name, $v)
            $found = $true
        }
    }
}
if (-not $found) { Write-Host "no DSDT blob found under $base" }
