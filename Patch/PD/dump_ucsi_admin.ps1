# dump_ucsi_admin.ps1 - 一次性dump UCSI邮箱全量区 (0x0EA0-0x0F60) 安全操作
$log = 'D:\Desktop\Patch\Patch\PD\_ucsi_snap.txt'
$out = @()
$obj = Get-CimInstance -Namespace root/wmi -ClassName AcpiTest_MULong | Select-Object -First 1

function EcRead([uint16]$addr, $obj) {
    $in = [uint64]$addr -bor ([uint64]0x0100 -shl 32)
    $r = Invoke-CimMethod -InputObject $obj -MethodName GetSetULong -Arguments @{ Data = $in }
    return [uint32]$r.Return
}

# UCSI 区完整 dump: CCI(0xEA4) CTL(0xEA8) MGI(0xEB0) MGO(0xEC0-0xF60)
$out += "=== UCSI snapshot $(Get-Date -Format 'HH:mm:ss') ==="
foreach ($range in @(@(0x0EA0,0x0EB0,"CTL/CCI"), @(0x0EB0,0x0EC0,"MGI"), @(0x0EC0,0x0F60,"MGO"))) {
    $s=$range[0]; $e=$range[1]; $label=$range[2]
    $out += "--- $label 0x$('{0:X4}' -f $s)-0x$('{0:X4}' -f $e) ---"
    for ($a=$s; $a -lt $e; $a++) {
        $v = EcRead $a $obj
        if ($v -eq 0xFEFEFEFE) { $out += ("0x{0:X4}: FAIL" -f $a) }
        elseif ($v -ne 0) { $out += ("0x{0:X4}: 0x{1:02X}" -f $a,$v) }
        Start-Sleep -Milliseconds 6
    }
}
$out | Out-File -FilePath $log -Encoding utf8
