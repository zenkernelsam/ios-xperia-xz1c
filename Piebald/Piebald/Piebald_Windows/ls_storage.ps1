$dirs = @(
    "$env:APPDATA\ai.piebald.desktop",
    "$env:APPDATA\piebald",
    "$env:LOCALAPPDATA\ai.piebald.desktop"
)
foreach ($d in $dirs) {
    "===== $d ====="
    Get-ChildItem $d -Recurse -ErrorAction SilentlyContinue |
        ForEach-Object { "{0,12}  {1}" -f $_.Length, $_.FullName.Substring($d.Length+1) }
    ""
}
