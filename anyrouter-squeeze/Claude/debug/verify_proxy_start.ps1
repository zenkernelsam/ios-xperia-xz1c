# 停掉现有代理，用 start.bat 启动，验证
$p = (Get-NetTCPConnection -LocalPort 18123 -State Listen -ErrorAction SilentlyContinue).OwningProcess
if ($p) {
    Write-Output "Killing old proxy PID: $p"
    Stop-Process -Id $p -Force
    Start-Sleep -Seconds 1
}

Write-Output '=== run start.bat ==='
& 'C:\Users\Cisco He\Desktop\Git\SchoolBox\Tools\anyrouter_1m_proxy\start.bat'

Start-Sleep -Seconds 2
Write-Output '=== port check ==='
netstat -ano | findstr '18123'

Write-Output '=== log ==='
Get-Content 'C:\Users\Cisco He\Desktop\Git\SchoolBox\Tools\anyrouter_1m_proxy\logs\proxy.log' -Tail 5 -ErrorAction SilentlyContinue

Write-Output '=== process check ==='
Get-Process -Name 'pythonw' -ErrorAction SilentlyContinue | Select-Object Name, Id | Format-Table -AutoSize
