$ErrorActionPreference = "Continue"

Write-Output "=== Who owns port 13337 ==="
$conn = Get-NetTCPConnection -LocalPort 13337 -ErrorAction SilentlyContinue
if ($conn) {
    $conn | Select-Object LocalAddress, LocalPort, State, OwningProcess | Format-Table
    $pids = $conn | Select-Object -ExpandProperty OwningProcess -Unique
    foreach ($p in $pids) {
        $proc = Get-Process -Id $p -ErrorAction SilentlyContinue
        if ($proc) {
            Write-Output ("PID " + $p + " = " + $proc.ProcessName + " | Path: " + $proc.Path)
        } else {
            Write-Output ("PID " + $p + " = <process not found>")
        }
    }
} else {
    Write-Output "Nothing listening on 13337 now."
}

Write-Output ""
Write-Output "=== IDA / python processes ==="
Get-Process -ErrorAction SilentlyContinue | Where-Object { $_.ProcessName -match "ida|python" } |
    Select-Object Id, ProcessName, Path | Format-Table -AutoSize
