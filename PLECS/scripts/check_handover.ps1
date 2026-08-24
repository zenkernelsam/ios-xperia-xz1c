$c = Get-Content 'D:\Desktop\Patch\PLECS\HANDOVER.md' -Encoding UTF8
$i = 0
foreach ($line in $c) {
  if ($line -match '2026-08-23|2026-08-22') {
    '{0}: {1}' -f ($i+1), $line.Substring(0, [Math]::Min(90, $line.Length))
  }
  $i++
}
