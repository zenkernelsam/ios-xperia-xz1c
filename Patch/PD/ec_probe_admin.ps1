# ec_probe_admin.ps1 - 需要管理员权限的 EC 寄存器只读探测
# 通过 Uniwill AcpiTest_MULong.GetSetULong 读寄存器 (协议见 Linux 内核文档)

$log = 'D:\Desktop\Patch\Patch\PD\ec_dump.txt'
$out = @()

function EcRead([uint16]$addr, $obj) {
    # Data 打包: [0-1]=地址 [2-3]=数据(读时0) [4-5]=操作(0x0100=读) [6-7]=保留
    $in = [uint64]$addr -bor ([uint64]0x0100 -shl 32)
    $r = Invoke-CimMethod -InputObject $obj -MethodName GetSetULong -Arguments @{ Data = $in }
    return [uint32]$r.Return
}

try {
    $obj = Get-CimInstance -Namespace root/wmi -ClassName AcpiTest_MULong |
           Select-Object -First 1
    $out += "InstanceName: $($obj.InstanceName)"

    # 安全的只读寄存器集
    $regs = [ordered]@{
        '0x0740 PROJECT_ID      ' = 0x0740
        '0x0456 SYSTEM_ID       ' = 0x0456
        '0x0766 SUPPORT_2       ' = 0x0766   # bit3=CHINA_MODE bit6=MY_BATTERY
        '0x078E FAN_CTRL        ' = 0x078E   # bit3=CHARGING_PROFILE supported?
        '0x0432 BAT_STATUS_1    ' = 0x0432   # bit0=discharging
        '0x0494 BAT_ALERT       ' = 0x0494   # 非0=充电异常!
        '0x07B9 CHARGE_CTRL     ' = 0x07B9   # 充电阈值%
        '0x07A6 OEM_4           ' = 0x07A6   # bit4-5=充电策略
        '0x07CC USB_C_PWR_PRIO  ' = 0x07CC   # bit7=性能优先?
        '0x043E CPU_TEMP        ' = 0x043E
        '0x044F GPU_TEMP        ' = 0x044F
        '0x0434 BAT_CURRENT_L   ' = 0x0434
        '0x0435 BAT_CURRENT_H   ' = 0x0435
        '0x0438 BAT_VOLTAGE_L   ' = 0x0438
        '0x0439 BAT_VOLTAGE_H   ' = 0x0439
    }

    foreach ($name in $regs.Keys) {
        $v = EcRead $regs[$name] $obj
        if ($v -eq 0xFEFEFEFE) {
            $out += "$name -> EC通信失败 (0xFEFEFEFE)"
        } else {
            $out += "$name -> $v (0x$('{0:X2}' -f $v))"
        }
        Start-Sleep -Milliseconds 8
    }

    # 电压/电流合成 (小端16位, 电流符号扩展)
    $cl = EcRead 0x0434 $obj; Start-Sleep -Milliseconds 8
    $ch = EcRead 0x0435 $obj; Start-Sleep -Milliseconds 8
    $vl = EcRead 0x0438 $obj; Start-Sleep -Milliseconds 8
    $vh = EcRead 0x0439 $obj

    if (($cl -ne 0xFEFEFEFE) -and ($ch -ne 0xFEFEFEFE)) {
        $raw = ($ch -shl 8) -bor $cl
        if ($raw -gt 32767) { $raw -= 65536 }   # int16
        $out += ("=> 电池电流: {0} mA (正=充电 负=放电)" -f ($raw * -1))
    }
    if (($vl -ne 0xFEFEFEFE) -and ($vh -ne 0xFEFEFEFE)) {
        $mv = (($vh -shl 8) -bor $vl) * 10      # 单位约10mV
        $out += ("=> 电池电压: ~{0} mV" -f $mv)
    }
}
catch {
    $out += "ERROR: $($_.Exception.Message)"
}

$out | Out-File -FilePath $log -Encoding utf8
