$ErrorActionPreference = "Continue"

$initBody = '{"jsonrpc":"2.0","id":1,"method":"initialize","params":{"protocolVersion":"2025-03-26","capabilities":{},"clientInfo":{"name":"probe","version":"1.0"}}}'
Set-Content -Path "$env:TEMP\mcp_init.json" -Value $initBody -Encoding ASCII -NoNewline

$resp = curl.exe -s -i --max-time 20 -X POST "http://127.0.0.1:13337/mcp" -H "Content-Type: application/json" -H "Accept: application/json, text/event-stream" --data-binary "@$env:TEMP\mcp_init.json" 2>&1

$sessionId = $null
foreach ($line in $resp) { if ($line -match "(?i)^mcp-session-id:\s*(.+)$") { $sessionId = $Matches[1].Trim() } }

$callBody = '{"jsonrpc":"2.0","id":3,"method":"tools/call","params":{"name":"server_health","arguments":{}}}'
Set-Content -Path "$env:TEMP\mcp_call.json" -Value $callBody -Encoding ASCII -NoNewline

$h = @{ "Accept" = "application/json, text/event-stream"; "Mcp-Session-Id" = $sessionId }
$resp3 = curl.exe -s --max-time 30 -X POST "http://127.0.0.1:13337/mcp" -H "Content-Type: application/json" -H "Accept: application/json, text/event-stream" -H "Mcp-Session-Id: $sessionId" --data-binary "@$env:TEMP\mcp_call.json" 2>&1
Write-Output "=== tools/call server_health result ==="
($resp3 -join "`n").Substring(0, [Math]::Min(1000, ($resp3 -join "`n").Length))
