# deploy_40w_70.ps1 - reboot one-click deploy: WinRing0 + 70% charge limit + 40W guard
# Run as Administrator
$ErrorActionPreference = "Continue"
Set-Location "D:\Desktop\Patch\PD"

Write-Host "=== Step 1: WinRing0 service ==="
sc.exe query WinRing0_1_2_0 | Select-String "STATE|BINARY_PATH"
sc.exe start WinRing0_1_2_0 | Out-Null
Start-Sleep 2
sc.exe query WinRing0_1_2_0 | Select-String "STATE"

Write-Host ""
Write-Host "=== Step 2: Set charge limit 70% (two-step trigger) ==="
python wujie14x_battery_tool.py charge --up 70
python force_charge_stop.py

Write-Host ""
Write-Host "=== Step 3: Start 40W guard ==="
python charge_power_guard_40w.py

Write-Host ""
Write-Host "Guard exited (Ctrl+C restores voltage automatically)"
Read-Host "Press Enter to close"
