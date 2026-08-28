# run_verify_now.ps1 - AI-session launcher: UAC elevate -> verify_elevated.ps1 (cleaned-up version)
# Usage: powershell -NoProfile -ExecutionPolicy Bypass -File run_verify_now.ps1 [-Full] [-KeepGuard]
param(
    [switch]$Full,       # -Full = add --test8 --exp
    [switch]$KeepGuard   # -KeepGuard = do NOT kill charge_power_guard_win2 (it owns I2EC!)
)

$ErrorActionPreference = "Stop"
$dir = Split-Path -Parent $MyInvocation.MyCommand.Path

$args_verify = ""
if ($Full) { $args_verify = "--test8 --exp" }

Write-Host "============================================================"
if ($Full) {
    Write-Host " MODE: FULL (readonly audit + TEST8 probe + EXP limit-route test)"
} else {
    Write-Host " MODE: READONLY audit"
}
if ($KeepGuard) { Write-Host " GUARD: kept alive (--KeepGuard) - expect I2EC self-validation FAIL!" }
else            { Write-Host " GUARD: will be killed INSIDE the elevated window (I2EC exclusive access)" }
Write-Host " step1: UAC prompt - click YES"
Write-Host " output: verify_result.txt (notepad auto-opens)"
Write-Host "============================================================"

Remove-Item "$dir\verify_result.txt" -ErrorAction SilentlyContinue

# simple and proven pattern (same as project's run_*_admin.ps1):
# elevate a FILE, pass flags as switches (never as a space-joined string).
$innerArgs = @(
    "-NoProfile",
    "-ExecutionPolicy", "Bypass",
    "-NoExit",
    "-File", "$dir\verify_elevated.ps1",
    "-Dir", $dir
)
if ($Full)   { $innerArgs += "-Test8"; $innerArgs += "-Exp" }
if ($KeepGuard) { $innerArgs += "-SkipKill" }

Start-Process powershell -Verb RunAs -ArgumentList $innerArgs

Write-Host ""
Write-Host "[.] UAC prompt sent - click YES."
if (-not $KeepGuard) {
    Write-Host "[!] NOTE: the old 45W guard process WILL BE KILLED inside the elevated window."
}
