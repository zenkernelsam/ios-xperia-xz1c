# run_charge_75_admin.ps1
$dir = 'D:\Desktop\Patch\Patch\PD'
$out = @()

$out += "=== Step1: enable-limit (触发序列) ==="
$out += & python "$dir\wujie14x_battery_tool.py" charge --enable-limit --up 75 2>&1

Start-Sleep -Seconds 3

$out += ""
$out += "=== Step2: 写入充电上限 75% ==="
$out += & python "$dir\wujie14x_battery_tool.py" charge --up 75 2>&1

Start-Sleep -Seconds 2

$out += ""
$out += "=== Step3: 最终状态 ==="
$out += & python "$dir\wujie14x_battery_tool.py" status 2>&1

$out | Out-File "$dir\_charge_75_result.txt" -Encoding utf8
