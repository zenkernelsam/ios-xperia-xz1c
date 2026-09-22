# W3-001 admin verification: real Wintun adapter, bidirectional traffic.
#
# Single command for the user, from an ordinary shell:
#   powershell -NoProfile -ExecutionPolicy Bypass -File core\scripts\w3-admin-verify.ps1
#
# The script elevates itself once (UAC prompt), verifies the DLL hash before
# loading it, snapshots the interface list before/after, runs two bounded legs
# with per-leg watchdogs, and ALWAYS runs its cleanup in `finally`. The final
# exit code combines primary-leg failures AND cleanup failures: a try-block
# exception is caught, recorded, and can never be overwritten into a PASS.
#
# Recovery model, verified against wintun 0.14.1 api/adapter.c + adapter.h:
#   - WintunCloseAdapter removes the adapter only when Adapter->DevInfo is set,
#     i.e. for handles returned by WintunCreateAdapter. WintunOpenAdapter
#     explicitly nulls DevInfo so open+close NEVER deletes.
#   - Stale adapters therefore need device-instance removal (DIF_REMOVE):
#     pnputil /remove-device on the adapter's PnPDeviceID, matched by exact
#     NetConnectionID AND the official enumerator prefix. adapter.h defines
#       WINTUN_ENUMERATOR = IsWindows7 ? L"ROOT\\Wintun" : L"SWD\\Wintun"
#     so modern Windows yields SWD\Wintun\<guid>, Windows 7 ROOT\Wintun\<n>;
#     both are accepted (case-insensitive), every other enumerator refused.
#   - There is no Remove-NetAdapter on this machine.
#
# Privilege-free harness self-test (watchdog, guard fixtures, fault injection):
#   powershell -NoProfile -ExecutionPolicy Bypass -File core\scripts\w3-admin-verify.ps1 -HarnessSelfTest

[CmdletBinding()]
param(
    [switch]$Elevated,          # internal: set by the self-elevation relaunch
    [switch]$HarnessSelfTest,   # privilege-free: watchdog/cleanup self-check
    [int]$HarnessTimeoutSec = 3,
    [switch]$DryRun,            # run the elevated body unprivileged, legs stubbed
    [string]$InjectFault = ''   # 'precondition' | 'hash' | 'child' (DryRun only)
)

$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent (Split-Path -Parent $PSScriptRoot)
$exe  = Join-Path $root 'core\target\x86_64-pc-windows-gnullvm\debug\shadowcore.exe'
$dll  = Join-Path $root '.tools\wintun\wintun.dll'
$out  = Join-Path $root 'core\artifacts\W3-001\admin'
New-Item -ItemType Directory -Force -Path $out | Out-Null

function Test-Admin {
    ([Security.Principal.WindowsPrincipal][Security.Principal.WindowsIdentity]::GetCurrent()).
        IsInRole([Security.Principal.WindowsBuiltInRole]::Administrator)
}

# Pure guard: is this PnPDeviceID a Wintun adapter on any supported Windows?
# Official api/adapter.h: WINTUN_ENUMERATOR = IsWindows7 ? "ROOT\Wintun"
# : "SWD\Wintun". Exact enumerator prefix, case-insensitive; nothing else.
# Ownership gate (R010-F01): a test-named adapter may only be removed when its
# PnPDeviceID is absent from the pre-run snapshot. A same-name device that
# predates this run is somebody else's and is left untouched.
function Test-OwnedAdapter {
    param(
        [Parameter(Mandatory)][string]$PnpId,
        [Parameter(Mandatory)][hashtable]$BeforeIds
    )
    return -not $BeforeIds.ContainsKey($PnpId)
}

function Test-WintunDeviceId {
    param([AllowEmptyString()][string]$Id)
    return $Id -match '^(?i)(SWD\\Wintun|ROOT\\Wintun)\\'
}

