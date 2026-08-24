$c = Get-Content 'D:\Desktop\Patch\PLECS\HANDOVER.md' -Encoding UTF8
$idx = -1
for ($i=0; $i -lt $c.Count; $i++) {
  if ($c[$i] -match 'conclusion_blockset_506_win64.md .10') { $idx = $i; break }
}
if ($idx -ge 0) {
  Write-Output ("patch5 block ends at line " + ($idx+1))
  # show the next 4 lines after it
  $start = $idx+1
  $end = [Math]::Min($idx+5, $c.Count-1)
  $c[$start..$end]
} else {
  Write-Output "marker not found"
}
