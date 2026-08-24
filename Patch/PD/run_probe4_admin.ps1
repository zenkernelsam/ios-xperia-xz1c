# run_probe4_admin.ps1 - 扫 EC 高位区找 EC 芯片 ID / 版本字符串镜像
$log = 'D:\Desktop\Patch\Patch\PD\_probe4_console.txt'
$py = 'D:\Desktop\Patch\Patch\PD\ec_hexdump.py'
$out = @()

$out += '=== 0x0F60-0x0FFF (fan tables 之后) ==='
$out += & python $py 0x0F60 0x0FFF 2>&1
$out += ''
$out += '=== 0x0880-0x08FF ==='
$out += & python $py 0x0880 0x08FF 2>&1

$out | Out-File -FilePath $log -Encoding utf8
