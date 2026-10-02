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
    [string]$InjectFault = '',  # 'precondition' | 'hash' | 'child' (DryRun only)
    # 'Name=PnpId;Name=PnpId' - injected adapter list for DryRun preflight
    # fixtures; keeps the privilege-free path free of real device queries.
    [string]$FixtureAdapters = ''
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

# The elevated run owns a visible console; an accidental click puts it into
# select/mark mode ("选择" in the title) and every console write then blocks
# forever - that is what wedged the first real run mid-leg. Turn QuickEdit
# off so a stray click cannot freeze the verification.
function Disable-QuickEdit {
    if (-not ([System.Management.Automation.PSTypeName]'W3.Console').Type) {
        Add-Type -Namespace W3 -Name Console -MemberDefinition @'
[DllImport("kernel32.dll")] public static extern System.IntPtr GetStdHandle(int nStdHandle);
[DllImport("kernel32.dll")] public static extern bool GetConsoleMode(System.IntPtr h, out uint mode);
[DllImport("kernel32.dll")] public static extern bool SetConsoleMode(System.IntPtr h, uint mode);
'@
    }
    $h = [W3.Console]::GetStdHandle(-10) # STD_INPUT_HANDLE
    $mode = 0
    if ([W3.Console]::GetConsoleMode($h, [ref]$mode)) {
        # clear ENABLE_QUICK_EDIT_MODE (0x40) and set ENABLE_EXTENDED_FLAGS (0x80)
        [W3.Console]::SetConsoleMode($h, ($mode -band -bnot 0x40) -bor 0x80) | Out-Null
    }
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
    # Spawn via ProcessStartInfo, not Start-Process: the object returned by
    # -PassThru holds no OS handle when stdio is redirected, so its ExitCode
    # reads $null forever on PS5.1 (reproduced: `cmd /c exit 7` -> null).
    # A .NET Process owns the handle and yields the real code after
    # WaitForExit. Output is pumped line-wise through ObjectEvent handlers so
    # the child's stderr volume (cargo warnings) cannot fill the pipe buffer
    # and deadlock the leg.
    $psi = [Diagnostics.ProcessStartInfo]::new()
    $psi.FileName = $File
    $psi.Arguments = (($CmdArgs | ForEach-Object {
        if ($_ -match '[\s"]') { '"' + ($_ -replace '"', '\"') + '"' } else { $_ }
    }) -join ' ')
    $psi.WorkingDirectory = $WorkDir
    $psi.UseShellExecute = $false
    $psi.RedirectStandardOutput = $true
    $psi.RedirectStandardError = $true
    $psi.CreateNoWindow = $true
    $outW = [IO.StreamWriter]::new($LogFile, $false)
    $errW = [IO.StreamWriter]::new("$LogFile.err", $false)
    $onLine = {
        if ($null -ne $EventArgs.Data) {
            $Event.MessageData.WriteLine($EventArgs.Data)
            $Event.MessageData.Flush()
        }
    }
    $p = [Diagnostics.Process]::Start($psi)
    $subOut = Register-ObjectEvent -InputObject $p -EventName OutputDataReceived `
        -MessageData $outW -Action $onLine
    $subErr = Register-ObjectEvent -InputObject $p -EventName ErrorDataReceived `
        -MessageData $errW -Action $onLine
    $p.BeginOutputReadLine()
    $p.BeginErrorReadLine()
    $deadline = (Get-Date).AddSeconds($TimeoutSec)
    $timedOut = $false
    while (-not $p.WaitForExit(200)) {
        if ((Get-Date) -ge $deadline) {
            & taskkill.exe /PID $p.Id /T /F *> $null
            $timedOut = $true
            break
        }
    }
    # Parameterless WaitForExit also drains the async line pump; without it the
    # tail of the child's output could be lost.
    $p.WaitForExit()
    $code = $null
    try { $code = $p.ExitCode } catch { $code = $null }
    foreach ($s in @($subOut, $subErr)) {
        Unregister-Event -SubscriptionId $s.Id -ErrorAction SilentlyContinue
        Remove-Job -Job $s -Force -ErrorAction SilentlyContinue
    }
    $outW.Close()
    $errW.Close()
    if ($timedOut) {
        Write-Host "[$Name] TIMEOUT after ${TimeoutSec}s - process tree killed"
        return [pscustomobject]@{ Exit = -1; Timeout = $true; Pid = $p.Id }
    }
    Write-Host "[$Name] exit $code"
    [pscustomobject]@{ Exit = $code; Timeout = $false; Pid = $p.Id }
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

    # 2c) Preflight fixtures (R011-F01): any pre-existing adapter carrying a
    #     test name - Wintun or not - must block the run BEFORE legs, DLL
    #     copy, or windows-env. Fixtures feed the DryRun path so no real
    #     devices are queried.
    $blockCases = @(
        @{ Label = 'pre-existing ShadowCore (wintun)';  Fx = 'ShadowCore=SWD\Wintun\{AAAA-0000}' },
        @{ Label = 'pre-existing ShadowCore7 (wintun)'; Fx = 'ShadowCore7=SWD\Wintun\{BBBB-1111}' },
        @{ Label = 'same-name non-wintun';              Fx = 'ShadowCore=ROOT\NET\0009' },
        @{ Label = 'both names pre-existing';           Fx = 'ShadowCore=ROOT\Wintun\0007;ShadowCore7=SWD\Wintun\{CCCC-2222}' }
    )
    foreach ($c in $blockCases) {
        $blog = Join-Path $out ('selftest-block-{0}.log' -f ($blockCases.IndexOf($c)))
        & powershell.exe -NoProfile -ExecutionPolicy Bypass -File $PSCommandPath `
            -DryRun -FixtureAdapters $c.Fx *> $blog
        $code = $LASTEXITCODE
        $body = Get-Content $blog -Raw
        if ($code -eq 0) {
            Write-Host "FAIL: $($c.Label) was not blocked (exit 0)"; $ok = $false
        }
        if ($body -notmatch 'BLOCKED') {
            Write-Host "FAIL: $($c.Label) produced no BLOCKED line"; $ok = $false
        }
        if ($body -notmatch 'mutation journal: copy=0 remove=0 env=0 pnp=0 leg=0 devicequery=0') {
            Write-Host "FAIL: $($c.Label) mutated before blocking"; $ok = $false
        }
    }

    # 3) Fault injection: every class of try-block failure must exit nonzero
    #    while the cleanup branch still runs, and a DryRun must leave a
    #    zeroed mutation journal even when it fails (R011-F02). Each child
    #    gets its own log so the transcript shows cleanup executing after
    #    the failure.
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
        if ($body -notmatch 'mutation journal: copy=0 remove=0 env=0 pnp=0 leg=0 devicequery=0') {
            Write-Host "FAIL: injected '$fault' performed a real mutation"; $ok = $false
        }
    }

    # 4) Happy-path dry run: no fault must end PASS with cleanup still run
    #    and a fully zeroed mutation journal.
    $hlog = Join-Path $out 'selftest-dryrun-clean.log'
    & powershell.exe -NoProfile -ExecutionPolicy Bypass -File $PSCommandPath -DryRun *> $hlog
    if ($LASTEXITCODE -ne 0) {
        Write-Host "FAIL: clean dry run returned $LASTEXITCODE"; $ok = $false
    }
    $hbody = Get-Content $hlog -Raw
    if ($hbody -notmatch 'W3-ADMIN: PASS') {
        Write-Host 'FAIL: clean dry run did not print PASS'; $ok = $false
    }
    if ($hbody -notmatch 'mutation journal: copy=0 remove=0 env=0 pnp=0 leg=0 devicequery=0') {
        Write-Host 'FAIL: clean dry run performed a real mutation'; $ok = $false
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
    # is treated as a hang and the tree is killed. Bounded WaitForExit, same
    # reason as Invoke-Watched: HasExited wedges under PS5.1.
    $deadline = (Get-Date).AddMinutes(20)
    while (-not $p.WaitForExit(2000)) {
        if ((Get-Date) -gt $deadline) {
            & taskkill.exe /PID $p.Id /T /F *> $null
            Write-Host 'elevated run exceeded 20 minutes - process tree killed'
            exit 4
        }
    }
    Write-Host "elevated run exited $($p.ExitCode); transcripts under $(Join-Path $out 'run-*.log')"
    exit $p.ExitCode
}

# ---------------- elevated body (also runs under -DryRun, legs stubbed) ------
# Per-run transcript name: a wedged earlier run can still hold run.log open,
# and keeping each attempt's log preserves the evidence trail.
$stamp = Get-Date -Format 'yyyyMMdd-HHmmss'
$transcript = if ($DryRun) { "dryrun$(if ($InjectFault) { "-$InjectFault" }).log" } else { "run-$stamp.log" }
if ($Elevated) { Disable-QuickEdit }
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

# Mutation journal (R011-F02): every file/env/device/process side effect is
# counted here. A -DryRun must finish with every counter at zero - the PASS
# line prints the journal so the harness can assert no call slipped through.
$Mut = [ordered]@{ Copy = 0; Remove = 0; Env = 0; Pnp = 0; Leg = 0; DeviceQuery = 0 }

# Test-named adapters (ShadowCore/ShadowCore7), whatever the enumerator.
# -DryRun answers from -FixtureAdapters so the privilege-free plan path
# performs zero real device queries; the elevated path queries the machine.
function Get-TestNamedAdapters {
    if ($DryRun) {
        $list = @()
        foreach ($pair in ($FixtureAdapters -split ';')) {
            if ($pair -match '^\s*([^=]+)=(.*\S)\s*$') {
                $list += [pscustomobject]@{ Name = $Matches[1].Trim(); PnpId = $Matches[2].Trim() }
            }
        }
        return $list
    }
    $list = @()
    foreach ($n in 'ShadowCore', 'ShadowCore7') {
        $Mut.DeviceQuery++
        $list += @(Get-NamedAdapter -Name $n)
    }
    return $list
}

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

    # R011-F01 fail-closed preflight: BEFORE the DLL copy, before any leg,
    # before windows-env - the two test names are queried exactly and ANY
    # pre-existing adapter (Wintun or not) aborts the run. Nothing under the
    # machine's control is touched first, so a foreign same-named adapter can
    # never be opened, reconfigured, or have its traffic redirected. In
    # -DryRun the answer comes from -FixtureAdapters: zero device queries.
    $found = @(Get-TestNamedAdapters)
    if ($found.Count -gt 0) {
        foreach ($a in $found) {
            Write-Host "BLOCKED: pre-existing adapter '$($a.Name)' ($($a.PnpId)) - refusing to touch DLL/env/devices"
        }
        throw "$($found.Count) test-named adapter(s) already exist - remove them before running this verification"
    }
    Write-Host 'preflight: no ShadowCore/ShadowCore7 adapter exists - legs may proceed'

    if ($DryRun) {
        # Pure plan (R011-F02): no Copy-Item, no env mutation, no
        # windows-env dot-source, no pnputil, no device queries, no child
        # processes. The only reads were in-project file hash/existence
        # checks above; the journal printed in finally proves zero mutations.
        Write-Host "`n[dry-run] plan only - no file/env/device/process side effects:"
        Write-Host '  leg1   : copy verified wintun.dll beside the exe; run -tun-selftest'
        Write-Host '  leg2   : windows-env + SHADOWCORE_WINTUN_DLL; cargo test round-trip + route plan'
        Write-Host '  cleanup: pnputil-remove only PnP IDs this run created; restore DLL/env'
        if ($InjectFault -eq 'child') { throw 'injected child-start failure' }
    } else {
        $Mut.DeviceQuery++
        $before = @(Get-AdapterNames)
        Write-Host "adapters before: $($before -join ', ')"

        # Identity snapshot of the two test-named adapters BEFORE any leg
        # runs. Cleanup removes only PnPDeviceIDs absent here - a
        # pre-existing adapter with the same name is never deleted
        # (R010-F01). The preflight above already proved there are none, so
        # this snapshot records the empty baseline.
        foreach ($n in 'ShadowCore', 'ShadowCore7') {
            $Mut.DeviceQuery++
            foreach ($a in (Get-NamedAdapter -Name $n)) {
                $beforeIds[$n][$a.PnpId] = $true
                Write-Host "pre-existing ${n}: $($a.PnpId)"
            }
        }
        $beforeTaken = $true

        # Leg 1: beside-the-exe deployment shape (default load path). A
        # pre-existing different DLL is backed up first and restored in
        # finally - an unknown original is never silently overwritten.
        Write-Host "`n-- leg 1: -tun-selftest with wintun.dll beside the exe --"
        if ($dllWasThere) {
            $existingHash = (Get-FileHash $dllBesideExe -Algorithm SHA256).Hash
            if ($existingHash -ne $expected) {
                $dllBackup = "$dllBesideExe.prew3-backup"
                $Mut.Copy++
                Copy-Item $dllBesideExe $dllBackup -Force
                Write-Host "pre-existing beside-exe DLL backed up ($existingHash)"
            }
        }
        $Mut.Copy++
        Copy-Item $dll $dllBesideExe -Force
        $Mut.Env++
        Remove-Item Env:\SHADOWCORE_WINTUN_DLL -ErrorAction SilentlyContinue
        $Mut.Leg++
        $r1 = Invoke-Watched -Name 'tun-selftest' -File $exe -CmdArgs @('-tun-selftest') `
            -TimeoutSec 180 -WorkDir $root -LogFile (Join-Path $out 'leg1-selftest.out')
        if ($r1.Timeout -or $r1.Exit -ne 0) { $fail++; Write-Host "leg1 FAIL (timeout=$($r1.Timeout) exit=$($r1.Exit))" }

        # Leg 2: SHADOWCORE_WINTUN_DLL override + the bidirectional and
        # route-plan ignored tests (the 'a_real_wintun_adapter' prefix covers
        # both; they create distinct adapters).
        Write-Host "`n-- leg 2: bidirectional + route-plan legs via cargo test --"
        . (Join-Path $root 'core\scripts\windows-env.ps1')
        $Mut.Env++
        $env:SHADOWCORE_WINTUN_DLL = $dll
        $cargo = Join-Path $root '.tools\cargo\bin\cargo.exe'
        $Mut.Leg++
        $r2 = Invoke-Watched -Name 'wintun-roundtrip' -File $cargo `
            -CmdArgs @('test', '--quiet', '--', '--ignored',
                       'a_real_wintun_adapter', '--nocapture') `
            -TimeoutSec 600 -WorkDir (Join-Path $root 'core') `
            -LogFile (Join-Path $out 'leg2-roundtrip.out')
        if ($r2.Timeout -or $r2.Exit -ne 0) { $fail++; Write-Host "leg2 FAIL (timeout=$($r2.Timeout) exit=$($r2.Exit))" }
    }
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
    if ($DryRun) {
        # R011-F02: the plan path performed zero mutations, so cleanup is a
        # statement, not an action - no adapter queries, no pnputil, no file
        # or env ops. The journal line below proves it.
        Write-Host '[dry-run] cleanup is plan-only: nothing was copied, set, or removed'
    } else {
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
                $Mut.DeviceQuery++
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
                    $Mut.Pnp++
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
            $Mut.Copy++; $Mut.Remove++
            Copy-Item $dllBackup $dllBesideExe -Force
            Remove-Item $dllBackup -Force
            Write-Host 'restored the pre-existing beside-exe DLL'
        } elseif (-not $dllWasThere -and (Test-Path $dllBesideExe)) {
            $Mut.Remove++
            Remove-Item $dllBesideExe -Force
            Write-Host 'removed the DLL copy placed beside the exe'
        }

        # 3) Restore the env vars this run touched (windows-env.ps1 may have
        #    rewritten PATH for the cargo leg).
        $Mut.Env++
        if ($null -eq $envBackup) {
            Remove-Item Env:\SHADOWCORE_WINTUN_DLL -ErrorAction SilentlyContinue
        } else {
            $env:SHADOWCORE_WINTUN_DLL = $envBackup
        }
        $env:PATH = $pathBackup

        # 4) Adapter diff after cleanup: the test names must be gone.
        $Mut.DeviceQuery++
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
    }

    # R011-F02 journal: in -DryRun every counter must be zero - the plan path
    # makes no file/env/device/process calls at all. In an elevated run the
    # counts describe exactly what this run touched.
    Write-Host ("mutation journal: copy={0} remove={1} env={2} pnp={3} leg={4} devicequery={5}" -f
        $Mut.Copy, $Mut.Remove, $Mut.Env, $Mut.Pnp, $Mut.Leg, $Mut.DeviceQuery)

    # The exit code combines primary-leg failure and cleanup failure. An
    # exception in try is already counted via $primaryErr -> $fail++.
    Write-Host "`nW3-ADMIN: $(if ($fail) { "FAIL - $fail check(s)" } else { 'PASS' })$(if ($DryRun) { ' [DRY RUN]' })"
    Stop-Transcript | Out-Null
    exit $fail
}
