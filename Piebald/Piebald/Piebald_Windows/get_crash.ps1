$evts = Get-WinEvent -FilterHashtable @{LogName='Application'; Id=1000} -MaxEvents 60 |
    Where-Object { $_.Message -match 'piebald' } | Select-Object -First 3
foreach ($e in $evts) {
    "===== $($e.TimeCreated) ====="
    $e.Message
    ""
}
if (-not $evts) { "no piebald crash events found in last 60 Application errors" }
