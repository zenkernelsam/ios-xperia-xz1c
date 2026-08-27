# urgent45w.ps1 - standalone (no external files needed)
$dir = 'D:\Desktop\Patch\Patch\PD'

# Step 1: mode office
& python "$dir\wujie14x_battery_tool.py" mode office 2>&1

# Step 2: guard background
$guardArgs = "`"$dir\charge_power_guard_win2.py`" --limit-watts 45 --interval 0.5"
Start-Process python -ArgumentList $guardArgs -WorkingDirectory $dir -WindowStyle Hidden

"ALL_DONE"
