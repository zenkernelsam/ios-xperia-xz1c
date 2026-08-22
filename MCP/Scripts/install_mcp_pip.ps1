$ErrorActionPreference = "Stop"
$py = "C:\Program Files\Python311\python.exe"

Write-Output "=== 1. Python version check ==="
& $py --version

Write-Output ""
Write-Output "=== 2. Upgrade pip ==="
& $py -m pip install --upgrade pip --quiet
& $py -m pip --version

Write-Output ""
Write-Output "=== 3. Install ida-pro-mcp from GitHub ==="
& $py -m pip install "ida-pro-mcp @ git+https://github.com/mrexodia/ida-pro-mcp"
if ($LASTEXITCODE -ne 0) {
    Write-Output "[FALLBACK] GitHub install failed, trying PyPI release..."
    & $py -m pip install ida-pro-mcp
}

Write-Output ""
Write-Output "=== 4. Verify installed scripts ==="
$scriptsDir = Split-Path (& $py -c "import sys; print(sys.executable)") -Parent
Get-ChildItem "$scriptsDir\Scripts" -Filter "*mcp*" | ForEach-Object { $_.FullName }
