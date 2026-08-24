# ec_status_admin.ps1 - 提权运行 uniwill_ec.py status 并回传输出
$log = 'D:\Desktop\Patch\Patch\PD\ec_status_out.txt'
$out = & python 'D:\Desktop\Patch\Patch\PD\uniwill_ec.py' status 2>&1
$out | Out-File -FilePath $log -Encoding utf8
