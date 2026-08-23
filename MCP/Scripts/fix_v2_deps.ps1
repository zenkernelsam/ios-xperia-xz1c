$ErrorActionPreference = "Continue"
$py = "C:\Program Files\Python311\python.exe"

Write-Output "=== 1. Install missing deps for v2 ==="
& $py -m pip install tomli_w click
Write-Output "[exit] $LASTEXITCODE"

Write-Output ""
Write-Output "=== 2. Retry ida-pro-mcp --install ==="
$scriptsDir = "$env:APPDATA\Python\Python311\Scripts"
& "$scriptsDir\ida-pro-mcp.exe" --install
Write-Output "[exit] $LASTEXITCODE"

Write-Output ""
Write-Output "=== 3. Plugins dir contents now ==="
Get-ChildItem "$env:APPDATA\Hex-Rays\IDA Pro\plugins" -Recurse -ErrorAction SilentlyContinue | ForEach-Object { $_.FullName }

Write-Output ""
Write-Output "=== 4. Does new plugin use FastMCP / streamable HTTP? ==="
$newPlugin = Get-ChildItem "$env:APPDATA\Hex-Rays\IDA Pro\plugins" -Recurse -Filter "*.py" -ErrorAction SilentlyContinue
foreach ($f in $newPlugin) {
    Write-Output "--- $($f.Name) ---"
    Select-String -Path $f.FullName -Pattern "fastmcp|FastMCP|streamable|13337|/mcp" | Select-Object -First 8 | ForEach-Object { $_.Line.Trim() }
}
