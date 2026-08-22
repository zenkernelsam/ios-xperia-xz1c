$ErrorActionPreference = "Continue"

Write-Output "=== 1. Port 13337 listening state ==="
Get-NetTCPConnection -LocalPort 13337 -ErrorAction SilentlyContinue |
    Select-Object LocalAddress, LocalPort, State, OwningProcess | Format-Table

Write-Output ""
Write-Output "=== 2. GET /config.html ==="
try {
    $r = Invoke-WebRequest -Uri "http://127.0.0.1:13337/config.html" -UseBasicParsing -TimeoutSec 10
    Write-Output "HTTP $($r.StatusCode), length=$($r.RawContentLength)"
} catch { Write-Output "FAILED: $($_.Exception.Message)" }

Write-Output ""
Write-Output "=== 3. GET /mcp (probe) ==="
try {
    $r = Invoke-WebRequest -Uri "http://127.0.0.1:13337/mcp" -UseBasicParsing -TimeoutSec 10
    Write-Output "HTTP $($r.StatusCode)"
} catch {
    $code = $null
    if ($_.Exception.Response) { $code = [int]$_.Exception.Response.StatusCode }
    Write-Output "Status: $code / $($_.Exception.Message)"
}

Write-Output ""
Write-Output "=== 4. POST initialize to /mcp (real MCP handshake) ==="
$body = '{"jsonrpc":"2.0","id":1,"method":"initialize","params":{"protocolVersion":"2025-03-26","capabilities":{},"clientInfo":{"name":"probe","version":"1.0"}}}'
try {
    $r = Invoke-WebRequest -Uri "http://127.0.0.1:13337/mcp" -Method Post `
        -ContentType "application/json" `
        -Headers @{ "Accept" = "application/json, text/event-stream" } `
        -Body $body -UseBasicParsing -TimeoutSec 15
    Write-Output "HTTP $($r.StatusCode)"
    Write-Output $r.Content.Substring(0, [Math]::Min(600, $r.Content.Length))
} catch {
    $code = $null
    if ($_.Exception.Response) { $code = [int]$_.Exception.Response.StatusCode }
    Write-Output "Status: $code / $($_.Exception.Message)"
}
