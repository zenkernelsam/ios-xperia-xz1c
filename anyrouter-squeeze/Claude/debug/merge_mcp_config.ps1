# 合并 Qoder 的 MCP 服务器配置到 Claude Desktop 3P 配置
$ErrorActionPreference = 'Stop'

$src = 'C:\Users\Cisco He\AppData\Roaming\QoderCN\SharedClientCache\mcp.json'
$dst = 'C:\Users\Cisco He\AppData\Local\Claude-3p\claude_desktop_config.json'

# 备份
Copy-Item $dst "$dst.bak_mcp_$(Get-Date -Format 'yyyyMMdd_HHmmss')" -Force

$qoder = Get-Content $src -Raw -Encoding UTF8 | ConvertFrom-Json
$claude = Get-Content $dst -Raw -Encoding UTF8 | ConvertFrom-Json

# 合并 mcpServers（Qoder 的三个服务器）
$claude | Add-Member -NotePropertyName 'mcpServers' -NotePropertyValue $qoder.mcpServers -Force

$json = $claude | ConvertTo-Json -Depth 10
[System.IO.File]::WriteAllText($dst, $json, [System.Text.UTF8Encoding]::new($false))

Write-Output '=== merged config ==='
Write-Output $json
