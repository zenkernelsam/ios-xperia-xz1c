# Single-open lilac CDC capture: never close the port (the VERMEER debug
# driver permanently fails after a disconnect/bus reset). Poll until the
# device appears, send one replay, then append every chunk until the phone
# resets or the deadline. Skips COM1..COM9 (COM3 is the bench 9008 port).
# usage: powershell -ExecutionPolicy Bypass -File research/read_com_once.ps1 -Seconds 1200 -Out C:\path\log.txt
param(
    [int]$Seconds = 1200,
    [string]$Out = "C:\Users\Cisco He\AppData\Local\Temp\com-once.log"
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
                $q.ReadTimeout = 200
                $q.DtrEnable = $true
                $q.Open()
                $p = $q
                [IO.File]::AppendAllText($Out, "`r`n### opened $name (single-open)`r`n")
                try { $p.Write("replay`n") } catch {}
                break
            } catch {
                if ($q) { try { $q.Dispose() } catch {} }
            }
        }
        if ($p -eq $null) { Start-Sleep -Milliseconds 400; continue }
    }
    try {
        $n = $p.BytesToRead
        if ($n -gt 0) {
            $b = [byte[]]::new($n)
            $r = $p.Read($b, 0, $n)
            if ($r -gt 0) {
                [IO.File]::AppendAllText($Out, [Text.Encoding]::ASCII.GetString($b, 0, $r))
            }
        } else {
            Start-Sleep -Milliseconds 20
        }
    } catch {
        [IO.File]::AppendAllText($Out, "`r`n### read error (keeping port)`r`n")
        Start-Sleep -Milliseconds 200
    }
}
if ($p) { try { $p.Close() } catch {} }
Write-Output "once capture done"
