$ErrorActionPreference = "Continue"

Write-Output "=== 1. Command lines of python processes ==="
Get-CimInstance Win32_Process -Filter "Name like 'python%'" | Select-Object ProcessId, Name, CommandLine | Format-List

Write-Output ""
Write-Output "=== 2. New plugin head ==="
Get-Content "$env:APPDATA\Hex-Rays\IDA Pro\plugins\ida_mcp.py" -TotalCount 30

Write-Output ""
Write-Output "=== 3. FastMCP / streamable markers in new plugin ==="
Select-String -Path "$env:APPDATA\Hex-Rays\IDA Pro\plugins\ida_mcp.py" -Pattern "fastmcp|FastMCP|streamable|13337" | Select-Object -First 10 | ForEach-Object { $_.Line.Trim() }
