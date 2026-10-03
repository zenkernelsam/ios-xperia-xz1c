# 修复开机自启注册表项（正确加引号）
$runKey = 'HKCU:\Software\Microsoft\Windows\CurrentVersion\Run'
$value = '"C:\Users\Cisco He\AppData\Local\Programs\Python\Python312\pythonw.exe" "C:\Users\Cisco He\Desktop\Git\SchoolBox\Tools\anyrouter_1m_proxy\anyrouter_1m_proxy.py"'
Set-ItemProperty -Path $runKey -Name 'AnyRouter1mProxy' -Value $value -Type String
# 验证
Get-ItemProperty -Path $runKey -Name 'AnyRouter1mProxy' | Select-Object -ExpandProperty AnyRouter1mProxy
