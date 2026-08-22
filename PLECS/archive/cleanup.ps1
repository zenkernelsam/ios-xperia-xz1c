$git = "$env:LOCALAPPDATA\GitHubDesktop\app-3.6.4\resources\app\git\cmd\git.exe"
Set-Location D:\Desktop\Patch
& $git add -A
& $git commit -m "PLECS archive: remove one-off git helper scripts"
& $git push origin main
