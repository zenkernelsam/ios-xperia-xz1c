$ErrorActionPreference = "SilentlyContinue"

Write-Output "=== 1. IDA 安装路径探测 ==="
$candidates = @(
    "C:\Program Files\IDA Professional 9.2",
    "C:\Program Files\IDA Professional 9.1",
    "C:\Program Files\IDA Professional 9.0",
    "C:\Program Files\IDA Pro 9.2",
    "C:\Program Files\IDA Pro 9.1",
    "C:\Program Files\IDA Pro 9.0",
    "C:\Program Files\IDA Professional 8.4",
    "D:\IDA Professional 9.2",
    "D:\IDA Professional 9.1",
    "D:\IDA Pro 9.2",
    "D:\IDA Pro 9.1"
)
$idaDir = $null
foreach ($c in $candidates) {
    if (Test-Path "$c\idapyswitch.exe") { $idaDir = $c; break }
}
if (-not $idaDir) {
    Write-Output "[未在常见路径找到，尝试注册表...]"
    $reg = Get-ItemProperty "HKLM:\SOFTWARE\Microsoft\Windows\CurrentVersion\Uninstall\*", "HKLM:\SOFTWARE\WOW6432Node\Microsoft\Windows\CurrentVersion\Uninstall\*" |
        Where-Object { $_.DisplayName -like "*IDA*" } |
        Select-Object DisplayName, InstallLocation
    $reg | Format-List
} else {
    Write-Output "IDA 目录: $idaDir"
}

Write-Output ""
Write-Output "=== 2. uv 检测 ==="
$uvCmd = Get-Command uv -ErrorAction SilentlyContinue
if ($uvCmd) {
    Write-Output "uv 已安装: $($uvCmd.Source)"
    & uv --version
} else {
    Write-Output "uv 未找到 (PATH 中没有)"
    if (Test-Path "$env:USERPROFILE\.local\bin\uv.exe") { Write-Output "但存在: $env:USERPROFILE\.local\bin\uv.exe" }
}

Write-Output ""
Write-Output "=== 3. Python 检测 ==="
$pyCmd = Get-Command python -ErrorAction SilentlyContinue
if ($pyCmd) { & python --version; Write-Output "位置: $($pyCmd.Source)" }

Write-Output ""
Write-Output "=== 4. uv 已管理的 Python ==="
if ($uvCmd) { & uv python list --only-installed }

Write-Output ""
Write-Output "=== 5. 端口 13337 检查 ==="
$conn = Get-NetTCPConnection -LocalPort 13337 -ErrorAction SilentlyContinue
if ($conn) { Write-Output "13337 端口已被监听:"; $conn | Select-Object LocalAddress, LocalPort, State, OwningProcess | Format-Table }
else { Write-Output "13337 端口当前无监听（正常，IDA 可能未开）" }

Write-Output ""
Write-Output "=== 6. 用户插件目录检查 ==="
$plug = "$env:APPDATA\Hex-Rays\IDA Pro\plugins"
if (Test-Path $plug) { Get-ChildItem $plug | ForEach-Object { $_.Name } } else { Write-Output "$plug 不存在" }
