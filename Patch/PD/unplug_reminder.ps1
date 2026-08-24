# unplug_reminder.ps1 - auto reminder to unplug/replug charger
# usage: powershell -ExecutionPolicy Bypass -File unplug_reminder.ps1
# loops N rounds, each round: popup "unplug" -> wait GapSeconds -> popup "plug"
# timestamps logged to _reminder_log.csv, cross-reference with v6 capture
# NO admin needed (does not touch EC), popups appear on your desktop
param(
    [int]$Rounds = 5,
    [int]$GapSeconds = 75
)

$log = Join-Path $PSScriptRoot '_reminder_log.csv'
if (-not (Test-Path $log)) {
    "round,action,time" | Out-File $log -Encoding utf8
}

Add-Type -AssemblyName System.Windows.Forms
Add-Type -AssemblyName System.Drawing

function Beep-Triple {
    1..3 | ForEach-Object { [Console]::Beep(900, 180); Start-Sleep -Milliseconds 220 }
}

function Remind($title, $text) {
    Beep-Triple
    [System.Windows.Forms.MessageBox]::Show(
        $text, $title,
        [System.Windows.Forms.MessageBoxButtons]::OK,
        [System.Windows.Forms.MessageBoxIcon]::Information) | Out-Null
}

Write-Host "=== reminder started $(Get-Date -Format 'HH:mm:ss') ==="
Write-Host "rounds=$Rounds  gap=${GapSeconds}s"

for ($i = 1; $i -le $Rounds; $i++) {
    Write-Host ""
    Write-Host "----- round $i / $Rounds -----"

    Remind "Round $i - step 1/2" "PLEASE UNPLUG the charger now`n`nClick OK when done. Script waits ${GapSeconds}s then tells you to replug."
    "$i,unplug,$(Get-Date -Format 'HH:mm:ss')" | Out-File $log -Append -Encoding utf8
    Write-Host "unplugged @ $(Get-Date -Format 'HH:mm:ss') - waiting..."

    for ($s = $GapSeconds; $s -gt 0; $s--) {
        if ($s % 15 -eq 0) { [Console]::Beep(600, 100) }
        Start-Sleep 1
    }

    Remind "Round $i - step 2/2" "PLEASE REPLUG the charger now!`n`nClick OK when done."
    "$i,plug,$(Get-Date -Format 'HH:mm:ss')" | Out-File $log -Append -Encoding utf8
    Write-Host "replugged @ $(Get-Date -Format 'HH:mm:ss')"

    if ($i -lt $Rounds) {
        Write-Host "round done, resting 30s..."
        Start-Sleep 30
    }
}

Write-Host ""
Write-Host "=== all $Rounds rounds done @ $(Get-Date -Format 'HH:mm:ss') ==="
Write-Host "timestamps: $log"
