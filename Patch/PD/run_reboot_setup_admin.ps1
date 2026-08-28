# run_reboot_setup_admin.ps1 - 重启后一键恢复45W+75%
$dir = 'D:\Desktop\Patch\Patch\PD'
$log = Join-Path $dir '_reboot_setup.txt'
$out = @()

$out += "=== 重启后配置恢复 $(Get-Date -Format 'HH:mm:ss') ==="

# Step1: 确保充电上限 75%
$out += "--- 充电上限 75% ---"
$out += & python "$dir\wujie14x_battery_tool.py" charge --up 75 2>&1

Start-Sleep -Seconds 1

# Step2: 确保功率模式 45W (Gaming)
$out += "--- 功率模式 Gaming 45W ---"
$out += & python "$dir\wujie14x_battery_tool.py" mode gaming 2>&1

Start-Sleep -Seconds 1

# Step3: 最终状态
$out += "--- 最终状态 ---"
$out += & python "$dir\wujie14x_battery_tool.py" status 2>&1

$out | Out-File $log -Encoding utf8
