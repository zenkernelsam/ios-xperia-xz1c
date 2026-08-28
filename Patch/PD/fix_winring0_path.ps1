# fix_winring0_path.ps1 - stop service, move sys to new path, recreate service
$ErrorActionPreference = "Continue"

Write-Host "=== Fix WinRing0 service path ==="

# 1. Stop and delete old service
sc.exe stop WinRing0_1_2_0 2>$null | Out-Null
sc.exe delete WinRing0_1_2_0 2>$null | Out-Null
Write-Host "old service removed"

# 2. Move sys file from old path to new path
$old = "D:\Desktop\Patch\Patch\PD\winring0\WinRing0x64.sys"
$new = "D:\Desktop\Patch\PD\winring0\WinRing0x64.sys"
if (Test-Path $old) {
    Copy-Item $old $new -Force
    Remove-Item $old -Force
    Write-Host "sys moved: $old -> $new"
} else {
    Write-Host "old sys not found (already moved)"
}

# 3. Recreate service pointing to new path
sc.exe create WinRing0_1_2_0 type= kernel binPath= "$new" | Out-Null
sc.exe start WinRing0_1_2_0 | Out-Null
Write-Host "service recreated at: $new"

# 4. Verify
sc.exe query WinRing0_1_2_0
