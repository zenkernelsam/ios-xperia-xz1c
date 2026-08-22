$roots = @(
    "$env:APPDATA",
    "$env:LOCALAPPDATA"
)
"=== searching for piebald data dirs ==="
foreach ($r in $roots) {
    Get-ChildItem $r -Directory -ErrorAction SilentlyContinue |
        Where-Object { $_.Name -match 'piebald' } |
        ForEach-Object { $_.FullName }
}
""
"=== recursive content scan (dirs named *piebald* anywhere under APPDATA, depth-limited) ==="
foreach ($r in $roots) {
    Get-ChildItem $r -Directory -Depth 2 -ErrorAction SilentlyContinue |
        Where-Object { $_.Name -match 'piebald' } |
        ForEach-Object { $_.FullName }
}
