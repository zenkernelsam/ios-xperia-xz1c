# check_dse.ps1 - 检查 DSE 状态和尝试加载 inpoutx64
$out = @()

# DSE / 测试模式检查
$out += "=== BCD 状态 ==="
$out += (bcdedit /enum 2>&1 | Out-String)

# 检查 inpoutx64.sys 签名
$out += "=== inpoutx64.sys 签名 ==="
$sig = Get-AuthenticodeSignature 'D:\Desktop\Patch\Patch\PD\winring0\inpoutx64.sys'
$out += "Status: $($sig.Status)"
$out += "Message: $($sig.StatusMessage)"
if ($sig.SignerCertificate) {
    $out += "Signer: $($sig.SignerCertificate.Subject)"
}

# 检查已加载的驱动里有没有 inpout
$out += "=== 已加载驱动检查 ==="
$out += (driverquery 2>&1 | Out-String)

$out | Out-File 'D:\Desktop\Patch\Patch\PD\_dse_check.txt' -Encoding utf8
