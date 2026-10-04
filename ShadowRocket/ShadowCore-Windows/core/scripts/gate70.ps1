# 70%-CPU gate: run cargo builds/tests at ~14/20 logical cores and
# BelowNormal priority. Usage: gate70.ps1 <cargo-args...>
# e.g. gate70.ps1 test --bin shadowcore wire_ ; gate70.ps1 build --release
param([Parameter(ValueFromRemainingArguments = $true)][string[]]$CargoArgs)
Set-Location 'C:\Users\Cisco He\Desktop\Git\Patch\ShadowRocket\ShadowCore-Windows\core'
. '.\scripts\windows-env.ps1'
[System.Diagnostics.Process]::GetCurrentProcess().PriorityClass = 'BelowNormal'
$env:CARGO_BUILD_JOBS = '14'
$dd = [Array]::IndexOf($CargoArgs, '--')
if ($CargoArgs[0] -eq 'test') {
    if ($dd -ge 0) {
        $before = $CargoArgs[0..($dd - 1)]
        $after = $CargoArgs[($dd + 1)..($CargoArgs.Count - 1)]
    } else {
        $before = $CargoArgs
        $after = @()
    }
    & cargo @before -- --test-threads 14 @after
} else {
    & cargo @CargoArgs
}
Write-Output "GATE_EXIT=$LASTEXITCODE"
