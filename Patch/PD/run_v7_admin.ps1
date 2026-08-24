# run_v7_admin.ps1 - v7 strike-capture (detached)
$dir = 'D:\Desktop\Patch\Patch\PD'
$log = Join-Path $dir '_v7_console.txt'
"=== v7 session $(Get-Date -Format 'HH:mm:ss') ===" | Out-File $log -Encoding utf8

$sniffArgs = '"{0}\ucsi_sniffer_v7.py" --minutes 8 --log "{0}\v7_capture.csv"' -f $dir
$p = Start-Process -FilePath "python" -ArgumentList $sniffArgs -WorkingDirectory $dir -RedirectStandardOutput "$dir\_v7_stream.txt" -RedirectStandardError "$dir\_v7_err.txt" -WindowStyle Hidden -PassThru
"PID=$($p.Id)" | Out-File $log -Append -Encoding utf8

Wait-Process -Id $p.Id -Timeout 540 -ErrorAction SilentlyContinue
"=== v7 done $(Get-Date -Format 'HH:mm:ss') ===" | Out-File $log -Append -Encoding utf8
