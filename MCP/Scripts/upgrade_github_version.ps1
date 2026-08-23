$ErrorActionPreference = "Continue"
$py = "C:\Program Files\Python311\python.exe"

Write-Output "=== 1. Install latest ida-pro-mcp from GitHub master (zipball, no git needed) ==="
& $py -m pip install --force-reinstall --no-deps "https://github.com/mrexodia/ida-pro-mcp/archive/refs/heads/master.zip"
Write-Output "[exit] $LASTEXITCODE"

Write-Output ""
Write-Output "=== 2. Show installed version ==="
& $py -m pip show ida-pro-mcp | Select-String "Version|Location"

Write-Output ""
Write-Output "=== 3. Re-run plugin installer ==="
$scriptsDir = "$env:APPDATA\Python\Python311\Scripts"
& "$scriptsDir\ida-pro-mcp.exe" --install
Write-Output "[exit] $LASTEXITCODE"

Write-Output ""
Write-Output "=== 4. Verify new plugin speaks MCP protocol ==="
$plugin = "$env:APPDATA\Hex-Rays\IDA Pro\plugins\mcp-plugin.py"
Select-String -Path $plugin -Pattern "fastmcp|streamable|FastMCP" | Select-Object -First 5 | ForEach-Object { $_.Line.Trim() }
