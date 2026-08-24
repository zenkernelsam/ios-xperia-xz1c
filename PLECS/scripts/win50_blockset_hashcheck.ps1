$targets = [ordered]@{
  'Blockset plecs.mexw64'      = 'C:\Program Files\Plexim\PLECS Blockset 5.0 (64 bit)\plecs.mexw64'
  'Blockset PLECS.exe'         = 'C:\Program Files\Plexim\PLECS Blockset 5.0 (64 bit)\bin\win64\PLECS.exe'
  'Blockset plecsrsim.dll'     = 'C:\Program Files\Plexim\PLECS Blockset 5.0 (64 bit)\bin\win64\plecsrsim.dll'
  'Blockset Qt6CorePlexim.dll' = 'C:\Program Files\Plexim\PLECS Blockset 5.0 (64 bit)\bin\win64\Qt6CorePlexim.dll'
  'Standalone PLECS.exe (5.0)' = 'C:\Program Files\Plexim\PLECS 5.0 (64 bit)\bin\win64\PLECS.exe'
  'Standalone Qt6CorePlexim'   = 'C:\Program Files\Plexim\PLECS 5.0 (64 bit)\bin\win64\Qt6CorePlexim.dll'
}
foreach ($k in $targets.Keys) {
  $f = $targets[$k]
  if (Test-Path $f) {
    $h = Get-FileHash $f -Algorithm SHA256
    '{0,-30} {1,14:N0} bytes  sha256={2}' -f $k, (Get-Item $f).Length, $h.Hash.ToLower()
  } else { '{0,-30} MISSING: {1}' -f $k, $f }
}
