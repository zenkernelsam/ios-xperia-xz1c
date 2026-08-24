$c = Get-Content 'D:\Desktop\Patch\PLECS\HANDOVER.md' -Encoding UTF8
$ok1 = $false; $ok2 = $false
foreach ($line in $c) {
  if ($line -match 'UI 原生样式恢复') { $ok1 = $true }
  if ($line -match 'Viewer 模式回归修复') { $ok2 = $true }
}
Write-Output ("ui-style heading present: " + $ok1)
Write-Output ("patch5 heading present:   " + $ok2)
