$ErrorActionPreference = "Continue"
$idaDir = "C:\Program Files\IDA Professional 9.0"

Write-Output "=== 1. Probe idapyswitch (auto-detect mode) ==="
& "$idaDir\idapyswitch.exe" --force-verbose 2>&1 | ForEach-Object { $_ }
Write-Output "[exit] $LASTEXITCODE"

Write-Output ""
Write-Output "=== 2. Check Python3TargetDLL in registry ==="
$keys = @(
    "HKCU:\SOFTWARE\Hex-Rays\IDA",
    "HKLM:\SOFTWARE\Hex-Rays\IDA"
)
foreach ($k in $keys) {
    if (Test-Path $k) {
        Write-Output "--- $k ---"
        Get-ItemProperty -Path $k | Select-Object *Python* | Format-List
    }
}

Write-Output ""
Write-Output "=== 3. python311._pth check ==="
$pth = "C:\Program Files\Python311\python311._pth"
if (Test-Path $pth) {
    Write-Output "FOUND embedded python (problem!): $pth"
    Get-Content $pth
} else {
    Write-Output "No ._pth file -> normal install, site-packages will be importable. Good."
}
