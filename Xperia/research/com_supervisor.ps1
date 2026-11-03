# Restartable lilac CDC capture: each child reads 25 s, appends every chunk,
# then the parent force-kills it and starts a new one (a removed USB CDC can
# hang Read indefinitely). Skips COM1..COM9; never opens COM3 (9008).
# usage: powershell -ExecutionPolicy Bypass -File research/com_supervisor.ps1 -Minutes 60 -Out C:\path\log.txt
param(
    [int]$Minutes = 60,
    [string]$Out = "C:\Users\Cisco He\AppData\Local\Temp\com-super.log"
)
$end = (Get-Date).AddMinutes($Minutes)
[IO.File]::WriteAllText($Out, "### supervisor start $(Get-Date -Format o)`r`n")
while ((Get-Date) -lt $end) {
    $job = Start-Job -ScriptBlock {
        param($Out)
        $sw = [Diagnostics.Stopwatch]::StartNew()
        $p = $null
        while ($sw.Elapsed.TotalSeconds -lt 25) {
            if ($p -eq $null) {
                $ports = @([IO.Ports.SerialPort]::GetPortNames())
                foreach ($name in $ports) {
                    if ($name -notmatch '^COM(\d+)$') { continue }
                    if ([int]$Matches[1] -lt 10) { continue }
                    try {
                        $q = New-Object IO.Ports.SerialPort $name,115200,None,8,one
                        $q.ReadTimeout = 200
                        $q.DtrEnable = $true
                        $q.Open()
                        $p = $q
                        [IO.File]::AppendAllText($Out, "`r`n### attach $name`r`n")
                        try { $p.Write("replay`n") } catch {}
                        if (Test-Path "$Out.swipe") {
                            try {
                                $p.Write("swipe`n")
                                [IO.File]::AppendAllText($Out, "`r`n### swipe sent`r`n")
                            } catch {}
                        }
                        break
                    } catch {
                        if ($q) { try { $q.Dispose() } catch {} }
                    }
                }
                if ($p -eq $null) { Start-Sleep -Milliseconds 300; continue }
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
                [IO.File]::AppendAllText($Out, "`r`n### port lost`r`n")
                try { $p.Close() } catch {}
                $p = $null
            }
        }
        if ($p) { try { $p.Close() } catch {} }
    } -ArgumentList $Out
    Wait-Job $job -Timeout 30 | Out-Null
    Stop-Job $job -ErrorAction SilentlyContinue
    Remove-Job $job -Force -ErrorAction SilentlyContinue
}
Write-Output "supervisor done"
