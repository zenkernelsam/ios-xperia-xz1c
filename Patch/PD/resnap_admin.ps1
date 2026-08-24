# resnap_admin.ps1 - 充电重连后的完整状态快照
$log = 'D:\Desktop\Patch\Patch\PD\_resnap.txt'
$py = 'D:\Desktop\Patch\Patch\PD\ec_hexdump.py'
$out = @()

$out += '=== uniwill_ec status ==='
$out += (& python 'D:\Desktop\Patch\Patch\PD\uniwill_ec.py' status 2>&1)

$out += ''
$out += '=== ADPT 区 0x0490-0x04A8 ==='
$out += & python $py 0x0490 0x04A8 2>&1

$out += ''
$out += '=== UCSI 区 0x0EA0-0x0EDF ==='
$out += & python $py 0x0EA0 0x0EDF 2>&1

$out | Out-File -FilePath $log -Encoding utf8
