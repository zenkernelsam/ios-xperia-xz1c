# deploy_35w_70.ps1 - 重启后一键部署: WinRing0 + 70%上限 + 35W守护
# 管理员运行
$ErrorActionPreference = "Continue"
Set-Location "D:\Desktop\Patch\PD"

Write-Host "=== Step 1: WinRing0 服务 ==="
sc.exe query WinRing0_1_2_0 | Select-String "STATE|BINARY_PATH"
sc.exe start WinRing0_1_2_0 | Out-Null
Start-Sleep 2
sc.exe query WinRing0_1_2_0 | Select-String "STATE"

Write-Host ""
Write-Host "=== Step 2: 设置充电上限 70% (两步触发) ==="
python wujie14x_battery_tool.py charge --up 70
python force_charge_stop.py

Write-Host ""
Write-Host "=== Step 3: 启动 35W 守护 ==="
python charge_power_guard_35w.py

Write-Host ""
Write-Host "守护已退出(按 Ctrl+C 正常退出会自动恢复电压)"
Read-Host "按 Enter 关闭窗口"
