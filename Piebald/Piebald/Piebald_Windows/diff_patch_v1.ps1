# Piebald v1 patch diff — full-file byte comparison
# orig: piebald_unpatched.exe  vs  first *patched*.exe found in same dir

$dir = 'C:\Users\Cisco He\Desktop\Git\Patch\Piebald\Piebald\Piebald_Windows'
$origPath = Join-Path $dir 'piebald_unpatched.exe'
$patchedPath = (Get-ChildItem $dir -Filter '*.exe' |
    Where-Object { $_.Name -like '*patched*' -and $_.Name -notlike '*unpatched*' } |
    Select-Object -First 1).FullName

"ORIG : $origPath"
"PATCH: $patchedPath"
""

$a = [System.IO.File]::ReadAllBytes($origPath)
$b = [System.IO.File]::ReadAllBytes($patchedPath)
"size orig    = $($a.Length) (0x{0:X})" -f $a.Length
"size patched = $($b.Length) (0x{0:X})" -f $b.Length
""

if ($a.Length -ne $b.Length) { "!! FILE SIZES DIFFER !!" ; "" }

$chunk = 1MB
$diffs = New-Object System.Collections.Generic.List[object]
for ($start = 0; $start -lt $a.Length; $start += $chunk) {
    $len = [Math]::Min($chunk, $a.Length - $start)
    $seg1 = New-Object byte[] $len; [Array]::Copy($a, $start, $seg1, 0, $len)
    $seg2 = New-Object byte[] $len; [Array]::Copy($b, $start, $seg2, 0, $len)
    if (-not [System.Linq.Enumerable]::SequenceEqual([byte[]]$seg1, [byte[]]$seg2)) {
        for ($i = 0; $i -lt $len; $i++) {
            if ($seg1[$i] -ne $seg2[$i]) {
                $diffs.Add([pscustomobject]@{
                    FileOff = $start + $i
                    Orig    = '0x{0:X2}' -f $seg1[$i]
                    Patched = '0x{0:X2}' -f $seg2[$i]
                })
            }
        }
    }
}

"Different bytes total: $($diffs.Count)"
""
"--- All differences (file offset -> VA, .text mapping: VA = off + 0x140000C00) ---"
$diffs | ForEach-Object {
    $va = $_.FileOff + 0x140000C00
    "{0,12} (0x{0:X12})  VA 0x{1:X}   {2} -> {3}" -f $_.FileOff, $va, $_.Orig, $_.Patched
}
