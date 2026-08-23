$ErrorActionPreference = "Continue"
$pkg = "$env:APPDATA\Hex-Rays\IDA Pro\plugins\ida_mcp"

Write-Output "=== zeromcp contents ==="
Get-ChildItem "$pkg\zeromcp" | ForEach-Object { $_.Name }

Write-Output ""
Write-Output "=== MCP protocol markers in zeromcp/http ==="
Select-String -Path "$pkg\zeromcp\*.py","$pkg\http.py","$pkg\rpc.py" -Pattern "initialize|mcp-session|text/event-stream|application/json|/mcp|POST" -ErrorAction SilentlyContinue |
    Select-Object -First 20 | ForEach-Object { "$(Split-Path $_.Path -Leaf):$($_.LineNumber): $($_.Line.Trim())" }
