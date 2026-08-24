# inspect_res.ps1 - 检查内嵌驱动的实际压缩格式
$dll = 'C:\Program Files (x86)\FanControl\LibreHardwareMonitorLib.dll'
$asm = [System.Reflection.Assembly]::LoadFrom($dll)
foreach ($resName in $asm.GetManifestResourceNames()) {
    $stream = $asm.GetManifestResourceStream($resName)
    $buf = New-Object byte[] 16
    $stream.Read($buf, 0, 16) | Out-Null
    $hex = ($buf | ForEach-Object { $_.ToString('X2') }) -join ' '
    $ascii = ($buf | ForEach-Object { if ($_ -ge 32 -and $_ -le 126) { [char]$_ } else { '.' } }) -join ''
    Write-Host ("{0}`n   hex: {1}`n   asc: {2}" -f $resName, $hex, $ascii)
}
