# Append-as-you-read lilac CDC console capture.
# Writes every chunk to disk immediately so a USB re-enumeration cannot lose
# the log. Skips COM1..COM9 (COM3 is the bench 9008 QDLoader port).
# usage: powershell -ExecutionPolicy Bypass -File research/read_com_live.ps1 -Seconds 1800 -Out C:\path\log.txt
param(
    [int]$Seconds = 1800,
    [string]$Out = "C:\Users\Cisco He\AppData\Local\Temp\com-live.log"
)
$sw = [Diagnostics.Stopwatch]::StartNew()
$p = $null
[IO.File]::WriteAllText($Out, "### start $(Get-Date -Format o)`r`n")
while ($sw.Elapsed.TotalSeconds -lt $Seconds) {
    if ($p -eq $null) {
        $ports = @([IO.Ports.SerialPort]::GetPortNames())
        foreach ($name in $ports) {
            if ($name -notmatch '^COM(\d+)$') { continue }
            if ([int]$Matches[1] -lt 10) { continue }
            try {
                $q = New-Object IO.Ports.SerialPort $name,115200,None,8,one
                $q.ReadBufferSize = 1048576
                $q.ReadTimeout = 300
                $q.DtrEnable = $true
                $q.Open()
                $p = $q
                [IO.File]::AppendAllText($Out, "`r`n### attached $name`r`n")
                try { $p.Write("replay`n") } catch {}
                break
            } catch {
                if ($q) { try { $q.Dispose() } catch {} }
            }
        }
        if ($p -eq $null) { Start-Sleep -Milliseconds 500; continue }
    }
    try {
        $n = $p.BytesToRead
        if ($n -gt 0) {
            $buf = [byte[]]::new($n)
            $r = $p.Read($buf, 0, $n)
            if ($r -gt 0) {
                [IO.File]::AppendAllText($Out, [Text.Encoding]::ASCII.GetString($buf, 0, $r))
            }
        } else {
            Start-Sleep -Milliseconds 30
        }
    } catch {
        [IO.File]::AppendAllText($Out, "`r`n### port lost`r`n")
        try { $p.Close() } catch {}
        $p = $null
        Start-Sleep -Milliseconds 500
    }
}
if ($p) { try { $p.Close() } catch {} }
Write-Output "capture done"