# Names of every network adapter. Get-NetAdapter is preferred; the CIM class
# is the fallback because some machines carry a trimmed NetAdapter module.
function Get-AdapterNames {
    if (Get-Command Get-NetAdapter -ErrorAction SilentlyContinue) {
        return @(Get-NetAdapter -ErrorAction SilentlyContinue | Select-Object -ExpandProperty Name)
    }
    return @(Get-CimInstance Win32_NetworkAdapter -ErrorAction SilentlyContinue |
        Where-Object { $_.NetConnectionID } | Select-Object -ExpandProperty NetConnectionID)
}

# Exact-name adapter lookup returning {Name, PnpId}. Matches by
# NetConnectionID (the wintun adapter name), never by wildcard.
function Get-NamedAdapter {
    param([Parameter(Mandatory)][string]$Name)
    if (Get-Command Get-NetAdapter -ErrorAction SilentlyContinue) {
        return @(Get-NetAdapter -ErrorAction SilentlyContinue |
            Where-Object { $_.Name -eq $Name } | ForEach-Object {
                [pscustomobject]@{ Name = $_.Name; PnpId = "$($_.PnPDeviceID)" }
            })
    }
    return @(Get-CimInstance Win32_NetworkAdapter -ErrorAction SilentlyContinue |
        Where-Object { $_.NetConnectionID -eq $Name } | ForEach-Object {
            [pscustomobject]@{ Name = $_.NetConnectionID; PnpId = "$($_.PNPDeviceID)" }
        })
}

# Launch a child with a hard deadline. On timeout the whole process tree dies
# (taskkill /T), the leg is marked timed-out, and callers continue to their
# cleanup - nothing ever waits forever.
function Invoke-Watched {
    param(
        [Parameter(Mandatory)][string]$Name,
        [Parameter(Mandatory)][string]$File,
        [string[]]$CmdArgs = @(),
        [int]$TimeoutSec = 120,
        [string]$WorkDir = $root,
        [string]$LogFile
    )
    $p = Start-Process -FilePath $File -ArgumentList $CmdArgs -WorkingDirectory $WorkDir `
        -PassThru -NoNewWindow -RedirectStandardOutput $LogFile `
        -RedirectStandardError "$LogFile.err"
    $deadline = (Get-Date).AddSeconds($TimeoutSec)
    while (-not $p.HasExited) {
        if ((Get-Date) -ge $deadline) {
            & taskkill.exe /PID $p.Id /T /F *> $null
            $p.WaitForExit()
            Write-Host "[$Name] TIMEOUT after ${TimeoutSec}s - process tree killed"
            return [pscustomobject]@{ Exit = -1; Timeout = $true; Pid = $p.Id }
        }
        Start-Sleep -Milliseconds 200
    }
    Write-Host "[$Name] exit $($p.ExitCode)"
    [pscustomobject]@{ Exit = $p.ExitCode; Timeout = $false; Pid = $p.Id }
}

