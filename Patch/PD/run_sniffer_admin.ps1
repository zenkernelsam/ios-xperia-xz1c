# run_sniffer_admin.ps1 - 提权跑UCSI窃听器6分钟
$log = 'D:\Desktop\Patch\Patch\PD\_sniffer_console.txt'
$out = & python 'D:\Desktop\Patch\Patch\PD\ucsi_sniffer.py' --minutes 6 --interval 0.05 2>&1
$out | Out-File -FilePath $log -Encoding utf8
