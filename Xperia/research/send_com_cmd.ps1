# Send one command to the lilac XNU debug CDC (VID_1209&PID_0001, COM>=10),
# then append whatever comes back for -Seconds. Single-open; never touches
# COM1..COM9 (COM3 is the bench 9008 port).
# usage: powershell -ExecutionPolicy Bypass -File send_com_cmd.ps1 -Cmd frame -Seconds 5 -Out C:\path\log.txt
param(
    [string]$Cmd = "frame",
    [int]$Seconds = 5,
    [string]$Out = "C:\Users\Cisco He\AppData\Local\Temp\com-cmd.log"
)
$base = 'HKLM:\SYSTEM\CurrentControlSet\Enum\USB\VID_1209&PID_0001'
$ports = @()
if (Test-Path $base) {
    foreach ($dev in Get-ChildItem $base -ErrorAction SilentlyContinue) {
        $dp = Join-Path $dev.PSPath 'Device Parameters'
        try {
            $name = (Get-ItemProperty -Path $dp -Name PortName -ErrorAction Stop).PortName
            if ($name) { $ports += $name }
        } catch {}
    }
}
foreach ($name in $ports) {
    if ($name -notmatch '^COM(\d+)$' -or [int]$Matches[1] -lt 10) { continue }
    try {
        $p = New-Object IO.Ports.SerialPort $name,115200,None,8,one
        $p.ReadBufferSize = 1048576
        $p.ReadTimeout = 200
        $p.DtrEnable = $true
        $p.Open()
        try { $p.Write("$Cmd`n") } catch {}
        $sw = [Diagnostics.Stopwatch]::StartNew()
        while ($sw.Elapsed.TotalSeconds -lt $Seconds) {
            try {
                $n = $p.BytesToRead
                if ($n -gt 0) {
                    $b = [byte[]]::new($n)
                    $r = $p.Read($b, 0, $n)
                    if ($r -gt 0) {
                        [IO.File]::AppendAllText($Out, [Text.Encoding]::ASCII.GetString($b, 0, $r))
                    }
                } else { Start-Sleep -Milliseconds 30 }
            } catch { Start-Sleep -Milliseconds 100 }
        }
        $p.Close()
        Write-Output "sent $Cmd on $name"
        exit 0
    } catch {
        if ($p) { try { $p.Dispose() } catch {} }
    }
}
Write-Output "no xnu cdc port"
exit 1
