$roots = @("$env:USERPROFILE\Desktop", "$env:USERPROFILE\Downloads", "$env:USERPROFILE\Documents", "D:\Desktop")
foreach ($r in $roots) {
    if (Test-Path $r) {
        Get-ChildItem -Path $r -Recurse -Filter "*MCP*" -ErrorAction SilentlyContinue | ForEach-Object { $_.FullName }
    }
}
