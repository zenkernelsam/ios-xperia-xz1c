$ErrorActionPreference = "Continue"

Write-Output "=== 1. tomli_w installed? ==="
& "C:\Program Files\Python311\python.exe" -c "import tomli_w; print('tomli_w OK', tomli_w.__file__)"
Write-Output "[exit] $LASTEXITCODE"

Write-Output ""
Write-Output "=== 2. Plugins dir now ==="
Get-ChildItem "$env:APPDATA\Hex-Rays\IDA Pro\plugins" -Recurse -ErrorAction SilentlyContinue | ForEach-Object { $_.FullName }

Write-Output ""
Write-Output "=== 3. Any python/ida-pro-mcp process hanging? ==="
Get-Process -ErrorAction SilentlyContinue | Where-Object { $_.ProcessName -match "python|ida-pro" } | Select-Object Id, ProcessName | Format-Table
