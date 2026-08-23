$ErrorActionPreference = "Continue"
$py = "C:\Program Files\Python311\python.exe"

Write-Output "=== 1. Verify IDA-embedded Python can find all deps ==="
& $py -c "import mcp, mcp.server.fastmcp, ida_pro_mcp; print('mcp at:', mcp.__file__); print('ida_pro_mcp at:', ida_pro_mcp.__file__)"
Write-Output "[exit] $LASTEXITCODE"

Write-Output ""
Write-Output "=== 2. Verify plugin file content head ==="
Get-Content "$env:APPDATA\Hex-Rays\IDA Pro\plugins\mcp-plugin.py" -TotalCount 15

Write-Output ""
Write-Output "=== 3. Is IDA running now? ==="
$proc = Get-Process -Name "ida","ida64" -ErrorAction SilentlyContinue
if ($proc) { Write-Output "IDA IS RUNNING -> restart required to load plugin" } else { Write-Output "IDA not running" }

Write-Output ""
Write-Output "=== 4. Port 13337 ==="
$conn = Get-NetTCPConnection -LocalPort 13337 -ErrorAction SilentlyContinue
if ($conn) { $conn | Select-Object LocalAddress, LocalPort, State | Format-Table } else { Write-Output "not listening yet (normal until IDA opens a file)" }
