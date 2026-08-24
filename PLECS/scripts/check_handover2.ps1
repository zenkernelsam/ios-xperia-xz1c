$c = Get-Content 'D:\Desktop\Patch\PLECS\HANDOVER.md' -Encoding UTF8
$idx = -1
for ($i=0; $i -lt $c.Count; $i++) {
  if ($c[$i] -match 'Patch 5') { $idx = $i; break }
}
if ($idx -ge 0) {
  Write-Output ("found at line " + ($idx+1))
  $c[($idx)..([Math]::Min($idx+10, $c.Count-1))]
} else {
  Write-Output "not found"
}
