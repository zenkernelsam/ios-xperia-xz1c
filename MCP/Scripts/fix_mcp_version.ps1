$ErrorActionPreference = "Continue"
$py = "C:\Program Files\Python311\python.exe"
$scriptsDir = "C:\Users\Cisco He\AppData\Roaming\Python\Python311\Scripts"

Write-Output "=== 1. Downgrade mcp to 1.x (fastmcp lives there) ==="
& $py -m pip install "mcp>=1.16.0,<2"
Write-Output "[exit] $LASTEXITCODE"

Write-Output ""
Write-Output "=== 2. Verify fastmcp import ==="
& $py -c "from mcp.server.fastmcp import FastMCP; print('fastmcp OK')"

Write-Output ""
Write-Output "=== 3. Retry ida-pro-mcp --install ==="
& "$scriptsDir\ida-pro-mcp.exe" --install
Write-Output "[exit] $LASTEXITCODE"

Write-Output ""
Write-Output "=== 4. Check user plugins dir ==="
$plugDir = "$env:APPDATA\Hex-Rays\IDA Pro\plugins"
if (Test-Path $plugDir) {
    Get-ChildItem $plugDir -Recurse | ForEach-Object { $_.FullName }
} else {
    Write-Output "[WARN] $plugDir not found"
}
