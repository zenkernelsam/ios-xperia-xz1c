# unattended_session.ps1 - unattended monitoring session v4 (ASCII only)
param([int]$Minutes = 70)
$dir = 'D:\Desktop\Patch\Patch\PD'
$log = Join-Path $dir '_unattended_console.txt'

"=== session start $(Get-Date -Format 'yyyy-MM-dd HH:mm:ss') duration=${Minutes}min ===" | Out-File $log -Encoding utf8

$sniffArgs = '"{0}\ucsi_sniffer.py" --minutes {1} --interval 0.05 --log "{0}\ucsi_unattended.csv"' -f $dir, $Minutes
$sniffer = Start-Process -FilePath "python" -ArgumentList $sniffArgs -WorkingDirectory $dir -WindowStyle Hidden -PassThru

$ecArgs = '"{0}\uniwill_ec.py" monitor --minutes {1} --interval 1 --log "{0}\ec_monitor.csv"' -f $dir, $Minutes
$ecmon = Start-Process -FilePath "python" -ArgumentList $ecArgs -WorkingDirectory $dir -RedirectStandardOutput "$dir\_ec_stream.txt" -RedirectStandardError "$dir\_ec_err.txt" -WindowStyle Hidden -PassThru

"sniffer PID=$($sniffer.Id)  ecmon PID=$($ecmon.Id)" | Out-File $log -Append -Encoding utf8

Wait-Process -Id @($sniffer.Id, $ecmon.Id) -Timeout 4500 -ErrorAction SilentlyContinue

$ecRows = 0; $alerts = 0; $ucsiRows = 0; $ucsiOS = 0
try {
    $ecCsv = Import-Csv "$dir\ec_monitor.csv"
    $ecRows = ($ecCsv | Measure-Object).Count
    $alerts = ($ecCsv | Where-Object { $_.alert -and $_.alert -ne '0' } | Measure-Object).Count
} catch {}
try {
    $uCsv = Import-Csv "$dir\ucsi_unattended.csv"
    $ucsiRows = ($uCsv | Measure-Object).Count
    $ucsiOS = ($uCsv | Where-Object { $_.'dir' -eq 'OS->EC' } | Measure-Object).Count
} catch {}

$rep = @"
================================================
 Unattended Session Report $(Get-Date -Format 'yyyy-MM-dd HH:mm')
================================================
[Stats]
EC samples         : $ecRows rows (~4200 expected)
BAT_ALERT nonzero  : $alerts times   <<< KEY METRIC
UCSI events        : $ucsiRows rows (OS->EC: $ucsiOS)

[EC last 25 lines]
$(Get-Content "$dir\ec_monitor.csv" -Tail 25 | Out-String)

[UCSI last 20 lines]
$(Get-Content "$dir\ucsi_unattended.csv" -Tail 20 | Out-String)

[EC stream tail]
$(Get-Content "$dir\_ec_stream.txt" -Tail 10 -ErrorAction SilentlyContinue | Out-String)

[Sniffer stream tail]
$(Get-Content "$dir\_ucsi_stream.txt" -Tail 15 -ErrorAction SilentlyContinue | Out-String)

[Errors]
$(Get-Content "$dir\_ec_err.txt","$dir\_ucsi_err.txt" -ErrorAction SilentlyContinue | Out-String)
"@
$rep | Out-File "$dir\UNATTENDED_REPORT.txt" -Encoding utf8

"=== done $(Get-Date -Format 'HH:mm:ss'), report generated ===" | Out-File $log -Append -Encoding utf8
