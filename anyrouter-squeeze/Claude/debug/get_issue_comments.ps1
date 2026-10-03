[Net.ServicePointManager]::SecurityProtocol = [Net.SecurityProtocolType]::Tls12
$r = Invoke-WebRequest -Uri 'https://api.github.com/repos/farion1231/cc-switch/issues/4661/comments' -Headers @{'User-Agent'='Mozilla/5.0'} -UseBasicParsing -TimeoutSec 30
$j = $r.Content | ConvertFrom-Json
foreach ($c in $j) {
    Write-Output ('===== ' + $c.user.login + ' at ' + $c.created_at + ' =====')
    Write-Output $c.body
    Write-Output ''
}
if ($j.Count -eq 0) { Write-Output '(no comments)' }
