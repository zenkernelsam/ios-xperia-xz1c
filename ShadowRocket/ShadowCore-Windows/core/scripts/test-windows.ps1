param([int]$Rounds = 64, [switch]$Release)
$ErrorActionPreference = 'Stop'
. (Join-Path $PSScriptRoot 'windows-env.ps1')
$shadowGateArgs = @((Join-Path $PSScriptRoot 'native_gates.py'), '--rounds', $Rounds)
if ($Release) { $shadowGateArgs += '--release' }
& python @shadowGateArgs
if ($LASTEXITCODE -ne 0) { throw 'Native ShadowCore gates failed; see core/artifacts.' }
