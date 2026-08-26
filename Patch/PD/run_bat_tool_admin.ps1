# run_bat_tool_admin.ps1
$dir = 'D:\Desktop\Patch\Patch\PD'
$out = & python "$dir\wujie14x_battery_tool.py" status 2>&1
$out | Out-File "$dir\_bat_status.txt" -Encoding utf8
