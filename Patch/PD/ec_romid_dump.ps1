# ec_romid_dump.ps1 - 只读扫描 EC: ROMID / USB-C / 电池扩展区, 找 PD 控制器线索
$log = 'D:\Desktop\Patch\Patch\PD\ec_romid_dump.txt'
$out = @()
$obj = Get-CimInstance -Namespace root/wmi -ClassName AcpiTest_MULong | Select-Object -First 1

function EcRead([uint16]$addr, $obj) {
    $in = [uint64]$addr -bor ([uint64]0x0100 -shl 32)
    $r = Invoke-CimMethod -InputObject $obj -MethodName GetSetULong -Arguments @{ Data = $in }
    return [uint32]$r.Return
}

# ---- ROMID 区 0x0770-0x077F (14+2 bytes) ----
$romid = @()
$ascii = ""
for ($a = 0x0770; $a -le 0x077F; $a++) {
    $v = EcRead $a $obj
    $romid += $v
    if ($v -ge 32 -and $v -le 126) { $ascii += [char]$v } else { $ascii += "." }
    Start-Sleep -Milliseconds 8
}
$out += "=== ROMID 0x0770-0x077F ==="
$out += ("HEX   : " + (($romid | ForEach-Object { '{0:02X}' -f $_ }) -join ' '))
$out += ("ASCII : " + $ascii)
$out += ""

# ---- 各候选区段 dump ----
$ranges = @(
    @(0x0740, 0x0747, "PROJECT/AP_OEM area"),
    @(0x07C0, 0x07DF, "USB-C / OEM_4 / CHARGE_CTRL area"),
    @(0x07E0, 0x07EF, "LIGHTBAR_BAT + unknown"),
    @(0x04A0, 0x04BF, "battery ext (cycle count area)"),
    @(0x04F0, 0x04FF, "battery unknown tail"),
    @(0x0450, 0x046F, "system/fan area"),
    @(0x0750, 0x076F, "fan/trigger/RGB area")
)

foreach ($rg in $ranges) {
    $start = $rg[0]; $end = $rg[1]; $label = $rg[2]
    $out += "=== $label (0x$('{0:X4}' -f $start)-0x$('{0:X4}' -f $end)) ==="
    for ($a = $start; $a -le $end; $a++) {
        $v = EcRead $a $obj
        if ($v -eq 0xFEFEFEFE) {
            $out += ("0x{0:X4}: EC-FAIL" -f $a)
        } elseif ($v -ne 0x00) {
            $out += ("0x{0:X4}: 0x{1:02X}" -f $a, $v)
        }
        Start-Sleep -Milliseconds 6
    }
    $out += ""
}

$out | Out-File -FilePath $log -Encoding utf8
