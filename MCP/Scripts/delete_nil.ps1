Remove-Item "D:\Desktop\Patch\Patch\nil" -Force
Write-Output "[DELETED] D:\Desktop\Patch\Patch\nil"

Write-Output ""
Write-Output "=== Final state of D:\Desktop\Patch\Patch ==="
$items = Get-ChildItem "D:\Desktop\Patch\Patch" -Force
if (@($items).Count -eq 0) { Write-Output "(completely empty)" } else { $items | ForEach-Object { $_.Name } }

Write-Output ""
Write-Output "=== Final tree of MCP ==="
Get-ChildItem "D:\Desktop\Patch\MCP" -Recurse | ForEach-Object { $_.FullName.Replace("D:\Desktop\Patch\", "") }
