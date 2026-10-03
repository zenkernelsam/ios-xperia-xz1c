# 移除开机自启注册表项
Remove-ItemProperty -Path 'HKCU:\Software\Microsoft\Windows\CurrentVersion\Run' -Name 'AnyRouter1mProxy' -ErrorAction SilentlyContinue

$v = (Get-ItemProperty -Path 'HKCU:\Software\Microsoft\Windows\CurrentVersion\Run' -Name 'AnyRouter1mProxy' -ErrorAction SilentlyContinue).AnyRouter1mProxy
if ($v) {
    Write-Output 'STILL EXISTS'
} else {
    Write-Output 'REMOVED OK'
}

Write-Output '--- proxy status ---'
netstat -ano | findstr '18123'
