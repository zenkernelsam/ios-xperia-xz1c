# run_v4_admin.ps1 - v4 renegotiation capture (detached)
$dir = 'D:\Desktop\Patch\Patch\PD'
$log = Join-Path $dir '_v4_console.txt'
"=== v4 session $(Get-Date -Format 'HH:mm:ss') ===" | Out-File $log -Encoding utf8

$sniffArgs = '"{0}\ucsi_sniffer_v4.py" --minutes 8 --log "{0}\v4_capture.csv"' -f $dir
$p = Start-Process -FilePath "python" -ArgumentList $sniffArgs -WorkingDirectory $dir -RedirectStandardOutput "$dir\_v4_stream.txt" -RedirectStandardError "$dir\_v4_err.txt" -WindowStyle Hidden -PassThru
"PID=$($p.Id)" | Out-File $log -Append -Encoding utf8

Wait-Process -Id $p.Id -Timeout 540 -ErrorAction SilentlyContinue
"=== v4 done $(Get-Date -Format 'HH:mm:ss') ===" | Out-File $log -Append -Encoding utf8
