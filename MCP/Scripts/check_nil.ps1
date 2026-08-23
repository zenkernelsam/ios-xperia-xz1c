$ErrorActionPreference = "SilentlyContinue"

Write-Output "=== All items (incl. hidden) in D:\Desktop\Patch\Patch ==="
$items = Get-ChildItem "D:\Desktop\Patch\Patch" -Force
if ($null -eq $items -or @($items).Count -eq 0) {
    Write-Output "[CONFIRMED EMPTY] No items at all."
} else {
    $items | ForEach-Object {
        Write-Output ("Name=[" + $_.Name + "] FullPath=[" + $_.FullName + "] Length=" + $_.Length)
    }
}

Write-Output ""
Write-Output "=== Search anything named 'nil' under D:\Desktop\Patch ==="
$found = Get-ChildItem "D:\Desktop\Patch" -Recurse -Force | Where-Object { $_.Name -ieq "nil" }
if ($found) {
    $found | ForEach-Object { Write-Output $_.FullName }
} else {
    Write-Output "[NOT FOUND] Nothing named 'nil' exists on disk."
}
