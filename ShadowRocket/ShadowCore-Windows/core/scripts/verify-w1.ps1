# W1 verification gate: full test suite + release build + runtime gates.
# Logs land in core/artifacts/W1-001/.
#
# Fail-closed (R003-F01): a failed test or build stops the run immediately;
# every gate failure accumulates into the exit code; a missing exe or
# llvm-readobj fails the gate rather than skipping it. -ExeOverride runs only
# the runtime gates against a prebuilt binary — it exists so a deliberately
# broken artifact can prove the gates fail closed (a normal build would just
# relink the real exe over it).
[CmdletBinding()]
param([string]$ExeOverride = '')

$ErrorActionPreference = 'Continue'
. (Join-Path $PSScriptRoot 'windows-env.ps1')
$core = Split-Path $PSScriptRoot -Parent
Set-Location $core
New-Item -ItemType Directory -Force artifacts\W1-001 | Out-Null
$fail = 0

if ($ExeOverride -eq '') {
    cargo test 2>&1 | Tee-Object -FilePath artifacts\W1-001\cargo-test.log | Select-Object -Last 6
    Write-Output "TEST_EXIT=$LASTEXITCODE"
    if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }

    cargo build --release 2>&1 | Tee-Object -FilePath artifacts\W1-001\cargo-build-release.log | Select-Object -Last 4
    Write-Output "BUILD_EXIT=$LASTEXITCODE"
    if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
    $exe = Join-Path $core 'target\x86_64-pc-windows-gnullvm\release\shadowcore.exe'
} else {
    $exe = $ExeOverride
    Write-Output "GATES_ONLY: $exe"
}

if (-not (Test-Path $exe)) {
    Write-Output "GATE_FAIL: exe missing: $exe"
    exit 2
}

& $exe -version
$rc = $LASTEXITCODE
Write-Output "VERSION_EXIT=$rc"
if ($rc -ne 0) { $fail = 1 }

& $exe -tun-loopback
$rc = $LASTEXITCODE
Write-Output "LOOPBACK_EXIT=$rc"
if ($rc -ne 0) { $fail = 1 }

# -tun-selftest needs wintun.dll beside the exe: a deployment item held for
# W3. It is recorded, not gated, so it can neither mask nor be masked by the
# permission-free gates.
& $exe -tun-selftest
Write-Output "SELFTEST_EXIT=$LASTEXITCODE (deployment item: wintun.dll beside the exe, held for W3)"
Write-Output ("EXE_SIZE=" + (Get-Item $exe).Length)

# Gate: the static libunwind archive must win the link — the binary may
# import OS DLLs only, never libunwind.dll.
$readobj = Join-Path $shadowTools 'llvm-mingw-20260908-ucrt-x86_64\bin\llvm-readobj.exe'
if (-not (Test-Path $readobj)) {
    Write-Output "GATE_FAIL: llvm-readobj missing: $readobj"
    $fail = 1
} else {
    & $readobj --coff-imports $exe 2>&1 | Tee-Object -FilePath artifacts\W1-001\coff-imports.log | Out-Null
    $rc = $LASTEXITCODE
    if ($rc -ne 0) {
        Write-Output "GATE_FAIL: llvm-readobj exit $rc"
        $fail = 1
    } else {
        $imports = Get-Content artifacts\W1-001\coff-imports.log
        $imports | Select-String 'Name:.*\.dll'
        if ($imports | Select-String -Quiet 'libunwind\.dll') {
            Write-Output 'GATE1_FAIL: libunwind.dll imported'
            $fail = 1
        } else {
            Write-Output 'GATE1_OK: no libunwind.dll import'
        }
    }
}

# Gate: independent launch — a PATH with only Windows system dirs cannot
# resolve a missing bundled DLL, so a binary still needing libunwind.dll
# fails to start here.
$savedPath = $env:PATH
$env:PATH = "$env:SystemRoot\System32;$env:SystemRoot;$env:SystemRoot\System32\Wbem"
& $exe -version
$rc = $LASTEXITCODE
Write-Output "CLEAN_VERSION_EXIT=$rc"
if ($rc -ne 0) { $fail = 1 }
& $exe -tun-loopback
$rc = $LASTEXITCODE
Write-Output "CLEAN_LOOPBACK_EXIT=$rc"
if ($rc -ne 0) { $fail = 1 }
$env:PATH = $savedPath

Write-Output ("VERIFY_W1: " + $(if ($fail -eq 0) { 'PASS' } else { 'FAIL' }))
exit $fail
