# run_dump_admin.ps1 - 提权批量 dump EC 区域
$log = 'D:\Desktop\Patch\Patch\PD\_dump_console.txt'
$py = 'D:\Desktop\Patch\Patch\PD\ec_hexdump.py'
$out = @()

$out += & python $py 0x07C0 0x07DF 'D:\Desktop\Patch\Patch\PD\dump_07C0_07DF.txt' 2>&1
$out += ''
$out += & python $py 0x0740 0x077F 'D:\Desktop\Patch\Patch\PD\dump_0740_077F.txt' 2>&1

$out | Out-File -FilePath $log -Encoding utf8
