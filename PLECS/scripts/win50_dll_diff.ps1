$bs = 'D:\Desktop\Patch\PLECS\work_blockset_win\..\work_blockset_win\Qt6CorePlexim.dll'
# copy blockset dll for diffing
Copy-Item 'C:\Program Files\Plexim\PLECS Blockset 5.0 (64 bit)\bin\win64\Qt6CorePlexim.dll' 'D:\Desktop\Patch\PLECS\work_blockset_win\Qt6CorePlexim.dll.orig' -Force
$a = [System.IO.File]::ReadAllBytes('D:\Desktop\Patch\PLECS\work_blockset_win\Qt6CorePlexim.dll.orig')
$b = [System.IO.File]::ReadAllBytes('C:\Program Files\Plexim\PLECS 5.0 (64 bit)\Qt6CorePlexim.dll')
'DLL sizes: blockset={0} standalone={1}' -f $a.Length, $b.Length
if ($a.Length -eq $b.Length) {
  $diffs = New-Object System.Collections.Generic.List[int]
  for ($i=0; $i -lt $a.Length; $i++) { if ($a[$i] -ne $b[$i]) { $diffs.Add($i) } }
  'diff count: {0}' -f $diffs.Count
  # group contiguous runs
  if ($diffs.Count -gt 0) {
    $runs = @(); $s = $diffs[0]; $p = $diffs[0]
    for ($j=1; $j -lt $diffs.Count; $j++) {
      if ($diffs[$j] -ne $p+1) { $runs += ,@($s,$p); $s = $diffs[$j] }
      $p = $diffs[$j]
    }
    $runs += ,@($s,$p)
    foreach ($r in $runs) {
      $hexA = ($a[$r[0]..$r[1]] | ForEach-Object { $_.ToString('X2') }) -join ' '
      $hexB = ($b[$r[0]..$r[1]] | ForEach-Object { $_.ToString('X2') }) -join ' '
      'run 0x{0:X}-0x{1:X} ({2}B): blockset=[{3}]  standalone(patched)=[{4}]' -f $r[0], $r[1], ($r[1]-$r[0]+1), $hexA, $hexB
    }
  }
} else { 'sizes differ -> different builds' }
