$git = "$env:LOCALAPPDATA\GitHubDesktop\app-3.6.4\resources\app\git\cmd\git.exe"
Set-Location D:\Desktop\Patch
& $git add -A
& $git commit -m "PLECS archive: cleanup temp git helper scripts (keep commit/verify runners)"
& $git push origin main
