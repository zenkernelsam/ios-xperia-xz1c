# verify_elevated.ps1 - RUNS INSIDE THE ELEVATED WINDOW ONLY
param(
    [string]$Dir = ".",
    [switch]$Test8,
    [switch]$Exp,
    [switch]$SkipKill
)

$ErrorActionPreference = "Continue"
Set-Location $Dir

Write-Host "=== ELEVATED VERIFY WRAPPER ==="
Write-Host (" Dir : " + $Dir)
Write-Host (" Test8=" + $Test8 + "  Exp=" + $Exp + "  SkipKill=" + $SkipKill)

if (-not $SkipKill) {
    $kw = 'charge_power_guard|ucsi_sniffer|force_charge_stop|pd_ucsi_tool|wujie14x_battery'
    Get-CimInstance Win32_Process | Where-Object {
        $_.CommandLine -match $kw
    } | ForEach-Object {
        Write-Host ("[cleanup] killed PID=" + $_.ProcessId)
        Stop-Process -Id $_.ProcessId -Force -ErrorAction SilentlyContinue
    }
    Start-Sleep -Seconds 3
}

$list = @()
if ($Test8) { $list += "--test8" }
if ($Exp)   { $list += "--exp" }

Write-Host "[run] python verify_gui_foundation.py $($list -join ' ')"
python "$Dir\verify_gui_foundation.py" @list

$c = Get-Content "$Dir\verify_result.txt" -Raw -ErrorAction SilentlyContinue
if ($c) {
    Write-Host "[done] opening verify_result.txt"
    notepad "$Dir\verify_result.txt"
} else {
    Write-Host "[warn] verify_result.txt NOT created - check errors above"
}
