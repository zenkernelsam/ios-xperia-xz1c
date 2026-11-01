# Read the lilac CDC console on WHICHEVER COM port it re-enumerates to.
# On attach, sends "replay" (read-only firmware command) to dump the ring backlog.
# usage: powershell -ExecutionPolicy Bypass -File research/read_com_auto.ps1 -Seconds 200 -Out <log>
param(
    [int]$Seconds = 200,
    [string]$Out = "C:\Users\Cisco He\AppData\Local\Temp\com-auto.log"
)
$sb = New-Object Text.StringBuilder
$sw = [Diagnostics.Stopwatch]::StartNew()
$p = $null
$attaches = 0
$lastPort = ""
while ($sw.Elapsed.TotalSeconds -lt $Seconds) {
    if ($p -eq $null) {
        $ports = @([System.IO.Ports.SerialPort]::GetPortNames())
        if ($ports.Count -eq 0) { Start-Sleep -Milliseconds 800; continue }
        # prefer the last known port, then any COM >= 10 (avoid COM1 system port)
        $order = @()
        if ($lastPort -and ($ports -contains $lastPort)) { $order += $lastPort }
        foreach ($x in $ports) { if ($x -ne $lastPort -and $x -match '^COM(\d+)$' -and [int]$Matches[1] -ge 10) { $order += $x } }
        # Only lilac CDC consoles (COM>=10). Never COM1..COM9: COM3 is a 9008
        # QDLoader channel on this bench and must not be opened or written.
        foreach ($name in $order) {
            if ($name -match '^COM([1-9])$') { continue }
            try {
                $q = New-Object System.IO.Ports.SerialPort $name,115200,None,8,one
                $q.ReadBufferSize = 1048576
                $q.DtrEnable = $true
                $q.Open()
                $p = $q
                $lastPort = $name
                $attaches++
                [void]$sb.Append("`r`n### attached $name`r`n")
                try { $p.Write("replay`n") } catch {}
                break
            } catch {
                if ($q) { try { $q.Dispose() } catch {} }
            }
            Start-Sleep -Milliseconds 200
        }
        if ($p -eq $null) { Start-Sleep -Milliseconds 800; continue }
    }
    try {
        $s = $p.ReadExisting()
        if ($s) { [void]$sb.Append($s) }
        Start-Sleep -Milliseconds 30
    } catch {
        [void]$sb.Append("`r`n### port lost`r`n")
        try { $p.Close() } catch {}
        $p = $null
        Start-Sleep -Milliseconds 500
    }
}
if ($p) { try { $p.Close() } catch {} }
$sb.ToString() | Out-File -Encoding utf8 $Out
Write-Output ("bytes=" + $sb.Length + " attaches=" + $attaches)
