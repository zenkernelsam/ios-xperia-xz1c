$ErrorActionPreference = "Stop"

$src = "D:\Desktop\Patch\Patch"
$dst = "D:\Desktop\Patch\MCP\Scripts"

$scripts = @(
    "check_env.ps1",
    "find_mcp.ps1",
    "fix_mcp_version.ps1",
    "install_mcp_pip.ps1",
    "install_plugin.ps1",
    "install_py312.ps1",
    "switch_python.ps1",
    "verify_all.ps1"
)

foreach ($s in $scripts) {
    $from = Join-Path $src $s
    if (Test-Path $from) {
        Move-Item -Path $from -Destination (Join-Path $dst $s) -Force
        Write-Output "[MOVED] $s -> MCP\Scripts\$s"
    } else {
        Write-Output "[SKIP] $s not found in Patch\"
    }
}

Write-Output ""
Write-Output "=== Remaining content in D:\Desktop\Patch\Patch ==="
$left = Get-ChildItem $src -Force
if ($left) { $left | ForEach-Object { $_.Name } } else { Write-Output "(empty)" }

Write-Output ""
Write-Output "=== MCP\Scripts now contains ==="
Get-ChildItem $dst | ForEach-Object { $_.Name }
