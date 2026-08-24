$c = Get-Content 'D:\Desktop\Patch\PLECS\HANDOVER.md' -Encoding UTF8
$hits = @()
for ($i=0; $i -lt $c.Count; $i++) {
  if ($c[$i] -match '2026-08-23') { $hits += ("line " + ($i+1) + ": " + $c[$i].Substring(0, [Math]::Min(70, $c[$i].Length))) }
}
$hits
Write-Output "---"
# also search for the style heading with a looser pattern
for ($i=0; $i -lt $c.Count; $i++) {
  if ($c[$i] -match 'Fusion') { Write-Output ("line " + ($i+1) + ": " + $c[$i].Substring(0, [Math]::Min(70, $c[$i].Length))); break }
}
