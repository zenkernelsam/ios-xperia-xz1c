$f = "D:\Desktop\Patch\Patch\nil"
Write-Output "=== File metadata ==="
Get-Item $f -Force | Select-Object Name, Length, CreationTime, LastWriteTime | Format-List

Write-Output "=== Content (raw bytes) ==="
$bytes = [System.IO.File]::ReadAllBytes($f)
Write-Output ($bytes | ForEach-Object { $_.ToString("X2") }) -Separator " "

Write-Output ""
Write-Output "=== Content (as text) ==="
[System.Text.Encoding]::UTF8.GetString($bytes)
