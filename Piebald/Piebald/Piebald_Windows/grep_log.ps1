$dir = 'C:\Users\Cisco He\AppData\Roaming\piebald\logs'
$latest = Get-ChildItem $dir | Sort-Object Name | Select-Object -Last 1
"file: $($latest.Name)"
""
"=== error/warn lines (queue/stale/resolve/parent) ==="
Select-String -Path $latest.FullName -Pattern 'queue|stale|resolve|parent|send_queued|panic|error' -CaseSensitive:$false |
    Select-Object -Last 25 | ForEach-Object { $_.Line }
