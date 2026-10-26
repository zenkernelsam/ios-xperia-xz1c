# Read the lilac USB CDC console (COMx) into a file.
# usage: powershell -File research/read_com.ps1 -Port COM17 -Seconds 8 -Out C:\path\log.txt
param(
    [string]$Port = "COM17",
    [int]$Seconds = 8,
    [string]$Out = "C:\Users\Cisco He\AppData\Local\Temp\com.log"
)
try {
    $p = New-Object System.IO.Ports.SerialPort $Port,115200,None,8,one
    $p.ReadBufferSize = 1048576
    $p.DtrEnable = $true
    $p.Open()
    $sw = [Diagnostics.Stopwatch]::StartNew()
    $sb = New-Object Text.StringBuilder
    while ($sw.Elapsed.TotalSeconds -lt $Seconds) {
        $s = $p.ReadExisting()
        if ($s) { [void]$sb.Append($s) }
        Start-Sleep -Milliseconds 30
    }
    $p.Close()
    $sb.ToString() | Out-File -Encoding utf8 $Out
    Write-Output ("bytes=" + $sb.Length)
} catch {
    Write-Output ("ERR " + $_.Exception.Message)
}
