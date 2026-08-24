# run_v3_admin.ps1 - v3 full capture, detached children (orphan-survivable)
$dir = 'D:\Desktop\Patch\Patch\PD'
$log = Join-Path $dir '_v3_console.txt'

"=== v3 session $(Get-Date -Format 'HH:mm:ss') ===" | Out-File $log -Encoding utf8

$sniffArgs = '"{0}\ucsi_sniffer_v3.py" --minutes 6 --interval 0.02 --log "{0}\ucsi_v3.csv"' -f $dir
$p = Start-Process -FilePath "python" `
    -ArgumentList $sniffArgs `
    -WorkingDirectory $dir `
    -RedirectStandardOutput "$dir\_v3_stream.txt" `
    -RedirectStandardError "$dir\_v3_err.txt" `
    -WindowStyle Hidden -PassThru

"sniffer PID=$($p.Id)" | Out-File $log -Append -Encoding utf8

Wait-Process -Id $p.Id -Timeout 420 -ErrorAction SilentlyContinue
"=== v3 done $(Get-Date -Format 'HH:mm:ss') ===" | Out-File $log -Append -Encoding utf8
