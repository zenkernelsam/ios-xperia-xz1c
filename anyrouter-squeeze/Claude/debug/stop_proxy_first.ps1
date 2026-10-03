# 停止旧路径运行的代理
$conn = Get-NetTCPConnection -LocalPort 18123 -State Listen -ErrorAction SilentlyContinue
if ($conn) {
    $pidToKill = $conn.OwningProcess
    Write-Output "Stopping proxy PID: $pidToKill"
    Stop-Process -Id $pidToKill -Force -ErrorAction SilentlyContinue
    Start-Sleep -Seconds 1
} else {
    Write-Output "Proxy not running."
}
