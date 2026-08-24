$targets = [ordered]@{
  'Standalone 5.0 PLECS.exe'       = 'C:\Program Files\Plexim\PLECS 5.0 (64 bit)\PLECS.exe'
  'Standalone 5.0 Qt6CorePlexim'   = 'C:\Program Files\Plexim\PLECS 5.0 (64 bit)\Qt6CorePlexim.dll'
}
foreach ($k in $targets.Keys) {
  $f = $targets[$k]
  if (Test-Path $f) {
    $h = Get-FileHash $f -Algorithm SHA256
    '{0,-30} {1,14:N0} bytes  sha256={2}' -f $k, (Get-Item $f).Length, $h.Hash.ToLower()
  } else { '{0,-30} MISSING: {1}' -f $k, $f }
}

# Compare Blockset embedded PLECS.exe against Standalone exe byte-by-byte
$bs = 'C:\Program Files\Plexim\PLECS Blockset 5.0 (64 bit)\bin\win64\PLECS.exe'
$sa = 'C:\Program Files\Plexim\PLECS 5.0 (64 bit)\PLECS.exe'
if ((Test-Path $bs) -and (Test-Path $sa)) {
  $h1 = [System.IO.File]::ReadAllBytes($bs); $h2 = [System.IO.File]::ReadAllBytes($sa)
  if ($h1.Length -ne $h2.Length) {
    'EXE compare: different sizes ({0} vs {1}) -> independent builds, addresses NOT reusable' -f $h1.Length, $h2.Length
  } else {
    $diffs = @(); $n = [Math]::Min($h1.Length,$h2.Length)
    for ($i=0; $i -lt $n; $i++) { if ($h1[$i] -ne $h2[$i]) { $diffs += $i } }
    'EXE same size {0}, diff bytes: {1}' -f $n, $diffs.Count
    $diffs | Select-Object -First 40 | ForEach-Object { '  diff at file off 0x{0:X}' -f $_ }
  }
}
