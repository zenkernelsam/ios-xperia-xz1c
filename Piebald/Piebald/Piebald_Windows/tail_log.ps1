$dir = 'C:\Users\Cisco He\AppData\Roaming\piebald\logs'
$latest = Get-ChildItem $dir | Sort-Object Name | Select-Object -Last 1
"watching: $($latest.Name) size=$($latest.Length) mtime=$($latest.LastWriteTime)"
""
"=== last 10 lines ==="
Get-Content $latest.FullName -Tail 10
