# 70%-CPU gate: run cargo builds/tests at ~14/20 logical cores and
# BelowNormal priority. Usage: gate70.ps1 <cargo-args...>
# e.g. gate70.ps1 test --bin shadowcore wire_ ; gate70.ps1 build --release
param([Parameter(ValueFromRemainingArguments = $true)][string[]]$CargoArgs)
Set-Location 'C:\Users\Cisco He\Desktop\Git\Patch\ShadowRocket\ShadowCore-Windows\core'
. '.\scripts\windows-env.ps1'
$self = [System.Diagnostics.Process]::GetCurrentProcess()
$self.PriorityClass = 'BelowNormal'
# Affinitize to logical cores 0-13 (14/20 = 70%); child processes
# (cargo/rustc/test binaries) inherit the mask on Windows.
$self.ProcessorAffinity = [IntPtr]0x3FFF
Write-Output ("GATE_AFFINITY=0x{0:X} cores=14/20 priority=BelowNormal jobs=14" -f $self.ProcessorAffinity.ToInt64())
$env:CARGO_BUILD_JOBS = '14'
# The suite's wait deadlines are sized for an idle machine; 14 test
# threads at BelowNormal can starve a stub for seconds. Scale every
# test-side wait bound (crate::testscale) so scheduling latency cannot
# turn into a false failure. Protocol durations and sleeps stay exact.
if (-not $env:SHADOWCORE_TEST_SCALE) { $env:SHADOWCORE_TEST_SCALE = '4' }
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
