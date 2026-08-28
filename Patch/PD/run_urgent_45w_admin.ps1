# run_urgent_45w_admin.ps1 - 紧急恢复45W守护+功率模式
$dir = 'D:\Desktop\Patch\Patch\PD'
$log = Join-Path $dir '_urgent.txt'

"=== URGENT 45W setup $(Get-Date -Format 'HH:mm:ss') ===" | Out-File $log -Encoding utf8

# Step1: 设置功率模式 Office 25W (最保守)
$out1 = & python "$dir\wujie14x_battery_tool.py" mode office 2>&1
"=== mode office ===" | Out-File $log -Append -Encoding utf8
$out1 | Out-File $log -Append -Encoding utf8

# Step2: 启动守护 (后台常驻)
$sniffArgs = '"{0}\charge_power_guard_win2.py" --limit-watts 45 --interval 0.5' -f $dir
Start-Process -FilePath "python" -ArgumentList $sniffArgs -WorkingDirectory $dir -RedirectStandardOutput "$dir\_guard2_stream.txt" -RedirectStandardError "$dir\_guard2_err.txt" -WindowStyle Hidden

"=== guard launched ===" | Out-File $log -Append -Encoding utf8
