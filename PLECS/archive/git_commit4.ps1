$git = "$env:LOCALAPPDATA\GitHubDesktop\app-3.6.4\resources\app\git\cmd\git.exe"
Set-Location D:\Desktop\Patch
& $git add -A
& $git commit -m @"
PLECS linux MAJOR: v1 patch bug found via Widgets IDA analysis - fromUtf8 length
immediate (mov esi,6 hardcoded for Fusion) truncated planted 'Windows' to 'Window';
create() builtin branch matches full 'windows'(7) so it fell back to Fusion.
v2 adds 2 length-imm sites (5 patches / 27 bytes total). Windows key IS alive on
Linux via create() builtin direct branch - no plugin table needed. Rebuild ready.
"@
& $git push origin main
& $git log --oneline -1
