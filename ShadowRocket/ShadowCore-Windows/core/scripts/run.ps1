# Usage: powershell -ExecutionPolicy Bypass -File scripts\run.ps1 -- <args>
# Dot-sources the portable env, then runs the given command from core/.
$rest = $args
while ($rest.Count -gt 0 -and $rest[0] -eq '--') { $rest = $rest[1..($rest.Count-1)] }
$core = [IO.Path]::GetFullPath((Join-Path $PSScriptRoot '..'))
. (Join-Path $PSScriptRoot 'windows-env.ps1')
Set-Location $core
& $rest[0] @($rest[1..($rest.Count-1)])
exit $LASTEXITCODE
