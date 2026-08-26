# run_charge_limit_admin.ps1 - 首次启用充电上限 + 设定80%
$dir = 'D:\Desktop\Patch\Patch\PD'
$log = Join-Path $dir '_charge_limit_test.txt'
$out = @()

$out += "=== Step1: enable-limit (w568w触发序列) ==="
$out += & python "$dir\wujie14x_battery_tool.py" charge --enable-limit --up 80 2>&1

Start-Sleep -Seconds 3

$out += ""
$out += "=== Step2: 写入充电上限 80% ==="
$out += & python "$dir\wujie14x_battery_tool.py" charge --up 80 2>&1

Start-Sleep -Seconds 2

$out += ""
$out += "=== Step3: 最终状态 ==="
$out += & python "$dir\wujie14x_battery_tool.py" status 2>&1

$out | Out-File $log -Encoding utf8
