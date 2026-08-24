# run_v5_admin.ps1 - SAFE-mode fragment capture (detached)
$dir = 'D:\Desktop\Patch\Patch\PD'
$log = Join-Path $dir '_v5_console.txt'
"=== v5 SAFE session $(Get-Date -Format 'HH:mm:ss') ===" | Out-File $log -Encoding utf8

$sniffArgs = '"{0}\ucsi_sniffer_v5.py" --minutes 12 --interval 0.25 --log "{0}\v5_capture.csv"' -f $dir
$p = Start-Process -FilePath "python" -ArgumentList $sniffArgs -WorkingDirectory $dir -RedirectStandardOutput "$dir\_v5_stream.txt" -RedirectStandardError "$dir\_v5_err.txt" -WindowStyle Hidden -PassThru
"PID=$($p.Id)" | Out-File $log -Append -Encoding utf8

Wait-Process -Id $p.Id -Timeout 800 -ErrorAction SilentlyContinue
"=== v5 done $(Get-Date -Format 'HH:mm:ss') ===" | Out-File $log -Append -Encoding utf8
