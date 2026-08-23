$dir = 'C:\Users\Cisco He\Desktop\Git\Patch\Piebald\Piebald\Piebald_Windows'
$kill = @(
    'patch_piebald_windows.py',        # v1 script (defective)
    'patch_piebald_windows_v2.py',
    'patch_piebald_windows_v3.py',
    'patch_piebald_windows_v4.py',
    'piebald_patched_v1.exe',
    'piebald_patched_v2.exe',
    'piebald_patched_v3.exe',
    'piebald_patched_v4.exe',
    'scan_gate_sites.py'               # noisy first-gen scanner, superseded
)
foreach ($f in $kill) {
    $p = Join-Path $dir $f
    if (Test-Path $p) { Remove-Item $p -Force; "removed: $f" }
    else { "absent : $f" }
}
""
"=== remaining files ==="
Get-ChildItem $dir | ForEach-Object { "{0,12}  {1}" -f $_.Length, $_.Name }
