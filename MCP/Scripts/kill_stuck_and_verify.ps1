$ErrorActionPreference = "Continue"

Write-Output "=== 1. Kill stuck installer PID 117360 ==="
Stop-Process -Id 117360 -Force -ErrorAction SilentlyContinue
Start-Sleep -Seconds 1
if (Get-Process -Id 117360 -ErrorAction SilentlyContinue) { Write-Output "[WARN] still alive" } else { Write-Output "[OK] killed" }

Write-Output ""
Write-Output "=== 2. ida_mcp package contents ==="
Get-ChildItem "$env:APPDATA\Hex-Rays\IDA Pro\plugins\ida_mcp" | ForEach-Object { $_.Name }

Write-Output ""
Write-Output "=== 3. Protocol markers in package ==="
Select-String -Path "$env:APPDATA\Hex-Rays\IDA Pro\plugins\ida_mcp\*.py" -Pattern "streamable|FastMCP|stateless_http|json_response" |
    Select-Object -First 12 | ForEach-Object { "$(Split-Path $_.Path -Leaf):$($_.LineNumber): $($_.Line.Trim())" }
