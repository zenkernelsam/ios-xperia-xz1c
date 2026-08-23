$ErrorActionPreference = "Continue"
$py = "C:\Program Files\Python311\python.exe"
$scriptsDir = "C:\Users\Cisco He\AppData\Roaming\Python\Python311\Scripts"
$idaDir = "C:\Program Files\IDA Professional 9.0"

Write-Output "=== 1. Locate ida-pro-mcp package files ==="
$pkgDir = "$env:APPDATA\Python\Python311\site-packages\ida_pro_mcp"
if (Test-Path $pkgDir) {
    Get-ChildItem $pkgDir | ForEach-Object { $_.Name }
} else {
    Write-Output "[WARN] package dir not found at $pkgDir"
}

Write-Output ""
Write-Output "=== 2. Activate idalib (writes IDA path into ~/.idapro) ==="
if (Test-Path "$idaDir\idalib\python\py-activate-idalib.py") {
    & $py "$idaDir\idalib\python\py-activate-idalib.py"
    Write-Output "[OK] idalib activation exit code: $LASTEXITCODE"
} else {
    Write-Output "[INFO] idalib script not found (GUI mode does not strictly need it)"
}

Write-Output ""
Write-Output "=== 3. Run ida-pro-mcp --install ==="
$env:Path = "$scriptsDir;$env:Path"
& "$scriptsDir\ida-pro-mcp.exe" --install
Write-Output "[OK] install exit code: $LASTEXITCODE"

Write-Output ""
Write-Output "=== 4. Check user plugins dir ==="
$plugDir = "$env:APPDATA\Hex-Rays\IDA Pro\plugins"
if (Test-Path $plugDir) {
    Get-ChildItem $plugDir -Recurse | ForEach-Object { $_.FullName }
} else {
    Write-Output "[WARN] $plugDir not found"
}
