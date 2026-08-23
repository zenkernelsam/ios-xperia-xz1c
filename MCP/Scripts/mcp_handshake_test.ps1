$ErrorActionPreference = "Continue"

Write-Output "=== 1. Port 13337 owner ==="
$conn = Get-NetTCPConnection -LocalPort 13337 -State Listen -ErrorAction SilentlyContinue
if ($conn) {
    $p = Get-Process -Id ($conn | Select-Object -First 1 -ExpandProperty OwningProcess) -ErrorAction SilentlyContinue
    Write-Output ("Listening, owner: " + $p.ProcessName + " (PID " + $p.Id + ")")
} else {
    Write-Output "[FAIL] Nothing listening on 13337 - is IDA running with a file open?"
}

Write-Output ""
Write-Output "=== 2. MCP initialize handshake ==="
$initBody = @'
{"jsonrpc":"2.0","id":1,"method":"initialize","params":{"protocolVersion":"2025-03-26","capabilities":{},"clientInfo":{"name":"probe","version":"1.0"}}}
'@
Set-Content -Path "$env:TEMP\mcp_init.json" -Value $initBody -Encoding ASCII -NoNewline

$headers = @{ "Accept" = "application/json, text/event-stream" }
$resp = curl.exe -s -i --max-time 20 -X POST "http://127.0.0.1:13337/mcp" -H "Content-Type: application/json" -H "Accept: application/json, text/event-stream" --data-binary "@$env:TEMP\mcp_init.json" 2>&1
$respText = $resp -join "`n"
Write-Output $respText.Substring(0, [Math]::Min(1500, $respText.Length))

Write-Output ""
Write-Output "=== 3. Extract session id ==="
$sessionId = $null
foreach ($line in $resp) {
    if ($line -match "(?i)^mcp-session-id:\s*(.+)$") { $sessionId = $Matches[1].Trim() }
}
if ($sessionId) { Write-Output "Session: $sessionId" } else { Write-Output "(no session header - stateless mode)" }

Write-Output ""
Write-Output "=== 4. tools/list ==="
$toolsBody = '{"jsonrpc":"2.0","id":2,"method":"tools/list","params":{}}'
Set-Content -Path "$env:TEMP\mcp_tools.json" -Value $toolsBody -Encoding ASCII -NoNewline
$h2 = @{ "Accept" = "application/json, text/event-stream" }
if ($sessionId) { $h2["Mcp-Session-Id"] = $sessionId }
$resp2 = curl.exe -s --max-time 20 -X POST "http://127.0.0.1:13337/mcp" -H "Content-Type: application/json" -H "Accept: application/json, text/event-stream" --data-binary "@$env:TEMP\mcp_tools.json" 2>&1
$resp2Text = $resp2 -join "`n"
Write-Output $resp2Text.Substring(0, [Math]::Min(1200, $resp2Text.Length))