# ---------------------------------------------------------------------------
# Privilege-free harness self-test. Proves: the watchdog bounds a stalled
# process tree, the Wintun-ID guard accepts only the two official
# enumerators, and every injected fault class returns nonzero WITH cleanup
# still executing (the try/catch/finally contract).
if ($HarnessSelfTest) {
    Write-Host '== W3 harness self-test (no elevation needed) =='
    $ok = $true

    # 1) Watchdog: two-level stalled tree must die inside the deadline.
    $stallLog = Join-Path $out 'selftest-stall.out'
    $r = Invoke-Watched -Name 'stall-tree' -File 'cmd.exe' `
        -CmdArgs @('/c', 'powershell -NoProfile -Command Start-Sleep 600') `
        -TimeoutSec $HarnessTimeoutSec -WorkDir $out -LogFile $stallLog
    if (-not $r.Timeout) { Write-Host 'FAIL: stalled child was not bounded'; $ok = $false }
    $orphan = Get-CimInstance Win32_Process -ErrorAction SilentlyContinue |
        Where-Object { $_.CommandLine -like '*Start-Sleep 600*' }
    if ($orphan) { Write-Host "FAIL: orphan survived the tree kill: $($orphan.ProcessId)"; $ok = $false }

    # 2) Guard fixtures: both official enumerators pass, everything else is
    #    refused (pure function, no devices needed).
    $guardCases = @(
        @{ Id = 'SWD\Wintun\{A1B2C3D4-0000-0000-0000-000000000000}'; Want = $true },
        @{ Id = 'swd\wintun\{A1B2C3D4-0000-0000-0000-000000000000}'; Want = $true },
        @{ Id = 'ROOT\Wintun\0000';                                  Want = $true },
        @{ Id = 'root\WINTUN\0007';                                  Want = $true },
        @{ Id = 'ROOT\NET\0000';                                     Want = $false },
        @{ Id = 'PCI\VEN_8086&DEV_153B\0000';                        Want = $false },
        @{ Id = 'SWD\WintunX\0000';                                  Want = $false },
        @{ Id = 'ROOT\WINTUNX\0000';                                 Want = $false },
        @{ Id = 'SWD\Generic\0000';                                  Want = $false },
        @{ Id = '';                                                  Want = $false }
    )
    foreach ($c in $guardCases) {
        $got = Test-WintunDeviceId $c.Id
        if ($got -ne $c.Want) {
            Write-Host "FAIL: guard($($c.Id)) = $got, want $($c.Want)"; $ok = $false
        }
    }

    # 2b) Ownership fixtures (R010-F01): a device whose PnPDeviceID was in the
    #     pre-run snapshot is refused even when its name matches; only devices
    #     this run created are removable. Pure function, no devices needed.
    $ownCases = @(
        @{ Before = @{ 'SWD\Wintun\{AAAA-0000}' = $true }; Id = 'SWD\Wintun\{AAAA-0000}'; Want = $false },
        @{ Before = @{ 'SWD\Wintun\{AAAA-0000}' = $true }; Id = 'SWD\Wintun\{BBBB-1111}'; Want = $true },
        @{ Before = @{};                                    Id = 'SWD\Wintun\{AAAA-0000}'; Want = $true },
        @{ Before = @{ 'ROOT\Wintun\0007' = $true };        Id = 'ROOT\Wintun\0007';       Want = $false }
    )
    foreach ($c in $ownCases) {
        $got = Test-OwnedAdapter -PnpId $c.Id -BeforeIds $c.Before
        if ($got -ne $c.Want) {
            Write-Host "FAIL: ownership($($c.Id)) = $got, want $($c.Want)"; $ok = $false
        }
    }

    # 3) Fault injection: every class of try-block failure must exit nonzero
    #    while the cleanup branch still runs. Each child gets its own log so
    #    the transcript shows cleanup executing after the failure.
    foreach ($fault in 'precondition', 'hash', 'child') {
        $flog = Join-Path $out "selftest-fault-$fault.log"
        & powershell.exe -NoProfile -ExecutionPolicy Bypass -File $PSCommandPath `
            -DryRun -InjectFault $fault *> $flog
        $code = $LASTEXITCODE
        $body = Get-Content $flog -Raw
        if ($code -eq 0) {
            Write-Host "FAIL: injected '$fault' returned exit 0 (fake PASS)"; $ok = $false
        }
        if ($body -notmatch '-- cleanup --') {
            Write-Host "FAIL: injected '$fault' skipped the cleanup branch"; $ok = $false
        }
    }

    # 4) Happy-path dry run: no fault must end PASS with cleanup still run.
    $hlog = Join-Path $out 'selftest-dryrun-clean.log'
    & powershell.exe -NoProfile -ExecutionPolicy Bypass -File $PSCommandPath -DryRun *> $hlog
    if ($LASTEXITCODE -ne 0) {
        Write-Host "FAIL: clean dry run returned $LASTEXITCODE"; $ok = $false
    }
    if ((Get-Content $hlog -Raw) -notmatch 'W3-ADMIN: PASS') {
        Write-Host 'FAIL: clean dry run did not print PASS'; $ok = $false
    }

    if ($ok) { Write-Host 'W3-HARNESS-SELFTEST: PASS'; exit 0 }
    Write-Host 'W3-HARNESS-SELFTEST: FAIL'; exit 1
}

# ---------------------------------------------------------------------------
if (-not (Test-Admin) -and -not $DryRun) {
    Write-Host 'W3 admin leg needs elevation; relaunching once via UAC...'
    $arg = "-NoProfile -ExecutionPolicy Bypass -File `"$PSCommandPath`" -Elevated"
    $p = Start-Process powershell -Verb RunAs -ArgumentList $arg -PassThru -WindowStyle Normal
    # The elevated child gets its own outer bound too: 20 minutes of silence
    # is treated as a hang and the tree is killed.
    $deadline = (Get-Date).AddMinutes(20)
    while (-not $p.HasExited) {
        if ((Get-Date) -gt $deadline) {
            & taskkill.exe /PID $p.Id /T /F *> $null
            Write-Host 'elevated run exceeded 20 minutes - process tree killed'
            exit 4
        }
        Start-Sleep -Seconds 2
    }
    Write-Host "elevated run exited $($p.ExitCode); transcript: $(Join-Path $out 'run.log')"
    exit $p.ExitCode
}

# ---------------- elevated body (also runs under -DryRun, legs stubbed) ------
$transcript = if ($DryRun) { "dryrun$(if ($InjectFault) { "-$InjectFault" }).log" } else { 'run.log' }
Start-Transcript -Path (Join-Path $out $transcript) -Force | Out-Null

$envBackup = $env:SHADOWCORE_WINTUN_DLL
$pathBackup = $env:PATH
$dllBesideExe = Join-Path (Split-Path $exe) 'wintun.dll'
$dllWasThere = Test-Path $dllBesideExe
$dllBackup = $null
$pnputil = Join-Path $env:SystemRoot 'System32\pnputil.exe'
$fail = 0
$primaryErr = $null
# Pre-run device identity snapshot (R010-F01): cleanup may only remove a
# test-named adapter whose PnPDeviceID was not already present. Empty until
# the snapshot is taken - and if it never is, cleanup refuses removal.
$beforeIds = @{ ShadowCore = @{}; ShadowCore7 = @{} }
$beforeTaken = $false

try {
    Write-Host "== W3-001 admin verification$(if ($DryRun) { ' [DRY RUN]' }) =="
    Write-Host "whoami: $(whoami)"
    Write-Host "time  : $(Get-Date -Format o)"

    if ($InjectFault -eq 'precondition') { $exe = Join-Path $root 'core\no-such-exe.exe' }
    if (-not (Test-Path $exe)) { throw "build shadowcore first (cargo build in core\)" }
    if (-not (Test-Path $dll)) { throw "wintun.dll missing at $dll" }
    if (-not (Test-Path $pnputil)) { throw "pnputil missing - cleanup path cannot run" }

    # The DLL is loaded only after its hash matches the provenance record.
    $expected = 'E5DA8447DC2C320EDC0FC52FA01885C103DE8C118481F683643CACC3220DAFCE'
    if ($InjectFault -eq 'hash') { $expected = '0000000000000000000000000000000000000000000000000000000000000000' }
    $hash = (Get-FileHash $dll -Algorithm SHA256).Hash
    Write-Host "dll     : $dll"
    Write-Host "sha256  : $hash"
    if ($hash -ne $expected) { throw 'wintun.dll hash mismatch - refusing an unverified DLL' }

    $before = @(Get-AdapterNames)
    Write-Host "adapters before: $($before -join ', ')"

    # Identity snapshot of the two test-named adapters BEFORE any leg runs.
    # Cleanup removes only PnPDeviceIDs absent here - a pre-existing adapter
    # with the same name is never deleted (R010-F01).
    foreach ($n in 'ShadowCore', 'ShadowCore7') {
        foreach ($a in (Get-NamedAdapter -Name $n)) {
            $beforeIds[$n][$a.PnpId] = $true
            Write-Host "pre-existing ${n}: $($a.PnpId)"
        }
    }
    $beforeTaken = $true

    # Leg 1: beside-the-exe deployment shape (default load path). A
    # pre-existing different DLL is backed up first and restored in finally -
    # an unknown original is never silently overwritten.
    Write-Host "`n-- leg 1: -tun-selftest with wintun.dll beside the exe --"
    if ($dllWasThere) {
        $existingHash = (Get-FileHash $dllBesideExe -Algorithm SHA256).Hash
        if ($existingHash -ne $expected) {
            $dllBackup = "$dllBesideExe.prew3-backup"
            Copy-Item $dllBesideExe $dllBackup -Force
            Write-Host "pre-existing beside-exe DLL backed up ($existingHash)"
        }
    }
    Copy-Item $dll $dllBesideExe -Force
    Remove-Item Env:\SHADOWCORE_WINTUN_DLL -ErrorAction SilentlyContinue
    if ($DryRun) {
        Write-Host '[dry-run] leg1 stubbed'
        $r1 = [pscustomobject]@{ Exit = 0; Timeout = $false; Pid = 0 }
    } else {
        $r1 = Invoke-Watched -Name 'tun-selftest' -File $exe -CmdArgs @('-tun-selftest') `
            -TimeoutSec 180 -WorkDir $root -LogFile (Join-Path $out 'leg1-selftest.out')
    }
    if ($r1.Timeout -or $r1.Exit -ne 0) { $fail++; Write-Host "leg1 FAIL (timeout=$($r1.Timeout) exit=$($r1.Exit))" }

    # Leg 2: SHADOWCORE_WINTUN_DLL override + bidirectional ignored test.
    Write-Host "`n-- leg 2: bidirectional round-trip via cargo test --"
    . (Join-Path $root 'core\scripts\windows-env.ps1')
    $env:SHADOWCORE_WINTUN_DLL = $dll
    $cargo = Join-Path $root '.tools\cargo\bin\cargo.exe'
    if ($DryRun) {
        if ($InjectFault -eq 'child') { throw 'injected child-start failure' }
        Write-Host '[dry-run] leg2 stubbed'
        $r2 = [pscustomobject]@{ Exit = 0; Timeout = $false; Pid = 0 }
    } else {
        $r2 = Invoke-Watched -Name 'wintun-roundtrip' -File $cargo `
            -CmdArgs @('test', '--quiet', '--', '--ignored',
                       'a_real_wintun_adapter_round_trips_traffic', '--nocapture') `
            -TimeoutSec 600 -WorkDir (Join-Path $root 'core') `
            -LogFile (Join-Path $out 'leg2-roundtrip.out')
    }
    if ($r2.Timeout -or $r2.Exit -ne 0) { $fail++; Write-Host "leg2 FAIL (timeout=$($r2.Timeout) exit=$($r2.Exit))" }
}
catch {
    # The primary failure is recorded here; finally can only add cleanup
    # failures, never overwrite this into a pass.
    $primaryErr = $_
    $fail++
    Write-Host "PRIMARY FAILURE: $($_.Exception.Message)"
    Write-Host "at: $($_.InvocationInfo.PositionMessage)"
}
finally {
    # ---- cleanup always runs, bounded like the legs ------------------------
    Write-Host "`n-- cleanup --"
    try {
        # 1) Remove only the two test-named adapters. wintun 0.14.1 cannot
        #    delete an opened adapter (open() nulls DevInfo, close() removes
        #    only when DevInfo is set), so stale adapters go through the
        #    device instance: exact NetConnectionID match AND the official
        #    enumerator guard (SWD\Wintun modern, ROOT\Wintun Win7) before
        #    pnputil /remove-device - never a wildcard, never another class.
        if (-not (Test-Path $pnputil)) {
            Write-Host 'cleanup skipped: pnputil.exe missing'
        } else {
            foreach ($n in 'ShadowCore', 'ShadowCore7') {
                $targets = @(Get-NamedAdapter -Name $n)
                if (-not $targets) { Write-Host "cleanup-${n}: nothing to remove" }
                foreach ($a in $targets) {
                    Write-Host "cleanup-${n}: candidate $($a.PnpId)"
                    if (-not $beforeTaken) {
                        Write-Host "cleanup-${n}: no pre-run snapshot - refusing to touch $($a.PnpId)"
                        continue
                    }
                    if (-not (Test-OwnedAdapter -PnpId "$($a.PnpId)" -BeforeIds $beforeIds[$n])) {
                        Write-Host "cleanup-${n}: $($a.PnpId) predates this run - leaving it alone"
                        continue
                    }
                    if (-not (Test-WintunDeviceId "$($a.PnpId)")) {
                        Write-Host "cleanup-${n}: '$($a.PnpId)' is not a Wintun device - refusing"
                        $fail++
                        continue
                    }
                    $rc = Invoke-Watched -Name "remove-$n" -File $pnputil `
                        -CmdArgs @('/remove-device', "`"$($a.PnpId)`"") `
                        -TimeoutSec 60 -WorkDir $root -LogFile (Join-Path $out "cleanup-$n.log")
                    if ($rc.Timeout -or $rc.Exit -ne 0) {
                        Write-Host "cleanup-${n}: pnputil failed (timeout=$($rc.Timeout) exit=$($rc.Exit))"
                        $fail++
                    } else {
                        Write-Host "cleanup-${n}: removed $($a.PnpId)"
                    }
                }
            }
        }

        # 2) Beside-exe DLL: restore a backed-up original byte-for-byte, or
        #    delete the copy only when this run placed it.
        if ($dllBackup -and (Test-Path $dllBackup)) {
            Copy-Item $dllBackup $dllBesideExe -Force
            Remove-Item $dllBackup -Force
            Write-Host 'restored the pre-existing beside-exe DLL'
        } elseif (-not $dllWasThere -and (Test-Path $dllBesideExe)) {
            Remove-Item $dllBesideExe -Force
            Write-Host 'removed the DLL copy placed beside the exe'
        }

        # 3) Restore the env vars this run touched (windows-env.ps1 may have
        #    rewritten PATH for the cargo leg).
        if ($null -eq $envBackup) {
            Remove-Item Env:\SHADOWCORE_WINTUN_DLL -ErrorAction SilentlyContinue
        } else {
            $env:SHADOWCORE_WINTUN_DLL = $envBackup
        }
        $env:PATH = $pathBackup

        # 4) Adapter diff after cleanup: the test names must be gone.
        $after = @(Get-AdapterNames)
        Write-Host "adapters after : $($after -join ', ')"
        $leftover = @('ShadowCore', 'ShadowCore7') | Where-Object { $after -contains $_ }
        if ($leftover) {
            Write-Host "LEFTOVER ADAPTERS: $($leftover -join ', ')"
            $fail++
        } else {
            Write-Host 'cleanup verified: no ShadowCore adapters remain'
        }
    }
    catch {
        $fail++
        Write-Host "CLEANUP FAILURE: $($_.Exception.Message)"
    }

    # The exit code combines primary-leg failure and cleanup failure. An
    # exception in try is already counted via $primaryErr -> $fail++.
    Write-Host "`nW3-ADMIN: $(if ($fail) { "FAIL - $fail check(s)" } else { 'PASS' })$(if ($DryRun) { ' [DRY RUN]' })"
    Stop-Transcript | Out-Null
    exit $fail
}
