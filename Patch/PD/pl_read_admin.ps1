# pl_read_admin.ps1 - 只读 PL1/PL2/PL4 功耗墙寄存器
$log = 'D:\Desktop\Patch\Patch\PD\pl_read_out.txt'
$out = @()
$obj = Get-CimInstance -Namespace root/wmi -ClassName AcpiTest_MULong | Select-Object -First 1

function EcRead([uint16]$addr, $obj) {
    $in = [uint64]$addr -bor ([uint64]0x0100 -shl 32)
    $r = Invoke-CimMethod -InputObject $obj -MethodName GetSetULong -Arguments @{ Data = $in }
    return [uint32]$r.Return
}

foreach ($pair in @(@('PL1_SETTING', 0x0783), @('PL2_SETTING', 0x0784),
                    @('PL4_SETTING', 0x0785), @('BIOS_OEM_2', 0x0782))) {
    $v = EcRead $pair[1] $obj
    $out += "$($pair[0]) (0x$('{0:X4}' -f $pair[1])) -> $v (0x$('{0:X2}' -f $v))"
}
$out | Out-File -FilePath $log -Encoding utf8
