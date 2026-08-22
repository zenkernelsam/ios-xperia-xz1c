$ErrorActionPreference = "SilentlyContinue"

Write-Output "=== Current tree of D:\Desktop\Patch ==="
Get-ChildItem "D:\Desktop\Patch" -Recurse | ForEach-Object {
    $rel = $_.FullName.Replace("D:\Desktop\Patch\", "")
    if ($_.PSIsContainer) { Write-Output "[DIR]  $rel" } else { Write-Output "[FILE] $rel ($($_.Length) bytes)" }
}
