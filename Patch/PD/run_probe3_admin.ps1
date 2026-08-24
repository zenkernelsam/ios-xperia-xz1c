# run_probe3_admin.ps1 - dump GFID区 + UCSI邮箱区 (只读)
$log = 'D:\Desktop\Patch\Patch\PD\_probe3_console.txt'
$py = 'D:\Desktop\Patch\Patch\PD\ec_hexdump.py'
$out = @()

$out += '=== GFID 区 0x07CE-0x07DF ==='
$out += & python $py 0x07CE 0x07DF 2>&1
$out += ''
$out += '=== UCSI 邮箱 0x0E90-0x0EFF ==='
$out += & python $py 0x0E90 0x0EFF 2>&1
$out += ''
$out += '=== ADPT 区 0x0490-0x04A8 ==='
$out += & python $py 0x0490 0x04A8 2>&1

$out | Out-File -FilePath $log -Encoding utf8
